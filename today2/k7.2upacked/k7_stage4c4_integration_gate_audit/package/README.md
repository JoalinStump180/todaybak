# K7 NWL → XDMA migration — Stage 4B working increment

**Status: request-lifecycle implementation slice built; Stage 4B is not yet production-complete.**

This package contains a full copy of the supplied Xilinx XDMA Linux-kernel source tree, the K7 compatibility bootstrap, a new scatter-gather request submission/reaping path, targeted fixes to the supplied libxdma async path, and the unchanged K7 legacy driver source for reference.

## Implemented in this increment

- Legacy engine IDs map to XDMA directions/channels: TX0→H2C0, TX1→H2C1, RX0→C2H0, RX1→C2H1.
- Channel claim/lease and outstanding-request accounting from the existing bootstrap are retained.
- `k7dma_compat_submit_sg()` submits an SG table asynchronously on a claimed legacy channel.
- The XDMA `io_done` callback only records status and queues work; it does not reap the request or call the legacy completion callback under the XDMA engine lock.
- The worker calls `xdma_xfer_completion()` to reap the request and perform libxdma-owned unmapping before calling the compatibility completion callback.
- Synchronous submit errors return directly and do not invoke the completion callback.
- Failed hardware transfers propagate `-EIO` when no bytes completed; partial byte counts are retained.
- The libxdma async path now unwinds a failed queue attempt's descriptor reservation and removes a transfer that was linked but could not be started.
- Requests are conservatively limited to the two transfer slots present in this supplied libxdma request structure.

## Not implemented / not verified

- No `DmaRegister`, `DmaUnregister`, `DmaSendPkt`, `DmaSendPages`, or `DmaSendPages_Tx` facade is connected to the four K7 upper-layer modules yet.
- No `PktBuf`/skb/page-pin translation or SOP/EOP packet-atomic batching is implemented yet.
- No K7 user-logic endpoint address, AXI-Stream versus AXI-MM mode, or C2H EOP configuration has been verified against the target RTL/bitstream.
- The bootstrap detach path still needs a coordinated client-unregister / in-flight-request drain contract before this API is used by upper-layer modules. Do not treat this increment as safe for hot-unplug or concurrent module removal.
- No FPGA hardware test has been run.

## Build

The XDMA module was built successfully against Debian Linux kernel headers `6.12.107+deb13-amd64` using:

```sh
cd XDMA/linux-kernel/xdma
make -C /usr/src/linux-headers-6.12.107+deb13-amd64 M="$PWD" modules -j2
```

See `docs/build_verification.md` for the build result and limitations.
