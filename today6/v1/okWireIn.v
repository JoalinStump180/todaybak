//------------------------------------------------------------------------------
// Behavioral reconstruction of CPG XEM7310-A75 okWireIn structural netlist.
// Derived from cpg-RTL-master/XEM7310-A75/okWireIn.v in xx-cpg-RTL-master.zip.
// Not Opal Kelly original source; primitive-level equivalence is not yet proven.
//------------------------------------------------------------------------------
`default_nettype none
module okWireIn (
    input  wire [112:0] okHE,
    input  wire [7:0]   ep_addr,
    output reg  [31:0]  ep_dataout
);
    wire host_clk       = okHE[40];
    wire host_reset     = okHE[41];
    wire host_write     = okHE[43];
    wire wire_update    = okHE[44];
    wire [7:0] host_addr = okHE[39:32];
    wire [31:0] host_data = okHE[31:0];
    wire endpoint_write = host_write && (host_addr == ep_addr);

    reg [31:0] ep_datahold;

    // First bank: accept writes only when this endpoint address is selected.
    // FDRE R is synchronous active-high reset; CE is endpoint_write.
    always @(posedge host_clk) begin
        if (host_reset)
            ep_datahold <= 32'b0;
        else if (endpoint_write)
            ep_datahold <= host_data;
    end

    // Second bank: publish the held value on the shared WireUpdate strobe.
    // On coincident endpoint_write and WireUpdate, this bank samples the OLD
    // ep_datahold value, matching two banks of edge-triggered FDRE primitives.
    always @(posedge host_clk) begin
        if (host_reset)
            ep_dataout <= 32'b0;
        else if (wire_update)
            ep_dataout <= ep_datahold;
    end
endmodule
`default_nettype wire
