`timescale 1ns/1ps
`default_nettype none

// Standard Pipe Out endpoint. The application supplies ep_datain following
// ep_read according to the FrontPanel one-cycle read contract.
module okPipeOut(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    output wire         ep_read,
    input  wire [31:0]  ep_datain
);
    wire       ti_read  = okHE[42];
    wire [7:0] ti_addr  = okHE[39:32];
    wire       selected = (ti_addr == ep_addr);

    assign ep_read = ti_read && selected;
    assign okEH = {32'b0, selected, (selected ? ep_datain : 32'b0)};
endmodule

`default_nettype wire
