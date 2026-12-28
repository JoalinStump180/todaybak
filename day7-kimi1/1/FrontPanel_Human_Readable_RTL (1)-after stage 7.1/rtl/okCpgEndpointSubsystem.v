`timescale 1ns/1ps
`default_nettype none

// CPG endpoint integration with explicit return-bus connectivity.
//
// The supplied AER_CPG_wrapper.vhd omits okEH on ep21/ep22/ep23. The default
// CONNECT_WIREOUT_RETURNS=1 repairs that omission by adding their return buses
// to the OR. Set it to 0 only when reproducing the original CPG wiring.
module okCpgEndpointSubsystem #(
    parameter integer CONNECT_WIREOUT_RETURNS = 1
)(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,

    output wire [31:0] ep03_dataout,
    output wire [31:0] ep07_dataout,
    output wire [31:0] ep08_dataout,
    output wire [31:0] ep09_dataout,
    output wire [31:0] ep0A_dataout,
    output wire [31:0] ep10_dataout,
    output wire [31:0] ep11_dataout,

    input  wire [31:0] ep21_datain,
    input  wire [31:0] ep22_datain,
    input  wire [31:0] ep23_datain,

    output wire [31:0] ep40_trigger,
    output wire [31:0] ep41_trigger,
    input  wire [31:0] ep60_trigger,

    output wire [31:0] ep80_dataout,
    output wire        ep80_write,
    input  wire [31:0] epA0_datain,
    output wire        epA0_read
);
    wire ti_clk = okHE[40];
    wire [64:0] wo21_eh, wo22_eh, wo23_eh;
    wire [64:0] to60_eh, pi80_eh, poA0_eh;

    okWireIn ep03(.okHE(okHE), .ep_addr(8'h03), .ep_dataout(ep03_dataout));
    okWireIn ep07(.okHE(okHE), .ep_addr(8'h07), .ep_dataout(ep07_dataout));
    okWireIn ep08(.okHE(okHE), .ep_addr(8'h08), .ep_dataout(ep08_dataout));
    okWireIn ep09(.okHE(okHE), .ep_addr(8'h09), .ep_dataout(ep09_dataout));
    okWireIn ep0A(.okHE(okHE), .ep_addr(8'h0A), .ep_dataout(ep0A_dataout));
    okWireIn ep10(.okHE(okHE), .ep_addr(8'h10), .ep_dataout(ep10_dataout));
    okWireIn ep11(.okHE(okHE), .ep_addr(8'h11), .ep_dataout(ep11_dataout));

    okWireOut ep21(.okHE(okHE), .okEH(wo21_eh), .ep_addr(8'h21), .ep_datain(ep21_datain));
    okWireOut ep22(.okHE(okHE), .okEH(wo22_eh), .ep_addr(8'h22), .ep_datain(ep22_datain));
    okWireOut ep23(.okHE(okHE), .okEH(wo23_eh), .ep_addr(8'h23), .ep_datain(ep23_datain));

    okTriggerIn ep40(.okHE(okHE), .ep_addr(8'h40), .ep_clk(ti_clk), .ep_trigger(ep40_trigger));
    okTriggerIn ep41(.okHE(okHE), .ep_addr(8'h41), .ep_clk(ti_clk), .ep_trigger(ep41_trigger));
    okTriggerOut ep60(.okHE(okHE), .okEH(to60_eh), .ep_addr(8'h60), .ep_clk(ti_clk), .ep_trigger(ep60_trigger));

    okPipeIn ep80(.okHE(okHE), .okEH(pi80_eh), .ep_addr(8'h80),
                  .ep_write(ep80_write), .ep_dataout(ep80_dataout));
    okPipeOut epA0(.okHE(okHE), .okEH(poA0_eh), .ep_addr(8'hA0),
                   .ep_read(epA0_read), .ep_datain(epA0_datain));

    generate
        if (CONNECT_WIREOUT_RETURNS != 0) begin : g_repaired_returns
            wire [389:0] returns = {poA0_eh, pi80_eh, to60_eh,
                                    wo23_eh, wo22_eh, wo21_eh};
            okWireOR #(.N(6)) combine(.okEH(okEH), .okEHx(returns));
        end else begin : g_original_returns
            wire [194:0] returns = {poA0_eh, pi80_eh, to60_eh};
            okWireOR #(.N(3)) combine(.okEH(okEH), .okEHx(returns));
        end
    endgenerate
endmodule

`default_nettype wire
