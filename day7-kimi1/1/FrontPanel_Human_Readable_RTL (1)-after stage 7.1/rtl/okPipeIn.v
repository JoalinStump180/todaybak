`timescale 1ns/1ps
`default_nettype none

// Standard Pipe In endpoint. Data and write strobe are registered together.
// There is no application backpressure; ep_write may stay high for many words.
module okPipeIn(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    output reg          ep_write,
    output reg  [31:0]  ep_dataout
);
    wire        ti_clk    = okHE[40];
    wire        ti_reset  = okHE[41];
    wire        ti_write  = okHE[43];
    wire [7:0]  ti_addr   = okHE[39:32];
    wire [31:0] ti_datain = okHE[31:0];
    wire        selected  = (ti_addr == ep_addr);
    wire        write_word = ti_write && selected;

    always @(posedge ti_clk) begin
        ep_write <= write_word && !ti_reset;
        if (ti_reset)
            ep_dataout <= 32'b0;
        else if (write_word)
            ep_dataout <= ti_datain;
    end

    // A selected standard Pipe In is always ready.
    assign okEH = {32'b0, selected, 32'b0};
endmodule

`default_nettype wire
