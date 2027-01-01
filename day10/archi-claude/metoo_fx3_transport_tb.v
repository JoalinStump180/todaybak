`timescale 1ns/1ps
`default_nettype none

// Cycle-level integration test for the original metoo FX3 transport adapter,
// the real Stage 7.1 okCore, and endpoint RTL. The FX3 FIFO below is a test
// model of the metoo GPIF channel contract, not a GPIF II timing simulation.
module metoo_fx3_transport_tb;
    localparam [7:0] OP_SET_WIRE_IN           = 8'h00;
    localparam [7:0] OP_UPDATE_WIRE_INS       = 8'h01;
    localparam [7:0] OP_UPDATE_WIRE_OUTS      = 8'h02;
    localparam [7:0] OP_GET_WIRE_OUT          = 8'h03;
    localparam [7:0] OP_ACTIVATE_TRIGGER_IN   = 8'h04;
    localparam [7:0] OP_UPDATE_TRIGGER_OUTS   = 8'h05;
    localparam [7:0] OP_GET_TRIGGER_OUT       = 8'h06;
    localparam [7:0] OP_WRITE_REGISTER        = 8'h07;
    localparam [7:0] OP_READ_REGISTER         = 8'h08;
    localparam [7:0] OP_WRITE_TO_PIPE_IN      = 8'h09;
    localparam [7:0] OP_READ_FROM_PIPE_OUT    = 8'h0A;
    localparam [7:0] OP_WRITE_TO_BT_PIPE_IN   = 8'h0B;
    localparam [7:0] OP_READ_FROM_BT_PIPE_OUT = 8'h0C;

    reg ti_clk = 0;
    reg reset = 1;
    always #5 ti_clk = ~ti_clk;

    wire [31:0] gpif_data;
    wire [1:0] gpif_addr;
    wire gpif_cs_n;
    wire gpif_wr_n;
    wire gpif_rd_n;
    wire gpif_oe_n;
    wire gpif_eop_n;
    reg gpif_cmd_ready_n = 1;
    reg gpif_rsp_ready_n = 1;
    reg gpif_pipe_in_ready_n = 1;
    reg gpif_pipe_out_ready_n = 1;

    wire host_cmd_valid;
    wire host_cmd_ready;
    wire [3:0] host_cmd_op;
    wire [31:0] host_cmd_sequence;
    wire [7:0] host_cmd_ep;
    wire [31:0] host_cmd_regaddr;
    wire [31:0] host_cmd_length;
    wire [31:0] host_cmd_data;
    wire host_tx_valid;
    wire host_tx_ready;
    wire [31:0] host_tx_data;
    wire host_rx_valid;
    wire host_rx_ready;
    wire [31:0] host_rx_data;
    wire host_rsp_valid;
    wire host_rsp_ready;
    wire [31:0] host_rsp_data;
    wire host_rsp_error;
    wire [31:0] host_rsp_sequence;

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

    metooFx3Transport dut(
        .clk(ti_clk), .reset(reset),
        .gpif_data(gpif_data), .gpif_addr(gpif_addr),
        .gpif_cs_n(gpif_cs_n), .gpif_wr_n(gpif_wr_n),
        .gpif_rd_n(gpif_rd_n), .gpif_oe_n(gpif_oe_n),
        .gpif_eop_n(gpif_eop_n),
        .gpif_cmd_ready_n(gpif_cmd_ready_n),
        .gpif_rsp_ready_n(gpif_rsp_ready_n),
        .gpif_pipe_in_ready_n(gpif_pipe_in_ready_n),
        .gpif_pipe_out_ready_n(gpif_pipe_out_ready_n),
        .host_cmd_valid(host_cmd_valid), .host_cmd_ready(host_cmd_ready),
        .host_cmd_sequence(host_cmd_sequence), .host_cmd_op(host_cmd_op), .host_cmd_ep(host_cmd_ep),
        .host_cmd_regaddr(host_cmd_regaddr), .host_cmd_length(host_cmd_length),
        .host_cmd_data(host_cmd_data),
        .host_tx_valid(host_tx_valid), .host_tx_ready(host_tx_ready),
        .host_tx_data(host_tx_data),
        .host_rx_valid(host_rx_valid), .host_rx_ready(host_rx_ready),
        .host_rx_data(host_rx_data),
        .host_rsp_valid(host_rsp_valid), .host_rsp_ready(host_rsp_ready),
        .host_rsp_data(host_rsp_data), .host_rsp_error(host_rsp_error),
        .host_rsp_sequence(host_rsp_sequence)
    );

    okCore core(
        .ti_clk(ti_clk), .reset(reset),
        .host_cmd_valid(host_cmd_valid), .host_cmd_ready(host_cmd_ready),
        .host_cmd_sequence(host_cmd_sequence), .host_cmd_op(host_cmd_op), .host_cmd_ep(host_cmd_ep),
        .host_cmd_regaddr(host_cmd_regaddr), .host_cmd_length(host_cmd_length),
        .host_cmd_data(host_cmd_data),
        .host_cmd_abort_valid(1'b0), .host_cmd_abort_sequence(32'd0),
        .host_cmd_abort_word_count(32'd0), .host_cmd_abort_ready(),
        .host_tx_valid(host_tx_valid), .host_tx_ready(host_tx_ready),
        .host_tx_data(host_tx_data),
        .host_rx_valid(host_rx_valid), .host_rx_ready(host_rx_ready),
        .host_rx_data(host_rx_data),
        .host_rsp_valid(host_rsp_valid), .host_rsp_ready(host_rsp_ready),
        .host_rsp_data(host_rsp_data), .host_rsp_error(host_rsp_error),
        .host_rsp_sequence(host_rsp_sequence), .okHE(okHE), .okEH(okEH)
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

    reg [31:0] command_words [0:5];
    reg [31:0] pipe_tx_words [0:7];
    reg [31:0] pipe_rx_words [0:7];
    reg [31:0] response_words [0:3];
    reg [31:0] pipe_out_words [0:7];

    integer command_read_count = 0;
    integer pipe_in_read_count = 0;
    integer response_write_count = 0;
    integer pipe_out_write_count = 0;
    integer pipe_in_count = 0;
    integer pipe_out_read_count = 0;
    integer bt_pipe_in_count = 0;
    integer bt_pipe_out_read_count = 0;
    integer bt_in_strobes = 0;
    integer bt_out_strobes = 0;
    integer command_count = 0;
    reg [31:0] trigger_seen = 0;
    reg [31:0] expected_wire_in = 0;
    reg [7:0] current_op = 0;
    integer current_length = 0;

    integer cmd_delay = 0;
    integer rsp_delay = 0;
    integer pipe_in_delay = 0;
    integer pipe_out_delay = 0;
    integer cmd_stall_cycles = 0;
    integer rsp_stall_cycles = 0;
    integer tx_stall_cycles = 0;
    integer rx_stall_cycles = 0;

    // The selected word remains combinationally available throughout both
    // SETUP and CAPTURE. Consume it only at CAPTURE, after the adapter has
    // sampled the bus; advancing in SETUP would skip or duplicate a word.
    reg [31:0] fake_read_data;
    always @* begin
        if (gpif_addr == 0)
            fake_read_data = command_words[command_read_count];
        else if (gpif_addr == 2)
            fake_read_data = pipe_tx_words[pipe_in_read_count];
        else
            fake_read_data = 32'hDEADBEEF;
    end
    assign gpif_data = !gpif_cs_n && !gpif_oe_n &&
                       (gpif_addr == 0 || gpif_addr == 2)
        ? fake_read_data : 32'bz;

    always @(posedge ti_clk) begin
        if (dut.state == 1 && gpif_addr == 0 && !gpif_cmd_ready_n) begin
            command_read_count <= command_read_count + 1;
            if (command_read_count == 5)
                gpif_cmd_ready_n <= 1;
        end
        if (dut.state == 5 && gpif_addr == 2 && !gpif_pipe_in_ready_n) begin
            pipe_in_read_count <= pipe_in_read_count + 1;
            if (pipe_in_read_count == current_length - 1)
                gpif_pipe_in_ready_n <= 1;
        end
        if (!gpif_cs_n && !gpif_wr_n && gpif_addr == 1 && !gpif_rsp_ready_n) begin
            if (response_write_count > 3)
                $fatal(1, "Response contains more than four words");
            if ((response_write_count == 3) != !gpif_eop_n)
                $fatal(1, "Response EOP mismatch at word %0d", response_write_count);
            response_words[response_write_count] = gpif_data;
            response_write_count = response_write_count + 1;
        end
        if (!gpif_cs_n && !gpif_wr_n && gpif_addr == 3 && !gpif_pipe_out_ready_n) begin
            if (pipe_out_write_count >= current_length)
                $fatal(1, "Unexpected Pipe-Out write beyond requested length");
            if ((pipe_out_write_count == current_length - 1) != !gpif_eop_n)
                $fatal(1, "Pipe-Out EOP mismatch at word %0d", pipe_out_write_count);
            if (pipe_out_write_count < 8 &&
                gpif_data !== pipe_rx_words[pipe_out_write_count])
                $fatal(1, "Pipe-Out word %0d: got %08x expected %08x",
                       pipe_out_write_count, gpif_data,
                       pipe_rx_words[pipe_out_write_count]);
            pipe_out_words[pipe_out_write_count] = gpif_data;
            pipe_out_write_count = pipe_out_write_count + 1;
        end

        if (dut.state == 0 && gpif_cmd_ready_n)
            cmd_stall_cycles = cmd_stall_cycles + 1;
        if (dut.state == 11 && gpif_rsp_ready_n)
            rsp_stall_cycles = rsp_stall_cycles + 1;
        if (dut.state == 4 && gpif_pipe_in_ready_n)
            tx_stall_cycles = tx_stall_cycles + 1;
        if (dut.state == 8 && gpif_pipe_out_ready_n)
            rx_stall_cycles = rx_stall_cycles + 1;

        if (cmd_delay > 0) begin
            cmd_delay = cmd_delay - 1;
            if (cmd_delay == 0)
                gpif_cmd_ready_n = 0;
        end
        if (rsp_delay > 0) begin
            rsp_delay = rsp_delay - 1;
            if (rsp_delay == 0)
                gpif_rsp_ready_n = 0;
        end
        if (pipe_in_delay > 0) begin
            pipe_in_delay = pipe_in_delay - 1;
            if (pipe_in_delay == 0)
                gpif_pipe_in_ready_n = 0;
        end
        if (pipe_out_delay > 0) begin
            pipe_out_delay = pipe_out_delay - 1;
            if (pipe_out_delay == 0)
                gpif_pipe_out_ready_n = 0;
        end
    end

    always @(posedge ti_clk) begin
        trigger_seen <= trigger_seen | ep40_trigger;
        if (ep80_write) begin
            if (current_op != OP_WRITE_TO_PIPE_IN ||
                pipe_in_count >= current_length)
                $fatal(1, "Unexpected standard Pipe-In endpoint write");
            if (ep80_dataout !== pipe_tx_words[pipe_in_count])
                $fatal(1, "Pipe-In word %0d: got %08x expected %08x",
                       pipe_in_count, ep80_dataout, pipe_tx_words[pipe_in_count]);
            pipe_in_count = pipe_in_count + 1;
        end
        if (ep81_write) begin
            if (current_op != OP_WRITE_TO_BT_PIPE_IN ||
                bt_pipe_in_count >= current_length)
                $fatal(1, "Unexpected block Pipe-In endpoint write");
            if (ep81_dataout !== pipe_tx_words[bt_pipe_in_count])
                $fatal(1, "Block Pipe-In word %0d: got %08x expected %08x",
                       bt_pipe_in_count, ep81_dataout,
                       pipe_tx_words[bt_pipe_in_count]);
            bt_pipe_in_count = bt_pipe_in_count + 1;
        end
        if (ep81_blockstrobe)
            bt_in_strobes = bt_in_strobes + 1;
        if (epA1_blockstrobe)
            bt_out_strobes = bt_out_strobes + 1;

        if (reset) begin
            epA0_datain <= 0;
            epA1_datain <= 0;
        end else begin
            if (epA0_read) begin
                if (current_op != OP_READ_FROM_PIPE_OUT ||
                    pipe_out_read_count >= current_length)
                    $fatal(1, "Unexpected standard Pipe-Out endpoint read");
                epA0_datain <= pipe_rx_words[pipe_out_read_count];
                pipe_out_read_count = pipe_out_read_count + 1;
            end
            if (epA1_read) begin
                if (current_op != OP_READ_FROM_BT_PIPE_OUT ||
                    bt_pipe_out_read_count >= current_length)
                    $fatal(1, "Unexpected block Pipe-Out endpoint read");
                epA1_datain <= pipe_rx_words[bt_pipe_out_read_count];
                bt_pipe_out_read_count = bt_pipe_out_read_count + 1;
            end
        end
        if (reg_write)
            register_file[reg_address[7:0]] <= reg_dataout;
    end

    task automatic transact;
        input [23:0] prefix;
        input [7:0] op;
        input [7:0] endpoint;
        input [31:0] regaddr;
        input [31:0] length_words;
        input [31:0] data;
        input [31:0] sequence;
        input [7:0] expected_status;
        input [31:0] expected_value;
        input [31:0] expected_transferred;
        integer expected_blocks;
        begin
            current_op = op;
            current_length = length_words;
            command_read_count = 0;
            pipe_in_read_count = 0;
            response_write_count = 0;
            pipe_out_write_count = 0;
            pipe_in_count = 0;
            pipe_out_read_count = 0;
            bt_pipe_in_count = 0;
            bt_pipe_out_read_count = 0;
            bt_in_strobes = 0;
            bt_out_strobes = 0;
            trigger_seen = 0;

            command_words[0] = {op, prefix};
            command_words[1] = {16'h0018, 8'h00, endpoint};
            command_words[2] = sequence;
            command_words[3] = regaddr;
            command_words[4] = length_words;
            command_words[5] = data;

            gpif_cmd_ready_n = cmd_delay > 0;
            gpif_rsp_ready_n = rsp_delay > 0;
            gpif_pipe_in_ready_n = pipe_in_delay > 0;
            gpif_pipe_out_ready_n = pipe_out_delay > 0;

            if (op == OP_SET_WIRE_IN && endpoint == 8'h03)
                expected_wire_in = data;

            while (response_write_count < 4) begin
                @(posedge ti_clk);
                #1;
            end

            if (response_words[0][23:0] !== 24'h01544D)
                $fatal(1, "Command %0d response prefix: %08x",
                       command_count, response_words[0]);
            if (response_words[0][31:24] !== expected_status)
                $fatal(1, "Command %0d status: got %02x expected %02x",
                       command_count, response_words[0][31:24], expected_status);
            if (response_words[1] !== sequence)
                $fatal(1, "Command %0d sequence: got %08x expected %08x",
                       command_count, response_words[1], sequence);
            if (response_words[2] !== expected_value)
                $fatal(1, "Command %0d value: got %08x expected %08x",
                       command_count, response_words[2], expected_value);
            if (response_words[3] !== expected_transferred)
                $fatal(1, "Command %0d transferred: got %08x expected %08x",
                       command_count, response_words[3], expected_transferred);

            gpif_cmd_ready_n = 1;
            gpif_rsp_ready_n = 1;
            gpif_pipe_in_ready_n = 1;
            gpif_pipe_out_ready_n = 1;
            repeat (4) @(posedge ti_clk);
            #1;

            if (op == OP_UPDATE_WIRE_INS && ep03_dataout !== expected_wire_in)
                $fatal(1, "Wire-In commit: got %08x expected %08x",
                       ep03_dataout, expected_wire_in);
            if (op == OP_ACTIVATE_TRIGGER_IN &&
                (trigger_seen & data) !== data)
                $fatal(1, "Trigger-In mask: got %08x expected %08x",
                       trigger_seen, data);
            if (op == OP_WRITE_TO_PIPE_IN &&
                (pipe_in_count != current_length ||
                 pipe_in_read_count != current_length))
                $fatal(1, "Pipe-In counts: endpoint %0d GPIF %0d expected %0d",
                       pipe_in_count, pipe_in_read_count, current_length);
            if (op == OP_READ_FROM_PIPE_OUT &&
                (pipe_out_read_count != current_length ||
                 pipe_out_write_count != current_length))
                $fatal(1, "Pipe-Out counts: endpoint %0d GPIF %0d expected %0d",
                       pipe_out_read_count, pipe_out_write_count, current_length);
            if (op == OP_WRITE_TO_BT_PIPE_IN && expected_status == 0 &&
                (bt_pipe_in_count != current_length ||
                 pipe_in_read_count != current_length))
                $fatal(1, "Block Pipe-In counts: endpoint %0d GPIF %0d expected %0d",
                       bt_pipe_in_count, pipe_in_read_count, current_length);
            if (op == OP_WRITE_TO_BT_PIPE_IN && expected_status != 0 &&
                (bt_pipe_in_count != 0 || pipe_in_read_count != 0))
                $fatal(1, "Failed block Pipe-In streamed data: endpoint %0d GPIF %0d",
                       bt_pipe_in_count, pipe_in_read_count);
            if (op == OP_READ_FROM_BT_PIPE_OUT && expected_status == 0 &&
                (bt_pipe_out_read_count != current_length ||
                 pipe_out_write_count != current_length))
                $fatal(1, "Block Pipe-Out counts: endpoint %0d GPIF %0d expected %0d",
                       bt_pipe_out_read_count, pipe_out_write_count, current_length);
            if (op == OP_READ_FROM_BT_PIPE_OUT && expected_status != 0 &&
                (bt_pipe_out_read_count != 0 || pipe_out_write_count != 0))
                $fatal(1, "Failed block Pipe-Out streamed data: endpoint %0d GPIF %0d",
                       bt_pipe_out_read_count, pipe_out_write_count);
            if ((op == OP_WRITE_TO_BT_PIPE_IN ||
                 op == OP_READ_FROM_BT_PIPE_OUT) &&
                length_words != 0 && data != 0) begin
                expected_blocks = (length_words + data - 1) / data;
                if (op == OP_WRITE_TO_BT_PIPE_IN &&
                    bt_in_strobes != expected_blocks)
                    $fatal(1, "Block Pipe-In strobes: got %0d expected %0d",
                           bt_in_strobes, expected_blocks);
                if (op == OP_READ_FROM_BT_PIPE_OUT &&
                    bt_out_strobes != expected_blocks)
                    $fatal(1, "Block Pipe-Out strobes: got %0d expected %0d",
                           bt_out_strobes, expected_blocks);
            end
            if (op == OP_UPDATE_TRIGGER_OUTS)
                ep60_trigger = 0;
            command_count = command_count + 1;
        end
    endtask

    integer trace_cycles = 0;
    always @(posedge ti_clk) begin
        if ($test$plusargs("TRACE") && trace_cycles > 250 && trace_cycles < 350) begin
            $display("TRACE t=%0t state=%0d addr=%0d cs=%b wr=%b rd=%b oe=%b eop=%b flags=%b%b%b%b cmdrd=%0d txrd=%0d rspwr=%0d data=%08x corecmd=%b corersp=%b",
                $time, dut.state, gpif_addr, gpif_cs_n, gpif_wr_n,
                gpif_rd_n, gpif_oe_n, gpif_eop_n,
                gpif_cmd_ready_n, gpif_rsp_ready_n,
                gpif_pipe_in_ready_n, gpif_pipe_out_ready_n,
                command_read_count, pipe_in_read_count,
                response_write_count, gpif_data,
                host_cmd_valid, host_rsp_valid);
        end
        trace_cycles = trace_cycles + 1;
    end

    integer index;
    initial begin
        for (index = 0; index < 256; index = index + 1)
            register_file[index] = 0;
        for (index = 0; index < 8; index = index + 1) begin
            pipe_tx_words[index] = 32'h01020300 + index;
            pipe_rx_words[index] = 32'hA0B0C000 + index;
            pipe_out_words[index] = 0;
        end

        repeat (6) @(posedge ti_clk);
        @(negedge ti_clk);
        reset = 0;
        repeat (2) @(posedge ti_clk);

        cmd_delay = 12;
        rsp_delay = 60;
        transact(24'h01544D, OP_SET_WIRE_IN, 8'h03, 0, 0,
                 32'h11223344, 32'h00000001, 0, 0, 0);
        transact(24'h01544D, OP_UPDATE_WIRE_INS, 0, 0, 0,
                 0, 32'h00000002, 0, 0, 0);
        transact(24'h01544D, OP_UPDATE_WIRE_OUTS, 0, 0, 0,
                 0, 32'h00000003, 0, 0, 0);
        transact(24'h01544D, OP_GET_WIRE_OUT, 8'h21, 0, 0,
                 0, 32'h00000004, 0, 32'hABCDEF01, 0);

        transact(24'h01544D, OP_ACTIVATE_TRIGGER_IN, 8'h40, 0, 0,
                 32'h00000020, 32'h00000005, 0, 0, 0);
        ep60_trigger = 32'h00000020;
        transact(24'h01544D, OP_UPDATE_TRIGGER_OUTS, 0, 0, 0,
                 0, 32'h00000006, 0, 0, 0);
        transact(24'h01544D, OP_GET_TRIGGER_OUT, 8'h60, 0, 0,
                 0, 32'h00000007, 0, 32'h00000020, 0);

        transact(24'h01544D, OP_WRITE_REGISTER, 0, 32'h00000055, 0,
                 32'h89ABCDEF, 32'h00000008, 0, 0, 0);
        transact(24'h01544D, OP_READ_REGISTER, 0, 32'h00000055, 0,
                 0, 32'h00000009, 0, 32'h89ABCDEF, 0);

        pipe_in_delay = 30;
        transact(24'h01544D, OP_WRITE_TO_PIPE_IN, 8'h80, 0, 3,
                 0, 32'h0000000A, 0, 0, 12);
        pipe_out_delay = 30;
        transact(24'h01544D, OP_READ_FROM_PIPE_OUT, 8'hA0, 0, 3,
                 0, 32'h0000000B, 0, 0, 12);
        transact(24'h01544D, OP_WRITE_TO_BT_PIPE_IN, 8'h81, 0, 5,
                 2, 32'h0000000C, 0, 0, 20);
        transact(24'h01544D, OP_READ_FROM_BT_PIPE_OUT, 8'hA1, 0, 5,
                 2, 32'h0000000D, 0, 0, 20);

        transact(24'h01544D, OP_WRITE_TO_PIPE_IN, 8'h80, 0, 0,
                 0, 32'h0000000E, 0, 0, 0);
        transact(24'h01544D, OP_READ_FROM_PIPE_OUT, 8'hA0, 0, 0,
                 0, 32'h0000000F, 0, 0, 0);

        transact(24'h000000, OP_SET_WIRE_IN, 8'h03, 0, 0,
                 0, 32'h00000010, 8, 0, 0);
        transact(24'h01544D, 8'h7F, 0, 0, 0,
                 0, 32'h00000011, 1, 0, 0);
        transact(24'h01544D, OP_WRITE_TO_BT_PIPE_IN, 8'h81, 0, 1,
                 0, 32'h00000012, 5, 0, 0);

        if (cmd_stall_cycles == 0 || rsp_stall_cycles == 0 ||
            tx_stall_cycles == 0 || rx_stall_cycles == 0)
            $fatal(1, "Backpressure not exercised: cmd %0d rsp %0d tx %0d rx %0d",
                   cmd_stall_cycles, rsp_stall_cycles, tx_stall_cycles,
                   rx_stall_cycles);

        $display("metoo FX3 transport/okCore integration: PASS (%0d commands)",
                 command_count);
        $finish;
    end

    initial begin
        #1000000;
        $fatal(1, "Transport integration timeout at command %0d op %02x",
               command_count, current_op);
    end
endmodule

`default_nettype wire
