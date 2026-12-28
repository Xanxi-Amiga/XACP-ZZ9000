# XACP Games

Games running on the ZZ9000 ARM Core1 through XACP.

Recommended firmware for current XACP games: [XX19g-PM-RIX+](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B).
See each game for its minimum firmware and CPU requirements.

## Arcade emulation

The standalone ZZRastan and ZZStrider releases are listed below. For the
five multi-game arcade emulators (ZZCPS1, ZZCPS2, ZZSystem16, ZZCPS3 and
ZZNeoGeo), see the [emulator catalogue](../emulators/README.md), covering
**250 games and 779 recognised ROM sets** across Capcom CPS-1/2/3, Sega System 16/18 and SNK Neo Geo.

## Available games

### ZZDiablo 1.0

[ZZDiablo](ZZDiablo/README.md) brings Diablo (1996) to the ZZ9000 ARM Core1 through XACP, using a modified DevilutionX 1.5.5 engine. Software rendering at 640x480 or 800x600 in 256 colours; no RasterIX required. Keyboard and mouse, CD32 gamepad, DB9 joystick and compatible USB controller support.

Tested on an A4000/68060 with XX19g-family firmware. Intended minimum: XX19c and 68030; independent validation pending. Original Diablo or shareware data is required and not included.

[Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZDiablo_V1.0) | [Documentation](ZZDiablo/README.md) | [Gameplay video](https://youtu.be/dDJFrTwR60M)


### ZZDoom
Doom engine running on the ZZ9000 ARM Core1, with AmigaOS handling RTG display,
input, audio, MIDI and file access.

### ZZQuake
Quake software renderer running on the ZZ9000 ARM Core1, with AmigaOS handling
Picasso96 display, input, audio and file access. The public 1.0 release targets
320x240 in 32-bit RTG mode. Quake game data is not included.

### ZZQuake HighRes
Companion high-resolution pack for ZZQuake with separate 640x480, 800x600 and
1024x768 builds. Each variant uses its own Amiga launcher and matching Core1
blob. The original ZZQuake 1.0 320x240 release remains available separately.
Quake game data is not included.

### ZZQuakeGL 1.0

[ZZQuakeGL](ZZQuakeGL/README.md) runs Quake 1 with id Software's original
GLQuake renderer, hardware-accelerated by RasterIX in the ZZ9000 FPGA. The
engine and GL renderer execute on ARM Cortex-A9 Core1, while the Amiga 68k
handles Picasso96 display, input, audio and file access.

Four rendering resolutions are supported: 320x240 (106.5 FPS), 640x480
(48.0 FPS), 800x600 (35.2 FPS) and 1024x768 (24.1 FPS), measured using
`timedemo demo1` on an Amiga 4000/68060 with ZZ9000 at 16-bit colour
using XX19d-RIX. See [XX19f-RIX+ benchmarks](../../firmware/README.md#rasterix-performance-comparison).

Requires XX19d-RIX or later compatible XACP firmware and an XACP-compatible `zz9000.card`.
The Workbench icon defaults to 640x480, MUSIC=MP3 and MAXFPS=50.
Original Quake `id1` data is required and is not distributed. Mission packs
and `GAME=` mods are not supported in v1.0. The Core1 sources are GPL-covered;
the Amiga launcher is binary-only freeware.

[Download ZZQuakeGL 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuakeGL-1.0) |
[Watch gameplay video](https://youtu.be/cV312wjwoPc).

### ZZDarkForcesNEXT
The Force Engine / STAR WARS: Dark Forces running natively on the ZZ9000 ARM
Core1, with AmigaOS handling Picasso96 display, input, AHI audio, filesystem
access and optional CAMD MIDI output. Supports resolutions from the original
320x200 up to 800x600, internal SoundFont music, external MIDI and selected
modern TFE features including Smooth VUE, autorun, crouch toggle and enhanced
secret/automap options. Original Dark Forces game data is not included.

### ZZQuake2 1.0

[ZZQuake2](ZZQuake2/README.md) brings Quake II to the ZZ9000 ARM Core1.
It provides three rendering backends:

- Core1 software: 320x240, 640x480 and 800x600.
- ARM TinyGL software OpenGL: 320x240 and 640x480.
- FPGA RasterIX hardware acceleration: 320x240, 640x480 and 800x600.

The RasterIX mode requires XX19d-RIX or later compatible XACP firmware.
XX19f-RIX+ is recommended.
Software and TinyGL rendering remain compatible with XX19c.
The 68k handles AmigaOS integration, Picasso96 display, input, file access
and audio. User-supplied Quake II data is required.

[Download ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0).

### ZZQuake3 1.0

[ZZQuake3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake3-1.0) brings Quake III Arena (ioquake3 1.36) to the
ZZ9000 ARM Core1 with RasterIX hardware acceleration. Full-screen 320x240,
640x480 and 800x600, FAST/NORMAL/QUALITY graphics profiles, local single-player
and bot matches, Workbench GUI, AHI or Paula SFX and MP3/MHI music.
Network multiplayer is not supported. Requires a 68060, Picasso96, ZZ9000
and original Quake III Arena 1.32 game data (not included).
Recommended firmware: **XX19f-RIX+** or later XACP-compatible firmware.

[Gameplay video](https://youtu.be/ynAn-ObFlGg) | [Documentation](ZZQuake3/README.md).

### ZZHalfLife 1.0

[ZZHalfLife](ZZHalfLife/README.md) brings the original Half-Life to the ZZ9000.
Xash3D FWGS and the Half-Life game code run on ARM Core1, with 3D graphics
accelerated by the RasterIX FPGA GPU. Supported resolutions are 320x240,
640x480 and 800x600; 640x480 is the reference resolution.

Requires XX19d-RIX / XACP v1.8 or compatible later firmware. Users must
provide their own original Steam copy of Half-Life. The supplied Windows
preparation tool reorganizes the game data into chapter-based archives
optimized for loading on the Amiga/ZZ9000 platform. No Valve game data is
distributed. Multiplayer is not supported.

[Download ZZHalfLife 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZHalfLife-1.0) |
[Watch gameplay video](https://youtu.be/EkbUq131PZ8).

### ZZOpenLara 1.0

[ZZOpenLara](ZZOpenLara/README.md) brings Tomb Raider I to ARM Core1, with
software rendering and RasterIX hardware acceleration. Software mode works
with XX19c; RasterIX requires XX19d-RIX or later compatible XACP firmware.
XX19f-RIX+ improves gameplay fluidity. Original Tomb Raider data is required.

[Download ZZOpenLara 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZOpenLara-1.0).

### ZZVirtuaRacingRIX 1.0

[ZZVirtuaRacingRIX](ZZVirtuaRacingRIX/README.md) enhances Sega's
Virtua Racing Deluxe (32X) with hardware-accelerated 3D graphics rendered
by the RasterIX GPU in the ZZ9000 FPGA at 640x480. Interpolation provides
up to 60 displayed images per second; original game logic and sound
remain emulated by PicoDrive on ARM Core1.

Improved shadows, smoke, sky, track draw distance and wheel effects.
Requires XX19d-RIX or later compatible XACP firmware for RasterIX.
The Workbench setup builds the executable from a user-supplied USA ROM;
the game ROM is not included.

[Download ZZVirtuaRacingRIX 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVirtuaRacingRIX-1.0) |
[Watch gameplay video](https://youtu.be/NvPGxhvwGZo).

### ZZRastan
Standalone recreation of the Taito Rastan arcade hardware for ZZ9000 Core1.
The original arcade CPUs and hardware are emulated on the ARM side, while the
Amiga handles launch, RTG display, input and AHI audio.

### ZZStrider 1.0

[ZZStrider](ZZStrider/README.md) brings the original Capcom Strider
arcade game (1989) to classic Amiga systems equipped with the ZZ9000.

Based on the ZZRastan/XACP architecture and an adapted FinalBurn Alpha
CPS-1 engine, the complete arcade machine is emulated on ARM Core1,
including software rendering and sound emulation.

Full arcade speed on tested 68030 and 68060 systems.

Requires firmware XX19d-RIX or later XACP-compatible firmware,
Picasso96 and AHI unit 0 for audio. Original arcade ROMs are not included.

[Download ZZStrider 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZStrider_V1.0) |
[Watch gameplay video](https://youtu.be/jJQBhGBkgtg).

See each game directory for requirements, installation and licensing details.
