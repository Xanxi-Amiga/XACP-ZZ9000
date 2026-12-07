"""Exercise the actual ARM result hook with a mock mailbox/RPC (no hardware)."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).resolve().parents[1]
s=(root/'core/system.c').read_text(); h=(root/'host/main.c').read_text()
c=(root/'vendor/ioq3/code/client/cl_main.c').read_text()
func=s[s.index('static int send_payload('):s.index('/* B3 music RPC:')]+s[s.index('int port_bench_result('):s.index('/* Diagnostic mailbox')]   # B3d: the result goes through send_payload
assert 'while (!mail[STOP] && !bench_finished) Com_Frame();' in s
assert 'int drain=gpu_shutdown_safe();' in s
assert 'port_publish(EXIT_SAFE,EXIT_SAFE_MAGIC);' in s and 'gpu_close();' in s
assert 'benchmark_done = port_bench_result(buffer);' in c
assert 'if (!benchmark_done) CL_NextDemo();' in c
assert 'op==OP_BENCH_RESULT && a>0 && a<=2048' in h
prefix='''#include <assert.h>
#include <string.h>
#include "wire.h"
#include "stagesum.h"
unsigned q3_width;
static unsigned mail[272];
static unsigned char staging[2048];
static int bench_finished, calls, fail_rpc;
static int request(unsigned op,unsigned a,unsigned b,unsigned c) {
    assert(op==OP_BENCH_RESULT && a>0 && a<=2048 && !b && c==(unsigned)zz_stage_sum(staging,a));   /* B3d: the sum of the text */
    calls++; return fail_rpc;
}
'''
suffix='''
int main(void) {
    assert(!port_bench_result("ignored") && calls==0 && !bench_finished);
    mail[OPTIONS]=OPT_DEMO;
    assert(!port_bench_result(NULL) && !mail[FAILURE]);
    mail[OPTIONS]=OPT_TIMEDEMO;
    assert(port_bench_result("1260 frames\\n") && calls==1 && bench_finished);
    assert(!memcmp(staging,"1260 frames\\n",12) && !mail[FAILURE]);
    assert(port_bench_result(NULL) && calls==1 && !mail[FAILURE]);
    bench_finished=0;
    assert(port_bench_result(NULL) && calls==2 && mail[FAILURE]);
    bench_finished=0; mail[FAILURE]=0; fail_rpc=1;
    assert(port_bench_result("result") && calls==3 && mail[FAILURE]);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d); (p/'test.c').write_text(prefix+func+suffix)
 subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror','-I'+str(root/'include'),str(p/'test.c'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
print('A5a benchmark result hook: normal demo, success, duplicate, missing result and RPC failure passed')
