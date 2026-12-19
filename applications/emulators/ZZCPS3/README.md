# ZZCPS3 1.0

**All six CPS-3 arcade games - 53 recognised ROM sets - Full-speed arcade emulation**

ZZCPS3 1.0 brings Capcom's CPS-3 arcade classics to classic Amiga systems equipped with an MNT ZZ9000. Following ZZCPS1, ZZCPS2 and ZZSystem16, it expands the XACP arcade collection with the entire CPS-3 game library:

- **Street Fighter III: New Generation** (1997)
- **Street Fighter III 2nd Impact: Giant Attack** (1997)
- **Street Fighter III 3rd Strike: Fight for the Future** (1999)
- **JoJo's Venture** (1998)
- **JoJo's Bizarre Adventure** (1999)
- **Red Earth / Warzard** (1996)

## Features

- All six Capcom CPS-3 games and 53 recognised MAME ROM sets, including supported NO CD variants.
- Full-speed arcade emulation using the ZZ9000 ARM Core1.
- Full-screen Picasso96 RTG display with ZZScanlines support.
- Original arcade refresh rate (59.6 Hz), with an alternative 60.10 Hz display mode.
- Stereo arcade sound via AHI.
- Keyboard, DB9 joystick and CD32/USB gamepad support, six game buttons and two simultaneous players.
- Workbench GUI with game selection, ROM verification and audio settings.
- Dedicated ZZCPS3PadTest controller utility and configurable button mapping.
- Arcade board settings saved between sessions.
- Automatic ROM recognition by size and CRC32.

## Requirements

- AmigaOS 3.x, Amiga with a 68030 or better, and MNT ZZ9000.
- **XACP firmware XX19d-RIX (v1.8) or newer.** XX19f-RIX+ recommended.
- Compatible Picasso96 640x480 32-bit screen mode.
- AHI for sound (optional); ZZ9000AX and RasterIX acceleration are not required.
- Your own legally obtained compatible arcade ROM files.

All six games were tested on real Amiga 68030 and 68060 systems.

## Supported games

| ROM drawer | Game | Year | Recognised sets |
| --- | --- | ---: | ---: |
| `sfiii` | Street Fighter III: New Generation | 1997 | 7 |
| `sfiii2` | Street Fighter III 2nd Impact: Giant Attack | 1997 | 5 |
| `sfiii3` | Street Fighter III 3rd Strike: Fight for the Future | 1999 | 10 |
| `jojo` | JoJo's Venture | 1998 | 15 |
| `jojoba` | JoJo's Bizarre Adventure | 1999 | 10 |
| `redearth` | Red Earth / Warzard | 1996 | 6 |

See [the full manual](source/docs/AMIGA_README.txt) for all 53 sets, installation, controls and configuration.

## ROMs and installation

**Use merged MAME ROM sets, including the NO CD versions. No CHD files are needed.**

Extract each game into its corresponding drawer under `roms/`, preserving the directory structure. Double-click `ZZCPS3GUI` in Workbench, select a game, verify the ROM files and click **Play**.

No game ROMs are included.

## Downloads

The [ZZCPS3 1.0 release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0) provides the Amiga binaries and corresponding Core1 sources.

## Source and build

The ARM Core1 program builds offline with `sh build_all.sh` from [source/](source/).
See the [build instructions](source/README.md) and [component origins and licences](licenses/README.md).

## Licensing

ZZCPS3 is freeware for non-commercial use under the applicable component licences. The complete ARM Core1 source and licence notices accompany the release. The separate Amiga launcher, GUI and controller utility are distributed as binaries only. No donations are solicited.

ZZCPS3 is an independent, unofficial project, not affiliated with or endorsed by Capcom. All trademarks belong to their respective owners.

## Credits

- Xanxi: XACP integration, Core1 adaptation and Amiga applications.
- FBNeo / FinalBurn and MAME contributors: CPS-3 emulation.
- David Haywood, Andreas Naive, ElSemi, Tomasz Slanina and Philip Bennett: original CPS-3 driver, decryption, SCSI and sound emulation; MetalliC: driver fixes.
- OopsWare: FB Alpha ports; CaptainCPS-X and BisonSAS: CPS-3 driver contributions.
- Juergen Buchmueller: SH-2 interpreter.
- dink and iq_132: input processing.
- Fitzsteve: real-hardware testing.
- MNT Research: ZZ9000 hardware.
- Capcom and the respective rights holders: original arcade hardware and games.
