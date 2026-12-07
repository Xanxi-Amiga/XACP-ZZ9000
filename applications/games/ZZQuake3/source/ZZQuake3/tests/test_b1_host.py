from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'host'
    subprocess.run(['cc','-std=gnu11','-O2','-I'+str(r/'include'),'-I'+str(r/'vendor/ioq3/code'),str(r/'tests/test_b1_host.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],cwd=d,check=True)
