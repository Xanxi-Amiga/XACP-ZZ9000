"""Exercise the actual checked DMA preflight/wait routine using mocked MMIO.
Not a model of PL330 timing or validation of channel ownership on hardware."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
s=(r/'vendor/graphics/librixgpu/rixgpu.c').read_text()
a=s.index('static int dmac_all_idle(void)');b=s.index('/* ZZQuake3 1.0 build 3',a)
body=s[a:b]
c=s.index('int rix_dmacopy2d_checked(',b);e=s.index('/* 0 = still running',c)
body+=s[c:e]
prefix='''#include <assert.h>
#include <stdio.h>
#define RIX_HOST_SIM
#include "rix_hw.h"
#define PL330_CCR_SWAP16_B8 0u
static unsigned g_dma_busy,g_caps=RIXCAP_TIMER,available=1,clocked=1,reset=0,prebusy,go_fail,built,go,manager_fault,channel_fault,never_done,dbg_stuck,polls,ticks;
static int rix_dmacopy_available(void){return available;}
u32 sim_mmio_rd(u32 a){return a==SLCR_APER_CLK_CTRL?clocked:reset;}
static u32 dmac_rd(u32 off){if(off==DMAC_FSRD)return go&&manager_fault; if(off==DMAC_DBGSTATUS)return go&&dbg_stuck; if(off==DMAC_CSR(3))return prebusy; return 0;}
static int dma_build_sd(u32 a,u32 b,u32 bytes,u32 ccr,u32 unit){assert(a!=b&&bytes&&!(bytes%unit));(void)ccr;built++;return 0;}
static unsigned built2d;
static int dma_build_2d(u32 a,u32 sp,u32 b,u32 dp,u32 row,u32 rows){assert(a!=b&&row&&rows&&sp>=row&&dp>=row);built2d++;return 0;}
static int dma_go(void){if(go_fail)return 1;go++;return 0;}
static u32 rix_now(void){return ++ticks;}
static u32 rix_us_to_ticks(u32 n){return n;}

void sim_barrier(void){}
static int dma_poll_done(u32 *faulted){*faulted=channel_fault;return channel_fault||(!never_done&&++polls>3);}
'''
suffix='''
static void clear(void){g_dma_busy=prebusy=go_fail=built=go=manager_fault=channel_fault=never_done=dbg_stuck=polls=ticks=0;available=clocked=1;reset=0;}
static int run(void){return rix_dmacopy_checked(0x06600000,0x00b00000,614400,100);}
int main(void){
 clear();assert(run()==0&&go==1&&built==1&&!g_dma_busy);
 clear();prebusy=1;assert(run()==1&&!built&&!go);
 clear();clocked=0;assert(run()==1&&!go);
 clear();reset=1;assert(run()==1&&!go);
 clear();available=0;assert(run()==1&&!go);
 clear();go_fail=1;assert(run()==1&&!go&&!g_dma_busy);
 clear();never_done=1;assert(run()==-1&&g_dma_busy);
 clear();dbg_stuck=1;assert(run()==-1&&g_dma_busy);
 clear();manager_fault=1;assert(run()==-1&&g_dma_busy);
 clear();channel_fault=1;assert(run()==-1&&g_dma_busy);
 clear();assert(rix_dmacopy_checked(0x1000,0x1040,128,100)==1&&!go);
 clear();assert(rix_dmacopy_checked(0x1001,0x2000,128,100)==1&&!go);
 clear();assert(rix_dmacopy_checked(0xffffffc0,0x2000,128,100)==1&&!go);
 puts("A8 checked DMA mock: 13 success, preflight, range, fault and timeout cases OK");
 /* build 3: the copy by rows (320 x 240 window), same preflight, wait and fail-closed policy */
 #define RUN2 rix_dmacopy2d_checked(0x06600000+307200,1280,0x00b00000,640,640,240,100)
 clear();built2d=0;assert(RUN2==0&&go==1&&built2d==1&&!g_dma_busy);
 clear();prebusy=1;assert(RUN2==1&&!go);
 clear();never_done=1;assert(RUN2==-1&&g_dma_busy);
 clear();channel_fault=1;assert(RUN2==-1&&g_dma_busy);
 clear();manager_fault=1;assert(RUN2==-1&&g_dma_busy);
 clear();assert(rix_dmacopy2d_checked(0x06600000,1280,0x00b00000,640,640,257,100)==1&&!go);     /* rows */
 clear();assert(rix_dmacopy2d_checked(0x06600000,1280,0x00b00000,640,1280,481,100)==1&&!go);    /* too big */
 clear();assert(rix_dmacopy2d_checked(0x06600000,1280,0x00b00000,600,640,240,100)==1&&!go);     /* pitch < row */
 clear();assert(rix_dmacopy2d_checked(0x06600020,1280,0x00b00000,640,640,240,100)==1&&!go);     /* alignment */
 clear();assert(rix_dmacopy2d_checked(0x00b00000,1280,0x00b00000+640,640,640,240,100)==1&&!go); /* overlap */
 puts("build 3 checked copy by rows: 10 success, preflight, range, fault and timeout cases OK");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(prefix+body+suffix)
 subprocess.run(['cc','-O2','-Wall','-Wextra','-Werror','-I'+str(r/'vendor/graphics/librixgpu'),str(p/'t.c'),'-o',str(p/'t')],check=True)
 subprocess.run([str(p/'t')],check=True)
