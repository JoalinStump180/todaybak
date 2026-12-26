//------------------------------------------------------------------------------
// okWireIn-src.v
// Reconstructed synthesizable RTL for the CPG XEM7310-A75 okWireIn endpoint.
//
// Basis:
//   1. cpg-RTL-master/XEM7310-A75/okWireIn.v (Vivado 2016.3 structural netlist)
//   2. FrontPanel-Vivado-IP-Dist-v1.0.5/.../okWireIn_v.ttcl (behavioral model)
//
// IMPORTANT:
//   This is a reconstruction, NOT Opal Kelly's original RTL source.
//   The okHE bit mapping below follows the CPG structural netlist, not the
//   different mapping used by the v1.0.5 simulation template's mappings.vh.
//------------------------------------------------------------------------------
`default_nettype none

module okWireIn (
    input  wire [112:0] okHE,
    input  wire [7:0]   ep_addr,
    output reg  [31:0]  ep_dataout
);

    // CPG XEM7310-A75 okHE mapping, taken from the attributes and primitive
    // connections in its structural okWireIn.v netlist.
    wire        ti_clk;
    wire        ti_reset;
    wire        ti_write;
    wire        ti_wireupdate;
    wire [7:0]  ti_addr;
    wire [31:0] ti_datain;

    assign ti_datain     = okHE[31:0];
    assign ti_addr       = okHE[39:32];
    assign ti_clk        = okHE[40];
    assign ti_reset      = okHE[41];
    assign ti_write      = okHE[43];
    assign ti_wireupdate = okHE[44];

    // The structural netlist implements this as a write-enable condition:
    // ti_write AND (ti_addr == ep_addr).
    wire write_match;
    assign write_match = ti_write && (ti_addr == ep_addr);

    // First register bank: capture host data when this endpoint is addressed.
    // FDRE reset is synchronous and has priority over clock enable.
    reg [31:0] ep_datahold;

    always @(posedge ti_clk) begin
        if (ti_reset)
            ep_datahold <= 32'b0;
        else if (write_match)
            ep_datahold <= ti_datain;
    end

    // Second register bank: publish the held value on WireUpdate.
    // This corresponds to the 32 ep_dataout FDRE instances in the netlist.
    always @(posedge ti_clk) begin
        if (ti_reset)
            ep_dataout <= 32'b0;
        else if (ti_wireupdate)
            ep_dataout <= ep_datahold;
    end

`ifndef SYNTHESIS
    // Match the behavioral model's endpoint-address range check.
    // This check is for simulation only and is excluded from synthesis.
    initial begin
        if ((ep_addr < 8'h00) || (ep_addr > 8'h1F)) begin
            $error("okWireIn endpoint address outside valid range, must be between 0x00 and 0x1F");
            $finish;
        end
    end
`endif

endmodule

`default_nettype wire
