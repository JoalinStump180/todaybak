# FX3 SDK Structure Explanation

> Platform: chatgpt · Model: auto · Updated: 2026-12-20T00:41:13.715Z

## ?? User

User A.T.: 20261220-08:21:26

hi , this is the cyusb-ezusbfx3sdk 's installation dir /file structrue . is possible , can u give an very very very thorough treatment on each dir /file structure ' s role , how to use , etc   ?

## ?? Assistant

Assistant A.T.: 20261220-08:23:15

Absolutely. And I think this is worth doing properly, because the **Cypress EZ-USB FX3 SDK is much more than a collection of firmware examples**. It is an entire USB 3.0 development environment containing firmware source code, libraries, compiler toolchains, drivers, debugging utilities, configuration tools, documentation, and build infrastructure.

I have received your directory-structure file and inspected its contents.

One important distinction: we should study this from two perspectives:

1. **Directory/file-system perspective:** What is each directory, subdirectory, file, executable, library, and configuration file intended to do?
2. **FX3 firmware-development perspective:** How do the components work together when developing, compiling, downloading, debugging, and running firmware on a CYUSB301x (EZ-USB FX3) device?

I will cover both. I will also distinguish between:
- What your actual installation inventory confirms.
- What the component is generally intended to do.
- How you would practically use it.
- What you should avoid modifying or deleting.

## 1. First, understanding your actual installation

Your inventory identifies this installation:

<box border radius="lg" padding={3} gap={2}>
  **Cypress EZ-USB FX3 SDK**

  <title size="xl" color="default" tabularNums>1.3</title>
  <text color="secondary" size="xs">Installation directory</text>
  `C:\Program Files (x86)\Cypress\EZ-USB FX3 SDK\1.3`
  <divider color="subtle"/>
  <grid columns={2} gap={3}>
    <grid-item>
      <title size="2xl" tabularNums>10,479</title>
      <caption>Inventory entries</caption>
    </grid-item>
    <grid-item>
      <title size="2xl" tabularNums>9,231</title>
      <caption>Files</caption>
    </grid-item>
    <grid-item>
      <title size="2xl" tabularNums>1,248</title>
      <caption>Directories</caption>
    </grid-item>
    <grid-item>
      <title size="2xl" tabularNums>~1.13 GB</title>
      <caption>Reported installation size</caption>
    </grid-item>
  </grid>
  <badge color="success">Actual inventory inspected</badge>
</box>

Your SDK's principal directories are:

| Directory | Primary responsibility |
|---|---|
| `ARM GCC` | ARM compiler and toolchain |
| `Eclipse` | Integrated development environment |
| `application` | FX3 application-development resources |
| `bin` | Executable utilities and supporting tools |
| `boot_lib` | Boot-related libraries |
| `doc` | Documentation |
| `driver` | Host-side USB drivers |
| `firmware` | Firmware projects and source code |
| `fw_build` | Firmware build-related resources |
| `fw_lib` | FX3 firmware libraries |
| `GPIFII Designer` | GPIF II configuration/design tool |
| `icons` | Application icon resources |
| `JTAG` | JTAG-related resources |
| `library` | Supporting development libraries |
| `license` | Software license information |
| `util` | Supporting utilities |

There are also five files directly under the `1.3` directory:

- `FX3ReleaseNotes.pdf`
- `GettingStartedWithFX3SDK.pdf`
- `UsbSuiteReleaseNotes.pdf`
- `unins000.exe`
- `unins000.dat`

These are particularly important starting points.

## 2. The overall architecture: how the SDK is organized

Before examining individual directories, it helps to understand the relationship between the components.

<AsyncImage query="Cypress EZ USB FX3 development kit CYUSB3014 development board" aspectRatio="16:9" width="100%" maxHeight={190} fit="contain"/>

The FX3 is a programmable USB 3.0 peripheral controller. It combines an ARM9 processor, USB 3.0 connectivity, configurable GPIF II parallel interface, DMA infrastructure, and several serial interfaces.

The SDK provides the software needed to develop applications around these hardware capabilities.

Here is the conceptual development flow:

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **1. Firmware source code**

    `firmware/`

    <caption>Application logic, USB configuration, DMA, GPIF, peripheral control</caption>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **2. Development environment**

    `Eclipse/` + `ARM GCC/`

    <caption>C/C++ compilation, assembly, linking and debugging</caption>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **3. Firmware libraries and build infrastructure**

    `fw_lib/` + `fw_build/`

    <caption>FX3 APIs, compiled libraries, startup code, linker configuration</caption>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **4. Firmware conversion**

    `util/elf2img/`

    <caption>Convert the linked firmware ELF into a downloadable image</caption>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(34,197,94,0.09)" radius="md" padding={3} align="center">
    **5. FX3 hardware**

    CYUSB301x device

    <caption>Execute firmware, enumerate USB, transfer data, communicate with external hardware</caption>
  </box>
  <divider color="subtle"/>
  <box background="surface-secondary" radius="md" padding={3}>
    **Host-side development and testing**

    `driver/` + `application/` + `library/`

    These provide the Windows-side driver, USB test applications, and APIs that communicate with your FX3 device.
  </box>
  <box background="surface-secondary" radius="md" padding={3}>
    **Hardware interface design**

    `GPIFII Designer/`

    Used to design GPIF II state machines and generate configuration code for firmware integration.
  </box>
</box>

This is a conceptual flow, not a requirement that every project must use every component.

The official Infineon documentation identifies the principal SDK components as FX3 firmware, ARM GCC, Eclipse, USB Suite, and GPIF II Designer. <Cite refs={["turn485063search34","turn485063search35","turn485063search0"]}/>

---

# 3. Detailed examination of every principal directory

## 3.1 `ARM GCC` — ARM compiler and toolchain

<badge color="success">Essential for firmware compilation</badge>

<text color="secondary" size="xs">Path: `1.3\ARM GCC\`</text>

This directory contains the GNU toolchain used to generate executable machine code for the ARM processor inside FX3.

Your inventory shows these subdirectories:

```text
ARM GCC/
│
├── arm-none-eabi/
├── bin/
├── i686-mingw32/
├── lib/
├── libexec/
├── resources/
└── share/
```

Let's understand each one.

**A. `bin/`**

Contains executable development tools.

Typical ARM GNU toolchain commands include:

| Tool | Purpose |
|---|---|
| `arm-none-eabi-gcc` | Compile C source |
| `arm-none-eabi-g++` | Compile C++ source |
| `arm-none-eabi-as` | Assemble ARM assembly |
| `arm-none-eabi-ld` | Link object files |
| `arm-none-eabi-ar` | Create static libraries |
| `arm-none-eabi-objcopy` | Convert object/executable formats |
| `arm-none-eabi-objdump` | Disassemble and inspect binaries |
| `arm-none-eabi-nm` | Inspect symbols |
| `arm-none-eabi-size` | Inspect program section sizes |
| `arm-none-eabi-gdb` | Debug ARM firmware |

These are examples of the standard GNU ARM toolchain utilities; your inventory does not independently confirm every executable filename.

**How they work together:**

Suppose you have:

```c
#include "cyu3system.h"

int main(void)
{
    return 0;
}
```

The compiler translates the C source into an object file:

```text
main.c
   |
   v
main.o
```

The linker combines object files with the required FX3 libraries:

```text
main.o
cyfx3_startup.o
FX3 libraries
       |
       v
   firmware.elf
```

The ELF executable can then be converted into a format suitable for FX3 programming.

**B. `arm-none-eabi/`**

Contains the ARM target-specific development environment, including target headers, libraries, and supporting resources.

The name is important:

- `arm`: ARM processor architecture.
- `none`: no conventional operating-system target.
- `eabi`: Embedded Application Binary Interface.

In other words, this toolchain generates bare-metal embedded firmware rather than ordinary Windows applications.

**C. `lib/`**

Contains compiler-support libraries and related development resources.

For example, GCC may need runtime routines for arithmetic, memory operations, and compiler-generated operations.

**D. `libexec/`**

Contains internal helper executables used by the toolchain.

These generally should not be invoked manually.

**E. `share/`**

Contains shared toolchain resources, documentation, configuration data, and related files.

**F. `resources/` and `i686-mingw32/`**

These are supporting resources and host-platform-related components.

The precise responsibility of individual files requires examining their actual names and contents.

**Practical usage**

When developing FX3 firmware, Eclipse invokes the compiler and linker in this directory.

You generally do not need to run the compiler manually. However, understanding this directory becomes useful when:

- Diagnosing compiler errors.
- Diagnosing linker errors.
- Checking which GCC version is being used.
- Building firmware from Windows command prompt.
- Setting up automated builds.
- Investigating compiler and ABI compatibility.

---

## 3.2 `Eclipse` — Integrated Development Environment

<badge color="success">Primary firmware development environment</badge>

<text color="secondary" size="xs">Path: `1.3\Eclipse\`</text>

<AsyncImage query="Cypress EZ USB FX3 Eclipse IDE firmware development project workspace screenshot" aspectRatio="16:9" width="100%" maxHeight={180} fit="contain"/>

Your installation contains:

```text
Eclipse/
│
├── configuration/
├── dropins/
├── features/
├── jre/
├── p2/
├── plugins/
├── predefined configurations/
├── readme/
├── resources/
└── templates/
```

This is the Eclipse IDE installation itself, not your FX3 application source code.

**A. `configuration/`**

Stores Eclipse installation and runtime configuration.

It can include:

- Eclipse startup configuration.
- Installed feature information.
- Plugin configuration.
- Runtime settings.

**B. `dropins/`**

Provides a mechanism for installing additional Eclipse plugins without modifying the original installation package.

**C. `features/`**

Contains installed Eclipse features.

An Eclipse feature is a packaged collection of plugins that implements a larger functionality.

**D. `jre/`**

Contains the Java Runtime Environment used by Eclipse.

Eclipse is Java-based, even though the firmware you develop is primarily C/C++.

**E. `p2/`**

Eclipse provisioning platform resources.

It supports installation, management, and updating of Eclipse features and plugins.

**F. `plugins/`**

One of the most important directories in the Eclipse installation.

Contains the actual plugin components that provide IDE capabilities.

For FX3 development, these include the relevant GNU ARM development integration and other Eclipse functionality.

**G. `predefined configurations/`**

Contains predefined Eclipse configuration resources.

**H. `readme/`**

Installation and software information.

**I. `resources/`**

Additional Eclipse resources.

**J. `templates/`**

Templates used by the IDE and its associated functionality.

### How do you actually use Eclipse?

Your typical workflow is:

1. Launch the Cypress/EZ-USB Eclipse environment.
2. Select a workspace.
3. Import an existing FX3 example project.
4. Inspect the `.project` and `.cproject` files.
5. Modify the C/C++ source code.
6. Configure build settings if necessary.
7. Build the project.
8. Examine compiler and linker output.
9. Generate the firmware image.
10. Download and test the firmware on FX3.

An important point: Eclipse is the development environment, while ARM GCC is the actual compiler toolchain.

They are related but are not the same thing.

---

## 3.3 `firmware` — The most important directory for FX3 firmware engineers

<badge color="success">Primary source-code directory</badge>

<text color="secondary" size="xs">Path: `1.3\firmware\`</text>

This is where I would recommend spending the greatest amount of study time.

Your actual installation contains these major subdirectories:

```text
firmware/
│
├── basic_examples/
├── boot_fw/
├── common/
├── cx3_examples/
├── dma_examples/
├── fx2g2_examples/
├── gpif_examples/
├── hid_examples/
├── lpp_source/
├── msc_examples/
├── serialif_examples/
├── slavefifo_examples/
├── storage_examples/
├── u3p_firmware/
├── uac_examples/
└── uvc_examples/
```

Let's go through them individually.

### A. `basic_examples/`

Contains fundamental FX3 firmware application examples.

Your inventory includes projects such as:

| Project | What it demonstrates |
|---|---|
| `cyfx_rtos_example` | RTOS-related firmware structure |
| `cyfxbulklpauto`* | USB bulk loopback |
| `cyfxbulklpauto_cpp` | C++ bulk loopback |
| `cyfxbulklpautoenum` | USB enumeration and bulk loopback |
| `cyfxbulklpotg` | USB OTG functionality |
| `cyfxbulksrcsink` | USB bulk data source/sink |
| `cyfxflashprog` | Flash programming |
| `cyfxgpiftousb` | GPIF-to-USB data transfer |
| `cyfxisolpauto` | Isochronous loopback |
| `cyfxisolpmaninout` | Manually managed isochronous transfers |
| `cyfxisosrc` | Isochronous data source |
| `cyfxisosrcsink` | Isochronous source/sink |
| `cyfxlowpowertest` | Low-power behavior |
| `cyfxusbdebug` | USB debugging-related example |
| `cyfxusbhost` | USB host functionality |
| `cyfxusbotg` | USB OTG functionality |

*The inventory contains some bulk-loopback projects under multiple example categories. The exact project contents should be checked before assuming two similarly named projects are identical.

**Why are these examples important?**

They show how to implement real FX3 functions using the firmware API.

For example, a bulk loopback application demonstrates a basic data path:

<box border radius="lg" padding={3} gap={2}>
  **USB bulk loopback**
  <row align="center" justify="center" gap={2}>
    <box flex="1" background="surface-secondary" radius="md" padding={2} align="center">
      **USB host**

      <caption>PC sends data</caption>
    </box>
    <icon name="arrow-right" color="secondary"/>
    <box flex="1" background="surface-secondary" radius="md" padding={2} align="center">
      **FX3 USB OUT**

      <caption>Receives data</caption>
    </box>
  </row>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={2} align="center">
    **DMA buffers / data path**
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <row align="center" justify="center" gap={2}>
    <box flex="1" background="surface-secondary" radius="md" padding={2} align="center">
      **FX3 USB IN**

      <caption>Returns data</caption>
    </box>
    <icon name="arrow-right" color="secondary"/>
    <box flex="1" background="surface-secondary" radius="md" padding={2} align="center">
      **USB host**

      <caption>Receives returned data</caption>
    </box>
  </row>
</box>

This is a particularly useful starting point for understanding:

- USB endpoints.
- USB descriptors.
- DMA channels.
- DMA buffers.
- USB callbacks.
- Endpoint configuration.
- Data transfer synchronization.

### B. `boot_fw/`

Contains boot-firmware-related source code and examples.

Your inventory shows:

```text
boot_fw/
│
├── build/
├── gpiftousb/
├── include/
├── ledblink/
├── lib/
└── src/
```

This is distinct from the ordinary full FX3 firmware framework.

The boot firmware framework is intended for applications that use the FX3 boot-library functionality.

Examples include small applications that need to execute in a boot-oriented environment.

Subdirectories:

- `build/`: boot firmware build-related resources.
- `gpiftousb/`: GPIF-to-USB boot-firmware example.
- `include/`: boot firmware header files.
- `ledblink/`: LED blink example.
- `lib/`: supporting libraries.
- `src/`: boot firmware source code.

The corresponding versioned boot libraries are found in `boot_lib/`.

### C. `common/`

Contains common firmware build and configuration resources.

Your inventory includes:

```text
common/
└── fx3_fw/
```

The FX3 firmware build framework uses shared resources to avoid duplicating common build configurations across examples.

The precise role of individual scripts should be established by examining their contents.

### D. `cx3_examples/`

Contains CX3-specific examples.

CX3 is closely related to FX3 but adds a MIPI CSI-2 interface for image-sensor applications.

Your inventory contains:

```text
cx3_examples/
├── cyc​x3_rgb16_as0260/
├── cycx3_rgb24_as0260/
├── cycx3_uvc_as0260/
└── cycx3_uvc_ov5640/
```

These examples demonstrate camera/image-sensor integration and video streaming.

Examples include:

- RGB16 and RGB24 image data.
- MIPI CSI-2 sensor integration.
- USB Video Class implementations.
- Sensor-specific configurations.

If your hardware is a standard FX3 board rather than a CX3 camera controller, these examples are not necessarily directly applicable.

### E. `dma_examples/`

<badge color="success">Very important for high-speed data acquisition</badge>

DMA means **Direct Memory Access**.

FX3 DMA allows data to move between hardware blocks and memory without requiring the ARM processor to manually copy every byte.

Your inventory includes:

```text
dma_examples/
├── cyfxbulklpauto/
├── cyfxbulklpautomanytoone/
├── cyfxbulklpautoonetomany/
├── cyfxbulklpautosig/
├── cyfxbulklplowlevel/
├── cyfxbulklpman_addition/
├── cyfxbulklpman_removal/
├── cyfxbulklpmandcache/
├── cyfxbulklpmaninout/
├── cyfxbulklpmanmanytoone/
├── cyfxbulklpmanonetomany/
├── cyfxbulklpmanual/
└── cyfxbulklpmulticast/
```

These projects explore different DMA configurations and data-transfer arrangements.

Here are the concepts:

| Concept | Explanation |
|---|---|
| Automatic DMA | FX3 manages buffer movement and channel operation automatically |
| Manual DMA | Firmware explicitly manages DMA buffer acquisition and forwarding |
| Many-to-one | Multiple producers feed one consumer |
| One-to-many | One producer feeds multiple consumers |
| Multicast | Data is distributed to multiple destinations |
| Low-level DMA | More direct control over DMA operations |
| Buffer addition/removal | Demonstrates buffer-management operations |
| Cache-related example | Examines data-cache considerations in DMA operation |

**Why should you care about this directory?**

Suppose an FPGA is sending continuous data to FX3 over GPIF II.

You want the FX3 to forward this data to a computer over USB 3.0.

A typical architecture is:

```text
FPGA
  |
  | GPIF II
  v
FX3 GPIF interface
  |
  v
DMA buffers
  |
  v
USB endpoint
  |
  v
USB 3.0 host PC
```

DMA is central to this architecture.

Without understanding the DMA model, it is difficult to design reliable, high-throughput streaming firmware.

### F. `fx2g2_examples/`

Contains examples associated with FX2G2-related devices or compatibility-oriented development.

Your inventory shows:

```text
fx2g2_examples/
└── cyfx2_uvcdemo/
```

Do not assume that this project is a general-purpose FX3 firmware template. Check its device-specific requirements before using it.

### G. `gpif_examples/`

<badge color="success">Very important for FPGA and external parallel interfaces</badge>

GPIF stands for General Programmable Interface.

GPIF II is the programmable parallel interface used to communicate with external hardware.

Your installation includes:

```text
gpif_examples/
├── cyfxgpiftostorage/
└── cyfxsrammaster/
    └── srammaster.cydsn/
```

The examples demonstrate GPIF-based communication with external hardware.

Typical applications include:

- FPGA-to-FX3 data transfer.
- External SRAM communication.
- Storage-oriented interfaces.
- Custom parallel data protocols.

This directory should be studied together with `GPIFII Designer/`.

The `.cydsn` extension identifies a GPIF II Designer project in this context. It is not an ordinary C source file.

### H. `hid_examples/`

Contains Human Interface Device examples.

Your installation contains:

```text
hid_examples/
└── cyfx3_hid/
```

HID is the USB device class commonly used for devices such as keyboards, mice, and custom human-interface controllers.

It demonstrates how FX3 can expose a USB HID interface.

### I. `lpp_source/`

LPP means Low Performance Peripherals.

FX3 includes several peripheral interfaces, such as:

- UART.
- SPI.
- I2C.
- I2S.
- GPIO.

Your inventory shows source files associated with these interfaces, including:

```text
cyu3gpio.c
cyu3gpiocomplex.c
cyu3i2c.c
cyu3i2s.c
cyu3spi.c
cyu3uart.c
```

These are peripheral implementation/source resources.

This directory is particularly useful when studying the implementation of peripheral drivers rather than simply calling their APIs.

**Important:** Treat these SDK source files as reference material. Do not modify the original versions as your first approach. Copy the relevant project into your own development workspace.

### J. `msc_examples/`

MSC means Mass Storage Class.

Your installation includes:

```text
msc_examples/
├── cyfx3s_msc/
├── cyfx3s_raid0/
└── cyfxmscdemo/
```

These projects demonstrate USB mass-storage-related functionality.

For example, an FX3 device can expose storage to a computer as a USB mass-storage device.

### K. `serialif_examples/`

Contains serial-interface examples.

Your inventory includes:

```text
serialif_examples/
├── cyfxgpioapp/
├── cyfxgpiocomplexapp/
├── cyfxuartlpdmamode/
├── cyfxuartlpregmode/
├── cyfxusbi2cdmamode/
├── cyfxusbi2cregmode/
├── cyfxusbi2sdmamode/
├── cyfxusbspidmamode/
├── cyfxusbspigpiomode/
├── cyfxusbspiregmode/
└── cyfxusbuart/
```

These examples are especially useful for learning the FX3 peripheral interfaces.

| Interface | Function |
|---|---|
| GPIO | General-purpose digital input/output |
| UART | Asynchronous serial communication |
| SPI | Synchronous serial communication |
| I2C | Two-wire serial communication |
| I2S | Digital audio interface |

The `dma` and `reg` naming differences generally distinguish DMA-based and register-based peripheral transfer approaches in the respective examples.

### L. `slavefifo_examples/`

<badge color="success">Essential for many FPGA/FX3 designs</badge>

This directory contains Slave FIFO examples:

```text
slavefifo_examples/
├── slfifoasync/
├── slfifoasync5bit/
├── slfifosync/
│   └── GPIFII_Designer_sync_SlaveFIFO.cydsn/
└── slfifosync5bit/
```

Slave FIFO mode is widely used when connecting FX3 to an FPGA.

The external FPGA acts as the bus master and communicates with the FX3 through the GPIF II interface.

The examples explore synchronous and asynchronous FIFO implementations, including different addressing configurations.

### M. `storage_examples/`

Contains storage-related firmware examples:

```text
storage_examples/
├── cyfx3_pmmc/
├── cyfx3s_fatfs/
└── cyfx3s_sdiouart/
```

These examples relate to storage integration, file-system support, and SDIO peripheral access.

### N. `u3p_firmware/`

This directory is particularly important to understand.

Your inventory shows:

```text
u3p_firmware/
├── inc/
└── lib/
    ├── fx3_debug/
    ├── fx3_profile_debug/
    ├── fx3_profile_release/
    └── fx3_release/
```

It contains firmware library resources used by the SDK's firmware build framework, including older/legacy build arrangements.

The four library variants have different purposes:

- `fx3_debug`: debugging-oriented build.
- `fx3_release`: optimized release build.
- `fx3_profile_debug`: profiling-oriented debug build.
- `fx3_profile_release`: profiling-oriented release build.

This is an important distinction because you also have a separate `fw_lib/` directory.

Do not confuse the two. Different project configurations can reference different library locations.

### O. `uac_examples/`

UAC means USB Audio Class.

Your installation contains:

```text
uac_examples/
└── cyfxuac/
```

Demonstrates USB audio functionality.

### P. `uvc_examples/`

UVC means USB Video Class.

Your installation contains:

```text
uvc_examples/
├── cyfxuvcinmem/
└── cyfxuvcinmem_bulk/
```

These projects demonstrate USB video streaming using FX3.

They are useful for understanding:

- USB video descriptors.
- Video streaming endpoints.
- Isochronous versus bulk video transport.
- Frame and buffer management.
- USB video host compatibility.

---

## 3.4 `fw_lib` — FX3 firmware libraries

<badge color="success">Essential for compiling firmware</badge>

<text color="secondary" size="xs">Path: `1.3\fw_lib\`</text>

This is one of the most important directories in the entire installation.

The SDK provides APIs so that application developers do not need to implement every hardware function themselves.

For example, rather than implementing USB enumeration entirely from scratch, your firmware can use the supplied FX3 firmware API.

Your inventory contains these versions:

```text
fw_lib/
│
├── 1_2_1/
├── 1_2_2/
├── 1_2_3/
├── 1_3_0/
├── 1_3_1/
├── 1_3_3/
├── 1_3_4/
└── 1_3_5/
```

Notice something important:

**Your installation contains multiple firmware-library versions, including 1.3.5, even though the parent installation directory is named `1.3`.**

This is not necessarily an error.

It means you must pay attention to the library version actually selected by your firmware project.

Each version generally contains:

```text
1_3_5/
│
├── fx3_debug/
├── fx3_release/
├── fx3_profile_debug/
├── fx3_profile_release/
└── inc/
```

**A. `inc/`**

Contains header files.

For example, the FX3 API headers define functions, data structures, enumerations, constants, and interfaces.

Examples of important API header names include:

- `cyu3system.h`
- `cyu3usb.h`
- `cyu3dma.h`
- `cyu3gpif.h`
- `cyu3gpio.h`
- `cyu3uart.h`
- `cyu3spi.h`
- `cyu3i2c.h`

These are examples of the FX3 API header family; verify the precise filenames against the actual version directory.

Consider:

```c
#include "cyu3usb.h"
#include "cyu3dma.h"
#include "cyu3gpif.h"
```

These headers allow your application to call the corresponding FX3 firmware APIs.

**B. `fx3_debug/`**

Contains debug-build firmware libraries.

Typically used when developing and troubleshooting firmware.

**C. `fx3_release/`**

Contains release-build firmware libraries.

Typically used for the production-oriented firmware build.

**D. `fx3_profile_debug/`**

Contains profiling-enabled debug libraries.

**E. `fx3_profile_release/`**

Contains profiling-enabled release libraries.

The important practical concept is that the application source code is compiled against headers, then linked with the corresponding precompiled library files.

<box border radius="lg" padding={3} gap={2}>
  **How the firmware library works**
  <box background="surface-secondary" radius="md" padding={2}>
    `main.c`

    <caption>Your application source</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={2}>
    `inc/*.h`

    <caption>API declarations and data structures</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={2}>
    `fx3_debug/*.a` or `fx3_release/*.a`

    <caption>Precompiled implementation libraries</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(34,197,94,0.09)" radius="md" padding={2}>
    **Linked firmware ELF**
  </box>
</box>

The library version and configuration selected in your Eclipse project are important. A header/library mismatch can cause compilation or linking problems.

The official SDK structure documentation describes the versioned firmware libraries, headers, debug and release arrangements. <Cite refs={["turn485063search34","turn485063search2","turn485063search3"]}/>

---

## 3.5 `boot_lib` — FX3 boot libraries

<text color="secondary" size="xs">Path: `1.3\boot_lib\`</text>

Your installation includes:

```text
boot_lib/
├── 1_2_1/
├── 1_2_2/
├── 1_2_3/
├── 1_3_0/
├── 1_3_1/
├── 1_3_3/
├── 1_3_4/
└── 1_3_5/
```

Each version contains:

```text
1_3_5/
├── include/
└── lib/
```

The difference between `fw_lib` and `boot_lib` is fundamental.

| `fw_lib` | `boot_lib` |
|---|---|
| Full FX3 firmware framework | Boot firmware framework |
| Richer firmware API environment | More restricted boot-oriented environment |
| Used for normal application firmware | Used for boot-related applications |
| USB, DMA, GPIF and peripheral APIs | Boot-oriented USB and peripheral functionality |

For ordinary USB data-acquisition firmware, you would normally start by examining `fw_lib`.

For specialized boot firmware, examine `boot_lib`.

---

## 3.6 `fw_build` — Firmware build infrastructure

<badge color="success">Important for understanding compilation and linking</badge>

<text color="secondary" size="xs">Path: `1.3\fw_build\`</text>

Your actual structure:

```text
fw_build/
│
├── boot_fw/
│
└── fx3_fw/
```

This directory provides shared resources used when building firmware.

### A. `boot_fw/`

Contains boot firmware build infrastructure.

### B. `fx3_fw/`

Contains the build infrastructure for normal FX3 firmware.

Your inventory identifies files including:

| File | General responsibility |
|---|---|
| `fx3.ld` | Linker memory-layout configuration |
| `fx3_256k.ld` | Linker configuration for a specific memory configuration |
| `fx3_512k.ld` | Linker configuration for a specific memory configuration |
| `cyfx3.scat` | Scatter-loading configuration |
| `cyfx_gcc_startup.S` | GCC startup assembly |
| `cyfx_startup.S` | Startup assembly |
| `cyfxcppsyscall.cpp` | C++ runtime support |
| `cyfxtx.c` | ThreadX-related integration source |
| `cyfxtx.cpp` | C++ counterpart |
| `fx3_armgcc_config.mak` | ARM GCC build configuration |
| `fx3_armg++_config.mak` | ARM G++ build configuration |
| `fx3_armrvds_config.mak` | ARM RVDS toolchain configuration |
| `fx3_build_config.mak` | Shared build configuration |
| `cx3_build_config.mak` | CX3-specific build configuration |
| `fx3_def.xml` | Build/configuration definition resource |
| `fx3cpp.ld` | C++ linker configuration |

These names are taken from your inventory; the exact behavior of each script is determined by its contents and how the project invokes it.

### What is a linker script?

This is a particularly important concept in embedded development.

The compiler creates object files, but the linker must decide where the resulting program sections reside in the target's memory.

For example:

```text
.text       Program code
.rodata     Constant data
.data       Initialized variables
.bss        Zero-initialized variables
.stack      Stack memory
.heap       Heap memory
```

The linker configuration defines memory regions and placement rules.

If the memory configuration is wrong, firmware may fail to link, load, or execute correctly.

### Why does `fw_build` matter?

You may encounter problems such as:

```text
undefined reference to ...
region RAM overflowed
section will not fit in region
cannot find linker script
```

These can involve the linker scripts, build configuration, library paths, or toolchain.

That is why `fw_build` is worth understanding rather than treating it as an obscure collection of makefiles.

---

## 3.7 `GPIFII Designer` — GPIF II hardware-interface design environment

<badge color="success">Essential when using GPIF II</badge>

<text color="secondary" size="xs">Path: `1.3\GPIFII Designer\`</text>

<AsyncImage query="Cypress GPIF II Designer state machine graphical interface screenshot" aspectRatio="16:9" width="100%" maxHeight={190} fit="contain"/>

This is a separate graphical development application included with the FX3 SDK.

Its purpose is to design the GPIF II interface, including its state machine, timing behavior, control signals, and data-transfer conditions.

Your actual installation contains:

```text
GPIFII Designer/
│
├── bin/
├── config/
├── documentation/
├── dtd/
├── inputs/
│   ├── constraintmap/
│   ├── outputtemplates/
│   └── registermaps/
├── library/
│   ├── async_admux.cydsn/
│   ├── async_slave_fifo_2bit.cydsn/
│   ├── async_slave_fifo_5bit.cydsn/
│   ├── async_sram.cydsn/
│   ├── sync_admux.cydsn/
│   ├── sync_slave_fifo_2bit.cydsn/
│   └── sync_slave_fifo_5bit.cydsn/
├── templates/
│   └── prjtemplates/
├── topics/
└── ...
```

Let's examine these.

**A. `bin/`**

Contains the executable application and its supporting DLLs.

Your inventory specifically identifies:

| File | Responsibility |
|---|---|
| `cygraphicaltool.exe` | Main graphical GPIF II Designer application |
| `cyconsoletool.exe` | Console-oriented tool |
| `cygpif2.dll` | GPIF II functionality |
| `cygpif2codegenerator.dll` | Code-generation functionality |
| `cygpif2timingmodel.dll` | Timing-model functionality |
| `cygpif2views.dll` | Graphical view functionality |
| `cyprjmgmt.dll` | Project management functionality |
| `cyframework.dll` | Supporting application framework |
| `cycommonlibrary.dll` | Common application functionality |
| `cyuiframework.dll` | User-interface framework |

For practical purposes, the main executable to look for is:

```text
GPIFII Designer\bin\cygraphicaltool.exe
```

**B. `config/`**

Contains application configuration resources.

**C. `documentation/`**

Contains GPIF II Designer documentation.

Your inventory includes:

- `gpif2_designer_quick_start_guide.pdf`
- `gpif2_designer_userguide.pdf`
- `gpif2designer.chm`
- `gpif2_designer_release_notes.pdf`

These are among the best resources for understanding this application.

**D. `dtd/`**

Contains document type definition resources used for structured XML-related data.

**E. `inputs/`**

Contains input resources used by the designer and its code-generation functionality.

- `constraintmap/`: constraint mapping resources.
- `outputtemplates/`: output-generation templates.
- `registermaps/`: register-map resources.

**F. `library/`**

This is particularly interesting.

It contains predefined GPIF II interface designs.

For example:

```text
sync_slave_fifo_5bit.cydsn/
```

represents a predefined synchronous Slave FIFO design.

The supplied designs can be opened and studied, and in suitable cases customized for your hardware.

**G. `templates/`**

Contains project templates.

**H. `topics/`**

Contains help/documentation topic resources.

### How do you use GPIF II Designer?

Suppose your FPGA sends data to FX3.

You need to define:

1. The GPIF II interface signals.
2. Input/output signal directions.
3. Clocking requirements.
4. State-machine states.
5. State transitions.
6. Read and write conditions.
7. FIFO control signals.
8. Timing constraints.

GPIF II Designer lets you define and simulate the interface state machine.

It then generates configuration information in the form of C code/header resources that can be incorporated into the FX3 firmware.

Conceptually:

<box border radius="lg" padding={3} gap={2}>
  **GPIF II development workflow**
  <box background="surface-secondary" radius="md" padding={3}>
    **1. Define external interface**

    FPGA, SRAM, FIFO or another parallel device
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3}>
    **2. Design GPIF II state machine**

    GPIF II Designer
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3}>
    **3. Simulate and validate timing**

    State transitions and interface timing
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3}>
    **4. Generate configuration source**

    C/header resources
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(34,197,94,0.09)" radius="md" padding={3}>
    **5. Integrate with FX3 firmware**

    GPIF configuration API and DMA setup
  </box>
</box>

This is not merely a diagram editor. It is a hardware-interface development tool.

The official GPIF II Designer guide explains its state-machine simulation and C-header generation functionality. <Cite refs={["turn485063search36","turn485063search34"]}/>

---

## 3.8 `application` — Windows host-side applications

<badge color="success">Essential for testing and host communication</badge>

<text color="secondary" size="xs">Path: `1.3\application\`</text>

This directory is particularly important because FX3 development involves two different software environments:

- Firmware running on the FX3 device.
- Host applications running on your Windows PC.

Your installation contains:

```text
application/
│
├── c_sharp/
│   ├── bulkloop/
│   ├── controlcenter/
│   └── streamer/
│
└── cpp/
    ├── bulkloop/
    ├── fwdownload_fx2/
    ├── fwdownload_fx3/
    └── streamer/
```

### A. `c_sharp/`

Contains C# host application examples.

**`bulkloop/`**

Demonstrates USB bulk transfers through the C# API.

**`controlcenter/`**

Contains the Control Center application source/resources.

Control Center is a GUI utility for communicating with USB devices.

Common tasks include:

- Detecting connected devices.
- Examining USB device information.
- Selecting endpoints.
- Sending USB control requests.
- Reading and writing endpoint data.
- Downloading firmware to FX3.

**`streamer/`**

Demonstrates streaming USB data using the host API.

### B. `cpp/`

Contains C++ host application examples.

**`bulkloop/`**

C++ bulk-transfer testing application.

**`fwdownload_fx2/`**

Host-side firmware-download-related resources for FX2 devices.

**`fwdownload_fx3/`**

Host-side firmware-download-related resources for FX3 devices.

**`streamer/`**

C++ USB streaming application.

### Why is this directory important?

Consider an FX3 firmware project that receives data from an FPGA and transfers it to the PC.

Your host-side application must:

1. Discover the FX3 USB device.
2. Open the device.
3. Select the appropriate USB interface and endpoint.
4. Submit read requests.
5. Retrieve incoming data.
6. Verify the received payload.

Your firmware and your Windows application must agree on the USB interface and endpoint configuration.

That is why `application` is not simply an optional collection of examples.

It provides practical reference implementations for the PC side of the USB communication system.

---

## 3.9 `library` — Host-side USB API libraries

<text color="secondary" size="xs">Path: `1.3\library\`</text>

Do not confuse this with `fw_lib`.

This directory contains host-side libraries used by applications running on Windows.

Your inventory shows:

```text
library/
│
├── c_sharp/
│   └── lib/
│
└── cpp/
    ├── inc/
    └── lib/
        ├── x64/
        └── x86/
```

### A. `c_sharp/`

Contains the C# USB API library resources.

This is used when writing .NET applications that communicate with supported Cypress USB devices.

### B. `cpp/inc/`

Contains C/C++ header files.

These define the interfaces used by C++ applications.

### C. `cpp/lib/`

Contains compiled libraries.

The two architecture-specific subdirectories are:

- `x86/`: 32-bit application libraries.
- `x64/`: 64-bit application libraries.

Your installation also includes API documentation:

| Document | Purpose |
|---|---|
| `CyAPI.pdf` | C++ USB API documentation |
| `CyAPI.chm` | C++ API help |
| `CyUSB.NET.pdf` | .NET USB API documentation |
| `CyUSB.NET.chm` | .NET API help |

### How do you use it?

Suppose you want to write your own Windows application in C++.

Instead of implementing all USB host communication from scratch, you can use the supplied Cypress USB API.

Conceptually:

```cpp
#include "CyAPI.h"
```

Then your application can use the API to enumerate devices, open endpoints, and perform USB transfers.

The precise API calls depend on the installed API version and device configuration.

**Important distinction:**

| Directory | Where the software runs |
|---|---|
| `fw_lib` | FX3 embedded device |
| `library` | Windows host PC |
| `firmware` | Source code for FX3 |
| `application` | Source code for Windows host applications |

This distinction is fundamental to understanding the entire SDK.

---

## 3.10 `driver` — Windows USB driver package

<badge color="success">Required for the Windows USB development workflow</badge>

<text color="secondary" size="xs">Path: `1.3\driver\`</text>

Your installation contains:

```text
driver/
│
├── bin/
│   ├── Win10/
│   │   ├── x64/
│   │   └── x86/
│   ├── Win11/
│   │   └── x64/
│   ├── Win8.1/
│   ├── win7/
│   ├── win8/
│   ├── vista/
│   └── wxp/
│
└── inc/
```

This directory contains host-side USB driver resources.

### A. `bin/`

Contains platform-specific driver packages.

The SDK installation includes packages for multiple Windows versions and processor architectures.

### B. `inc/`

Contains driver-related header definitions.

Your inventory identifies:

```text
cyioctl.h
```

This is a header containing IOCTL-related definitions for the Windows driver interface.

Your inventory also identifies:

```text
CyUSB.pdf
CyUSB.chm
```

These document the host driver/API functionality.

### How does the driver fit into the system?

The Windows USB stack detects a USB device and loads an appropriate driver.

The host application communicates through the installed driver/API layer.

Conceptually:

```text
Your Windows application
         |
         v
CyAPI / CyUSB.NET
         |
         v
Cypress USB driver
         |
         v
Windows USB subsystem
         |
         v
USB 3.0 connection
         |
         v
FX3 device
```

**Important:** Having the driver files in the SDK directory does not prove that the driver is currently installed or bound to your FX3 device. That must be checked separately in Windows Device Manager.

---

## 3.11 `util` — Firmware development utilities

<badge color="success">Important for firmware conversion and programming</badge>

<text color="secondary" size="xs">Path: `1.3\util\`</text>

Your inventory shows:

```text
util/
│
├── cyfwprog/
├── cyfwstorprog/
├── elf2img/
└── resources/
```

### A. `cyfwprog/`

Your inventory identifies:

```text
cyfwprog.exe
CyBootProgrammer.img
readme.txt
```

This is a firmware programming utility.

It is used in the FX3 firmware-programming workflow.

### B. `cyfwstorprog/`

Contains:

```text
cyfwstorprog.exe
CyStorBootWriter.img
cyfwstorprog_usage.txt
```

This is a storage-related boot/programming utility.

It is not interchangeable with the general-purpose firmware image converter.

### C. `elf2img/`

<badge color="success">Particularly important</badge>

Contains:

```text
elf2img.c
elf2img.exe
readme.txt
```

This is the ELF-to-image conversion utility.

Let's understand why this exists.

During firmware compilation, the linker typically produces:

```text
firmware.elf
```

An ELF file contains more than just the firmware payload. It also includes executable metadata, symbols, and section information.

The FX3 programming workflow uses an appropriate firmware image representation.

Therefore, the SDK supplies `elf2img` to convert the ELF output into a loadable image.

Conceptually:

```text
C/C++ source
     |
     v
Object files
     |
     v
Firmware ELF
     |
     v
elf2img.exe
     |
     v
Firmware image
     |
     v
Download / programming
```

The exact output options and image formats should be checked in `elf2img\readme.txt`.

### D. `resources/`

Contains supporting resources used by the utilities.

---

## 3.12 `JTAG` — Hardware debugging infrastructure

<text color="secondary" size="xs">Path: `1.3\JTAG\`</text>

Your inventory shows:

```text
JTAG/
└── OpenOCD/
    ├── Config/
    ├── Linux/
    ├── MacOS/
    └── Windows/
```

OpenOCD means Open On-Chip Debugger.

It is an open-source debugging infrastructure used to communicate with supported hardware debug interfaces.

JTAG is a hardware-level debugging and test interface.

Typical uses include:

- Target connection.
- Debug access.
- Processor examination.
- Register inspection.
- Memory inspection.
- Debugging firmware execution.

This is different from ordinary USB Control Center communication.

For example:

| USB debugging | JTAG debugging |
|---|---|
| Communicates through USB | Communicates through a hardware debug interface |
| Uses USB requests and endpoints | Uses debug-interface transactions |
| Tests USB enumeration/data transfer | Investigates processor execution and hardware state |
| Uses host driver/API | Uses a supported debug probe and configuration |

Whether this JTAG infrastructure can be used with a particular FX3 board depends on the board's physical debug connections and supported configuration.

---

## 3.13 `doc` — Documentation library

<badge color="success">Read this before modifying the SDK</badge>

<text color="secondary" size="xs">Path: `1.3\doc\`</text>

This directory is exceptionally important.

Your inventory contains:

```text
doc/
│
├── firmware/
├── GPIFII_Designer/
├── SuiteUSB/
│
├── CX3_TRM.pdf
├── FX3APIGuide.pdf
├── FX3FirmwareSourceUserGuide.pdf
├── FX3ReleaseNotes.pdf
├── FX3_Programmers_Manual.pdf
├── FX3_SDK_Linux_Support.pdf
├── FX3_SDK_MacOs_Support.pdf
├── FX3_SDK_TroubleShooting_Guide.pdf
├── FX3_TRM.pdf
├── FX3_Validation_Board.pdf
└── GettingStartedWithFX3SDK.pdf
```

There are also API documentation files and USB Suite documentation.

Here is how I would prioritize them.

| Document | What you should use it for |
|---|---|
| `GettingStartedWithFX3SDK.pdf` | Installation, project creation, SDK organization and first build |
| `FX3_Programmers_Manual.pdf` | Firmware architecture, booting, USB, DMA and peripheral programming |
| `FX3APIGuide.pdf` | Individual firmware APIs and function usage |
| `FX3_TRM.pdf` | Detailed FX3 hardware architecture and registers |
| `FX3FirmwareSourceUserGuide.pdf` | Understanding firmware source and build structure |
| `FX3ReleaseNotes.pdf` | Version changes, fixes, limitations and compatibility |
| `FX3_SDK_TroubleShooting_Guide.pdf` | Diagnosing common development problems |
| `FX3_Validation_Board.pdf` | Hardware board reference |
| `CX3_TRM.pdf` | CX3 hardware reference |
| `EzUsbSuite_UG.pdf` | USB Suite application usage |
| `CyAPI.pdf` | C++ host API |
| `CyUSB.NET.pdf` | .NET host API |

The three most important documents for serious FX3 firmware development are:

1. FX3 Programmer's Manual.
2. FX3 API Guide.
3. FX3 Technical Reference Manual.

They answer three different questions:

- Programmer's Manual: How should I develop the firmware?
- API Guide: Which software functions should I call?
- Technical Reference Manual: What is happening inside the hardware?

These are complementary documents, not substitutes for one another.

---

## 3.14 `bin` — Top-level executable utilities

<text color="secondary" size="xs">Path: `1.3\bin\`</text>

Your inventory shows that this directory contains five files, occupying approximately 5.1 MB.

It is separate from:

- `ARM GCC\bin`
- `GPIFII Designer\bin`
- `driver\bin`

This distinction matters.

A directory named `bin` generally contains binary executable resources, but its role depends on its parent directory.

The top-level `bin` directory is associated with the SDK's general tools.

To assign an accurate purpose to each of its five files, their exact filenames need to be inspected individually.

## 3.15 `icons` — Graphical resources

<text color="secondary" size="xs">Path: `1.3\icons\`</text>

Your inventory shows one file in this directory.

It is a graphical resource directory, rather than a firmware or build directory.

Such files are typically used for application icons or other GUI resources.

## 3.16 `license` — Software licensing information

<text color="secondary" size="xs">Path: `1.3\license\`</text>

Contains five files according to your inventory.

These are licensing-related resources.

They matter when:

- Redistributing SDK components.
- Sharing firmware source or libraries.
- Shipping software that uses Cypress/Infineon components.
- Building commercial products.

Do not assume that the SDK's installation license automatically grants unrestricted redistribution of every component.

Read the applicable license terms.

---

# 4. The five files directly under the SDK installation directory

Your inventory identifies these files:

```text
1.3/
│
├── FX3ReleaseNotes.pdf
├── GettingStartedWithFX3SDK.pdf
├── UsbSuiteReleaseNotes.pdf
├── unins000.dat
└── unins000.exe
```

| File | Purpose | Recommended action |
|---|---|---|
| `FX3ReleaseNotes.pdf` | FX3 SDK release history, changes and known issues | Read |
| `GettingStartedWithFX3SDK.pdf` | SDK installation and development instructions | Read first |
| `UsbSuiteReleaseNotes.pdf` | USB Suite version information | Read when using USB Suite |
| `unins000.exe` | SDK uninstaller executable | Do not run unless uninstalling |
| `unins000.dat` | Uninstaller data/configuration | Do not modify |

The two uninstaller files are generated by the installation system. They are not part of the firmware-development workflow.

---

# 5. Understanding important FX3 file extensions

Now that we have covered the directories, let's examine the file types you will encounter throughout the SDK.

This is important because knowing the extension often tells you which development stage a file belongs to.

| Extension | File type | Purpose |
|---|---|---|
| `.c` | C source | Firmware implementation |
| `.cpp` | C++ source | C++ implementation |
| `.h` | C/C++ header | Function declarations, structures, macros |
| `.S` | Assembly source | Processor startup and low-level code |
| `.o` | Object file | Compiled source module |
| `.a` | Static library | Precompiled implementation library |
| `.elf` | Executable and Linkable Format | Linked firmware executable |
| `.img` | Image file | Programming/boot image, depending on context |
| `.hex` | Hexadecimal image | Firmware image representation |
| `.bin` | Binary file | Raw binary data or executable resource |
| `.mak` | Make configuration | Compiler/build configuration |
| `makefile` | Build script | Defines compilation and linking operations |
| `.ld` | Linker script | Defines memory layout and section placement |
| `.scat` | Scatter-loading file | Defines memory placement for supported toolchains |
| `.xml` | Structured configuration | Project or tool configuration |
| `.cydsn` | GPIF Designer project directory | GPIF II design project |
| `.pdf` | Document | Technical documentation |
| `.chm` | Compiled HTML help | Application/API documentation |
| `.dll` | Dynamic-link library | Windows application functionality |
| `.exe` | Executable | Windows application or utility |
| `.lib` | Library | Compiled software library, often Windows-side |
| `.zip` | Archive | Packaged sources or resources |

**One important warning:** An extension does not completely determine a file's purpose.

For example, `.img` could represent different kinds of firmware images, depending on the utility and boot process.

Similarly, `.lib` and `.a` are not interchangeable merely because both contain compiled library code.

---

# 6. How all these directories work together in real development

Let's take three practical development scenarios.

## Scenario A: Building an ordinary FX3 USB application

Suppose you want to build firmware that exposes USB bulk endpoints.

Your workflow would look like this:

| Step | SDK directory | What happens |
|---|---|---|
| 1 | `firmware/basic_examples/` | Select an example |
| 2 | `Eclipse/` | Open/import the project |
| 3 | `ARM GCC/` | Compile C source |
| 4 | `fw_lib/` | Use FX3 APIs and libraries |
| 5 | `fw_build/` | Use linker and build configuration |
| 6 | `util/elf2img/` | Convert firmware ELF |
| 7 | `driver/` | Provide Windows USB driver support |
| 8 | `application/` | Download and test firmware |

## Scenario B: FPGA-to-FX3 high-speed data acquisition

This is a particularly interesting architecture for understanding FX3.

<AsyncImage query="Cypress FX3 FPGA USB 3.0 GPIF II Slave FIFO hardware block diagram" aspectRatio="16:9" width="100%" maxHeight={190} fit="contain"/>

Suppose your FPGA produces continuous data, and FX3 transports it to a Windows PC.

Your development environment would involve:

| SDK directory | Responsibility |
|---|---|
| `GPIFII Designer/` | Design the GPIF II state machine |
| `firmware/slavefifo_examples/` | Study Slave FIFO implementations |
| `firmware/gpif_examples/` | Study GPIF application examples |
| `firmware/dma_examples/` | Study DMA data paths |
| `fw_lib/` | Use FX3 APIs |
| `fw_build/` | Configure firmware linking/building |
| `ARM GCC/` | Compile firmware |
| `util/` | Generate programming images |
| `application/` | Test USB data reception |
| `library/` | Implement your own PC application |

The resulting data path might be:

```text
          FPGA
            |
            | GPIF II
            |
            v
      FX3 GPIF block
            |
            v
       DMA buffers
            |
            v
       USB endpoint
            |
            | USB 3.0
            |
            v
         Windows PC
            |
            v
    Host application
```

For this kind of project, I would prioritize understanding:

1. GPIF II.
2. DMA.
3. USB endpoint configuration.
4. FX3 firmware APIs.
5. Windows host USB APIs.

## Scenario C: Creating your own Windows application

Suppose you have already developed FX3 firmware and want to build your own PC-side application.

You would mainly work with:

```text
application/
library/
driver/
doc/SuiteUSB/
```

Your application might:

- Enumerate FX3 devices.
- Open the selected device.
- Read USB descriptors.
- Send vendor-specific control requests.
- Read/write bulk endpoints.
- Implement continuous data streaming.
- Save received data to disk.

You do not need to modify the FX3 firmware every time you modify the Windows application.

These are two separate development projects communicating through a defined USB interface.

---

# 7. An important discovery in your particular installation: multiple library versions

I want to highlight something from your actual directory inventory.

You have:

```text
fw_lib/
├── 1_2_1/
├── 1_2_2/
├── 1_2_3/
├── 1_3_0/
├── 1_3_1/
├── 1_3_3/
├── 1_3_4/
└── 1_3_5/
```

And similarly:

```text
boot_lib/
├── 1_2_1/
├── 1_2_2/
├── 1_2_3/
├── 1_3_0/
├── 1_3_1/
├── 1_3_3/
├── 1_3_4/
└── 1_3_5/
```

This raises an important engineering question:

**Which firmware library version does your actual project use?**

Do not automatically assume it uses the latest version just because `1_3_5` exists.

A project may explicitly reference a particular SDK library version.

For example, an Eclipse project may reference:

```text
${FX3_INSTALL_PATH}/fw_lib/${FX3SDKVERSION}/inc
```

and:

```text
${FX3_INSTALL_PATH}/fw_lib/${FX3SDKVERSION}/fx3_release
```

The selected `FX3SDKVERSION` determines which version is used.

The compiler and linker configuration should be checked together.

This is particularly important when investigating:

- Undefined references.
- Missing API declarations.
- Library compatibility.
- Unexpected firmware behavior.
- Differences between older and newer SDK examples.

Infineon's documentation and developer support discussions also describe these versioned library paths. <Cite refs={["turn485063search2","turn485063search3","turn485063search34"]}/>

---

# 8. My recommended learning order

Rather than trying to understand all 10,479 inventory entries simultaneously, I recommend studying the SDK in functional layers.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">FX3 SDK study roadmap</title>
  <list connector="solid" marker="number" gap={3}>
    <list-item>
      **Understand the SDK**

      `GettingStartedWithFX3SDK.pdf`

      `doc/`

      Learn the overall architecture, development environment and project organization.
    </list-item>
    <list-item>
      **Understand firmware source code**

      `firmware/basic_examples/`

      `firmware/serialif_examples/`

      Learn the application structure and FX3 API usage.
    </list-item>
    <list-item>
      **Understand USB communication**

      `firmware/basic_examples/`

      `application/`

      `library/`

      `driver/`

      Learn device enumeration, descriptors, endpoints and host communication.
    </list-item>
    <list-item>
      **Understand DMA**

      `firmware/dma_examples/`

      Learn channels, buffers, producers, consumers and data movement.
    </list-item>
    <list-item>
      **Understand GPIF II**

      `GPIFII Designer/`

      `firmware/gpif_examples/`

      `firmware/slavefifo_examples/`

      Learn state machines, external interfaces and timing.
    </list-item>
    <list-item>
      **Understand compilation and linking**

      `ARM GCC/`

      `fw_lib/`

      `fw_build/`

      Learn the complete firmware build process.
    </list-item>
    <list-item>
      **Understand firmware programming**

      `util/`

      `boot_lib/`

      Learn ELF conversion, image generation and device programming.
    </list-item>
    <list-item>
      **Understand hardware debugging**

      `JTAG/`

      Learn the available debug infrastructure and its hardware requirements.
    </list-item>
  </list>
</box>

# 9. Important limitations of this examination

I want to be precise about what has and has not been established.

Your uploaded `.efu` file is a directory inventory containing:

- Filenames and paths.
- File sizes.
- Creation timestamps.
- Modification timestamps.
- File attributes.

It does not contain the actual source-code contents of all 9,231 files.

Therefore, I can establish the directory organization, identify actual filenames, classify many components, and explain their documented purposes. However, I cannot honestly claim to have inspected every source file's implementation.

For a truly file-by-file engineering examination, we should additionally inspect the actual contents of selected directories, including source code, makefiles, project configurations, DLL dependencies, and documentation.

The official SDK documentation is available here:

- <Link ref="turn485063search0" title="Infineon EZ-USB FX3 SDK official page"/>
- <Link ref="turn485063search34" title="Getting Started with FX3 SDK"/>
- <Link ref="turn485063search36" title="GPIF II Designer Quick Start Guide"/>
- <Link ref="turn485063search1" title="Building FX3 projects from the command prompt"/>

---

# 10. Where I suggest we go next

I would like to take this one level deeper, beyond directory descriptions, and actually reverse-engineer the SDK's software organization from its files.

The most useful next step is to examine the actual files in `firmware`, `fw_lib`, `fw_build`, and `util`, including their internal subdirectories and individual file names.

**One question:** What is your primary hardware-development direction?

{@body const [target,setTarget] = DIL.useState("fpga")}
{@body const [depth,setDepth] = DIL.useState("both")}
<box border radius="lg" padding={3} gap={3}>
  **What are you primarily using FX3 for?**
  <radio-group direction="col" value={target} onChange={setTarget}>
    <radio value="fpga">FPGA ↔ FX3 ↔ USB 3.0 high-speed data transfer</radio>
    <radio value="usb">General FX3 USB firmware development</radio>
    <radio value="camera">USB camera / UVC / video streaming</radio>
    <radio value="storage">Storage, NAND, SD, eMMC or mass storage</radio>
    <radio value="host">Windows host application and USB driver development</radio>
    <radio value="all">I want to understand the entire FX3 SDK comprehensively</radio>
  </radio-group>
  <divider color="subtle"/>
  **How deep should the next examination go?**
  <radio-group direction="col" value={depth} onChange={setDepth}>
    <radio value="both">Both directory-by-directory and file-by-file source-code analysis</radio>
    <radio value="structure">Every directory, subdirectory and individual filename</radio>
    <radio value="source">Source code, APIs, functions and build scripts in detail</radio>
  </radio-group>
  <button block onClick={()=>GenUI.issueNewTurn("My FX3 development focus is: "+target+". For the next stage, I want: "+depth+". Continue with an extremely detailed examination grounded in my uploaded SDK directory inventory, inspecting actual files wherever available.")}>Continue the deep examination</button>
</box>

My recommendation is to understand the complete firmware development chain first, particularly `firmware → fw_lib → fw_build → ARM GCC → util`. Once that is clear, the remaining SDK components become much easier to understand.

## ?? User

User A.T.: 20261220-08:32:07

My FX3 development focus is: fpga. For the next stage, I want: both. Continue with an extremely detailed examination grounded in my uploaded SDK directory inventory, inspecting actual files wherever available.

## ?? Assistant

Assistant A.T.: 20261220-08:33:42

# FX3 + FPGA: Deep technical examination — Stage 2

Now we can narrow the investigation considerably.

For an FPGA-based design, the most important part of the FX3 SDK is not necessarily the largest directory. It is the combination of **GPIF II, DMA, USB 3.0, firmware initialization, and host-side data reception**.

Our objective is to understand not just what each file does, but how the files cooperate to implement a working FPGA-to-PC data-transfer system.

The target architecture is:

<box border radius="lg" padding={3} gap={2}>
  <title size="lg">FPGA → FX3 → USB 3.0 → PC</title>
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **FPGA**

    <caption>Data generator / acquisition logic / FIFO controller</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **FX3 GPIF II**

    <caption>Parallel interface, state machine, control signals and timing</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **FX3 DMA**

    <caption>Producer, consumer, DMA descriptors and buffers</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **FX3 USB 3.0**

    <caption>USB endpoint and SuperSpeed data transport</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **Windows host**

    <caption>USB driver → application → received data</caption>
  </box>
</box>

There are two distinct engineering problems here:

- Designing a reliable hardware data path.
- Designing the firmware and host software that operate that data path.

We will examine both, while keeping the actual contents of your uploaded inventory as the source of truth for filenames.

# 1. First discovery: your inventory contains the actual FPGA reference projects

I have now extracted the individual filenames and sizes from your uploaded inventory, rather than relying on the directory names alone.

There are four particularly important findings.

<box border radius="lg" padding={3} gap={3}>
  <row align="center" justify="between">
    **Finding A — Slave FIFO projects**
    <badge color="success">52 files</badge>
  </row>
  Your installation contains four complete project variants:
  - `slfifoasync`
  - `slfifoasync5bit`
  - `slfifosync`
  - `slfifosync5bit`
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Finding B — GPIF projects**
    <badge color="success">26 files</badge>
  </row>
  Two projects:
  - `cyfxgpiftostorage`
  - `cyfxsrammaster`
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Finding C — DMA examples**
    <badge color="success">131 files</badge>
  </row>
  Multiple independent projects covering automatic and manual DMA, buffer management and channel topologies.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Finding D — Versioned FX3 libraries**
    <badge color="success">75 files</badge>
  </row>
  Your `fw_lib\1_3_5` inventory includes the actual API headers, register headers and compiled libraries.
</box>

These counts refer to inventoried files under the selected paths, not the number of independent source-code modules.

An important clarification: the `.efu` inventory contains names, sizes and timestamps, not the actual C source. I have inspected its actual contents as an inventory, but not the contents of your installed `.c`, `.h`, `.mak` or `.xml` files. I will not pretend otherwise. I can, however, cross-check the matching SDK examples against publicly available copies and official technical documentation.

## 2. Which Slave FIFO project should we study first?

Your four projects are not four unrelated examples. They form a useful comparison matrix.

| Project | Interface timing | FIFO address |
|---|---|---|
| `slfifoasync` | Asynchronous | 2-bit |
| `slfifoasync5bit` | Asynchronous | 5-bit |
| `slfifosync` | Synchronous | 2-bit |
| `slfifosync5bit` | Synchronous | 5-bit |

The official FX3 getting-started guide confirms the distinction between synchronous/asynchronous operation and 2-bit/5-bit addressing. <Cite refs={["turn175460search50","turn175460search48"]}/>

<AsyncImageGroup query={["Cypress FX3 synchronous slave FIFO FPGA interface timing diagram","Cypress FX3 asynchronous slave FIFO interface timing diagram","Cypress FX3 5 bit slave FIFO interface signal diagram"]} aspectRatio="5:4" layout="carousel"/>

### What does 2-bit versus 5-bit actually mean?

A two-bit FIFO address can select four address combinations:

\[
2^2=4
\]

A five-bit FIFO address can select 32 combinations:

\[
2^5=32
\]

These are addressable GPIF FIFO/thread selections in the relevant interface design, not 4 or 32 USB devices or USB endpoints.

In the FX3 Slave FIFO architecture, the address signals select a GPIF thread, and the DMA fabric routes the transfer to the corresponding socket. <Cite refs={["turn175460search52","turn175460search7"]}/>

### My recommendation

Start with:

`firmware\slavefifo_examples\slfifosync`

Why?

- It is the synchronous FPGA-master interface.
- It has a relatively straightforward two-bit address scheme.
- It is a useful reference for high-speed streaming.
- It provides a bridge between the GPIF state machine and manual DMA.

Once we understand it, we can compare its 5-bit variant and then investigate asynchronous operation.

---

# 3. Actual file-by-file breakdown: `slfifosync`

Your inventory confirms the following files:

```text
slfifosync/
│
├── .cproject
├── .project
├── cyfx_gcc_startup.S
├── cyfxgpif_syncsf.h
├── cyfxslfifosync.c
├── cyfxslfifosync.h
├── cyfxslfifousbdscr.c
├── cyfxtx.c
├── makefile
├── makefile.init
├── readme.txt
│
└── GPIFII_Designer_sync_SlaveFIFO.cydsn/
    ├── cyfxgpif2config_2bit.h
    ├── cyfxgpif2config_3bit.h
    ├── cyfxgpif2config_4bit.h
    ├── GPIFII_Designer_sync_SlaveFIFO.cyfx
    └── projectfiles/
        ├── gpif2model.xml
        ├── gpif2timingsimulation.xml
        └── gpif2view.xml
```

This is a very useful project because its files expose nearly every major stage of the FX3 firmware development process.

Let's examine each.

## 3.1 `.project`

<badge>Project metadata</badge>

This is an Eclipse project configuration file.

It tells Eclipse how to recognize and organize the project.

It is not firmware code.

Typical information includes:

- Project name.
- Project nature.
- Build-related configuration references.
- Eclipse project settings.

**How you use it:**

Import the project into Eclipse as an existing project.

Do not rename or edit it casually because Eclipse uses project metadata to identify and configure the workspace project.

## 3.2 `.cproject`

<badge>Build configuration</badge>

This is more important for understanding compilation.

It contains Eclipse CDT project configuration information.

Among other things, it can define:

- Compiler options.
- Include directories.
- Preprocessor symbols.
- Linker options.
- Library search paths.
- Build configurations.
- Target architecture.
- Output file settings.

For FX3, pay special attention to the include and library paths.

For example, the project needs access to:

```text
fw_lib\1_3_5\inc
fw_lib\1_3_5\fx3_debug
```

Those paths are illustrative; your actual `.cproject` must be examined to establish which version and configuration it references.

**Why it matters:** You may have all the required header files installed, but if `.cproject` points to an incorrect include directory, compilation can still fail.

## 3.3 `cyfx_gcc_startup.S`

<badge>Processor startup</badge>

This is ARM assembly startup code.

It is executed before your normal C application initialization.

Its job is part of establishing the processor's execution environment.

Typical startup responsibilities include:

- Initial processor setup.
- Initialization of runtime memory sections.
- Establishing the execution environment.
- Transferring control into the firmware runtime.

The `.S` extension indicates assembly source processed by the C preprocessor before assembly.

You normally retain this file unchanged when developing an application based on the SDK example.

## 3.4 `cyfxgpif_syncsf.h`

<badge color="success">Critical GPIF II configuration</badge>

This is one of the most important files in the project.

The name can be read as:

- `cyfx`: Cypress FX3.
- `gpif`: General Programmable Interface.
- `syncsf`: Synchronous Slave FIFO.

It contains the generated GPIF II configuration data required by the firmware.

This configuration is different from the application logic in `cyfxslfifosync.c`.

Think of the distinction this way:

| File | Responsibility |
|---|---|
| `cyfxgpif_syncsf.h` | Defines GPIF hardware/state-machine configuration data |
| `cyfxslfifosync.c` | Controls initialization, DMA, USB and firmware behavior |

The firmware uses the GPIF API to load and configure the GPIF design.

**Very important:** If you change the GPIF II Designer state machine, you must ensure that the generated configuration integrated into the firmware matches the hardware design.

Do not independently change the FPGA's timing assumptions and the FX3 GPIF configuration.

## 3.5 `cyfxslfifosync.c`

<badge color="success">Main firmware application</badge>

This is the central C source file.

It is the file I would prioritize above all others in this project.

Its responsibilities include the application's firmware logic.

The matching public SDK source mirror describes the project as implementing:

1. GPIF II configuration for synchronous Slave FIFO.
2. USB enumeration with vendor-specific interface and two bulk endpoints.
3. Manual DMA channels connecting the USB and GPIF interfaces.
4. DMA callback-based data forwarding.

<Cite refs={["turn175460search0","turn175460search48"]}/>

The conceptual data paths are:

**PC to FPGA**

```text
Windows PC
    |
    | USB OUT
    v
FX3 USB producer socket
    |
    v
DMA buffer
    |
    v
GPIF consumer socket 3
    |
    v
FPGA
```

**FPGA to PC**

```text
FPGA
    |
    v
GPIF producer socket 0
    |
    v
DMA buffer
    |
    v
USB consumer socket
    |
    v
USB IN
    |
    v
Windows PC
```

Notice the terms producer and consumer.

- A producer writes data into a DMA buffer.
- A consumer reads data from that buffer.

These roles are relative to the DMA buffer, not necessarily to the FPGA or PC as a whole.

This distinction is fundamental.

## 3.6 `cyfxslfifosync.h`

This is the application-specific header.

It defines configuration constants and declarations used by the C implementation.

The public example's README identifies this header as containing settings such as USB speed, endpoint numbers and endpoint properties. <Cite refs={["turn175460search0"]}/>

It is a likely place to investigate when customizing:

- USB endpoint configuration.
- DMA buffer configuration.
- Interface settings.
- GPIF-related application constants.
- Application-specific macros.

Do not assume every hardware timing parameter lives here. GPIF state-machine timing is principally represented in the GPIF configuration.

## 3.7 `cyfxslfifousbdscr.c`

This file contains USB descriptor definitions.

Descriptors tell the USB host what the FX3 device is.

Examples of descriptor information include:

- Vendor ID.
- Product ID.
- Device class.
- Configuration descriptors.
- Interface descriptors.
- Endpoint descriptors.
- Endpoint transfer type.
- Endpoint maximum packet size.

This file is important because the FPGA interface and USB interface are separate sides of the FX3.

For example:

```text
FPGA ↔ GPIF II ↔ DMA ↔ USB endpoint ↔ Windows
```

The USB descriptors describe the USB side, not the FPGA's GPIF pin configuration.

## 3.8 `cyfxtx.c`

This is an SDK-provided ThreadX integration/support source file.

ThreadX is the real-time operating-system environment used in the FX3 firmware framework.

It supports the OS abstraction and related runtime integration.

You will encounter this file in many SDK examples, not just Slave FIFO.

It should generally be treated as shared framework infrastructure rather than application-specific logic.

## 3.9 `makefile`

This is the GNU Make build script.

It defines the build process for the project.

It generally coordinates:

- Source compilation.
- Assembly compilation.
- Header dependencies.
- Library linking.
- Linker script selection.
- Output generation.

The build system may also reference shared files under `fw_build`.

## 3.10 `makefile.init`

This is a small initialization/inclusion resource for the make-based build.

Your inventory shows that it is only 35 bytes.

That is a strong reason not to infer complicated behavior from its filename alone. The actual contents would need to be inspected.

## 3.11 `readme.txt`

This is the project's usage documentation.

It is especially useful because it describes the intended FPGA-side protocol, example configuration, required master-device behavior and project-specific details.

A public copy of the matching synchronous example README is available here:

<Link ref="turn175460search0" title="Synchronous Slave FIFO example README and file descriptions"/>.

---

# 4. The most important part: understanding the actual GPIF state machine

Now let's go deeper into the GPIF configuration header.

Your inventory confirms these files:

```text
GPIFII_Designer_sync_SlaveFIFO.cydsn/
│
├── cyfxgpif2config_2bit.h
├── cyfxgpif2config_3bit.h
├── cyfxgpif2config_4bit.h
├── GPIFII_Designer_sync_SlaveFIFO.cyfx
│
└── projectfiles/
    ├── gpif2model.xml
    ├── gpif2timingsimulation.xml
    └── gpif2view.xml
```

These are not interchangeable files.

## 4.1 `GPIFII_Designer_sync_SlaveFIFO.cyfx`

This is the GPIF II Designer project definition.

It represents the design project that you open in GPIF II Designer.

The project holds the design information from which GPIF configuration resources can be generated.

Think of it as the editable design, whereas the generated C header is the firmware-consumable representation.

## 4.2 `gpif2model.xml`

This stores the GPIF II state-machine model.

A GPIF state machine is a collection of states and transitions.

For example, a simplified synchronous Slave FIFO state machine could be represented as:

<box border radius="lg" padding={3} gap={2}>
  <box background="surface-secondary" radius="md" padding={2} align="center">
    **RESET**
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={2} align="center">
    **IDLE**

    <caption>Wait for FPGA read/write request</caption>
  </box>
  <grid columns={2} gap={2}>
    <grid-item>
      <row justify="center">
        <icon name="arrow-down-left" color="secondary"/>
      </row>
      <box background="surface-secondary" radius="md" padding={2} align="center">
        **READ**

        <caption>FPGA reads FX3 FIFO</caption>
      </box>
    </grid-item>
    <grid-item>
      <row justify="center">
        <icon name="arrow-down-right" color="secondary"/>
      </row>
      <box background="surface-secondary" radius="md" padding={2} align="center">
        **WRITE**

        <caption>FPGA writes FX3 FIFO</caption>
      </box>
    </grid-item>
  </grid>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={2} align="center">
    **SHORT_PKT / ZLP**

    <caption>Special packet-ending behavior</caption>
  </box>
</box>

The actual source header confirms seven states:

| State | State index | General role |
|---|---:|---|
| RESET | 0 | Initial state |
| IDLE | 1 | Wait for operation |
| READ | 2 | Read operation |
| WRITE | 3 | Write operation |
| SHORT_PKT | 4 | Short-packet handling |
| ZLP | 5 | Zero-length-packet handling |
| DSS_STATE | 6 | Additional state used by the generated design |

Source: matching public SDK GPIF configuration header. <Cite refs={["turn247783view2"]}/>

## 4.3 `gpif2timingsimulation.xml`

This is the timing-simulation project resource.

It is associated with the GPIF II Designer timing simulation functionality.

It helps preserve the timing-simulation setup associated with the design.

This is especially relevant when changing:

- Interface clock settings.
- Read/write timing.
- State transitions.
- Control-signal behavior.
- Data-bus timing.

## 4.4 `gpif2view.xml`

This stores graphical-view information for the GPIF project.

It is associated with how the design is represented in the graphical design environment.

Do not confuse it with the actual generated GPIF register configuration.

## 4.5 `cyfxgpif2config_2bit.h`

This is particularly interesting because your inventory shows three generated configuration headers:

- `cyfxgpif2config_2bit.h`
- `cyfxgpif2config_3bit.h`
- `cyfxgpif2config_4bit.h`

These are configuration alternatives associated with the GPIF Designer project.

The exact interpretation and applicability of each alternative must be verified against the project metadata and designer documentation before selecting one.

They are not three separate C application programs.

---

# 5. Understanding the actual GPIF configuration header

I inspected a matching public copy of `cyfxgpif_syncsf.h`.

It contains the following major structures:

```c
#define CY_SYNC_SLAVE_FIFO_2BIT_NUMBER_OF_STATES 7

#define SYNC_SLAVE_FIFO_2BIT_RESET 0x0
#define SYNC_SLAVE_FIFO_2BIT_IDLE 0x1
#define SYNC_SLAVE_FIFO_2BIT_READ 0x2
#define SYNC_SLAVE_FIFO_2BIT_WRITE 0x3
#define SYNC_SLAVE_FIFO_2BIT_SHORT_PKT 0x4
#define SYNC_SLAVE_FIFO_2BIT_ZLP 0x5
#define SYNC_SLAVE_FIFO_2BIT_DSS_STATE 0x6
```

This is the state definition.

Next comes the transition table:

```c
uint16_t Sync_Slave_Fifo_2Bit_CyFxGpifTransition[];
```

Then the waveform table:

```c
CyU3PGpifWaveData Sync_Slave_Fifo_2Bit_CyFxGpifWavedata[];
```

Then the state-to-waveform mapping:

```c
uint8_t Sync_Slave_Fifo_2Bit_CyFxGpifWavedataPosition[];
```

Then the GPIF register configuration:

```c
uint32_t Sync_Slave_Fifo_2Bit_CyFxGpifRegValue[];
```

Finally, the complete configuration structure:

```c
const CyU3PGpifConfig_t Sync_Slave_Fifo_2Bit_CyFxGpifConfig = {
    ...
};
```

The important idea:

**The GPIF configuration header is essentially a compiled representation of the GPIF state machine and its hardware configuration.**

Your application loads it through:

```c
CyU3PGpifLoad (&Sync_Slave_Fifo_2Bit_CyFxGpifConfig);
```

It then starts the state machine through:

```c
CyU3PGpifSMStart (
    SYNC_SLAVE_FIFO_2BIT_RESET,
    SYNC_SLAVE_FIFO_2BIT_ALPHA_RESET
);
```

This is the bridge between the GPIF Designer output and the running FX3 hardware. <Cite refs={["turn247783view2","turn535265view2"]}/>

---

# 6. FPGA-side electrical and logical interface

Let's now examine the actual signals.

The synchronous Slave FIFO interface has signals that you must understand before writing FPGA RTL.

<AsyncImage query="Infineon Cypress FX3 synchronous slave FIFO pin signal timing diagram PCLK SLCS SLWR SLRD SLOE FLAG PKTEND" aspectRatio="16:9" width="100%" maxHeight={230} fit="contain"/>

| Signal | Direction relative to FX3 | Purpose |
|---|---|---|
| PCLK | FPGA → FX3 | Interface clock |
| DQ | Bidirectional | Data bus |
| A[1:0] | FPGA → FX3 | FIFO/thread selection |
| SLCS# | FPGA → FX3 | Slave FIFO chip select |
| SLWR# | FPGA → FX3 | Write control |
| SLRD# | FPGA → FX3 | Read control |
| SLOE# | FPGA → FX3 | Output enable |
| PKTEND# | FPGA → FX3 | Packet termination |
| FLAGA | FX3 → FPGA | Programmable FIFO/DMA status |
| FLAGB | FX3 → FPGA | Programmable FIFO/DMA status |

The exact pin mapping depends on the chosen GPIF configuration and FX3 board.

The official application note provides the signal mapping and timing diagrams. <Cite refs={["turn426894view1","turn426894view3"]}/>

## 6.1 FPGA writing data into FX3

This means:

```text
FPGA → FX3 → USB IN → PC
```

The FPGA is the producer of data entering the FX3.

The sequence is conceptually:

1. FPGA selects the desired FIFO address.
2. FPGA asserts chip select.
3. FPGA checks the appropriate full/not-full flag.
4. FPGA drives the data bus.
5. FPGA asserts SLWR#.
6. Data is accepted on the relevant PCLK edge.
7. The FIFO pointer advances.
8. The status flag updates after its specified latency.

The timing note describes the synchronous write sequence and flag behavior. <Cite refs={["turn426894view1"]}/>

## 6.2 FPGA reading data from FX3

This means:

```text
PC → USB OUT → FX3 → FPGA
```

The FPGA is the consumer of data from the FX3.

The sequence involves:

1. Select the correct FIFO address.
2. Assert chip select.
3. Check the empty/not-empty status.
4. Assert SLOE# to enable FX3 output.
5. Assert SLRD#.
6. Sample the data at the specified clock edge.
7. Continue reading while data remains available.

Do not treat SLOE# and SLRD# as interchangeable signals.

One controls output enable; the other controls the FIFO read operation.

## 6.3 Why PKTEND# matters

This is one of the most important details for high-speed streaming.

USB bulk transfers are packetized.

The FPGA may send a data block that is shorter than the configured USB transfer packet size.

PKTEND# allows the FPGA to indicate the end of a short packet.

For a zero-length packet, PKTEND# can be asserted without SLWR#.

This is not merely an FPGA-side FIFO control detail. It affects how the data is committed into the USB-side DMA/endpoint pipeline.

The exact sequence and timing requirements are described in AN65974. <Cite refs={["turn426894view1"]}/>

---

# 7. The DMA architecture: the real heart of FX3 streaming

Now let's investigate the DMA examples in your installation.

You have 131 inventoried files under `dma_examples`.

Your directory includes:

| Project | What to investigate |
|---|---|
| `cyfxbulklpauto` | Basic automatic DMA |
| `cyfxbulklpautomanytoone` | Multiple producers to one consumer |
| `cyfxbulklpautoonetomany` | One producer to multiple consumers |
| `cyfxbulklpautosig` | Automatic DMA signaling |
| `cyfxbulklplowlevel` | Lower-level DMA handling |
| `cyfxbulklpman_addition` | Manual DMA buffer addition |
| `cyfxbulklpman_removal` | Manual DMA buffer removal |
| `cyfxbulklpmandcache` | DMA and cache behavior |
| `cyfxbulklpmaninout` | Manual DMA IN/OUT |
| `cyfxbulklpmanmanytoone` | Manual many-to-one channels |
| `cyfxbulklpmanonetomany` | Manual one-to-many channels |
| `cyfxbulklpmanual` | Basic manual DMA |
| `cyfxbulklpmulticast` | DMA multicast |

These are different experiments, not necessarily building blocks that you must combine.

## 7.1 Automatic DMA versus manual DMA

<box border radius="lg" padding={3} gap={3}>
  **Automatic DMA**
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **Producer socket**
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **DMA hardware**

    <caption>Handles buffer ownership and forwarding</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **Consumer socket**
  </box>
  <caption>CPU does not need to forward every completed buffer.</caption>
  <divider color="subtle"/>
  **Manual DMA**
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **Producer socket**
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="rgba(59,130,246,0.09)" radius="md" padding={3} align="center">
    **DMA buffer**

    <caption>Producer event notifies firmware</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **CPU callback**

    <caption>Firmware explicitly commits the buffer</caption>
  </box>
  <row justify="center">
    <icon name="arrow-down" color="secondary"/>
  </row>
  <box background="surface-secondary" radius="md" padding={3} align="center">
    **Consumer socket**
  </box>
  <caption>Firmware has control over buffer forwarding.</caption>
</box>

The distinction is documented in AN65974: automatic DMA forwards buffers without requiring the CPU to relay each buffer; manual DMA requires CPU notification and buffer forwarding. <Cite refs={["turn175460search52"]}/>

### Which should an FPGA engineer study?

Both.

But I would prioritize automatic DMA when designing a straightforward, continuous FPGA-to-USB streaming path.

Why?

Because the FX3 CPU should not be doing unnecessary per-buffer work if your application only needs to move data from GPIF to USB.

Manual DMA is useful when firmware needs to inspect, transform, add or remove data, or otherwise control the transfer.

There is an important trade-off: the standard `slfifosync` project uses manual DMA. It is a good protocol and state-machine reference, but it is not necessarily the final highest-throughput architecture for every application.

## 7.2 What actually happens when a DMA buffer fills?

Consider a DMA channel configured with:

- Two buffers.
- 1024 bytes per buffer.

The producer writes into buffer 0.

Once buffer 0 fills, the DMA system switches to buffer 1.

The full/not-full status can change as the channel advances.

This transition is not necessarily instantaneous or deterministic.

The FPGA must obey the flags and avoid writing into a buffer that is not available.

The Infineon application note specifically discusses buffer switching delays and the need for the external master to monitor the flag. <Cite refs={["turn426894view2"]}/>

This leads to a crucial FPGA design principle:

**Never design your FPGA to assume that a FIFO flag changes on the exact same cycle as the final data write.**

Your FPGA state machine must account for the documented flag latency.

---

# 8. A closer examination of the actual DMA implementation in `slfifosync`

I inspected the matching public source file `cyfxslfifosync.c`. This gives us a useful opportunity to move from general descriptions to actual firmware behavior.

The following findings come from that source copy, cross-checked against your inventory's filenames and file sizes.

## 8.1 DMA channel handles

The firmware declares:

```c
CyU3PDmaChannel glChHandleSlFifoUtoP;
CyU3PDmaChannel glChHandleSlFifoPtoU;
```

These are two independent DMA channel handles.

Their names mean:

| Handle | Direction |
|---|---|
| `glChHandleSlFifoUtoP` | USB to P-port |
| `glChHandleSlFifoPtoU` | P-port to USB |

Here, P-port refers to the FX3 parallel interface/GPIF side.

## 8.2 DMA configuration

The example configures:

```c
dmaCfg.size  = size;
dmaCfg.count = CY_FX_SLFIFO_DMA_BUF_COUNT;

dmaCfg.prodSckId = CY_FX_PRODUCER_USB_SOCKET;
dmaCfg.consSckId = CY_FX_CONSUMER_PPORT_SOCKET;

dmaCfg.dmaMode = CY_U3P_DMA_MODE_BYTE;

dmaCfg.notification = CY_U3P_DMA_CB_PROD_EVENT;
dmaCfg.cb = CyFxSlFifoUtoPDmaCallback;
```

The important parameters:

| Parameter | Meaning |
|---|---|
| `size` | DMA buffer size |
| `count` | Number of buffers |
| `prodSckId` | Producer socket |
| `consSckId` | Consumer socket |
| `dmaMode` | DMA transfer mode |
| `notification` | Event notification configuration |
| `cb` | Firmware callback |

The example uses two buffers per channel.

It selects the buffer size according to USB speed:

| USB speed | Endpoint packet size |
|---|---:|
| Full Speed | 64 bytes |
| High Speed | 512 bytes |
| SuperSpeed | 1024 bytes |

The example sets the endpoint burst length to 1. This is a baseline configuration, not a guarantee of maximum SuperSpeed throughput. <Cite refs={["turn535265view0"]}/>

## 8.3 DMA callback

The source contains:

```c
void CyFxSlFifoPtoUDmaCallback (
    CyU3PDmaChannel   *chHandle,
    CyU3PDmaCbType_t  type,
    CyU3PDmaCBInput_t *input
)
```

Inside the callback:

```c
if (type == CY_U3P_DMA_CB_PROD_EVENT)
{
    status = CyU3PDmaChannelCommitBuffer (
        chHandle,
        input->buffer_p.count,
        0
    );
}
```

Let's translate this into engineering language.

1. A DMA producer fills a buffer.
2. FX3 reports a producer event.
3. The callback receives the event.
4. Firmware commits the buffer.
5. The DMA consumer can then receive the committed buffer.

The `CommitBuffer` call is significant because the manual DMA channel does not automatically forward the completed buffer simply because the producer has filled it.

The source has separate callbacks for the two transfer directions. <Cite refs={["turn247783view0","turn535265view0"]}/>

## 8.4 Infinite transfer configuration

The header defines:

```c
#define CY_FX_SLFIFO_DMA_TX_SIZE 0
#define CY_FX_SLFIFO_DMA_RX_SIZE 0
```

In this example, zero is used to configure an indefinite transfer through the DMA channel's transfer-size API.

That means the example does not stop after a predetermined total byte count.

This is useful for a continuous streaming demonstration.

However, it does not mean that every individual DMA buffer has infinite size. Buffer size and total transfer size are separate concepts.

## 8.5 GPIF clock configuration

The source contains:

```c
pibClock.clkDiv = 2;
pibClock.clkSrc = CY_U3P_SYS_CLK;
pibClock.isHalfDiv = CyFalse;
pibClock.isDllEnable = CyFalse;

CyU3PPibInit(CyTrue, &pibClock);
```

This configures the FX3 P-port clocking environment.

It then loads the GPIF configuration and starts the state machine.

A critical detail appears in `main()`:

```c
#if (CY_FX_SLFIFO_GPIF_16_32BIT_CONF_SELECT == 0)
    clockConfig.setSysClk400 = CyFalse;
#else
    clockConfig.setSysClk400 = CyTrue;
#endif
```

The example's header defaults the bus-width selection to 16-bit.

For its 32-bit configuration, it selects the higher system-clock setting. The application note specifically calls out the 400 MHz system-clock requirement for 32-bit GPIF operation at 100 MHz. <Cite refs={["turn247783view1","turn426894view0","turn175460search48"]}/>

**Engineering lesson:** Do not change only the FPGA's clock frequency. The FX3 system clock, PIB clock divider, GPIF configuration, and data width must all be consistent.

---

# 9. Comparing all four Slave FIFO projects in your installation

Now we can make a more meaningful comparison.

## 9.1 Synchronous versus asynchronous

<grid columns={2} gap={2}>
  <grid-item>
    <AsyncImage query="FX3 synchronous slave FIFO timing waveform PCLK synchronous" aspectRatio="5:4" width="100%" fit="contain"/>
    **Synchronous**
    <caption>Transfers coordinated by a shared interface clock.</caption>
  </grid-item>
  <grid-item>
    <AsyncImage query="Cypress FX3 asynchronous slave FIFO timing waveform" aspectRatio="5:4" width="100%" fit="contain"/>
    **Asynchronous**
    <caption>Transfers controlled without the same synchronous-clock relationship.</caption>
  </grid-item>
</grid>

| Property | Synchronous | Asynchronous |
|---|---|---|
| Interface clock | Required | No shared synchronous clock requirement |
| Timing model | Clock-edge based | Control-signal timing based |
| FPGA implementation | Synchronous state machine | Asynchronous interface sequencing |
| Timing analysis | Setup/hold and clock timing | Control timing and propagation delays |
| Typical study priority | High for streaming | Useful for compatibility and simpler interfaces |

For a new FPGA design where the hardware can support the synchronous interface, I would begin with the synchronous examples.

That is a design recommendation, not a claim that asynchronous mode is universally inferior.

## 9.2 Two-bit versus five-bit addressing

Your installation contains:

```text
slfifoasync/
slfifoasync5bit/
slfifosync/
slfifosync5bit/
```

The five-bit versions introduce additional FIFO address capability.

| Property | 2-bit | 5-bit |
|---|---:|---:|
| Address combinations | 4 | 32 |
| Address signals | 2 | 5 |
| Potential thread selection | 4 | 32 |
| Additional FPGA signals | Fewer | More |

The FX3 documentation distinguishes the four physical GPIF hardware threads from the larger addressing space supported by five-bit Slave FIFO configurations. Do not interpret 32 addresses as 32 independent physical GPIF threads. <Cite refs={["turn426894view2","turn175460search50"]}/>

### Which variant should you choose?

For a first implementation:

`slfifosync`

For a design needing more addressable FIFO/thread selections:

`slfifosync5bit`

For a design that must use asynchronous timing:

`slfifoasync` or `slfifoasync5bit`, depending on addressing requirements.

The FPGA must implement the corresponding protocol and signal mapping.

---

# 10. GPIF II Designer library: all the supplied interface templates

Your inventory also contains the following GPIF II Designer library projects:

```text
GPIFII Designer\library\
│
├── async_admux.cydsn/
├── async_slave_fifo_2bit.cydsn/
├── async_slave_fifo_5bit.cydsn/
├── async_sram.cydsn/
├── sync_admux.cydsn/
├── sync_slave_fifo_2bit.cydsn/
└── sync_slave_fifo_5bit.cydsn/
```

These are valuable starting points for new hardware interfaces.

| Project | Application |
|---|---|
| `async_admux` | Asynchronous address/data-multiplexed interface |
| `async_slave_fifo_2bit` | Asynchronous 2-bit Slave FIFO |
| `async_slave_fifo_5bit` | Asynchronous 5-bit Slave FIFO |
| `async_sram` | Asynchronous SRAM interface |
| `sync_admux` | Synchronous address/data-multiplexed interface |
| `sync_slave_fifo_2bit` | Synchronous 2-bit Slave FIFO |
| `sync_slave_fifo_5bit` | Synchronous 5-bit Slave FIFO |

Each project can contain several kinds of resources:

```text
<project>.cydsn/
│
├── <project>.cyfx
│
├── documentation/
│   ├── datasheet.html
│   ├── dynamichelp.html
│   └── resources/
│       ├── pin diagrams
│       ├── read timing diagrams
│       └── write timing diagrams
│
└── projectfiles/
    ├── gpif2constraint.xml
    ├── gpif2model.xml
    ├── gpif2timingsimulation.xml
    └── gpif2view.xml
```

The exact contents differ between projects.

For example, your inventory confirms that the synchronous Slave FIFO project has separate timing images for read, write, and zero-length-packet behavior.

The asynchronous project has its own corresponding timing diagrams.

This is useful because you can study the electrical interface and its timing before writing the FPGA state machine.

The official AN65974 application note also identifies the supplied synchronous and asynchronous interface projects. <Cite refs={["turn426894view3","turn175486view1"]}/>

---

# 11. What the other GPIF firmware projects teach you

Your `gpif_examples` directory contains two projects.

## 11.1 `cyfxgpiftostorage`

Files confirmed:

```text
cyfxgpiftostorage/
├── .cproject
├── .project
├── cyfx_gcc_startup.S
├── cyfxgpif_asyncadmux.h
├── cyfxgpiftostorage.c
├── cyfxgpiftostorage.h
├── cyfxtx.c
├── makefile
├── makefile.init
└── readme.txt
```

This is a GPIF-to-storage example based on an asynchronous address/data-multiplexed interface.

What it teaches:

- GPIF configuration integration.
- Address/data-multiplexed interfacing.
- Peripheral data movement.
- Firmware initialization.
- Storage-oriented application logic.

It is useful as a reference for custom parallel interfaces, even if your final application is not a storage device.

## 11.2 `cyfxsrammaster`

Files confirmed:

```text
cyfxsrammaster/
├── .cproject
├── .project
├── cyfx_gcc_startup.S
├── cyfxgpif2config.h
├── cyfxsrammaster.c
├── cyfxsrammaster.h
├── cyfxsramusbdscr.c
├── cyfxtx.c
├── makefile
├── makefile.init
├── readme.txt
└── srammaster.cydsn/
```

This project is useful for understanding how GPIF interacts with external SRAM.

Study it for:

- Address generation.
- Read/write timing.
- Data-bus direction.
- External-memory access.
- GPIF state-machine integration.

It is a different use case from Slave FIFO, but it can help you understand how GPIF II can be configured for hardware interfaces other than the Slave FIFO protocol.

---

# 12. The FX3 firmware API headers you should study

Your inventory provides a particularly useful view of `fw_lib\1_3_5\inc`.

I extracted the actual filenames.

<badge color="success">75 inventoried files</badge>

Here is a functional classification of the important headers.

## 12.1 Core system and RTOS

| Header | Purpose |
|---|---|
| `cyu3system.h` | Device initialization, clocks and system control |
| `cyu3os.h` | RTOS abstraction and thread-related functionality |
| `cyu3tx.h` | ThreadX integration |
| `cyu3types.h` | Common data types |
| `cyu3error.h` | Error codes and return-status definitions |
| `cyu3utils.h` | Utility functions |
| `tx_api.h` | ThreadX API |
| `tx_port.h` | ThreadX processor-port definitions |
| `tx_user.h` | ThreadX configuration |

These are important because your application runs on the FX3 ARM9 processor under its firmware execution environment.

## 12.2 GPIF and DMA

<badge color="success">Highest priority for your project</badge>

| Header | Purpose |
|---|---|
| `cyu3gpif.h` | GPIF II configuration and control APIs |
| `cyu3dma.h` | DMA channel, buffer and callback APIs |
| `cyu3pib.h` | Parallel Interface Block configuration |
| `cyu3socket.h` | Socket-related definitions and functionality |
| `gpif_regs.h` | GPIF register definitions |
| `pib_regs.h` | PIB register definitions |
| `sock_regs.h` | Socket register definitions |

These are the five headers I would start with.

For example:

- `cyu3gpif.h`: How do I load and start my GPIF design?
- `cyu3dma.h`: How do I create and configure DMA channels?
- `cyu3pib.h`: How do I initialize the parallel interface?
- `cyu3socket.h`: How are hardware sockets represented?
- `gpif_regs.h`: What are the underlying GPIF register definitions?

## 12.3 USB

| Header | Purpose |
|---|---|
| `cyu3usb.h` | USB device APIs |
| `cyu3usbconst.h` | USB constants and definitions |
| `cyu3descriptor.h` | Descriptor-related definitions |
| `cyu3usbhost.h` | USB host functionality |
| `cyu3usbotg.h` | USB OTG functionality |

## 12.4 Peripheral interfaces

| Header | Purpose |
|---|---|
| `cyu3gpio.h` | GPIO |
| `cyu3uart.h` | UART |
| `cyu3spi.h` | SPI |
| `cyu3i2c.h` | I2C |
| `cyu3i2s.h` | I2S |
| `cyu3lpp.h` | Low-performance peripheral subsystem |

## 12.5 Other hardware and specialized functions

| Header | Purpose |
|---|---|
| `cyu3mmu.h` | Memory-management-related functionality |
| `cyu3vic.h` | Interrupt-controller functionality |
| `cyu3cardmgr.h` | Card-management functionality |
| `cyu3cardmgr_fx3s.h` | FX3S-specific card-management functionality |
| `cyu3sib.h` | SIB storage-interface functionality |
| `cyu3sibpp.h` | SIB-related definitions |
| `cyu3mipicsi.h` | MIPI CSI-2 functionality |
| `cyu3imagesensor.h` | Image-sensor-related definitions |
| `cyu3mbox.h` | Mailbox-related functionality |
| `cyfx3_api.h` | FX3 firmware API definitions |
| `cyfxapidesc.h` | API description definitions |
| `cyfxversion.h` | Firmware API/version information |

The exact API behavior should be studied from the header declarations and the corresponding API Guide, not inferred from the filename alone.

### Compiled libraries in the same directory version

Your `1_3_5` installation also contains:

| Library | General responsibility |
|---|---|
| `libcyfxapi.a` | Main FX3 firmware API implementation |
| `libcyu3lpp.a` | Low-performance peripheral implementation |
| `libcyu3sport.a` | Serial-port-related implementation |
| `libcyu3threadx.a` | ThreadX-related implementation |
| `libcy_as0260.a` | AS0260 sensor-related support |
| `libcy_ov5640.a` | OV5640 sensor-related support |
| `libcyu3mipicsi.a` | MIPI CSI-2 implementation |

The same library families appear in your debug, release and profiling variants.

For an FPGA-focused project, the main libraries of interest are the FX3 API, ThreadX and peripheral support libraries.

---

# 13. The Windows-side application: how data reaches your PC

Your inventory confirms:

```text
application\cpp\streamer\
```

with these source files:

```text
Streamer.cpp
Streamer.h
stdafx.cpp
stdafx.h
AssemblyInfo.cpp
Streamer.vcproj
Streamer.vcxproj
Streamer.vcxproj.filters
Streamer_VS2008.sln
Streamer_VS2015.sln
build_cpp_streamer.bat
ReadMe.txt
```

This is a Windows-side streaming application project.

The C++ host application uses the Cypress USB API.

Your `library\cpp\inc` directory contains:

```text
CyAPI.h
cyioctl.h
CyUSB30_def.h
usb100.h
usb200.h
UsbdStatus.h
VersionNo.h
```

In particular, `CyAPI.h` is an important starting point.

The overall architecture becomes:

<box border radius="lg" padding={3} gap={2}>
  **Device-side firmware**
  <box background="surface-secondary" radius="md" padding={2}>
    GPIF II → DMA → USB endpoint
  </box>
  <row justify="center">
    <icon name="arrow-down-up" color="secondary" size="xl"/>
  </row>
  **Windows USB communication**
  <box background="surface-secondary" radius="md" padding={2}>
    USB driver → Cypress API
  </box>
  <row justify="center">
    <icon name="arrow-down-up" color="secondary" size="xl"/>
  </row>
  **Your host application**
  <box background="rgba(34,197,94,0.09)" radius="md" padding={2}>
    Streamer → receive buffers → application processing → file storage
  </box>
</box>

An important engineering distinction:

The FX3 firmware controls the device-side DMA pipeline.

The Windows application controls the host-side USB transfer requests.

Both sides must be configured correctly for reliable streaming.

The SDK installation guide describes the USB Suite's host drivers, C++ and C# APIs, Control Center, Bulkloop and Streamer applications. <Cite refs={["turn175460search53","turn175460search1"]}/>

---

# 14. Complete build and programming chain

Let's connect all the files we have studied.

Suppose you modify `cyfxslfifosync.c` and want to produce new FX3 firmware.

The build process looks like this:

<box border radius="lg" padding={3} gap={2}>
  <title size="lg">FX3 firmware build pipeline</title>
  <list connector="solid" marker="number" gap={2}>
    <list-item>
      **Application source**

      `cyfxslfifosync.c`

      `cyfxslfifosync.h`

      `cyfxslfifousbdscr.c`
    </list-item>
    <list-item>
      **GPIF configuration**

      `cyfxgpif_syncsf.h`

      Generated from GPIF II Designer.
    </list-item>
    <list-item>
      **Startup and operating system**

      `cyfx_gcc_startup.S`

      `cyfxtx.c`
    </list-item>
    <list-item>
      **Compilation**

      `ARM GCC/bin/`

      Produces object files.
    </list-item>
    <list-item>
      **Library linking**

      `fw_lib/1_3_5/`

      Combines application objects and FX3 libraries.
    </list-item>
    <list-item>
      **Linker configuration**

      `fw_build/fx3_fw/`

      Determines firmware memory layout.
    </list-item>
    <list-item>
      **ELF output**

      Firmware executable.
    </list-item>
    <list-item>
      **Image conversion**

      `util/elf2img/`

      Converts the ELF into an FX3-compatible programming image.
    </list-item>
    <list-item>
      **Download/programming**

      USB programming utility or supported boot/programming mechanism.
    </list-item>
    <list-item>
      **Hardware validation**

      FPGA ↔ FX3 ↔ USB host.
    </list-item>
  </list>
</box>

This is the general development pipeline. The precise output filenames and programming steps depend on the selected project and boot method.

---

# 15. Recommended investigation priority for your FPGA development

I would divide the entire SDK into three categories.

<box border radius="lg" padding={3} gap={3}>
  <box gap={1}>
    <badge color="success">Priority 1</badge>
    **Must understand thoroughly**

    - `firmware/slavefifo_examples/slfifosync`
    - `firmware/slavefifo_examples/slfifosync5bit`
    - `GPIFII Designer/library/sync_slave_fifo_2bit.cydsn`
    - `GPIFII Designer/library/sync_slave_fifo_5bit.cydsn`
    - `firmware/dma_examples`
    - `fw_lib/1_3_5/inc`
    - `fw_build/fx3_fw`
  </box>
  <divider color="subtle"/>
  <box gap={1}>
    <badge color="info">Priority 2</badge>
    **Understand when needed**

    - `firmware/gpif_examples`
    - `firmware/basic_examples`
    - `application/cpp/streamer`
    - `library/cpp`
    - `driver`
    - `util`
    - `ARM GCC`
    - `Eclipse`
  </box>
  <divider color="subtle"/>
  <box gap={1}>
    <badge color="secondary">Priority 3</badge>
    **Specialized functionality**

    - `firmware/uvc_examples`
    - `firmware/uac_examples`
    - `firmware/msc_examples`
    - `firmware/cx3_examples`
    - `firmware/hid_examples`
    - `JTAG`
    - `boot_fw`
  </box>
</box>

# 16. What I still need to perform genuine file-by-file source analysis

There is one limitation I want to make explicit.

Your `.efu` file is a directory inventory, not an archive of the SDK itself. It confirms the names and sizes of files, but does not contain their C source, XML contents or makefile instructions.

I have inspected matching publicly available source copies of the synchronous Slave FIFO example, but those are not verified byte-for-byte copies of your installed Windows SDK.

For the next level, I recommend providing these actual directories as ZIP archives:

| Upload | Contents | Why |
|---|---|---|
| 1 | `firmware\slavefifo_examples\slfifosync` | Main firmware source |
| 2 | `firmware\slavefifo_examples\slfifosync5bit` | 5-bit comparison |
| 3 | `GPIFII Designer\library\sync_slave_fifo_2bit.cydsn` | GPIF design |
| 4 | `firmware\dma_examples` | DMA source implementations |
| 5 | `fw_lib\1_3_5\inc` | Actual API declarations |
| 6 | `fw_build\fx3_fw` | Build and linker configuration |
| 7 | `application\cpp\streamer` | Windows streaming implementation |

You do not need to upload the entire 1.13 GB installation.

We can work through these in stages.

With the actual files available, I can examine:

- Every C function and its purpose.
- Every global variable and macro.
- Every API call and its parameters.
- DMA producer/consumer relationships.
- GPIF state transitions and generated register data.
- FPGA signal assignments and timing assumptions.
- USB descriptors and endpoint configuration.
- Build scripts and library dependencies.
- How to modify the original examples safely.
- How to construct your own FPGA-to-FX3 streaming application.

---

# 17. One important technical question before we design the FPGA interface

There is a significant difference between designing an FPGA interface for data acquisition and designing one for bidirectional communication.

{@body const [direction,setDirection] = DIL.useState("fpga_to_pc")}
{@body const [width,setWidth] = DIL.useState("16")}
{@body const [clock,setClock] = DIL.useState("unknown")}
{@body const [device,setDevice] = DIL.useState("")}
<box border radius="lg" padding={3} gap={3}>
  **A. What is your intended data direction?**
  <radio-group direction="col" value={direction} onChange={setDirection}>
    <radio value="fpga_to_pc">FPGA → FX3 → PC (data acquisition)</radio>
    <radio value="pc_to_fpga">PC → FX3 → FPGA (data delivery)</radio>
    <radio value="bidirectional">Bidirectional streaming</radio>
  </radio-group>
  <divider color="subtle"/>
  **B. What GPIF data-bus width are you targeting?**
  <radio-group direction="col" value={width} onChange={setWidth}>
    <radio value="16">16-bit</radio>
    <radio value="32">32-bit</radio>
    <radio value="unknown">Not decided yet</radio>
  </radio-group>
  <divider color="subtle"/>
  **C. What interface clock are you targeting?**
  <radio-group direction="col" value={clock} onChange={setClock}>
    <radio value="100">100 MHz</radio>
    <radio value="other">Another frequency</radio>
    <radio value="unknown">Not decided yet</radio>
  </radio-group>
  <divider color="subtle"/>
  **D. Which FPGA are you using?**
  <input value={device} onChange={setDevice} placeholder="e.g. Xilinx Artix-7, Kintex-7, Intel Cyclone V..."/>
  <button block onClick={()=>GenUI.issueNewTurn("My FPGA-to-FX3 design parameters: direction="+direction+", GPIF width="+width+", clock="+clock+", FPGA="+(device.trim()||"Not specified")+". Use these to continue the SDK source-code analysis and develop the correct hardware/firmware architecture.")}>Submit design details</button>
</box>

My preferred next milestone is to completely reverse-engineer `slfifosync`: its initialization sequence, GPIF configuration, DMA setup, callback execution, USB enumeration, FPGA signal protocol, and corresponding Windows host application.

That will give us a proper foundation for building your own FX3/FPGA firmware rather than simply copying an SDK example.

## Attachments

- cypress usb dir.efu
