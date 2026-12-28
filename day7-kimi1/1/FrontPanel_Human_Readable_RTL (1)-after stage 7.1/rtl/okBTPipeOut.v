`timescale 1ns/1ps
`default_nettype none

// Block-Throttled Pipe Out. The application promises a complete block through
// ep_ready; ep_blockstrobe announces the block and ep_read requests each word.
module okBTPipeOut(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    output wire         ep_read,
    output wire         ep_blockstrobe,
    input  wire [31:0]  ep_datain,
    input  wire         ep_ready
);
    wire       ti_read        = okHE[42];
    wire       ti_blockstrobe = okHE[46];
    wire [7:0] ti_addr        = okHE[39:32];
    wire       selected       = (ti_addr == ep_addr);

    assign ep_read        = ti_read && selected;
    assign ep_blockstrobe = ti_blockstrobe && selected;
    assign okEH = {32'b0, (selected && ep_ready),
                   (selected ? ep_datain : 32'b0)};
endmodule

`default_nettype wire
