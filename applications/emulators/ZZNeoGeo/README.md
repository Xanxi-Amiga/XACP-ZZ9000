# ZZNeoGeo 1.0

**144 arcade games - 238 recognised ROM sets - SNK Neo Geo on your Amiga**

ZZNeoGeo 1.0 brings the legendary SNK Neo Geo cartridge platform to classic Amiga systems equipped with an MNT ZZ9000. Following ZZCPS1, ZZCPS2, ZZSystem16 and ZZCPS3, it expands the XACP arcade collection with generations of arcade classics.

## Featured games

- **Metal Slug** - Metal Slug 1-5 and Metal Slug X.
- **The King of Fighters** - every main Neo Geo edition from '94 to 2003.
- **Garou: Mark of the Wolves**, **Fatal Fury** and **Real Bout Fatal Fury**.
- **Samurai Shodown** - I through V, including V Special.
- **Art of Fighting** and **The Last Blade** series.
- **Blazing Star**, **Pulstar**, **Shock Troopers** and **Twinkle Star Sprites**.
- **Neo Turf Masters**, **Windjammers** and **Puzzle Bobble**.

## Features

- 144 games and 238 recognised MAME / FBNeo ROM sets for the Neo Geo cartridge platform.
- Arcade emulation on the ZZ9000 ARM Core1, leaving the Amiga CPU free for display, input and audio services.
- Eight selectable BIOS options, including MVS arcade mode, AES home-console mode and Universe BIOS 4.0 / 3.3.
- Free play in MVS mode.
- Full-screen Picasso96 RTG display with ZZScanlines support.
- Original Neo Geo refresh rate (59.19 Hz), with an alternative 60.10 Hz display mode.
- Stereo arcade sound via AHI.
- Keyboard, DB9 joystick and CD32/USB gamepad support (via lowlevel.library), four game buttons and two players.
- Workbench GUI with game selection, BIOS selection and ROM verification.
- Dedicated ZZNeoGeoPadTest controller utility and configurable button mapping.
- Arcade settings and high scores saved between sessions through the board's backup memory; real-time clock synchronised with the Amiga.
- Automatic ROM recognition by size and CRC32.

## Requirements

- AmigaOS 3.x, Amiga with a 68030 or better, and MNT ZZ9000.
- **XACP firmware XX19d-RIX (v1.8) or newer.** XX19f-RIX+ recommended.
- Compatible Picasso96 640x480 32-bit screen mode.
- AHI for sound (optional); ZZ9000AX and RasterIX acceleration are not required.
- Your own legally obtained compatible game ROMs and Neo Geo BIOS files.

Metal Slug, Metal Slug 3, Metal Slug X, Garou: Mark of the Wolves and The King of Fighters '99, 2002 and 2003 were tested at arcade speed on a real Amiga 4000 with a 68060.

## ROMs and installation

**Use merged MAME or FBNeo ROM sets, not CHD or CD images.**

1. Extract the Neo Geo BIOS set (`neogeo.zip`) into `roms/neogeo/`. For AES mode, also include `neo-po.bin` and `neo-epo.bin` from FBNeo's `neogeo.zip` or MAME's `aes.zip`.
2. Extract each game into its corresponding prepared drawer under `roms/`, preserving the directory structure of the merged set (e.g. `roms/mslug/`, `roms/kof98/`, `roms/garou/`).
3. Double-click `ZZNeoGeoGUI` in Workbench, select a game and BIOS, then click **Play**.

ZZNeoGeo targets the cartridge system with standard joystick controls, not Neo Geo CD or dedicated PCB versions. See the complete game list for recognised titles and variants.

No game ROMs or BIOS ROMs are included.

## Supported games

See [the full 144-game catalogue and 238 recognised sets](source/docs/GAMES.txt) and [the Amiga manual](source/docs/AMIGA_README.txt) for BIOS choices, installation, controls and configuration.

## Downloads

The [ZZNeoGeo 1.0 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0) provides the Amiga binaries and corresponding Core1 sources.

[Recommended XACP firmware](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19f-RIX%2B).

## Source and build

The ARM Core1 program builds offline with `sh build_all.sh` from [source/](source/).
See the [build instructions](source/README.md) and [component origins and licences](licenses/README.md).

## Licensing

ZZNeoGeo is freeware for non-commercial use under the applicable component licences. The complete ARM Core1 source and licence notices accompany the release. The separate Amiga launcher, GUI and controller utility are distributed as binaries only. No donations are solicited.

ZZNeoGeo is an independent, unofficial project, not affiliated with or endorsed by SNK. All trademarks belong to their respective owners.

## Credits

- Xanxi: XACP integration, Core1 adaptation and Amiga applications.
- FBNeo / FinalBurn and MAME contributors: Neo Geo emulation.
- Bryan McPhail, Fuzz, Ernesto Corvi, Andrew Prime, Zsolt Vasvari and IQ_132: Neo Geo decryption code.
- Jarek Burczynski, Tatsuyuki Satoh and Hiromitsu Shioya: FM/ADPCM sound cores; the MAME and FBNeo AY/SSG contributors.
- FinalDave and notaz: Cyclone 68000.
- Stephane Dallongeville and NJ: CZ80; notaz and the PicoDrive contributors: PicoDrive code.
- MNT Research: ZZ9000 hardware.
- SNK and the respective rights holders: original Neo Geo hardware and games.
