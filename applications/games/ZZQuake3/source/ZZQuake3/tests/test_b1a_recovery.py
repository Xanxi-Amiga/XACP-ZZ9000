"""Exercise actual error mailbox, exit logic and log allocation with mock hardware."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'core/system.c').read_text();h=(root/'host/main.c').read_text();g=(root/'core/gpu.c').read_text()
core=s[s.index('void port_record_error('):s.index('void Sys_Error(')]
log=h[h.index('static FILE *open_unique_log('):h.index('static void report_error_mail(')]
assert 'int clean=parked==PARK_MAGIC && safe==EXIT_SAFE_MAGIC && !drain &&' in h
# B2 exit order: error mail and fault record are read before anything is reset;
# the display is released, then the firmware stop, then the relaunch check
end=h[h.index('\nend:'):]
order=['audio_stop();','report_error_mail();','fault_report();','display_release();','arm_stop(clean?','restart=postclean(image,len,0);','p96FreeBitMap(back[i]);','CloseScreen(screen);']
pos=[end.index(x) for x in order]
assert pos==sorted(pos), pos
assert 'if(!no_postclean) {' in end
assert 'if(g_initializing || g_fence_failed) return -1;' in g
assert 'if(rc) return rc;' in g[g.index('int gpu_shutdown_safe('):]
assert 'if(screen) { ScreenToBack(screen); Delay(2); }' in h
assert '&& (strcmp(module,"qagame") || port_option(GAME_JIT))' in (root/'vendor/ioq3/code/qcommon/vm.c').read_text()
prefix='''#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <errno.h>
#include "wire.h"
static unsigned mail[1024];
static jmp_buf halt;
static int rc, drained;
static void port_publish(unsigned k,unsigned v){mail[k]=v;}
static int gpu_shutdown_safe(void){drained++;return rc;}
static int closed;
static void gpu_close(void){closed++;}
static void zzq_park(void) __attribute__((noreturn));
static void zzq_park(void){longjmp(halt,1);}
typedef int BPTR;
#define ACCESS_READ 0
#define ERROR_OBJECT_NOT_FOUND 205
static int err;
static BPTR Lock(const char *p,int a){(void)a;FILE *f=fopen(p,"r");if(f){fclose(f);return 1;}err=errno==ENOENT?205:999;return 0;}
static void UnLock(BPTR p){(void)p;}
static int IoErr(void){return err;}
'''
suffix='''int main(int argc,char **argv){
    assert(argc==2);rc=atoi(argv[1]);
    port_record_error(1,"first engine fatal");
    assert(mail[ERROR_LEN]==18 && mail[ERROR_KIND]==1 && mail[ERROR_TEXT]==0x73726966u);
    port_record_error(ERROR_SYS_FATAL,"secondary failure");
    assert(mail[ERROR_LEN]==18 && mail[ERROR_KIND]==1);
    char text[1200];memset(text,'x',sizeof text);text[1199]=0;
    port_record_error(2,text);assert(mail[ERROR_LEN]==1023 && mail[ERROR_TEXT+255]==0x00787878u);
    mail[FAILURE]=1; /* exercise the originally skipped fatal path */
    if(!setjmp(halt)) Sys_Quit();
    assert(drained==1 && mail[CORE_PHASE]==PHASE_EXIT);
    assert(closed==(rc==0) && mail[EXIT_STAGE]==(rc==0?3u:2u));
    assert(mail[EXIT_DRAIN_RC]==(unsigned)rc);
    assert((mail[EXIT_SAFE]==EXIT_SAFE_MAGIC)==(rc==0));
    char path[180]="test.log";
    FILE *f=open_unique_log(path,sizeof path);assert(f);fputs("original",f);fclose(f);
    char second[180]="test.log";f=open_unique_log(second,sizeof second);assert(f);fclose(f);
    assert(strcmp(path,second));f=fopen(path,"r");char orig[20];assert(fgets(orig,sizeof orig,f));fclose(f);assert(!strcmp(orig,"original"));
    return 0;
}'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.c').write_text(prefix+core+log+suffix)
    subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror','-I'+str(root/'include'),str(p/'test.c'),'-o',str(p/'test')],check=True)
    for rc in ('0','-1','42'):subprocess.run([str(p/'test'),rc],cwd=d,check=True)
print('B1a/B2 error mailbox, fatal drain success/failure, GPU close on a drained exit only, unique logs, exit order: OK')
