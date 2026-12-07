"""B3d: the check sum on what Core1 puts in the staging buffer for the 68k.
The functions under test are pasted from the sources as they are."""
from pathlib import Path
import subprocess, tempfile
r=Path(__file__).resolve().parents[1]
h=(r/'host/main.c').read_text(); s=(r/'core/system.c').read_text()
host=h[h.index('#define STAGE_REREADS 40u'):h.index('static void serve(ULONG req) {')]
core=s[s.index('static int send_payload('):s.index('/* B3 music RPC:')]
src=(r/'tests/test_b3d_stage.c').read_text().replace('HOST_CODE\n',host).replace('CORE_CODE\n',core)
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'t.c'; c.write_text(src); out=Path(d)/'t'
    subprocess.run(['cc','-std=gnu11','-O1','-Wall','-Wno-unused-function','-Wno-unused-variable','-Wno-format','-I'+str(r/'include'),str(c),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
# every payload of Core1 goes through send_payload; the launcher checks before it uses the bytes
assert s.count('memcpy(staging')==1 and s.count('send_payload(')==6
sv=h[h.index('static void serve(ULONG req) {'):h.index('static int input(void) {')]
assert sv.count('stage_take(')==4 and 'for(ULONG i=0;i<a;i+=2)' not in sv
assert sv.index('op==OP_FILE_WRITE && n && b<=IO_BYTES && !stage_take(')<sv.index('result=cfg_rpc(op,a,b,n,stage)')
assert 'result==(ULONG)-1' in sv            # a refused payload is not logged as an RPC error
assert h.count('stage_report();')==1
k=(r/'host/b1_services.h').read_text()
assert 'case 0x00:return K_CONSOLE;' in k and 'case 0x50:return K_CONSOLE;' in k and 'if(k!=K_CONSOLE && c>=32' in k
assert '+set g_log \\"\\"' in s
for f in ('include/stagesum.h','tests/test_b3d_stage.c'): (r/f).read_bytes().decode('ascii')
print('B3d: OK')
