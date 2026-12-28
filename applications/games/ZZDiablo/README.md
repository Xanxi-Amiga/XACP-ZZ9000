# ZZDiablo 1.0

**Diablo (1996) on Amiga with the MNT ZZ9000 and XACP firmware**

Amiga and XACP port by Xanxi (2026), based on a modified version of [DevilutionX 1.5.5](https://github.com/diasurgical/DevilutionX/tree/1.5.5).

ZZDiablo runs the game engine on the second Cortex-A9 core of the ZZ9000, without an ARM-side operating system. The Amiga handles display, AHI audio, file access and input through XACP. Rendering is software-based, in 256 colours; RasterIX is not required.

[GitHub release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZDiablo_V1.0) | [Download ZZDiablo 1.0 (ZIP)](ZZDiablo_1.0.zip) | [SHA-256 checksum](SHA256SUMS.txt)

## Features

- 640x480 and 800x600 display modes in 256 colours.
- Keyboard and mouse, native CD32 gamepad on port 2, standard DB9 joystick using the DB9 option, and USB gamepads presented as CD32 controllers by Poseidon.
- Workbench settings window, Shell options and ToolTypes.
- Faster subsequent starts and level loads through file-access caching.
- Full Diablo and shareware game data support; a built-in speed test with shareware data.

## Performance

On an Amiga 4000 with a 68060 at 50 MHz and ZZ9000, the game runs at approximately 60 FPS on 15 levels, with a 59.4 FPS average on the final level. The 68060 load is approximately 25%.

## Requirements and installation

- MNT ZZ9000 with [XACP firmware](https://github.com/Xanxi-Amiga/XACP-ZZ9000), tested with the XX19g family. The intended minimum is XX19c. Recommended firmware: XX19g-PM-RIX+ or later. [Current XACP firmware on Aminet](https://aminet.net/package/driver/video/XACP-ZZ9000-firmware).
- AmigaOS 3.x, Picasso96 and a supported 256-colour RTG mode; AHI for sound.
- Tested on A4000/68060. The intended minimum CPU is 68030; compatibility on that configuration has not yet been independently confirmed.
- A lawfully obtained copy of Diablo (CD or GOG), or the shareware game data.

**Not compatible with official MNT firmware versions 1 to 14 or third-party BlitterStudio firmware.**

Extract the release. Copy your own `diabdat.mpq` or `spawn.mpq` into `ZZDiablo/data/`, then double-click `ZZDiablo`. See the enclosed README for controls, settings, and troubleshooting.

Original Blizzard game data archives are not included. Single-player only; Hellfire and network multiplayer are not supported in this release.

## Video

[ZZDiablo running on an Amiga 4000](https://youtu.be/dDJFrTwR60M)

## Licence and credits

The original Xanxi launcher, runtime and platform-specific code are distributed as closed-source freeware. The DevilutionX components remain under the Sustainable Use License 1.0. Other components retain their respective licences. The release includes the LGPL library sources, application object files and scripts required to relink the engine. Refer to LICENSE-ZZDiablo.txt, NOTICE.txt, LICENSES and ZZDiablo_LGPL_relink for full details.

Thanks to the Devilution and DevilutionX developers, the authors of the third-party libraries, and MNT Research for the ZZ9000.

Workbench icon adapted from [Diablo Skull by Lorc](https://game-icons.net/1x1/lorc/diablo-skull.html), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), recoloured and converted to an Amiga icon.

Diablo and Blizzard Entertainment are trademarks or registered trademarks of Blizzard Entertainment, Inc. ZZDiablo is an unofficial, independent port and is not affiliated with or endorsed by Blizzard Entertainment.
