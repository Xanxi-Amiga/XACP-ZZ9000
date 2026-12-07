# ZZQuake3 1.0

ZZQuake3 brings **Quake III Arena** to classic Amiga systems equipped with an MNT ZZ9000, based on ioquake3 1.36.

ZZQuake3 1.0 accompanies the release of **XX19f-RIX+**, a major step forward in RasterIX performance compared with the original XX19d-RIX firmware. This port showcases the new firmware and what its improved hardware-accelerated 3D rendering makes possible on a classic Amiga.

The game engine runs on the second ARM Cortex-A9 core of the ZZ9000, with hardware-accelerated 3D rendering by RasterIX. AmigaOS handles display, input, sound and file access through XACP.

## Features

- Full-screen gameplay at 320 x 240, 640 x 480 or 800 x 600.
- Three graphics profiles: FAST, NORMAL and QUALITY.
- Single-player gameplay and Skirmish matches with bots.
- Keyboard and mouse support, including AZERTY keyboards.
- Sound effects through AHI or Paula.
- MP3 music through the ZZ9000 or an MHI driver.
- Workbench graphical launcher with saved settings.
- Built-in demo playback and benchmark mode.

## Performance

`TIMEDEMO four`, Amiga 4000/68060 with ZZ9000 and XX19f-RIX+ firmware, 16-bit Picasso96 display:

| Profile | 320 x 240 | 640 x 480 | 800 x 600 |
| --- | ---: | ---: | ---: |
| FAST | 62.1 | 46.6 | 37.0 |
| NORMAL | 45.5 | 29.9 | 23.6 |
| QUALITY | 37.7 | 25.9 | 20.7 |

Results in frames per second, measured over 1,260 frames with sound and music disabled. Actual gameplay performance depends on the selected settings and scene.

## Requirements

- Amiga with a 68060 and MNT ZZ9000 (Zorro III).
- XACP v1.8. **Recommended firmware: XX19f-RIX+ or later XACP-compatible firmware.**
- Picasso96 with a 640 x 480 16-bit screen mode for the ZZ9000 (320 x 240 and 800 x 600 modes for the optional resolutions).
- AHI or Paula for sound effects (optional).
- A full copy of Quake III Arena (Steam, GOG or original CD), updated to version 1.32. Game data is not included.

## Installation

Extract the ZZQuake3 release archive to an Amiga drawer.

On Windows, run `ZZQ3Data.exe`, available separately in `ZZQ3Data_1.0.zip`. It detects installed Steam and GOG copies of Quake III Arena. You can also drag your game folder onto the executable. No installation of the utility is required.

ZZQ3Data prepares the required game files and converts the music to MP3. Copy the resulting `ZZQuake3_data/baseq3/` drawer into your ZZQuake3 drawer on the Amiga.

The installed game drawer should contain:

```text
ZZQuake3
ZZQuake3GUI
ZZQuake3GUI.info
zzq3.bin
zzq3_800.bin
baseq3/
```

All nine PK3 files (`pak0.pk3` through `pak8.pk3`) are required. If you have the original CD, the 1.32 point release must be applied or its patch data obtained separately.

See [PREPARE_DATA.md](docs/PREPARE_DATA.md) for manual game data preparation, including the original CD and alternative PC tools.

## Getting started

Double-click the **ZZQuake3GUI** icon from Workbench. Select your resolution, graphics profile, sound and music settings, then click Play.

- **FAST:** vertex lighting for maximum performance.
- **NORMAL:** lightmap lighting for a balance between speed and visual quality.
- **QUALITY:** enhanced lighting, shadows and 3D items.

640 x 480 is the default resolution. Sound effects and music can be enabled or disabled independently. The GUI also offers an FPS counter, a frame rate limit, demo playback and a Timedemo benchmark. Your settings are saved for subsequent sessions.

Use the standard Quake III keyboard and mouse controls. Press Esc to open the game menu, Ctrl+Esc to quit, or Amiga-M to switch to Workbench and back.

## Known limitations

ZZQuake3 1.0 supports local single-player gameplay and matches with bots. Network multiplayer is not supported in this release, but may be added in a future version.

Joystick input, windowed gameplay and Team Arena are not supported.

## Building

Windows, MSYS shell, offline:

    sh build_all.sh

Compilers: `C:/ArmGNUToolchain/13.2 Rel1/bin/arm-none-eabi-gcc` and `C:/amiga-gcc/bin/m68k-amigaos-gcc`
(override with `ZZQ3_ARM_PREFIX` and `ZZQ3_M68K_CC`). Output in `Amiga/` with `MD5SUMS.txt` and
`SHA256SUMS.txt`; full log in `build.log`. Tests (Linux, Python 3, gcc, m68k-linux-gnu-gcc and
qemu-m68k for the window): `tests/*.py`.

## Source and licensing

This archive contains the complete corresponding sources for ZZQuake3 1.0. The source package includes the offline build script (`sh build_all.sh`). No compilation is required to play the binary release.

- ZZQuake3/XACP port: Copyright (C) 2026 Xanxi.
- Quake III Arena engine and ioquake3: id Software and the ioquake3 contributors (GNU GPL v2 or later; `COPYING.txt`).
- RasterIX: ToNi3141. ZZ9000 hardware: MNT Research.
- ZZGL and librixgpu: 0BSD, except `librixgpu/rix_walk_model.h` (GPL-3.0-or-later); see `vendor/graphics/LICENSES` in the source package.
- ZZQ3Data: GPL v2 or later; LAME 3.100 (LGPL v2) and miniz (MIT), with sources and licence notices included.
- This software is based in part on the work of the Independent JPEG Group (JPEG 9f; `docs/IJG-README-9f.txt`). zlib licence notices are included in the source package.
- Workbench icon adapted from the Papirus icon theme by Papirus Development Team (GPL-3.0); original SVG, modified PNGs and licence in `assets/icon/` in the source package.

The bundled ioquake3 and JPEG trees are selected and adapted source trees. Original copyright and licence notices are retained. Quake III Arena game data is not included.

## Release files

- `ZZQuake3_1.0.zip`: ready-to-copy Amiga distribution.
- `ZZQuake3_1.0_src.zip`: complete corresponding sources.
- `ZZQ3Data_1.0.zip`: Windows data preparation utility and its sources.

`MD5SUMS.txt` and `SHA256SUMS.txt` record the files in this source package.
