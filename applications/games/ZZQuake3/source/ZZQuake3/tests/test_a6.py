"""Host regression tests. Not a substitute for the ARM/68k cross-build or card."""
from pathlib import Path
import subprocess, tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    p=Path(d); obj=p/'mem.o'; mem=p/'mem'; bulk=p/'bulk'
    def run(*a): subprocess.run(a,cwd=r,check=True)
    run('cc','-O2','-fno-builtin','-fno-tree-loop-distribute-patterns','-Dmemcpy=a6_memcpy','-Dmemmove=a6_memmove','-Dmemset=a6_memset','-c','core/safe_mem.c','-o',str(obj))
    run('cc','-O2','tests/test_a6_memory.c',str(obj),'-o',str(mem));run(str(mem))
    g='vendor/graphics/'
    run('cc','-O2','-DRIX_HOST_SIM','-ffunction-sections','-fdata-sections','-I'+g+'zzgl','-I'+g+'librixgpu','tests/test_a6_bulk.c',g+'zzgl/zzgl.c',g+'librixgpu/rixclip.c',g+'librixgpu/rixdesc.c','-Wl,--gc-sections','-lm','-o',str(bulk));run(str(bulk))
