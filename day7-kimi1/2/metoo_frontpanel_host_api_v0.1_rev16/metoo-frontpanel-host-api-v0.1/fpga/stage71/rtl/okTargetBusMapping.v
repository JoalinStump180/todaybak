`timescale 1ns/1ps
`default_nettype none

// Convert the behavioral model's logical bit numbering to the synthesized
// XEM7310 numbering. This is a permutation only; no logic or state is added.
module okBusSimToSynth(
    input  wire [112:0] okHE_sim,
    output wire [112:0] okHE_syn,
    input  wire [64:0]  okEH_sim,
    output wire [64:0]  okEH_syn
);
    assign okHE_syn[31:0]   = okHE_sim[78:47];
    assign okHE_syn[39:32]  = okHE_sim[43:36];
    assign okHE_syn[40]     = okHE_sim[3];
    assign okHE_syn[41]     = okHE_sim[0];
    assign okHE_syn[42]     = okHE_sim[46];
    assign okHE_syn[43]     = okHE_sim[1];
    assign okHE_syn[44]     = okHE_sim[45];
    assign okHE_syn[45]     = okHE_sim[2];
    assign okHE_syn[46]     = okHE_sim[44];
    assign okHE_syn[78:47]  = okHE_sim[112:81];
    assign okHE_syn[79]     = okHE_sim[80];
    assign okHE_syn[111:80] = okHE_sim[35:4];
    assign okHE_syn[112]    = okHE_sim[79];

    assign okEH_syn[31:0]  = okEH_sim[63:32];
    assign okEH_syn[32]    = okEH_sim[64];
    assign okEH_syn[64:33] = okEH_sim[31:0];
endmodule

// Inverse permutation, useful when a behavioral endpoint is attached to the
// synthesized host/core environment.
module okBusSynthToSim(
    input  wire [112:0] okHE_syn,
    output wire [112:0] okHE_sim,
    input  wire [64:0]  okEH_syn,
    output wire [64:0]  okEH_sim
);
    assign okHE_sim[78:47]  = okHE_syn[31:0];
    assign okHE_sim[43:36]  = okHE_syn[39:32];
    assign okHE_sim[3]      = okHE_syn[40];
    assign okHE_sim[0]      = okHE_syn[41];
    assign okHE_sim[46]     = okHE_syn[42];
    assign okHE_sim[1]      = okHE_syn[43];
    assign okHE_sim[45]     = okHE_syn[44];
    assign okHE_sim[2]      = okHE_syn[45];
    assign okHE_sim[44]     = okHE_syn[46];
    assign okHE_sim[112:81] = okHE_syn[78:47];
    assign okHE_sim[80]     = okHE_syn[79];
    assign okHE_sim[35:4]   = okHE_syn[111:80];
    assign okHE_sim[79]     = okHE_syn[112];

    assign okEH_sim[63:32] = okEH_syn[31:0];
    assign okEH_sim[64]    = okEH_syn[32];
    assign okEH_sim[31:0]  = okEH_syn[64:33];
endmodule

`default_nettype wire
