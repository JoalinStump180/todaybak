`timescale 1ns/1ps
`default_nettype none

// FrontPanel Wire In endpoint — XEM7310 USB 3.0 target-bus numbering.
// Host writes update a holding bank. A global wire-update publishes the bank.
module okWireIn(
    input  wire [112:0] okHE,
    input  wire [7:0]   ep_addr,
    output reg  [31:0]  ep_dataout
);
    wire        ti_clk        = okHE[40];
    wire        ti_reset      = okHE[41];
    wire        ti_write      = okHE[43];
    wire        ti_wireupdate = okHE[44];
    wire [7:0]  ti_addr       = okHE[39:32];
    wire [31:0] ti_datain     = okHE[31:0];
    wire        selected      = (ti_addr == ep_addr);

    reg [31:0] ep_datahold;

    always @(posedge ti_clk) begin
        if (ti_reset) begin
            ep_datahold <= 32'b0;
            ep_dataout  <= 32'b0;
        end else begin
            if (ti_write && selected)
                ep_datahold <= ti_datain;
            if (ti_wireupdate)
                ep_dataout <= ep_datahold;
        end
    end
endmodule

`default_nettype wire
