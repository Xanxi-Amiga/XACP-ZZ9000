ZZNeoGeo 1.0 - SNK Neo Geo MVS on the MNT ZZ9000 (Core1, XACP)
==============================================================

One engine, one Core1 blob, the Neo Geo games chosen at run time, as ZZCPS3, ZZCPS-2 and
ZZSystem16 do for their boards. Core1 runs the Neo Geo driver of FBNeo: the 68000 of the board
(Cyclone, an ARM assembly 68000), the Z80 of the sound (CZ80), the YM2610 sound chip in stereo,
the sprite and text renderer, the cartridge protections and decryptions FBNeo handles.

Games (144 games, 238 sets, recognised from the files)
  The list is in GAMES.txt next to this file; "ZZNeoGeo list" prints it in a Shell.
  Among them: Metal Slug 1-5 and X, The King of Fighters '94 to 2003, Samurai Shodown I to V Special,
  Fatal Fury, Real Bout, Garou, Art of Fighting, The Last Blade 1 and 2, Blazing Star, Pulstar,
  Shock Troopers, Twinkle Star Sprites, Neo Turf Masters, Puzzle Bobble, Windjammers...
  Left out: the boards that are not the cartridge system (PCB versions, mahjong, gambling and
  trackball machines), games for 4 players or with special controls, vertical games, and the
  hacks, bootlegs, prototypes and home-made games of FBNeo's list.

Needs
  AmigaOS 3.x, Amiga with a 68030 or better, MNT ZZ9000 with XACP firmware
  XX19d-RIX (v1.8) or newer (XX19f-RIX+ recommended), Picasso96 with a
  640x480 32-bit screen mode, AHI (optional).

ROMs (not included)
  Use MERGED sets of MAME or FBNeo: one zip per game with all its versions inside (the
  parent zip, e.g. kof98.zip, not the clone zips alone). No CHD or CD image is used.
  1. The BIOS set "neogeo" (neogeo.zip of MAME or FBNeo), unzipped in roms/neogeo next to
     ZZNeoGeo. Needed from it: sm1.sm1, sfix.sfix, 000-lo.lo and the 68000 BIOS chosen
     (default sp-s3.sp1, MVS Asia/Europe ver. 6). The other choices are listed by
     "ZZNeoGeo list"; the Universe BIOS files (uni-bios_4_0.rom, uni-bios_3_3.rom) are in the
     recent neogeo.zip sets; the two AES BIOS files (neo-po.bin, neo-epo.bin) are in the
     neogeo.zip of FBNeo, or in the aes.zip of MAME (copy them into roms/neogeo too).
  2. One drawer per game, already made in roms: roms/mslug, roms/kof98, roms/garou ... (the
     first name of each block of GAMES.txt). Unzip the set there WITH ITS DRAWERS: a merged
     set keeps each version in a drawer of its own. The drawers directly inside the game's
     drawer are read too.
  File NAMES DO NOT MATTER: every file whose size the game needs is sent to Core1, which
  recognises it by its CRC32; the version found complete is the one that runs. The largest
  sets (The King of Fighters 2002 and 2003, Garou, Matrimelee, SVC Chaos...) take up to 91 MiB.

Start
  ZZNeoGeo list                      the games, their sets and the BIOS choices
  ZZNeoGeo mslug                     play (PROGDIR:roms/mslug, PROGDIR:zzneogeo.bin)
  ZZNeoGeo kof98                     another game (PROGDIR:roms/kof98)
  ZZNeoGeo kof98 bios=19             the same with the Universe BIOS 4.0
  ZZNeoGeo mslug 180 >RAM:ms.log     3 minutes, report kept
  From Workbench: double-click ZZNeoGeoGUI, choose the game in the list and the BIOS, then
  Play. "Free play" starts an MVS game without coins (as dipb=40). The window checks the
  files of the game AND of roms/neogeo. Every run writes its report to RAM:ZZNeoGeo_<set>.log
  and the window sums it up when the game ends. The first check of a
  drawer reads its files once (CRC32), then keeps the result in ZZNeoGeo.crc.
  Loading larger games may take a minute or more.

Options (after the game and the optional drawer and blob, in any order)
  <seconds>       stop after that many seconds
  bios=N          the 68000 BIOS, N as "ZZNeoGeo list" shows it (default 0)
  biosdir=D       the drawer of the BIOS set (default PROGDIR:roms/neogeo)
  db9             native DB9 joystick only (lowlevel.library not opened)
  p0 / p1         joystick port (default p1)
  nosound         silence (the sound chip still runs)
  mono            one sound channel instead of stereo
  nosave          do not read or write the backup memory file (see Settings)
  dipa=XX         System switch, hex: bits 0-5 the BIOS (as bios=), bit 7 memory card
                  writable (default 80)
  dipb=XX         DIP switch 1 of the MVS board, hex: 01 settings mode, 02 two coin chutes,
                  40 free play, 80 stop mode (default 00)
  p1=pad / p1=kbd player 1 on the pad (player 2 on the keyboard) or the reverse
  60hz            the screen at 60.10 Hz instead of 59.19 Hz (see Display)

Display
  The full-screen picture is displayed at 640x448 and the original arcade refresh rate
  of 59.19 Hz. ZZScanlines is supported when enabled.
  If your monitor does not display this mode, press Esc and use the option 60hz,
  or tick "Screen 60.10 Hz" in the GUI for the alternative display mode.

Sound
  The YM2610 is stereo and so is ZZNeoGeo (AHI, 22050 Hz). For one channel only, add the
  tooltype SOUND=MONO to the icon of ZZNeoGeoGUI (Workbench: Icons / Information), or give the
  option mono to ZZNeoGeo in a Shell.

Real hardware
  Metal Slug, Metal Slug 3, Metal Slug X, Garou, The King of Fighters '99, 2002 and 2003
  were tested at arcade speed on a real Amiga 4000 with a 68060.
  See GAMES.txt for the full catalog of recognised game sets.

Controls
  5 coin   1 start   (6 / 2: coin and start of player 2)
  arrows move   A S D Z = the buttons A B C D of the Neo Geo panel
  F2 test button: the settings menu of the MVS BIOS   F1 service credit
  P pause   Esc or a left mouse click quit (clicks are ignored during the first second)
  A CD32 / USB pad (lowlevel.library) and a DB9 joystick work together with the keyboard.
  Pad: by default the CD32 convention, Red = A, Blue = B, Green = C, Yellow = D.
  Any pad can be LEARNED with ZZNeoGeoPadTest (F1, then the pad button for A, B, C and D;
  Esc = stop): the table is saved in ZZNeoGeo.pad next to the programs. F2 deletes it.
  Player 2: insert a coin with 6 and press 2. Player 1 keeps what he used last (keyboard or
  pad), player 2 gets the other one. F9 = one player again, F10 = swap the players.

Settings
  The settings of the board and of the game (coins per credit, difficulty, the clock...) are
  in the menu of the MVS BIOS: F2, then the joystick and A to choose. The board keeps them in
  its backup memory, with the book-keeping and the high scores, which ZZNeoGeo saves next to
  the programs when the game ends (<set>.nv, 64 KiB) and gives back at the next start. Without
  that file the board starts as a new one. Delete the file to get a new board again.
  A brief green patterned screen at startup with saved MVS data is a normal BIOS self-test.
  The clock of the board is set to the date and time of the Amiga at each start.
  With an AES BIOS (bios=15 or 16) the games run as on the home console: no coins, the
  options of most games are in their own menu.

Report a problem
  Send the report of the run, RAM:ZZNeoGeo_<set>.log when it was started from the GUI (or from
  a Shell: ZZNeoGeo mslug 180 >RAM:ms.log), with the Amiga model, CPU, AHI driver and what was
  seen or heard. After a crash, also send RAM:ZZNeoGeo.diag if it is there.

History
  1.0 (19.12.2026)     First public release.

Credits
  Xanxi - XACP integration, Core1 adaptation and Amiga applications.
  FBNeo / FinalBurn and MAME contributors - Neo Geo emulation.
  FinalDave and notaz - Cyclone 68000; Stephane Dallongeville and NJ - CZ80.
  MNT Research - ZZ9000 hardware. SNK and the respective rights holders - original games.
  See licenses/README.md and the component notices for detailed credits.

Licence
  Non-commercial. The Core1 blob contains the Neo Geo driver and sound cores of FBNeo (one
  driver file is modified, see licenses/README.md), the Cyclone 68000 core and the CZ80 Z80
  core. No ROM is distributed. The licence texts are in the licenses drawer, and the complete
  source of the Core1 blob is published with every release. No donation is asked for.
  SNK, Neo Geo and the game titles are trademarks of SNK Corporation or of their respective
  owners. ZZNeoGeo is an independent, unofficial program: it is not affiliated with or
  endorsed by any of them.
