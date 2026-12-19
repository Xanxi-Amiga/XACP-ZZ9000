#!/usr/bin/env python3
"""neogeo_games_txt.py - writes docs/GAMES.txt, the games of the catalog, from arm/zzc_catalog.c.

One block per game (the MAME parent, or the set itself): title, year, maker, then the sets of
this build with the room they take in the ROM store of Core1.
Usage: python3 tools/neogeo_games_txt.py [--check]
ASCII only, no dependency beyond the standard library.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAT = os.path.join(ROOT, "arm", "zzc_catalog.c")
OUT = os.path.join(ROOT, "docs", "GAMES.txt")

ENTRY_RE = re.compile(
    r'\{\s*0x[0-9A-Fa-f]+UL,\s*"([^"]+)",\s*(0|"[^"]*"),\s*"((?:[^"\\]|\\.)*)",\s*"([^"]*)",\s*"((?:[^"\\]|\\.)*)",'
    r'\s*"((?:[^"\\]|\\.)*)",\s*"[^"]*",\s*ZZC_BOARD_NEOGEO.*?\n\s*0x([0-9A-Fa-f]+)UL,', re.S)


def unesc(s):
    return s.replace('\\"', '"').replace('\\\\', '\\')


def build():
    src = open(CAT, encoding="ascii").read()
    body = src[src.index("const zzc_game_t zzc_catalog[]"):]
    fams = []
    byfam = {}
    for m in ENTRY_RE.finditer(body):
        st, parent, title, year, maker, code, size = m.groups()
        fam = st if parent == "0" else parent.strip('"')
        if fam not in byfam:
            byfam[fam] = {"title": unesc(title), "year": year, "maker": unesc(maker), "sets": []}
            fams.append(fam)
        byfam[fam]["sets"].append("%s (%.1f MiB)" % (st, int(size, 16) / 1048576.0))
    nsets = sum(len(byfam[f]["sets"]) for f in fams)
    lines = []
    lines.append("ZZNeoGeo - the games of this build (%d games, %d sets)" % (len(fams), nsets))
    lines.append("=" * len(lines[0]))
    lines.append("")
    lines.append("Drawer: roms/<game> next to ZZNeoGeo (the first name of each block), plus the BIOS")
    lines.append("set \"neogeo\" in roms/neogeo. The set that runs is recognised from the files (size and")
    lines.append("CRC32). Sizes: the room the set takes on the ZZ9000, BIOS included. \"ZZNeoGeo list\"")
    lines.append("prints the same list in a Shell.")
    lines.append("")
    for f in fams:
        g = byfam[f]
        lines.append("%-10s %s (%s, %s)" % (f, g["title"], g["year"], g["maker"]))
        cur = "           "
        for s in g["sets"]:
            if len(cur) + len(s) + 1 > 92:
                lines.append(cur.rstrip())
                cur = "           "
            cur += s + "  "
        lines.append(cur.rstrip())
    text = "\n".join(lines) + "\n"
    text.encode("ascii")
    return text, len(fams), nsets


def main():
    text, nf, ns = build()
    if "--check" in sys.argv:
        old = open(OUT, encoding="ascii").read() if os.path.exists(OUT) else ""
        if old != text:
            print("neogeo_games_txt: docs/GAMES.txt is not up to date")
            return 1
        print("neogeo_games_txt: docs/GAMES.txt up to date (%d games, %d sets)" % (nf, ns))
        return 0
    with open(OUT, "w", encoding="ascii", newline="\n") as fh:
        fh.write(text)
    print("neogeo_games_txt: %d games, %d sets -> docs/GAMES.txt" % (nf, ns))
    return 0


if __name__ == "__main__":
    sys.exit(main())
