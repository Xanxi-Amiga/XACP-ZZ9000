#!/usr/bin/env python3
"""
cps1_mapper_eq.py - MAINTENANCE tool (not part of the build): are two CPS-1 gfx mappers of MAME
equivalent? Reimplements cps_state::gfxrom_bank_mapper() of MAME cps1_v.cpp and compares the
tile address both mappers give for every code (0..0xFFFF) of the four layers.

  python3 tools/cps1_mapper_eq.py <mame>/src/mame/capcom/cps1_v.cpp S222B S224B

Used for A2a.1: S222B/S224B, WL22B/WL24B, CK22B/CK24B, MS22B/MS24B, TK24B1/TK22B are identical,
so the engine's 24B tables serve the 8-bit ROM boards. ASCII only.
"""
import re, sys
t = open(sys.argv[1], encoding='latin-1').read()
T = {"GFXTYPE_SPRITES": 1, "GFXTYPE_SCROLL1": 2, "GFXTYPE_SCROLL2": 4, "GFXTYPE_SCROLL3": 8, "GFXTYPE_STARS": 16}
def load(name):
    d = re.search(r"#define mapper_%s\s+\{([^}]*)\},\s*mapper_%s_table" % (name, name), t)
    sizes = [int(x.strip(), 0) for x in d.group(1).split(",")]
    tb = re.search(r"mapper_%s_table\[\]\s*=\s*\{(.*?)\n\};" % name, t, re.S).group(1)
    tb = re.sub(r"//[^\n]*", "", tb)
    rng = []
    for m in re.finditer(r"\{\s*([A-Z0-9_| ]+),\s*(0x[0-9a-fA-F]+),\s*(0x[0-9a-fA-F]+),\s*(\d)\s*\}", tb):
        ty = 0
        for p in m.group(1).split("|"):
            ty |= T[p.strip()]
        rng.append((ty, int(m.group(2), 16), int(m.group(3), 16), int(m.group(4))))
    return sizes, rng
def bank(cfg, ty, code):
    sizes, rng = cfg
    sh = {1: 1, 2: 0, 4: 1, 8: 3}[ty]
    code <<= sh
    for rt, s, e, b in rng:
        if s <= code <= e and (rt & ty):
            return (sum(sizes[:b]) + (code & (sizes[b] - 1))) >> sh
    return -1
a, b = load(sys.argv[2]), load(sys.argv[3])
diff = 0
for ty in (1, 2, 4, 8):
    for c in range(0x10000):
        if bank(a, ty, c) != bank(b, ty, c):
            diff += 1
print("%s vs %s: %s" % (sys.argv[2], sys.argv[3], "IDENTICAL" if diff == 0 else "%d codes differ" % diff))
