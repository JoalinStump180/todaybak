# Metoo FrontPanel Host API and Shared Protocol v0.1

## Status

Working C++17 host API, stateful logical mock, shared C wire codec, codec-driven `WireUsbTransport` with bounded Busy-response polling, byte-level emulated USB device, native `LibUsbIo` adapter with API-compatible and genuine-libusb build verification, an asynchronous FX3 EP0 handler and Cypress application worker, a production Cypress DMA transport and application/event integration verified with API-compatible Cypress fakes, a public-API-to-`okCore` C++/RTL co-simulation, and an original FX3-facing FPGA transport adapter verified in an 18-command integration simulation with the actual Stage 7.1 core and endpoints. The protocol remains at draft v0.1. The firmware application defaults to the asynchronous mock and now has an explicitly selectable production DMA backend. An editable custom GPIF II Designer project is included, but Designer validation and its real generated configuration header remain pending. Actual GPIF load/start, ARM firmware-image linking, real USB hardware validation, WinUSB calls, and physical production activation remain deferred.

This is an original metoo design. It preserves useful FrontPanel-style endpoint semantics but does not claim source, binary, or USB-protocol compatibility with Opal Kelly's implementation.

## 1. Scope of this stage

Included:

- C-compatible protocol constants and Stage 7.1 operation codes
- C++ `metoo::FrontPanel` public API and working method implementations
- Native C++ command/response representations
- `IUsbTransport` dependency-injection boundary
- Stateful `MockUsbTransport` with one-shot fault injection
- Wire-packet offsets and transaction rules
- Allocation-free C command/response encoder and decoder for host and FX3 use
- C++ `EncodeCommand`/`DecodeCommand` and `EncodeResponse`/`DecodeResponse` wrappers
- Known-byte-vector, malformed-packet, endian, and decode-atomicity tests
- `WireUsbTransport`: EP0 command submission, optional bulk data, and response retrieval
- `IUsbIo`: thin synchronous byte-level USB interface
- `LibUsbIo`: VID/PID discovery, serial selection, interface ownership, and synchronous control/bulk transfers
- `EmulatedUsbIo`: byte-level device emulation with I/O-event history and fault injection
- API-compatible fake libusb tests covering the full host/wire/libusb/emulator chain
- Genuine libusb 1.0.27 production-target compilation and full CMake/CTest verification
- `metoo_fx3_ep0`: allocation-free C command handler with one-outstanding-command state
- FX3 backend interface and C mock covering control, pipes, configuration, and execution errors
- Provisional Cypress USB identity, FS/HS/SS descriptors, and a serial string for bench enumeration
- `metoo_fx3_app`: EP0 vendor-request callbacks, endpoint setup, lifecycle cancellation, and SDK failure handling
- FX3 application bootstrap and SDK makefile; genuine Cypress-header syntax verification
- `metoo_fx3_async`: allocation-free asynchronous executor with capabilities, chunking, timeout, cancellation, and response validation
- Asynchronous EP0/application integration with worker polling, callback/worker try-lock serialization, and deferred cancellation
- Host Busy-response polling with sequence checks, bounded timeout, and recovery-required behavior
- Stage 7.1 human-readable RTL and a 106-command C++/RTL transaction co-simulation
- `metoo_fx3_dma_transport`: four-channel, nonblocking Cypress DMA transport with safe-default capabilities, zero-copy pipes, and Pipe-Out backpressure
- API-compatible fake-DMA tests for channel lifecycle, command/response packets, multi-buffer transfers, short transfers, errors, and cancellation
- Explicit mock/production backend selection, production DMA/application lifecycle integration, USB NAK fallback and DMA producer notifications, deferred Pipe-Out prefetch, and seven production application test groups
- Editable `metoo_gpif.cyfx` project with a 32-bit, four-thread synchronous interface and nine structural verification tests
- Original `metooFx3Transport` adapter RTL connecting the four GPIF channels to Stage 7.1 `okCore` command, stream, and response handshakes
- Eighteen-command cycle-level integration simulation covering all core operations, pipe data, block strobes, errors, and four-channel backpressure
- Header/layout smoke tests and 12 host-mock behavioral test groups

Deferred:

- ARM firmware-image linking and physical-device enumeration, transfers, and hardware validation
- WinUSB backend
- GPIF II Designer project validation and the real generated configuration header
- Step 3B `CyU3PGpifLoad()`/GPIF-start integration and physical activation of the production DMA backend
- FPGA configuration data path
- GPIF II Designer timing review of the adapter's two-phase sampling contract, synthesis, FPGA pin constraints, and physical adapter validation
- Default native-transport construction after final product identity selection

## 2. Layering

```text
metoo::FrontPanel
    - endpoint validation
    - wire/trigger caches
    - synchronous API behavior
    - native Command/Response construction
              |
              v
metoo::IUsbTransport
    - one complete transaction at a time
    - logical mock or WireUsbTransport
              |
              v
WireUsbTransport + shared codec
    - 24-byte command / 16-byte response
    - EP0 and bulk ordering
    - short-transfer and recovery handling
              |
              v
IUsbIo
    - byte-level emulator or native LibUsbIo
    - WinUSB adapter later
              |
              v
FX3 firmware
    - EP0 command and response handling
    - bulk data and DMA
    - byte-count to 32-bit-word conversion
    - device-management operations
              |
              v
FPGA transport adapter
    - host_cmd/host_tx/host_rx/host_rsp handshakes
              |
              v
FrontPanel-style endpoints (Stage 7.1 okCore is a reference, not a CPG requirement)
```

The host C++ API never includes a GPIF-generated header. That header belongs only to FX3 firmware.

## 3. Stage 7.1 operation mapping

The following values are deliberately identical to `host_cmd_op` in Stage 7.1 `okCore.v`:

| Value | Protocol operation | FPGA effect |
|---:|---|---|
| `0x0` | `SET_WIRE_IN` | Write one Wire-In holding value; no update strobe |
| `0x1` | `UPDATE_WIRE_INS` | Assert global wire update |
| `0x2` | `UPDATE_WIRE_OUTS` | Capture Wire-Out snapshots |
| `0x3` | `GET_WIRE_OUT` | Read one captured Wire-Out value |
| `0x4` | `ACTIVATE_TRIGGER_IN` | Write trigger mask to addressed endpoint |
| `0x5` | `UPDATE_TRIGGER_OUTS` | Capture Trigger-Out snapshots |
| `0x6` | `GET_TRIGGER_OUT` | Read one captured Trigger-Out value |
| `0x7` | `WRITE_REGISTER` | Write application-owned register bridge |
| `0x8` | `READ_REGISTER` | Read application-owned register bridge |
| `0x9` | `WRITE_TO_PIPE_IN` | Stream host words to Pipe In |
| `0xA` | `READ_FROM_PIPE_OUT` | Stream Pipe Out words to host |
| `0xB` | `WRITE_TO_BT_PIPE_IN` | Block-throttled Pipe In |
| `0xC` | `READ_FROM_BT_PIPE_OUT` | Block-throttled Pipe Out |

Device-management operations use `0x80` and above and must not be forwarded to the four-bit `okCore.host_cmd_op` field.

## 4. Public API behavior

### Device ownership

- API calls are blocking.
- One `FrontPanel` object owns one open device.
- The class is not internally thread-safe.
- A transport must reject overlapping transactions with `Busy`.
- `OpenBySerial("")` selects the first enumerated metoo device.
- Until a native USB backend is supplied, a default-constructed `FrontPanel` returns `NotImplemented`; tests and applications can inject `MockUsbTransport` or another `IUsbTransport`.

### Wire-In caching

`SetWireInValue()` changes only a host-side 32-entry cache:

```text
new = (old & ~mask) | (value & mask)
```

It performs no USB transaction. `UpdateWireIns()` transfers the cache to the device holding bank and then issues `UPDATE_WIRE_INS`. The first implementation may use 32 `SET_WIRE_IN` commands followed by one update command; a later batch command can optimize this without changing the public API.

### Wire-Out caching

`UpdateWireOuts()` captures and retrieves all 32 Wire-Out values into a host cache. `GetWireOutValue()` performs no I/O and returns a cached value. The implementation must track cache validity rather than silently returning an uninitialized value.

### Trigger behavior

- `ActivateTriggerIn(ep, bit)` validates `bit < 32` and sends `1u << bit` as the data mask.
- `UpdateTriggerOuts()` captures and retrieves all 32 Trigger-Out values.
- `IsTriggered()` checks the host cache and performs no I/O.

### Basic pipes

Version 0.1 accepts byte buffers whose lengths are multiples of four. This explicit restriction prevents silent truncation at the 32-bit Stage 7.1 boundary:

```text
okCore.host_cmd_length = usb_byte_length / 4
```

Zero-length transfers complete without a bulk transfer or endpoint strobe. A null data pointer is valid only for a zero-length transfer.

### Register Bridge access

`WriteRegister(address, value)` and `ReadRegister(address, value)` use operations `0x7` and `0x8`. The register address occupies `Command.address`, the write value occupies `Command.data`, and the endpoint and length fields are zero. These methods exercise the public host API and mock transport, and Register Bridge write/readback is also covered by both RTL simulations. Physical register-capable FPGA endpoint integration remains future work and does not require the CPG wrapper.

### Block-throttled pipes

`WriteToBTPipeIn()` and `ReadFromBTPipeOut()` expose operations `0xB` and `0xC`. Their public `block_size_bytes` argument uses bytes, just like the buffer length. It must be four-byte-aligned and nonzero for a nonempty transfer. The host converts it before encoding the command:

```text
okCore block size = public block_size_bytes / 4
okCore total size = public length / 4
```

Thus `command.data` is a block size in 32-bit words, while `command.length` and `response.transferred` remain byte counts on the USB protocol boundary. A final partial block is permitted when the total length is smaller than the block size. Zero-length calls do not generate a bulk phase; a zero block size is accepted only for those calls. Actual block-throttled endpoint availability remains an FPGA integration property.

## 5. Command packet: 24 bytes

All multibyte fields are little-endian. Compilers must not transmit native C/C++ structures directly.

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | Magic `'M'` (`0x4D`) |
| 1 | 1 | Magic `'T'` (`0x54`) |
| 2 | 1 | Protocol major version |
| 3 | 1 | Operation |
| 4 | 1 | Endpoint |
| 5 | 1 | Flags; zero in v0.1 |
| 6 | 2 | Header size; 24 |
| 8 | 4 | Host-generated sequence number |
| 12 | 4 | Register address; otherwise zero |
| 16 | 4 | Length; bytes for pipes/configuration, otherwise zero |
| 20 | 4 | Wire/register/trigger data; block-throttled block size in 32-bit words |

The sequence number detects stale or mismatched responses. USB provides packet integrity, so no additional checksum is defined.

Use `metoo_command_encode()` and `metoo_command_decode()` from `protocol_codec.h` rather than casting packet bytes to a structure. The decoder validates the prefix, version, header size, and flags, and modifies its native output only after full validation. Opcode-specific validation remains the command handler's responsibility.

## 6. Response packet: 16 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | Magic `'M'` |
| 1 | 1 | Magic `'T'` |
| 2 | 1 | Protocol major version |
| 3 | 1 | `metoo_status_t` status |
| 4 | 4 | Matching sequence number |
| 8 | 4 | Returned value |
| 12 | 4 | Transferred byte count |

A final response is produced only after the command and its associated data phase complete or fail. An asynchronous device may return a 16-byte `Busy` response with the outstanding sequence number; this does not consume the transaction. `READ_FROM_PIPE_OUT` returns stream data through bulk IN, not through the 16-byte response.

Use `metoo_response_encode()` and `metoo_response_decode()` for this packet. Unknown response status values are rejected as protocol errors. C++ backends use the wrappers in `metoo/protocol_codec.hpp`, which call the same C implementation rather than maintaining a separate format.

## 7. Provisional USB mapping

- Submit command: device-directed vendor OUT request on EP0, request `0x4D`, 24-byte payload.
- Retrieve response: device-directed vendor IN request on EP0, request `0x4E`, 16-byte payload.
- Pipe In data: bulk OUT endpoint `0x01`.
- Pipe Out data: bulk IN endpoint `0x81`.
- Default timeout: 5000 ms, overridable per transaction.

These USB assignments are metoo defaults, not recovered Opal Kelly values. VID/PID, USB descriptors, and final endpoint assignments remain firmware configuration decisions.

Transaction order:

```text
No data:
  SUBMIT_COMMAND -> GET_RESPONSE

Host-to-device data:
  SUBMIT_COMMAND -> exact-length bulk OUT -> GET_RESPONSE

Device-to-host data:
  SUBMIT_COMMAND -> exact-length bulk IN -> GET_RESPONSE
```

`WireUsbTransport` polls `Busy` responses at approximately 1 ms intervals, while applying the transaction's total timeout across all response requests. Every Busy packet must have the matching sequence. Busy-timeout leaves the device command outstanding and therefore requires close/reopen recovery. The public `FrontPanel` API remains synchronous.

A short bulk transfer is an error in v0.1. `WireUsbTransport` still retrieves a final device response after a short data phase and checks that its transferred-byte count matches the actual bulk count. Timeout or another hard I/O failure places the transport in a recovery-required state; subsequent transactions return `InvalidState` until the device is closed and reopened. Device-reported failures travel in `Response.status` rather than being confused with host I/O errors.

## 8. Byte order at the FPGA boundary

Pipe buffers are byte arrays on the host. When packing each group of four bytes into a 32-bit word:

```text
byte 0 -> bits  7:0
byte 1 -> bits 15:8
byte 2 -> bits 23:16
byte 3 -> bits 31:24
```

Pipe Out uses the inverse mapping. FX3/FPGA firmware and RTL must not depend on host CPU endianness.

## 9. Native libusb adapter

`metoo::LibUsbIo` implements `IUsbIo` with the synchronous libusb-1.0 API. Its public header does not expose libusb types. The caller supplies the metoo firmware VID/PID and interface number; the test identifiers are not firmware defaults, and no Opal Kelly identifiers are assumed.

Typical composition is:

```cpp
auto usb = std::make_unique<metoo::LibUsbIo>(vendor_id, product_id);
auto wire = std::make_unique<metoo::WireUsbTransport>(std::move(usb));
metoo::FrontPanel panel(std::move(wire));
```

The adapter lazily creates one libusb context, filters enumeration by VID/PID, and selects either the first match or an exact serial string. An empty serial selects the first match. If descriptor strings cannot be read because the device cannot be opened, enumeration still reports the VID/PID match with empty strings. `Open()` claims the selected interface in the active configuration. `Close()` releases the interface, closes the handle, and exits the context; a later call can initialize and reopen cleanly. Interface release errors cannot be returned by the `noexcept` close operation, but cleanup still completes.

Control requests are device-directed vendor requests with zero `wValue` and `wIndex`. The adapter checks null buffers and rejects control lengths above `uint16_t` and bulk lengths above the libusb signed `int` limit before calling libusb. Control OUT must return the full requested size. Control IN reports its actual size so the wire layer can classify a truncated fixed response as a protocol error. Bulk IN/OUT report `ShortTransfer` with the actual byte count, allowing `WireUsbTransport` to retrieve the final response. Timeout, cancellation, no-device, busy, unsupported, invalid-parameter, and other libusb failures map to distinct metoo errors where such a mapping exists.

The adapter does not select another USB configuration, automatically detach a kernel driver, or alter system device permissions. A claim failure such as `Busy` must be resolved by the application/system setup. CMake creates `metoo::libusb_io` only when the real libusb header and library are found. The sandbox test target compiles the same adapter source against a minimal API-compatible fake and runs the full chain:

```text
FrontPanel -> WireUsbTransport -> LibUsbIo
           -> fake libusb ABI -> EmulatedUsbIo -> MockUsbTransport
```

The production target was also compiled and linked against a locally built genuine libusb 1.0.27 installation with strict warnings enabled. The libusb include directory is marked `SYSTEM` because that release uses zero-length arrays in C++ declarations; this suppresses third-party pedantic diagnostics without weakening checks on metoo source files. A normal host build is:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

All fifteen base CTest tests pass when Python 3 is available, plus the optional sixteenth `okcore_cpp_rtl_co_sim` and seventeenth `fx3_transport_rtl_integration` tests when Icarus Verilog is available. Runtime `libusb_init()` in this sandbox returns `LIBUSB_ERROR_OTHER`, so physical enumeration and transfer behavior remain unverified. The fake-libusb tests and genuine-library build do not replace testing the real FX3 descriptors, firmware, USB host controller, operating-system permissions, and hardware.

## 10. FX3 EP0 handler and Cypress callback boundary

`metoo_fx3_ep0` consumes the same 24-byte commands and produces the same 16-byte responses as the host wire transport. It contains no Cypress SDK calls and no dynamic allocation, so it can be tested on the host and later linked into the FX3 firmware.

Its state machine is:

```text
IDLE
  -> command decoded and validated
  -> AWAIT_BULK_OUT, AWAIT_BULK_IN, EXECUTING, or RESPONSE_READY
  -> worker advances EXECUTING when asynchronous
  -> RESPONSE_READY
  -> response retrieved
  -> IDLE
```

Only one command may be outstanding. A second submission returns `Busy`; a response requested during a required data phase also returns `Busy`. Invalid decoded commands produce an error response with the submitted sequence number. Packets that cannot be decoded are rejected immediately.

The original synchronous backend remains available for compatibility tests. `metoo_fx3_init_async()` instead connects the nonblocking executor: submission or bulk-buffer acceptance enters `EXECUTING`, and `metoo_fx3_poll()` advances one action from the application worker. A response request during execution returns a sequence-matched `Busy` packet without consuming the job. The generic asynchronous Pipe-Out path can start on the first bulk-IN offer; the production DMA application instead prefetches immediately after EP0 command acceptance. Completion retrieval requires the same buffer identity and capacity. A backend failure becomes a device error response; transferred-byte counts are checked before the final response.

The Cypress application now implements the EP0 and cancellation mappings:

```text
EP0 vendor OUT request 0x4D -> metoo_fx3_submit_command()
EP0 vendor IN request 0x4E  -> metoo_fx3_get_response()
USB reset/disconnect        -> metoo_fx3_cancel()
```

Step 3A connects the production Cypress DMA application to these protocol calls:

```text
USB DMA producer event      -> metoo_fx3_app_notify_bulk_out()
EP0 Pipe-Out acceptance     -> metoo_fx3_bulk_in_at() prefetch
USB bulk-IN NAK event       -> metoo_fx3_app_notify_bulk_in() fallback
Application worker          -> nonblocking DMA buffer operations and response polling
```

The custom GPIF project and FPGA-side `okCore` adapter still have separate structural and cycle-level tests. Connecting the compiled DMA application path to a validated, running GPIF configuration is Step 3B; no physical FPGA effect is claimed by the software/fake integration.

## 11. Cypress USB application and provisional identity

`metoo_fx3_app` wraps the SDK-independent handler in the actual Cypress USB setup and event callbacks. A vendor OUT request receives exactly 24 bytes with `CyU3PUsbGetEP0Data()` and submits them to the protocol handler. A vendor IN request produces exactly 16 bytes with `metoo_fx3_get_response()` and sends them with `CyU3PUsbSendEP0Data()`. Incorrect direction, recipient, request, value, index, or length is left unhandled so the SDK stalls the request. A second outstanding command and a response requested during a required bulk phase are also rejected.

The application registers 11 descriptors covering SuperSpeed, high speed, full speed, BOS, device qualifier, language, manufacturer, product, and serial strings. Both bulk addresses are checked against the shared protocol constants. `SET_CONFIGURATION` configures bulk endpoints with 64/512/1024-byte packets according to the active speed. Reset, disconnect, endpoint-halt cleanup, and shutdown cancel protocol state and disable or flush endpoints as appropriate.

The provisional identity is:

```text
VID:PID       04B4:00F1
Manufacturer  Metoo
Product       Metoo FX3 FrontPanel
Serial        METOO-0001
Interface     0, configuration 1
Bulk OUT/IN   0x01 / 0x81
```

This is the Cypress AN65974 example identity, used only for initial bench enumeration. It is not an assigned metoo product VID/PID and must be replaced before distribution or any deployment where another Cypress example device may be present. The fixed prototype serial also assumes only one bench device; unique per-unit serialization is future work.

`metoo_fx3_main.c` provides a minimal device/ThreadX bootstrap. `METOO_FX3_BACKEND=0` selects the asynchronous mock and remains the default; `METOO_FX3_BACKEND=1` selects the production DMA application. The worker calls `metoo_fx3_app_poll()` with `CyU3PGetTime()` and sleeps briefly between polls. The mock default is deliberate: EP0 enumeration, delayed command execution, timeout, and cancellation can be exercised without pretending that FPGA hardware exists. Production DMA selection requires `METOO_FX3_GPIF_CONFIG_HEADER` to name the real generated header, so a missing configuration cannot silently turn into a fictional GPIF implementation. Step 3A does not yet call `CyU3PGpifLoad()` or start GPIF; real FPGA effects remain Step 3B/hardware work.

`firmware/fx3/Makefile` defines the Cypress SDK application build. Set `FX3FWROOT`, `ARMGCC_INSTALL_PATH`, and `ARMGCC_VERSION` for the local SDK/toolchain installation. Use `METOO_FX3_BACKEND=mock` (the default) or `METOO_FX3_BACKEND=dma`; the DMA selection also accepts `METOO_FX3_GPIF_INCLUDE_DIR` and requires `METOO_FX3_GPIF_CONFIG_HEADER`. The application and DMA transport sources pass strict compilation against genuine Cypress SDK declarations with `__CYU3P_TX__=1` and `CYU3P_FX3=1`. No ARM ELF or boot image is claimed in this environment because the ARM compiler and Cypress link libraries are not installed, and no generated GPIF header has been produced or included.

## 12. Device-management operations

`GET_DEVICE_INFO`, `IS_FRONTPANEL_ENABLED`, `RESET_FPGA`, `CONFIGURE_BEGIN`, and `CONFIGURE_END` are reserved. Their values are present to keep them outside the core opcode range, but their detailed payloads and FPGA-configuration mechanism remain board-specific design work.

No Opal Kelly VID/PID or proprietary configuration protocol should be assumed.

## 13. Error and recovery rules

- Invalid endpoint, mask, length, or null buffer: reject before USB I/O.
- Calls requiring an open device: return `NotOpen`.
- Unknown operation or malformed packet: `InvalidCommand` or `ProtocolError`.
- Device response sequence mismatch: `ProtocolError`.
- USB stall or failed transfer: preserve the transport error; do not convert every failure to a generic device error.
- After timeout/cancellation, require transport-level recovery before another command.
- A failed transaction invalidates any cache snapshot it was expected to update.

## 14. C-to-RTL contract and co-simulation

The real backend must preserve this mapping at the metoo FPGA transport/`okCore`-compatible boundary. The CPG wrapper is optional reference material and is not required for the metoo product:

| Metoo field | `okCore` interpretation |
|---|---|
| `op` in `0x0`–`0xC` | Forward unchanged to `host_cmd_op`; device operations `0x80+` never enter the four-bit core operation field |
| `endpoint` | Forward to `host_cmd_ep`; availability must be checked against the configured endpoint subsystem |
| `address` | Forward to `host_cmd_regaddr` for Register Bridge operations |
| `length` | Bytes on USB; divide by four for `host_cmd_length` on pipe operations |
| `data` for block-throttled pipes | Already a block size in 32-bit words; forward without a second conversion |
| Pipe-In bytes | Pack each four bytes into one little-endian `host_tx_data` word and honor `host_tx_ready` |
| Pipe-Out words | Accept `host_rx_valid/ready`, then unpack each word into four little-endian bytes |
| Core response | Wait for `host_rsp_valid`, map `host_rsp_data` to the response value, map `host_rsp_error`, and assert `host_rsp_ready` |

Only one core command may be outstanding. The core response remains valid until accepted. `okCore` has no timeout, cancellation, or endpoint-capability discovery mechanism; those remain responsibilities of the real firmware/FPGA transport design. A stall must not be represented as a successful transfer.

`host/cpp/tests/okcore_co_sim_vectors.cpp` drives the current public C++ API through the stateful mock and emits 106 native commands. The vector writer performs the specified byte-to-word conversion and little-endian word packing. `fpga/stage71/tests/okcore_co_sim_tb.v` then drives the actual Stage 7.1 `okCore` and endpoint RTL through the valid/ready interfaces and checks responses, stream words, Wire/Trigger effects, Register readback, and block strobes.

The simulation covers all 32 Wire-In writes plus update, all 32 Wire-Out reads plus update, Trigger-In, all 32 Trigger-Out reads plus update, Register write/read, standard Pipe-In/Out, and block-throttled Pipe-In/Out. Block-throttled examples include final partial blocks. The sixteenth CTest test is enabled when `iverilog` and `vvp` are available; `METOO_IVERILOG_BASE` optionally selects a non-system Icarus installation.

This is transaction-level co-simulation against `okCore`, not a simulation of the final CPG top, a generated GPIF configuration, DMA, physical USB, or FPGA pins. Successful-path endpoint behavior is covered; hardware timeout/cancellation and unsupported-endpoint policy remain backend work.

## 15. Asynchronous FX3 executor foundation

`metoo_fx3_async` is the SDK-independent execution layer shared by the asynchronous mock and the production DMA/GPIF/`okCore` transport. It deliberately does not call the transport from `metoo_fx3_async_submit()`: submission records one job, and each `metoo_fx3_async_poll()` performs at most one nonblocking transport action. A Cypress application worker can therefore advance hardware without waiting inside a USB callback.

The transport separates endpoint validation, command start, TX chunks, RX chunks, response polling, and cancellation. `begin` and response polling report `Busy` while pending. Transfer callbacks may consume/produce partial chunks; `ShortTransfer` permits a final partial RX chunk. Invalid callback counts, impossible transferred-byte counts, missing required callbacks, and invalid response statuses become `ProtocolError` or `InvalidState` rather than silent success. Capability rejection produces `Unsupported` before hardware start.

Timeout arithmetic uses unsigned 32-bit subtraction and therefore handles tick wraparound when intervals are shorter than half the counter range. A timeout cancels started hardware and produces a `Timeout` response. Explicit teardown cancellation discards the job and releases retained buffer pointers. Collection of a completed response also releases those pointers and permits reuse. The caller owns TX/RX storage and must keep it valid until response collection or cancellation.

The executor performs no allocation and contains no Cypress calls. EP0 and application integration is now present. The application protects each short protocol-state access with a C11 atomic try-lock: a contending USB request is rejected rather than risking an interrupt-context deadlock, while the worker receives `Busy` and retries. Disconnect/reset cancellation that cannot acquire the lock is recorded as pending and consumed by the worker. The lock never surrounds a hardware wait. This policy and its transient request rejection must be reconsidered when final Cypress callback-context and host retry requirements are frozen.

The firmware bootstrap now uses the asynchronous mock transport and worker loop. The synchronous application initializer remains for legacy behavior tests. The async mock defers logical execution until worker polling and supports delayed begin/response, cancellation, and short transfers. No real DMA channel, GPIF state machine, FPGA transport adapter, or hardware timeout is claimed by this integration.

## 16. Production Cypress DMA transport and Pipe-Out availability

`firmware/fx3/src/metoo_fx3_dma_transport.c` implements `metoo_fx3_async_transport_t` with real Cypress DMA API calls. It is production-bound source, but its current verification is at the API-compatible fake-DMA level. `metoo_fx3_dma_start()` creates four channels and starts infinite transfers with `CyU3PDmaChannelSetXfer(channel, 0)`:

| Channel | Default producer → consumer | Cypress type | Purpose |
|---|---|---|---|
| Command | `CPU_SOCKET_PROD` → `PIB_SOCKET_0` | `MANUAL_OUT` | Encode and submit one 24-byte core command |
| Response | `PIB_SOCKET_1` → `CPU_SOCKET_CONS` | `MANUAL_IN` | Retrieve and decode one 16-byte core response |
| Pipe-In | `UIB_SOCKET_PROD_1` → `PIB_SOCKET_2` | `MANUAL` | Forward USB producer buffers to GPIF without a CPU copy |
| Pipe-Out | `PIB_SOCKET_3` → `UIB_SOCKET_CONS_1` | `MANUAL` | Commit available GPIF buffers to the USB consumer without a CPU copy |

The default command buffers are 64 bytes with count two; pipe buffers are 1024 bytes with count four. These sockets and buffer sizes are configuration defaults, not a generated GPIF II design. All endpoint masks and Register Bridge capability default to disabled, so a board/application must explicitly advertise only endpoints that actually exist.

Every `CyU3PDmaChannelGetBuffer()` uses `CYU3P_NO_WAIT`. A Cypress timeout maps to `Busy`; other SDK failures map to `IoError` and are retained in `metoo_fx3_dma_last_error()`. Command submission divides pipe byte lengths by four before encoding the 24-byte packet, while block-throttled `Command.data` remains an already-converted word count. Response `transferred` remains a byte count. Device-management operations `0x80+` and disabled endpoints are rejected before any command reaches the core channel.

Pipe-In obtains the USB producer's existing DMA buffer and commits that buffer to the GPIF consumer. Pipe-Out first obtains a GPIF-produced buffer and only then calls `CyU3PDmaChannelCommitBuffer()` for the USB consumer. Therefore a pending host bulk-IN offer commits no USB data while GPIF has no data available. The asynchronous executor's `rx_data` pointer is a lifetime/identity token for this zero-copy path, not a CPU copy destination.

A DMA buffer smaller than the remaining transfer is not by itself a short transfer. Multiple buffers can satisfy one large pipe transaction. `ShortTransfer` is reported only when a partial buffer carries Cypress `CY_U3P_DMA_BUFFER_EOP`; reaching the requested byte count completes normally regardless of EOP. The custom GPIF/FPGA transport must preserve this end-of-transfer contract. Oversized buffers are discarded as protocol violations rather than silently truncating data.

Cancellation resets each active channel and restarts its infinite transfer. Stop resets and destroys created channels, including partial cleanup after creation or `SetXfer` failure. No dynamic allocation is used.

Twelve DMA behavioral groups run the same production source through the real asynchronous executor and an API-compatible Cypress fake. They verify safe defaults, four-channel configuration, creation/startup failure cleanup, endpoint masks, command conversion, response decoding, nonblocking timeouts and hard errors, zero-copy Pipe-In, multi-buffer and short transfers, the no-commit-before-GPIF-data rule, cancellation/restart, and not-ready behavior. The source also compiles with strict C11 warnings against the genuine Cypress SDK declarations.

Step 3A integrates this transport into the Cypress application and adds explicit DMA backend selection, while retaining the asynchronous mock as the default. Selecting that backend is not hardware activation: no real generated configuration header, `CyU3PGpifLoad()`/GPIF-start sequence, ARM ELF/boot image, or physical USB/GPIF/FPGA validation is claimed.

## 17. Production FX3 DMA/application integration: Hardware MVP Step 3A

`metoo_fx3_app_init_dma()` configures the four-channel transport with Pipe producer-event notifications and installs the asynchronous executor above it. USB `SET_CONFIGURATION` configures both bulk endpoints before creating and starting the DMA channels. Repeated configuration first cancels the old protocol job and stops old channels; stop, disconnect, reset, shutdown, USB initialization failure, endpoint configuration failure, and DMA start failure clean up their respective resources. Safe-default endpoint capabilities remain disabled until a board port explicitly enables them.

The event path avoids blocking Cypress DMA callbacks and avoids losing a notification when the short protocol try-lock is contended:

```text
Pipe-In:
  USB DMA producer event
      -> MetooFx3DmaEventCB()
      -> metoo_fx3_app_notify_bulk_out()
      -> deferred bulk_out_pending flag if the protocol lock is contended
      -> worker starts the asynchronous executor
      -> worker performs nonblocking GetBuffer/CommitBuffer operations

Pipe-Out:
  EP0 command accepted
      -> immediate prefetch through AppBulkInLocked()
      -> worker submits the command and polls the GPIF-to-USB DMA channel
      -> no USB commit until GPIF supplies data
      -> worker releases async_rx_pending after completion
```

Duplicate Pipe-In producer notifications do not resubmit a command once the transaction has left `AWAIT_BULK_OUT`. USB bulk-IN NAK events are registered only as a fallback notification; correct Pipe-Out operation does not depend on receiving one NAK per host request. Command and response channels remain worker-polled. Cypress owns all Pipe payload buffers, while `bulk_out_token` and `bulk_in_token` are stable identity tokens rather than storage for USB data.

Seven production application test groups exercise safe capabilities, control commands and Busy responses, repeated configuration and shutdown, multi-buffer Pipe-In, Pipe-Out backpressure, partial-EOP short transfers, callback lock contention, disconnect cancellation and reuse, DMA creation failure cleanup, and second-endpoint configuration failure cleanup. The same production sources compile against genuine Cypress declarations. These tests use API-compatible fakes and do not establish Cypress DMA-register behavior, GPIF timing, ARM image linking, or physical USB/FPGA operation.

## 18. Custom GPIF II Designer project: Hardware MVP Step 1

`firmware/fx3/gpif/metoo_gpif.cydsn/metoo_gpif.cyfx` is the editable project for the custom metoo parallel interface. Its state-machine structure follows the Cypress AN65974 synchronous slave-FIFO reference; the interface names, four ready flags, channel contract, and verification are metoo-specific. No Opal Kelly implementation material is used. The project is a draft pending validation by GPIF II Designer, not a claim that a working GPIF register configuration has already been generated.

The external interface is synchronous, positive-edge, externally clocked, little-endian, and 32 bits wide. Two address bits select the active thread, matching the four production DMA sockets:

| `A[1:0]` | Thread/socket | Direction | Ready flag | Meaning when asserted low |
|---|---|---|---|---|
| `00` | 0 / `PIB_SOCKET_0` | FX3 → FPGA command read | `METOO_CMD_READY_N` / GPIO 21 | Command data is available |
| `01` | 1 / `PIB_SOCKET_1` | FPGA → FX3 response write | `METOO_RSP_READY_N` / GPIO 22 | Response buffer space is available |
| `10` | 2 / `PIB_SOCKET_2` | FX3 → FPGA Pipe-In read | `METOO_PIPE_IN_READY_N` / GPIO 23 | Pipe-In data is available |
| `11` | 3 / `PIB_SOCKET_3` | FPGA → FX3 Pipe-Out write | `METOO_PIPE_OUT_READY_N` / GPIO 25 | Pipe-Out buffer space is available |

Thus Pipe-Out readiness is backpressure to the FPGA, not a claim that USB already has data. Host-side USB data availability remains governed by the DMA transport: a USB consumer buffer is committed only after GPIF has supplied data.

The active-low controls are `METOO_CS_N` (GPIO 17), `METOO_WR_N` (GPIO 18), `METOO_OE_N` (GPIO 19), `METOO_RD_N` (GPIO 20), and `METOO_EOP_N` (GPIO 24). The model retains the reference slave-FIFO read, write, short-packet, zero-length-packet, idle, and delay states, with metoo signal names and four per-thread DMA-ready flags. `METOO_EOP_N` commits a final or partial FPGA→FX3 write. On the 32-bit bus, a command occupies six words and a response occupies four words; pipe lengths are the already-converted 32-bit word counts.

The timing file contains 100 MHz scenarios for all four threads. That value is only a Designer simulation input, not a validated operating-frequency claim. Board timing, signal integrity, FPGA pin assignment, and actual throughput require the hardware design and physical tests.

Nine Python structural tests validate the XML project documents, interface settings, unique pin/flag mapping, state actions, full/short/zero-length transitions, model/view consistency, timing scenarios, removal of reference signal names, and DMA socket agreement. These tests do not execute GPIF II Designer or prove generated register values.

Before firmware activation, a developer must open the `.cyfx` project in GPIF II Designer, inspect the state machine and I/O matrix, build the project, and review the actual generated `metoo_gpif2config.h`. Only that real output may be used with `CyU3PGpifLoad()` and `CyU3PGpifStart()`. No hand-written substitute header is included. Step 3A's DMA backend selection requires the real header name but does not manufacture the header or perform those GPIF calls. The generated configuration, its timing behavior, GPIF load/start integration, and physical production activation remain separate Step 3B/hardware work.

## 19. FX3-facing FPGA transport adapter: Hardware MVP Step 2

`fpga/transport/rtl/metooFx3Transport.v` is original, intended-synthesizable Verilog between the metoo GPIF channel contract and the Stage 7.1 `okCore` host interface. It is not GPIF II Designer output and contains no Opal Kelly implementation material. The adapter performs one outstanding transaction at a time:

1. Read six little-endian 32-bit command words on thread 0.
2. Validate the 24-bit prefix/version, 24-byte header size, zero flags, and core opcode range.
3. Offer the decoded command to `okCore` with `host_cmd_valid/ready`.
4. For Pipe-In, read each word on thread 2, hold it stable, and wait for `host_tx_ready`.
5. For Pipe-Out, accept one word with `host_rx_valid/ready`, then write it on thread 3 only when response buffer space is available.
6. Wait for the core response and write four response words on thread 1, preserving the command sequence number.
7. Convert the internally counted pipe words back to bytes for `Response.transferred`; control and register responses report zero transferred bytes.

The response header uses the same `'M'`, `'T'`, version-one prefix as the host codec. Malformed commands return `ProtocolError` without entering the core. Unsupported opcodes return `InvalidCommand`. Core errors map to `DeviceError`; a nonempty block-pipe command with zero block size is sent directly to the core-response wait so it cannot deadlock in a data-streaming state. Zero-length pipes generate no stream handshake.

The GPIF-facing state machine uses explicit SETUP and CAPTURE/HOLD phases. Read data is sampled in CAPTURE. Write data and CS remain stable through HOLD, while EOP is asserted with WR during the final word's SETUP phase. Each word consumes two adapter clocks. This is the cycle-level convention tested here; it is **not** a claim that the editable GPIF project samples or acknowledges the signals correctly. GPIF II Designer timing analysis must confirm or revise this contract before production activation.

`fpga/transport/tests/metoo_fx3_transport_tb.v` instantiates the adapter, the actual Stage 7.1 `okCore`, and Wire, Trigger, Pipe, block-pipe, and Register Bridge endpoints. Its FX3 model exercises initial and continuing backpressure on all four channels. The 18 transactions cover:

- Wire-In set/update and Wire-Out update/readback.
- Trigger-In, Trigger-Out update/readback, and trigger-mask verification.
- Register write/readback.
- Standard and block-throttled Pipe-In/Out with exact word data, transfer counts, EOP, and block-strobe checks.
- Zero-length standard pipes.
- Malformed prefix, unsupported opcode, and a nonempty block pipe with zero block size.

Every response is checked for prefix, status, sequence, value, and transferred-byte count. Successful pipes must produce exactly the requested endpoint and GPIF word counts; the intentional early block-pipe error must produce no stream data. The testbench is transaction/cycle-level and does not model Cypress DMA registers, GPIF propagation delays, FPGA pins, signal integrity, or physical USB. The optional CPG RTL is not instantiated or required.

The sixteenth CTest test, `fx3_transport_rtl_integration`, is enabled with the same Icarus Verilog discovery as the existing co-simulation. `cmake/RunFx3TransportSim.cmake` lists the required core and endpoint modules explicitly so the adapter test cannot accidentally depend on CPG sources.

## 20. Verification and next implementation step

The implemented host library and mock pass 12 behavioral test groups covering:

1. Device enumeration, opening, closing, and ownership.
2. Explicit `NotImplemented` behavior without a native backend.
3. Wire-In caching, masks, command count, sequence numbers, and update ordering.
4. Wire-Out cached snapshots and readback.
5. Trigger masks and cached Trigger-Out state.
6. Basic pipe validation, data integrity, and zero-length transfers.
7. Short pipe transfers and actual transferred-byte counts.
8. Register address/data mapping and readback.
9. Block-throttled pipes, validation, short transfers, and byte-to-word block-size conversion.
10. Timeout, device-error, sequence-mismatch, and cache-invalidation behavior.
11. FPGA configuration, FrontPanel status, and reset behavior.
12. Direct mock protocol validation and error-string handling.

The shared codec now passes 5 C test groups and 4 C++ wrapper test groups. Known vectors verify every byte of a Pipe-In command and a device-error response. Additional tests cover little-endian helpers, short/null buffers, bad magic, unsupported versions, incorrect header sizes, nonzero flags, unknown response statuses, and the guarantee that failed decodes leave the output unchanged.

The wire path now passes 10 additional integration groups. These run the public `FrontPanel` API through `WireUsbTransport`, the shared codec, and `EmulatedUsbIo`. They verify control and configuration transfers, register and block-pipe encoding, bulk event ordering, pipe data integrity, short-transfer response retrieval, device errors, sequence mismatch, hard-failure recovery, malformed responses, input validation, bounded Busy-response polling, and one-outstanding-command enforcement.

The FX3 handler now passes 9 C test groups covering control operations, command/busy state, both bulk directions, short transfers, malformed and invalid commands, FPGA configuration, cancellation, backend execution errors (including bulk OUT), response-buffer rules, and zero-length/block-pipe behavior.

The libusb adapter passes 11 additional groups covering discovery/filtering and context lifetime, serial selection, direct control-request fields and payloads, standard and extended FrontPanel integration, short-transfer response retrieval, timeout recovery, libusb error mapping, argument and size validation, setup/claim failures, interface selection, and cleanup after release errors. The complete existing suite and the new tests are compiled with strict C11/C++17 warnings as errors and run with AddressSanitizer and UndefinedBehaviorSanitizer.

The Cypress application passes 10 test groups with 101 checks covering descriptor integrity, registration, endpoint speeds, command/response flow, malformed requests, busy state, disconnect cancellation, device errors, halt cleanup, SDK failures, single callback ownership, and firmware bootstrap. The asynchronous executor adds 10 test groups covering deferred start, delayed begin/completion, capabilities, full and short chunked transfers, tick-wrap timeout, cancellation/reuse, callback failures, and protocol violations. Six asynchronous EP0 groups and three asynchronous application groups verify worker completion, Busy packets, both pipe directions, short reads, timeout, buffer identity, lock contention, and deferred disconnect cancellation. Seven production application groups cover DMA/event integration and lifecycle behavior. The application and DMA transport sources compile against the genuine Cypress declarations. The project has fifteen base CTest tests when Python 3 is available and two more when both RTL simulations are enabled. The complete strict build passes 17/17 tests, including 12 DMA transport groups, nine GPIF project checks, the 106-command public-API/`okCore` co-simulation, and the 18-command FX3-transport/`okCore` integration simulation.

The next integration work is Hardware MVP Step 3B: GPIF II Designer validation/generated output, timing review of the adapter sampling contract, and actual `CyU3PGpifLoad()`/GPIF-start integration before physical production activation. CPG is not required. An ARM/SDK firmware-image build remains a Cypress development-machine task. Real bulk-pipe operation must not be inferred from the editable GPIF project, structural XML tests, extended public API, mock transfers, fake-Cypress application/DMA tests, genuine-header compilation, successful transaction-level co-simulation, or the adapter integration simulation.
