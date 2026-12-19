# K7 NWL-to-XDMA migration — Stage 4C working increment

This package advances Stage 4C using the supplied K7 driver, supplied XDMA
Linux driver source, and uploaded current XDMA XCI.

## What changed

- TX0/TX1 now map provisionally to physical H2C0.
- RX0/RX1 now map provisionally to physical C2H0.
- Leases remain separate per legacy logical engine ID.
- Attach now accepts one physical H2C and one physical C2H engine.
- Stream SG requests are constrained to one libxdma transfer so the per-transfer
  EOP descriptor does not unintentionally split one packet into multiple TLASTs.
- Current MM XCI and Stage 4C hardware assumptions are included.

## Verification

The full XDMA kernel module, including `k7compat/xdma_compat_skb.o`, compiled and linked against the available Debian 6.12.107 kernel headers. Existing upstream empty-body warnings remain. No module load, FPGA build, hardware DMA, stream framing, path routing, or hardware test was performed. See `docs/build_verification.md` and `verification/stage4c3_build_6.12.107.log`.

## Important limitations

This is not full Stage 4C completion. The actual `PktBuf` facade, Ethernet TX,
raw-data TX, C2H RX buffer posting/replenishment, callback ownership mapping,
client integration and safe teardown remain unfinished.

Most importantly, one H2C/C2H stream pair cannot by software alone preserve
separate FPGA path-0/path-1 routing. The replacement FPGA RTL must provide an
explicit mux/demux or packet-path identifier. If it cannot, use two H2C and two
C2H channels instead.

The included XCI is the uploaded existing Memory-Mapped configuration. It has
not been converted to AXI-Stream; do not treat it as the final Stream XCI.


## Stage 4C.3 increment — Ethernet skb SG adapter

Added `k7compat/xdma_compat_skb.c` and the internal
`k7dma_compat_submit_skb()` API. The adapter builds one SG table from the skb
linear head plus page fragments and submits exactly one packet-scoped H2C
request. It does not use `page_address()` for skb page fragments and does not
split one skb across multiple XDMA requests. The SG table is retained until
the compatibility completion worker has reaped the XDMA request; the caller's
completion callback then receives the original cookie and result.

Integration remains pending in the legacy Ethernet driver's `xenet_Send_internal()`.
The caller must treat a zero return as accepted ownership transfer and retain
the skb on any synchronous error. The completion callback must perform the
legacy TX accounting/freeing policy. The full XDMA module, including this adapter, compiled and linked against Debian Linux 6.12.107 headers. This is compile/link verification only; no module load or hardware test was performed. The legacy Ethernet driver registration/handle bridge remains unfinished.
