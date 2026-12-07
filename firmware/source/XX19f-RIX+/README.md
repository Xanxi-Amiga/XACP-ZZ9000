# XX19f-RIX+ firmware source snapshot

XX19f-RIX+ is the highly optimized successor to the original XACP RasterIX
implementation in XX19d-RIX, retaining XACP v1.8.
The optimizations improve rendering throughput without changing the FPGA
clock or the number of texture mapping units.
XX19e was an intermediate private firmware build and was never publicly distributed.

## Qualified hardware configurations

- Amiga 4000 / CyberStorm MK I / 68060 at 50 MHz / MNT ZZ9000.
- Amiga 4000 / 68030 at 25 MHz / MNT ZZ9000.

Both configurations use Zorro III. Qualification applies to the firmware;
individual applications retain their own CPU and software requirements
(in particular, ZZMiniGL Beta 1 requires a 68060).

## FPGA

The FPGA project uses Vivado 2025.2, a 100 MHz fabric clock, one RasterIX
texture mapping unit and a 64-bit HP3 interface. There is no overclocking.
The project contains the optimized edge walker, registered edge look-ahead,
burst framebuffer clear, DDR command-list reader, write completion guard
and framebuffer read credits. For the application-level performance
summary, see the [firmware README](../../README.md).

The `fpga/` tree contains the RTL, Vivado project, block design, IP
configuration, constraints and local IP. Open the sole `ZZ9000_proto.xpr`.
The established project directory names are retained to preserve references.
The project excludes generated implementation products and caches.
Regenerate vendor IP products using the appropriate licensed tools.

The BOOT image is the original validated binary. This source snapshot has
been cleaned for distribution: HDL changes are limited to comments, and
project path metadata was adjusted for relocation. The cleaned project has
not been independently rebuilt in Vivado. All 103 XPR File references resolve.
See `PROVENANCE.json` and `SOURCE_FILE_SHA256SUMS.txt` for integrity records.

## Unit tests

`sim/tb_fastclear.sv` is the supplied FastClear testbench for 8- and
16-bit pixels. The testbench exercises the FastClear burst implementation.
`fpga/test/tb_XACPCommandReadCredit.sv` tests the read-credit buffer.
The optional Tcl launcher in `fpga/test/` requires an explicit new simulation
output directory in the Tcl variable `::G4C_SIM_DEST`. These tests have not
been rerun on this cleaned snapshot.

## ARM firmware and FSBL

The `arm/ZZ9000_proto.sdk/` tree contains ZZ9000OS, FSBL and BSP source
material from the intermediate firmware. The original FSBL and ARM ELF
SHA-256 values match the build record and all four nonempty ELF loadable
segments match the BOOT byte for byte. The FSBL was inherited unchanged
from XX19d-RIX. The ARM firmware adds the PAN context reset correction
and Image Service API 1.4 with cooperative JPEG decoding.

Source changes for distribution are limited to comments and documentation;
compiled ARM objects, ELF files and vendor BSP archives are excluded.
The source snapshot has not been cross-built after cleanup. The FSBL
requires regenerated PS initialization files and appropriate BSP build
products. See `BUILD_AND_VERIFICATION.md` for details.

The matching image-service SDK is under `arm/sdk/` and the repository SDK.
AmigaOS datatypes are not part of this firmware.

## Licensing

See `LICENSES.md`, the original source-file notices and `licenses/`.
RasterIX is by ToNi3141; original ZZ9000 hardware and firmware by MNT Research.
