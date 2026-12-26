# Vivado Workflow Explanation

> Platform: chatgpt · Model: auto · Updated: 2026-12-23T03:49:14.202Z

## ?? User

User A.T.: 20261223-11:44:50

hi,  , for the cypress fx3 and vivado related topics , can u give  a very very thorough treatment on the vivado typical workflow of turn an behavior model into simulation code and synthetic code part ?

## ?? Assistant

Assistant A.T.: 20261223-11:46:29

Absolutely. For your Cypress FX3 + Xilinx Vivado development, this is one of the most important subjects to understand before proceeding with the actual FPGA RTL implementation.

I want to treat this as a proper FPGA engineering workflow, rather than simply explaining which Vivado buttons to click.

We will follow the complete engineering process:

**Behavioral specification → RTL design → Simulation → Functional verification → Synthesis → Implementation → Timing analysis → Bitstream generation → FPGA hardware validation.**

There is one important distinction to establish first:

- **Simulation code** is primarily intended to verify whether your RTL design behaves correctly.
- **Synthesis code** is the synthesizable RTL that Vivado translates into actual FPGA hardware.
- They can share the same RTL modules, but their supporting code, purposes, restrictions, and execution environments are different.

For your platform, the target architecture is:

- FPGA: Xilinx Artix-7.
- USB controller: Cypress EZ-USB FX3, CYUSB3014.
- FPGA–FX3 interface: 16-bit GPIF data bus.
- Development emphasis: FPGA RTL, FX3 firmware, and their integration.

The central idea is that you do not directly turn a behavioral model into simulation code and then convert that simulation code into hardware.

Instead, you create an RTL implementation of the behavior, verify that implementation using a simulation environment, and synthesize the synthesizable portion of that same RTL.

# Part 1. The complete Vivado engineering workflow

## 1. First understand the big picture

The typical Vivado workflow looks like this:

<box border radius="lg" padding={3} gap={3}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 1 — Behavioral specification**

    <text color="secondary" size="xs">What should the FPGA do?</text>
    <badge color="info">Design intent</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 2 — RTL architecture and coding**

    <text color="secondary" size="xs">Translate behavior into registers, state machines, datapaths and interfaces.</text>
    <badge color="info">Synthesizable Verilog/SystemVerilog</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box border={{size:1,color:"#16A34A"}} radius="md" padding={3} gap={2}>
    <title size="lg" color="success" textAlign="center">Stage 3 — RTL behavioral simulation</title>
    <text color="secondary" size="xs" textAlign="center">Verify the RTL against the intended behavior.</text>
    <grid columns={2} gap={2}>
      <grid-item background="rgba(22,163,74,0.09)" radius="md" padding={2}>
        **DUT**

        <text size="xs" color="secondary">Design Under Test</text>
      </grid-item>
      <grid-item background="rgba(22,163,74,0.09)" radius="md" padding={2}>
        **Testbench**

        <text size="xs" color="secondary">Stimulus + checking</text>
      </grid-item>
    </grid>
    <badge color="success">Simulation only — not synthesized</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 4 — RTL synthesis**

    <text color="secondary" size="xs">Translate synthesizable RTL into a logical FPGA netlist.</text>
    <badge color="info">Synthesis</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 5 — Implementation**

    <text color="secondary" size="xs">Optimization, placement, routing and physical timing analysis.</text>
    <badge color="info">Implementation</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 6 — Bitstream generation**

    <text color="secondary" size="xs">Produce the FPGA configuration image.</text>
    <badge color="success">FPGA programming artifact</badge>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(22,163,74,0.10)" radius="md" padding={3} align="center" gap={1}>
    **Stage 7 — Hardware validation**

    <text color="secondary" size="xs">Program Artix-7 and validate communication with FX3.</text>
  </box>
</box>

This is consistent with AMD's documented Vivado design flow. See the <Link ref="turn116592search0" title="UG900 — Logic Simulation"/> and <Link ref="turn116592search2" title="UG901 — Synthesis"/>.

There is an important detail: **simulation is not a one-time step that you perform only before synthesis.**

Simulation can occur at multiple points:

1. RTL behavioral simulation.
2. Post-synthesis functional simulation.
3. Post-implementation functional or timing simulation.

For ordinary RTL development, the first one is your primary verification activity. The later ones are additional verification stages.

---

## 2. What exactly is a behavioral model?

Before opening Vivado, we need to distinguish three different things that engineers sometimes all call a behavioral model.

### 2.1 Behavioral specification

This is a description of what a circuit should do, without necessarily specifying its internal hardware implementation.

For example:

Suppose we want an FPGA register endpoint.

Its behavior might be described as:

- The FPGA maintains a 32-bit register.
- When a valid write request arrives, the register captures the incoming data.
- When a read request arrives, the FPGA returns the current register value.
- Reset initializes the register to zero.
- Invalid requests must not modify the register.

This is a behavioral specification.

It can exist as:
- A written engineering document.
- A state-transition diagram.
- A timing diagram.
- A truth table.
- A Python reference model.
- A C/C++ behavioral model.
- An existing simulation model.

It is not necessarily Verilog.

### 2.2 Behavioral RTL model

This is the actual Verilog/SystemVerilog implementation of the specified behavior.

For example:

```verilog
module register_endpoint (
    input  wire        clk,
    input  wire        rst,
    input  wire        write_valid,
    input  wire [31:0] write_data,
    output reg  [31:0] register_value
);

always @(posedge clk) begin
    if (rst)
        register_value <= 32'h00000000;
    else if (write_valid)
        register_value <= write_data;
end

endmodule
```

This is behavioral RTL.

It describes the behavior of a sequential circuit using a clocked process.

Importantly, it is also synthesizable RTL.

Vivado can translate this description into actual FPGA hardware.

### 2.3 Simulation testbench

The testbench is separate from the circuit.

Its job is to exercise the RTL and check the results.

For example:

- Generate a clock.
- Assert and release reset.
- Write `0x12345678`.
- Check that the register contains `0x12345678`.
- Write another value.
- Check that the register updates correctly.
- Verify that reset returns the register to zero.

The testbench is not the hardware implementation.

It is the verification environment surrounding the hardware implementation.

### The relationship

| Item | Main purpose | Synthesized? |
|---|---|---|
| Behavioral specification | Define expected behavior | No |
| Behavioral RTL | Describe circuit behavior | Yes, if supported |
| Simulation testbench | Exercise and verify RTL | No |
| Simulation assertions/checkers | Detect incorrect behavior | No |
| XDC constraints | Define physical and timing requirements | Used by synthesis/implementation as applicable |
| Synthesized netlist | Represent FPGA logic | Already synthesized |

This distinction is fundamental.

**You do not convert a testbench into FPGA hardware. You synthesize the RTL that the testbench verifies.**

---

# Part 2. The design-entry stage: from behavior to RTL

## 3. Start with requirements, not Verilog

A professional FPGA project should not begin with someone immediately writing `always` blocks.

First, define the circuit's functional requirements.

Let's use an example relevant to your FX3 platform.

Suppose we are designing a small FPGA-side register endpoint.

### 3.1 Define the interface

| Signal | Direction | Width | Meaning |
|---|---|---:|---|
| clk | Input | 1 | System clock |
| rst | Input | 1 | Reset |
| wr_valid | Input | 1 | Write request valid |
| wr_data | Input | 32 | Write data |
| rd_valid | Input | 1 | Read request valid |
| rd_data | Output | 32 | Read data |
| rd_ready | Output | 1 | Read response ready |

These signals define the external interface.

Notice that we have not yet decided exactly how the internal implementation works.

### 3.2 Define the functional requirements

For example:

| ID | Requirement |
|---|---|
| REQ-001 | Reset initializes the register to zero. |
| REQ-002 | A valid write updates the register. |
| REQ-003 | An invalid write does not update the register. |
| REQ-004 | A read request returns the current register value. |
| REQ-005 | The read response is held until accepted. |

This creates a verification target.

Each requirement should eventually have at least one simulation test.

### 3.3 Define timing behavior

This is particularly important.

For example:

At clock edge N:

- `wr_valid = 1`
- `wr_data = 32'h12345678`

After that clock edge:

- `register_value = 32'h12345678`

This is a synchronous sequential behavior.

But what if `wr_valid` arrives between clock edges?

The circuit does not necessarily capture it immediately.

The exact capture condition must be defined.

This is why timing diagrams are often more useful than a purely textual behavioral description.

---

## 4. Translate the behavior into an RTL architecture

Once the requirements are defined, identify the internal hardware.

For our register endpoint:

<box border radius="lg" padding={3} gap={2}>
  **Register endpoint architecture**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    Write request

    <text color="secondary" size="xs">wr_valid + wr_data</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    **Write control logic**

    <text color="secondary" size="xs">Detect valid write and determine whether to update.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box background="rgba(22,163,74,0.10)" radius="md" padding={3} align="center">
    **32-bit register**

    <title size="2xl" color="success" tabularNums>32 bits</title>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    **Read control logic**

    <text color="secondary" size="xs">Select and present the stored register value.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    Read response

    <text color="secondary" size="xs">rd_data + rd_ready</text>
  </box>
</box>

Now we know what needs to be implemented:

- A 32-bit register.
- Write control logic.
- Read control logic.
- Reset behavior.

These will become RTL constructs.

### 4.1 Map the architecture to Verilog constructs

| Hardware concept | Typical Verilog construct |
|---|---|
| Clocked register | `always @(posedge clk)` |
| Reset logic | `if (rst)` |
| State machine | `case (state)` |
| Combinational logic | `always @(*)` |
| Continuous assignment | `assign` |
| Memory | Array or inferred RAM |
| FIFO | Memory + pointers + counters |
| Clock-domain crossing | Synchronizer or asynchronous FIFO |

This is where behavioral modeling becomes actual RTL engineering.

---

## 5. Understand the difference between behavioral RTL and structural RTL

There are two common styles of describing hardware.

### Behavioral RTL

You describe what the circuit should do.

```verilog
always @(posedge clk) begin
    if (rst)
        count <= 0;
    else if (enable)
        count <= count + 1;
end
```

You do not explicitly instantiate the individual flip-flops or gates.

Vivado determines the required hardware.

### Structural RTL

You explicitly instantiate and connect hardware modules.

For example:

```verilog
counter_register counter_inst (
    .clk(clk),
    .rst(rst),
    .enable(enable),
    .count(count)
);
```

At a higher level, a design might instantiate:

- Clocking Wizard.
- Block Memory Generator.
- FIFO Generator.
- AXI infrastructure.
- Custom RTL modules.

Structural RTL describes how the components are connected.

### Which should you use?

For your initial Artix-7 implementation, I recommend:

**Use behavioral RTL for the internal logic and structural RTL for system-level integration.**

For example:

```text
fpga_top
    |
    +-- clock_reset
    |
    +-- gpif_interface
    |
    +-- gpif_word_adapter
    |
    +-- endpoint_dispatcher
    |
    +-- wire_endpoint
    |
    +-- trigger_endpoint
    |
    +-- pipe_endpoint
    |
    +-- fifo_controller
```

Each module can contain behavioral RTL internally.

The top-level module connects those modules together.

This is a very common professional FPGA design style.

---

# Part 3. The simulation environment

## 6. What does a simulation project actually contain?

A Vivado simulation project usually has two logically separate source collections.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">Vivado project</title>
  <box border radius="md" padding={3} gap={2}>
    <row align="center" gap={2}>
      <icon name="cpu" color="#16A34A" size="lg"/>
      **Design Sources**
      <spacer/>
      <badge color="success">DUT</badge>
    </row>
    ```text
    fpga_top.v
    register_endpoint.v
    endpoint_dispatcher.v
    fifo_controller.v
    gpif_interface.v
    ```
    <text color="secondary" size="xs">The actual RTL design that will eventually be synthesized.</text>
  </box>
  <box border radius="md" padding={3} gap={2}>
    <row align="center" gap={2}>
      <icon name="flask-conical" color="#2563EB" size="lg"/>
      **Simulation Sources**
      <spacer/>
      <badge color="info">Testbench</badge>
    </row>
    ```text
    tb_fpga_top.sv
    tb_register_endpoint.sv
    tb_gpif_interface.sv
    fx3_behavioral_model.sv
    ```
    <text color="secondary" size="xs">Testbenches and external behavioral models used to exercise the RTL.</text>
  </box>
</box>

The testbench instantiates the DUT.

For example:

```verilog
module tb_register_endpoint;

reg clk;
reg rst;
reg write_valid;
reg [31:0] write_data;

wire [31:0] register_value;

register_endpoint dut (
    .clk(clk),
    .rst(rst),
    .write_valid(write_valid),
    .write_data(write_data),
    .register_value(register_value)
);

endmodule
```

Here:

- `tb_register_endpoint` is the testbench.
- `dut` is the Device Under Test.
- `register_endpoint` is the synthesizable RTL module.

Vivado understands this hierarchy.

It compiles both sets of files into a simulation executable, but the testbench is not included in the synthesis design.

AMD explains this distinction in <Link ref="turn116592search36" title="UG900 — Preparing for Simulation"/>.

---

## 7. What does a testbench actually do?

A testbench normally performs five jobs.

1. Instantiate the DUT.
2. Generate clock and reset.
3. Generate input stimulus.
4. Observe outputs.
5. Check whether actual behavior matches expected behavior.

Let's build a complete simple example.

### 7.1 Synthesizable RTL module

File: `register_endpoint.v`

```verilog
module register_endpoint (
    input wire clk,
    input wire rst,

    input wire write_valid,
    input wire [31:0] write_data,

    output reg [31:0] register_value
);

always @(posedge clk) begin
    if (rst)
        register_value <= 32'h00000000;
    else if (write_valid)
        register_value <= write_data;
end

endmodule
```

### 7.2 Simulation testbench

File: `tb_register_endpoint.sv`

```systemverilog
`timescale 1ns / 1ps

module tb_register_endpoint;

reg clk;
reg rst;
reg write_valid;
reg [31:0] write_data;

wire [31:0] register_value;

// Instantiate DUT
register_endpoint dut (
    .clk(clk),
    .rst(rst),
    .write_valid(write_valid),
    .write_data(write_data),
    .register_value(register_value)
);

// Generate 100 MHz clock
initial begin
    clk = 0;
    forever #5 clk = ~clk;
end

// Test sequence
initial begin

    // Initialize inputs
    rst = 1;
    write_valid = 0;
    write_data = 0;

    // Hold reset
    repeat (3) @(posedge clk);

    // Release reset away from active sampling edge
    @(negedge clk);
    rst = 0;

    // Write first value
    write_valid = 1;
    write_data = 32'h12345678;

    @(posedge clk);
    #1;

    if (register_value !== 32'h12345678)
        $fatal(1, "First write failed");

    // Write second value
    @(negedge clk);
    write_data = 32'hAABBCCDD;

    @(posedge clk);
    #1;

    if (register_value !== 32'hAABBCCDD)
        $fatal(1, "Second write failed");

    // Disable writes
    @(negedge clk);
    write_valid = 0;
    write_data = 32'hFFFFFFFF;

    @(posedge clk);
    #1;

    if (register_value !== 32'hAABBCCDD)
        $fatal(1, "Register changed unexpectedly");

    // Test reset again
    @(negedge clk);
    rst = 1;

    @(posedge clk);
    #1;

    if (register_value !== 32'h00000000)
        $fatal(1, "Reset failed");

    $display("ALL TESTS PASSED");

    $finish;

end

endmodule
```

This is a complete small simulation environment.

Notice the difference between the two files:

| RTL | Testbench |
|---|---|
| `always @(posedge clk)` | `initial` |
| Hardware clock input | Simulated clock generation |
| Register storage | Stimulus generation |
| Synthesizable behavior | `$display` and `$fatal` |
| Actual FPGA logic | Verification logic |

### 7.3 What does the simulation look like?

<box border radius="lg" padding={3} gap={2}>
  **Expected simulation sequence**
  <table>
    <table-row>
      <table-cell width="22%">
        **Phase**
      </table-cell>
      <table-cell>
        **Input**
      </table-cell>
      <table-cell>
        **Expected register**
      </table-cell>
    </table-row>
    <table-row>
      <table-cell>Reset</table-cell>
      <table-cell>`rst = 1`</table-cell>
      <table-cell>`00000000`</table-cell>
    </table-row>
    <table-row>
      <table-cell>Write 1</table-cell>
      <table-cell>`12345678`</table-cell>
      <table-cell>`12345678`</table-cell>
    </table-row>
    <table-row>
      <table-cell>Write 2</table-cell>
      <table-cell>`AABBCCDD`</table-cell>
      <table-cell>`AABBCCDD`</table-cell>
    </table-row>
    <table-row>
      <table-cell>Write disabled</table-cell>
      <table-cell>`FFFFFFFF`</table-cell>
      <table-cell>`AABBCCDD`</table-cell>
    </table-row>
    <table-row>
      <table-cell>Reset again</table-cell>
      <table-cell>`rst = 1`</table-cell>
      <table-cell>`00000000`</table-cell>
    </table-row>
  </table>
  <badge color="success">Expected result: ALL TESTS PASSED</badge>
</box>

This is the fundamental simulation process.

You create the testbench, run the simulator, inspect the waveform, and check the expected results.

---

# Part 4. How to operate Vivado for simulation

## 8. Create a Vivado RTL project

When you open Vivado, the typical initial workflow is:

<AsyncImage query="AMD Xilinx Vivado IDE create project wizard RTL project welcome screen" aspectRatio="16:9" width="100%" maxHeight={230} fit="contain"/>

### Step 1 — Create Project

Select:

`File → Project → New`

Give the project a name, for example:

```text
frontpanel_fpga
```

Choose a project directory:

```text
frontpanel_fpga/
```

Select:

- RTL Project.
- Do not specify sources at this stage, if you prefer adding them later.
- Select the appropriate Artix-7 FPGA part.

**Important:** Artix-7 is a device family, not a complete part number. We eventually need the exact FPGA part number to configure the project correctly.

### Step 2 — Add Design Sources

Select:

`Add Sources → Add or Create Design Sources`

Add:

```text
rtl/
    fpga_top.v
    register_endpoint.v
    endpoint_dispatcher.v
    fifo_controller.v
    gpif_interface.v
```

These are your actual design modules.

### Step 3 — Add Simulation Sources

Select:

`Add Sources → Add or Create Simulation Sources`

Add:

```text
sim/
    tb_fpga_top.sv
    tb_register_endpoint.sv
    tb_gpif_interface.sv
```

If you have an FX3 behavioral model, add it to the simulation sources as well.

### Step 4 — Select the simulation top module

In the Sources window, switch to the Simulation Sources hierarchy.

Right-click:

```text
tb_register_endpoint
```

Choose:

`Set as Top`

This is important.

The top module for simulation is normally the testbench, whereas the top module for synthesis is your actual FPGA top-level module.

| Vivado operation | Top module |
|---|---|
| Simulation | `tb_register_endpoint` or `tb_fpga_top` |
| Synthesis | `fpga_top` |

### Step 5 — Run behavioral simulation

Select:

`Flow Navigator → Simulation → Run Simulation → Run Behavioral Simulation`

Vivado will:

1. Read the HDL source files.
2. Compile the design sources.
3. Compile the simulation sources.
4. Elaborate the hierarchy.
5. Start the simulator.
6. Execute the testbench.
7. Display the waveform and simulation messages.

<AsyncImage query="Xilinx Vivado behavioral simulation waveform simulator GUI objects scope waveform transcript" aspectRatio="16:9" width="100%" maxHeight={260} fit="contain"/>

### Step 6 — Inspect the waveform

You should examine:

- Clock.
- Reset.
- Write enable.
- Write data.
- Register output.
- State-machine state, if applicable.
- Handshake signals.

The most important question is:

**Does the actual waveform match the behavior defined in the requirements?**

Do not simply accept a simulation because the simulator did not report an error.

A simulation can complete successfully while the design is functionally wrong.

For example, your testbench might never exercise the problematic condition.

---

## 9. What is the difference between a simulation compile error and a functional failure?

These are different categories.

| Failure | Example | Meaning |
|---|---|---|
| Syntax error | Missing semicolon | HDL cannot compile |
| Elaboration error | Undefined module | Design hierarchy cannot be constructed |
| Port mismatch | Incorrect connection | Module integration error |
| Functional error | Wrong register value | RTL behavior is incorrect |
| Timing-related error | Incorrect edge relationship | Interface timing may be incorrect |
| Assertion failure | Protocol rule violated | Verification requirement failed |

A professional workflow should distinguish all of them.

I recommend that every simulation testbench end with an explicit pass/fail result.

For example:

```systemverilog
$display("TEST PASSED");
$fatal(1, "TEST FAILED");
```

You should also use a timeout watchdog so that a testbench cannot run forever when a handshake gets stuck.

---

# Part 5. Synthesis: converting RTL into FPGA hardware

## 10. What exactly is synthesis?

This is perhaps the most important conceptual step.

Synthesis is the process of translating RTL into a logical representation of FPGA hardware.

For example:

```verilog
always @(posedge clk) begin
    if (rst)
        counter <= 0;
    else if (enable)
        counter <= counter + 1;
end
```

Vivado recognizes that this describes:

- Flip-flops for storing the counter.
- Combinational logic for incrementing it.
- Selection logic for reset and enable.

The synthesis tool creates an optimized hardware netlist.

The netlist contains FPGA primitives and logical connections.

It is no longer simply the original behavioral description.

AMD describes this process in <Link ref="turn116592search10" title="UG901 — Introduction to Vivado Synthesis"/>.

## 11. What RTL code can be synthesized?

This is a critical topic.

Not every Verilog statement describes realizable hardware.

Let's divide the constructs into categories.

### 11.1 Normally synthesizable constructs

| Construct | Example | Hardware interpretation |
|---|---|---|
| `wire` | `wire [7:0] data` | Signal connection |
| `reg` | `reg [31:0] count` | Procedural variable; may infer hardware |
| `assign` | `assign y = a & b` | Combinational logic |
| `always @(*)` | Combinational process | Logic network |
| `always @(posedge clk)` | Clocked process | Flip-flops |
| `case` | State selection | Multiplexers / logic |
| `if/else` | Conditional operation | Logic selection |
| `for` | Static loop | Repeated hardware |
| Array | `reg [31:0] mem[0:255]` | Potential memory inference |

There are important coding rules, especially for memories, reset behavior, and clocked processes.

### 11.2 Simulation-only constructs

| Construct | Purpose |
|---|---|
| `initial` | Simulation initialization/stimulus |
| `#10` | Simulation delay |
| `$display` | Print simulation messages |
| `$monitor` | Monitor signals |
| `$finish` | End simulation |
| `$fatal` | Stop on verification failure |
| `$dumpfile` | Waveform file configuration in supported simulators |
| `$random` | Generate random simulation values |

Some initialization constructs and other special constructs have limited synthesis support in particular FPGA flows, but you should not treat general testbench behavior as hardware.

For portable RTL, keep these constructs in simulation-only code.

### 11.3 An important warning: `reg` does not automatically mean a physical register

Consider:

```verilog
reg [31:0] result;

always @(*) begin
    result = a + b;
end
```

This can synthesize into combinational logic.

It does not necessarily infer flip-flops.

The keyword `reg` in Verilog identifies a procedural variable, not necessarily a hardware register.

Likewise, `logic` in SystemVerilog does not automatically mean a flip-flop.

The actual hardware depends on the coding structure.

---

## 12. How to run synthesis in Vivado

<AsyncImage query="AMD Xilinx Vivado Flow Navigator Run Synthesis RTL analysis synthesis GUI" aspectRatio="16:9" width="100%" maxHeight={250} fit="contain"/>

### Step 1 — Check the synthesis top

In Design Sources:

```text
fpga_top
```

Right-click and choose:

`Set as Top`

Do not select the testbench as the synthesis top.

### Step 2 — Add constraints

Select:

`Add Sources → Add or Create Constraints`

Typical files:

```text
constraints/
    fpga_timing.xdc
    fpga_pins.xdc
```

These have different purposes.

**Timing constraints:**

- Clock period.
- Input delays.
- Output delays.
- Clock relationships.
- Timing exceptions where justified.

**Physical constraints:**

- FPGA package pins.
- I/O standards.
- Other relevant physical configuration.

An example clock constraint:

```tcl
create_clock -name sys_clk -period 10.000 \
    [get_ports clk]
```

This specifies a 10 ns clock period, equivalent to 100 MHz.

It does not generate a 100 MHz clock.

It tells Vivado what timing requirement the design must meet.

A useful distinction:

- RTL defines what hardware does.
- XDC defines timing and physical requirements.
- Synthesis maps RTL into a logical netlist.

### Step 3 — Run Synthesis

Select:

`Flow Navigator → Synthesis → Run Synthesis`

Vivado performs several internal operations, including:

1. RTL elaboration.
2. Hierarchy processing.
3. Logic inference.
4. Resource inference.
5. Logic optimization.
6. Technology mapping.
7. Netlist generation.

The exact internal sequence depends on the design and tool settings.

### Step 4 — Examine synthesis results

Do not stop when Vivado says synthesis completed successfully.

Inspect the reports.

The most important initial reports are:

| Report | What you learn |
|---|---|
| Utilization | How many FPGA resources are consumed |
| Timing | Whether estimated timing requirements are met |
| Hierarchy | Which modules exist and how they are connected |
| Inferred memories | Whether RAM structures were recognized |
| DRC | Design-rule warnings and errors |
| Synthesis messages | Inference problems and optimization decisions |

For Artix-7, pay particular attention to:

- LUT usage.
- Flip-flop usage.
- Block RAM usage.
- DSP usage.
- Clock resources.
- I/O resources.

<AsyncImage query="Vivado synthesis utilization report LUT flip flop BRAM DSP resource utilization" aspectRatio="16:9" width="100%" maxHeight={250} fit="contain"/>

### Step 5 — Open Synthesized Design

Select:

`Open Synthesized Design`

You can now inspect:

- Logical schematic.
- Module hierarchy.
- FPGA primitive instances.
- Net connections.
- Estimated timing.

This is a very useful stage for understanding how Vivado interpreted your RTL.

For example, if you intended to create a block RAM FIFO but Vivado inferred thousands of individual registers, something may be wrong with your RTL coding style or memory structure.

---

## 13. What happens to your original Verilog after synthesis?

This is worth understanding in detail.

Suppose your source contains:

```verilog
reg [31:0] counter;

always @(posedge clk) begin
    if (reset)
        counter <= 0;
    else
        counter <= counter + 1;
end
```

Conceptually, synthesis translates it into:

<box border radius="lg" padding={3} gap={2}>
  **RTL representation**
  ```text
  32-bit counter
       |
       +-- increment by 1
       |
       +-- synchronous reset
  ```
  <box align="center">
    <icon name="arrow-down" size="xl" color="secondary"/>
    <text color="secondary" size="xs">Vivado synthesis</text>
  </box>
  **Logical hardware representation**
  <grid columns={2} gap={2}>
    <grid-item background="rgba(59,130,246,0.09)" radius="md" padding={2}>
      **Flip-flops**

      <text color="secondary" size="xs">Store counter state</text>
    </grid-item>
    <grid-item background="rgba(59,130,246,0.09)" radius="md" padding={2}>
      **Combinational logic**

      <text color="secondary" size="xs">Increment and reset selection</text>
    </grid-item>
  </grid>
  <box align="center">
    <icon name="arrow-down" size="xl" color="secondary"/>
  </box>
  **Artix-7 FPGA primitive mapping**

  <text color="secondary" size="xs">Actual LUT, carry-chain and flip-flop resources, as selected and optimized by Vivado.</text>
</box>

The synthesized result is not a new version of your source Verilog.

It is a logical hardware netlist.

The implementation stage subsequently maps that netlist into physical FPGA resources and connections.

---

# Part 6. Post-synthesis and post-implementation simulation

## 14. Why do we need additional simulation stages?

RTL behavioral simulation verifies your logical design before synthesis.

But synthesis can optimize or transform the design.

Implementation introduces physical placement and routing delays.

Therefore, there are additional simulation options.

### 14.1 Post-synthesis functional simulation

The simulator uses the synthesized netlist instead of the original RTL implementation.

Its purpose is to verify that the synthesized hardware representation retains the expected functionality.

For example:

```text
Original RTL
    |
    v
Synthesis
    |
    v
Synthesized netlist
    |
    v
Post-synthesis simulation
```

This can catch issues associated with synthesis transformations and unsupported or incorrectly inferred behavior.

### 14.2 Post-implementation simulation

After implementation, Vivado has performed:

- Logic optimization.
- Placement.
- Routing.
- Physical optimization.

You can generate a simulation netlist based on this result.

A timing simulation can incorporate the timing information associated with the implemented design.

This is closer to the actual physical FPGA behavior.

AMD documents these simulation stages in <Link ref="turn116592search40" title="UG900 — Post-Synthesis and Post-Implementation Simulation"/>.

### 14.3 Do you need all three stages every time?

No.

For our development workflow:

| Stage | Priority | Purpose |
|---|---|---|
| RTL behavioral simulation | Essential | Verify functionality |
| Post-synthesis functional simulation | Selective | Verify synthesized representation |
| Post-implementation timing simulation | Selective | Investigate timing-dependent behavior |
| Hardware validation | Essential before release | Verify actual device behavior |

For normal development, behavioral simulation plus synthesis and implementation timing analysis is a sensible baseline.

A post-implementation timing simulation is not a substitute for static timing analysis.

In particular, a passing timing simulation does not prove that every timing path meets its constraints.

---

# Part 7. Implementation and bitstream generation

## 15. What is implementation?

Synthesis answers:

**What logical hardware should exist?**

Implementation answers:

**Where should that hardware physically exist inside the FPGA, and how should the signals be routed?**

This is a significant distinction.

For Artix-7, the implementation process works with actual device resources:

- Configurable Logic Blocks (CLBs).
- Look-Up Tables (LUTs).
- Flip-flops.
- Block RAM.
- DSP slices.
- Clocking resources.
- Routing resources.
- I/O blocks.

The typical implementation process is:

<box border radius="lg" padding={3} gap={2}>
  {#each [{n:"1",t:"Opt Design",d:"Optimize the logical netlist."},{n:"2",t:"Place Design",d:"Assign logic to physical device locations."},{n:"3",t:"Physical Optimization",d:"Improve physical timing and implementation."},{n:"4",t:"Route Design",d:"Create physical connections between resources."},{n:"5",t:"Timing Analysis",d:"Evaluate timing using implementation data."},{n:"6",t:"Write Bitstream",d:"Generate the FPGA configuration file."}] as s}
    <row align="center" gap={3}>
      <box size="32px" radius="full" background="rgba(59,130,246,0.12)" align="center" justify="center">
        **{s.n}**
      </box>
      <box flex="1" gap={0}>
        **{s.t}**
        <text size="xs" color="secondary">{s.d}</text>
      </box>
    </row>
  {/each}
</box>

Some optimization steps are optional or can occur at multiple points.

See <Link ref="turn116592search1" title="AMD UG904 — Vivado Implementation"/>.

## 16. Timing analysis: an extremely important subject

Suppose you have:

```tcl
create_clock -period 10.000 [get_ports clk]
```

This specifies a 100 MHz clock requirement.

Vivado must analyze whether the relevant paths can complete within the required timing.

For a synchronous path, the general concept is:

\[
T_{clk} \geq T_{cq}+T_{logic}+T_{setup}+T_{uncertainty}
\]

Where:

- \(T_{clk}\): Clock period.
- \(T_{cq}\): Clock-to-Q delay.
- \(T_{logic}\): Combinational path delay.
- \(T_{setup}\): Destination flip-flop setup time.
- \(T_{uncertainty}\): Timing uncertainty allowance.

For example, if the total required path budget is exceeded, the design may fail timing even though every simulation test passes.

This is why:

**Functional correctness and timing correctness are two different verification dimensions.**

For your FX3 design, timing analysis will become especially important around:

- GPIF clock relationships.
- Input/output timing.
- Data-valid and ready signals.
- Clock-domain crossings.
- FIFO interfaces.
- Reset synchronization.

## 17. Bitstream generation

Once implementation is complete, Vivado can generate:

```text
fpga_top.bit
```

This is the FPGA configuration bitstream.

You then use Vivado Hardware Manager or another supported programming method to configure the Artix-7.

Important:

The `.bit` file is not FX3 firmware.

It is the FPGA configuration image.

The FX3 firmware is a separate C-based executable, generally built using the Cypress/Infineon FX3 SDK.

These are two independent build products that eventually cooperate at runtime.

---

# Part 8. Applying the workflow to Cypress FX3 + Artix-7

Now let's move from general Vivado knowledge to your actual platform.

This is where the workflow becomes more interesting.

## 18. Your FPGA is not an isolated circuit

Your FPGA is part of a larger communication system.

The architecture we are developing is conceptually:

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **Host PC**

    <text color="secondary" size="xs">Application / FrontPanel-compatible API</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
    <text size="xs" color="secondary">USB communication</text>
  </box>
  <box background="rgba(22,163,74,0.09)" radius="md" padding={3} align="center">
    **Cypress FX3 — CYUSB3014**

    <text color="secondary" size="xs">USB 3.0 · DMA · GPIF II · Firmware in C</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
    <text size="xs" color="secondary">16-bit GPIF physical interface</text>
  </box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **Artix-7 FPGA**

    <text color="secondary" size="xs">GPIF transport · FIFOs · Protocol · Endpoints</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **FPGA user logic**

    <text color="secondary" size="xs">Registers · Triggers · Pipes · Custom logic</text>
  </box>
</box>

There are several different behavioral models that we should eventually create.

### 18.1 FX3 GPIF behavioral model

This models the FX3's behavior from the FPGA's point of view.

It should be capable of simulating:

- FX3-driven control signals.
- Data transfers.
- Read and write operations.
- Ready/valid or equivalent handshake behavior.
- Backpressure.
- Transaction boundaries.
- Reset behavior.
- Idle periods.

It does not need to reproduce the complete internal FX3 silicon architecture.

It needs to reproduce the externally observable behavior relevant to the FPGA interface.

### 18.2 FPGA GPIF interface model

This is the actual RTL implementation of the FPGA-side GPIF interface.

It handles:

- Data bus direction.
- Data capture.
- Output data.
- Control signals.
- Transfer state.
- FIFO interaction.
- Timing relationships.

This is synthesizable RTL.

### 18.3 Protocol behavioral model

This represents the logical communication protocol between the FX3 and FPGA.

For example, suppose the logical protocol defines 32-bit words.

Your current project has an important architectural distinction:

- Logical protocol word: 32 bits.
- Physical GPIF data bus: 16 bits.

Therefore, one logical word must be transported using two physical transfers.

For example:

<box border radius="lg" padding={3} gap={2}>
  **Logical protocol**
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    <title size="xl" tabularNums>0x12345678</title>
    <text color="secondary" size="xs">One 32-bit logical word</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
    <text color="secondary" size="xs">16-bit word adapter</text>
  </box>
  <grid columns={2} gap={2}>
    <grid-item background="rgba(22,163,74,0.09)" radius="md" padding={3} align="center">
      **Transfer 1**
      <title size="xl" tabularNums>0x1234</title>
      <text size="xs" color="secondary">Upper half</text>
    </grid-item>
    <grid-item background="rgba(22,163,74,0.09)" radius="md" padding={3} align="center">
      **Transfer 2**
      <title size="xl" tabularNums>0x5678</title>
      <text size="xs" color="secondary">Lower half</text>
    </grid-item>
  </grid>
  <caption>Illustrative ordering only. The actual byte/halfword ordering must be explicitly defined and shared by the FX3 firmware and FPGA RTL.</caption>
</box>

This introduces several important verification requirements:

1. Is the upper half transferred first?
2. Is the lower half transferred first?
3. What happens if reset occurs between the two transfers?
4. How does the FPGA detect a complete logical word?
5. What happens if the second transfer is delayed?
6. How are back-to-back words handled?
7. Can the receiver distinguish an incomplete word from a valid one?

These questions should be answered in the behavioral specification before the GPIF adapter RTL is finalized.

**My recommendation is to keep the logical protocol 32-bit and isolate the physical 16-bit adaptation in a dedicated RTL module.**

For example:

```text
gpif_word_adapter.v
```

This avoids spreading physical bus-width assumptions throughout your endpoint implementation.

---

## 19. Build simulation models at multiple levels

A common mistake in FPGA projects is to start by simulating the entire system immediately.

That is not ideal.

I recommend a layered simulation strategy.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">Recommended verification hierarchy</title>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Level 1</badge>
    **Unit-level simulation**

    <text color="secondary" size="sm">Test each RTL module independently.</text>
    - Register endpoint.
    - Trigger endpoint.
    - FIFO controller.
    - Word adapter.
    - Protocol decoder.
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Level 2</badge>
    **Subsystem simulation**

    <text color="secondary" size="sm">Test related modules connected together.</text>
    - Endpoint dispatcher + endpoints.
    - FIFO + pipe controller.
    - GPIF interface + word adapter.
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Level 3</badge>
    **FPGA top-level simulation**

    <text color="secondary" size="sm">Test the complete FPGA RTL hierarchy.</text>
    - Clock and reset.
    - Protocol handling.
    - Endpoint routing.
    - Data transport.
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Level 4</badge>
    **FX3 + FPGA co-simulation**

    <text color="secondary" size="sm">Use an FX3 behavioral model to simulate external communication.</text>
    - GPIF handshakes.
    - 16-bit data transfers.
    - Logical 32-bit reconstruction.
    - Backpressure.
    - Reset recovery.
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="info">Level 5</badge>
    **Hardware validation**

    <text color="secondary" size="sm">Run actual FX3 firmware with the programmed Artix-7.</text>
    - USB enumeration.
    - GPIF operation.
    - Endpoint transactions.
    - Data integrity.
    - Sustained transfer testing.
  </box>
</box>

The advantage is that a problem in the word adapter does not require you to debug the entire FX3-to-host communication chain.

---

## 20. A concrete example: developing the GPIF word adapter

Let's examine how we would apply the workflow to one of your most important modules.

### Step 1 — Write the behavioral specification

Module name:

```text
gpif_word_adapter
```

Purpose:

Convert 32-bit logical words to and from a 16-bit physical GPIF interface.

Define the requirements:

| ID | Requirement |
|---|---|
| GPIF-001 | Accept one 32-bit logical word. |
| GPIF-002 | Split the word into two 16-bit transfers. |
| GPIF-003 | Preserve the defined halfword ordering. |
| GPIF-004 | Do not lose data under backpressure. |
| GPIF-005 | Reconstruct received 32-bit words correctly. |
| GPIF-006 | Discard incomplete words on reset. |
| GPIF-007 | Prevent duplicate word delivery. |

### Step 2 — Design the internal architecture

A possible implementation:

```text
              TX PATH

32-bit input
     |
     v
32-bit holding register
     |
     v
Halfword selector
     |
     +----> First 16-bit transfer
     |
     +----> Second 16-bit transfer
     |
     v
GPIF interface


              RX PATH

GPIF interface
     |
     v
16-bit input capture
     |
     v
Halfword assembly register
     |
     v
32-bit output register
     |
     v
32-bit logical output
```

### Step 3 — Define the state machine

For the transmit path:

```text
IDLE
  |
  | valid 32-bit word
  v
SEND_FIRST_HALF
  |
  | transfer accepted
  v
SEND_SECOND_HALF
  |
  | transfer accepted
  v
IDLE
```

The state machine must not advance when the corresponding transfer has not been accepted.

For example:

```verilog
if (state == SEND_FIRST_HALF && gpif_ready)
    state <= SEND_SECOND_HALF;
```

This is only an illustrative transition. The real handshake must use the actual GPIF protocol and clocking rules.

### Step 4 — Write the synthesizable RTL

Create:

```text
rtl/
    gpif_word_adapter.v
```

Implement:

- Registers.
- State machine.
- Halfword selection.
- Transfer control.
- Reset behavior.

### Step 5 — Create the testbench

Create:

```text
sim/
    tb_gpif_word_adapter.sv
```

The testbench should generate:

- Clock.
- Reset.
- Input valid signals.
- Input words.
- GPIF readiness.
- Delayed handshakes.
- Reset during a transaction.

### Step 6 — Define test cases

For example:

| Test | Input / condition | Expected result |
|---|---|---|
| TC001 | `12345678` | Two correct 16-bit transfers |
| TC002 | `AABBCCDD` | Correct second word |
| TC003 | GPIF not ready | No premature state advance |
| TC004 | Ready delayed | No data loss |
| TC005 | Reset between transfers | Incomplete word discarded |
| TC006 | Back-to-back words | Correct continuous delivery |
| TC007 | Multiple random words | No corruption or duplication |

### Step 7 — Run behavioral simulation

Inspect the waveforms and verify each test.

### Step 8 — Run synthesis

Check whether:

- State machine is inferred correctly.
- Registers are inferred correctly.
- No unintended latches exist.
- Resource consumption is reasonable.

### Step 9 — Run implementation

Analyze timing and physical connectivity.

### Step 10 — Hardware validation

Eventually, test with actual FX3 firmware.

This is a complete module-level FPGA engineering cycle.

---

# Part 9. Recommended project structure

## 21. Organize RTL and simulation files separately

I strongly recommend keeping the design sources and verification sources separated.

For your platform, a useful structure would be:

```text
frontpanel_fpga/
│
├── frontpanel_fpga.xpr
│
├── rtl/
│   │
│   ├── top/
│   │   └── fpga_top.v
│   │
│   ├── clock/
│   │   └── clock_reset.v
│   │
│   ├── gpif/
│   │   ├── gpif_interface.v
│   │   ├── gpif_word_adapter.v
│   │   └── gpif_control_fsm.v
│   │
│   ├── protocol/
│   │   ├── protocol_decoder.v
│   │   └── endpoint_dispatcher.v
│   │
│   ├── endpoints/
│   │   ├── wire_endpoint.v
│   │   ├── trigger_endpoint.v
│   │   └── pipe_endpoint.v
│   │
│   └── fifo/
│       ├── fifo_controller.v
│       └── fifo_wrapper.v
│
├── sim/
│   │
│   ├── unit/
│   │   ├── tb_gpif_word_adapter.sv
│   │   ├── tb_wire_endpoint.sv
│   │   └── tb_fifo_controller.sv
│   │
│   ├── subsystem/
│   │   └── tb_endpoint_dispatcher.sv
│   │
│   ├── system/
│   │   └── tb_fpga_top.sv
│   │
│   ├── models/
│   │   └── fx3_behavioral_model.sv
│   │
│   └── common/
│       ├── sim_tasks.sv
│       └── test_helpers.sv
│
├── constraints/
│   ├── fpga_timing.xdc
│   └── fpga_pins.xdc
│
├── reports/
│
├── scripts/
│   ├── create_project.tcl
│   ├── run_simulation.tcl
│   ├── run_synthesis.tcl
│   └── run_implementation.tcl
│
└── docs/
    ├── architecture.md
    ├── interface_specification.md
    ├── verification_plan.md
    └── timing_specification.md
```

This is a proposed organization, not a claim that every module already exists in your current project.

### 21.1 Why this separation matters

Suppose you modify `gpif_word_adapter.v`.

You should be able to:

1. Run its unit testbench.
2. Run the subsystem testbench.
3. Run the full-system testbench.
4. Run synthesis.
5. Run implementation.

You should not need to modify the simulation infrastructure every time you change an RTL module.

Likewise, changing the testbench should not accidentally change the hardware design.

### 21.2 Keep generated Vivado files separate

Vivado generates many intermediate files:

```text
*.jou
*.log
*.cache/
*.gen/
*.hw/
*.ip_user_files/
*.runs/
*.sim/
*.srcs/
```

These are generally tool-generated project artifacts.

They should not be confused with your original source files.

For version control, preserve the original HDL, XDC, IP configuration, project-generation scripts, verification assets and relevant reports. Generated files can generally be regenerated from the controlled sources and project configuration.

---

# Part 10. Important RTL coding rules and common mistakes

## 22. Mistakes that can make simulation pass but synthesis fail

This is a particularly important subject for engineers transitioning from software development to FPGA development.

### Mistake 1 — Using simulation delays in synthesizable RTL

Incorrect for ordinary portable RTL:

```verilog
always @(posedge clk) begin
    #5 data_reg <= data_in;
end
```

The `#5` delay is a simulation construct, not a way to request five nanoseconds of hardware delay.

Use clocked logic and proper timing constraints instead.

### Mistake 2 — Incomplete combinational assignments

Potentially problematic:

```verilog
always @(*) begin
    if (enable)
        output_data = input_data;
end
```

When `enable` is false, `output_data` retains its previous value.

This can infer a latch.

A better implementation:

```verilog
always @(*) begin
    output_data = 32'h00000000;

    if (enable)
        output_data = input_data;
end
```

Now all execution paths assign a value.

### Mistake 3 — Blocking versus nonblocking assignments

A useful convention:

| Assignment | Typical use |
|---|---|
| `=` | Combinational procedural logic |
| `<=` | Clocked sequential logic |

For example:

```verilog
always @(posedge clk) begin
    a <= b;
    b <= a;
end
```

This exchanges the two register values at the clock edge.

Using blocking assignments here can produce different simulation semantics and unintended behavior.

### Mistake 4 — Multiple drivers

Avoid assigning the same register from multiple independent procedural blocks unless the coding pattern is explicitly supported and intended.

For example, do not casually drive the same register in two separate clocked processes.

### Mistake 5 — Ignoring clock-domain crossing

This will be particularly important in your FX3 architecture.

Suppose:

- FX3 GPIF interface uses one clock.
- FPGA internal processing uses another clock.

A signal crossing between those domains cannot simply be treated as an ordinary synchronous signal.

You may need:

- Two-flop synchronizers for suitable single-bit control signals.
- Asynchronous FIFOs for multi-bit data.
- Explicit reset-domain handling.
- CDC analysis.

A two-flop synchronizer is not an adequate solution for an arbitrary multi-bit data bus.

### Mistake 6 — Assuming functional simulation proves timing correctness

A design can pass every behavioral simulation test and still fail timing after implementation.

You need both:

- Functional verification.
- Timing verification.

For more details, see <Link ref="turn116592search3" title="AMD UG901 — Coding Guidelines"/>.

---

# Part 11. A professional development methodology

## 23. Use a verification-driven development cycle

I recommend adopting this cycle for every RTL module:

<box border radius="lg" padding={3} gap={2}>
  <list connector="solid" marker="number" gap={2}>
    <list-item>
      **Write the behavioral specification**

      Define functionality, inputs, outputs, reset and timing.
    </list-item>
    <list-item>
      **Define the module interface**

      Define ports, widths, clock domains and handshake semantics.
    </list-item>
    <list-item>
      **Design the internal architecture**

      Identify registers, state machines, FIFOs and datapaths.
    </list-item>
    <list-item>
      **Write RTL**

      Implement synthesizable Verilog/SystemVerilog.
    </list-item>
    <list-item>
      **Write the testbench**

      Implement stimulus, reference checking and assertions.
    </list-item>
    <list-item>
      **Run behavioral simulation**

      Fix all functional failures.
    </list-item>
    <list-item>
      **Run synthesis**

      Check inference, warnings and resource utilization.
    </list-item>
    <list-item>
      **Run implementation**

      Check placement, routing and timing.
    </list-item>
    <list-item>
      **Validate on actual hardware**

      Test with the FX3 firmware and host application.
    </list-item>
  </list>
  <divider color="subtle"/>
  **If any stage fails, return to the appropriate earlier stage and correct the design.**
</box>

## 24. Establish objective acceptance criteria

I recommend not treating a module as completed just because its Verilog file has been written.

Use explicit completion criteria.

| Development stage | Acceptance criteria |
|---|---|
| Specification | Requirements documented |
| RTL coding | Source compiles and elaborates |
| Unit simulation | All defined unit tests pass |
| Subsystem simulation | Integration tests pass |
| System simulation | System-level tests pass |
| Synthesis | No critical inference problems |
| Implementation | Timing and DRC reviewed |
| Hardware | Actual interface verified |

This will make it much easier to determine which FPGA modules are genuinely ready for integration with the FX3 C firmware.

---

# Part 12. How this applies to your existing FrontPanel-compatible project

There is an important connection to the project work we have already established.

Your Stage 6.5.2 project has a C-side foundation, a host C++ foundation, an RTL endpoint registry, and documentation/tests. However, the complete Verilog-side implementation and its simulation verification have not yet been established.

There is also the previously identified physical/logical width distinction:

- Existing logical protocol: 32-bit words.
- Target physical GPIF interface: 16-bit.

I would therefore organize the next FPGA development stages as follows.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">Proposed FPGA development sequence</title>
  <list connector="solid" marker="number" gap={3}>
    <list-item>
      **Stage A — RTL foundation**

      - Define top-level architecture.
      - Define clock/reset architecture.
      - Establish module interfaces.
      - Establish RTL coding conventions.
    </list-item>
    <list-item>
      **Stage B — Simulation infrastructure**

      - Create Vivado project.
      - Establish design and simulation source sets.
      - Create common testbench utilities.
      - Create test reporting conventions.
    </list-item>
    <list-item>
      **Stage C — Basic RTL modules**

      - Register endpoint.
      - Trigger endpoint.
      - Endpoint dispatcher.
      - FIFO controller.
      
      Each module gets an independent testbench.
    </list-item>
    <list-item>
      **Stage D — GPIF transport**

      - FX3-facing GPIF interface.
      - 16-bit physical bus adaptation.
      - 32-bit logical word assembly/disassembly.
      - Handshake and backpressure.
      - CDC and reset recovery.
    </list-item>
    <list-item>
      **Stage E — FPGA system integration**

      - Integrate all endpoint modules.
      - Integrate transport.
      - Run complete FPGA behavioral simulation.
      - Verify protocol compatibility.
    </list-item>
    <list-item>
      **Stage F — FPGA implementation**

      - Synthesis.
      - Resource analysis.
      - Timing constraints.
      - Placement and routing.
      - Bitstream generation.
    </list-item>
    <list-item>
      **Stage G — FX3 integration**

      - Integrate actual FX3 firmware.
      - Validate GPIF transfers.
      - Verify host-to-FPGA and FPGA-to-host communication.
    </list-item>
  </list>
</box>

## 25. One particularly useful improvement: create a golden behavioral reference model

I recommend going one step further.

For important protocol modules, maintain two separate implementations:

1. A simple behavioral reference model.
2. The actual synthesizable RTL implementation.

For example:

```text
verification/
    models/
        protocol_reference_model.py

rtl/
    protocol/
        protocol_decoder.v

sim/
    tb_protocol_decoder.sv
```

The reference model describes the expected protocol behavior in a relatively straightforward manner.

The RTL implementation describes the actual hardware.

The testbench compares the DUT output against the reference model's expected behavior.

This is called reference-model-based verification.

For your platform, it is especially useful for:

- 32-bit logical word interpretation.
- 16-bit physical transfer reconstruction.
- Endpoint address decoding.
- Register read/write behavior.
- FIFO transaction handling.
- Packet framing.

It also creates a useful connection between your C-side protocol implementation and your FPGA-side RTL implementation.

However, the reference model must be independent enough that the same implementation mistake does not get copied into both models.

---

# Part 13. Recommended AMD documentation

These are the primary official references I would use as your Vivado learning and engineering documentation.

<box border radius="lg" padding={3} gap={3}>
  <row align="center" gap={3}>
    <AsyncImage query="AMD Xilinx Vivado design suite logo" aspectRatio="1:1" maxWidth="64px"/>
    <box flex="1" gap={0}>
      **AMD Vivado documentation**

      <text color="secondary" size="xs">Official tool documentation</text>
    </box>
  </row>
  <divider color="subtle"/>
  **1. <Link ref="turn116592search0" title="UG900 — Vivado Logic Simulation"/>**

  Your primary reference for:
  - Behavioral simulation.
  - Testbench creation.
  - Simulation source configuration.
  - Simulation elaboration.
  - Post-synthesis simulation.
  - Post-implementation simulation.

  <divider color="subtle"/>
  **2. <Link ref="turn116592search2" title="UG901 — Vivado Synthesis"/>**

  Your primary reference for:
  - Synthesizable Verilog.
  - SystemVerilog support.
  - RTL coding guidelines.
  - Resource inference.
  - Synthesis reports.
  - Synthesis settings.

  <divider color="subtle"/>
  **3. <Link ref="turn116592search1" title="UG904 — Vivado Implementation"/>**

  Your primary reference for:
  - Logic optimization.
  - Placement.
  - Routing.
  - Physical optimization.
  - Implementation reports.

  <divider color="subtle"/>
  **4. <Link ref="turn116592search5" title="UG901 — Setting Synthesis Inputs"/>**

  Particularly useful for understanding RTL and XDC source configuration in a Vivado project.
</box>

---

# Part 14. My recommended next step

I would not immediately start writing the complete FPGA RTL.

I would first establish a reusable Vivado simulation and synthesis framework for the entire FrontPanel-compatible project.

There are three foundational deliverables:

| Deliverable | What it establishes |
|---|---|
| Vivado project framework | Source sets, top modules, constraints and build configuration |
| Simulation framework | Testbench conventions, clock/reset generation, assertions and reports |
| RTL design framework | Module hierarchy, interfaces, coding rules and synthesis conventions |

Once these are established, every subsequent module can follow the same predictable workflow.

**One important development principle:** the FX3 C firmware can continue to develop against a documented logical protocol and mock interfaces while the FPGA implementation progresses. But final GPIF integration must wait until the physical interface timing, handshake, word ordering, clocking and reset behavior have been agreed and verified.

## Where I suggest we go next

I suggest making the next treatment a practical, detailed Vivado project construction exercise:

**"From an empty Vivado project to a fully working RTL simulation + synthesis environment for the FrontPanel FPGA."**

We would build it in this order:

1. Create the Vivado project for the Artix-7.
2. Establish Design Sources and Simulation Sources.
3. Create the FPGA top-level module.
4. Create a reusable testbench infrastructure.
5. Implement a simple register endpoint.
6. Create and run its behavioral simulation.
7. Inspect waveforms and simulation logs.
8. Run synthesis and inspect the actual inferred FPGA resources.
9. Open the synthesized schematic.
10. Add XDC constraints and run implementation.
11. Understand the reports and generated artifacts.
12. Establish a repeatable Tcl-based build flow.

That would give you a reusable engineering foundation rather than just an isolated Verilog example.

And, importantly, we could then use exactly the same framework for the GPIF interface, FIFO, endpoint dispatcher and eventually the complete FX3 + Artix-7 system.

<MemoryCite />

## ?? User

User A.T.: 20261223-11:46:47

more on this

## ?? Assistant

Assistant A.T.: 20261223-11:48:25

Let's go considerably deeper. I want to approach this as if we were establishing the FPGA development methodology for a professional Cypress FX3 + Artix-7 product, not merely learning Vivado.

The most important thing to understand is that **Vivado is not just a Verilog editor, simulator and synthesis tool. It is an integrated FPGA development environment that manages several different representations of your design throughout its lifecycle.**

We need to understand those representations, how they relate to one another, and how to control them.

# 1. The five representations of an FPGA design

Before discussing individual Vivado operations, let's establish the underlying engineering concepts.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">One FPGA design, five representations</title>
  <box border radius="md" padding={3} gap={1}>
    <badge color="info">Representation 1</badge>
    **Behavioral specification**

    What should the system do?

    <text color="secondary" size="xs">Requirements, timing diagrams, state diagrams, protocol definitions.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="info">Representation 2</badge>
    **RTL representation**

    How do we describe the hardware?

    <text color="secondary" size="xs">Verilog, SystemVerilog, modules, registers, state machines, datapaths.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Representation 3</badge>
    **Simulation representation**

    Does the RTL behave correctly?

    <text color="secondary" size="xs">Testbench, DUT, behavioral models, assertions, waveforms, simulation logs.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="info">Representation 4</badge>
    **Synthesized logical representation**

    What logical hardware does the RTL describe?

    <text color="secondary" size="xs">Optimized netlist, LUTs, flip-flops, RAMs, DSPs and FPGA primitives.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Representation 5</badge>
    **Physical implementation**

    How will the hardware exist inside the FPGA?

    <text color="secondary" size="xs">Placement, routing, timing, device resources and bitstream.</text>
  </box>
</box>

An important qualification: simulation is a parallel verification representation of the RTL, not a mandatory transformation step between RTL and synthesis.

For example:

```text
                   RTL
                    |
             +------+------+
             |             |
             v             v
        Simulation      Synthesis
             |             |
             v             v
        Verification   Logical netlist
                           |
                           v
                     Implementation
                           |
                           v
                       Bitstream
```

This is the actual conceptual relationship.

# 2. Understand the internal organization of a Vivado project

This is where I want to get very specific.

## 2.1 A Vivado project is not simply a directory containing Verilog files

When you create a Vivado project, Vivado maintains project metadata describing:

- Which HDL files belong to the design.
- Which files belong to simulation.
- Which file is the synthesis top.
- Which file is the simulation top.
- Which constraint files are active.
- Which IP cores are used.
- Which FPGA device is selected.
- Which simulation settings are enabled.
- Which synthesis and implementation settings are enabled.

The project is represented by an `.xpr` file.

For example:

```text
frontpanel_fpga/
│
├── frontpanel_fpga.xpr
│
├── frontpanel_fpga.srcs/
│   ├── sources_1/
│   │   ├── new/
│   │   │   ├── fpga_top.v
│   │   │   ├── register_endpoint.v
│   │   │   └── gpif_interface.v
│   │   │
│   │   └── constrs_1/
│   │       └── fpga_timing.xdc
│   │
│   └── sim_1/
│       └── new/
│           ├── tb_fpga_top.sv
│           └── fx3_model.sv
│
├── frontpanel_fpga.runs/
│
├── frontpanel_fpga.sim/
│
└── frontpanel_fpga.cache/
```

The exact generated directory names depend on the project configuration.

The key distinction is between your original source files and the tool-generated working files.

## 2.2 Understand the Vivado source sets

Vivado uses the concept of source sets.

A source set is a collection of files configured for a particular purpose.

Two particularly important ones are:

| Source set | Typical contents | Purpose |
|---|---|---|
| `sources_1` | RTL, IP, XDC | FPGA design |
| `sim_1` | Testbench, simulation models | Behavioral simulation |

You can also create additional simulation sets.

For example:

```text
sim_1
    tb_register_endpoint.sv

sim_gpif
    tb_gpif_interface.sv

sim_system
    tb_fpga_top.sv
```

This is useful because different verification environments may need different top-level testbenches and supporting models.

You don't have to put every testbench into one enormous simulation file.

## 2.3 The two top modules

This distinction deserves special attention.

Suppose your design hierarchy is:

```text
fpga_top
    |
    +-- clock_reset
    |
    +-- gpif_interface
    |
    +-- endpoint_dispatcher
            |
            +-- wire_endpoint
            |
            +-- trigger_endpoint
            |
            +-- pipe_endpoint
```

Your simulation hierarchy could be:

```text
tb_fpga_top
    |
    +-- fpga_top
    |      |
    |      +-- clock_reset
    |      +-- gpif_interface
    |      +-- endpoint_dispatcher
    |
    +-- fx3_behavioral_model
```

Notice that the testbench has become the outermost simulation module.

This is intentional.

The simulator must instantiate the DUT and generate the external environment around it.

Your synthesis hierarchy, however, begins with `fpga_top`.

**Never confuse the simulation top with the synthesis top.**

---

# 3. RTL elaboration: what happens before simulation and synthesis?

This is one of the most overlooked subjects.

Many beginners think Vivado directly reads Verilog and starts simulating or synthesizing it.

There is an intermediate conceptual process called elaboration.

## 3.1 What is elaboration?

Consider:

```verilog
module endpoint #(
    parameter DATA_WIDTH = 32
)(
    input wire [DATA_WIDTH-1:0] data_in
);
```

Now instantiate it:

```verilog
endpoint #(
    .DATA_WIDTH(16)
) endpoint_inst (
    .data_in(gpif_data)
);
```

The actual instantiated module has a 16-bit data input.

The elaboration process resolves:

- Module instances.
- Parameter values.
- Port connections.
- Generate blocks.
- Hierarchy.
- Signal widths.
- References between modules.

The result is a concrete design hierarchy.

This matters because a module can compile individually but fail when instantiated with incorrect parameters or port connections.

## 3.2 The three different operations

| Operation | What it does |
|---|---|
| Compilation | Checks and translates HDL source files |
| Elaboration | Constructs the actual design hierarchy |
| Simulation | Executes the elaborated design over simulated time |

For synthesis, Vivado also elaborates the RTL before synthesizing it.

A typical simulation sequence is:

```text
HDL source files
      |
      v
Compile
      |
      v
Elaborate
      |
      v
Simulation executable
      |
      v
Execute testbench
      |
      v
Waveforms and results
```

This distinction becomes very useful when diagnosing Vivado errors.

For example:

- A syntax error is usually a compilation issue.
- An undefined module is often a compilation or elaboration issue.
- A port width mismatch is typically exposed during elaboration.
- A wrong state-machine transition is a functional simulation issue.

---

# 4. Deep dive into the three main RTL coding categories

Now let's examine how you should actually organize Verilog code.

## 4.1 Combinational logic

Combinational logic has no memory of previous values.

Its outputs depend on its current inputs.

Example:

```verilog
module mux_2to1 (
    input wire [31:0] a,
    input wire [31:0] b,
    input wire select,
    output reg [31:0] y
);

always @(*) begin
    if (select)
        y = b;
    else
        y = a;
end

endmodule
```

Hardware interpretation:

<box border radius="lg" padding={3} gap={2}>
  <title size="lg">2-to-1 multiplexer</title>
  <grid columns={2} gap={2}>
    <grid-item background="rgba(59,130,246,0.09)" padding={2} radius="md">
      **Input A**
      <title size="xl" tabularNums>32 bits</title>
    </grid-item>
    <grid-item background="rgba(59,130,246,0.09)" padding={2} radius="md">
      **Input B**
      <title size="xl" tabularNums>32 bits</title>
    </grid-item>
  </grid>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
    **MUX**
    <text color="secondary" size="xs">Controlled by select</text>
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box background="rgba(22,163,74,0.10)" padding={3} radius="md" align="center">
    **Output Y**
    <title size="xl" color="success">32 bits</title>
  </box>
</box>

No flip-flop is required.

## 4.2 Sequential logic

Sequential logic stores information.

Example:

```verilog
always @(posedge clk) begin
    if (reset)
        data_reg <= 0;
    else
        data_reg <= data_in;
end
```

Hardware interpretation:

- A bank of flip-flops.
- Clock input.
- Reset selection.
- Data input.

The value changes at the active clock edge.

## 4.3 Finite-state machines

A finite-state machine, or FSM, is a fundamental FPGA design pattern.

For example, a GPIF controller might use:

```text
IDLE
  |
  v
WAIT_REQUEST
  |
  v
TRANSFER
  |
  v
WAIT_COMPLETE
  |
  v
IDLE
```

A typical RTL implementation separates state registers and next-state logic.

```verilog
localparam IDLE          = 2'b00;
localparam WAIT_REQUEST  = 2'b01;
localparam TRANSFER      = 2'b10;
localparam WAIT_COMPLETE = 2'b11;

reg [1:0] state;
reg [1:0] next_state;

// State register
always @(posedge clk) begin
    if (reset)
        state <= IDLE;
    else
        state <= next_state;
end

// Next-state logic
always @(*) begin

    next_state = state;

    case (state)

        IDLE:
            if (request)
                next_state = WAIT_REQUEST;

        WAIT_REQUEST:
            if (ready)
                next_state = TRANSFER;

        TRANSFER:
            if (transfer_done)
                next_state = WAIT_COMPLETE;

        WAIT_COMPLETE:
            next_state = IDLE;

        default:
            next_state = IDLE;

    endcase

end
```

This is an example of a common two-process FSM coding style.

Vivado may optimize and recode the FSM during synthesis.

The physical state encoding is not necessarily identical to the RTL encoding.

**For your FX3 platform, FSM design will be particularly important in the GPIF controller, endpoint dispatcher and FIFO transaction controller.**

---

# 5. Simulation: go beyond basic testbenches

A professional testbench should do considerably more than generate a clock and toggle signals.

Let's examine the main components.

## 5.1 Stimulus generation

Stimulus is the set of input signals applied to the DUT.

For example:

```systemverilog
task automatic write_word(input logic [31:0] data);
begin
    @(negedge clk);
    write_valid = 1;
    write_data = data;

    @(negedge clk);
    write_valid = 0;
end
endtask
```

You can then write:

```systemverilog
write_word(32'h12345678);
write_word(32'hAABBCCDD);
write_word(32'h87654321);
```

This makes testbenches easier to maintain.

## 5.2 Monitors

A monitor observes the DUT signals.

For example:

```systemverilog
always @(posedge clk) begin
    if (write_valid)
        $display(
            "WRITE: data=%08h time=%0t",
            write_data,
            $time
        );
end
```

A monitor does not necessarily control the DUT.

It records what happened.

## 5.3 Scoreboards

A scoreboard checks whether the actual DUT behavior matches the expected behavior.

Suppose the FPGA receives a sequence of words.

The scoreboard maintains an expected sequence:

```text
Expected:
    12345678
    AABBCCDD
    87654321
```

It compares the actual output sequence against that expected sequence.

This can detect:

- Missing data.
- Duplicate data.
- Corrupted data.
- Incorrect ordering.
- Unexpected extra transfers.

For a FIFO or GPIF transport module, a scoreboard is much more powerful than checking only a few output signals.

## 5.4 Assertions

Assertions describe properties that must always hold.

For example:

```systemverilog
property hold_data_when_stalled;
    @(posedge clk)
    disable iff (reset)
    (valid && !ready) |=> (valid && $stable(data));
endproperty

assert property (hold_data_when_stalled);
```

This example assumes a conventional valid/ready protocol.

It checks that while the transmitter is stalled, valid remains asserted and the data remains stable.

This is extremely useful for handshake verification.

The exact assertion must match the actual GPIF interface contract, not an assumed generic protocol.

## 5.5 Randomized testing

After deterministic tests work, you can introduce randomized testing.

For example:

- Random data words.
- Random idle periods.
- Random backpressure.
- Random transaction lengths.
- Random reset positions, within the supported reset model.

The purpose is to explore combinations that you might not think of manually.

For reproducibility, record the random seed and the failing transaction.

---

# 6. Understand Vivado simulation engines and simulation files

Vivado's integrated simulator is called **XSim**.

The typical workflow is:

<box border radius="lg" padding={3} gap={2}>
  **Vivado Simulation Flow**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2}>
    HDL files

    <text color="secondary" size="xs">RTL + testbench + external behavioral models</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={2}>
    **xvlog**

    <text color="secondary" size="xs">Compile Verilog/SystemVerilog sources.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={2}>
    **xelab**

    <text color="secondary" size="xs">Elaborate and prepare the simulation snapshot.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={2}>
    **xsim**

    <text color="secondary" size="xs">Execute the simulation.</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box background="rgba(22,163,74,0.08)" radius="md" padding={2}>
    **Simulation results**

    <text color="secondary" size="xs">Waveforms, console output, assertions and pass/fail status.</text>
  </box>
</box>

These are the underlying XSim tools that Vivado orchestrates.

You can also invoke them through command-line or Tcl workflows.

This is useful because it allows you to automate simulations instead of manually operating the GUI every time.

## 6.1 Important generated simulation artifacts

You may encounter:

| Artifact | Meaning |
|---|---|
| `.wdb` | Vivado waveform database |
| `.vcd` | Value Change Dump waveform format |
| `.log` | Tool execution log |
| `.jou` | Tool command journal |
| `.pb` | Project-related generated data, depending on context |
| Simulation snapshot | Elaborated simulation design |

The exact generated files depend on your simulator settings and Vivado version.

Do not confuse these with your original HDL source code.

---

# 7. Deep dive into synthesis: how Verilog becomes hardware

Now let's look at what Vivado actually does with your RTL.

Consider:

```verilog
reg [7:0] counter;

always @(posedge clk) begin
    if (reset)
        counter <= 8'd0;
    else if (enable)
        counter <= counter + 1'b1;
end
```

There are three distinct hardware requirements:

1. Store eight bits of state.
2. Increment the stored value.
3. Select between reset, increment and hold behavior.

Conceptually:

<box border radius="lg" padding={3} gap={2}>
  <title size="lg">Hardware inferred from the RTL</title>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    **8-bit register bank**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box border radius="md" padding={2} align="center">
    **Incrementer**

    <text color="secondary" size="xs">Add 1 to the current value</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <box border radius="md" padding={2} align="center">
    **Control selection**

    <text color="secondary" size="xs">Reset / enable / hold</text>
  </box>
</box>

Vivado can implement the incrementer using LUTs and dedicated carry-chain resources.

The register bank uses flip-flops.

The control logic is optimized and mapped to the FPGA architecture.

## 7.1 Technology mapping

Artix-7 does not execute Verilog instructions.

It contains physical FPGA resources.

Synthesis maps your RTL into those resources.

Some important Artix-7 resources:

| Resource | Role |
|---|---|
| LUT | Implement combinational logic |
| FF | Store state |
| CARRY4 | Dedicated arithmetic carry chain |
| BRAM | Embedded block memory |
| DSP48E1 | Dedicated arithmetic and DSP operations |
| BUFG | Global clock buffering |
| IOB | Physical input/output interface |

For example:

A large FIFO might use Block RAM.

A small control state machine might use LUTs and flip-flops.

A multiply-accumulate datapath might use DSP slices.

The goal of synthesis is not merely to translate the code. It also optimizes the implementation.

## 7.2 Synthesis warnings are important

Consider this message:

```text
WARNING: [Synth 8-327] inferring latch for signal ...
```

This might indicate incomplete combinational assignments.

Another example:

```text
WARNING: [Synth ...] signal is not used
```

This may indicate unused logic or an incorrect connection.

Some warnings are harmless. Others indicate real design problems.

You should review synthesis warnings systematically rather than simply looking for a green completion status.

---

# 8. A deeper distinction: functional timing versus physical timing

This is especially important for your FX3 GPIF design.

Suppose the RTL simulation says:

```text
At clock edge:
    FPGA captures GPIF_DATA correctly.
```

That does not automatically mean the actual FPGA can reliably capture the data from the FX3.

Why?

Because the real hardware has physical propagation delays.

Consider:

- FX3 clock output delay.
- FX3 data output delay.
- PCB trace delay.
- FPGA input delay.
- FPGA setup time.
- Clock skew.

The RTL simulator usually models idealized zero-delay behavior unless delays or timing models are included.

The implementation timing engine analyzes physical timing using the device and timing constraints.

For external interfaces, you need appropriate input/output timing constraints.

For example, a simplified XDC structure might look like:

```tcl
create_clock -name gpif_clk -period 10.000 \
    [get_ports gpif_clk]

set_input_delay -clock gpif_clk -max 2.000 \
    [get_ports {gpif_data[*]}]

set_input_delay -clock gpif_clk -min 0.500 \
    [get_ports {gpif_data[*]}]
```

These numbers are illustrative only, not valid timing specifications for your actual FX3 interface.

The real values must come from the selected GPIF configuration, the relevant FX3 timing documentation, the FPGA timing characteristics, and board-level timing information.

Also, clocking architecture matters: the clock might be generated by the FX3 or FPGA, and the constraints must accurately represent that relationship.

**Never copy generic input/output delays into the final GPIF constraints without calculating the actual timing budget.**

---

# 9. The IP Catalog: when you should use ready-made FPGA components

Vivado also provides the IP Catalog.

<AsyncImage query="AMD Xilinx Vivado IP Catalog Block Memory Generator FIFO Generator Clocking Wizard screenshot" aspectRatio="16:9" width="100%" maxHeight={250} fit="contain"/>

IP stands for Intellectual Property.

These are pre-designed and configurable hardware components.

Examples particularly relevant to your Artix-7:

| IP | Purpose | Potential application |
|---|---|---|
| Clocking Wizard | Generate/manage clocks | Internal clock architecture |
| FIFO Generator | FIFO implementation | Data buffering |
| Block Memory Generator | RAM implementation | Internal buffers |
| ILA | Integrated Logic Analyzer | Hardware debugging |
| VIO | Virtual Input/Output | Hardware control and observation |
| AXI infrastructure | Standardized internal bus connectivity | Larger subsystem integration |

You should understand two distinct concepts:

**RTL module:** You write the Verilog implementation yourself.

**IP core:** You configure an existing hardware component, and Vivado generates or instantiates its implementation.

For example, instead of writing a complete dual-port RAM implementation, you might instantiate Block Memory Generator.

The IP is still integrated into your RTL hierarchy.

Its generated configuration and output products become part of the project.

For your first development stages, I would avoid unnecessary IP complexity. Use custom RTL for protocol logic, state machines and endpoint control. Use dedicated IP where it provides a genuine advantage, particularly for FIFOs, RAM and clocking.

---

# 10. How to organize a verification matrix for the entire platform

This is where the engineering methodology becomes scalable.

Instead of testing modules informally, establish a verification matrix.

Here is a proposed initial matrix:

| Module | Unit simulation | Subsystem simulation | Synthesis |
|---|---|---|---|
| Clock/reset | Yes | Yes | Yes |
| GPIF interface | Yes | Yes | Yes |
| GPIF word adapter | Yes | Yes | Yes |
| Protocol decoder | Yes | Yes | Yes |
| Endpoint dispatcher | Yes | Yes | Yes |
| Wire endpoint | Yes | Yes | Yes |
| Trigger endpoint | Yes | Yes | Yes |
| Pipe endpoint | Yes | Yes | Yes |
| FIFO controller | Yes | Yes | Yes |
| FPGA top | Yes | Yes | Yes |

I would also maintain a test inventory:

```text
verification/
    verification_matrix.xlsx

    testplans/
        gpif_interface_testplan.md
        word_adapter_testplan.md
        endpoint_testplan.md
        fifo_testplan.md

    testcases/
        gpif_tc001_reset.sv
        gpif_tc002_write.sv
        gpif_tc003_read.sv
        gpif_tc004_backpressure.sv
        gpif_tc005_reset_mid_transfer.sv
```

The naming is illustrative.

The purpose is to make every functional requirement traceable to a test.

---

# 11. Automating Vivado: GUI versus Tcl

This is another subject I strongly recommend learning early.

Vivado supports two complementary ways of operating:

1. GUI-based project development.
2. Tcl-based project automation.

You should understand both.

## 11.1 GUI workflow

The GUI is useful for:

- Learning the project hierarchy.
- Adding sources.
- Inspecting waveforms.
- Viewing schematics.
- Inspecting reports.
- Configuring IP.
- Debugging.

## 11.2 Tcl workflow

Tcl allows you to automate the entire process.

For example, a simple project creation script:

```tcl
create_project frontpanel_fpga ./frontpanel_fpga \
    -part <EXACT_ARTIX7_PART>

add_files -norecurse [glob ./rtl/*.v]

add_files -fileset sim_1 -norecurse \
    ./sim/tb_fpga_top.sv

add_files -fileset constrs_1 -norecurse \
    ./constraints/fpga_timing.xdc

set_property top fpga_top [current_fileset]

set_property top tb_fpga_top [get_filesets sim_1]

update_compile_order -fileset sources_1
update_compile_order -fileset sim_1

launch_simulation
```

The part number placeholder must be replaced with the exact device identifier.

This script illustrates the principle; a production script should also handle SystemVerilog file types, include directories, source ordering, multiple constraints and error handling.

A synthesis script might look like:

```tcl
synth_design \
    -top fpga_top \
    -part <EXACT_ARTIX7_PART>

report_utilization

report_timing_summary

write_checkpoint ./reports/post_synth.dcp
```

And an implementation script might look like:

```tcl
opt_design

place_design

phys_opt_design

route_design

report_timing_summary

report_utilization

write_bitstream ./fpga_top.bit
```

These are simplified examples. A production flow should also run appropriate DRC checks, handle failed stages, save reports and checkpoints, and use the correct implementation options.

## 11.3 Why I recommend Tcl

Imagine you modify one Verilog module.

You want to know:

- Does simulation still pass?
- Does synthesis still pass?
- Did LUT usage increase?
- Did flip-flop usage increase?
- Did timing degrade?
- Does the implementation still complete?

A repeatable build script makes these checks much easier.

It also makes it possible to reproduce a build on another development computer.

---

# 12. A very important subject: simulation models for the FX3 itself

Let's spend some extra time on this because it directly connects the FPGA and C development tracks.

You do not need a real CYUSB3014 device to start verifying much of your FPGA RTL.

You can create an external FX3 behavioral model.

For example:

```text
tb_fpga_top
    |
    +-- fpga_top
    |      |
    |      +-- gpif_interface
    |      +-- word_adapter
    |      +-- endpoint_dispatcher
    |      +-- fifo_controller
    |
    +-- fx3_behavioral_model
           |
           +-- GPIF clock behavior
           +-- Control signal behavior
           +-- Data transfer behavior
           +-- Backpressure
           +-- Reset behavior
```

The FX3 behavioral model acts like an external device.

It drives signals into the FPGA and observes signals coming out.

### 12.1 What should the model simulate?

I would divide it into four functional sections.

**A. Clock model**

Generate or model the GPIF clock according to the selected interface configuration.

**B. Control model**

Simulate the relevant GPIF control and handshake signals.

**C. Data model**

Generate write transactions and receive read transactions.

**D. Error-condition model**

Simulate conditions such as:

- Delayed readiness.
- Idle periods.
- Interrupted transfers.
- Reset during transfer.
- Unexpected or invalid control combinations.

### 12.2 What should it not simulate?

You do not need to simulate:

- USB 3.0 electrical signaling.
- FX3 internal silicon gate-level architecture.
- USB PHY implementation.
- Complete internal DMA hardware.
- Analog signal behavior.

Those are outside the scope of the FPGA-side functional behavioral model.

Your goal is to model the externally visible GPIF behavior.

### 12.3 A critical rule

The FX3 model and FPGA RTL must use the same interface specification.

Do not let the testbench independently invent its own GPIF handshake interpretation.

Otherwise, simulation could pass while the real FX3 and FPGA disagree.

The behavioral model should be derived from the actual FX3 GPIF configuration and interface contract.

---

# 13. How the FPGA and C development tracks can proceed in parallel

This is particularly relevant to your original question about whether the C-side work can start before the Verilog-side implementation is finished.

Yes. There is a practical way to do this.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">Parallel development model</title>
  <box border radius="md" padding={3} gap={2}>
    <badge color="info">FPGA development track</badge>
    **Vivado / Verilog**
    - Behavioral specification.
    - RTL modules.
    - Testbenches.
    - GPIF behavioral model.
    - Synthesis and implementation.
  </box>
  <box border radius="md" padding={3} gap={2}>
    <badge color="info">Firmware development track</badge>
    **FX3 / C**
    - FX3 firmware architecture.
    - USB configuration.
    - DMA configuration.
    - GPIF configuration.
    - Command processing.
    - Error handling.
  </box>
  <box align="center" gap={1}>
    <icon name="arrow-down-up" color="success" size="xl"/>
    **Shared interface specification**
    <text size="xs" color="secondary">The authoritative contract connecting both tracks.</text>
  </box>
  <box border radius="md" padding={3} gap={1}>
    <badge color="success">Integration</badge>
    **Actual FX3 + FPGA hardware**

    <text color="secondary" size="xs">Both implementations must conform to the same data format, handshake, timing, reset and transaction semantics.</text>
  </box>
</box>

The shared interface specification should define:

| Category | Shared definition |
|---|---|
| Physical bus | 16-bit GPIF |
| Logical word | 32-bit |
| Halfword ordering | Explicitly defined |
| GPIF control signals | Exact GPIF configuration |
| Clocking | Source, frequency and edge relationships |
| Reset | Polarity, timing and recovery |
| Transfer protocol | Handshake and transaction rules |
| Buffering | FIFO behavior and backpressure |
| Error handling | Invalid and interrupted transactions |

The C firmware can use a mock transport or software-level model to test logical command handling while the FPGA RTL is being developed.

However, actual DMA/GPIF operation and physical integration still need hardware validation.

---

# 14. My proposed practical curriculum for your project

I would divide the next stage into eight detailed lessons.

| Lesson | Subject | Main deliverable |
|---|---|---|
| 1 | Vivado project architecture | Reusable `.xpr` project |
| 2 | Verilog/SystemVerilog design fundamentals | Basic RTL modules |
| 3 | Simulation and testbench engineering | Reusable testbench framework |
| 4 | Synthesis and resource inference | Synthesized RTL netlist |
| 5 | XDC and timing analysis | Initial timing constraints |
| 6 | IP integration and implementation | Implemented Artix-7 design |
| 7 | FX3 GPIF behavioral co-simulation | FX3 + FPGA simulation |
| 8 | Automated Tcl build and verification | Repeatable build system |

## The order I would actually follow

I would begin with a very small working design:

```text
fpga_top
    |
    +-- register_endpoint
```

Then:

```text
tb_fpga_top
    |
    +-- fpga_top
```

We would verify a write/read-style register transaction, inspect its waveform, synthesize it, examine the inferred flip-flops and LUTs, and then implement it.

Only after this basic framework works would I introduce the GPIF interface.

This is deliberate: it lets us distinguish problems with Vivado configuration, RTL coding, simulation and physical implementation instead of debugging all of them simultaneously.

---

# 15. One question that will determine how we structure the next practical exercise

For your Artix-7 development, which Vivado development environment are you planning to use?

{@body const [version,setVersion] = DIL.useState("2024.2")}
{@body const [mode,setMode] = DIL.useState("both")}
{@body const [device,setDevice] = DIL.useState("unknown")}
<box border radius="lg" padding={3} gap={3}>
  **1. Vivado version**
  <radio-group direction="col" value={version} onChange={setVersion}>
    <radio value="2024.2">Vivado 2024.2</radio>
    <radio value="2025.1">Vivado 2025.1</radio>
    <radio value="2025.2">Vivado 2025.2</radio>
    <radio value="other">Another version / not yet installed</radio>
  </radio-group>
  <divider color="subtle"/>
  **2. Preferred working method**
  <radio-group direction="col" value={mode} onChange={setMode}>
    <radio value="gui">GUI-first, with Tcl introduced later</radio>
    <radio value="tcl">Tcl-first, with GUI for inspection</radio>
    <radio value="both">Both GUI and Tcl from the beginning</radio>
  </radio-group>
  <divider color="subtle"/>
  **3. Exact Artix-7 FPGA part number**
  <radio-group direction="col" value={device} onChange={setDevice}>
    <radio value="known">I know the exact part number</radio>
    <radio value="unknown">Not yet determined</radio>
  </radio-group>
  <button block onClick={()=>GenUI.issueNewTurn("For the practical Vivado development exercise: Vivado version: "+version+". Working method: "+mode+". Artix-7 part number: "+device+". Please continue with the complete project setup and practical engineering workflow.")}>Continue with practical Vivado development</button>
</box>

My objective is to get you to the point where you can take any new RTL module in this FX3 project, create its simulation environment, prove its functionality, synthesize it, inspect its hardware mapping, and integrate it into the complete Artix-7 design using a repeatable process.
