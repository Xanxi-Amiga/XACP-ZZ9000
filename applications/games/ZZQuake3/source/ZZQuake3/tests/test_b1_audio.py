from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'pcm'
    subprocess.run(['cc','-std=gnu11','-O2','-fno-strict-aliasing','-I'+str(r/'include'),'-I'+str(r/'vendor/ioq3/code'),'-I'+str(r/'vendor/ioq3/code/thirdparty/SDL-headers'),str(r/'tests/test_b1_audio.c'),str(r/'vendor/ioq3/code/null/null_snddma.c'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
