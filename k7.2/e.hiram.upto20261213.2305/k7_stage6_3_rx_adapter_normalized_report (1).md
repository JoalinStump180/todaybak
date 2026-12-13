# K7 XDMA Stage 6.3 — RX Adapter Normalization

## Result

Updated both `xxgbeth0/xgadapter.c` and `xxgbeth1/xgadapter.c` so their Linux RX buffer allocation and completion callbacks have the same ownership and bounds behavior.

## Changes

1. **RX allocation headroom:** `myRxGetPkt()` now allocates `max_frame_size + ALIGNMENT_RECV - 1` bytes before applying the 32-byte alignment reserve. The DMA buffer still advertises `max_frame_size` bytes. This prevents the alignment reserve from reducing the actual writable tailroom below the DMA capacity.
2. **Unused-buffer accounting:** `myRxPutPkt()` now decrements `rx_pkts` when an allocated skb is returned with `PKT_UNUSED`, as well as on normal completion.
3. **Teardown-state ownership:** If an RX callback arrives in a state where packets must not be delivered, it frees the skb buffers instead of returning early and abandoning ownership. `PKT_UNUSED` buffers are also freed.
4. **RX length validation:** Completed lengths are checked against the skb's actual tailroom before `skb_put()`. Invalid lengths are dropped and freed.
5. **Network-stack drop accounting:** `NET_RX_DROP` from `netif_rx()` increments `rx_dropped`.
6. **Context-loss safety:** If the callback receives a null device context, it still frees each skb in the returned batch.

## Static verification

`verify_stage6_3.py` passed checks that both ports' RX allocation and completion callbacks are identical and that the ownership, alignment, length-bound, and drop-accounting changes are present.

## Not verified

- No kernel build was performed: the current environment does not have the matching kernel build headers installed.
- No FPGA/PCIe hardware test was performed.
- Runtime RX packet delivery, DMA completion/error behavior, teardown races, and throughput still require validation on the target kernel and board.
- The legacy DMA core still uses its existing `pci_map_single` / `pci_unmap_page` family and legacy ring implementation. This stage normalizes the Linux Ethernet RX adapter; it does not modernize or certify that DMA core.

## Files changed

- `reference/legacy_k7_driver/xxgbeth0/xgadapter.c`
- `reference/legacy_k7_driver/xxgbeth1/xgadapter.c`
- `docs/stage6/stage6_3_rx_adapter_normalized_report.md`
- `docs/stage6/verify_stage6_3.py`
