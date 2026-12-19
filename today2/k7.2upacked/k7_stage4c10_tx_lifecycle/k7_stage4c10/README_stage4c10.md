# Stage 4C.10 — TX error, cancellation and queue-recovery lifecycle

## Base and changed files

This package starts from the saved Stage 4C.7 full source package and overlays
the Stage 4C.9 packet-scoped TX adapter. Stage 4C.10 changes:

- `package/XDMA/linux-kernel/xdma/k7compat/xdma_compat_legacy.c`
- `package/XDMA/linux-kernel/xdma/k7compat/xdma_compat_core.c`
- `package/reference/legacy_k7_driver/xxgbeth0/xgadapter.c`

`stage4c10.patch` contains the source delta against the Stage 4C.7/4C.9
baselines. `test_stage4c10.py` runs source-level lifecycle regression checks.

## Implemented

1. **Handle entry pinning:** `DmaSendPkt()` enters under a spinlock and
   increments an active-call counter. `DmaUnregister()` closes the entry gate,
   marks the XDMA lease closing, and drains calls that entered before closure.
2. **Completion lifetime:** the compatibility outstanding count is held
   until after the user completion callback returns. `DmaUnregister()` therefore
   cannot release the registration/client context while `UserPutPkt()` is
   still running.
3. **Completion error semantics:** a negative XDMA callback status or a
   short/partial transfer becomes a failed packet (`-EIO` for a short transfer).
4. **Duplicate completion guard:** an atomic one-shot guard prevents a
   duplicate XDMA callback from scheduling a second completion.
5. **Exactly-once skb return:** the Ethernet completion callback no longer
   rejects completion because the device is unregistering. It frees the
   accepted skb on both success and error, updates error accounting, and
   decrements the packet outstanding count.
6. **Queue recovery:** synchronous submission failure returns `NETDEV_TX_BUSY`
   without stopping the queue. It retains skb ownership with the networking
   stack; asynchronous completion releases the accepted skb and can wake a
   stopped queue.
7. **Shutdown ordering:** the netdev is unregistered before DMA registration
   shutdown; TX/RX registrations are drained before `free_netdev()`.
8. **Descriptor capacity:** the legacy descriptor array now accommodates
   `MAX_SKB_FRAGS + 1` entries.

## Verification

- XDMA module built successfully against
  `/usr/src/linux-headers-6.12.107+deb13-amd64`.
- Ten static lifecycle regression checks passed.
- SHA-256 for the built `xdma.ko` is recorded in `xdma_ko.sha256`.
- The legacy Ethernet client build was attempted but fails against Linux 6.12
  due to old 2014 kernel APIs. Details are in `xgadapter_build_note.txt`.
- No KC705/FPGA hardware run or live DMA stress test was performed.

## Cancellation and shutdown boundary

This stage handles cancellation/error outcomes **when XDMA reports a failed
completion**, and drains all accepted requests before unregister completes.
It does not add a new forced hardware-abort API. If the hardware/engine never
reports completion, the current unregister drain can wait indefinitely.
A safe forced-abort/reap mechanism needs a separate review of libxdma's
engine-stop and transfer-list ownership; it must not free an skb while DMA
could still access it. Therefore forced cancellation and hardware-stuck
recovery remain explicitly unverified.

## Rebuild XDMA module

From the `package/XDMA/linux-kernel/xdma` directory:

```sh
make -C /usr/src/linux-headers-$(uname -r) M=$PWD modules
```

The built module is included at
`package/XDMA/linux-kernel/xdma/xdma.ko`.
