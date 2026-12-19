// SPDX-License-Identifier: GPL-2.0
/*
 * K7 NWL-to-XDMA compatibility bootstrap and asynchronous SG request layer.
 * Legacy PktBuf translation remains gated on target RTL/framing validation
 * and a complete client-unregister / device-teardown contract.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/math.h>
#include <linux/list.h>
#include <linux/io.h>
#include "xdma_compat_internal.h"

/* Defined by libxdma.c; requests are built from chunks of this size. */
extern unsigned int desc_blen_max;

static LIST_HEAD(k7dma_devices);
static DEFINE_MUTEX(k7dma_devices_lock);

int k7dma_compat_map_engine(int legacy_engine, enum k7dma_direction *dir,
			    unsigned int *channel)
{
	if (!dir || !channel)
		return -EINVAL;

	switch (legacy_engine) {
	case K7DMA_ENGINE_TX0:
		*dir = K7DMA_DIR_H2C; *channel = 0; return 0;
	case K7DMA_ENGINE_TX1:
		/* TX1 is a separate logical queue sharing physical H2C0. */
		*dir = K7DMA_DIR_H2C; *channel = 0; return 0;
	case K7DMA_ENGINE_RX0:
		*dir = K7DMA_DIR_C2H; *channel = 0; return 0;
	case K7DMA_ENGINE_RX1:
		/* RX1 is a separate logical queue sharing physical C2H0. */
		*dir = K7DMA_DIR_C2H; *channel = 0; return 0;
	default:
		return -EINVAL;
	}
}

/*
 * Leases are per legacy logical engine, not per physical XDMA engine.
 * TX0 and TX1 may therefore be owned independently while sharing H2C0;
 * RX0 and RX1 similarly share C2H0. libxdma serializes requests on each
 * physical engine's transfer queue.
 */
static struct k7dma_channel_lease *k7dma_lease_for(
	struct k7dma_compat_dev *dev, int legacy_engine)
{
	if (!dev)
		return NULL;
	switch (legacy_engine) {
	case K7DMA_ENGINE_TX0: return &dev->h2c[0];
	case K7DMA_ENGINE_TX1: return &dev->h2c[1];
	case K7DMA_ENGINE_RX0: return &dev->c2h[0];
	case K7DMA_ENGINE_RX1: return &dev->c2h[1];
	default: return NULL;
	}
}

int k7dma_compat_attach(struct pci_dev *pdev, struct xdma_dev *xdev,
			int h2c_count, int c2h_count,
			struct k7dma_compat_dev **out)
{
	struct k7dma_compat_dev *dev;
	int i;

	if (!pdev || !xdev || !out)
		return -EINVAL;
	*out = NULL;
	if (h2c_count < 0 || c2h_count < 0)
		return -EINVAL;

	dev = kzalloc(sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->pdev = pdev;
	dev->xdev = xdev;
	dev->h2c_count = h2c_count;
	dev->c2h_count = c2h_count;
	mutex_init(&dev->lifecycle_lock);
	spin_lock_init(&dev->lease_lock);
	for (i = 0; i < 2; i++) {
		atomic_set(&dev->h2c[i].outstanding, 0);
		atomic_set(&dev->c2h[i].outstanding, 0);
		init_waitqueue_head(&dev->h2c[i].idle_wq);
		init_waitqueue_head(&dev->c2h[i].idle_wq);
	}
	INIT_LIST_HEAD(&dev->registry_node);
	init_waitqueue_head(&dev->clients_wq);
	/* One physical engine per direction serves two logical K7 queues. */
	dev->online = h2c_count >= 1 && c2h_count >= 1;
	mutex_lock(&k7dma_devices_lock);
	list_add_tail(&dev->registry_node, &k7dma_devices);
	mutex_unlock(&k7dma_devices_lock);
	*out = dev;
	if (!dev->online)
		dev_warn(&pdev->dev,
			 "K7 compat attached disabled: needs H2C>=1 and C2H>=1 (found %d/%d)\n",
			 h2c_count, c2h_count);
	else
		dev_info(&pdev->dev,
			 "K7 compat lifecycle attached (H2C=%d C2H=%d); transfer path gated pending RTL validation\n",
			 h2c_count, c2h_count);
	return 0;
}

void k7dma_compat_detach(struct k7dma_compat_dev *dev)
{
	unsigned long flags;
	int i;

	if (!dev)
		return;

	/*
	 * First close the submission gate. io_get() checks online and the
	 * per-lease quiescing flag under lease_lock, so after this critical
	 * section no new request can acquire a lifetime pin.
	 */
	mutex_lock(&k7dma_devices_lock);
	if (!list_empty(&dev->registry_node))
		list_del_init(&dev->registry_node);
	mutex_unlock(&k7dma_devices_lock);

	mutex_lock(&dev->lifecycle_lock);
	spin_lock_irqsave(&dev->lease_lock, flags);
	dev->online = false;
	for (i = 0; i < 2; i++) {
		dev->h2c[i].quiescing = true;
		dev->c2h[i].quiescing = true;
	}
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	mutex_unlock(&dev->lifecycle_lock);

	/* Existing legacy clients must unregister before device memory is freed. */
	wait_event(dev->clients_wq,
		   !dev->h2c[0].leased && !dev->h2c[1].leased &&
		   !dev->c2h[0].leased && !dev->c2h[1].leased);

	/*
	 * Completion work dereferences dev/xdev until io_put(). Do not free
	 * this object merely because teardown noticed a busy request: wait
	 * for every accepted request to finish while libxdma is still alive.
	 * This wait is intentionally unbounded; freeing dev on a timeout would
	 * turn a slow completion into a use-after-free. Device-offline/abort
	 * handling must be added before imposing a bounded removal timeout.
	 */
	for (i = 0; i < 2; i++) {
		wait_event(dev->h2c[i].idle_wq,
			   atomic_read(&dev->h2c[i].outstanding) == 0);
		wait_event(dev->c2h[i].idle_wq,
			   atomic_read(&dev->c2h[i].outstanding) == 0);
	}

	/* Pair with io_put()'s lease_lock-protected final wakeup. */
	spin_lock_irqsave(&dev->lease_lock, flags);
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	kfree(dev);
}

int k7dma_compat_claim_unique(int legacy_engine, void *owner,
                              struct k7dma_compat_dev **out)
{
	struct k7dma_compat_dev *dev, *found = NULL;
	int rv;

	if (!owner || !out)
		return -EINVAL;
	*out = NULL;
	mutex_lock(&k7dma_devices_lock);
	list_for_each_entry(dev, &k7dma_devices, registry_node) {
		if (!dev->online)
			continue;
		if (found) {
			rv = -ENOTUNIQ;
			goto out_unlock;
		}
		found = dev;
	}
	if (!found) {
		rv = -ENODEV;
		goto out_unlock;
	}
	rv = k7dma_compat_claim(found, legacy_engine, owner);
	if (!rv)
		*out = found;
out_unlock:
	mutex_unlock(&k7dma_devices_lock);
	return rv;
}

void __iomem *k7dma_compat_bar(struct k7dma_compat_dev *dev, unsigned int bar)
{
	if (!dev || bar >= XDMA_BAR_NUM)
		return NULL;
	return dev->xdev->bar[bar];
}

int k7dma_compat_claim(struct k7dma_compat_dev *dev, int legacy_engine,
		       void *owner)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	unsigned long flags;
	int rv;

	if (!dev || !owner)
		return -EINVAL;
	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;
	if (!dev->online || (dir == K7DMA_DIR_H2C ? channel >= dev->h2c_count :
						 channel >= dev->c2h_count))
		return -ENODEV;
	lease = k7dma_lease_for(dev, legacy_engine);
	spin_lock_irqsave(&dev->lease_lock, flags);
	if (lease->quiescing)
		rv = -ESHUTDOWN;
	else if (lease->leased)
		rv = -EBUSY;
	else {
		lease->owner = owner;
		lease->closing = false;
		lease->leased = true;
		rv = 0;
	}
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	return rv;
}

int k7dma_compat_release(struct k7dma_compat_dev *dev, int legacy_engine,
			 void *owner)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	unsigned long flags;
	int rv;

	if (!dev || !owner)
		return -EINVAL;
	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;
	lease = k7dma_lease_for(dev, legacy_engine);
	spin_lock_irqsave(&dev->lease_lock, flags);
	if (!lease->leased || lease->owner != owner)
		rv = -EPERM;
	else if (!lease->closing)
		rv = -EBUSY;
	else if (atomic_read(&lease->outstanding))
		rv = -EBUSY;
	else {
		lease->closing = false;
		lease->owner = NULL;
		lease->leased = false;
		rv = 0;
	}
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	if (!rv)
		wake_up_all(&dev->clients_wq);
	return rv;
}


/*
 * Request lifetime accounting. Call io_get before publishing an XDMA
 * request; call io_put only after its completion has been reaped and all
 * callback-owned SG/buffer state is no longer reachable by XDMA.
 */
int k7dma_compat_io_get(struct k7dma_compat_dev *dev, int legacy_engine,
			void *owner)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	unsigned long flags;
	int rv;

	if (!dev || !owner)
		return -EINVAL;
	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;
	lease = k7dma_lease_for(dev, legacy_engine);
	if (!lease)
		return -EINVAL;
	spin_lock_irqsave(&dev->lease_lock, flags);
	if (!dev->online || !lease->leased || lease->owner != owner)
		rv = -ENODEV;
	else if (lease->quiescing || lease->closing)
		rv = -ESHUTDOWN;
	else {
		atomic_inc(&lease->outstanding);
		rv = 0;
	}
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	return rv;
}

void k7dma_compat_io_put(struct k7dma_compat_dev *dev, int legacy_engine,
			 void *owner)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	unsigned long flags;
	int left;

	if (!dev || !owner ||
	    k7dma_compat_map_engine(legacy_engine, &dir, &channel))
		return;
	lease = k7dma_lease_for(dev, legacy_engine);
	if (!lease)
		return;
	spin_lock_irqsave(&dev->lease_lock, flags);
	if (WARN_ON(lease->owner != owner || atomic_read(&lease->outstanding) <= 0)) {
		spin_unlock_irqrestore(&dev->lease_lock, flags);
		return;
	}
	left = atomic_dec_return(&lease->outstanding);
	/* Wake while holding lease_lock so detach can synchronize before free. */
	if (!left)
		wake_up_all(&lease->idle_wq);
	spin_unlock_irqrestore(&dev->lease_lock, flags);
}

int k7dma_compat_begin_unregister(struct k7dma_compat_dev *dev,
				  int legacy_engine, void *owner)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	unsigned long flags;
	int rv;

	if (!dev || !owner)
		return -EINVAL;
	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;
	lease = k7dma_lease_for(dev, legacy_engine);
	if (!lease)
		return -EINVAL;
	spin_lock_irqsave(&dev->lease_lock, flags);
	if (!lease->leased || lease->owner != owner)
		rv = -EPERM;
	else {
		lease->closing = true;
		rv = 0;
	}
	spin_unlock_irqrestore(&dev->lease_lock, flags);
	return rv;
}

int k7dma_compat_wait_idle(struct k7dma_compat_dev *dev, int legacy_engine,
			   unsigned long timeout_jiffies)
{
	enum k7dma_direction dir;
	unsigned int channel;
	struct k7dma_channel_lease *lease;
	int rv;

	if (!dev)
		return -EINVAL;
	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;
	lease = k7dma_lease_for(dev, legacy_engine);
	if (!lease)
		return -EINVAL;
	if (!wait_event_timeout(lease->idle_wq,
				atomic_read(&lease->outstanding) == 0,
				timeout_jiffies))
		return -ETIMEDOUT;
	return 0;
}

/*
 * One compatibility request owns the XDMA callback state until the completion
 * worker has reaped the libxdma request. The XDMA callback itself executes
 * under engine->lock, so it may only record status and queue work.
 */
struct k7dma_compat_request {
	struct work_struct completion_work;
	struct xdma_io_cb xdma_cb;
	struct k7dma_compat_dev *dev;
	struct sg_table *sgt;
	void *owner;
	int legacy_engine;
	unsigned int channel;
	bool write;
	bool dma_mapped;
	u64 ep_addr;
	int xdma_status;
	size_t expected_len;
	atomic_t callback_seen;
	k7dma_compat_complete_fn complete;
	void *cookie;
};

static void k7dma_compat_completion_work(struct work_struct *work)
{
	struct k7dma_compat_request *req = container_of(work,
			struct k7dma_compat_request, completion_work);
	k7dma_compat_complete_fn complete = req->complete;
	void *cookie = req->cookie;
	struct xdma_engine *engine = req->write ?
		&req->dev->xdev->engine_h2c[req->channel] :
		&req->dev->xdev->engine_c2h[req->channel];
	unsigned long flags;
	ssize_t result;

	/*
	 * This is the only path that reaps the request and unmaps its SG table.
	 * libxdma's own completion helper updates engine descriptor accounting
	 * without taking engine->lock; its in-tree caller runs under that lock.
	 * Mirror that serialization here (including its abort/error handling).
	 */
	spin_lock_irqsave(&engine->lock, flags);
	result = xdma_xfer_completion(&req->xdma_cb, req->dev->xdev,
				      req->channel, req->write, req->ep_addr,
				      req->sgt, req->dma_mapped, 0);
	spin_unlock_irqrestore(&engine->lock, flags);
	/*
	 * A packet is atomic at this API boundary: any XDMA error or short
	 * transfer is a failed packet, even if libxdma reports partial bytes.
	 */
	if (req->xdma_status < 0)
		result = req->xdma_status;
	else if (result >= 0 && result != req->expected_len)
		result = -EIO;

	/*
	 * Keep the lease outstanding through the client callback. Unregister
	 * waits for this count, so it cannot free the legacy handle or client
	 * private data while UserPutPkt is still executing.
	 */
	{
		struct k7dma_compat_dev *dev = req->dev;
		int legacy_engine = req->legacy_engine;
		void *owner = req->owner;

		kfree(req);
		complete(cookie, result);
		k7dma_compat_io_put(dev, legacy_engine, owner);
	}
}

static void k7dma_compat_xdma_done(unsigned long cb_hndl, int err)
{
	struct xdma_io_cb *xdma_cb = (struct xdma_io_cb *)cb_hndl;
	struct k7dma_compat_request *req = container_of(xdma_cb,
			struct k7dma_compat_request, xdma_cb);

	/* This callback can run while libxdma holds the engine spinlock. */
	if (WARN_ON_ONCE(atomic_xchg(&req->callback_seen, 1)))
		return;
	req->xdma_status = err;
	if (WARN_ON_ONCE(!schedule_work(&req->completion_work)))
		pr_err("K7 compat: completion work already queued for request %p\\n", req);
}

int k7dma_compat_submit_sg(struct k7dma_compat_dev *dev, int legacy_engine,
			   void *owner, u64 ep_addr, struct sg_table *sgt,
			   bool dma_mapped,
			   k7dma_compat_complete_fn complete, void *cookie)
{
	struct k7dma_compat_request *req;
	enum k7dma_direction dir;
	struct xdma_engine *engine;
	struct scatterlist *sg;
	unsigned int channel, desc_count = 0;
	size_t total_len = 0;
	int i, rv;

	if (!dev || !owner || !sgt || !sgt->sgl || !sgt->orig_nents ||
	    !complete)
		return -EINVAL;

	rv = k7dma_compat_map_engine(legacy_engine, &dir, &channel);
	if (rv)
		return rv;

	/*
	 * AXI-Stream packet framing: transfer_init() sets XDMA_DESC_EOP on
	 * the final descriptor of EACH libxdma transfer. Keep one packet in
	 * one transfer, rather than allowing this request to span the two
	 * internal transfer slots (which could create an unintended TLAST).
	 */
	engine = dir == K7DMA_DIR_H2C ?
		&dev->xdev->engine_h2c[channel] :
		&dev->xdev->engine_c2h[channel];
	if (!engine->desc_max || !desc_blen_max)
		return -EINVAL;
	/* Count the software descriptors conservatively before DMA mapping. */
	for_each_sg(sgt->sgl, sg, sgt->orig_nents, i) {
		desc_count += DIV_ROUND_UP(sg->length, desc_blen_max);
		if (desc_count > engine->desc_max)
			return -E2BIG;
		if (check_add_overflow(total_len, (size_t)sg->length,
				       &total_len))
			return -EOVERFLOW;
	}
	if (dma_mapped && !sgt->nents)
		return -EINVAL;

	rv = k7dma_compat_io_get(dev, legacy_engine, owner);
	if (rv)
		return rv;

	req = kzalloc(sizeof(*req), GFP_KERNEL);
	if (!req) {
		k7dma_compat_io_put(dev, legacy_engine, owner);
		return -ENOMEM;
	}

	INIT_WORK(&req->completion_work, k7dma_compat_completion_work);
	req->dev = dev;
	req->sgt = sgt;
	req->expected_len = total_len;
	req->owner = owner;
	req->legacy_engine = legacy_engine;
	req->channel = channel;
	req->write = dir == K7DMA_DIR_H2C;
	req->dma_mapped = dma_mapped;
	req->ep_addr = ep_addr;
	req->complete = complete;
	req->cookie = cookie;
	atomic_set(&req->callback_seen, 0);
	req->xdma_cb.io_done = k7dma_compat_xdma_done;

	/*
	 * libxdma returns -EIOCBQUEUED once ownership has moved to the engine.
	 * Every other result is a synchronous submit failure; the caller keeps
	 * ownership of sgt and its buffers and no completion callback is issued.
	 */
	rv = xdma_xfer_submit_nowait(&req->xdma_cb, dev->xdev, channel,
				     req->write, ep_addr, sgt, dma_mapped, 0);
	if (rv != -EIOCBQUEUED) {
		k7dma_compat_io_put(dev, legacy_engine, owner);
		kfree(req);
		return rv;
	}

	return 0;
}
