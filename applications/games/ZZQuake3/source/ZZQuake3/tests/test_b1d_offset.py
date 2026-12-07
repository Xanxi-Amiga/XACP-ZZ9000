from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
g='vendor/graphics/'
with tempfile.TemporaryDirectory() as d:
    out=Path(d)/'offset'
    subprocess.run(['cc','-O2','-DRIX_HOST_SIM','-ffunction-sections','-fdata-sections','-I'+g+'zzgl','-I'+g+'librixgpu','tests/test_b1d_offset.c',g+'zzgl/zzgl.c',g+'librixgpu/rixclip.c',g+'librixgpu/rixdesc.c','-Wl,--gc-sections','-lm','-o',str(out)],cwd=r,check=True)
    subprocess.run([str(out)],check=True)
