ZZSystem16 1.0 - Sega System 16 and 18 on the MNT ZZ9000 (Core1, XACP)
========================================================================

One engine, one Core1 blob, the Sega System 16 and 18 games chosen at run time, as ZZCPS-1 and
ZZCPS-2 do for the Capcom boards. Core1 runs the System 16 and 18 drivers of FB Alpha 2012.
This version runs 34 System 16A, 16B and 18 games, 89 MAME sets (game drawer, title, then the
sets it recognises, the first one tried first):
  afighter  Action Fighter (1986, 16A), vertical
            sets: afightera
  alexkidd  Alex Kidd: The Lost Stars (1986, 16A)
            sets: alexkidd
  astorm    Alien Storm (1990, 18)
            sets: astorm3d astormud astormjd
  aliensyn  Alien Syndrome (1987)
            sets: aliensyn
  altbeast  Altered Beast (1988)
            sets: altbeast altbeast6 altbeastj altbeast5d altbeastj3d
  aurail    Aurail (1990)
            sets: aurail aurail1d aurailjd
  bayroute  Bay Route (1989)
            sets: bayrouted bayroutejd
  bloxeed   Bloxeed (1989, 18)
            sets: bloxeedd
  bodyslam  Body Slam (1986, 16A)
            sets: bodyslam dumpmtmt
  cltchitr  Clutch Hitter (1991, 18)
            sets: cltchitrd cltchitrjd
  cotton    Cotton (1991)
            sets: cottond cottonud cottonjd cottonjad
  eswat     Cyber Police ESWAT (1989)
            sets: eswatd eswatud eswatjd
  ddcrew    D. D. Crew (1991, 18)
            sets: ddcrewd ddcrew2d ddcrewud ddcrew1d ddcrewjd ddcrewj2d
  desertbr  Desert Breaker (1992, 18), vertical
            sets: desertbrd desertbrjd
  ddux      Dynamite Dux (1988)
            sets: dduxd ddux1 dduxjd
  fantzone  Fantasy Zone (1986, 16A)
            sets: fantzone fantzone1 fantzonep
  fantzn2x  Fantasy Zone II - The Tears of Opa-Opa (2008)
            sets: fantzn2x fantzn2xp
  fpoint    Flash Point (1989)
            sets: fpointd fpoint1d
  goldnaxe  Golden Axe (1989)
            sets: goldnaxe goldnaxe2 goldnaxe1d goldnaxe3d goldnaxeud goldnaxejd
  mwalk     Michael Jackson's Moonwalker (1990, 18)
            sets: mwalkd mwalkjd
  mvp       MVP (1989)
            sets: mvpd mvpjd
  passsht   Passing Shot (1988), vertical
            sets: passshtd passshtad passshtjd
  quartet   Quartet (1986, 16A)
            sets: quartet quarteta quartet2 quartet2a
  riotcity  Riot City (1991)
            sets: riotcity
  ryukyu    RyuKyu (1990)
            sets: ryukyud
  shdancer  Shadow Dancer (1989, 18)
            sets: shdancer shdancerj shdancer1
  shinobi   Shinobi (1987)
            sets: shinobi (16A) shinobi6 shinobi2d shinobi1d (16A)
  sonicbom  Sonic Boom (1987), vertical
            sets: sonicbomd
  tetris    Tetris (1988)
            sets: tetrisd tetris3d (16A) tetris2d tetris1d
  timescan  Time Scanner (1987), vertical
            sets: timescan
  toryumon  Toryumon (1994)
            sets: toryumon
  tturf     Tough Turf (1989)
            sets: tturfu
  wb3       Wonder Boy III - Monster Lair (1988)
            sets: wb3 wb33d wb34d wb32d wb31d wb35d (the last two 16A)
  wrestwar  Wrestle War (1989), vertical
            sets: wrestwar wrestwar2d wrestwar1d
Sets ending in "d" are the decrypted copies of the FD1094 / FD1089 sets that MAME keeps with
the protected ones (a merged set has them); afightera is the unprotected Action Fighter. The
protected originals themselves are not run. Laser Ghost (light gun) and Wally wo Sagase
(trackball) are not in this version.
Boards with an i8751 microcontroller (Altered Beast, Golden Axe, Body Slam, Dynamite Dux set 1,
Quartet, Tough Turf, Wonder Boy III, Wrestle War): its work is simulated by the driver, so its
ROM is not needed. Moonwalker is the exception: its 8751 gives the 68000 its interrupts and
talks to the sound board, so Core1 runs the 8751's own program (an MCS-51 core) and the file
315-5437.ic4 of the set must be in the drawer. The US set (mwalkud) is not in the list. Quartet, Alien Storm (3 players) and D. D. Crew (3 or 4 players): players 3
and 4 have no controls here.

Needs
  Amiga with a 68030 or better, MNT ZZ9000 with firmware XX19d-RIX (XACP v1.8),
  Picasso96 with a 640x480 32-bit screen mode, AHI (optional).

ROMs (not included)
  The files of the MAME set, unzipped in the roms drawer next to ZZSystem16, one drawer per
  game, named as in the list above (roms/goldnaxe, roms/eswat...). A merged set (parent and
  clones in one drawer) is the simplest: the first set of the list that is complete in the
  drawer runs. The drawers directly inside the game's drawer are read too, so a merged set
  that keeps each version's own files in a drawer of its own (roms/shinobi/shinobi2d/...)
  can be unzipped as it is. File NAMES DO NOT MATTER: every file whose size the game needs is
  sent to Core1, which recognises it by its CRC32.

Start
  ZZSystem16 list                       the games and sets of this build
  ZZSystem16 goldnaxe                   play (PROGDIR:roms/goldnaxe, PROGDIR:zzsys16.bin)
  ZZSystem16 eswat                      a game name: its sets are tried from the files
  ZZSystem16 goldnaxe3d                 one particular set (its game's drawer)
  ZZSystem16 goldnaxe 180 >RAM:ga.log   3 minutes, report kept
  ZZSystem16 goldnaxe Work:S16/goldnaxe ROMs elsewhere (the blob may follow as 3rd argument)
  From Workbench: double-click ZZSystem16GUI. Pick the game, then Play; the ROM drawer follows
  the game (roms/<game>/). Every run writes its report to RAM:ZZSystem16_<game>.log and the
  window sums it up when the game ends.

Options (after the game and the optional drawer and blob, in any order)
  <seconds>       stop after that many seconds
  db9             native DB9 joystick only (lowlevel.library not opened)
  p0 / p1         joystick port (default p1)
  nosound         silence (the sound board still runs)
  fbavideo        draw with the original FB Alpha 2012 renderer (slower; comparison only)
  poll=N          68k service period in microseconds, 1000..8000 (default 2000)
  difficulty=N    choice N of the game's difficulty switch (Altered Beast: 1 easy .. 4 hardest)
  dipa=XX dipb=XX dipc=XX  raw DIP switch bytes in hex ("ZZSystem16 list" does not show
                  them; Altered Beast and Golden Axe: FD and FF; dipc: Time Scanner only)
  p1=pad / p1=kbd player 1 on the pad (player 2 on the keyboard) or the reverse
  57hz            System 18 games only: the board's own 57.23 Hz (see Display)

Display
  The System 16 runs at 60.05 Hz. By default the System 18 runs at 60 frames per second, as in
  FB Alpha 2012, about 5 % faster than the board itself (57.23 Hz). The screen is 640x448 at
  60.10 Hz (custom mode of the firmware), each arcade pixel two screen pixels wide and two
  lines high, so that ZZScanlines applies when it is enabled.
  System 18 at 57.23 Hz: option 57hz, or the box "Board rate 57.23 Hz" of the GUI (it can only
  be ticked when a System 18 game is selected). The game then runs at the board's speed and the
  screen at 57.23 Hz: same resolution and same 31.25 kHz line rate, only the vertical rate
  changes. Most monitors accept it; if yours shows no picture, press Esc and leave the box
  unticked.
  Games of a vertical monitor (Action Fighter, Desert Breaker, Passing Shot, Sonic Boom, Time
  Scanner, Wrestle War) are turned upright by Core1: 360x480 in the middle of a 640x480 screen
  at 60.10 Hz, without scanlines.

Controls
  5 coin   1 start   (6 / 2: coin and start of player 2)
  arrows move   A S D Z buttons 1 2 3 4 (each game uses 1 to 4 of them)
    Altered Beast: 1 punch, 2 kick, 3 jump.   Golden Axe: 1 magic, 2 attack, 3 jump.
  P pause   Esc or a left mouse click quit (clicks are ignored during the first second)
  A CD32 / USB pad (lowlevel.library) and a DB9 joystick work together with the keyboard.
  Pad: by default the CD32 convention, Red = 1, Blue = 2, Green = 3. Any pad can be LEARNED
  with ZZSystem16PadTest (F1, then the pad button for game button 1, 2, 3; Esc = stop): the
  table is saved in ZZSystem16.pad next to the programs. F2 deletes it.
  A DB9 joystick: its fire button counts as Red and its second button as Blue.
  Player 2: insert a coin with 6 and press 2. Player 1 keeps what he used last (keyboard or
  pad), player 2 gets the other one. F9 = one player again, F10 = swap the players.

Report a problem
  Send the report of the run, RAM:ZZSystem16_<game>.log when it was started from the GUI (or
  from a Shell: ZZSystem16 goldnaxe 180 >RAM:ga.log), with the Amiga model, CPU, AHI driver
  and what was seen or heard. After a crash, also send RAM:ZZSystem16.diag if it is there.

History
  1.0 (16.12.2026)  first release: 34 System 16A, 16B and 18 games (89 MAME sets).

Licence
  Non-commercial. The Core1 blob contains the System 16 and 18 drivers of FB Alpha 2012 (with
  its i8039 core for the N7751 and its YM3438, RF5C68 and Genesis VDP), the MCS-51 core of
  FBNeo (Moonwalker's 8751), Cyclone 68000 and CZ80. No ROM is distributed. The licence texts are in the licenses drawer, and the
  complete source of the Core1 blob is published with every release (ZZSystem16_source).
  No donation is asked for.
  Sega, System 16, System 18 and the game titles are trademarks of Sega Corporation or of their
  respective owners. ZZSystem16 is an independent, unofficial program: it is not affiliated
  with or endorsed by Sega.
