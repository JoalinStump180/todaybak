# Stage 4C hardware assumptions register

| Item | Current working assumption | Status / validation |
|---|---|---|
| XDMA interface | AXI Memory-Mapped in supplied XCI | Confirmed by `xdma_axi_intf_mm=AXI_Memory_Mapped`; conflicts with the intended AXI-Stream skb packet path |
| H2C physical channels | 1 | Provisional; supplied XCI currently says 1 |
| C2H physical channels | 1 | Provisional; supplied XCI currently says 1 |
| Logical TX queues | TX0 and TX1 share H2C0 | Software mapping implemented; FPGA path routing unverified |
| Logical RX queues | RX0 and RX1 share C2H0 | Software mapping implemented; FPGA path routing unverified |
| AXI-Stream width | Not assumed | Must inspect regenerated Stream XCI |
| H2C packet end | Not applicable to current MM XCI | XDMA descriptor EOP must be revalidated after conversion to Stream mode |
| C2H packet end | Not applicable to current MM XCI | Stream TLAST/EOP behavior must be checked after conversion |
| TKEEP | Not assumed | Must inspect regenerated Stream XCI and RTL |
| H2C endpoint address | Unresolved for current MM design | Address 0 is only the provisional Stream-mode API contract; MM mode requires a valid endpoint address |
| Path 0/path 1 routing | FPGA must demultiplex/multiplex explicitly | Blocking hardware design question |

## Vivado-stage checklist

1. Customize the XDMA IP to AXI-Stream in Vivado (do not hand-edit XML).
2. Decide whether one stream pair plus custom path-routing logic is sufficient,
   or whether two H2C and two C2H channels are required.
3. Inspect regenerated XCI for H2C/C2H channel counts, stream widths, optional
   TKEEP/TUSER/TLAST-related interface properties, clocks and reset interfaces.
4. Inspect generated top-level ports and block-design connections.
5. Confirm the FPGA path-0/path-1 routing protocol and packet metadata behavior.
6. Re-run software validation against the exact generated XDMA driver/IP version.
