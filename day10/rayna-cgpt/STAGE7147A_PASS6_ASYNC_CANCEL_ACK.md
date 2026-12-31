# Stage 7.14.7A Pass 6 — asynchronous Pipe-In cancellation acknowledgement

Date: 2027-01-01

## Scope

Pass 6 replaces Pass 5's active Pipe-In fail-closed-only cancellation behavior with a nonblocking, sequence-matched FX3-to-FPGA cancellation handshake. It changes production C source and FPGA RTL source; it is not a test-only pass.

The cancellation path is for an already-started standard or block-throttled Pipe-In transaction. Other operations retain their existing cancellation behavior.

## Internal descriptor

A dedicated internal command-header opcode is reserved:

| Field | Value |
|---|---|
| Opcode | `0xE` (`METOO_INTERNAL_OP_PIPE_IN_CANCEL`) |
| Endpoint | Original active Pipe-In endpoint |
| Sequence | Original active Pipe-In sequence |
| Length | `0` words |
| Data | `0x5043414E` (`PCAN`) |

The descriptor is internal to the FX3/FPGA GPIF transport. It is not submitted through the host's public command API and is not forwarded into the `okCore` command FIFO.

## Cancellation flow

1. The EP0/application lifecycle requests cancellation without clearing the active command or its buffer ownership.
2. The async executor enters `METOO_FX3_ASYNC_CANCEL_BEGIN` and then `METOO_FX3_ASYNC_CANCEL_WAIT`.
3. The DMA backend writes the opcode-`0xE` descriptor to the existing command DMA channel.
4. The FPGA header receiver accepts opcode `0xE`. The GPIF/CDC integration consumes it locally and requires an exact match against the currently active Pipe-In sequence and endpoint.
5. A valid event sends a zero-word abort through the existing abort CDC FIFO to `okCore`. The Pipe-In client stops at its current accepted-word boundary.
6. The integration tags the original command's response metadata with `METOO_STATUS_CANCELLED` (`12`) and waits for the GPIF Pipe-In client to report completion.
7. The ordinary response path returns the original sequence and cancellation status to FX3.
8. FX3 accepts only a response whose sequence matches the active command and whose status is `METOO_STATUS_CANCELLED`.
9. Only after that matching acknowledgement does FX3 reset and re-arm its four DMA channels and release the active Pipe-In bookkeeping.

The USB application defers stop/restart teardown while this handshake is pending. The worker continues polling; USB callbacks do not wait synchronously for FPGA completion.

## Failure behavior

- A wrong sequence, wrong status, malformed response, transport error, or acknowledgement timeout fails closed.
- The recovery latch is set and active sequence bookkeeping is retained for diagnosis.
- No cancellation-path DMA reset or re-arm is attempted without the matching acknowledgement.
- A later coordinated FPGA/GPIF recovery and fresh transport initialization are required after a failed handshake.
- The FPGA accepts cancellation only for the currently active Pipe-In; a queued-but-not-started Pipe-In is not cancellable through this descriptor.

## Source changes

- `protocol/include/metoo/protocol.h`: internal opcode and `PCAN` magic.
- `firmware/fx3/include/metoo_fx3_async.h`, `src/metoo_fx3_async.c`: cancel begin/wait states, request/pending API, bounded ACK timeout, sequence/status validation.
- `firmware/fx3/include/metoo_fx3_ep0.h`, `src/metoo_fx3_ep0.c`: EP0 retains its active transaction while cancellation is pending.
- `firmware/fx3/include/metoo_fx3_dma_transport.h`, `src/metoo_fx3_dma_transport.c`: cancellation descriptor submission, response polling, post-ACK reset/re-arm, fail-closed timeout/error handling.
- `firmware/fx3/include/metoo_fx3_app.h`, `src/metoo_fx3_app.c`: deferred app stop/restart and USB shutdown while cancellation is pending.
- `fpga/stage75/rtl/metooCommandHeaderReceiver.v`: opcode `0xE` accepted by header framing.
- `fpga/stage712/rtl/metooFx3GpifCdcIntegration.v`: internal cancellation filtering, active sequence/endpoint matching, zero-word abort dispatch, and status-12 response metadata.
- `fpga/stage71/sim/tb_okcore_pipein_cancel.v`: core-level cancellation testbench authored.
- `fpga/stage75/sim/tb_metoo_command_header_receiver.v`: opcode-`0xE` header parsing coverage added; unsupported opcode moved to `0xF`.

## Verification performed in the ChatGPT sandbox

- CMake configure: PASS.
- Native C/C++ build: PASS.
- CTest: **16/16 PASS**.
- `metoo_fx3_async_tests`: **12 groups PASS**.
- `metoo_fx3_dma_transport_tests`: **16 groups PASS**.
- Stage 7.14.7A structural checks: **17/17 PASS**.
- Pass 2 structural checks: **11/11 PASS**.
- Pass 3 structural checks: **21/21 PASS**.
- Pass 6 structural checks: **18/18 PASS**.
- The production DMA test verifies that channel reset counters do not change before the ACK, checks the emitted opcode-`0xE` descriptor, injects a matching status-12 response, and then verifies reset/re-arm and transport reuse.
- Negative tests verify wrong-sequence rejection and cancellation timeout fail-closed behavior.

## Not verified

Icarus Verilog/`vvp` is not installed in this sandbox. The Stage 7.11 transfer-count, Stage 7.1 Pipe-In abort, new Pipe-In cancellation core testbench, and Stage 7.3 CDC simulations were therefore **SKIPPED**, not passed. An attempt to install Icarus did not succeed because the package was unavailable from the current apt package index.

Also outstanding:

- Full cycle-accurate simulation of the new opcode-`0xE` path through the active `metooFx3FrontPanelTop` / GPIF / CDC integration.
- Vivado 2021.1 elaboration, synthesis, CDC and timing analysis.
- Genuine Cypress FX3 SDK / ARM firmware build.
- GPIF II Designer validation and generated configuration/header review.
- Physical FX3 + XEM7310-A200 testing.

The 16/16 CTest result is native software/structural regression only. It is not proof of HDL simulation, a genuine FX3 firmware image, or physical hardware operation.

## Acceptance status

**Pass 6 source implementation and native regression: complete.**

**Stage 7.14.7A hardware-facing acceptance: pending the outstanding HDL and hardware validation above.** No Pass 7 is proposed by this report.
