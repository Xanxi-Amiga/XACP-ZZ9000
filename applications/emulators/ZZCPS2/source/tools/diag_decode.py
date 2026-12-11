#!/usr/bin/env python3
"""
diag_decode.py - reads the RAM:ZZCPS2.diag dump written by the ZZCPS-2 blob on a fatal error
(Core1 -> staging window -> launcher) and prints the 68000 registers, the stack, the jump history
and a disassembly of the decrypted code around the jumps. Needs m68k-linux-gnu-objdump (binutils)
for the disassembly. The dump holds a small part of the user's own game program: it is for the
user's own analysis and is not part of any package.

usage: diag_decode.py ZZCPS2.diag [start-end hex ...]
"""
import struct, subprocess, sys, tempfile, os

KINDS = {1: "jump", 2: "IRQ ack", 3: "RESET instr", 4: "illegal", 5: "reset"}

def normalize(b):
    m = b[:4]
    if m == b"\x32\x47\x44\x5A":
        return b
    out = bytearray(len(b))
    if m == b"\x5A\x44\x47\x32":
        for i in range(0, len(b), 4): out[i:i+4] = b[i:i+4][::-1]
    elif m == b"\x44\x5A\x32\x47":
        for i in range(0, len(b), 2): out[i:i+2] = b[i:i+2][::-1]
    elif m == b"\x47\x32\x5A\x44":
        for i in range(0, len(b), 4): out[i:i+4] = b[i+2:i+4] + b[i:i+2]
    else:
        sys.exit("not a ZZCPS-2 diagnostic dump (marker %s)" % m.hex())
    return bytes(out)

def be_code(b, off, nwords):
    """host-order (little-endian) 16-bit words -> 68000 big-endian bytes"""
    w = struct.unpack_from("<%dH" % nwords, b, off)
    return struct.pack(">%dH" % nwords, *w)

def disasm(code, vma, lo=None, hi=None):
    with tempfile.NamedTemporaryFile(delete=False) as f:
        f.write(code)
        name = f.name
    try:
        args = ["m68k-linux-gnu-objdump", "-D", "-b", "binary", "-m", "m68k:68000",
                "--adjust-vma=0x%x" % vma]
        if lo is not None:
            args += ["--start-address=0x%x" % lo, "--stop-address=0x%x" % hi]
        r = subprocess.run(args + [name], capture_output=True, text=True)
        return "\n".join(l for l in r.stdout.splitlines() if l[:1] == " " and ":" in l)
    except FileNotFoundError:
        return "(m68k-linux-gnu-objdump not found)"
    finally:
        os.unlink(name)

def main():
    b = normalize(open(sys.argv[1], "rb").read())
    u = struct.unpack_from("<4096I", b, 0)
    print("layout %u  reason %u  frame %u" % (u[1], u[2], u[3]))
    print("D0-D7 " + " ".join("%08X" % x for x in u[4:12]))
    print("A0-A7 " + " ".join("%08X" % x for x in u[12:20]))
    print("other SP %08X  SR %04X  PC %06X" % (u[20], u[21], u[22]))
    print("jumps noted %u  IRQ acks %u  raised IRQ2/4/6 %u/%u/%u  illegal %u  exec unmapped %u last %06X  code %u bytes"
          % tuple(u[23:32]))
    print("stack at A7      : " + " ".join("%08X" % x for x in u[32:48]))
    print("stack at other SP: " + " ".join("%08X" % x for x in u[64:80]))
    print("-- history, oldest first: kind frame target A7 SR irq cycles-left --")
    for i in range(128):
        e = u[128 + i * 4: 132 + i * 4]
        if e == (0, 0, 0, 0):
            continue
        k = e[0] >> 24
        print("%-11s f%-5u %06X  A7=%08X  SR=%02Xxx irq=%u cyc=%u" %
              (KINDS.get(k, str(k)), e[0] & 0xFFFFFF, e[1], e[2], e[3] >> 24, (e[3] >> 16) & 7, e[3] & 0xFFFF))
    raw = be_code(b, 0x3000, 0x200)
    print("-- vectors as read in data space (raw ROM) --")
    for v in range(0, 0x40, 4):
        print("vec %2u @%03X = %08X" % (v // 4, v, struct.unpack_from(">I", raw, v)[0]), end="\n" if v % 16 == 12 else "   ")
    ram = be_code(b, 0x3400, 0x200)
    print("-- work RAM FFFF00-FFFFFF --")
    for o in range(0x300, 0x400, 32):
        print("%06X: %s" % (0xFFFC00 + o, ram[o:o+32].hex(" ", 2)))
    code = be_code(b, 0x1000, 0x1000)
    ranges = [tuple(int(x, 16) for x in a.split("-")) for a in sys.argv[2:]]
    if ranges:
        for lo, hi in ranges:
            print("-- decrypted %06X-%06X --" % (lo, hi))
            print(disasm(code, 0, lo, hi))
    print("-- decrypted code around the last 16 jump targets (most recent first) --")
    for i in range(16):
        t = u[0xF00 + i]
        if t == 0 and i:
            continue
        base = (t & 0xFFFFFE) - 0x20 if (t & 0xFFFFFE) >= 0x20 else 0
        print("target %06X:" % t)
        print(disasm(be_code(b, 0x3800 + i * 64, 32), base))

if __name__ == "__main__":
    main()
