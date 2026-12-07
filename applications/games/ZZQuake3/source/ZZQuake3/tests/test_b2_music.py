from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]; e=r/'vendor/ioq3/code'
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'music'
    subprocess.run(['cc','-std=gnu11','-O1','-fno-strict-aliasing','-DNDEBUG','-DUSE_LOCAL_HEADERS','-I'+str(r/'include'),'-I'+str(e),'-I'+str(e/'thirdparty/SDL-headers'),
                    str(r/'tests/test_b2_music.c'),str(e/'client/snd_codec.c'),str(e/'qcommon/q_shared.c'),str(e/'qcommon/q_math.c'),'-lm','-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
