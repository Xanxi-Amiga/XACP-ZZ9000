#!/usr/bin/env python3
"""
cps2_catalog_gen.py - MAINTENANCE tool: ZZCPS-2 catalog entries from the MAME CPS-2 driver.

NOT part of the build (build_all.sh never runs it, it needs the MAME source). Its output is used to maintain arm/zzc_catalog.c, the catalog used by the build.

  python3 tools/cps2_catalog_gen.py --mame <mame>/src/mame/capcom/cps2.cpp \
          --id 0x201 ssf2 ssf2r1 ssf2u ...      (the first set is the parent, the others its clones)

Where every value comes from (MAME cps2.cpp, the sets users have):
  ROM list ........ ROM_START: "maincpu" ROM_LOAD16_WORD_SWAP -> PRG_WORDS
                                "gfx"     ROM_LOAD64_WORD      -> GFX_CPS2 (base = offset & ~7, + 4 for
                                                                  offsets 4 and 6; shift 0 / 2 for offsets
                                                                  0, 4 / 2, 6: FB Alpha Cps2LoadTiles)
                                "audiocpu" ROM_LOAD (+ ROM_CONTINUE) -> Z80, the whole file
                                "qsound"  ROM_LOAD -> QSOUND, ROM_LOAD16_WORD_SWAP -> QSOUND_SWAP
                                "key"     ROM_LOAD -> KEY
  machine ......... GAME() line: "cps2" only (cps2comm / dead_cps2 / bootlegs are refused)
  inputs .......... GAME() line: cps2_2p6b -> 6 buttons; cps2_2p2b/3b/4b -> 2-4 buttons
  rotation, title . GAME() line
  per-game init ... from the FB Alpha 2012 / FBNeo drivers, by parent (INIT_QUIRKS below)
Clocks: 68000 effective 11.8 MHz (MAME: 16 MHz scaled by 0.7375; FB Alpha / FBNeo 11800000),
Z80 8 MHz, video 8 MHz / (512 x 262).
ASCII only.
"""
import argparse
import re
import sys

M68K_HZ = 11800000
PIXEL_HZ = 8000000
HTOTAL, VTOTAL = 512, 262
CYCLES = M68K_HZ * HTOTAL * VTOTAL // PIXEL_HZ

INPUTS = {   # MAME INPUT_PORTS -> (ports, buttons the game uses, players kept)
    "cps2_2p6b":  ("ZZC_PORTS_CPS2_6B", 6),
    "cps2_2p6bt": ("ZZC_PORTS_CPS2_6B", 6),     # + a ticket line, unused
    "cybots":     ("ZZC_PORTS_CPS2_6B", 4),     # 6-button board, B5/B6 unused
    "cps2_2p4b":  ("ZZC_PORTS_CPS2_2P", 4),
    "cps2_2p3b":  ("ZZC_PORTS_CPS2_2P", 3),
    "cps2_2p2b":  ("ZZC_PORTS_CPS2_2P", 2),
    "cps2_2p1b":  ("ZZC_PORTS_CPS2_2P", 1),
    "cps2_3p3b":  ("ZZC_PORTS_CPS2_2P", 3),     # 3 players: players 1-2 kept (P3 in IN1 unused)
    "cps2_4p4b":  ("ZZC_PORTS_CPS2_2P", 4),     # 4 players: players 1-2 kept
    "cps2_4p2b":  ("ZZC_PORTS_CPS2_2P", 2),
    "ecofghtr":   ("ZZC_PORTS_CPS2_2P", 3),     # MAME adds a dial; FB Alpha 2012 / FBNeo: 3 buttons
}
LABELS = {
    6: ["Weak Punch", "Medium Punch", "Strong Punch", "Weak Kick", "Medium Kick", "Strong Kick"],
    4: ["Button 1", "Button 2", "Button 3", "Button 4"],
    3: ["Button 1", "Button 2", "Button 3"],
    2: ["Button 1", "Button 2"],
    1: ["Button 1"],
}
LABELS_BY_INPUTS = {   # FB Alpha 2012 d_cps2.c input lists
    "ecofghtr": ["Turn 1", "Attack", "Turn 2"],
}
# FB Alpha 2012 d_cps2.c / FBNeo d_cps2.cpp per-game init, by parent set
INIT_QUIRKS = {
    "ssf2":   ("ZZC_Q_SCR3_NOOFS", "Ssf2Init: nCpsGfxScroll[3] = 0"),
    "ssf2t":  ("ZZC_Q_SCR3_NOOFS | ZZC_Q_SSF2T", "Ssf2tInit: Ssf2t = 1, nCpsGfxScroll[3] = 0"),
    "hsf2":   ("ZZC_Q_SCR3_NOOFS | ZZC_Q_SSF2T", "Ssf2tInit: Ssf2t = 1, nCpsGfxScroll[3] = 0"),
    "xmcota": ("ZZC_Q_XMCOTA", "XmcotaInit: Xmcota = 1"),
}
# The 36 games. Not taken: qndream (Japanese quiz), jyangoku (mahjong),
# choko (Japanese puzzle), pzloop2 (paddle); ssf2tb (network board, machine cps2comm); the
# "dead" (Phoenix) sets and the bootlegs.
PARENTS = ("ssf2 ecofghtr ddtod ssf2t avsp dstlk ringdest armwar xmcota nwarr cybots sfa msh 19xx ddsom "
           "sfa2 sfz2al spf2t megaman2 xmvsf batcir vsav mshvsf csclub sgemf vhunt2 vsav2 mvsc sfa3 hsf2 "
           "gigawing mmatrix mpang dimahoo 1944 progear").split()


class GenError(Exception):
    pass


def fail(msg):
    raise GenError(msg)


def rom_block(src, name):
    m = re.search(r"ROM_START\(\s*%s\s*\)(.*?)ROM_END" % re.escape(name), src, re.S)
    if not m:
        fail("no ROM_START( %s )" % name)
    return m.group(1)


def game_line(src, name):
    m = re.search(r"^GAME\(\s*(\d+),\s*%s\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*\w+\s*,\s*(\w+)\s*,\s*(ROT\d+)\s*,"
                  r"\s*\"([^\"]*)\"\s*,\s*\"([^\"]*)\"" % re.escape(name), src, re.M)
    if not m:
        fail("no GAME() line for %s" % name)
    return dict(year=m.group(1), parent=m.group(2), machine=m.group(3), inputs=m.group(4), init=m.group(5),
                rot=m.group(6), maker=m.group(7), title=m.group(8))


def parse_roms(block):
    roms, region, regions = [], None, {}
    for line in block.split("\n"):
        line = line.strip()
        m = re.match(r'ROM_REGION\(\s*([\w]+)\s*,\s*"(\w+)"', line)
        if m:
            region = m.group(2)
            regions[region] = m.group(1)
            continue
        m = re.match(r'(ROM_LOAD\w*|ROMX_LOAD)\s*\(\s*"([^"]+)"\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*CRC\(([0-9a-fA-F]+)\)', line)
        if m:
            roms.append(dict(macro=m.group(1), name=m.group(2), off=int(m.group(3), 16), size=int(m.group(4), 16),
                             crc=int(m.group(5), 16), region=region, cont=0))
            continue
        m = re.match(r'ROM_CONTINUE\(\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)', line)
        if m:
            roms[-1]["cont"] += int(m.group(2), 16)
            continue
        if line.startswith("ROM_FILL") and ", 0x00 )" in line.replace("\t", " "):
            continue                                  # zeros: the store is cleared at ROM_BEGIN
        if line.startswith("ROM_") and not line.startswith("ROM_REGION"):
            fail("unknown macro: " + line)
    return roms


def cid(set_name):
    """C identifier of a set's ROM table (19xx, 1944: a name may start with a digit)"""
    return ("s" + set_name) if set_name[0].isdigit() else set_name


def entry(src, set_name, gid, parent_name):
    g = game_line(src, set_name)
    if g["machine"] != "cps2":
        fail("%s: machine %s refused (only cps2)" % (set_name, g["machine"]))
    if g["inputs"] not in INPUTS:
        fail("%s: inputs %s not handled" % (set_name, g["inputs"]))
    if g["maker"] != "Capcom" and not g["maker"].endswith("(Capcom license)"):
        fail("%s: maker %s (bootleg?) refused" % (set_name, g["maker"]))
    ports, buttons = INPUTS[g["inputs"]]
    roms = parse_roms(rom_block(src, set_name))
    out, prg, gfx, z80, qs = [], 0, 0, 0, 0
    nkey = 0
    for r in roms:
        size = r["size"] + r["cont"]
        if r["region"] == "maincpu":
            if r["macro"] != "ROM_LOAD16_WORD_SWAP":
                fail("%s: %s in maincpu" % (set_name, r["macro"]))
            kind, shift, base = "ZZC_RK_PRG_WORDS", 0, r["off"]
            prg = max(prg, base + size)
        elif r["region"] == "gfx" and r["macro"] == "ROM_LOAD64_BYTE":
            # SIMM tiles (FB Alpha Cps2LoadTilesSIM): offsets 0-7 of a group of 8 files
            k = r["off"] & 7
            kind, shift, base = "ZZC_RK_GFX_CPS2_SIMM", k & 3, (r["off"] & ~7) + (4 if k >= 4 else 0)
            gfx = max(gfx, (r["off"] & ~7) + size * 8)
            if size & 0x3FFFF:
                fail("%s: SIMM gfx file size %x not a multiple of 0x40000" % (set_name, size))
        elif r["region"] == "gfx":
            if r["macro"] != "ROM_LOAD64_WORD" or (r["off"] & 1):
                fail("%s: %s in gfx" % (set_name, r["macro"]))
            k = (r["off"] & 7) >> 1
            kind, shift, base = "ZZC_RK_GFX_CPS2", (k & 1) * 2, (r["off"] & ~7) + (4 if k >= 2 else 0)
            gfx = max(gfx, (r["off"] & ~7) + size * 4)
            if size & 0x7FFFF:
                fail("%s: gfx file size %x not a multiple of 0x80000" % (set_name, size))
        elif r["region"] == "audiocpu":
            # MAME: file 1 at 0 with ROM_CONTINUE(0x10000) (bytes 0x8000+ of the file go to 0x10000),
            # file 2 at 0x28000. FB Alpha loads the files one after the other (CpsZRom = the files
            # as dumped, bank n = file offset 0x8000 + n * 0x4000): base = MAME offset - 0x8000.
            if r["macro"] != "ROM_LOAD" or not (r["off"] == 0 or r["off"] >= 0x10000):
                fail("%s: %s at %x in audiocpu" % (set_name, r["macro"], r["off"]))
            kind, shift, base = "ZZC_RK_Z80", 0, (r["off"] - 0x8000 if r["off"] else 0)
            z80 = max(z80, base + size)
        elif r["region"] == "qsound":
            if r["macro"] == "ROM_LOAD":
                kind = "ZZC_RK_QSOUND"
            elif r["macro"] == "ROM_LOAD16_WORD_SWAP":
                kind = "ZZC_RK_QSOUND_SWAP"
            else:
                fail("%s: %s in qsound" % (set_name, r["macro"]))
            shift, base = 0, r["off"]
            qs = max(qs, base + size)
        elif r["region"] == "key":
            kind, shift, base = "ZZC_RK_KEY", 0, 0
            nkey += 1
        else:
            fail("%s: region %s" % (set_name, r["region"]))
        out.append((r["name"], size, r["crc"], kind, shift, base))
    if nkey != 1:
        fail("%s: %d key files" % (set_name, nkey))
    title, region = g["title"], ""
    m = re.match(r"(.*) \(([^()]*)\)$", title)
    if m:
        title, region = m.group(1), m.group(2)
    pname = parent_name if parent_name else (None if g["parent"] == "0" else g["parent"])
    quirk, qnote = INIT_QUIRKS.get(parent_name or set_name, ("0UL", "Cps2Init"))
    rot = {"ROT0": "ZZC_ROT_0", "ROT90": "ZZC_ROT_90", "ROT270": "ZZC_ROT_270"}[g["rot"]]
    labels = LABELS_BY_INPUTS.get(g["inputs"], LABELS[buttons]) + [None] * (6 - buttons)
    c = []
    c.append("/* " + "=" * 91)
    c.append(" * %s (%s) - MAME set \"%s\"%s." % (title, region, set_name, " (parent)" if not pname else ""))
    c.append(" *   MAME cps2.cpp : ROM_START( %s ), machine %s, INPUT_PORTS %s, %s, %s" %
             (set_name, g["machine"], g["inputs"], g["init"], g["rot"]))
    c.append(" *   per-game init (FB Alpha 2012 d_cps2.c, FBNeo d_cps2.cpp): %s" % qnote)
    c.append(" *   Generated by tools/cps2_catalog_gen.py.")
    c.append(" * " + "=" * 91 + " */")
    c.append("static const zzc_rom_t %s_roms[] = {" % cid(set_name))
    rl = []
    for name, size, crc, kind, shift, base in out:
        rl.append('    { %-14s 0x%06XUL, 0x%08xUL, %-20s %d, 0, 0, 0x%06XUL }' %
                  ('"%s",' % name, size, crc, kind + ",", shift, base))
    c.append(",\n".join(rl))
    c.append("};")
    e = []
    e.append("    {")
    e.append('        0x%08XUL, "%s", %s, "%s", "%s", "%s", "%s",' %
             (gid, set_name, ('"%s"' % pname) if pname else "0", title, g["year"], g["maker"], region))
    e.append("        ZZC_BOARD_CPS2, ZZC_SND_QSOUND, %s, 64," % ports)
    e.append("        CAT_CPS_B_21_DEF, CAT_mapper_cps2, %s," % quirk)
    e.append("        %dUL, %dUL, 8000000UL, 0UL, 0UL, 0," % (M68K_HZ, CYCLES))
    e.append("        %dUL, %d, %d, 384, 224, %s," % (PIXEL_HZ, HTOTAL, VTOTAL, rot))
    e.append("        2, %d, %d, { %s }," % (buttons, buttons, ", ".join(('"%s"' % l) if l else "0" for l in labels)))
    e.append("        0x%08XUL, 0x%08XUL, 0x%08XUL, 0x00000000UL, 0x%08XUL," % (prg, gfx, z80, qs))
    e.append("        { 0xFF, 0xFF, 0xFF }, -1,")
    e.append("        0, 0,                      /* no DIP switch: settings in the EEPROM */")
    e.append("        (zzc_cat_u8)(sizeof(%s_roms) / sizeof(%s_roms[0])), %s_roms" % ((cid(set_name),) * 3))
    e.append("    }")
    return "\n".join(c), "\n".join(e)


def clones_of(src, parent):
    """the parent and its clones in MAME order, machine cps2 only, no bootleg / hack"""
    out = []
    for m in re.finditer(r"^GAME\(\s*\d+,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,.*?\"([^\"]*)\"\s*,\s*\"([^\"]*)\"",
                         src, re.M):
        name, par, machine, maker, title = m.groups()
        if name != parent and par != parent:
            continue
        if machine != "cps2" or "bootleg" in maker.lower() or "hack" in title.lower():
            continue
        out.append(name)
    if not out or out[0] != parent:
        fail("parent %s not first" % parent)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mame", required=True)
    ap.add_argument("--id")
    ap.add_argument("--all", action="store_true", help="the whole catalog (PARENTS), ids 0x201 + index")
    ap.add_argument("sets", nargs="*")
    a = ap.parse_args()
    src = open(a.mame, encoding="utf-8", errors="replace").read()
    groups = []
    if a.all:
        for i, p in enumerate(PARENTS):
            groups.append((0x201 + i, clones_of(src, p)))
    else:
        groups.append((int(a.id, 16), a.sets))
    tables, entries = [], []
    skipped = []
    for base, sets in groups:
        k = 0
        for s in sets:
            try:
                t, e = entry(src, s, (k << 16) | base, None if k == 0 else sets[0])
            except GenError as x:
                if s == sets[0]:
                    sys.exit("cps2_catalog_gen: parent " + str(x))
                skipped.append("%s (%s)" % (s, x))
                continue
            tables.append(t)
            entries.append(e)
            k += 1
    print("\n\n".join(tables))
    print("\n/* ---- entries ---- */")
    print(",\n".join(entries))
    sys.stderr.write("%d games, %d sets\n" % (len(groups), len(entries)))
    for x in skipped:
        sys.stderr.write("skipped: %s\n" % x)


if __name__ == "__main__":
    main()
