# Stage 6.6 — TX descriptor/layout hardening

## Scope

This change addresses the two concrete TX layout defects identified in Stage 6.5:

1. A valid skb with no linear head is now representable. Descriptor zero is the first non-empty page fragment and carries the skb ownership token (`bufInfo`), SOP, and the packet's total length metadata. The descriptor count remains `nr_frags + !!skb_headlen(skb)`.
2. Page fragments are described as `pageAddr` + `pageOffset` + `size` using `skb_frag_page()` and `skb_frag_off()`. The Ethernet adapter no longer calls `skb_frag_address()`, which could assume a permanent CPU mapping for high-memory pages.

The K7 `DmaSendPkt()` validation was updated to accept either a linear buffer (`pktBuf`) or a page-backed fragment (`pageAddr`), but not both. It still verifies the first-descriptor skb ownership token, SOP/EOP, descriptor count, nonzero lengths, no duplicate ownership tokens, overflow-safe total length, and equality with `skb->len`.

Both `xxgbeth0` and `xxgbeth1` received the same TX descriptor construction logic. Existing one-skb/one-XDMA-request completion ownership remains unchanged.

## Backpressure semantics

The ndo path continues to return `NETDEV_TX_BUSY` when synchronous submission fails. In that case it does not free or otherwise consume the skb, and rolls back the outstanding TX count. The queue is intentionally not stopped on a failed submission because no accepted request exists whose completion could wake it. Successful requests still release one queue slot in `myTxPutPkt()` and wake a stopped queue.

This preserves the Linux ownership contract, but a more granular retry/drop policy based on specific XDMA error codes remains a follow-up. The current legacy `DmaSendPkt()` API exposes integer errors; this patch does not invent a queue-capacity signal.

## Static verification performed

- Both port implementations contain the same descriptor construction block.
- No executable `skb_frag_address()` use remains in either port's TX path.
- The empty-linear-head rejection was removed.
- `DmaSendPkt()` accepts page-backed descriptors and retains the total-length and descriptor-count checks.
- TX completion still receives descriptor zero's `bufInfo` and frees the skb exactly once.
- ZIP integrity check passed.

## Not verified

- Kernel module compilation (no matching kernel build tree was available during this task).
- Sparse/smatch, KASAN, DMA API debugging, or lockdep.
- FPGA hardware TX traffic, high-memory fragment behavior under load, or recovery under descriptor exhaustion.

This is a source-level hardening step, not a claim that the NIC is operational on hardware.
