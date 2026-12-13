# Stage 6.4 — Net-device lifecycle integration report

**Status:** source implementation and static checks complete; kernel/hardware validation pending.

## Changes

- Fixed partial TX/RX engine registration unwind so an already registered TX handle is drained before freeing the Ethernet netdev context.
- Removed `free_netdev()` from the `xtenet_init_bottom()` callback error path. The caller of `DmaRegister()` is the sole owner of netdev allocation cleanup.
- Unified both ports' module cleanup ordering: stop/remove the netdev, drain TX and RX callback streams, then free netdev memory.
- Added a fail-closed unregister retry helper. A failed unregister cannot be ignored from `module_exit`, because Linux module exit cannot veto unloading. The helper waits until the DMA compatibility layer confirms the handle is released.
- RX completions received during `UNREGISTERING` release their skb without injecting new traffic into the removing interface.
- Corrected `xxgbeth1` TX completion callback to match the ownership-safe `xxgbeth0` callback. TX/RX completion routines are now identical between ports.

## Verification

- Source assertions passed for both port files.
- Confirmed callback error path no longer frees netdev context.
- Confirmed teardown order: `unregister_netdev()` → TX unregister/drain → RX unregister/drain → `free_netdev()`.
- Confirmed `myTxPutPkt()` and `myRxPutPkt()` are byte-identical between ports.
- Archive integrity check passed.

## Not performed

- Kernel module compilation: unavailable because the running kernel's build headers are not installed in the environment.
- FPGA/PCIe hardware tests: not performed.
- Stuck-BUSY recovery and DMA-stop ordering remain board/IP-specific hardware validation requirements.

## Safety note

The retry loop may block `rmmod` indefinitely if hardware cannot be quiesced. This is a deliberate fail-closed behavior to avoid unloading callback code while DMA completion may still call it. It does not claim autonomous recovery from a permanently wedged engine.
