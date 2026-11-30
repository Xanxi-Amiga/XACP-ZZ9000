# XACP v1.8

**eXtended ARM Coprocessor Protocol for the MNT ZZ9000 Amiga RTG board.**

XACP uses the ZZ9000 ARM Cortex-A9 cores and DDR memory as a general
coprocessor platform while AmigaOS handles host integration such as RTG,
input, files, GUI, AHI audio and CAMD MIDI.

Current public baseline:

```text
Firmware: XX19d-RIX
Protocol: XACP v1.8
```

Firmware build numbers and XACP protocol versions are separate.

## Why XACP?

The ZZ9000 is already an excellent RTG graphics card. XACP explores another
part of the hardware: its dual-core ARM processor and DDR memory.

The central idea is to make that processing power available to Amiga software,
allowing the ARM to act as an additional processor for demanding workloads
while the 68k and AmigaOS remain in control of the machine.

XACP has grown from early ARM/68k experiments in March and April 2026 and
public ARM fractal demonstrations on 7 May 2026 into a platform supporting
complete ARM-side engines, emulation, multimedia and persistent services
such as SoundFont MIDI synthesis.

**[Why XACP?  -  Origins, philosophy and goals](docs/WHY_XACP.md)**

## Architecture

### Core0 services

Persistent firmware-side services include MP3/MP2 decoding, ZZMIDI/SoundFont
synthesis and shared multimedia operations.

### Core1 applications

Complete engines can be dynamically loaded onto the second Cortex-A9. Current
projects include ZZDoom, ZZQuake, ZZQuake HighRes, ZZQuake2, ZZQuakeGL,
ZZVirtuaRacingRIX, ZZHalfLife, ZZDarkForcesNEXT, ZZPicoDrive, ZZRastan,
ZZStrider, ZZCPS1, ZZPPC, ZZSpeech, ZZScreensavers (Earth, Julia, Solar Winds and
Digital Rain), ZZVGMPlay and other experimental engines.

## XACP v1.8  -  RasterIX and image decoding

XX19d-RIX adds the RasterIX hardware 3D renderer to the ZZ9000 FPGA and
introduces XACP v1.8 with a dedicated JPEG/PNG image-service window. The
AmigaOS datatype clients are in development and will be released later.

RasterIX is now used by seven released XACP applications (counting Solar Winds
and Digital Rain as separate executables within ZZScreensavers):

- [ZZHalfLife 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZHalfLife-1.0) - Half-Life running on ARM Core1 with FPGA RasterIX rendering at 320x240, 640x480 and 800x600. Requires original Steam game data. [Video](https://youtu.be/EkbUq131PZ8).
- [ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0) - Quake II with software, TinyGL and FPGA RasterIX renderers.
- [ZZQuakeGL 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuakeGL-1.0) - Original GLQuake renderer with RasterIX FPGA hardware acceleration at 320x240 to 1024x768. [Video](https://youtu.be/cV312wjwoPc).
- [ZZScreensaverR 1.0 (ZZScreensavers 1.2)](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.2) - Matrix-style Digital Rain at approximately 60 FPS in 640x480 RGB565 across all three presets. [Video](https://youtu.be/gXnYjHUTfBw).
- [ZZScreensaverS (ZZScreensavers 1.2)](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.2) - FPGA-accelerated Solar Winds.
- [ZZOpenLara 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZOpenLara-1.0) - Tomb Raider I with software and FPGA RasterIX rendering.
- [ZZVirtuaRacingRIX 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVirtuaRacingRIX-1.0) - Enhanced Virtua Racing Deluxe (Sega 32X) with RasterIX 3D at 640x480 and up to 60 displayed images/s. [Video](https://youtu.be/NvPGxhvwGZo).

**[ZZMiniGL Beta 1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMiniGL-Beta1)** is a separate, experimental MiniGL 29.1
shared-library implementation for unmodified compatible 68k software. The
application engine remains on a real 68060; the ZZ9000 ARM Core1 and
RasterIX FPGA accelerate the rendering. This differs from ZZQuakeGL,
which runs the Quake engine and GL renderer on Core1.

The ZZQuake2 software and ARM TinyGL renderers, as well as the ZZOpenLara software renderer, remain compatible with XX19c. RasterIX acceleration requires XX19d-RIX.

- [Firmware XX19d-RIX release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19d-RIX)
- [Firmware and corresponding sources](firmware/README.md)
- [XACP v1.8 developer notes](docs/XACP_V1_8_DEVELOPER_NOTES.md)
- [Image service and GPU SDK](sdk/README.md)
- [RasterIX FPGA source guide](docs/FPGA_RASTERIX_SOURCE.md)

## XACP v1.7 (retained memory layout)

v1.7 preserves the XX19a / XACP v1.6 low DDR map and adds a large ARM-only
Core1 allocation:

```text
0x30000000 - 0x3F800000   248 MiB Core1 arena
0x3F800000 - 0x3FC00000     4 MiB guard
0x3FC00000 - 0x40000000     4 MiB firmware/hardware reserved
```

The legacy SMUSH Codec1/37/47 implementation is removed because its fixed
scratch buffers occupied the new arena; its ABI values remain reserved.

See:

```text
firmware/README.md
docs/XACP_V1_7_DEVELOPER_NOTES.md
sdk/xacp_memory_map_v1_7.h
```

## XX19c stability update (previous release)

XX19c supersedes XX19b while keeping the XACP v1.7 ABI and shared-memory map
unchanged.

It fixes a Core0/Core1 coexistence problem that could occur when a Core1
application was launched while a persistent Core0 service such as ZZMIDI was
active. On XX19c, the ZZMIDIGate workaround previously required for this
ZZDoom/Core1 startup conflict is no longer necessary.

XX19c also adds linker-time protection for the low firmware image so future
firmware growth cannot silently reach the framebuffer at `0x00200000`.

## Current firmware

```text
firmware/BOOT_XX19d-RIX.bin
```

Corresponding source:

```text
firmware/source/XX19d-RIX/
```

Historical builds and source remain archived for regression testing.

## Applications

| Project | Role |
|---|---|
| **[ZZMIDI](applications/ZZMIDI/README.md)** | SoundFont MIDI synthesis on Core0 with AHI playback |
| **[ZZVGMPlay](applications/ZZVGMPlay/README.md)** | VGM/VGZ game music; arcade, console and computer sound-chip emulation on Core1 |
| **[ZZSIDPlayGUI 1.0](applications/ZZSID/ZZSIDPlayGUI/README.md)** | Commodore 64 SID music player with ARM Core1 reSID emulation, 1SID/2SID stereo and AHI audio |
| **[ZZPicoDrive - MD / SMS / 32X / VR / Mega-CD](applications/emulators/ZZPicodrive/README.md)** | Sega console emulation on ARM Core1 |
| **[ZZCPS1 1.0](applications/emulators/ZZCPS1/README.md)** | Capcom CPS-1 arcade emulation on ARM Core1; 30 games, 142 ROM sets and QSound stereo |
| **[ZZPPC](applications/emulators/ZZPPC/README.md)** | Experimental PPC32/FPU execution on Core1 |
| **[ZZDoom](applications/games/ZZDoom/README.md)** | Doom engine on Core1 |
| **[ZZQuake](applications/games/ZZQuake/README.md)** | WinQuake/quakegeneric software renderer on Core1 |
| **[ZZQuakeGL 1.0](applications/games/ZZQuakeGL/README.md)** | Quake 1 with original GLQuake renderer accelerated by RasterIX FPGA hardware |
| **[ZZMiniGL Beta 1](applications/ZZMiniGL/README.md)** | MiniGL 29.1 shared library for compatible 68060 applications; graphics offloaded to Core1 and RasterIX (pre-release) |
| **[ZZQuake2 1.0](applications/games/ZZQuake2/README.md)** | Quake II on Core1 with software, ARM TinyGL and FPGA RasterIX rendering |
| **[ZZHalfLife 1.0](applications/games/ZZHalfLife/README.md)** | Half-Life on ARM Core1 with FPGA RasterIX acceleration; original Steam game data required |
| **[ZZOpenLara 1.0](applications/games/ZZOpenLara/README.md)** | Tomb Raider I on Core1 with ARM software and FPGA RasterIX rendering |
| **[ZZVirtuaRacingRIX 1.0](applications/games/ZZVirtuaRacingRIX/README.md)** | Enhanced Sega 32X Virtua Racing Deluxe with RasterIX 3D at 640x480, up to 60 interpolated images/s |
| **[ZZQuake HighRes](applications/games/ZZQuakeHighRes/README.md)** | 640x480, 800x600 and 1024x768 Quake builds on Core1 |
| **[ZZDarkForcesNEXT](applications/games/ZZDarkForcesNEXT/README.md)** | The Force Engine / Dark Forces on Core1 with enhanced TFE features |
| **[ZZRastan](applications/games/ZZRastan/README.md)** | Rastan arcade hardware recreation on Core1 |
| **[ZZStrider 1.0](applications/games/ZZStrider/README.md)** | Strider / Capcom CPS-1 arcade emulation on ARM Core1 |
| **[ZZSpeech](applications/ZZSpeech/README.md)** | Speech synthesis acceleration |
| **[ZZScreensavers 1.2](applications/ZZScreensaver/README.md)** | Core1 Earth and Julia plus RasterIX-accelerated Solar Winds and Digital Rain (approximately 60 FPS at 640x480) |
| **[ZZ-MPEG](applications/mpegplayer/README.md)** | MPEG-1 / MP2 playback |
| **[ZZPlayGUI / MP3 tools](applications/mp3/README.md)** | ARM-accelerated MP3/MP2 decoding |
| **[zz9000.engine](applications/mp3/README.md)** | AmigaAMP external XACP engine |
| **[mpega.library integration](applications/mp3/README.md)** | MPEGA-compatible ARM decode path |
| **[ZZBench GUI](applications/benchmarks/)** | 68k/ARM/memory benchmarking |

Application material lives under `applications/`.

## Third-party projects using XACP

XACP is also used by independent developers to take advantage of the ZZ9000 ARM Cortex-A9 processors alongside AmigaOS.

### Projects by SkiltonUSA

- **[ZZDosBox-ARM-68K](https://github.com/SkiltonUSA/ZZDosBox-ARM-68K)** - DOSBox PC emulation accelerated by the ZZ9000 ARM processor.
- **[ZZUAE-ARM-68K](https://github.com/SkiltonUSA/ZZUAE-ARM-68K)** - Amiga OCS/ECS emulation based on UAE4ARM, with an AmigaOS MUI frontend.
- **[ZZNes-ARM-68K](https://github.com/SkiltonUSA/ZZNes-ARM-68K)** - Nintendo Entertainment System emulation using the ZZ9000 ARM processor.
- **[ZZSNES-ARM-68K](https://github.com/SkiltonUSA/ZZSNES-ARM-68K)** - Super Nintendo emulation research for the ZZ9000.

These projects are independently developed and maintained by SkiltonUSA.

For downloads, documentation and the latest developments, visit the individual repositories or the [SkiltonUSA GitHub profile](https://github.com/SkiltonUSA).

## FPGA Acceleration Demos

| Project | Description |
|---|---|
| **[XACP-GPU / ZZGearRIX](demos/ZZGearRIX/README.md)** | Experimental RasterIX FPGA 3D acceleration on a real Amiga 4000/68060 with ZZ9000. Demonstrated on 11 October 2026: 59.53 FPS displayed and 163-166 FPS offscreen in ZZGear. |

XACP-GPU uses the ZZ9000's Cortex-A9 Core1 and the FPGA
RasterIX pipeline to accelerate 3D rendering.

[Video, technical details and benchmarks](demos/ZZGearRIX/README.md)

Experimental GPU demos and associated documentation are stored
under `demos/`.

## Host drivers

| Driver | Role |
|---|---|
| **[ZZ9000AX Fitzsteve Edition](drivers/README.md)** | Two-channel variant of the MNT ZZ9000AX AHI 4.19 driver for XACP game ports using AHI SFX together with MP3 or ZZMIDI music |

Driver material lives under `drivers/`.

## Compatibility

XX19d-RIX / XACP v1.8 is the current public baseline. It retains the
v1.7 high Core1 arena. Applications targeting v1.7 must still check
runtime capabilities for new GPU and image-service functions.


Use application, firmware, shared-memory definitions and `zz9000.card`
combinations that have been explicitly validated together. After replacing
firmware or the card driver, perform a complete power-off before testing.

XX19c remains XACP v1.7-compatible with applications validated for XX19b,
unless an individual application documents a stricter requirement.

## Repository structure

```text
applications/   Amiga applications and Core1 programs
drivers/        AmigaOS host drivers and XACP compatibility variants
docs/           protocol/developer documentation
firmware/       current firmware, source and historical archive
sdk/            shared XACP headers
demos/          FPGA acceleration and technical demonstrations
CHANGELOG.md    project history
```

## Source and licensing

Firmware and individual applications have separate licensing requirements.
Some Amiga-side Xanxi applications are proprietary freeware, while GPL and
other third-party components retain their original licenses. Each application
directory documents its own source/licensing split.

## Credits

XACP / Xanxi, 2026.

Thanks to MNT Research and the ZZ9000/Amiga community for the hardware
platform, testing and technical discussion.
