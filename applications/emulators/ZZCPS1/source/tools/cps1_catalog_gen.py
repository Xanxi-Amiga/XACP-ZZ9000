#!/usr/bin/env python3
"""
cps1_catalog_gen.py - MAINTENANCE tool: draft ZZCPS-1 catalog entries from the drivers.

NOT part of the build (build_all.sh never runs it, it needs the emulator sources). Its output is
reviewed and pasted into arm/zzc_catalog.c, which stays the one source of truth.

  python3 tools/cps1_catalog_gen.py --mame <mame>/src/mame/capcom/cps1.cpp \
         --mamev <mame>/src/mame/capcom/cps1_v.cpp --fba <fba>/src/burn/drv/capcom/d_cps1.cpp \
         --id 0x103 ffight [--id 0x104 willow ...]

Where every value comes from:
  ROM list (names, sizes, CRC32, destinations) .. MAME ROM_START (the sets users have)
  decoding roles ................................ the MAME load macros:
        ROM_LOAD16_BYTE       -> PRG_EVEN / PRG_ODD       ROM_LOAD16_WORD_SWAP -> PRG_WORDS
        ROM_LOAD16_WORD       -> PRG_WORDS_SWAP           ROM_LOAD64_WORD      -> GFX_W
        ROM_LOAD64_BYTE       -> GFX_B                    "audiocpu" ROM_LOAD  -> Z80
        "oki" ROM_LOAD        -> OKI                      "qsound" ROM_LOAD    -> QSOUND (A5)
  CPS-B id and mapper ......... MAME cps1_v.cpp gameconfig, checked against FB Alpha ConfigTable
  init function ............... FB Alpha driver of the SAME ROM set (matched by CRC32): anything
                                but DrvInit is reported as a WARNING to be handled by hand
  machine (clock) ............. MAME GAME() line: cps1_10MHz / cps1_12MHz / qsound (A5: 12 MHz,
                                Z80 8 MHz, Kabuki key from the FB Alpha ConfigTable or MAME init)
  rotation, title, year ....... MAME GAME() line
  DIP switches and defaults ... MAME INPUT_PORTS (raw, active low), macros expanded
  players, button labels ...... FB Alpha input list of the matched driver
Anything the tool cannot express (unknown macro, other init, stars, QSound, ...) makes it print
a WARNING line and the entry must not be used before that point is solved.
ASCII only.
"""
import argparse
import re
import sys

CPS_B = ["CPS_B_01", "CPS_B_02", "CPS_B_03", "CPS_B_04", "CPS_B_05", "CPS_B_11", "CPS_B_12", "CPS_B_13", "CPS_B_14",
         "CPS_B_15", "CPS_B_16", "CPS_B_17", "CPS_B_18", "CPS_B_21_DEF", "CPS_B_21_BT1", "CPS_B_21_BT2", "CPS_B_21_BT3",
         "CPS_B_21_BT4", "CPS_B_21_BT5", "CPS_B_21_BT6", "CPS_B_21_BT7", "CPS_B_21_QS1", "CPS_B_21_QS2",
         "CPS_B_21_QS3", "CPS_B_21_QS4", "CPS_B_21_QS5", "HACK_B_1", "HACK_B_2", "HACK_B_3", "HACK_B_4",
         "HACK_B_5", "HACK_B_6"]

DEF_STR = {"Off": "Off", "On": "On", "No": "No", "Yes": "Yes", "Cabinet": "Cabinet", "Upright": "Upright",
           "Cocktail": "Cocktail", "Difficulty": "Difficulty", "Lives": "Lives", "Bonus_Life": "Bonus Life",
           "Flip_Screen": "Flip Screen", "Demo_Sounds": "Demo Sounds", "Allow_Continue": "Allow Continue",
           "Free_Play": "Free Play", "Unused": "Unused", "Unknown": "Unknown", "Coin_A": "Coin A",
           "Coin_B": "Coin B", "Coinage": "Coinage", "Test": "Test", "None": "None", "Normal": "Normal",
           "Easy": "Easy", "Hard": "Hard", "Hardest": "Hardest", "Easiest": "Easiest", "Very_Easy": "Very Easy",
           "Very_Hard": "Very Hard", "Medium": "Medium", "Service_Mode": "Service Mode", "Players": "Players",
           "Game_Time": "Game Time", "Language": "Language", "English": "English", "Japanese": "Japanese",
           "Infinite": "Infinite", "Upright": "Upright"}
COIN = {"4C_1C": "4 coins 1 credit", "3C_1C": "3 coins 1 credit", "2C_1C": "2 coins 1 credit",
        "1C_1C": "1 coin 1 credit", "1C_2C": "1 coin 2 credits", "1C_3C": "1 coin 3 credits",
        "1C_4C": "1 coin 4 credits", "1C_6C": "1 coin 6 credits", "2C_3C": "2 coins 3 credits",
        "Free_Play": "Free Play", "2C_1C_ALT": "2 coins 1 credit"}

warnings = []


def warn(msg):
    warnings.append(msg)


def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", "", t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


def label(tok):
    tok = tok.strip()
    m = re.match(r'DEF_STR\(\s*(\w+)\s*\)', tok)
    if m:
        k = m.group(1)
        return COIN.get(k, DEF_STR.get(k, k.replace("_", " ")))
    m = re.match(r'"((?:[^"\\]|\\.)*)"', tok)
    return m.group(1) if m else tok


def split_args(s):
    out, depth, cur, q = [], 0, "", False
    for c in s:
        if c == '"':
            q = not q
        if not q and c == "(":
            depth += 1
        if not q and c == ")":
            depth -= 1
        if not q and depth == 0 and c == ",":
            out.append(cur.strip()); cur = ""; continue
        cur += c
    if cur.strip():
        out.append(cur.strip())
    return out


# ------------------------------------------------------------------------------------- MAME
class Mame:
    def __init__(self, path, vpath):
        raw = open(path, encoding="latin-1").read()
        self.text = strip_comments(raw)
        self.vtext = strip_comments(open(vpath, encoding="latin-1").read())
        self.macros = {}
        for m in re.finditer(r"#define\s+(CPS1_\w+)\((\w+)\)\s*\\\n((?:.*\\\n)*.*\n)", self.text):
            self.macros[m.group(1)] = (m.group(2), m.group(3).replace("\\\n", "\n"))

    def game_line(self, name):
        m = re.search(r"^GAME\(\s*(\d+),\s*%s,\s*(\w+),\s*(\w+),\s*(\w+),\s*\w+,\s*(\w+),\s*(ROT\d+),\s*\"([^\"]*)\",\s*\"([^\"]*)\""
                      % re.escape(name), self.text, re.M)
        if not m:
            # A4: the CPS Changer sets are CONS() lines: year, name, parent, compat, machine, input,
            # class, init, company, title (no rotation)
            c = re.search(r"^CONS\(\s*(\d+),\s*%s,\s*(\w+),\s*\w+,\s*(\w+),\s*(\w+),\s*\w+,\s*(\w+),\s*\"([^\"]*)\",\s*\"([^\"]*)\""
                          % re.escape(name), self.text, re.M)
            if not c:
                sys.exit("no GAME() line for %s" % name)
            return dict(year=c.group(1), parent=c.group(2), machine=c.group(3), inputs=c.group(4), init=c.group(5),
                        rot=0, maker=c.group(6), title=c.group(7))
        return dict(year=m.group(1), parent=m.group(2), machine=m.group(3), inputs=m.group(4), init=m.group(5),
                    rot=int(m.group(6)[3:]), maker=m.group(7), title=m.group(8))

    def roms(self, name):
        m = re.search(r"ROM_START\(\s*%s\s*\)(.*?)ROM_END" % re.escape(name), self.text, re.S)
        if not m:
            sys.exit("no ROM_START for %s" % name)
        region, regsize, out = None, {}, []
        for line in m.group(1).splitlines():
            line = line.strip()
            r = re.match(r"ROM_REGION\(\s*(\w+)\s*,\s*\"(\w+)\"\s*,\s*(\w+)\s*\)", line)
            if r:
                region = r.group(2)
                regsize[region] = (int(r.group(1), 0) if r.group(1).startswith("0x") else None, r.group(3))
                continue
            r = re.match(r"(ROM_LOAD\w*)\s*\(\s*\"([^\"]+)\"\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(?:BAD_DUMP\s+)?CRC\((\w+)\)", line)
            if r:
                out.append(dict(region=region, macro=r.group(1), name=r.group(2), off=int(r.group(3), 16),
                                size=int(r.group(4), 16), crc=int(r.group(5), 16)))
                continue
            if line.startswith("ROM_CONTINUE"):
                prev = out[-1]
                a = split_args(line[line.index("(") + 1:line.rindex(")")])
                prev["size"] += int(a[1], 0)
                prev["continued"] = True
                prev["cont_off"] = int(a[0], 0)      # A6: Pang! 3 tiles continue at +4
                continue
            if line.startswith("ROM_IGNORE"):
                # A6: Pang! 3 Z80: 0x8000 used of a 128 KiB file (the rest is skipped by MAME)
                prev = out[-1]
                a = split_args(line[line.index("(") + 1:line.rindex(")")])
                prev["size"] += int(a[0], 0)
                prev["ignored"] = True
                continue
            if line.startswith("ROM_COPY"):
                if region == "stars":
                    out.append(dict(region="stars", macro="ROM_COPY"))
                continue
            if line and not line.startswith("ROM_REGION") and "ROM_" in line:
                warn("%s: ROM line not understood: %s" % (name, line))
        return out, regsize

    def port_body(self, name):
        m = re.search(r"INPUT_PORTS_START\(\s*%s\s*\)(.*?)INPUT_PORTS_END" % re.escape(name), self.text, re.S)
        return m.group(1) if m else ""

    def include_chain(self, name):
        """name and every port list it includes, depth first"""
        out, todo = [], [name]
        while todo:
            n = todo.pop(0)
            if n in out:
                continue
            out.append(n)
            todo += re.findall(r"PORT_INCLUDE\(\s*(\w+)\s*\)", self.port_body(n))
        return out

    def cpsb(self, name):
        m = re.search(r'\{"%s",\s*(\w+),\s*(\w+)' % re.escape(name), self.vtext)
        return (m.group(1), m.group(2)) if m else (None, None)

    def ports(self, name, seen=None):
        """[(port, field dict)] after PORT_INCLUDE / PORT_MODIFY, macros expanded."""
        m = re.search(r"INPUT_PORTS_START\(\s*%s\s*\)(.*?)INPUT_PORTS_END" % re.escape(name), self.text, re.S)
        if not m:
            sys.exit("no INPUT_PORTS for %s" % name)
        body = m.group(1)
        for mac, (arg, exp) in self.macros.items():
            body = re.sub(r"%s\(\s*\"[^\"]*\"\s*\)" % mac, lambda _m, e=exp: e, body)
        ports = {}
        order = []
        cur = None
        tokens = re.findall(r"(PORT_\w+)\s*\(((?:[^()]|\([^()]*\))*)\)", body)
        for ti, (tok, args) in enumerate(tokens):
            a = split_args(args)
            nxt = tokens[ti + 1] if ti + 1 < len(tokens) else ("", "")
            if tok == "PORT_INCLUDE":
                for p, fl in self.ports(a[0]):
                    if p not in ports:
                        ports[p] = []; order.append(p)
                    ports[p] = [dict(f) for f in fl]
            elif tok in ("PORT_START", "PORT_MODIFY"):
                cur = label(a[0])
                if cur not in ports:
                    ports[cur] = []; order.append(cur)
                elif tok == "PORT_START":
                    ports[cur] = []
            elif tok == "PORT_DIPNAME":
                mask, dflt = int(a[0], 0), int(a[1], 0)
                cond = None
                if nxt[0] == "PORT_CONDITION":
                    c = split_args(nxt[1])
                    cond = (label(c[0]), int(c[1], 0), c[2], int(c[3], 0))
                if cond is None:
                    ports[cur] = [f for f in ports[cur] if not (f.get("mask", 0) & mask)]
                ports[cur].append(dict(mask=mask, default=dflt, name=label(a[2]), choices=[], cond=cond))
            elif tok == "PORT_DIPSETTING":
                ports[cur][-1]["choices"].append((int(a[0], 0), label(a[1])))
            elif tok in ("PORT_DIPUNUSED", "PORT_DIPUNUSED_DIPLOC", "PORT_DIPUNKNOWN", "PORT_DIPUNKNOWN_DIPLOC"):
                mask, dflt = int(a[0], 0), int(a[1], 0)
                ports[cur] = [f for f in ports[cur] if not (f.get("mask", 0) & mask)]
                ports[cur].append(dict(mask=mask, default=dflt, name="Unused" if "UNUSED" in tok else "Unknown",
                                       choices=[(mask, "Off"), (0, "On")]))
            elif tok == "PORT_SERVICE_DIPLOC" or tok == "PORT_SERVICE":
                mask = int(a[0], 0)
                ports[cur].append(dict(mask=mask, default=mask, name="Service Mode",
                                       choices=[(mask, "Off"), (0, "On")]))
            elif tok == "PORT_BIT":
                if cur:
                    ports[cur].append(dict(bit=int(a[0], 0), what=a[2] if len(a) > 2 else ""))
        # PORT_CONDITION (e.g. Willow's debug switches, active only in test mode): keep the
        # fields whose condition holds with the default switch settings
        dflt = {}
        for p in order:
            v = 0xFF
            for f in ports[p]:
                if "mask" in f and not f.get("cond"):
                    v = (v & ~f["mask"]) | (f["default"] & f["mask"])
            dflt[p] = v
        for p in order:
            keep = []
            for f in ports[p]:
                c = f.get("cond")
                if c:
                    v = dflt.get(c[0], 0xFF) & c[1]
                    ok = (v == c[3]) if c[2] == "EQUALS" else (v != c[3]) if c[2] == "NOTEQUALS" else None
                    if ok is None:
                        warn("PORT_CONDITION %s not understood" % (c,))
                    if not ok:
                        continue
                keep.append(f)
            ports[p] = keep
        return [(p, ports[p]) for p in order]


# ------------------------------------------------------------------------------------- FB Alpha
class Fba:
    def __init__(self, path):
        self.text = open(path, encoding="latin-1").read()
        self.romdesc = {}
        for m in re.finditer(r"static struct BurnRomInfo (\w+)RomDesc\[\] = \{(.*?)\n\};", self.text, re.S):
            crcs = []
            for r in re.finditer(r'\{\s*"([^"]*)",\s*(0x[0-9a-fA-F]+),\s*(0x[0-9a-fA-F]+),\s*([^}]*)\}', m.group(2)):
                if "BRF_OPT" in r.group(4) or "NODUMP" in r.group(4):
                    continue
                crcs.append(int(r.group(3), 16))
            self.romdesc[m.group(1)] = sorted(crcs)
        self.drivers = {}
        for m in re.finditer(r"struct BurnDriver BurnDrv\w+ = \{(.*?)\};", self.text, re.S):
            b = m.group(1)
            name = re.search(r'"([^"]*)"', b).group(1)
            t = re.search(r"NULL,\s*(\w+)RomInfo,\s*\w+RomName,\s*\w+,\s*\w+,\s*(\w+)InputInfo,\s*(\w+?)(?:DIPInfo)?,\s*(\w+),", b)
            pl = re.search(r",\s*(\d+),\s*HARDWARE_", b)
            if t and pl:
                self.drivers[name] = dict(rom=t.group(1), inp=t.group(2), dip=t.group(3), init=t.group(4),
                                          players=int(pl.group(1)))
        self.config = {}
        for m in re.finditer(r'\{\s*"(\w+)"\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\d)\s*,\s*(\w+)\s*\}', self.text):
            self.config[m.group(1)] = (m.group(2), m.group(3), int(m.group(4)), m.group(5))
        self.inputs = {}
        for m in re.finditer(r"static struct BurnInputInfo (\w+)InputList\[\]\s*=\s*\{(.*?)\n\};", self.text, re.S):
            ents = re.findall(r'"(P\d) ([^"]*?)\s*"\s*,\s*(BIT_\w+)', m.group(2))
            btn = [lab for p, lab, bt in ents if p == "P1" and bt == "BIT_DIGITAL"
                   and lab.lower() not in ("coin", "start", "up", "down", "left", "right", "service")]
            self.inputs[m.group(1)] = (len(set(p for p, _, _ in ents)), btn)

    def match_name(self, name):
        return name if name in self.drivers else None

    def match(self, crcs):
        want = sorted(crcs)
        for name, d in self.drivers.items():
            if self.romdesc.get(d["rom"]) == want:
                return name
        return None


# ------------------------------------------------------------------------------------- entry
# FB Alpha inits that are DrvInit plus one engine flag, expressed as a catalog quirk
INIT_QUIRKS = {"MercsInit": "ZZC_Q_NO_BGHI",      # Cps1DisableBgHi = 1; return DrvInit();
               "Sf2jcInit": "ZZC_Q_NO_BGHI",      # A3: same body as MercsInit (FB Alpha 2012 and FBNeo)
               "TwelveMhzInit": "",               # A4: only the 12 MHz clock, = MAME cps1_12MHz
               "QadInit": "ZZC_Q_NO_BGHI",        # A4: Cps1DisableBgHi = 1; return TwelveMhzInit();
               "SfzchInit": "",                   # A4: TwelveMhzInit(); Cps = 3 (CPS Changer: CPS-1 sound kept)
               "Sf2ceInit": ""}                   # A3: only nCPS68KClockspeed = 7 MHz in FB Alpha 2012;
                                                  # the clock comes from CLOCK_OVERRIDE / MAME instead
# A3: 68000 clocks of FBNeo, which replaced FB Alpha 2012's 7 MHz Sf2ceInit: sf2ce family
# TwelveMhzInit (= MAME cps1_12MHz), sf2hf family Sf2hfInit 8.5 MHz ("game runs too fast - RN
# compared MAME/FBA to PCB ... 0 frame diff", FBNeo d_cps1.cpp)
CLOCK_OVERRIDE = {"sf2hf": 8500000, "sf2hfu": 8500000, "sf2hfj": 8500000}

MAPPER_EQUIV = {"mapper_YI22B": "mapper_YI24B", "mapper_S222B": "mapper_S224B", "mapper_WL22B": "mapper_WL24B", "mapper_CK22B": "mapper_CK24B",
                "mapper_MS22B": "mapper_MS24B", "mapper_TK24B1": "mapper_TK22B",
                # A2c: KD22B = KD29B identical; KR22B: every code KR22B maps has the KR63B address,
                # KR63B only maps more codes (blank on the 22B board) - FB Alpha uses KR63B too
                "mapper_KD22B": "mapper_KD29B", "mapper_KR22B": "mapper_KR63B",
                # A4: identical tables (cps1_mapper_eq.py): VA24B = VA63B, QAD63B (qadjr, MAME's PAL
                # dump; FB Alpha 2012 had a narrower guess "QD63B") = VA63B, SFZ63B = RCM63B
                "mapper_VA24B": "mapper_VA63B", "mapper_QAD63B": "mapper_VA63B",
                "mapper_SFZ63B": "mapper_RCM63B",
                # A6: CP1B1F (Pang! 3, MAME PAL dump) = TK263B, every code of every layer
                # (cps1_mapper_eq.py); FB Alpha 2012 used its own narrower "mapper_pang3"
                "mapper_CP1B1F": "mapper_TK263B"}

# A5: Kabuki keys of the QSound Z80 (FB Alpha kabuki.cpp / MAME kabuki.cpp), index stored in the
# catalog quirks (ZZC_Q_KABUKI_KEY) and resolved by arm/zzc_kabuki.c
KABUKI_KEYS = {"wof_decode": 1, "dino_decode": 2, "punisher_decode": 3, "slammast_decode": 4}
KABUKI_BY_INIT = {"init_wof": 1, "init_dino": 2, "init_punisher": 3, "init_slammast": 4}

STAR_BY_CRC = {}     # filled from an existing catalog (--catalog): star ROMs by CRC32


def load_star_map(path):
    for m in re.finditer(r'\{\s*"[^"]+",\s*0x[0-9A-Fa-f]+UL,\s*0x([0-9A-Fa-f]+)UL,\s*ZZC_RK_\w+,\s*\d+,\s*([12]),',
                         open(path, encoding="ascii").read()):
        STAR_BY_CRC[int(m.group(1), 16)] = int(m.group(2))


def build(mame, fba, setname, gid):
    gl = mame.game_line(setname)
    if gl["parent"] != "0":
        pass                                   # a clone (revision) of gl["parent"]
    roms, regsize = mame.roms(setname)
    files, stars = [], False
    prg_size = gfx_size = z80_size = oki_size = 0
    for r in roms:
        reg, mac = r["region"], r["macro"]
        if reg == "stars":
            stars = True
            continue
        if reg in ("aboardplds", "bboardplds", "cboardplds", "dboardplds", "user1", "plds"):
            continue
        kind = shift = None
        base = r["off"]
        if reg == "maincpu":
            if mac == "ROM_LOAD16_BYTE":
                kind = "ZZC_RK_PRG_ODD" if base & 1 else "ZZC_RK_PRG_EVEN"
                base &= ~1
                prg_size = max(prg_size, base + 2 * r["size"])
            elif mac == "ROM_LOAD16_WORD_SWAP":
                kind = "ZZC_RK_PRG_WORDS"; prg_size = max(prg_size, base + r["size"])
            elif mac == "ROM_LOAD16_WORD":
                kind = "ZZC_RK_PRG_WORDS_SWAP"; prg_size = max(prg_size, base + r["size"])
        elif reg == "gfx":
            if mac == "ROM_LOAD64_WORD":
                k = (base & 7) // 2
                kind, shift = "ZZC_RK_GFX_W", (k & 1) * 2
                if r.get("continued"):
                    # A6: Pang! 3 - one file holds both 32-bit halves: first half at +0/+2,
                    # ROM_CONTINUE at +4/+6 (MAME pang3, FB Alpha CpsLoadTilesPang)
                    if k >= 2 or r.get("cont_off") != base + 4:
                        warn("%s: tile ROM %s: ROM_CONTINUE not at +4" % (setname, r["name"]))
                    kind = "ZZC_RK_GFX_W_SPLIT"
                base = (base & ~7) + (4 if k >= 2 else 0)
            elif mac == "ROM_LOAD64_BYTE":
                k = base & 7
                kind, shift = "ZZC_RK_GFX_B", k & 3
                base = (base & ~7) + (4 if k >= 4 else 0)
        elif reg == "audiocpu" and mac == "ROM_LOAD":
            kind = "ZZC_RK_Z80"
            # classic board: one 64 KiB file, 0x8000 + CONTINUE; A5 QSound board: one 128 KiB
            # file, 0x8000 + CONTINUE(0x10000, 0x18000) - kept as the file (FB Alpha CpsZRom)
            if r.get("ignored") and r["size"] == 0x20000 and base == 0:
                pass        # A6: Pang! 3, kept whole as FB Alpha loads it (MAME: 0x8000 used)
            elif r["size"] not in (0x10000, 0x20000) or not r.get("continued") or base != 0:
                warn("%s: Z80 ROM %s is not one 64/128 KiB file loaded as 0x8000 + CONTINUE" % (setname, r["name"]))
            z80_size = max(z80_size, r["size"])
        elif reg == "qsound" and mac == "ROM_LOAD":
            kind = "ZZC_RK_QSOUND"          # A5: QSound samples, 8-bit signed, copied as is
        elif reg == "oki" and mac == "ROM_LOAD":
            kind = "ZZC_RK_OKI"
        if kind is None:
            warn("%s: %s %s in region %s: no decoding role" % (setname, mac, r["name"], reg))
            continue
        files.append(dict(r, kind=kind, shift=shift or 0, base=base))
    if "gfx" in regsize and regsize["gfx"][0]:
        gfx_size = regsize["gfx"][0]
    oki_size = regsize.get("oki", (0, ""))[0] or 0
    qs_size = regsize.get("qsound", (0, ""))[0] or 0
    qsound = gl["machine"] == "qsound"
    if qsound != (qs_size != 0):
        warn("%s: machine %s but QSound sample region of 0x%X bytes" % (setname, gl["machine"], qs_size))
    if prg_size < 0x100000:
        prg_size = 0x100000                       # the 68000 program region is 1 MiB on every CPS-1 board

    # FB Alpha driver of the same ROM set
    fname = fba.match([f["crc"] for f in files])
    fba_note = ""
    if not fname and setname in fba.drivers:
        fname = setname
        fba_note = "driver \"%s\" is another revision (other ROMs): " % setname
        warn("%s: FB Alpha 2012 has another revision under this name (ROMs differ): its config "
             "and inputs are used, check the differing ROMs are program ROMs only" % setname)
    if not fname and gl["parent"] != "0":
        pf = fba.match_name(gl["parent"])
        if pf:
            warn("%s: not in FB Alpha 2012: MAME config, inputs of the parent %s" % (setname, gl["parent"]))
            fba_note = "no driver for this set; inputs of the parent \"%s\" (init %s), CPS-B and mapper from MAME" % (
                pf, fba.drivers[pf]["init"])
            drv = fba.drivers[pf]
            cfg = None
            inp = fba.inputs.get(drv["inp"], (drv["players"], []))
            fname = None
    if not fname and not (gl["parent"] != "0" and fba.match_name(gl["parent"])):
        warn("%s: no FB Alpha 2012 driver has exactly this ROM set" % setname)
        drv, cfg, inp = None, None, (2, [])
        fba_note = "no driver"
    elif fname:
        drv = fba.drivers[fname]
        cfg = fba.config.get(fname)
        inp = fba.inputs.get(drv["inp"], (drv["players"], []))
        fba_note += "driver \"%s\"%s, init %s, ConfigTable %s" % (fname, "" if fba_note else " (same ROM set by CRC32)",
                    drv["init"], "%s/%s" % (cfg[0], cfg[1]) if cfg else "?")
        if drv["init"] != "DrvInit" and drv["init"] not in INIT_QUIRKS:
            warn("%s: FB Alpha uses %s, not DrvInit: read it before using this entry" % (setname, drv["init"]))
    cpsb, mapper = mame.cpsb(setname)
    mapper_note = ""
    if mapper in MAPPER_EQUIV:
        # MAME names the PAL of the 8-bit ROM board (22B) and the 16-bit one (24B) apart; the
        # tables give the same tile address for every code and layer (checked exhaustively by
        # tools/cps1_mapper_eq.py), and the engine (FB Alpha 2012) only has the second one
        mapper_note = "%s (MAME) = %s, same tile addresses" % (mapper, MAPPER_EQUIV[mapper])
        mapper = MAPPER_EQUIV[mapper]
    if cfg and (cfg[0], cfg[1]) != (cpsb, mapper):
        warn("%s: MAME %s/%s but FB Alpha %s/%s" % (setname, cpsb, mapper, cfg[0], cfg[1]))
    if cfg and cfg[2]:
        stars = True
    if stars:
        for f in files:
            f["star"] = STAR_BY_CRC.get(f["crc"], 0)
        if sorted(f["star"] for f in files if f["star"]) != [1, 2]:
            warn("%s: star field - give the two star ROMs (star = 1 / 2) by hand" % setname)
    kabuki = 0
    if cfg and cfg[3] != "NULL":
        kabuki = KABUKI_KEYS.get(cfg[3], 0)
        if not kabuki or not qsound:
            warn("%s: Kabuki %s not known / not on a QSound machine" % (setname, cfg[3]))
    elif qsound:
        # no FB Alpha config for this set (revision of a parent): MAME init_<parent> names the key
        kabuki = KABUKI_BY_INIT.get(gl["init"], 0)
        if not kabuki:
            warn("%s: QSound set without a known Kabuki key (init %s)" % (setname, gl["init"]))
    # A5: MAME qsound machine = cps1_12MHz + Z80 8 MHz (verified on pcb) + QSound, no YM2151/OKI
    # A6: MAME pang3 machine = cps1_12MHz + a 93C46 (64 x 16) EEPROM at 0x80017B; init_pang3
    # decrypts the program above 0x80000
    pang3 = gl["machine"] == "pang3"
    clock = CLOCK_OVERRIDE.get(setname) or {"cps1_10MHz": 10000000, "cps1_12MHz": 12000000,
                                            "qsound": 12000000, "pang3": 12000000}.get(gl["machine"])
    if clock is None:
        warn("%s: machine %s is not a plain CPS-1" % (setname, gl["machine"]))
        clock = 10000000
    rot = {0: "ZZC_ROT_0", 90: "ZZC_ROT_90", 270: "ZZC_ROT_270"}.get(gl["rot"], "ZZC_ROT_0")

    # DIPs
    dips, dflt = [], [0xFF, 0xFF, 0xFF]
    four_way = False
    for port, fields in mame.ports(gl["inputs"]):
        for f in fields:
            if "bit" in f and "PORT_4WAY" in f.get("what", ""):
                four_way = True
        if port not in ("DSWA", "DSWB", "DSWC"):
            continue
        bank = "ABC".index(port[3])
        for f in fields:
            if "mask" not in f:
                continue
            dflt[bank] = (dflt[bank] & ~f["mask"]) | (f["default"] & f["mask"])
            dips.append((bank, f))
    # GUI list: bank order, switches marked unused/unknown left out (their default bits stay in
    # dip_default, so the hardware sees exactly the MAME defaults)
    dips = sorted([d for d in dips if d[1]["name"] not in ("Unused", "Unknown")], key=lambda d: d[0])
    body = "\n".join(l for l in mame.text.split("\n"))
    if re.search(r"INPUT_PORTS_START\(\s*%s\s*\).*?PORT_4WAY" % re.escape(gl["inputs"]), body, re.S):
        pass
    # 4-way is declared in an included port list (cps1_2b_4way)
    chain = mame.include_chain(gl["inputs"])
    if any("4way" in c for c in chain) or any(mame.port_body(c) and "PORT_4WAY" in mame.port_body(c) for c in chain):
        four_way = True
    # FB Alpha's defaults for the same switches (its DIPList stores ~raw): differences are
    # reported, MAME's value is kept (documented choice, see docs/TECHNICAL_NOTES.md)
    if drv:
        dm = re.search(r"static struct BurnDIPInfo %sDIPList\[\]\s*=\s*\{(.*?)\n\};" % re.escape(drv["dip"]), fba.text, re.S)
        if dm:
            fd = [int(x, 16) for x in re.findall(r"\{\s*0x[0-9a-fA-F]+,\s*0xff,\s*0xff,\s*(0x[0-9a-fA-F]+)", dm.group(1))[:3]]
            if len(fd) == 3:
                fraw = [(~v) & 0xFF for v in fd]
                if fraw != dflt:
                    warn("%s: DIP defaults MAME %s, FB Alpha %s (MAME kept)" % (setname,
                         " ".join("%02X" % v for v in dflt), " ".join("%02X" % v for v in fraw)))
    diff_idx = next((i for i, (b, f) in enumerate(dips) if f["name"].lower().startswith("difficulty")), -1)

    players, labels = inp
    # wired buttons: the MAME base port list the game includes; used buttons: the FB Alpha
    # labels that name an action (generic "Fire 3" / "Button 3" = wired but not used)
    base = next((c for c in chain if re.match(r"cps1_\d+b", c)), "")
    inc = base
    wired = 6 if "6b" in base else 3 if "3b" in base else 2 if "2b" in base else 4 if "4b" in base else len(labels)
    if not inc:
        warn("%s: no PORT_INCLUDE of a cps1_Nb list, wired buttons taken from FB Alpha" % setname)
    named = [l for l in labels if not re.match(r"^(Fire|Button) \d$", l)]
    used_labels = named if named else labels
    labels = used_labels + ["Button %d" % (i + 1) for i in range(len(used_labels), wired)]
    used = len(used_labels)
    if used > wired:
        # A4: the quiz games include cps1_3b but use a 4th button on bit 7 (FB Alpha "Answer 4")
        wired = used
    out = []
    # C identifiers cannot start with a digit: 3wonders -> threewonders (A2a), others -> c<set>
    v = setname if not setname[0].isdigit() else (
        setname.replace("3", "three", 1) if setname.startswith("3wonders") else "c" + setname)
    out.append("/* ===========================================================================================")
    out.append(" * %s - MAME / FB Alpha set \"%s\"%s." % (gl["title"], setname, " (parent)" if gl["parent"] == "0" else ""))
    out.append(" *   MAME cps1.cpp   : ROM_START( %s ), %s, INPUT_PORTS_START( %s ), %s" % (setname, gl["machine"], gl["inputs"], "ROT%d" % gl["rot"]))
    out.append(" *   MAME cps1_v.cpp : {\"%s\", %s, %s}" % (setname, cpsb, mapper))
    out.append(" *   FB Alpha 2012   : %s" % fba_note)
    if mapper_note:
        out.append(" *   Mapper: %s." % mapper_note)
    out.append(" *   Catalog data generated with tools/cps1_catalog_gen.py.")
    out.append(" * =========================================================================================== */")
    out.append("static const zzc_rom_t %s_roms[] = {" % v)
    for f in files:
        out.append('    { %-14s 0x%06XUL, 0x%08xUL, %-21s %d, %d, 0, 0x%06XUL },'
                   % ('"%s",' % f["name"], f["size"], f["crc"], f["kind"] + ",", f["shift"], f.get("star", 0), f["base"]))
    out[-1] = out[-1].rstrip(",")
    out.append("};")
    for i, (b, f) in enumerate(dips):
        ch = ", ".join('{ 0x%02x, "%s" }' % (val, lab.replace('"', "'")) for val, lab in f["choices"])
        out.append("static const zzc_dip_choice_t %s_dip%d[] = { %s };" % (v, i, ch))
    out.append("static const zzc_dip_t %s_dips[] = {" % v)
    for i, (b, f) in enumerate(dips):
        out.append('    { %-32s %d, 0x%02x, %d, %s_dip%d },' % ('"%s",' % f["name"].replace('"', "'"), b, f["mask"],
                                                              len(f["choices"]), v, i))
    out[-1] = out[-1].rstrip(",")
    out.append("};")
    quirks = []
    if drv and INIT_QUIRKS.get(drv["init"]):
        quirks.append(INIT_QUIRKS[drv["init"]])
    if stars:
        quirks.append("ZZC_Q_STARS")
    if four_way:
        quirks.append("ZZC_Q_4WAY")
    if qsound:
        quirks += ["ZZC_Q_KABUKI", "ZZC_Q_EEPROM", "ZZC_Q_KABUKI_KEY(%d)" % kabuki]
    if pang3:
        quirks.append("ZZC_Q_EEPROM")
        if gl["init"] == "init_pang3":
            quirks.append("ZZC_Q_PRG_ENCRYPTED")
        elif gl["init"] != "init_pang3b":
            warn("%s: pang3 machine with init %s" % (setname, gl["init"]))
    lab = ['"%s"' % l for l in labels[:6]] + ["0"] * (6 - min(6, len(labels)))
    # region: first word of the title's parentheses for a parent ("World"), all of it for a
    # revision ("USA 900112", "Japan 901120, 88622B-3 ROM board") so revisions can be told apart
    pm = re.search(r"\(([^)]*)\)", gl["title"])
    region = (pm.group(1) if gl["parent"] != "0" else pm.group(1).split(",")[0].split(" ")[0]) if pm else "?"
    entry = []
    entry.append("    {")
    entry.append('        0x%08XUL, "%s", %s, "%s", "%s", "%s", "%s",' % (gid, setname,
                 '"%s"' % gl["parent"] if gl["parent"] != "0" else "0", gl["title"].split(" (")[0].replace('"', "'"),
                 gl["year"], gl["maker"], region))
    ports = {3: "ZZC_PORTS_CPS1_3P", 4: "ZZC_PORTS_CPS1_4P"}.get(players, "ZZC_PORTS_CPS1_2P")
    if wired == 4 or (used == 4 and wired < 4):
        # A4: quiz games, answer 4 on bit 7 of the player ports (FB Alpha QadInputList CpsInp001+7)
        ports = "ZZC_PORTS_CPS1_4B"
    if gl["inputs"] == "sfzch":
        # A4: CPS Changer pad (MAME INPUT_PORTS sfzch, FB Alpha SfzchInputList): no coin
        ports = "ZZC_PORTS_CHANGER"
    elif wired == 6:
        # A3: kicks on the CPS-B "in2" port (MAME in2_addr 0x36): 0x800177 on a B-board whose
        # registers sit at 0x800140; the CPS-B-18 sits at the 0x8001C0 mirror (ID at 0x1D0,
        # in2_addr 0x3c) -> 0x8001FD (FBNeo Sf2ueInputList, CpsInp1fd)
        ports = "ZZC_PORTS_CPS1_6B_1FD" if cpsb == "CPS_B_18" else "ZZC_PORTS_CPS1_6B"
    if qsound:
        # A5: P3 / P4 at 0xF1C001 / 0xF1C003 (FB Alpha CpsInpc001 / CpsInpc003, MAME IN2 / IN3);
        # A6: the CPS Changer version (wofch, INPUT_PORTS wofch = sfzch) keeps the Changer pad
        if "sfzch" not in mame.include_chain(gl["inputs"]):
            ports = "ZZC_PORTS_QSOUND"
        else:
            ports = "ZZC_PORTS_CHANGER"
        # eeprom field: size in 16-bit words - 93C46 as 128 x 8 bits = 64 words
        entry.append("        ZZC_BOARD_CPS1_QSOUND, ZZC_SND_QSOUND, %s, 64," % ports)
    else:
        # A6: Pang! 3, 93C46 as 64 x 16 bits = 64 words
        entry.append("        ZZC_BOARD_CPS1, ZZC_SND_Z80_YM2151_OKI, %s, %d," % (ports, 64 if pang3 else 0))
    entry.append("        CAT_%s, CAT_%s, %s," % (cpsb, mapper, " | ".join(quirks) if quirks else "0UL"))
    if qsound:
        entry.append("        %dUL, %dUL, 8000000UL, 0UL, 0UL, 0," % (clock, clock * 134144 // 8000000))
    else:
        entry.append("        %dUL, %dUL, 3579545UL, 3579545UL, 1000000UL, 1," % (clock, clock * 134144 // 8000000))
    entry.append("        8000000UL, 512, 262, 384, 224, %s," % rot)
    entry.append("        %d, %d, %d, { %s }," % (players, min(used, 6), min(wired, 6), ", ".join(lab)))
    entry.append("        0x%08XUL, 0x%08XUL, 0x%08XUL, 0x%08XUL, 0x%08XUL," % (prg_size, gfx_size, z80_size, oki_size, qs_size))
    entry.append("        { 0x%02X, 0x%02X, 0x%02X }, %d," % (dflt[0], dflt[1], dflt[2], diff_idx))
    entry.append("        (zzc_cat_u8)(sizeof(%s_dips) / sizeof(%s_dips[0])), %s_dips," % (v, v, v))
    entry.append("        (zzc_cat_u8)(sizeof(%s_roms) / sizeof(%s_roms[0])), %s_roms" % (v, v, v))
    entry.append("    }")
    return "\n".join(out), "\n".join(entry), (cpsb, mapper)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mame", required=True)
    ap.add_argument("--mamev", required=True)
    ap.add_argument("--fba", required=True)
    ap.add_argument("--catalog", help="existing arm/zzc_catalog.c: star ROMs are taken from it by CRC32")
    ap.add_argument("games", nargs="+", help="id:set, e.g. 0x103:ffight")
    a = ap.parse_args()
    if a.catalog:
        load_star_map(a.catalog)
    mame, fba = Mame(a.mame, a.mamev), Fba(a.fba)
    tables, entries, ids = [], [], set()
    for g in a.games:
        gid, name = g.split(":")
        t, e, ids_ = build(mame, fba, name, int(gid, 0))
        tables.append(t); entries.append(e); ids.add(ids_)
    print("\n\n".join(tables))
    print("\n/* ---- entries ---- */")
    print(",\n".join(entries))
    print("\n/* CPS-B / mapper constants used: %s */" % ", ".join(sorted(set(x for p in ids for x in p))))
    for w in warnings:
        print("WARNING:", w, file=sys.stderr)


if __name__ == "__main__":
    main()
