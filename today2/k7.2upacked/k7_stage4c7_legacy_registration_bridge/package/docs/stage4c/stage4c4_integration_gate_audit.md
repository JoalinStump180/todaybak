# Stage 4C.4 — NWL client bridge integration gate audit

Date: 2026-12-12

## Work completed in this audit

1. Rebuilt the current XDMA composite module against Debian Linux 6.12.107 kernel headers.
2. Confirmed that the build compiles both `k7compat/xdma_compat_core.c` and `k7compat/xdma_compat_skb.c`, links `xdma.o`, passes MODPOST, and emits `xdma.ko`.
3. Reconciled the earlier Stage4C.3 document discrepancy: its previous “source addition only / not compiled” statement was stale. The module build does compile and link the skb adapter.
4. Inspected the legacy NWL registration contract and the Ethernet TX call path.
5. Rechecked the actual supplied XCI parameter `xdma_axi_intf_mm`, which is `AXI_Memory_Mapped`.

## Confirmed legacy API requirements

The legacy client calls `DmaRegister(engine, bar, &UserPtrs, pktsize)`. The old implementation:

- validates the requested engine and BAR against a global DMA device;
- copies the `UserPtrs` callback table into the engine state;
- sets `versionReg` to BAR0 + `0x9000`;
- invokes `UserInit(barbase, privData)` before returning the engine handle;
- returns an engine-specific handle consumed by `DmaSendPkt()` and `DmaUnregister()`.

The Ethernet client registers TX and RX independently (legacy IDs TX0/RX0 or TX1/RX1). Therefore a TX-only bridge is not sufficient to initialize the existing Ethernet client unchanged: RX registration and the expected lifecycle callbacks must also be considered.

## Integration blockers before changing `xgadapter.c`

### 1. Interface-mode mismatch — blocking

The supplied XCI explicitly configures `xdma_axi_intf_mm=AXI_Memory_Mapped`. The current skb adapter submits H2C requests with endpoint address zero and models one skb as one packet-scoped request. That contract is not valid evidence of a working Ethernet stream path on the supplied MM configuration. The hardware project must first be converted/regenerated as AXI-Stream, or the software design must be redefined for the MM endpoint address map.

### 2. No NWL public registration/handle facade — blocking

The current `k7dma_compat_dev` is attached privately to `struct xdma_pci_dev`; no exported `DmaRegister`/`DmaUnregister`-compatible facade currently creates a legacy client handle or exposes the compatibility device to `xxgbeth0`/`xxgbeth1`.

### 3. RX client contract is not implemented — blocking for unchanged Ethernet initialization

The Ethernet driver registers both TX and RX and expects `UserGetPkt`/`UserPutPkt` ownership callbacks. A TX skb adapter alone cannot satisfy that initialization contract. RX buffer posting, completion, replenishment, and teardown must be designed before enabling the existing netdev.

### 4. Path routing remains unresolved

The compatibility map allows TX0/TX1 to lease distinct logical queues while both map to H2C0; RX0/RX1 similarly map to C2H0. This is software lease isolation, not hardware stream demultiplexing. The FPGA must provide path routing, or the IP must expose enough physical channels to preserve both paths.

### 5. Teardown contract must precede client exposure

`k7dma_compat_detach()` currently warns about active leases/requests but still frees the compatibility object. Once external client handles or in-flight requests are enabled, that behavior can become a use-after-free. A client unregister and device-removal drain/reset contract must be implemented before exposing the bridge.

## Decision

Do not patch `xenet_Send_internal()` to call `k7dma_compat_submit_skb()` yet. Doing so would create a superficially integrated TX call site without a valid legacy handle bridge, RX registration path, confirmed stream hardware, or safe unregister/device-removal semantics.

## Next implementation order

1. Resolve and regenerate the FPGA XDMA IP as AXI-Stream; record channel counts, stream widths, TLAST/TKEEP/TUSER, clocks, resets, and path-routing design from the regenerated XCI/RTL.
2. Implement a public client-registration object/handle in the XDMA module, keyed to the owning `xpdev` rather than introducing a second PCI driver. Define the multi-device selection rule explicitly; the legacy `DmaRegister(engine, bar, ...)` signature has no PCI-device argument.
3. Implement client unregister and teardown draining before enabling callbacks.
4. Implement RX posting/completion/replenishment and legacy `PktBuf` ownership translation.
5. Integrate Ethernet TX through the skb adapter, preserving the `myTxPutPkt()` skb-free and `tx_pkts` accounting contract.
6. Build both XDMA and Ethernet modules, inspect exported/imported symbols, then proceed to module-load and hardware tests.

## Verification boundary

The kernel-module compile/link is verified. No module insertion, PCI probe, FPGA regeneration, AXI-Stream transaction, Ethernet packet, interrupt, RX/TX completion, or hardware routing test is claimed.
