"""1.0: tools/prepare_q3_data.py - finds baseq3 in an installation (any case,
any depth), refuses a CD installation without the 1.32 point release and the
demo, copies pak0..pak8 to <out>/baseq3 and makes the MP3 music through
q3music_to_mp3 (here with a copying "encoder")."""
import importlib, io, os, sys, tempfile, zipfile, contextlib
from pathlib import Path
root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
prep = importlib.import_module("prepare_q3_data")

def make_install(base, paks=9, upper=False):
    b = base / ("Quake III/BASEQ3" if upper else "Quake III/baseq3")
    b.mkdir(parents=True)
    for i in range(paks):
        name = ("PAK%d.PK3" if upper else "pak%d.pk3") % i
        with zipfile.ZipFile(str(b / name), "w") as z:
            z.writestr("readme%d.txt" % i, "x" * 100)
            if i == 0:
                z.writestr("music/sonic1.wav", b"RIFF" + b"\0" * 64)
                z.writestr("music/fla22k_02.wav", b"RIFF" + b"\0" * 64)
    return base / "Quake III"

def run(argv):
    sys.argv = ["prepare_q3_data.py"] + argv
    out = io.StringIO()
    code = 0
    try:
        with contextlib.redirect_stdout(out):
            prep.main()
    except SystemExit as e:
        code = e.code
    return code, out.getvalue()

with tempfile.TemporaryDirectory() as t:
    t = Path(t)
    inst = make_install(t / "a", upper=True)
    prep.DEMO_PAK0_MAX = 0
    prep.RETAIL_PAK0_SIZE = (inst / "BASEQ3/PAK0.PK3").stat().st_size
    code, out = run([str(inst), "--out", str(t / "out"), "--encoder", "cp {src} {dst}"])
    assert code in (0, None), (code, out)
    b = t / "out/baseq3"
    assert all((b / ("pak%d.pk3" % i)).is_file() for i in range(9)), out
    assert (b / "music/sonic1.mp3").is_file() and (b / "music/fla22k_02.mp3").is_file(), out
    assert "Copy the baseq3 drawer to the Amiga" in out
    # again: paks kept, not copied twice
    code, out = run([str(inst), "--out", str(t / "out"), "--no-music"])
    assert "kept    pak0.pk3" in out and "copying" not in out, out
    # CD without point release
    cd = make_install(t / "b", paks=1)
    code, out = run([str(cd), "--out", str(t / "out2")])
    assert isinstance(code, str) and "1.32 point release" in code, code
    # the demo
    prep.DEMO_PAK0_MAX = 10 ** 9
    code, out = run([str(inst), "--out", str(t / "out3")])
    assert isinstance(code, str) and "demo" in code, code
print("prepare_q3_data: OK")
