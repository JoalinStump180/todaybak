# Stage 4C.7 — Legacy registration ABI bridge (limited implementation)

## Implemented

- Added `k7dma_compat_legacy.h` with the 64-bit `PktBuf`, `UserState`, and `UserPtrs` layouts used by the legacy K7 application ABI.
- Added exported `DmaRegister()` and `DmaUnregister()` entry points in `k7compat/xdma_compat_legacy.c`.
- Added an XDMA-device registry in the compatibility core. The legacy API has no PCI-device selector, so registration succeeds only when exactly one compatible XDMA device is online. Zero devices returns `-ENODEV`; multiple devices returns `-ENOTUNIQ`.
- Registration claims the requested legacy logical engine, validates BAR mapping, sets the legacy `versionReg` convention (BAR0 + 0x9000), and invokes `UserInit`.
- Unregister closes the lease to new submissions, waits for outstanding requests, invokes `UserRemove`, and releases the lease.
- PCI remove removes the device from the registration registry, prevents new registrations, and waits for existing client leases to unregister before freeing compatibility state. This avoids freeing a device object while a registered legacy client still holds it.
- Exported `DmaSendPkt`, `DmaSendPages`, and `DmaSendPages_Tx` symbols as fail-closed placeholders returning `-EOPNOTSUPP` for valid calls. This preserves link-time symbol availability without pretending packet translation is implemented.
- `DmaBaseAddress()` returns NULL because the legacy global BAR accessor is ambiguous on multi-device systems and has no safe device-scoped handle.

## Build verification

Built the complete XDMA module against `/usr/src/linux-headers-6.12.107+deb13-amd64`.

- All objects compiled, including `xdma_compat_legacy.o`.
- `xdma.o` linked.
- MODPOST passed.
- `xdma.ko` linked successfully.
- `nm -g xdma.ko` confirmed exported symbols: `DmaRegister`, `DmaUnregister`, `DmaSendPkt`, `DmaSendPages`, and `DmaSendPages_Tx`.
- `modinfo` read the resulting module successfully.

The build emits existing `-Wempty-body` warnings in upstream XDMA debug macro call sites; there are no compile or link errors in this build.

## Not implemented / not validated

This is a registration ABI increment, not a functional Ethernet driver yet.

- `DmaSendPkt()` / page-send APIs do not translate `PktBuf` to SG requests yet; they return `-EOPNOTSUPP`.
- RX `UserGetPkt` buffer posting, RX completion delivery, and RX replenishment are not implemented.
- `UserPutPkt` completion ownership semantics are not implemented.
- `DmaBaseAddress()` and legacy MAC global read/write helpers are not implemented.
- No module load, PCI probe, callback runtime, hot-unplug, DMA, FPGA, or network test was performed.
- Supplied XCI remains AXI Memory-Mapped; packet/stream framing assumptions remain unverified.

## Lifecycle caveat

The current safe removal policy deliberately waits for registered clients to call `DmaUnregister()` before freeing the compatibility object. A PCI hot-remove while a client remains registered can therefore block in remove. This is safer than freeing memory still referenced by a client, but a production implementation needs an explicit device-offline/abort notification path and a defined client-removal policy.
