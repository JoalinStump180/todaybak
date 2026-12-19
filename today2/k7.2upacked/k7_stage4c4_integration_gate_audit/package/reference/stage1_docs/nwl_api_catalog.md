# NWL DMA API Catalog

## 1. Architecture boundary

The application-facing contract is declared in `include/xdma_user.h`; implementation is primarily in `xdma/xdma_user.c`. Hardware engine discovery, descriptor processing, completion handling, and polling/interrupt machinery live in `xdma/xdma.c`, `xdma/xdma_base.c`, and `xdma/xdma_bdring.*`.

The `xdma` name is historical/project-local. This code uses the K7 TRD's NWL DMA register model, engine numbering, and descriptor format. It is not source-compatible with AMD/Xilinx's later XDMA driver merely because both trees use the name XDMA.

## 2. Public functions declared in `include/xdma_user.h`

| Function | Purpose and observed contract | Main callers |
|---|---|---|
| `DmaRegister(engine, bar, UserPtrs*, pktsize)` | Claims one hardware engine, copies callback table/private data, invokes `UserInit(BAR virtual base, privData)`, initializes descriptor resources, starts engine, returns opaque `Dma_Engine*` handle. `NULL` indicates failure. | rawdata TX/RX module init; Ethernet TX/RX init |
| `DmaUnregister(handle)` | Marks engine unregistering, resets it, frees descriptor resources and returns outstanding buffers via `UserPutPkt` with unused indication where applicable, then releases engine. | rawdata cleanup; Ethernet device teardown |
| `DmaSendPkt(handle, PktBuf*, count)` | Queues ordinary kernel-virtual-address packet buffers for host-to-card TX (`PCI_DMA_TODEVICE`); used by Ethernet. Returns number accepted (zero on failure/no capacity). | `xxgbeth0/1:xgadapter.c` |
| `DmaSendPages_Tx(handle, PktBuf**, count)` | Queues pinned user pages for TX, using `pci_map_page(...PCI_DMA_TODEVICE)` and retaining page references until completion. Returns count accepted or `-1` on errors. | `xrawdata0/1:sguser.c` |
| `DmaSendPages(handle, PktBuf**, count)` | Queues pinned pages for card-to-host RX, using `pci_map_page(...PCI_DMA_FROMDEVICE)`. Despite the name, this is the raw-data receive submission path. | `xrawdata0/1:sguser.c` |
| `DmaBaseAddress(bar)` | Returns mapped BAR virtual base after validating driver state/BAR. | No active caller found; Ethernet has a commented-out call |
| `DmaMac_WriteReg(offset, data)` / `DmaMac_ReadReg(offset)` | 32-bit register access against BAR0 base; Ethernet MAC driver uses these for MAC/AFC registers. | `xxgbeth0/1:xxgethernet.c` |
| `Dma_get_ringparam(handle, ethtool_ringparam*)` | Reports ring descriptor counts/free counts for TX or RX. | `xxgbeth0/1:xgadapter.c` ethtool path |
| `DmaFifoEmptyWait(handleId, direction)` | Optional `#ifdef FIFO_EMPTY_CHECK` status-register polling helper with timeout; rawdata teardown calls it only when compiled in. | `xrawdata0/1:sguser.c` conditionally |

## 3. `PktBuf` data contract

Declared in `include/xdma_user.h`:

- `pktBuf`: CPU virtual address or `struct page*` cast, depending on API path.
- `bufInfo`: opaque per-buffer cookie returned to the application unchanged (for Ethernet, normally the `sk_buff*`; for raw-data, a user-buffer address).
- `size`: byte count for this descriptor fragment; on RX completion it is replaced with actual received length from descriptor status.
- `flags`: packet-boundary and completion/unused flags.
- `userInfo`: application metadata copied into descriptor user-data; Ethernet stores total skb length.
- `pageAddr`: page reference retained by raw-data page-based paths and released on completion.
- `pageOffset`: byte offset into first user page; used by TX page mapping.

Flags include `PKT_SOP`, `PKT_EOP`, `PKT_ALL`, `PKT_UNUSED` (plus error/status flags). `PKT_ALL` is not simply another packet-boundary marker: it tells the DMA queueing code that all fragments of a packet must be accepted together. The implementation can roll back trailing partial fragments when this guarantee cannot be met.

## 4. `UserPtrs` callback contract

| Callback | Direction | Observed behavior |
|---|---|---|
| `UserInit(barbase, privData)` | DMA → application | Called synchronously inside `DmaRegister`, before handle return. Must tolerate first/second-engine staged initialization. |
| `UserGetPkt(handle, array, size, count, privData)` | DMA → application | Supplies buffers for DMA RX ring replenishment. Ethernet allocates `sk_buff`s here. Raw-data has a `USE_LATER` implementation that returns zero; its user read path submits pinned pages directly instead. |
| `UserPutPkt(handle, array, count, privData)` | DMA → application | Returns completed TX or RX buffers; also used for unused buffers during teardown/failure cleanup. Ethernet frees TX skb or hands RX skb to network stack. Raw-data queues completed user-buffer segments and releases pinned pages. |
| `UserSetState` / `UserGetState` | DMA/test-control → application | Used by base-driver test/performance controls; app-specific implementation updates or reports test/link state. |
| `UserRemove` | DMA → application | Declared/documented, but header explicitly notes it is not invoked in this v1.00 implementation. |
| `UserIntr` | DMA → application | Declared/documented, but header explicitly notes it is not invoked in this v1.00 implementation. |
| PM callbacks | DMA → application | Optional under `PM_SUPPORT`; Ethernet assigns suspend/resume handlers. |

The DMA driver copies the `UserPtrs` structure into its per-engine state. `privData` is the per-registration context and distinguishes separate registrations (raw-data uses distinct constants; Ethernet passes its `net_device*`).

## 5. Lower-level descriptor-ring API

`xdma/xdma_bdring.h/.c` implements the software ring lifecycle:

1. `Dma_BdRingCreate` — initialize a circular BD ring over DMA-coherent descriptor memory.
2. `Dma_BdRingAlloc` — reserve descriptors for software preparation.
3. `Dma_BdRingToHw` — publish prepared descriptors to hardware.
4. `Dma_BdRingFromHw` — retrieve completed descriptors.
5. `Dma_BdRingFree` — recycle completed descriptors.
6. `Dma_BdRingUnAlloc` — roll back descriptors that were allocated but not submitted.
7. `Dma_BdRingForceFromHw` — force reclaim during shutdown/reset.
8. `Dma_BdRingStart` / `Dma_Reset` — start/reset the channel.

Descriptor fields are manipulated through `Dma_mBd*` macros: buffer DMA address, control length, status length, ID/cookie, control flags, status flags, user data, and page pointer. This descriptor layout and the `Dma_BdRing*` state machine are private implementation details, not the upper driver's public API, but the completion path depends on them.

## 6. Driver module composition

The build files show the common DMA module is assembled from `xdma.o`, `xdma_base.o`, `xdma_bdring.o`, and `xdma_user.o` (module target `xdma_k7`). `xrawdata0/1` each build from `sguser.o`; `xxgbeth0/1` each build from `xbasic_types.o`, `xxgethernet.o`, `xxgethernet_control.o`, and `xgadapter.o`.
