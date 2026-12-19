# ZZSystem16 1.0

ZZSystem16 1.0 brings some of Sega's greatest arcade classics to classic Amiga systems equipped with an MNT ZZ9000, including **Golden Axe, Michael Jackson's Moonwalker, Altered Beast, Alien Storm, Shinobi, Shadow Dancer, Fantasy Zone, Cotton and Wonder Boy III: Monster Lair**.

Following ZZCPS1 and ZZCPS2, ZZSystem16 emulates Sega System 16A, System 16B and System 18 on the second Cortex-A9 core of the ZZ9000. AmigaOS handles ROM loading, Picasso96 display, AHI audio and controller input.

## Features

- **34 arcade games and 89 recognised MAME ROM sets.**
- One launcher and one Core1 blob for all supported games.
- Optional original System 18 board rate of **57.23 Hz**, including display refresh; 60 FPS mode remains available.
- Full-screen RTG display, ZZScanlines support for horizontal games and automatic rotation of vertical games.
- Arcade sound via AHI.
- Keyboard, DB9 joystick and CD32/USB pad support; up to four game buttons and two simultaneous players.
- Workbench GUI with ROM verification, difficulty and audio settings; ZZSystem16PadTest controller utility.
- Automatic ROM recognition, independent of file names.

## Requirements

- AmigaOS 3.x, MNT ZZ9000, 68030 or better.
- **XACP firmware XX19d-RIX (v1.8)**; no firmware or FPGA changes are required.
- Compatible `zz9000.card` and Picasso96 640x480 32-bit screen mode.
- AHI for sound (optional); ZZ9000AX and RasterIX acceleration are not required.
- Your own legally obtained ROM files from recognised MAME sets.

All 34 games were run at full arcade speed on a real Amiga 4000/68060 during development.

## Supported games

| ROM drawer | Game | Year | Board / notes |
| --- | --- | ---: | --- |
| `afighter` | Action Fighter | 1986 | System 16A / vertical |
| `alexkidd` | Alex Kidd: The Lost Stars | 1986 | System 16A |
| `astorm` | Alien Storm | 1990 | System 18 |
| `aliensyn` | Alien Syndrome | 1987 | System 16B |
| `altbeast` | Altered Beast | 1988 | System 16B |
| `aurail` | Aurail | 1990 | System 16B |
| `bayroute` | Bay Route | 1989 | System 16B |
| `bloxeed` | Bloxeed | 1989 | System 18 |
| `bodyslam` | Body Slam | 1986 | System 16A |
| `cltchitr` | Clutch Hitter | 1991 | System 18 |
| `cotton` | Cotton | 1991 | System 16B |
| `eswat` | Cyber Police ESWAT | 1989 | System 16B |
| `ddcrew` | D. D. Crew | 1991 | System 18 |
| `desertbr` | Desert Breaker | 1992 | System 18 / vertical |
| `ddux` | Dynamite Dux | 1988 | System 16B |
| `fantzone` | Fantasy Zone | 1986 | System 16A |
| `fantzn2x` | Fantasy Zone II - The Tears of Opa-Opa | 2008 | System 16C version |
| `fpoint` | Flash Point | 1989 | System 16B |
| `goldnaxe` | Golden Axe | 1989 | System 16B |
| `mwalk` | Michael Jackson's Moonwalker | 1990 | System 18 |
| `mvp` | MVP | 1989 | System 16B |
| `passsht` | Passing Shot | 1988 | System 16B / vertical |
| `quartet` | Quartet | 1986 | System 16A |
| `riotcity` | Riot City | 1991 | System 16B |
| `ryukyu` | RyuKyu | 1990 | System 16B |
| `shdancer` | Shadow Dancer | 1989 | System 18 |
| `shinobi` | Shinobi | 1987 | System 16A / 16B |
| `sonicbom` | Sonic Boom | 1987 | System 16B / vertical |
| `tetris` | Tetris | 1988 | System 16A / 16B |
| `timescan` | Time Scanner | 1987 | System 16B / vertical |
| `toryumon` | Toryumon | 1994 | System 16B |
| `tturf` | Tough Turf | 1989 | System 16B |
| `wb3` | Wonder Boy III - Monster Lair | 1988 | System 16A / 16B |
| `wrestwar` | Wrestle War | 1989 | System 16B / vertical |

See [the full manual](source/docs/AMIGA_README.txt) for all 89 recognised sets.

## Installation and controls

Extract `ZZSystem16_1.0.zip` and place your extracted ROM files in the matching `roms/<game>/` drawer. A merged MAME set is recommended: the program also reads its immediate subdrawers and selects the first complete supported set. Protected original program ROMs are not supported; use the corresponding decrypted sets where required. Moonwalker also needs its original MCU ROM (`315-5437.ic4`).

Double-click the `ZZSystem16GUI` Workbench icon, select a game, check the ROM status and click **Play**. For System 18 games, the **Board rate 57.23 Hz** option selects the original arcade timing. If your monitor cannot display that mode, press Esc and disable it.

Use `ZZSystem16PadTest` for controller testing and custom button mapping. Keyboard: arrow keys, A/S/D/Z (buttons 1-4), 5/1 (coin/start P1), 6/2 (coin/start P2), P (pause), Esc (quit).

See [the full manual](source/docs/AMIGA_README.txt) for additional options and troubleshooting.

## Version 1.0 limitations

- Two simultaneous players; players 3 and 4 are not supported in Quartet, Alien Storm and D. D. Crew.
- Special-control games such as Laser Ghost and Wally wo Sagase are not included.
- Original encrypted FD1094, FD1089 and MC8123 sets are not supported; use the supported decrypted sets.
- Moonwalker's US set (`mwalkud`) is not supported; see the manual for recognised ROM sets.
- No save states or windowed mode.

## Downloads

The [ZZSystem16 1.0 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0) provides the Amiga binaries and corresponding Core1 sources.

## Licensing

ZZSystem16 is freeware for non-commercial use under the applicable component licences. The complete ARM Core1 source, shared catalog, third-party components and licence notices accompany the release. The separate Amiga launcher, GUI and controller utility are distributed as binaries only. No donations are solicited.

No game ROMs are included. ZZSystem16 is an independent, unofficial project, not affiliated with or endorsed by Sega. All trademarks belong to their respective owners.

The ARM program builds fully offline with `sh build_all.sh` from [source/](source/). See [build instructions](source/README.md) and [component origins and licences](licenses/README.md).

## Credits

- Xanxi: XACP integration, Core1 adaptation, video and audio port, Amiga applications and real-hardware testing.
- FB Alpha 2012 / FinalBurn contributors: System 16 and System 18 emulation and sound cores.
- FBNeo contributors: MCS-51 integration and Moonwalker MCU timing reference.
- Steve Ellenoff: original MCS-51 emulator; Manuel Abadia and Couriersud: contributions to the inherited MCS-51 core.
- Mirko Buffoni and Dan Boris: Intel 8039 emulation.
- Jarek Burczynski and Tatsuyuki Satoh: Yamaha FM sound emulation.
- MAME contributors: arcade hardware documentation and references.
- Dave (FinalDave) and notaz: Cyclone 68000; notaz and PicoDrive contributors: supporting components.
- Stephane Dallongeville: CZ80.
- MNT Research: ZZ9000 hardware.
- Sega: original arcade hardware; Sega and the respective development teams and rights holders: original games.
