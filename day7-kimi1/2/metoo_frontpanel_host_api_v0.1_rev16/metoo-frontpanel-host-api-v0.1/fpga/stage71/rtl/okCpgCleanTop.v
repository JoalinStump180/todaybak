`timescale 1ns/1ps
`default_nettype none

// Synthesizable clean-core + CPG integration boundary.
//
// The abstract host command/stream interface is deliberately external. A board
// or software-specific transport can be connected here without changing okCore
// or the CPG endpoint subsystem. The repaired Wire-Out returns are enabled.
module okCpgCleanTop(
    input  wire         ti_clk,
    input  wire         reset,

    input  wire         host_cmd_valid,
    output wire         host_cmd_ready,
    input  wire [3:0]   host_cmd_op,
    input  wire [7:0]   host_cmd_ep,
    input  wire [31:0]  host_cmd_regaddr,
    input  wire [31:0]  host_cmd_length,
    input  wire [31:0]  host_cmd_data,

    input  wire         host_tx_valid,
    output wire         host_tx_ready,
    input  wire [31:0]  host_tx_data,

    output wire         host_rx_valid,
    input  wire         host_rx_ready,
    output wire [31:0]  host_rx_data,

    output wire         host_rsp_valid,
    input  wire         host_rsp_ready,
    output wire [31:0]  host_rsp_data,
    output wire         host_rsp_error,

    output wire [31:0]  ep03_dataout,
    output wire [31:0]  ep07_dataout,
    output wire [31:0]  ep08_dataout,
    output wire [31:0]  ep09_dataout,
    output wire [31:0]  ep0A_dataout,
    output wire [31:0]  ep10_dataout,
    output wire [31:0]  ep11_dataout,

    input  wire [31:0]  ep21_datain,
    input  wire [31:0]  ep22_datain,
    input  wire [31:0]  ep23_datain,

    output wire [31:0]  ep40_trigger,
    output wire [31:0]  ep41_trigger,
    input  wire [31:0]  ep60_trigger,

    output wire [31:0]  ep80_dataout,
    output wire         ep80_write,
    input  wire [31:0]  epA0_datain,
    output wire         epA0_read
);
    wire [112:0] okHE;
    wire [64:0]  okEH;

    okCore core(
        .ti_clk(ti_clk),
        .reset(reset),
        .host_cmd_valid(host_cmd_valid),
        .host_cmd_ready(host_cmd_ready),
        .host_cmd_op(host_cmd_op),
        .host_cmd_ep(host_cmd_ep),
        .host_cmd_regaddr(host_cmd_regaddr),
        .host_cmd_length(host_cmd_length),
        .host_cmd_data(host_cmd_data),
        .host_tx_valid(host_tx_valid),
        .host_tx_ready(host_tx_ready),
        .host_tx_data(host_tx_data),
        .host_rx_valid(host_rx_valid),
        .host_rx_ready(host_rx_ready),
        .host_rx_data(host_rx_data),
        .host_rsp_valid(host_rsp_valid),
        .host_rsp_ready(host_rsp_ready),
        .host_rsp_data(host_rsp_data),
        .host_rsp_error(host_rsp_error),
        .okHE(okHE),
        .okEH(okEH)
    );

    okCpgEndpointSubsystem #(
        .CONNECT_WIREOUT_RETURNS(1)
    ) cpg_endpoints(
        .okHE(okHE),
        .okEH(okEH),
        .ep03_dataout(ep03_dataout),
        .ep07_dataout(ep07_dataout),
        .ep08_dataout(ep08_dataout),
        .ep09_dataout(ep09_dataout),
        .ep0A_dataout(ep0A_dataout),
        .ep10_dataout(ep10_dataout),
        .ep11_dataout(ep11_dataout),
        .ep21_datain(ep21_datain),
        .ep22_datain(ep22_datain),
        .ep23_datain(ep23_datain),
        .ep40_trigger(ep40_trigger),
        .ep41_trigger(ep41_trigger),
        .ep60_trigger(ep60_trigger),
        .ep80_dataout(ep80_dataout),
        .ep80_write(ep80_write),
        .epA0_datain(epA0_datain),
        .epA0_read(epA0_read)
    );
endmodule

`default_nettype wire
