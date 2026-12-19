# Stage 4C.6 — compatibility request lifetime / detach safety

## Scope

This increment fixes a teardown hazard in `k7dma_compat_detach()` before exposing the legacy client registration API.

## Previous behavior

The previous detach path marked the compatibility device offline and quiesced its leases, logged if requests or leases were still present, and then unconditionally freed the compatibility-device object. An accepted asynchronous request's completion work still uses that object to locate the XDMA engine and decrement its outstanding-request count. Freeing it early could therefore cause a use-after-free during PCI removal/module teardown.

## Change

`k7dma_compat_detach()` now:

1. Takes the lifecycle mutex and lease spinlock.
2. Sets `online = false` and marks all logical H2C/C2H leases quiescing, closing the submission gate.
3. Waits for each logical lease's outstanding count to reach zero while the underlying libxdma device is still alive (the caller currently invokes detach before `xdma_device_close()`).
4. Synchronizes with the final `io_put()` critical section before freeing the compatibility object.

`k7dma_compat_io_put()` now performs the final wakeup while holding `lease_lock`. This lets detach's post-wakeup lock acquisition synchronize with the decrement/wakeup path before freeing the lease storage.

## Deliberate limitation

The wait is intentionally unbounded. A timeout followed by freeing the object would reintroduce the use-after-free. A bounded remove path requires a verified libxdma offline/abort operation that guarantees all accepted callbacks are retired before compatibility state is freed. That abort contract is not established in this increment.

This change also does not yet implement legacy `DmaRegister()`/`DmaUnregister()`/`DmaSendPkt()`, RX buffer posting, or Ethernet integration. It is a prerequisite lifetime fix, not a completed client ABI.

## Build verification

Built with:

```text
make -C /lib/modules/6.12.107+deb13-amd64/build M=<XDMA/linux-kernel/xdma> modules -j2
```

Result: compatibility core compiled; `xdma.o` linked; MODPOST passed; `xdma.ko` linked successfully.

No module load, FPGA bitstream, hardware DMA, stream framing, or network traffic test was performed.
