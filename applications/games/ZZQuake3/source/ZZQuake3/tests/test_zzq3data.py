"""1.0: tools/zzq3data (ZZQ3Data.exe) - built natively with the Linux LAME when
/tmp/lameinst_l exists, run on a fake installation: pak0..pak8
copied, music of the last pak that holds a track, mono turned to stereo, MP3
22050 Hz; a CD installation without the point release refused. Without the
library, checks only that the sources and the prebuilt program are there."""
import os, subprocess, sys, tempfile, zipfile, wave, struct, io, math
from pathlib import Path
root = Path(__file__).resolve().parents[1]
z = root / "tools/zzq3data"
for f in ("zzq3data.c", "build.sh", "README.txt", "ZZQ3Data.exe", "lame-3.100-src.zip", "miniz/miniz_zip.c", "miniz/LICENSE"):
    assert (z / f).is_file(), f
lame = Path("/tmp/lameinst_l")
if not (lame / "lib/libmp3lame.a").is_file():
    print("zzq3data: files OK (no LAME library here, not built)"); sys.exit(0)
def wav(rate, ch, secs):
    b = io.BytesIO(); w = wave.open(b, "wb"); w.setnchannels(ch); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes(b"".join(struct.pack("<" + "h" * ch, *([int(8000 * math.sin(i / 7.0))] * ch)) for i in range(int(rate * secs))))
    w.close(); return b.getvalue()
with tempfile.TemporaryDirectory() as t:
    t = Path(t); exe = t / "zzq3data"
    src = [str(z / "zzq3data.c")] + [str(z / "miniz" / f) for f in ("miniz.c", "miniz_tdef.c", "miniz_tinfl.c", "miniz_zip.c")]
    subprocess.check_call(["gcc", "-O2", "-DDEMO_PAK0_MAX=0L", "-I" + str(z / "miniz"), "-I" + str(lame / "include"), "-o", str(exe)]
                          + src + [str(lame / "lib/libmp3lame.a"), "-lm"])
    b = t / "Quake III/BASEQ3"; b.mkdir(parents=True)
    for i in range(9):
        with zipfile.ZipFile(str(b / ("PAK%d.PK3" % i)), "w") as zf:
            zf.writestr("x.txt", "x")
            if i == 0:
                zf.writestr("music/sonic1.wav", wav(22050, 2, 2)); zf.writestr("music/win.wav", wav(22050, 1, 1))
            if i == 8:
                zf.writestr("music/sonic1.wav", wav(22050, 2, 1))
    r = subprocess.run([str(exe), "--batch", "--out", str(t / "out"), str(t / "Quake III")], stdout=subprocess.PIPE, universal_newlines=True)
    assert r.returncode == 0, r.stdout
    o = t / "out/baseq3"
    assert all((o / ("pak%d.pk3" % i)).is_file() for i in range(9))
    m1, m2 = (o / "music/sonic1.mp3").read_bytes(), (o / "music/win.mp3").read_bytes()
    assert 9000 < len(m1) < 16000, len(m1)                # 1 s at 96 kbit/s: pak8 won
    assert 9000 < len(m2) < 16000, len(m2)                # 1 s, mono source
    for m in (m1, m2):
        h = m[0:4]
        assert h[0] == 0xFF and (h[1] & 0xE0) == 0xE0     # MPEG frame sync
        assert (h[1] >> 3) & 3 == 2                       # MPEG-2 (22.05 kHz family)
        assert (h[2] >> 2) & 3 == 0                       # 22050 Hz
        assert (h[3] >> 6) != 3                           # not mono
    cd = t / "cd/baseq3"; cd.mkdir(parents=True)
    (cd / "pak0.pk3").write_bytes((b / "PAK0.PK3").read_bytes())
    r = subprocess.run([str(exe), "--batch", str(t / "cd")], stdout=subprocess.PIPE, universal_newlines=True)
    assert r.returncode == 1 and "1.32 point release" in r.stdout, r.stdout
print("zzq3data: OK")
