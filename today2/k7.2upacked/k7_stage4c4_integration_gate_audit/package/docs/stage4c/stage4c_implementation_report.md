# Stage 4C — AXI-Stream compatibility increment (partial)

## Status

This is a first implementation increment, not completion of all Stage 4C work.
The XDMA module builds against the available Linux 6.12.107 headers. No FPGA
hardware test or Vivado regeneration has been performed.

## Source facts used

### Existing K7 engine IDs

The supplied K7 source defines these logical engine IDs:

| Legacy ID | Meaning |
|---:|---|
| 0 | TX path 0 |
| 1 | TX path 1 |
| 32 | RX path 0 |
| 33 | RX path 1 |

The Ethernet driver selects 0/32 for `USE_NW_PATH0` and 1/33 for
`USE_NW_PATH1`. The raw-data driver selects the same pair using `XRAWDATA0`
or its alternate build. These are two logical data paths, exposed through
raw-data and Ethernet client modules; they are not four independent physical
DMA directions.

### Legacy packet flags

`xdma_user.h` defines `PKT_SOP`, `PKT_EOP`, `PKT_ERROR`, `PKT_UNUSED`, and
`PKT_ALL`. In the K7 TX code, `PKT_ALL` means all fragments in a packet must be
queued together; SOP/EOP delimit the packet. The Ethernet TX path builds an
SG-like fragment array from the skb linear head and skb fragments. The raw
TX paths use page-backed buffers and offsets.

### XDMA AXI-Stream framing observation

In the supplied `libxdma.c`, `transfer_init()` sets `XDMA_DESC_EOP` on the last
descriptor of each libxdma transfer. In AXI-Stream mode, this is the driver's
packet-end mechanism. Therefore a single SG request that is split across
multiple internal libxdma transfers can create more than one EOP/TLAST.

The compatibility submit path now conservatively rejects an SG request whose
`orig_nents` exceeds the engine's `desc_max`, keeping one packet within one
libxdma transfer. This is intentionally stricter than the earlier Stage 4B
limit of two transfer slots. Larger packets/fragments will need a deliberate
coalescing or bounce-buffer strategy, not silent multi-transfer splitting.

## Implementation changes in this increment

1. Changed TX1's provisional physical channel from H2C1 to H2C0.
2. Changed RX1's provisional physical channel from C2H1 to C2H0.
3. Changed channel leases to be per legacy logical engine ID, rather than per
   physical XDMA channel. Thus TX0 and TX1 can have distinct owners while
   submitting to H2C0; RX0 and RX1 can have distinct owners while submitting
   to C2H0.
4. Changed the compatibility attach minimum to one physical H2C and one
   physical C2H engine.
5. Tightened SG request size to one libxdma transfer to avoid accidental
   additional AXI-Stream EOP/TLAST boundaries.
6. Documented that H2C stream submissions should use `ep_addr=0`.

## Important hardware routing limitation

Software queue multiplexing alone does NOT preserve the old path-0/path-1
separation inside the FPGA. The legacy NWL design had two separately selected
paths (including different BAR/register path offsets in the K7 client code).
With only one H2C stream and one C2H stream, the FPGA must have an explicit way
to distinguish and route path 0 versus path 1. Examples include a packet
metadata/header understood by FPGA logic, or a custom AXI-Stream mux/demux.
The XDMA AXI-Stream port must not be assumed to recreate the old NWL channel
routing automatically.

Until the replacement RTL's routing scheme is known, this mapping is only a
software scheduling arrangement and must not be treated as end-to-end path
compatibility. If the FPGA cannot route the two logical paths over one stream,
configure two H2C and two C2H channels instead.

## Current `.xci` facts and assumptions

The uploaded XCI is still configured as `AXI_Memory_Mapped`:

- `xdma_axi_intf_mm = AXI_Memory_Mapped`
- H2C channels = 1
- C2H channels = 1
- MM AXI data width = 128 bits
- MM AXI address width = 64 bits
- MSI enabled; MSI-X disabled

The 128-bit MM data width is NOT proof of the AXI-Stream data width after
conversion. The new stream width and stream-side options must be read from the
Vivado-regenerated XCI. The current XCI is not a Stream configuration.

## Not yet implemented

- Full `PktBuf` to SG conversion for skb-linear, skb-fragment and page-backed
  raw-data buffers.
- Preservation of `PKT_ALL` atomic packet submission at the legacy facade.
- H2C TX facade wired into `DmaSendPkt()` and `DmaSendPages_Tx()`.
- C2H RX posting, EOP flush, actual-length handling, and buffer replenishment.
- Translation to `UserGetPkt()` / `UserPutPkt()` callback ownership.
- Full four client module integration.
- Safe client unregister, active-request cancellation/drain and PCI remove.
- Verification of path-0/path-1 demultiplexing in replacement FPGA RTL.
- Vivado IP regeneration, bitstream build and board testing.

The existing `k7dma_compat_detach()` still has the previously documented
outstanding-request teardown limitation. Do not load this as a production
replacement or connect the K7 clients until teardown and RX ownership are
completed.
