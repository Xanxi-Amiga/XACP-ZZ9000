from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'vm'
    q='vendor/ioq3/code/qcommon/'
    subprocess.run(['cc','-O2','-fno-strict-aliasing','-fno-crossjumping','-fno-gcse','-ffunction-sections','-fdata-sections','-Iinclude','-Ivendor/ioq3/code','-I'+q,'tests/test_a7_vm.c',q+'vm_interpreted.c',q+'vm_threaded.c','-Wl,--gc-sections','-lm','-o',str(exe)],cwd=r,check=True)
    subprocess.run([str(exe)],check=True)
