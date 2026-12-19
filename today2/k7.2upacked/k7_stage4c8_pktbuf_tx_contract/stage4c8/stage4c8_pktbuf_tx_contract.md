# Stage 4C.8 — PktBuf TX contract and packet-scoped submission

## Scope
This increment audits the actual legacy Ethernet TX caller and defines the safe adapter boundary. It does **not** enable `DmaSendPkt()` yet: the supplied XCI is AXI Memory-Mapped, while the packet/TLAST assumptions are for AXI-Stream. The current `PktBuf` producer also does not populate `pageAddr` / `pageOffset`, so the bridge cannot assume those fields provide pinned page backing.

## Source-confirmed legacy contract
- `PktBuf.pktBuf` is documented as a virtual address; `bufInfo` is a per-packet identifier returned unchanged.
- `size` is the byte length of that buffer segment.
- `PKT_SOP` and `PKT_EOP` delimit a packet. `PKT_ALL` asks the DMA driver to queue all descriptors in the submitted array, commonly fragments of one larger packet.
- `UserPutPkt()` returns TX buffers after completion. The Ethernet callback `myTxPutPkt()` retrieves the skb from `bufInfo`, frees it, and decrements `tx_pkts` once for every returned descriptor. This is incompatible with returning every fragment as a separately owned skb; the bridge must return one completion record per accepted packet (or otherwise preserve the callback's exact accounting contract).

## Confirmed caller behavior
`xenet_Send_internal()` places the skb in `Pkt[0].bufInfo`, uses `skb->data` for the linear head, and fills later descriptors from skb page fragments. It currently calls `DmaSendPkt()` repeatedly in a batching loop for fragmented packets. That batching can split one Ethernet packet across separate DMA requests. It also only sets `bufInfo` on descriptor zero, so completion must preserve the original descriptor array or at minimum the first descriptor's `bufInfo`.

## Required Stage 4C.8 caller correction
The Ethernet caller must submit the entire descriptor array for one skb in one `DmaSendPkt()` call. The adapter must validate:
1. `numpkts` is within the supplied descriptor-array bound (`MAX_SKB_FRAGS`).
2. Exactly one first descriptor has `PKT_SOP` and exactly one final descriptor has `PKT_EOP`.
3. All descriptor sizes are non-zero and their sum equals `skb->len` (where the skb association is available).
4. Exactly one descriptor carries the packet's `bufInfo` ownership token; the bridge returns completion once per skb, not once per fragment.
5. A synchronous submission failure returns ownership to the caller and does not call `UserPutPkt()`; an accepted request calls `UserPutPkt()` exactly once on completion.
6. The bridge must build a single SG table and a single XDMA request per packet. If the SG count exceeds the physical engine's descriptor limit, reject synchronously; do not split the packet into multiple requests.

## DMA mapping blocker
The public ABI describes `pktBuf` as a virtual address. The Ethernet code obtains fragment addresses using `page_address()` but does not set `pageAddr` or `pageOffset`. A robust implementation must derive page+offset only where the address provenance is guaranteed (e.g. skb head and `skb_frag_page()` from the original skb), or change the caller to pass skb-aware data to the adapter. Blind `virt_to_page()` on arbitrary legacy virtual pointers is not an acceptable general solution.

## TX completion/accounting issue
The legacy callback increments/decrements `lp->tx_pkts` per descriptor in the current send code (`tx_pkts += result`) and completion (`tx_pkts--` for each returned PktBuf). A packet-scoped XDMA request should not accidentally return only descriptor zero while incrementing for every fragment. The clean contract is packet-level accounting: increment once when the packet is accepted and decrement once at completion, with a single completion `PktBuf` carrying `bufInfo=skb`. This requires a coordinated Ethernet caller change and must be reviewed against queue-stop/wake behavior before enabling.

## Verification status
- Source inspection: completed against `xdma_user.h`, `xgadapter.c` (`xenet_Send_internal`, `myTxPutPkt`).
- Kernel build: no new transfer implementation was added in this increment; Stage 4C.7 module build remains the last build evidence.
- Hardware: not tested.
- `DmaSendPkt()` remains fail-closed (`-EOPNOTSUPP`).

## Next gate
Before enabling the data path, regenerate/inspect the AXI-Stream XCI, confirm H2C stream width and TLAST behavior, and implement skb-aware SG construction plus one-packet completion/accounting. RX remains a separate unfinished lifecycle.
