`timescale 1ns/1ps
`default_nettype none

// Block-Throttled Pipe In. Ready is sampled by the host for block permission;
// individual words still arrive through ep_write without word-level throttling.
module okBTPipeIn(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    output reg          ep_write,
    output wire         ep_blockstrobe,
    output reg  [31:0]  ep_dataout,
    input  wire         ep_ready
);
    wire        ti_clk         = okHE[40];
    wire        ti_reset       = okHE[41];
    wire        ti_write       = okHE[43];
    wire        ti_blockstrobe = okHE[46];
    wire [7:0]  ti_addr        = okHE[39:32];
    wire [31:0] ti_datain      = okHE[31:0];
    wire        selected       = (ti_addr == ep_addr);
    wire        write_word     = ti_write && selected;

    assign ep_blockstrobe = ti_blockstrobe && selected;

    always @(posedge ti_clk) begin
        ep_write <= write_word && !ti_reset;
        if (ti_reset)
            ep_dataout <= 32'b0;
        else if (write_word)
            ep_dataout <= ti_datain;
    end

    assign okEH = {32'b0, (selected && ep_ready), 32'b0};
endmodule

`default_nettype wire
