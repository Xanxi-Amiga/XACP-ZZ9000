# Build and verification

## Verified release inputs

The final A3c source/BSP snapshot was reconstructed from the exact 475-entry
base manifest and archived incremental changes, and compared with all 481
entries of the actual final-stage source manifest. All matched. Comments were
then cleaned; C-family and linker-script non-comment lexical tokens were
compared across 446 files. Original FPGA base input and RTL overlay manifests
were also verified before comment and project-path cleanup.

The original FSBL and final ARM ELF have been hashed and all three nonempty
PT_LOAD segments checked against the released BOOT. The original FPGA payload
was retained. The cleaned sources, including the newly prepared FPGA staging
helper, have not been independently compiled or synthesized.

## ARM firmware

Use Windows MSYS and ARM GNU Toolchain 13.2 Rel1 with newlib. The original
Makefile is preserved (apart from a comment). The build uses the explicit
Windows toolchain path, no PATH override and no downloads.

Two generated BSP archives are intentionally omitted from the source
distribution: `libxil.a` and `libxilffs.a`. Regenerate the matching BSP libraries
using the appropriate AMD/Xilinx SDK and board configuration, or restore your
own matching authorized local build products into
`arm/ZZ9000_proto.sdk/zz9000_bsp_new/ps7_cortexa9_0/lib/`. Original hashes are
recorded in ARM_INPUT_SOURCE_SHA256SUMS.txt.

The Analog Devices-generated `adau.h` and `adau_PARAM.h` carry a redistribution
restriction and are not included. Before building, obtain authorized matching
copies from the ZZ9000AX firmware generation materials or your licensed local
source tree and place them in `arm/ZZ9000_proto.sdk/ZZ9000OS/src/`; compare their
hashes with ARM_INPUT_SOURCE_SHA256SUMS.txt. Do not remove the vendor notices.

From `arm/ZZ9000_proto.sdk/ZZ9000OS/`:

```sh
make SHELL=sh -j2 all
```

All dependencies must be available locally. Do not use network-fetch scripts.
A rebuilt ELF must be independently checked, including linker/LOAD layout,
before use.

## FSBL and FPGA

The original HP3 64-bit FSBL ELF is inherited from the preceding firmware.
Regenerate the matching PS initialization sources (ps7_init.c/h) and BSP
with licensed AMD/Xilinx tools if rebuilding the FSBL. See
[FPGA implementation recipe](fpga/implementation/README.md) for the actual
integration sequence with Vivado 2025.2. The pre-integration block design is
not the final PM design. Do not export it as-is.

Zynq BOOT consists of the FSBL ELF, FPGA bitstream and ARM firmware ELF,
in that order. Validate exact component contents, address topology, clocks,
timing, CDC, DRC, and boot partitions before flashing any new build.

## ZZPowerManager 1.0

From `amiga/ZZPowerManager_1.0/` run `sh build_all.sh` under MSYS using
C:/amiga-gcc/bin/m68k-amigaos-gcc and -mcrt=nix20. The icon is retained.
The source is exactly the tested 1.0 implementation; only a documentation
path has been generalized for distribution. A separately built executable
needs Amiga hardware validation before distribution.

The distributed BOOT and commodity already work without rebuilding.
