# Stage 7.14.2 — GPIF/PIB initialization integration

## Outcome

Added an FX3 GPIF initialization module and connected it to the production-DMA
startup path. The mock backend is unchanged.

## Startup order implemented

1. FX3 device and IO matrix initialization (`metoo_fx3_main.c`, before kernel entry).
2. Protocol/DMA transport object initialization (no hardware DMA channels created yet).
3. `CyU3PPibInit(CyTrue, &pib_clock)`.
4. `CyU3PGpifLoad(&CyFxGpifConfig)`.
5. `CyU3PGpifSMStart(RESET, ALPHA_RESET)` (names may be overridden at build time).
6. USB stack start and enumeration.
7. On USB SET_CONFIGURATION, the existing application configures bulk endpoints and
   starts the four DMA channels.

This ordering ensures PIB/GPIF are initialized before USB configuration can cause
DMA channels to be created with PIB sockets.

## Important socket-selection decision

The metoo GPIF model (`firmware/fx3/gpif/metoo_gpif.cydsn/projectfiles/gpif2model.xml`)
uses `IN_ADDR` with `SampleAddressType=ThreadSelection`. The state machine therefore
selects the active GPIF DMA thread from the two-bit address bus. The firmware must
not call `CyU3PGpifSocketConfigure()` to select those sockets: the SDK documents that
this API is for software-managed socket selection and reports an error when the
hardware/state machine manages it.

The four DMA channels continue to bind to PIB sockets 0, 1, 2 and 3. Their intended
thread correspondence is 0, 1, 2 and 3 respectively, consistent with the FX3 socket
number modulo-four thread mapping documented by Cypress.

## Clock configuration

The PIB clock settings match Cypress's synchronous Slave FIFO example:

- `clkDiv = 2`
- `clkSrc = CY_U3P_SYS_CLK`
- `isHalfDiv = CyFalse`
- `isDllEnable = CyFalse`

The metoo GPIF project declares a synchronous slave interface with external clock
source and a 32-bit data bus. This firmware setting does not itself prove the board
PCLK frequency or timing. The external PCLK must be verified on the actual FX3/FPGA
board and must respect the GPIF II 100 MHz maximum documented by Cypress.

## Files changed

- `firmware/fx3/include/metoo_fx3_gpif.h` — GPIF initialization interface.
- `firmware/fx3/src/metoo_fx3_gpif.c` — PIB init, GPIF load, state-machine start,
  and failure cleanup.
- `firmware/fx3/src/metoo_fx3_main.c` — invokes GPIF initialization before USB startup
  in the DMA backend only.
- `firmware/fx3/Makefile` — includes the new source file and updates build comments.

## Build contract

The DMA build still requires a GPIF II Designer-generated header supplied through
`METOO_FX3_GPIF_CONFIG_HEADER` and its include directory. The expected default
symbols are `CyFxGpifConfig`, `RESET`, and `ALPHA_RESET`. If the generated header
uses different start-state names, override `METOO_FX3_GPIF_START_STATE` and
`METOO_FX3_GPIF_START_ALPHA` in the build flags.

## Verification status

- Source-level API declarations checked against the uploaded FX3 SDK 1.3.5 headers.
- Initialization sequence checked against Cypress's `slfifosync` example.
- Existing GPIF model checked for automatic `ThreadSelection` behavior.
- Hardware timing, GPIF Designer build/validation, and a complete production FX3
  compile are **not claimed**: the custom generated `metoo_gpif2config.h`, target
  ARM GCC toolchain, and board timing measurements are still required.

## Next stage

Stage 7.14.3: audit the USB endpoints, DMA buffer ownership, callback semantics,
short-packet handling, and channel reset/recovery behavior. In parallel, generate
and validate the actual `metoo_gpif2config.h` with GPIF II Designer.
