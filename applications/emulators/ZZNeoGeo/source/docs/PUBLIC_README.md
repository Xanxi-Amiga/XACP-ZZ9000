# ZZNeoGeo - SNK Neo Geo MVS on the MNT ZZ9000 (Core1, XACP)

ZZNeoGeo runs Neo Geo MVS arcade games on an Amiga fitted with an MNT ZZ9000. The whole board
(the 68000, the Z80 of the sound, the YM2610, the sprite and text renderer, the calendar clock,
the cartridge protections and decryptions) is emulated by a bare-metal program on the second ARM
core of the ZZ9000 (Core1), started through the XACP protocol (XX19d-RIX or newer; XX19f-RIX+ recommended). The
Amiga side only loads the ROM files, shows the picture on a Picasso96 screen, plays the sound
through AHI and reads the controllers.

Version 1.0 recognises 144 games in 238 ROM sets (see `docs/GAMES.txt`), with the Neo Geo
driver of FBNeo, the Cyclone 68000 core and the CZ80 Z80 core. For installation, BIOS files,
controls and requirements, see `docs/AMIGA_README.txt`.

## This source tree

This is the complete source of the Core1 blob `zzneogeo.bin`, published with every binary
release as its licences require.

| Directory | Content |
|---|---|
| `arm/` | the Core1 program: platform (MMU, cache, timers), ROM reception and CRC32, the parts of the FBNeo framework the driver uses (`zzn_burn.cpp`: memory, ROM loading, colours, driver selection), FBNeo's 68000 and Z80 interfaces over Cyclone and CZ80 (`zzn_sek.cpp`, `zzn_zet.cpp`), the board glue (`zzn_machine.cpp`), video conversion, sound output, the game catalog (`zzc_catalog.c`, generated) |
| `arm/fbneo/` | the Neo Geo driver, the YM2610 cores and the headers of FBNeo, byte-identical copies (`arm/fbneo/README.md`, `SHA256SUMS.txt`) |
| `arm/zzn_neo_palette.cpp`, `arm/neo_sprite_func.h` | the FBNeo palette file in a MODIFIED form (colour weights from tables, same colours) and the sprite renderers FBNeo's build generates, both written by `tools/neo_gen.py` |
| `third_party/` | Cyclone 68000 (generated ARM core, generator, configuration), CZ80, PicoDrive port headers |
| `arm/zzc_shared.h` | the shared-memory contract between the Amiga programs and the blob |
| `licenses/` | licence texts and a summary of where each part comes from (`licenses/README.md`) |
| `tests/` | optional host tests: the catalog against the compiled driver, and the blob under qemu-arm on YOUR files of a set |
| `tools/` | offline build script, source checks, catalog generator, palette and sprite generator, games list |
| `docs/` | Amiga README, games list, memory map |

The Amiga programs (launcher, GUI, controller test) are distributed as binaries; they only
exchange data with the blob through `arm/zzc_shared.h` and contain none of the code above.

## Building the blob

    sh build_all.sh --blob-only

Offline; the compiler paths are at the top of `tools/build.py` (Arm GNU Toolchain 13.2 Rel1),
or given by the environment variables `ZZC_ARM_GCC`, `ZZC_ARM_GXX`, `ZZC_ARM_OBJCOPY`.

## The catalog

`tools/neogeo_catalog_gen.py` reads FBNeo's `d_neogeo.cpp` and keeps the games of the cartridge
system with the standard BIOS list, working, horizontal, for two players with a joystick and four
buttons; it writes `arm/zzc_catalog.c` (ROM files, sizes, CRC32, their place in the store, the
BIOS files) and `arm/zzn_drivers.h` (the driver entries the blob compiles in). `--list` prints the
sets kept and the sets left out with the reason.

    sh tests/run_host_test.sh /tmp/zzneogeo_test catalog

builds the driver for qemu-arm and compares every entry of the catalog with what the compiled
driver reports (file names, sizes, CRC32, order); no ROM is needed.

## Host test on your files

    sh tests/run_host_test.sh /tmp/zzneogeo_test 3600 <drawer of a set> <drawer of neogeo> mslug 300

Needs arm-none-eabi-gcc with newlib, qemu-arm and python3. It builds the blob sources for
qemu-arm user mode and plays the launcher's part: transfer of the files (CRC32 as on Core1),
the commit without the BIOS refused, a foreign file ignored, backup memory, date and time, start,
frames with scripted inputs, pictures every N frames and the sound in a WAV file.

No ROM is part of ZZNeoGeo.
