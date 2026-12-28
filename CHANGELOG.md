# Changelog

## ZZDiablo 1.0 - Diablo for ZZ9000 / XACP - 28 December 2026

First public release of ZZDiablo, based on a modified DevilutionX 1.5.5 engine.

- Native ARM Core1 execution on the ZZ9000; AmigaOS handles display, AHI audio, files and input.
- Full-screen 640x480 and 800x600 software rendering in 256 colours; no RasterIX required.
- Approximately 60 FPS at 800x600 on a real Amiga 4000/68060 at 50 MHz, with approximately 25% 68k CPU load.
- Workbench settings GUI, Shell options, ToolTypes and file-access caching.
- Keyboard and mouse, native CD32 gamepad, DB9 joystick option and USB gamepads presented as CD32 controllers by Poseidon.
- Full Diablo and shareware support. Single-player only; original Blizzard game data is not included.
- Intended minimum: XACP XX19c and 68030; tested on A4000/68060 with XX19g-family firmware.
- Closed-source original Xanxi code; third-party licences, LGPL library sources and relinking materials included.

[Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZDiablo_V1.0) | [Documentation](applications/games/ZZDiablo/README.md) | [Gameplay video](https://youtu.be/dDJFrTwR60M)

---

## XX19g-PM-RIX+ - Automatic Power Management - 22 December 2026

- Automatic ARM scaling: Balanced 333/666, ECO 222/666 and ECO+ 166/666 MHz.
- Fixed 666, 333, 222, 166 and 111 MHz modes.
- Independent RasterIX clock gating with ON, AUTO and OFF policies.
- Core1 activity observer and conservative workload holds; existing applications do not need rebuilding.
- ZZPowerManager 1.0 native commodity, hidden startup, Exchange, hotkey, preferences and diagnostics.
- Approximately 4 degrees C RIX-only and 9 degrees C combined differential reduction in historical development measurements.
- P96Speed results and all-frequency RTG performance chart documented.
- XACP v1.8, RIX+ performance improvements and existing utility/driver package retained. No voltage changes or overclocking.

[Release](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19g-PM-RIX%2B) | [Manual](docs/XX19g-PM-RIX+/ZZPowerManager.md) | [Thermal report](docs/XX19g-PM-RIX+/THERMAL_REPORT.md)

---


## ZZNeoGeo 1.0 - SNK Neo Geo Arcade Emulation - 20 December 2026

First public release of ZZNeoGeo for AmigaOS 3.x and the MNT ZZ9000.

- 144 games and 238 recognised MAME / FBNeo ROM sets for the Neo Geo cartridge platform.
- Neo Geo arcade emulation on ARM Core1; representative titles tested at arcade speed on a real Amiga 4000/68060.
- Metal Slug 1-5 and X, The King of Fighters '94-2003, Garou: Mark of the Wolves, Samurai Shodown, Blazing Star and many more.
- Eight selectable BIOS options, including MVS, AES and Universe BIOS; MVS free play.
- Full-screen Picasso96 display, ZZScanlines and original 59.19 Hz refresh; optional 60.10 Hz mode.
- Stereo AHI sound, two players and four game buttons.
- Workbench GUI with ROM verification and ZZNeoGeoPadTest controller utility.
- Arcade backup memory and high scores saved between sessions; clock synchronised with the Amiga.
- Requires a 68030 or better and XACP firmware XX19d-RIX or later.
  XX19f-RIX+ is recommended; RasterIX and ZZ9000AX are not required.
- Merged MAME or FBNeo sets and the required Neo Geo BIOS files must be supplied by the user.
- Non-commercial freeware with corresponding Core1 sources and licences.
- No game ROMs or BIOS ROMs included.

Release: [ZZNeoGeo 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZNeoGeo_V1.0).

Documentation: [ZZNeoGeo](applications/emulators/ZZNeoGeo/README.md).

---

## ZZCPS3 1.0 - Capcom CPS-3 Arcade Emulation - 19 December 2026

First public release of ZZCPS3 for AmigaOS 3.x and the MNT ZZ9000.

- All six Capcom CPS-3 arcade games and 53 recognised ROM sets.
- Street Fighter III: New Generation, 2nd Impact, 3rd Strike, JoJo's Venture,
  JoJo's Bizarre Adventure and Red Earth / Warzard.
- Full-speed arcade emulation on ARM Core1, tested on real 68030 and 68060 Amigas.
- Full-screen Picasso96 display, ZZScanlines, original 59.6 Hz refresh and optional 60.10 Hz mode.
- Stereo AHI sound, two simultaneous players and six-button control.
- Workbench GUI with ROM verification and ZZCPS3PadTest controller utility.
- Arcade board settings saved between sessions.
- Requires a 68030 or better and XACP firmware XX19d-RIX or later.
  XX19f-RIX+ is recommended; RasterIX and ZZ9000AX are not required.
- Use merged MAME ROM sets, including supported NO CD variants; no CHD files are needed.
- Non-commercial freeware with corresponding Core1 sources and licences.
- No game ROMs included.

Release: [ZZCPS3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS3_V1.0).

Documentation: [ZZCPS3](applications/emulators/ZZCPS3/README.md).

---

## ZZSystem16 1.0 - Sega System 16 and System 18 Arcade Emulation - 19 December 2026

First public release of ZZSystem16 for AmigaOS 3.x and the MNT ZZ9000.

- Emulates Sega System 16A, System 16B and System 18 on ARM Core1.
- 34 games and 89 recognised ROM sets.
- Golden Axe, Michael Jackson's Moonwalker, Altered Beast, Alien Storm,
  Shinobi, Shadow Dancer, Fantasy Zone, Cotton and Wonder Boy III: Monster Lair.
- All 34 games ran at arcade speed on a real Amiga 4000/68060 during development.
- Full-screen Picasso96 display, ZZScanlines for horizontal games, automatic vertical rotation.
- Original System 18 refresh option (57.23 Hz) and 60 FPS mode.
- AHI sound, two simultaneous players and up to four game buttons.
- Workbench GUI with ROM verification and ZZSystem16PadTest controller utility.
- Requires a 68030 or better and XACP firmware XX19d-RIX or later.
  XX19f-RIX+ is recommended; RasterIX and ZZ9000AX are not required.
- Use supported extracted MAME sets, including decrypted program ROMs where required.
- Non-commercial freeware with corresponding Core1 sources and licences.
- No game ROMs included.

Release: [ZZSystem16 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSystem16_V1.0).

Documentation: [ZZSystem16](applications/emulators/ZZSystem16/README.md).

---

## ZZCPS2 1.0 - Capcom CPS-2 Arcade Emulation - 11 December 2026

First public release of ZZCPS2 for AmigaOS 3.x and the MNT ZZ9000.

- Builds on the ZZCPS1 and ZZStrider architecture.
- 36 arcade games and 257 recognised ROM sets.
- CPS-2 hardware emulation and software rendering on ARM Core1.
- QSound stereo with audio output limiter.
- Fullscreen Picasso96 display, scanlines and vertical-game rotation.
- Two-player and six-button controller support.
- Workbench GUI and ZZCPS2PadTest controller utility.
- ROM recognition by size and CRC32, with CPS-2 program decryption at load time.
- Requires XACP firmware XX19c or later. Recommended: current firmware XX19f-RIX+.
- Non-commercial freeware with corresponding Core1 sources and licences.
- No commercial ROMs or game keys included.

Release: [ZZCPS2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0).

Video: [ZZCPS2 gameplay](https://youtu.be/dHT-9l4hwoY).

Documentation: [ZZCPS2](applications/emulators/ZZCPS2/README.md).

---

## ZZCPS1 1.0.1 - 11 December 2026

- Fixed a flashing line at the top of the screen, notably in Street Fighter Zero.
- Fixed duplicate button inputs when a CD32 controller is detected through both lowlevel.library and the DB9 lines.

Release: [ZZCPS1 1.0.1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0).

---

## XX19f-RIX+ - Major RasterIX performance update - 7 December 2026

- Supersedes XX19d-RIX; retains XACP v1.8. XX19e was never distributed.
- Optimized edge walking, registered edge look-ahead, burst framebuffer clear,
  dedicated DDR command-list reader, write completion guard and read credits.
- Measured gains of +12.8% to +40.1% in comparable native ARM game tests;
  smoother gameplay also observed in ZZOpenLara and ZZHalfLife.
- One TMU, 100 MHz FPGA clock, 64-bit HP3; no overclocking.
- Fixes occasional duplicated RTG display after switching screen resolutions
  (PAN context reset fix carried over from the unreleased XX19e firmware).
- Image Service API 1.4 with cooperative JPEG decoding; datatypes not included.
- Firmware package includes ZZPlayGUI 1.1, ZZMIDIPlay 1.02, ZZVGMPlay 1.0,
  ZZSIDPlayGUI 1.0, mpega.library, AmigaAMP zz9000.engine, ZZMiniGL Beta 1,
  ZZScanlines/GUI, ZZFwUpdate and the matching Picasso96 driver.

Release: [XX19f-RIX+](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19f-RIX%2B).

Documentation and benchmarks: [Firmware README](firmware/README.md).

---

## ZZQuake3 1.0 - Quake III Arena / RasterIX - 7 December 2026

First public release, based on ioquake3 1.36, running on ARM Core1 with
RasterIX hardware-accelerated rendering.

- Full-screen 320x240, 640x480 and 800x600; FAST, NORMAL and QUALITY profiles.
- Single-player campaign and local matches with bots; no network multiplayer.
- Keyboard and mouse, including AZERTY; AHI or Paula SFX and MP3/MHI music.
- Workbench GUI with saved settings; demo playback and TIMEDEMO benchmark.
- FAST profile: 62.1 / 46.6 / 37.0 FPS at 320x240 / 640x480 / 800x600
  (TIMEDEMO four, 1,260 frames, sound and music disabled).
- Windows ZZQ3Data utility and manual data preparation instructions.
- Requires 68060, ZZ9000, Picasso96 and original Quake III Arena 1.32 data.
  XX19f-RIX+ is recommended. No commercial game data is distributed.

Release: [ZZQuake3 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake3-1.0).

Video: [ZZQuake3 gameplay](https://youtu.be/ynAn-ObFlGg).

Documentation: [ZZQuake3](applications/games/ZZQuake3/README.md).

---

## ZZPlayGUI 1.1 / ZZMIDIPlay 1.02 update - 4 December 2026

- Persistent default MP3, MIDI and SF2 drawers.
- New Settings menus and Workbench icons.
- Simplified window titles.
- No firmware, protocol or audio engine changes.
- Archived legacy ZZMP3Play and ZZPlayGUI 1.0.

Documentation: [MP3 tools](applications/mp3/README.md) / [ZZMIDI](applications/ZZMIDI/README.md).

---

## ZZCPS1 1.0 - Capcom CPS-1 Arcade Emulation - 1 December 2026

First public release of ZZCPS1 for AmigaOS 3.x and the MNT ZZ9000.

- Builds on the ZZRastan and ZZStrider architecture.
- 30 arcade games and 142 recognised ROM sets.
- CPS-1 hardware emulation and software rendering on ARM Core1.
- YM2151/MSM6295 audio and QSound stereo for five games.
- Fullscreen Picasso96 display, scanlines and vertical-game rotation.
- Two-player and six-button controller support.
- Workbench GUI and ZZCPS1PadTest controller utility.
- ROM recognition by size and CRC32.
- Requires current firmware XX19d-RIX or later XACP-compatible firmware.
- Non-commercial freeware with corresponding Core1 sources and licences.
- No commercial ROMs included.

Release: [ZZCPS1 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS1_V1.0).

Documentation: [ZZCPS1](applications/emulators/ZZCPS1/README.md).

---

## ZZStrider 1.0 - Capcom CPS-1 Arcade Emulation - 28 November 2026

First public release of ZZStrider for AmigaOS 3.x and the MNT ZZ9000.

- Standalone emulation of the original Capcom Strider (1989) arcade game.
- Builds on the ZZRastan/XACP architecture with an adapted FinalBurn
  Alpha CPS-1 emulation engine running natively on ARM Core1.
- Cyclone 68000, CZ80, CPS-1 video, YM2151 and MSM6295 emulation.
- Full arcade speed at approximately 59.64 FPS on tested 68030
  and 68060 systems.
- Approximately 20% host CPU usage on an A4000/68060 at 50 MHz
  and 70% on the tested 68030 system.
- Fullscreen Picasso96 RTG display with ARM software rendering.
- Keyboard, DB9 joystick and game controller support.
- GUI for ROM selection, difficulty and sound, with pause/resume
  during gameplay.
- Requires XX19d-RIX or later XACP-compatible firmware,
  Picasso96 and AHI unit 0 for audio.
- Original arcade ROMs are required and are not distributed.
- Non-commercial freeware with ARM Core1 sources and third-party
  licence notices. Amiga launcher and GUI remain proprietary.

Release: [ZZStrider 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZStrider_V1.0).

Video: [ZZStrider gameplay](https://youtu.be/jJQBhGBkgtg).

Documentation: [ZZStrider](applications/games/ZZStrider/README.md).

---


## ZZScreensavers 1.2 - Digital Rain / RasterIX - 24 November 2026

Adds ZZScreensaverR 1.0 (MatrixView Digital Rain), the fourth screensaver
in the collection and the seventh released XACP application using RasterIX.

- 640x480 RGB565 at approximately 60 FPS across all three presets on the
  tested Amiga 4000/68060 with ZZ9000 and XX19e-RIX.
- ARM Core1 draws the character cells; RasterIX blends the flares.
- Three character grids: 80x60, 64x48 and 40x30.
- Hotkeys 1.3 adds Ctrl-Alt-R with random preset selection and no immediate
  repeat. Earth, Julia and Solar Winds remain unchanged.
- Complete Amiga LHA package and corresponding Digital Rain GPL source.
- Requires XX19d-RIX or compatible later firmware, Picasso96 and a matching
  XACP driver; reported hardware tests used XX19e-RIX.

Release: [ZZScreensavers 1.2](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.2).

Video: [Digital Rain at 60 FPS](https://youtu.be/gXnYjHUTfBw).

Documentation: [ZZScreensavers](applications/ZZScreensaver/README.md).

---


## ZZMiniGL Beta 1 - MiniGL 29.1 / RasterIX - 22 November 2026

First public pre-release of a MiniGL 29.1 shared-library implementation
for AmigaOS 3.x with a genuine 68060 and an MNT ZZ9000.

- Existing compatible 68k applications remain on the 68060 while
  graphics commands are handled by ARM Core1 and the RasterIX FPGA.
- Partial MiniGL ABI 5 support: 115 implemented handlers of 205
  dispatch entries; one context at a time.
- Validated GLQuake R200 1.5.1, classic MiniGL GLQuake, RadeonGL
  demonstrations and PiStorm3D demos. The original PiStorm3D `gears`
  executable and chrome texture are included with upstream credits.
- A8.29 GLQuake R200 `timedemo demo1`: 22.2 FPS at 640x480 with
  AHI on A4000 / CyberStorm MK II 68060 at 50 MHz.
- Requires XX19d-RIX / XACP v1.8, Picasso96 and supported 16-bit modes.
- Releases separate Amiga and corresponding source archives.

Pre-release: [ZZMiniGL Beta 1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZMiniGL-Beta1).

Documentation: [ZZMiniGL](applications/ZZMiniGL/README.md).

---

## ZZSIDPlayGUI 1.0 - SID Music Player - 21 November 2026

First public release of ZZSIDPlayGUI for AmigaOS 3.x and MNT ZZ9000.

- Native GadTools SID music player with playlists, subtunes, autoplay,
  configurable Default Drawer and stereo AHI audio output.
- C64 CPU emulation using fake6502 and SID synthesis using reSID,
  running on the ZZ9000 ARM Cortex-A9 Core1.
- MOS 6581 and 8580 emulation, with 1SID, independent 2SID stereo
  and 2SID mirror playback.
- Automatic second SID address detection, including $DE00 support.
- 2SID playback tested on a real Amiga 4000 / ZZ9000 and compared
  with an USBSID-Pico equipped with two real MOS 6581 chips.
- Single AmigaOS executable with embedded ARM payload and NewIcons icon.
- ZIP and LHA distributions, complete corresponding sources and GPLv2 notices.
- Future developments include playsid.library and SID MIDI support.

Release: [ZZSIDPlayGUI 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZSIDPlayGUI-1.0).

Documentation: [ZZSIDPlayGUI](applications/ZZSID/ZZSIDPlayGUI/README.md).

---

## ZZHalfLife 1.0 - Half-Life / RasterIX - 19 November 2026

First public release of Half-Life for AmigaOS 3.x and the MNT ZZ9000.

**ZZHalfLife is the sixth released XACP application to use the RasterIX FPGA GPU**, following ZZQuake2, ZZScreensavers (Solar Winds), ZZOpenLara, ZZVirtuaRacingRIX and ZZQuakeGL.

- Runs the Xash3D FWGS engine and Half-Life game code on the ZZ9000 ARM Cortex-A9 Core1, with RasterIX hardware-accelerated 3D rendering.
- Supports 320x240, 640x480 and 800x600. The default 640x480 mode was used for development and optimization.
- Uses a Workbench launcher for Picasso96 display, input, file access, sound and music; supports MP3, CD audio and MHI music options.
- Provides a Windows preparation tool that reorganizes a user's original Steam Half-Life data into chapter-based archives optimized for loading on the Amiga/ZZ9000.
- Requires user-supplied original Half-Life game data. No commercial Valve assets are distributed.
- Requires RasterIX-enabled XX19d-RIX / XACP v1.8 or compatible later firmware.
- Publishes the ARM engine and game module sources, build scripts and applicable license notices; the AmigaOS 68k launcher remains binary-only freeware.
- Multiplayer is not supported in version 1.0.

Release: [ZZHalfLife 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZHalfLife-1.0).

Video: [ZZHalfLife gameplay at 640x480](https://youtu.be/EkbUq131PZ8).

Documentation: [ZZHalfLife](applications/games/ZZHalfLife/README.md).

---

## ZZQuakeGL 1.0 - Hardware-accelerated GLQuake / RasterIX - 10 November 2026

First public release of Quake 1 with id Software's original GLQuake renderer,
hardware-accelerated by the RasterIX GPU in the MNT ZZ9000 FPGA.

- Runs the Quake engine and GL renderer on ZZ9000 ARM Cortex-A9 Core1, with
  AmigaOS/68k handling Picasso96 display, input, filesystem and audio.
- Supports 320x240, 640x480, 800x600 and 1024x768 in 16-bit RTG mode.
- Measures 106.5, 48.0, 35.2 and 24.1 FPS respectively in `timedemo demo1`
  on an Amiga 4000/68060 with ZZ9000.
- Uses XX19d-RIX / XACP v1.8 and the matching XACP-compatible `zz9000.card`.
- Ships with a Workbench icon defaulting to 640x480, `MUSIC=MP3` and
  `MAXFPS=50`; alternative resolutions are selectable from Shell or ToolTypes.
- Supports original Quake (`id1`) only in version 1.0. The HIPNOTIC and ROGUE
  mission packs and custom `GAME=` mods are not supported.
- Publishes an Amiga LHA and complete corresponding GPL source for the Core1
  components. The Amiga 68k launcher remains binary-only freeware.
- Requires user-supplied Quake PAK files; no commercial game data is included.

Release: [ZZQuakeGL 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuakeGL-1.0).
Video: [Hardware-accelerated GLQuake gameplay](https://youtu.be/cV312wjwoPc).
Documentation: [ZZQuakeGL](applications/games/ZZQuakeGL/README.md).

---

## ZZVirtuaRacingRIX 1.0 - Enhanced Virtua Racing Deluxe / RasterIX - 8 November 2026

First public release of the enhanced Sega 32X Virtua Racing Deluxe for the
ZZ9000 FPGA RasterIX GPU.

- Reconstructs and hardware-renders the game's 3D polygons at 640x480.
- Displays up to 60 interpolated images per second while retaining the
  original 32X gameplay and sound emulation on ARM Core1.
- Improves transparency, track draw distance, sky and wheel animation.
- Includes a Workbench setup that validates the user's USA ROM and generates
  the local executable; no commercial ROM is distributed.
- Provides CD32 or joystick controls, Paula or optional AHI audio and savestates.
- Requires XACP XX19d-RIX for RasterIX acceleration.
- Publishes the Amiga setup, complete corresponding source and SHA-256 checksums.
- Two-player VS mode is not supported in version 1.0.

Release: [ZZVirtuaRacingRIX 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVirtuaRacingRIX-1.0).
Video: [Enhanced RasterIX gameplay](https://youtu.be/NvPGxhvwGZo).
Documentation: [ZZVirtuaRacingRIX](applications/games/ZZVirtuaRacingRIX/README.md).

---

## ZZPicoDriveMD Virtua Racing Edition 1.2 - 4 November 2026

First public edition dedicated to the original Mega Drive / Genesis Virtua Racing cartridge.

- Emulates the cartridge's SVP processor using PicoDrive on ZZ9000 ARM Core1.
- Supports European, US and Japanese Virtua Racing cartridge versions.
- Provides smooth PAL/NTSC gameplay, full-width rendering, Paula or AHI audio and six-button controller support.
- Includes five savestate slots, Workbench launcher and clean restart handling.
- Publishes the Amiga distribution, complete corresponding sources and third-party licence notices.
- Compatible with XACP XX19c; XX19d-RIX or later compatible XACP firmware recommended.

Documentation: [ZZPicoDriveVR 1.2](applications/emulators/ZZPicodrive/ZZPicodriveVR/README.md).

---

## ZZPicoDriveMegaCD 1.2 - Sega Mega-CD / Sega CD - 4 November 2026

First public Mega-CD / Sega CD edition for ZZ9000 ARM Core1.

- Supports CHD (recommended) and CUE/BIN disc images.
- Provides CD audio, PCM sound, Paula or AHI output, backup RAM and five savestate slots.
- Supports multi-disc games with M3U playlists and disc switching.
- Adds Sega CD 32X compatibility, tested with Corpse Killer and Surgical Strike.
- Includes regional BIOS selection and an Amiga Workbench launcher.
- Publishes the Amiga distribution, complete corresponding sources and third-party licence notices.
- Compatible with XACP XX19c; XX19d-RIX or later compatible XACP firmware recommended.

Documentation: [ZZPicoDriveMegaCD 1.2](applications/emulators/ZZPicodrive/ZZPicodriveMegaCD/README.md).

---

## ZZPicoDrive32X 1.2.1 - Controller and launcher update - 2 November 2026

Maintenance update to the first public Sega 32X edition.

- Adds X/Y/Z button support for CD32 and Poseidon USB controllers, including Virtua Racing Deluxe camera controls.
- Improves ARM Core1 startup recovery and error reporting.
- Retains the existing ARM emulation engine and performance of version 1.2.

Documentation: [ZZPicoDrive32X 1.2.1](applications/emulators/ZZPicodrive/ZZPicodrive32X/README.md).

---

## ZZPicoDrive32X 1.2 - First public Sega 32X edition - 1 November 2026

First public ZZPicoDrive32X edition, based on the ZZPicoDriveMD 1.2 platform.

- Brings Sega 32X cartridge emulation to the ZZ9000 ARM Cortex-A9 Core1,
  including dynamic recompilation for both SH-2 processors.
- Delivers smooth PAL 50 Hz and NTSC 59.98 Hz gameplay with synchronized
  Picasso96 display output.
- Includes AHI or direct Paula DMA audio, savestates, SRAM, Workbench
  launcher and keyboard/gamepad controls.
- Supports `.32x` and `.bin` 32X cartridge images, with no ROMs bundled.
- Publishes the compiled Amiga distribution, complete corresponding 68k/ARM
  source material and original third-party licence notices.
- Supports XACP XX19c; XX19d-RIX or a later compatible firmware is recommended.

Documentation: [ZZPicoDrive32X 1.2](applications/emulators/ZZPicodrive/ZZPicodrive32X/README.md).

---

## ZZPicoDriveMD 1.2 - Mega Drive / Genesis - 31 October 2026

Major update focused on smooth, full-speed gameplay and accurate display timing.

- Reworks PAL/NTSC presentation and audio synchronisation for smooth scrolling
  at the original console refresh rates: 50 Hz PAL and 59.98 Hz NTSC on
  appropriately configured Picasso96 displays.
- Improves frame pacing through ZZ9000 vertical-blank synchronisation and
  deferred-PAN acknowledgement, with both AHI and direct Paula DMA audio.
- Fixes savestate handling, adds PAL/NTSC compatibility checks and improves
  clean exit and immediate relaunch.
- Adds a persistent ROM directory, updated launcher controls and new
  Mega Drive I / II Workbench icons.
- Improves Cortex-A9 Core1 performance by mapping the ARM stack as cacheable
  memory.
- Publishes the complete corresponding 68k and ARM source code alongside
  the compiled Amiga distribution, retaining third-party licences. Version
  1.1 is preserved in the emulator archive.

Documentation: [ZZPicoDriveMD 1.2](applications/emulators/ZZPicodrive/ZZPicodriveMD/README.md).

---

## ZZPicoDriveSMS 1.2 - Master System / YM2413 FM - 31 October 2026

Major Master System update bringing smooth PAL/NTSC gameplay and FM audio.

- Applies the new video and audio synchronisation to Master System emulation,
  with smooth gameplay on genuine 50 Hz PAL and 59.98 Hz NTSC Picasso96 modes.
- Adds Yamaha YM2413 FM Sound Unit emulation using emu2413, shared with
  ZZVGMPlay, with a selectable FM option and Japanese Master System FM
  control behaviour for compatible games.
- Improves AHI and direct Paula DMA playback, savestates, SRAM handling and
  clean exit/relaunch.
- Adds persistent ROM directory selection and new Master System Workbench
  icons.
- Improves ARM Core1 performance with a cacheable stack mapping.
- Publishes the complete corresponding 68k and ARM source code alongside
  the compiled Amiga distribution, retaining third-party licences. Version
  1.1 is preserved in the emulator archive.

Documentation: [ZZPicoDriveSMS 1.2](applications/emulators/ZZPicodrive/ZZPicodriveSMS/README.md).

--- 

## ZZOpenLara 1.0 - Tomb Raider I / RasterIX - 24 October 2026

- Adds a ZZ9000 Cortex-A9 Core1 port of OpenLara with FPGA RasterIX
  (320x240, 640x480, 800x600) and ARM software rendering
  (320x240, 640x480).
- Includes freeware 68k launcher/GUI, four corresponding ARM blobs,
  Workbench icon, keyboard and CD32 input, FMV and optional music.
- Distributes ARM source and attribution notices separately; neither
  proprietary PC/PSX game assets nor private launcher/GUI source is shipped.
- Adds standalone Windows music and PSX loading-screen conversion tools,
  including a tested combined 58-track PSX+PC audio wizard.
- Fixes health/oxygen and menu slider bars in the 640x480 software renderer.
- Requires XX19d-RIX for RasterIX; software mode works with XX19c+.

Documentation: [ZZOpenLara](applications/games/ZZOpenLara/README.md).

---

## ZZScreensavers 1.1 - Solar Winds / RasterIX - 19 October 2026

Release: [ZZScreensavers 1.1](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZScreensavers-1.1).

- Adds `ZZScreensaverS`, a GPL-2.0-or-later port of Terence M. Welsh's
  Really Slick Solar Winds using Core1 and RasterIX FPGA acceleration.
- Provides 640x480 RGB565 rendering and six manually selectable presets.
- Updates the separate freeware Commodities helper to version 1.2.
  Ctrl-Alt-S selects randomly among presets 1, 2, 3, 4 and 6;
  preset 5 remains available manually. Ctrl-Alt-E/J remain unchanged.
- Retains the original Earth and Julia binaries from ZZScreensavers 1.0.
- Publishes corresponding Solar Winds 68k/ARM/RasterIX GPL source code,
  build instructions and third-party license notices.
- Requires XX19d-RIX for Solar Winds; Earth and Julia retain XX19b support.

Documentation: [ZZScreensavers](applications/ZZScreensaver/README.md).

---

## ZZQuake2 1.0 - Quake II on Core1 / RasterIX - 19 October 2026

Release: [ZZQuake2 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZQuake2-1.0).

- Ports Quake II to ZZ9000 ARM Cortex-A9 Core1 with AmigaOS 68k handling
  the GUI, Picasso96 display, file access, input and audio integration.
- Offers three renderers: software (320x240, 640x480, 800x600);
  ARM TinyGL software OpenGL (320x240, 640x480); and FPGA RasterIX
  hardware acceleration (320x240, 640x480, 800x600).
- Includes save/load, sound and optional music. Cinematics are not included;
  users provide their own legal demo or full Quake II game data.
- Publishes freeware Amiga 68k launcher/GUI, eight matching GPL Core1
  executables and separate corresponding GPL source/build archive.
- Software/TinyGL work with XX19c; RasterIX requires XX19d-RIX.

Documentation: [ZZQuake2](applications/games/ZZQuake2/README.md).

---


## XX19d-RIX - XACP v1.8 / RasterIX FPGA integration - 19 October 2026

Major public firmware update for the MNT ZZ9000. GitHub release:
[XX19d-RIX](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/XX19d-RIX).

### Firmware and FPGA

- Integrates RasterIX hardware 3D acceleration into the ZZ9000 FPGA.
- Adds the XACP-GPU command submission interface, including the hardware
  texturing, depth and blending capabilities documented for this build.
- Introduces XACP v1.8 while retaining the v1.7 Core1 high-memory arena and
  existing command, multimedia and MIDI allocations.
- Adds JPEG and PNG decoding services through XACP Image Service API v1.3.
  The AmigaOS JPEG/PNG datatypes are NOT included in this release and will
  be distributed separately.
- Includes the corresponding ARM firmware, FSBL, RasterIX RTL and Vivado
  project sources, SDK headers, build notes and third-party license notices.
- Provides an XACP v1.8 memory-map header, image-service client example
  and RasterIX submission interface for developers.

### Complete firmware package

- Publishes `BOOT_XX19d-RIX.bin` for the MNT ZZ9000.
- Includes the XACP-compatible Picasso96 `zz9000.card`, which is REQUIRED
  when using XACP. Users upgrading from non-XACP firmware must install
  this driver in `LIBS:Picasso96/` after backing up their existing driver.
  The driver is unchanged from previous XACP packages, including XX19c;
  existing XACP users already running it do not need to reinstall it.
- Includes `ZZScanlines`, `ZZScanlinesGUI` with its Workbench icon, and
  `ZZFwUpdate`, all copied unchanged from the XX19c firmware package.
- Retains optional firmware transfer from AmigaOS using `ZZFwUpdate`,
  conditional on FWUP support in the CURRENTLY RUNNING firmware. Direct
  microSD installation is recommended; power off completely after updating.
- Retains XX19c as an archived firmware for compatibility and rollback.

### Compatibility and distribution

- The reference configuration is an Amiga A4000 with an MNT ZZ9000 in
  Zorro III mode.
- The RasterIX renderer for ZZQuake2 is developed separately and is not
  included in the firmware package.
- Publishes the firmware and corresponding source archives as separate
  GitHub Release assets:
  `XACP.XX19d-RIX.firmware.package.zip` and
  `XACP.XX19d-RIX.sources.zip`.

Sources: [XX19d-RIX source tree](firmware/source/XX19d-RIX/).
Developer notes: [XACP v1.8](docs/XACP_V1_8_DEVELOPER_NOTES.md).
FPGA notes: [RasterIX source information (XX19d-RIX)](docs/FPGA_RASTERIX_SOURCE_XX19d.md).

RasterIX by ToNi3141; XACP integration by Xanxi. The original ZZ9000
platform is by MNT Research. Third-party copyright and licensing apply.

---

## ZZVGMPlay 1.0 - 18 October 2026

First public release of the XACP VGM/VGZ game-music player for AmigaOS 3.x.
GitHub release: [ZZVGMPlay 1.0](https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZVGMPlay-1.0).

### Features

- Plays VGM files and gzip-compressed VGZ game music from classic arcade
  machines, consoles and computers, with no copyrighted music bundled.
- Provides a native AmigaOS GadTools player with playlist management,
  transport controls, repeat and a configurable default music directory.
- Uses the Amiga 68k for GUI, file loading and AHI audio output while
  sound-chip emulation and stereo mixing execute on ZZ9000 Cortex-A9 Core1.
- Supports a range of sound chips and systems, including YM2151, YM2612,
  YM2610, YM2203, YM2413, OPL2/OPL3, SN76489, AY-3-8910/YM2149,
  MSX SCC/SCC+, NES and Game Boy APU, PC Engine PSG and Apple IIGS ES5503.
  Individual VGM/VGZ compatibility depends on the chips and commands used.
- Requires XACP firmware XX19c or later and AHI support. The 68k player
  and Core1 payload must come from the same build.

### Distribution

- Publishes `ZZVGMPlay-1.0.lha` and an alternative Amiga ZIP package.
- Includes the source ZIP, third-party notices, offline build scripts,
  release README and SHA-256 manifest.
- Source and release documentation are under
  [applications/ZZVGMPlay/](applications/ZZVGMPlay/).

---

## XACP-GPU - FPGA 3D Acceleration

**First RasterIX hardware 3D demonstration on a
real Amiga 4000/68060 + MNT ZZ9000.**

- 59.53 FPS displayed at 60 Hz
- 163.5-165.9 FPS offscreen (ZZGear benchmark)
- Cortex-A9 Core1 + RasterIX FPGA
- librixgpu 1.0 source snapshot
- Quake II hardware rendering in development at this milestone (subsequently released on 19 October 2026)

[Watch the ZZGear demo](https://youtu.be/A24W72UVJ0A)

[Source code, benchmarks and documentation](demos/ZZGearRIX/README.md)

RasterIX by ToNi3141; XACP-GPU integration by
Xanxi-Amiga.

---

## ZZMIDI 1.01 - 7 October 2026

Maintenance update for the XX19c / XACP v1.7 firmware baseline.

### Changed

- XX19c / XACP v1.7 is now the ZZMIDI firmware baseline.
- Removed `ZZMIDIGate` from the distribution.
- ZZDoom and other compatible Core1 applications can now be launched normally while ZZMIDI realtime is active.
- The historical Core0/Core1 startup/cache-coherency conflict previously requiring `ZZMIDIGate` is fixed directly in XX19c firmware.
- Updated ZZDoom/Core1 usage and firmware compatibility documentation.

### Compatibility

- The remaining ZZMIDI application binaries and the synthesis/audio path are unchanged from ZZMIDI 1.0.
- Users intentionally remaining on XX19a or XX19b should continue using ZZMIDI 1.0 together with `ZZMIDIGate`.
- ZZMIDI 1.01 requires XX19c / XACP v1.7 or a later firmware explicitly documented as compatible.

---

## ZZScreensavers 1.0 - 6 October 2026

Initial public release of the XACP screensaver package.

### Added

- `ZZScreensaverE`: rotating textured Earth rendered on ZZ9000 Core1.
- 640x480 32-bit RTG Earth display path.
- Embedded 1024x512 RGB565 NASA Visible Earth / Blue Marble texture with bilinear sampling.
- `ZZScreensaverJ`: animated Julia fractal rendered on Core1 at 320x240 16-bit.
- `ZZScreensaverHotkeys`: optional Commodities helper using Ctrl-Alt-E and Ctrl-Alt-J.
- Silent launch and clean exit on keyboard or mouse activity.
- Closed-source freeware binary release.

### Requirements

- XACP v1.7 / XX19b or later.
- XX19c recommended.

---


## XX19c - XACP v1.7 stability baseline

XX19c supersedes XX19b as the current firmware baseline while retaining the
same XACP v1.7 protocol and shared-memory map.

### Fixed

- Core0/Core1 coexistence during dynamic Core1 startup.
- A launch/cache-coherency race that could produce a white screen or system
  lock-up when a Core1 application was started while a persistent Core0
  service such as ZZMIDI was active.
- Core1 cache maintenance no longer operates the shared PL310 L2 controller
  from the Core1 execution path; launch-side maintenance is restricted to L1
  where appropriate.
- Core1 is halted before its vector, target and GO state are republished,
  with explicit memory-ordering barriers around launch metadata.
- The ZZMIDIGate workaround is no longer required on XX19c for the historical
  ZZDoom/ZZMIDI Core0/Core1 startup conflict.

### Added

- Linker-time hard guard preventing the low firmware image from reaching the
  framebuffer at `0x00200000`.
- Additional 64 KiB safety limit at `0x001F0000`.
- `__low_firmware_end` verification at link time.

### Compatibility

- XACP remains **v1.7**.
- The XACP v1.7 high Core1 arena is unchanged.
- The shared DDR ABI is unchanged.
- Applications validated for XX19b remain compatible unless they document a
  stricter firmware dependency.

Validated XX19c low-firmware end:

```text
0x001B9A2E
```

---


## v1.7.0 / XX19b - XACP v1.7 public baseline

XX19b supersedes XX19a as the current firmware baseline.

### Added

- 248 MiB ARM-only Core1 arena at `0x30000000-0x3F800000`.
- 4 MiB guard at `0x3F800000-0x3FC00000`.
- protected firmware/hardware region at `0x3FC00000-0x40000000`.
- versioned firmware source under `firmware/source/XX19b/`.

### Changed

- XACP protocol/ABI baseline advances from v1.6 to v1.7.
- Legacy SMUSH Codec1/37/47 implementation is removed from the firmware build because its fixed scratch buffers occupied the new high Core1 arena.
- Existing `ACC_CMPTYPE` values remain reserved; legacy requests are unsupported.
- XACP v1.6 allocations below `0x30000000` remain unchanged.


## v1.6.0 / XX19a - XACP v1.6 public baseline

XX19a was the XACP v1.6 public firmware baseline for the MNT ZZ9000.

It implements **XACP v1.6**, which formalizes the shared DDR allocation model used by persistent Core0 firmware services and dynamically loaded Core1 applications.

XACP protocol versions and firmware build numbers remain separate:

```text
XX19a     = firmware build
XACP v1.6 = protocol / ABI / shared-memory baseline
```

### Added

* XACP v1.6 shared DDR architecture.
* Explicit ownership of shared DDR regions.
* Defined separation between persistent Core0 services and Core1 applications.
* Protected memory regions for ZZMIDI SoundFont and MIDI data.
* Defined Core1 executable and runtime areas.
* Defined framebuffer, ROM/data and persistent-buffer allocations.
* Protected firmware-private memory.
* Allocation model intended for reuse by future XACP applications.
* Versioned firmware source structure:

  ```text
  firmware/source/XX19a/
  ```

### Changed

* Shared DDR allocation is now treated as part of the XACP ABI rather than as a collection of application-specific addresses.
* Core1 projects are expected to use documented XACP allocations instead of independently selecting unused-looking DDR regions.
* The memory layout has been reorganized to allow persistent firmware services and Core1 applications to coexist without undocumented memory reuse.
* XX19a supersedes XX19 as the current firmware baseline.
* XACP v1.6 supersedes XACP v1.5 as the current memory-map baseline.

### Fixed

* Known cross-project DDR allocation conflicts found as the number of XACP services and Core1 applications increased.
* Potential overlap between application work areas, persistent buffers and firmware-service memory.
* Memory-map fragmentation inherited from earlier independently developed XACP projects.

### Repository organization

The firmware directory has been reorganized around a current + archive model.

Current firmware:

```text
firmware/BOOT_XX19a.bin
```

Historical firmware:

```text
firmware/archive/
```

The root of `firmware/` is reserved for the current firmware generation, documentation and versioned source structure.

### Source publication

XX19a is the firmware generation selected as the current source-publication baseline.

Firmware source is published together with the applicable third-party source and license notices.

Publication of firmware source does not imply that every Amiga-side XACP application is open source. Application licensing and source availability remain specific to each project.

---

## Application ecosystem - 2026 expansion

During the development cycle leading to XACP v1.6, the XACP platform expanded significantly beyond its original audio and demonstration applications.

### ZZMIDI 1.0

ZZMIDI evolved into the main persistent Core0 multimedia service built into the current firmware line.

Main capabilities include:

```text
SoundFont MIDI synthesis on the ZZ9000 ARM
TinySoundFont synthesis engine
TinyMidiLoader MIDI parsing
large SoundFont support
Amiga-side GUI MIDI player
AHI audio playback
persistent SoundFont reuse
shared XACP MIDI service
```

The ZZMIDI service is one of the principal reasons persistent Core0 memory is now explicitly protected by the XACP shared-memory ABI.

---

### ZZPicoDriveMD 1.1

Public Sega Mega Drive / Genesis emulator using ZZ9000 ARM Core1.

Validated features include:

```text
PicoDrive emulation on ARM Core1
Picasso96 RTG display
PAL and NTSC operation
AHI stereo audio
direct Paula DMA audio
keyboard input
DB9 joystick support
lowlevel.library controller support
two-player support
SRAM
savestates
embedded Core1 blob
```

The Amiga 68k remains responsible for system integration while the emulation workload runs on Core1.

---

### ZZPicoDriveSMS 1.1

Public Sega Master System edition of ZZPicoDrive.

It shares the Core1 / Amiga host architecture of ZZPicoDriveMD and provides:

```text
Master System emulation
PAL / NTSC operation
RTG display
AHI or Paula audio
keyboard / DB9 / controller input
two-player support
SRAM
savestates
```

YM2413 FM audio is not enabled in the 1.1 release.

---

### ZZRastan 1.0

First standalone arcade-machine recreation in the XACP project.

The original Rastan arcade hardware is emulated on ZZ9000 ARM Core1 while AmigaOS handles launching, RTG display, input, audio output and ROM loading.

Implemented hardware includes:

```text
Cyclone 68000 CPU emulation
CZ80 sound CPU emulation
Taito video hardware model
YM2151 FM audio
MSM5205 ADPCM audio
keyboard and joystick input
clean Core1 stop and relaunch
```

No commercial game ROMs are distributed.

The ARM Core1 source required by the applicable third-party licenses is published with the project. The Amiga launcher and GUI remain separate proprietary components.

---

### ZZSpeech 1.0

Initial public speech-synthesis release.

ZZSpeech uses a dynamically loaded CMU Flite engine on ZZ9000 ARM Core1.

The Amiga side provides:

```text
resident daemon
Intuition / GadTools GUI
ZZSay CLI client
ZZSPEECH: DOS handler
AHI playback
WAV export
external .flitevox voice support
```

ZZSpeech demonstrates a resident service architecture implemented through a dynamically loaded Core1 application rather than by modifying the main firmware.

---

### ZZDarkForcesNEXT 1.0

Public release of The Force Engine / STAR WARS: Dark Forces for Amiga
systems equipped with a ZZ9000.

The TFE engine and software renderer run natively on ZZ9000 ARM Core1
through XACP, while AmigaOS handles Workbench integration, Picasso96
display, input, AHI audio, filesystem access and optional CAMD MIDI.

Main features include:

```text
native The Force Engine execution on ARM Core1
320x200, 320x240, 640x400, 640x480 and 800x600
Picasso96 asynchronous triple buffering
AHI sound effects
internal Roland SC-55 SoundFont music
internal TimGM6mb SoundFont music
external MIDI through CAMD
save/load and quicksave/quickload
pilot progression
persistent in-game configuration
Smooth VUE
Autorun
Crouch Toggle
secret-found messages
automap key colors
automap secret display
clean cooperative Core1 stop and return
```

Dark Forces game data is preloaded into the XACP v1.7 248 MiB ARM-only
Core1 arena before gameplay, allowing the engine to operate without
repeated Amiga-side disk access once started.

The release includes the closed-source Amiga 68k launcher and the
GPL-2.0 Core1 blob. Complete corresponding source/build material for
the TFE-derived Core1 component is published in the repository.

Original STAR WARS: Dark Forces commercial game data is not included.

Public release:

```text
ZZDarkForcesNEXT-1.0
25 September 2026
```

Release page:

https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZDarkForcesNEXT-1.0

---

## v1.5.0 / XX19 - XACP v1.5 public baseline

XX19 established the first formal large multimedia shared-memory baseline.

### Added

* XACP v1.5 shared multimedia memory map.

* ZZMIDI SoundFont playback service.

* `OP_MIDI_SF2 = 0x0120`.

* 32 MB SoundFont staging area:

  ```text
  fb+0x05800000 - fb+0x07800000
  ```

* 6 MB MIDI staging area:

  ```text
  fb+0x07800000 - fb+0x07E00000
  ```

* Private ARM service-pool documentation.

* SDK memory-map definitions.

### Fixed

* Previous SoundFont / MIDI staging overlap.
* MIDI staging moved away from the old overlapping location.
* Large SoundFont playback path stabilized.
* Persistent SoundFont reuse across consecutive MIDI files.
* MIDI / TML reload without unnecessary reparsing of an unchanged SoundFont.

### Notes

XX19 replaced the internal XX18t development naming for the public XACP v1.5 release.

XACP v1.5 was the protocol / ABI / memory-map baseline.

XX19 was the firmware build implementing it.

XX19 has now been superseded by XX19a / XACP v1.6.

---

## XX18m - first ZZMIDI firmware line

Firmware generation introducing ZZMIDI into the XACP firmware tree.

### Added

* Initial ZZMIDI / SoundFont firmware path.
* `OP_MIDI_SF2 = 0x0120` groundwork.
* Initial ZZMIDI player / daemon integration.

### Fixed

* ZZ9000AX cold-boot initialization issue.

Earlier builds could require a reset after cold power-on before the ZZ9000AX initialized correctly.

XX18m fixed that initialization problem.

---

## XX18c - ZZDoom public baseline

Firmware generation associated with the first public ZZDoom baseline.

### Added

* Dynamic Core1 application launch.
* Shared DDR command path.
* Deferred PAN / fullscreen RTG synchronization.
* ZZDoom 320x200 support.
* ZZDoom 640x400 support.
* AHI sound-effects path.
* CAMD MIDI path.
* AmigaOS file access.
* Save / load support.
* Clean Core1 STOP / return path.

### ZZDoom

ZZDoom is based on `doomgeneric`.

The Doom engine runs on ZZ9000 ARM Core1 while AmigaOS handles:

```text
RTG display
keyboard input
AHI sound effects
MIDI
file access
savegames
```

ZZDoom established much of the practical Core1 execution model later reused by other XACP applications.

---

## XX16c - MP3 / MP2 / ZZMPEG baseline

First major public XACP multimedia firmware generation.

### Added

* ARM MP3 decoding.

* MP3 streaming pipeline.

* MP2 audio support.

* ZZMP3Play / ZZPlayGUI.

* AmigaAMP external engine:

  ```text
  zz9000.engine
  ```

* `mpega.library` XACP integration.

* ZZ-MPEG MPEG-1 / MP2 playback.

* Early Core1 application infrastructure.

* Julia / fractal validation applications.

XX16c is the firmware generation where XACP became a practical multimedia offload platform rather than only an experimental coprocessor interface.

---

## ZZ-MPEG - MPEG-1 / MP2 multimedia path

ZZ-MPEG demonstrated the Core1 multimedia model for video playback.

Validated functionality includes:

```text
MPEG-1 Program Stream input
ARM/Core1 video decoding
Workbench window output
Picasso96 fullscreen output
MP2 audio through XACP
AHI playback
clean STOP / return path
```

---

## ZZBench GUI - platform validation

ZZBench GUI provides CPU and memory-bandwidth measurements for the XACP hardware/software architecture.

Tests include:

```text
68k Dhrystone / Whetstone
ARM Core1 Dhrystone / Whetstone
Amiga Chip RAM bandwidth
Amiga Fast RAM bandwidth
ZZ9000 DDR bandwidth through ARM
ZZ9000 DDR bandwidth through Zorro III
```

Later releases expanded the benchmark while retaining its role as an XACP validation tool.

---

## JuliaV2 - Core1 validation

JuliaV2 established the clean Core1 application lifecycle later reused by larger projects.

Validated model:

```text
load ARM blob into DDR
launch Core1
communicate through shared memory
render / compute on ARM
STOP cleanly
return control to AmigaOS
launch another Core1 application afterwards
```

Earlier ZZFractal and Mandelbrot applications are retained as historical examples of XACP graphical offload.

---

## Legacy XACP V1

The original XACP V1 documentation is retained for historical reference under:

```text
docs/
docs/archives/
```

XACP evolved through several generations:

```text
early XACP       MP3 / graphics / basic ARM offload
XX16c            multimedia and early Core1 baseline
XX18c            mature dynamic Core1 execution / ZZDoom
XX18m            first persistent ZZMIDI service
XX19 / v1.5      formal multimedia memory map
XX19a / v1.6     coordinated Core0 / Core1 shared DDR ABI
```

The current platform baseline is:

```text
XX19f-RIX+
XACP v1.8
```

