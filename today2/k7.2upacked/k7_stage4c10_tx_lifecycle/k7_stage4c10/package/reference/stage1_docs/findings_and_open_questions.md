# Stage 1 Findings and Open Questions

## Confirmed findings

1. **The K7 `xdma` module is a custom NWL DMA driver.** Its code has NWL engine/register and BD-ring abstractions. The separately supplied `dma_ip_drivers-master.zip` contains a distinct `XDMA/linux-kernel/xdma` tree; the two implementations must not be conflated.
2. **The upper-layer contract is richer than a send/read call.** It includes registration callbacks, `PktBuf` metadata, packet-boundary flags, buffer ownership transfer, asynchronous completion, and teardown return of unused buffers.
3. **Raw-data and Ethernet use different TX submission APIs.** Raw-data uses pinned pages (`DmaSendPages_Tx`); Ethernet uses skb fragments (`DmaSendPkt`).
4. **Raw-data RX is caller-buffer-driven.** Its active `myGetRxPkt` callback returns zero; `DmaSetupReceive` pins the userspace read buffer and queues it via `DmaSendPages` on the RX engine.
5. **Ethernet RX is DMA-ring-driven.** `myRxGetPkt` allocates skbs; the DMA layer submits them, calls `myRxPutPkt` on completion, and replenishes the ring.
6. **Both TX and RX completion return through `UserPutPkt`.** This callback is part of the ownership contract, not merely a notification.
7. **The base driver supports polling and optional interrupt/tasklet modes.** `TH_BH_ISR` gates the interrupt path. Actual build flags must be checked before deciding which completion timing model is active.
8. **The same API is used by both interface instances.** rawdata0/xxgbeth0 use engines 0/32; rawdata1/xxgbeth1 use 1/33.

## Migration-critical risks / questions

### A. Engine and channel mapping
- Which exact XDMA IP configuration will replace the NWL block (H2C/C2H channel counts, stream vs memory-mapped, descriptor mode, interrupt configuration)?
- Does the new hardware preserve two independent 10G paths and the existing user-logic stream endpoints? Engine numbers 0/1/32/33 are not inherently meaningful in XDMA.

### B. Packet framing and acceptance
- How will SOP/EOP and multi-fragment packet atomicity map onto the chosen XDMA transfer model?
- Does the new API report partial acceptance, or is each transfer submitted atomically? The legacy `DmaSendPkt` and page functions have differing return conventions.
- How will receive packet boundaries and actual packet length be represented when one receive buffer can span a page or packet?

### C. Memory model
- XDMA driver API may use scatter-gather lists, `dma_map_sg`, streaming DMA mappings, or cdev interfaces. The legacy code assumes direct control of page mapping and stores page pointers in BD metadata.
- Who pins user pages and who releases them? The current raw-data code owns GUP/page references and expects completion callback to release them.
- What mapping/unmapping lengths and offsets are required? The legacy RX completion uses fixed 4 KiB unmap length; the raw RX submission maps a page with offset zero.

### D. Completion and concurrency
- Which execution context will invoke compatibility callbacks (tasklet, threaded IRQ, workqueue, polling)? Current callbacks can allocate/free skb/page resources and interact with network stack.
- How will completion cookies map back to `PktBuf` and original `skb`/user page metadata?
- How will cancellation/reset return in-flight buffers exactly once and prevent callbacks after unregister?

### E. MAC register access
- `DmaMac_ReadReg/WriteReg` access BAR0 offsets directly; these are not DMA operations. Keep this separate from transfer compatibility. Verify BAR mapping and MAC register offsets in the replacement design.

### F. Raw-data ABI / queue behavior
- `xraw_dev_read/write` expose byte-count style semantics, but their internal helpers queue page fragments and report completion via `RxDoneQ` / `TxDoneQ`. Verify blocking/wait/ioctl behavior and queue accounting in a later upper-layer preservation review.
- Validate unaligned user buffers, multi-page lengths, partial GUP success, DMA mapping failures, and page reference cleanup.

## Recommended Stage 2 output

Create a function-by-function equivalence matrix between these legacy operations and the exact installed XDMA driver's APIs, including:

- engine registration/ownership ↔ channel open/configure/close;
- TX queue submission ↔ H2C transfer submission;
- RX buffer posting ↔ C2H transfer submission or streaming receive queue;
- completion callback ↔ transfer completion/cookie reclamation;
- descriptor ring capacity/backpressure ↔ XDMA queue/descriptor capacity;
- reset/unregister ↔ cancel/drain/close semantics;
- BAR/MAC register access ↔ XDMA BAR control path (kept distinct from DMA data path).
