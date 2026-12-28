`timescale 1ns/1ps
`default_nettype none

// FrontPanel Wire Out endpoint. All Wire Outs snapshot user data on the
// global wire-update; the host subsequently reads each addressed snapshot.
module okWireOut(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    input  wire [31:0]  ep_datain
);
    wire        ti_clk        = okHE[40];
    wire        ti_reset      = okHE[41];
    wire        ti_wireupdate = okHE[44];
    wire [7:0]  ti_addr       = okHE[39:32];
    wire        selected      = (ti_addr == ep_addr);

    reg [31:0] wirehold;

    always @(posedge ti_clk) begin
        if (ti_reset)
            wirehold <= 32'b0;
        else if (ti_wireupdate)
            wirehold <= ep_datain;
    end

    // Unused ready and register-read fields must remain zero for okWireOR.
    assign okEH = {33'b0, (selected ? wirehold : 32'b0)};
endmodule

`default_nettype wire
