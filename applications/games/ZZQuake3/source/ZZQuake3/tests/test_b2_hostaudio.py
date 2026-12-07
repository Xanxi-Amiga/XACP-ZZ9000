from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'hostaudio'
    subprocess.run(['cc','-std=gnu11','-O1','-Wall','-Wno-unused-function','-Wno-unused-variable','-Wno-pointer-to-int-cast','-Wno-int-to-pointer-cast','-Wno-unused-but-set-variable','-Wno-format',
                    '-I'+str(r/'tests/ndkstub'),'-I'+str(r/'include'),str(r/'tests/test_b2_hostaudio.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
