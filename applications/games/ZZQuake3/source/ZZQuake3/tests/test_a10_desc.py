from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'geo'
    g='vendor/graphics/librixgpu/'
    subprocess.run(['cc','-O2','-ffp-contract=off','-DRIX_HOST_SIM','-I'+g,'tests/test_a10_desc.c',g+'rixdesc.c','-o',str(exe)],cwd=r,check=True)
    subprocess.run([str(exe)],check=True)
