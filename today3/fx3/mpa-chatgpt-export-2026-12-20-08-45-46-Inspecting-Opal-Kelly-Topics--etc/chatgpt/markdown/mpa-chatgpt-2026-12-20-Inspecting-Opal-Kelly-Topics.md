# Inspecting Opal Kelly Topics

> Platform: chatgpt · Model: auto · Updated: 2026-12-20T00:35:17.850Z

## ?? User

User A.T.: 20261220-08:27:12

hi if possible , can u help me inspect and give an ver very thorough treatment  this is addresssing what kinds of topics about opal kelly 's device ?

## ?? Assistant

Assistant A.T.: 20261220-08:28:48

[L1] <PARSED TEXT FOR PAGE: 1 / 112>
Use ref_id "turn0file0" to reference this file. For broad questions or unknown locations, retrieve relevant chunks with `files.search` scoped to this file. Use `files.find` only for exact text, and use `files.read` for a known range or to expand relevant results. Full file size: 112 pages, 5714 file lines.

[L2]                                                                    Opal Kelly




[L7] FrontPanel™
[L8] A new way to control and observe FPGA designs
[L9] through virtual instruments on your PC.




[L14] Opal Kelly’s FrontPanel software is designed to provide controllability and observability for FPGA de-
[L15] signs. It’s unique design allows users to describe their own control panels using industry-standard XML
[L16] descriptions of components such as LEDs, hex displays, push buttons, toggle buttons, triggers, and so
[L17] on. The components then connect to endpoints within the user’s FPGA design. Once connected, the
[L18] interface details are transparent. FrontPanel handles all interaction between the virtual controls and
[L19] the FPGA internals. In the end, FrontPanel eliminates the time and effort of interfacing to a design and
[L20] greatly assists in the external controllability and observability of that design.


[L22] <PARSED TEXT FOR PAGE: 2 / 112>

[L23] Software, documentation, samples, and related materials are

[L25] Copyright © 2005-2015 Opal Kelly Incorporated.

[L27] Opal Kelly Incorporated
[L28] Portland, Oregon
[L29] http://www.opalkelly.com


[L32] All rights reserved. Unauthorized duplication, in whole or part, of this document by any means except for brief
[L33] excerpts in published reviews is prohibited without the express written permission of Opal Kelly Incorporated.

[L35] Opal Kelly, the Opal Kelly Logo, and FrontPanel are trademarks of Opal Kelly Incorporated.

[L37] Linux is a registered trademark of Linus Torvalds. Microsoft and Windows are both registered trademarks of
[L38] Microsoft Corporation. All other trademarks referenced herein are the property of their respective owners and no
[L39] trademark rights to the same are claimed.



[L43] Revision History:
[L44]  Date           Description
[L45]  20101201       Initial release with both USB and PCI Express.
[L46]  20101211       Fixed USB BTPipeOut timing diagram.
[L47]  20111221       Added note about 32-bit and 64-bit API usage.
[L48]  20120103       Added QNX application note.
[L49]  20120313       Updated PCIe performance metrics.
[L50]  20120608       Updates with USB 3.0.
[L51]  20121002       Fix typo in QNX section.
[L52]  20121003       FrontPanel Interface Update.
[L53]  20121112       Additional information about wrapper APIs.
[L54]  20130117       Fixed direction in the USB 3.0 okRegisterBridge pinout table.
[L55]  20130409       Removed references to GetDeviceListID().
[L56]  20130810       Added command line arguments.
[L57]  20130918       Added documentation for okFilePipe blocksize parameter.
[L58]  20131114       Additional information on Registers API. Added Device Sensors and Device Settings APIs.
[L59]  20140505       Change references to okFrontPanelDLL.cpp to the new import library style.
[L60]  20140808       Fix several typos.
[L61]  20141220       Remove reference to okFrontPanel.cpp.
[L62]  20150120       Added new Simulation Sample.
[L63]  20150126       Updated 32-bit / 64-bit architecture notes.
[L64]  20150309       Updated FrontPanel Application notes and screenshots.


[L66] <IMAGE FOR PAGE: 2 / 112>

![](sediment://670fec057da8c98#file_00000000130881fdaf4268cbfd50437c#p_0.dcf08138c4.jpg)

[L67] <PARSED TEXT FOR PAGE: 3 / 112>

[L68]                                                                                                             Contents

[L70] An Introduction to FrontPanel. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 7
[L71]     Terminology. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  7
[L72]     Basic Functionality . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  8
[L73]         Peripheral Configuration. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  8
[L74]     Flexibility Outside the Design. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  8
[L75]         Controllability . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  9
[L76]         Observability. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  9
[L77]     XML and FrontPanel Components. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  9
[L78]     HDL Endpoints . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  10
[L79]     Application Programmer’s Interface (API). . . . . . . . . . . . . . . . . . . . . . . . . . . . .  10
[L80] Designing with FrontPanel . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 11
[L81]     Endpoints . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  11
[L82]         Wires . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  13
[L83]         Triggers. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 13
[L84]         Pipes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  13
[L85]         Block-Throttled Pipes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  14
[L86]         Registers . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  14
[L87]     Components. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  14
[L88]     Performance Notes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  14
[L89]         Wires and Triggers. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  15
[L90]         Pipes (Bulk Transfers) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  15
[L91]         Block-Throttled Pipes (Bulk Transfers). . . . . . . . . . . . . . . . . . . . . . . . . . . .  16
[L92]         Isochronous Transfers? . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  17
[L93] Application Programmer’s Interface . . . . . . . . . . . . . . . . . . . . . . . . . . 19
[L94]         API Reference Guide. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  19
[L95]         Samples. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  20
[L96]     Organization. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  20
[L97]     Loading the Library. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  20
[L98]     The okCFrontPanel Class. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  21
[L99]         Device Interaction (USB and PCI Express) . . . . . . . . . . . . . . . . . . . . . . . .  21
[L100]         Device Configuration . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  22
[L101]         FPGA Communication . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  22
[L102]     Communicating with Multiple Devices . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  23
[L103]         Querying Attached Devices . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  23
[L104]         Connecting to a Specific Device. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  24
[L105]     PLL Configuration. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  24
[L106]         Preset PLL Configuration. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  24
[L107]         Software PLL Configuration. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  24
[L108]     System Flash (USB 3.0). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  24
[L109]     API Communication . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  25
[L110]         Wires . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  25
[L111]         Triggers. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 25
[L112]         Pipes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  26
[L113]         Block-Throttled Pipes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  26
[L114]         Registers (USB 3.0). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  27
[L115]     Reset Profiles (USB 3.0 Only) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  27
[L116]     Device Sensors (USB 3.0 Only). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  28
[L117]         GetDeviceSensors API. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  29
[L118]         Device Sensor Parameters. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  29
[L119]     Device Settings (USB 3.0 Only). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  30
[L120]         Persistent Settings. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  30


[L122] <PARSED TEXT FOR PAGE: 4 / 112>

[L123]         Non-Persistent Settings. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  30
[L124]         Setting Store. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  31
[L125]     FrontPanel API Example Usage. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  31
[L126]     Regarding Device Ownership (Multithread or Multiprocess Access) . . . . . . . .  31
[L127]     32-bit and 64-bit Architectures . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  32
[L128]         Windows DLL Usage . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  32
[L129]     Wrapped APIs. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  32
[L130]         Getters and Setters . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  32
[L131]         Data Types. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  33
[L132]     Python API . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  34
[L133]         Required Files . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  34
[L134]         Example Usage . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  34
[L135]     Java API. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  34
[L136]         Required Files . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  34
[L137]         Example Usage . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  35
[L138]     C# API. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  35
[L139]         Required Files . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  36
[L140]         Example Usage . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  36
[L141]     FrontPanel DLL. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  36
[L142]         QNX Usage . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  37
[L143]         Example Usage (C/C++) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  37
[L144]         Example Usage (Matlab) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  39
[L145]     Matlab API. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  40
[L146]         DLL Header File. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  40
[L147]         Support Status. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  40
[L148] HDL Modules. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 41
[L149]     Endpoint Types. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  41
[L150]         Endpoint Addresses. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  42
[L151]         Register Bridge (USB 3.0 Only). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  42
[L152]     Endpoint Data Widths. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  42
[L153]     Host Interface Clock Speed . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  42
[L154]     Building FPGA Projects with FrontPanel HDL Modules . . . . . . . . . . . . . . . . . .  43
[L155] HDL Modules - USB 2.0. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 45
[L156]     XEM3001v1 Note. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  45
[L157]     FPGA Resource Requirements. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  45
[L158]     Wire-OR . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  46
[L159]     The Host Interface . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  46
[L160]         okHost . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  46
[L161]         okWireIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  47
[L162]         okWireOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  48
[L163]         okTriggerIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  48
[L164]         okTriggerOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  49
[L165]         okPipeIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  49
[L166]         okPipeOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  50
[L167]         okBTPipeIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  51
[L168]         okBTPipeOut . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  51
[L169] HDL Modules - USB 3.0 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 53
[L170]     FPGA Resource Requirements. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  53
[L171]     Wire-OR . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  53
[L172]     The Host Interface . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  54
[L173]         okHost . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  54
[L174]         okWireIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  55
[L175]         okWireOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  56
[L176]         okTriggerIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  56
[L177]         okTriggerOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  56
[L178]         okPipeIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  57
[L179]         okPipeOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  58
[L180]         okBTPipeIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  58


[L182] <PARSED TEXT FOR PAGE: 5 / 112>

[L183]           okBTPipeOut . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  59
[L184]           okRegisterBridge . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  60
[L185] HDL Modules - PCI Express. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 63
[L186]     FPGA Resource Requirements. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  63
[L187]     Wire-OR . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  63
[L188]     The Host Interface . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  64
[L189]         okHost . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  64
[L190]         okWireIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  65
[L191]         okWireOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  65
[L192]         okTriggerIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  66
[L193]         okTriggerOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  66
[L194]         okPipeIn. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  67
[L195]         okPipeOut. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  68
[L196] Using the FrontPanel Application . . . . . . . . . . . . . . . . . . . . . . . . . . . . 71
[L197]     Main Window . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  71
[L198]         Load a FrontPanel Profile. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  72
[L199]         FPGA Configuration Download. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  72
[L200]         Device Setup . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  73
[L201]         Flash Programming Tool. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  74
[L202]     Device Sensors Panel. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  74
[L203]     PLL Configuration (CY22150). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  75
[L204]         VCO Setup. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  75
[L205]         Divider #1 and #2. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  75
[L206]         Outputs. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  75
[L207]         EEPROM Read . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L208]         EEPROM Write. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L209]         Apply. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L210]         Example PLL Configurations . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L211]     PLL Configuration (CY22393). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L212]     Preferences. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  76
[L213]         Wire Update Rate. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  77
[L214]         Configure PLL Before FPGA Download. . . . . . . . . . . . . . . . . . . . . . . . . . .  77
[L215]         Show Panels in Taskbar. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  77
[L216]         Enable Asynchronous Transfers (USB devices only). . . . . . . . . . . . . . . . .  77
[L217]     Command Line Arguments. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  77
[L218]         Loading a Bitfile . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  78
[L219]         Loading a FrontPanel Profile . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  78
[L220]         Selecting a Device by Serial Number. . . . . . . . . . . . . . . . . . . . . . . . . . . . .  78
[L221] Component XML. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 79
[L222]     XML. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  79
[L223]        Basic Structure for FrontPanel. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  79
[L224]        Comments . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  80
[L225]        Start-Tags and End-Tags . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  80
[L226]        Case Sensitivity . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  80
[L227]     Element Data Types. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  81
[L228]     Component Types. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  81
[L229]        okStaticText . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  82
[L230]        okStaticBox. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  82
[L231]        okPushbutton (Wire In). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  82
[L232]        okToggleButton (Wire In) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  83
[L233]        okToggleCheck (Wire In) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  83
[L234]        okDigitEntry (Wire In). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  84
[L235]        okSlider (Wire In). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  85
[L236]        okCombobox (Wire In). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  85
[L237]        okLED (Wire Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  86
[L238]        okHex (Wire Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  86
[L239]        okDigitDisplay (Wire Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  87
[L240]        okGauge (Wire Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  88


[L242] <PARSED TEXT FOR PAGE: 6 / 112>

[L243]           okTriggerButton (Trigger In). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  88
[L244]           okTriggerSound (Trigger Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  89
[L245]           okTriggerLog (Trigger Out). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  89
[L246]           okTriggerMessage (Trigger Out) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  89
[L247]           okFilePipe (Pipe In, Pipe Out, Trigger In). . . . . . . . . . . . . . . . . . . . . . . . . .  90
[L248]           okPLL22150. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  91
[L249]           okPLL22393. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  92
[L250]           okKeyPanel (Wire In, Trigger In) . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  93
[L251] FrontPanel Host Simulation. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 97
[L252]     System Simulation Model. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  97
[L253]     Simulation Requirements. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  98
[L254]         Limitations . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  98
[L255]     Test Fixture Simulation Requirements . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  98
[L256]         Reset . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  99
[L257]         Simulating Pipes. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  99
[L258]     Simulation Sample . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  99
[L259]         Required Files . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  99
[L260]         Running the Simulation . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  100
[L261]         Analyzing the Results. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  101
[L262]         Simulation Accuracy. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  101
[L263] Appendix A: A Simple Example. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 103
[L264]     Toplevel Description. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  104
[L265]         Target Logic . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  104
[L266]         FrontPanel Interface Modules . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  105
[L267]     FrontPanel XML Description. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  105
[L268]         okPanel. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  105
[L269]         okToggleButton. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  106
[L270]         okLED. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  106
[L271]         okDigitEntry and okDigitDisplay. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  106
[L272]     Other Samples . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  106
[L273] Appendix B: The Counters Sample. . . . . . . . . . . . . . . . . . . . . . . . . . . 109
[L274]     Hardware Description. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  109
[L275]         Counter #1. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  110
[L276]         Counter #2. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  110
[L277]     Endpoints . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  111
[L278]         Wire In (0x00). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  111
[L279]         Trigger In (0x40). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  111
[L280]         Wire Out (0x20, 0x21, and 0x22). . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  111
[L281]     FrontPanel Components. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  112
[L282]         Panel 1: Counters Example. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  112
[L283]         Panel 2: Pushbuttons. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  112


[L285] <PARSED TEXT FOR PAGE: 7 / 112>

[L286]                                                                               FrontPanel User’s Manual




[L291]                        An Introduction to FrontPanel




[L296]          FrontPanel is a software platform designed to make FPGA integration easier, more productive,
[L297]          more powerful, and more configurable. Most importantly, FrontPanel provides the basic func-
[L298]          tionality required to configure and interface to the hardware including the FPGA and peripherals
[L299]          on-board. After FPGA configuration, the host interface (USB or PCI Express) switches from a
[L300]          high-speed download port to active communication with FrontPanel allowing you to interface and
[L301]          control your FPGA design from within a single application. By virtualizing many common controls
[L302]          found on typical evaluation (or prototyping) boards, FrontPanel enables far greater flexibility and
[L303]          capability than pure hardware-based approaches.

[L305]          The FrontPanel SDK (Software Development Kit) is a flexible API (Application Programmer’s
[L306]          Interface) providing all the benefits of FrontPanel to your own custom application. These benefits
[L307]          include:

[L309]               •   Device discovery and enumeration
[L310]               •   FPGA configuration
[L311]               •   FPGA communication using wires, triggers, pipes
[L312]               •   Abstraction to a common development platform for both USB and PCI Express devices

[L314] Terminology
[L315]          Collectively, “FrontPanel” describes several components that make up the FrontPanel environ-
         ment:

[L318]               •   “FrontPanel SDK” - Refers to the software development kit - the HDL, API, and docu-
[L319]                   mentation collectively.




[L324]                                        www.opalkelly.com                                                  7


[L326] <PARSED TEXT FOR PAGE: 8 / 112>

[L327] FrontPanel User’s Manual

[L329]                  •   “FrontPanel HDL” - HDL modules you design into your FPGA hardware that makes your
[L330]                      design “FrontPanel Enabled” and allows it to communicate with the PC.
[L331]                  •   “FrontPanel Firmware” - Firmware running on the module’s microcontroller that provides
[L332]                      the conduit for FPGA/PC communication.
[L333]                  •   “FrontPanel API” - A complete programmer’s interface allowing you to design custom PC
[L334]                      applications that communicate with your FrontPanel Enabled hardware.
[L335]                  •   “FrontPanel Application” - A flexible software application providing virtual instrumentation
[L336]                      to your hardware such as LEDs, hex displays, numeric entry, pushbuttons, and so on.

[L338] Basic Functionality
[L339]              FrontPanel is, most importantly, support software for Opal Kelly’s FPGA integration modules.
[L340]              In that role, FrontPanel allows you to quickly and easily download FPGA configuration files via
[L341]              USB or PCI Express to a target device. Once the configuration file is downloaded, the device
[L342]              now takes on that design’s personality and is ready for use. If desired, FrontPanel’s role is now
[L343]              complete.

[L345]       Peripheral Configuration
[L346]              Opal Kelly XEM devices contain additional peripherals to integrate FPGAs into your projects.
[L347]              PLLs, audio CODECs, Flash memory, and other peripherals can benefit from the simple, single-
[L348]              source configuration that FrontPanel offers. PLL outputs are independently configurable through
[L349]              easy-to-use setup dialogs. Flash memory can be programmed, cleared, and reprogrammed in a
[L350]              variety of ways and audio CODECs can be setup for different configurations.


[L353] Flexibility Outside the Design
[L354]              FPGAs and other programmable logic devices have allowed engineers the unique opportunity
[L355]              to construct complete hardware designs within the confines of a logic device. Unfortunately, this
[L356]              means that many of the tools engineers typically employ to debug such designs such as oscil-
[L357]              loscopes, LEDs, switches, and buttons are limited to viewing signals brought out to the external
[L358]              pins of the device. FrontPanel takes these ideas closer to the realm of flexible logic devices
[L359]              and makes them likewise flexible. In the end, however, FrontPanel provides controllability and
[L360]              observability to your designs, reducing development time and putting a new face on your proto-
[L361]              types.




[L366] 8                                          www.opalkelly.com


[L368] <PARSED TEXT FOR PAGE: 9 / 112>

[L369]                                                                                                   FrontPanel User’s Manual



[L373]             FrontPanel Software on PC                                                        FPGA


[L376]                                                          USB          Host Interface
[L377]                                                                                                          User Design
[L378]                                            USB Cable   uController

[L380]                                                                               Endpoint (Wire Out)

[L382]                                                                               Endpoint (Wire Out)
                                      XML:
[L384]                                       <object class="pushbutton">
[L385]                                          <label>Start</label>                  Endpoint (Wire In)
[L386]                                          <position>10,10</position>
[L387]                                          <size>80,20</size>
[L388]                                          <endpoint>0x08</endpoint>               Endpoint (...)
[L389]                                          <bit>3</bit>
[L390]                                       </object>


[L393]                       Verilog: (or VHDL)
[L394]                       okWireIn startEP(...,
[L395]                          .ep_addr(8’h08), .ep_data(buttonwire));




[L400]     Controllability
[L401]            Any prototype or experiment invariably requires some level of control. Typically, devices such as
[L402]            pushbuttons, DIP switches, rotary devices, or keypads are used. With most prototype systems,
[L403]            however, what is provided is nearly never enough; you can always use one more button or switch
[L404]            to select a different mode. Typically, the problem is solved by rebuilding the design with a differ-
[L405]            ent mode or multiplexing the use of the available inputs.

[L407]            FrontPanel offers another solution. With a simple change in a couple files, new virtual buttons
[L408]            and switches can be added quickly and connected to the proper points in your design.

[L410]     Observability
[L411]            Prototypes also require some level of observability, usually offered in the form of LEDs, hexa-
[L412]            decimal displays, and LCDs or sampled externally by oscilloscopes and logic analyzers. Again,
[L413]            however, there is the problem of limited resources in the typical prototype system. Only so many
[L414]            LEDs and displays are present on an I/O board, so the problem is remedied by adding more I/O
[L415]            boards or multiplexing the use of the current lot.

[L417]            FrontPanel’s flexibility means you can display all sorts of information, in real-time, about the state
[L418]            of any number of signals in your design. It’s like having an I/O board that allows you to add and
[L419]            remove components at will without taking up valuable pins on the FPGA.


[L422] XML and FrontPanel Components
[L423]            XML is the eXtensible Markup Language used in the latest generation of software applications
[L424]            and other forms of markup (such as XHTML). It is simply a way to describe data that can be ma-
[L425]            nipulated by any XML-supporting editor and in a platform-agnostic way. At its core, XML is just a
[L426]            text file containing tags which correspond to nodes of a tree. Each node can have properties and
[L427]            values.

[L429]            FrontPanel interfaces are described using XML tags so they can be read and written with any
[L430]            standard text editor. This means that adding components to your virtual “I/O board” is as easy
[L431]            as adding a few lines to a text file. It also means that as FrontPanel grows in its capabilities, the


[L434]                                                  www.opalkelly.com                                                      9


[L436] <IMAGE FOR PAGE: 9 / 112>

![](sediment://872bf51b5a95bcb#file_00000000130881fdaf4268cbfd50437c#p_1.ba26495943.jpg)

[L437] <PARSED TEXT FOR PAGE: 10 / 112>

[L438] FrontPanel User’s Manual

[L440]              interface descriptions will be forward (and backward) compatible. As additional functionality is
[L441]              added to FrontPanel, you will be able to take advantage of it by simply adding to your current
[L442]              projects.


[L445] HDL Endpoints
[L446]              On the FPGA side of the interface, “Endpoints” are used to connect FrontPanel components to
[L447]              signals in your design. These endpoints work just like any external pin. You simply connect the
[L448]              signals you want to control or observe to the endpoint ports. Then, connect the endpoint mod-
[L449]              ules to a shared bus and place a Host Interface module on that same shared bus. The Host In-
[L450]              terface along with FrontPanel software and drivers take care of the rest. Signals within the FPGA
[L451]              are immediately visible within FrontPanel and FrontPanel can now control any input endpoints
[L452]              you’ve connected.

[L454]              Additional endpoints can be added at any time simply by instantiating additional endpoint mod-
[L455]              ules. The modules are designed to consume very little FPGA resources so the effect on your
[L456]              design is minimal.


[L459] Application Programmer’s Interface (API)
[L460]              Beyond the relatively basic instruments available within the FrontPanel Application, programmers
[L461]              can communicate with their HDL endpoints from their own software. In addition to the wires and
[L462]              triggers that populate a FrontPanel XML user interface, your custom applications can easily send
[L463]              and retrieve bulk data at HighSpeed USB or PCI Express throughput. This functionality broad-
[L464]              ens the application base of Opal Kelly integration modules to areas such as image capture, data
[L465]              acquisition, FPGA co-processing, signal generation and many others.

[L467]              The majority of Opal Kelly integration applications involve the use of the API in some form. Cus-
[L468]              tomers use the API on Windows, Linux, and Apple (Mac) platforms. Some customers use our
[L469]              DLL directly within their C or C++ application. Some use our pre-built wrappers for C#, Python,
[L470]              Java, and Ruby. Others build wrappers for their own languages such as VisualBasic. Still others
[L471]              use our DLL from within third-party application software such as Matlab or LabVIEW.




[L476] 10                                         www.opalkelly.com


[L478] <PARSED TEXT FOR PAGE: 11 / 112>

[L479]                                                                                     FrontPanel User’s Manual




[L484]                                      Designing with FrontPanel




[L489]             FrontPanel’s main purpose is to move data between your PC and your FPGA in order to provide
[L490]             a convenient and effective way for you to work with the design. FrontPanel was designed to in-
[L491]             terface simply and easily with new and existing FPGA designs in a way which is powerful enough
[L492]             to apply to a large number of interface methods, yet simple enough to apply to a design in min-
[L493]             utes. More importantly, FrontPanel attempts to make the specific implementation of the physical
[L494]             interface (USB or PCI Express, depending on your device) disappear so that those details don’t
[L495]             get in the way of your work.

[L497]             FrontPanel introduces the concept of “endpoints” to your FPGA design. An endpoint is a bundle
[L498]             of interconnect internal to your design that transports data to or from the PC in some fashion. In
[L499]             many cases, the endpoint can be created from an existing signal in your design which you want
[L500]             to observe in FrontPanel. In other cases, you will create an endpoint to perform a specific data
[L501]             transfer.

[L503]             When using the FrontPanel Application, “Components” are the corresponding PC-side interface
[L504]             to an endpoint in the FPGA. Components may correspond to a single bit on an endpoint or to
[L505]             several endpoints. For example, an okTriggerButton activates a single bit on a Trigger In end-
[L506]             point. In contrast, a field that allows you to enter or display a number spanning more than 256
[L507]             would map to multiple endpoints.

[L509]             When using the FrontPanel SDK in your own application, the API methods are the corresponding
[L510]             PC-side interface to an endpoint in the FPGA.


[L513] Endpoints
[L514]             In FrontPanel, an endpoint is either a Wire, Trigger, or Pipe, and is either directed in or out of
[L515]             your design. By way of definition, the endpoint will always be labelled from the perspective of


[L518]                                            www.opalkelly.com                                                     11


[L520] <PARSED TEXT FOR PAGE: 12 / 112>

[L521] Front
The file is too long and its contents have been truncated.


## ?? Assistant

Assistant A.T.: 20261220-08:28:51

Absolutely. I have identified the uploaded document:

**Opal Kelly – FrontPanel User's Manual (Revision 2015, 112 pages).**

This is a fairly comprehensive technical manual, not merely a description of the Opal Kelly USB device. It covers the architecture connecting the PC, Opal Kelly hardware, FPGA logic, host software, and FPGA-side HDL interface.

One particularly important distinction for your reverse-engineering work is that the manual addresses **three different layers**:

1. **Physical/device layer:** USB 2.0, USB 3.0 and PCI Express interfaces, device firmware, FPGA configuration and peripheral configuration.
2. **FPGA/RTL layer:** FrontPanel HDL modules, endpoint architecture, WireIn, WireOut, TriggerIn, TriggerOut, PipeIn, PipeOut and Register Bridge.
3. **PC/software layer:** FrontPanel application, XML control panels, C/C++ API, Python bindings, device enumeration, configuration and data transfers.

The manual also contains simulation instructions and complete example FPGA designs. These are particularly useful if your objective is to reproduce the FPGA-side functionality without relying on the original Opal Kelly HDL implementation.

I'll separate what the document explicitly specifies from what can be inferred architecturally.

# 1. Overall scope of the manual

The document is organized into approximately 12 major technical subject areas.

| Subject | Printed pages | What it addresses |
|---|---:|---|
| FrontPanel introduction | 7–10 | Overall architecture and operating principles |
| FPGA endpoint architecture | 11–17 | Wires, triggers, pipes, registers |
| Host API | 19–40 | PC software and device operations |
| General HDL modules | 41–43 | Endpoint architecture and integration |
| USB 2.0 HDL | 45–52 | Host interface and endpoint implementations |
| USB 3.0 HDL | 53–61 | Higher-width interfaces and Register Bridge |
| PCIe HDL | 63–69 | PCIe-specific FPGA interface |
| FrontPanel desktop application | 71–78 | Device management and FPGA configuration |
| XML component descriptions | 79–96 | Virtual control panel construction |
| Host simulation | 97–101 | Simulating PC-to-FPGA communication |
| Simple example | 103–107 | Complete basic FrontPanel design |
| Counters example | 109–112 | More sophisticated control and observation |

This manual is primarily about the FrontPanel ecosystem rather than the detailed electronics of one particular Opal Kelly board. It references several XEM products and different interface generations. The exact FPGA model, physical pin assignments, and board circuitry require the corresponding individual device manual. <FileCite ref_id="turn1file0"/>

# 2. Physical device and overall hardware architecture

This is one of the most important subjects.

The manual describes FrontPanel as a combination of four cooperating elements:

<box border radius="lg" padding={3} gap={3}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **PC HOST**

    <text color="secondary" size="sm">FrontPanel application / custom C++ / Python / Java / C# software</text>
  </box>
  <box align="center" gap={1}>
    <icon name="arrow-up-down" color="secondary" size="xl"/>
    <text color="secondary" size="xs">FrontPanel API and device driver</text>
  </box>
  <box background="rgba(16,185,129,0.10)" radius="md" padding={3} align="center">
    **Opal Kelly device bridge**

    <text color="secondary" size="sm">USB microcontroller or PCIe bridge</text>
    <text color="secondary" size="xs">Device firmware provides the communication conduit</text>
  </box>
  <box align="center" gap={1}>
    <icon name="arrow-up-down" color="secondary" size="xl"/>
    <text color="secondary" size="xs">Physical host interface</text>
  </box>
  <box background="rgba(245,158,11,0.10)" radius="md" padding={3} align="center">
    **FPGA HOST INTERFACE**

    <text color="secondary" size="sm">okHost / device-specific pre-synthesized core</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box border radius="md" padding={3} align="center">
    **FRONTPANEL ENDPOINTS**

    <grid columns={3} gap={2}>
      <grid-item background="rgba(59,130,246,0.09)" radius="sm" padding={2}>
        <text weight="semibold" textAlign="center" size="sm">Wires</text>
      </grid-item>
      <grid-item background="rgba(59,130,246,0.09)" radius="sm" padding={2}>
        <text weight="semibold" textAlign="center" size="sm">Triggers</text>
      </grid-item>
      <grid-item background="rgba(59,130,246,0.09)" radius="sm" padding={2}>
        <text weight="semibold" textAlign="center" size="sm">Pipes</text>
      </grid-item>
    </grid>
    <text color="secondary" size="xs">USB 3.0 additionally supports Register Bridge</text>
  </box>
  <box align="center">
    <icon name="arrow-down" color="secondary" size="lg"/>
  </box>
  <box background="rgba(168,85,247,0.09)" radius="md" padding={3} align="center">
    **YOUR FPGA USER LOGIC**

    <text color="secondary" size="sm">Registers, counters, filters, state machines, FIFOs, DSP, memory, etc.</text>
  </box>
</box>

The important point is that FrontPanel is not itself your FPGA application. It provides an interface through which the host can interact with your application.

The manual explicitly distinguishes:

- FrontPanel HDL: the FPGA-side modules.
- FrontPanel Firmware: firmware running on the device's microcontroller.
- FrontPanel API: the PC-side programming interface.
- FrontPanel Application: the graphical virtual-instrument interface.

These are separate pieces of the system. See printed pages 7–10.

## 2.1 FPGA configuration

The manual also explains that the device can be used to:

- Discover attached FPGA boards.
- Download a Xilinx bitstream.
- Configure the FPGA.
- Configure onboard PLLs.
- Program and read Flash on supported USB 3.0 devices.
- Configure certain onboard peripherals, including audio CODECs.

One interesting detail: after the FPGA configuration has been downloaded, the host interface can switch from configuration/download functionality to active communication with the FPGA design.

In other words, the manual covers both FPGA programming and subsequent runtime communication.

## 2.2 USB versus PCI Express

The document has separate HDL implementation chapters for three interfaces:

- USB 2.0.
- USB 3.0.
- PCI Express.

This matters because the FPGA-side interfaces are not identical.

| Property | USB 2.0 | USB 3.0 | PCIe |
|---|---:|---:|---:|
| Wire width | 16 bits | 32 bits | 32 bits |
| Trigger width | 16 bits | 32 bits | 32 bits |
| Pipe width | 16 bits | 32 bits | 64 bits |
| Register Bridge | No | Yes | No |
| Host interface clock | 48 MHz | 100.8 MHz | 50 MHz (x1) |

These are the specifications given by this particular manual, not universal specifications for every Opal Kelly generation.

<FileCite ref_id="turn1file0"/>

# 3. FPGA-side RTL architecture — probably the most important part for your investigation

The manual spends considerable effort describing the HDL modules that need to be instantiated in the FPGA.

It is especially useful because it provides module names, signal directions, bus widths, endpoint addresses, timing descriptions, and Verilog/VHDL instantiation examples.

Let's examine the modules individually.

## 3.1 `okHost`

<badge color="success">Essential FPGA infrastructure</badge>

`okHost` is the central FPGA-side FrontPanel host interface.

The manual says exactly one host interface must be instantiated in a design using FrontPanel components.

Its responsibilities include:

- Communicating with the device bridge.
- Receiving commands from the host.
- Sending FPGA endpoint information to the host.
- Providing the target interface bus used by endpoint modules.

The host interface has two categories of connections:

**A. Physical device connections**

For USB 2.0, the documented signals include:

| Signal | Direction | Meaning |
|---|---|---|
| `hi_in[7:0]` | Input | Host interface input |
| `hi_out[1:0]` | Output | Host interface output |
| `hi_inout[15:0]` | Inout | Bidirectional interface |

These connect directly to the FPGA pins associated with the USB microcontroller.

**B. Internal endpoint connections**

For the USB 2.0 implementation:

| Signal | Width | Purpose |
|---|---:|---|
| `ok1` | 31 bits | Host-to-endpoint control |
| `ok2` | 17 bits | Endpoint-to-host interface |
| `ti_clk` | 1 bit | Host interface clock |

For PCIe, the naming and bus widths differ. The manual documents `okGH`, `okHG`, `okHE`, `okEH`, `okHEI`, `okEHI`, `okHEO` and `okEHO`.

This distinction is important: the PCIe implementation is not simply the USB 2.0 module with a different clock.

## 3.2 `okWireOR`

<badge color="success">Essential shared-bus helper</badge>

The manual also describes `okWireOR`.

This module combines the outputs of multiple endpoints onto the shared host-return bus.

The principle is:

```verilog
assign shared_bus = endpoint_0 |
                    endpoint_1 |
                    endpoint_2 |
                    endpoint_3;
```

Each endpoint asserts its output only when selected. Otherwise, it drives zero.

This allows multiple endpoints to share the bus without requiring FPGA tristate drivers or a large multiplexer.

The helper is provided through `okLibrary.v` or `okLibrary.vhd`.

## 3.3 `okWireIn`

<badge color="success">Host → FPGA control</badge>

This is a particularly important module for your project.

It provides a multi-bit value written by the PC and delivered to your FPGA logic.

For USB 2.0:

```verilog
okWireIn wire03 (
    .ok1(ok1),
    .ep_addr(8'h03),
    .ep_dataout(ep03data)
);
```

The important output is:

```verilog
ep_dataout[15:0]
```

Example:

```text
PC application
      |
      | SetWireInValue()
      v
WireIn endpoint 0x03
      |
      v
ep_dataout[15:0]
      |
      +------> your FPGA register
      |
      +------> your filter coefficient
      |
      +------> your state-machine configuration
```

A WireIn represents a persistent value rather than a one-clock-cycle event.

The host first changes the software-side value and then calls `UpdateWireIns()` to transfer the values to the FPGA.

All WireIns are updated together.

## 3.4 `okWireOut`

<badge color="success">FPGA → Host observation</badge>

This is the reverse direction.

```verilog
okWireOut wire21 (
    .ok1(ok1),
    .ok2(ok2),
    .ep_addr(8'h21),
    .ep_datain(ep21data)
);
```

Its input is:

```verilog
ep_datain[15:0]
```

Your FPGA logic supplies a value, and the host retrieves it using:

```python
dev.UpdateWireOuts()
value = dev.GetWireOutValue(0x21)
```

Typical applications:

- Reading counter values.
- Monitoring FSM states.
- Observing error flags.
- Reading filter outputs.
- Monitoring ADC/DAC control states.
- Observing internal digital values.

WireOuts are particularly useful for reverse-engineering an FPGA application because they expose internal values without requiring those values to be connected to physical FPGA pins.

## 3.5 `okTriggerIn`

<badge color="success">Host → FPGA one-shot event</badge>

Unlike WireIn, TriggerIn represents an event.

For example:

```verilog
okTriggerIn trigIn53 (
    .ok1(ok1),
    .ep_addr(8'h53),
    .ep_clk(clk2),
    .ep_trigger(ep53trig)
);
```

Important signals:

| Signal | Meaning |
|---|---|
| `ep_addr` | Endpoint address |
| `ep_clk` | Destination clock |
| `ep_trigger[15:0]` | Individual trigger events |

The manual explicitly states that TriggerIn generates a one-clock-cycle pulse synchronized to the user-selected clock.

This is important because the host interface clock and your application clock may be different.

For example:

```text
Python application
       |
       | ActivateTriggerIn(0x53, 1)
       v
FrontPanel interface
       |
       v
okTriggerIn
       |
       | Clock-domain crossing
       v
clk2 domain
       |
       v
ep53trig[1] = 1 for one clock cycle
       |
       v
Start measurement / reset / initiate calculation
```

This is exactly the sort of mechanism you would use for a start command, reset command, or single-step operation.

## 3.6 `okTriggerOut`

<badge color="success">FPGA → Host event notification</badge>

TriggerOut is the opposite direction.

Your FPGA asserts a trigger signal, and the host can detect that it happened.

For example:

```verilog
okTriggerOut trigOut6A (
    .ok1(ok1),
    .ok2(ok2),
    .ep_addr(8'h6a),
    .ep_clk(clk2),
    .ep_trigger(ep6Atrig)
);
```

Typical applications:

- Computation completed.
- Acquisition finished.
- Error occurred.
- Buffer filled.
- State-machine event occurred.

An important limitation: the trigger is retained until the host checks it. Multiple independent events occurring between host polls are not necessarily individually distinguishable.

## 3.7 `okPipeIn`

<badge color="success">Host → FPGA bulk data</badge>

This endpoint is for transmitting multiple words or bytes, rather than just control values.

For example, a host could transfer:

- An array of filter coefficients.
- A waveform.
- A large lookup table.
- Image data.
- A block of configuration information.

The USB 2.0 implementation has a simple interface using:

- `EP_DATAOUT`
- `EP_WRITE`

When `EP_WRITE` is asserted, the user FPGA logic captures the data.

The simple implementation requires the target logic to accept data at the transfer rate. The manual recommends using a FIFO if the application needs more buffering.

The PCIe implementation has a more elaborate FIFO-oriented interface, including `EP_START`, `EP_DONE`, `EP_FIFO_RESET`, `EP_READ`, `EP_VALID`, `EP_COUNT`, and `EP_EMPTY`.

## 3.8 `okPipeOut`

<badge color="success">FPGA → Host bulk data</badge>

This provides the reverse bulk-data direction.

The FPGA supplies data and the PC reads it.

Examples:

- Capturing ADC samples.
- Uploading measurement arrays.
- Reading memory contents.
- Returning DSP results.
- Transferring recorded waveforms.

The USB 2.0 simple implementation uses `EP_DATAIN` and `EP_READ`.

The PCIe implementation provides a FIFO-based interface with `EP_WRITE`, `EP_DATA`, `EP_COUNT`, and `EP_FULL`.

## 3.9 `okBTPipeIn` and `okBTPipeOut`

These are Block-Throttled Pipe endpoints.

Their major purpose is to let the FPGA regulate transfers at block granularity.

The key additional signals are:

- `EP_READY`
- `EP_BLOCKSTROBE`

For example:

```text
Host wants to send a block
          |
          v
FPGA checks FIFO capacity
          |
          v
EP_READY = 1
          |
          v
Host transfers one block
          |
          v
EP_BLOCKSTROBE indicates block boundary
          |
          v
FPGA processes the received block
```

This is more efficient than repeatedly starting separate transfers for small data blocks.

The manual states that BTPipes are available on supported USB implementations and are treated as standard Pipes on PCI Express devices.

## 3.10 `okRegisterBridge`

<badge color="success">USB 3.0-specific endpoint</badge>

This deserves special attention because it is different from the Wire and Trigger mechanism.

The manual documents a 32-bit address space and 32-bit data interface.

The relevant signals are:

| Signal | Direction | Meaning |
|---|---|---|
| `ep_write` | Output | Write request |
| `ep_read` | Output | Read request |
| `ep_address[31:0]` | Output | Register address |
| `ep_dataout[31:0]` | Output | Write data |
| `ep_datain[31:0]` | Input | Read data |

Example:

```verilog
okRegisterBridge regBridge (
    .okHE(okHE),
    .okEH(okEH),
    .ep_write(regWrite),
    .ep_read(regRead),
    .ep_address(regAddress),
    .ep_dataout(regDataOut),
    .ep_datain(regDataIn)
);
```

The host can issue register read/write transactions.

This is useful when the FPGA design has a relatively large register space or memory-mapped control architecture.

The manual's simulation example even demonstrates using the Register Bridge to communicate with FPGA block RAM.

**Important:** Register Bridge is explicitly documented as USB 3.0-only in this manual. Do not assume it is available on every Opal Kelly board.

<FileCite ref_id="turn1file0"/>

---

# 4. PC-side software API

This is the second major technical area.

The manual explains how a PC application discovers, configures, controls, and communicates with an Opal Kelly device.

The main API class is:

```cpp
okCFrontPanel
```

The manual groups its functionality into three main categories.

## 4.1 Device discovery and interaction

The documented operations include:

| API method | Purpose |
|---|---|
| `GetDeviceCount()` | Find attached devices |
| `GetDeviceListModel()` | Obtain board model |
| `GetDeviceListSerial()` | Obtain serial number |
| `OpenBySerial()` | Open a particular device |
| `GetDeviceInfo()` | Obtain device information |

This is relevant when multiple Opal Kelly boards are connected to one PC.

## 4.2 Device configuration

The manual also describes:

| API method | Purpose |
|---|---|
| `ConfigureFPGA()` | Download FPGA bitstream |
| `ConfigureFPGAFromMemory()` | Configure from memory |
| `LoadDefaultPLLConfiguration()` | Load stored PLL configuration |
| `SetPLL...Configuration()` | Change PLL settings |
| `SetEepromPLL...Configuration()` | Store PLL settings |
| `FlashEraseSector()` | Erase Flash sector |
| `FlashWrite()` | Write Flash |
| `FlashRead()` | Read Flash |

Some methods are restricted to particular device generations, especially USB 3.0.

## 4.3 FPGA communication API

This is where the host API directly corresponds to the HDL endpoints.

| Host API | FPGA module |
|---|---|
| `SetWireInValue()` | `okWireIn` |
| `UpdateWireIns()` | `okWireIn` |
| `GetWireOutValue()` | `okWireOut` |
| `UpdateWireOuts()` | `okWireOut` |
| `ActivateTriggerIn()` | `okTriggerIn` |
| `IsTriggered()` | `okTriggerOut` |
| `UpdateTriggerOuts()` | `okTriggerOut` |
| `WriteToPipeIn()` | `okPipeIn` |
| `ReadFromPipeOut()` | `okPipeOut` |
| `WriteToBlockPipeIn()` | `okBTPipeIn` |
| `ReadFromBlockPipeOut()` | `okBTPipeOut` |
| `ReadRegister()` | `okRegisterBridge` |
| `WriteRegister()` | `okRegisterBridge` |

This mapping is one of the most useful parts of the manual.

It establishes the relationship between host software calls and the actual FPGA-side hardware interface.

## 4.4 Python API

The manual explicitly includes a Python API chapter.

It describes:

- Required Python API files.
- Required supporting library files.
- How to load and use the API.
- Example Python application usage.

An important architectural detail is that the manual describes the Python API as automatically generated from the C++ API. Consequently, most of the methods are similar.

The Python interface is not a separate FPGA communication protocol. It is another software interface to the same FrontPanel functionality.

## 4.5 Other programming languages

The manual also discusses:

- C/C++.
- Python.
- Java.
- C#.
- Matlab.
- QNX.
- Ruby wrappers.

It describes the dynamically linked FrontPanel library and the C++ wrapper class.

This is useful when investigating a project such as `pyripherals`: you can distinguish calls made by the Python application from the underlying hardware transactions they eventually cause.

**One limitation:** This manual describes the public API and its usage. It does not provide the complete source code of the proprietary device driver, firmware, or underlying FrontPanel DLL.

# 5. FrontPanel XML — virtual control-panel design

This is another surprisingly substantial part of the manual.

FrontPanel allows a user to construct a virtual control panel using XML.

You do not have to create a custom graphical application just to control FPGA signals.

For example, consider:

```xml
<object class="okToggleButton">
    <label>Enable</label>
    <position>10,10</position>
    <size>80,20</size>
    <endpoint>0x00</endpoint>
    <bit>0</bit>
</object>
```

This describes a graphical toggle button.

Its operation is:

```text
User clicks Enable
        |
        v
XML component
        |
        v
WireIn endpoint 0x00
        |
        v
Bit 0
        |
        v
FPGA control signal
```

The manual describes many component types.

## 5.1 Input components

These let the user control the FPGA.

| XML component | Function | Endpoint |
|---|---|---|
| `okPushbutton` | Momentary button | Wire In |
| `okToggleButton` | Toggle button | Wire In |
| `okToggleCheck` | Checkbox | Wire In |
| `okDigitEntry` | Numeric entry | Wire In |
| `okSlider` | Slider | Wire In |
| `okCombobox` | Selection list | Wire In |
| `okTriggerButton` | One-shot action | Trigger In |
| `okKeyPanel` | Keyboard interaction | Wire In / Trigger In |

## 5.2 Output components

These display information from the FPGA.

| XML component | Function | Endpoint |
|---|---|---|
| `okLED` | LED indicator | Wire Out |
| `okHex` | Hexadecimal display | Wire Out |
| `okDigitDisplay` | Numeric display | Wire Out |
| `okGauge` | Gauge display | Wire Out |
| `okTriggerSound` | Sound on event | Trigger Out |
| `okTriggerLog` | Event logging | Trigger Out |
| `okTriggerMessage` | Display event message | Trigger Out |

The manual also explains cosmetic components such as `okStaticText` and `okStaticBox`.

## 5.3 Why this is important

Suppose you discover an FPGA project with:

- 15 WireIns.
- 10 WireOuts.
- 4 TriggerIns.
- 2 TriggerOuts.

You could reconstruct a substantial part of its host-side control panel without understanding every internal FPGA calculation.

You would need to recover:

1. The XML endpoint address.
2. The bit number.
3. The component type.
4. The label.
5. The corresponding FPGA signal.

The XML description is therefore a useful source of architectural evidence.

<FileCite ref_id="turn1file0"/>

# 6. FrontPanel desktop application

The manual does not only explain programming.

It also documents the actual graphical FrontPanel application.

The subjects include:

- Main application window.
- Attached-device panels.
- Device identification.
- Serial numbers.
- Firmware information.
- Loading an `.XFP` profile.
- FPGA bitstream downloading.
- Device setup.
- Flash programming.
- PLL configuration.
- Device sensors.
- Application preferences.
- Command-line arguments.

One interesting feature is the `.XFP` file.

This is an XML-based FrontPanel profile describing one or more virtual interface panels.

The application can load the profile and automatically construct the corresponding graphical controls.

This is an important distinction:

- The FPGA HDL determines which hardware endpoints exist.
- The XFP profile determines how the host presents those endpoints to a user.

The two must agree on endpoint addresses and bit assignments.

# 7. FPGA host simulation

<badge color="success">Very useful for RTL reconstruction</badge>

This is one of the most valuable chapters for your investigation.

Printed pages 97–101 explain how to simulate the PC host communicating with an FPGA design.

The manual provides a simulation model that replaces the real physical host connection.

## 7.1 Live hardware versus simulation

<box border radius="lg" padding={3} gap={3}>
  **Real hardware**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    PC application
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(16,185,129,0.08)" radius="md" padding={2} align="center">
    USB/PCIe bridge and device firmware
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(245,158,11,0.08)" radius="md" padding={2} align="center">
    `okHost` + endpoint HDL + user logic
  </box>
  <divider color="subtle"/>
  **Simulation**
  <box background="rgba(59,130,246,0.08)" radius="md" padding={2} align="center">
    Simulation Host / testbench tasks
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(16,185,129,0.08)" radius="md" padding={2} align="center">
    FrontPanel simulation host model
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(245,158,11,0.08)" radius="md" padding={2} align="center">
    Simulated `okHost` interface + endpoint HDL + user logic
  </box>
</box>

The simulation system allows the testbench to perform operations corresponding to host API calls.

For example:

```verilog
SetWireIns;
UpdateWireIns;
ActivateTriggerIn;
UpdateWireOuts;
GetWireOutValue;
WriteToPipeIn;
ReadFromPipeOut;
```

The simulation libraries are supplied as HDL source.

The manual mentions ModelSim and Xilinx ISE iSim examples.

It also specifies that the host simulation library is for behavioral simulation, not post-place-and-route simulation.

## 7.2 Simulating Pipe transfers

The manual goes into some detail here.

It describes:

- Pipe input and output byte arrays.
- Transfer block delays.
- Ready-check delays.
- Post-ready delays.
- FIFO-related simulation behavior.

The parameters include:

```verilog
parameter BlockDelayStates = 5;
parameter ReadyCheckDelay  = 5;
parameter PostReadyDelay   = 5;
```

These allow simulation to reproduce some of the timing delays associated with actual Pipe transfers.

## 7.3 Simulation example: counter / LFSR

The example contains a simulated FPGA register that can operate as:

- A normal counter.
- A 32-bit linear feedback shift register.

The host uses:

- WireIns to seed the register.
- TriggerIn to select the operating mode.
- WireOut to retrieve values.
- PipeOut to read sequential values in piped mode.

The USB 3.0 simulation additionally uses `okRegisterBridge` to access simulated block RAM.

This is especially useful because it demonstrates how several endpoint types work together rather than treating each one as an isolated module.

# 8. Complete example FPGA designs

The manual contains two practical examples.

## 8.1 Simple FrontPanel example

Printed pages 103–107.

It uses:

- One host interface.
- Three WireIns.
- Two WireOuts.
- LEDs.
- Pushbuttons.
- A simple adder.

The FPGA logic includes:

```verilog
assign led      = ~ep00wire;
assign ep20wire = {12'b0000, ~button};
assign ep21wire = ep01wire + ep02wire;
```

This is a particularly useful example because it illustrates how the host-controlled values enter the FPGA and how FPGA-generated values are returned.

The manual also shows the associated XML.

## 8.2 Counters example

Printed pages 109–112.

This example is more sophisticated.

It contains two counters with separate clock domains.

<box border radius="lg" padding={3} gap={2}>
  **Counter 1**
  <text color="secondary" size="sm">8-bit up counter</text>
  <row align="center" justify="between">
    <badge color="info">WireIn 0x00</badge>
    <text size="sm">RESET1 / DISABLE1</text>
  </row>
  <row align="center" justify="between">
    <badge color="info">WireOut 0x20</badge>
    <text size="sm">COUNT1[7:0]</text>
  </row>
  <divider color="subtle"/>
  **Counter 2**
  <text color="secondary" size="sm">8-bit up/down counter with automatic counting</text>
  <row align="center" justify="between">
    <badge color="info">WireIn 0x00</badge>
    <text size="sm">AUTOCOUNT2</text>
  </row>
  <row align="center" justify="between">
    <badge color="info">TriggerIn 0x40</badge>
    <text size="sm">RESET2 / UP2 / DOWN2</text>
  </row>
  <row align="center" justify="between">
    <badge color="info">WireOut 0x21</badge>
    <text size="sm">COUNT2[7:0]</text>
  </row>
  <divider color="subtle"/>
  **Physical pushbutton observation**
  <row align="center" justify="between">
    <badge color="info">WireOut 0x22</badge>
    <text size="sm">BUTTON[3:0]</text>
  </row>
</box>

This example illustrates a very important design principle:

**Persistent controls should use WireIns; individual actions should use TriggerIns.**

For example:

- Disable counter: WireIn.
- Enable automatic counting: WireIn.
- Increment once: TriggerIn.
- Decrement once: TriggerIn.
- Reset once: TriggerIn.

It is a good example to study when designing a new FrontPanel-compatible FPGA control interface.

<FileCite ref_id="turn1file0"/>

# 9. Performance and transfer characteristics

The manual also provides actual measured performance figures.

These measurements are historical and were taken on a Windows XP SP2 system with an Athlon 64 X2 4800+ processor. They should not be treated as modern performance guarantees.

Nevertheless, they explain the intended usage of the different endpoints.

## 9.1 Endpoint performance

| Endpoint | Intended usage |
|---|---|
| Wire | Low-volume control and observation |
| Trigger | Event notification and activation |
| Pipe | Bulk data transfer |
| Block-Throttled Pipe | Bulk data with block-level flow control |
| Register Bridge | Addressable register access |

The manual reports that Wire operations are generally suitable for hundreds or thousands of calls per second, depending on the interface.

Pipe transfers benefit from larger transfer lengths because each transaction incurs host, driver, firmware, and operating-system overhead.

## 9.2 Historical measured Pipe throughput

<text color="secondary" size="xs">Values in MB/s, for 8 MB transfers in the manual's test setup.</text>

| Interface | Write | Read |
|---|---:|---:|
| USB 2.0 | 38.2 | 38.1 |
| USB 3.0 | 321 | 318 |
| PCIe | 100 | 200 |

The manual also discusses why FrontPanel does not support USB isochronous transfers: it favors the error detection and reliability associated with bulk transfers.

This is relevant when considering a data-acquisition system that must preserve sample integrity.

# 10. What the manual does NOT provide

This distinction is particularly important if your goal is to reproduce the original Opal Kelly hardware interface.

The document is quite detailed, but it does not reveal everything.

| Subject | Does this manual provide it? |
|---|---|
| Overall FrontPanel architecture | Yes |
| Host API usage | Yes |
| Python API usage | Yes |
| Endpoint module interfaces | Yes |
| Endpoint signal widths | Yes |
| Endpoint timing descriptions | Yes |
| Example Verilog | Yes |
| Example VHDL | Yes |
| XML control panel format | Yes |
| Host simulation methodology | Yes |
| Device firmware source code | No |
| Complete USB microcontroller firmware implementation | No |
| Internal source of the pre-synthesized host core | No |
| Complete USB protocol implementation | No |
| Complete PCIe bridge internals | No |
| Physical PCB schematics | No |
| Exact pinout of every XEM model | No |
| Complete device-specific electrical specifications | No |

An especially important statement appears in the HDL chapter: the host interface includes a pre-synthesized core, and that core is not presented as ordinary editable RTL source.

Therefore, even though the manual provides interface definitions and instantiation examples, it does not give you everything necessary to recreate the original proprietary implementation bit-for-bit.

<FileCite ref_id="turn1file0"/>

# 11. How useful is this manual for reproducing an Opal Kelly FPGA design?

Considering your investigation of `covg_fpga-daq_v2`, `pyripherals-main`, `okRegisterBridge`, `WireIn`, and `TriggerIn`, I would divide its usefulness into four levels.

<box border radius="lg" padding={3} gap={3}>
  <row align="center" justify="between">
    **Level 1 — Host-side API reconstruction**
    <badge color="success">Very useful</badge>
  </row>
  You can reconstruct how Python or C++ communicates with the FPGA, including the mapping between API calls and endpoint operations.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Level 2 — FPGA-side interface reconstruction**
    <badge color="success">Very useful</badge>
  </row>
  You can reproduce the externally visible behavior of WireIn, WireOut, TriggerIn, TriggerOut, and potentially Pipe interfaces.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Level 3 — Application RTL reconstruction**
    <badge color="success">Useful</badge>
  </row>
  You can use the endpoint descriptions and examples to construct the control interface for your own FPGA application. However, the actual application logic must be recovered separately.
  <divider color="subtle"/>
  <row align="center" justify="between">
    **Level 4 — Original Opal Kelly hardware implementation**
    <badge color="warning">Insufficient alone</badge>
  </row>
  You cannot reproduce the proprietary pre-synthesized host core, firmware, or complete bridge implementation from this manual alone.
</box>

## 12. My recommended next investigation

I think we should treat this manual as an architectural reference and investigate your actual project against it.

I would organize that work into these stages:

| Stage | Investigation | Expected result |
|---|---|---|
| A | Identify the actual Opal Kelly device and FPGA | Hardware architecture |
| B | Recover every host-side API invocation | Host control map |
| C | Map every WireIn and WireOut | Register/control map |
| D | Map every TriggerIn and TriggerOut | Event/control-flow map |
| E | Identify Pipe and Register Bridge usage | Bulk-data architecture |
| F | Reconstruct the required endpoint HDL | Verilog implementation |
| G | Reconstruct the application RTL | FPGA user logic |
| H | Develop a simulation testbench | Host-to-FPGA verification |

**There is one particularly important distinction I want to preserve:**

We should not confuse reproducing the Opal Kelly FrontPanel interface with reproducing the original FPGA application.

For example, we could implement our own:

- `okHost`-compatible interface boundary (or a replacement host transport).
- `okWireIn`.
- `okWireOut`.
- `okTriggerIn`.
- `okTriggerOut`.
- `okPipeIn`.
- `okPipeOut`.
- `okRegisterBridge`.

Then connect these to independently reconstructed application logic.

That would allow us to preserve the host-side software interface while replacing the original FPGA implementation.

---

## My suggestion for the next step

I would like to perform a particularly detailed investigation of the manual's **printed pages 41–69**, treating them as an FPGA RTL engineering specification.

The deliverable would include:

1. Every HDL module and its purpose.
2. Every input/output port and its physical or logical meaning.
3. Every clock-domain relationship.
4. Endpoint address allocation.
5. Data widths for USB 2.0, USB 3.0 and PCIe.
6. Timing behavior of each endpoint.
7. Which modules can realistically be independently reproduced.
8. Which modules depend on proprietary pre-synthesized logic.
9. A proposed replacement RTL architecture.

This would give us a practical blueprint for building an Opal Kelly-compatible FPGA interface rather than merely understanding the API.

**I recommend starting with that HDL-level reconstruction before generating the application-specific Verilog.**

## ?? User

User A.T.: 20261220-08:29:36

try do  ?

## ?? Assistant

Assistant A.T.: 20261220-08:31:15

# FrontPanel HDL engineering specification — detailed reconstruction

<badge color="success">Source inspected</badge> <badge color="info">Printed pages 41–69</badge>

I have now inspected the actual HDL chapters, including the Verilog instantiation examples, signal tables, timing diagrams, endpoint architecture, and Register Bridge description.

There is an important finding:

**Opal Kelly's FrontPanel HDL is structured as a collection of pre-synthesized communication modules connected to a relatively small user-defined FPGA interface.**

This means we can investigate and reproduce much of its externally visible behavior without having the original internal RTL source.

I will treat this as an engineering specification, rather than simply summarizing the manual.

---

# 1. First, understand the complete FPGA-side architecture

The manual describes three different hardware interfaces:

1. USB 2.0 FrontPanel.
2. USB 3.0 FrontPanel.
3. PCI Express FrontPanel.

They share the same basic endpoint concepts, but their underlying host-interface buses are different.

## 1.1 USB 2.0 architecture

<box border radius="lg" padding={3} gap={2}>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **USB microcontroller**

    <text color="secondary" size="xs">Physical connection to FPGA pins</text>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(16,185,129,0.10)" radius="md" padding={3} align="center">
    **okHost**

    <text color="secondary" size="xs">HI_IN / HI_OUT / HI_INOUT</text>
    <text color="secondary" size="xs">TI_CLK / OK1 / OK2</text>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(245,158,11,0.10)" radius="md" padding={3} align="center">
    **okWireOR**

    <text color="secondary" size="xs">Combines endpoint return signals</text>
  </box>
  <grid columns={2} gap={2}>
    {#each [{n:"okWireIn",d:"Host → FPGA"},{n:"okWireOut",d:"FPGA → Host"},{n:"okTriggerIn",d:"Host → FPGA"},{n:"okTriggerOut",d:"FPGA → Host"},{n:"okPipeIn",d:"Bulk input"},{n:"okPipeOut",d:"Bulk output"}] as e}
      <grid-item background="surface-secondary" radius="md" padding={2}>
        **{e.n}**
        <text color="secondary" size="xs">{e.d}</text>
      </grid-item>
    {/each}
  </grid>
  <box background="rgba(168,85,247,0.08)" radius="md" padding={3} align="center">
    **Your application RTL**

    <text color="secondary" size="xs">Registers / DSP / FSM / FIFO / memory</text>
  </box>
</box>

The key structural relationship is:

- One `okHost` per FPGA design.
- One or more endpoint modules.
- One shared endpoint-return bus.
- A Wire-OR helper to combine endpoint responses.

The endpoints are selected by their 8-bit addresses.

## 1.2 The USB 2.0 internal bus

The manual specifies:

| Signal | Width | Direction from `okHost` | Purpose |
|---|---:|---|---|
| `HI_IN` | 8 | Input | Physical host interface |
| `HI_OUT` | 2 | Output | Physical host interface |
| `HI_INOUT` | 16 | Bidirectional | Physical host interface |
| `OK1` | 31 | Output | Control to endpoints |
| `OK2` | 17 | Input | Responses from endpoints |
| `TI_CLK` | 1 | Output | 48 MHz host-interface clock |

The endpoint modules connect to `OK1` and `OK2`.

A useful observation: the endpoints do not independently communicate with the USB microcontroller. They communicate through `okHost`.

This is why reproducing the endpoint interface is much easier than reproducing the complete USB protocol.

---

# 2. Endpoint addressing specification

This is one of the most useful pieces of information in the manual.

Every endpoint has a unique 8-bit address, and each endpoint class has a reserved address range.

| Endpoint | Address range | Direction | Data width: USB 2.0 |
|---|---|---|---:|
| WireIn | `0x00–0x1F` | Host → FPGA | 16 |
| WireOut | `0x20–0x3F` | FPGA → Host | 16 |
| TriggerIn | `0x40–0x5F` | Host → FPGA | 16 |
| TriggerOut | `0x60–0x7F` | FPGA → Host | 16 |
| PipeIn | `0x80–0x9F` | Host → FPGA | 16 |
| PipeOut | `0xA0–0xBF` | FPGA → Host | 16 |

The USB 3.0 and PCIe interfaces have different data widths, but the documented endpoint address ranges remain the same.

An important distinction:

- Endpoint address identifies a particular endpoint.
- Bit position identifies an individual signal inside that endpoint.

For example:

```text
WireIn address = 0x03
WireIn width   = 16 bits

Bit 0 = FPGA enable
Bit 1 = reset control
Bit 2 = mode selection
...
Bit 15 = another control signal
```

The host can update the entire WireIn value in one operation.

For a reconstruction project, this means that we should preserve both endpoint addresses and individual bit assignments.

<FileCite ref_id="turn5file0"/>

---

# 3. Detailed module-by-module RTL specifications

## 3.1 `okHost` — central host interface

<badge color="success">Required infrastructure</badge>

The manual explicitly requires exactly one host interface in every FrontPanel design.

USB 2.0 Verilog instantiation:

```verilog
okHost hostIF (
    .hi_in(hi_in),
    .hi_out(hi_out),
    .hi_inout(hi_inout),
    .ti_clk(ticlk),
    .ok1(ok1),
    .ok2(ok2)
);
```

Its responsibilities:

1. Connect the physical device interface to FPGA logic.
2. Decode host commands.
3. Route commands to the selected endpoints.
4. Collect endpoint responses.
5. Provide the host-interface clock.

**Can we reproduce it?**

We can reproduce a behavioral model of its logical interface for simulation.

However, we cannot claim to reproduce the original USB bridge implementation from the manual. The original host core is proprietary pre-synthesized logic.

The distinction matters:

- Behavioral replacement: achievable.
- Original bitstream-equivalent implementation: not achievable from this documentation alone.

## 3.2 `okWireOR` — endpoint response aggregation

The manual explains that several endpoints share the same return bus.

Each endpoint is responsible for driving zero when it is not selected.

The helper performs a bitwise OR:

\[
OK2 = E_0 \lor E_1 \lor E_2 \lor \cdots \lor E_n
\]

Conceptual Verilog:

```verilog
assign ok2 = endpoint0 |
             endpoint1 |
             endpoint2 |
             endpoint3;
```

The actual helper is parameterized.

**Reconstruction difficulty:** Low.

This is ordinary combinational RTL, provided we reproduce the documented bus organization and widths.

## 3.3 `okWireIn`

<badge color="success">Straightforward to reproduce</badge>

USB 2.0 interface:

| Port | Direction | Width | Meaning |
|---|---|---:|---|
| `ok1` | Input | 31 | Host control bus |
| `ep_addr` | Input | 8 | Endpoint address |
| `ep_dataout` | Output | 16 | Host-written value |

Example:

```verilog
okWireIn wire03 (
    .ok1(ok1),
    .ep_addr(8'h03),
    .ep_dataout(ep03data)
);
```

The endpoint behaves as a persistent value register.

The host writes values using:

```python
dev.SetWireInValue(0x03, 0x1234)
dev.UpdateWireIns()
```

The important behavior is that `UpdateWireIns()` updates all WireIns together.

This means that multiple control values can be changed as one logical host operation.

### Reconstruction considerations

A replacement needs:

- Endpoint address matching.
- Storage for the endpoint value.
- Host write detection.
- Correct update timing.
- Correct data width.

For USB 2.0, the application-visible data width is 16 bits.

For USB 3.0 and PCIe, it is 32 bits.

A simple implementation can reproduce the persistent-register behavior, but reproducing exact original update timing requires further verification against the simulation model.

## 3.4 `okWireOut`

USB 2.0 interface:

| Port | Direction | Width | Meaning |
|---|---|---:|---|
| `ok1` | Input | 31 | Host control |
| `ok2` | Output | 17 | Endpoint response |
| `ep_addr` | Input | 8 | Endpoint address |
| `ep_datain` | Input | 16 | FPGA value |

Example:

```verilog
okWireOut wire21 (
    .ok1(ok1),
    .ok2(ok2),
    .ep_addr(8'h21),
    .ep_datain(ep21data)
);
```

The important timing detail:

The manual says that all WireOut values are captured simultaneously on the host-interface clock, then read out sequentially.

This is a snapshot mechanism.

It avoids the problem of reading different FPGA values at unrelated instants during a single host update.

For example:

```text
FPGA values:

counter  = 100
state    = 3
error    = 0

         |
         v
Host requests UpdateWireOuts()
         |
         v
Simultaneous snapshot
         |
         +---- WireOut 0x20 = 100
         |
         +---- WireOut 0x21 = 3
         |
         +---- WireOut 0x22 = 0
```

This is a valuable feature to preserve in a replacement.

## 3.5 `okTriggerIn`

<badge color="success">Important for application control</badge>

USB 2.0 interface:

| Port | Direction | Width |
|---|---|---:|
| `ok1` | Input | 31 |
| `ep_addr` | Input | 8 |
| `ep_clk` | Input | 1 |
| `ep_trigger` | Output | 16 |

Example:

```verilog
okTriggerIn trigIn53 (
    .ok1(ok1),
    .ep_addr(8'h53),
    .ep_clk(clk2),
    .ep_trigger(ep53trig)
);
```

The crucial feature is clock-domain crossing.

The trigger is synchronized to `ep_clk`, not necessarily `TI_CLK`.

For example:

```text
Host clock: 48 MHz
Application clock: 100 MHz

Host issues trigger
       |
       v
FrontPanel endpoint
       |
       v
Clock-domain crossing
       |
       v
Application clock domain
       |
       v
One-cycle pulse
```

This is a very important detail for the covg DAQ reconstruction.

If the application uses a different clock from the FrontPanel interface, we must not simply wire the host trigger directly into the application logic.

A replacement should use a proper clock-domain crossing mechanism.

## 3.6 `okTriggerOut`

The manual specifies that the FPGA can independently signal multiple events to the host.

USB 2.0 width: 16 bits.

USB 3.0 and PCIe width: 32 bits.

Its operation is:

1. FPGA asserts a trigger bit.
2. The endpoint detects the event in its selected clock domain.
3. The event becomes available to the host.
4. The host checks trigger state.
5. The checked trigger state is cleared.

One important limitation: this is not an unlimited event queue. If the same trigger occurs repeatedly before the host polls it, the host may only observe that the event occurred, rather than the number of occurrences.

For an application that must count every event, use a counter or FIFO instead.

---

# 4. Pipe endpoints — bulk data transport

This is where the USB and PCIe implementations become substantially different.

## 4.1 USB 2.0 `okPipeIn`

<badge color="info">Host → FPGA data</badge>

The documented interface is:

| Signal | Direction | Width | Meaning |
|---|---|---:|---|
| `ok1` | Input | 31 | Host control |
| `ok2` | Output | 17 | Endpoint response |
| `ep_addr` | Input | 8 | Endpoint address |
| `ep_dataout` | Output | 16 | Incoming data |
| `ep_write` | Output | 1 | Data-valid/write indication |

Example:

```verilog
okPipeIn pipeIn9C (
    .ok1(ok1),
    .ok2(ok2),
    .ep_addr(8'h9c),
    .ep_dataout(ep9Cpipe),
    .ep_write(ep9Cwrite)
);
```

The data should be captured when `ep_write` is asserted.

An important timing characteristic is that `ep_write` can remain asserted for consecutive cycles, with a new data word each cycle.

It can also deassert temporarily during a long transfer.

Therefore, application logic must not assume that every transfer is a single uninterrupted stream.

### Recommended application connection

```text
okPipeIn
   |
   | ep_dataout[15:0]
   | ep_write
   v
FIFO write interface
   |
   v
Application processing
```

This is the most natural architecture for receiving a large array from the PC.

## 4.2 USB 2.0 `okPipeOut`

<badge color="info">FPGA → Host data</badge>

The interface is:

| Signal | Direction | Width | Meaning |
|---|---|---:|---|
| `ok1` | Input | 31 | Host control |
| `ok2` | Output | 17 | Endpoint response |
| `ep_addr` | Input | 8 | Endpoint address |
| `ep_datain` | Input | 16 | Outgoing data |
| `ep_read` | Output | 1 | Read request |

Example:

```verilog
okPipeOut pipeOutA3 (
    .ok1(ok1),
    .ok2(ok2),
    .ep_addr(8'ha3),
    .ep_datain(epA3pipe),
    .ep_read(epA3read)
);
```

The manual specifies a one-cycle response relationship:

- The endpoint asserts `EP_READ`.
- User logic must provide valid `EP_DATAIN` in the following clock cycle.

This is an important detail for a replacement.

A FIFO-based design is usually easier to manage:

```text
ADC / DSP output
       |
       v
   Data FIFO
       |
       v
FIFO read controller
       |
       v
okPipeOut
       |
       v
Host PC
```

## 4.3 USB 2.0 Block-Throttled Pipes

These introduce two additional signals:

- `EP_READY`
- `EP_BLOCKSTROBE`

Their purpose is to let the FPGA indicate whether it can accept or provide an entire block of data.

For PipeIn:

```text
Host wants to write block
          |
          v
FPGA checks available FIFO space
          |
          v
EP_READY = 1
          |
          v
Block transfer begins
          |
          v
EP_BLOCKSTROBE indicates block boundary
```

For PipeOut, the same principle applies in the opposite direction.

This is especially useful when the application cannot accept or produce an unlimited continuous stream.

**Engineering recommendation:** If we are reconstructing a DAQ design, we should favor FIFO-based Pipe endpoints over a direct connection to DSP or acquisition logic.

---

# 5. USB 3.0 Register Bridge — particularly important

<badge color="success">Separate addressable-register interface</badge>

This is one of the most interesting modules in the manual.

Unlike WireIn and WireOut, which expose fixed-width endpoint values, Register Bridge exposes an addressable 32-bit register space.

The manual describes:

\[
2^{32}\text{ addresses}\times 32\text{ bits}
\]

That is a 16 GiB address space.

It is important to understand that this does not mean the FPGA physically implements 16 GiB of storage. The user RTL decides which addresses are implemented and what they mean.

## 5.1 Interface specification

| Signal | Direction | Width | Purpose |
|---|---|---:|---|
| `okHE` | Input | 113 | Host-to-endpoint control |
| `okEH` | Output | 65 | Endpoint-to-host response |
| `ep_write` | Output | 1 | Register write request |
| `ep_read` | Output | 1 | Register read request |
| `ep_address` | Output | 32 | Requested address |
| `ep_dataout` | Output | 32 | Write data |
| `ep_datain` | Input | 32 | Read response |

Example:

```verilog
okRegisterBridge regBridge (
    .okHE(okHE),
    .okEH(okEH),
    .ep_write(regWrite),
    .ep_read(regRead),
    .ep_address(regAddress),
    .ep_dataout(regDataOut),
    .ep_datain(regDataIn)
);
```

## 5.2 Write transaction

The manual explicitly specifies that a register write is indicated by a one-cycle assertion of `EP_WRITE`.

When this happens, the user logic must capture:

- `EP_ADDRESS`
- `EP_DATAOUT`

The write may occur in consecutive cycles.

Conceptually:

```text
EP_WRITE       ___|‾|___|‾|________

EP_ADDRESS     ADDR0   ADDR1

EP_DATAOUT     DATA0   DATA1

                |       |
                v       v
             Register Register
               write   write
```

The RTL should therefore implement a write operation on every active clock edge where `ep_write` is asserted.

## 5.3 Read transaction

A read works differently.

The manual specifies:

1. `EP_READ` asserts for one cycle.
2. User logic captures `EP_ADDRESS`.
3. User logic responds with `EP_DATAIN` in the following cycle.

Conceptually:

```text
EP_READ        ___|‾|________

EP_ADDRESS     ADDR0

EP_DATAIN      _________DATA0
                         ^
                         |
                    Read response
```

This is a synchronous read interface with a documented one-cycle response.

## 5.4 Example replacement register bank

The following is a simplified behavioral implementation of the user-side register file. It is not an implementation of Opal Kelly's proprietary `okRegisterBridge` endpoint itself.

```verilog
module fpga_register_bank (
    input  wire        clk,

    input  wire        ep_write,
    input  wire        ep_read,

    input  wire [31:0] ep_address,
    input  wire [31:0] ep_dataout,
    output reg  [31:0] ep_datain
);

    reg [31:0] control_reg;
    reg [31:0] status_reg;
    reg [31:0] result_reg;

    always @(posedge clk) begin

        if (ep_write) begin
            case (ep_address)
                32'h00000000: control_reg <= ep_dataout;
                32'h00000004: status_reg  <= ep_dataout;
                32'h00000008: result_reg  <= ep_dataout;
            endcase
        end

        if (ep_read) begin
            case (ep_address)
                32'h00000000: ep_datain <= control_reg;
                32'h00000004: ep_datain <= status_reg;
                32'h00000008: ep_datain <= result_reg;
                default:      ep_datain <= 32'h00000000;
            endcase
        end

    end

endmodule
```

There is a subtle implementation consideration here: the example has separate write and read handling, and read data is registered. A production implementation should also define simultaneous read/write behavior, reset values, unmapped-address behavior, and any required read-after-write semantics.

For a DAQ system, we could use the Register Bridge to expose:

| Address | Example purpose |
|---|---|
| `0x00000000` | System control |
| `0x00000004` | System status |
| `0x00000008` | Acquisition enable |
| `0x0000000C` | Sampling configuration |
| `0x00000010` | Filter coefficient |
| `0x00000014` | Measurement result |
| `0x00000018` | Error status |

These are proposed addresses, not addresses specified by the Opal Kelly manual.

---

# 6. PCI Express implementation — a major architectural difference

The PCIe implementation deserves its own treatment.

It is not simply USB 3.0 with a different physical connection.

## 6.1 PCIe host interface

The manual uses an `okHost_XEM6110` example.

Its principal signals are:

| Signal | Width | Direction | Purpose |
|---|---:|---|---|
| `okGH` | 29 | Input | PCIe bridge → host interface |
| `okHG` | 28 | Output | Host interface → PCIe bridge |
| `okHE` | 47 | Output | Host → endpoints |
| `okEH` | 33 | Input | Endpoints → host |
| `okHEI` | 100 | Output | Host → PipeIn |
| `okEHI` | 38 | Input | PipeIn → host |
| `okHEO` | 44 | Output | Host → PipeOut |
| `okEHO` | 103 | Input | PipeOut → host |
| `TI_CLK` | 1 | Output | 50 MHz clock |

Notice the separate interfaces for PipeIn and PipeOut.

This is a meaningful architectural difference from the USB 2.0 shared endpoint bus.

The PCIe design uses separate endpoint buses for bulk transfers.

## 6.2 PCIe Wire and Trigger endpoints

The concepts are essentially the same:

- WireIn: host writes values.
- WireOut: host reads values.
- TriggerIn: host generates events.
- TriggerOut: FPGA reports events.

But the widths change:

| Endpoint | USB 2.0 | USB 3.0 | PCIe |
|---|---:|---:|---:|
| Wire | 16 | 32 | 32 |
| Trigger | 16 | 32 | 32 |
| Pipe | 16 | 32 | 64 |

## 6.3 PCIe PipeIn

The PCIe PipeIn has an internal 511-word FIFO.

Its documented interface includes:

| Signal | Direction | Meaning |
|---|---|---|
| `EP_CLK` | Input | Application/FIFO clock |
| `EP_START` | Output | Transfer started |
| `EP_DONE` | Output | Transfer completed |
| `EP_FIFO_RESET` | Input | FIFO reset |
| `EP_READ` | Input | Read one FIFO word |
| `EP_DATA` | Output | 64-bit data |
| `EP_VALID` | Output | Valid read data |
| `EP_COUNT[8:0]` | Output | FIFO occupancy information |
| `EP_EMPTY` | Output | FIFO empty indicator |

This is more sophisticated than the simple USB 2.0 PipeIn.

The host initiates a transfer, and `EP_START` notifies the application logic.

The application can then drain the FIFO using `EP_READ`.

`EP_VALID` indicates that the read was successful.

`EP_DONE` indicates that the complete host transfer has finished.

One detail worth preserving: the FIFO can become empty before the transfer is finished. The application should not confuse FIFO empty with host transfer completion.

## 6.4 PCIe PipeOut

The reverse direction also includes a 511-word FIFO.

Its interface includes:

| Signal | Direction | Meaning |
|---|---|---|
| `EP_CLK` | Input | FIFO/application clock |
| `EP_START` | Output | Transfer started |
| `EP_DONE` | Output | Transfer completed |
| `EP_FIFO_RESET` | Input | FIFO reset |
| `EP_WRITE` | Input | Write one data word |
| `EP_DATA[63:0]` | Input | 64-bit data |
| `EP_COUNT[8:0]` | Output | FIFO occupancy |
| `EP_FULL` | Output | FIFO full indicator |

The FPGA fills the FIFO, and the host retrieves the data.

The manual warns that FIFO underrun can result in unreliable data, even though the host transfer itself completes.

That is important when reconstructing a continuous acquisition path.

## 6.5 Resource requirements

The manual provides some historical resource estimates.

| PCIe component | Slice FFs | LUTs | Block RAMs |
|---|---:|---:|---:|
| Host | 2365 | 2755 | 8 |
| WireIn | 64 | 4 | 0 |
| WireOut | 32 | 35 | 0 |
| TriggerIn | 128 | 68 | 0 |
| TriggerOut | 99 | 69 | 0 |
| PipeIn | 41 | 44 | 2 |
| PipeOut | 41 | 44 | 2 |

These are estimates from the particular historical implementation, not resource predictions for a modern replacement.

The biggest observation is that the PCIe host core is much more substantial than the individual Wire and Trigger endpoints.

<FileCite ref_id="turn6file0"/>

---

# 7. Comparison of all three implementations

This table is useful when deciding which architecture to reconstruct.

| Feature | USB 2.0 | USB 3.0 | PCIe |
|---|---|---|---|
| Host module | `okHost` | `okHost` | `okHost_XEM6110` example |
| Host clock | 48 MHz | 100.8 MHz | 50 MHz |
| Internal host bus | OK1/OK2 | okHE/okEH | Multiple buses |
| Wire width | 16 | 32 | 32 |
| Trigger width | 16 | 32 | 32 |
| Pipe width | 16 | 32 | 64 |
| Pipe FIFO | Not built into simple interface | Not built into simple interface | 511 words |
| Block-Throttled Pipes | Yes | Yes | Treated as standard Pipes |
| Register Bridge | No | Yes | No |

A particularly important conclusion: **you should identify the actual Opal Kelly board before choosing which RTL implementation to reconstruct.**

For example, implementing the USB 3.0 Register Bridge would be unnecessary if the target hardware uses PCIe FrontPanel.

# 8. What can we realistically reproduce?

Here is my engineering assessment.

| Module | Behavioral reconstruction | Original implementation |
|---|---|---|
| `okWireOR` | Straightforward | Not necessary |
| `okWireIn` | Straightforward | Proprietary source unavailable |
| `okWireOut` | Straightforward | Proprietary source unavailable |
| `okTriggerIn` | Feasible; CDC needs care | Proprietary source unavailable |
| `okTriggerOut` | Feasible; event semantics need care | Proprietary source unavailable |
| USB 2.0 `okPipeIn` | Feasible | Proprietary source unavailable |
| USB 2.0 `okPipeOut` | Feasible | Proprietary source unavailable |
| `okBTPipeIn` | Feasible with block protocol | Proprietary source unavailable |
| `okBTPipeOut` | Feasible with block protocol | Proprietary source unavailable |
| USB 3.0 `okRegisterBridge` | Feasible at user-facing interface | Proprietary source unavailable |
| PCIe Pipe FIFO behavior | Feasible | Proprietary source unavailable |
| Physical USB host bridge | Requires separate implementation | Not documented sufficiently |
| PCIe bridge interface core | Requires separate implementation | Not documented sufficiently |

There is an important qualification: a behavioral replacement can reproduce the documented endpoint semantics, but exact compatibility requires testing against the real host software and actual hardware. We should not assume that a replacement `okHost` can communicate directly with the original Opal Kelly USB microcontroller.

# 9. Proposed replacement RTL architecture

I would organize a new project into the following modules.

<box border radius="lg" padding={3} gap={3}>
  <title size="lg">Proposed FrontPanel-compatible RTL</title>
  <box background="rgba(59,130,246,0.10)" radius="md" padding={3} align="center">
    **Host transport adapter**

    <text color="secondary" size="xs">USB / PCIe / simulation transport</text>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box border radius="md" padding={3} align="center">
    **FPGA endpoint dispatcher**

    <text color="secondary" size="xs">Address decoding and command routing</text>
  </box>
  <grid columns={2} gap={2}>
    <grid-item background="rgba(16,185,129,0.09)" radius="md" padding={2}>
      **Wire controller**

      <text color="secondary" size="xs">WireIn / WireOut</text>
    </grid-item>
    <grid-item background="rgba(16,185,129,0.09)" radius="md" padding={2}>
      **Trigger controller**

      <text color="secondary" size="xs">TriggerIn / TriggerOut</text>
    </grid-item>
    <grid-item background="rgba(245,158,11,0.09)" radius="md" padding={2}>
      **Pipe controller**

      <text color="secondary" size="xs">PipeIn / PipeOut / FIFO</text>
    </grid-item>
    <grid-item background="rgba(245,158,11,0.09)" radius="md" padding={2}>
      **Register controller**

      <text color="secondary" size="xs">Register Bridge</text>
    </grid-item>
  </grid>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box background="rgba(168,85,247,0.10)" radius="md" padding={3} align="center">
    **Application interface adapter**

    <text color="secondary" size="xs">Stable user-facing signals</text>
  </box>
  <box align="center"><icon name="arrow-down-up" color="secondary"/></box>
  <box border radius="md" padding={3} align="center">
    **Original/reconstructed FPGA application**

    <text color="secondary" size="xs">DAQ / DSP / filters / observers / acquisition</text>
  </box>
</box>

Suggested source tree:

```text
frontpanel_reconstruction/
|
+-- rtl/
|   |
|   +-- common/
|   |   +-- fp_endpoint_dispatch.v
|   |   +-- fp_wire_or.v
|   |   +-- fp_clock_crossing.v
|   |
|   +-- endpoints/
|   |   +-- fp_wire_in.v
|   |   +-- fp_wire_out.v
|   |   +-- fp_trigger_in.v
|   |   +-- fp_trigger_out.v
|   |   +-- fp_pipe_in.v
|   |   +-- fp_pipe_out.v
|   |   +-- fp_btpipe_in.v
|   |   +-- fp_btpipe_out.v
|   |   +-- fp_register_bridge.v
|   |
|   +-- transport/
|   |   +-- fp_sim_host.v
|   |   +-- fp_host_adapter.v
|   |
|   +-- application/
|       +-- reconstructed_daq_top.v
|
+-- sim/
|   +-- tb_wire.v
|   +-- tb_trigger.v
|   +-- tb_pipe.v
|   +-- tb_register_bridge.v
|   +-- tb_full_system.v
|
+-- docs/
    +-- endpoint_specification.md
    +-- timing_specification.md
    +-- host_api_mapping.md
```

This separation allows us to replace the transport layer without rewriting the application logic.

# 10. Recommended implementation sequence

I would not generate all the RTL simultaneously.

Instead, I recommend:

<list connector="solid" marker="number" gap={2}>
  <list-item>
    **Stage 1 — Wire endpoints**

    Implement WireIn, WireOut, endpoint address decoding and response aggregation.

    Verification: write several values from a simulated host and read them back.
  </list-item>
  <list-item>
    **Stage 2 — Trigger endpoints**

    Implement TriggerIn, TriggerOut and clock-domain crossing.

    Verification: generate host triggers in one clock domain and capture them in another.
  </list-item>
  <list-item>
    **Stage 3 — Register Bridge**

    Implement the 32-bit register address/data interface and its read/write timing.

    Verification: consecutive writes, consecutive reads, and simultaneous read/write cases.
  </list-item>
  <list-item>
    **Stage 4 — Pipe endpoints**

    Implement FIFO-based PipeIn and PipeOut.

    Verification: sequential transfers, interrupted transfers, empty/full conditions and data integrity.
  </list-item>
  <list-item>
    **Stage 5 — Host simulation**

    Build a testbench capable of issuing the equivalent of host API operations.

    Verification: run complete host-to-FPGA-to-host transactions.
  </list-item>
  <list-item>
    **Stage 6 — Application integration**

    Connect the replacement interface to the reconstructed DAQ application.
  </list-item>
</list>

# 11. One important issue concerning the 2015 manual

This manual uses Xilinx ISE-era `.ngc` files.

That is important if we eventually target Vivado.

The manual describes:

- Black-box Verilog/VHDL declarations.
- Pre-synthesized Xilinx NGC modules.
- Xilinx Translate and implementation steps.

These are historical implementation artifacts. They should not be assumed to be directly usable in a modern Vivado project.

For a modern Artix-7 design, for example, I would prefer a clean behavioral RTL reconstruction and a new synthesis/implementation flow.

We should also obtain the exact Opal Kelly board manual and FPGA model before implementing any physical interface pins.

---

# 12. What I want to investigate next in your actual project

The manual gives us the general specification. Your `covg_fpga-daq_v2` project can tell us which parts are actually necessary.

I would particularly like to build this mapping:

| Question | Evidence to inspect |
|---|---|
| Which FrontPanel endpoints are instantiated? | FPGA top-level Verilog |
| Which WireIns are used? | Python/C++ host source |
| Which WireOuts are read? | Python/C++ host source |
| Which TriggerIns are activated? | Host control methods |
| Which TriggerOuts are monitored? | Host event polling |
| Is Register Bridge actually instantiated? | FPGA HDL and host register calls |
| Are Pipe endpoints used? | Host transfer calls and FPGA HDL |
| Which clock drives each endpoint? | Clock-generation and top-level RTL |
| Which signals control the DAQ? | Application RTL and host configuration |

**I particularly want to establish whether `okRegisterBridge` is actually required in your target project, or whether WireIn/TriggerIn alone are sufficient.** There is no reason to implement an unnecessary endpoint.

## My next recommended action

Let's inspect `covg_fpga-daq_v2-onlysrc.zip` against this specification and produce an actual endpoint inventory, including every endpoint address, host API caller, associated FPGA signal, and its purpose.

That would take us from a generic Opal Kelly-compatible architecture to a concrete reconstruction specification for your actual FPGA project.

## ?? User

User A.T.: 20261220-08:33:35

try do ?

## ?? Assistant

Assistant A.T.: 20261220-08:35:13

Yes. I tried to locate **`covg_fpga-daq_v2-onlysrc.zip`** in both the current conversation files and your Library.

I could locate the Opal Kelly **FrontPanel User's Manual**, but I could not locate the `covg_fpga-daq_v2-onlysrc.zip` archive. I don't want to invent an endpoint inventory without inspecting the actual source code.

**Please upload `covg_fpga-daq_v2-onlysrc.zip` again.**

Once it's available, I'll perform a source-level audit and produce:

1. **Complete Opal Kelly endpoint inventory** — every `okWireIn`, `okWireOut`, `okTriggerIn`, `okTriggerOut`, `okPipeIn`, `okPipeOut`, and `okRegisterBridge` instance actually used.
2. **Endpoint address map** — addresses, widths, bit assignments, and connected FPGA signals.
3. **Host-to-FPGA call tracing** — Python/C/C++ calls that write values or activate triggers, traced to the corresponding RTL.
4. **FPGA-to-host tracing** — how the host reads status, measurements, and captured data.
5. **Python binding audit** — whether the project uses the official FrontPanel Python API, and exactly where.
6. **RTL reconstruction requirements** — which Opal Kelly modules must be reproduced, which can be replaced with simpler logic, and which parts belong to the physical USB/FPGA bridge rather than the user's application.

I'll distinguish **confirmed source-code findings** from **inferences based on the FrontPanel manual**.

## Attachments

- okFrontPanel-UM(1).pdf
- sediment://670fec057da8c98#file_00000000130881fdaf4268cbfd50437c#p_0.dcf08138c4.jpg
- sediment://872bf51b5a95bcb#file_00000000130881fdaf4268cbfd50437c#p_1.ba26495943.jpg
