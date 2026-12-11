# ZZCPS2 1.0

ZZCPS2 is a multi-game recreation of the Capcom CPS-2 (CP System II) arcade hardware for classic Amiga computers equipped with an MNT ZZ9000. It extends the ZZCPS1 and ZZStrider architecture using an adapted FB Alpha 2012 CPS-2 engine on the second Cortex-A9 core of the ZZ9000 (Core1).

The 68000, Z80, CPS-A/CPS-B video hardware and QSound sound board are emulated on Core1. AmigaOS handles ROM loading, Picasso96 display presentation, AHI audio and controller input. Rendering is performed in software on Core1; RasterIX acceleration and the ZZ9000AX audio expansion are not required.

## Features

- 36 games and 257 recognised ROM sets (36 parent sets and 221 additional revisions).
- One Core1 blob and one Workbench launcher for all supported games.
- Full-screen display, horizontal scanlines and rotation for vertical games.
- QSound stereo for all supported games, with an audio output limiter to prevent clipping.
- Keyboard, DB9 joystick and CD32/USB pad through lowlevel.library; up to six game buttons and two players.
- ZZCPS2PadTest controller test and button-learning utility; no ZZ9000 or ROMs required for the test utility.
- ROM recognition by size and CRC32, independent of file names; CPS-2 program decryption at load time.

## Requirements

- AmigaOS 3.x, 68030 or better (target configuration), MNT ZZ9000.
- Requires XACP firmware XX19c or later. Recommended: current firmware XX19f-RIX+.
- Compatible `zz9000.card`, Picasso96 640x480 32-bit screen mode, AHI for audio.
- Your own legally obtained ROM files, including the matching `.key` file.

All 36 games were launched on an Amiga 4000/68060 during development. The 68030 is a target configuration, not a validated configuration for this release.

## Supported games

| ROM drawer | Game | Year | Notes |
| --- | --- | ---: | --- |
| `ssf2` | Super Street Fighter II: The New Challengers | 1993 |  |
| `ecofghtr` | Eco Fighters | 1993 |  |
| `ddtod` | Dungeons & Dragons: Tower of Doom | 1993 |  |
| `ssf2t` | Super Street Fighter II Turbo | 1994 |  |
| `avsp` | Alien vs. Predator | 1994 |  |
| `dstlk` | Darkstalkers: The Night Warriors | 1994 |  |
| `ringdest` | Ring of Destruction: Slammasters II | 1994 |  |
| `armwar` | Armored Warriors | 1994 |  |
| `xmcota` | X-Men: Children of the Atom | 1994 |  |
| `nwarr` | Night Warriors: Darkstalkers' Revenge | 1995 |  |
| `cybots` | Cyberbots: Fullmetal Madness | 1995 |  |
| `sfa` | Street Fighter Alpha: Warriors' Dreams | 1995 |  |
| `msh` | Marvel Super Heroes | 1995 |  |
| `19xx` | 19XX: The War Against Destiny | 1996 | Vertical |
| `ddsom` | Dungeons & Dragons: Shadow over Mystara | 1996 |  |
| `sfa2` | Street Fighter Alpha 2 | 1996 |  |
| `sfz2al` | Street Fighter Zero 2 Alpha | 1996 |  |
| `spf2t` | Super Puzzle Fighter II Turbo | 1996 |  |
| `megaman2` | Mega Man 2: The Power Fighters | 1996 |  |
| `xmvsf` | X-Men Vs. Street Fighter | 1996 |  |
| `batcir` | Battle Circuit | 1997 |  |
| `vsav` | Vampire Savior: The Lord of Vampire | 1997 |  |
| `mshvsf` | Marvel Super Heroes Vs. Street Fighter | 1997 |  |
| `csclub` | Capcom Sports Club | 1997 |  |
| `sgemf` | Super Gem Fighter: Mini Mix | 1997 |  |
| `vhunt2` | Vampire Hunter 2: Darkstalkers Revenge | 1997 |  |
| `vsav2` | Vampire Savior 2: The Lord of Vampire | 1997 |  |
| `mvsc` | Marvel Vs. Capcom: Clash of Super Heroes | 1998 |  |
| `sfa3` | Street Fighter Alpha 3 | 1998 |  |
| `hsf2` | Hyper Street Fighter II: The Anniversary Edition | 2004 |  |
| `gigawing` | Giga Wing | 1999 |  |
| `mmatrix` | Mars Matrix: Hyper Solid Shooting | 2000 |  |
| `mpang` | Mighty! Pang | 2000 |  |
| `dimahoo` | Dimahoo | 2000 | Vertical |
| `1944` | 1944: The Loop Master | 2000 |  |
| `progear` | Progear | 2001 |  |

## Installation and controls

Extract `ZZCPS2_1.0.zip` to an Amiga drawer. Put the **extracted** ROM files from a recognised MAME set (0.178 or later, including its 20-byte `.key` file) into the matching `roms/<game>/` drawer. ZIP ROM archives are not read directly. Split sets also need the required parent files.

Double-click the `ZZCPS2GUI` icon in Workbench. Select a game, check its ROM drawer, choose the sound setting and click **Play**.

Use the `ZZCPS2PadTest` Workbench icon to test your controller: F1 learns a six-button layout, F2 restores the CD32 convention.

Keyboard: arrow keys, A/S/D/Z/X/C (buttons 1-6), 5/1 (coin/start P1), 6/2 (coin/start P2), P (pause), Esc (quit). See [the full manual](source/docs/AMIGA_README.txt) for options, controls and troubleshooting.

## Version 1.0 limitations

Two simultaneous players; additional arcade players remain idle. EEPROM settings are not saved between sessions. Vertical games are shown without scanlines. Large sets take longer to load. Tournament Battle, Phoenix and bootleg sets, the single-board SIMM set mvscjsing, Quiz Nanairo Dreams, Jyangokushi, Janpai Puzzle Choukou and Puzz Loop 2 are not included.

## Downloads

The [ZZCPS2 1.0 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0) provides the Amiga binary package and the corresponding Core1 source archive.

## Source and licensing

ZZCPS2 is freeware for non-commercial use; it is not open-source software as a whole. The ARM Core1 source and the shared game catalog are provided in [source/](source/). The separate Amiga launcher, GUI and controller-test executables are distributed as binaries; the launcher and GUI also compile the published catalog. Applicable upstream terms are retained. See [licences and component origins](licenses/README.md).

The ARM program builds offline with `sh build_all.sh` from the source directory. See [build instructions](source/README.md). No firmware or FPGA changes are required.

## Credits

- Xanxi: XACP integration, platform, presentation and Amiga applications.
- FB Alpha 2012 / FinalBurn and FBNeo contributors: CPS-2 engine and sound-related code.
- Paul Leaman, Andreas Naive, Nicola Salmoria and Charles MacDonald: MAME CPS-2 code and decryption; Razoola: extraction of encryption data.
- MAME contributors: hardware references and inherited sound-chip implementations.
- Dave (FinalDave) and Grazvydas Ignotas (notaz): Cyclone 68000; PicoDrive contributors: port headers and CZ80 integration.
- Stephane Dallongeville: CZ80; Jarek Burczynski: YM2151 (inherited CPS-1 code, not used by CPS-2 games).
- MNT Research: ZZ9000; Capcom: original CPS-2 hardware and games.

Capcom and 8BitDo imagery used for the application icons belongs to the respective rights holders. ZZCPS2 is an independent project and is not endorsed by these companies.
