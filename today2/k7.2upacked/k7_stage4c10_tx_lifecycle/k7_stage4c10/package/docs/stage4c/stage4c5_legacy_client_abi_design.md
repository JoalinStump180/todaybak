# Stage 4C.5 — Legacy client ABI and registration-bridge design

Date: 2026-12-12
Status: source analysis complete; implementation deliberately gated

## Scope

This increment inspects the supplied legacy `xdma_user.h` and `xdma_user.c` to define what the new XDMA module must implement before the existing K7 Ethernet client can be connected. It does not claim an operational bridge.

## Confirmed ABI

The legacy public entry points are:

```c
void *DmaRegister(int engine, int bar, UserPtrs *uptr, int pktsize);
int DmaUnregister(void *handle);
int DmaSendPkt(void *handle, PktBuf *pkts, int numpkts);
```

`DmaRegister()` in the original implementation:

1. Requires the global driver state to be initialized.
2. Validates BAR 0–5 and checks `dmaData->engineMask` for the requested engine.
3. Selects `dmaData->Dma[engine]` and requires it to be free.
4. Copies the caller's `UserPtrs` and packet size into the engine state.
5. Writes `uptr->versionReg` to BAR0 virtual base + `0x9000`.
6. Calls `UserInit(barbase, privData)` before setting the engine to `USER_ASSIGNED`.
7. Initializes/starts the descriptor ring and returns the engine-state pointer as the opaque handle.

`DmaUnregister()` validates the engine handle/state, changes state to `UNREGISTERING`, resets the engine, frees the descriptor ring (which returns buffers), changes the state back to `INITIALIZED`, and decrements the global user count. The header documents `UserRemove` as not invoked in the v1.00 implementation, despite including the callback in `UserPtrs`.

`DmaSendPkt()` expects a TX handle and a `PktBuf[]`. It checks the engine state and rejects RX engines. It consumes packet descriptors under the global `DmaLock`; the full legacy routine also interprets SOP/EOP/PKT_ALL and maps packet buffers for DMA. This is not ABI-equivalent to simply passing the skb SG table through the new adapter.

## `PktBuf` and callback contract

`PktBuf` contains `pktBuf`, `bufInfo`, `size`, `flags`, `userInfo`, `pageAddr`, and `pageOffset`.

`UserPtrs` contains `privData`, `versionReg`, `mode`, and callbacks for initialization/removal, interrupt, RX buffer acquisition, buffer return, and state get/set (plus optional PM callbacks).

The header describes `UserGetPkt` as the RX-buffer provider and `UserPutPkt` as the return path for both TX and RX buffers. `PKT_UNUSED` is used when buffers are returned without DMA completion, e.g. teardown.

## Critical architectural consequence: device selection

The old signature has no `struct pci_dev *`, PCI BDF, device index, or XDMA instance token. Its original implementation is backed by a single global `dmaData` object. The new XDMA driver is structured around per-PCI-device `xpdev` objects.

Therefore a source-compatible implementation must explicitly choose one of these policies:

- **Compatibility v1 (recommended only if the target system has exactly one K7 XDMA device):** maintain a global registry and reject `DmaRegister()` with `-ENODEV`/NULL when zero devices are available or `-ENOTUNIQ`/NULL when more than one compatible device is present. Never silently select the first device.
- **Multi-device API v2:** add a device selector (pdev/BDF or opaque device token) to registration and update clients to use it. This is not source-compatible with the old four-argument ABI.

The implementation must not create a second PCI driver for the same device. Registration belongs in the existing `xdma_mod.c`-owned `xpdev` instance.

## Required registration object

A future handle must be a validated compatibility object, not a raw `k7dma_compat_dev *` and not an unchecked cast from arbitrary caller memory. It should contain at least:

- magic/version and `struct kref` or equivalent lifetime ownership;
- owning `xpdev`/compat device pointer;
- legacy engine ID and mapped physical direction/channel;
- copied `UserPtrs` callback table and `pktsize`;
- registration state (`INITIALIZING`, `ACTIVE`, `CLOSING`, `DEAD`);
- in-flight operation/callback accounting and a wait queue;
- serialization for submit/unregister transitions.

The object must remain valid until every request callback and every external client call has left. Device removal must prevent new registrations/submissions, drain or abort requests through libxdma's supported cancellation path, return buffers consistently, and only then release the compatibility device.

## Registration ordering and unwind

The old source calls `UserInit()` before descriptor-ring initialization and before marking the engine assigned. That ordering is observable by clients and must be preserved only if the new bridge can guarantee equivalent behavior. Otherwise the compatibility layer needs a documented ordering change and the Ethernet client must be reviewed for assumptions.

Unlike the old code's weak error unwind, the new bridge must roll back a partially initialized client: if `UserInit` or subsequent setup fails, release the logical lease, prevent callbacks after failure, and invoke only those cleanup callbacks whose initialization contract has actually begun.

## Why implementation remains gated

The currently supplied XCI has `xdma_axi_intf_mm=AXI_Memory_Mapped`. The skb adapter is packet/stream-oriented and does not define the endpoint address mapping required for the MM configuration. Also, the current compatibility layer has no complete RX post/replenish path, no public handle facade, and no client-safe device-removal drain. Implementing `DmaRegister()` alone would make a client appear registrable while its RX/TX contract remains unsatisfied.

## Next code increment

After the regenerated hardware interface is supplied and the intended number of physical H2C/C2H channels and path routing are confirmed:

1. Add the explicit device registry and selected single-device or API-v2 policy.
2. Add validated registration handles and export the legacy symbols from the XDMA module.
3. Add unregister serialization, outstanding-operation draining, and safe PCI removal ordering.
4. Implement `DmaSendPkt()` TX packet/fragment translation with exact `PktBuf` ownership semantics.
5. Implement RX posting, completion, replenishment, and `PKT_UNUSED` teardown returns.
6. Integrate and compile the Ethernet client; inspect `modpost` symbol resolution.

## Verification boundary

This is a source-derived ABI/design analysis only. No legacy bridge symbols were added, no Ethernet source was changed, and no registration, DMA, packet, interrupt, or hardware behavior is claimed.
