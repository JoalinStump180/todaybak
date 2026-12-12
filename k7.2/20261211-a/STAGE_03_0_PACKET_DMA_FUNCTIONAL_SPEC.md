# Stage 3.0 — Packet-DMA Functional Specification (Evidence-Based Preliminary)

## Status and scope

This is a preliminary functional/interface specification derived from the uploaded K7 Connectivity TRD archive's `packet_dma_axi.v` wrapper and `dma_back_end_axi_bb.v` black-box declaration. It is **not** a recovered implementation of the protected NWL backend, and it is **not** a complete NIC specification.

The user's 14 reconstructed RTL files have not yet been supplied in this workspace. Therefore this document does not claim to have extracted their declarations or internal dependencies. Stage 2.5 remains incomplete for those files.

## 1. Confirmed wrapper-level architecture

The TRD wrapper `packet_dma_axi` instantiates one `dma_back_end_axi` instance. The wrapper exposes:

- PCIe AXI-stream TX and RX interfaces.
- Two C2S packet-stream input channels (`c2s0`, `c2s1`).
- Two S2C packet-stream output channels (`s2c0`, `s2c1`).
- A 32-bit AXI target interface (`t_*`).
- PCIe configuration, flow-control, error and interrupt signals.

The backend black-box declaration defaults to `NUM_S2C=2` and `NUM_C2S=2`.

## 2. S2C path — System to Card (wrapper evidence)

At the wrapper boundary, each S2C channel is an output stream from the backend toward the card-side consumer:

| External wrapper signal | Backend port | Meaning at wrapper boundary |
|---|---|---|
| `s2cN_tvalid` | `s2c_wvalid[N]` | Backend presents a data beat |
| `s2cN_tready` | `s2c_wready[N]` | Card-side consumer accepts a beat |
| `s2cN_tdata` | `s2c_wdata[N]` | 128-bit payload data |
| `s2cN_tkeep` | `s2c_wstrb[N]` | 16-bit byte-valid/strobe mask |
| `s2cN_tlast` | `s2c_wusereop[N]` | End-of-packet/end-of-operation indication as named by wrapper mapping |
| `s2cN_tuser` | `s2c_wusercontrol[N]` | 64-bit user-control sideband |
| `s2cN_aclk` | `s2c_aclk[N]` | Channel clock |
| `s2cN_areset_n` | `s2c_areset_n[N]` | Channel reset output, active-low by name |

The wrapper ties `s2c_awready` high, leaves `s2c_awvalid`, address, length and size outputs unconnected, ties `s2c_bvalid` low, and leaves `s2c_bready` unconnected. These are properties of this particular wrapper integration; they must not be generalized to every backend configuration.

## 3. C2S path — Card to System (wrapper evidence)

At the wrapper boundary, each C2S channel is an input stream from the card-side producer into the backend:

| External wrapper signal | Backend port | Meaning at wrapper boundary |
|---|---|---|
| `c2sN_tvalid` | `c2s_rvalid[N]` | Card-side producer presents a data beat |
| `c2sN_tready` | `c2s_rready[N]` | Backend accepts a beat |
| `c2sN_tdata` | `c2s_rdata[N]` | 128-bit payload data |
| `c2sN_tkeep` | `c2s_ruserstrb[N]` | 16-bit byte-valid/strobe mask |
| `c2sN_tlast` | `c2s_rlast[N]` | End-of-packet indication |
| `c2sN_tuser` | `c2s_ruserstatus[N]` | 64-bit user-status sideband |
| `c2sN_aclk` | `c2s_aclk[N]` | Channel clock |
| `c2sN_areset_n` | `c2s_areset_n[N]` | Channel reset output, active-low by name |

The wrapper leaves `c2s_arvalid`, `c2s_araddr`, `c2s_arlen` and `c2s_arsize` unconnected and ties `c2s_arready` high. This is a wrapper-specific integration choice, not proof that the underlying backend has no read-request behavior in other configurations.

## 4. Widths and backend parameters confirmed by the black-box declaration

| Parameter/localparam | Value |
|---|---:|
| `NUM_S2C` | 2 (parameter default) |
| `NUM_C2S` | 2 (parameter default) |
| `USER_CONTROL_WIDTH` | 64 |
| `USER_STATUS_WIDTH` | 64 |
| `REG_ADDR_WIDTH` | 12 |
| `CORE_DATA_WIDTH` | 128 |
| `CORE_BE_WIDTH` | 16 |
| `CARD_ADDR_WIDTH` | 64 |
| `BYTE_COUNT_WIDTH` | 13 |
| `DESC_ADDR_WIDTH` | 64 |
| `DESC_STATUS_WIDTH` | 160 |
| `DESC_WIDTH` | 256 |
| `AXI_LEN_WIDTH` | 4 |
| `AXI_MAX_SIMUL_WIDTH` | 4 |
| `AXI_ADDR_WIDTH` | 36 |
| `T_AXI_ADDR_WIDTH` | 32 |
| `AXI_DATA_WIDTH` | 128 |
| `AXI_BE_WIDTH` | 16 (derived) |

These values come from the black-box declaration, not from an independently reconstructed RTL implementation.

## 5. Configuration constants visible in the wrapper

The wrapper's generated configuration words set, for both S2C and C2S engines:

- 32/64-bit system address support enabled.
- 32/64-bit descriptor pointer address support enabled.
- Card address space width field set to 32 bits (comment describes 2^32 bytes).
- Implemented channel width field set to zero (comment says one channel only).
- C2S user-status width field set to 64.
- S2C user-control width field set to 64.
- Descriptor update writes disabled by the relevant configuration bit.

Other fields are reserved or set to zero as documented inline in the wrapper. The configuration comments and bit assignments should be preserved verbatim in a later detailed register/configuration specification.

## 6. PCIe and AXI interfaces visible at wrapper boundary

- PCIe TX uses `s_axis_tx_*` with 128-bit data, 16-bit keep, 4-bit user, `last`, `valid`, and external `ready`.
- PCIe RX uses `m_axis_rx_*` with 128-bit data, 16-bit keep, 22-bit user, `last`, `valid`, and backend-provided `ready`.
- The `t_*` AXI target interface is 32-bit address and 128-bit write/read data, with 4-bit burst length and 3-bit size/region fields.
- The wrapper's legacy `m_*` AXI master interface connections are tied inactive or left open in this integration. This must not be confused with the active `t_*` interface.

## 7. Reset and clock observations

- Backend main clock/reset are connected to `user_clk` and `user_rst_n`.
- Each S2C and C2S channel has its own clock input and active-low reset output at the wrapper boundary.
- The target AXI interface has separate `t_aclk` and `t_areset_n` inputs.
- Clock-domain crossing details and reset sequencing inside the protected backend are not established by the wrapper alone.

## 8. What this establishes — and what it does not

Established:

1. Two S2C and two C2S stream channels are instantiated at this wrapper boundary.
2. The direction and signal mapping of each packet-stream interface are explicit.
3. Payload, byte-mask, packet-end and sideband widths are explicit.
4. The backend's principal width parameters and the wrapper's selected configuration constants are available.
5. PCIe TX/RX and AXI target boundaries are visible.

Not established:

1. The exact internal FSM states and transitions.
2. Descriptor field layout and ownership protocol.
3. Detailed host-memory read/write scheduling and outstanding transaction policy.
4. Buffer depths, arbitration fairness, packet ordering guarantees and backpressure corner cases.
5. Completion update sequencing and error recovery inside the protected backend.
6. MAC/PHY implementation or a complete NIC datapath.
7. The declarations and actual dependencies of the user's 14 reconstructed RTL files.

## 9. Next implementation prerequisites

Before writing functional replacement RTL for the user's 14 modules, obtain the current `rtl/` directory and perform Stage 2.5 against those exact files. Then create per-module functional specifications and test plans. For the packet-DMA datapath, the first tests should cover:

- S2C stream beat transfer under `valid/ready` backpressure.
- C2S stream beat acceptance under `valid/ready` backpressure.
- `keep` and packet-end preservation.
- User sideband preservation.
- Independent channel clocks/resets and reset recovery.
- Descriptor-to-payload association and completion behavior once descriptor formats are evidenced.

Do not label any replacement module functionally equivalent to NWL until behavior is compared against sufficiently complete evidence and verified.

## Source provenance

- `hardware/sources/hdl/packet_dma_axi.v` from the uploaded UG927 K7 Connectivity TRD archive.
- `hardware/sources/ip_cores/dma/netlist/eval/dma_back_end_axi_bb.v` from the same archive.

This report paraphrases source structure and records interface mappings; it does not reproduce the protected backend implementation.
