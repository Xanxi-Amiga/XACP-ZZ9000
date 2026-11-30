ZZCPS-1 1.0 - Capcom CPS-1 on the MNT ZZ9000 (Core1, XACP)
==========================================================

One engine, one Core1 blob, several CPS-1 games chosen at run time. Version 1.0 runs thirty
games (MAME parent set names):
  strider    Strider (1989)
  ghouls     Ghouls'n Ghosts (1988)
  ffight     Final Fight (1989)
  willow     Willow (1989)
  unsquad    U.N. Squadron (1989)
  msword     Magic Sword: Heroic Fantasy (1990)
  nemo       Nemo (1990)
  cawing     Carrier Air Wing (1990)
  mtwins     Mega Twins (1990)
  dynwar     Dynasty Wars (1989)
  3wonders   Three Wonders (1991)
  1941       1941: Counter Attack (1990, vertical)
  mercs      Mercs (1990, vertical)
  kod        The King of Dragons (1991)
  knights    Knights of the Round (1991)
  captcomm   Captain Commando (1991)
  sf2        Street Fighter II: The World Warrior (1991)
  sf2ce      Street Fighter II': Champion Edition (1992)
  sf2hf      Street Fighter II': Hyper Fighting (1992)
  varth      Varth: Operation Thunderstorm (1992, vertical)
  megaman    Mega Man: The Power Battle (1995)
  sfzch      Street Fighter Zero (1995, CPS Changer)
  qad        Quiz & Dragons: Capcom Quiz Game (1992)
  pnickj     Pnickies (1994, Japanese)
  wof        Warriors of Fate (1992, QSound)
  dino       Cadillacs and Dinosaurs (1993, QSound)
  punisher   The Punisher (1993, QSound)
  slammast   Saturday Night Slam Masters (1993, QSound)
  mbombrd    Muscle Bomber Duo: Ultimate Team Battle (1993, QSound)
  pang3      Pang! 3 (1995, Mitchell)
Forgotten Worlds (forgottn) is not included: it needs the arcade rotary joystick (the dial
turns the soldier and his aim); without it the game cannot be played properly, and a
replacement on two buttons would differ with every controller.
The two quiz games in Japanese only (Capcom World 2, Quiz Tonosama no Yabou 2) are no longer
in the list: they cannot be played without reading Japanese.
Mercs, King of Dragons, Knights, Warriors of Fate and Cadillacs and Dinosaurs are 3-player
games, Captain Commando, Slam Masters and Muscle Bomber Duo 4-player games: on the Amiga they
are played by one or two players (players 3 and 4 stay idle).

QSound games (wof, dino, punisher, slammast, mbombrd) and Pang! 3
  The five QSound games use the emulated Kabuki Z80 and QSound chip, in stereo.
  Option "mono" plays them in mono. Pang! 3 uses the classic mono sound board.
  These games use EEPROM settings instead of DIP switches for their operator settings: their settings (difficulty, lives, coins...) are in an EEPROM that the arcade
  operator changes in the game's service menu. In version 1.0 the service menu is not
  reachable and the EEPROM is not kept between runs: every start begins with an erased
  EEPROM and the game uses its factory settings (it may take a few seconds the first time,
  or show a short settings screen, as a new board does). The difficulty choice of the GUI
  does not apply to these games.
  The ROM drawer holds the files of the MAME set (for example roms/wof: 15 files).
  Pang! 3 also keeps its settings in an EEPROM (same remarks, erased at every start).

Needs
  AmigaOS 3.x on a 68030 or better (target configuration), MNT ZZ9000,
  Picasso96 with a 640x480 32-bit screen mode, and AHI for sound.
  Requires current firmware XX19d-RIX or later XACP-compatible firmware.

ROMs (not included)
  The files of the MAME parent set of each game, unzipped in one drawer per game. The
  default place is the roms drawer next to ZZCPS1, for example roms/ffight (12 files): then
  nothing has to be typed and the whole ZZCPS1 drawer can be moved. File NAMES DO NOT
  MATTER: every file whose size the game needs is sent to Core1, which recognises it by its
  CRC32. Extra files in the drawer are ignored. ZZCPS1 list shows each game with its number
  of files, and its revisions (World, USA, Japan, older versions). The catalog recognises 142 sets
  in total (30 parent sets and 112 additional revisions).
  A complete supported revision, including the required parent files for split sets, works
  in the game drawer. ZIP archives must be extracted first.

Start
  ZZCPS1 list                       the games of this build
  ZZCPS1 ffight                     play Final Fight (PROGDIR:roms/ffight, PROGDIR:zzcps1.bin)
  ZZCPS1 ffight 180 >RAM:ff.log     3 minutes, report kept
  ZZCPS1 ffight Work:CPS1/ffight    ROMs elsewhere (the blob may follow as 3rd argument)
  A ROM drawer or blob given but not found falls back to the default one, with a message.
  From Workbench: ZZCPS1GUI (game, ROM drawer, sound, difficulty), Play. "Ready" is shown only
  when a complete, recognised version is found (sizes and CRC32 of every file); the CRC32 are
  kept in ZZCPS1.crc so unchanged files are not read again. A drawer inside the
  ZZCPS1 drawer is remembered relative to it; an empty field means roms/<game>/. The report of
  the last GUI run is written to ZZCPS1.log in this drawer.

Options (after the game and the optional drawer and blob, in any order)
  <seconds>       stop after that many seconds
  db9             native DB9 joystick only (lowlevel.library not opened)
  p0 / p1         joystick port (default p1)
  nosound         disable audio output (the QSound Z80 still runs)
  mono            QSound games in mono (they are stereo by default)
  poll=N          68k service period in microseconds, 1000..8000 (default 2000)
  difficulty=N    choice N (1, 2, ...) of the game's difficulty switch
  dipa=XX dipb=XX dipc=XX   DIP switch bytes in hex (default: the game's own, the MAME
                  defaults; ZZCPS1 list and the start report show them)
  p1=pad / p1=kbd   player 1 on the pad (player 2 on the keyboard) or the reverse
  rot=90 / rot=270   TEST ONLY: turn the picture as for a vertical game (640x480 screen,
                  360x480 picture) and the joystick with it, to measure that path

Controls
  5 coin   1 start   (6 / 2: coin and start of player 2)
  arrows move   A S D buttons 1 2 3   Z X C buttons 4 5 6
  P pause   Esc or mouse click quit
  A CD32 / USB pad (lowlevel.library) and a DB9 joystick work together with the keyboard.
  Pad (each game uses the buttons it has): by default the CD32 convention, Red = 1,
  Blue = 2, Green = 3, Yellow = 4, left shoulder = 5, right shoulder = 6, Play unused.
  A USB pad gives the colours its USB stack (Poseidon...) assigns to its buttons, so any pad
  can be LEARNED: ZZCPS1PadTest, F1, then press the pad button for game button 1, 2 ... 6
  (Space = none, Esc = stop). The table is saved in ZZCPS1.pad next to the programs and
  ZZCPS1 uses it from then on (the start report says "Pad table:"). F2 in ZZCPS1PadTest
  deletes it (back to the CD32 table). Coin and start stay on the keyboard.
  Street Fighter II and Street Fighter Zero: buttons 1 2 3 = light, medium, heavy punch,
  4 5 6 = light, medium, heavy kick (keyboard: A S D punches, Z X C kicks).
  Quiz & Dragons: buttons 1 to 4 = answers 1 to 4 (keyboard A S D Z).
  Pang! 3: one button (shot), 4-way joystick as on the arcade machine.
  Street Fighter Zero is the CPS Changer (home) version: there is no coin, press 1 to start.
  The exit report lists the pad buttons seen ("pad buttons seen:").
  To continue: 5 (coin) then 1 (start) during the countdown.
  Player 2: insert a coin with 6 and press 2. Player 1 keeps what he used last (keyboard or
  pad), player 2 gets the other one. F9 = one player again, F10 = swap the players.
  p1=pad or p1=kbd fixes it instead.
  Vertical games (1941, Mercs, Varth) are shown turned in the 640x480 screen, without scanlines.
  Ghouls'n Ghosts had a 4-way joystick: diagonals are filtered as on the arcade machine.
  Most games use 2 buttons (the start report names them; 1 attack or shot, 2 jump or special).

Pad test (ZZCPS1PadTest)
  Checks the controllers BEFORE playing; it needs neither the ZZ9000 nor any ROM. A window on
  Workbench shows two arcade panels, the pad of the joystick port and the keyboard: a stick and
  six buttons in the Capcom layout (1 2 3 on top, 4 5 6 below), with a row of lamps above that
  light up in green for every direction or button seen. The inputs are read exactly as ZZCPS1
  reads them (lowlevel.library and DB9 together, same button numbers), so a button that lights
  up here works in the games. Below the panels: the raw values (ReadJoyPort, JOYxDAT, CIA-A,
  POTINP), the pad buttons seen since the start, and the player assignment (2 = player 2
  joins, F9 alone, F10 swap). Click the window for the keyboard. Esc or the close gadget
  quits; from a Shell a summary is printed (ZZCPS1PadTest >RAM:pad.log keeps it).
  F1 learns the pad table used by ZZCPS1 (see Controls), F2 goes back to the CD32 table.
  Options as ZZCPS1: p0 / p1 (port), db9, p1=pad / p1=kbd.

Limits of version 1.0
  - One or two players; players 3 and 4 of the 3- and 4-player games stay idle.
  - The EEPROM of the QSound games and Pang! 3 is not saved and their service menu is not
    reachable (factory settings at every start).
  - DIP switches only from the Shell (dipa= dipb= dipc=); the GUI offers the difficulty.
  - ROM files must be unzipped (ZIP files are not read).
  - Vertical games (1941, Mercs, Varth) are shown without scanlines.
  - Not included: Forgotten Worlds (rotary joystick), the quiz games in Japanese only.

Report a problem
  Run the game from a Shell with a time limit and keep the report, for example
    ZZCPS1 punisher 180 >RAM:punisher.log
  (from the GUI the report of the last run is ZZCPS1.log in this drawer), and send it with
  the Amiga model, CPU, AHI driver and what was seen or heard.

History
  1.0 (28.11.2026)  first release: 30 games (MAME parent sets above) and 112 additional
                    revisions recognised by CRC32, QSound in stereo, controller test and pad
                    learning (ZZCPS1PadTest).

Licence
  Non-commercial. The Core1 blob contains code from FB Alpha, Cyclone 68000, CZ80 and the
  YM2151 core of Jarek Burczynski and follows MAME for the hardware. No ROM is distributed.
  The licence texts are in the licenses drawer, and the complete source of the Core1 blob
  is published with every release (ZZCPS1_1.0_src.zip). No donations may be solicited.
  The Amiga programs share the published catalog. See licenses/README.md for details.
  The application icons use Capcom and 8BitDo imagery; all trademarks belong to their owners.
