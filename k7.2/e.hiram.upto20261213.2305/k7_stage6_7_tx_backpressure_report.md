# Stage 6.7 — TX queue backpressure and error-recovery hardening

**Status: implementation and static checks completed; kernel build and hardware verification remain blocked/outstanding.**

## Implemented

- Applied the TX policy to both `xxgbeth0` and `xxgbeth1`.
- Classified `-EBUSY`, `-EAGAIN`, `-ENOMEM`, and `-ENOSPC` as temporary submission pressure.
- On temporary failure, rolled back the outstanding-request count, stopped the queue, armed a per-interface ~50 ms retry timer, and returned `NETDEV_TX_BUSY` without freeing the skb.
- Prevented completions from waking the queue while the delayed retry is pending; completion wakes only after all accepted requests are drained.
- Consumed non-retryable submission failures exactly once, updating `tx_errors` / `tx_dropped` and returning `NETDEV_TX_OK`.
- Consumed packets submitted while the adapter is not READY, and invalid zero-descriptor packets, as drops rather than returning BUSY indefinitely.
- Initialized the retry timer on open and canceled it synchronously on close.

## Verification

- `tests/stage6_7_tx_backpressure.py`: PASS for both ports.
- ZIP integrity: PASS.
- Both ports contain the same Stage 6.7 retry policy.
- Kernel module build attempted against Linux 6.12.107 headers. Both ports are blocked by existing legacy API incompatibilities (`phy_timer.data` / `init_timer`, `net_device.trans_start`, old ethtool/netdev interfaces). The compiler accepted the new Stage 6.7 timer callback and initialization before reaching those pre-existing errors.

## Not yet verified

- Successful kernel module compilation.
- DMA API debugging, lockdep, KASAN, or runtime concurrency testing.
- FPGA hardware traffic, sustained descriptor pressure, recovery from a stuck engine, and teardown-under-load.

See the ZIP's `docs_stage6_7_tx_backpressure.md` and `verification/stage6_7_build_attempt.md` for implementation and build details.
