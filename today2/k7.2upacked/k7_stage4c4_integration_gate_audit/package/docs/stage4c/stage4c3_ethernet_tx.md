# Stage 4C.3 — Ethernet skb translation increment

## Implemented in this increment

- Added `k7dma_compat_submit_skb()` as a packet-level adapter.
- Builds a single scatterlist from `skb_headlen()` and non-empty skb page fragments.
- Represents page fragments with `skb_frag_page()`, `skb_frag_size()`, and `skb_frag_off()`.
- Submits one SG request for the complete skb, with H2C endpoint address zero.
- Uses `dma_mapped=false`, leaving DMA map/unmap to libxdma.
- Retains the SG table until the compatibility completion worker has reaped the XDMA request.
- Returns synchronous failures without invoking the completion callback.

## Required caller contract

- Call only for an skb whose ownership can be transferred on successful submission.
- A return value of zero means accepted; the completion callback is responsible for legacy TX completion/accounting and skb release.
- A non-zero return means not accepted; caller retains skb ownership.
- Do not call `DmaSendPkt()` in fragment batches for this path.
- Pass the correct logical engine ID (TX0 or TX1); the compatibility layer maintains separate logical leases.

## Not yet completed

The legacy `xenet_Send_internal()` call site is not modified in this increment. It must be integrated with the net-device TX queue's stop/wake and error/retry behavior. The exact callback/cookie bridge must be checked against the actual NWL registration contract before replacing `myTxPutPkt()`.

## Verification status (updated 2026-12-12)

The adapter source is included in the XDMA composite module through the existing `Makefile` object list (`k7compat/xdma_compat_skb.o`). A clean rebuild against Debian Linux 6.12.107 headers compiled both `xdma_compat_core.c` and `xdma_compat_skb.c`, linked `xdma.o`, passed MODPOST, and produced `xdma.ko`. This resolves the earlier source-only wording.

Not module-loaded or hardware-tested. This build does not establish AXI-Stream packet framing, endpoint routing, or operation with the currently supplied AXI Memory-Mapped XCI.
