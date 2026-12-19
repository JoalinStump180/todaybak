// SPDX-License-Identifier: GPL-2.0
/*
 * K7 Ethernet skb -> packet-scoped XDMA SG adapter.
 *
 * This adapter deliberately creates exactly one SG table and one libxdma
 * request for each skb. It does not split a packet into multiple transfers.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/skbuff.h>
#include <linux/scatterlist.h>

#include "xdma_compat_internal.h"

struct k7dma_skb_request {
	struct sg_table sgt;
	struct sk_buff *skb; /* borrowed until completion; callback owns policy */
	k7dma_compat_complete_fn complete;
	void *cookie;
};

static void k7dma_skb_request_complete(void *cookie, ssize_t result)
{
	struct k7dma_skb_request *req = cookie;
	k7dma_compat_complete_fn complete = req->complete;
	void *user_cookie = req->cookie;

	/*
	 * k7dma_compat_submit_sg() has reaped libxdma and unmapped the SG
	 * table before invoking us. The skb remains valid for the caller's
	 * completion callback, which normally performs the legacy TX cleanup.
	 */
	sg_free_table(&req->sgt);
	kfree(req);
	complete(user_cookie, result);
}

/*
 * Construct an SG list from the skb linear head and page fragments.
 * sg_set_buf() is used only for the skb head; page fragments are represented
 * directly by their backing pages and offsets (no page_address() assumption).
 */
static int k7dma_skb_build_sgt(struct sk_buff *skb, struct sg_table *sgt)
{
	unsigned int nents = 0, i, idx = 0;
	struct scatterlist *sg;
	unsigned int head_len = skb_headlen(skb);

	if (head_len)
		nents++;

	for (i = 0; i < skb_shinfo(skb)->nr_frags; i++) {
		const skb_frag_t *frag = &skb_shinfo(skb)->frags[i];

		if (skb_frag_size(frag))
			nents++;
	}
	if (!nents || !skb->len)
		return -EINVAL;

	if (sg_alloc_table(sgt, nents, GFP_ATOMIC))
		return -ENOMEM;

	sg = sgt->sgl;
	if (head_len) {
		sg_set_buf(sg, skb->data, head_len);
		idx++;
		if (idx < nents)
			sg = sg_next(sg);
	}

	for (i = 0; i < skb_shinfo(skb)->nr_frags; i++) {
		const skb_frag_t *frag = &skb_shinfo(skb)->frags[i];
		unsigned int len = skb_frag_size(frag);

		if (!len)
			continue;
		sg_set_page(sg, skb_frag_page(frag), len,
			    skb_frag_off(frag));
		idx++;
		if (idx < nents)
			sg = sg_next(sg);
	}

	if (WARN_ON_ONCE(idx != nents)) {
		sg_free_table(sgt);
		return -EINVAL;
	}
	sgt->orig_nents = nents;
	return 0;
}

int k7dma_compat_submit_skb(struct k7dma_compat_dev *dev, int legacy_engine,
			    void *owner, struct sk_buff *skb,
			    k7dma_compat_complete_fn complete, void *cookie)
{
	struct k7dma_skb_request *req;
	int rv;

	if (!dev || !owner || !skb || !complete || !skb->len)
		return -EINVAL;

	req = kzalloc(sizeof(*req), GFP_ATOMIC);
	if (!req)
		return -ENOMEM;

	req->skb = skb;
	req->complete = complete;
	req->cookie = cookie;

	rv = k7dma_skb_build_sgt(skb, &req->sgt);
	if (rv) {
		kfree(req);
		return rv;
	}

	/*
	 * H2C uses ep_addr=0. dma_mapped=false delegates DMA mapping and
	 * unmapping to libxdma. The SG table and skb remain alive until
	 * k7dma_skb_request_complete() runs after request reaping.
	 */
	rv = k7dma_compat_submit_sg(dev, legacy_engine, owner, 0, &req->sgt,
				    false, k7dma_skb_request_complete, req);
	if (rv) {
		sg_free_table(&req->sgt);
		kfree(req);
		return rv;
	}

	return 0;
}
