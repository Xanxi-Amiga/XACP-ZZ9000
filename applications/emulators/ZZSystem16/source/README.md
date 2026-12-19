# ZZSystem16 1.0 - Sega System 16 and 18 on the MNT ZZ9000 (Core1, XACP)

ZZSystem16 runs Sega System 16 and System 18 arcade games on an Amiga fitted with an MNT ZZ9000.
The whole arcade board (68000, Z80, the System 16 video, YM2151, UPD7759 or N7751 and DAC, the
8255 of the 16A, the simulated i8751 MCU; on the System 18 two YM3438, the RF5C68, the Genesis
VDP layer and, for Moonwalker, the 8751 running its own program) is emulated by a bare-metal program on the second ARM core of the
ZZ9000 (Core1), started through the XACP protocol of the XX19d-RIX firmware. The Amiga side only loads the ROM files, shows the picture
on a Picasso96 screen, plays the sound through AHI and reads the controllers.

Version 1.0 runs 34 System 16A, 16B and 18 games (89 MAME sets, recognised by CRC32): see
`docs/AMIGA_README.txt`. The System 18 games run at 60 frames per second as in FB Alpha 2012,
or at the board's own 57.23 Hz (screen included) with the option `57hz`.

## This source tree

This is the complete source of the Core1 blob `zzsys16.bin`, published with every binary release
as its licences require.

| Directory | Content |
|---|---|
| `arm/` | the Core1 program: platform (MMU, cache, timers), ROM reception and CRC32, the parts of the FB Alpha framework the driver uses (68000 bus on Cyclone, Z80 on CZ80, ROM loading, drawing target), the board glue, video conversion, sound output, the game catalog (`zzc_catalog.c`) |
| `arm/fba/` | the System 16A, 16B and 18 drivers of FB Alpha 2012 and the chips they use, byte-identical copies (`arm/fba/README.md`, `SHA256SUMS.txt`) |
| `arm/fbneo/` | the MCS-51 core of FBNeo for Moonwalker's 8751, byte-identical copy (`arm/fbneo/README.md`, `SHA256SUMS.txt`) |
| `arm/port/` | headers that replace FB Alpha's for this program (68000 and Z80 interfaces, chips not used) |
| `arm/zzc_shared.h` | the shared-memory contract between the Amiga programs and the blob |
| `third_party/` | Cyclone 68000 (generated core), CZ80, PicoDrive port headers |
| `licenses/` | licence texts and a summary of where each part comes from (`licenses/README.md`) |
| `tests/` | optional host test (qemu-arm) on a synthetic ROM set generated on the fly: no Sega data |
| `tools/` | offline build script, source checks, catalog generator |
| `docs/` | Amiga README, memory map |

The Amiga programs (`ZZSystem16` launcher, `ZZSystem16GUI` front end, `ZZSystem16PadTest`
controller test) are distributed as binaries only. They contain none of the code listed in
`licenses/README.md` and talk to the blob only through `arm/zzc_shared.h`. The game catalog
`arm/zzc_catalog.c` is the single source of the game data for the blob and for these programs.

## Building the blob

    sh build_all.sh

The build is fully offline: nothing is downloaded and PATH is not changed. The compiler paths are
at the top of `tools/build.py` (Arm GNU Toolchain 13.2 Rel1 for `arm-none-eabi`) and can be
overridden by the environment variables `ZZC_ARM_GCC`, `ZZC_ARM_GXX` and `ZZC_ARM_OBJCOPY`.
Without the Amiga program sources the script builds the blob only, to `out/zzsys16.bin`, and
prints its size and checksums; `ZZSystem16/CHECKSUMS.txt` of the release gives those of the
published blob.

Optional host test (Linux, needs `arm-none-eabi-gcc` with newlib, `qemu-arm`,
`m68k-linux-gnu-gcc`, Python 3):

    sh tests/run_host_test.sh /tmp/zzs_test

It builds the blob sources for the host, runs them on synthetic System 16B, 16A and 18 sets and
checks the results (sound chips included), and compares the picture renderers with the FB Alpha
ones on random video states.

## Requirements on the Amiga

Amiga with a 68030 or better, MNT ZZ9000 with firmware XX19d-RIX (XACP v1.8), Picasso96 with a
640x480 32-bit screen mode, AHI (optional).

## ROMs

No ROM is part of ZZSystem16, in the binaries or in this tree. The user supplies the files of the
MAME sets of the games he owns.

## Licence

Non-commercial. ZZSystem16 contains the System 16 driver of FB Alpha 2012 (FB Alpha licence: no
commercial use, source of modifications published, no donation solicited), the MCS-51 core of
FBNeo (FBNeo licence, same terms; the core itself is free for non-commercial use, credits kept),
Cyclone 68000 (used under its MAME-licence option) and CZ80. Details and texts: `licenses/`.

Sega, System 16, System 18 and the game titles are trademarks of Sega Corporation or of their respective
owners. ZZSystem16 is an independent, unofficial program: it is not affiliated with or endorsed by
Sega.

## Credits

The FB Alpha team for the System 16 driver and its sound cores; the FBNeo team for the MCS-51
core (from Steve Ellenoff's i8051 core) and the Moonwalker 8751 timing; the MAME team for the
hardware documentation; Dave (FinalDave) and notaz for Cyclone 68000; notaz for PicoDrive; Stephane
Dallongeville for CZ80; MNT Research for the ZZ9000.

ZZSystem16 (c) 2026 Xanxi.
