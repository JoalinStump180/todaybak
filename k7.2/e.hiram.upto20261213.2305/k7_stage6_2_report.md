# Stage 6.2 — Ethernet-to-XDMA TX adapter normalization

## Changes made

- Aligned `xxgbeth1/xgadapter.c` with the ownership-aware TX implementation already present in `xxgbeth0`.
- Increased the TX descriptor scratch array to `MAX_SKB_FRAGS + 1`, allowing a linear skb head plus the maximum page-fragment count.
- Replaced the older multi-submit / page-address-based TX path with one packet-scoped `DmaSendPkt()` submission per skb.
- Aligned the TX completion callback so each accepted skb is released exactly once, including error completions, and the stopped netdev queue can be woken.
- Kept each port's engine/BAR selection and other port-specific configuration unchanged.

## Contract now shared by both ports

1. `ndo_start_xmit` describes one skb as one linear-head descriptor plus its page fragments.
2. Descriptor zero carries the skb ownership token (`bufInfo`).
3. The first descriptor is marked SOP and the last descriptor EOP.
4. `DmaSendPkt()` accepts or rejects the whole skb submission; synchronous rejection leaves skb ownership with the networking stack.
5. A successful asynchronous completion returns one completion token to `myTxPutPkt()`, which frees the skb once and decrements the outstanding packet count.

## Validation and limitations

- Source-level parity was checked by extracting and comparing the normalized TX functions in both port files.
- This is not a kernel build or hardware test. The package does not establish that the target kernel headers/toolchain are available in this environment.
- RX behavior, netdev lifecycle, queue stop/wake race behavior under load, DMA completion, and actual link traffic remain for subsequent Stage 6 steps and runtime testing.
- The existing implementation rejects skbs with an empty linear head; support for that skb layout should be handled explicitly in a later TX hardening step (for example, safe linearization before descriptor construction).

## Next

Stage 6.3 should audit and normalize RX buffer allocation, DMA ownership, completion delivery, and NAPI/netif_rx integration for both ports before claiming full Ubuntu NIC operation.
