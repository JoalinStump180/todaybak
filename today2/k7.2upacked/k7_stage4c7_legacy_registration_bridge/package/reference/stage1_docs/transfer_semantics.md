# NWL DMA Transfer and Ownership Semantics

## 1. Engine direction and numbering

The K7 TRD uses two engine families:

- S2C (stream-to-card in the driver naming; host-to-card TX direction): engine 0 / 1, `IsRxChannel == 0`, DMA mapping direction `PCI_DMA_TODEVICE`.
- C2S (card-to-stream; card-to-host RX direction): engine 32 / 33, `IsRxChannel == 1`, DMA mapping direction `PCI_DMA_FROMDEVICE`.

For this design the application drivers select one pair per MAC/raw-data instance:

| Instance | TX engine | RX engine |
|---|---:|---:|
| rawdata0 / xxgbeth0 | 0 | 32 |
| rawdata1 / xxgbeth1 | 1 | 33 |

The actual selection is compile-time conditional in the application sources. These are NWL engine identifiers, not PCIe queue IDs that can be copied into XDMA without mapping.

## 2. Buffer lifetime / ownership

### TX

1. Application owns buffer before submission.
2. `DmaSendPkt` or `DmaSendPages_Tx` maps it for device read and creates a TX BD.
3. After successful `Dma_BdRingToHw`, the DMA engine owns the buffer until completion callback.
4. `PktHandler` observes completed BD, unmaps DMA address, reconstructs `PktBuf`, frees BD, then calls `UserPutPkt`.
5. Application callback releases or recycles the original object (Ethernet frees skb; raw-data drops page reference and reports completed user range).

A successful queue call is not completion. The user must not free/reuse the submitted memory before `UserPutPkt` returns it.

### RX

1. Buffer provider supplies a buffer (`UserGetPkt`) or raw-data pins user pages and submits them directly.
2. DMA driver maps it for device write and publishes an RX BD.
3. Hardware fills buffer and writes completion status/actual length.
4. `PktHandler` unmaps, marks user page dirty where applicable, frees descriptor, and invokes `UserPutPkt`.
5. Ethernet delivers completed skb upward and asks for replacement buffers. Raw-data releases pinned page references and queues completed ranges.

For Ethernet, the RX ring is kept populated by calling `UserGetPkt` again after completion. For raw-data, the read operation itself determines the receive destination and buffer lifetime.

## 3. Packet boundaries and fragmentation

- Each `PktBuf` normally corresponds to one BD / fragment, not necessarily one whole packet.
- `PKT_SOP` marks the first BD in a packet; `PKT_EOP` marks the final BD.
- `PKT_ALL` indicates that all fragments of the packet must be queued as a unit. The send functions track an incomplete trailing packet and can roll back its descriptors if they cannot enqueue the complete fragment set.
- Ethernet maps the skb head and page fragments into separate `PktBuf`s; it sets SOP on the head and EOP on the final fragment. `userInfo` carries the skb total length for the packet FIFO.
- Raw-data maps user pages as fragments. TX path supplies SOP/EOP around the page list. RX path relies on descriptor status and returned flags to rebuild the completed user-buffer range.

This is a semantic requirement for compatibility: a new implementation must preserve whole-packet acceptance or clearly redesign the caller contract.

## 4. DMA mapping details

| Path | Mapper | DMA direction | Unmap point |
|---|---|---|---|
| Ethernet TX (`DmaSendPkt`) | `pci_map_single` per `PktBuf` | `PCI_DMA_TODEVICE` | `PktHandler` TX completion |
| Raw TX (`DmaSendPages_Tx`) | `pci_map_page` using `pageOffset` | `PCI_DMA_TODEVICE` | `PktHandler` TX completion |
| Raw RX (`DmaSendPages`) | `pci_map_page` for pinned page | `PCI_DMA_FROMDEVICE` | `PktHandler` RX completion |
| Ethernet RX (`DmaSetupRecvBuffers`) | `pci_map_single` on skb data | `PCI_DMA_FROMDEVICE` | `PktHandler` RX completion |

The DMA address is stored in the BD; `bufInfo` and `pageAddr` are software-side cookies stored in descriptor metadata. The new driver must not confuse CPU virtual addresses, `struct page*`, and DMA addresses.

## 5. Descriptor-ring lifecycle

The common ring is a circular software-managed ring with explicit ownership phases:

- Free descriptors → `Dma_BdRingAlloc` → prepared descriptors → `Dma_BdRingToHw` → hardware-owned descriptors → `Dma_BdRingFromHw` → completed descriptors → `Dma_BdRingFree` → free descriptors.
- Failed submissions use `Dma_BdRingUnAlloc` after undoing DMA mappings and returning buffer/page references.
- Teardown uses reset and forced completion/reclaim (`Dma_BdRingForceFromHw` appears in descriptor cleanup paths).

The ring deliberately preserves a gap of two free descriptors in send/refill paths because the legacy hardware can stall when producer/consumer pointers coincide.

## 6. Completion and scheduling

`PktHandler` is the central semantic bridge between hardware descriptors and application callbacks. It reads descriptor status/length, unmaps memory, copies cookie/flags/user-data/page pointer into `PktBuf`, frees the ring descriptors, then invokes `UserPutPkt`. Ethernet RX is replenished immediately after handling completions.

Without `TH_BH_ISR`, a timer invokes `PktHandler` for assigned engines (initial timer delay is `HZ/500`, then the poll loop reschedules continuously). With `TH_BH_ISR`, the driver additionally uses MSI/IRQ + tasklet processing and retains polling housekeeping. This compile-time choice affects latency and callback context and must be checked in the actual build configuration.

## 7. Teardown / unused buffers

`DmaUnregister` resets the channel before descriptor cleanup. Buffers that were queued but not completed are returned through the application callback as unused (the API documents `PKT_UNUSED`). The callback must distinguish an unused RX skb from a valid received frame; Ethernet's `myRxPutPkt` does this and frees unused skbs. Raw-data callback behavior must also tolerate teardown returns and must release page references exactly once.

## 8. Observed caveats to carry forward

- `DmaSendPkt` returns a count accepted, while the page APIs generally return `-1` on pre-submit failure and a count on success/partial recovery. Callers use different success tests; compatibility wrappers must preserve each caller's expected convention or normalize callers deliberately.
- RX completion length is taken from descriptor status (`Dma_mBdGetStatLength`); it is not necessarily the posted buffer size.
- The raw-data RX helper uses page mapping with offset zero, while `DmaSetupReceive` calculates the user buffer's initial page offset but does not populate `PktBuf.pageOffset` in that receive path. The exact behavior for unaligned user read buffers therefore needs close review before porting.
- The raw-data TX helper uses `pageOffset` for the first page; later pages use zero. `DmaSetupTransmit` computes fragment lengths to span the user range.
- The RX page completion path unmaps using a fixed `0x1000` length in `PktHandler`, rather than the BD's actual requested length. This is a legacy implementation detail and potential correctness/portability issue to resolve explicitly, not blindly reproduce.
