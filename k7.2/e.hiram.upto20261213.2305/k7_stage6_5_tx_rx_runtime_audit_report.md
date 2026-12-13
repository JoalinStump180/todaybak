# Stage 6.5 — TX/RX runtime and network-stack integration audit

**Result: audit complete; integration is not yet runtime-ready.** This step is an audit only; it does not silently change driver behavior. The two port implementations are structurally aligned, but several correctness gaps remain before live traffic testing.

## Path traced

**TX:** Linux `ndo_start_xmit` (`xenet_Send`) → `xenet_Send_internal` → legacy `DmaSendPkt` → `k7dma_compat_submit_skb` → packet-scoped SG table → XDMA request → completion worker/reap/unmap → `myTxPutPkt` → skb release and queue wake. The compatibility layer preserves one skb as one XDMA request and checks for a complete-length transfer before reporting success.

**RX:** `DmaRegister` installs `myRxGetPkt`/`myRxPutPkt` → RX callback allocates skb buffers → XDMA completion returns packet metadata → `myRxPutPkt` validates length, builds Ethernet protocol metadata, and calls `netif_rx`.

## Findings requiring fixes

### 1. [High] TX cannot handle an skb with an empty linear head

`xenet_Send_internal` explicitly rejects `!skb_headlen(skb)`, stops the netdev queue, and returns `NETDEV_TX_BUSY`. The compatibility SG builder itself can represent page-only skb data, but the legacy descriptor contract currently assumes descriptor zero carries the skb token and that every descriptor has a non-null `pktBuf`. The netdev path and bridge therefore do not yet support all legal skb layouts. The queue-stop branch also has no matching completion to wake it, so this can strand TX indefinitely.

**Required correction:** make the legacy packet descriptor contract represent a page-only skb safely (or make the ndo path linearize/copy it), and define an explicit retry/recovery path for synchronous submission failure. Do not use a virtual address for highmem page fragments.

### 2. [High] Page-fragment virtual-address assumption

The Ethernet TX builder fills fragment descriptors with `skb_frag_address(f)`, while the XDMA SG builder correctly maps fragments from `skb_frag_page()` plus `skb_frag_off()`. The compatibility bridge nevertheless rejects a descriptor if `pktBuf` is null, even though the SG builder does not consume that fragment virtual address. This creates an unnecessary dependency on a CPU virtual mapping and can reject highmem/non-linearly mapped fragments.

**Required correction:** make the descriptor validation depend on fragment size and skb layout, not a dereferenceable fragment virtual address; continue mapping page fragments through the backing page and offset.

### 3. [High] RX delivery is not gated by interface running state

`myRxPutPkt` decides to deliver based on `DriverState == READY` (plus the suspend exception), but does not check `netif_running(ndev)` or `netif_device_present(ndev)`. A completion already in flight while the interface is administratively down can still be injected through `netif_rx`.

**Required correction:** drop/recycle completed RX skbs while the netdev is down or detached, while preserving exactly-once buffer release and the intended suspend/resume behavior.

### 4. [High] `NETDEV_TX_BUSY` retry/queue contract needs a deterministic policy

On a synchronous `DmaSendPkt` failure, `xenet_Send_internal` returns failure and `xenet_Send` maps it to `NETDEV_TX_BUSY`; it deliberately does not stop the queue because no completion callback will arrive. Conversely, the empty-head branch does stop the queue and has no completion to wake it. Both paths need a defined backpressure/retry policy. A transient allocation/resource failure must not cause a busy-loop, and must not leave a stopped queue without a recovery event.

**Required correction:** classify retryable resource pressure separately from permanent packet/layout errors; pair queue stop with a guaranteed wake/retry mechanism, or return a non-BUSY drop result after consuming and accounting for an unrecoverable skb.

## Additional observations

- Both Ethernet ports have byte-identical TX/RX completion callback regions, and both TX paths call the same packet-scoped `DmaSendPkt` bridge.
- The bridge creates one SG table from the skb head and page fragments; it uses `sg_set_page` for page fragments rather than `page_address`, and delegates DMA mapping/unmapping to libxdma.
- Completion processing reaps/unmaps before invoking the client callback, and converts short transfers into `-EIO`. This is the correct shape for packet-scoped ownership.
- RX allocates buffers with `GFP_ATOMIC`, aligns the data pointer, validates returned length against skb tailroom, and calls `eth_type_trans` before `netif_rx`.
- RX/TX packet counters are updated from callback/submission paths without an evident common lock or atomic type. Treat these counters as approximate telemetry until concurrency semantics are reviewed; do not use them as synchronization primitives.
- TX `tx_packets`/`tx_bytes` are incremented when XDMA accepts the request, not when successful completion is confirmed. Completion errors increment `tx_errors`, so the standard success counters can include failed transmissions. Consider moving successful packet/byte accounting to successful completion and retaining separate submitted/in-flight counters.
- `xenet_close` stops the software queue and MAC, but leaves DMA registrations alive. That can be a valid design if callbacks safely recycle/drop buffers while down; the current RX state gate does not fully enforce that.

## Static verification

- PASS — both ports TX/RX completion routines byte-identical
- PASS — TX ndo_start_xmit delegates to DmaSendPkt
- PASS — compat bridge builds packet SG from skb pages
- PASS — completion validates full transfer length
- PASS — TX accepted skb callback frees skb
- PASS — RX callback currently gates delivery only on DriverState READY
- PASS — RX callback does not check netif_running
- PASS — TX rejects empty linear head
- PASS — legacy DmaSendPkt requires non-null pktBuf on every descriptor
- PASS — TX builder uses skb_frag_address for page fragments
- PASS — netdev close stops MAC and TX queue
- PASS — RX buffers allocated through GFP_ATOMIC

## Not verified

No kernel build was run and no FPGA/PCIe traffic test was run in this audit. In particular, actual XDMA channel direction, interrupt/completion behavior, RX buffer reposting cadence, link negotiation, checksum/offload behavior, MTU/jumbo operation, packet loss under load, and unload under active traffic remain unverified.

## Recommended next step

**Stage 6.6 — TX descriptor/layout and backpressure hardening.** Fix the page-only/highmem skb contract and define deterministic `NETDEV_TX_BUSY` handling first. Then Stage 6.7 can harden RX-down-state recycling and runtime tests can begin.
