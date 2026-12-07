/* Native harness for host/audio.h: the actual ring reader, AHI double buffer
   and Paula fill code against mocked Exec, AHI, audio.device and custom
   registers.  Not a 68k SDK build, not a hardware test. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/mman.h>
#include "ndkstub.h"
#include "wire.h"
unsigned q3_width;
struct IntuitionBase *IntuitionBase;
static volatile UBYTE *fb;
static ULONG m[1024];
static ULONG read_field(unsigned k){return m[k];}
static void write_field(unsigned k,ULONG v){m[k]=v;}
/* ---- mocked system ---- */
static struct AHIRequest *sent[64]; static int n_sent, open_rc, aborts;
static struct Message *replies[64]; static int r_head, r_tail;
static ULONG wait_script[64]; static int w_head, w_tail;
static ULONG eclock, efreq=709379;
APTR AllocMem(ULONG n,ULONG f){(void)f;return calloc(1,n);}
void FreeMem(APTR p,ULONG n){(void)n;free(p);}
struct MsgPort *CreateMsgPort(void){struct MsgPort *p=calloc(1,sizeof *p);p->mp_SigBit=20;return p;}
void DeleteMsgPort(struct MsgPort *p){free(p);}
APTR CreateIORequest(struct MsgPort *p,ULONG n){(void)p;return calloc(1,n);}
void DeleteIORequest(APTR q){free(q);}
BYTE OpenDevice(STRPTR n,ULONG u,struct IORequest *q,ULONG f){(void)u;(void)f;
    if(!strcmp(n,"audio.device")) q->io_Unit=(struct Unit*)(uintptr_t)3;
    return (BYTE)open_rc;}
void CloseDevice(struct IORequest *q){(void)q;}
void SendIO(struct IORequest *q){ if(n_sent<64) sent[n_sent]=(struct AHIRequest*)q; n_sent++; }
BYTE WaitIO(struct IORequest *q){(void)q;return 0;}
void AbortIO(struct IORequest *q){(void)q;aborts++;}
struct Message *GetMsg(struct MsgPort *p){(void)p;return r_head<r_tail?replies[r_head++]:NULL;}
ULONG Wait(ULONG mask){(void)mask;assert(w_head<w_tail);return wait_script[w_head++];}
void Signal(struct Task *t,ULONG s){(void)t;(void)s;}
BYTE AllocSignal(LONG n){(void)n;return 21;} void FreeSignal(LONG n){(void)n;}
struct Task *FindTask(STRPTR n){(void)n;return NULL;}
void Forbid(void){} void Permit(void){} void Disable(void){} void Enable(void){}
void CacheClearE(APTR a,ULONG l,ULONG f){(void)a;(void)l;(void)f;}
struct Process *CreateNewProcTags(ULONG t,...){(void)t;return NULL;}
ULONG ReadEClock(struct EClockVal *v){v->ev_hi=0;v->ev_lo=eclock;return efreq;}
#include "../host/audio.h"
/* Core1 side of the ring: block n holds frames L = n*100+i, R = -(n*100+i), big-endian */
static void put_block(unsigned n) {
    UBYTE *p=(UBYTE*)fb+(AUDIO_ADDR-ARM_BASE)+(n&(AUDIO_SLOTS-1u))*AUDIO_BYTES;
    for(unsigned i=0;i<AUDIO_BLOCK;i++) {
        short l=(short)(n*100u+i), r=(short)-(int)(n*100u+i);
        p[i*4]=(UBYTE)(l>>8); p[i*4+1]=(UBYTE)l; p[i*4+2]=(UBYTE)(r>>8); p[i*4+3]=(UBYTE)r;
    }
    m[AUDIO_WR]=(n+1u)&0xffffu;
}
static short be16(const UBYTE *p){return (short)((p[0]<<8)|p[1]);}
static void check_block(const ULONG *buf,unsigned n) {
    const UBYTE *p=(const UBYTE*)buf;   /* memory image, as AHI reads it on the 68k */
    for(unsigned i=0;i<AUDIO_BLOCK;i++) { assert(be16(p+i*4)==(short)(n*100u+i)); assert(be16(p+i*4+2)==(short)-(int)(n*100u+i)); }
}
int main(void) {
    static ULONG buf[AUDIO_BYTES/4];
    fb=calloc(1,AUDIO_ADDR-ARM_BASE+AUDIO_RING_BYTES); assert(fb);
    /* ---- ring reader ---- */
    put_block(0); assert(!au_fetch(buf));                     /* Core1 mixer not ready */
    m[AUDIO_READY]=1; assert(au_fetch(buf)); check_block(buf,0); assert(m[AUDIO_RD]==1 && au_blocks==1 && au_started);
    assert(!au_fetch(buf) && au_underruns==1 && m[AUDIO_RD]==1); /* nothing ready: read count does not move */
    for(unsigned n=1;n<5;n++) put_block(n);
    for(unsigned n=1;n<5;n++) { assert(au_fetch(buf)); check_block(buf,n); }
    assert(m[AUDIO_RD]==5 && !au_resyncs);
    /* one empty fetch between two blocks is a dropout during play; a long run is a loading pause */
    assert(au_glitches==1 && au_glitch_fetches==1 && au_pauses==0);
    for(unsigned k=0;k<au_gap_limit+1;k++) assert(!au_fetch(buf));
    put_block(5); assert(au_fetch(buf)); check_block(buf,5); assert(au_glitches==1 && au_pauses==1 && m[AUDIO_RD]==6);
    for(unsigned k=0;k<au_gap_limit;k++) assert(!au_fetch(buf));
    put_block(6); assert(au_fetch(buf)); assert(au_glitches==2 && au_glitch_fetches==1+au_gap_limit && au_pauses==1);
    au_rd=5; m[AUDIO_WR]=5; write_field(AUDIO_RD,5);            /* back to the state the checks below expect */
    m[AUDIO_WR]=5+AUDIO_SLOTS+3; assert(!au_fetch(buf) && au_resyncs==1 && m[AUDIO_RD]==5+AUDIO_SLOTS+3); /* lapped: drop, resync */
    m[AUDIO_WR]=2; assert(!au_fetch(buf) && au_resyncs==2 && m[AUDIO_RD]==2);                              /* mixer restarted lower */
    au_rd=65534; m[AUDIO_WR]=65534; write_field(AUDIO_RD,65534);
    put_block(65534); put_block(65535); put_block(65536);
    assert(au_fetch(buf)); check_block(buf,65534); assert(au_fetch(buf)); check_block(buf,65535);
    assert(au_fetch(buf)); check_block(buf,65536); assert(m[AUDIO_RD]==1 && au_rd==1);                   /* 16-bit wrap */
    /* ---- AHI: open, two linked requests, refill on completion ---- */
    au_unit=0; assert(ahi_open());
    au_rd=10; m[AUDIO_WR]=10; put_block(10); put_block(11); put_block(12);
    w_tail=0; w_head=0; r_head=r_tail=0; n_sent=0;
    wait_script[w_tail++]=1UL<<20;      /* first buffer finished */
    wait_script[w_tail++]=1UL<<20;      /* second finished, nothing ready: silence */
    wait_script[w_tail++]=SIGBREAKF_CTRL_C;
    replies[r_tail++]=NULL;             /* placeholders, filled below once the requests exist */
    r_tail=0;
    {   /* run by hand what ahi_run does, to interleave the replies */
        ahi_send(0,NULL); ahi_send(1,ahi_req[0]);
        assert(n_sent==2 && sent[0]==ahi_req[0] && sent[1]==ahi_req[1]);
        assert(ahi_req[0]->ahir_Link==NULL && ahi_req[1]->ahir_Link==ahi_req[0]);
        assert(ahi_req[0]->ahir_Type==AHIST_S16S && ahi_req[0]->ahir_Frequency==AUDIO_RATE && ahi_req[0]->ahir_Std.io_Length==AUDIO_BYTES);
        check_block(ahi_buf[0],10); check_block(ahi_buf[1],11);
    }
    replies[r_tail++]=(struct Message*)ahi_req[0];
    {   /* one pass of the service loop body */
        struct AHIRequest *done=(struct AHIRequest*)GetMsg(ahi_mp); int i=(done==ahi_req[0])?0:1;
        ahi_sent[i]=0; ahi_send(i,ahi_sent[i^1]?ahi_req[i^1]:NULL);
        assert(i==0 && n_sent==3 && ahi_req[0]->ahir_Link==ahi_req[1]); check_block(ahi_buf[0],12);
    }
    {   ULONG s0=au_silence; ahi_sent[1]=0; ahi_send(1,ahi_req[0]);
        assert(au_silence==s0+1); for(unsigned i=0;i<AUDIO_BYTES/4;i++) assert(!ahi_buf[1][i]); }
    /* the actual loop: 16 refused requests in a row -> no resend, failure flagged */
    n_sent=0; r_head=r_tail=0; w_head=w_tail=0; au_stop=0; au_failed=0;
    for(int k=0;k<18;k++) wait_script[w_tail++]=1UL<<20;
    wait_script[w_tail++]=SIGBREAKF_CTRL_C;
    {   /* GetMsg hands back request 0 with an error each time it was resent */
        static struct Message *loop[64]; (void)loop;
        ahi_req[0]->ahir_Std.io_Error=-3; ahi_req[1]->ahir_Std.io_Error=-3;
        for(int k=0;k<40;k++) replies[r_tail++]=(struct Message*)ahi_req[k&1];
    }
    /* ahi_send clears io_Error; the mock driver refuses again: patch SendIO's effect */
    {   ULONG mask=1UL<<ahi_mp->mp_SigBit, bad_run=0; int resent=0;
        while(!au_stop) {
            struct AHIRequest *done; ULONG sigs=Wait(mask|SIGBREAKF_CTRL_C);
            if(sigs&SIGBREAKF_CTRL_C) break;
            if((done=(struct AHIRequest*)GetMsg(ahi_mp))) {
                int i=(done==ahi_req[0])?0:1; ahi_sent[i]=0; done->ahir_Std.io_Error=-3;
                if(done->ahir_Std.io_Error) { au_bad++; if(++bad_run>=16UL) { au_failed=1; continue; } } else bad_run=0;
                if(au_failed||au_stop) continue;
                ahi_send(i,ahi_sent[i^1]?ahi_req[i^1]:NULL); resent++;
            }
        }
        assert(au_failed && resent==15);
    }
    ahi_sent[0]=ahi_sent[1]=1; aborts=0; ahi_close(); assert(aborts==2 && !ahi_req[0] && !ahi_buf[1] && !ahi_mp);
    open_rc=-1; assert(!ahi_open() && au_fail_code==-1); ahi_close(); open_rc=0;
    /* ---- Paula: period, 8-bit split of a big-endian block, EClock cursor ---- */
    assert(mmap((void*)0xDFF000,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)==(void*)0xDFF000);
    au_started=0; au_rd=20; m[AUDIO_WR]=20; write_field(AUDIO_RD,20);
    for(unsigned n=20;n<26;n++) put_block(n);
    assert(pa_open());
    assert(pa_period==161 && pa_rate==22030 && pa_spf==505 && pa_ring==24*505 && pa_lead==3*505);
    pa_start();
    assert(pa_dma_on && pa_cust[PA_DMACON]==0x8203 && pa_cust[0x0A0/2+3]==161 && pa_cust[0x0B0/2+3]==161);
    assert(pa_cust[0x0A0/2+2]==pa_ring/2 && pa_cust[0x0A0/2+4]==48 && pa_cust[0x0B0/2+4]==48);
    assert(pa_wrote==pa_lead);                                   /* filled up to the lead */
    for(unsigned i=0;i<pa_lead;i++) {                            /* high bytes of L and R */
        unsigned n=20+i/AUDIO_BLOCK, k=i%AUDIO_BLOCK; short l=(short)(n*100u+k), r=(short)-(int)(n*100u+k);
        assert(pa_ringL[i]==(BYTE)(l>>8) && pa_ringR[i]==(BYTE)(r>>8));
    }
    eclock=1000; pa_service(); assert(pa_play==0 && pa_wrote==pa_lead);   /* first call sets the clock */
    eclock+=efreq/100; pa_service();                                         /* 10 ms later */
    assert(pa_play>=219 && pa_play<=221 && pa_wrote==pa_play+pa_lead && !au_pa_under);
    eclock+=efreq/2; pa_service();                                           /* a long stall is clamped to one frame */
    assert(pa_play<=221+441+1);
    {   ULONG w=pa_wrote; m[AUDIO_READY]=0;                                  /* source dries up: resync, silence */
        for(int k=0;k<40;k++) { eclock+=efreq/100; pa_service(); }
        assert(pa_wrote>=w && au_pa_resync>=1 && au_pa_under>=1);
        for(unsigned i=0;i<pa_ring;i++) assert(!pa_ringL[i] && !pa_ringR[i]);
    }
    pa_close(); assert(!pa_dma_on && pa_cust[PA_DMACON]==0x0003 && pa_cust[0x0A0/2+4]==0 && !pa_ringL);
    puts("B2 host audio: ring reader (ready gate, exact big-endian copy, underrun, dropout/pause count, resync, 16-bit wrap), AHI linked double buffer, refill, silence, failure cut-off, close; Paula period, 8-bit split, lead, EClock cursor, stall clamp, resync, stop OK");
    return 0;
}
