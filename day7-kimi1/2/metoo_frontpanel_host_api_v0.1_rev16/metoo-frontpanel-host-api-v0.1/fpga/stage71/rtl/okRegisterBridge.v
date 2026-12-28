`timescale 1ns/1ps
`default_nettype none

// Dedicated FrontPanel Register Bridge wiring. No endpoint address decoder or
// internal storage is present; the application owns the register file.
module okRegisterBridge(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    output wire [31:0]  ep_address,
    output wire         ep_write,
    output wire [31:0]  ep_dataout,
    output wire         ep_read,
    input  wire [31:0]  ep_datain
);
    assign ep_address = okHE[78:47];
    assign ep_write   = okHE[79];
    assign ep_dataout = okHE[111:80];
    assign ep_read    = okHE[112];

    assign okEH = {ep_datain, 1'b0, 32'b0};
endmodule

`default_nettype wire
