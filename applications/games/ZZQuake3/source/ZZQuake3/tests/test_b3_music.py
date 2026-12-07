from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'b3music'
    subprocess.run(['cc','-std=gnu11','-O1','-Wall','-Wno-unused-function','-Wno-unused-variable','-Wno-pointer-to-int-cast','-Wno-int-to-pointer-cast','-Wno-format',
                    '-I'+str(r/'tests/ndkstub'),'-I'+str(r/'include'),'-I'+str(r/'host'),str(r/'tests/test_b3_music.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
