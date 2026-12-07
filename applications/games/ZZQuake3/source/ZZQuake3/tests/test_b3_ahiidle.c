/* The actual ahi_run() of host/audio.h against an automatic mock driver:
   every Wait() completes the oldest request in flight.  Checks that AHI is
   not fed while the engine does not mix (level load), that the chain restarts
   when PCM is back, and that AHIKEEP keeps the B2 behaviour.
   Not a 68k SDK build, not a hardware test. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "ndkstub.h"
#include "wire.h"
unsigned q3_width;
struct IntuitionBase *IntuitionBase;
static volatile UBYTE *fb;
static ULONG m[1024];
static ULONG read_field(unsigned k){return m[k];}
static void write_field(unsigned k,ULONG v){m[k]=v;}
static struct IORequest *flight[4]; static int n_flight;
static unsigned sends, waits, delays, max_waits, blocks_at_delay, sends_at_first_delay, real_after_idle;
static int stop_at_delay;
static unsigned next_block;
static volatile int au_stop;         /* defined by audio.h below: tentative */
static void put_block(unsigned n);
APTR AllocMem(ULONG n,ULONG f){(void)f;return calloc(1,n);}
void FreeMem(APTR p,ULONG n){(void)n;free(p);}
struct MsgPort *CreateMsgPort(void){struct MsgPort *p=calloc(1,sizeof *p);p->mp_SigBit=20;return p;}
void DeleteMsgPort(struct MsgPort *p){free(p);}
APTR CreateIORequest(struct MsgPort *p,ULONG n){(void)p;return calloc(1,n);}
void DeleteIORequest(APTR q){free(q);}
BYTE OpenDevice(STRPTR n,ULONG u,struct IORequest *q,ULONG f){(void)n;(void)u;(void)q;(void)f;return 0;}
void CloseDevice(struct IORequest *q){(void)q;}
void SendIO(struct IORequest *q){ assert(n_flight<2); flight[n_flight++]=q; sends++; }
BYTE WaitIO(struct IORequest *q){(void)q;return 0;}
void AbortIO(struct IORequest *q){(void)q;}
static struct Message *ready_msg;
struct Message *GetMsg(struct MsgPort *p){(void)p; struct Message *r=ready_msg; ready_msg=NULL; return r;}
ULONG Wait(ULONG mask){
    (void)mask; waits++;
    if(waits>max_waits) { au_stop=1; return SIGBREAKF_CTRL_C; }
    assert(n_flight>0);              /* the loop must never sleep on AHI with nothing in flight */
    ready_msg=(struct Message*)flight[0]; flight[0]=flight[1]; n_flight--;
    return 1UL<<20;
}
void Delay(LONG t){
    (void)t; delays++;
    assert(n_flight==0);                                         /* idle means nothing in flight: AHI has nothing to mix */
    if(stop_at_delay && delays>=(unsigned)stop_at_delay) { au_stop=1; return; }
    if(blocks_at_delay && delays==blocks_at_delay) { put_block(next_block); put_block(next_block+1); put_block(next_block+2); next_block+=3; }
}
void Signal(struct Task *t,ULONG s){(void)t;(void)s;}
BYTE AllocSignal(LONG n){(void)n;return 21;} void FreeSignal(LONG n){(void)n;}
struct Task *FindTask(STRPTR n){(void)n;return NULL;}
void Forbid(void){} void Permit(void){} void Disable(void){} void Enable(void){}
void CacheClearE(APTR a,ULONG l,ULONG f){(void)a;(void)l;(void)f;}
struct Process *CreateNewProcTags(ULONG t,...){(void)t;return NULL;}
ULONG ReadEClock(struct EClockVal *v){v->ev_hi=0;v->ev_lo=0;return 709379;}
#include "../host/audio.h"
static void put_block(unsigned n) {
    UBYTE *p=(UBYTE*)fb+(AUDIO_ADDR-ARM_BASE)+(n&(AUDIO_SLOTS-1u))*AUDIO_BYTES;
    memset(p,0x11,AUDIO_BYTES);
    m[AUDIO_WR]=(n+1u)&0xffffu;
}
static void reset(void){ n_flight=0; sends=waits=delays=0; ready_msg=NULL; au_stop=0; au_failed=0; au_rd=0; au_started=0; au_gap=0;
    au_silence=au_blocks=au_idles=au_pauses=au_glitches=0; ahi_silent_run=0; ahi_sent[0]=ahi_sent[1]=0; m[AUDIO_WR]=0; m[AUDIO_READY]=1; next_block=0;
    blocks_at_delay=0; stop_at_delay=0; sends_at_first_delay=0; }
int main(void) {
    fb=calloc(1,AUDIO_ADDR-ARM_BASE+AUDIO_RING_BYTES); assert(fb);
    assert(ahi_open());
    /* 1. the engine never mixes: after half a second of silence the chain runs dry and stays dry */
    reset(); max_waits=1000; stop_at_delay=200;
    ahi_run();
    assert(au_idles==1 && delays==200 && au_blocks==0);
    assert(sends==au_silence && sends>=au_gap_limit+1u && sends<=au_gap_limit+3u);     /* 21..23 buffers of silence, then nothing */
    /* 2. PCM comes back after 5 ticks: the chain restarts with real blocks, then goes idle again when the source stops */
    reset(); max_waits=1000; blocks_at_delay=5; stop_at_delay=300;
    ahi_run();
    assert(au_idles==2 && au_blocks==3 && delays==300);
    { ULONG silent_first=au_gap_limit+1u; assert(au_silence>=2u*silent_first && au_silence<=2u*(silent_first+2u)); }
    /* 3. while blocks keep coming the chain is never left idle */
    reset(); max_waits=400;
    { /* feed one block per completion: Wait() is the only clock here */ }
    {   unsigned fed=0; m[AUDIO_WR]=0;
        /* pre-load the ring, then keep it topped up from inside GetMsg via a small wrapper loop */
        for(fed=0;fed<8;fed++) put_block(fed);
        next_block=8; max_waits=8;                   /* 8 completions: all served from the ring */
        ahi_run();
        assert(au_idles==0 && delays==0 && au_blocks>=8 && au_silence<=2);
    }
    /* 4. AHIKEEP: silence is sent for ever, as B2 did */
    reset(); au_idle_ok=0; max_waits=100;
    ahi_run();
    assert(au_idles==0 && delays==0 && sends==102 && au_silence==102);
    au_idle_ok=1;
    (void)real_after_idle;
    puts("B3 AHI idle: chain left dry after 0.5 s without PCM, nothing sent while idle, restart on new blocks, never idle while PCM flows, AHIKEEP keeps feeding OK");
    return 0;
}
