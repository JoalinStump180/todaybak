`timescale 1ns/1ps
`default_nettype none

// Trigger Out endpoint. Rising input events accumulate until a host trigger
// update crosses into ep_clk. Capture snapshots the old accumulator and starts
// the next accumulation with the current input level, matching the netlist.
module okTriggerOut(
    input  wire [112:0] okHE,
    output wire [64:0]  okEH,
    input  wire [7:0]   ep_addr,
    input  wire         ep_clk,
    input  wire [31:0]  ep_trigger
);
    wire       ti_clk        = okHE[40];
    wire       ti_reset      = okHE[41];
    wire       ti_trigupdate = okHE[45];
    wire [7:0] ti_addr       = okHE[39:32];
    wire       selected      = (ti_addr == ep_addr);

    reg        capture_toggle;
    reg        capture_sync;
    reg        capture_sync_d;
    reg [31:0] ep_trigger_d;
    reg [31:0] event_accumulator;
    reg [31:0] trighold;

    always @(posedge ti_clk) begin
        if (ti_reset)
            capture_toggle <= 1'b0;
        else if (ti_trigupdate)
            capture_toggle <= ~capture_toggle;
    end

    always @(posedge ep_clk or posedge ti_reset) begin
        if (ti_reset) begin
            capture_sync      <= 1'b0;
            capture_sync_d    <= 1'b0;
            ep_trigger_d      <= 32'b0;
            event_accumulator <= 32'b0;
            trighold          <= 32'b0;
        end else begin
            capture_sync   <= capture_toggle;
            capture_sync_d <= capture_sync;
            ep_trigger_d   <= ep_trigger;

            if (capture_sync ^ capture_sync_d) begin
                trighold          <= event_accumulator;
                event_accumulator <= ep_trigger;
            end else begin
                event_accumulator <= event_accumulator |
                                     (ep_trigger & ~ep_trigger_d);
            end
        end
    end

    assign okEH = {33'b0, (selected ? trighold : 32'b0)};
endmodule

`default_nettype wire
