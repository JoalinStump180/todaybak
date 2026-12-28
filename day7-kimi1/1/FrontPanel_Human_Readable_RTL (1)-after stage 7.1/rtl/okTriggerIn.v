`timescale 1ns/1ps
`default_nettype none

// Trigger In endpoint using toggle-based event transfer.
// Each addressed host write toggles the selected event bits. Two destination
// registers synchronize the toggle, and an XOR produces one ep_clk-cycle pulse.
module okTriggerIn(
    input  wire [112:0] okHE,
    input  wire [7:0]   ep_addr,
    input  wire         ep_clk,
    output reg  [31:0]  ep_trigger
);
    wire        ti_clk   = okHE[40];
    wire        ti_reset = okHE[41];
    wire        ti_write = okHE[43];
    wire [7:0]  ti_addr  = okHE[39:32];
    wire [31:0] ti_data  = okHE[31:0];
    wire        selected = (ti_addr == ep_addr);

    reg [31:0] event_toggle;
    reg [31:0] sync_toggle;
    reg [31:0] sync_toggle_d;

    always @(posedge ti_clk) begin
        if (ti_reset)
            event_toggle <= 32'b0;
        else if (ti_write && selected)
            event_toggle <= event_toggle ^ ti_data;
    end

    always @(posedge ep_clk or posedge ti_reset) begin
        if (ti_reset) begin
            sync_toggle   <= 32'b0;
            sync_toggle_d <= 32'b0;
            ep_trigger    <= 32'b0;
        end else begin
            sync_toggle   <= event_toggle;
            sync_toggle_d <= sync_toggle;
            ep_trigger    <= sync_toggle ^ sync_toggle_d;
        end
    end
endmodule

`default_nettype wire
