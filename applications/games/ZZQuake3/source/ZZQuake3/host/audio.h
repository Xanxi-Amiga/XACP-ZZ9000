/* SPDX-License-Identifier: GPL-2.0-or-later
 * ZZQuake3 B2 audio output on the 68k.
 *
 * As in the ZZQuake launchers, the main program never touches AHI or Paula:
 * one separate process owns the output.  It sleeps until a buffer is wanted,
 * copies whole PCM blocks from the Core1 ring (big-endian stereo S16, 32-bit
 * Zorro III reads, no conversion) and publishes its read count in AUDIO_RD.
 * B1d polled AHI from the RPC loop: a 64 KiB file read starved the two
 * 23 ms requests.
 *
 * Two outputs, same ring:
 *   AHI   unit 0 by default; double CMD_WRITE buffer linked with ahir_Link,
 *         event driven on the reply port (pattern of ZZDoom zz_ahi.c and of
 *         the ZZVirtuaRacingRIX launcher, with its hardened completion check).
 *   PAULA AUD0 (left) + AUD1 (right) allocated through audio.device and
 *         driven directly from two looping Chip RAM rings, 8 bits, EClock
 *         cursor and guard band: the backend of the ZZPicoDrive /
 *         ZZVirtuaRacingRIX launchers, fed block by block.  No AHI involved.
 *
 * The process uses exec, timer.device, audio.device and ahi.device, and
 * dos.library only for Delay() while AHI is left idle: no file access and no
 * C library I/O, the statistics are plain variables the main program prints.
 * Included after main.c's mailbox helpers.
 * ASCII only.
 */
#include <exec/tasks.h>
#include <exec/execbase.h>            /* CACRF_ClearD */
#include <devices/audio.h>
#include <dos/dosextens.h>            /* struct Process */
#include <dos/dostags.h>
#include <proto/timer.h>

#define AU_NONE  0
#define AU_AHI   1
#define AU_PAULA 2

struct Device *TimerBase;            /* ReadEClock.  B3a: opened by the main program (clock_open); the Paula
                                        backend sets it only if the main program could not */
static int pa_owns_timerbase;

static int au_backend=AU_NONE;       /* requested output */
static ULONG au_unit=0;              /* AHI unit */
static volatile int au_state;        /* 0 starting, 1 running, -1 failed to open */
static volatile int au_stop;
static volatile int au_failed;       /* output gave up while running */
static volatile LONG au_fail_code;
static struct Process *au_proc;
static struct Task *au_main;
static BYTE au_ready_sig=-1, au_done_sig=-1;
/* statistics, written by the audio process */
static volatile ULONG au_blocks, au_silence, au_underruns, au_resyncs, au_refills, au_bad;
/* An interruption of the PCM stream is a run of fetches that found nothing.
   Short runs are stalls of Core1 during play (what one hears as a dropout);
   long ones are level loads, when the engine does not mix at all. */
static volatile ULONG au_glitches, au_glitch_fetches, au_pauses;
static ULONG au_gap, au_gap_limit=20;
/* B3: during a level load the engine mixes nothing for a minute or two.  B2
   kept sending silence to AHI all that time; measured on the A4000, loading
   ran at 0.61 MB/s with AHI against 0.84 with Paula and 0.93 without sound.
   The AHI chain is now left to run dry after half a second of silence and is
   restarted when PCM is back.  AHIKEEP gives the B2 behaviour to compare. */
static int au_idle_ok=1;
static volatile ULONG au_idles;
static volatile ULONG au_pa_fills, au_pa_under, au_pa_resync;
static volatile LONG au_pa_fill_min=0x7fffffffL, au_pa_fill_max=-0x7fffffffL;
static volatile ULONG au_pa_rate, au_pa_period;

static UWORD au_rd;                  /* blocks taken, modulo 65536 */
static int au_started;               /* a real block has been played */

/* One block for the output: 1 = PCM copied, 0 = nothing ready (dst untouched).
   Reads two mailbox words and, when a block is there, 512 long words. */
static int au_fetch(ULONG *dst) {
    UWORD wr, avail;
    if(!read_field(AUDIO_READY)) return 0;
    wr=(UWORD)read_field(AUDIO_WR);
    avail=(UWORD)(wr-au_rd);
    if(avail>AUDIO_SLOTS) {          /* Core1 restarted its mixer or lapped us */
        au_rd=wr; au_resyncs++;
        write_field(AUDIO_RD,au_rd);
        return 0;
    }
    if(!avail) { if(au_started) { au_underruns++; au_gap++; } return 0; }
    {
        volatile ULONG *src=(volatile ULONG*)(fb+(AUDIO_ADDR-ARM_BASE)+(ULONG)(au_rd&(AUDIO_SLOTS-1u))*AUDIO_BYTES);
        unsigned i;
        for(i=0;i<AUDIO_BYTES/4u;i++) dst[i]=src[i];
    }
    if(au_gap) {
        if(au_gap<=au_gap_limit) { au_glitches++; au_glitch_fetches+=au_gap; } else au_pauses++;
        au_gap=0;
    }
    au_rd++; au_blocks++; au_started=1;
    write_field(AUDIO_RD,au_rd);
    return 1;
}

/* Blocks waiting in the ring, without taking any. */
static unsigned au_waiting(void) {
    UWORD avail;
    if(!read_field(AUDIO_READY)) return 0;
    avail=(UWORD)((UWORD)read_field(AUDIO_WR)-au_rd);
    return avail<=AUDIO_SLOTS?avail:0;
}

/* ------------------------------------------------------------------ AHI */
static struct MsgPort *ahi_mp;
static struct AHIRequest *ahi_req[2];
static ULONG *ahi_buf[2];
static BYTE ahi_dev=-1;
static int ahi_sent[2];
static ULONG ahi_silent_run;         /* buffers of silence sent in a row */

static void ahi_send(int i,struct AHIRequest *link) {
    struct AHIRequest *q=ahi_req[i];
    if(!au_fetch(ahi_buf[i])) { memset(ahi_buf[i],0,AUDIO_BYTES); au_silence++; ahi_silent_run++; }
    else ahi_silent_run=0;
    q->ahir_Std.io_Message.mn_Node.ln_Pri=0;
    q->ahir_Std.io_Flags=0; q->ahir_Std.io_Error=0; q->ahir_Std.io_Command=CMD_WRITE;
    q->ahir_Std.io_Data=ahi_buf[i]; q->ahir_Std.io_Length=AUDIO_BYTES; q->ahir_Std.io_Offset=0;
    q->ahir_Frequency=AUDIO_RATE; q->ahir_Type=AHIST_S16S;
    q->ahir_Volume=0x10000; q->ahir_Position=0x8000;
    q->ahir_Link=link;
    SendIO((struct IORequest*)q);
    ahi_sent[i]=1; au_refills++;
}
static int ahi_open(void) {
    int i;
    ahi_mp=CreateMsgPort();
    if(!ahi_mp) return 0;
    ahi_req[0]=(struct AHIRequest*)CreateIORequest(ahi_mp,sizeof(struct AHIRequest));
    if(!ahi_req[0]) return 0;
    ahi_req[0]->ahir_Version=4;
    ahi_dev=OpenDevice((STRPTR)AHINAME,au_unit,(struct IORequest*)ahi_req[0],0);
    if(ahi_dev) { au_fail_code=ahi_dev; return 0; }
    ahi_req[1]=(struct AHIRequest*)AllocMem(sizeof(struct AHIRequest),MEMF_PUBLIC|MEMF_CLEAR);
    if(!ahi_req[1]) return 0;
    *ahi_req[1]=*ahi_req[0];
    for(i=0;i<2;i++) {
        ahi_buf[i]=(ULONG*)AllocMem(AUDIO_BYTES,MEMF_PUBLIC|MEMF_CLEAR);
        if(!ahi_buf[i]) return 0;
    }
    return 1;
}
static void ahi_close(void) {
    int i;
    for(i=0;i<2;i++) if(ahi_req[i] && ahi_sent[i]) {
        AbortIO((struct IORequest*)ahi_req[i]);
        WaitIO((struct IORequest*)ahi_req[i]);
        ahi_sent[i]=0;
    }
    if(ahi_dev==0) { CloseDevice((struct IORequest*)ahi_req[0]); ahi_dev=-1; }
    if(ahi_req[1]) { FreeMem(ahi_req[1],sizeof(struct AHIRequest)); ahi_req[1]=NULL; }
    if(ahi_req[0]) { DeleteIORequest((struct IORequest*)ahi_req[0]); ahi_req[0]=NULL; }
    for(i=0;i<2;i++) if(ahi_buf[i]) { FreeMem(ahi_buf[i],AUDIO_BYTES); ahi_buf[i]=NULL; }
    if(ahi_mp) { DeleteMsgPort(ahi_mp); ahi_mp=NULL; }
}
/* Every completion is checked: a request the driver refuses comes back at
   once with io_Error set, and resending it blindly would spin this
   priority 5 process.  After 16 bad completions in a row nothing is resent;
   the main program sees au_failed and goes on without sound. */
static void ahi_run(void) {
    ULONG mask=1UL<<ahi_mp->mp_SigBit;
    ULONG bad_run=0;
    ahi_send(0,NULL);
    ahi_send(1,ahi_req[0]);
    while(!au_stop) {
        struct AHIRequest *done;
        ULONG sigs=Wait(mask|SIGBREAKF_CTRL_C);
        if(sigs&SIGBREAKF_CTRL_C) break;
        while((done=(struct AHIRequest*)GetMsg(ahi_mp))) {
            int i=(done==ahi_req[0])?0:1;
            ahi_sent[i]=0;
            if(done->ahir_Std.io_Error) {
                au_bad++;
                if(!au_fail_code) au_fail_code=done->ahir_Std.io_Error;
                if(++bad_run>=16UL) { au_failed=1; continue; }
            } else bad_run=0;
            if(au_failed || au_stop) continue;
            /* the engine is not mixing: let the chain run dry */
            if(au_idle_ok && ahi_silent_run>au_gap_limit && !au_waiting()) continue;
            /* link to the request still playing, never to a finished one */
            ahi_send(i,ahi_sent[i^1]?ahi_req[i^1]:NULL);
        }
        if(!ahi_sent[0] && !ahi_sent[1] && !au_failed && !au_stop) {
            /* Nothing is playing and AHI has nothing to mix.  Sleep by ticks
               until two blocks wait, then start the chain as at the beginning. */
            au_idles++;
            while(!au_stop && au_waiting()<2u) Delay(1);
            if(au_stop) break;
            ahi_silent_run=0;
            ahi_send(0,NULL);
            ahi_send(1,ahi_req[0]);
        }
    }
}

/* ---------------------------------------------------------------- Paula */
#define PA_DMACON (0x096/2)
#define PA_CLOCK_PAL 3546895UL
static volatile UWORD *const pa_cust=(volatile UWORD*)0xDFF000;
static struct MsgPort *pa_mp, *pa_tport;
static struct IOAudio *pa_alloc;
static struct timerequest *pa_treq;
static int pa_open_ok, pa_timer_ok, pa_dma_on;
static BYTE *pa_ringL, *pa_ringR;
static ULONG pa_spf, pa_adv, pa_ring, pa_lead, pa_period, pa_rate;
static ULONG pa_wrote, pa_play;      /* samples written / estimated played */
static ULONG pa_last_eclk, pa_efreq;
static int pa_have_clk;
static unsigned long long pa_acc;
static ULONG pa_blk[AUDIO_BYTES/4u]; /* one PCM block in Fast RAM */
static unsigned pa_blk_pos=AUDIO_BLOCK;

static void pa_ch_regs(UWORD base,ULONG ptr,ULONG len_words) {
    volatile UWORD *c=pa_cust;
    c[base/2]=(UWORD)(ptr>>16);
    c[base/2+1]=(UWORD)ptr;
    c[(base+4)/2]=(UWORD)len_words;
    c[(base+6)/2]=(UWORD)pa_period;
    c[(base+8)/2]=0;
}
/* Fill the Chip rings up to play + lead, never closer than one service
   period to the play cursor from behind. */
static void pa_fill(void) {
    long cap=(long)pa_play+(long)(pa_ring-pa_spf);
    long target=(long)pa_play+(long)pa_lead;
    if(target>cap) target=cap;
    while((long)(target-(long)pa_wrote)>0) {
        ULONG pos;
        const BYTE *frame;
        if(pa_blk_pos>=AUDIO_BLOCK) {
            if(!au_fetch(pa_blk)) break;
            pa_blk_pos=0;
        }
        frame=(const BYTE*)&pa_blk[pa_blk_pos++];   /* L hi, L lo, R hi, R lo */
        pos=pa_wrote%pa_ring;
        pa_ringL[pos]=frame[0];
        pa_ringR[pos]=frame[2];
        pa_wrote++;
    }
}
static int pa_open(void) {
    static UBYTE map01[]={0x03};
    pa_period=(PA_CLOCK_PAL+AUDIO_RATE/2)/AUDIO_RATE;
    pa_rate=PA_CLOCK_PAL/pa_period;
    au_pa_rate=pa_rate; au_pa_period=pa_period;
    pa_adv=AUDIO_RATE/50;
    pa_spf=AUDIO_RATE/50+64;
    pa_ring=24UL*pa_spf;
    pa_lead=3UL*pa_spf;
    pa_tport=CreateMsgPort();
    if(!pa_tport) return 0;
    pa_treq=(struct timerequest*)CreateIORequest(pa_tport,sizeof(struct timerequest));
    if(!pa_treq) return 0;
    if(OpenDevice((STRPTR)"timer.device",UNIT_MICROHZ,(struct IORequest*)pa_treq,0)) return 0;
    pa_timer_ok=1;
    if(!TimerBase) { TimerBase=pa_treq->tr_node.io_Device; pa_owns_timerbase=1; }
    pa_mp=CreateMsgPort();
    if(!pa_mp) return 0;
    pa_alloc=(struct IOAudio*)CreateIORequest(pa_mp,sizeof(struct IOAudio));
    if(!pa_alloc) return 0;
    pa_alloc->ioa_Request.io_Message.mn_Node.ln_Pri=0;
    pa_alloc->ioa_Data=map01; pa_alloc->ioa_Length=sizeof(map01);
    if(OpenDevice((STRPTR)"audio.device",0,(struct IORequest*)pa_alloc,0)) { au_fail_code=1; return 0; }
    pa_open_ok=1;
    if((UBYTE)(ULONG)pa_alloc->ioa_Request.io_Unit!=0x03) { au_fail_code=2; return 0; }
    pa_ringL=(BYTE*)AllocMem(pa_ring,MEMF_CHIP|MEMF_CLEAR);
    pa_ringR=(BYTE*)AllocMem(pa_ring,MEMF_CHIP|MEMF_CLEAR);
    if(!pa_ringL || !pa_ringR) { au_fail_code=3; return 0; }
    pa_wrote=0; pa_play=0; pa_have_clk=0; pa_acc=0; pa_efreq=0;
    return 1;
}
static void pa_start(void) {
    volatile UWORD *c=pa_cust;
    pa_fill();
    CacheClearE(pa_ringL,pa_ring,CACRF_ClearD);
    CacheClearE(pa_ringR,pa_ring,CACRF_ClearD);
    Disable();
    pa_ch_regs(0x0A0,(ULONG)pa_ringL,pa_ring/2);
    pa_ch_regs(0x0B0,(ULONG)pa_ringR,pa_ring/2);
    c[0x0A0/2+4]=48;
    c[0x0B0/2+4]=48;
    c[PA_DMACON]=0x8203;
    Enable();
    pa_dma_on=1;
}
/* EClock cursor, resynchronisation, fill, guard band (ZZPicoDrive backend). */
static void pa_service(void) {
    struct EClockVal ev;
    ULONG now, delta, adv;
    long fill;
    pa_efreq=ReadEClock(&ev);
    now=ev.ev_lo;
    if(pa_have_clk) {
        delta=now-pa_last_eclk;
        if(pa_efreq && delta>pa_efreq/4) delta=pa_efreq/50;
    } else { delta=0; pa_have_clk=1; }
    pa_last_eclk=now;
    if(pa_efreq) {
        pa_acc+=(unsigned long long)delta*(unsigned long long)pa_rate;
        adv=(ULONG)(pa_acc/pa_efreq);
        pa_acc%=pa_efreq;
    } else adv=pa_adv/2;
    pa_play+=adv;
    if((long)((long)pa_play-(long)pa_wrote)>0) {
        if(au_started) au_pa_under++;
        if((long)((long)pa_play-(long)pa_wrote)>(long)pa_lead) {
            memset(pa_ringL,0,pa_ring); memset(pa_ringR,0,pa_ring);
            pa_wrote=pa_play; au_pa_resync++;
        }
    }
    pa_fill();
    {   /* silence right after the write position: an underrun replays nothing old */
        ULONG gpos=pa_wrote%pa_ring, glen=pa_lead, first;   /* up to the resynchronisation threshold */
        if(gpos+glen<=pa_ring) { memset(pa_ringL+gpos,0,glen); memset(pa_ringR+gpos,0,glen); }
        else {
            first=pa_ring-gpos;
            memset(pa_ringL+gpos,0,first); memset(pa_ringR+gpos,0,first);
            memset(pa_ringL,0,glen-first); memset(pa_ringR,0,glen-first);
        }
    }
    fill=(long)pa_wrote-(long)pa_play;
    if(fill<au_pa_fill_min) au_pa_fill_min=fill;
    if(fill>au_pa_fill_max) au_pa_fill_max=fill;
    au_pa_fills++;
    CacheClearE(pa_ringL,pa_ring,CACRF_ClearD);
    CacheClearE(pa_ringR,pa_ring,CACRF_ClearD);
}
static void pa_run(void) {
    ULONG mask=1UL<<pa_tport->mp_SigBit;
    pa_start();
    while(!au_stop) {
        ULONG sigs;
        pa_treq->tr_node.io_Command=TR_ADDREQUEST;
        pa_treq->tr_time.tv_secs=0;
        pa_treq->tr_time.tv_micro=10000;
        SendIO((struct IORequest*)pa_treq);
        sigs=Wait(mask|SIGBREAKF_CTRL_C);
        if(sigs&SIGBREAKF_CTRL_C) {
            AbortIO((struct IORequest*)pa_treq);
            WaitIO((struct IORequest*)pa_treq);
            break;
        }
        WaitIO((struct IORequest*)pa_treq);
        pa_service();
    }
}
static void pa_close(void) {
    volatile UWORD *c=pa_cust;
    if(pa_dma_on) {
        Disable();
        c[0x0A0/2+4]=0; c[0x0B0/2+4]=0;
        c[PA_DMACON]=0x0003;         /* our two channels only */
        Enable();
        pa_dma_on=0;
    }
    if(pa_open_ok) { CloseDevice((struct IORequest*)pa_alloc); pa_open_ok=0; }
    if(pa_alloc) { DeleteIORequest((struct IORequest*)pa_alloc); pa_alloc=NULL; }
    if(pa_mp) { DeleteMsgPort(pa_mp); pa_mp=NULL; }
    if(pa_timer_ok) { if(pa_owns_timerbase) { TimerBase=NULL; pa_owns_timerbase=0; } CloseDevice((struct IORequest*)pa_treq); pa_timer_ok=0; }
    if(pa_treq) { DeleteIORequest((struct IORequest*)pa_treq); pa_treq=NULL; }
    if(pa_tport) { DeleteMsgPort(pa_tport); pa_tport=NULL; }
    if(pa_ringL) { FreeMem(pa_ringL,pa_ring); pa_ringL=NULL; }
    if(pa_ringR) { FreeMem(pa_ringR,pa_ring); pa_ringR=NULL; }
}

/* -------------------------------------------------------------- process */
static void au_entry(void) {
    int ok=(au_backend==AU_PAULA)?pa_open():ahi_open();
    au_state=ok?1:-1;
    Signal(au_main,1UL<<au_ready_sig);
    if(ok) { if(au_backend==AU_PAULA) pa_run(); else ahi_run(); }
    if(au_backend==AU_PAULA) pa_close(); else ahi_close();
    Forbid();                        /* until this process is gone */
    Signal(au_main,1UL<<au_done_sig);
}
/* 1 = output open and running.  The ring read count starts at 0. */
static int audio_start(int backend,ULONG unit) {
    au_backend=backend; au_unit=unit;
    if(backend==AU_NONE) return 0;
    au_main=FindTask(NULL);
    au_ready_sig=AllocSignal(-1); au_done_sig=AllocSignal(-1);
    if(au_ready_sig<0 || au_done_sig<0) goto fail;
    au_state=0; au_stop=0; au_failed=0; au_rd=0; au_started=0;
    au_gap=0; au_gap_limit=(backend==AU_PAULA)?50:20;   /* half a second: 10 ms services or 23 ms blocks */
    /* same tags as the audio process of the ZZPicoDrive / ZZVirtuaRacingRIX launchers */
    au_proc=(struct Process*)CreateNewProcTags(NP_Entry,(ULONG)au_entry,NP_Name,(ULONG)"ZZQuake3 audio",
                              NP_Priority,5L,NP_StackSize,16384UL,TAG_DONE);
    if(!au_proc) goto fail;
    Wait(1UL<<au_ready_sig);
    if(au_state==1) return 1;
    Wait(1UL<<au_done_sig);          /* it has cleaned up after the failed open */
    au_proc=NULL;
fail:
    if(au_ready_sig>=0) { FreeSignal(au_ready_sig); au_ready_sig=-1; }
    if(au_done_sig>=0) { FreeSignal(au_done_sig); au_done_sig=-1; }
    au_backend=AU_NONE;
    return 0;
}
static void audio_stop(void) {
    if(!au_proc) return;
    au_stop=1;
    Signal(&au_proc->pr_Task,SIGBREAKF_CTRL_C);
    Wait(1UL<<au_done_sig);
    au_proc=NULL;
    FreeSignal(au_ready_sig); FreeSignal(au_done_sig);
    au_ready_sig=au_done_sig=-1;
}
static void audio_log(FILE *f) {
    if(au_backend==AU_NONE) { fputs("[B2 AUDIO] output=none\n",f); return; }
    fprintf(f,"[B2 AUDIO] output=%s blocks=%lu silence=%lu underruns=%lu resyncs=%lu bad=%lu failed=%d code=%ld core1_late=%lu\n",
        au_backend==AU_PAULA?"paula":"ahi",au_blocks,au_silence,au_underruns,au_resyncs,au_bad,au_failed,au_fail_code,read_field(AUDIO_LATE));
    fprintf(f,"[B2 AUDIO] dropouts during play=%lu (empty fetches %lu), pauses over 0.5 s (loading)=%lu, AHI left idle=%lu times\n",
        au_glitches,au_glitch_fetches,au_pauses,au_idles);
    if(au_backend==AU_PAULA)
        fprintf(f,"[B2 PAULA] rate=%lu period=%lu services=%lu underruns=%lu resyncs=%lu fill_min=%ld fill_max=%ld\n",
            au_pa_rate,au_pa_period,au_pa_fills,au_pa_under,au_pa_resync,au_pa_fill_min,au_pa_fill_max);
}
