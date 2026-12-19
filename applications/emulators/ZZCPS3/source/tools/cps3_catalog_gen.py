#!/usr/bin/env python3
"""
cps3_catalog_gen.py - writes arm/zzc_catalog.c and arm/zz3_drivers.h from the FBNeo CPS-3 driver
file arm/fbneo/burn/drv/cps3/d_cps3.cpp and the set table below.

For every set of the table it reads, in the driver file:
  - the driver entry (struct BurnDriver BurnDrv...): set name, parent, date, full name,
    manufacturer, ROM list, input list, DIP list;
  - the ROM list (BurnRomInfo ...RomDesc[]), with the flash SIMM lists it names
    (#define ..._FLASH): file name, size, CRC32, and the ROM number (its position in the list),
    which is the number the driver gives BurnLoadRom;
  - the default of the two switches (region, second switch) from the DIP list of the entry
    (STDDIPINFOEXT: the entries of flag 0xFF).
The video timing, the SH-2 clock and the controls are those of the CPS-3 board.

Run from the package root:  python3 tools/cps3_catalog_gen.py
          --check: only compare the two files with what would be written (exit 1 if different)
ASCII only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DRV = ROOT / "arm/fbneo/burn/drv/cps3/d_cps3.cpp"
OUT_C = ROOT / "arm/zzc_catalog.c"
OUT_H = ROOT / "arm/zz3_drivers.h"

# The games in catalog order, each with the base of its ids and its sets: the first set of a game
# is the one offered for it, the others are recognised from the files. These are the sets of the
# FBNeo driver file that are original Capcom releases (its hacks and modified versions are left
# out).
GAMES = [
    (0x0300, ["sfiii3", "sfiii3u", "sfiii3j", "sfiii3n", "sfiii3na",
              "sfiii3r1", "sfiii3ur1", "sfiii3jr1", "sfiii3nr1", "sfiii3nar1"]),
    (0x0200, ["sfiii2", "sfiii2j", "sfiii2h", "sfiii2a", "sfiii2n"]),
    (0x0100, ["sfiii", "sfiiiu", "sfiiia", "sfiiij", "sfiiih", "sfiiin", "sfiiina"]),
    (0x0500, ["jojoba", "jojoban", "jojobar1", "jojobajr1", "jojobanr1", "jojobaner1",
              "jojobar2", "jojobajr2", "jojobanr2", "jojobaner2"]),
    (0x0400, ["jojo", "jojou", "jojoa", "jojoj", "jojon", "jojor1", "jojour1", "jojoar1", "jojojr1", "jojonr1",
              "jojor2", "jojour2", "jojoar2", "jojojr2", "jojonr2"]),
    (0x0600, ["redearth", "warzard", "redearthn", "redearthr1", "warzardr1", "redearthnr1"]),
]
SETS = [(base + k + 1, name) for base, names in GAMES for k, name in enumerate(names)]
# buttons of the two input lists of the driver file (its "p1 fire N" entries, in order)
BUTTONS = {
    "cps3": (6, ["Light Punch", "Medium Punch", "Heavy Punch", "Light Kick", "Medium Kick", "Heavy Kick"]),
    "jojo": (5, ["Weak Attack", "Medium Attack", "Strong Attack", "Stand", "All Attacks"]),
}

# CPS-3 board: SH-2 at 25 MHz; 42.954545 MHz / 5 pixel clock, 546 x 264 = 59.5995 Hz (the rate
# FBNeo gives the board, BurnSetRefreshRate(59.59949)); 384 x 224 picture
CPU_HZ = 25000000
FBNEO_FPS = 5959                               # (INT32)(100.0 * 59.59949)
CPU_CYCLES_FRAME = int(25000000.0 * 100 / FBNEO_FPS)
PIXEL_HZ, HTOTAL, VTOTAL, VIS_W, VIS_H = 8590909, 546, 264, 384, 224


def preprocess(text):
    """Keeps the #else branch of '#if LESS_ACCURATE' (the file defines it as 0) and every other
    #if block as it is (ROM_VERIFY is not defined: the lines inside '#if !defined ROM_VERIFY'
    are part of the build)."""
    m = re.search(r'#define\s+LESS_ACCURATE\s+(\d+)', text)
    less = int(m.group(1)) if m else 0
    out, stack = [], []
    for line in text.split("\n"):
        s = line.strip()
        if s.startswith("#if LESS_ACCURATE"):
            stack.append(("la", less != 0))
            continue
        if s.startswith("#if"):
            stack.append(("other", True))
            continue
        if s.startswith("#else") and stack:
            kind, on = stack[-1]
            if kind == "la":
                stack[-1] = (kind, not on)
            continue
        if s.startswith("#endif") and stack:
            stack.pop()
            continue
        if all(on for _, on in stack):
            out.append(line)
    return "\n".join(out)


ROM_RE = re.compile(r'\{\s*"([^"]+)"\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*([^}]*)\}')


def parse(text):
    macros = {}
    for m in re.finditer(r'#define\s+(\w+_FLASH)\s*\\\n((?:.*\\\n)*.*\n)', text):
        macros[m.group(1)] = [(r.group(1), int(r.group(2), 16), int(r.group(3), 16), r.group(4).strip())
                              for r in ROM_RE.finditer(m.group(2))]
    romdescs = {}
    for m in re.finditer(r'static struct BurnRomInfo (\w+)RomDesc\[\]\s*=\s*\{(.*?)\n\};', text, re.S):
        roms = []
        for line in m.group(2).split("\n"):
            s = line.split("//")[0].strip()
            r = ROM_RE.search(s)
            if r:
                roms.append((r.group(1), int(r.group(2), 16), int(r.group(3), 16), r.group(4).strip()))
            elif re.fullmatch(r'\w+_FLASH', s.rstrip(",")):
                roms += macros[s.rstrip(",")]
        romdescs[m.group(1)] = roms
    drivers = {}
    for m in re.finditer(r'struct BurnDriver (BurnDrv\w+) = \{(.*?)\n\};', text, re.S):
        body = m.group(2)
        fields = [f.strip() for f in re.sub(r'"(?:[^"\\]|\\.)*"', 'S', body).replace("\n", " ").split(",")]
        quoted = re.findall(r'"((?:[^"\\]|\\.)*)"', body)
        short = quoted[0]
        parent = None
        if fields[1].strip() == "S":
            parent = quoted[1]
        fullname = [q for q in quoted if q.endswith("\\0")][0][:-2]
        date = re.search(r'"(\d{3}[\d?])"', body).group(1)
        maker = re.search(r'\\0", NULL, "([^"]+)", "', body).group(1)
        rominfo = re.search(r'(\w+)RomInfo,', body).group(1)
        inputinfo = re.search(r'(\w+)InputInfo,', body).group(1)
        dipinfo = re.search(r'(\w+)DIPInfo,', body).group(1)
        drivers[short] = dict(sym=m.group(1), parent=parent, fullname=fullname, date=date, maker=maker,
                              rominfo=rominfo, input=inputinfo, dip=dipinfo)
    diplists = {}
    for m in re.finditer(r'static struct BurnDIPInfo (\w+)DIPList\[\]\s*=\s*\{(.*?)\n\};', text, re.S):
        diplists[m.group(1)] = [tuple(x.strip() for x in d.split(",")[:4])
                                for d in re.findall(r'\{([^}]*)\}', m.group(2))]
    dipext = {}
    for m in re.finditer(r'STDDIPINFOEXT\((\w+),\s*(\w+),\s*(\w+)\)', text):
        dipext[m.group(1)] = (m.group(2), m.group(3))
    inputs = {}
    for m in re.finditer(r'static struct BurnInputInfo (\w+)InputList\[\]\s*=\s*\{(.*?)\n\};', text, re.S):
        inputs[m.group(1)] = re.findall(r'\{\s*"[^"]*"\s*,\s*(\w+)\s*,[^,]*,\s*"([^"]*)"\s*\}', m.group(2))
    return romdescs, drivers, diplists, dipext, inputs


def dip_defaults(d, diplists, dipext, inputs):
    """region and second switch: the 0xFF entries of the DIP list, at the input numbers of the two
    "dip" entries of the input list"""
    lists = dipext[d["dip"]]
    entries = diplists[lists[0]] + diplists[lists[1]]
    dip_inputs = [i for i, (kind, info) in enumerate(inputs[d["input"]]) if kind == "BIT_DIPSWITCH"]
    vals = [0xFF, 0xFF, 0xFF]
    for e in entries:
        if len(e) < 4 or e[1].upper() != "0XFF":
            continue
        n = int(e[0], 16)
        if n in dip_inputs:
            vals[dip_inputs.index(n)] = int(e[3], 16) & int(e[2], 16)
    if vals[0] == 0xFF or vals[1] == 0xFF:
        sys.exit("cps3_catalog_gen: no default for the switches of " + d["dip"])
    return vals


def region_of(fullname):
    return re.search(r'\(([^)]*)\)\s*$', fullname).group(1)


def main():
    text = preprocess(DRV.read_text(encoding="ascii"))
    romdescs, drivers, diplists, dipext, inputs = parse(text)
    out = ["/*",
           " * zzc_catalog.c - ZZCPS3 game catalog (see zzc_catalog.h). Compiled into the Core1 blob, the",
           " * launcher and the GUI. ASCII only, C89.",
           " *",
           " * Generated by tools/cps3_catalog_gen.py from the FBNeo CPS-3 driver file",
           " * arm/fbneo/burn/drv/cps3/d_cps3.cpp (ROM lists, switch defaults, driver entries) and the set",
           " * table of the generator. Do not edit by hand: change the generator and run it again.",
           " */",
           '#include "zzc_catalog.h"', ""]
    entries = []
    syms = []
    for gid, name in SETS:
        d = drivers[name]
        roms = romdescs[d["rominfo"]]
        bios = [r for r in roms if "BRF_BIOS" in r[3]]
        if len(bios) != 1:
            sys.exit("cps3_catalog_gen: %s has %d BIOS files" % (name, len(bios)))
        base = 0
        lines = []
        for i, (fn, size, crc, flags) in enumerate(roms):
            lines.append('    { %-24s 0x%06XUL, 0x%08xUL, ZZC_RK_FBA, %2d, { 0, 0 }, 0x%07XUL }' %
                         ('"%s",' % fn, size, crc, i, base))
            base += (size + 3) & ~3
        title = re.sub(r"\s*\([^)]*\)\s*$", "", d["fullname"])
        nbut, blabels = BUTTONS[d["input"]]
        fire = [i for k, i in inputs[d["input"]] if re.fullmatch(r"p1 fire \d", i)]
        if len(fire) != 6:
            sys.exit("cps3_catalog_gen: input list %s has %d buttons" % (d["input"], len(fire)))
        out.append('/* %s - %s (%s), FBNeo driver "%s" */' % (title, region_of(d["fullname"]), d["date"], name))
        out.append("static const zzc_rom_t %s_roms[] = {" % name)
        out.append(",\n".join(lines))
        out.append("};")
        dips = dip_defaults(d, diplists, dipext, inputs)
        quirks = "ZZC_Q_NO_CD" if "nocd" in bios[0][0] else "0"
        labels = ", ".join('"%s"' % b for b in blabels)
        entries.append("\n".join([
            "    {",
            '        0x%08XUL, "%s", %s, "%s", "%s", "%s", "%s",' % (
                gid, name, '"%s"' % d["parent"] if d["parent"] else "0", title, d["date"], d["maker"],
                region_of(d["fullname"])),
            '        "%s", ZZC_BOARD_CPS3, %s,' % (name, quirks),
            "        %dUL, %dUL," % (CPU_HZ, CPU_CYCLES_FRAME),
            "        %dUL, %d, %d, %d, %d, ZZC_ROT_0," % (PIXEL_HZ, HTOTAL, VTOTAL, VIS_W, VIS_H),
            "        2, %d, %d, { %s }," % (nbut, len(blabels), labels),
            "        0x%07XUL," % base,
            "        { 0x%02X, 0x%02X, 0x%02X }, -1," % tuple(dips),
            "        0, 0,",
            "        (zzc_cat_u8)(sizeof(%s_roms) / sizeof(%s_roms[0])), %s_roms" % (name, name, name),
            "    }"]))
        syms.append((name, d["sym"]))
    out.append("const zzc_game_t zzc_catalog[] = {")
    out.append(",\n".join(entries))
    out.append("};")
    out.append(TAIL)
    text_c = "\n".join(out)

    h = ["/*",
         " * zz3_drivers.h - the FBNeo CPS-3 drivers the catalog runs (included by zz3_burn.cpp only).",
         " * Generated by tools/cps3_catalog_gen.py with arm/zzc_catalog.c. ASCII only.",
         " */"]
    for name, sym in syms:
        h.append("extern struct BurnDriver %s;" % sym)
    h.append("static struct BurnDriver *const zz3_driver_table[] = {")
    h.append(",\n".join("    &%s" % sym for _, sym in syms))
    h.append("};")
    text_h = "\n".join(h) + "\n"
    if "--check" in sys.argv:
        for path, text in ((OUT_C, text_c), (OUT_H, text_h)):
            if not path.is_file() or path.read_bytes().replace(b"\r\n", b"\n") != text.encode("ascii"):
                sys.exit("%s is not what tools/cps3_catalog_gen.py generates" % path.relative_to(ROOT).as_posix())
        return
    OUT_C.write_text(text_c, encoding="ascii", newline="\n")
    OUT_H.write_text(text_h, encoding="ascii", newline="\n")
    print("cps3_catalog_gen: %d sets -> %s, %s" % (len(SETS), OUT_C.relative_to(ROOT), OUT_H.relative_to(ROOT)))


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
    c = fp_u32(c, g->cpu_hz); c = fp_u32(c, g->cpu_cycles_frame);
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

if __name__ == "__main__":
    main()
