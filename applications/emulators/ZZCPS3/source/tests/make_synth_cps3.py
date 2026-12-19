#!/usr/bin/env python3
"""
make_synth_cps3.py - a SYNTHETIC CPS-3 ROM set for the host test (tests/run_host_test.sh).

No Capcom data: every file is generated here, with the names and sizes of a catalog entry
(default "sfiii3"; the CRC32 do not match: the host test builds the blob sources with the CRC
check off and matches the files on the hint of their name).

  - the program SIMMs (simm1.0 - simm1.3) hold a small SH-2 program, assembled below and
    encrypted with the keys of the game as the board expects (FBNeo cps3_mask; the keys and
    the speed-up addresses are read from the game's init function in FBNeo's d_cps3.cpp): the
    driver decrypts it, starts it at its reset vector and gives it its interrupts. For the
    game FBNeo calls "special" (2nd Impact) only the instructions are encrypted: the board
    reads its data from the SIMMs as they are;
  - simm3.0 / simm3.1 hold a square wave for the sound chip (RomUser, byte interleaved);
  - every other file is zero; the BIOS is not executed (FBNeo starts the game program).

The program:
  - palette 0 = blue (the whole picture: the full-screen zoom register is never set, so every
    pixel comes from the first entry of the screen), palette 1 = green;
  - one 8 x 8 tile of colour 1 in the text layer at tile (10, 10): pixels 80..87 x 80..87;
  - voice 0 of the sound chip looping over the square wave;
  - interrupts 12 (each frame) and 10 acknowledged; on 12 it reads the player inputs and makes
    palette 0 red while player 1 holds button 1 (light punch), blue otherwise, and counts the
    frames in main RAM;
  - between interrupts it waits on the read that FBNeo's speed-up of the game watches (for
    3rd Strike: RAM 0x0200d794 read from PC 0x06000884), so the interpreter burns the rest of
    the slice.

usage: make_synth_cps3.py <output drawer> [set]
ASCII only.
"""
import re
import sys
from pathlib import Path


def game_params(root, setname):
    """keys, 'special' flag and speed-up addresses of a set, from its FBNeo init function"""
    drv = (root / "arm/fbneo/burn/drv/cps3/d_cps3.cpp").read_text(encoding="latin-1")
    m = re.search(r'struct BurnDriver BurnDrv\w+ = \{\s*"%s",(.*?)\n\};' % re.escape(setname), drv, re.S)
    if not m:
        sys.exit("make_synth_cps3: no driver entry for %s" % setname)
    inits = re.findall(r'\b(\w+Init)\b', m.group(1))
    if len(inits) != 1:
        sys.exit("make_synth_cps3: init function of %s not found" % setname)
    body = re.search(r'static INT32 %s\(\)\s*\{(.*?)\n\}' % inits[0], drv, re.S).group(1)
    val = lambda name: int(re.search(r'%s\s*=\s*(0x[0-9a-fA-F]+|\d+);' % name, body).group(1), 0)
    return {"init": inits[0], "key1": val("cps3_key1"), "key2": val("cps3_key2"),
            "special": val("cps3_isSpecial"), "ram": val("cps3_speedup_ram_address"),
            "code": val("cps3_speedup_code_address")}


def rotl(v, n):
    return ((v << n) | (v >> (16 - n))) & 0xffff


def rotxor(val, x):
    res = (val + rotl(val, 2)) & 0xffff
    return (rotl(res, 4) ^ (res & (val ^ x))) & 0xffff


def cps3_mask(address, key1, key2):
    address = (address ^ key1) & 0xffffffff
    val = (address & 0xffff) ^ 0xffff
    val = rotxor(val, key2 & 0xffff)
    val = (val ^ (address >> 16) ^ 0xffff) & 0xffff
    val = rotxor(val, key2 >> 16)
    val = (val ^ (address & 0xffff) ^ (key2 & 0xffff)) & 0xffff
    return val | (val << 16)


class Asm:
    """two-pass SH-2 assembler for the few instructions the program needs"""

    def __init__(self):
        self.items = []           # (addr, kind, payload)
        self.labels = {}
        self.pc = 0

    def org(self, a):
        self.pc = a

    def label(self, name):
        self.labels[name] = self.pc

    def op(self, fn):
        self.items.append((self.pc, 2, fn))
        self.pc += 2

    def long(self, v):
        assert self.pc % 4 == 0
        self.items.append((self.pc, 4, v))
        self.pc += 4

    def align4(self):
        if self.pc % 4:
            self.op(lambda pc, L: 0x0009)

    def build(self):
        image = {}
        data = set()              # addresses of the 32-bit data words
        for addr, size, payload in self.items:
            assert addr not in image, hex(addr)
            if size == 2:
                image[addr] = payload(addr, self.labels)
            else:
                v = payload(self.labels) if callable(payload) else payload
                image[addr] = (v >> 16) & 0xffff
                image[addr + 2] = v & 0xffff
                data.add(addr)
        return image, data


def lab(L, x):
    return L[x] if isinstance(x, str) else x


def MOVL_PC(target, n):          # MOV.L @(disp,PC),Rn
    def f(pc, L):
        t = lab(L, target)
        d = (t - ((pc & ~3) + 4)) // 4
        assert t % 4 == 0 and 0 <= d < 256, (hex(pc), hex(t))
        return 0xD000 | (n << 8) | d
    return f


def BR(code, target, bits):
    def f(pc, L):
        d = (lab(L, target) - (pc + 4)) // 2
        assert -(1 << (bits - 1)) <= d < (1 << (bits - 1))
        return code | (d & ((1 << bits) - 1))
    return f


def fixed(v):
    return lambda pc, L: v


CONST = {"PAL0": 0x04080000, "PAL1": 0x04080002, "BLUE": 0x7C00, "GREEN": 0x03E0, "RED": 0x001F,
         "TILE": 0x05048040, "ONES": 0x11111111, "MAPA": 0x05042A28, "MAPV": 0x00010000,
         "ACK12": 0x05100000, "ACK10": 0x05110000, "INP": 0x05000002,
         "CNT": 0x02001000}


def program(speed_ram, speed_code):
    a = Asm()
    CONST["SPEED"] = speed_ram
    R = lambda f: a.op(f)

    def pool(tag, names):                    # MOV.L @(disp,PC) only reaches forward
        a.align4()
        for n in names:
            a.label(n + tag)
            a.long(CONST[n])

    # ---- vector table at the start of the program (VBR = 0x06000000) ----
    a.org(0x06000000)
    for v in range(128):
        if v == 0:
            a.long(lambda L: L["start"])
        elif v == 1:
            a.long(0x0207FF00)                  # stack: top of main RAM
        elif v == 69:
            a.long(lambda L: L["irq10"])        # 64 + 10 / 2
        elif v == 70:
            a.long(lambda L: L["irq12"])        # 64 + 12 / 2
        else:
            a.long(lambda L: L["hang"])
    a.org(0x06000300)
    a.label("hang")
    R(BR(0xA000, "hang", 12)); R(fixed(0x0009))
    # ---- start ----
    a.org(0x06000400)
    a.label("start")
    R(MOVL_PC("PAL0_s", 1)); R(MOVL_PC("BLUE_s", 2)); R(fixed(0x2121))  # mov.w r2,@r1
    R(MOVL_PC("PAL1_s", 1)); R(MOVL_PC("GREEN_s", 2)); R(fixed(0x2121))
    R(MOVL_PC("TILE_s", 1)); R(MOVL_PC("ONES_s", 2)); R(fixed(0xE310))  # mov #16,r3
    a.label("tl")
    R(fixed(0x2122))                                                     # mov.l r2,@r1
    R(fixed(0x7104))                                                     # add #4,r1
    R(fixed(0x4310))                                                     # dt r3
    R(BR(0x8B00, "tl", 8))                                               # bf tl
    R(MOVL_PC("MAPA_s", 1)); R(MOVL_PC("MAPV_s", 2)); R(fixed(0x2122))
    R(MOVL_PC("sndtab_p", 4)); R(fixed(0xE308))                          # mov #8,r3
    a.label("sl")
    R(fixed(0x6146))                                                     # mov.l @r4+,r1
    R(fixed(0x6246))                                                     # mov.l @r4+,r2
    R(fixed(0x2121))                                                     # mov.w r2,@r1
    R(fixed(0x4310))
    R(BR(0x8B00, "sl", 8))
    R(MOVL_PC("SPEED_s", 8))                                             # r8 = the watched address
    R(fixed(0xE000))                                                     # mov #0,r0
    R(fixed(0x400E))                                                     # ldc r0,sr: interrupts on
    R(MOVL_PC("idle_p", 1)); R(fixed(0x412B)); R(fixed(0x0009))          # jmp @r1 (idle), nop
    pool("_s", ("PAL0", "PAL1", "BLUE", "GREEN", "TILE", "ONES", "MAPA", "MAPV", "SPEED"))
    a.label("sndtab_p")
    a.long(lambda L: L["sndtab"])
    a.label("idle_p")
    a.long(lambda L: L["idle"])
    a.label("sndtab")                        # (register address, value) pairs, voice 0, then key on
    for reg, val in ((3, 0x0040), (5, 0x0001), (6, 0x1000), (9, 0x0040), (11, 0x0041), (14, 0x2000),
                     (15, 0x2000)):
        a.long(0x040E0000 + reg * 2)
        a.long(val)
    a.long(0x040E0200)
    a.long(0x0001)
    # ---- interrupt 12: acknowledge, inputs -> palette 0, frame counter ----
    a.org(0x06000A00)
    a.label("irq12")
    R(fixed(0x2F06)); R(fixed(0x2F16)); R(fixed(0x2F26))                # push r0, r1, r2
    R(MOVL_PC("ACK12_i", 1)); R(fixed(0x2101))                           # mov.w r0,@r1
    R(MOVL_PC("INP_i", 1)); R(fixed(0x6011))                             # mov.w @r1,r0
    R(fixed(0xC810))                                                     # tst #0x10,r0
    R(BR(0x8B00, "np", 8))                                               # bf np (bit set: not pressed)
    R(MOVL_PC("RED_i", 2))
    R(BR(0xA000, "sc", 12)); R(fixed(0x0009))
    a.label("np")
    R(MOVL_PC("BLUE_i", 2))
    a.label("sc")
    R(MOVL_PC("PAL0_i", 1)); R(fixed(0x2121))
    R(MOVL_PC("CNT_i", 1)); R(fixed(0x6012))                             # mov.l @r1,r0
    R(fixed(0x7001)); R(fixed(0x2102))                                   # add #1,r0; mov.l r0,@r1
    R(fixed(0x62F6)); R(fixed(0x61F6)); R(fixed(0x60F6))                # pop r2, r1, r0
    R(fixed(0x002B)); R(fixed(0x0009))                                   # rte; nop
    pool("_i", ("ACK12", "INP", "RED", "BLUE", "PAL0", "CNT"))
    # ---- interrupt 10: acknowledge ----
    a.org(0x06000700)
    a.label("irq10")
    R(fixed(0x2F06)); R(fixed(0x2F16))
    R(MOVL_PC("ACK10_j", 1)); R(fixed(0x2101))
    R(fixed(0x61F6)); R(fixed(0x60F6))
    R(fixed(0x002B)); R(fixed(0x0009))
    pool("_j", ("ACK10",))
    # ---- idle loop: the speed-up read two bytes before the watched PC (3rd Strike: the read
    #      at 0x06000882, PC + 2 = 0x06000884) ----
    assert speed_code % 4 in (0, 2) and (0x06000500 <= speed_code - 4 < 0x060006F0 or
                                         0x06000780 <= speed_code - 4 < 0x060009F0 or
                                         0x06000B00 <= speed_code - 4 < 0x06100000), hex(speed_code)
    a.org(speed_code - 4)
    R(fixed(0x0009))
    a.label("idle")
    assert a.pc == speed_code - 2
    R(fixed(0x6082))                                                     # mov.l @r8,r0
    R(BR(0xA000, "idle", 12)); R(fixed(0x0009))
    return a.build()


def main():
    out = Path(sys.argv[1])
    setname = sys.argv[2] if len(sys.argv) > 2 else "sfiii3"
    out.mkdir(parents=True, exist_ok=True)
    root = Path(__file__).resolve().parent.parent
    g = game_params(root, setname)
    # the catalog entry: names and sizes (tests use the order and the hint, not the CRC)
    cat = (root / "arm/zzc_catalog.c").read_text(encoding="ascii")
    head = "static const zzc_rom_t %s_roms[]" % setname
    if head not in cat:
        sys.exit("make_synth_cps3: set %s is not in the catalog" % setname)
    block = cat[cat.index(head):]
    block = block[:block.index("};")]
    files = [(m.group(1), int(m.group(2), 16)) for m in
             re.finditer(r'\{ "([^"]+)",\s*0x([0-9A-F]+)UL', block)]
    image, data = program(g["ram"], g["code"])
    # program words -> bytes of the four program SIMMs of bank 1, encrypted as the game's are
    words = {}
    for addr, half in image.items():
        w = addr & ~3
        hi, lo = words.get(w, (0, 0))
        words[w] = (half, lo) if addr % 4 == 0 else (hi, half)
    simm1 = [bytearray(0x200000) for _ in range(4)]
    for w, (hi, lo) in words.items():
        off = w - 0x06000000
        e = (hi << 16) | lo
        if not (g["special"] and w in data):
            e ^= cps3_mask(w, g["key1"], g["key2"])
        for j in range(4):
            simm1[j][off // 4] = (e >> (24 - 8 * j)) & 0xff
    wave = bytearray(0x200000)
    for k in range(32768):
        wave[k] = 100 if (k // 32) % 2 == 0 else 156          # +100 / -100, 64-byte half periods
    nprog = nwave = 0
    for name, size in files:
        m = re.search(r"simm([0-9])\.([0-9])", name)
        if m and m.group(1) == "1":
            data_b = bytes(simm1[int(m.group(2))])
            nprog += 1
        elif m and m.group(1) == "3" and m.group(2) in "01":
            data_b = bytes(wave)
            nwave += 1
        else:
            data_b = bytes(size)
        assert len(data_b) == size, name
        (out / name).write_bytes(data_b)
    if nprog != 4 or nwave != 2:
        sys.exit("make_synth_cps3: %s has %d program and %d sound files of the expected names" % (setname, nprog, nwave))
    print("make_synth_cps3: %s (%s), %d files in %s, program %d bytes" % (setname, g["init"], len(files), out, 2 * len(image)))


if __name__ == "__main__":
    main()
