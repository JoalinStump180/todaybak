// SPDX-License-Identifier: GPL-2.0
/*
 * NWL ABI registration bridge with packet-scoped skb TX ownership.
 * The registration lease stays outstanding through the complete client
 * callback, so unregister cannot retire the handle while callbacks run.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/skbuff.h>
#include <linux/spinlock.h>
#include <linux/wait.h>
#include <linux/atomic.h>
#include "xdma_compat_internal.h"
#include "xdma_compat_legacy.h"

struct k7dma_legacy_tx_completion {
	struct k7dma_legacy_handle *handle;
	PktBuf packet;
};

struct k7dma_legacy_handle {
	struct k7dma_compat_dev *dev;
	void *owner;
	int engine;
	int bar;
	int pktsize;
	UserPtrs callbacks;
	/* DmaSendPkt may run from ndo_start_xmit (atomic context). */
	spinlock_t state_lock;
	wait_queue_head_t active_wq;
	atomic_t active_calls;
	bool unregistering;
};

static bool k7dma_legacy_enter(struct k7dma_legacy_handle *h)
{
	unsigned long flags;
	bool entered = false;

	if (!h)
		return false;
	spin_lock_irqsave(&h->state_lock, flags);
	if (!h->unregistering) {
		atomic_inc(&h->active_calls);
		entered = true;
	}
	spin_unlock_irqrestore(&h->state_lock, flags);
	return entered;
}

static void k7dma_legacy_exit(struct k7dma_legacy_handle *h)
{
	if (atomic_dec_and_test(&h->active_calls))
		wake_up_all(&h->active_wq);
}

void *DmaRegister(int engine, int bar, UserPtrs *uptr, int pktsize)
{
	struct k7dma_legacy_handle *h;
	void __iomem *barbase;
	int rv;

	if (!uptr || bar < 0 || bar >= XDMA_BAR_NUM || pktsize <= 0 ||
	    !uptr->UserInit || !uptr->UserPutPkt)
		return NULL;

	h = kzalloc(sizeof(*h), GFP_KERNEL);
	if (!h)
		return NULL;
	h->owner = h;
	spin_lock_init(&h->state_lock);
	init_waitqueue_head(&h->active_wq);
	atomic_set(&h->active_calls, 0);
	h->engine = engine;
	h->bar = bar;
	h->pktsize = pktsize;
	h->callbacks = *uptr;

	rv = k7dma_compat_claim_unique(engine, h, &h->dev);
	if (rv)
		goto err_free;
	barbase = k7dma_compat_bar(h->dev, bar);
	if (!barbase || !k7dma_compat_bar(h->dev, 0)) {
		rv = -ENODEV;
		goto err_release;
	}

	/* Preserve the legacy version-register convention (BAR0 + 0x9000). */
	uptr->versionReg = (unsigned long)k7dma_compat_bar(h->dev, 0) + 0x9000;
	rv = uptr->UserInit((unsigned long)barbase, uptr->privData);
	if (rv < 0)
		goto err_release;

	return h;

err_release:
	k7dma_compat_begin_unregister(h->dev, engine, h);
	k7dma_compat_release(h->dev, engine, h);
err_free:
	kfree(h);
	return NULL;
}
EXPORT_SYMBOL(DmaRegister);

int DmaUnregister(void *handle)
{
	struct k7dma_legacy_handle *h = handle;
	unsigned long flags;
	int rv;

	if (!h)
		return -EINVAL;

	/* Close the public entry point before closing the channel lease. */
	spin_lock_irqsave(&h->state_lock, flags);
	if (h->unregistering) {
		spin_unlock_irqrestore(&h->state_lock, flags);
		return -EALREADY;
	}
	h->unregistering = true;
	spin_unlock_irqrestore(&h->state_lock, flags);

	rv = k7dma_compat_begin_unregister(h->dev, h->engine, h);
	if (rv) {
		spin_lock_irqsave(&h->state_lock, flags);
		h->unregistering = false;
		spin_unlock_irqrestore(&h->state_lock, flags);
		return rv;
	}

	/*
	 * Drain callers which entered before unregistering was published.
	 * Any such caller that has not yet acquired an XDMA lease reference
	 * will now fail submission and return without transferring skb ownership.
	 */
	wait_event(h->active_wq, atomic_read(&h->active_calls) == 0);

	/*
	 * The compatibility outstanding count includes the entire completion
	 * callback. It must not be dropped until UserPutPkt has returned.
	 */
	rv = k7dma_compat_wait_idle(h->dev, h->engine, MAX_SCHEDULE_TIMEOUT);
	if (rv)
		return rv;

	if (h->callbacks.UserRemove)
		rv = h->callbacks.UserRemove(h, h->callbacks.privData);
	else
		rv = 0;

	/* Release the channel even when the client's remove callback reports error. */
	{
		int release_rv = k7dma_compat_release(h->dev, h->engine, h);
		if (release_rv)
			return release_rv;
	}
	kfree(h);
	return rv < 0 ? rv : 0;
}
EXPORT_SYMBOL(DmaUnregister);

static void k7dma_legacy_tx_complete(void *cookie, ssize_t result)
{
	struct k7dma_legacy_tx_completion *completion = cookie;
	struct k7dma_legacy_handle *h = completion->handle;

	/* One callback record represents one skb, not one fragment. */
	completion->packet.flags = result < 0 ? PKT_ERROR : PKT_EOP;
	if (h->callbacks.UserPutPkt)
		h->callbacks.UserPutPkt(h, &completion->packet, 1,
				       h->callbacks.privData);
	kfree(completion);
}

int DmaSendPkt(void *handle, PktBuf *pkts, int numpkts)
{
	struct k7dma_legacy_handle *h = handle;
	struct k7dma_legacy_tx_completion *completion;
	struct sk_buff *skb;
	unsigned int total = 0;
	int i, rv;

	if (!h)
		return -EINVAL;
	if (!k7dma_legacy_enter(h))
		return -ESHUTDOWN;

	if (!pkts || numpkts <= 0 || numpkts > MAX_SKB_FRAGS + 1) {
		rv = -EINVAL;
		goto out;
	}
	/* The legacy Ethernet contract stores the skb only in descriptor zero. */
	if (!pkts[0].bufInfo || !(pkts[0].flags & PKT_SOP) ||
	    !(pkts[numpkts - 1].flags & PKT_EOP)) {
		rv = -EINVAL;
		goto out;
	}
	skb = (struct sk_buff *)pkts[0].bufInfo;
	if (!skb->len || numpkts != skb_shinfo(skb)->nr_frags +
				       !!skb_headlen(skb)) {
		rv = -EINVAL;
		goto out;
	}
	for (i = 0; i < numpkts; i++) {
		if (!pkts[i].pktBuf || !pkts[i].size ||
		    (i && pkts[i].bufInfo)) {
			rv = -EINVAL;
			goto out;
		}
		if (check_add_overflow(total, pkts[i].size, &total)) {
			rv = -EOVERFLOW;
			goto out;
		}
	}
	if (total != skb->len) {
		rv = -EINVAL;
		goto out;
	}

	completion = kzalloc(sizeof(*completion), GFP_ATOMIC);
	if (!completion) {
		rv = -ENOMEM;
		goto out;
	}
	completion->handle = h;
	/* Preserve the first descriptor's ownership token for UserPutPkt(). */
	completion->packet = pkts[0];
	completion->packet.flags = PKT_EOP;

	rv = k7dma_compat_submit_skb(h->dev, h->engine, h->owner, skb,
				    k7dma_legacy_tx_complete, completion);
	if (rv) {
		kfree(completion);
		goto out;
	}
	/* One accepted skb is completed once, regardless of fragment count. */
	rv = 1;
out:
	k7dma_legacy_exit(h);
	return rv;
}
EXPORT_SYMBOL(DmaSendPkt);

int DmaSendPages(void *handle, PktBuf **pkts, int numpkts)
{
	if (!handle || !pkts || numpkts <= 0)
		return -EINVAL;
	return -EOPNOTSUPP;
}
EXPORT_SYMBOL(DmaSendPages);

int DmaSendPages_Tx(void *handle, PktBuf **pkts, int numpkts)
{
	return DmaSendPages(handle, pkts, numpkts);
}
EXPORT_SYMBOL(DmaSendPages_Tx);

void *DmaBaseAddress(int bar)
{
	/* The old global BAR accessor is intentionally unavailable on multi-device XDMA. */
	return NULL;
}
EXPORT_SYMBOL(DmaBaseAddress);
