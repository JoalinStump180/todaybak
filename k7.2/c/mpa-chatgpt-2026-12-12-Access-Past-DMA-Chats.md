# Access Past DMA Chats

> Platform: chatgpt · Model: auto · Updated: 2026-12-12T13:01:17.214Z

## ?? User

User A.T.: 20261212-20:24:53

hi  can u access the content of past 3 chats on DMA ?

## ?? Assistant

Assistant A.T.: 20261212-20:26:16

Hi! Yes. I can retrieve the context of your recent DMA discussions, including the main technical conclusions and the direction we were taking.

I found the three relevant discussion threads from December 12.

## Your past 3 DMA discussions

<box border radius="lg" gap={3} padding={3}>
  **1. Compare NWL DMA and XDMA APIs**

  Main topics:
  - NWL DMA vs Xilinx XDMA architecture.
  - Their similarities and differences.
  - CQ, CC, RQ, RC transaction concepts.
  - Whether these concepts are XDMA-specific or PCIe-wide.
  - How PCIe TLPs carry transactions.
  - How ONIC's Verilog side orchestrates with the QDMA driver.

  <badge color="success">Context retrieved</badge>
  <divider color="subtle"/>
  **2. Explain XDMA and NWL**

  Main topics:
  - NWL-to-DMA interface: Verilog side and C driver side.
  - AXI-Stream signals: `tdata`, `tvalid`, `tready`, `tlast`.
  - Packet descriptors, SOP/EOP, descriptor rings.
  - S2C and C2S data flows.
  - K7 Linux driver directory structure.
  - `xrawdata0`, `xrawdata1`, `xgbeth0`, `xgbeth1`, `xdma`.
  - Raw-data path vs Ethernet path.

  <badge color="success">Context retrieved</badge>
  <divider color="subtle"/>
  **3. Compare UDP Loopback and K7 TRD**

  Main topics:
  - UDP loopback FPGA architecture.
  - K7 TRD PCIe/NWL DMA architecture.
  - Whether FPGA DMA can operate without a host OS.
  - Whether NWL DMA requires the XDMA driver.
  - PCIe endpoint, host memory, DMA descriptors and driver responsibilities.

  <badge color="success">Context retrieved</badge>
</box>

## Important technical conclusions we had reached

I also recovered several important conclusions:

1. **NWL-to-DMA is a hardware/software collaboration.** The Verilog side handles streaming and DMA execution; the C side manages registers, buffers, descriptors, interrupts and completions.

2. **The descriptor is the bridge between hardware and software.** It connects the software's transfer requests with the hardware's actual DMA operations.

3. **K7's `xdma` directory is the host-side driver foundation** controlling the NWL DMA hardware. The XNet/XBlock layers sit above it.

4. **Raw-data and Ethernet paths are distinct software interfaces**, even though they ultimately use the same underlying DMA infrastructure.

5. **CQ/CC/RQ/RC are PCIe transaction concepts**, not concepts exclusive to XDMA. Their specific implementation and exposure depend on the PCIe IP architecture.

## Can we continue from those chats?

**Yes.** You don't need to explain the background again.

One qualification: I can retrieve the previous conversations' contextual content and conclusions, but that does not automatically mean I can reopen every original uploaded ZIP/PDF or recover every line of code from those chats.

For the next discussion, I'll preserve our existing architecture and terminology rather than starting from scratch.

## ?? User

User A.T.: 20261212-20:27:02

i want to port the k7 trd from using nwl to just vivado built-in xdma --- is that possible  ? if yes , it will be easy or hard   ?

## ?? Assistant

Assistant A.T.: 20261212-20:28:22

Yes. **It is technically possible to port the K7 TRD from Xilinx NWL DMA to Vivado's built-in XDMA IP.**

However, I want to distinguish two things:

- Replacing the NWL PCIe/DMA hardware with XDMA.
- Making the existing K7 TRD software, RTL modules, testbenches and applications work with the new hardware.

The first is relatively straightforward architecturally. The second is a substantial engineering task.

My initial assessment is:

<badge color="warning">Moderate to hard</badge> **Difficulty: 7/10**, assuming we want to preserve most of the existing K7 TRD functionality.

The good news is that we shouldn't need to rewrite the entire TRD.

## 1. Why the port is possible

The most important discovery is that **XDMA actually supports the same general class of FPGA and PCIe architecture as the K7 TRD.**

Your original K7 TRD targets:

- FPGA: XC7K325T (Kintex-7)
- PCIe: Gen2 x8
- DMA: NWL multi-channel packet DMA
- User datapath: AXI-Stream
- Packet buffering: DDR3 AXI Virtual FIFO
- DMA channels: two in each direction.

AMD's XDMA documentation explicitly supports 7-series Gen2 PCIe devices. For this device generation, it supports:

| Feature | XDMA support |
|---|---|
| PCIe Gen2 | Yes |
| AXI4-Stream | Yes |
| AXI4 Memory Mapped | Yes |
| Host-to-card channels | Up to 2 |
| Card-to-host channels | Up to 2 |
| Scatter-gather DMA | Yes |
| MSI / MSI-X | Yes |

That is a very promising match for the original K7 design. <Cite refs={["turn950469search28","turn950469search1","turn950469search11"]}/>

In particular, the original design's two-channel-per-direction arrangement fits the 7-series Gen2 XDMA channel limits.

**So we don't have an obvious hardware capability blocker.**

## 2. What exactly needs to change?

Let's look at the original K7 architecture.

<box border radius="lg" padding={3} gap={2}>
  **Original K7 TRD**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **10G Ethernet MAC**
    <text color="secondary" size="xs">XGEMAC TX / RX</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **AXI-Stream**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **DDR3 AXI Virtual FIFO**
    <text color="secondary" size="xs">Packet buffering</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(239,68,68,0.09)" radius="md" border={{size:1,color:"#DC7777"}} padding={3} align="center">
    **NWL DMA backend**
    <badge color="danger">Replace this</badge>
    <text color="secondary" size="xs">Custom descriptors, DMA engines, PCIe integration</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **PCIe Gen2 x8**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **Host Linux RAM**
  </box>
</box>

The proposed architecture:

<box border radius="lg" padding={3} gap={2}>
  **New K7 TRD using XDMA**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **10G Ethernet MAC**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **AXI-Stream**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **DDR3 AXI Virtual FIFO**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box background="rgba(22,163,74,0.09)" radius="md" border={{size:1,color:"#27965B"}} padding={3} align="center">
    **Vivado XDMA IP**
    <badge color="success">New DMA engine</badge>
    <text color="secondary" size="xs">AXI-Stream H2C / C2H channels</text>
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **PCIe Gen2 x8**
  </box>
  <box align="center">
    <icon name="arrow-down-up" color="secondary"/>
  </box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={3} align="center">
    **Host Linux RAM**
  </box>
</box>

Notice something important:

We can potentially retain the Ethernet MAC, DDR3, AXI Virtual FIFO and much of the packet-processing logic.

We replace the PCIe/DMA subsystem and adapt the interfaces around it.

---

## 3. The five major migration tasks

| Component | Required work | Difficulty |
|---|---|---|
| PCIe endpoint | Replace NWL PCIe integration with XDMA | Medium |
| DMA backend | Replace NWL packet DMA with XDMA engines | Hard |
| AXI-Stream connections | Adapt interfaces and packet boundaries | Medium |
| Linux driver | Replace NWL driver with XDMA driver | Very hard |
| Ethernet/raw-data drivers | Adapt upper layers to new DMA APIs | Hard |

Let's examine the most important problems.

### A. NWL DMA descriptor architecture versus XDMA

This is one of the biggest differences.

Our previous examination identified that K7 NWL uses:

- Custom buffer descriptors.
- Descriptor rings.
- Hardware-specific register offsets.
- Completion/status flags.
- SOP/EOP and error handling.
- Custom interrupt management.

XDMA has its own descriptor format, channel management, register map and completion mechanisms.

Even though both support scatter-gather DMA, **their descriptor formats and programming interfaces are not interchangeable.**

We cannot simply connect the old NWL descriptors to XDMA.

However, there is an important alternative: XDMA has a descriptor-bypass mode, allowing FPGA logic to manage descriptors through its bypass interface. That could be useful if we want to preserve more of the original hardware-controlled packet scheduling. <Cite refs={["turn950469search4","turn950469search5"]}/>

### B. AXI-Stream interface compatibility

This is where we might save a substantial amount of RTL work.

Both architectures can connect to AXI-Stream logic.

But we must check:

- `tdata`
- `tvalid`
- `tready`
- `tkeep`
- `tlast`
- Packet boundaries.
- Backpressure.
- Clock domains.
- FIFO overflow and underflow.

One subtle point: XDMA's AXI-Stream interface is data-oriented. It does not automatically reproduce all the packet-specific descriptor semantics of the NWL packet DMA.

We will need to establish how the existing VFIFO and packet-processing logic expects packets to be framed.

### C. Linux driver

This is probably the biggest software migration.

Remember something we discovered in your K7 source?

The directory:

`software/linux/driver/xdma/`

is actually the original K7 NWL-based driver, despite its name.

It is not the same thing as AMD's newer XDMA Linux driver.

The existing K7 software contains:

- `xdma_base.c`
- `xdma_user.c`
- `xdma_bd.h`
- `xdma_bdring.c`
- `xdma_hw.h`
- `xdma_user.h`

The upper layers include:

- `xrawdata0`
- `xrawdata1`
- `xgbeth0`
- `xgbeth1`

The new XDMA driver exposes a different software interface.

For example, the new driver can expose H2C/C2H character devices and support `read()`, `write()`, `ioctl()` and other transfer APIs.

Consequently, the old K7 driver cannot simply be recompiled against the new IP.

We will need to rewrite or adapt the DMA-control layer, and then decide how much of the existing raw-data and Ethernet driver code can be retained.

AMD documents the driver and application interface in PG195. <Cite refs={["turn950469search7","turn950469search28"]}/>

### D. PCIe BAR and register mapping

The old NWL driver expects the original hardware register map.

We previously identified several important areas:

| Original K7 register area | Purpose |
|---|---|
| `0x0000` | DMA channel 0 |
| `0x0100` | DMA channel 1 |
| `0x2000` | DMA channel 32 |
| `0x2100` | DMA channel 33 |
| `0x4000` | Common interrupt registers |
| `0x9000` | Custom registers |

The new XDMA IP has its own register layout.

We therefore need to:

1. Identify all registers accessed by the existing driver.
2. Identify which functions are provided natively by XDMA.
3. Identify which old custom registers must be recreated in FPGA logic.
4. Adapt the Linux driver accordingly.

We should not blindly reproduce the old register map. Some functions are already implemented internally by XDMA.

### E. Existing FPGA backend

There is another complication from our previous investigation.

Remember this file?

`dma_back_end_axi_model.v`

We identified it as a very large NetGen simulation model generated from `dma_back_end_axi.ngc`, rather than synthesizable original NWL RTL.

This means we cannot simply edit that model to replace NWL with XDMA.

We need to work from the accessible source modules and actual IP interfaces, replacing the old PCIe/DMA subsystem at the appropriate architectural boundary.

---

## 4. How much of the original K7 TRD can we preserve?

My initial estimate:

| Original component | Reuse potential |
|---|---|
| 10G Ethernet MAC | High |
| DDR3 controller | High |
| AXI Virtual FIFO | High |
| Packet generator/checker | High |
| Ethernet packet processing | High |
| AXI-Stream infrastructure | High, subject to adaptation |
| NWL packet DMA | Replace |
| NWL PCIe endpoint integration | Replace |
| NWL register interface | Replace/adapt |
| NWL Linux base driver | Replace |
| Raw-data applications | Potentially high |
| Ethernet Linux drivers | Requires adaptation |

The K7 TRD documentation itself distinguishes architectural changes involving replacement of IP blocks from software-only modifications. It explicitly anticipates that replacing IP requires additional interface integration work. <FileCite ref_id="turn0file7"/>

## 5. My recommended migration strategy

I would divide the project into six stages.

<box border radius="lg" padding={3} gap={3}>
  <list connector="solid" marker="number" gap={3}>
    <list-item>
      **Stage 1 — Understand the existing NWL boundary**

      Extract every signal, module, register interface, clock and reset associated with the NWL DMA subsystem.

      <badge color="success">Foundation</badge>
    </list-item>
    <list-item>
      **Stage 2 — Design the XDMA replacement architecture**

      Configure XDMA for Kintex-7 Gen2, establish the AXI-Stream channels and determine how to connect the DDR3 VFIFO.
    </list-item>
    <list-item>
      **Stage 3 — Replace the FPGA DMA subsystem**

      Remove the NWL backend and connect XDMA to the existing packet data paths.
    </list-item>
    <list-item>
      **Stage 4 — Bring up the Linux XDMA driver**

      Verify PCIe enumeration, BAR access, DMA transfers, interrupts and completion handling.
    </list-item>
    <list-item>
      **Stage 5 — Adapt the K7 application drivers**

      Reconnect `xrawdata0/1` and `xgbeth0/1` to the new DMA software interface.
    </list-item>
    <list-item>
      **Stage 6 — Restore complete TRD functionality**

      Test raw-data transfers, Ethernet TX/RX, packet integrity, throughput and simultaneous channel operation.
    </list-item>
  </list>
</box>

## 6. One important architectural decision

There are actually two ways we could implement the replacement.

<box border radius="lg" padding={3} gap={3}>
  **Option A — Native XDMA descriptor management**

  <badge color="success">My recommendation for the first implementation</badge>
  - XDMA manages its own descriptors.
  - The Linux XDMA driver manages transfers.
  - FPGA logic provides the AXI-Stream data.
  - Less custom DMA-control logic to develop.

  Advantages: simpler hardware, easier initial debugging.

  Disadvantage: we need to adapt the existing NWL software architecture.
  <divider color="subtle"/>
  **Option B — XDMA descriptor bypass**

  - FPGA logic manages DMA descriptors.
  - Custom hardware controls descriptor submission.
  - XDMA performs the PCIe DMA operations.
  - More flexibility for reproducing the original packet DMA scheduling.

  Advantages: potentially preserves more of the original custom DMA behavior.

  Disadvantage: significantly more RTL and verification work.
</box>

I would start with Option A, prove the complete transfer path, and only consider Option B if we discover a genuine requirement for hardware-managed descriptors.

---

## 7. My final assessment

<box border radius="lg" padding={3} gap={2}>
  <title size="2xl" color="success">Possible</title>
  **No fundamental architectural incompatibility identified.**

  | Area | Assessment |
  |---|---|
  | FPGA compatibility | Promising |
  | PCIe compatibility | Promising |
  | AXI-Stream reuse | High potential |
  | DMA hardware replacement | Substantial |
  | Linux driver migration | Substantial |
  | Application migration | Manageable with an adapter layer |
  | Overall | Moderate to hard |
</box>

One qualification: we still need to verify the exact Vivado release, XDMA IP version, XC7K325T configuration, PCIe x8 constraints and generated example design before committing to the implementation.

## 8. What I would do next

I would not immediately start generating replacement RTL.

First, I want to produce a very precise migration map:

**Original K7 module → Original NWL interface → New XDMA interface → Required modifications → Reusable existing logic.**

For example:

| Original subsystem | New subsystem |
|---|---|
| NWL S2C engine 0 | XDMA channel mapped by transfer direction |
| NWL S2C engine 1 | XDMA second channel |
| NWL C2S engine 32 | XDMA channel mapped by opposite direction |
| NWL C2S engine 33 | XDMA second channel |
| NWL descriptor ring | XDMA native descriptor engine |
| NWL completion handling | XDMA completion/event handling |

We must map directions carefully: XDMA calls Host-to-Card **H2C**, and Card-to-Host **C2H**. We should not assume the old NWL S2C/C2S naming is interchangeable with those names.

**My suggestion:** Let's begin with Stage 1 and extract the complete NWL-to-application hardware dependency tree from your K7 source. That will tell us exactly which RTL modules we can preserve and which ones must be replaced.

That is the best way to avoid rewriting perfectly good Ethernet, DDR3 and packet-processing logic.



## ?? User

User A.T.: 20261212-20:28:48

i think since u already compared in the past chats about nwl and xdma , i want u port the c side code first , and c side 's basically finished,  for the vivado side , i think it will be not that hard

## ?? Assistant

Assistant A.T.: 20261212-20:30:09

I agree with your proposed order. In fact, I think **porting the C side first is a better strategy** for this project.

There is a useful distinction here:

- The K7 TRD's application and upper-level driver logic should be preserved wherever possible.
- The NWL-specific low-level DMA driver should be replaced with the official Vivado XDMA driver interface.
- The Vivado hardware can then be designed to satisfy the new driver's expected interface.

This reverses the usual hardware-first approach, but it gives us a concrete software contract to design against.

## 1. What I think we should preserve

Your original K7 software has roughly these layers:

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **K7 GUI / Traffic Generator / Applications**
    <badge color="success">Preserve</badge>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **xrawdata0 / xrawdata1 / xgbeth0 / xgbeth1**
    <badge color="success">Preserve where possible</badge>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(239,68,68,0.09)" border={{size:1,color:"#DC7777"}} radius="md" padding={3} align="center">
    **Original NWL-specific DMA driver**
    <badge color="danger">Replace</badge>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(22,163,74,0.09)" border={{size:1,color:"#27965B"}} radius="md" padding={3} align="center">
    **New XDMA Linux driver**
    <badge color="success">New foundation</badge>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(22,163,74,0.09)" radius="md" padding={3} align="center">
    **New Vivado XDMA hardware**
  </box>
</box>

The key is to avoid unnecessarily changing the upper software layers.

## 2. I have located the actual source archives

I found these two files in your Library, so you don't need to upload them again.

<box border radius="lg" padding={3} gap={2}>
  <row align="center">
    <icon name="file-zip" size="2xl"/>
    **K7 original Linux driver source**
  </row>
  `UG927 tmatsuya_k7_connectivity_trd_2014.3_HEAD software linux driver.zip`

  <text color="secondary" size="xs">2.7 MB · Original NWL-based driver</text>
  <divider color="subtle"/>
  <row align="center">
    <icon name="file-zip" size="2xl"/>
    **AMD DMA IP drivers**
  </row>
  `dma_ip_drivers-master.zip`

  <text color="secondary" size="xs">2.65 MB · Contains both XDMA and QDMA driver sources</text>
</box>

I've also inspected their directory structures.

The K7 archive contains the actual source files for:

- `xdma/`
- `xrawdata0/`
- `xrawdata1/`
- `xxgbeth0/`
- `xxgbeth1/`

The AMD archive contains the official XDMA Linux implementation under:

`XDMA/linux-kernel/xdma/`

## 3. One important discovery from the source inspection

Your original K7 upper-level drivers call exported kernel functions such as:

```c
DmaRegister()
DmaUnregister()
DmaSendPages()
DmaSendPkt()
DmaSendPages_Tx()
DmaMac_WriteReg()
DmaMac_ReadReg()
Dma_get_ringparam()
```

These are exported by the original K7 NWL-based driver.

The official XDMA driver does not provide this same API.

This gives us a particularly useful migration strategy:

**Create a K7-to-XDMA compatibility layer.**

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    **Original K7 upper drivers**
    <text color="secondary" size="xs">xrawdata0/1 · xxgbeth0/1</text>
  </box>
  <box align="center"><icon name="arrow-down" color="secondary"/></box>
  <box background="rgba(22,163,74,0.09)" border={{size:1,color:"#27965B"}} radius="md" padding={3} align="center">
    **K7 compatibility API**
    <badge color="success">New code we develop</badge>
    <text color="secondary" size="xs">DmaRegister · DmaSendPkt · DmaSendPages · etc.</text>
  </box>
  <box align="center"><icon name="arrow-down" color="secondary"/></box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    **AMD XDMA kernel driver**
    <text color="secondary" size="xs">H2C / C2H · descriptors · interrupts · PCIe</text>
  </box>
  <box align="center"><icon name="arrow-down" color="secondary"/></box>
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    **Vivado XDMA hardware**
  </box>
</box>

This could let us preserve much more of the original K7 code.

There is one technical complication: AMD's XDMA driver primarily exposes character-device interfaces, not the original K7 kernel-to-kernel DMA API. We must implement the compatibility API inside the kernel driver or redesign the dependent modules around a new interface. We cannot simply call `/dev/xdma` from another kernel module.

## 4. Proposed C-side deliverables

I suggest producing a separate port rather than modifying your original source:

```text
k7_xdma_port/
│
├── xdma/
│   └── AMD official XDMA driver + required extensions
│
├── k7_compat/
│   ├── k7_dma_compat.c
│   ├── k7_dma_compat.h
│   ├── k7_dma_channel.c
│   └── k7_dma_channel.h
│
├── xrawdata0/
├── xrawdata1/
├── xxgbeth0/
├── xxgbeth1/
│
├── include/
└── Makefile
```

We will document every modified function and distinguish:

- Unmodified original code.
- Modified original code.
- Newly implemented compatibility code.
- Removed NWL-specific code.

**My proposed first milestone:** extract every NWL-specific API called by the four upper-level drivers, map it to the XDMA implementation, and produce the new compatibility API specification before modifying the drivers.

One architectural choice I want to settle first:

**Do you want to preserve the existing `xrawdata0/1` and `xxgbeth0/1` as Linux kernel modules, with a compatibility layer underneath them?**

That's my recommendation. It gives us the best chance of preserving the original K7 software architecture while replacing its DMA engine.

## ?? User

User A.T.: 20261212-20:31:44

`xrawdata0/1`**&#x20;and&#x20;**`xxgbeth`     ---u mean  this 2 part 's v side 's deps is xdma   ?

## ?? Assistant

Assistant A.T.: 20261212-20:33:07

Not exactly. I mean **`xrawdata0/1` and `xxgbeth0/1` have a software dependency on the K7 `xdma` Linux driver**. Their corresponding FPGA-side logic depends on the **NWL DMA hardware**, but not on the Linux driver itself.

I checked the actual function calls in the source. Here's the distinction:

## 1. `xrawdata0/1`

<text color="success" weight="semibold" size="sm">Direct dependency on the K7 DMA driver API</text>

Both `sguser.c` files call functions such as:

- `DmaRegister()`
- `DmaSendPages()`
- `DmaSendPages_Tx()`
- `DmaFifoEmptyWait()`
- `DmaUnregister()`

Their relationship looks like this:

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **Linux application / userspace**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **`xrawdata0/1` kernel modules**

    <text color="secondary" size="xs">sguser.c</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
    <text color="secondary" size="xs">DmaRegister / DmaSendPages / etc.</text>
  </box>
  <box background="rgba(234,179,8,0.12)" radius="md" padding={3} align="center">
    **K7 `xdma` Linux driver**

    <text color="secondary" size="xs">NWL-specific DMA implementation</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box background="rgba(34,197,94,0.10)" radius="md" padding={3} align="center">
    **NWL DMA hardware in FPGA**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box background="rgba(34,197,94,0.10)" radius="md" padding={3} align="center">
    **FPGA raw-data datapath**
  </box>
</box>

## 2. `xxgbeth0/1`

These also depend on the K7 `xdma` driver, but they have an additional Ethernet-specific responsibility.

For example, `xgadapter.c` calls:

- `DmaRegister()`
- `DmaSendPkt()`
- `Dma_get_ringparam()`
- `DmaUnregister()`

Meanwhile, `xxgethernet.c` calls:

- `DmaMac_WriteReg()`
- `DmaMac_ReadReg()`

So the relationship is:

- DMA operations go through the K7 DMA driver.
- Ethernet MAC register operations also go through register-access functions provided by that driver.
- The FPGA-side Ethernet datapath contains the actual MAC and associated packet-processing logic.

## 3. Important distinction for our XDMA port

There is a naming trap here:

**The original K7 folder named `xdma` is not the same thing as AMD/Xilinx's newer Vivado XDMA IP and its official Linux driver.**

The original K7 `xdma` driver is an NWL-based custom driver.

Therefore, our migration looks like this:

| Original K7 software | Original FPGA hardware | Porting implication |
|---|---|---|
| `xrawdata0/1` | Raw-data DMA datapath | Adapt its DMA API dependency |
| `xxgbeth0/1` | 10G Ethernet MAC + DMA datapath | Adapt DMA and MAC register access |
| K7 `xdma` driver | NWL DMA engine | Replace with an XDMA-based implementation |

**The key point:** We don't necessarily need to rewrite `xrawdata0/1` and `xxgbeth0/1` from scratch. We need to understand and replace the services they obtain from the old K7 `xdma` driver.

One important caveat: the FPGA-side MAC and raw-data logic may also depend on NWL-specific interfaces, registers, and DMA handshakes. Replacing the Linux driver alone will not automatically make those FPGA interfaces compatible with Vivado XDMA.

My next step would be to map every old `Dma*()` function to its actual hardware operation, then determine which functions can be preserved through a compatibility layer and which need redesign.

## ?? User

User A.T.: 20261212-20:36:19

**&#x20;preserve the existing&#x20;**`xrawdata0/1`**&#x20;and&#x20;**`xxgbeth0/1`**&#x20;as Linux kernel modules, with a compatibility layer underneath them**    ---do u mean ,if i agress, u will let xdma take over the v side function for each , or   ?

## ?? Assistant

Assistant A.T.: 20261212-20:37:39

Not quite. If you agree, I would preserve the existing Linux kernel modules (`xrawdata0/1` and `xxgbeth0/1`) and replace the old NWL-specific DMA services underneath them with an XDMA-based implementation.

But there are **two separate sides** to this migration:

1. **C/Linux side:** Replace the old K7 NWL DMA driver with a compatibility layer that implements the old `Dma*()` APIs using the new AMD/Xilinx XDMA driver.
2. **Vivado/FPGA side:** Replace the NWL DMA hardware and its interfaces with Vivado XDMA IP, then reconnect the existing raw-data and Ethernet datapaths to the new interfaces.

The architecture would look like this:

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **Preserved Linux modules**

    `xrawdata0/1` + `xxgbeth0/1`
  </box>
  <box align="center" gap={1}>
    <icon name="arrow-down" color="secondary" />
    <text color="secondary" size="xs">Existing Dma*() API</text>
  </box>
  <box background="rgba(234,179,8,0.12)" radius="md" padding={3} align="center">
    **New K7 compatibility layer**

    Translates old DMA operations into new XDMA operations
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box background="rgba(34,197,94,0.10)" radius="md" padding={3} align="center">
    **AMD/Xilinx XDMA Linux driver**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box background="rgba(34,197,94,0.10)" radius="md" padding={3} align="center">
    **Vivado XDMA IP**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" />
  </box>
  <box border radius="md" padding={3} align="center">
    **FPGA-side datapaths**

    Existing raw-data and Ethernet logic, adapted where necessary
  </box>
</box>

### Does XDMA take over the FPGA-side functions?

**Yes, but only the PCIe/DMA functions — not the entire FPGA datapath.**

| Original NWL responsibility | New implementation |
|---|---|
| PCIe endpoint / PCIe transaction handling | Vivado XDMA |
| Host-to-FPGA DMA | XDMA H2C |
| FPGA-to-host DMA | XDMA C2H |
| DMA descriptors and transfers | XDMA descriptor engine / compatible transfer interface |
| Raw-data packet processing | Preserve existing FPGA logic where possible |
| Ethernet MAC | Preserve existing MAC logic where possible |
| Ethernet packet processing | Preserve existing FPGA logic where possible |
| NWL-specific AXI interfaces | Adapt to XDMA interfaces |

One particularly important detail: XDMA does not automatically replace every NWL AXI-Stream interface. We may need AXI-Stream FIFO, AXI DMA, or custom bridging logic between XDMA and the existing datapaths, depending on the original RTL.

### What I propose

I would do the port in this order:

1. **C-side first:** Preserve the four existing kernel modules and implement the compatibility layer.
2. Verify that every old DMA operation has a correct equivalent in the new XDMA implementation.
3. Port the Vivado design: remove NWL, instantiate XDMA, and adapt the FPGA interfaces.
4. Connect the preserved raw-data and Ethernet datapaths.
5. Test raw-data transfers and Ethernet traffic independently.

**So my proposal is not to rewrite everything around XDMA. It is to let XDMA replace NWL's PCIe/DMA responsibilities while retaining as much of the existing K7 design as possible.**

One caveat: the official XDMA driver exposes primarily userspace character-device interfaces. To let your existing kernel modules call DMA functions directly, we will likely need to extend or adapt the XDMA kernel driver with a kernel-internal API. We cannot simply call `/dev/xdma` from another kernel module.

## ?? User

User A.T.: 20261212-20:38:31

**preserve the existing&#x20;**\`xrawdata0/1\`**&#x20;and&#x20;**\`xxgbeth0/1\`**&#x20;as Linux kernel modules, with a compatibility layer underneath them**      ---ok  ,and what will the stages steps of port   ?

## ?? Assistant

Assistant A.T.: 20261212-20:38:46

Good. We'll use this as our porting strategy:

**Preserve `xrawdata0/1` and `xxgbeth0/1` as Linux kernel modules, and replace the original NWL-specific DMA implementation underneath them with an XDMA-based compatibility layer.**

I suggest dividing the port into **10 stages**, with the C/Linux side completed and understood before we make substantial Vivado changes.

# Overall porting roadmap

<box border radius="lg" padding={3} gap={3}>
  <list connector="solid" marker="number" gap={3}>
    <list-item>
      **Stage 0 — Establish the original K7 baseline**

      Inventory the original source tree, build dependencies, kernel version, PCIe configuration and hardware architecture.

      <badge color="success">Foundation</badge>
    </list-item>
    <list-item>
      **Stage 1 — Extract the original K7 DMA API**

      Identify every `Dma*()` function, its implementation, callers, arguments, return values, DMA direction, buffer ownership and completion behavior.
    </list-item>
    <list-item>
      **Stage 2 — Map NWL APIs to XDMA capabilities**

      Determine how each original NWL operation maps to XDMA H2C, C2H, descriptor management, interrupts, register access and memory management.
    </list-item>
    <list-item>
      **Stage 3 — Design the compatibility layer**

      Define the replacement API and its internal architecture. Decide how the preserved modules will access XDMA's kernel-internal functions.
    </list-item>
    <list-item>
      **Stage 4 — Implement the XDMA kernel integration**

      Adapt the official AMD/Xilinx XDMA Linux driver to expose the required kernel-internal services. Implement the compatibility functions.
    </list-item>
    <list-item>
      **Stage 5 — Port `xrawdata0/1`**

      Preserve their character-device interfaces and ioctl behavior. Replace their dependency on the old NWL DMA implementation.
    </list-item>
    <list-item>
      **Stage 6 — Port `xxgbeth0/1`**

      Preserve the Ethernet modules. Adapt DMA operations, MAC register access, ring management and interrupt handling.
    </list-item>
    <list-item>
      **Stage 7 — Validate the C/Linux side**

      Build the modules, load them, test DMA transfers, verify buffer handling, interrupts, error recovery and Ethernet operations.
    </list-item>
    <list-item>
      **Stage 8 — Port the Vivado FPGA design**

      Remove the NWL DMA subsystem, instantiate Vivado XDMA, and adapt the AXI interfaces, clocks, resets, interrupts and DMA datapaths.
    </list-item>
    <list-item>
      **Stage 9 — Integrate and validate the complete system**

      Test PCIe enumeration, raw-data transfers, Ethernet traffic, simultaneous DMA channels, throughput and long-duration stability.
    </list-item>
  </list>
</box>

# What exactly will we produce at each stage?

Here is the more concrete engineering breakdown.

## Phase A — Understand and preserve the original design

| Stage | Main investigation | Deliverable |
|---|---|---|
| 0 | Original K7 source and build structure | Baseline source inventory |
| 1 | All original `Dma*()` APIs and callers | Complete DMA API specification |
| 2 | NWL hardware behavior versus XDMA capabilities | NWL-to-XDMA mapping document |
| 3 | Compatibility-layer design | Header files, structures and architecture |

Stage 1 is especially important.

For example, we must not assume that:

```c
DmaSendPkt(...)
```

is equivalent to simply calling an XDMA H2C transfer.

We need to establish whether the original function:
- Submits a DMA descriptor or a complete packet.
- Copies or directly references the caller's buffer.
- Returns immediately or waits for completion.
- Supports scatter-gather.
- Handles packet boundaries and interrupts.
- Has special Ethernet-specific behavior.

If we get these semantics wrong, the original upper modules might compile but fail at runtime.

## Phase B — Implement the Linux-side port

This is where we start changing actual C source code.

I propose a new directory structure similar to this:

```text
k7_xdma_port/
|
+-- driver/
|   |
|   +-- xdma/
|   |   +-- AMD_XDMA_driver/
|   |
|   +-- k7_dma_compat/
|   |   +-- k7_dma_compat.c
|   |   +-- k7_dma_compat.h
|   |   +-- k7_dma_channel.c
|   |   +-- k7_dma_buffer.c
|   |   +-- k7_dma_interrupt.c
|   |
|   +-- xrawdata0/
|   +-- xrawdata1/
|   +-- xxgbeth0/
|   +-- xxgbeth1/
|
+-- include/
|
+-- tests/
|
+-- docs/
```

The important architectural decision:

**The compatibility layer will be a kernel-level integration, not a userspace wrapper around `/dev/xdma`.**

The official XDMA driver must be extended or adapted to expose safe kernel-internal interfaces for our modules.

We will also keep the original K7 source files separately so that we can compare every modification against the original.

## Phase C — Port the FPGA/Vivado side

After the Linux-side API and hardware requirements are clear, we can begin the RTL migration.

<box border radius="lg" padding={3} gap={2}>
  **Original K7 architecture**
  <box background="rgba(234,179,8,0.10)" padding={3} radius="md" align="center">
    **NWL PCIe DMA subsystem**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
  </box>
  <grid columns={2} gap={2}>
    <grid-item>
      <box background="rgba(59,130,246,0.08)" padding={2} radius="md" align="center">
        Raw-data datapath
      </box>
    </grid-item>
    <grid-item>
      <box background="rgba(59,130,246,0.08)" padding={2} radius="md" align="center">
        Ethernet datapath
      </box>
    </grid-item>
  </grid>
  <divider color="subtle"/>
  **New Vivado architecture**
  <box background="rgba(34,197,94,0.10)" padding={3} radius="md" align="center">
    **Vivado XDMA IP**
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary"/>
    <text color="secondary" size="xs">AXI-MM / AXI-Stream interfaces and required bridges</text>
  </box>
  <grid columns={2} gap={2}>
    <grid-item>
      <box background="rgba(59,130,246,0.08)" padding={2} radius="md" align="center">
        Adapted raw-data datapath
      </box>
    </grid-item>
    <grid-item>
      <box background="rgba(59,130,246,0.08)" padding={2} radius="md" align="center">
        Adapted Ethernet datapath
      </box>
    </grid-item>
  </grid>
</box>

We must inspect the original NWL-to-datapath connections before deciding which RTL blocks can be reused unchanged.

In particular, we need to identify:

1. Which AXI interfaces NWL currently provides.
2. Which modules consume those interfaces.
3. Whether the raw-data path expects AXI Memory-Mapped or AXI-Stream traffic.
4. How the Ethernet datapath obtains packet buffers and completion information.
5. How interrupts and DMA status are communicated between FPGA and Linux.

We should not assume that XDMA's AXI interfaces are a drop-in replacement for NWL's interfaces.

# My proposed milestone checkpoints

I would not advance simply because a stage's code has been written. Each stage should have a verifiable result.

| Milestone | Completion requirement |
|---|---|
| M1 | All original DMA APIs and dependencies documented |
| M2 | Compatibility API designed and reviewed |
| M3 | XDMA kernel integration implemented |
| M4 | `xrawdata0/1` compile and basic DMA tests pass |
| M5 | `xxgbeth0/1` compile and Ethernet DMA tests pass |
| M6 | Linux-side integration tests pass |
| M7 | Vivado XDMA design builds successfully |
| M8 | Complete hardware/software integration passes |

**One important qualification:** Passing Linux-side tests against the new XDMA driver does not prove that the final FPGA datapath works. We can test driver integration and some DMA operations with an appropriate XDMA test design, but the K7-specific raw-data and Ethernet functions require the adapted FPGA design.

---

# Where I want to start

<badge color="success">Next step: Stage 1</badge>

I recommend that we begin with a very thorough source-code inspection of the original K7 driver.

Specifically, I want to produce these five inventories:

1. **DMA API inventory:** Every `Dma*()` declaration and implementation.
2. **Call-site inventory:** Every place `xrawdata0/1` and `xxgbeth0/1` call those APIs.
3. **Hardware register inventory:** Every NWL-specific register access and its purpose.
4. **DMA channel inventory:** Every channel, direction, descriptor ring and interrupt.
5. **Dependency diagram:** Which Linux module depends on which DMA service and which FPGA-side function.

Then we can design the compatibility layer from actual code rather than assumptions.

**My recommendation is to make Stage 1 our first formal milestone.** We should not modify the original driver code until we have established exactly what its API promises to the four upper modules.

## ?? User

User A.T.: 20261212-20:42:26

u mean , all stage is for the c side   ?

## ?? Assistant

Assistant A.T.: 20261212-20:43:55

No. The 10 stages cover **both the C/Linux side and the Vivado/FPGA side**.

The division is:

## Phase 1 — C/Linux port

<badge color="success">Stages 0–7</badge>

| Stage | Work |
|---|---|
| 0 | Inspect original K7 software |
| 1 | Extract original NWL DMA APIs |
| 2 | Map NWL APIs to XDMA |
| 3 | Design compatibility layer |
| 4 | Implement XDMA kernel integration |
| 5 | Port `xrawdata0/1` |
| 6 | Port `xxgbeth0/1` |
| 7 | Build and test Linux drivers |

**Deliverable:** The original four Linux kernel modules work with the new XDMA-based driver architecture.

## Phase 2 — Vivado/FPGA port

<badge color="info">Stage 8</badge>

| Work | Description |
|---|---|
| 8.1 | Inspect original NWL-related RTL |
| 8.2 | Remove/replace NWL DMA IP |
| 8.3 | Instantiate Vivado XDMA IP |
| 8.4 | Adapt AXI interfaces |
| 8.5 | Reconnect raw-data datapath |
| 8.6 | Reconnect Ethernet datapath |
| 8.7 | Adapt clocks, resets and interrupts |

**Deliverable:** A new Vivado design using XDMA instead of NWL.

## Phase 3 — Complete-system validation

<badge color="discovery">Stage 9</badge>

Test the complete Linux + FPGA system:

- PCIe enumeration
- Host-to-FPGA DMA
- FPGA-to-host DMA
- Raw-data transfers
- Ethernet packet transmission/reception
- Simultaneous operation
- Throughput and stability

<box border radius="lg" padding={3} gap={2}>
  **Overall sequence**
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **Phase 1 — C/Linux port**

    Stages 0–7
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(34,197,94,0.10)" radius="md" padding={3} align="center">
    **Phase 2 — Vivado/FPGA port**

    Stage 8
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(168,85,247,0.10)" radius="md" padding={3} align="center">
    **Phase 3 — Integration**

    Stage 9
  </box>
</box>

One nuance: we can develop and compile much of the C/Linux side before the new Vivado design is ready, but **we cannot fully validate the K7-specific DMA and Ethernet functionality until the corresponding FPGA hardware is available**.

So yes, our first major objective is to finish the C/Linux port, then tackle the Vivado port.

## ?? User

User A.T.: 20261212-20:44:20

for  Stages 0–7 , which stage will modify the source code  ?

## ?? Assistant

Assistant A.T.: 20261212-20:45:40

For Stages 0–7, **Stage 4 is where we begin modifying the actual driver implementation.** Stages 5 and 6 modify the existing K7 kernel modules.

Here is the breakdown:

| Stage | Source-code modification? | What happens |
|---|---|---|
| 0 — Baseline inspection | No | Inspect original source, directory structure and build environment. |
| 1 — DMA API extraction | No | Analyze `Dma*()` functions and all callers. |
| 2 — NWL-to-XDMA mapping | No | Determine the replacement for each NWL operation. |
| 3 — Compatibility design | Not yet | Design new headers, structures and function interfaces. |
| 4 — XDMA kernel integration | **Yes** | Modify/adapt AMD's XDMA driver and implement the compatibility layer. |
| 5 — Raw-data port | **Yes** | Modify `xrawdata0/1` where necessary. |
| 6 — Ethernet port | **Yes** | Modify `xxgbeth0/1` where necessary. |
| 7 — Build and testing | Possibly | Fix compilation, integration and runtime problems. |

## Which source files will we modify?

Our expected targets:

<box border radius="lg" padding={3} gap={3}>
  <box gap={1}>
    <badge color="warning">Stage 4</badge>
    **New/modified XDMA driver integration**
    ```text
    XDMA/linux-kernel/
        xdma/
            libxdma.c
            libxdma.h
            xdma_mod.c
            xdma_mod.h

    driver/
        k7_dma_compat/
            k7_dma_compat.c
            k7_dma_compat.h
            k7_dma_channel.c
            k7_dma_buffer.c
    ```
    <text color="secondary" size="xs">Exact AMD driver files to modify will be decided after inspecting its internal APIs.</text>
  </box>
  <divider color="subtle"/>
  <box gap={1}>
    <badge color="warning">Stage 5</badge>
    **Original raw-data modules**
    ```text
    driver/xrawdata0/sguser.c
    driver/xrawdata1/sguser.c
    ```
  </box>
  <divider color="subtle"/>
  <box gap={1}>
    <badge color="warning">Stage 6</badge>
    **Original Ethernet modules**
    ```text
    driver/xxgbeth0/
    driver/xxgbeth1/
    ```
    Including `xgadapter.c`, `xxgethernet.c` and related files, if changes are necessary.
  </box>
</box>

## My recommendation: preserve the original source

I want to maintain three separate source areas:

1. `original_k7/` — untouched original K7 source.
2. `amd_xdma/` — official AMD/Xilinx XDMA driver source.
3. `k7_xdma_port/` — our modified and newly implemented code.

This lets us compare the original and ported implementations and avoid accidentally destroying working K7 functionality.

**The important principle:** We should not start modifying `sguser.c` or `xxgbeth` before Stage 4 establishes a stable replacement API. Ideally, their changes will be relatively small because the compatibility layer will preserve the old `Dma*()` interfaces wherever their semantics permit.

## ?? User

User A.T.: 20261212-20:44:53

then ,for the stages that does not modify code , how that stage 's result will be stored  ?

## ?? Assistant

Assistant A.T.: 20261212-20:46:13

Good question. I propose that **every stage produces a persistent engineering document or artifact**, even when we haven't modified any source code.

In other words, Stages 0–3 are not just conversations or temporary analysis. They produce documentation that becomes the specification for Stages 4–7.

# Proposed project directory

I suggest maintaining a separate `docs/` directory alongside the source code.

```text
k7_xdma_port/
|
+-- original_k7/
|   +-- driver/
|
+-- amd_xdma/
|   +-- XDMA/
|
+-- ported/
|   +-- driver/
|       +-- k7_dma_compat/
|       +-- xrawdata0/
|       +-- xrawdata1/
|       +-- xxgbeth0/
|       +-- xxgbeth1/
|
+-- docs/
|   |
|   +-- stage0/
|   |   +-- source_inventory.md
|   |   +-- build_environment.md
|   |
|   +-- stage1/
|   |   +-- dma_api_inventory.md
|   |   +-- api_callers.csv
|   |   +-- dma_call_graph.md
|   |
|   +-- stage2/
|   |   +-- nwl_xdma_mapping.md
|   |   +-- dma_channel_mapping.csv
|   |
|   +-- stage3/
|   |   +-- compatibility_architecture.md
|   |   +-- api_specification.h
|   |   +-- data_structures.md
|   |
|   +-- stage4/
|   +-- stage5/
|   +-- stage6/
|   +-- stage7/
|
+-- tests/
|
+-- README.md
```

# What each stage will save

| Stage | Persistent result | Purpose |
|---|---|---|
| 0 | Source inventory + environment report | Know exactly what we have |
| 1 | DMA API inventory + call graph | Know exactly what must be replaced |
| 2 | NWL-to-XDMA mapping tables | Know how each old function will be implemented |
| 3 | Compatibility API specification | Define the interface before coding |
| 4 | Modified XDMA source + compatibility layer | Implement the new DMA backend |
| 5 | Modified raw-data driver source | Port raw-data modules |
| 6 | Modified Ethernet driver source | Port Ethernet modules |
| 7 | Build logs + test reports | Prove what works |

## Example: Stage 1 output

For example, `dma_api_inventory.md` might contain:

| Original API | Definition | Caller | DMA direction | Status |
|---|---|---|---|---|
| `DmaSendPkt()` | `xdma_base.c` | `xgadapter.c` | To be established | Pending |
| `DmaSendPages()` | `xdma_base.c` | `sguser.c` | To be established | Pending |
| `DmaFifoEmptyWait()` | `xdma_base.c` | `sguser.c` | To be established | Pending |
| `DmaMac_ReadReg()` | `xdma_base.c` | Ethernet modules | MMIO read | Pending |

The actual direction and semantics will be filled in from the implementation, not guessed.

## Example: Stage 3 output

We will create a real header file defining the compatibility API.

For illustration:

```c
#ifndef K7_DMA_COMPAT_H
#define K7_DMA_COMPAT_H

int DmaRegister(...);
int DmaUnregister(...);
int DmaSendPkt(...);
int DmaSendPages(...);
int DmaFifoEmptyWait(...);

#endif
```

The actual prototypes must match the original source and preserve the required semantics.

This header becomes the contract between the preserved K7 modules and our new XDMA backend.

---

# How I suggest we manage progress

Each stage will have four deliverables:

<box border radius="lg" padding={3} gap={2}>
  <row align="center">
    <icon name="file-text" color="success" size="lg"/>
    **1. Documentation**
  </row>
  <text color="secondary" size="sm">What we discovered, decisions and technical explanations.</text>
  <divider color="subtle"/>
  <row align="center">
    <icon name="code" color="success" size="lg"/>
    **2. Source artifacts**
  </row>
  <text color="secondary" size="sm">New or modified source files, when applicable.</text>
  <divider color="subtle"/>
  <row align="center">
    <icon name="clipboard-check" color="success" size="lg"/>
    **3. Verification report**
  </row>
  <text color="secondary" size="sm">What was checked, what passed, and what remains unverified.</text>
  <divider color="subtle"/>
  <row align="center">
    <icon name="archive" color="success" size="lg"/>
    **4. Stage snapshot**
  </row>
  <text color="secondary" size="sm">A ZIP archive containing that stage's deliverables, so we can resume or roll back later.</text>
</box>

**My recommendation:** At the end of each stage, I will produce an updated project ZIP containing the cumulative documentation and source artifacts. That way, even if we move to another conversation, you can upload the latest ZIP and continue from the exact completed milestone.

We should also maintain a `PROJECT_STATUS.md` recording:

- Current stage.
- Completed stages.
- Outstanding tasks.
- Files modified.
- Known problems.
- Next action.

This will become our project's persistent engineering record.

## ?? User

User A.T.: 20261212-20:59:58

do stage 0
