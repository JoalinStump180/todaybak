# K7 XDMA Stage 6 — Step 6.1: Legacy Ethernet Driver Architecture Audit

Status: **Audit complete; no source files changed in this step.**

## Inputs inspected

- Latest available checkpoint archive: `k7_stage4c12_ownership_cancellation_audit.zip`.
- Original UG927 2014.3 Linux driver archive, including `xxgbeth0` and `xxgbeth1` sources.

## Findings

### 1. The Ubuntu/Linux NIC interface already exists in the legacy driver

Both ports already implement a Linux `struct net_device` based driver. The existing adapter code defines and wires the legacy callbacks:

- `ndo_open` → `xenet_open`
- `ndo_stop` → `xenet_close`
- `ndo_start_xmit` → `xenet_Send`
- MAC address, MTU, ioctl, TX-timeout and statistics callbacks
- `register_netdev()` / `unregister_netdev()`
- RX delivery through `netif_rx()`

Therefore Stage 6 is a **port/adaptation of the existing NIC driver**, not creation of a NIC interface from zero.

### 2. DMA boundary

The Ethernet adapter uses the legacy K7 DMA facade declared by `xdma_user.h`:

- `DmaRegister()` for TX/RX engine registration
- `DmaSendPkt()` for TX packet submission
- `DmaUnregister()` during teardown
- `UserGetPkt` / `UserPutPkt` callbacks for RX/TX buffer lifecycle

The current XDMA package contains a `k7compat/xdma_compat_legacy.c` implementation of this facade and the XDMA composite Makefile includes `xdma_compat_legacy.o`. The adapter therefore currently targets the compatibility facade rather than calling the low-level XDMA request API directly.

### 3. Port drift: `xxgbeth0` and `xxgbeth1` are not aligned

In the latest checkpoint:

- `xxgbeth0/xgadapter.c` has a newer packet-scoped TX submission path. It submits a whole skb as one `DmaSendPkt()` request, reserves outstanding accounting before submission, and updates TX packet/byte statistics only after acceptance.
- `xxgbeth1/xgadapter.c` still has the older fragmented-packet loop, older accounting, and older completion handling.
- The packet descriptor arrays also differ: `xxgbeth0` uses `Pkt[MAX_SKB_FRAGS + 1]`; `xxgbeth1` uses `Pkt[MAX_SKB_FRAGS]`.

These differences are a concrete Stage 6 integration risk. The two ports must be reconciled deliberately; blindly copying one file over the other would be unsafe because the ports may differ in hardware/engine selection and configuration macros.

### 4. RX path and Linux networking API generation

The legacy RX path delivers packets with `netif_rx()`; it does not use NAPI polling. Stage 6 must decide whether to preserve this model initially or migrate to NAPI based on the actual target Ubuntu kernel and the XDMA completion execution context. The target kernel version is not established by this source audit, so no NAPI conversion is made here.

### 5. Stage 4 dependency boundary

Stage 6's normal Ethernet packet path does not inherently require the four raw-data application ioctl commands (`ISTART_TEST`, `ISTOP_TEST`, `IGET_TRN_TXUSRINFO`, `IGET_TRN_RXUSRINFO`). It does require the Ethernet-facing DMA registration, submission, completion, buffer ownership, and teardown contract exposed through the K7 compatibility facade.

The latest checkpoint's Stage 4C.12 documentation explicitly marks the raw-data ioctl port incomplete. That does not by itself block starting the Ethernet NIC port, but Stage 6 must validate the actual `DmaRegister`/`DmaSendPkt`/completion path and its build integration before claiming a working NIC.

## Recommended next implementation step

**Stage 6.2 — Normalize and adapt the Ethernet-to-XDMA boundary for both ports.**

Before changing the NIC callbacks, verify the exact `xdma_user.h` ABI against `k7compat/xdma_compat_legacy.h`, verify that the legacy compatibility object is present in the actual build, and then bring both `xxgbeth0` and `xxgbeth1` onto the same packet-atomic TX ownership/completion contract while preserving their port-specific hardware configuration.

## Verification status

This step was a source-architecture audit only. No kernel module build, hardware transfer, link test, or runtime test was performed. No source code was modified.
