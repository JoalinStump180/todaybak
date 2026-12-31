# Stage 7.14.1 — FX3 DMA Channel and Socket-Mapping Audit

## Scope
Audit only. No firmware, GPIF, FPGA RTL, or build files changed.

## Source set inspected
- `metoo_frontpanel_core_v2_stage713_verification.zip`
- Cypress FX3 SDK 1.3.5 source archive
- Cypress synchronous Slave FIFO example (`slavefifo_examples/slfifosync`)
- GPIF II Designer project/model included in the Stage 7.13 archive

## Existing four-channel topology

| Logical path | DMA type | Producer socket | Consumer socket | PIB socket | Intended GPIF thread |
|---|---|---|---|---:|---:|
| Command | MANUAL_OUT | CPU producer | PIB consumer | 0 | 0 |
| Response | MANUAL_IN | PIB producer | CPU consumer | 1 | 1 |
| Pipe-In | MANUAL | USB producer 1 | PIB consumer | 2 | 2 |
| Pipe-Out | MANUAL | PIB producer | USB consumer 1 | 3 | 3 |

Default buffer settings in `metoo_fx3_dma_transport.c`: command 64 bytes × 2 buffers; pipe 1024 bytes × 4 buffers. All channels use byte mode and `CyU3PDmaChannelSetXfer(..., 0)` for infinite transfer. The SDK header explicitly documents zero as infinite transfer.

## Findings

### F1 — Socket IDs and DMA directions are a coherent candidate

The selected PIB sockets 0–3 are valid P-port sockets. The SDK header says PIB sockets 0–15 can be producers or consumers. The four logical paths have distinct socket IDs and their producer/consumer directions match the intended data flow.

### F2 — Four-thread GPIF selection is represented in the current GPIF model

The current `gpif2model.xml` uses a two-bit address bus. Its `IN_ADDR` actions use `SampleAddressType=ThreadSelection`; the `DR_DATA`, `IN_DATA`, and `COMMIT` actions inspected do not contain a fixed `ThreadNumber`. This addresses the old fixed-Thread0 inconsistency noted in the earlier Stage 7.9 audit. It is still a project-model inspection, not a GPIF Designer generated-header or hardware validation.

### F3 — Firmware does not yet map GPIF threads to the intended PIB sockets

The SDK exposes `CyU3PGpifSocketConfigure(threadIndex, socketNum, watermark, flagOnData, burst)`. The current `metoo` firmware source does not call this API. The Cypress Slave FIFO example does call it after `CyU3PGpifLoad`. Therefore the logical mapping table is not yet fully established at runtime.

Required mapping, subject to GPIF Designer validation:
- thread 0 → PIB socket 0 (command)
- thread 1 → PIB socket 1 (response)
- thread 2 → PIB socket 2 (Pipe-In)
- thread 3 → PIB socket 3 (Pipe-Out)

### F4 — GPIF runtime initialization is still absent

`metoo_fx3_main.c` explicitly states that the DMA backend still needs matching `CyU3PGpifLoad` / GPIF start calls. No `CyU3PPibInit`, `CyU3PGpifLoad`, `CyU3PGpifSocketConfigure`, or `CyU3PGpifSMStart` calls were found in the current `metoo` FX3 C sources. The GPIF Designer generated header `metoo_gpif2config.h` is also absent from the Stage 7.13 archive.

### F5 — Infinite transfer configuration is intentional and SDK-supported

`CyU3PDmaChannelSetXfer` documentation states that a count of zero requests an infinite data transfer. Thus `SetXfer(channel, 0)` is not itself a defect. It still requires runtime testing for buffer lifecycle, reset, and cancellation behavior.

### F6 — Cypress's two-channel Slave FIFO example is not a direct replacement

The Cypress example demonstrates two MANUAL channels: USB producer → P-port consumer, and P-port producer → USB consumer. The `metoo` design adds two CPU-mediated command/response channels. Retaining four channels is architecturally reasonable if the GPIF state machine and FPGA arbiter implement the four logical paths and runtime thread/socket mapping is correct.

### F7 — 100 MHz / 32-bit GPIF burst setting needs deliberate configuration

The FX3 SDK `CyU3PGpifSocketConfigure` API documentation says the burst setting must be non-zero when GPIF uses a 32-bit bus at 100 MHz. The final burst value and watermark must be selected from the generated GPIF configuration and timing/flag behavior, not guessed from the default socket table.

## Verdict

**Topology: plausible. Runtime integration: incomplete. Hardware verification: not performed.**

Do not declare the four-channel transport production-ready yet. The next implementation task is to add a single, checked GPIF/PIB initialization sequence and explicitly configure the four thread-to-socket mappings before starting DMA channels.

## Next stage

Stage 7.14.2 should define and implement the FX3 initialization order:
1. Initialize PIB clock/interface.
2. Load the generated GPIF configuration.
3. Configure threads 0–3 to PIB sockets 0–3 with verified watermark/burst values.
4. Start the GPIF state machine.
5. Configure USB endpoints and create/start the four DMA channels in an order validated against the FX3 SDK and Cypress example.
6. Add error unwind so partial initialization leaves no live DMA channels or enabled endpoints.

The precise ordering of GPIF state-machine start versus DMA channel creation must be checked against the selected GPIF state machine and Cypress example before implementation; this audit does not assume a universal ordering.
