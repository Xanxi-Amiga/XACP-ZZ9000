# ZZCPS2 1.0 - Core1 source

ZZCPS2 emulates the Capcom CP System II arcade hardware on the ARM Cortex-A9 Core1 of the MNT ZZ9000. It builds on ZZCPS1 and ZZStrider. The Amiga handles ROM loading, Picasso96 presentation, input and AHI audio.

## Source tree

| Directory | Contents |
| --- | --- |
| `arm/` | Core1 platform, ROM transport, CPS-2 board, catalog, MAME-derived 68000 decryption, QSound, EEPROM and output limiter |
| `arm/cps2/` | Adapted FB Alpha 2012 CPS-2 video and I/O engine, with FBNeo corrections |
| `third_party/` | Cyclone 68000, CZ80, PicoDrive headers and inherited YM2151 code |
| `licenses/` | Original licence notices and component provenance |
| `tests/` | Synthetic ROM regression tests and native audio limiter test |
| `tools/` | Offline build, source checks and catalog maintenance |
| `docs/` | Amiga manual and technical notes |

The shared catalog is compiled into the ARM blob, Amiga launcher and GUI. The separate Amiga applications are distributed as binaries. See [component licences](licenses/README.md).

## Build

```sh
sh build_all.sh
```

The public source tree builds `out/zzcps2.bin` only. The build is offline and does not change PATH. Compiler paths in `tools/build.py` target Arm GNU Toolchain 13.2 Rel1; `ZZC_ARM_GCC`, `ZZC_ARM_GXX` and `ZZC_ARM_OBJCOPY` may override them. The generated Cyclone assembly is included. The linker script includes ARM exception tables and arena bounds.

Optional Linux host test (requires arm-none-eabi GCC/G++ with newlib, qemu-arm, m68k-linux-gnu GCC, native GCC and Python 3):

```sh
sh tests/run_host_test.sh /tmp/zzc2_test
```

The tests generate synthetic ROMs locally; no commercial ROMs are included. The catalog maintenance tool needs a local copy of the MAME CPS-2 driver and is not run by the normal build.

## Requirements

Requires XACP firmware XX19c or later. Recommended: current firmware XX19f-RIX+. AmigaOS 3.x, compatible zz9000.card, Picasso96 and AHI for sound. 68030 or better is the target configuration. No RasterIX or ZZ9000AX required.

See [the Amiga manual](docs/AMIGA_README.txt) for supported games and usage. Original extracted ROM sets with their matching .key files are required.

## Licences and credits

Non-commercial freeware under the applicable component licences; this is not a single blanket licence. See [licenses/README.md](licenses/README.md) and [CREDITS.txt](CREDITS.txt).
