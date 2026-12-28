# XACP v1.8

**eXtended ARM Coprocessor Protocol for the MNT ZZ9000 Amiga RTG board.**

XACP uses the ZZ9000 ARM Cortex-A9 cores and DDR memory as a general
coprocessor platform while AmigaOS handles host integration such as RTG,
input, files, GUI, AHI audio and CAMD MIDI.

Current firmware:

```text
Firmware: XX19g-PM-RIX+
Protocol: XACP v1.8
```

Firmware build numbers and XACP protocol versions are separate.
XX19g-PM-RIX+ succeeds XX19f-RIX+ and retains XACP v1.8.

[Download the current XACP firmware and matching driver](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B) | [Browse all applications](applications/README.md)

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
projects include ZZDoom, ZZQuake, ZZQuake HighRes, ZZQuake2, ZZQuakeGL, ZZQuake3,
ZZVirtuaRacingRIX, ZZHalfLife, ZZOpenLara, ZZDiablo, ZZDarkForcesNEXT, ZZPicoDrive,
ZZRastan, ZZStrider, ZZCPS1, ZZCPS2, ZZSystem16, ZZCPS3, ZZNeoGeo,
ZZSpeech, ZZScreensavers (Earth, Julia, Solar Winds and Digital Rain),
ZZVGMPlay and experimental engines such as ZZPPC.

## XX19g-PM-RIX+ - Automatic Power Management

New on 22 December 2026: the optimized RasterIX implementation from XX19f-RIX+
now has automatic idle clock gating, alongside an independent ARM frequency
governor. **No overclocking, undervolting or voltage modification.** Active
RasterIX remains at 100 MHz and full-speed ARM remains at 666 MHz.

ZZPowerManager 1.0 is a native AmigaOS commodity with fixed frequencies, automatic
profiles, RIX ON/AUTO/OFF, saved startup settings and temperature monitoring.
Recommended: **ECO+ (166-666 MHz) with RIX AUTO**.
Historical measurements in a densely populated Amiga 4000 showed approximately
4 degrees C reduction of the Zynq-to-interior temperature differential with RIX gating
alone and approximately 9 degrees C with both mechanisms combined at 111 MHz. Actual
cooling depends on the system and workload.

The full set of XX19f-RIX+ firmware-package utilities and audio players is retained
and ZZPowerManager 1.0 is included. XACP v1.8 remains compatible with existing
applications. The validated BOOT is unchanged from the tested image.

- [ZZPowerManager 1.0 user guide](docs/XX19g-PM-RIX+/ZZPowerManager.md)
- [Thermal evaluation and chart](docs/XX19g-PM-RIX+/THERMAL_REPORT.md)
- [RTG performance and P96Speed data](docs/XX19g-PM-RIX+/RTG_PERFORMANCE.md)
- [Application qualification](docs/XX19g-PM-RIX+/QUALIFICATION.md)
- [Corresponding firmware source](firmware/source/XX19g-PM-RIX+/README.md)

![Thermal comparison](docs/XX19g-PM-RIX+/images/thermal_comparison.png)

## XX19f-RIX+ - Major RasterIX performance update

**XX19f-RIX+ is a highly optimized version of our original RasterIX
implementation for the MNT ZZ9000, introduced with XX19d-RIX.**

The release announces gains of +12% to +41%. The comparable benchmark
results listed below show frame-rate gains of **+12.8% to +40.1%** over XX19d-RIX, depending on the game and test.
All other tested RasterIX games for which precise benchmarking was not
practical showed smoother gameplay. The latter is a qualitative
observation, not a measured FPS gain.

These gains are achieved without overclocking or adding a second texture
mapping unit. The FPGA pipeline improvements include optimized edge walking,
registered edge look-ahead, burst framebuffer clear, a dedicated DDR command-list
reader, framebuffer write completion protection and colour/depth read credits.
It also includes Image Service API 1.4 with cooperative JPEG decoding.
RTG PAN reset fix: resolves an occasional duplicated display when
switching between applications using different screen resolutions.
This firmware fix was carried over from the unreleased XX19e firmware.
XACP v1.8 is retained, with a 100 MHz FPGA clock, one TMU and a 64-bit HP3 interface.

- [Download XX19f-RIX+ firmware and sources](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19f-RIX%2B)

### RasterIX performance comparison

Amiga 4000 / 68060 at 50 MHz / MNT ZZ9000. Results in FPS, without
overclocking or adding a second TMU. N/A means no comparable previous
measurement is available.

| Application | Resolution | XX19d-RIX | XX19f-RIX+ | Gain |
| --- | --- | ---: | ---: | ---: |
| ZZQuakeGL | 320x240 | 106.5 | 120.1 | +12.8% |
| ZZQuakeGL | 640x480 | 48.0 | 59.0 | +22.9% |
| ZZQuakeGL | 800x600 | 35.2 | 42.0 | +19.3% |
| ZZQuakeGL | 1024x768 | 24.1 | 28.1 | +16.6% |
| ZZQuake2 (RasterIX) | 640x480 | 33.4 | 46.8 | +40.1% |
| ZZQuake2 (RasterIX) | 800x600 | N/A | 37.4 | N/A |

ZZOpenLara and ZZHalfLife also benefit from the RasterIX optimizations,
with noticeably smoother gameplay. No precise comparative FPS gains
are reported for these two games.

For the separate GLQuake R200 / ZZMiniGL comparison, see the
[firmware benchmarks](firmware/README.md#zzminigl-comparison-glquake-r200-ahi-enabled).

## Qualified hardware configurations

- Amiga 4000 / CyberStorm MK I / 68060 at 50 MHz / MNT ZZ9000.
- Amiga 4000 / 68030 at 25 MHz / MNT ZZ9000.

Both configurations use Zorro III. Qualification applies to the firmware;
individual applications retain their own CPU and software requirements
(in particular, ZZMiniGL Beta 1 requires a 68060).

## Complete firmware package

`XACP.XX19g-PM-RIX+.firmware.package.zip` includes:

- Complete `BOOT_XX19g-PM-RIX+.bin` firmware image.
- **ZZPowerManager 1.0** - automatic and fixed profiles, RIX control, native commodity.
- Required XACP-compatible Picasso96 `zz9000.card`.
- ZZScanlines, ZZScanlinesGUI with Workbench icon, and ZZFwUpdate.
- **ZZPlayGUI 1.1** - MP3/MP2 playback, with Workbench icon.
- **ZZMIDIPlay 1.02** - General MIDI/SoundFont playback, with icon;
  the complete ZZMIDI 1.01 archive is also supplied separately in the MIDI drawer.
- **ZZVGMPlay 1.0** - VGM/VGZ playback, with icon and matching Core1 payload.
- **ZZSIDPlayGUI 1.0** - C64 SID playback, with icon and embedded Core1 engine.
- XACP `mpega.library` and the published AmigaAMP `zz9000.engine`.
- ZZMiniGL Beta 1 (optional, local application drawer only).
- Installation guide, component documentation, credits, licenses and SHA-256 checksums.

The driver and tools are unchanged from the XX19d-RIX package. The four
audio players and MiniGL are optional AmigaOS applications. No games,
AmigaAMP executable or AmigaOS JPEG/PNG datatypes are included.

## XACP v1.8  -  RasterIX and image decoding

XX19d-RIX introduced the RasterIX hardware 3D renderer to the ZZ9000 FPGA and
introduced XACP v1.8 with a dedicated JPEG/PNG image-service window. The
AmigaOS datatype clients are in development and will be released later.

With the release of ZZQuake3 1.0 alongside XX19f-RIX+, eight released XACP
applications now use RasterIX (counting Solar Winds and Digital Rain
separately within ZZScreensavers):

- [ZZHalfLife 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZHalfLife-1.0) - Half-Life running on ARM Core1 with FPGA RasterIX rendering at 320x240, 640x480 and 800x600. Requires original Steam game data. [Video](https://youtu.be/EkbUq131PZ8).
- [ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0) - Quake II with software, TinyGL and FPGA RasterIX renderers.
- [ZZQuake3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake3-1.0) - Quake III Arena on ARM Core1 with hardware-accelerated RasterIX rendering at 320x240, 640x480 and 800x600. Released alongside XX19f-RIX+. [Video](https://youtu.be/ynAn-ObFlGg).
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

The ZZQuake2 software and ARM TinyGL renderers, as well as the ZZOpenLara software renderer, remain compatible with XX19c. RasterIX acceleration requires XX19d-RIX or a later compatible firmware.

- [Previous firmware XX19d-RIX release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19d-RIX)
- [Firmware and corresponding sources](firmware/README.md)
- [XACP v1.8 developer notes](docs/XACP_V1_8_DEVELOPER_NOTES.md)
- [Image service and GPU SDK](sdk/README.md)
- [RasterIX FPGA source guide](docs/FPGA_RASTERIX_SOURCE_XX19f.md)

## ZZQuake3 1.0 - Quake III Arena on classic Amiga

**ZZQuake3 1.0 accompanies the release of XX19f-RIX+ and showcases the
major step forward in RasterIX performance on the ZZ9000.**

Based on ioquake3 1.36, the game engine runs on ARM Core1 with FPGA
RasterIX hardware acceleration. It offers full-screen gameplay at
320x240, 640x480 and 800x600, three graphics profiles (FAST, NORMAL and
QUALITY), single-player gameplay and Skirmish matches with bots, keyboard
and mouse input (including AZERTY), AHI or Paula sound effects, MP3 music
through the ZZ9000 or MHI, and a Workbench graphical launcher with saved
settings. Demo playback and benchmark mode are included.

### ZZQuake3 performance

Amiga 4000 / 68060 at 50 MHz, ZZ9000 with XX19f-RIX+, 16-bit Picasso96
screen, `TIMEDEMO four` (1,260 frames), without sound or music:

| Profile | 320x240 | 640x480 | 800x600 |
|---|---:|---:|---:|
| FAST | 62.1 | 46.6 | 37.0 |
| NORMAL | 45.5 | 29.9 | 23.6 |
| QUALITY | 37.7 | 25.9 | 20.7 |

Results in FPS. Actual gameplay performance depends on settings and scene.

Requires a 68060, MNT ZZ9000, Picasso96 and original Quake III Arena
1.32 game data (not included). The recommended firmware is **XX19f-RIX+ or
later XACP-compatible firmware**. The Windows ZZQ3Data utility and manual
preparation instructions are provided. Network multiplayer is not supported
in this release, but may be added in a future version.

- [ZZQuake3 1.0 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake3-1.0)
- [Installation, documentation and credits](applications/games/ZZQuake3/README.md)
- [ZZQuake3 1.0 gameplay video](https://youtu.be/ynAn-ObFlGg)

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

## XX19c stability update (historical release)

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
firmware/BOOT_XX19g-PM-RIX+.bin
```

ARM firmware, FSBL, BSP and FPGA source snapshot:

```text
firmware/source/XX19g-PM-RIX+/
```

The original BOOT and ARM/FSBL payloads have been verified. The cleaned
source snapshot has not been independently rebuilt. Historical builds and
source remain available for regression testing.
The preceding public BOOT is `firmware/archive/BOOT_XX19f-RIX+.bin`. Historical releases remain available.

## Applications

| Project | Role |
|---|---|
| **[ZZMIDI / ZZMIDIPlay 1.02](applications/ZZMIDI/README.md)** | SoundFont MIDI synthesis on Core0 with AHI playback |
| **[ZZVGMPlay](applications/ZZVGMPlay/README.md)** | VGM/VGZ game music; arcade, console and computer sound-chip emulation on Core1 |
| **[ZZSIDPlayGUI 1.0](applications/ZZSID/ZZSIDPlayGUI/README.md)** | Commodore 64 SID music player with ARM Core1 reSID emulation, 1SID/2SID stereo and AHI audio |
| **[ZZPicoDrive - MD / SMS / 32X / VR / Mega-CD](applications/emulators/ZZPicodrive/README.md)** | Sega console emulation on ARM Core1 |
| **[ZZCPS1 1.0.1](applications/emulators/ZZCPS1/README.md)** | Capcom CPS-1 arcade emulation on ARM Core1; 30 games, 142 ROM sets and QSound stereo |
| **[ZZCPS2 1.0](applications/emulators/ZZCPS2/README.md)** | Capcom CPS-2 arcade emulation on ARM Core1; 36 games, 257 ROM sets and QSound stereo |
| **[ZZSystem16 1.0](applications/emulators/ZZSystem16/README.md)** | Sega System 16A, 16B and 18 arcade emulation on ARM Core1; 34 games, 89 ROM sets |
| **[ZZCPS3 1.0](applications/emulators/ZZCPS3/README.md)** | All six Capcom CPS-3 arcade games on ARM Core1; 53 ROM sets |
| **[ZZNeoGeo 1.0](applications/emulators/ZZNeoGeo/README.md)** | SNK Neo Geo cartridge emulation on ARM Core1; 144 games, 238 ROM sets, MVS and AES BIOS modes |
| **[ZZPPC](applications/emulators/ZZPPC/README.md)** | Experimental PPC32/FPU execution on Core1 (proof of concept) |
| **[ZZDoom](applications/games/ZZDoom/README.md)** | Doom engine on Core1 |
| **[ZZQuake](applications/games/ZZQuake/README.md)** | WinQuake/quakegeneric software renderer on Core1 |
| **[ZZQuakeGL 1.0](applications/games/ZZQuakeGL/README.md)** | Quake 1 with original GLQuake renderer accelerated by RasterIX FPGA hardware |
| **[ZZMiniGL Beta 1](applications/ZZMiniGL/README.md)** | MiniGL 29.1 shared library for compatible 68060 applications; graphics offloaded to Core1 and RasterIX (pre-release) |
| **[ZZQuake2 1.0](applications/games/ZZQuake2/README.md)** | Quake II on Core1 with software, ARM TinyGL and FPGA RasterIX rendering |
| **[ZZQuake3 1.0](applications/games/ZZQuake3/README.md)** | Quake III Arena on ARM Core1 with RasterIX hardware acceleration, full-screen gameplay and bots |
| **[ZZHalfLife 1.0](applications/games/ZZHalfLife/README.md)** | Half-Life on ARM Core1 with FPGA RasterIX acceleration; original Steam game data required |
| **[ZZOpenLara 1.0](applications/games/ZZOpenLara/README.md)** | Tomb Raider I on Core1 with ARM software and FPGA RasterIX rendering |
| **[ZZDiablo 1.0](applications/games/ZZDiablo/README.md)** | Diablo (1996) on ARM Core1 via DevilutionX 1.5.5; 640x480 and 800x600, software rendering, no RasterIX required |
| **[ZZVirtuaRacingRIX 1.0](applications/games/ZZVirtuaRacingRIX/README.md)** | Enhanced Sega 32X Virtua Racing Deluxe with RasterIX 3D at 640x480, up to 60 interpolated images/s |
| **[ZZQuake HighRes](applications/games/ZZQuakeHighRes/README.md)** | 640x480, 800x600 and 1024x768 Quake builds on Core1 |
| **[ZZDarkForcesNEXT](applications/games/ZZDarkForcesNEXT/README.md)** | The Force Engine / Dark Forces on Core1 with enhanced TFE features |
| **[ZZRastan](applications/games/ZZRastan/README.md)** | Rastan arcade hardware recreation on Core1 |
| **[ZZStrider 1.0](applications/games/ZZStrider/README.md)** | Strider / Capcom CPS-1 arcade emulation on ARM Core1 |
| **[ZZSpeech](applications/ZZSpeech/README.md)** | Speech synthesis acceleration |
| **[ZZScreensavers 1.2](applications/ZZScreensaver/README.md)** | Core1 Earth and Julia plus RasterIX-accelerated Solar Winds and Digital Rain (approximately 60 FPS at 640x480) |
| **[ZZ-MPEG](applications/mpegplayer/README.md)** | MPEG-1 / MP2 playback |
| **[ZZPlayGUI 1.1 / MP3 tools](applications/mp3/README.md)** | ARM-accelerated MP3/MP2 decoding |
| **[zz9000.engine](applications/mp3/README.md)** | AmigaAMP external XACP engine |
| **[mpega.library integration](applications/mp3/README.md)** | MPEGA-compatible ARM decode path |
| **[ZZBench GUI](applications/benchmarks/)** | 68k/ARM/memory benchmarking |

Application material lives under `applications/`.

### Arcade emulation collection

**250 games and 779 recognised ROM sets across five multi-game arcade emulators.**
The standalone ZZRastan and ZZStrider releases are also available.

Play classics from Capcom, Sega and SNK on a real Amiga with a ZZ9000.
The arcade engines execute on ARM Core1; AmigaOS handles display, controls,
file access and audio output.

| Emulator | Arcade platform | Games | ROM sets | Download |
| --- | --- | ---: | ---: | --- |
| [ZZCPS1 1.0.1](applications/emulators/ZZCPS1/README.md) | Capcom CPS-1 | 30 | 142 | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0) |
| [ZZCPS2 1.0](applications/emulators/ZZCPS2/README.md) | Capcom CPS-2 | 36 | 257 | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0) |
| [ZZSystem16 1.0](applications/emulators/ZZSystem16/README.md) | Sega System 16A/16B/18 | 34 | 89 | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0) |
| [ZZCPS3 1.0](applications/emulators/ZZCPS3/README.md) | Capcom CPS-3 | 6 | 53 | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0) |
| [ZZNeoGeo 1.0](applications/emulators/ZZNeoGeo/README.md) | SNK Neo Geo MVS/AES | 144 | 238 | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0) |

Selection of supported games:

- **ZZCPS1**: Street Fighter II, Final Fight, Ghouls'n Ghosts, Cadillacs and Dinosaurs, The Punisher.
- **ZZCPS2**: Super Street Fighter II Turbo, Street Fighter Alpha, Marvel vs. Capcom, Darkstalkers, Alien vs. Predator.
- **ZZSystem16**: Golden Axe, Moonwalker, Altered Beast, Alien Storm, Shinobi, Shadow Dancer.
- **ZZCPS3**: Street Fighter III trilogy, JoJo's Venture, JoJo's Bizarre Adventure, Red Earth / Warzard.
- **ZZNeoGeo**: Metal Slug 1-5 and X, The King of Fighters '94-2003, Garou, Samurai Shodown, Blazing Star, Windjammers.

The arcade collection does not require RasterIX or a ZZ9000AX audio expansion.
Use a 68030 or better, Picasso96, the matching XACP card driver and AHI for sound.
XX19g-PM-RIX+ is recommended; each release documents its minimum requirements,
supported ROM sets and installation instructions. Game ROMs and BIOS ROMs
are not supplied.

[Complete arcade and console emulator catalogue](applications/emulators/README.md)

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

XX19f-RIX+ retains XACP v1.8 and the v1.7 high Core1 arena. Applications
targeting v1.7 must still check runtime capabilities for new GPU and
image-service functions.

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

RasterIX GPU by ToNi3141. Original ZZ9000 hardware and firmware by MNT
Research. XACP integration and optimizations by Xanxi. Thanks to the
ZZ9000/Amiga community for testing and technical discussion.

