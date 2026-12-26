# List Python Dependencies

> Platform: chatgpt · Model: auto · Updated: 2026-12-20T00:19:56.695Z

## ?? User

User A.T.: 20261220-07:52:25

hi please help  me inspect this zip 's python side code is using how  many party 's lib and package , list them all   ?

## ?? Assistant

Assistant A.T.: 20261220-07:54:09

I've inspected the uploaded ZIP file, `ok-pyripherals-main.zip`, including its Python source code, `requirements.txt`, `setup.py`, and `pyproject.toml`.

The project is **Pyripherals**, a Python library for communicating with peripheral ICs and FPGA hardware.

## 1. Third-party dependencies: 8 declared packages

<badge color="success">8 runtime dependencies</badge>

These are the eight third-party packages explicitly declared by the project.

| No. | Package name | Main purpose |
|---:|---|---|
| 1 | `numpy` | Numerical computing and array operations |
| 2 | `numfi` | Fixed-point number representation and calculations |
| 3 | `matplotlib` | Data visualization and plotting |
| 4 | `pandas` | Data manipulation and tabular data |
| 5 | `openpyxl` | Reading and writing Excel files |
| 6 | `h5py` | Reading and writing HDF5 data files |
| 7 | `PyYAML` (`yaml`) | YAML configuration parsing |
| 8 | `scipy` | Scientific computing, FFT, signal processing and filtering |

These appear in both `requirements.txt` and `setup.py`.

## 2. Additional third-party packages found in source code

These packages are imported by the repository but are not included in its eight runtime dependencies.

| No. | Package / module | Where used | Purpose |
|---:|---|---|---|
| 9 | `pytest` | Python tests | Automated testing |
| 10 | `sphinx_rtd_theme` | `docs/source/conf.py` | Documentation website theme |
| 11 | `setuptools` | `setup.py`, `pyproject.toml` | Python package building and installation |
| 12 | `ok` | `pyripherals/core.py` | Opal Kelly FPGA FrontPanel interface |

**Important:** `ok` appears to be the hardware-vendor FrontPanel Python API. It is not declared in `requirements.txt` or `setup.py`, so it may need to be installed separately with the appropriate vendor software.

## 3. Other imported modules

The repository also imports:

- `boards` — used by the impedance analyzer example; its source is not established as an installed third-party package.
- Python standard-library modules:
  - `os`
  - `sys`
  - `time`
  - `copy`
  - `datetime`
  - `warnings`
  - `typing`
  - `random`
  - `imp`

These are not counted as third-party dependencies.

## 4. Final dependency count

| Category | Count |
|---|---:|
| Declared runtime dependencies | 8 |
| Testing dependency (`pytest`) | 1 |
| Documentation dependency (`sphinx_rtd_theme`) | 1 |
| Build dependency (`setuptools`) | 1 |
| Hardware-vendor module (`ok`) | 1 |
| **Total identified third-party packages/modules** | **12** |

The `boards` module is an additional dependency to investigate, but I cannot establish from this ZIP whether it is third-party or project-specific.

## 5. Installation commands

The eight declared runtime dependencies can be installed with:

```bash
pip install numpy numfi matplotlib pandas openpyxl h5py PyYAML scipy
```

For development and documentation:

```bash
pip install pytest sphinx-rtd-theme setuptools
```

The `ok` module requires checking the appropriate Opal Kelly FrontPanel SDK installation.

## 6. My inspection conclusion

- **8** explicitly declared runtime libraries.
- **12** identified third-party packages/modules when including testing, documentation, build and hardware integration.
- Python standard-library modules are excluded.
- No evidence that all hardware dependencies are independently installable through pip.

One important distinction: I counted packages based on the dependency manifests and actual Python imports, rather than counting every import statement (which would count the same library multiple times).

I can also produce a complete dependency audit showing which of the 29 Python files uses each of these packages.

## ?? User

User A.T.: 20261220-07:53:18

i mean , for the opal kelly 's fpga accessing ,it is using what   ?

## ?? Assistant

Assistant A.T.: 20261220-07:54:51

Ah, understood. You're asking specifically about **how Pyripherals communicates with Opal Kelly FPGA hardware**, rather than the project's general Python dependencies.

The key component is the **Opal Kelly FrontPanel API**, exposed to Python through the `ok` module.

The communication architecture is:

<box border radius="lg" padding={3} gap={2} align="center">
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} width="100%" align="center">
    **Your Python application**
    <text color="secondary" size="xs">Pyripherals scripts</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(16,185,129,0.10)" radius="md" padding={3} width="100%" align="center">
    **Pyripherals Python library**
    <text color="secondary" size="xs">Device control, registers, data transfer</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} width="100%" align="center">
    **Opal Kelly FrontPanel Python API (`ok`)**
    <text color="secondary" size="xs">Vendor-provided FPGA interface</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(245,158,11,0.10)" radius="md" padding={3} width="100%" align="center">
    **FrontPanel driver / SDK**
    <text color="secondary" size="xs">USB or Ethernet hardware communication, depending on FPGA board</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(168,85,247,0.10)" radius="md" padding={3} width="100%" align="center">
    **Opal Kelly FPGA board**
    <text color="secondary" size="xs">FPGA logic and FrontPanel endpoints</text>
  </box>
</box>

## 1. What Opal Kelly components does this project actually use?

I checked `python/src/pyripherals/core.py`.

| Component | Exact API / class | Purpose |
|---|---|---|
| FrontPanel Python API | `ok` | Main vendor API |
| Device interface | `ok.okCFrontPanel()` | Creates FPGA connection |
| Device information | `ok.okTDeviceInfo()` | Retrieves board information |
| Device discovery | `OpenBySerial("")` | Opens first available device |
| FPGA programming | `ConfigureFPGA()` | Loads FPGA bitstream (`.bit`) |
| WireIn | `SetWireInValue()` | Sends control values to FPGA |
| WireOut | `GetWireOutValue()` | Reads FPGA values |
| PipeOut | `ReadFromPipeOut()` | Reads bulk data from FPGA |
| TriggerIn | `ActivateTriggerIn()` | Activates FPGA trigger |
| TriggerOut | `IsTriggered()` | Checks FPGA trigger status |

## 2. What software must be installed?

The project expects the official **Opal Kelly FrontPanel SDK**.

On Windows, it specifically loads:

```python
API/Python/3.7/x64
API/lib/x64
```

The native DLL is:

```python
okFrontPanel.dll
```

The Python wrapper is:

```python
import ok
```

On macOS, it expects:

```python
API/Python3/
```

## 3. What communication protocol is it using?

The code uses the FrontPanel endpoint architecture:

- WireIn / WireOut: control and status.
- PipeIn / PipeOut: bulk data transfer.
- TriggerIn / TriggerOut: event and control signaling.

The source also reports the device's USB speed, so USB is explicitly part of its device interface.

## 4. Important conclusion

This project is NOT directly using:

- PyUSB
- PySerial
- libusb
- A custom USB communication implementation

Instead, it delegates FPGA communication to Opal Kelly's proprietary FrontPanel SDK.

**The key source file to study is:**

`python/src/pyripherals/core.py`

In particular, inspect lines 24–38 and 499–725.

You can think of the architecture as:

**Python → Pyripherals → Opal Kelly FrontPanel API → FrontPanel driver → FPGA**

One further detail: the source identifies the target FPGA platform as **Opal Kelly XEM7310**.

## ?? User

User A.T.: 20261220-07:54:49

can u help me inspect does this file contains the ok sdk   ?

## ?? Assistant

Assistant A.T.: 20261220-07:56:32

Yes. I inspected your second ZIP, `ok-opalkelly-design-resources-main.zip`.

<badge color="success">SDK-related files found</badge>

**My conclusion: This ZIP contains some Opal Kelly SDK-related resources, but it does NOT contain the complete FrontPanel Python SDK.**

## 1. What I found

| Component | Included? | Details |
|---|---|---|
| FrontPanel Python SDK (`ok` module) | <badge color="danger">Not found</badge> | No `ok.py` found |
| FrontPanel native DLL | <badge color="success">Yes</badge> | One `okFrontPanel.dll` |
| FrontPanel C++ SDK headers | Not found as a complete SDK | References to `okFrontPanel.h` |
| Python example code | <badge color="success">Yes</badge> | Several example scripts |
| FrontPanel FPGA HDL resources | <badge color="success">Yes</badge> | FPGA-side design resources |
| FrontPanel documentation | <badge color="success">Yes</badge> | SDK installation references |

The DLL found is:

```text
ExampleProjects/
  DAC_Sample/
    XEM8320/
      Cxx/
        include/
          okFrontPanel.dll
```

Note that this DLL is located in a C++ example directory, not the Python SDK directory.

## 2. Python examples confirm SDK dependency

I found several Python examples that explicitly import the vendor SDK:

```python
import ok

dev = ok.okCFrontPanel()
```

Examples include:

- `ExampleProjects/ADC_Sample/XEM7320/python/adc_read.py`
- `ExampleProjects/ADC_Sample/XEM8320/python/adc_read.py`
- `ExampleProjects/frontpanel-hls/XEM7320/Python/FP-HLS.py`
- `ExampleProjects/Sensor_Sample/XEM8320/software/python/pod-sensor.py`

These demonstrate that the examples expect the FrontPanel Python API to be installed separately.

## 3. Where to obtain the missing SDK

Official Opal Kelly documentation:

<Link url="https://docs.opalkelly.com/fpsdk/getting-started/" title="Opal Kelly FrontPanel SDK – Getting Started"/>

<Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/programming-languages/" title="FrontPanel API – Programming Languages"/>

## 4. How the two ZIP files fit together

<box border radius="lg" padding={3} gap={3}>
  **ZIP 1: `ok-pyripherals-main.zip`**
  <badge color="success">Python application/library</badge>
  - Pyripherals device-control code
  - Python wrappers and hardware abstractions
  - Expects `import ok`

  <divider color="subtle"/>
  **ZIP 2: `ok-opalkelly-design-resources-main.zip`**
  <badge color="warning">FPGA examples and design resources</badge>
  - FPGA HDL designs
  - Python example applications
  - One native FrontPanel DLL
  - Does not include the complete Python SDK

  <divider color="subtle"/>
  **Missing component: FrontPanel SDK installation**
  <badge color="danger">Needed separately</badge>
  - `ok` Python module
  - Matching native runtime libraries
  - Hardware drivers
</box>

**My recommendation:** Install the official FrontPanel SDK first, then configure Python to find its `ok` module. Both ZIP projects should then be able to use the same vendor API, provided the SDK version and Python architecture are compatible.

I can also help you identify the exact Windows installation directories and configure the Python environment for both projects.

## ?? User

User A.T.: 20261220-07:58:44

- `ok` Python module   ---hi , according to your knowledge , is this opened&#x20;
- &#x20;to the public

## ?? Assistant

Assistant A.T.: 20261220-08:00:19

**Yes, Opal Kelly makes the `ok` Python module available to its customers, but it is not an open-source, publicly downloadable Python package in the usual sense.**

There are three important distinctions:

### 1. Is the source code public?

The `ok` module is an official Opal Kelly FrontPanel SDK component.

- Its API documentation is publicly accessible.
- Its usage examples are publicly accessible.
- Its implementation includes compiled native components (`.pyd`, `.so`, DLL).
- I found no evidence that Opal Kelly publishes the complete `ok` implementation as an open-source project.

Official documentation: <Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/programming-languages/python-api/" title="FrontPanel Python API"/>. 

### 2. Can anyone download and use it?

Not necessarily.

Opal Kelly's licensing documentation says SDK access is generally provided to registered customers. Download access may require registration and approval based on order information. <Cite refs={["turn988184search1","turn988184search7"]}/>

### 3. What exactly do you need?

<box border radius="lg" padding={3} gap={3}>
  <row align="center" justify="between">
    **Python API documentation**
    <badge color="success">Public</badge>
  </row>
  <Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/programming-languages/python-api/" title="Read documentation"/>
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Python module implementation (`ok.py`)**
    <badge color="warning">SDK distribution</badge>
  </row>
  Distributed with the official SDK.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Native binary (`_ok.pyd` / DLL)**
    <badge color="warning">SDK distribution</badge>
  </row>
  Platform-specific compiled components.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Open-source alternative**
    <badge color="danger">Not established</badge>
  </row>
  No verified drop-in open-source replacement identified.
</box>

### One question about your goal

Are you trying to:

1. **Obtain the `ok` Python module** without purchasing an Opal Kelly board?
2. **Inspect or modify its source code** to understand how it communicates with USB?
3. **Replace `ok` with your own Python implementation**, avoiding dependency on the proprietary SDK?

These are quite different engineering tasks, and I can help with each.

## ?? User

User A.T.: 20261220-08:00:11

FrontPanel SDK.   ---is this open'd to the public   ?

## ?? Assistant

Assistant A.T.: 20261220-08:01:45

**The Opal Kelly FrontPanel SDK is publicly documented, but its complete SDK is not publicly downloadable without registration and approval. It is also proprietary, not open-source.**

I verified this against Opal Kelly's official documentation.

### 1. Public accessibility

| Item | Publicly accessible? |
|---|---|
| FrontPanel SDK documentation | <badge color="success">Yes</badge> |
| Python API documentation | <badge color="success">Yes</badge> |
| Example code and design resources | <badge color="success">Yes, some</badge> |
| Complete FrontPanel SDK installer | <badge color="warning">Approved customers only</badge> |
| `ok.py` and compiled Python extension | <badge color="warning">SDK distribution</badge> |
| SDK source code | <badge color="danger">Not open-source</badge> |

Sources: <Cite refs={["turn674312search0","turn674312search1","turn674312search2","turn674312search5"]}/>

### 2. How can you obtain it?

<box border radius="lg" padding={3} gap={2}>
  **Official Opal Kelly Pins Portal**

  <row align="center" gap={2}>
    <favicon url="https://pins.opalkelly.com/" size="24px"/>
    <Link url="https://pins.opalkelly.com/" title="Register / sign in to Pins"/>
  </row>
  1. Create a Pins account.
  2. Request FrontPanel SDK download access.
  3. Provide your Opal Kelly product/order information.
  4. Wait for approval.

  <text color="secondary" size="xs">The SDK is provided free to approved registered customers. <Cite refs={["turn674312search1","turn674312search3"]}/></text>
</box>

### 3. Important for your Pyripherals project

You do not need to write your own USB driver just to communicate with the FPGA.

The FrontPanel SDK already provides:
- USB communication driver.
- C++ native API.
- Python API (`ok`).
- FPGA communication interface.
- Wire, Trigger and Pipe endpoints.

**My question:** Are you trying to build a completely independent, open-source replacement for Opal Kelly's FrontPanel SDK, so that Pyripherals can communicate with the FPGA without depending on Opal Kelly's proprietary software?

## ?? User

User A.T.: 20261220-08:03:07

| FrontPanel SDK documentation | <br> | Yes | <br> |
| ---------------------------- | ---- | --- | ---- |
| Python API documentation     |      |     |      |

&#x20;   \---where  can i find it  ?

## ?? Assistant

Assistant A.T.: 20261220-08:03:08

You can find both directly on Opal Kelly's official website. Here are the exact links.

## 1. FrontPanel SDK documentation

<row align="center" gap={3}>
  <AsyncImage query="Opal Kelly FrontPanel SDK documentation website screenshot" aspectRatio="4:3" maxWidth="104px"/>
  <box flex="1" gap={1}>
    **FrontPanel SDK – User Manual**

    <Link url="https://docs.opalkelly.com/fpsdk/" title="Open official SDK documentation"/>
    <text color="secondary" size="xs">Architecture, drivers, FPGA communication, HDL, APIs.</text>
  </box>
</row>

## 2. Python API documentation

<row align="center" gap={3}>
  <AsyncImage query="Opal Kelly FrontPanel Python API documentation page" aspectRatio="4:3" maxWidth="104px"/>
  <box flex="1" gap={1}>
    **FrontPanel Python API**

    <Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/programming-languages/python-api/" title="Open Python API documentation"/>
    <text color="secondary" size="xs">Python installation, import ok, classes, functions and examples.</text>
  </box>
</row>

## 3. API reference

<Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/" title="FrontPanel API Reference"/>

This explains the actual FPGA communication functions, including:
- `Open()`
- `ConfigureFPGA()`
- `SetWireInValue()`
- `GetWireOutValue()`
- `ActivateTriggerIn()`
- `ReadFromPipeOut()`
- `WriteToPipeIn()`

## 4. Download the actual SDK

<Link url="https://pins.opalkelly.com/" title="Opal Kelly Pins – SDK Download Portal"/>

The SDK download requires registration and approval.

**My suggestion:** Start with the Python API documentation in section 2. It specifically explains the `ok` module that your Pyripherals project imports.

One useful detail: the current documentation describes both the classic `import ok` Binding API and the newer `import frontpanel` Pythonic API. Your Pyripherals project uses the classic Binding API. <Cite refs={["turn954667search0","turn954667search4"]}/>

## ?? User

User A.T.: 20261220-08:02:53

is the frontpanel  api is just its python binding of its c/cpp api   ?

## ?? Assistant

Assistant A.T.: 20261220-08:04:27

Yes! **Essentially, the FrontPanel Python API is a language binding/wrapper around Opal Kelly's native FrontPanel API, which is primarily implemented in C/C++.**

The Python API does not independently implement the USB communication protocol or FPGA driver. It exposes the vendor's underlying functionality to Python.

## 1. Architecture

<box border radius="lg" padding={3} align="center" gap={2}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} width="100%" align="center">
    **Python application**
    <text color="secondary" size="xs">Your Pyripherals code</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(16,185,129,0.10)" radius="md" padding={3} width="100%" align="center">
    **Python Binding**
    <text color="secondary" size="xs">`import ok` · Python wrapper</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(245,158,11,0.10)" radius="md" padding={3} width="100%" align="center">
    **Native FrontPanel API**
    <text color="secondary" size="xs">C/C++ API and compiled native library</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  <box background="rgba(168,85,247,0.10)" radius="md" padding={3} width="100%" align="center">
    **FrontPanel driver / hardware transport**
    <text color="secondary" size="xs">USB or Ethernet, depending on board</text>
  </box>
  <icon name="arrow-down" color="secondary" size="lg"/>
  **Opal Kelly FPGA board**
</box>

Yes. Opal Kelly explicitly confirms this in its official documentation.

More precisely:

- **Native API:** C/C++ FrontPanel API.
- **Python Binding API (`import ok`):** A direct language binding that mirrors the C++ API.
- **Pythonic API (`import frontpanel`):** A higher-level Python interface built on top of the Binding API.

Source: <Link url="https://docs.opalkelly.com/fpsdk/frontpanel-api/programming-languages/python-api/" title="Official Python API documentation"/>. <Cite refs={["turn843426search0","turn843426search3"]}/>

## 1. Example: same operation in C++ and Python

**C++:**

```cpp
okCFrontPanel dev;

dev.OpenBySerial("");
dev.ConfigureFPGA("design.bit");

dev.SetWireInValue(0x00, 0x01);
dev.UpdateWireIns();
```

**Python (`import ok`):**

```python
import ok

dev = ok.okCFrontPanel()

dev.OpenBySerial("")
dev.ConfigureFPGA("design.bit")

dev.SetWireInValue(0x00, 0x01)
dev.UpdateWireIns()
```

Notice that the API method names are practically identical.

## 2. What this means for your project

Your Pyripherals project uses:

```python
import ok
```

So its architecture is:

```text
Pyripherals Python code
        |
        v
Opal Kelly Python Binding
        |
        v
Native FrontPanel C/C++ library
        |
        v
USB / PCIe driver and device firmware
        |
        v
FPGA
```

## 3. One important distinction

The Python binding is not necessarily a pure Python implementation of the C++ API. It relies on compiled native components.

This means:

- You can inspect and understand the Python wrapper.
- You can inspect the public C++ API headers and documentation.
- You cannot assume you can modify the underlying proprietary native implementation.

**For your reverse-engineering research, I recommend studying the C++ API and Python Binding side by side.** This will help you understand exactly what the Python layer contributes and what functionality is actually handled by the native SDK.

## ?? User

User A.T.: 20261220-08:04:49

front panel  's product price  ?

## ?? Assistant

Assistant A.T.: 20261220-08:04:53

Are you asking about the **Opal Kelly FrontPanel SDK software**, or the physical FPGA development boards that use it?

If you mean the hardware, here are current official US list prices I found (USD).

## Opal Kelly FPGA boards

<box gap={3}>
  <row align=start gap={3}>
    <AsyncImage query="Opal Kelly XEM7310 Artix 7 FPGA development board" aspectRatio="5:4" maxWidth="116px"/>
    <box flex="1" gap={1}>
      **<Entity value="XEM7310-A75" category="product" disambig="Opal Kelly FPGA development board"/>**
      <title size="xl" color="default" tabularNums>$629.95</title>
      <text color="secondary" size="xs">Artix-7 · USB 3.0</text>
      <Link url="https://www.opalkelly.com/products/fpga-integration/XEM7310/" title="Official product page"/>
    </box>
  </row>
  <divider color="subtle"/>
  <row align=start gap={3}>
    <AsyncImage query="Opal Kelly XEM7310 Artix 7 XC7A200T FPGA board" aspectRatio="5:4" maxWidth="116px"/>
    <box flex="1" gap={1}>
      **XEM7310-A200**
      <title size="xl" color="default" tabularNums>$875.95</title>
      <text color="secondary" size="xs">Artix-7 XC7A200T · USB 3.0</text>
      <Link url="https://www.opalkelly.com/products/fpga-integration/XEM7310/" title="Official product page"/>
    </box>
  </row>
  <divider color="subtle"/>
  <row align=start gap={3}>
    <AsyncImage query="Opal Kelly XEM8320 FPGA development platform" aspectRatio="5:4" maxWidth="116px"/>
    <box flex="1" gap={1}>
      **<Entity value="XEM8320" category="product" disambig="Opal Kelly Artix UltraScale+ FPGA development platform"/>**
      <title size="xl" color="default" tabularNums>$1,499.95</title>
      <text color="secondary" size="xs">Artix UltraScale+ · USB 3.0 · DDR4</text>
      <Link url="https://www.opalkelly.com/products/fpga-integration/XEM8320" title="Official product page"/>
    </box>
  </row>
  <divider color="subtle"/>
  <row align=start gap={3}>
    <AsyncImage query="Opal Kelly XEM8305 FPGA integration module" aspectRatio="5:4" maxWidth="116px"/>
    <box flex="1" gap={1}>
      **<Entity value="XEM8305" category="product" disambig="Opal Kelly Artix UltraScale+ FPGA integration module"/>**
      <title size="xl" color="default" tabularNums>$789.95</title>
      <text color="secondary" size="xs">Artix UltraScale+ · Integration module</text>
      <Link url="https://www.opalkelly.com/products/fpga-integration/" title="Official product catalogue"/>
    </box>
  </row>
</box>
<text color="secondary" size="xs">Prices are official listed single-unit prices, subject to change. <Cite refs={["turn236034search0","turn236034search1","turn236034search4"]}/></text>

## What about FrontPanel SDK itself?

I haven't found a separately published retail price for the SDK. Its availability is associated with Opal Kelly customer/product access.

**One important question:** Are you considering buying an Opal Kelly board to develop your own FPGA-to-Python communication system, or are you only interested in obtaining the SDK?

## ?? User

User A.T.: 20261220-08:05:21

[https://www.opalkelly.com/checkout/singleLoad.do?r=1797725144376&merchantId=OPALK&cartIdToken=v2.k202611.jUS983XlDej5gFhzIWbwN47F6gPzit4sO2Sz_Qizwl-f5TyHdSfTUBLfTk1eJSvP-j-3IunjFhs0I0kCYTO-Tn4_yPge4hgIzOcQCZpPx1EP9Cjpjjye9u1p-lXJHAbGi5JaFKrAEL6Ohsa8&ucacid=1660130175.226942](https://www.opalkelly.com/checkout/singleLoad.do?r=1797725144376\&merchantId=OPALK\&cartIdToken=v2.k202611.jUS983XlDej5gFhzIWbwN47F6gPzit4sO2Sz_Qizwl-f5TyHdSfTUBLfTk1eJSvP-j-3IunjFhs0I0kCYTO-Tn4_yPge4hgIzOcQCZpPx1EP9Cjpjjye9u1p-lXJHAbGi5JaFKrAEL6Ohsa8\&ucacid=1660130175.226942)    --but i wonder , does  this page allows china user ' s pay card  ?

## ?? Assistant

Assistant A.T.: 20261220-08:06:55

Possibly, but **I wouldn't assume that Opal Kelly's checkout accepts cards issued by Chinese banks**.

There are two separate questions:

1. Does Opal Kelly accept international credit cards, such as Visa and Mastercard?
2. Does its payment processor accept cards issued by banks in mainland China?

Even if Visa or Mastercard is supported, a transaction can still be declined because of issuing-bank restrictions, cross-border payment controls, or merchant risk checks.

## What I could verify

I opened your checkout URL, but it returned **Shopping Session Expired**, so I couldn't inspect the payment-method selection. <Cite refs={["turn139809view0"]}/>

Opal Kelly's <Link ref="turn139809search0" title="Terms & Conditions"/> confirms that it sells products to foreign purchasers, but does not specify whether mainland Chinese-issued cards are accepted.

## My recommendation

Contact Opal Kelly directly:

- Email: sales@opalkelly.com
- Website: <Link url="https://www.opalkelly.com/" title="Opal Kelly official website"/>

You can send this:

<WritingBlock id="62931" variant="email" subject="Payment acceptance for credit cards issued in China">Hello Opal Kelly Sales Team,

I am interested in purchasing one of your FPGA development boards.

Before placing my order, could you please confirm:

1. Do you accept Visa or Mastercard credit cards issued by banks in mainland China?
2. Do you accept China UnionPay cards?
3. Can customers with a mainland China billing address complete payment through your online checkout?
4. If online card payment is unavailable, can I pay through an international bank transfer (SWIFT)?

Thank you for your assistance.

Best regards</WritingBlock>

**One important distinction:** A Chinese-issued Visa/Mastercard and a China UnionPay card are not interchangeable. Ask about both separately.

I would get written confirmation before attempting payment.

## ?? User

User A.T.: 20261220-08:06:00

u  mean, if they approve , the user can access their source code   ?

## ?? Assistant

Assistant A.T.: 20261220-08:07:34

Not exactly. There is an important distinction between **SDK download access** and **source-code access**.

If Opal Kelly approves your account, you may be able to download the FrontPanel SDK, but that does **not** mean you receive the complete source code.

| Component | Expected access |
|---|---|
| Python API (`ok`) | Yes, as part of SDK distribution |
| C/C++ API headers | Yes |
| C/C++ examples | Yes |
| Python examples | Yes |
| Compiled native libraries (`.dll`, `.so`, `.pyd`) | Yes |
| Complete native C/C++ implementation source | Not generally provided |
| USB driver implementation source | Not generally provided |

### What this means for your research

You can study:
- How Python calls the native API.
- How C++ communicates with the FPGA.
- WireIn, WireOut, PipeIn, PipeOut and Trigger operations.
- How to build your own application using FrontPanel.

But you should not assume you can inspect or modify Opal Kelly's underlying USB communication implementation.

**My suggestion:** If your ultimate goal is to develop an independent, open-source replacement for FrontPanel, obtaining the SDK gives you an API reference and a working implementation to study, but not necessarily the source code you need to reproduce its internals.

## ?? User

User A.T.: 20261220-08:14:54

does not matter  .

2024/01/25  12:55             1,835 okBTPipeIn_v.ttcl
2024/01/25  12:55             1,743 okBTPipeOut_v.ttcl
2024/01/25  12:55             1,722 okDualHost_v.ttcl
2024/01/25  12:55            15,304 okHostCallsSecondary_vh.ttcl
2024/01/25  12:55            14,843 okHostCalls_vh.ttcl
2024/01/25  12:55            13,942 okHost_v.ttcl
2024/01/25  12:55             1,663 okPipeIn_v.ttcl
2024/01/25  12:55             1,567 okPipeOut_v.ttcl
2024/01/25  12:55             1,449 okRegisterBridge_v.ttcl
2024/01/25  12:55             1,611 okTriggerIn_v.ttcl
2024/01/25  12:55             1,992 okTriggerOut_v.ttcl
2024/01/25  12:55             1,495 okWireIn_v.ttcl
2024/01/25  12:55               865 okWireOR_v.ttcl
2024/01/25  12:55             1,567 okWireOut_v.ttcl

 ----hi these are the major ok  features , can u help me inspect, for these ok featrues, there frontpanel api is in what form  ? , and how many of them is utilized in the ok-pyripherals  , in what way   ?

## ?? Assistant

Assistant A.T.: 20261220-08:16:28

Absolutely. This is a useful way to understand the relationship between Opal Kelly's FPGA-side architecture and the Python-side Pyripherals library.

First, an important distinction:

**The `okWireIn`, `okWireOut`, `okTriggerIn`, `okTriggerOut`, `okPipeIn`, and `okPipeOut` names represent FPGA-side FrontPanel endpoint features.** They are not all separate Python libraries or API classes.

There are two sides to investigate:

1. **FPGA side:** How the FrontPanel HDL modules expose registers, triggers and data streams to the host.
2. **Host side:** How the FrontPanel C++/Python API accesses those endpoints, and how Pyripherals uses them.

## 1. Mapping your 14 FPGA-side features to FrontPanel host APIs

Here is the correspondence between the HDL modules you listed and the host-side FrontPanel API.

| FPGA-side HDL feature | Host-side C++ / Python API | Function |
|---|---|---|
| `okWireIn_v` | `SetWireInValue()` / `UpdateWireIns()` | Host writes control values to FPGA |
| `okWireOut_v` | `UpdateWireOuts()` / `GetWireOutValue()` | Host reads FPGA status/data |
| `okTriggerIn_v` | `ActivateTriggerIn()` | Host sends an event to FPGA |
| `okTriggerOut_v` | `UpdateTriggerOuts()` / `IsTriggered()` | Host checks FPGA events |
| `okPipeIn_v` | `WriteToPipeIn()` | Host streams data into FPGA |
| `okPipeOut_v` | `ReadFromPipeOut()` | Host reads streamed data |
| `okBTPipeIn_v` | `WriteToBlockPipeIn()` | Host sends block-based data |
| `okBTPipeOut_v` | `ReadFromBlockPipeOut()` | Host receives block-based data |
| `okRegisterBridge_v` | `WriteRegister()` / `ReadRegister()` | Host accesses bridged FPGA registers |
| `okHost_v` | Internal FrontPanel host interface | Connects host communication to FPGA endpoints |
| `okHostCalls_vh` | Internal HDL host-call definitions | Host interface support definitions |
| `okHostCallsSecondary_vh` | Internal secondary-host definitions | Secondary host interface support |
| `okDualHost_v` | Internal dual-host infrastructure | Supports multiple host interfaces |
| `okWireOR_v` | No direct host API | FPGA-side wire output aggregation |

A key point: `okHost`, `okHostCalls`, and `okDualHost` are infrastructure, not endpoint operations that you call from Python.

## 2. How many are actually used by Pyripherals?

I searched the Python source code in your first ZIP, including `core.py` and the individual peripheral drivers.

<badge color="success">8 of 14 directly represented</badge>

The eight directly represented features are:

1. `okWireIn_v`
2. `okWireOut_v`
3. `okTriggerIn_v`
4. `okTriggerOut_v`
5. `okPipeOut_v`
6. `okBTPipeIn_v`
7. `okBTPipeOut_v`
8. `okRegisterBridge_v`

The other six are not directly invoked as independent features by Pyripherals.

Importantly, this is a count of direct host-side API usage, not proof that all eight HDL modules are instantiated in a particular FPGA bitstream. The Pyripherals ZIP does not contain the complete target FPGA HDL implementation.

## 3. Exactly how Pyripherals uses each of the eight

Let's look at the actual Python implementation.

### A. WireIn — host writes control values

<badge color="success">Used</badge>

In `python/src/pyripherals/core.py`, lines 600–607:

```python
def set_wire(self, address, value, mask=0xFFFFFFFF):
    error_code = self.xem.SetWireInValue(
        address, value, mask
    )
    self.xem.UpdateWireIns()
    return error_code
```

Pyripherals uses this to:
- Set FPGA control registers.
- Configure peripheral operating modes.
- Enable or disable hardware functions.
- Set GPIO and reset signals.

For example, `PIT.py` uses WireIn to implement Wishbone register writes.

### B. WireOut — host reads status values

<badge color="success">Used</badge>

In `core.py`, lines 609–613:

```python
def read_wire(self, address):
    self.xem.UpdateWireOuts()
    return self.xem.GetWireOutValue(address)
```

Used for:
- Reading hardware status.
- Reading peripheral register values.
- Checking FPGA control state.

For example, `I2CController.py` uses WireOut to retrieve received data.

### C. TriggerIn — host sends events

<badge color="success">Used</badge>

In `core.py`, lines 658–666:

```python
def send_trig(self, ep_bit):
    return self.xem.ActivateTriggerIn(
        ep_bit.address,
        ep_bit.bit_index_low
    )
```

Used for:
- Resetting hardware.
- Starting I2C transactions.
- Resetting FIFOs.
- Triggering SPI state machines.

### D. TriggerOut — host checks FPGA events

<badge color="success">Used</badge>

In `core.py`, lines 668–684:

```python
def read_trig(self, ep_bit):
    self.xem.UpdateTriggerOuts()
    return self.xem.IsTriggered(
        ep_bit.address,
        (1 << ep_bit.bit_index_low)
    )
```

Used for:
- Checking whether an operation has completed.
- Checking FIFO status.
- Checking whether ADC data is ready.

For example, `AD7961.py` and `ADCDATA.py` use TriggerOut to monitor FIFO status.

### E. PipeOut — FPGA sends streaming data to host

<badge color="success">Used</badge>

In `core.py`, lines 587–598:

```python
def read_pipe_out(self, addr, data_len=1024):
    buf = bytearray(data_len)
    e = self.xem.ReadFromPipeOut(addr, buf)
    return buf, e
```

Used in:
- `ADCDATA.py`: ADC data acquisition.
- `I2CController.py`: receiving I2C data through a FIFO.

### F. BlockPipeIn — host sends large blocks to FPGA

<badge color="success">Used</badge>

In `DDR3.py`, lines 387–389:

```python
block_pipe_return = self.fpga.xem.WriteToBlockPipeIn(
    epAddr=self.endpoints['BLOCK_PIPE_IN'].address,
    blockSize=DDR3.BLOCK_SIZE,
    data=buf
)
```

Used for transferring data from the host into the FPGA's DDR3 memory system.

### G. BlockPipeOut — FPGA sends large blocks to host

<badge color="success">Used</badge>

In `DDR3.py`, lines 612–619:

```python
read_cnt = self.fpga.xem.ReadFromBlockPipeOut(
    epAddr=self.endpoints['BLOCK_PIPE_OUT'].address,
    blockSize=block_size,
    data=data_buf
)
```

Used for:
- ADC data acquisition from DDR3.
- Reading buffered FPGA data.

### H. RegisterBridge — host accesses FPGA registers

<badge color="success">Used</badge>

For example, `SPIFifoDriven.py`, lines 180–187:

```python
def set_ctrl_reg(self, reg_value):
    self.fpga.xem.WriteRegister(
        self.endpoints['REGBRIDGE_OFFSET'].address,
        reg_value
    )
```

Also used by:
- `AD5453.py`: SPI controller configuration and filter coefficient programming.
- `ADS8686.py`: peripheral register configuration.

This is particularly interesting because the RegisterBridge provides another register-access mechanism besides ordinary WireIn/WireOut.

---

## 4. Overall utilization summary

<box border radius="lg" padding={3} gap={3}>
  <title size="2xl" color="success" tabularNums>8 / 14</title>
  **Directly represented FrontPanel features**
  <box background="surface-tertiary" height="10px" radius="full" clip>
    <box background="#16A34A" height="10px" radius="full" width="57.14%"/>
  </box>
  <text color="secondary" size="xs">57.1% of the 14 listed HDL feature files</text>
  <divider color="subtle"/>
  | Feature group | Directly used |
  |---|---:|
  | Wire endpoints | 2 / 2 |
  | Trigger endpoints | 2 / 2 |
  | Standard Pipe endpoints | 1 / 2 |
  | Block-Throttled Pipe endpoints | 2 / 2 |
  | RegisterBridge | 1 / 1 |
  | Host infrastructure | 0 / 4 |
  | WireOR | 0 / 1 |
</box>

## 5. What is particularly interesting about Pyripherals?

I noticed something important about its design.

Pyripherals does not use just one communication mechanism. It combines several FrontPanel interfaces according to the operation:

<box border radius="lg" padding={3} gap={3}>
  **Control operations**

  <row align="center" gap={2}>
    <badge color="info">WireIn</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Configure FPGA</text>
  </row>
  <row align="center" gap={2}>
    <badge color="info">TriggerIn</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Start / reset operations</text>
  </row>
  <divider color="subtle"/>
  **Status operations**

  <row align="center" gap={2}>
    <badge color="info">WireOut</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Read status values</text>
  </row>
  <row align="center" gap={2}>
    <badge color="info">TriggerOut</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Check completion events</text>
  </row>
  <divider color="subtle"/>
  **Data transfer operations**

  <row align="center" gap={2}>
    <badge color="success">PipeOut</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Read streaming data</text>
  </row>
  <row align="center" gap={2}>
    <badge color="success">BlockPipeIn/Out</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Transfer large data blocks</text>
  </row>
  <divider color="subtle"/>
  **Register access**

  <row align="center" gap={2}>
    <badge color="discovery">RegisterBridge</badge>
    <icon name="arrow-right" color="secondary"/>
    <text weight="medium">Access bridged registers</text>
  </row>
</box>

## 6. My recommendation for your next investigation

If your goal is to understand how to implement an independent FrontPanel-compatible communication layer, I would investigate these three areas in this order:

1. **Wire and Trigger:** Understand how host control and status operations work.
2. **Pipe and BlockPipe:** Understand the data-transfer mechanism, especially FIFO buffering and block sizes.
3. **RegisterBridge:** Understand how FrontPanel accesses FPGA registers through its bridge.

One important distinction for your research: the Python methods tell you *what operations the host requests*, but the HDL endpoint modules tell you *how those requests are handled inside the FPGA*. Neither alone fully describes the underlying USB transport protocol.

That separation is essential if you eventually want to reproduce the FrontPanel functionality independently.

## ?? User

User A.T.: 20261220-08:17:30

hi, , in professional words ,  these ok---- are called what   ?

## ?? Assistant

Assistant A.T.: 20261220-08:19:14

In professional FPGA engineering terminology, these `ok` components are generally called **FrontPanel HDL Endpoint Modules** or **FrontPanel FPGA Interface Endpoints**.

Depending on context, you can use these terms:

| Term | Meaning |
|---|---|
| **FrontPanel HDL Modules** | The official Opal Kelly terminology for the FPGA-side modules |
| **FrontPanel Endpoint Modules** | Modules implementing host-to-FPGA communication endpoints |
| **Host Interface Endpoints** | Emphasizes communication between the PC and FPGA |
| **FPGA Communication Primitives** | A broader engineering description |
| **FrontPanel Endpoint Types** | Refers to WireIn, WireOut, PipeIn, TriggerIn, etc. |

### Recommended professional wording

For your technical documentation or research paper, I recommend:

**"Opal Kelly FrontPanel HDL Endpoint Modules"**

For example:

> The Opal Kelly FrontPanel architecture provides a set of HDL endpoint modules, including WireIn, WireOut, TriggerIn, TriggerOut, PipeIn, PipeOut, BlockPipeIn, BlockPipeOut, and RegisterBridge, enabling host-to-FPGA control, status monitoring, register access, and data transfer.

You can call the collection:

**FrontPanel Endpoint Architecture.**

## ?? User

User A.T.: 20261220-08:19:42

ok , and , can u explain each 's purpose   ?

## ?? Assistant

Assistant A.T.: 20261220-08:19:43

Certainly. The Opal Kelly **FrontPanel HDL Endpoint Modules** provide different communication mechanisms between the host computer (Python/C++) and the FPGA.

A useful way to understand them is to divide them into five functional categories:

1. Control and configuration
2. Status and monitoring
3. Event and interrupt signaling
4. Bulk data transfer
5. Register access and host-interface infrastructure

# 1. Control and configuration endpoints

These allow the host computer to control the FPGA.

## 1.1 `okWireIn`

<badge color="success">Host → FPGA</badge>

**Purpose:** Transfer control values from the host computer to the FPGA.

Think of it as a collection of FPGA control registers.

Typical applications:
- Enable or disable a hardware module.
- Configure operating modes.
- Set clock dividers.
- Configure ADC sampling parameters.
- Control peripheral reset signals.

Example:

```python
dev.SetWireInValue(0x00, 0x01)
dev.UpdateWireIns()
```

This writes a value to WireIn address `0x00`.

**Typical usage:** Configuration and low-bandwidth control.

## 1.2 `okTriggerIn`

<badge color="success">Host → FPGA</badge>

**Purpose:** Send event signals or trigger commands to the FPGA.

Unlike WireIn, which maintains configurable values, TriggerIn is designed for event-like operations.

Typical applications:
- Start ADC acquisition.
- Reset a FIFO.
- Start an SPI transaction.
- Trigger a data-processing operation.
- Initiate a hardware state-machine transition.

Example:

```python
dev.ActivateTriggerIn(0x40, 0)
```

This activates trigger bit 0 at endpoint address `0x40`.

**Typical usage:** One-shot commands and event signaling.

---

# 2. Status and monitoring endpoints

These allow the host to retrieve information from the FPGA.

## 2.1 `okWireOut`

<badge color="info">FPGA → Host</badge>

**Purpose:** Transfer FPGA status and data values to the host.

Typical applications:
- Read ADC configuration status.
- Read peripheral status registers.
- Check hardware operating modes.
- Retrieve counters.
- Monitor FIFO status.

Example:

```python
dev.UpdateWireOuts()
value = dev.GetWireOutValue(0x20)
```

**Typical usage:** Reading relatively small amounts of status or register-like data.

## 2.2 `okTriggerOut`

<badge color="info">FPGA → Host</badge>

**Purpose:** Notify the host that an FPGA-side event has occurred.

Typical applications:
- ADC conversion completed.
- FIFO became full.
- Data acquisition finished.
- Hardware operation completed.
- An error or event condition occurred.

Example:

```python
dev.UpdateTriggerOuts()
status = dev.IsTriggered(0x60, 0x01)
```

**Typical usage:** Event monitoring and completion detection.

One distinction: TriggerOut reports event bits that the host can poll. It should not automatically be understood as a conventional operating-system interrupt.

---

# 3. Data-transfer endpoints

These are particularly important for high-speed FPGA applications.

## 3.1 `okPipeIn`

<badge color="success">Host → FPGA</badge>

**Purpose:** Transfer a continuous stream of data from the host to the FPGA.

Typical applications:
- Upload waveform samples.
- Send signal-processing coefficients.
- Transfer configuration tables.
- Send image data.
- Supply data to an FPGA processing pipeline.

Host API:

```python
dev.WriteToPipeIn(
    endpoint,
    data
)
```

**Typical usage:** Streaming data into FPGA logic.

## 3.2 `okPipeOut`

<badge color="info">FPGA → Host</badge>

**Purpose:** Transfer a continuous stream of data from the FPGA to the host.

Typical applications:
- ADC sample acquisition.
- FPGA-generated waveform data.
- Digital signal-processing results.
- Sensor measurements.
- FIFO data extraction.

Host API:

```python
dev.ReadFromPipeOut(
    endpoint,
    buffer
)
```

**Typical usage:** Streaming data out of FPGA logic.

## 3.3 `okBTPipeIn` (Block-Throttled Pipe In)

<badge color="success">Host → FPGA</badge>

**Purpose:** Transfer large blocks of data from the host to the FPGA, using block-based transfer and FPGA-side throttling.

The important feature is that the FPGA can indicate whether it is ready to accept another block.

Typical applications:
- Upload large data arrays.
- Write FPGA DDR3 memory.
- Transfer large waveform datasets.
- Bulk configuration uploads.

Host API:

```python
dev.WriteToBlockPipeIn(
    endpoint,
    block_size,
    data
)
```

**Typical usage:** High-volume host-to-FPGA data transfer.

## 3.4 `okBTPipeOut` (Block-Throttled Pipe Out)

<badge color="info">FPGA → Host</badge>

**Purpose:** Transfer large blocks of data from FPGA to host, with FPGA-side throttling.

Typical applications:
- Read FPGA DDR3 memory.
- Acquire large ADC datasets.
- Retrieve buffered sensor data.
- Transfer large processing results.

Host API:

```python
dev.ReadFromBlockPipeOut(
    endpoint,
    block_size,
    buffer
)
```

**Typical usage:** High-volume FPGA-to-host data acquisition.

<box border radius="lg" padding={3} gap={2}>
  **Pipe vs. Block-Throttled Pipe**

  | Feature | Pipe | Block-Throttled Pipe |
  |---|---|---|
  | Transfer style | Stream | Block-based |
  | Block-level throttling | No | Yes |
  | Typical purpose | Streaming | Large buffered transfers |
  | Host API | `ReadFromPipeOut()` | `ReadFromBlockPipeOut()` |
  | FPGA flow control | Application-dependent | Block-level readiness |

  <text color="secondary" size="xs">Block-throttled transfers use defined block sizes and endpoint-specific constraints.</text>
</box>

---

# 4. Register access endpoint

## 4.1 `okRegisterBridge`

<badge color="discovery">Host ↔ FPGA</badge>

**Purpose:** Provide a bridge between FrontPanel host transactions and an FPGA-side register interface.

Unlike WireIn/WireOut, which expose endpoint values, RegisterBridge is designed for register-oriented transactions.

Typical applications:
- Access Wishbone registers.
- Configure peripheral controllers.
- Read and write FPGA control registers.
- Access internal hardware subsystems.
- Communicate with memory-mapped peripheral interfaces.

Host API examples:

```python
dev.WriteRegister(address, value)

value = dev.ReadRegister(address)
```

**Typical usage:** Structured register access to FPGA subsystems.

This is particularly interesting in Pyripherals because its peripheral drivers use register-oriented abstractions.

---

# 5. Host-interface infrastructure modules

These modules are different from the endpoints above. They support the underlying FrontPanel FPGA-side communication architecture.

## 5.1 `okHost`

**Purpose:** Main FPGA-side host interface infrastructure.

It connects the FrontPanel host communication interface to the endpoint logic inside the FPGA.

Think of it as the central communication infrastructure.

## 5.2 `okHostCalls`

**Purpose:** Provide HDL definitions and support logic for host communication operations.

It supports communication between the FrontPanel host interface and FPGA-side endpoint modules.

## 5.3 `okHostCallsSecondary`

**Purpose:** Provide additional host-call definitions for secondary host-interface arrangements.

It is part of the infrastructure for configurations involving multiple host interfaces.

## 5.4 `okDualHost`

**Purpose:** Support dual-host interface architectures.

It provides infrastructure for designs that need to accommodate multiple host interfaces.

## 5.5 `okWireOR`

**Purpose:** Combine multiple FPGA endpoint output signals into a shared host-interface signal.

This is FPGA-side signal aggregation, not a host API operation.

---

# 6. Complete summary table

Here is the consolidated classification of all 14 modules you listed.

| Module | Direction | Primary purpose | Category |
|---|---|---|---|
| `okWireIn` | Host → FPGA | Write control values | Control |
| `okWireOut` | FPGA → Host | Read status values | Monitoring |
| `okTriggerIn` | Host → FPGA | Send event commands | Control |
| `okTriggerOut` | FPGA → Host | Report event conditions | Monitoring |
| `okPipeIn` | Host → FPGA | Stream data into FPGA | Data transfer |
| `okPipeOut` | FPGA → Host | Stream data out of FPGA | Data transfer |
| `okBTPipeIn` | Host → FPGA | Transfer throttled data blocks | Data transfer |
| `okBTPipeOut` | FPGA → Host | Transfer throttled data blocks | Data transfer |
| `okRegisterBridge` | Host ↔ FPGA | Access FPGA register interfaces | Register access |
| `okHost` | Internal | Main host-interface infrastructure | Infrastructure |
| `okHostCalls` | Internal | Host-call definitions | Infrastructure |
| `okHostCallsSecondary` | Internal | Secondary host-call definitions | Infrastructure |
| `okDualHost` | Internal | Dual-host support | Infrastructure |
| `okWireOR` | Internal | Aggregate endpoint output signals | Infrastructure |

# 7. How they fit into a typical FPGA system

<AsyncImage query="Opal Kelly FrontPanel FPGA host interface wire trigger pipe block pipe architecture diagram" aspectRatio="16:9" width="100%" fit="contain"/>

Imagine you are building an FPGA-based ADC acquisition system.

The communication sequence might look like this:

<box border radius="lg" padding={3} gap={2}>
  <list connector="solid" marker="number" gap={2}>
    <list-item>
      **Configure ADC**

      `okWireIn`

      Host configures ADC sampling parameters.
    </list-item>
    <list-item>
      **Start acquisition**

      `okTriggerIn`

      Host sends the acquisition-start command.
    </list-item>
    <list-item>
      **Monitor acquisition**

      `okTriggerOut` / `okWireOut`

      Host checks acquisition completion and status.
    </list-item>
    <list-item>
      **Transfer acquired samples**

      `okBTPipeOut`

      FPGA transfers buffered ADC data to the host.
    </list-item>
    <list-item>
      **Analyze samples**

      Python processes the received data using NumPy and SciPy.
    </list-item>
  </list>
</box>

# 8. My engineering recommendation

If you are documenting or studying the FrontPanel architecture, I would organize your research into these four main interfaces:

| Interface family | Main responsibility |
|---|---|
| Wire Interface | Low-bandwidth control and status |
| Trigger Interface | Event signaling |
| Pipe Interface | Bulk and streaming data transfer |
| RegisterBridge Interface | Memory-mapped/register-oriented access |

The remaining modules (`okHost`, `okHostCalls`, `okHostCallsSecondary`, `okDualHost`, `okWireOR`) belong to the supporting FPGA-side host-interface infrastructure.

**One important research distinction:** These are logical communication interfaces, not five independent physical USB protocols. They are different ways of exposing FPGA functionality through the FrontPanel host communication system.

## Attachments

- ok-pyripherals-main.zip
- ok-opalkelly-design-resources-main.zip
