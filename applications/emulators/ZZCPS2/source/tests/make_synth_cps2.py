#!/usr/bin/env python3
"""
make_synth_cps2.py - build a SYNTHETIC CPS-2 ROM set for the ZZCPS-2 host regression test.

Nothing here comes from a Capcom ROM. The files reuse the NAMES and SIZES of the "ssf2" catalog
entry so that the unmodified transport, decoders and decryption of the blob are exercised:

  68000 program : tests/synth2/prog.c (our own test program); reset vectors (0-7) and 0x400 - end of .text encrypted with
                  the TEST key below by the helper tests/host/cps2_enc (the same MAME algorithm,
                  inverted), the vectors and the .rodata (0x200000) left in clear; files hold
                  little-endian words (MAME ROM_LOAD16_WORD_SWAP)
  key file      : the 20-byte image of the test key, upper limit 0x100000 (MAME init_cps2crypt
                  bit order, inverted)
  graphics      : sprite tile 0x10 solid pen 5, scroll 1 tiles 0x40 / 0x41 solid pens 3 / 6,
                  written through the FB Alpha CPS-2 tile interleave inverted (Cps2LoadOne,
                  nWord = 1): every 0x80000 bytes of a file fill 0x200000 bytes of tiles
  Z80 program   : hand-assembled below (plain: the CPS-2 Z80 is not encrypted)
  QSound        : a square wave in ssf.q01

usage: make_synth_cps2.py <prog.bin> <text_end hex> <cps2_enc tool> <output directory>
ASCII only.
"""
import subprocess
import sys
from pathlib import Path

TEST_KEY = (0x0BADF00D, 0x5EED1234)
DECODED9 = 0x03C0                      # upper = ((~0x3C0 & 0x3FF) << 14 | 0x3FFF) + 1 = 0x100000


def key_file():
    decoded = [TEST_KEY[0] >> 16, TEST_KEY[0] & 0xFFFF, TEST_KEY[1] >> 16, TEST_KEY[1] & 0xFFFF,
               0x4E71, 0x0000, 0x0838, 0x4000, 0x0900, DECODED9]
    k = bytearray(20)
    for b in range(160):
        bit = (317 - b) % 160
        if decoded[b // 16] & (0x8000 >> (b % 16)):
            k[bit // 8] |= 1 << ((bit ^ 7) % 8)
    return bytes(k)


# --- graphics: FB Alpha CPS-2 tile words, inverted ----------------------------------------
GROUPS = [  # (group base, file size, [names at offset 0, 2, 4, 6])
    (0x000000, 0x200000, ["ssf.13m", "ssf.15m", "ssf.17m", "ssf.19m"]),
    (0x800000, 0x100000, ["ssf.14m", "ssf.16m", "ssf.18m", "ssf.20m"]),
]


def put_word(files, addr, nib):
    """Tile word at store address addr (multiple of 4): 8 pixels, nib[0] = leftmost."""
    for gbase, fsize, names in GROUPS:
        if gbase <= addr < gbase + fsize * 4:
            break
    else:
        raise SystemExit("address outside the tile groups: %x" % addr)
    right = addr & 4
    q = addr - gbase - right
    b, r = q // 0x200000, q % 0x200000
    h, k = r // 0x100000, (r % 0x100000) // 8
    off = b * 0x80000 + k * 4 + 2 * h
    for f, shift in ((names[2 if right else 0], 0), (names[3 if right else 1], 2)):
        b0 = b1 = 0xFF
        for x in range(8):
            if (nib[x] >> shift) & 1:
                b0 &= ~(1 << (7 - x)) & 0xFF
            if (nib[x] >> (shift + 1)) & 1:
                b1 &= ~(1 << (7 - x)) & 0xFF
        files[f][off] = b0
        files[f][off + 1] = b1


def build_gfx():
    files = {}
    for gbase, fsize, names in GROUPS:
        for n in names:
            files[n] = bytearray(b"\xff" * fsize)
    for y in range(16):                       # sprite tile 0x10 (16x16, 128 bytes)
        put_word(files, 0x10 * 128 + y * 8, [5] * 8)
        put_word(files, 0x10 * 128 + y * 8 + 4, [5] * 8)
    for t, pen in ((0x40, 3), (0x41, 6)):     # scroll 1 tiles (8x8, 64 bytes, +0x800000)
        for y in range(8):
            put_word(files, 0x800000 + t * 64 + y * 8, [pen] * 8)
    return files


# --- Z80 -----------------------------------------------------------------------------------
def z80_program():
    z = bytearray(0x20000)
    p = []

    def emit(*b):
        p.extend(b)

    def ld_a(v):
        emit(0x3E, v & 0xFF)

    def ld_mem_a(a):
        emit(0x32, a & 0xFF, a >> 8)

    def qs_reg(reg, val):
        ld_a(val >> 8); ld_mem_a(0xD000)
        ld_a(val & 0xFF); ld_mem_a(0xD001)
        ld_a(reg); ld_mem_a(0xD002)

    base = 0x100                              # 0x0000: JP 0x0100 (the IM 1 handler is at 0x0038)
    emit(0xF3)                                # DI
    emit(0x31, 0xF0, 0xFF)                    # LD SP,FFF0
    emit(0xED, 0x56)                          # IM 1
    emit(0xFB)                                # EI
    loop = len(p)
    emit(0x3A, 0x00, 0xC0)                    # LD A,(C000)  sound command from the 68000
    emit(0xB7)                                # OR A
    emit(0x28, (loop - (len(p) + 2)) & 0xFF)  # JR Z,loop (relative: independent of the base)
    qs_reg(0x78, 0x0000)                      # bank of channel 0 (through channel 15)
    qs_reg(0x01, 0x0000)                      # start
    qs_reg(0x05, 0x1000)                      # end
    qs_reg(0x04, 0x0800)                      # loop
    qs_reg(0x02, 0x1000)                      # pitch
    qs_reg(0x80, 0x0010)                      # pan: full left
    qs_reg(0x06, 0x1000)                      # volume: key on
    emit(0x3A, 0x00, 0xC0)                    # LD A,(C000)
    ld_mem_a(0xC001)                          # acknowledge -> C001
    emit(0x18, 0xFE)                          # JR $
    z[0:3] = bytes([0xC3, base & 0xFF, base >> 8])
    z[base:base + len(p)] = bytes(p)
    h = [0xF5, 0x3A, 0x01, 0xF0, 0x3C, 0x32, 0x01, 0xF0, 0xF1, 0xFB, 0xED, 0x4D]   # IRQ: F001++
    z[0x38:0x38 + len(h)] = bytes(h)
    return z


def main():
    prog, text_end, tool, out = Path(sys.argv[1]), int(sys.argv[2], 16), sys.argv[3], Path(sys.argv[4])
    out.mkdir(parents=True, exist_ok=True)
    img = bytearray(prog.read_bytes())
    img += bytes(0x280000 - len(img))
    le = bytearray(len(img))
    le[0::2] = img[1::2]
    le[1::2] = img[0::2]
    plain = out / "prog_plain_le.bin"
    plain.write_bytes(le)
    enc = out / "prog_enc_le.bin"
    subprocess.run([tool, str(plain), str(enc), "%08x" % TEST_KEY[0], "%08x" % TEST_KEY[1],
                    "400", "%x" % text_end], check=True)
    e = bytearray(enc.read_bytes())
    # as on the real boards: the RESET vectors (SSP, PC: words 0-3) are fetched by the 68000 in
    # program space (FC=6), so they are stored encrypted; the other vectors are read in data
    # space (FC=5) and stay plain.
    tmp = out / "vec_enc_le.bin"
    subprocess.run([tool, str(plain), str(tmp), "%08x" % TEST_KEY[0], "%08x" % TEST_KEY[1],
                    "0", "8"], check=True)
    e[0:8] = tmp.read_bytes()[0:8]
    tmp.unlink()
    enc.write_bytes(e)
    for i, n in enumerate(["ssfe-03b", "ssfe.04", "ssfe.05", "ssfe-06b", "ssfe.07"]):
        (out / n).write_bytes(e[i * 0x80000:(i + 1) * 0x80000])
    (out / "ssf2.key").write_bytes(key_file())
    for n, d in build_gfx().items():
        (out / n).write_bytes(d)
    (out / "ssf-01a").write_bytes(z80_program())
    q = bytearray(0x80000)
    for i in range(0x2000):
        q[i] = 100 if (i // 16) & 1 else (256 - 100)
    (out / "ssf.q01").write_bytes(q)
    for i in range(2, 9):
        (out / ("ssf.q%02d" % i)).write_bytes(bytes(0x80000))
    print("synthetic CPS-2 set written to", out)


if __name__ == "__main__":
    main()
