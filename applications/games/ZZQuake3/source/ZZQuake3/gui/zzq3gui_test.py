#!/usr/bin/env python3
#
# zzq3gui_test.py - ZZQuake3GUI: run zzq3gui_logic.c (rules, checks,
# ToolTypes, command line, failure report) as real 68020 code, outside
# the Amiga.
#
#   usage: zzq3gui_test.py <gui dir> <launcher host/main.c> <work dir>
#
# This is a TEST. It is not part of the GUI.
#
# 1. zzq3gui_test.c + zzq3gui_logic.c, compiled with
#    m68k-linux-gnu-gcc -m68020 (32-bit long, big endian), run with
#    qemu-m68k: the checks print PASS / FAIL.
# 2. The command lines it prints are split the way the startup code of
#    an Amiga C program splits them (spaces, an argument in double
#    quotes kept whole) and compared with the expected arguments.
# 3. Every option of those command lines must be one the launcher knows:
#    each one is looked for in the option loop of host/main.c
#    (strcmp / strncmp on its text).
# 4. Every integer conversion of a printf in the GUI is %ld / %lu / %lx
#    (RawDoFmt of amiga.lib reads 16 bits for a plain %d).
#
# Needs: m68k-linux-gnu-gcc, qemu-m68k. ASCII only.

import os
import re
import subprocess
import sys

gui, launcher_src, work = sys.argv[1], sys.argv[2], os.path.abspath(sys.argv[3])
os.makedirs(work, exist_ok=True)
exe = os.path.join(work, "zzq3gui_test")
subprocess.check_call(["m68k-linux-gnu-gcc", "-m68020", "-std=gnu99", "-O2", "-Wall", "-Wextra",
                       "-Wno-stringop-truncation", "-Wno-format-truncation", "-static", "-o", exe,
                       os.path.join(gui, "zzq3gui_test.c"), os.path.join(gui, "zzq3gui_logic.c")])
r = subprocess.run(["qemu-m68k", exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
out = r.stdout.decode("latin-1")
print(out, end="")
fails = 0 if r.returncode == 0 else 1


def split_amiga(line):
    """Arguments as the startup code gives them to main(): separated by
    spaces; an argument that starts with a double quote runs to the next
    double quote, quotes removed."""
    args, i, n = [], 0, len(line)
    while i < n:
        while i < n and line[i] == " ":
            i += 1
        if i >= n:
            break
        if line[i] == '"':
            j = line.index('"', i + 1)
            args.append(line[i + 1:j])
            i = j + 1
        else:
            j = i
            while j < n and line[j] != " ":
                j += 1
            args.append(line[i:j])
            i = j
    return args


L = "Work:Games/ZZQuake3/ZZQuake3"
want = {
    "defaults": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=MP3", "NOSHOWFPS"],
    "defaults_again": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=MP3", "NOSHOWFPS"],
    "quality_fps_unit2": [L, "640", "QUALITY", "AHI", "AHIUNIT=2", "MUSIC=MP3", "SHOWFPS"],
    "fast320_paula_nomusic": [L, "320", "FAST", "PAULA", "MUSIC=NONE", "NOSHOWFPS"],
    "quality800_fps": [L, "800", "QUALITY", "AHI", "AHIUNIT=0", "MUSIC=MP3", "SHOWFPS"],
    "paula_mp3_unit1": [L, "640", "NORMAL", "PAULA", "AHIUNIT=1", "MUSIC=MP3", "NOSHOWFPS"],
    "mhi": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=MHI", "MHIDRIVER=mhiamiblaster.library", "SHOWFPS"],
    "nosound": [L, "640", "NORMAL", "NOSOUND", "MUSIC=NONE", "SHOWFPS"],
    "demo": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=MP3", "DEMO", "SHOWFPS"],
    "timedemo": [L, "640", "FAST", "NOSOUND", "MUSIC=NONE", "TIMEDEMO", "SHOWFPS"],
    "nomusic": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=NONE", "NOSHOWFPS"],
    "cap30": [L, "640", "NORMAL", "AHI", "AHIUNIT=0", "MUSIC=MP3", "NOSHOWFPS", "MAXFPS=30"],
    "demo_cap20": [L, "640", "QUALITY", "AHI", "AHIUNIT=0", "MUSIC=MP3", "DEMO", "NOSHOWFPS", "MAXFPS=20"],
}
seen = {}
for line in out.splitlines():
    if line.startswith("CMD "):
        _, name, rest = line.split(" ", 2)
        seen[name] = split_amiga(rest)
for name, args in want.items():
    got = seen.get(name)
    if got != args:
        print("  FAIL command line %s: %r, expected %r" % (name, got, args))
        fails += 1
    else:
        print("  PASS command line %s" % name)

# every option is one the launcher knows
src = open(launcher_src, encoding="latin-1").read()
loop = src[src.index("for(int i=1;i<argc;i++) {"):src.index('else { puts("Usage:')]
exact = set(re.findall(r'!strcmp\(argv\[i\],"([^"]+)"\)', loop))
prefix = set(re.findall(r'!strncmp\(argv\[i\],"([^"]+)",\d+\)', loop))
bad = []
for name, args in seen.items():
    for a in args[1:]:
        if a in exact:
            continue
        if any(a.startswith(p) and p.endswith("=") for p in prefix):
            continue
        bad.append("%s: %s" % (name, a))
if bad:
    for b_ in bad:
        print("  FAIL option unknown to the launcher: %s" % b_)
    fails += 1
else:
    print("  PASS every option is in the option loop of the launcher")
if "DREAMCAST" in exact:
    print("  FAIL the launcher still takes DREAMCAST")
    fails += 1
else:
    print("  PASS NORMAL replaces DREAMCAST in the launcher")

bad = []
for f in ("ZZQuake3GUI.c", "zzq3gui_logic.c"):
    for n, line in enumerate(open(os.path.join(gui, f)), 1):
        if "printf" not in line and "ZQ_FAIL" not in line:
            continue
        for m in re.finditer(r'%[-+ 0#]*[0-9*]*(\.[0-9*]+)?(l?)([diuxXc])', line):
            if m.group(2) != "l" or m.group(1):
                bad.append("%s:%d: %s" % (f, n, m.group(0)))
        if re.search(r'%[-+ 0#]*[0-9]*\.\*', line):
            bad.append("%s:%d: %%.* (unknown to RawDoFmt)" % (f, n))
if bad:
    for b_ in bad:
        print("  FAIL %s" % b_)
    fails += 1
else:
    print("  PASS every integer conversion is %ld / %lu / %lx")
print("RESULT: %s" % ("all checks passed" if fails == 0 else "%d failure(s)" % fails))
sys.exit(1 if fails else 0)
