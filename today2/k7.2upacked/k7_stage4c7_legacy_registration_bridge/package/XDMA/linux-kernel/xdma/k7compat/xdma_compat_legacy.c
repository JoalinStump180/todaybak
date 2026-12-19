// SPDX-License-Identifier: GPL-2.0
/*
 * Deliberately limited NWL ABI registration bridge.
 * Packet submission is not implemented until the AXI interface/framing and
 * legacy PktBuf ownership contract are validated; TX entry points fail closed.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/io.h>
#include "xdma_compat_internal.h"
#include "xdma_compat_legacy.h"

struct k7dma_legacy_handle {
	struct k7dma_compat_dev *dev;
	void *owner;
	int engine;
	int bar;
	int pktsize;
	UserPtrs callbacks;
	bool unregistering;
};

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
	int rv;

	if (!h || h->unregistering)
		return -EINVAL;
	h->unregistering = true;
	rv = k7dma_compat_begin_unregister(h->dev, h->engine, h);
	if (rv)
		return rv;
	rv = k7dma_compat_wait_idle(h->dev, h->engine, MAX_SCHEDULE_TIMEOUT);
	if (rv)
		return rv;
	if (h->callbacks.UserRemove)
		rv = h->callbacks.UserRemove(h, h->callbacks.privData);
	else
		rv = 0;

	/* Always release the lease even if the client's remove callback fails. */
	{
		int release_rv = k7dma_compat_release(h->dev, h->engine, h);
		if (release_rv)
			return release_rv;
	}
	kfree(h);
	return rv < 0 ? rv : 0;
}
EXPORT_SYMBOL(DmaUnregister);

int DmaSendPkt(void *handle, PktBuf *pkts, int numpkts)
{
	if (!handle || !pkts || numpkts <= 0)
		return -EINVAL;
	/* Fail closed: legacy descriptors are not yet translated to XDMA SGs. */
	return -EOPNOTSUPP;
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
