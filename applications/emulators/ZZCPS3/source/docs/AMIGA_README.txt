ZZCPS3 1.0 - Capcom CPS-3 on the MNT ZZ9000 (Core1, XACP)
==========================================================

One engine, one Core1 blob, the CPS-3 games chosen at run time, as ZZCPS-1, ZZCPS-2 and
ZZSystem16 do for their boards. Core1 runs the CPS-3 driver of FBNeo: the SH-2 with its
encrypted program, the board's DMA, its sprite and tile renderer and its 16-voice stereo sound
chip.

Games (53 sets, recognised from the files)
  sfiii3    Street Fighter III 3rd Strike: Fight for the Future (1999)
            sfiii3 sfiii3u sfiii3j sfiii3n sfiii3na (990608), sfiii3r1 sfiii3ur1 sfiii3jr1
            sfiii3nr1 sfiii3nar1 (990512)
  sfiii2    Street Fighter III 2nd Impact: Giant Attack (1997)
            sfiii2 sfiii2j sfiii2h sfiii2a sfiii2n (970930)
  sfiii     Street Fighter III: New Generation (1997)
            sfiii sfiiiu sfiiia sfiiij sfiiih sfiiin sfiiina (970204)
  jojoba    JoJo's Bizarre Adventure / JoJo no Kimyou na Bouken: Mirai e no Isan (1999)
            jojoba jojoban (991015), jojobar1 jojobajr1 jojobanr1 jojobaner1 (990927),
            jojobar2 jojobajr2 jojobanr2 jojobaner2 (990913)
  jojo      JoJo's Venture / JoJo no Kimyou na Bouken (1998)
            jojo jojou jojoa jojoj jojon (990128), jojor1 jojour1 jojoar1 jojojr1 jojonr1
            (990108), jojor2 jojour2 jojoar2 jojojr2 jojonr2 (981202)
  redearth  Red Earth / Warzard (1996)
            redearth warzard redearthn (961121), redearthr1 warzardr1 redearthnr1 (961023)
"ZZCPS3 list" prints them with their regions. The CD-ROM is not used: every game runs from the
flash SIMMs of the board, which the "NO CD" sets of MAME (and a merged set) contain, with the
BIOS of the region chosen.

Needs
  Amiga with a 68030 or better, MNT ZZ9000 with firmware XX19d-RIX (XACP v1.8),
  Picasso96 with a 640x480 32-bit screen mode, AHI (optional).

ROMs (not included)
  Use the MERGED sets of MAME: one zip per game, with all its versions inside, the "NO CD"
  versions included (sfiii3n, jojon...). The CD image (CHD) is not used: do not download it.
  One drawer per game next to ZZCPS3: roms/sfiii3, roms/sfiii2, roms/sfiii, roms/jojoba,
  roms/jojo, roms/redearth. Unzip the set there WITH ITS DRAWERS. A merged set keeps each
  version in a drawer of its own, and two versions have files of the same name (the simm1.0 of
  two dates): unzipped flat, one would overwrite the other. The drawers directly inside the
  game's drawer are read too.
  Needed: the BIOS of a region (512 KiB) and the flash SIMM files of one version (2 MiB each):
    sfiii3 80.5 MiB   sfiii2, jojoba 64.5 MiB   jojo 52.5 MiB   sfiii, redearth 44.5 MiB
  File NAMES DO NOT MATTER: every file whose size the game needs is sent to Core1, which
  recognises it by its CRC32; the version found complete is the one that runs.
  The CD image (CHD) is not needed.

Start
  ZZCPS3 list                        the games and sets of this build
  ZZCPS3 sfiii3                      play (PROGDIR:roms/sfiii3, PROGDIR:zzcps3.bin)
  ZZCPS3 jojoba                      another game (PROGDIR:roms/jojoba)
  ZZCPS3 sfiii3n                     one particular set (Japan, NO CD BIOS)
  ZZCPS3 sfiii3 180 >RAM:s3.log      3 minutes, report kept
  From Workbench: double-click ZZCPS3GUI, choose the game, then Play. Every run writes its
  report to RAM:ZZCPS3_<set>.log and the window sums it up when the game ends. The first check
  of a drawer reads its files once (CRC32), then keeps the result in ZZCPS3.crc.
  Loading: the files go to the ZZ9000 64 KiB at a time, then Core1 checks and decrypts them:
  allow about a minute before the picture for the largest game.

Options (after the game and the optional drawer and blob, in any order)
  <seconds>       stop after that many seconds
  db9             native DB9 joystick only (lowlevel.library not opened)
  p0 / p1         joystick port (default p1)
  nosound         silence (the sound chip still runs)
  mono            one sound channel instead of stereo
  nosave          do not read or write the settings file of the board (see Settings)
  poll=N          68k service period in microseconds, 1000..8000 (default 2000)
  dipa=XX         region given to the BIOS, hex: 01 Japan, 02 Asia, 03 Euro, 04 USA,
                  05 Hispanic, 06 Brazil, 07 Oceania (default: the set's own)
  p1=pad / p1=kbd player 1 on the pad (player 2 on the keyboard) or the reverse
  60hz            the screen at 60.10 Hz instead of 59.64 Hz (see Display)

Display
  FBNeo runs the CPS-3 at 59.60 Hz. The screen is 640x448 at 59.64 Hz (custom mode of the
  firmware, 524 lines), the closest rate of the 25 MHz pixel clock: the game runs 0.06 % fast.
  The 384-pixel picture is widened to 640 (three pixels become five) and every arcade line is
  two screen lines high, so that ZZScanlines applies when it is enabled.
  If the monitor refuses the 59.64 Hz mode (no picture), press Esc and use the option 60hz, or
  tick "Screen 60.10 Hz" in the GUI: the 60.10 Hz mode of ZZSystem16 (the game then runs 0.8 %
  fast).

Sound
  The board is stereo and so is ZZCPS3 (AHI, 22050 Hz). For one channel only, add the tooltype
  SOUND=MONO to the icon of ZZCPS3GUI (Workbench: Icons / Information), or give the option
  mono to ZZCPS3 in a Shell.

Speed
  All six games run at arcade speed on the tested Amiga 4000/68060 and 68030 systems.

Controls
  5 coin   1 start   (6 / 2: coin and start of player 2)
  Street Fighter III and Red Earth:
    arrows move   A S D = light, medium, heavy punch   Z X C = light, medium, heavy kick
  JoJo's Venture and JoJo's Bizarre Adventure:
    arrows move   A = weak, S = medium, D = strong attack   Z = stand   (X = the three attacks)
  F2 test switch: the settings menu of the board   F1 service credit
  P pause   Esc or a left mouse click quit (clicks are ignored during the first second)
  A CD32 / USB pad (lowlevel.library) and a DB9 joystick work together with the keyboard.
  Pad: by default the CD32 convention, Red = 1, Blue = 2, Green = 3, Yellow = 4, L = 5, R = 6.
  Any pad can be LEARNED with ZZCPS3PadTest (F1, then the pad button for game button 1 to 6;
  Esc = stop): the table is saved in ZZCPS3.pad next to the programs (a ZZSystem16.pad or
  ZZCPS2.pad has the same format and can be copied under that name). F2 deletes it.
  Player 2: insert a coin with 6 and press 2. Player 1 keeps what he used last (keyboard or
  pad), player 2 gets the other one. F9 = one player again, F10 = swap the players.

Settings
  The settings of a game (coins per credit, difficulty, wide screen...) are in the menu of the
  board: F2, then the game's own keys. The board keeps them in its memory, which ZZCPS3 saves
  next to the programs when the game ends (<set>.nv, 512 bytes) and gives back at the next
  start. Without that file the board starts as a new one: 3rd Strike then asks for 2 coins per
  credit (press 5 twice). Delete the file to get a new board again.

Report a problem
  Send the report of the run, RAM:ZZCPS3_<set>.log when it was started from the GUI (or from a
  Shell: ZZCPS3 sfiii3 180 >RAM:s3.log), with the Amiga model, CPU, AHI driver and what was
  seen or heard. After a crash, also send RAM:ZZCPS3.diag if it is there.

History
  1.0 (19.12.2026)     First public release; six games, 53 recognised ROM sets.

Credits
  Xanxi: XACP integration, Amiga applications and Core1 adaptation.
  FBNeo / FinalBurn and MAME contributors; see licenses/README.md for detailed credits.
  MNT Research: ZZ9000 hardware. Fitzsteve: real-hardware testing.

Licence
  Non-commercial. The Core1 blob contains the CPS-3 driver and the SH-2 core of FBNeo (the SH-2
  core and one driver file are modified, see licenses/README.md). No ROM is distributed. The
  licence texts are in the licenses drawer, and the complete source of the Core1 blob is
  published with every release. No donation is asked for.
  Capcom, CPS-3, Street Fighter, Red Earth and the game titles are trademarks of Capcom Co.,
  Ltd. or of their respective owners; JoJo's Bizarre Adventure is the work of Hirohiko Araki
  and its owners. ZZCPS3 is an independent, unofficial program: it is not affiliated with or
  endorsed by any of them.
