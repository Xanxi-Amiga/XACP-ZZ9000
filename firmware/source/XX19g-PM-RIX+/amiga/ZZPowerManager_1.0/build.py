from pathlib import Path
import hashlib
import subprocess
import sys
import struct
import zipfile

P = Path(__file__).resolve().parent
M68K = "C:/amiga-gcc/bin/m68k-amigaos-gcc"
exe = P / "ZZPowerManagerGUI"
icon = P / "ZZPowerManagerGUI.info"
log = P / "BUILD_LOG.txt"
for path in (exe, P / "SHA256SUMS.txt", P / "BUILD_REVIEW.zip", log):
    if path.exists():
        path.unlink()
cmd = [M68K, "-m68000", "-msoft-float", "-mcrt=nix20", "-std=gnu99",
       "-O2", "-Wall", "-Wextra", "src/gui.c", "src/pm_engine.c", "-o", exe.name]
try:
    proc = subprocess.run(cmd, cwd=P, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, errors="replace")
except OSError as exc:
    log.write_text(str(exc) + "\n", encoding="utf-8")
    raise SystemExit("Cannot start configured 68k compiler: " + str(exc))
log.write_text(repr(cmd) + "\n" + proc.stdout + "\nexit=" + str(proc.returncode) + "\n", encoding="utf-8")
print(proc.stdout, end="")
if proc.returncode:
    raise SystemExit(proc.returncode)
subprocess.run([sys.executable, "make_icon.py"], cwd=P, check=True)
data = exe.read_bytes()
if len(data) < 1000 or struct.unpack_from(">I", data)[0] != 0x3F3:
    raise SystemExit("Unexpected output: not an Amiga HUNK executable.")
manifest = "".join(hashlib.sha256(q.read_bytes()).hexdigest() + "  " + q.name + "\n" for q in (exe, icon))
(P / "SHA256SUMS.txt").write_text(manifest, encoding="ascii")
with zipfile.ZipFile(P / "BUILD_REVIEW.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for q in (exe, icon, log, P / "SHA256SUMS.txt"):
        z.write(q, q.name)
print("SUCCESS: ZZPowerManagerGUI + ZZPowerManagerGUI.info")
print(manifest, end="")
