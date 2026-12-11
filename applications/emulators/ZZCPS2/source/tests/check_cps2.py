#!/usr/bin/env python3
"""
check_cps2.py - independent checks of the ZZCPS-2 host test outputs (tests only).

  - the harness printed PASS
  - tile store: the words the synthetic set defines (tests/make_synth_cps2.py) are decoded to the
    expected 4-bit pens, FB Alpha tile format (8 pixels per 32-bit word, first pixel in bits 28-31),
    and nothing else was set
  - program store: the decrypted copy equals the plain synthetic program on the encrypted range,
    the data copy is the encrypted ROM image as received
  - QSound store: ssf.q01 as loaded by MAME (ROM_LOAD: no swap)
usage: check_cps2.py <work directory>
ASCII only.
"""
import struct
import sys
from pathlib import Path

w = Path(sys.argv[1])
out, roms = w / "out", w / "roms"
fail = 0


def check(cond, msg):
    global fail
    if not cond:
        fail += 1
        print("FAIL: " + msg)


log = (out / "harness2.log").read_text()
check("HOST TEST CPS2: PASS" in log, "harness2 did not pass")

g = (out / "store_gfx.bin").read_bytes()
expect = {}
for y in range(16):
    expect[0x800 + y * 8] = 0x55555555
    expect[0x800 + y * 8 + 4] = 0x55555555
for t, pen in ((0x40, 3), (0x41, 6)):
    for y in range(8):
        expect[0x800000 + t * 64 + y * 8] = pen * 0x11111111
words = struct.unpack("<%dI" % (len(g) // 4), g)
bad = 0
for i, v in enumerate(words):
    e = expect.get(i * 4, 0)
    if v != e:
        bad += 1
        if bad < 5:
            print("tile word %06x = %08x, expected %08x" % (i * 4, v, e))
check(bad == 0, "%d tile words wrong" % bad)

plain = (roms / "prog_plain_le.bin").read_bytes()
enc = (roms / "prog_enc_le.bin").read_bytes()
code = (out / "store_code.bin").read_bytes()
prg = (out / "store_prg.bin").read_bytes()
check(prg == enc, "data view of the program differs from the files received")
te = int((w / "text_end.txt").read_text(), 16)
check(code[0x400:te] == plain[0x400:te], "decrypted copy differs from the plain program")
check(code[0:8] == plain[0:8], "decrypted reset vectors differ from the plain program")
check(enc[0:8] != plain[0:8], "the synthetic reset vectors were not encrypted")
check(enc[8:0x400] == plain[8:0x400], "the other vectors must stay plain (data space)")
# MAME cps2_decrypt: word indexes lower .. upper INCLUSIVE are decrypted (upper = 0x100000 / 2)
check(code[0x100002:] == enc[0x100002:], "words past the encrypted range must be copied as they are")
check(code[0x400:te] != enc[0x400:te], "the encrypted range must differ from the raw ROM")
check(plain[0x400:0x800] != enc[0x400:0x800], "the synthetic program was not encrypted")

qs = (out / "store_qs.bin").read_bytes()
check(qs[:0x80000] == (roms / "ssf.q01").read_bytes(), "QSound store differs from ssf.q01")

print("check_cps2: tiles %d words checked, program %d bytes, QSound ok: %s" %
      (len(words), len(code), "PASS" if fail == 0 else "FAIL"))
print("HOST TEST: %s" % ("PASS" if fail == 0 else "FAIL"))
sys.exit(1 if fail else 0)
