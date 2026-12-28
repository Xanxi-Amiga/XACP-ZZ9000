# XACP Applications

This directory contains the applications, games, emulators, multimedia tools and validation software developed for the Xanxi XACP platform on the MNT ZZ9000.

XACP applications use the ARM Cortex-A9 processors and DDR memory of the ZZ9000 to offload workloads from the Amiga 68k while retaining AmigaOS integration for display, input, files, audio and user interfaces.

The current platform baseline is:

```text
Firmware: XX19g-PM-RIX+
Protocol: XACP v1.8
```

## Current compatibility

XX19g-PM-RIX+ / XACP v1.8 is the current public firmware baseline. It retains
the v1.7 high Core1 arena and existing service allocations. Consult each
application's own README for minimum firmware requirements and validated
features; new GPU/image capabilities must be queried before use.

The XACP-compatible `zz9000.card` is required. Users moving from non-XACP
firmware must install the driver included in the XX19g-PM-RIX+ firmware package.
The driver is unchanged from earlier XACP releases, including XX19c.
[Download the current firmware package](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B).

Historical firmware builds are retained for reference, regression testing and documentation of the platform's evolution, but they are not required for normal use of current applications.

The only exception is the set of **very early fractal / Core1 demonstration programs from early May 2026**. These predate the current XACP architecture and are preserved for historical purposes only. They should not be considered part of the current compatibility baseline.

---

## Arcade and console emulation

The five multi-game arcade emulators cover **250 games and 779 recognised ROM sets**.
Classics include Street Fighter II and III, Final Fight, Golden Axe,
Moonwalker, Altered Beast, Alien Storm, Metal Slug, The King of Fighters
and Garou: Mark of the Wolves.

[Arcade and console emulator catalogue](emulators/README.md) |
[Games and standalone arcade releases](games/README.md)

## Application overview

| Directory                               | Application               | Role                                           | Status               |
| --------------------------------------- | ------------------------- | ---------------------------------------------- | -------------------- |
| `ZZSID/ZZSIDPlayGUI/` | **[ZZSIDPlayGUI 1.0](ZZSID/ZZSIDPlayGUI/README.md)** | Commodore 64 SID music player; ARM Core1 reSID emulation, 1SID/2SID stereo and AHI output | Current |
| `ZZMiniGL/` | **[ZZMiniGL Beta 1](ZZMiniGL/README.md)** | MiniGL 29.1 library: compatible 68k applications render through ARM Core1 and RasterIX | Beta / pre-release |
| `ZZMIDI/`                               | **[ZZMIDI / ZZMIDIPlay 1.02](ZZMIDI/README.md)**                | SoundFont MIDI synthesis using the ZZ9000 ARM  | Current              |
| `ZZVGMPlay/` | **[ZZVGMPlay 1.0](ZZVGMPlay/README.md)** | VGM/VGZ music, sound-chip emulation on Core1 | Current |
| `ZZSpeech/`                             | **ZZSpeech**              | CMU Flite speech synthesis on ARM Core1        | Current              |
| `ZZScreensaver/` | **[ZZScreensavers 1.2](ZZScreensaver/README.md)** | Earth/Julia on Core1; Solar Winds and Digital Rain via RasterIX (Digital Rain: approximately 60 FPS at 640x480) | Current |
| `emulators/ZZPicodrive/ZZPicodriveMD/` | **[ZZPicoDriveMD 1.2](emulators/ZZPicodrive/ZZPicodriveMD/README.md)** | Sega Mega Drive / Genesis; smooth PAL/NTSC gameplay | Current |
| `emulators/ZZPicodrive/ZZPicodriveSMS/` | **[ZZPicoDriveSMS 1.2](emulators/ZZPicodrive/ZZPicodriveSMS/README.md)** | Sega Master System with YM2413 FM sound | Current |
| `emulators/ZZPicodrive/ZZPicodrive32X/` | **[ZZPicoDrive32X 1.2.1](emulators/ZZPicodrive/ZZPicodrive32X/README.md)** | Sega 32X with dual-SH-2 recompilation and six-button controller support | Current |
| `emulators/ZZPicodrive/ZZPicodriveVR/` | **[ZZPicoDriveVR 1.2](emulators/ZZPicodrive/ZZPicodriveVR/README.md)** | Original Mega Drive Virtua Racing cartridge with SVP emulation | Current |
| `emulators/ZZPicodrive/ZZPicodriveMegaCD/` | **[ZZPicoDriveMegaCD 1.2](emulators/ZZPicodrive/ZZPicodriveMegaCD/README.md)** | Sega Mega-CD / Sega CD, CHD disc images and Sega CD 32X support | Current |
| `emulators/ZZCPS1/` | **[ZZCPS1 1.0.1](emulators/ZZCPS1/README.md)** | Capcom CPS-1 arcade emulation on ARM Core1; 30 games, 142 ROM sets and QSound stereo | Current |
| `emulators/ZZCPS2/` | **[ZZCPS2 1.0](emulators/ZZCPS2/README.md)** | Capcom CPS-2 arcade emulation on ARM Core1; 36 games, 257 ROM sets and QSound stereo | Current |
| `emulators/ZZSystem16/` | **[ZZSystem16 1.0](emulators/ZZSystem16/README.md)** | Sega System 16A/16B/18 arcade emulation on ARM Core1; 34 games, 89 ROM sets | Current |
| `emulators/ZZCPS3/` | **[ZZCPS3 1.0](emulators/ZZCPS3/README.md)** | Capcom CPS-3 arcade emulation on ARM Core1; 6 games, 53 ROM sets | Current |
| `emulators/ZZNeoGeo/` | **[ZZNeoGeo 1.0](emulators/ZZNeoGeo/README.md)** | SNK Neo Geo MVS/AES cartridge emulation on ARM Core1; 144 games, 238 ROM sets | Current |
| `games/ZZDoom/` | **ZZDoom** | Doom engine running on ARM Core1 | Current |
| `games/ZZQuake/`                        | **ZZQuake 1.0**           | Quake software renderer running on ARM Core1   | Current              |
| `games/ZZQuakeGL/` | **[ZZQuakeGL 1.0](games/ZZQuakeGL/README.md)** | Original GLQuake renderer with FPGA RasterIX 3D acceleration | Current |
| `games/ZZHalfLife/` | **[ZZHalfLife 1.0](games/ZZHalfLife/README.md)** | Half-Life on ARM Core1 with RasterIX acceleration; original Steam game data required | Current |
| `games/ZZQuake2/` | **[ZZQuake2 1.0](games/ZZQuake2/README.md)** | Quake II with software, TinyGL and RasterIX renderers | Current |
| `games/ZZQuake3/` | **[ZZQuake3 1.0](games/ZZQuake3/README.md)** | Quake III Arena on ARM Core1 with RasterIX rendering | Current |
| `games/ZZVirtuaRacingRIX/` | **[ZZVirtuaRacingRIX 1.0](games/ZZVirtuaRacingRIX/README.md)** | Enhanced Virtua Racing Deluxe (32X), RasterIX 3D at 640x480, up to 60 displayed images/s | Current |
| `games/ZZOpenLara/` | **[ZZOpenLara 1.0](games/ZZOpenLara/README.md)** | Tomb Raider I with software and RasterIX rendering | Current |
| `games/ZZDiablo/` | **[ZZDiablo 1.0](games/ZZDiablo/README.md)** | Diablo (1996) on ARM Core1 with DevilutionX 1.5.5; software rendering, 640x480 and 800x600 | Current |
| `games/ZZQuakeHighRes/`                 | **ZZQuake HighRes 1.0**   | Quake 640x480 / 800x600 / 1024x768 on Core1   | Current              |
| `games/ZZDarkForcesNEXT/`               | **ZZDarkForcesNEXT**      | The Force Engine / Dark Forces on ARM Core1    | Current              |
| `games/ZZRastan/`                       | **ZZRastan 1.0**          | Rastan arcade hardware recreation on ARM Core1 | Current              |
| `games/ZZStrider/` | **[ZZStrider 1.0](games/ZZStrider/README.md)** | Strider / Capcom CPS-1 arcade emulation on ARM Core1 | Current |
| `mpegplayer/`                           | **ZZ-MPEG**               | MPEG-1 video / MP2 audio playback              | Advanced Beta        |
| `mp3/`                                  | **[ZZPlayGUI 1.1](mp3/README.md)** | ARM-accelerated MP3 / MP2 playback (legacy CLI archived) | Current |
| `mp3/`                                  | **zz9000.engine**          | AmigaAMP external ARM decoding engine          | Current / historical |
| `mp3/`                                  | **mpega.library**          | XACP-backed MPEGA-compatible decoding          | Current / historical |
| `benchmarks/`                           | **ZZBench GUI**           | 68k / ARM / memory bandwidth benchmark         | Current              |
| `fractals/core1-julia-v2/`              | **JuliaV2**               | Core1 execution and clean-return validation    | Current validation   |
| `fractals/`                             | **early ZZFractal demos** | Early XACP graphical experiments               | Historical only      |

Detailed installation, usage and licensing information belongs in each application's own directory.

---

# ZZMIDI

Directory:

```text
ZZMIDI/
```

ZZMIDI provides General MIDI / SoundFont synthesis using the ZZ9000 ARM.

The Amiga side handles the user interface, files and AHI playback while the firmware-side ARM service performs MIDI parsing and SoundFont synthesis using TinySoundFont.

Main capabilities include:

```text
SoundFont MIDI synthesis
TinySoundFont ARM rendering
TinyMidiLoader MIDI parsing
SoundFont banks up to the supported XACP staging limit
AHI audio playback
GUI MIDI file playback
persistent SoundFont reuse
XACP shared MIDI service
```

ZZMIDI is an example of a persistent **Core0 firmware service**, unlike applications such as ZZPicoDrive or ZZDoom which execute complete engines on Core1.

The ZZMIDI firmware memory regions are protected by the XACP shared DDR allocation model.

The standalone ZZMIDIPlay 1.02 update adds persistent default MIDI and SF2
drawers and a new Workbench icon. It is bundled in the XX19f-RIX+ package.
See the [ZZMIDI documentation](ZZMIDI/README.md) for release details and SoundFont recommendations.

---

# ZZVGMPlay

Directory:

```text
ZZVGMPlay/
```

ZZVGMPlay 1.0 is a VGM/VGZ game-music player for AmigaOS 3.x and ZZ9000.
The 68k application provides a GadTools interface, playlist, Repeat,
file loading and AHI output; chip emulation and stereo mixing run on
Cortex-A9 Core1.

Supported sound hardware includes OPL2/OPL3, YM2151, YM2203, YM2413,
YM2612, YM2610, SN76489, AY-3-8910/YM2149, SCC/SCC+, RF5C68, and
selected console and arcade sound engines. Supported music includes
soundtracks from Sega System 18, Neo Geo, Mega Drive / Genesis,
Master System FM, NES, Game Boy, PC Engine, Atari ST, MSX and Apple IIGS.
Individual VGM/VGZ files may use unsupported chips or commands.

**Requires XACP firmware XX19c or later** and AHI audio support.
Download music packs from https://vgmrips.net/ (no copyrighted music
is distributed with the player).

Sources and offline MSYS build instructions: [ZZVGMPlay/README.md](ZZVGMPlay/README.md).

Release: https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVGMPlay-1.0

---

# ZZSIDPlayGUI

Directory: [ZZSID/ZZSIDPlayGUI/](ZZSID/ZZSIDPlayGUI/README.md)

ZZSIDPlayGUI 1.0 is a Commodore 64 SID music player for AmigaOS 3.x and the MNT ZZ9000.

The native 68k GadTools application provides playlist management, subtune selection, autoplay, configurable music directories and stereo AHI output.

C64 CPU emulation and reSID sound synthesis run on the ZZ9000 ARM Cortex-A9 Core1, with support for MOS 6581 and 8580 emulation.

Version 1.0 supports both 1SID and 2SID playback, including independent stereo channels, automatic SID address detection and extended SID addressing. Both SID chips must use the same model.

The 2SID implementation was tested on a real Amiga 4000 / ZZ9000 and compared with an USBSID-Pico equipped with two real MOS 6581 chips.

The ARM Core1 binary is embedded in the Amiga executable. No separate ARM file is required.

**Requires:** AmigaOS 3.x, ZZ9000 with compatible XACP firmware and AHI audio support.

**License:** GNU GPL v2, including the corresponding source code and third-party notices.

Future developments include playsid.library support and SID MIDI support.

See [ZZSIDPlayGUI documentation](ZZSID/ZZSIDPlayGUI/README.md) for installation, features, limitations and source build instructions.

---

# ZZSpeech

Directory:

```text
ZZSpeech/
```

ZZSpeech provides speech synthesis for AmigaOS using CMU Flite running on ZZ9000 ARM Core1.

The Amiga side provides:

```text
resident daemon
Intuition / GadTools GUI
ZZSay command-line client
ZZSPEECH: DOS handler
AHI playback
WAV export
external .flitevox voice support
```

Unlike ZZMIDI, ZZSpeech does not require the speech engine to be permanently built into the main firmware.

The Flite Core1 program is loaded dynamically when ZZSpeech starts.

Only one dynamically loaded Core1 application can execute at a time, so ZZSpeech should be stopped cleanly before launching another Core1 application such as ZZPicoDrive, ZZDoom, ZZQuake, ZZQuake HighRes, ZZDarkForcesNEXT, ZZRastan or ZZVGMPlay.

ZZSpeech 1.0 is distributed as closed-source freeware. See its own documentation and license files for redistribution and third-party licensing terms.

---

# ZZScreensavers

Directory: `ZZScreensaver/`

[ZZScreensavers 1.2](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.2)
provides four screensavers for AmigaOS 3.x with the ZZ9000:

- `ZZScreensaverE`: rotating textured Earth at 640x480 on ARM Core1.
- `ZZScreensaverJ`: animated Julia fractal at 320x240 on ARM Core1.
- `ZZScreensaverS`: Really Slick Solar Winds at 640x480 RGB565 with FPGA
  RasterIX acceleration.
- `ZZScreensaverR` 1.0: MatrixView Digital Rain at 640x480 RGB565,
  combining ARM Core1 character rendering and RasterIX flare blending.
  Approximately 60 FPS across all three presets (80x60, 64x48 and 40x30
  character grids) on the tested Amiga 4000/68060. This is the seventh
  released XACP application to use RasterIX FPGA acceleration.
- `ZZScreensaverHotkeys` 1.3: Commodities helper for Ctrl-Alt-E, Ctrl-Alt-J,
  Ctrl-Alt-S and the new Ctrl-Alt-R. Solar Winds selects a random preset
  among 1, 2, 3, 4 and 6; preset 5 remains available manually. Digital Rain
  selects a random preset among 1, 2 and 3, avoiding immediate repeats.

Hotkeys is a manual shortcut launcher, not an automatic idle-time screen
blanker. Earth, Julia and Solar Winds remain unchanged from version 1.1.
The complete 1.2 LHA includes all four screensavers and Hotkeys; no previous
installation is required.

Solar Winds and Digital Rain require XX19d-RIX or compatible later firmware;
Digital Rain hardware measurements were performed with XX19e-RIX. Classic
AmigaOS 3.x, Picasso96 and a matching XACP `zz9000.card` are required.

Earth, Julia and Hotkeys are separate proprietary freeware executables.
Solar Winds and Digital Rain are GPL-2.0-or-later, with corresponding
68k/ARM/RasterIX sources and build scripts published in
[`ZZScreensaver/source/SolarWinds/`](ZZScreensaver/source/SolarWinds/) and
[`ZZScreensaver/source/MatrixRain/`](ZZScreensaver/source/MatrixRain/).

Digital Rain is based on MatrixView by Alex Zolotov, with contributions by
Tugrul Galatali and the MPlayer port by Pigeon. RasterIX GPU by ToNi3141.

[Digital Rain video at 60 FPS](https://youtu.be/gXnYjHUTfBw) | [ZZScreensavers documentation](ZZScreensaver/README.md).

---

# ZZPicoDrive

Directory: [emulators/ZZPicodrive/](emulators/ZZPicodrive/README.md)

ZZPicoDrive provides five Sega emulation editions for classic Amigas equipped with an MNT ZZ9000.

The emulation engines run on ARM Core1, while AmigaOS provides the Workbench launcher, Picasso96 display, input, audio and file access.

All five editions support synchronized PAL/NTSC gameplay with Paula or AHI audio output.

## [ZZPicoDriveMD 1.2](emulators/ZZPicodrive/ZZPicodriveMD/README.md)

Mega Drive / Genesis emulation with smooth PAL/NTSC presentation, SRAM, savestates and controller support.

## [ZZPicoDriveSMS 1.2](emulators/ZZPicodrive/ZZPicodriveSMS/README.md)

Sega Master System emulation with Yamaha YM2413 FM Sound Unit support, smooth PAL/NTSC presentation and savestates.

## [ZZPicoDrive32X 1.2.1](emulators/ZZPicodrive/ZZPicodrive32X/README.md)

Sega 32X emulation using dynamic recompilation for both SH-2 processors. Version 1.2.1 improves six-button controller handling and launcher startup reliability.

## [ZZPicoDriveMD Virtua Racing Edition 1.2](emulators/ZZPicodrive/ZZPicodriveVR/README.md)

Dedicated emulation of the original Mega Drive Virtua Racing cartridge, including its SVP processor. European, US and Japanese cartridge versions are supported.

## [ZZPicoDriveMegaCD 1.2](emulators/ZZPicodrive/ZZPicodriveMegaCD/README.md)

Sega Mega-CD / Sega CD emulation with CD audio, backup RAM, savestates, multi-disc support and Sega CD 32X compatibility. CHD is the recommended disc-image format.

**Firmware:** XACP XX19c or a later compatible XACP release. XX19f-RIX+ or a later compatible firmware is recommended, with the matching `zz9000.card`.

The original MD and SMS 1.1 releases remain in the [historical archive](emulators/ZZPicodrive/archive/).

Each edition provides an Amiga executable, complete corresponding sources and third-party licensing notices. No commercial game ROMs, Mega-CD BIOS files or disc images are included.

---

# ZZDoom

Directory:

```text
games/ZZDoom/
```

ZZDoom is a Doom port based on `doomgeneric`.

The Doom engine runs on the ZZ9000 ARM Core1 while AmigaOS provides the host environment.

Main features include:

```text
ARM Core1 Doom engine
320x200 output
640x400 output
Picasso96 RTG display
keyboard input
AHI sound effects
MIDI integration
AmigaOS file access
save / load support
clean Core1 stop and return
```

ZZDoom was one of the projects that established the practical dynamic Core1 application model later reused by more complex XACP software.

Historical ZZDoom binaries are retained in the application's own archive directory.

---

# ZZQuake

Directory:

```text
games/ZZQuake/
```

ZZQuake 1.0 runs the Quake software renderer on the ZZ9000 ARM Cortex-A9 Core1 while AmigaOS provides the launcher, Picasso96 display, input, file access and audio integration.

The original public release targets 320x240 in 32-bit RTG mode.

Main features include:

```text
ARM Core1 Quake engine
320x240 software rendering
Picasso96 RTG display
keyboard and mouse input
AHI sound effects
CD audio support
MP3 music backend
MHI music backend
registered Quake support
Scourge of Armagon support
Dissolution of Eternity support
AmigaOS file access
save / load support
clean Core1 stop and return
```

Quake game data is not included. Users must provide their own `pak0.pak` and, for registered Quake, `pak1.pak`.

The ARM Core1 component is derived from GPL-licensed Quake / quakegeneric code. Corresponding source is included in the ZZQuake directory. The Amiga-side launcher is distributed separately as proprietary freeware.

---

# ZZQuake HighRes

Directory:

```text
games/ZZQuakeHighRes/
```

ZZQuake HighRes 1.0 is the companion high-resolution pack for ZZQuake. It
provides three fixed-resolution builds while leaving the original 320x240
ZZQuake 1.0 release unchanged:

```text
ZZQuake640    640x480
ZZQuake800    800x600
ZZQuake1024   1024x768
```

The Quake engine and software renderer run on ZZ9000 ARM Core1. AmigaOS
provides Picasso96 presentation, input, file access and audio integration.

The public directory contains the three compiled Amiga launchers, Workbench
icons, matching Core1 blobs, and complete GPL-covered Core1 source/build
material. The Amiga launcher source remains private.

Original Quake game data is required and is not included.

---

# ZZQuakeGL 1.0

Directory: [`games/ZZQuakeGL/`](games/ZZQuakeGL/README.md)

[ZZQuakeGL 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuakeGL-1.0) runs Quake 1 with id Software's original GLQuake renderer,
hardware-accelerated by RasterIX in the ZZ9000 FPGA. The Quake engine and
GL renderer run on ARM Cortex-A9 Core1, while the Amiga 68k launcher handles
Picasso96 display, input, files and audio.

Four resolutions are supported: 320x240, 640x480, 800x600 and 1024x768.
On an Amiga 4000/68060, `timedemo demo1` measured 106.5, 48.0, 35.2
and 24.1 FPS respectively at 16-bit colour with XX19d-RIX. See the [firmware benchmarks](../firmware/README.md#rasterix-performance-comparison) for the XX19f-RIX+ results.

The Workbench icon defaults to **640x480**, **MUSIC=MP3** and **MAXFPS=50**.
Firmware XX19d-RIX or later compatible XACP firmware and a matching `zz9000.card` are required. XX19f-RIX+ is recommended.
Only the original Quake game (`id1`) is supported; mission packs and custom
`GAME=` mods are not supported in version 1.0. Original Quake data must be
supplied by the user; no commercial PAK files are included.

The Core1 engine and its corresponding GPL sources are published; the
separate Amiga 68k launcher is proprietary freeware.

[Gameplay video](https://youtu.be/cV312wjwoPc) | [Documentation](games/ZZQuakeGL/README.md)

---

# ZZMiniGL Beta 1

Directory: [`ZZMiniGL/`](ZZMiniGL/README.md)

[ZZMiniGL Beta 1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMiniGL-Beta1) provides an experimental `minigl.library`
29.1 ABI for compatible, unmodified 68k programs on a real 68060 and
MNT ZZ9000. The 68k application remains on the host CPU; rendering
commands execute on ARM Core1 and the RasterIX FPGA. This differs from
ZZQuakeGL, whose game engine itself runs on ARM Core1.

Validated software includes GLQuake R200, classic MiniGL GLQuake,
RadeonGL demonstrations and PiStorm3D demonstrations. The beta includes
the original, unmodified PiStorm3D `gears` demo and its chrome texture.
Other third-party applications and demos must be obtained separately.
Not every MiniGL function or application is supported. Requirements:
68060 with FPU, Picasso96 and XX19d-RIX or later compatible XACP firmware. XX19f-RIX+ is recommended.

The Amiga binaries and corresponding sources are available as separate
[pre-release assets](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMiniGL-Beta1). Keep `minigl.library` and
`ZZMiniGLLoad` from the same package together in the application
drawer; do not install this beta in `LIBS:`.

---

# ZZDarkForcesNEXT

Directory:

```text
games/ZZDarkForcesNEXT/
```

ZZDarkForcesNEXT runs The Force Engine and STAR WARS: Dark Forces natively on the ZZ9000 ARM Cortex-A9 Core1 while AmigaOS provides Workbench integration, Picasso96 display, input, AHI audio, filesystem access and optional CAMD MIDI.

Unlike a minimal reproduction of the original DOS version, ZZDarkForcesNEXT also exposes selected modern The Force Engine features while retaining the classic software-rendered game.

Main features include:

```text
native TFE execution on ARM Core1
320x200 to 800x600 software rendering
Picasso96 asynchronous triple buffering
Workbench launch and ToolTypes
AHI sound effects
internal SoundFont music
external CAMD MIDI
save/load and quicksave/quickload
pilot progression
persistent in-game configuration
Smooth VUE
Autorun
Crouch Toggle
secret-found messages
automap key colors
automap secret display
clean Core1 stop and return
```

Original Dark Forces commercial data is not included.

The TFE-derived Core1 component and corresponding source are distributed under GPL-2.0. The Amiga-side launcher is distributed separately as a closed-source binary.

---

# ZZQuake2

Directory: `games/ZZQuake2/`

[ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0)
ports Quake II to ZZ9000 ARM Cortex-A9 Core1 with three rendering options:

- ARM software renderer: 320x240, 640x480 and 800x600.
- ARM TinyGL software OpenGL: 320x240 and 640x480.
- RasterIX FPGA hardware renderer: 320x240, 640x480 and 800x600.

The RasterIX renderer requires XX19d-RIX or later compatible firmware (XX19f-RIX+ recommended); the software and TinyGL
modes remain compatible with XX19c. The Amiga 68k provides the launcher,
Picasso96 display, input, file access and audio integration.

Game saving/loading, sound and optional music are available. Cinematics are
not included. Users must supply their own legal Quake II demo or full-game
data; no commercial PAK files are distributed.

The eight Core1 executable variants are GPL-covered with corresponding source
and build instructions. The separate Amiga 68k launcher and GUI are freeware.

See [ZZQuake2 documentation](games/ZZQuake2/README.md).

---

# ZZQuake3 1.0

Directory: [`games/ZZQuake3/`](games/ZZQuake3/README.md)

[ZZQuake3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake3-1.0) brings Quake III Arena (ioquake3 1.36) to the
ZZ9000 ARM Core1 with RasterIX hardware acceleration. Full-screen 320x240,
640x480 and 800x600, FAST/NORMAL/QUALITY graphics profiles, local single-player
and bot matches, Workbench GUI, AHI or Paula SFX and MP3/MHI music.
Network multiplayer is not supported. Requires a 68060, Picasso96, ZZ9000
and original Quake III Arena 1.32 game data (not included).
Recommended firmware: **XX19f-RIX+** or later XACP-compatible firmware.

[Gameplay video](https://youtu.be/ynAn-ObFlGg) | [Documentation](games/ZZQuake3/README.md).

---

# ZZDiablo 1.0

Directory: [`games/ZZDiablo/`](games/ZZDiablo/README.md)

[ZZDiablo 1.0](games/ZZDiablo/README.md) runs Diablo (1996) on the ZZ9000 ARM Core1, based on a modified DevilutionX 1.5.5 engine. Software rendering in 256 colours at 640x480 or 800x600; no RasterIX required. The Amiga handles RTG display, AHI audio, files and input with XACP. Keyboard and mouse, CD32 controller, DB9 joystick and compatible USB controller support. Requires the user's original Diablo or shareware data.

Tested on an A4000/68060 with XX19g-family firmware; the intended minimum is XX19c and 68030, pending independent validation of that configuration.

[Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZDiablo_V1.0) | [Documentation](games/ZZDiablo/README.md) | [Gameplay video](https://youtu.be/dDJFrTwR60M)

---

# ZZVirtuaRacingRIX 1.0

Directory: `games/ZZVirtuaRacingRIX/`

[ZZVirtuaRacingRIX 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVirtuaRacingRIX-1.0) enhances Sega's Virtua Racing Deluxe
(32X) with GPU-accelerated polygon rendering on the ZZ9000 RasterIX FPGA.

- 640x480 hardware-accelerated 3D rendering, up to 60 displayed images/s
  using interpolation between the original game's approximately 20 FPS updates.
- Improved shadows, smoke, sky, draw distance and wheel animation.
- Original 32X logic and audio emulated by PicoDrive on ARM Core1.
- Workbench setup builds the executable from a user-supplied USA ROM;
  no commercial ROM is distributed.
- Requires XX19d-RIX or later compatible XACP firmware for RasterIX acceleration.
- Distributed under PicoDrive's historical non-commercial terms, with
  third-party components retaining their own licences.

[Gameplay video](https://youtu.be/NvPGxhvwGZo) | [Documentation](games/ZZVirtuaRacingRIX/README.md)

---


# ZZRastan

Directory:

```text
games/ZZRastan/
```

ZZRastan 1.0 is a standalone recreation of the original Rastan arcade hardware for Amiga systems equipped with the ZZ9000.

It is not a normal 68k game port.

The arcade CPUs and hardware are emulated on the ZZ9000 ARM Cortex-A9 Core1 while AmigaOS provides:

```text
program launch
Picasso96 / RTG display
keyboard and joystick input
AHI audio output
ROM loading
```

The ARM side implements:

```text
Cyclone 68000 execution
CZ80 Z80 execution
Taito video hardware
YM2151 FM audio
MSM5205 ADPCM audio
game scheduling
framebuffer rendering
```

Rastan World and Rastan Saga Japan ROM sets are supported.
No commercial game ROMs or game assets are distributed.
The source corresponding to the ARM Core1 blob is included where required by the applicable third-party licenses. The Amiga-side launcher and GUI remain proprietary.

---

# ZZStrider 1.0

Directory: [`games/ZZStrider/`](games/ZZStrider/README.md)

ZZStrider is a standalone emulator of the Capcom CPS-1 arcade hardware
for Strider (1989), based on the ZZRastan/XACP architecture and an
adapted FinalBurn Alpha CPS-1 emulation engine.

The complete arcade machine is emulated on the ZZ9000 ARM Cortex-A9
Core1, while AmigaOS handles program launch, Picasso96 display,
keyboard and controller input, ROM loading and AHI audio.

Main features:

- Full arcade speed on tested 68030 and 68060 systems.
- Cyclone 68000 and CZ80 Z80 emulation.
- CPS-1 software rendering on ARM Core1.
- YM2151 FM and MSM6295 ADPCM sound.
- Fullscreen RTG display.
- Keyboard, DB9 joystick and game controller support.
- GUI for ROM selection, difficulty and sound.
- Pause and resume.

Requires firmware XX19d-RIX or later XACP-compatible firmware,
Picasso96 and AHI unit 0 for audio.

Original arcade ROMs are required and are not included.

ZZStrider is distributed as freeware for non-commercial use.
ARM Core1 sources and third-party licence notices are provided.
The separate Amiga launcher and GUI remain proprietary.

[Download ZZStrider 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZStrider_V1.0) |
[Gameplay video](https://youtu.be/jJQBhGBkgtg) |
[Documentation](games/ZZStrider/README.md)

---

# ZZCPS1 1.0.1

Directory: [`emulators/ZZCPS1/`](emulators/ZZCPS1/README.md)

ZZCPS1 extends ZZStrider and ZZRastan into a single multi-game emulator
of the Capcom CPS-1 arcade hardware, using an adapted FB Alpha 2012
engine on the ZZ9000 ARM Cortex-A9 Core1. AmigaOS handles ROM loading,
Picasso96 display, input and AHI audio.

Main features:

- 30 games and 142 recognised ROM sets.
- Full-screen RTG display, scanlines and rotation for vertical games.
- YM2151/MSM6295 audio and QSound stereo for five games.
- Keyboard, DB9 joystick and CD32/USB controller support, with up to six game buttons and two players.
- Workbench game selection and ZZCPS1PadTest controller test and button-learning utility.
- ROM recognition by size and CRC32.

Requires XX19d-RIX or later XACP-compatible firmware. Recommended: current firmware XX19g-PM-RIX+.
Picasso96 and AHI are required. RasterIX and ZZ9000AX are not required.

Original arcade ROMs are required and are not included. ZZCPS1 is
freeware for non-commercial use; ARM Core1 sources, the shared game
catalog and third-party licence notices are provided.

[Download ZZCPS1 1.0.1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0) |
[Documentation](emulators/ZZCPS1/README.md)

---

# ZZCPS2 1.0

Directory: [`emulators/ZZCPS2/`](emulators/ZZCPS2/README.md)

ZZCPS2 extends the ZZCPS1 and ZZStrider architecture to Capcom CPS-2
arcade hardware, using an adapted FB Alpha 2012 engine on the ZZ9000
ARM Cortex-A9 Core1. AmigaOS handles ROM loading, Picasso96 display,
input and AHI audio.

- 36 games and 257 recognised ROM sets.
- Full-screen RTG display, scanlines and vertical-game rotation.
- QSound stereo with audio output limiter.
- Two players and six-button controller support.
- Workbench GUI and ZZCPS2PadTest controller utility.
- CRC32-based ROM recognition and program decryption at load time.

Requires XACP firmware XX19c or later. Recommended: current firmware XX19g-PM-RIX+.
Picasso96 and AHI are required. RasterIX and ZZ9000AX are not required.

Original arcade ROMs and matching key files are required and are not included.
ZZCPS2 is freeware for non-commercial use; ARM Core1 sources, the shared
catalog and third-party licence notices are provided.

[Download ZZCPS2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0) |
[Documentation](emulators/ZZCPS2/README.md)

---

# ZZSystem16 1.0

Directory: [`emulators/ZZSystem16/`](emulators/ZZSystem16/README.md)

Sega System 16A, System 16B and System 18 arcade emulation on ARM Core1,
including Golden Axe, Michael Jackson's Moonwalker, Altered Beast, Alien Storm,
Shinobi, Shadow Dancer, Fantasy Zone and Cotton.

- 34 games and 89 recognised ROM sets.
- Full-screen RTG, ZZScanlines for horizontal games, automatic vertical rotation.
- Original System 18 refresh option (57.23 Hz) and 60 FPS mode.
- AHI sound, two players, keyboard, DB9 joystick and CD32/USB gamepads.
- Workbench GUI with ROM verification and ZZSystem16PadTest controller utility.

Requires XX19d-RIX or later compatible XACP firmware; XX19f-RIX+ is recommended.
Use supported extracted ROM sets, including decrypted program ROMs where
required and the Moonwalker MCU ROM. No ROMs are included.

[Download ZZSystem16 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0) |
[Documentation](emulators/ZZSystem16/README.md)

---

# ZZCPS3 1.0

Directory: [`emulators/ZZCPS3/`](emulators/ZZCPS3/README.md)

All six Capcom CPS-3 arcade games on ARM Core1: Street Fighter III: New Generation,
2nd Impact and 3rd Strike, JoJo's Venture, JoJo's Bizarre Adventure and Red Earth / Warzard.

- 6 games and 53 recognised ROM sets.
- Full-screen RTG with ZZScanlines, original 59.6 Hz refresh and alternative 60.10 Hz mode.
- Stereo AHI sound, six game buttons and two simultaneous players.
- Workbench GUI with ROM verification and ZZCPS3PadTest controller utility.
- Arcade board settings saved between sessions.

Requires XX19d-RIX or later compatible XACP firmware; XX19f-RIX+ is recommended.
Use merged MAME ROM sets, including supported NO CD variants. CHD files
are not required. No ROMs are included.

[Download ZZCPS3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0) |
[Documentation](emulators/ZZCPS3/README.md)

---

# ZZNeoGeo 1.0

Directory: [`emulators/ZZNeoGeo/`](emulators/ZZNeoGeo/README.md)

SNK Neo Geo cartridge emulation on ARM Core1, including Metal Slug 1-5 and X,
The King of Fighters '94-2003, Garou: Mark of the Wolves, Fatal Fury,
Samurai Shodown, Blazing Star, Pulstar, Windjammers and many more.

- 144 games and 238 recognised ROM sets.
- Eight selectable BIOS options, including MVS, AES and Universe BIOS; MVS free play.
- Full-screen RTG with ZZScanlines, original 59.19 Hz refresh and alternative 60.10 Hz mode.
- Stereo AHI sound, four game buttons and two players.
- Workbench GUI with ROM verification and ZZNeoGeoPadTest controller utility.
- Board backup memory and high scores saved between sessions; synchronised real-time clock.

Requires XX19d-RIX or later compatible XACP firmware; XX19f-RIX+ is recommended.
Use merged MAME or FBNeo sets and the required Neo Geo BIOS files.
Neo Geo CD is not supported. No game ROMs or BIOS ROMs are included.

[Download ZZNeoGeo 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0) |
[Documentation](emulators/ZZNeoGeo/README.md)
