# NWL DMA Call Graphs

## 1. Registration and engine startup

```text
Linux module init (rawdata_init / xtenet_init_top)
  ├─ populate UserPtrs callbacks + privData + mode
  ├─ DmaRegister(TX engine, BAR, callbacks, packet-size)
  │    ├─ validate driver state / BAR / engine availability
  │    ├─ copy UserPtrs into engine state; store packet size
  │    ├─ set versionReg = BAR0 + 0x9000
  │    ├─ invoke UserInit(BAR virtual base, privData)
  │    ├─ descriptor_init() -> allocate/create BD ring
  │    ├─ mark engine USER_ASSIGNED
  │    └─ Dma_BdRingStart()
  └─ DmaRegister(RX engine, BAR, RX callbacks, packet-size)
       └─ same sequence; UserInit may be invoked a second time
```

Ethernet's `xtenet_init_bottom()` intentionally delays full MAC/netdev initialization until both TX and RX registrations have called `UserInit`: first call moves `INITIALIZED_TOP` → `INITIALIZED_FIRST`; second moves to `INITIALIZED_SECOND` and performs the shared initialization. This is a lifecycle constraint, not an incidental callback detail.

Raw-data registers two handles in the same pattern, with TX and RX private data values differing. `xrawdata0` uses engine IDs 0 and 32; `xrawdata1` uses 1 and 33.

## 2. Raw-data write path (host memory → card)

```text
userspace write(fd, buffer, length)
  └─ xraw_dev_write()
      └─ DmaSetupTransmit(handle[0], ...)
          ├─ calculate first/last user pages + first-page offset
          ├─ get_user_pages(..., WRITE_TO_CARD)
          ├─ allocate one PktBuf per pinned page
          ├─ set PKT_ALL; first fragment SOP; last fragment EOP
          └─ DmaSendPages_Tx(handle[0], pkts, page_count)
              ├─ verify TX engine + ring capacity
              ├─ pci_map_page(..., PCI_DMA_TODEVICE)
              ├─ populate one BD per page fragment
              └─ Dma_BdRingToHw()

Hardware completes TX descriptors
  └─ PktHandler()
      ├─ Dma_BdRingFromHw()
      ├─ pci_unmap_page(..., PCI_DMA_TODEVICE)
      ├─ copy descriptor metadata into PktBuf
      ├─ Dma_BdRingFree()
      └─ UserPutPkt = myPutTxPkt()
          ├─ page_cache_release(pageAddr)
          └─ assemble completed fragments by SOP/EOP
              └─ enqueue BufferInfo on TxDoneQ
```

## 3. Raw-data read path (card → host memory)

```text
userspace read(fd, buffer, length)
  └─ xraw_dev_read()
      └─ DmaSetupReceive(handle[2], ...)
          ├─ calculate user pages + first-page offset
          ├─ get_user_pages(..., READ_FROM_CARD)
          ├─ allocate one PktBuf per page fragment
          └─ DmaSendPages(handle[2], pkts, page_count)
              ├─ verify RX/C2S engine + ring capacity
              ├─ pci_map_page(..., PCI_DMA_FROMDEVICE)
              ├─ populate receive BDs
              └─ Dma_BdRingToHw()

Hardware writes received data into pinned pages
  └─ PktHandler()
      ├─ Dma_BdRingFromHw()
      ├─ read actual length/status from RX descriptor
      ├─ mark page dirty when applicable
      ├─ pci_unmap_page(..., PCI_DMA_FROMDEVICE)
      ├─ Dma_BdRingFree()
      └─ UserPutPkt = myPutRxPkt()
          ├─ page_cache_release(pageAddr)
          ├─ assemble user-buffer segments by SOP/EOP
          └─ enqueue BufferInfo on RxDoneQ
```

Important distinction: raw-data's `myGetRxPkt()` is wrapped in `#ifdef USE_LATER` and the active function returns zero. Therefore raw-data RX does not rely on the generic automatic RX-buffer provider. It submits pinned user pages directly from the `read()` path through `DmaSendPages()`.

## 4. Ethernet TX path

```text
network stack -> ndo_start_xmit = xenet_Send()
  └─ xenet_Send_internal(skb)
      ├─ build PktBuf array from skb head + skb frags
      ├─ SOP on first fragment; EOP on final fragment
      ├─ PKT_ALL used to require whole fragmented packet
      └─ DmaSendPkt(TxHandle, PktBuf[], fragment_count)
          ├─ map each fragment with pci_map_single(TODEVICE)
          ├─ populate TX BDs (length, cookie=skb, SOP/EOP, userInfo=skb->len)
          └─ Dma_BdRingToHw()

TX completion -> PktHandler() -> UserPutPkt = myTxPutPkt()
  └─ recover skb from bufInfo and dev_kfree_skb()
      └─ decrement outstanding tx_pkts
```

## 5. Ethernet RX path

```text
DmaRegister(RX engine)
  └─ descriptor_init / RX ring setup
      └─ DmaSetupRecvBuffers()
          ├─ UserGetPkt = myRxGetPkt()
          │    └─ alloc_skb(max_frame_size), align, fill PktBuf
          ├─ map buffer PCI_DMA_FROMDEVICE
          └─ submit RX descriptors

RX completion -> PktHandler()
  ├─ unmap DMA buffer; set actual received length/status
  ├─ free completed BDs
  ├─ UserPutPkt = myRxPutPkt()
  │    ├─ unused skb: free it
  │    └─ completed skb: skb_put(), eth_type_trans(), netif_rx()
  └─ DmaSetupRecvBuffers() replenishes freed RX descriptors
```

## 6. Completion engine and execution context

```text
NWL engine completion
  ├─ Default build: periodic poll_routine() -> PktHandler(engine)
  └─ If TH_BH_ISR is enabled:
       hardware interrupt -> DmaInterrupt -> IntrCheck
         -> mark PendingMask / schedule tasklet DmaBH
            -> IntrBH -> PktHandler(engine) -> re-enable engine IRQ
       poll_routine remains as periodic housekeeping/fallback

PktHandler common work:
  Dma_BdRingFromHw -> translate BD to PktBuf -> DMA unmap
  -> Dma_BdRingFree -> UserPutPkt callback -> RX refill when Ethernet RX
```

The source has `TH_BH_ISR` sections conditional at compile time. The default path without that define is timer polling; the interrupt/tasklet path is conditional. Do not assume interrupts are active solely because the driver has an ISR implementation.

## 7. Teardown

```text
application module exit
  ├─ stop application traffic/test logic
  ├─ optional FIFO-empty wait (FIFO_EMPTY_CHECK)
  └─ DmaUnregister(handle)
       ├─ engine state -> UNREGISTERING
       ├─ Dma_Reset()
       ├─ descriptor_free()
       │    └─ reclaim outstanding descriptors/buffers
       │         └─ UserPutPkt(... PKT_UNUSED as appropriate)
       └─ engine state -> INITIALIZED
```
