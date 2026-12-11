# ZZCPS1 1.0.1

ZZCPS1 is a multi-game recreation of the Capcom CPS-1 arcade hardware for classic Amiga computers equipped with an MNT ZZ9000. It extends ZZStrider and ZZRastan into a single arcade application, using an adapted FB Alpha 2012 CPS-1 engine on the second Cortex-A9 core of the ZZ9000 (Core1).

The 68000, Z80, CPS-A/CPS-B video hardware and sound chips are emulated on Core1. AmigaOS handles ROM loading, Picasso96 display presentation, AHI audio and controller input. Rendering is performed in software on Core1; RasterIX acceleration and the ZZ9000AX audio expansion are not required.

## Features

- 30 games and 142 recognised ROM sets (30 parent sets and 112 additional revisions).
- One Core1 blob and one Workbench launcher for all supported games.
- Full-screen display, horizontal scanline presentation and rotation for vertical games.
- YM2151/MSM6295 mono sound and QSound stereo for the five QSound games.
- Keyboard, DB9 joystick and CD32/USB pad through lowlevel.library; up to six game buttons and two players.
- ZZCPS1PadTest controller test and button-learning utility; no ZZ9000 or ROMs required for the test utility.
- ROM recognition by size and CRC32, independent of file names.

## Changes in 1.0.1

- Fixed a flashing line at the top of the screen, notably in Street Fighter Zero.
- Fixed duplicate button inputs when a CD32 controller is detected through both lowlevel.library and the DB9 lines.

## Requirements

- AmigaOS 3.x, 68030 or better (target configuration), MNT ZZ9000.
- Requires XX19d-RIX or later XACP-compatible firmware. Recommended: current firmware XX19f-RIX+.
- Compatible `zz9000.card`, Picasso96 640x480 32-bit screen mode, AHI configured for audio.
- Your own legally obtained ROM files. No game ROMs are included.

## Supported games

| ROM drawer | Game | Year | Notes |
|---|---|---:|---|
| `strider` | Strider | 1989 |  |
| `ghouls` | Ghouls'n Ghosts | 1988 |  |
| `ffight` | Final Fight | 1989 |  |
| `willow` | Willow | 1989 |  |
| `unsquad` | U.N. Squadron | 1989 |  |
| `msword` | Magic Sword: Heroic Fantasy | 1990 |  |
| `nemo` | Nemo | 1990 |  |
| `cawing` | Carrier Air Wing | 1990 |  |
| `mtwins` | Mega Twins | 1990 |  |
| `dynwar` | Dynasty Wars | 1989 |  |
| `3wonders` | Three Wonders | 1991 |  |
| `1941` | 1941: Counter Attack | 1990 | Vertical |
| `mercs` | Mercs | 1990 | Vertical |
| `kod` | The King of Dragons | 1991 |  |
| `knights` | Knights of the Round | 1991 |  |
| `captcomm` | Captain Commando | 1991 |  |
| `sf2` | Street Fighter II: The World Warrior | 1991 |  |
| `sf2ce` | Street Fighter II': Champion Edition | 1992 |  |
| `sf2hf` | Street Fighter II': Hyper Fighting | 1992 |  |
| `varth` | Varth: Operation Thunderstorm | 1992 | Vertical |
| `megaman` | Mega Man: The Power Battle | 1995 |  |
| `sfzch` | Street Fighter Zero | 1995 | CPS Changer |
| `qad` | Quiz & Dragons: Capcom Quiz Game | 1992 |  |
| `pnickj` | Pnickies | 1994 | Japanese |
| `wof` | Warriors of Fate | 1992 | QSound stereo |
| `dino` | Cadillacs and Dinosaurs | 1993 | QSound stereo |
| `punisher` | The Punisher | 1993 | QSound stereo |
| `slammast` | Saturday Night Slam Masters | 1993 | QSound stereo |
| `mbombrd` | Muscle Bomber Duo: Ultimate Team Battle | 1993 | QSound stereo |
| `pang3` | Pang! 3 | 1995 | EEPROM |

## Installation and controls

Extract `ZZCPS1_1.0.1.zip` to an Amiga drawer. Put the **extracted** ROM files into the matching `roms/<game>/` drawer (for example `roms/ffight/`). The launcher checks complete sets by size and CRC32. ZIP ROM archives are not read directly. Split sets need the required parent files as well.

Double-click the `ZZCPS1GUI` icon in Workbench, choose a game and click **Play**. The `ZZCPS1PadTest` Workbench icon provides an independent controller test: F1 learns a six-button layout, F2 restores the CD32 convention.


Keyboard: arrow keys, A/S/D/Z/X/C (buttons 1-6), 5/1 (coin/start P1), 6/2 (coin/start P2), P (pause), Esc (quit). See [the full manual](source/docs/AMIGA_README.txt) for options, controls and troubleshooting.

## Limitations

Two simultaneous players; additional arcade players remain idle. QSound games and Pang! 3 start with factory EEPROM settings (no persistence or service menu). The GUI offers difficulty for games with DIP switches. Vertical games are shown without scanlines. Forgotten Worlds and Japanese-only quiz titles are not included.

## Downloads

The [ZZCPS1 1.0.1 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0.1) provides the Amiga binary package and the corresponding Core1 source archive.

## Source and licensing

ZZCPS1 is freeware for non-commercial use; it is not open-source software as a whole. The ARM Core1 source and the shared game catalog are provided in [source/](source/). The separate Amiga launcher, GUI and controller-test executables are distributed as binaries; the launcher and GUI also link the published catalog. Applicable upstream terms are retained. See [licences and component origins](licenses/README.md).

The ARM program builds offline with `sh build_all.sh` from the source directory. See [build instructions](source/README.md). The firmware and FPGA are unchanged.

## Credits

- Xanxi: XACP integration, platform, presentation and Amiga applications.
- FB Alpha 2012 / FinalBurn and FBNeo contributors: CPS-1 engine and sound-related code.
- MAME contributors, including Paul Leaman, Mirko Buffoni, Aaron Giles and Andrew Gardner: CPS-1 reference and sound-chip implementations.
- Dave (FinalDave) and Grazvydas Ignotas (notaz): Cyclone 68000; notaz and PicoDrive contributors: port headers and CZ80 integration.
- Stephane Dallongeville: CZ80; Jarek Burczynski: YM2151.
- MNT Research: ZZ9000; Capcom: original CPS-1 hardware and games.

Capcom and 8BitDo imagery used for the application icons belongs to the respective rights holders. ZZCPS1 is an independent project and is not endorsed by these companies.
