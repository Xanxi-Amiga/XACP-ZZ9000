#!/usr/bin/env python3
"""
make_synth_ghouls.py - SYNTHETIC files with the names and sizes of the MAME set "ghouls" (A1).

Pseudo-random contents (fixed seed), no Capcom data. Only the 68000 reset vectors are made
plausible (SSP 0x00FF0000, PC 0x00000400) so that ROM_COMMIT accepts the set. The host test
uses them to check the ZZCPS-1 decoders that Strider does not use: 8-bit tiles
(ROM_LOAD64_BYTE / CpsLoadTilesByte), the byte-swapped program words (ROM_LOAD16_WORD) and the
0xFF-filled sample region.

usage: make_synth_ghouls.py <output directory>
ASCII only.
"""
import os
import random
import sys

FILES = [("dme_29.10h", 0x20000), ("dme_30.10j", 0x20000), ("dme_27.9h", 0x20000), ("dme_28.9j", 0x20000),
         ("dm-17.7j", 0x80000), ("dm-05.3a", 0x80000), ("dm-07.3f", 0x80000), ("dm-06.3c", 0x80000),
         ("dm-08.3g", 0x80000), ("09.4a", 0x10000), ("18.7a", 0x10000), ("13.4e", 0x10000), ("22.7e", 0x10000),
         ("11.4c", 0x10000), ("20.7c", 0x10000), ("15.4g", 0x10000), ("24.7g", 0x10000), ("10.4b", 0x10000),
         ("19.7b", 0x10000), ("14.4f", 0x10000), ("23.7f", 0x10000), ("12.4d", 0x10000), ("21.7d", 0x10000),
         ("16.4h", 0x10000), ("25.7h", 0x10000), ("26.10a", 0x10000)]

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
rnd = random.Random(1988)
for name, size in FILES:
    data = bytearray(rnd.getrandbits(8) for _ in range(size))
    if name == "dme_29.10h":            # even bytes of 00 FF 00 00 | 00 00 04 00
        data[0:4] = bytes([0x00, 0x00, 0x00, 0x04])
    if name == "dme_30.10j":            # odd bytes
        data[0:4] = bytes([0xFF, 0x00, 0x00, 0x00])
    with open(os.path.join(out, name), "wb") as f:
        f.write(data)
print("synthetic ghouls set written: %d files" % len(FILES))
