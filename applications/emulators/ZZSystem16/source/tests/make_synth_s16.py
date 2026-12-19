#!/usr/bin/env python3
"""
make_synth_s16.py - builds SYNTHETIC ROM sets for the catalog entries "altbeast" (System 16B) and
"alexkidd" (System 16A), for tests only.

No Sega data: the 68000 programs are tests/synth16/prog.c and prog16a.c, the Z80 and N7751
programs are assembled below, the tile ROMs give an empty tile 0 and solid tiles (pen 7)
everywhere else, the sprite and UPD7759 ROMs are blank, the N7751 data ROMs hold one level. The
files have the names and sizes of the catalog; the host test runs with the CRC check off and
matches them on the hint, as tests/host/harness16.c does.

usage: make_synth_s16.py <prog.bin> <output directory> [<prog16a.bin>]
       (the 16A set goes to <output directory>/alexkidd)
ASCII only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Z80: IM 1, programs one YM2151 tone (channel 0, connection 7, carrier C2 only), starts the
# uPD7759 in slave mode, then waits.
# IRQ (sound command): reads the latch at port 0x40, stores it at F800, counts at F801.
# NMI (uPD7759 DRQ): writes the next ADPCM byte to port 0x80 and counts the bytes at F802 (16 bits).
# The byte stream: FF (last sample number), 4 bytes of address and dummies, then for ever a block
# "0x93" (n nibbles, 20 clocks x 4 per nibble = 8000 nibbles/s at 640 kHz), count FF (256
# nibbles), 128 data bytes. Fed in time, the chip asks for 4000 x 130 / 128 = 4062.5 bytes/s.
YM_INIT = [(0x20, 0xC7), (0x28, 0x4A), (0x30, 0x00), (0x58, 0x01), (0x60, 0x7F), (0x68, 0x7F),
           (0x70, 0x7F), (0x78, 0x08), (0x98, 0x1F), (0xB8, 0x00), (0xD8, 0x00), (0xF8, 0x0F),
           (0x08, 0x78)]
UPD_BLOCK_HEADER = 0x80 | (20 - 1)
UPD_BYTES_PER_SECOND = 640000.0 / (4 * 20) / 2 * 130 / 128
YM_TABLE = 0x0100
UPD_START = 0x0200
UPD_LOOP = UPD_START + 5
UPD_END = UPD_LOOP + 130


def z80_program():
    rom = bytearray(b"\xFF" * 0x8000)
    lo, hi = UPD_START & 0xFF, UPD_START >> 8
    code = bytes([
        0xF3,                    # DI
        0x31, 0x00, 0x00,        # LD SP,0000h
        0xED, 0x56,              # IM 1
        0x21, YM_TABLE & 0xFF, YM_TABLE >> 8,   # LD HL,table
        0x06, len(YM_INIT),      # LD B,n
        0x7E,                    # loop: LD A,(HL)
        0xD3, 0x00,              # OUT (00h),A   register
        0x23,                    # INC HL
        0x7E,                    # LD A,(HL)
        0xD3, 0x01,              # OUT (01h),A   value
        0x23,                    # INC HL
        0x10, 0xF6,              # DJNZ loop
        0x21, lo, hi,            # LD HL,UPD_START
        0x22, 0x04, 0xF8,        # LD (F804h),HL  stream pointer
        0x3E, 0x40,              # LD A,40h       reset high, start low
        0xD3, 0x40,              # OUT (40h),A
        0x3E, 0xC0,              # LD A,C0h       start: rising edge
        0xD3, 0x40,              # OUT (40h),A
        0xFB,                    # EI
        0x18, 0xFE,              # JR $
    ])
    rom[0:len(code)] = code
    irq = bytes([
        0xF5,                    # 0038 PUSH AF
        0xDB, 0x40,              # 0039 IN A,(40h)   sound command, releases the interrupt
        0x32, 0x00, 0xF8,        # 003B LD (F800h),A
        0x3A, 0x01, 0xF8,        # 003E LD A,(F801h)
        0x3C,                    # 0041 INC A
        0x32, 0x01, 0xF8,        # 0042 LD (F801h),A
        0xF1,                    # 0045 POP AF
        0xFB,                    # 0046 EI
        0xED, 0x4D,              # 0047 RETI
    ])
    rom[0x38:0x38 + len(irq)] = irq
    nmi = bytes([
        0xF5,                    # 0066 PUSH AF
        0xE5,                    # 0067 PUSH HL
        0x2A, 0x04, 0xF8,        # 0068 LD HL,(F804h)
        0x7E,                    # 006B LD A,(HL)
        0xD3, 0x80,              # 006C OUT (80h),A   next byte for the uPD7759
        0x23,                    # 006E INC HL
        0x7D,                    # 006F LD A,L
        0xFE, UPD_END & 0xFF,    # 0070 CP low(UPD_END)
        0x20, 0x03,              # 0072 JR NZ,0077h
        0x21, UPD_LOOP & 0xFF, UPD_LOOP >> 8,   # 0074 LD HL,UPD_LOOP
        0x22, 0x04, 0xF8,        # 0077 LD (F804h),HL
        0x2A, 0x02, 0xF8,        # 007A LD HL,(F802h)
        0x23,                    # 007D INC HL
        0x22, 0x02, 0xF8,        # 007E LD (F802h),HL
        0xE1,                    # 0081 POP HL
        0xF1,                    # 0082 POP AF
        0xED, 0x45,              # 0083 RETN
    ])
    rom[0x66:0x66 + len(nmi)] = nmi
    table = bytes(b for pair in YM_INIT for b in pair)
    rom[YM_TABLE:YM_TABLE + len(table)] = table
    stream = bytes([0xFF, 0x00, 0x00, 0x00, 0x00, UPD_BLOCK_HEADER, 0xFF]) + bytes([0x19]) * 128
    rom[UPD_START:UPD_START + len(stream)] = stream
    assert UPD_START + len(stream) == UPD_END and (UPD_LOOP >> 8) == (UPD_END >> 8)
    return bytes(rom)


# System 16A sound board.
# Z80: IM 1, writes YM2151 register 1B = C0h (CT1 and CT2 high: the N7751 out of reset, its
# interrupt released, through the driver's port handler), then waits. NMI (8255 port C bit 7 low):
# reads the command at port C0h (which also releases port C), stores it at F800, counts at F801.
# N7751: reads the data ROM through the bus port, writes it to the DAC (port 1), waits, writes 0,
# waits, and again: a square wave of the data byte's level.
N7751_LEVEL = 0xC0


def z80_program_16a():
    rom = bytearray(b"\xFF" * 0x8000)
    code = bytes([
        0xF3,                    # DI
        0x31, 0x00, 0x00,        # LD SP,0000h
        0xED, 0x56,              # IM 1
        0x3E, 0x1B,              # LD A,1Bh
        0xD3, 0x00,              # OUT (00h),A   YM2151 register
        0x3E, 0xC0,              # LD A,C0h
        0xD3, 0x01,              # OUT (01h),A   CT1 = CT2 = 1
        0x18, 0xFE,              # JR $
    ])
    rom[0:len(code)] = code
    nmi = bytes([
        0xF5,                    # 0066 PUSH AF
        0xDB, 0xC0,              # 0067 IN A,(C0h)
        0x32, 0x00, 0xF8,        # 0069 LD (F800h),A
        0x3A, 0x01, 0xF8,        # 006C LD A,(F801h)
        0x3C,                    # 006F INC A
        0x32, 0x01, 0xF8,        # 0070 LD (F801h),A
        0xF1,                    # 0073 POP AF
        0xED, 0x45,              # 0074 RETN
    ])
    rom[0x66:0x66 + len(nmi)] = nmi
    return bytes(rom)


def n7751_program():
    rom = bytearray(0x400)
    code = bytes([
        0x08,                    # 000 INS A,BUS     data ROM byte
        0x39,                    # 001 OUTL P1,A     DAC
        0xBA, 0x40,              # 002 MOV R2,#40h
        0xEA, 0x04,              # 004 DJNZ R2,004
        0x23, 0x00,              # 006 MOV A,#00h
        0x39,                    # 008 OUTL P1,A
        0xBB, 0x40,              # 009 MOV R3,#40h
        0xEB, 0x0B,              # 00B DJNZ R3,00B
        0x04, 0x00,              # 00D JMP 000
    ])
    rom[0:len(code)] = code
    return bytes(rom)


def catalog_files(setname):
    """(name, size, FB Alpha ROM number) of a catalog entry, from arm/zzc_catalog.c."""
    text = (ROOT / "arm/zzc_catalog.c").read_text(encoding="ascii")
    m = re.search(r"static const zzc_rom_t %s_roms\[\] = \{(.*?)\};" % setname, text, flags=re.S)
    return [(n, int(sz, 16), int(ix)) for n, sz, ix in
            re.findall(r'\{ "([^"]+)",\s+0x([0-9A-F]+)UL, 0x[0-9a-f]+UL, ZZC_RK_FBA,\s+(\d+),', m.group(1))]


def rom_types(rominfo):
    """SYS16 type of each ROM number of an FB Alpha 16A ROM list."""
    text = (ROOT / "arm/fba/sega/d_sys16a.cpp").read_text(encoding="latin-1")
    m = re.search(r"static struct BurnRomInfo %sRomDesc\[\] = \{(.*?)\};" % rominfo, text, flags=re.S)
    out = []
    for entry in re.findall(r"\{\s*\"[^\"]*\"\s*,[^}]*\}", m.group(1)):
        t = re.search(r"SYS16_ROM_(\w+)", entry)
        out.append(t.group(1) if t else None)
    return out


def synth_16a(prog, out):
    out.mkdir(parents=True, exist_ok=True)
    types = rom_types("Alexkidd")
    if len(prog) > 0x40000:
        sys.exit("16A program too large")
    prog = prog + b"\xFF" * (0x40000 - len(prog))
    progs = [f for f in catalog_files("alexkidd") if types[f[2]] == "PROG"]
    tiles_seen = 0
    for name, size, idx in catalog_files("alexkidd"):
        t = types[idx]
        if t == "PROG":
            pair = idx // 2                                   # ROM numbers 2n, 2n+1: even, odd bytes
            chunk = prog[pair * 2 * size:(pair + 1) * 2 * size]
            data = chunk[(idx & 1)::2]
        elif t == "TILES":
            tile = bytearray(b"\xFF" * size)
            tile[0:8] = b"\x00" * 8
            data = bytes(tile)
            tiles_seen += 1
        elif t == "Z80PROG":
            data = z80_program_16a()[:size]
        elif t == "7751PROG":
            data = n7751_program()[:size]
        elif t == "7751DATA":
            data = bytes([N7751_LEVEL]) * size
        else:
            data = b"\x00" * size
        (out / name).write_bytes(data)
    if len(progs) < 2 or tiles_seen != 3:
        sys.exit("alexkidd: unexpected ROM list")
    print("synthetic alexkidd set: %d files in %s" % (len(catalog_files("alexkidd")), out))


# ---- System 18 sound board (synthetic "shdancer" set) --------------------------------------------
# Z80 at 8 MHz, YM3438 #0 at ports 80h-83h, RF5C68 registers at C000h-C00Fh and its wave RAM window
# at D000h-DFFFh, work RAM E000h-FFFFh.
#   1. timer A of the YM3438 with NA = 524: (1024 - 524) x 144 / 8 MHz = 9 ms; the program polls its
#      flag, counts the overflows at F000h (16 bits) and restarts it;
#   2. channel 1 of the YM3438: algorithm 7, one operator audible (MUL 1), F-number 1038, block 4:
#      1038 x 8 MHz / 144 x 2^3 / 2^20 = 439.98 Hz;
#   3. after 160 overflows (1.44 s): key off, then RF5C68 channel 0 plays 16 samples of +40h and 16
#      of -40h in a loop, step 1.0 (10 MHz / 384 = 26041.7 samples per second); F002h = 1 from
#      then on.
S18_TIMER_NA = 524
S18_SWITCH = 160
S18_LOUD = 250


def z80_program_18():
    code = bytearray()

    def ym(reg, val):
        code.extend([0x3E, reg, 0xD3, 0x80, 0x3E, val, 0xD3, 0x81])      # LD A,r OUT (80h),A LD A,v OUT (81h),A

    def pcm(reg, val):
        code.extend([0x3E, val, 0x32, reg & 0xFF, 0xC0])                  # LD A,v  LD (C0rrh),A

    code.extend([0xF3, 0x31, 0xF0, 0xFF, 0xED, 0x56])                     # DI  LD SP,FFF0h  IM 1
    code.extend([0x21, 0x00, 0x00, 0x22, 0x00, 0xF0, 0xAF, 0x32, 0x02, 0xF0])  # (F000h)=0 (F002h)=0
    ym(0x22, 0x00); ym(0x27, 0x00); ym(0x28, 0x00)
    for slot, tl in ((0x0, 0x7F), (0x4, 0x7F), (0x8, 0x7F), (0xC, 0x00)):
        ym(0x30 + slot, 0x01); ym(0x40 + slot, tl); ym(0x50 + slot, 0x1F); ym(0x60 + slot, 0x00)
        ym(0x70 + slot, 0x00); ym(0x80 + slot, 0x0F); ym(0x90 + slot, 0x00)
    ym(0xB0, 0x07); ym(0xB4, 0xC0)
    ym(0xA4, (4 << 3) | (1038 >> 8)); ym(0xA0, 1038 & 0xFF)
    ym(0x28, 0xF0)
    ym(0x24, S18_TIMER_NA >> 2); ym(0x25, S18_TIMER_NA & 3); ym(0x27, 0x15)
    loop = len(code)
    code.extend([0xDB, 0x80, 0xE6, 0x01])                                 # IN A,(80h)  AND 01h
    code.extend([0x28, (loop - (len(code) + 2)) & 0xFF])                  # JR Z,loop
    ym(0x27, 0x15)                                                        # restart, clear the flag
    code.extend([0x2A, 0x00, 0xF0, 0x23, 0x22, 0x00, 0xF0])               # LD HL,(F000h) INC HL LD (F000h),HL
    code.extend([0x7C, 0xB7, 0xC2, 0x00, 0x00])                           # LD A,H  OR A  JP NZ,back
    jp_h = len(code) - 2
    code.extend([0x7D, 0xFE, S18_SWITCH, 0xC2, 0x00, 0x00])               # LD A,L  CP n  JP NZ,loud
    jp_l = len(code) - 2
    ym(0x28, 0x00)                                                        # key off
    pcm(0x07, 0x80)                                                       # on, write bank 0
    for i in range(32):
        code.extend([0x3E, 0xC0 if i < 16 else 0x40, 0x32, i, 0xD0])      # LD A,s  LD (D0iih),A
    code.extend([0x3E, 0xFF, 0x32, 32, 0xD0])                             # loop marker
    pcm(0x07, 0xC0)                                                       # on, select channel 0
    for reg, val in ((0x00, 0xFF), (0x01, 0xFF), (0x02, 0x00), (0x03, 0x08), (0x04, 0x00), (0x05, 0x00), (0x06, 0x00)):
        pcm(reg, val)
    pcm(0x08, 0xFE)                                                       # channel 0 on
    code.extend([0x3E, 0x01, 0x32, 0x02, 0xF0])                           # (F002h)=1
    code.extend([0xC3, 0x00, 0x00])                                       # JP back
    jp_b = len(code) - 2
    # loud phase (count S18_LOUD): the YM3438 tone again, and RF5C68 channels 1..3 on a held
    # sample of +126 at full level: 3 x 15061 + channel 0 saturates the RF5C68 (32704), and the
    # YM3438 tone is added on top of it
    loud = len(code)
    code.extend([0xFE, S18_LOUD, 0xC2, 0x00, 0x00])                       # CP n  JP NZ,back
    jp_n = len(code) - 2
    ym(0x28, 0xF0)                                                        # key on again
    pcm(0x07, 0x80)                                                       # on, write bank 0
    for i in range(16):
        code.extend([0x3E, 0xFE, 0x32, i, 0xD1])                          # LD A,FEh  LD (D1iih),A
    code.extend([0x3E, 0xFF, 0x32, 16, 0xD1])                             # loop marker
    for ch in (1, 2, 3):
        pcm(0x07, 0xC0 | ch)
        for reg, val in ((0x00, 0xFF), (0x01, 0xFF), (0x02, 0x00), (0x03, 0x08), (0x04, 0x00), (0x05, 0x01), (0x06, 0x01)):
            pcm(reg, val)
    pcm(0x08, 0xF0)                                                       # channels 0..3 on
    code.extend([0x3E, 0x02, 0x32, 0x02, 0xF0])                           # (F002h)=2
    back = len(code)
    code.extend([0xC3, loop & 0xFF, loop >> 8])                           # JP loop
    code[jp_h:jp_h + 2] = bytes([back & 0xFF, back >> 8])
    code[jp_l:jp_l + 2] = bytes([loud & 0xFF, loud >> 8])
    code[jp_b:jp_b + 2] = bytes([back & 0xFF, back >> 8])
    code[jp_n:jp_n + 2] = bytes([back & 0xFF, back >> 8])
    if len(code) > 0x9F00:
        sys.exit("System 18 Z80 program too large")
    rom = bytearray(b"\xFF" * 0x20000)
    rom[0:len(code)] = code
    return bytes(rom)


def rom_types_18(rominfo):
    """SYS16 type of each ROM number of an FB Alpha System 18 ROM list."""
    text = (ROOT / "arm/fba/sega/d_sys18.cpp").read_text(encoding="latin-1")
    m = re.search(r"static struct BurnRomInfo %sRomDesc\[\] = \{(.*?)\};" % rominfo, text, flags=re.S)
    out = []
    for entry in re.findall(r"\{\s*\"[^\"]*\"\s*,[^}]*\}", m.group(1)):
        t = re.search(r"SYS16_ROM_(\w+)", entry)
        out.append(t.group(1) if t else None)
    return out


def synth_18(out):
    """The "shdancer" files: the 68000 loops at 400h (vectors SSP FF0000h, PC 400h), the Z80 runs
    z80_program_18(), every other file blank."""
    out.mkdir(parents=True, exist_ok=True)
    types = rom_types_18("Shdancer")
    prog = bytearray(b"\x60\xFE" * 0x40000)                              # BRA.S * everywhere
    prog[0:8] = bytes([0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00])
    files = catalog_files("shdancer")
    for name, size, idx in files:
        t = types[idx]
        if t == "PROG":
            data = bytes(prog[(idx & 1)::2][:size])
        elif t == "Z80PROG":
            data = z80_program_18()[:size]
        else:
            data = b"\x00" * size
        (out / name).write_bytes(data)
    if sorted(types[f[2]] for f in files).count("PROG") != 2:
        sys.exit("shdancer: unexpected ROM list")
    print("synthetic shdancer set: %d files in %s" % (len(files), out))


def i8751_program_mwalk():
    """8751 program of the synthetic Moonwalker set (MCS-51 machine code, 4 KiB). Its external data
    space is the 315-5195 mapper (arm/zzs_mcu.cpp). INT0 (vertical blank, every frame): raise the
    68000's interrupt 4 (register 4 = 0Bh), count the frames in 30h and write the count to the 68000
    word FFC002h, read the 68000 word FFC000h (the interrupts its handler counted) and write it back
    to FFC004h. INT1 (a byte from the Z80 on port C0h): read it (register 3) and write it to the 68000
    word FFC006h and sends it back to the Z80 (register 3: latch and NMI). At reset the 8751 holds
    the 68000 in reset for about 12 frames (register 2 = 3) and writes the two readings of register 2
    (held, running) to FFC008h. A 68000 address A is given as A >> 17, (A >> 9) & FFh, (A >> 1) & FFh: FFC00xh =
    7Fh, E0h, x / 2. Both interrupts are edge-triggered (TCON = 05h)."""
    code = bytearray(0x1000)

    def put(addr, data):
        code[addr:addr + len(data)] = bytes(data)

    def reg(r, v):                                   # MOV R0,#r  MOV A,#v  MOVX @R0,A
        return [0x78, r, 0x74, v, 0xF2]

    def reg_d(r, d):                                 # MOV R0,#r  MOV A,d  MOVX @R0,A
        return [0x78, r, 0xE5, d, 0xF2]

    def word_addr(first, a):                         # latches of a 68000 address
        return reg(first, (a >> 17) & 0xFF) + reg(first + 1, (a >> 9) & 0xFF) + reg(first + 2, (a >> 1) & 0xFF)

    put(0x0003, [0x02, 0x00, 0x50])                  # INT0 -> 0050h
    put(0x0013, [0x02, 0x00, 0xC0])                  # INT1 -> 00C0h
    main = ([0x75, 0x81, 0x60,                       # MOV SP,#60h
             0x75, 0x30, 0x00] +                     # MOV 30h,#0     (internal RAM is not cleared)
            reg(0x02, 0x03) +                        # hold the 68000 in reset
            [0x78, 0x02, 0xE2, 0xF5, 0x34,           # MOV R0,#2  MOVX A,@R0  MOV 34h,A  (00h held)
             0x7E, 0x00, 0x7F, 0x00,                 # MOV R6,#0  MOV R7,#0
             0xDF, 0xFE, 0xDE, 0xFC] +               # DJNZ R7,$  DJNZ R6,-4   (about 131000 cycles)
            reg(0x02, 0x00) +                        # release it
            [0x78, 0x02, 0xE2, 0xF5, 0x35] +        # MOV R0,#2  MOVX A,@R0  MOV 35h,A  (0Fh running)
            word_addr(0x0A, 0xFFC008) + reg_d(0x00, 0x34) + reg_d(0x01, 0x35) + reg(0x05, 0x01) +
            [0x75, 0x88, 0x05,                       # MOV TCON,#05h  (IT0, IT1)
             0x75, 0xA8, 0x85,                       # MOV IE,#85h    (EA, EX1, EX0)
             0x80, 0xFE])                            # SJMP $
    if 0x30 + len(main) > 0x50:
        main_at = 0x100
    else:
        main_at = 0x30
    put(main_at, main)
    put(0x0000, [0x02, main_at >> 8, main_at & 0xFF])  # LJMP main
    isr0 = (reg(0x04, 0x0B) + [0x05, 0x30] +         # IRQ4 to the 68000; INC 30h
            word_addr(0x0A, 0xFFC002) + reg(0x00, 0x00) + reg_d(0x01, 0x30) + reg(0x05, 0x01) +
            word_addr(0x07, 0xFFC000) + reg(0x05, 0x02) +
            [0x78, 0x00, 0xE2, 0xF5, 0x32,           # MOV R0,#0  MOVX A,@R0  MOV 32h,A
             0x78, 0x01, 0xE2, 0xF5, 0x31] +         # MOV R0,#1  MOVX A,@R0  MOV 31h,A
            word_addr(0x0A, 0xFFC004) + reg_d(0x00, 0x32) + reg_d(0x01, 0x31) + reg(0x05, 0x01) +
            [0x32])                                  # RETI
    isr1 = ([0x78, 0x03, 0xE2, 0xF5, 0x33] +        # MOV R0,#3  MOVX A,@R0  MOV 33h,A
            word_addr(0x0A, 0xFFC006) + reg(0x00, 0x00) + reg_d(0x01, 0x33) + reg(0x05, 0x01) +
            reg_d(0x03, 0x33) +                      # the byte back to the Z80 (latch + NMI)
            [0x32])                                  # RETI
    if 0x50 + len(isr0) > 0xC0:
        sys.exit("8751 program: INT0 routine too long")
    put(0x0050, isr0)
    put(0x00C0, isr1)
    return bytes(code)


def z80_program_mwalk():
    """Z80 of the synthetic Moonwalker set: every 133000 cycles or so, count in F000h and send the
    count to the 8751 on port C0h (once a frame at 8 MHz); its NMI counts the bytes the
    8751 sends back in F002h (16 bits)."""
    code = bytearray(0x20000)
    code[0x0000:0x0006] = bytes([0x31, 0xF0, 0xFF, 0xC3, 0x00, 0x01])          # LD SP,FFF0h  JP 0100h
    code[0x0066:0x006F] = bytes([0xE5, 0x2A, 0x02, 0xF0, 0x23, 0x22, 0x02, 0xF0,  # NMI: PUSH HL  LD HL,(F002h)
                                 0xE1])                                        # INC HL  LD (F002h),HL  POP HL
    code[0x006F:0x0071] = bytes([0xED, 0x45])                                  # RETN
    loop = 0x0100
    body = [0x01, 0x08, 0x14,                         # LD BC,1408h (5128)
            0x0B, 0x78, 0xB1, 0x20, 0xFB,             # DEC BC  LD A,B  OR C  JR NZ,-5   (26 T each)
            0x3A, 0x00, 0xF0, 0x3C, 0x32, 0x00, 0xF0, # LD A,(F000h)  INC A  LD (F000h),A
            0xD3, 0xC0,                               # OUT (C0h),A
            0xC3, loop & 0xFF, loop >> 8]             # JP loop
    code[loop:loop + len(body)] = bytes(body)
    return bytes(code)


def synth_mwalk(out):
    """The "mwalkd" files: the 68000 counts its starts at FFC00Ah and its interrupt 4 at FFC000h
    (handler at 500h), the Z80 runs
    z80_program_mwalk(), the 8751 (PROM entry) i8751_program_mwalk(), every other file blank."""
    out.mkdir(parents=True, exist_ok=True)
    types = rom_types_18("Mwalk")
    prog = bytearray(b"\x60\xFE" * 0x40000)                              # BRA.S * everywhere
    prog[0:8] = bytes([0x00, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x04, 0x00])     # SSP FFFFF0h, PC 400h
    prog[0x70:0x74] = bytes([0x00, 0x00, 0x05, 0x00])                       # level 4 autovector: 500h
    prog[0x400:0x406] = bytes([0x52, 0x79, 0x00, 0xFF, 0xC0, 0x0A])         # ADDQ.W #1,$FFC00A (starts)
    prog[0x406:0x40A] = bytes([0x46, 0xFC, 0x20, 0x00])                     # MOVE #$2000,SR
    prog[0x40A:0x40C] = bytes([0x60, 0xFE])                                 # BRA.S *
    prog[0x500:0x508] = bytes([0x52, 0x79, 0x00, 0xFF, 0xC0, 0x00, 0x4E, 0x73])   # ADDQ.W #1,$FFC000  RTE
    files = catalog_files("mwalkd")
    for name, size, idx in files:
        t = types[idx]
        if t == "PROG":
            data = bytes(prog[(idx & 1)::2][:size])
        elif t == "Z80PROG":
            data = z80_program_mwalk()[:size]
        elif t == "PROM":
            data = i8751_program_mwalk()[:size]
        else:
            data = b"\x00" * size
        (out / name).write_bytes(data)
    if sorted(types[f[2]] for f in files).count("PROG") != 2 or [types[f[2]] for f in files].count("PROM") != 1:
        sys.exit("mwalkd: unexpected ROM list")
    print("synthetic mwalkd set: %d files in %s" % (len(files), out))


def main():
    prog = Path(sys.argv[1]).read_bytes()
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    if len(prog) > 0x40000:
        sys.exit("program too large")
    prog = prog + b"\xFF" * (0x40000 - len(prog))
    files = {
        "epr-11907.a7": prog[0::2],              # even addresses (high bytes)
        "epr-11906.a5": prog[1::2],              # odd addresses
    }
    tile = bytearray(b"\xFF" * 0x20000)
    tile[0:8] = b"\x00" * 8                      # tile 0: transparent in every plane
    for n in ("opr-11674.a14", "opr-11675.a15", "opr-11676.a16"):
        files[n] = bytes(tile)
    for n in ("epr-11677.b1", "epr-11681.b5", "epr-11678.b2", "epr-11682.b6", "epr-11679.b3", "epr-11683.b7",
              "epr-11680.b4", "epr-11684.b8", "opr-11672.a11", "opr-11673.a12"):
        files[n] = b"\x00" * 0x20000
    files["epr-11671.a10"] = z80_program()
    for name, data in files.items():
        (out / name).write_bytes(data)
    print("synthetic altbeast set: %d files in %s" % (len(files), out))
    if len(sys.argv) > 3:
        synth_16a(Path(sys.argv[3]).read_bytes(), out / "alexkidd")
    synth_18(out / "shdancer")
    synth_mwalk(out / "mwalk")


if __name__ == "__main__":
    main()
