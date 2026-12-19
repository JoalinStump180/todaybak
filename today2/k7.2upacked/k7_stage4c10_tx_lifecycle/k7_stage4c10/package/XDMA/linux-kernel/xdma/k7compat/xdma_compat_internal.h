/* SPDX-License-Identifier: GPL-2.0 */
#ifndef K7_XDMA_COMPAT_INTERNAL_H
#define K7_XDMA_COMPAT_INTERNAL_H
#include <linux/types.h>
#include <linux/pci.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/atomic.h>
#include <linux/wait.h>
#include <linux/list.h>
#include <linux/workqueue.h>
#include <linux/scatterlist.h>
#include "../libxdma.h"
#include "../../include/libxdma_api.h"

struct xdma_dev;
struct k7dma_compat_dev;

/* Called from process context after the XDMA request has been reaped. */
typedef void (*k7dma_compat_complete_fn)(void *cookie, ssize_t result);

enum k7dma_legacy_engine {
	K7DMA_ENGINE_TX0 = 0,
	K7DMA_ENGINE_TX1 = 1,
	K7DMA_ENGINE_RX0 = 32,
	K7DMA_ENGINE_RX1 = 33,
};

enum k7dma_direction { K7DMA_DIR_H2C, K7DMA_DIR_C2H };

struct k7dma_channel_lease {
	void *owner;
	bool leased;
	bool quiescing;
	bool closing;
	atomic_t outstanding;
	wait_queue_head_t idle_wq;
};

struct k7dma_compat_dev {
	struct list_head registry_node;
	wait_queue_head_t clients_wq;
	struct pci_dev *pdev;
	struct xdma_dev *xdev;
	int h2c_count;
	int c2h_count;
	struct mutex lifecycle_lock;
	spinlock_t lease_lock;
	struct k7dma_channel_lease h2c[2];
	struct k7dma_channel_lease c2h[2];
	bool online;
};

int k7dma_compat_attach(struct pci_dev *pdev, struct xdma_dev *xdev,
			int h2c_count, int c2h_count,
			struct k7dma_compat_dev **out);
void k7dma_compat_detach(struct k7dma_compat_dev *dev);
/* Claim an engine only when exactly one XDMA device is registered. */
int k7dma_compat_claim_unique(int legacy_engine, void *owner,
			      struct k7dma_compat_dev **out);
void __iomem *k7dma_compat_bar(struct k7dma_compat_dev *dev, unsigned int bar);
int k7dma_compat_map_engine(int legacy_engine, enum k7dma_direction *dir,
			    unsigned int *channel);
int k7dma_compat_claim(struct k7dma_compat_dev *dev, int legacy_engine,
		       void *owner);
int k7dma_compat_release(struct k7dma_compat_dev *dev, int legacy_engine,
			 void *owner);
/* Pin a leased channel while a request/callback context is alive. */
int k7dma_compat_io_get(struct k7dma_compat_dev *dev, int legacy_engine,
			void *owner);
void k7dma_compat_io_put(struct k7dma_compat_dev *dev, int legacy_engine,
			 void *owner);
/* Prevent new submissions, then wait for all request contexts to drain. */
int k7dma_compat_begin_unregister(struct k7dma_compat_dev *dev,
				  int legacy_engine, void *owner);
int k7dma_compat_wait_idle(struct k7dma_compat_dev *dev, int legacy_engine,
			   unsigned long timeout_jiffies);

/*
 * Submit one SG request on a claimed legacy logical channel. In AXI-Stream
 * mode this API is packet-scoped: one request must represent exactly one
 * packet, and must fit in one libxdma transfer (orig_nents <= engine->desc_max)
 * so the driver's per-transfer XDMA_DESC_EOP does not introduce an extra TLAST.
 * For H2C, pass ep_addr=0. On success, the caller retains ownership of the SG
 * table and backing buffers until complete(cookie, result). dma_mapped=false
 * asks libxdma to map/unmap the SG table; true requires a valid pre-mapped table.
 * A synchronous error is returned directly and does not invoke complete().
 */
int k7dma_compat_submit_sg(struct k7dma_compat_dev *dev, int legacy_engine,
			   void *owner, u64 ep_addr, struct sg_table *sgt,
			   bool dma_mapped,
			   k7dma_compat_complete_fn complete, void *cookie);


/*
 * Ethernet TX adapter: one skb is one packet-scoped H2C request.
 * On successful submission, skb ownership remains with the caller's
 * completion callback; on synchronous failure the caller retains it.
 */
struct sk_buff;
int k7dma_compat_submit_skb(struct k7dma_compat_dev *dev, int legacy_engine,
                            void *owner, struct sk_buff *skb,
                            k7dma_compat_complete_fn complete, void *cookie);

#endif
