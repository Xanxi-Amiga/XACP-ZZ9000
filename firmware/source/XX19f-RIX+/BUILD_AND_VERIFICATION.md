# Build and verification

The BOOT is the validated original XX19f-RIX+ binary, not a reconstruction
from this source snapshot. Its SHA-256 and original build component hashes
are recorded in PROVENANCE.json. The original FSBL and ZZ9000OS ELF hashes
were independently verified; every nonempty PT_LOAD segment matches the
corresponding BOOT payload byte for byte. The FPGA payload is the original
Vivado implementation; the source cleanup did not change HDL logic.

## FPGA

Use Vivado 2025.2 and the XC7Z020 project in fpga/. Regenerate licensed
vendor IP products. Open the project, validate the block design and check
synthesis, implementation and timing before exporting hardware. The
cleaned project has not been rerun in Vivado.

## ARM firmware

The supplied ZZ9000OS Makefile uses ARM GNU Toolchain 13.2 Rel1 with
newlib and an MSYS shell. Adjust the toolchain paths for a different host.
The original build used the existing BSP libraries. The libraries and
compiled objects are not redistributed in this source snapshot. Rebuild
or regenerate the matching libxil and libxilffs libraries in the BSP lib
folder using the appropriate AMD/Xilinx SDK/BSP and toolchain. The BSP
source, headers and configuration are retained.

From arm/ZZ9000_proto.sdk/ZZ9000OS, the original make targets are clean
and all. The Makefile generates the boot ROM image from the supplied
headers; its existing Python helper is a build dependency, not an
installation or repository update script. No network download is part
of that Makefile. The ARM source has not been cross-built after cleanup.

## FSBL

The original HP3 64-bit FSBL ELF is inherited from XX19d-RIX. FSBL source
and the supplied PS configuration are retained. The generated ps7_init.c
and ps7_init.h are not supplied; regenerate the matching PS initialization
and BSP using the licensed AMD/Xilinx tools and board configuration.
The original FSBL was not independently rebuilt from the source snapshot.
Do not assume regenerated artifacts are byte-identical to the originals.

## BOOT construction

The original Zynq Bootgen image contains the FSBL ELF, FPGA bitstream and
ZZ9000OS ELF in that order. Use the same board configuration and verify
all component hashes and timing before any newly built image is flashed.
The distributed BOOT does not need to be rebuilt to use this firmware.
