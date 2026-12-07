#!/usr/bin/env python3
#
# zzq3gui_sim.py - ZZQuake3GUI: a scripted Workbench session of the
# window (ZZQuake3GUI.c, unchanged) and its logic, outside the Amiga.
#
#   usage: zzq3gui_sim.py <gui dir> <work dir>
#
# This is a TEST. It is not part of the GUI.
#
# ZZQuake3GUI.c is compiled as it is (main renamed gui_main) against
# gui/ndkstub/: small stand-in headers with the NDK 3.2 names, types and
# prototypes the window uses (not the real values). zzq3gui_sim.c plays
# every AmigaOS call: files, icon and ToolTypes, GadTools gadgets, file
# requester, System(), EasyRequest(). m68k-linux-gnu-gcc -m68020 (32-bit
# pointers, as on the Amiga), qemu-m68k.
#
# What it does NOT prove: that the window compiles with m68k-amigaos-gcc
# against the real NDK, or how it looks on Workbench.
#
# Needs: m68k-linux-gnu-gcc, qemu-m68k. ASCII only.

import os
import subprocess
import sys

gui, work = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(work, exist_ok=True)
stub = os.path.join(gui, "ndkstub")
cc = ["m68k-linux-gnu-gcc", "-m68020", "-std=gnu99", "-O1", "-Wall", "-Wextra",
      "-Wno-unused-parameter", "-Wno-pointer-sign", "-Wno-stringop-truncation", "-I" + stub, "-I" + gui]
objs = []
for src, extra in (("ZZQuake3GUI.c", ["-Dmain=gui_main"]), ("zzq3gui_logic.c", []), ("zzq3gui_sim.c", [])):
    o = os.path.join(work, src.replace(".c", ".o"))
    subprocess.check_call(cc + extra + ["-c", os.path.join(gui, src), "-o", o])
    objs.append(o)
exe = os.path.join(work, "zzq3gui_sim")
subprocess.check_call(["m68k-linux-gnu-gcc", "-static", "-o", exe] + objs)
r = subprocess.run(["qemu-m68k", exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
print(r.stdout.decode("latin-1"), end="")
sys.exit(r.returncode)
