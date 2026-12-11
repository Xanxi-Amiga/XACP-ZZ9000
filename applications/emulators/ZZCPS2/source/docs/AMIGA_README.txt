ZZCPS2 1.0 - Capcom CPS-2 on the MNT ZZ9000 (Core1, XACP)
==========================================================

One engine, one Core1 blob, the Capcom CP System II (CPS-2) games chosen at run time, as
ZZCPS1 does for the CPS-1. Version 1.0 supports 36 games and 257 official MAME sets recognised by size and CRC32:
  ssf2       Super Street Fighter II: The New Challengers (1993)
  ecofghtr   Eco Fighters (1993)
  ddtod      Dungeons & Dragons: Tower of Doom (1993)
  ssf2t      Super Street Fighter II Turbo (1994)
  avsp       Alien vs. Predator (1994)
  dstlk      Darkstalkers: The Night Warriors (1994)
  ringdest   Ring of Destruction: Slammasters II (1994)
  armwar     Armored Warriors (1994)
  xmcota     X-Men: Children of the Atom (1994)
  nwarr      Night Warriors: Darkstalkers' Revenge (1995)
  cybots     Cyberbots: Fullmetal Madness (1995)
  sfa        Street Fighter Alpha: Warriors' Dreams (1995)
  msh        Marvel Super Heroes (1995)
  19xx       19XX: The War Against Destiny (1996) - vertical
  ddsom      Dungeons & Dragons: Shadow over Mystara (1996)
  sfa2       Street Fighter Alpha 2 (1996)
  sfz2al     Street Fighter Zero 2 Alpha (1996)
  spf2t      Super Puzzle Fighter II Turbo (1996)
  megaman2   Mega Man 2: The Power Fighters (1996)
  xmvsf      X-Men Vs. Street Fighter (1996)
  batcir     Battle Circuit (1997)
  vsav       Vampire Savior: The Lord of Vampire (1997)
  mshvsf     Marvel Super Heroes Vs. Street Fighter (1997)
  csclub     Capcom Sports Club (1997)
  sgemf      Super Gem Fighter: Mini Mix (1997)
  vhunt2     Vampire Hunter 2: Darkstalkers Revenge (1997)
  vsav2      Vampire Savior 2: The Lord of Vampire (1997)
  mvsc       Marvel Vs. Capcom: Clash of Super Heroes (1998)
  sfa3       Street Fighter Alpha 3 (1998)
  hsf2       Hyper Street Fighter II: The Anniversary Edition (2004)
  gigawing   Giga Wing (1999)
  mmatrix    Mars Matrix: Hyper Solid Shooting (2000)
  mpang      Mighty! Pang (2000)
  dimahoo    Dimahoo (2000) - vertical
  1944       1944: The Loop Master (2000)
  progear    Progear (2001)
Not included: the Tournament Battle sets (network board), the Phoenix sets, the bootlegs,
the single-board SIMM set mvscjsing, Quiz Nanairo Dreams and Jyangokushi and Janpai Puzzle
Choukou (Japanese only), Puzz Loop 2 (paddle).

The CPS-2 board
  The 68000 program of a CPS-2 board is encrypted; the key of each board is in the 20-byte
  ".key" file of the MAME set (ssf2.key), which ZZCPS2 needs as any other ROM file. Core1
  decrypts the program once, at load time (a second or two). The sound board is the QSound
  one (stereo). There are no DIP switches: the settings (difficulty, rounds, coins...) are in
  an EEPROM. In version 1.0 the EEPROM is not kept between runs: every start begins with an
  erased EEPROM and the game uses its factory settings.
  Sound level: a few games go far past 16 bits in their loudest passages (Super Puzzle
  Fighter II Turbo, Giga Wing, Armored Warriors...): a limiter turns those passages down for
  the time they last instead of letting them clip. A game that stays within 16 bits is not
  touched. The report of a run says "PCM level=... raw peak=... clipped samples=..." and, on
  the next line, how many samples the limiter turned down and its lowest gain.

Needs
  AmigaOS 3.x, MNT ZZ9000, compatible zz9000.card, Picasso96 with a 640x480
  32-bit screen mode and AHI for sound. Requires XACP firmware XX19c or later. Recommended: current firmware XX19f-RIX+.
  68030 or better is the target configuration; hardware testing was performed on an
  Amiga 4000/68060 during development. RasterIX and ZZ9000AX are not required.

ROMs (not included)
  The files of a CURRENT MAME set (version 0.178 or later: with the ".key" file), unzipped in
  the roms drawer inside the ZZCPS2 installation drawer, one drawer per game: roms/ssf2, roms/xmcota... File NAMES
  DO NOT MATTER: every file whose size the game needs is sent to Core1, which recognises it by
  its CRC32. Any recognised revision of a game works in that game's drawer. Old sets without a
  .key file (and the "decrypted" Phoenix bootlegs) are not recognised.

Start from Workbench
  Double-click the ZZCPS2GUI icon. Select the game (click to select the next game,
  Shift-click for the previous one). The ROM drawer follows the selected game
  (roms/<game>/). Use Browse if your ROM files are stored elsewhere. Choose the
  sound setting and click Play.
  Every run writes a report to RAM:ZZCPS2_<game>.log and the GUI displays a
  summary or error message when the game ends.

Controls
  5 coin   1 start   (6 / 2: coin and start of player 2)
  arrows move   A S D buttons 1 2 3   Z X C buttons 4 5 6
  P pause   Esc or a left mouse click quit (clicks are ignored during the first second)
  A CD32 / USB pad (lowlevel.library) and a DB9 joystick work together with the keyboard.
  Pad (each game uses the buttons it has): by default the CD32 convention, Red = 1,
  Blue = 2, Green = 3, Yellow = 4, left shoulder = 5, right shoulder = 6, Play unused.
  A USB pad gives the colours its USB stack (Poseidon...) assigns to its buttons, so any pad
  can be LEARNED: ZZCPS2PadTest, F1, then press the pad button for game button 1, 2 ... 6
  (Space = none, Esc = stop). The table is saved in ZZCPS2.pad next to the programs and
  ZZCPS2 uses it from then on (the start report says "Pad table:"). F2 in ZZCPS2PadTest
  deletes it (back to the CD32 table). Coin and start stay on the keyboard.
  Fighting games (6 buttons): 1 2 3 = light, medium, heavy punch, 4 5 6 = light, medium,
  heavy kick (keyboard: A S D punches, Z X C kicks). Eco Fighters: 1 = turn, 2 = attack,
  3 = turn the other way. Cyberbots uses 4 buttons, the shoot'em ups 1 to 3.
  A DB9 joystick: its fire button counts as Red and its second button as Blue, through the
  same table (so with the default table: buttons 1 and 2).
  The exit report lists the pad buttons seen ("pad buttons seen:").
  To continue: 5 (coin) then 1 (start) during the countdown.
  Player 2: insert a coin with 6 and press 2. Player 1 keeps what he used last (keyboard or
  pad), player 2 gets the other one. F9 = one player again, F10 = swap the players.

Pad test (ZZCPS2PadTest)
  Double-click the ZZCPS2PadTest icon in Workbench to check your controllers before playing.
  It needs neither the ZZ9000 nor any ROM. A window on
  Workbench shows two arcade panels, the pad of the joystick port and the keyboard: a stick and
  six buttons in the Capcom layout (1 2 3 on top, 4 5 6 below), with a row of lamps above that
  light up in green for every direction or button seen. The inputs are read exactly as ZZCPS2
  reads them (lowlevel.library and DB9 together, same button numbers), so a button that lights
  up here works in the games. Below the panels: the raw values (ReadJoyPort, JOYxDAT, CIA-A,
  POTINP), the pad buttons seen since the start, and the player assignment (2 = player 2
  joins, F9 alone, F10 swap). Click the window for the keyboard. Esc or the close gadget
  quits the controller test.
  F1 learns the pad table used by ZZCPS2 (see Controls), F2 goes back to the CD32 table.

Limits of version 1.0
  - One or two players; players 3 and 4 of the 3- and 4-player games stay idle.
  - The EEPROM is not saved: every start begins with the factory settings.
  - ROM files must be unzipped (ZIP files are not read).
  - Vertical games (19XX, Dimahoo) are shown without scanlines.
  - Loading takes time: the largest sets (Street Fighter Alpha 3, 46 MB) need about 35 seconds
    on a 68060; expect more on a 68030.

Report a problem
  Send the report of the run, RAM:ZZCPS2_<game>.log, with the Amiga model, CPU, AHI driver
  and what was seen or heard. After a crash, also send RAM:ZZCPS2.diag if it is there.

History
  1.0 (10.12.2026)  first version: 36 games and 257 recognised ROM sets, QSound in stereo with an output
                    limiter, controller test and pad learning (ZZCPS2PadTest).

Licence
  Non-commercial. The Core1 blob contains code from FB Alpha 2012 (CPS-2 core), FBNeo, MAME
  (CPS-2 decryption, BSD-3-Clause), Cyclone 68000, CZ80 and follows MAME for the hardware.
  No ROM is distributed. The licence texts are in the licenses drawer, and the complete source
  of the Core1 blob and shared catalog is available in ZZCPS2_1.0_src.zip:
  https://github.com/Xanxi-Amiga/XACP-ZZ9000/releases/tag/ZZCPS2_V1.0
  Capcom, CP System II and the game titles are trademarks of Capcom Co., Ltd. or of their
  respective owners. ZZCPS2 is an independent, unofficial program: it is not affiliated with
  or endorsed by Capcom.
