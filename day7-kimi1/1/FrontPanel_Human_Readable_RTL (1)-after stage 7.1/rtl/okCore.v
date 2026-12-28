`timescale 1ns/1ps
`default_nettype none

// Clean, human-readable FrontPanel functional core.
// Stage 1: Wire operations. Stage 2.1: Trigger-In activation.
// Stage 2.2: Trigger-Out update and readback.
// Stage 2.3: Register Bridge write and readback.
// Stage 3.1: Standard Pipe-In host transmit streaming.
// Stage 3.2: Standard Pipe-Out host receive streaming.
// Step 4.1: Block-throttled Pipe-In block permission and streaming.
// Step 4.2: Block-throttled Pipe-Out block permission and streaming.
//
// Equivalence boundary:
//   * The host side is a synchronous command/response interface.
//   * The endpoint side uses the standard packed okHE/okEH buses.
//   * The private physical okHC/okCH protocol and USB device interface are
//     intentionally outside this module.
//
// Host commands are accepted only in IDLE. Each command produces exactly one
// response. A response remains valid, with stable data and error status, until
// the host asserts host_rsp_ready.
module okCore(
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

    output reg          host_rx_valid,
    input  wire         host_rx_ready,
    output reg  [31:0]  host_rx_data,

    output reg          host_rsp_valid,
    input  wire         host_rsp_ready,
    output reg  [31:0]  host_rsp_data,
    output reg          host_rsp_error,

    output wire [112:0] okHE,
    input  wire [64:0]  okEH
);

    // Host operation codes. Later stages may assign additional codes without
    // changing the existing operation semantics.
    localparam [3:0] OP_SET_WIRE_IN       = 4'h0;
    localparam [3:0] OP_UPDATE_WIRE_INS   = 4'h1;
    localparam [3:0] OP_UPDATE_WIRE_OUTS  = 4'h2;
    localparam [3:0] OP_GET_WIRE_OUT      = 4'h3;
    localparam [3:0] OP_ACTIVATE_TRIGGER_IN = 4'h4;
    localparam [3:0] OP_UPDATE_TRIGGER_OUTS = 4'h5;
    localparam [3:0] OP_GET_TRIGGER_OUT     = 4'h6;
    localparam [3:0] OP_WRITE_REGISTER      = 4'h7;
    localparam [3:0] OP_READ_REGISTER       = 4'h8;
    localparam [3:0] OP_WRITE_TO_PIPE_IN    = 4'h9;
    localparam [3:0] OP_READ_FROM_PIPE_OUT  = 4'hA;
    localparam [3:0] OP_WRITE_TO_BT_PIPE_IN = 4'hB;
    localparam [3:0] OP_READ_FROM_BT_PIPE_OUT = 4'hC;

    localparam [3:0] S_IDLE                = 4'd0;
    localparam [3:0] S_COMMIT              = 4'd1;
    localparam [3:0] S_READ_CAPTURE        = 4'd2;
    localparam [3:0] S_RESPONSE            = 4'd3;
    localparam [3:0] S_REG_READ_CAPTURE    = 4'd4;
    localparam [3:0] S_PIPE_IN             = 4'd5;
    localparam [3:0] S_PIPE_OUT_READ_WAIT  = 4'd6;
    localparam [3:0] S_PIPE_OUT_CAPTURE    = 4'd7;
    localparam [3:0] S_PIPE_OUT            = 4'd8;
    localparam [3:0] S_BT_PIPE_IN_BLOCK_WAIT   = 4'd9;
    localparam [3:0] S_BT_PIPE_IN_BLOCK_STROBE = 4'd10;
    localparam [3:0] S_BT_PIPE_IN_DATA         = 4'd11;
    localparam [3:0] S_BT_PIPE_OUT_BLOCK_WAIT   = 4'd12;
    localparam [3:0] S_BT_PIPE_OUT_BLOCK_STROBE = 4'd13;

    reg [3:0]  state;
    reg [7:0]  he_addr;
    reg [31:0] he_data;
    reg        he_read;
    reg        he_write;
    reg        he_wireupdate;
    reg        he_trigupdate;
    reg [31:0] he_regaddr;
    reg        he_regwrite;
    reg        he_regread;
    reg        he_blockstrobe;
    reg [31:0] words_remaining;
    reg [31:0] block_size;
    reg [31:0] block_words_remaining;
    reg        bt_pipe_out_active;

    assign host_cmd_ready = (state == S_IDLE);
    assign host_tx_ready  = ((state == S_PIPE_IN) &&
                             (words_remaining != 0) && okEH[32]) ||
                            ((state == S_BT_PIPE_IN_DATA) &&
                             (words_remaining != 0) &&
                             (block_words_remaining != 0));

    // Standard FrontPanel target-interface mapping. Register Bridge signals
    // use their dedicated fields.
    assign okHE[31:0]   = he_data;
    assign okHE[39:32]  = he_addr;
    assign okHE[40]     = ti_clk;
    assign okHE[41]     = reset;
    assign okHE[42]     = he_read;
    assign okHE[43]     = he_write;
    assign okHE[44]     = he_wireupdate;
    // The Trigger-Out capture toggle itself has no reset. Keep its request
    // input deterministic throughout reset, including before the first clock.
    assign okHE[45]     = reset ? 1'b0 : he_trigupdate;
    assign okHE[46]     = reset ? 1'b0 : he_blockstrobe;
    assign okHE[78:47]  = he_regaddr;
    assign okHE[79]     = reset ? 1'b0 : he_regwrite;
    assign okHE[111:80] = he_data;
    assign okHE[112]    = reset ? 1'b0 : he_regread;

    always @(posedge ti_clk) begin
        if (reset) begin
            state          <= S_IDLE;
            he_addr        <= 8'b0;
            he_data        <= 32'b0;
            he_read        <= 1'b0;
            he_write       <= 1'b0;
            he_wireupdate  <= 1'b0;
            he_trigupdate  <= 1'b0;
            he_regaddr     <= 32'b0;
            he_regwrite    <= 1'b0;
            he_regread     <= 1'b0;
            he_blockstrobe <= 1'b0;
            words_remaining <= 32'b0;
            block_size      <= 32'b0;
            block_words_remaining <= 32'b0;
            bt_pipe_out_active <= 1'b0;
            host_rx_valid  <= 1'b0;
            host_rx_data   <= 32'b0;
            host_rsp_valid <= 1'b0;
            host_rsp_data  <= 32'b0;
            host_rsp_error <= 1'b0;
        end else begin
            // All endpoint strobes are one-clock pulses unless explicitly
            // asserted by the command accepted in the current cycle.
            he_read       <= 1'b0;
            he_write      <= 1'b0;
            he_wireupdate <= 1'b0;
            he_trigupdate <= 1'b0;
            he_regwrite   <= 1'b0;
            he_regread    <= 1'b0;
            he_blockstrobe <= 1'b0;

            case (state)
                S_IDLE: begin
                    if (host_cmd_valid && host_cmd_ready) begin
                        he_addr        <= host_cmd_ep;
                        he_regaddr     <= host_cmd_regaddr;
                        he_data        <= host_cmd_data;
                        host_rsp_data  <= 32'b0;
                        host_rsp_error <= 1'b0;

                        case (host_cmd_op)
                            OP_SET_WIRE_IN: begin
                                // Write the selected endpoint's holding bank.
                                // No wire update is implied by this operation.
                                he_write <= 1'b1;
                                state    <= S_COMMIT;
                            end

                            OP_ACTIVATE_TRIGGER_IN: begin
                                // Trigger-In consumes the addressed write mask
                                // as a toggle event. It does not use the global
                                // Trigger-Out update strobe on okHE[45].
                                he_write <= 1'b1;
                                state    <= S_COMMIT;
                            end

                            OP_UPDATE_WIRE_INS,
                            OP_UPDATE_WIRE_OUTS: begin
                                // Both operations use the same global target-
                                // bus strobe. Their host meaning differs only
                                // in which endpoints consume the snapshots.
                                he_wireupdate <= 1'b1;
                                state         <= S_COMMIT;
                            end

                            OP_UPDATE_TRIGGER_OUTS: begin
                                // Toggle the Trigger-Out capture request. The
                                // endpoint synchronizes it into its ep_clk
                                // domain and snapshots its event accumulator.
                                he_trigupdate <= 1'b1;
                                state         <= S_COMMIT;
                            end

                            OP_GET_WIRE_OUT,
                            OP_GET_TRIGGER_OUT: begin
                                // Select and return the already captured
                                // endpoint snapshot. No update is implied.
                                he_read <= 1'b1;
                                state   <= S_READ_CAPTURE;
                            end

                            OP_WRITE_REGISTER: begin
                                // The Register Bridge contains no storage; the
                                // application samples this address/data/strobe.
                                he_regwrite <= 1'b1;
                                state       <= S_COMMIT;
                            end

                            OP_READ_REGISTER: begin
                                // Return the application-owned register value
                                // from the dedicated okEH register-read field.
                                he_regread <= 1'b1;
                                state      <= S_REG_READ_CAPTURE;
                            end

                            OP_WRITE_TO_PIPE_IN: begin
                                if (host_cmd_length == 0) begin
                                    // Zero words complete without an endpoint
                                    // write or a host-stream handshake.
                                    host_rsp_valid <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else begin
                                    words_remaining <= host_cmd_length;
                                    state           <= S_PIPE_IN;
                                end
                            end

                            OP_READ_FROM_PIPE_OUT: begin
                                bt_pipe_out_active <= 1'b0;
                                if (host_cmd_length == 0) begin
                                    // No read strobe or receive handshake is
                                    // generated for a zero-word transfer.
                                    host_rsp_valid <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else begin
                                    words_remaining <= host_cmd_length;
                                    host_rx_valid   <= 1'b0;
                                    he_read         <= 1'b1;
                                    state           <= S_PIPE_OUT_READ_WAIT;
                                end
                            end

                            OP_WRITE_TO_BT_PIPE_IN: begin
                                // For this operation, host_cmd_data carries the
                                // block size in 32-bit words. A zero total
                                // length needs no blocks and always completes.
                                if (host_cmd_length == 0) begin
                                    host_rsp_valid <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else if (host_cmd_data == 0) begin
                                    host_rsp_valid <= 1'b1;
                                    host_rsp_error <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else begin
                                    words_remaining <= host_cmd_length;
                                    block_size      <= host_cmd_data;
                                    state           <= S_BT_PIPE_IN_BLOCK_WAIT;
                                end
                            end

                            OP_READ_FROM_BT_PIPE_OUT: begin
                                // The total length and block size use the same
                                // command fields as block-throttled Pipe-In.
                                if (host_cmd_length == 0) begin
                                    host_rsp_valid <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else if (host_cmd_data == 0) begin
                                    host_rsp_valid <= 1'b1;
                                    host_rsp_error <= 1'b1;
                                    state          <= S_RESPONSE;
                                end else begin
                                    words_remaining  <= host_cmd_length;
                                    block_size       <= host_cmd_data;
                                    host_rx_valid    <= 1'b0;
                                    bt_pipe_out_active <= 1'b1;
                                    state            <= S_BT_PIPE_OUT_BLOCK_WAIT;
                                end
                            end

                            default: begin
                                // Unsupported operations complete cleanly with
                                // an error and never emit an endpoint strobe.
                                host_rsp_valid <= 1'b1;
                                host_rsp_error <= 1'b1;
                                state          <= S_RESPONSE;
                            end
                        endcase
                    end
                end

                S_PIPE_IN: begin
                    if (host_tx_valid && host_tx_ready) begin
                        he_data  <= host_tx_data;
                        he_write <= 1'b1;
                        if (words_remaining == 1) begin
                            words_remaining <= 32'b0;
                            state           <= S_COMMIT;
                        end else begin
                            words_remaining <= words_remaining - 1'b1;
                        end
                    end
                end

                S_BT_PIPE_IN_BLOCK_WAIT: begin
                    // Ready grants permission for one complete block only.
                    if (okEH[32]) begin
                        he_blockstrobe <= 1'b1;
                        if (words_remaining < block_size)
                            block_words_remaining <= words_remaining;
                        else
                            block_words_remaining <= block_size;
                        state <= S_BT_PIPE_IN_BLOCK_STROBE;
                    end
                end

                S_BT_PIPE_IN_BLOCK_STROBE: begin
                    // Keep the block strobe separate from the first data
                    // handshake so the application observes it before ep_write.
                    state <= S_BT_PIPE_IN_DATA;
                end

                S_BT_PIPE_IN_DATA: begin
                    // ep_ready is deliberately ignored within an authorized
                    // block; only host valid/ready controls individual words.
                    if (host_tx_valid && host_tx_ready) begin
                        he_data  <= host_tx_data;
                        he_write <= 1'b1;
                        words_remaining <= words_remaining - 1'b1;
                        block_words_remaining <= block_words_remaining - 1'b1;
                        if (words_remaining == 1) begin
                            state <= S_COMMIT;
                        end else if (block_words_remaining == 1) begin
                            state <= S_BT_PIPE_IN_BLOCK_WAIT;
                        end
                    end
                end

                S_BT_PIPE_OUT_BLOCK_WAIT: begin
                    // The application promises a complete block through ready.
                    if (okEH[32]) begin
                        he_blockstrobe <= 1'b1;
                        if (words_remaining < block_size)
                            block_words_remaining <= words_remaining;
                        else
                            block_words_remaining <= block_size;
                        state <= S_BT_PIPE_OUT_BLOCK_STROBE;
                    end
                end

                S_BT_PIPE_OUT_BLOCK_STROBE: begin
                    // Announce the block before its first read, then share the
                    // standard Pipe-Out read-wait/capture/buffer sequence.
                    he_read <= 1'b1;
                    state   <= S_PIPE_OUT_READ_WAIT;
                end

                S_PIPE_OUT_READ_WAIT: begin
                    // The application responds to ep_read in the cycle after
                    // the read strobe. Wait that cycle before capturing okEH.
                    state <= S_PIPE_OUT_CAPTURE;
                end

                S_PIPE_OUT_CAPTURE: begin
                    // A one-word receive buffer decouples the endpoint read
                    // contract from arbitrary host-side backpressure.
                    host_rx_data    <= okEH[31:0];
                    host_rx_valid   <= 1'b1;
                    words_remaining <= words_remaining - 1'b1;
                    if (bt_pipe_out_active)
                        block_words_remaining <= block_words_remaining - 1'b1;
                    state           <= S_PIPE_OUT;
                end

                S_PIPE_OUT: begin
                    if (host_rx_valid && host_rx_ready) begin
                        host_rx_valid <= 1'b0;
                        if (words_remaining == 0) begin
                            // Completion follows acceptance of the final word.
                            bt_pipe_out_active <= 1'b0;
                            host_rsp_valid <= 1'b1;
                            state          <= S_RESPONSE;
                        end else if (bt_pipe_out_active &&
                                     (block_words_remaining == 0)) begin
                            state <= S_BT_PIPE_OUT_BLOCK_WAIT;
                        end else begin
                            he_read <= 1'b1;
                            state   <= S_PIPE_OUT_READ_WAIT;
                        end
                    end
                end

                S_COMMIT: begin
                    // The selected endpoint samples the strobe on this edge.
                    host_rsp_valid <= 1'b1;
                    state          <= S_RESPONSE;
                end

                S_READ_CAPTURE: begin
                    // okEH is the aggregate return from all endpoint instances.
                    host_rsp_data  <= okEH[31:0];
                    host_rsp_valid <= 1'b1;
                    state          <= S_RESPONSE;
                end

                S_REG_READ_CAPTURE: begin
                    host_rsp_data  <= okEH[64:33];
                    host_rsp_valid <= 1'b1;
                    state          <= S_RESPONSE;
                end

                S_RESPONSE: begin
                    if (host_rsp_valid && host_rsp_ready) begin
                        host_rsp_valid <= 1'b0;
                        state          <= S_IDLE;
                    end
                end

                default: begin
                    // Deterministic recovery from an illegal state encoding.
                    state          <= S_IDLE;
                    bt_pipe_out_active <= 1'b0;
                    host_rx_valid  <= 1'b0;
                    host_rsp_valid <= 1'b0;
                    host_rsp_data  <= 32'b0;
                    host_rsp_error <= 1'b0;
                end
            endcase
        end
    end

endmodule

`default_nettype wire
