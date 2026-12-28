`timescale 1ns/1ps
`default_nettype none

// Combine packed 65-bit endpoint return buses. Every nonselected endpoint is
// required to drive zero, so bitwise OR is equivalent to a shared return mux.
module okWireOR #(
    parameter N = 1
)(
    output reg  [64:0]    okEH,
    input  wire [N*65-1:0] okEHx
);
    integer i;
    always @* begin
        okEH = 65'b0;
        for (i = 0; i < N; i = i + 1)
            okEH = okEH | okEHx[i*65 +: 65];
    end
endmodule

`default_nettype wire
