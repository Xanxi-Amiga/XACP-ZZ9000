"""Static integration checks + compile the actual startup/lookup fragments on host."""
import pathlib, re, subprocess, tempfile
root=pathlib.Path(__file__).resolve().parents[1]
s=(root/'core/system.c').read_text(); h=(root/'host/main.c').read_text()
start=s.index('    char command[1024]'); end=s.index('    Sys_Print("ZZQuake3 1.0',start)
start_code=s[start:end]
res_code=re.search(r'    if\(q3_width==320u\).*?\n',s).group()
path_code=s[s.index('static const char *relative'):s.index('typedef struct { int active, pak;')]
assert 'INPUT_KEY' in s and 'raw_key(code,qual)' in h
assert 'win[NUM_FILES]' in (root/'core/pakio.c').read_text() and 'pakio_read((unsigned)f->pak' in s and 'a<NUM_FILES && pak[a]' in h   # B3c: the window per archive lives in pakio.c
assert 'for(int k=0;k<NUM_FILES;k++) write_field(PAK_SIZE+k,sizes[k]);' in h
assert 'for(int i=0;i<NUM_PAK;i++) if(mail[PAK_SIZE+i])' in s
assert re.search(r'zzq3_" ZZQ3_BUILD_PROFILE "_%u_(?:%s)+_%lx\.log',h).group().count('%s')==11
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    c='''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "wire.h"
unsigned q3_width;
static unsigned mail[272];
'''+path_code+'''static void check(unsigned opts,unsigned w,const char *expected) {
mail[OPTIONS]=opts; q3_width=w;
'''+start_code+res_code+'''assert(strstr(command,expected));
assert(strstr(command,w==320?"r_mode 0":"r_mode 3"));
assert(strlen(command)<sizeof command);
}
int main(void) {
assert(PAK_SIZE+FOUR_SLOT<PRESENT_MODE);
check(0,640,"+echo ZZQuake3");
check(0,640,"+set bot_enable 0");
mail[BOTS_ENABLE]=1; check(0,640,"+set bot_enable 1");
check(OPT_TIMEDEMO,640,"+set bot_enable 0");
check(OPT_NORMAL,640,"+set r_vertexLight 0");
check(OPT_TIMEDEMO,640,"+set timedemo 1 +demo four.dm_68");
check(OPT_TIMEDEMO|OPT_INDEXED,320,"+set timedemo 1 +demo four.dm_68");
check(OPT_DEMO,640,"+set timedemo 0 +demo four.dm_68");
check(OPT_TIMEDEMO|OPT_NORMAL,640,"+set r_dynamiclight 0");
check(OPT_TIMEDEMO|OPT_NORMAL|OPT_JIT,640,"+set vm_cgame 2 +set vm_ui 2");
mail[GAME_JIT]=1; check(OPT_JIT,640,"+set vm_game 2");
mail[GAME_JIT]=0;
check(OPT_TIMEDEMO|OPT_FAST,640,"+set r_vertexLight 1");
check(OPT_TIMEDEMO|OPT_NORMAL|OPT_LOD2,640,"+set r_lodbias 2");
mail[PAK_SIZE]=1234; assert(pak_index("./baseq3/pak0.pk3")==0);
assert(pak_index("./baseq3/demos/four.dm_68")==-1);
mail[PAK_SIZE+FOUR_SLOT]=123;
assert(pak_index("./baseq3/demos/four.dm_68")==FOUR_SLOT);
assert(pak_index("baseq3/pak9.pk3")==-1);
assert(config_index("./baseq3/q3config.cfg")==0);
assert(config_index("./qkey")==2); assert(config_index("qkey")==2); assert(config_index("baseq3/qkey")==2);
assert(config_index("./qkey2")==-1); assert(config_index("x/qkey")==-1); assert(config_index("../qkey")==-1);
assert(config_index("baseq3/../q3config.cfg")==-1);
assert(config_index("baseq3/pak0.pk3")==-1);
assert(pak_index("baseq3/demos/other.dm_68")==-1);
return 0;
}
'''
    (p/'test.c').write_text(c)
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-I'+str(root/'include'),str(p/'test.c'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
print('B1: menu/benchmark startup, profiles, allowed file paths and log suffix checks passed.')
