# Emulators

This directory contains emulator projects developed for classic Amigas equipped with an MNT ZZ9000 and XACP firmware.

For the released arcade emulators and ZZPicoDrive, emulation runs on the ZZ9000 ARM Cortex-A9 Core1, while AmigaOS handles the Workbench launcher, Picasso96 display, input, files and audio output.

## Arcade emulators

**250 games and 779 recognised ROM sets across five multi-game releases.**

| Emulator | Arcade platform | Games | ROM sets | Minimum firmware | Download |
| --- | --- | ---: | ---: | --- | --- |
| [ZZCPS1 1.0.1](ZZCPS1/README.md) | Capcom CPS-1 | 30 | 142 | XX19d-RIX | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0) |
| [ZZCPS2 1.0](ZZCPS2/README.md) | Capcom CPS-2 | 36 | 257 | XX19c | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0) |
| [ZZSystem16 1.0](ZZSystem16/README.md) | Sega System 16A/16B/18 | 34 | 89 | XX19d-RIX | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0) |
| [ZZCPS3 1.0](ZZCPS3/README.md) | Capcom CPS-3 | 6 | 53 | XX19d-RIX | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0) |
| [ZZNeoGeo 1.0](ZZNeoGeo/README.md) | SNK Neo Geo MVS/AES | 144 | 238 | XX19d-RIX | [Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0) |

Recommended firmware: [XX19g-PM-RIX+](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B).
All five target Amigas with a 68030 or better, Picasso96 and a matching
XACP-compatible `zz9000.card`. AHI is used for sound. RasterIX and the
ZZ9000AX audio expansion are not required.

Game ROMs, BIOS ROMs and game keys are not included. Please consult the
individual manuals for recognised sets and extraction instructions.

The standalone [ZZRastan](../games/ZZRastan/README.md) and
[ZZStrider](../games/ZZStrider/README.md) releases are documented
in the [Games directory](../games/README.md).

### ZZCPS1 1.0.1

**[ZZCPS1 1.0.1](ZZCPS1/README.md)** is a multi-game Capcom CPS-1 arcade
emulator running on the ZZ9000 ARM Cortex-A9 Core1.

- 30 games and 142 recognised ROM sets.
- Full-screen RTG display, scanlines and vertical game rotation.
- YM2151/MSM6295 audio and QSound stereo for five games.
- Two players, six-button controller support and ZZCPS1PadTest.
- ROM recognition by size and CRC32.

Requires XX19d-RIX or later XACP-compatible firmware. Recommended: current firmware XX19g-PM-RIX+.
Picasso96 and AHI are required. RasterIX and ZZ9000AX are not required.

ZZCPS1 is freeware for non-commercial use. ARM Core1 sources, the shared
game catalog and third-party licence notices are provided. No commercial
ROMs are included.

[Download ZZCPS1 1.0.1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0)

### ZZCPS2 1.0

**[ZZCPS2 1.0](ZZCPS2/README.md)** is a multi-game Capcom CPS-2 arcade
emulator running on the ZZ9000 ARM Cortex-A9 Core1.

- 36 games and 257 recognised ROM sets.
- Full-screen RTG display, scanlines and vertical-game rotation.
- QSound stereo with audio output limiter.
- Two players, six-button controller support and ZZCPS2PadTest.
- CRC32-based ROM recognition and program decryption at load time.

Requires XACP firmware XX19c or later. Recommended: current firmware XX19g-PM-RIX+.
Picasso96 and AHI are required. RasterIX and ZZ9000AX are not required.

ZZCPS2 is freeware for non-commercial use. ARM Core1 sources, the shared
catalog and third-party licence notices are provided. No commercial
ROMs or game keys are included.

[Download ZZCPS2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0)

### ZZSystem16 1.0

[ZZSystem16 1.0](ZZSystem16/README.md) emulates Sega System 16A, 16B and 18,
including **Golden Axe, Moonwalker, Altered Beast, Alien Storm, Shinobi and Shadow Dancer**.

- 34 games, 89 recognised ROM sets.
- Full-screen RTG, scanlines for horizontal games, automatic vertical rotation.
- Optional original System 18 refresh rate; AHI sound and two-player controls.
- Workbench GUI and ZZSystem16PadTest.

Requires XX19d-RIX or later. Consult the manual for supported ROM variants,
including decrypted sets where required.

[Download ZZSystem16 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0)

### ZZCPS3 1.0

[ZZCPS3 1.0](ZZCPS3/README.md) covers the entire six-game Capcom CPS-3 library:
**Street Fighter III: New Generation, 2nd Impact, 3rd Strike, JoJo's Venture,
JoJo's Bizarre Adventure and Red Earth / Warzard**.

- 6 games, 53 recognised ROM sets.
- Original 59.6 Hz refresh, optional 60.10 Hz, full-screen RTG and ZZScanlines.
- Stereo AHI, six game buttons, two simultaneous players, persistent board settings.
- Workbench GUI and ZZCPS3PadTest.

Requires XX19d-RIX or later. Use merged MAME ROM sets, including supported NO CD
variants; no CHD files are required.

[Download ZZCPS3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0)

### ZZNeoGeo 1.0

[ZZNeoGeo 1.0](ZZNeoGeo/README.md) covers the SNK Neo Geo cartridge platform:
**Metal Slug 1-5 and X, The King of Fighters '94-2003, Garou, Fatal Fury,
Samurai Shodown, Blazing Star, Pulstar and Windjammers**, among many others.

- 144 games, 238 recognised ROM sets.
- Selectable MVS, AES and Universe BIOS modes, with MVS free play.
- Original 59.19 Hz refresh, optional 60.10 Hz, full-screen RTG and ZZScanlines.
- Stereo AHI, four game buttons, two players and saved arcade backup memory.
- Workbench GUI and ZZNeoGeoPadTest.

Requires XX19d-RIX or later. Use merged MAME or FBNeo sets and the necessary
Neo Geo BIOS files. This is cartridge emulation, not Neo Geo CD.

[Download ZZNeoGeo 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0)

## ZZPicoDrive series

| Edition | System | Highlights |
| --- | --- | --- |
| **[ZZPicoDriveMD 1.2](ZZPicodrive/ZZPicodriveMD/README.md)** | Sega Mega Drive / Genesis | Smooth PAL/NTSC gameplay, AHI/Paula audio, SRAM and savestates |
| **[ZZPicoDriveSMS 1.2](ZZPicodrive/ZZPicodriveSMS/README.md)** | Sega Master System | Yamaha YM2413 FM sound, PAL/NTSC gameplay and savestates |
| **[ZZPicoDrive32X 1.2.1](ZZPicodrive/ZZPicodrive32X/README.md)** | Sega 32X | Dual-SH-2 recompilation, PAL/NTSC gameplay and six-button controller support |
| **[ZZPicoDriveMD Virtua Racing Edition 1.2](ZZPicodrive/ZZPicodriveVR/README.md)** | Mega Drive Virtua Racing | Dedicated original SVP cartridge emulation for European, US and Japanese versions |
| **[ZZPicoDriveMegaCD 1.2](ZZPicodrive/ZZPicodriveMegaCD/README.md)** | Sega Mega-CD / Sega CD | CHD disc images, CD audio, multi-disc support and Sega CD 32X games |

All five editions are compatible with **XACP XX19c**. **XX19d-RIX or a later compatible XACP firmware release is recommended**, together with the matching `zz9000.card` driver.

Individual application READMEs provide detailed CPU, display, audio and installation requirements.

Older MD and SMS releases are retained in [ZZPicodrive/archive/](ZZPicodrive/archive/).

## Other emulator projects

- **[ZZPPC](ZZPPC/)** - experimental PowerPC 32-bit / FPU execution on ZZ9000 Core1; a proof of concept, not a general PowerPC emulator.

## Distribution and licensing

Each released multi-game arcade emulator provides Amiga binaries, corresponding ARM Core1 source code, manuals and third-party licence notices. These arcade releases are freeware for non-commercial use under their respective component licence terms; the separate Amiga applications are distributed as binaries.

Each ZZPicoDrive edition provides its own Amiga distribution, corresponding source code, installation instructions and third-party licence notices.

PicoDrive retains its historical non-commercial licence. No commercial game ROMs, disc images or Mega-CD BIOS files are included.
