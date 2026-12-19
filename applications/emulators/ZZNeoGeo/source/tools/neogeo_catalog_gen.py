#!/usr/bin/env python3
"""
neogeo_catalog_gen.py - writes arm/zzc_catalog.c and arm/zzn_drivers.h from the FBNeo Neo Geo
driver file arm/fbneo/burn/drv/neogeo/d_neogeo.cpp.

The catalog holds the ORIGINAL SNK-licensed releases of the driver file: every driver entry that
  - runs on the cartridge system (HARDWARE_SNK_NEOGEO) with the standard BIOS list ("neogeo"),
  - is marked working, and is not a hack, bootleg, homebrew, demo or prototype,
  - is played with one joystick and four buttons per player (the mahjong, gambling, trackball,
    paddle and four-player sets are left out), on a horizontal screen,
  - is not a dedicated board (the four "PCB" sets),
  - fits the ROM store of the blob.
Games ("families") follow each other in the order of the driver file, the parent first, then its
clones in the order of the file.

For every set, in the driver file:
  - the driver entry (struct BurnDriver BurnDrv...): set name, parent, date, full name,
    manufacturer, hardware flags, ROM list, input list, DIP list, picture width;
  - the ROM list of the set (BurnRomInfo ...RomDesc[], with the multi-line #define lists some sets
    use) for ROM numbers 0..127, and the BIOS list "neogeo" for ROM numbers 0x80 + n
    (STDROMPICKEXT): file name, size, CRC32; the ROM number is the one the driver gives
    BurnLoadRom;
  - the defaults of the "System" switch (BIOS choice) and of the two hardware switches, from the
    0xFF entries of the DIP list.
Every set needs its own files plus three files of the BIOS list (Z80 BIOS sm1, text layer sfix,
zoom table 000-lo) and ONE 68000 BIOS among the choices of ZZC_BIOS below (entries of kind
ZZC_RK_BIOS: optional, the launcher sends the one chosen, Core1 checks that it is there).

Run from the package root:  python3 tools/neogeo_catalog_gen.py
          --check: only compare the two files with what would be written (exit 1 if different)
          --list : print the sets kept and the sets left out with the reason
ASCII only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DRV = ROOT / "arm/fbneo/burn/drv/neogeo/d_neogeo.cpp"
OUT_C = ROOT / "arm/zzc_catalog.c"
OUT_H = ROOT / "arm/zzn_drivers.h"

# 68000 BIOS choices offered (index in FBNeo's "neogeo" BIOS list = value of the System switch)
BIOS_CHOICES = [0, 1, 3, 8, 15, 16, 19, 20]
BIOS_REQUIRED = [37, 38, 39]          # sm1.sm1 (Z80 BIOS), sfix.sfix (text), 000-lo.lo (zoom table)
STORE_MAX = 0x06000000                # ROM store of the blob: 96 MiB (zzc_shared.h)
FILE_MAX = 0x00800000                 # largest file the transport takes: 8 MiB (incoming buffer)
MAX_ROMS = 128

# Neo Geo MVS: 68000 at 12 MHz, 24 MHz / 4 pixel clock, 384 x 264 = 59.1856 Hz, 224 lines shown
CPU_HZ = 12000000
CPU_CYCLES_FRAME = 202752             # FBNeo: (INT32)(12000000 / NEO_VREFRESH)
PIXEL_HZ, HTOTAL, VTOTAL, VIS_H = 6000000, 384, 264, 224

EXCLUDE_FLAGS = ("BDF_HACK", "BDF_BOOTLEG", "BDF_HOMEBREW", "BDF_DEMO", "BDF_PROTOTYPE", "BDF_BOARDROM",
                 "BDF_ORIENTATION_VERTICAL", "BDF_GAME_NOT_WORKING", "BDF_SYSTEM_ONLY", "BDF_TRACKBALL")
EXCLUDE_HW = ("HARDWARE_SNK_DEDICATED_PCB", "HARDWARE_SNK_MAHJONG", "HARDWARE_SNK_GAMBLING",
              "HARDWARE_SNK_TRACKBALL", "HARDWARE_SNK_PADDLE", "HARDWARE_SNK_4_JOYSTICKS",
              "HARDWARE_SNK_NEOTAP", "HARDWARE_SNK_NEOFTC1B", "HARDWARE_SNK_NEOCD", "HARDWARE_SNK_MVS")

ROM_RE = re.compile(r'\{\s*"([^"]*)"\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*([^}]*)\}')


def split_fields(body):
    """top-level comma split of an initializer, strings kept whole"""
    out, cur, depth, i = [], "", 0, 0
    while i < len(body):
        c = body[i]
        if c == '"':
            j = i + 1
            while body[j] != '"':
                j += 2 if body[j] == "\\" else 1
            cur += body[i:j + 1]
            i = j + 1
            continue
        if c in "({[":
            depth += 1
        elif c in ")}]":
            depth -= 1
        if c == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out


def unquote(f):
    if f == "NULL" or f == "0":
        return None
    m = re.fullmatch(r'"((?:[^"\\]|\\.)*)"', f)
    return m.group(1) if m else None


TOKEN_RE = re.compile(ROM_RE.pattern + r'|(\b[A-Za-z_]\w*\b)|(\S)')


def expand(code, macros, where, depth=0):
    """the ROM entries of a piece of a ROM list, macros (also nested ones) expanded"""
    out = []
    for t in TOKEN_RE.finditer(code):
        if t.group(1) is not None:
            out.append(t)
        elif t.group(5):
            if t.group(5) not in macros or depth > 8:
                sys.exit("neogeo_catalog_gen: unknown name %s in %sRomDesc" % (t.group(5), where))
            out += expand(macros[t.group(5)], macros, where, depth + 1)
        elif t.group(6) not in (",",):
            sys.exit("neogeo_catalog_gen: unexpected text in %sRomDesc: %s" % (where, code))
    return out


def parse(text):
    """Reads the file line by line as the compiler would for these structures: #if 0 blocks are
    skipped, '#if !defined (ROM_VERIFY)' keeps its first branch (ROM_VERIFY is not defined in a
    normal build), multi-line #define lists of ROM entries are expanded where they are used."""
    # block comments out (their line breaks kept): some ROM lists carry notes inside them
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    lines = text.split("\n")
    stack = []                      # True = lines kept
    macros = {}
    romdescs = {}
    cur_desc = None
    keep_text = []
    i = 0
    while i < len(lines):
        line = lines[i]
        s = line.strip()
        if s.startswith("#if"):
            if re.match(r"#if\s+0\b", s):
                stack.append(False)
            elif re.match(r"#if\s+!\s*defined\s*\(?\s*ROM_VERIFY", s):
                stack.append(True)
            elif re.match(r"#if\s+defined\s*\(?\s*ROM_VERIFY", s):
                stack.append(False)
            else:
                sys.exit("neogeo_catalog_gen: unexpected directive line %d: %s" % (i + 1, s))
            i += 1
            continue
        if s.startswith("#else"):
            stack[-1] = not stack[-1]
            i += 1
            continue
        if s.startswith("#endif"):
            stack.pop()
            i += 1
            continue
        if not all(stack):
            i += 1
            continue
        m = re.match(r"#define\s+(\w+)\s*\\\s*$", s)
        if m:
            body = []
            i += 1
            while i < len(lines):
                body.append(lines[i])
                if not lines[i].rstrip().endswith("\\"):
                    break
                i += 1
            macros[m.group(1)] = " ".join(b.split("//")[0].rstrip().rstrip("\\") for b in body)
            i += 1
            continue
        m = re.match(r"#undef\s+(\w+)", s)
        if m:
            macros.pop(m.group(1), None)
            i += 1
            continue
        m = re.match(r"static struct BurnRomInfo (\w+)RomDesc\[\]\s*=\s*\{", s)
        if m:
            cur_desc = m.group(1)
            romdescs[cur_desc] = []
            i += 1
            continue
        if cur_desc is not None:
            if s.startswith("};"):
                cur_desc = None
            else:
                code = s.split("//")[0].strip()
                if code:
                    romdescs[cur_desc] += expand(code, macros, cur_desc)
            i += 1
            continue
        keep_text.append(line)
        i += 1
    text = "\n".join(keep_text)

    def rom(r):
        return (r.group(1), int(r.group(2), 0), int(r.group(3), 0), r.group(4).strip())
    romdescs = {k: [rom(r) for r in v] for k, v in romdescs.items()}
    picks = {m.group(1): (m.group(2), m.group(3)) for m in re.finditer(r"STDROMPICKEXT\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)", text)}
    for m in re.finditer(r"STD_ROM_PICK\((\w+)\)", text):
        picks.setdefault(m.group(1), (m.group(1), None))
    drivers = []
    for m in re.finditer(r"struct BurnDriver (BurnDrv\w+) = \{(.*?)\n\};", text, re.S):
        f = split_fields(m.group(2).replace("\n", " "))
        if len(f) != 38:
            sys.exit("neogeo_catalog_gen: %s has %d fields" % (m.group(1), len(f)))
        drivers.append(dict(sym=m.group(1), name=unquote(f[0]), parent=unquote(f[1]), board=unquote(f[2]),
                            date=unquote(f[4]), fullname=unquote(f[5]).replace("\\0", ""), maker=unquote(f[7]),
                            flags=f[13], players=f[14], hw=f[15], rominfo=f[19].replace("RomInfo", ""),
                            input=f[25].replace("InputInfo", ""), dip=f[26].replace("DIPInfo", ""),
                            init=f[27], exitf=f[28], width=int(f[34]), height=int(f[35])))
    diplists = {}
    for m in re.finditer(r"static struct BurnDIPInfo (\w+)DIPList\[\]\s*=\s*\{(.*?)\n\};", text, re.S):
        diplists[m.group(1)] = [[x.strip() for x in d.split(",")[:4]] for d in re.findall(r"\{([^}]*)\}", m.group(2))]
    dipext = {m.group(1): (m.group(2), m.group(3)) for m in re.finditer(r"STDDIPINFOEXT\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)", text)}
    return romdescs, picks, drivers, diplists, dipext


def dip_defaults(d, diplists, dipext):
    """0xFF entries of the default list: [0] System (BIOS + memory card bits), [1] DIP 1, [2] DIP 2"""
    lst = dipext.get(d["dip"])
    if not lst:
        return None
    vals = {}
    off = 0
    for e in diplists[lst[0]] + diplists[lst[1]]:
        if len(e) < 4:
            continue
        flags = int(e[1], 16)
        if flags == 0xF0:
            off = int(e[0], 16)
        elif flags == 0xFF:
            vals[int(e[0], 16)] = int(e[3], 16) & int(e[2], 16)
    if 0 not in vals or 2 not in vals:
        return None
    return [vals[2], vals[0], vals.get(1, 0)]


def select(romdescs, picks, drivers, diplists, dipext):
    kept, out = [], []
    for d in drivers:
        why = None
        if any(fl in d["flags"] for fl in EXCLUDE_FLAGS):
            why = "flags " + "|".join(fl for fl in EXCLUDE_FLAGS if fl in d["flags"])
        elif "HARDWARE_SNK_NEOGEO" not in d["hw"]:
            why = "hardware " + d["hw"]
        elif any(h in d["hw"] for h in EXCLUDE_HW):
            why = "hardware " + "|".join(h for h in EXCLUDE_HW if h in d["hw"])
        elif "BDF_GAME_WORKING" not in d["flags"]:
            why = "not working"
        elif d["input"] != "neogeo":
            why = "controls " + d["input"]
        elif picks.get(d["rominfo"], (None, None))[1] != "neogeo":
            why = "BIOS list " + str(picks.get(d["rominfo"]))
        elif d["height"] != VIS_H or d["width"] not in (304, 320):
            why = "picture %dx%d" % (d["width"], d["height"])
        if why is None:
            dips = dip_defaults(d, diplists, dipext)
            if dips is None:
                why = "no switch defaults (%s)" % d["dip"]
        if why is None:
            d["dips"] = dips
            game = [(fn, size, crc, fl, i) for i, (fn, size, crc, fl) in enumerate(romdescs[picks[d["rominfo"]][0]])]
            game = [g for g in game if g[0] and g[1] > 0 and "BRF_NODUMP" not in g[3]]
            if any(g[4] >= 0x80 for g in game):
                why = "more than 127 ROM numbers"
            elif any(g[1] > FILE_MAX or g[1] & 1 for g in game):
                why = "file larger than %d MiB" % (FILE_MAX >> 20)
            d["game_roms"] = game
        if why is None:
            bios = romdescs["neogeo"]
            files = d["game_roms"] + [(bios[n][0], bios[n][1], bios[n][2], bios[n][3], 0x80 + n)
                                      for n in BIOS_REQUIRED + BIOS_CHOICES]
            store = sum((f[1] + 3) & ~3 for f in files)
            if len(files) > MAX_ROMS:
                why = "%d files" % len(files)
            elif store > STORE_MAX:
                why = "store %.1f MiB" % (store / 1048576.0)
            d["files"] = files
            d["store"] = store
        (kept if why is None else out).append((d, why))
    # families: parents in file order, each followed by its clones in file order
    by = {}
    for d, _ in kept:
        by.setdefault(d["parent"] or d["name"], []).append(d)
    order = []
    for d, _ in kept:
        fam = d["parent"] or d["name"]
        if fam not in [o[0] for o in order]:
            order.append((fam, by[fam]))
    for fam, sets in order:
        sets.sort(key=lambda x: (x["parent"] is not None,))
    return order, out


def c_str(s):
    return '"%s"' % s.replace("\\", "\\\\").replace('"', '\\"')


def title_region(fullname):
    m = re.search(r"^(.*?)\s*\(([^()]*)\)\s*$", fullname)
    if m:
        return m.group(1), m.group(2)
    return fullname, ""


def generate():
    text = DRV.read_text(encoding="latin-1")
    romdescs, picks, drivers, diplists, dipext = parse(text)
    order, out = select(romdescs, picks, drivers, diplists, dipext)
    bios = romdescs["neogeo"]
    labels = {}
    m = re.search(r"static struct BurnDIPInfo neoFakeDIPList\[\]\s*=\s*\{(.*?)\n\};", text, re.S)
    for e in re.finditer(r'\{\s*0x02,\s*0x01,\s*0x3f,\s*(0x[0-9a-fA-F]+),\s*"([^"]*)"\s*\}', m.group(1)):
        labels[int(e.group(1), 16)] = e.group(2).strip()
    c = ["/*",
         " * zzc_catalog.c - ZZNeoGeo game catalog (see zzc_catalog.h). Compiled into the Core1 blob, the",
         " * launcher and the GUI. ASCII only, C89.",
         " *",
         " * Generated by tools/neogeo_catalog_gen.py from the FBNeo Neo Geo driver file",
         " * arm/fbneo/burn/drv/neogeo/d_neogeo.cpp (ROM lists, BIOS list, switch defaults, driver",
         " * entries). Do not edit by hand: change the generator and run it again.",
         " */",
         '#include "zzc_catalog.h"', "",
         "/* the 68000 BIOS choices (FBNeo \"neogeo\" BIOS list, value of the System switch) */",
         "const zzc_bios_t zzc_bios[] = {"]
    blines = []
    for n in BIOS_CHOICES:
        blines.append("    { %2d, 0x%02X, %-22s 0x%08xUL, %s }" % (n, 0x80 + n, c_str(bios[n][0]) + ",", bios[n][2], c_str(labels[n])))
    c.append(",\n".join(blines))
    c.append("};")
    c.append("const int zzc_bios_count = %d;" % len(BIOS_CHOICES))
    c.append("")
    entries, syms = [], []
    nsets = 0
    for fi, (fam, sets) in enumerate(order):
        for k, d in enumerate(sets):
            gid = ((fi + 1) << 8) | (k + 1)
            nsets += 1
            title, region = title_region(d["fullname"])
            name = d["name"]
            base = 0
            rl = []
            for fn, size, crc, fl, idx in d["files"]:
                kind = "ZZC_RK_BIOS" if (idx >= 0x80 and idx - 0x80 in BIOS_CHOICES) else "ZZC_RK_FBA "
                rl.append("    { %-22s 0x%07XUL, 0x%08xUL, %s, 0x%02X, { 0, 0 }, 0x%07XUL }" %
                          (c_str(fn) + ",", size, crc, kind, idx, base))
                base += (size + 3) & ~3
            q = []
            for flag, qn in (("HARDWARE_SNK_CMC42", "ZZC_Q_CMC42"), ("HARDWARE_SNK_CMC50", "ZZC_Q_CMC50"),
                             ("HARDWARE_SNK_SMA_PROTECTION", "ZZC_Q_SMA"), ("HARDWARE_SNK_ENCRYPTED_M1", "ZZC_Q_M1"),
                             ("HARDWARE_SNK_KOF2K3", "ZZC_Q_PVC"), ("HARDWARE_SNK_P32", "ZZC_Q_P32")):
                if flag in d["hw"]:
                    q.append(qn)
            # the NEO-PVC games are known by their exit function (FBNeo has no hardware flag for it)
            if d["exitf"] == "NeoPVCExit" and "ZZC_Q_PVC" not in q:
                q.append("ZZC_Q_PVC")
            c.append("/* %s%s (%s, %s), FBNeo driver \"%s\" */" % (title, " - " + region if region else "", d["date"], d["maker"], name))
            c.append("static const zzc_rom_t r_%s[] = {" % name)
            c.append(",\n".join(rl))
            c.append("};")
            entries.append("\n".join([
                "    {",
                "        0x%08XUL, %s, %s, %s, %s, %s, %s," % (
                    gid, c_str(name), c_str(d["parent"]) if d["parent"] else "0", c_str(title), c_str(d["date"]),
                    c_str(d["maker"]), c_str(region)),
                "        %s, ZZC_BOARD_NEOGEO, %s," % (c_str(name), "|".join(q) if q else "0"),
                "        %dUL, %dUL," % (CPU_HZ, CPU_CYCLES_FRAME),
                "        %dUL, %d, %d, %d, %d, ZZC_ROT_0," % (PIXEL_HZ, HTOTAL, VTOTAL, d["width"], VIS_H),
                '        2, 4, 4, { "A", "B", "C", "D", 0, 0 },',
                "        0x%07XUL," % base,
                "        { 0x%02X, 0x%02X, 0x%02X }, -1," % tuple(d["dips"]),
                "        0, 0,",
                "        (zzc_cat_u8)(sizeof(r_%s) / sizeof(r_%s[0])), r_%s" % (name, name, name),
                "    }"]))
            syms.append(d["sym"])
    c.append("const zzc_game_t zzc_catalog[] = {")
    c.append(",\n".join(entries))
    c.append("};")
    c.append(TAIL)
    text_c = "\n".join(c)
    h = ["/*",
         " * zzn_drivers.h - the FBNeo Neo Geo drivers the catalog runs (included by zzn_burn.cpp only).",
         " * Generated by tools/neogeo_catalog_gen.py with arm/zzc_catalog.c. ASCII only.",
         " */"]
    for sym in syms:
        h.append("extern struct BurnDriver %s;" % sym)
    h.append("static struct BurnDriver *const zzn_driver_table[] = {")
    h.append(",\n".join("    &%s" % s for s in syms))
    h.append("};")
    text_h = "\n".join(h) + "\n"
    return text_c, text_h, order, out, nsets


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

const zzc_bios_t *zzc_bios_by_index(int index)
{
    int i;
    for (i = 0; i < zzc_bios_count; i++)
        if (zzc_bios[i].index == index)
            return &zzc_bios[i];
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

/* bytes the launcher sends for this set: every required file, plus one 68000 BIOS */
zzc_cat_u32 zzc_game_rom_bytes(const zzc_game_t *g)
{
    zzc_cat_u32 n = 0;
    int i, bios = 0;
    for (i = 0; i < g->nroms; i++) {
        if (g->roms[i].kind == ZZC_RK_BIOS) { if (!bios) { n += g->roms[i].size; bios = 1; } }
        else n += g->roms[i].size;
    }
    return n;
}
"""


def main():
    text_c, text_h, order, out, nsets = generate()
    if "--list" in sys.argv:
        for fam, sets in order:
            print("%-10s %s" % (fam, " ".join("%s(%.1fM)" % (d["name"], d["store"] / 1048576.0) for d in sets)))
        print("--- left out:")
        for d, why in out:
            print("  %-12s %s" % (d["name"], why))
        print("%d games, %d sets kept; %d entries left out" % (len(order), nsets, len(out)))
        return
    if "--check" in sys.argv:
        for path, t in ((OUT_C, text_c), (OUT_H, text_h)):
            if not path.is_file() or path.read_bytes().replace(b"\r\n", b"\n") != t.encode("ascii"):
                sys.exit("%s is not what tools/neogeo_catalog_gen.py generates" % path.relative_to(ROOT).as_posix())
        return
    OUT_C.write_text(text_c, encoding="ascii", newline="\n")
    OUT_H.write_text(text_h, encoding="ascii", newline="\n")
    print("neogeo_catalog_gen: %d games, %d sets -> %s, %s" % (len(order), nsets, OUT_C.relative_to(ROOT), OUT_H.relative_to(ROOT)))


if __name__ == "__main__":
    main()
