"""B3e: ZZQuake3GUI - its logic (rules, checks, ToolTypes, command lines
checked against the option loop of host/main.c) and a scripted Workbench
session of the window, both as 68020 code under qemu-m68k."""
import os, subprocess, sys, tempfile
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
gui = os.path.join(root, "gui")
with tempfile.TemporaryDirectory() as w:
    r1 = subprocess.run([sys.executable, "-I", os.path.join(gui, "zzq3gui_test.py"), gui,
                         os.path.join(root, "host", "main.c"), os.path.join(w, "t")],
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    r2 = subprocess.run([sys.executable, "-I", os.path.join(gui, "zzq3gui_sim.py"), gui, os.path.join(w, "s")],
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
for r in (r1, r2):
    out = r.stdout.decode("latin-1")
    if r.returncode:
        print(out)
        raise SystemExit("ZZQuake3GUI test failed")
    print(out.strip().splitlines()[-1])
print("B3e GUI: OK")
