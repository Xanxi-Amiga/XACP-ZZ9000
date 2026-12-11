# ZZCPS-1 1.0.1 - Capcom CPS-1 on the MNT ZZ9000 (Core1, XACP)

ZZCPS-1 runs Capcom CPS-1 arcade games on an Amiga fitted with an MNT ZZ9000. The whole arcade
board (68000, Z80, CPS-A/CPS-B video, YM2151 + MSM6295 or QSound) is emulated by a bare-metal
program on the second ARM core of the ZZ9000 (Core1), started through the XACP protocol of the
ZZ9000 firmware. The Amiga side only loads the ROM files, shows the picture on a Picasso96
screen, plays the sound through AHI and reads the controllers.

Version 1.0.1 runs 30 games (MAME parent sets) and 112 additional revisions (142 sets), recognised by
CRC32: see `docs/AMIGA_README.txt` for the list, controls and installation instructions.

## This source tree

This is the complete source of the Core1 blob `zzcps1.bin`, published with every binary release
as its licences require.

| Directory | Content |
|---|---|
| `arm/` | the Core1 program: platform (MMU, cache, timers), ROM loading and CRC32, CPS-1 board glue, video conversion, sound boards (YM2151 + MSM6295, QSound, Kabuki Z80), 93C46 EEPROM, the game catalog (`zzc_catalog.c`) |
| `arm/cps1/` | CPS-1 video and I/O engine from FB Alpha 2012, with corrections from FBNeo |
| `arm/zzc_shared.h` | the shared-memory contract between the Amiga programs and the blob |
| `third_party/` | Cyclone 68000 (generated core), CZ80, YM2151 (Jarek Burczynski), PicoDrive port headers |
| `licenses/` | licence texts and a summary of where each part comes from (`licenses/README.md`) |
| `tests/` | optional host test (qemu-arm) on synthetic ROMs generated on the fly: no Capcom data |
| `tools/` | offline build script, source checks, catalog maintenance tool |
| `docs/` | Amiga README, memory map and technical notes |

The Amiga programs (`ZZCPS1` launcher, `ZZCPS1GUI` front end, `ZZCPS1PadTest` controller test)
are distributed as binaries only. They communicate with the blob through `arm/zzc_shared.h`. The launcher and GUI also link
the public game catalog `arm/zzc_catalog.c`, derived from MAME and FB Alpha driver data.
The controller test is a separate Amiga program. See `licenses/README.md` for attributions.

## Building the blob

    sh build_all.sh

The build is fully offline: nothing is downloaded and PATH is not changed. The compiler paths are
at the top of `tools/build.py` (Arm GNU Toolchain 13.2 Rel1 for `arm-none-eabi`) and can be
overridden by the environment variables `ZZC_ARM_GCC`, `ZZC_ARM_GXX` and `ZZC_ARM_OBJCOPY`.
Without the Amiga program sources the script builds the blob only, to `out/zzcps1.bin`, and
prints its size and checksums; `ZZCPS1/CHECKSUMS.txt` of the release gives those of the
published blob.

Optional host test (Linux, needs `arm-none-eabi-gcc` with newlib, `qemu-arm`,
`m68k-linux-gnu-gcc`, Python 3):

    sh tests/run_host_test.sh /tmp/zzc_test

It builds the blob sources for the host, runs them on synthetic ROM sets and checks the results
(`tests/check_host.py`).

## Requirements on the Amiga

AmigaOS 3.x on a 68030 or better (target configuration), MNT ZZ9000,
Picasso96 with a 640x480 32-bit screen mode, and AHI for sound.
Requires XX19d-RIX or later XACP-compatible firmware. Recommended: current firmware XX19f-RIX+.

## ROMs

No ROM is part of ZZCPS-1, in the binaries or in this tree. The user supplies the files of the
MAME sets of the games he owns.

## Licence

Non-commercial. ZZCPS-1 contains code from FB Alpha 2012 and FBNeo (FB Alpha licence: non-commercial use and publication of source modifications), Cyclone 68000 (used
under its MAME-licence option), CZ80 and the YM2151 core of Jarek Burczynski, and follows MAME
for the hardware. Details and texts: `licenses/`.

## Credits

The FB Alpha and FBNeo teams for the CPS-1 driver, QSound, Kabuki and EEPROM code; the MAME
team (including Paul Leaman, Mirko Buffoni, Aaron Giles and Andrew Gardner) for the hardware references and driver data; Dave (FinalDave) and notaz for Cyclone 68000; notaz for
PicoDrive; Stephane Dallongeville for CZ80; Jarek Burczynski for the YM2151 core; MNT Research for the ZZ9000.

ZZCPS-1 (c) 2026 Xanxi.
