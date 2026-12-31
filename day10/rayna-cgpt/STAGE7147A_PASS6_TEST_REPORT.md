# Stage 7.14.7A Pass 6 — test report

Date: 2027-01-01

## Fresh native build

Commands run from the project root:

```sh
cmake -S . -B build-pass6-clean -DCMAKE_BUILD_TYPE=Debug
cmake --build build-pass6-clean -j2
ctest --test-dir build-pass6-clean --output-on-failure
```

Result: **16/16 CTest tests passed**.

Additional direct test binaries:

```sh
./build-pass6-clean/metoo_fx3_async_tests
./build-pass6-clean/metoo_fx3_dma_transport_tests
```

Results:

- Async executor: **12 groups passed**.
- FX3 DMA transport: **16 groups passed**.

## Structural checks

```sh
bash run_stage7147a_checks.sh
```

- Synthetic GPIF checks: 2/2 passed.
- Pass 1 integration checks: 17/17 passed.
- Pass 2 checks: 11/11 passed.
- Pass 3 checks: 21/21 passed.
- Pass 6 checks: 18/18 passed.

The four HDL runner entries reported `SKIP` because Icarus Verilog/`vvp` are unavailable. These are not simulation passes.

## Pass 6 behavior covered by native tests

- Delayed cancellation-start and delayed acknowledgement.
- Active Pipe-In buffer ownership retained while cancellation is pending.
- Cancellation descriptor carries the original sequence and endpoint.
- No DMA reset occurs before a matching acknowledgement.
- Matching sequence plus `METOO_STATUS_CANCELLED` triggers reset/re-arm.
- Wrong-sequence acknowledgement fails closed without resetting DMA.
- Cancellation timeout fails closed.
- USB disconnect defers teardown; after a matching acknowledgement, the transport can be configured again.

## Not tested

- Icarus RTL simulation (not installed; testbenches retained).
- Verilator simulation.
- Vivado 2021.1 elaboration/synthesis, CDC, or timing closure.
- Genuine Cypress FX3 SDK / ARM image build.
- GPIF II Designer validation.
- Physical FX3 + XEM7310-A200 operation.

The native test results establish host-executable C/C++ behavior and structural source checks only. They do not prove the FPGA RTL handshake or physical hardware behavior.
