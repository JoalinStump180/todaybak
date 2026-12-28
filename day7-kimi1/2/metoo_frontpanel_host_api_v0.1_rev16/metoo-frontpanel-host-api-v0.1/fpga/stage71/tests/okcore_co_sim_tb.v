`timescale 1ns/1ps
`default_nettype none

// Drives the real Stage 7.1 okCore with vectors generated through the public
// metoo C++ FrontPanel API. This is a transaction-level co-simulation, not a
// GPIF simulation or a physical USB/FPGA validation.
module okcore_co_sim_tb;
    localparam [3:0] OP_SET_WIRE_IN          = 4'h0;
    localparam [3:0] OP_UPDATE_WIRE_INS      = 4'h1;
    localparam [3:0] OP_UPDATE_WIRE_OUTS     = 4'h2;
    localparam [3:0] OP_GET_WIRE_OUT         = 4'h3;
    localparam [3:0] OP_ACTIVATE_TRIGGER_IN  = 4'h4;
    localparam [3:0] OP_UPDATE_TRIGGER_OUTS  = 4'h5;
    localparam [3:0] OP_GET_TRIGGER_OUT      = 4'h6;
    localparam [3:0] OP_WRITE_REGISTER       = 4'h7;
    localparam [3:0] OP_READ_REGISTER        = 4'h8;
    localparam [3:0] OP_WRITE_TO_PIPE_IN     = 4'h9;
    localparam [3:0] OP_READ_FROM_PIPE_OUT   = 4'hA;
    localparam [3:0] OP_WRITE_TO_BT_PIPE_IN  = 4'hB;
    localparam [3:0] OP_READ_FROM_BT_PIPE_OUT = 4'hC;

    reg ti_clk = 0;
    reg reset = 1;
    always #5 ti_clk = ~ti_clk;

    reg host_cmd_valid = 0;
    wire host_cmd_ready;
    reg [3:0] host_cmd_op = 0;
    reg [7:0] host_cmd_ep = 0;
    reg [31:0] host_cmd_regaddr = 0;
    reg [31:0] host_cmd_length = 0;
    reg [31:0] host_cmd_data = 0;

    reg host_tx_valid = 0;
    wire host_tx_ready;
    reg [31:0] host_tx_data = 0;
    wire host_rx_valid;
    reg host_rx_ready = 0;
    wire [31:0] host_rx_data;
    wire host_rsp_valid;
    reg host_rsp_ready = 0;
    wire [31:0] host_rsp_data;
    wire host_rsp_error;

    wire [112:0] okHE;
    wire [64:0] okEH;

    wire [31:0] ep03_dataout;
    wire [64:0] wo21_eh;
    wire [31:0] ep40_trigger;
    wire [64:0] to60_eh;
    reg [31:0] ep60_trigger = 0;
    wire [31:0] ep80_dataout;
    wire ep80_write;
    wire [64:0] pi80_eh;
    reg [31:0] epA0_datain = 0;
    wire epA0_read;
    wire [64:0] poA0_eh;
    wire [31:0] ep81_dataout;
    wire ep81_write;
    wire ep81_blockstrobe;
    wire [64:0] btpi81_eh;
    reg [31:0] epA1_datain = 0;
    wire epA1_read;
    wire epA1_blockstrobe;
    wire [64:0] btpoA1_eh;
    wire [31:0] reg_address;
    wire reg_write;
    wire [31:0] reg_dataout;
    wire reg_read;
    wire [64:0] reg_eh;
    reg [31:0] register_file [0:255];

    okCore core(
        .ti_clk(ti_clk), .reset(reset),
        .host_cmd_valid(host_cmd_valid), .host_cmd_ready(host_cmd_ready),
        .host_cmd_op(host_cmd_op), .host_cmd_ep(host_cmd_ep),
        .host_cmd_regaddr(host_cmd_regaddr), .host_cmd_length(host_cmd_length),
        .host_cmd_data(host_cmd_data),
        .host_tx_valid(host_tx_valid), .host_tx_ready(host_tx_ready),
        .host_tx_data(host_tx_data),
        .host_rx_valid(host_rx_valid), .host_rx_ready(host_rx_ready),
        .host_rx_data(host_rx_data),
        .host_rsp_valid(host_rsp_valid), .host_rsp_ready(host_rsp_ready),
        .host_rsp_data(host_rsp_data), .host_rsp_error(host_rsp_error),
        .okHE(okHE), .okEH(okEH)
    );

    okWireIn ep03(.okHE(okHE), .ep_addr(8'h03), .ep_dataout(ep03_dataout));
    okWireOut ep21(.okHE(okHE), .okEH(wo21_eh), .ep_addr(8'h21),
                   .ep_datain(32'hABCDEF01));
    okTriggerIn ep40(.okHE(okHE), .ep_addr(8'h40), .ep_clk(ti_clk),
                     .ep_trigger(ep40_trigger));
    okTriggerOut ep60(.okHE(okHE), .okEH(to60_eh), .ep_addr(8'h60),
                      .ep_clk(ti_clk), .ep_trigger(ep60_trigger));
    okPipeIn ep80(.okHE(okHE), .okEH(pi80_eh), .ep_addr(8'h80),
                  .ep_write(ep80_write), .ep_dataout(ep80_dataout));
    okPipeOut epA0(.okHE(okHE), .okEH(poA0_eh), .ep_addr(8'hA0),
                   .ep_read(epA0_read), .ep_datain(epA0_datain));
    okBTPipeIn ep81(.okHE(okHE), .okEH(btpi81_eh), .ep_addr(8'h81),
                    .ep_write(ep81_write), .ep_blockstrobe(ep81_blockstrobe),
                    .ep_dataout(ep81_dataout), .ep_ready(1'b1));
    okBTPipeOut epA1(.okHE(okHE), .okEH(btpoA1_eh), .ep_addr(8'hA1),
                     .ep_read(epA1_read), .ep_blockstrobe(epA1_blockstrobe),
                     .ep_datain(epA1_datain), .ep_ready(1'b1));
    okRegisterBridge registers(
        .okHE(okHE), .okEH(reg_eh), .ep_address(reg_address),
        .ep_write(reg_write), .ep_dataout(reg_dataout), .ep_read(reg_read),
        .ep_datain(register_file[reg_address[7:0]])
    );

    wire [7*65-1:0] endpoint_returns = {
        reg_eh, btpoA1_eh, btpi81_eh, poA0_eh, pi80_eh, to60_eh, wo21_eh
    };
    okWireOR #(.N(7)) combine(.okEH(okEH), .okEHx(endpoint_returns));

    reg [31:0] v_op;
    reg [31:0] v_ep;
    reg [31:0] v_regaddr;
    reg [31:0] v_length;
    reg [31:0] v_data;
    reg [31:0] v_tx_count;
    reg [31:0] tx_words [0:7];
    reg [31:0] v_rx_count;
    reg [31:0] rx_words [0:7];
    reg [31:0] v_expected_value;
    reg [31:0] v_expected_error;

    integer command_count = 0;
    integer pipe_in_count = 0;
    integer pipe_out_read_count = 0;
    integer bt_pipe_in_count = 0;
    integer bt_pipe_out_read_count = 0;
    integer bt_in_strobes = 0;
    integer bt_out_strobes = 0;
    integer rx_seen = 0;
    reg [31:0] trigger_seen = 0;
    reg [31:0] expected_wire_in = 0;

    always @(posedge ti_clk) begin
        trigger_seen <= trigger_seen | ep40_trigger;
        if (ep80_write) begin
            if (v_op != OP_WRITE_TO_PIPE_IN || pipe_in_count >= v_tx_count)
                $fatal(1, "Unexpected standard Pipe-In write");
            if (ep80_dataout !== tx_words[pipe_in_count])
                $fatal(1, "Pipe-In word %0d: got %08x expected %08x",
                       pipe_in_count, ep80_dataout, tx_words[pipe_in_count]);
            pipe_in_count = pipe_in_count + 1;
        end
        if (ep81_write) begin
            if (v_op != OP_WRITE_TO_BT_PIPE_IN || bt_pipe_in_count >= v_tx_count)
                $fatal(1, "Unexpected BT Pipe-In write");
            if (ep81_dataout !== tx_words[bt_pipe_in_count])
                $fatal(1, "BT Pipe-In word %0d: got %08x expected %08x",
                       bt_pipe_in_count, ep81_dataout, tx_words[bt_pipe_in_count]);
            bt_pipe_in_count = bt_pipe_in_count + 1;
        end
        if (ep81_blockstrobe) bt_in_strobes = bt_in_strobes + 1;
        if (epA1_blockstrobe) bt_out_strobes = bt_out_strobes + 1;

        if (reset) begin
            epA0_datain <= 0;
            epA1_datain <= 0;
        end else begin
            if (epA0_read) begin
                if (v_op != OP_READ_FROM_PIPE_OUT || pipe_out_read_count >= v_rx_count)
                    $fatal(1, "Unexpected standard Pipe-Out read");
                epA0_datain <= rx_words[pipe_out_read_count];
                pipe_out_read_count = pipe_out_read_count + 1;
            end
            if (epA1_read) begin
                if (v_op != OP_READ_FROM_BT_PIPE_OUT || bt_pipe_out_read_count >= v_rx_count)
                    $fatal(1, "Unexpected BT Pipe-Out read");
                epA1_datain <= rx_words[bt_pipe_out_read_count];
                bt_pipe_out_read_count = bt_pipe_out_read_count + 1;
            end
        end
        if (reg_write)
            register_file[reg_address[7:0]] <= reg_dataout;
    end

    task automatic drive_command;
        integer i;
        integer expected_blocks;
        begin
            pipe_in_count = 0;
            pipe_out_read_count = 0;
            bt_pipe_in_count = 0;
            bt_pipe_out_read_count = 0;
            bt_in_strobes = 0;
            bt_out_strobes = 0;
            rx_seen = 0;
            trigger_seen = 0;
            host_rx_ready = 0;

            if (v_op == OP_SET_WIRE_IN && v_ep == 8'h03)
                expected_wire_in = v_data;
            if (v_op == OP_UPDATE_TRIGGER_OUTS) begin
                // Produce a rising application event before capture.
                ep60_trigger = 0;
                repeat (2) @(posedge ti_clk);
                ep60_trigger = 32'h20;
                repeat (3) @(posedge ti_clk);
            end

            @(negedge ti_clk);
            host_cmd_op = v_op[3:0];
            host_cmd_ep = v_ep[7:0];
            host_cmd_regaddr = v_regaddr;
            host_cmd_length = v_length;
            host_cmd_data = v_data;
            host_cmd_valid = 1;
            while (!host_cmd_ready) @(negedge ti_clk);
            @(posedge ti_clk);
            @(negedge ti_clk);
            host_cmd_valid = 0;

            if (v_op == OP_WRITE_TO_PIPE_IN || v_op == OP_WRITE_TO_BT_PIPE_IN) begin
                for (i = 0; i < v_tx_count; i = i + 1) begin
                    @(negedge ti_clk);
                    host_tx_data = tx_words[i];
                    host_tx_valid = 1;
                    while (!host_tx_ready) @(negedge ti_clk);
                    @(posedge ti_clk);
                    @(negedge ti_clk);
                    host_tx_valid = 0;
                end
            end

            if (v_op == OP_READ_FROM_PIPE_OUT || v_op == OP_READ_FROM_BT_PIPE_OUT) begin
                host_rx_ready = 1;
                while (rx_seen < v_rx_count) begin
                    @(posedge ti_clk);
                    #1;
                    if (host_rx_valid) begin
                        if (host_rx_data !== rx_words[rx_seen])
                            $fatal(1, "Pipe-Out word %0d: got %08x expected %08x",
                                   rx_seen, host_rx_data, rx_words[rx_seen]);
                        rx_seen = rx_seen + 1;
                    end
                end
                // Keep ready asserted until okCore accepts the final buffered
                // word and produces its response. Observing valid is not itself
                // the valid/ready handshake.
            end

            while (!host_rsp_valid) begin
                @(posedge ti_clk);
                #1;
            end
            if (host_rsp_data !== v_expected_value)
                $fatal(1, "Command %0d op %x ep %02x response: got %08x expected %08x",
                       command_count, v_op, v_ep, host_rsp_data, v_expected_value);
            if (host_rsp_error !== v_expected_error[0])
                $fatal(1, "Command %0d response error: got %x expected %x",
                       command_count, host_rsp_error, v_expected_error);

            @(negedge ti_clk);
            host_rsp_ready = 1;
            @(posedge ti_clk);
            @(negedge ti_clk);
            host_rsp_ready = 0;
            host_rx_ready = 0;

            // Allow endpoint CDC pulses and the final registered write to settle.
            repeat (4) @(posedge ti_clk);
            #1;

            if (v_op == OP_UPDATE_WIRE_INS && ep03_dataout !== expected_wire_in)
                $fatal(1, "Wire-In commit: got %08x expected %08x",
                       ep03_dataout, expected_wire_in);
            if (v_op == OP_ACTIVATE_TRIGGER_IN &&
                (trigger_seen & v_data) !== v_data)
                $fatal(1, "Trigger-In mask: got %08x expected %08x",
                       trigger_seen, v_data);
            if (v_op == OP_WRITE_TO_PIPE_IN && pipe_in_count != v_tx_count)
                $fatal(1, "Pipe-In count: got %0d expected %0d",
                       pipe_in_count, v_tx_count);
            if (v_op == OP_WRITE_TO_BT_PIPE_IN && bt_pipe_in_count != v_tx_count)
                $fatal(1, "BT Pipe-In count: got %0d expected %0d",
                       bt_pipe_in_count, v_tx_count);
            if (v_op == OP_READ_FROM_PIPE_OUT && pipe_out_read_count != v_rx_count)
                $fatal(1, "Pipe-Out read count: got %0d expected %0d",
                       pipe_out_read_count, v_rx_count);
            if (v_op == OP_READ_FROM_BT_PIPE_OUT && bt_pipe_out_read_count != v_rx_count)
                $fatal(1, "BT Pipe-Out read count: got %0d expected %0d",
                       bt_pipe_out_read_count, v_rx_count);
            if ((v_op == OP_WRITE_TO_BT_PIPE_IN || v_op == OP_READ_FROM_BT_PIPE_OUT) &&
                v_length != 0) begin
                expected_blocks = (v_length + v_data - 1) / v_data;
                if (v_op == OP_WRITE_TO_BT_PIPE_IN && bt_in_strobes != expected_blocks)
                    $fatal(1, "BT Pipe-In blocks: got %0d expected %0d",
                           bt_in_strobes, expected_blocks);
                if (v_op == OP_READ_FROM_BT_PIPE_OUT && bt_out_strobes != expected_blocks)
                    $fatal(1, "BT Pipe-Out blocks: got %0d expected %0d",
                           bt_out_strobes, expected_blocks);
            end
            if (v_op == OP_UPDATE_TRIGGER_OUTS)
                ep60_trigger = 0;
        end
    endtask

    reg [8*512-1:0] vector_path;
    integer vector_file;
    integer fields;
    integer index;

    initial begin
        for (index = 0; index < 256; index = index + 1)
            register_file[index] = 0;

        repeat (6) @(posedge ti_clk);
        @(negedge ti_clk);
        reset = 0;
        repeat (2) @(posedge ti_clk);

        if (!$value$plusargs("VECTORS=%s", vector_path))
            $fatal(1, "Missing +VECTORS=<file> argument");
        vector_file = $fopen(vector_path, "r");
        if (vector_file == 0)
            $fatal(1, "Cannot open vector file %0s", vector_path);

        while (!$feof(vector_file)) begin
            fields = $fscanf(vector_file,
                "%h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h",
                v_op, v_ep, v_regaddr, v_length, v_data, v_tx_count,
                tx_words[0], tx_words[1], tx_words[2], tx_words[3],
                tx_words[4], tx_words[5], tx_words[6], tx_words[7],
                v_rx_count,
                rx_words[0], rx_words[1], rx_words[2], rx_words[3],
                rx_words[4], rx_words[5], rx_words[6], rx_words[7],
                v_expected_value, v_expected_error);
            if (fields == 25) begin
                drive_command();
                command_count = command_count + 1;
            end else if (!$feof(vector_file)) begin
                $fatal(1, "Malformed vector record %0d: %0d fields",
                       command_count, fields);
            end
        end
        $fclose(vector_file);
        if (command_count == 0)
            $fatal(1, "No co-simulation commands were executed");
        $display("okCore C++/RTL co-simulation: PASS (%0d commands)", command_count);
        $finish;
    end

    initial begin
        #2000000;
        $fatal(1, "Co-simulation timeout at command %0d op %x ep %02x",
               command_count, v_op, v_ep);
    end
endmodule

`default_nettype wire
