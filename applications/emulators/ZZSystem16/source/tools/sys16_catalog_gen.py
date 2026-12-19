#!/usr/bin/env python3
"""
sys16_catalog_gen.py - writes arm/zzc_catalog.c and arm/zzs_driver_table.h from the FB Alpha 2012
System 16B, 16A and 18 driver files arm/fba/sega/d_sys16b.cpp, d_sys16a.cpp, d_sys18.cpp and the set
table below.

Each entry of GAMES is a MAME set (MAME 89185ed286c7830b4e6daa647d843a929077ecd2, segas16b.cpp,
segas16a.cpp and segas18.cpp): set, catalog id (never reused), MAME parent (None for a parent), FB Alpha driver run
by the blob, flags, monitor rotation, title, region, year. The sets of one game follow each other,
the MAME parent first when it is in the table.
The FB Alpha driver gives, in its driver file (the board is that of the file):
  - the ROM list (BurnRomInfo): every file the driver loads (a SYS16_ROM_* type), with its ROM number;
  - the DIP list (BurnDIPInfo), SYSTEM16B_COINAGE / SYSTEM16A_COINAGE / SYSTEM18_COINAGE expanded
    from the same file (a driver without a DIP list: no switch, all banks 0xFF);
  - the input list: the number of buttons of player 1.
Flags: "MCU" - the i8751 of the board is simulated by the driver (its ROM is not needed);
       "I8751" - the i8751 runs its own program (the PROM entry of the FB Alpha ROM list) on the
               MCS-51 core, linked to the board as on the System 18 (arm/zzs_mcu.cpp): Moonwalker,
               whose FB Alpha 2012 driver has no 8751 and does not work without it;
       "DEC" - a decrypted copy of an FD1089 / FD1094 / MC-8123 set (MAME: "bootleg of ... set",
               or an unprotected set FB Alpha 2012 has no driver of): the blob runs the driver of
               the protected set with its decryption off; the files listed in DECRYPTED replace
               the protected program files (same ROM number), the key file is not needed.
A set whose driver decrypts (FD1089, FD1094, MC-8123) is refused unless it is a "DEC" copy: the
FD1089 keys of the MAME sets are not those FB Alpha 2012 was written for.
The board timings: MAME segas16b.cpp / segas16a.cpp, 25.1748 MHz / 4 pixel clock, 400 x 262,
320 x 224 visible; 68000 10 MHz (FB Alpha runs 10 000 000 / 60 cycles of 68000 per frame); Z80
5 MHz on the 16B, 4 MHz on the 16A, 8 MHz on the 18. FB Alpha 2012 runs the System 18 at 60 frames
per second like the 16B (MAME segas18.cpp: 57.23 Hz, measured on a board); the blob follows FB
Alpha, so the 16B screen timing is given for it.

Usage: python tools/sys16_catalog_gen.py          (rewrites both files)
       python tools/sys16_catalog_gen.py --check  (fails if either file differs)
ASCII only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DRIVERS = [("SYS16B", ROOT / "arm/fba/sega/d_sys16b.cpp"), ("SYS16A", ROOT / "arm/fba/sega/d_sys16a.cpp"),
           ("SYS18", ROOT / "arm/fba/sega/d_sys18.cpp")]
DRIVER = DRIVERS[0][1]
OUT = ROOT / "arm/zzc_catalog.c"
OUT_TABLE = ROOT / "arm/zzs_driver_table.h"

GAMES = [
    ('altbeast', 0x101, None, 'altbeast', ['MCU'], 0, 'Altered Beast', 'Set 8, 8751 317-0078', '1988'),
    ('altbeast6', 0x103, 'altbeast', 'altbeast6', ['MCU'], 0, 'Altered Beast', 'Set 6, 8751 317-0076', '1988'),
    ('altbeastj', 0x104, 'altbeast', 'altbeastj', ['MCU'], 0, 'Juuouki', 'Set 7, Japan, 8751 317-0077', '1988'),
    ('altbeast5d', 0x105, 'altbeast', 'altbeast5', ['DEC'], 0, 'Altered Beast', 'Set 5, decrypted FD1094 317-0069', '1988'),
    ('altbeastj3d', 0x106, 'altbeast', 'altbeastj3', ['DEC'], 0, 'Juuouki', 'Set 3, Japan, decrypted FD1094 317-0068', '1988'),
    ('goldnaxe', 0x102, None, 'goldnaxe', ['MCU'], 0, 'Golden Axe', 'Set 6, US, 8751 317-123A', '1989'),
    ('goldnaxe2', 0x107, 'goldnaxe', 'goldnaxe2', ['MCU'], 0, 'Golden Axe', 'Set 2, US, 8751 317-0112', '1989'),
    ('goldnaxe1d', 0x108, 'goldnaxe', 'goldnaxe1', ['DEC'], 0, 'Golden Axe', 'Set 1, World, decrypted FD1094 317-0110', '1989'),
    ('goldnaxe3d', 0x109, 'goldnaxe', 'goldnaxe3', ['DEC'], 0, 'Golden Axe', 'Set 3, World, decrypted FD1094 317-0120', '1989'),
    ('goldnaxeud', 0x10A, 'goldnaxe', 'goldnaxeu', ['DEC'], 0, 'Golden Axe', 'Set 5, US, decrypted FD1094 317-0122', '1989'),
    ('goldnaxejd', 0x10B, 'goldnaxe', 'goldnaxej', ['DEC'], 0, 'Golden Axe', 'Set 4, Japan, decrypted FD1094 317-0121', '1989'),
    ('aliensyn', 0x10C, None, 'aliensyn', [], 0, 'Alien Syndrome', 'Set 4, System 16B, unprotected', '1987'),
    ('alexkidd', 0x136, None, 'alexkidd', [], 0, 'Alex Kidd: The Lost Stars', 'Set 2, unprotected', '1986'),
    ('afightera', 0x137, 'afighter', 'afighter', ['DEC'], 270, 'Action Fighter', 'Unprotected', '1986'),
    ('astorm3d', 0x147, 'astorm', 'astorm3', ['DEC'], 0, 'Alien Storm', 'World, 3 players, decrypted FD1094 317-0148', '1990'),
    ('astormud', 0x148, 'astorm', 'astormu', ['DEC'], 0, 'Alien Storm', 'US, 3 players, decrypted FD1094 317-0147', '1990'),
    ('astormjd', 0x149, 'astorm', 'astormj', ['DEC'], 0, 'Alien Storm', 'Japan, 2 players, decrypted FD1094 317-0146', '1990'),
    ('aurail', 0x10D, None, 'aurail', [], 0, 'Aurail', 'Set 3, US, unprotected', '1990'),
    ('aurail1d', 0x10E, 'aurail', 'aurail1', ['DEC'], 0, 'Aurail', 'Set 2, World, decrypted FD1089B 317-0168', '1990'),
    ('aurailjd', 0x10F, 'aurail', 'aurailj', ['DEC'], 0, 'Aurail', 'Set 1, Japan, decrypted FD1089A 317-0167', '1990'),
    ('bayrouted', 0x110, 'bayroute', 'bayroute', ['DEC'], 0, 'Bay Route', 'Set 3, World, decrypted FD1094 317-0116', '1989'),
    ('bayroutejd', 0x111, 'bayroute', 'bayroutej', ['DEC'], 0, 'Bay Route', 'Set 2, Japan, decrypted FD1094 317-0115', '1989'),
    ('bodyslam', 0x138, None, 'bodyslam', ['MCU'], 0, 'Body Slam', '8751 317-0015', '1986'),
    ('dumpmtmt', 0x139, 'bodyslam', 'dumpmtmt', ['MCU'], 0, 'Dump Matsumoto', 'Japan, 8751 317-0011a', '1986'),
    ('bloxeedd', 0x14A, 'bloxeed', 'bloxeed', ['DEC'], 0, 'Bloxeed', 'Japan, decrypted FD1094 317-0139', '1989'),
    ('cltchitrd', 0x14B, 'cltchitr', 'cltchitr', ['DEC'], 0, 'Clutch Hitter', 'US, decrypted FD1094 317-0176', '1991'),
    ('cltchitrjd', 0x14C, 'cltchitr', 'cltchitrj', ['DEC'], 0, 'Clutch Hitter', 'Japan, decrypted FD1094 317-0175', '1991'),
    ('cottond', 0x112, 'cotton', 'cotton', ['DEC'], 0, 'Cotton', 'Set 4, World, decrypted FD1094 317-0181a', '1991'),
    ('cottonud', 0x113, 'cotton', 'cottonu', ['DEC'], 0, 'Cotton', 'Set 3, US, decrypted FD1094 317-0180', '1991'),
    ('cottonjd', 0x114, 'cotton', 'cottonj', ['DEC'], 0, 'Cotton', 'Set 2, Japan, Rev B, decrypted FD1094 317-0179b', '1991'),
    ('cottonjad', 0x115, 'cotton', 'cottonja', ['DEC'], 0, 'Cotton', 'Set 1, Japan, Rev A, decrypted FD1094 317-0179a', '1991'),
    ('ddcrewd', 0x14D, 'ddcrew', 'ddcrew', ['DEC'], 0, 'D. D. Crew', 'World, 3 players, decrypted FD1094 317-0190', '1991'),
    ('ddcrew2d', 0x14E, 'ddcrew', 'ddcrew2', ['DEC'], 0, 'D. D. Crew', 'World, 2 players, decrypted FD1094 317-0184', '1991'),
    ('ddcrewud', 0x14F, 'ddcrew', 'ddcrewu', ['DEC'], 0, 'D. D. Crew', 'US, 4 players, decrypted FD1094 317-0186', '1991'),
    ('ddcrew1d', 0x150, 'ddcrew', 'ddcrew1', ['DEC'], 0, 'D. D. Crew', 'World, 4 players, decrypted FD1094 317-0187', '1991'),
    ('ddcrewjd', 0x151, 'ddcrew', 'ddcrewj', ['DEC'], 0, 'D. D. Crew', 'Japan, 4 players, decrypted FD1094 317-0185', '1991'),
    ('ddcrewj2d', 0x152, 'ddcrew', 'ddcrewj2', ['DEC'], 0, 'D. D. Crew', 'Japan, 2 players, decrypted FD1094 317-0182', '1991'),
    ('dduxd', 0x116, 'ddux', 'ddux', ['DEC'], 0, 'Dynamite Dux', 'Set 3, World, decrypted FD1094 317-0096', '1988'),
    ('ddux1', 0x117, 'ddux', 'ddux1', ['MCU'], 0, 'Dynamite Dux', 'Set 1, World, 8751 317-0095', '1988'),
    ('dduxjd', 0x118, 'ddux', 'ddux', ['DEC'], 0, 'Dynamite Dux', 'Set 2, Japan, decrypted FD1094 317-0094', '1988'),
    ('desertbrd', 0x153, 'desertbr', 'desertbr', ['DEC'], 270, 'Desert Breaker', 'World, decrypted FD1094 317-0196', '1992'),
    ('desertbrjd', 0x154, 'desertbr', 'desertbrj', ['DEC'], 270, 'Desert Breaker', 'Japan, decrypted FD1094 317-0194', '1992'),
    ('eswatd', 0x119, 'eswat', 'eswat', ['DEC'], 0, 'Cyber Police ESWAT', 'Set 4, World, decrypted FD1094 317-0130', '1989'),
    ('eswatud', 0x11A, 'eswat', 'eswatu', ['DEC'], 0, 'Cyber Police ESWAT', 'Set 3, US, decrypted FD1094 317-0129', '1989'),
    ('eswatjd', 0x11B, 'eswat', 'eswatj', ['DEC'], 0, 'Cyber Police ESWAT', 'Set 2, Japan, decrypted FD1094 317-0128', '1989'),
    ('fantzone', 0x13A, None, 'fantzone', [], 0, 'Fantasy Zone', 'Rev A, unprotected', '1986'),
    ('fantzone1', 0x13B, 'fantzone', 'fantzone1', [], 0, 'Fantasy Zone', 'Unprotected', '1986'),
    ('fantzonep', 0x13C, 'fantzone', 'fantzonep', [], 0, 'Fantasy Zone', '317-5000', '1986'),
    ('fantzn2x', 0x11C, None, 'fantzn2x', [], 0, 'Fantasy Zone II - The Tears of Opa-Opa', 'System 16C version', '2008'),
    ('fantzn2xp', 0x11D, 'fantzn2x', 'fantzn2xp', [], 0, 'Fantasy Zone II - The Tears of Opa-Opa', 'System 16C version, prototype', '2008'),
    ('fpointd', 0x11E, 'fpoint', 'fpoint', ['DEC'], 0, 'Flash Point', 'Set 2, Japan, decrypted FD1094 317-0127A', '1989'),
    ('fpoint1d', 0x11F, 'fpoint', 'fpoint1', ['DEC'], 0, 'Flash Point', 'Set 1, Japan, decrypted FD1094 317-0127A', '1989'),
    ('mvpd', 0x120, 'mvp', 'mvp', ['DEC'], 0, 'MVP', 'Set 2, US, decrypted FD1094 317-0143', '1989'),
    ('mvpjd', 0x121, 'mvp', 'mvpj', ['DEC'], 0, 'MVP', 'Set 1, Japan, decrypted FD1094 317-0142', '1989'),
    ('mwalkd', 0x158, 'mwalk', 'mwalk', ['DEC', 'I8751'], 0, "Michael Jackson's Moonwalker", 'World, decrypted FD1094, 8751 317-0159', '1990'),
    ('mwalkjd', 0x159, 'mwalk', 'mwalk', ['DEC', 'I8751'], 0, "Michael Jackson's Moonwalker", 'Japan, decrypted FD1094, 8751 317-0157', '1990'),
    ('passshtd', 0x122, 'passsht', 'passsht', ['DEC'], 270, 'Passing Shot', 'World, 2 Players, decrypted FD1094 317-0080', '1988'),
    ('passshtad', 0x123, 'passsht', 'passshta', ['DEC'], 270, 'Passing Shot', 'World, 4 Players, decrypted FD1094 317-0074', '1988'),
    ('passshtjd', 0x124, 'passsht', 'passshtj', ['DEC'], 270, 'Passing Shot', 'Japan, 4 Players, decrypted FD1094 317-0070', '1988'),
    ('quartet', 0x13D, None, 'quartet', ['MCU'], 0, 'Quartet', 'Rev A, 8751 315-5194', '1986'),
    ('quarteta', 0x13E, 'quartet', 'quarteta', ['MCU'], 0, 'Quartet', '8751 315-5194', '1986'),
    ('quartet2', 0x13F, 'quartet', 'quartet2', ['MCU'], 0, 'Quartet 2', '8751 317-0010', '1986'),
    ('quartet2a', 0x140, 'quartet', 'quartet2a', [], 0, 'Quartet 2', 'Unprotected', '1986'),
    ('riotcity', 0x125, None, 'riotcity', [], 0, 'Riot City', 'Japan', '1991'),
    ('ryukyud', 0x126, 'ryukyu', 'ryukyu', ['DEC'], 0, 'RyuKyu', 'Japan, decrypted FD1094 317-5023', '1990'),
    ('shdancer', 0x155, None, 'shdancer', [], 0, 'Shadow Dancer', 'World', '1989'),
    ('shdancerj', 0x156, 'shdancer', 'shdancerj', [], 0, 'Shadow Dancer', 'Japan', '1989'),
    ('shdancer1', 0x157, 'shdancer', 'shdancer1', [], 0, 'Shadow Dancer', 'US', '1989'),
    ('shinobi', 0x141, None, 'shinobi', [], 0, 'Shinobi', 'Set 6, System 16A, unprotected', '1987'),
    ('shinobi6', 0x127, 'shinobi', 'shinobi4', ['DEC'], 0, 'Shinobi', 'Set 6, System 16B, unprotected', '1987'),
    ('shinobi2d', 0x128, 'shinobi', 'shinobi2', ['DEC'], 0, 'Shinobi', 'Set 2, System 16B, decrypted FD1094 317-0049', '1987'),
    ('shinobi1d', 0x142, 'shinobi', 'shinobi1', ['DEC'], 0, 'Shinobi', 'Set 1, System 16A, decrypted FD1094 317-0050', '1987'),
    ('sonicbomd', 0x129, 'sonicbom', 'sonicbom', ['DEC'], 270, 'Sonic Boom', 'Decrypted FD1094 317-0053', '1987'),
    ('tetrisd', 0x143, 'tetris', 'tetris', ['DEC'], 0, 'Tetris', 'Set 4, Japan, System 16A, decrypted FD1094 317-0093', '1988'),
    ('tetris3d', 0x144, 'tetris', 'tetris3', ['DEC'], 0, 'Tetris', 'Set 3, Japan, System 16A, decrypted FD1094 317-0093a', '1988'),
    ('tetris2d', 0x12A, 'tetris', 'tetris2', ['DEC'], 0, 'Tetris', 'Set 2, Japan, System 16B, decrypted FD1094 317-0092', '1988'),
    ('tetris1d', 0x12B, 'tetris', 'tetris1', ['DEC'], 0, 'Tetris', 'Set 1, Japan, System 16B, decrypted FD1094 317-0091', '1988'),
    ('timescan', 0x12C, None, 'timescan', [], 270, 'Time Scanner', 'Set 2, System 16B', '1987'),
    ('toryumon', 0x12D, None, 'toryumon', [], 0, 'Toryumon', '', '1994'),
    ('tturfu', 0x12E, 'tturf', 'tturfu', ['MCU'], 0, 'Tough Turf', 'Set 1, US, 8751 317-0099', '1989'),
    ('wb3', 0x12F, None, 'wb3', ['MCU'], 0, 'Wonder Boy III - Monster Lair', 'Set 6, World, System 16B, 8751 317-0098', '1988'),
    ('wb33d', 0x130, 'wb3', 'wb33', ['DEC'], 0, 'Wonder Boy III - Monster Lair', 'Set 3, World, System 16B, decrypted FD1094 317-0089', '1988'),
    ('wb34d', 0x131, 'wb3', 'wb34', ['DEC'], 0, 'Wonder Boy III - Monster Lair', 'Set 4, Japan, System 16B, decrypted FD1094 317-0087', '1988'),
    ('wb32d', 0x132, 'wb3', 'wb32', ['DEC'], 0, 'Wonder Boy III - Monster Lair', 'Set 2, Japan, System 16B, decrypted FD1094 317-0085', '1988'),
    ('wb31d', 0x145, 'wb3', 'wb31', ['DEC'], 0, 'Wonder Boy III - Monster Lair', 'Set 1, Japan, System 16A, decrypted FD1094 317-0084', '1988'),
    ('wb35d', 0x146, 'wb3', 'wb35', ['DEC'], 0, 'Wonder Boy III - Monster Lair', 'Set 5, Japan, System 16A, decrypted FD1089A 317-0086', '1988'),
    ('wrestwar', 0x133, None, 'wrestwar', ['MCU'], 270, 'Wrestle War', 'Set 3, World, 8751 317-0103', '1989'),
    ('wrestwar2d', 0x134, 'wrestwar', 'wrestwar2', ['DEC'], 270, 'Wrestle War', 'Set 2, World, decrypted FD1094 317-0102', '1989'),
    ('wrestwar1d', 0x135, 'wrestwar', 'wrestwar1', ['DEC'], 270, 'Wrestle War', 'Set 1, Japan, decrypted FD1094 317-0090', '1989'),
]

DECRYPTED = {
    'afightera': [('epr10318.bin', 0x8000, 0xd05b240d, 0), ('epr10315.bin', 0x8000, 0x2ea55eae, 1),
                  ('epr10319.bin', 0x8000, 0xe48c4d80, 2), ('epr10316.bin', 0x8000, 0x07522474, 3),
                  ('epr10320.bin', 0x8000, 0x5f97c2fa, 4), ('epr10317.bin', 0x8000, 0x6e00db36, 5)],
    'shinobi1d': [('bootleg_epr-11262.42', 0x10000, 0x9a54a498, 0), ('bootleg_epr-11260.27', 0x10000, 0x8f571c5f, 1)],
    'tetrisd': [('bootleg_epr-12201.rom', 0x8000, 0x0b694740, 0), ('bootleg_epr-12200.rom', 0x8000, 0x343c0670, 1)],
    'tetris3d': [('bootleg_epr-12201a.43', 0x8000, 0x1d88bd84, 0), ('bootleg_epr-12200a.26', 0x8000, 0x1ba35f78, 1)],
    'wb31d': [('bootleg_epr12084.bin', 0x10000, 0x0cfe1b00, 0), ('bootleg_epr12082.bin', 0x10000, 0x9e324162, 1)],
    'wb35d': [('bootleg_epr-12120.43', 0x10000, 0x47e62031, 0), ('bootleg_epr-12118.26', 0x10000, 0xd2f74be8, 1),
              ('bootleg_epr-12121.42', 0x10000, 0x0962098b, 2), ('bootleg_epr-12119.25', 0x10000, 0x3d631a8e, 3)],
    'altbeast5d': [('bootleg_epr-11742.a7', 0x20000, 0x62c517e1, 0), ('bootleg_epr-11741.a5', 0x20000, 0x5873f049, 1)],
    'altbeastj3d': [('bootleg_epr-11721.a7', 0x20000, 0xb9c963a0, 0), ('bootleg_epr-11720.a5', 0x20000, 0x6a1e91fc, 1)],
    'goldnaxe1d': [('bootleg_epr-12389.ic2', 0x40000, 0x0c443d5e, 0), ('bootleg_epr-12388.ic1', 0x40000, 0x841d70ed, 1)],
    'goldnaxe3d': [('bootleg_epr-12525.a7', 0x20000, 0xf8dbae51, 0), ('bootleg_epr-12524.a5', 0x20000, 0x908e4159, 1)],
    'goldnaxeud': [('bootleg_epr-12543.ic2', 0x40000, 0xe3089080, 0), ('bootleg_epr-12542.ic1', 0x40000, 0x1e84364b, 1)],
    'goldnaxejd': [('bootleg_epr-12540.a7', 0x20000, 0x601bb784, 0), ('bootleg_epr-12539.a5', 0x20000, 0xc76c0969, 1)],
    'aurail1d': [('bootleg_epr-13469.a7', 0x20000, 0x75ef3eec, 0), ('bootleg_epr-13468.a5', 0x20000, 0xe46e4f55, 1)],
    'aurailjd': [('bootleg_epr-13446.a7', 0x20000, 0x25221510, 0), ('bootleg_epr-13444.a5', 0x20000, 0x56ba5356, 1)],
    'bayrouted': [('bootleg_epr-12517.a7', 0x20000, 0x7e90b39d, 0), ('bootleg_epr-12516.a5', 0x20000, 0x34afc1fd, 1)],
    'bayroutejd': [('bootleg_epr-12457.a7', 0x20000, 0x43e9011c, 0), ('bootleg_epr-12455.a5', 0x20000, 0x8f56ae92, 1)],
    'cottond': [('bootleg_epr-13921a.a7', 0x20000, 0x92947867, 0), ('bootleg_epr-13919a.a5', 0x20000, 0x30f131fb, 1), ('bootleg_epr-13922a.a8', 0x20000, 0xf0f75329, 2), ('bootleg_epr-13920a.a6', 0x20000, 0xa3721aab, 3)],
    'cottonud': [('bootleg_cotton.a7', 0x20000, 0xf6b585ca, 0), ('bootleg_cotton.a5', 0x20000, 0x6b328522, 1), ('bootleg_cotton.a8', 0x20000, 0xf9147b71, 2), ('bootleg_cotton.a6', 0x20000, 0x10365de4, 3)],
    'cottonjd': [('bootleg_epr-13858b.a7', 0x20000, 0x739acf3b, 0), ('bootleg_epr-13856b.a5', 0x20000, 0x19597b1f, 1), ('bootleg_epr-13859b.a8', 0x20000, 0x10548c39, 2), ('bootleg_epr-13857b.a6', 0x20000, 0x6d289f3e, 3)],
    'cottonjad': [('bootleg_epr-13858a.a7', 0x20000, 0xf048fba4, 0), ('bootleg_epr-13856a.a5', 0x20000, 0x04f5bbe1, 1), ('bootleg_epr-13859a.a8', 0x20000, 0xfc259bef, 2), ('bootleg_epr-13857a.a6', 0x20000, 0xe191e939, 3)],
    'dduxd': [('bootleg_epr-11191.a7', 0x20000, 0x7721eeba, 0), ('bootleg_epr-11190.a5', 0x20000, 0x5ee350cd, 1)],
    'dduxjd': [('bootleg_epr-11914.a7', 0x20000, 0x8d52572d, 0), ('bootleg_epr-11912.a5', 0x20000, 0x811ceee9, 1)],
    'eswatd': [('bootleg_epr-12659.a2', 0x40000, 0x3157f69d, 0), ('bootleg_epr-12658.a1', 0x40000, 0x0feb544b, 1)],
    'eswatud': [('bootleg_epr-12657.a2', 0x40000, 0x85b42ecc, 0), ('bootleg_epr-12656.a1', 0x40000, 0x0509949f, 1)],
    'eswatjd': [('bootleg_epr-12615.a2', 0x40000, 0x5103480e, 0), ('bootleg_epr-12614.a1', 0x40000, 0x51f404a5, 1)],
    'fpointd': [('bootleg_epr-12599b.a4', 0x10000, 0xf5102d28, 0), ('bootleg_epr-12598b.a1', 0x10000, 0x5335558c, 1)],
    'fpoint1d': [('bootleg_epr-12591b.a7', 0x10000, 0xf778e067, 0), ('bootleg_epr-12590b.a5', 0x10000, 0xe6e2f2cc, 1)],
    'mvpd': [('bootleg_epr-13000.a2', 0x40000, 0xfa72e415, 0), ('bootleg_epr-12999.a1', 0x40000, 0x0af75927, 1)],
    'mvpjd': [('bootleg_epr-12967.a7', 0x20000, 0x7eb52b77, 0), ('bootleg_epr-12965.a5', 0x20000, 0x62c961b0, 1)],
    'passshtd': [('bootleg_epr-11871.a4', 0x10000, 0xf009c017, 0), ('bootleg_epr-11870.a1', 0x10000, 0x9cd5f12f, 1)],
    'passshtad': [('bootleg_8.a4', 0x10000, 0x6d63bf18, 0), ('bootleg_5.a1', 0x10000, 0xfd4d0419, 1)],
    'passshtjd': [('bootleg_epr-11853.a4', 0x10000, 0xaf289531, 0), ('bootleg_epr-11852.a1', 0x10000, 0xce765977, 1)],
    'ryukyud': [('bootleg_epr-13348.a7', 0x10000, 0x3a96bdcd, 0), ('bootleg_epr-13347.a5', 0x10000, 0x99fddef0, 1)],
    'shinobi6': [('epr-11361.a10', 0x08000, 0x1f47ebcb, 9)],
    'shinobi2d': [('bootleg_epr-11282.a4', 0x10000, 0xb930399d, 0), ('bootleg_epr-11280.a1', 0x10000, 0x343f4c46, 1)],
    'sonicbomd': [('bootleg_epr-11342.a4', 0x10000, 0x089158ef, 0), ('bootleg_epr-11340.a1', 0x10000, 0x253cbd27, 1)],
    'tetris2d': [('bootleg_epr-12193.a7', 0x10000, 0xe8c59f9d, 0), ('bootleg_epr-12192.a5', 0x10000, 0x8ff44f5f, 1)],
    'tetris1d': [('bootleg_epr-12163.a1', 0x08000, 0x451ea7a1, 1), ('bootleg_epr-12164.a4', 0x08000, 0x39469b3d, 0)],
    'wb33d': [('bootleg_epr-12137.a7', 0x20000, 0x18a898af, 0), ('bootleg_epr-12136.a5', 0x20000, 0xe3d21248, 1)],
    'wb34d': [('bootleg_epr-12131.a7', 0x20000, 0x64e864b1, 0), ('bootleg_epr-12128.a5', 0x20000, 0x1b0fdaec, 1)],
    'wb32d': [('bootleg_epr-12098.a1', 0x10000, 0x41a46e75, 1), ('bootleg_epr-12100.a4', 0x10000, 0x15e3117e, 0)],
    'wrestwar2d': [('bootleg_epr-12370.a7', 0x20000, 0xf4d09243, 0), ('bootleg_epr-12369.a5', 0x20000, 0xd5f5e59a, 1)],
    'wrestwar1d': [('bootleg_epr-12145.a7', 0x20000, 0x6a50d373, 0), ('bootleg_epr-12143.a5', 0x20000, 0x02e24543, 1)],
    'astorm3d': [('bootleg_epr-13165.a6', 0x40000, 0x2a0dbff5, 0), ('bootleg_epr-13164.a5', 0x40000, 0xf981a183, 1)],
    'astormud': [('bootleg_epr-13095.a6', 0x40000, 0xa29b1eea, 0), ('bootleg_epr-13094.a5', 0x40000, 0x81f4c6b6, 1)],
    'astormjd': [('bootleg_epr-13085.a6', 0x40000, 0xc0d7f3c2, 0), ('bootleg_epr-13084.a5', 0x40000, 0x006635f0, 1)],
    'bloxeedd': [('bootleg_epr-12911.a6', 0x20000, 0x2d634453, 0), ('bootleg_epr-12910.a5', 0x20000, 0xe6d2e9cc, 1)],
    'cltchitrd': [('bootleg_epr-13794.a4', 0x40000, 0xb15de2c5, 0), ('bootleg_epr-13795.a6', 0x40000, 0x8fc7e524, 1)],
    'cltchitrjd': [('bootleg_epr-13783.a4', 0x40000, 0xdafd48af, 0), ('bootleg_epr-13796.a6', 0x40000, 0x219aae33, 1)],
    'ddcrewd': [('bootleg_epr-14160.a4', 0x40000, 0x22a6c8e3, 0), ('bootleg_epr-14161.a6', 0x40000, 0xd9eaba00, 1)],
    'ddcrew2d': [('bootleg_epr-14148.a4', 0x40000, 0xf3ddb3b9, 0), ('bootleg_epr-14149.a6', 0x40000, 0x98a83ee1, 1)],
    'ddcrewud': [('bootleg_epr-14152.a4', 0x40000, 0x41b782d0, 0), ('bootleg_epr-14153.a6', 0x40000, 0x48070486, 1)],
    'ddcrew1d': [('bootleg_epr-14154.a4', 0x40000, 0x95749c77, 0), ('bootleg_epr-14155.a6', 0x40000, 0xbef3c932, 1)],
    'ddcrewjd': [('bootleg_epr-14150.a4', 0x40000, 0x1f267de5, 0), ('bootleg_epr-14151.a6', 0x40000, 0x35074062, 1)],
    'ddcrewj2d': [('bootleg_epr-14138.a4', 0x40000, 0x1a586bb2, 0), ('bootleg_epr-14140.a6', 0x40000, 0x43e030ae, 1)],
    'desertbrd': [('bootleg_epr-14802.a4', 0x80000, 0xaf74af1c, 0), ('bootleg_epr-14902.a6', 0x80000, 0xc883404b, 1)],
    'mwalkd': [('bootleg_epr-13235.a6', 0x40000, 0x9973f6c3, 0), ('bootleg_epr-13234.a5', 0x40000, 0xef5098e9, 1)],
    'mwalkjd': [('bootleg_epr-13227.a6', 0x40000, 0xd8e00521, 0), ('bootleg_epr-13226.a5', 0x40000, 0xcb0ba822, 1)],
    'desertbrjd': [('bootleg_epr-14792.a4', 0x80000, 0xfd8ed26d, 0), ('bootleg_epr-14794.a6', 0x80000, 0x399f167d, 1)],
}

# files of a MAME set that are another version of a chip than the one the FB Alpha 2012 driver
# lists (same ROM number, same size): the MAME file is what the set holds
OTHER_DUMPS = {
    'shdancer': [('epr-12987.a4', 0x20000, 0xd1c020cc, 13)],   # sound program of the World set
}

# button names, by family; other games show "Button 1".."Button n"
LABELS = {
    "altbeast": ["Punch", "Kick", "Jump"],
    "goldnaxe": ["Magic", "Attack", "Jump"],
    "sonicbom": ["Shot", "Bomb"],
    "timescan": ["Left flipper", "Right flipper"],
}

SYS16B = dict(m68k_hz=10000000, m68k_cycles_frame=10000000 // 60, z80_hz=5000000,
              pixel_hz=6293700, htotal=400, vtotal=262, vis_w=320, vis_h=224)
TIMINGS = {"SYS16B": SYS16B, "SYS16A": dict(SYS16B, z80_hz=4000000), "SYS18": dict(SYS16B, z80_hz=8000000)}

BRF_NODUMP = 0x10000000


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def c_int(s):
    s = s.strip()
    return int(s, 16) if s.lower().startswith("0x") else int(s)


def array_body(text, decl):
    m = re.search(re.escape(decl) + r"\s*\[\s*\]\s*=\s*\{", text)
    if not m:
        sys.exit("ERROR: %s not found in the driver file" % decl)
    i, depth = m.end(), 1
    while depth:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
    return text[m.end():i - 1]


def driver_entry(text, setname):
    """The BurnDriver of FB Alpha set "setname": C name, year, ROM list, DIP list, input list."""
    for m in re.finditer(r"struct BurnDriver\w? (BurnDrv\w+)\s*=\s*\{(.*?)\};", text, flags=re.S):
        fields = [f.strip() for f in m.group(2).replace("\n", " ").split(",")]
        if fields[0] != '"%s"' % setname:
            continue
        year = fields[4].strip('"')
        rominfo = [f for f in fields if f.endswith("RomInfo")][0][:-len("RomInfo")]
        dipinfo = [f for f in fields if f.endswith("DIPInfo")]
        inputinfo = [f for f in fields if f.endswith("InputInfo")][0][:-len("InputInfo")]
        hardware = [f for f in fields if "HARDWARE_" in f][0]
        return dict(cname=m.group(1), year=year, rominfo=rominfo, hardware=hardware,
                    dipinfo=dipinfo[0][:-len("DIPInfo")] if dipinfo else None, inputinfo=inputinfo)
    return None


def roms_of(text, name):
    """Every entry of the ROM list: (name, size, crc, SYS16 type or None, nodump)."""
    body = array_body(text, "static struct BurnRomInfo %sRomDesc" % name)
    out = []
    for m in re.finditer(r'\{\s*"([^"]*)"\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*([^}]*)\}', body):
        fname, size, crc, flags = m.group(1), c_int(m.group(2)), c_int(m.group(3)), m.group(4)
        t = re.search(r"SYS16_ROM_(\w+)", flags)
        out.append((fname, size, crc, t.group(1) if t else None, "BRF_NODUMP" in flags))
    return out


def buttons_of(text, name):
    body = array_body(text, "static struct BurnInputInfo %sInputList" % name)
    names = re.findall(r'\{\s*"[^"]*"\s*,\s*BIT_\w+\s*,\s*[^,]+,\s*"([^"]*)"', body)
    n = len([x for x in names if re.match(r"p1 fire \d$", x)])
    if n < 1 or n > 6:
        sys.exit("ERROR: input list %s: %d buttons" % (name, n))
    return n


def coinage(text, macro, dipval):
    """The SYSTEMxx_COINAGE macro of the driver file: its continued lines, for one DIP bank."""
    lines = text[text.index("#define %s(dipval)" % macro):].split("\n")
    body = []
    for line in lines[1:]:
        body.append(line.rstrip().rstrip("\\"))
        if not line.rstrip().endswith("\\"):
            break
    return "\n".join(body).replace("dipval", dipval)


def dips_of(text, name):
    if name is None:
        return [0xFF, 0xFF, 0xFF], []
    body = array_body(text, "static struct BurnDIPInfo %sDIPList" % name)
    body = re.sub(r"(SYSTEM(?:16[AB]|18)_COINAGE)\((\w+)\)", lambda m: coinage(text, m.group(1), m.group(2)), body)
    entries = []
    for m in re.finditer(r'\{\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*("([^"]*)"|NULL)\s*\}', body):
        entries.append((c_int(m.group(1)), c_int(m.group(2)), c_int(m.group(3)), c_int(m.group(4)), m.group(6)))
    defaults = [(e[0], e[3]) for e in entries if e[1] == 0xFF]
    first = min(d[0] for d in defaults)
    dip_default = [0xFF, 0xFF, 0xFF]
    for idx, val in defaults:
        if idx - first > 2:
            sys.exit("ERROR: DIP list %s: more than 3 switch banks" % name)
        dip_default[idx - first] = val
    switches, cur = [], None
    for e in entries:
        if e[1] == 0xFE:
            cur = {"name": e[4], "n": e[3], "choices": []}
            switches.append(cur)
        elif e[1] == 0x01:
            cur["bank"] = e[0] - first
            cur["mask"] = e[2]
            cur["choices"].append((e[3], e[4]))
    for s in switches:
        if len(s["choices"]) != s["n"]:
            sys.exit("ERROR: DIP %s of %s: %d choices, %d announced" % (s["name"], name, len(s["choices"]), s["n"]))
    return dip_default, switches


def cstr(s):
    return '"%s"' % s.replace("\\", "\\\\").replace('"', '\\"')


def ident(setname):
    return re.sub(r"\W", "_", setname)


def set_files(text, setname, engine, flags, drv):
    """The files of a set: (name, size, crc, ROM number) in ROM number order."""
    files = []
    for idx, (fname, size, crc, t, nodump) in enumerate(roms_of(text, drv["rominfo"])):
        if t is None or t == "KEY" or nodump or crc == 0:
            continue                                   # not loaded, the key, or not dumped
        files.append([fname, size, crc, idx])
    if "DEC" in flags:
        reps = DECRYPTED.get(setname)
        if not reps:
            sys.exit("ERROR: %s is a decrypted copy but has no DECRYPTED entry" % setname)
        for fname, size, crc, idx in reps:
            hit = [f for f in files if f[3] == idx]
            if len(hit) != 1:
                sys.exit("ERROR: %s: ROM number %d of %s is not a loaded file" % (setname, idx, engine))
            hit[0][:3] = [fname, size, crc]
    elif setname in DECRYPTED:
        sys.exit("ERROR: %s has DECRYPTED files but no DEC flag" % setname)
    for fname, size, crc, idx in OTHER_DUMPS.get(setname, []):
        hit = [f for f in files if f[3] == idx]
        if len(hit) != 1 or hit[0][1] != size:
            sys.exit("ERROR: %s: ROM number %d of %s is not a loaded file of that size" % (setname, idx, engine))
        hit[0][:3] = [fname, size, crc]
    if setname == engine and "DEC" in flags:
        sys.exit("ERROR: %s: a decrypted copy runs the driver of another set" % setname)
    if "DEC" not in flags and re.search(r"FD1089|FD1094|MC8123", drv["hardware"]):
        sys.exit("ERROR: %s: the driver %s decrypts; only its decrypted copies are supported" % (setname, engine))
    return files


def find_driver(texts, engine):
    """(board, driver text, BurnDriver entry) of FB Alpha set "engine" in one of the driver files."""
    for board, text in texts:
        drv = driver_entry(text, engine)
        if drv:
            return board, text, drv
    sys.exit("ERROR: no FB Alpha driver for set %s" % engine)


def generate():
    texts = [(board, strip_comments(path.read_text(encoding="latin-1"))) for board, path in DRIVERS]
    head = ["/*",
            " * zzc_catalog.c - ZZSystem16 game catalog (see zzc_catalog.h). Compiled into the Core1 blob, the",
            " * launcher and the GUI. ASCII only, C89.",
            " *",
            " * Generated by tools/sys16_catalog_gen.py from the FB Alpha 2012 drivers arm/fba/sega/d_sys16b.cpp,",
            " * d_sys16a.cpp and d_sys18.cpp (ROM lists, DIP lists, driver entries) and the set table of the",
            " * generator. Do not edit by hand: change the generator and run it again.",
            " */",
            '#include "zzc_catalog.h"', ""]
    body, table, engines, ids, sets = [], [], [], set(), set()
    families = {}
    for setname, gid, parent, engine, flags, rot, title, region, year in GAMES:
        if gid in ids or setname in sets:
            sys.exit("ERROR: id 0x%X or set %s used twice" % (gid, setname))
        ids.add(gid); sets.add(setname)
        fam = parent or setname
        if fam in families and families[fam] != len(families) - 1 and list(families)[-1] != fam:
            sys.exit("ERROR: the sets of family %s are not together" % fam)
        families.setdefault(fam, len(families))
        board, text, drv = find_driver(texts, engine)
        if engine not in engines:
            engines.append(engine)
        files = set_files(text, setname, engine, flags, drv)
        dip_default, switches = dips_of(text, drv["dipinfo"])
        nbut = buttons_of(text, drv["inputinfo"])
        cid = ident(setname)
        body.append("/* %s - %s (%s), FB Alpha driver \"%s\" */" % (title, region or "-", year, engine))
        body.append("static const zzc_rom_t %s_roms[] = {" % cid)
        base, lines = 0, []
        for fname, size, crc, idx in files:
            lines.append("    { %-24s 0x%06XUL, 0x%08xUL, ZZC_RK_FBA, %2d, { 0, 0 }, 0x%07XUL }" %
                         (cstr(fname) + ",", size, crc, idx, base))
            base += (size + 3) & ~3
        body.append(",\n".join(lines))
        body.append("};")
        diff = -1
        for k, s in enumerate(switches):
            body.append("static const zzc_dip_choice_t %s_dip%d[] = {" % (cid, k))
            body.append(",\n".join("    { 0x%02X, %s }" % (v, cstr(l)) for v, l in s["choices"]))
            body.append("};")
            if s["name"].lower() == "difficulty" and diff < 0:
                diff = k
        body.append("static const zzc_dip_t %s_dips[] = {" % cid)
        body.append(",\n".join("    { %s, %d, 0x%02X, %d, %s_dip%d }" % (cstr(s["name"]), s["bank"], s["mask"],
                                                                         len(s["choices"]), cid, k)
                               for k, s in enumerate(switches)))
        body.append("};")
        body.append("")
        labels = LABELS.get(fam) or ["Button %d" % (k + 1) for k in range(nbut)]
        if len(labels) != nbut:
            sys.exit("ERROR: %s: %d button names for %d buttons" % (setname, len(labels), nbut))
        labels = labels + [""] * (6 - nbut)
        quirks = []
        if "MCU" in flags: quirks.append("ZZC_Q_MCU_SIM")
        if "I8751" in flags: quirks.append("ZZC_Q_I8751")
        if "DEC" in flags: quirks.append("ZZC_Q_DECRYPTED")
        t = TIMINGS[board]
        table.append("\n".join([
            "    {",
            "        0x%08XUL, %s, %s, %s, %s, \"Sega\", %s," % (gid, cstr(setname), cstr(parent) if parent else "0",
                                                           cstr(title), cstr(year), cstr(region)),
            "        %s, ZZC_BOARD_%s, %s," % (cstr(engine), board, " | ".join(quirks) or "0"),
            "        %dUL, %dUL, %dUL," % (t["m68k_hz"], t["m68k_cycles_frame"], t["z80_hz"]),
            "        %dUL, %d, %d, %d, %d, ZZC_ROT_%d," % (t["pixel_hz"], t["htotal"], t["vtotal"], t["vis_w"], t["vis_h"], rot),
            "        2, %d, %d, { %s }," % (nbut, nbut, ", ".join(cstr(l) for l in labels)),
            "        0x%07XUL," % base,
            "        { 0x%02X, 0x%02X, 0x%02X }, %d," % (dip_default[0], dip_default[1], dip_default[2], diff),
            "        (zzc_cat_u8)(sizeof(%s_dips) / sizeof(%s_dips[0])), %s_dips," % (cid, cid, cid),
            "        (zzc_cat_u8)(sizeof(%s_roms) / sizeof(%s_roms[0])), %s_roms" % (cid, cid, cid),
            "    }"]))
    tail = TAIL
    catalog = "\n".join(head + body) + "const zzc_game_t zzc_catalog[] = {\n" + ",\n".join(table) + "\n};\n" + tail
    drv_c = {e: find_driver(texts, e)[2]["cname"] for e in engines}
    tab = ["/*",
           " * zzs_driver_table.h - the FB Alpha 2012 drivers the catalog names (zzs_burnlib.cpp includes it once).",
           " * Generated by tools/sys16_catalog_gen.py. Do not edit by hand.",
           " */"]
    tab += ["extern struct BurnDriver %s;" % drv_c[e] for e in engines]
    tab += ["", "static struct BurnDriver *const g_drivers[] = {"]
    tab += ["\t&%s," % drv_c[e] for e in engines]
    tab += ["};", ""]
    return catalog, "\n".join(tab)


TAIL = r"""
const int zzc_catalog_count = (int)(sizeof(zzc_catalog) / sizeof(zzc_catalog[0]));

const zzc_game_t *zzc_game_by_id(zzc_cat_u32 id)
{
    int i;
    for (i = 0; i < zzc_catalog_count; i++)
        if (zzc_catalog[i].id == id)
            return &zzc_catalog[i];
    return 0;
}

static int cat_streq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

const zzc_game_t *zzc_game_by_set(const char *set)
{
    int i;
    for (i = 0; i < zzc_catalog_count; i++)
        if (cat_streq(zzc_catalog[i].set, set))
            return &zzc_catalog[i];
    return 0;
}

/* small bitwise CRC32: the catalog is hashed once per run */
static zzc_cat_u32 fp_byte(zzc_cat_u32 c, zzc_cat_u32 b)
{
    int k;
    c ^= (b & 0xFFUL);
    for (k = 0; k < 8; k++)
        c = (c & 1UL) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
    return c;
}

static zzc_cat_u32 fp_u32(zzc_cat_u32 c, zzc_cat_u32 v)
{
    c = fp_byte(c, v >> 24); c = fp_byte(c, v >> 16);
    c = fp_byte(c, v >> 8);  return fp_byte(c, v);
}

zzc_cat_u32 zzc_game_fingerprint(const zzc_game_t *g)
{
    zzc_cat_u32 c = 0xFFFFFFFFUL;
    const char *s;
    int i;
    c = fp_u32(c, g->id);
    for (s = g->engine; *s; s++) c = fp_byte(c, (zzc_cat_u32)(unsigned char)*s);
    c = fp_u32(c, g->board);
    c = fp_u32(c, g->quirks);
    c = fp_u32(c, g->m68k_hz); c = fp_u32(c, g->m68k_cycles_frame); c = fp_u32(c, g->z80_hz);
    c = fp_u32(c, g->pixel_hz);
    c = fp_u32(c, ((zzc_cat_u32)g->htotal << 16) | g->vtotal);
    c = fp_u32(c, ((zzc_cat_u32)g->vis_w << 16) | g->vis_h);
    c = fp_u32(c, g->rotation);
    c = fp_u32(c, ((zzc_cat_u32)g->players << 16) | ((zzc_cat_u32)g->buttons << 8) | g->buttons_wired);
    c = fp_u32(c, g->store_size);
    c = fp_u32(c, ((zzc_cat_u32)g->dip_default[0] << 16) | ((zzc_cat_u32)g->dip_default[1] << 8) |
                  g->dip_default[2]);
    c = fp_u32(c, g->nroms);
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        c = fp_u32(c, r->size); c = fp_u32(c, r->crc);
        c = fp_u32(c, ((zzc_cat_u32)r->kind << 8) | r->fba_index);
        c = fp_u32(c, r->base);
    }
    return c ^ 0xFFFFFFFFUL;
}

zzc_cat_u32 zzc_game_rom_bytes(const zzc_game_t *g)
{
    zzc_cat_u32 n = 0;
    int i;
    for (i = 0; i < g->nroms; i++)
        n += g->roms[i].size;
    return n;
}
"""


def main():
    catalog, table = generate()
    if "--check" in sys.argv:
        if OUT.read_text(encoding="ascii") != catalog:
            sys.exit("ERROR: arm/zzc_catalog.c is not what tools/sys16_catalog_gen.py generates")
        if OUT_TABLE.read_text(encoding="ascii") != table:
            sys.exit("ERROR: arm/zzs_driver_table.h is not what tools/sys16_catalog_gen.py generates")
        print("  catalog up to date")
        return
    OUT.write_text(catalog, encoding="ascii", newline="\n")
    OUT_TABLE.write_text(table, encoding="ascii", newline="\n")
    print("  wrote %s and %s" % (OUT.relative_to(ROOT), OUT_TABLE.relative_to(ROOT)))


if __name__ == "__main__":
    main()
