# ZZCPS3 - Capcom CPS-3 on the MNT ZZ9000 (Core1, XACP)

ZZCPS3 runs Capcom CPS-3 arcade games on an Amiga fitted with an MNT ZZ9000. The CPS-3 arcade board is emulated on the second ARM core of the ZZ9000
(Core1), using XACP. The Amiga handles ROM loading, Picasso96 display, AHI
sound and controller input.

**All six CPS-3 arcade games, 53 recognised ROM sets.**

- Street Fighter III: New Generation (1997)
- Street Fighter III 2nd Impact: Giant Attack (1997)
- Street Fighter III 3rd Strike: Fight for the Future (1999)
- JoJo's Venture (1998)
- JoJo's Bizarre Adventure (1999)
- Red Earth / Warzard (1996)

Full-speed arcade emulation on tested Amiga 68030 and 68060 systems, using
the FBNeo CPS-3 driver. Workbench game selection, stereo AHI sound,
two-player controls and saved board settings.

## Requirements

- AmigaOS 3.x, Amiga with a 68030 or better, and MNT ZZ9000.
- XACP firmware XX19d-RIX (v1.8) or newer.
- Picasso96 with a compatible 640x480 32-bit screen mode.
- AHI for stereo sound (optional).
- Your own compatible merged MAME ROM sets, including NO CD variants. CHD files are not needed.

See [the Amiga manual](AMIGA_README.txt) for installation, ROM sets and controls.

## This source tree

This is the complete source of the Core1 blob `zzcps3.bin`, published with every binary release
as its licences require.

| Directory | Content |
|---|---|
| `arm/` | the Core1 program: platform (MMU, cache, timers), ROM reception and CRC32, the parts of the FBNeo framework the driver uses (`zz3_burn.cpp`: memory, ROM loading, colours), the board glue (`zz3_machine.cpp`), video conversion, sound output, the game catalog (`zzc_catalog.c`) |
| `arm/fbneo/` | the CPS-3 driver, the SH-2 core and the headers of FBNeo, byte-identical copies (`arm/fbneo/README.md`, `SHA256SUMS.txt`) |
| `arm/zz3_sh2.cpp`, `arm/zz3_cps3run.cpp` | the two FBNeo files the blob compiles in a MODIFIED form (a faster SH-2 run loop and the driver's two calls that feed it; a faster character DMA), generated from the unchanged copies by `tools/sh2_fast_gen.py` |
| `arm/zzc_shared.h` | the shared-memory contract between the Amiga programs and the blob |
| `licenses/` | licence texts and a summary of where each part comes from (`licenses/README.md`) |
| `tests/` | optional host tests: the blob under qemu-arm on synthetic ROM sets generated on the fly (no Capcom data), the comparison of the modified SH-2 core with FBNeo's, and the comparison of the rewritten character DMA with FBNeo's |
| `tools/` | offline build script, source checks, catalog generator, SH-2 generator |
| `docs/` | Amiga README, memory map |

The Amiga programs (launcher, GUI, controller test) are distributed as binaries; they only
exchange data with the blob through `arm/zzc_shared.h` and contain none of the code above.

## Building the blob

    sh build_all.sh

Offline; the compiler paths are at the top of `tools/build.py` (Arm GNU Toolchain 13.2 Rel1),
or given by the environment variables `ZZC_ARM_GCC`, `ZZC_ARM_GXX`, `ZZC_ARM_OBJCOPY`.

## Emulation core

ZZCPS3 uses the FBNeo CPS-3 driver and SH-2 interpreter. The modified SH-2
execution loop and character DMA are marked in their respective source files.
The original upstream files, generation scripts and optional comparison tests
are included for reproducibility.

## Host tests

    sh tests/run_host_test.sh /tmp/zzcps3_test
    sh tests/run_host_test.sh /tmp/zzcps3_test 120 synth all

Needs arm-none-eabi-gcc with newlib, qemu-arm and python3. It builds the blob sources for
qemu-arm user mode, generates a synthetic set (`tests/make_synth_cps3.py`: a small SH-2 program
encrypted with the keys of the game as the board expects, a sound pattern) and plays the
launcher's part: transfer, settings memory, start, frames, picture, input and stereo sound
checks. `synth all` does it for every set of the catalog.

    sh tests/sh2_compare.sh <drawer with YOUR files of a set> sfiii3 3000

Needs the g++ of the build machine. It runs the game with the upstream and modified files and compares the
whole machine state, picture and sound after every frame.

    sh tests/dma_compare.sh

Needs the g++ of the build machine and no ROM: 360 000 character DMA transfers on random
streams (every length up to 400 bytes at every alignment, the longest runs, the end of the
character RAM), each through the rewritten function and through FBNeo's.

## Credits and licensing

Xanxi: XACP integration, Amiga applications and Core1 adaptation. Thanks to
Fitzsteve for real-hardware testing, MNT Research for the ZZ9000 and the
FBNeo, FinalBurn and MAME contributors for the emulation components.

Detailed upstream credits and licensing notices are in [licenses/README.md](../licenses/README.md)
and [licenses/FBNeo-License.txt](../licenses/FBNeo-License.txt).
ZZCPS3 is freeware for non-commercial use under the applicable component licences.
No ROM is part of ZZCPS3. ZZCPS3 is an independent, unofficial project, not affiliated
with or endorsed by Capcom.
