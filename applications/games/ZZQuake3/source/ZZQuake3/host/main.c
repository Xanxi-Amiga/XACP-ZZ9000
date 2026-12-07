/* SPDX-License-Identifier: GPL-2.0-or-later
 * ZZ9000 register protocol and byte order follow Xanxi's ZZVirtuaRacingRIX.
 * A6: native 640x480 or 320x240, triple P96 buffers with deferred PAN.
 * B2: life cycle of Core1 and exit sequence brought in line with the ZZQuake
 * and ZZVirtuaRacingRIX launchers: private 100 KiB stack (StackSwap),
 * ARM_RUN = 0 before loading and at the end of the session, audio output in
 * its own process (host/audio.h), no video register written while another
 * screen is in front.  ASCII only.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <exec/ports.h>
#include <devices/timer.h>
#include <libraries/configvars.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dos.h>
#include <proto/intuition.h>
#include <proto/expansion.h>
#include <proto/cybergraphics.h>
#include <proto/Picasso96.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <graphics/gfx.h>
#include <cybergraphx/cybergraphics.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <intuition/intuitionbase.h>
#include <devices/ahi.h>
#include <devices/inputevent.h>
#include <proto/keymap.h>
#include "../vendor/ioq3/code/client/keycodes.h"
#include "wire.h"
#include "stagesum.h"

struct Library *CyberGfxBase;
struct Library *P96Base;
static volatile UBYTE *board, *fb;
static volatile UWORD *shared;
static BPTR pak[NUM_FILES];            /* B3c: dos.library handles, one Read() per request */
static FILE *logfile;
static ULONG sizes[NUM_FILES];
static UBYTE *buffer, rgb[640*480*3];   /* buffer: AllocMem, long aligned */
#define ZZQ3_STACK_SIZE 100000UL
unsigned long __stack = ZZQ3_STACK_SIZE;   /* not honoured by the bebbo/libnix startup (4 KiB Shell stack
                                              measured in the other launchers): main() swaps the stack itself */
static struct Window *win;
static struct Screen *screen;
unsigned q3_width=640u;
static struct BitMap *back[2];
static ULONG p96_buf[3];
static unsigned front=0, render=1, pending=3, grant_serial, grant_token, pending_age;
static ULONG pan_ack, flipped;
static int pan_active;
#define ZZ_WR(o,v) (*(volatile UWORD *)(board+(o))=(UWORD)(v))
#define ZZ_RD(o) (*(volatile UWORD *)(board+(o)))
static ULONG mode=PRESENT_P96, p96_addr, p96_pitch, p96_format, p96_scale, options=OPT_DEFER|OPT_BULK|OPT_RING32|OPT_NORMAL|OPT_JIT|OPT_PLANEFAST|OPT_DMACOPY, options2;   /* 1.0 build 2/3: PL330 copy by default */
static int dma_explicit;   /* DMACOPY typed: refuse an ineligible mode instead of dropping it */
static void pan(ULONG a,int deferred) {
    ULONG off=a-ARM_BASE;
    if(deferred) ZZ_WR(0x44,1);
    ZZ_WR(0x10,0); ZZ_WR(0x12,0);
    ZZ_WR(0x14,p96_pitch/p96_bpp(p96_format));
    ZZ_WR(0x30,p96_bpp(p96_format)==2?1:2);
    ZZ_WR(0x0a,off>>16); ZZ_WR(0x0c,off);
}
static const int slow_poll=1; /* RPC policy stays unchanged */
static int slowvideo, timer_opened, no_postclean, bots_enable=1, game_jit;   /* 1.0: bots on unless NOBOTS */
static int keep_logs;
static ULONG max_fps;   /* 1.0: MAXFPS=n, 0 = com_maxfps 85 */   /* 1.0: KEEPLOGS = numbered logs in the drawer; default T:ZZQ3.log, rewritten each launch */
static struct MsgPort *video_port;
static struct timerequest *video_timer;
static int open_video_timer(void) {
    if(slowvideo || mode!=PRESENT_P96 || (options&OPT_SINGLE)) return 0;
    video_port=CreateMsgPort();
    if(!video_port) return 0;
    video_timer=(struct timerequest*)CreateIORequest(video_port,sizeof(*video_timer));
    if(!video_timer) return 0;
    if(OpenDevice("timer.device",UNIT_MICROHZ,(struct IORequest*)video_timer,0)) return 0;
    timer_opened=1;
    return 1;
}
static int sleep_video_tick(void) {
    video_timer->tr_node.io_Command=TR_ADDREQUEST;
    video_timer->tr_time.tv_secs=0;
    video_timer->tr_time.tv_micro=2000;
    return DoIO((struct IORequest*)video_timer)==0;
}
static void close_video_timer(void) {
    if(timer_opened) CloseDevice((struct IORequest*)video_timer);
    if(video_timer) DeleteIORequest((struct IORequest*)video_timer);
    if(video_port) DeleteMsgPort(video_port);
}
static ULONG read_count,read_bytes,print_count;
static ULONG prev_perf[15];
static int capture, bench_reported;
/* B3g: the TIMEDEMO result, shown in a requester on the Workbench once the game screen is closed */
static char bench_text[256];
static ULONG frames;
static ULONG swap16(UWORD x) { return (UWORD)((x>>8)|(x<<8)); }
static ULONG read_field(unsigned k) {
    return swap16(shared[2*k]) | (swap16(shared[2*k+1])<<16);
}
static void write_field(unsigned k,ULONG v) {
    shared[k*2]=swap16(v); shared[k*2+1]=swap16(v>>16);
}
static void run_cpu(ULONG addr) {
    *(volatile UWORD *)(board+0x90)=addr>>16;
    *(volatile UWORD *)(board+0x92)=(UWORD)addr;
}
/* RPC staging: Zorro III carries long words, so 32-bit cycles for the bulk
   (as ZZQuake's copy_ulong_staging: half the bus cycles of the word copy),
   the tail by words as before.  The staging window is long aligned. */
static void copy_to_card(volatile UWORD *dst,const UBYTE *src,ULONG len) {
    if(!((ULONG)src&1UL) && !((ULONG)dst&3UL)) {
        volatile ULONG *dl=(volatile ULONG*)dst; const ULONG *sl=(const ULONG*)src;
        ULONG n=len>>2;
        while(n--) *dl++=*sl++;
        dst=(volatile UWORD*)dl; src=(const UBYTE*)sl; len&=3UL;
    }
    while(len>=2) { *dst++=((UWORD)src[0]<<8)|src[1]; src+=2; len-=2; }
    if(len) *dst=(UWORD)*src<<8;
}
/* The blob image: word by word, exactly as every XACP launcher loads it
   (ZZQuake copy_uword), and read back the same way: number of words that
   differ, first offset.  The image buffer is padded to a long word. */
static void copy_words(volatile UWORD *dst,const UBYTE *src,ULONG len) {
    const UWORD *sw=(const UWORD*)src;
    ULONG n=(len+1UL)>>1, i;
    for(i=0;i<n;i++) dst[i]=sw[i];
}
static ULONG verify_card(volatile UWORD *card,const UBYTE *src,ULONG len,ULONG *first) {
    const UWORD *sw=(const UWORD*)src;
    ULONG n=(len+1UL)>>1, bad=0, i;
    for(i=0;i<n;i++) if(card[i]!=sw[i]) { if(!bad) *first=i<<1; bad++; }
    return bad;
}
#include "audio.h"
#include "music.h"
#include "b1_services.h"
/* B3c: the archives are read by dos.library.  A request of Core1 is one
   Seek() and one Read() of the bytes it asks for, straight into the transfer
   buffer; the C library stream read them through its own small buffer. */
static LONG pak_size(BPTR fh) {
    if(Seek(fh,0,OFFSET_END)==-1) return -1;
    return Seek(fh,0,OFFSET_BEGINNING);              /* the position it leaves: the end */
}
/* dos.library handles are not closed by the C library when the program
   ends: every way out closes them, exit() included. */
static void close_paks(void) {
    for(int p=0;p<NUM_FILES;p++) if(pak[p]) { Close(pak[p]); pak[p]=0; }
}
static int open_paks(void) {
    static int registered;
    if(!registered) { registered=1; atexit(close_paks); }
    for(int p=0;p<NUM_PAK;p++) {
        char name[]="baseq3/pak0.pk3"; name[10]='0'+p;
        pak[p]=Open((STRPTR)name,MODE_OLDFILE); if(!pak[p]) continue;
        LONG n=pak_size(pak[p]); if(n<=0) return 0;
        sizes[p]=n;
    }
    /* Optional loose demo, read via exactly the same bounded RPC as PK3s. */
    pak[FOUR_SLOT]=Open((STRPTR)"baseq3/demos/four.dm_68",MODE_OLDFILE);
    if(pak[FOUR_SLOT]) {
        LONG n=pak_size(pak[FOUR_SLOT]);
        if(n>0) sizes[FOUR_SLOT]=n;
        else { Close(pak[FOUR_SLOT]); pak[FOUR_SLOT]=0; }
    }
    return sizes[0]!=0;
}
/* Prefer a native low-res 16-bit mode, as in ZZQuakeGL. If unavailable,
   render 320x240 into a 640x480 screen, duplicating pixels on Core1. */
static int try_screen(ULONG scale,ULONG depth) {
    ULONG w=Q3_W*scale,h=Q3_H*scale,mid,mem,format,fmt=0,addr=0,pitch=0;
    mid=p96BestModeIDTags(P96BIDTAG_NominalWidth,w,P96BIDTAG_NominalHeight,h,
                        P96BIDTAG_Depth,depth,TAG_DONE);
    fprintf(logfile,"[DISPLAY] try %lux%lux%lu mode=%08lx\n",w,h,depth,mid);
    if(mid==(ULONG)INVALID_ID) return 0;
    screen=OpenScreenTags(NULL,SA_DisplayID,mid,SA_Width,w,SA_Height,h,
        SA_Depth,depth,SA_Quiet,TRUE,SA_ShowTitle,FALSE,SA_Type,CUSTOMSCREEN,TAG_DONE);
    if(!screen) screen=OpenScreenTags(NULL,SA_DisplayID,mid,SA_Type,CUSTOMSCREEN,SA_Quiet,TRUE,TAG_DONE);
    if(!screen) { fputs("[DISPLAY] OpenScreen failed\n",logfile); return 0; }
    mem=p96GetBitMapAttr(screen->RastPort.BitMap,P96BMA_MEMORY);
    pitch=p96GetBitMapAttr(screen->RastPort.BitMap,P96BMA_BYTESPERROW);
    format=p96GetBitMapAttr(screen->RastPort.BitMap,P96BMA_RGBFORMAT);
    fprintf(logfile,"[DISPLAY] actual=%ux%u memory=%08lx pitch=%lu format=%lu\n",
        (unsigned)screen->Width,(unsigned)screen->Height,mem,pitch,format);
    if(depth==16 && format==RGBFB_R5G6B5) fmt=OUT_RGB565_BE;
    else if(depth==16 && format==RGBFB_R5G6B5PC) fmt=OUT_RGB565_LE;
    else if(depth==32 && format==RGBFB_A8R8G8B8) fmt=OUT_ARGB32;
    if(mem>=(ULONG)fb && mem-(ULONG)fb<P96_HIGH-ARM_BASE) addr=ARM_BASE+mem-(ULONG)fb;
    if(screen->Width!=w || screen->Height!=h || !p96_grant_ok(addr,pitch,fmt,scale,Q3_W)) goto reject;
    win=OpenWindowTags(NULL,WA_CustomScreen,(ULONG)screen,WA_Left,0,WA_Top,0,
        WA_Width,w,WA_Height,h,WA_Borderless,TRUE,WA_Backdrop,TRUE,WA_Activate,TRUE,
        WA_ReportMouse,TRUE,WA_RMBTrap,TRUE,
        WA_IDCMP,IDCMP_RAWKEY|IDCMP_INACTIVEWINDOW|IDCMP_MOUSEMOVE|IDCMP_MOUSEBUTTONS|IDCMP_DELTAMOVE|IDCMP_ACTIVEWINDOW,TAG_DONE);
    if(!win) goto reject;
    p96_addr=addr; p96_pitch=pitch; p96_format=fmt; p96_scale=scale;
    fprintf(logfile,"[DISPLAY] accepted fmt=%lu scale=%lu\n",fmt,scale);
    return 1;
reject:
    fputs("[DISPLAY] rejected: size, format, address, pitch or input window\n",logfile);
    CloseScreen(screen); screen=NULL;
    return 0;
}
static int open_display(void) {
    if(mode==PRESENT_P96) {
        P96Base=OpenLibrary("Picasso96API.library",2);
        if(!P96Base) { fputs("[DISPLAY] Picasso96API.library unavailable\n",logfile); return 0; }
        return try_screen(1,16) || try_screen(1,32) || (Q3_W==320u && (try_screen(2,16) || try_screen(2,32)));
    } else {
        CyberGfxBase=OpenLibrary("cybergraphics.library",40);
        if(mode==PRESENT_WINDOW && !CyberGfxBase) return 0;
        win=OpenWindowTags(NULL,WA_Title,(ULONG)"ZZQuake3 B2",WA_InnerWidth,Q3_W,WA_InnerHeight,Q3_H,
            WA_DragBar,TRUE,WA_CloseGadget,TRUE,WA_DepthGadget,TRUE,WA_Activate,TRUE,
            WA_ReportMouse,TRUE,WA_RMBTrap,TRUE,
            WA_IDCMP,IDCMP_RAWKEY|IDCMP_CLOSEWINDOW|IDCMP_INACTIVEWINDOW|IDCMP_MOUSEMOVE|IDCMP_MOUSEBUTTONS|IDCMP_DELTAMOVE|IDCMP_ACTIVEWINDOW,TAG_DONE);
    }
    return win!=NULL;
}
/* Allocate two displayable VRAM bitmaps with the screen's exact pixel format.
   Keep all buffers allocated until Core1 has stopped and PAN restored. */
static int allocate_video(void) {
    if(mode!=PRESENT_P96 || (options&OPT_SINGLE)) return 1;
    struct BitMap *friend=screen->RastPort.BitMap;
    ULONG rgbf=p96GetBitMapAttr(friend,P96BMA_RGBFORMAT), span=Q3_H*p96_scale*p96_pitch;
    p96_buf[0]=p96_addr;
    for(unsigned i=0;i<2;i++) {
        ULONG mem,a,pitch,fmt;
        back[i]=p96AllocBitMap(Q3_W*p96_scale,Q3_H*p96_scale,p96_bpp(p96_format)*8,BMF_DISPLAYABLE|BMF_CLEAR,friend,rgbf);
        if(!back[i]) return 0;
        mem=p96GetBitMapAttr(back[i],P96BMA_MEMORY); pitch=p96GetBitMapAttr(back[i],P96BMA_BYTESPERROW); fmt=p96GetBitMapAttr(back[i],P96BMA_RGBFORMAT);
        if(mem<(ULONG)fb || mem-(ULONG)fb>=P96_HIGH-ARM_BASE) return 0;
        a=ARM_BASE+mem-(ULONG)fb;
        if(pitch!=p96_pitch || fmt!=rgbf || !p96_grant_ok(a,pitch,p96_format,p96_scale,Q3_W)) return 0;
        for(unsigned j=0;j<=i;j++) if(a<p96_buf[j]+span && p96_buf[j]<a+span) return 0;
        p96_buf[i+1]=a;
        fprintf(logfile,"[DISPLAY] back%u arm=%08lx pitch=%lu\n",i+1,a,pitch);
    }
    return 1;
}
static void grant(unsigned slot) {
    grant_serial=(grant_serial+1u)&0x3fffu; if(!grant_serial) grant_serial=1;
    grant_token=(grant_serial<<2)|slot;
    write_field(VIDEO_GRANT,grant_token);
}
/* B2: no video register is written while another screen is in front
   (ZZScreensaverM rc2: Picasso96 reprograms the card for the front screen
   while a launcher that keeps writing PAN ends in a garbled display or a
   reset).  One pointer read, never followed, no LockIBase. */
static int pan_suspended;
static ULONG pan_holds;
static int screen_is_front(void) { return !screen || IntuitionBase->FirstScreen==screen; }
static int video_poll(void) {
    if(!pan_active) return 1;
    if(!screen_is_front()) {
        if(!pan_suspended) {
            ZZ_WR(0x44,2);          /* drop a deferred PAN in flight */
            pan_suspended=1; pan_holds++;
            pending=3; pending_age=0;
        }
        return 1;
    }
    if(pan_suspended) {
        /* in front again: Picasso96 shows the screen bitmap, slot 0 */
        pan_suspended=0;
        front=0; pending=3; pending_age=0;
        render=1; grant(render);
        return 1;
    }
    if(pending<3u) {
        if(ZZ_RD(0x46)!=pan_ack) { front=pending; pending=3; flipped++; pending_age=0; }
        else if(++pending_age>(timer_opened && !slowvideo ? 1000u : 100u)) { fputs("[DISPLAY] PAN ACK timeout\n",logfile); return 0; }
    }
    if(pending==3u && read_field(VIDEO_DONE)==grant_token) {
        Forbid();                   /* test and register writes in one piece */
        if(screen_is_front()) {
            pan_ack=ZZ_RD(0x46); pending=render; pending_age=0;
            pan(p96_buf[pending],1);
            render=3u-front-pending; grant(render);
        }
        Permit();
    }
    return 1;
}
static void io_report(void);         /* B3a: disk and Zorro copy times of the window, defined with serve() */
static void report(int final) {
    ULONG now[15],d[15],seq=read_field(PERF_SEQ);
    if(seq&1u) return;
    now[0]=read_field(PERF_FRAMES);
    if(!final && frames && now[0]-prev_perf[0]<120u) return;
    for(unsigned i=1;i<5;i++) now[i]=read_field(PERF_FRAMES+i);
    for(unsigned i=5;i<15;i++) now[i]=read_field(PERF_DRAW_US+i-5);
    if(seq!=read_field(PERF_SEQ)) return; /* concurrent ARM update: retry next poll */
    if(!frames && now[0]) {
        frames=now[0];
        fprintf(logfile,"[68k] First completed frame counter=%lu\n",frames);
    } else frames=now[0];
    if(!final && now[0]-prev_perf[0]<120u) return;
    for(unsigned i=0;i<15;i++) { d[i]=now[i]-prev_perf[i]; prev_perf[i]=now[i]; }
    if(logfile && d[0]) {
        fprintf(logfile,"[B1 PERF] n=%lu elapsed_us=%lu gpu_end_us/frame=%lu copy_us/frame=%lu rpc_us/frame=%lu read_count=%lu read_bytes=%lu print_count=%lu\n",
            d[0],d[4],d[1]/d[0],d[2]/d[0],d[3]/d[0],read_count,read_bytes,print_count);
        fprintf(logfile,"[B1 DRAW] end_us/frame=%lu tris/frame=%lu verts/frame=%lu drops=%lu copied=%lu deform_us/frame=%lu vm_exclusive_us/frame=%lu xformed/frame=%lu flips_total=%lu\n",d[5]/d[0],d[6]/d[0],d[7]/d[0],d[8],d[9],d[10]/d[0],d[11]/d[0],d[12]/d[0],flipped);
        if(options&OPT_DESCCACHE) fprintf(logfile,"[B1 DESC] hits=%lu misses=%lu\n",d[13],d[14]);
        io_report();
        fflush(logfile);
    }
    read_count=read_bytes=print_count=0;
}
static int present(ULONG addr,ULONG pitch) {
    /* Both valid source addresses checked against G4C frame aperture. */
    ULONG off=(480u-Q3_H)*1280u;
    if((addr!=0x06600000UL+off && addr!=0x06696500UL+off) || pitch!=1280) return 0;
    if(mode!=PRESENT_WINDOW && !capture) return 1;
    UBYTE *d=rgb;
    for(int y=0;y<Q3_H;y++) {
        volatile UWORD *s=(volatile UWORD *)(fb+(addr-ARM_BASE)+y*pitch);
        for(int x=0;x<Q3_W;x++) {
            unsigned v=swap16(s[x]), r=v>>11, g=(v>>5)&63, b=v&31;
            *d++=(r<<3)|(r>>2); *d++=(g<<2)|(g>>4); *d++=(b<<3)|(b>>2);
        }
    }
    if(capture) {
        FILE *out=fopen("zzq3-b2-frame.ppm","wb");
        if(out) {
            int ok=fprintf(out,"P6\n%u %u\n255\n",Q3_W,Q3_H)>0 && fwrite(rgb,1,Q3_W*Q3_H*3u,out)==Q3_W*Q3_H*3u;
            if(fclose(out)) ok=0;
            fprintf(logfile,"[68k] frame %lu capture %s\n",frames,ok?"OK":"write failed");
        } else fputs("[68k] capture open failed\n",logfile);
        fflush(logfile);
        capture=0; write_field(CAPTURE_PENDING,0);
    }
    if(mode==PRESENT_WINDOW) WritePixelArray(rgb,0,0,Q3_W*3,win->RPort,win->BorderLeft,win->BorderTop,Q3_W,Q3_H,RECTFMT_RGB);
    return 1;
}
/* B3a: where the loading time goes.  Every file read is timed in two parts,
   the disk (fseek + fread on the 68k) and the copy to the card (Zorro III).
   What is left of the elapsed time is Core1's own work and the latency of the
   request/answer exchange, which Core1 reports itself ([B3a IO] Core1 waited). */
static struct MsgPort *clock_port;
static struct timerequest *clock_req;
static int clock_ok;
static ULONG io_disk_ticks, io_copy_ticks, io_freq;
static ULONG io_tot_reads, io_tot_bytes_k, io_tot_disk_ms, io_tot_copy_ms;
static void clock_open(void) {
    clock_port=CreateMsgPort();
    if(!clock_port) return;
    clock_req=(struct timerequest*)CreateIORequest(clock_port,sizeof(struct timerequest));
    if(!clock_req) return;
    if(OpenDevice("timer.device",UNIT_MICROHZ,(struct IORequest*)clock_req,0)) return;
    clock_ok=1;
    TimerBase=clock_req->tr_node.io_Device;
}
static void clock_close(void) {
    if(clock_ok) { TimerBase=NULL; CloseDevice((struct IORequest*)clock_req); clock_ok=0; }
    if(clock_req) { DeleteIORequest((struct IORequest*)clock_req); clock_req=NULL; }
    if(clock_port) { DeleteMsgPort(clock_port); clock_port=NULL; }
}
static void io_report(void) {
    ULONG per_ms, disk, copy;
    if(!read_count || !io_freq) { io_disk_ticks=io_copy_ticks=0; return; }
    per_ms=io_freq/1000UL; if(!per_ms) per_ms=1;
    disk=io_disk_ticks/per_ms; copy=io_copy_ticks/per_ms;
    fprintf(logfile,"[B3a IO] reads=%lu bytes=%lu disk_ms=%lu zorro_copy_ms=%lu\n",read_count,read_bytes,disk,copy);
    io_tot_reads+=read_count; io_tot_bytes_k+=read_bytes>>10; io_tot_disk_ms+=disk; io_tot_copy_ms+=copy;
    io_disk_ticks=io_copy_ticks=0;
}
/* B3c: a load is a run of requests, each sent as soon as Core1 has used the
   answer of the one before.  For LOAD_BURST_TICKS ticks after a request the
   idle loop looks at REQ at every 2 ms tick instead of sleeping ten of them.
   In play there are no requests and the loop is the one of B3b. */
#define LOAD_BURST_TICKS 50u
static unsigned load_burst;
/* B3d: a payload of Core1 in the staging buffer (see include/stagesum.h).
   dst receives len bytes (len+1 bytes of room).  1 = these are the bytes
   Core1 sent.  When the sum does not match the buffer is read again: at
   once, then after 2 ms ticks; as a last resort after clearing the data
   cache of the 68k over the buffer.  The counters say which step it took:
   that is the measurement of where the old bytes came from.
   B3e: 40 re-reads (about 80 ms) instead of 9: B3d logs showed right
   bytes at re-read 9, the last one allowed, during a TIMEDEMO. */
#define STAGE_REREADS 40u
static ULONG st_checks, st_stale, st_reread_ok, st_reread_max, st_cache_ok, st_failed;
static void stage_read(volatile UWORD *stage,UBYTE *dst,ULONG len) {
    for(ULONG i=0;i<len;i+=2) { UWORD w=stage[i/2]; dst[i]=w>>8; dst[i+1]=w; }
}
static int stage_take(volatile UWORD *stage,UBYTE *dst,ULONG len,ULONG sum,ULONG op) {
    ULONG tries;
    stage_read(stage,dst,len);
    if(!sum) return 1;                               /* blob older than B3d, or its unchecked last try */
    st_checks++;
    if(zz_stage_sum(dst,len)==sum) return 1;
    st_stale++;
    for(tries=1;tries<=STAGE_REREADS;tries++) {
        if(tries>1 && !(timer_opened && !slowvideo && sleep_video_tick())) Delay(1);
        stage_read(stage,dst,len);
        if(zz_stage_sum(dst,len)==sum) {
            st_reread_ok++; if(tries>st_reread_max) st_reread_max=tries;
            if(logfile) fprintf(logfile,"[B3d STAGE] op=%lu len=%lu: old bytes at the first read, right at re-read %lu\n",op,len,tries);
            return 1;
        }
    }
    CacheClearE((APTR)stage,len,CACRF_ClearD);
    stage_read(stage,dst,len);
    if(zz_stage_sum(dst,len)==sum) {
        st_cache_ok++;
        if(logfile) fprintf(logfile,"[B3d STAGE] op=%lu len=%lu: old bytes for %lu re-reads, right after CacheClearE\n",op,len,(ULONG)STAGE_REREADS);
        return 1;
    }
    st_failed++;
    if(logfile) fprintf(logfile,"[B3d STAGE] op=%lu len=%lu: still old bytes, sent back to Core1\n",op,len);
    return 0;
}
static void stage_report(void) {
    if(logfile) fprintf(logfile,"[B3d STAGE] checked=%lu stale=%lu right_at_reread=%lu (latest re-read %lu) right_after_cacheclear=%lu sent_back=%lu\n",
        st_checks,st_stale,st_reread_ok,st_reread_max,st_cache_ok,st_failed);
}
static void serve(ULONG req) {
    ULONG op=read_field(OP), a=read_field(ARG0), b=read_field(ARG1), n=read_field(ARG2);
    LONG result=-1;
    volatile UWORD *stage=(volatile UWORD *)(fb+(ARM_IO-ARM_BASE));
    if(op!=OP_FRAME) load_burst=LOAD_BURST_TICKS;
    if(op==OP_READ && a<NUM_FILES && pak[a] && b<=sizes[a] && n<=sizes[a]-b && n<=IO_BYTES) {
        struct EClockVal t0, t1, t2;
        ULONG fq=TimerBase?ReadEClock(&t0):0;
        if(Seek(pak[a],(LONG)b,OFFSET_BEGINNING)!=-1 && Read(pak[a],buffer,(LONG)n)==(LONG)n) {
            if(fq) ReadEClock(&t1);
            copy_to_card(stage,buffer,n); result=n; read_count++; read_bytes+=n;
            if(fq) { ReadEClock(&t2); io_disk_ticks+=t1.ev_lo-t0.ev_lo; io_copy_ticks+=t2.ev_lo-t1.ev_lo; io_freq=fq; }
        }
    } else if(op==OP_PRINT && a<=2048) {
        if(!stage_take(stage,buffer,a,n,op)) result=(LONG)RESULT_STALE;
        else {
            if(logfile) { fwrite(buffer,1,a,logfile); fflush(logfile); }
            result=0; print_count++;
        }
    } else if(op==OP_BENCH_RESULT && a>0 && a<=2048 && (options&OPT_TIMEDEMO)) {
        if(!stage_take(stage,buffer,a,n,op)) result=(LONG)RESULT_STALE;
        else {
        fwrite(buffer,1,a,stdout); fflush(stdout);
        {   unsigned k=a<sizeof(bench_text)-1u?a:(unsigned)sizeof(bench_text)-1u;
            memcpy(bench_text,buffer,k); bench_text[k]=0;
            while(k && (bench_text[k-1]=='\n' || bench_text[k-1]=='\r')) bench_text[--k]=0; }
        if(logfile) { fprintf(logfile,"[B1 BENCH] result delivered to CLI: %s\n",bench_text); fflush(logfile); }
        bench_reported=1; result=0;
        }
    } else if(op==OP_FRAME) { result=present(a,b)?0:-1; }
    else if(op==OP_AUDIO_RESET) result=0; /* B2: no RPC in the audio path; kept for the ABI */
    else if(op==OP_MUSIC_PLAY && a>=2 && a<=2u*MUSIC_NAME_MAX) result=stage_take(stage,buffer,a,n,op)?music_play(stage,a):(LONG)RESULT_STALE;
    else if(op==OP_MUSIC_STOP) { music_backend_stop(); result=0; }
    else if(op==OP_MUSIC_VOLUME && a<=256) { music_backend_volume((int)a); result=0; }
    else if(op==OP_FILE_WRITE && n && b<=IO_BYTES && !stage_take(stage,buffer,b,n,op)) result=(LONG)RESULT_STALE;  /* nothing written */
    else if(op>=OP_FILE_OPEN && op<=OP_FILE_SIZE) result=cfg_rpc(op,a,b,n,stage);
    if(result==(ULONG)-1 && logfile && !(op==OP_FILE_OPEN && b==CFG_READ)) { fprintf(logfile,"[B1 RPC ERROR] op=%lu arg0=%lu arg1=%lu arg2=%lu req=%lu\n",op,a,b,n,req); fflush(logfile); }
    write_field(RESULT,result);
    write_field(ACK,req);
}
static int input(void) {
    struct IntuiMessage *im; int stop=0; LONG dx=0,dy=0;
    while((im=(struct IntuiMessage*)GetMsg(win->UserPort))) {
        UWORD code=im->Code,qual=im->Qualifier;
        if(im->Class!=IDCMP_MOUSEMOVE && (dx||dy)) { input_event(INPUT_MOUSE,dx,dy); dx=dy=0; }
        if(im->Class==IDCMP_CLOSEWINDOW) stop=1;
        if(im->Class==IDCMP_INACTIVEWINDOW) input_clear();
        if(im->Class==IDCMP_ACTIVEWINDOW && blank_pointer) SetPointer(win,blank_pointer,1,16,0,0);
        if(im->Class==IDCMP_RAWKEY) {
            if(code==0x45 && ((options&(OPT_TIMEDEMO|OPT_DEMO)) || (qual&IEQUALIFIER_CONTROL))) stop=1;
            else if(code==0x59) { if(Q3_W<=640u) { capture=1; write_field(CAPTURE_PENDING,1); } }   /* B3e: no capture at 800 x 600 (640 x 480 buffer) */
            else if(!(options&OPT_TIMEDEMO)) raw_key(code,qual);
        }
        if(!(options&OPT_TIMEDEMO)) {
            if(im->Class==IDCMP_MOUSEMOVE) { dx+=im->MouseX; dy+=im->MouseY; }
            if(im->Class==IDCMP_MOUSEBUTTONS) {
                mouse_buttons(qual);
            }
        }
        ReplyMsg((struct Message*)im);
    }
    if(dx||dy) input_event(INPUT_MOUSE,dx,dy);
    return stop || (SetSignal(0,0)&SIGBREAKF_CTRL_C);
}
/* When there is no request: sleep for roughly 20 ms (ten 2 ms ticks) before
   re-reading REQ; only video and input are sampled in between.  In play this
   is exactly the old loop.  B3c: for LOAD_BURST_TICKS ticks after a request
   REQ is read at every tick, so that the next request of a load is seen
   within 2 ms.  REQ only: no access to ACK, OP, ARG or the staging area here. */
static void idle_wait(unsigned *stopping,ULONG previous) {
    if(!timer_opened || slowvideo || *stopping) { Delay(1); return; }
    for(unsigned i=0;i<10;i++) {
        if(!sleep_video_tick()) {
            slowvideo=1;
            fputs("[B1 VIDEO] timer I/O failed, fallback to Delay(1)\n",logfile);
            Delay(1); return;
        }
        if(!video_poll() || input()) {
            write_field(STOP,1); *stopping=1; return;
        }
        if(load_burst) load_burst--;
        if((fast_rpc || load_burst) && read_field(REQ)!=previous) return;
    }
}
/* No overwrite of earlier logs. Amiga DOS Lock distinguishes occupied
   filenames from a missing file; any other error stops startup. */
static FILE *open_unique_log(char *name, size_t cap) {
    char base[180]; size_t len=strlen(name);
    if(len<4u || len>=sizeof base || len+6u>=cap) return NULL;
    memcpy(base,name,len-4u); base[len-4u]=0;
    for(unsigned n=1;n<=9999u;n++) {
        sprintf(name,"%s_%04u.log",base,n);
        BPTR lock=Lock(name,ACCESS_READ);
        if(lock) { UnLock(lock); continue; }
        if(IoErr()!=ERROR_OBJECT_NOT_FOUND) return NULL;
        return fopen(name,"w");
    }
    return NULL;
}
static void report_error_mail(void) {
    ULONG n=read_field(ERROR_LEN), kind=read_field(ERROR_KIND);
    if(!n || n>=ERROR_TEXT_BYTES) return;
    char msg[ERROR_TEXT_BYTES];
    for(unsigned i=0;i<n;i+=4u) {
        ULONG word=read_field(ERROR_TEXT+i/4u);
        for(unsigned j=0;j<4u && i+j<n;j++) msg[i+j]=(char)(word>>(8u*j));
    }
    if(read_field(ERROR_LEN)!=n || read_field(ERROR_KIND)!=kind) return;
    msg[n]=0;
    fprintf(logfile,"[B1a ENGINE ERROR] kind=%lu: %s\n",kind,msg); fflush(logfile);
    if(read_field(FAILURE)) printf("Engine error: %s\n",msg);
}
/* An ARM exception taken by Core1 (core/vectors.S). */
static int fault_report(void) {
    ULONG m=read_field(FAULT_MARK);
    const char *what;
    if(!m) return 0;
    what=m==FAULT_DABT?"data abort":m==FAULT_PABT?"prefetch abort":m==FAULT_UNDEF?"undefined instruction":"unexpected exception";
    fprintf(logfile,"[B2 FAULT] %s pc=%08lx address=%08lx status=%08lx spsr=%08lx lr=%08lx sp=%08lx\n",what,
        read_field(FAULT_PC),read_field(FAULT_FAR),read_field(FAULT_FSR),read_field(FAULT_SPSR),read_field(FAULT_LR),read_field(FAULT_SP));
    fprintf(logfile,"[B2 FAULT] r0=%08lx r1=%08lx r2=%08lx r3=%08lx r12=%08lx stack=%08lx %08lx %08lx %08lx\n",
        read_field(FAULT_R0),read_field(FAULT_R1),read_field(FAULT_R2),read_field(FAULT_R3),read_field(FAULT_R12),
        read_field(FAULT_STK0),read_field(FAULT_STK1),read_field(FAULT_STK2),read_field(FAULT_STK3));
    fflush(logfile);
    printf("Core1 %s at pc=%08lx, address %08lx. See the log.\n",what,read_field(FAULT_PC),read_field(FAULT_FAR));
    return 1;
}
/* 68k stack of this task (bounds valid after the StackSwap of main()).
   used = depth here; peak = deepest point reached since the start, read from
   the fill pattern main() wrote into the private stack.  B1d ran all of this
   on the Shell stack (4 KiB measured in the other launchers). */
#define ZZQ3_STACK_FILL 0xA5
static UBYTE *g_stack_base;
static void stack_report(const char *tag) {
    struct Task *t=FindTask(NULL);
    volatile ULONG here=0;
    ULONG sp=(ULONG)&here, peak=0;
    if(g_stack_base) {
        ULONG i=0;
        while(i<ZZQ3_STACK_SIZE && g_stack_base[i]==ZZQ3_STACK_FILL) i++;
        peak=ZZQ3_STACK_SIZE-i;
    }
    fprintf(logfile,"[B2 STACK] %s: size=%lu used=%lu free=%lu peak=%lu\n",tag,
        (ULONG)t->tc_SPUpper-(ULONG)t->tc_SPLower,(ULONG)t->tc_SPUpper-sp,sp-(ULONG)t->tc_SPLower,peak);
}
/* ARM_RUN = 0: the "zero-address stop" of the firmware (core2.c,
   arm_app_run): CPU1 held in reset, trampoline cleared, Xil_DCacheFlush()
   = Core0 L1 and the shared L2 cleaned and invalidated, CPU1 released into
   its idle loop.  ZZVirtuaRacingRIX rc2 / v1.2 RC4 measured why it is
   needed: without it, dirty or stale L2 lines of the previous Core1 program
   were written back over the next blob image after the launcher had copied
   it, or read back through the cache by the new program.  Written before
   every blob copy and at the end of the session, whatever the blob state. */
static void arm_stop(const char *why) {
    ZZ_WR(0x90,0);
    ZZ_WR(0x92,0);
    Delay(5);
    if(logfile) { fprintf(logfile,"[B2 CORE1] ARM_RUN=0 %s\n",why); fflush(logfile); }
}
/* Copy the blob and read it back.  0 when the card holds the image. */
static ULONG load_image(const UBYTE *image,ULONG len,const char *why) {
    volatile UWORD *dst=(volatile UWORD*)(fb+(ARM_ENTRY-ARM_BASE));
    ULONG first=0, bad;
    copy_words(dst,image,len);
    bad=verify_card(dst,image,len,&first);
    fprintf(logfile,"[B2 LOAD] %s: %lu bytes, %lu words differ",why,len,bad);
    if(bad) fprintf(logfile,", first at +0x%lx",first);
    fputc('\n',logfile); fflush(logfile);
    return bad;
}
/* The display goes back to Picasso96 before anything else is undone:
   deferred PAN cancelled, two vertical blanks, immediate PAN on the screen
   bitmap Intuition knows (only if our screen is still in front), then the
   game screen behind the others, as the ZZQuake launcher does: from here
   Intuition owns the visible screen and no PAN is written any more.  The
   legacy PAN geometry registers are left as after power-on (X1 = Y1 = 0,
   X2 = 0: "width of the mode"), so that a program which writes PAN_HI/LO
   alone does not inherit our 640 or 320 pixel line. */
static void display_release(void) {
    if(pan_active) {
        ZZ_WR(0x44,2);
        Delay(2);
        Forbid();
        if(screen_is_front()) pan(p96_addr,0);
        Permit();
        Delay(1);
        pan_active=0;
        if(screen) { ScreenToBack(screen); Delay(2); }
        ZZ_WR(0x44,2);
        ZZ_WR(0x10,0); ZZ_WR(0x12,0); ZZ_WR(0x14,0);
    } else if(screen) { ScreenToBack(screen); Delay(2); }
}
/* Relaunch check after the firmware stop: the same blob, passive mode
   (no renderer, no RPC), fresh image read back first.  1 = Core1 restarted,
   cleared its BSS, allocated 8 MiB and parked.  Ends with ARM_RUN = 0. */
static int postclean(const UBYTE *image,ULONG len,int attempt) {
    ULONG bad, pe, pd, pa, pp, en, st;
    unsigned t;
    int ok;
    for(unsigned k=0;k<=B1_MAIL_LAST;k++) write_field(k,0);
    bad=load_image(image,len,attempt?"postclean image, second attempt":"postclean image");
    write_field(OPTIONS2,options2); write_field(B1A_ABI,B1A_ABI_MAGIC);
    write_field(POST_MODE,1);
    CacheClearU(); run_cpu(ARM_ENTRY);
    for(t=0;t<250;t++) {
        if(read_field(PARKED)==PARK_MAGIC) break;   /* done, or parked by a fault */
        Delay(1);
    }
    pe=read_field(POST_ENTERED); pd=read_field(POST_DONE); pa=read_field(POST_ALLOC); pp=read_field(PARKED);
    en=read_field(ENTRY_SEEN); st=read_field(EXIT_STAGE);
    ok=!bad && pe==POST_MAGIC_IN && pd==POST_MAGIC_OUT && pa && pp==PARK_MAGIC && !read_field(FAULT_MARK);
    fprintf(logfile,"[B2 POSTCLEAN] attempt=%d entry=%08lx stage=%lx entered=%08lx done=%08lx malloc=%08lx park=%08lx ticks=%u %s\n",
        attempt+1,en,st,pe,pd,pa,pp,t,ok?"OK":"INCOMPLETE");
    fault_report();
    fflush(logfile);
    arm_stop("after the relaunch check");
    return ok;
}
static int main_body(int argc,char **argv);
static int g_argc; static char **g_argv; static int g_main_rc;
static struct StackSwapStruct g_sss;
/* Run the program on its own 100 KiB stack, as the ZZPicoDrive and
   ZZVirtuaRacingRIX launchers do.  B1d ran on the 4 KiB Shell stack, AHI
   OpenDevice / AbortIO / CloseDevice and the C library included. */
int main(int argc,char **argv) {
    APTR stk;
    g_argc=argc; g_argv=argv; g_main_rc=20;
    stk=AllocMem(ZZQ3_STACK_SIZE,MEMF_PUBLIC);
    if(!stk) { puts("No memory for the program stack"); return 20; }
    memset(stk,ZZQ3_STACK_FILL,ZZQ3_STACK_SIZE);
    g_stack_base=(UBYTE*)stk;
    g_sss.stk_Lower=stk;
    g_sss.stk_Upper=(ULONG)stk+ZZQ3_STACK_SIZE;
    g_sss.stk_Pointer=(APTR)g_sss.stk_Upper;
    StackSwap(&g_sss);
    g_main_rc=main_body(g_argc,g_argv);
    StackSwap(&g_sss);
    FreeMem(stk,ZZQ3_STACK_SIZE);
    return g_main_rc;
}
static int main_body(int argc,char **argv) {
    int audio_out=AU_AHI, audio_lead=0;
    ULONG music_choice=MUSIC_MODE_MP3, music_mode=MUSIC_MODE_ENGINE;
    int mp3_started=0, mp3_stopped=1;
    int music_mhi=0, mhi_started=0; const char *mhi_driver="";
    ULONG ahi_unit=0;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"WINDOW")) mode=PRESENT_WINDOW;
        else if(!strcmp(argv[i],"NOPRESENT")) mode=PRESENT_NONE;
        else if(!strcmp(argv[i],"LEGACY")) mode=PRESENT_WINDOW;
        else if(!strcmp(argv[i],"SYNC")) options|=OPT_SYNC;
        else if(!strcmp(argv[i],"SCALAR")) options|=OPT_SCALAR;
        else if(!strcmp(argv[i],"DEFER")) options|=OPT_DEFER;
        else if(!strcmp(argv[i],"BASELINE")) { options&=~(OPT_BULK|OPT_RING32|OPT_PIPE|OPT_CULL|OPT_BOXFIT); options|=OPT_OLDSTATS; }
        else if(!strcmp(argv[i],"DIRECT")) options&=~(OPT_DEFER|OPT_PIPE);
        else if(!strcmp(argv[i],"BULK")) options|=OPT_BULK;
        else if(!strcmp(argv[i],"NOBULK")) options&=~OPT_BULK;
        else if(!strcmp(argv[i],"RING8")) options&=~OPT_RING32;
        else if(!strcmp(argv[i],"NOBURST")) options|=OPT_NOBURST;
        else if(!strcmp(argv[i],"NEONCOPY")) { options&=~OPT_DMACOPY; options|=OPT_NEONCOPY; }
        else if(!strcmp(argv[i],"DMACOPY")) { options&=~OPT_NEONCOPY; options|=OPT_DMACOPY; dma_explicit=1; }
        else if(!strcmp(argv[i],"PIPE")) { puts("PIPE retired in B1: no gain, black-screen risk."); return 10; }
        else if(!strcmp(argv[i],"NOSTAGECACHE")) options|=OPT_NOSTAGECACHE;
        else if(!strcmp(argv[i],"OLDVM")) { options&=~OPT_JIT; options|=OPT_OLDVM; }
        else if(!strcmp(argv[i],"INTERP")) options&=~(OPT_JIT|OPT_OLDVM);
        else if(!strcmp(argv[i],"NODMA")) options&=~(OPT_DMACOPY|OPT_NEONCOPY);
        else if(!strcmp(argv[i],"NOPLANEFAST")) options&=~OPT_PLANEFAST;
        else if(!strcmp(argv[i],"QUALITY")) options&=~(OPT_NORMAL|OPT_FAST);
        else if(!strcmp(argv[i],"BOTS")) bots_enable=1;
        else if(!strcmp(argv[i],"NOBOTS")) bots_enable=0;
        else if(!strcmp(argv[i],"SHOWFPS")) { options2|=OPT2_SHOWFPS; options2&=~OPT2_NOSHOWFPS; }
        else if(!strcmp(argv[i],"NOSHOWFPS")) { options2|=OPT2_NOSHOWFPS; options2&=~OPT2_SHOWFPS; }
        else if(!strcmp(argv[i],"GAMEJIT")) { game_jit=1; options&=~OPT_OLDVM; options|=OPT_JIT; }
        else if(!strcmp(argv[i],"NOGAMEJIT")) game_jit=0;
        else if(!strcmp(argv[i],"SOUND")) sound_choice=1;
        else if(!strcmp(argv[i],"NOSOUND")) sound_choice=0;
        else if(!strcmp(argv[i],"AHI")) { audio_out=AU_AHI; sound_choice=1; }
        else if(!strcmp(argv[i],"PAULA")) { audio_out=AU_PAULA; sound_choice=1; }
        else if(!strncmp(argv[i],"AHIUNIT=",8)) { ahi_unit=strtoul(argv[i]+8,NULL,10); if(ahi_unit>3) { puts("AHIUNIT=0..3"); return 10; } }
        else if(!strncmp(argv[i],"AUDIOLEAD=",10)) { audio_lead=atoi(argv[i]+10); if(audio_lead<2 || audio_lead>12) { puts("AUDIOLEAD=2..12 (blocks of 23 ms)"); return 10; } }
        else if(!strcmp(argv[i],"KEEPLOGS")) keep_logs=1;
        else if(!strncmp(argv[i],"MAXFPS=",7)) { max_fps=strtoul(argv[i]+7,NULL,10); if(max_fps<10 || max_fps>125) { puts("MAXFPS=10..125"); return 10; } }
        else if(!strcmp(argv[i],"LEGACYMAP")) options2|=OPT2_LEGACYMAP;
        else if(!strcmp(argv[i],"NOMUSICCACHE")) options2|=OPT2_NOMUSICCACHE;
        else if(!strcmp(argv[i],"ZONE48")) options2|=OPT2_ZONE48;
        else if(!strcmp(argv[i],"NOMP3")) music_choice=MUSIC_MODE_ENGINE;
        else if(!strcmp(argv[i],"WAVMUSIC")) music_choice=MUSIC_MODE_MP3_OR_WAV;
        else if(!strcmp(argv[i],"AHIKEEP")) au_idle_ok=0;
        /* B3b: the music options of the other ZZQuake launchers */
        else if(!strcmp(argv[i],"MUSIC=MP3")) { music_choice=MUSIC_MODE_MP3; music_mhi=0; }    /* MP3 by XACP: Core0 decodes */
        else if(!strcmp(argv[i],"MUSIC=MHI")) { music_choice=MUSIC_MODE_MP3; music_mhi=1; }    /* MP3 by an MHI driver */
        else if(!strcmp(argv[i],"MUSIC=WAV")) { music_choice=MUSIC_MODE_ENGINE; music_mhi=0; } /* the tracks of the paks */
        else if(!strcmp(argv[i],"MUSIC=NONE") || !strcmp(argv[i],"MUSIC=OFF")) { music_choice=MUSIC_MODE_OFF; music_mhi=0; }
        else if(!strncmp(argv[i],"MUSIC=",6)) { printf("Unknown %s: MUSIC=MP3, MUSIC=MHI, MUSIC=WAV or MUSIC=NONE\n",argv[i]); return 20; }
        else if(!strncmp(argv[i],"MHIDRIVER=",10)) mhi_driver=argv[i]+10;
        else if(!strcmp(argv[i],"MHI")) music_mhi=1;                                           /* B3a spelling, kept */
        else if(!strcmp(argv[i],"FASTRPC")) fast_rpc_choice=1;
        else if(!strcmp(argv[i],"SLOWRPC")) fast_rpc_choice=0;
        else if(!strcmp(argv[i],"CONFIG")) config_choice=1;
        else if(!strcmp(argv[i],"NOCONFIG")) config_choice=0;
        else if(!strcmp(argv[i],"JIT")) { options&=~OPT_OLDVM; options|=OPT_JIT; }
        else if(!strcmp(argv[i],"DESCCACHE")) options|=OPT_DESCCACHE;
        else if(!strcmp(argv[i],"PLANEFAST")) options|=OPT_PLANEFAST;
        else if(!strcmp(argv[i],"NOGEOMFAST")) options|=OPT_NOGEOMFAST;
        else if(!strcmp(argv[i],"LOD2")) options|=OPT_LOD2;
        else if(!strcmp(argv[i],"VMPROFILE")) options|=OPT_VMPROFILE;
        else if(!strcmp(argv[i],"NOPOSTCLEAN")) no_postclean=1;
        else if(!strcmp(argv[i],"NORMAL")) { options&=~OPT_FAST;options|=OPT_NORMAL; }
        else if(!strcmp(argv[i],"FAST")) { options&=~OPT_NORMAL;options|=OPT_FAST; }
        else if(!strcmp(argv[i],"CULL")) options|=OPT_CULL;
        else if(!strcmp(argv[i],"BOXFIT")) options|=OPT_BOXFIT;
        else if(!strcmp(argv[i],"320")) q3_width=320;
        else if(!strcmp(argv[i],"640")) q3_width=640;
        else if(!strcmp(argv[i],"800")) q3_width=800;   /* B3e: blob zzq3_800.bin */
        else if(!strcmp(argv[i],"SINGLE")) options|=OPT_SINGLE;
        else if(!strcmp(argv[i],"NOSNAP")) options|=OPT_NOSNAP;
        else if(!strcmp(argv[i],"SLOWVIDEO")) slowvideo=1;
        else if(!strcmp(argv[i],"INDEXED")) { options|=OPT_INDEXED;options&=~OPT_BULK; }
        else if(!strcmp(argv[i],"PROFILE")) options|=OPT_PROFILE;
        else if(!strcmp(argv[i],"FIRETRACE")) options|=OPT_FIRETRACE;
        else if(!strcmp(argv[i],"TIMEDEMO")) options|=OPT_TIMEDEMO;
        else if(!strcmp(argv[i],"DEMO")) options|=OPT_DEMO;
        else { puts("Usage: ZZQuake3 [WINDOW|NOPRESENT] [320|640|800] [FAST|NORMAL|QUALITY] [AHI|PAULA|NOSOUND] [MUSIC=MP3|MHI|WAV|NONE] [MHIDRIVER=name.library] [WAVMUSIC] [AHIUNIT=n] [AUDIOLEAD=n] [BOTS|NOBOTS] [SHOWFPS|NOSHOWFPS] [MAXFPS=n] [KEEPLOGS] [JIT|INTERP|OLDVM] [GAMEJIT|NOGAMEJIT] [CONFIG|NOCONFIG] [FASTRPC|SLOWRPC] [TIMEDEMO|DEMO]\n"
                    "Diagnostics: [LEGACYMAP] [NOMUSICCACHE] [ZONE48] [AHIKEEP] [NOPOSTCLEAN] [SINGLE] [NOSNAP] [INDEXED] [PROFILE] [FIRETRACE] [SLOWVIDEO] [SYNC] [SCALAR] [DEFER|DIRECT] [BASELINE|BULK|NOBULK] [RING8] [NOBURST] [NEONCOPY|DMACOPY|NODMA] [NOSTAGECACHE|DESCCACHE] [PLANEFAST|NOPLANEFAST] [NOGEOMFAST] [LOD2] [VMPROFILE] [CULL] [BOXFIT]"); return 10; }
    }
    if((options&OPT_PIPE) && (!(options&OPT_TIMEDEMO) || mode==PRESENT_WINDOW || (options&(OPT_SYNC|OPT_SINGLE)))) { puts("PIPE is an experimental TIMEDEMO-only mode; no WINDOW/SYNC/SINGLE.");return 10; }
    /* 1.0 build 3: the PL330 copy is the default in full screen at 320, 640 and 800; WINDOW, SINGLE
       and SCALAR keep the Core1 copy (NODMA gives the Core1 copy everywhere).  Core1 still falls
       back to its own copy for a screen it cannot take (32-bit, doubled 320 pixels). */
    if((options&OPT_DMACOPY) && (mode!=PRESENT_P96 || (options&(OPT_SINGLE|OPT_SCALAR)))) {
        if(dma_explicit) { puts("DMACOPY needs full screen (no WINDOW, SINGLE or SCALAR)."); return 10; }
        options&=~OPT_DMACOPY;
    }
    if((options&OPT_JIT) && (options&(OPT_OLDVM|OPT_VMPROFILE|OPT_PROFILE))) { puts("JIT cannot be combined with OLDVM or VM profiling in B1."); return 10; }
    fast_rpc=fast_rpc_choice>=0?fast_rpc_choice:0; /* A10 baseline by default */
    if(!(options&OPT_JIT)) game_jit=0;
    config_enabled=config_choice>=0?config_choice:!(options&(OPT_TIMEDEMO|OPT_DEMO));
    if((options&OPT_TIMEDEMO) && (options&OPT_DEMO)) { puts("Choose TIMEDEMO or DEMO, not both."); return 10; }
    if(Q3_W==800u && (mode==PRESENT_WINDOW || (options&OPT_SYNC))) { puts("800 x 600 runs full screen only (no WINDOW or SYNC)."); return 10; }
    const char *blob_name=Q3_W==800u?"zzq3_800.bin":"zzq3.bin";   /* 1.0: release names */
    int rc=10, started=0, audio_on=0;
    struct ConfigDev *cd;
    FILE *blob=NULL;
    UBYTE *image=NULL;
    long len=0;
    buffer=AllocMem(IO_BYTES+4,MEMF_PUBLIC);
    if(!buffer) { puts("No memory"); return 20; }
    if(!open_paks()) { puts("Missing or unreadable baseq3/pak0.pk3"); goto end; }
    blob=fopen(blob_name,"rb");
    if(!blob || fseek(blob,0,SEEK_END)) { printf("Cannot open %s\n",blob_name); goto end; }
    len=ftell(blob);
    if(len<=0 || len>0x180000 || fseek(blob,0,SEEK_SET)) goto end;
    image=AllocMem((len+3)&~3L,MEMF_PUBLIC|MEMF_CLEAR);
    if(!image || fread(image,1,len,blob)!=(size_t)len) { printf("Cannot read %s\n",blob_name); goto end; }
    cd=FindConfigDev(NULL,0x6D6E,0x04);
    if(!cd) cd=FindConfigDev(NULL,0x6D6E,0x0A);
    if(!cd || cd->cd_BoardSize < 0x07000000) { puts("ZZ9000 Z3 aperture unavailable"); goto end; }
    board=(volatile UBYTE*)cd->cd_BoardAddr; fb=board+0x10000;
    shared=(volatile UWORD*)(fb+(ARM_MAIL-ARM_BASE));
    char logname[180];
#ifndef ZZQ3_BUILD_PROFILE
#define ZZQ3_BUILD_PROFILE "unknown"
#endif
    sprintf(logname,"zzq3_" ZZQ3_BUILD_PROFILE "_%u_%s%s%s%s%s%s%s%s%s%s%s_%lx.log",Q3_W,mode==PRESENT_WINDOW?"window":mode==PRESENT_NONE?"nopresent":"fullscreen",
        options&OPT_SYNC?"_sync":"", options&OPT_SCALAR?"_scalar":"",options&OPT_DEFER?"_defer":"",options&OPT_SINGLE?"_single":"",options&OPT_NOSNAP?"_nosnap":"",options&OPT_INDEXED?"_indexed":"",options&OPT_PROFILE?"_profile":"",options&OPT_FIRETRACE?"_firetrace":"",slowvideo?"_slowvideo":"",options&OPT_TIMEDEMO?"_timedemo":options&OPT_DEMO?"_demo":"",options);
    if(no_postclean) { char *ext=strrchr(logname,'.'); if(ext) strcpy(ext,"_nopostclean.log"); }
    if(keep_logs) logfile=open_unique_log(logname,sizeof logname);
    else { strcpy(logname,"T:ZZQ3.log"); logfile=fopen(logname,"w"); }   /* 1.0: one log in RAM */
    if(!logfile) { printf("Cannot create the log %s\n",logname); goto end; }
    printf("Log: %s\n",logname);
    stack_report("start");
    clock_open();
    options2=(options2&~(0xFFul<<OPT2_MAXFPS_SHIFT))|(max_fps<<OPT2_MAXFPS_SHIFT);
    fprintf(logfile,"[ZZQuake3 1.0] launcher, clock=%d, maxfps=%lu\n",clock_ok,max_fps?max_fps:85ul);
    KeymapBase=OpenLibrary("keymap.library",37);
    if(!open_display()) { printf("Cannot open the requested display. See %s.\n",logname); goto end; }
    if(mode==PRESENT_P96) { blank_pointer=AllocMem(6*sizeof(UWORD),MEMF_CHIP|MEMF_CLEAR); if(blank_pointer) SetPointer(win,blank_pointer,1,16,0,0); }
    if(!allocate_video()) { puts("Cannot allocate safe P96 backbuffers. See log; try SINGLE for comparison."); goto end; }
    if(!open_video_timer()) slowvideo=1;
    /* The previous Core1 program is stopped and the caches are flushed
       BEFORE anything of ours is written to the card (VRRIX v1.2 RC4). */
    arm_stop("before loading (previous Core1 program stopped, caches flushed)");
    for(unsigned k=0;k<=B1_MAIL_LAST;k++) write_field(k,0);
    int want_audio=sound_choice>=0?sound_choice:!(options&OPT_TIMEDEMO);
    if(want_audio) {
        audio_on=audio_start(audio_out,ahi_unit);
        if(audio_on) fprintf(logfile,"[B2 AUDIO] %s, stereo S16 %u Hz, %u frames/block, separate process\n",audio_out==AU_PAULA?"Paula AUD0+AUD1 direct":"AHI",AUDIO_RATE,AUDIO_BLOCK);
        else {
            fprintf(logfile,"[B2 AUDIO] %s unavailable (code %ld): continuing silently\n",audio_out==AU_PAULA?"Paula":"AHI",au_fail_code);
            printf("%s unavailable: continuing silently.\n",audio_out==AU_PAULA?"Paula":"AHI");
        }
    }
    fprintf(logfile,"[B2 HOST] audio=%d output=%s unit=%lu lead=%d fast_rpc=%d config=%d keymap=%d bots=%d gamejit=%d map=%s musiccache=%d zone=%d\n",audio_on,
        !audio_on?"none":audio_out==AU_PAULA?"paula":"ahi",ahi_unit,audio_lead,fast_rpc,config_enabled,KeymapBase!=NULL,bots_enable,game_jit,
        (options2&OPT2_LEGACYMAP)?"legacy":"strict",!(options2&OPT2_NOMUSICCACHE),(options2&OPT2_ZONE48)?48:24);
    fprintf(logfile,"[B1 BUILD] %s\n",ZZQ3_BUILD_PROFILE);
    fprintf(logfile,"[B1 RENDER] bulk=%u ring=%u pipe=%u visual=%s\n",!!(options&OPT_BULK),(options&OPT_RING32)?32u:8u,!!(options&OPT_PIPE),(options&OPT_FAST)?"FAST vertex-lit":(options&OPT_NORMAL)?"NORMAL lightmaps":"QUALITY");
    fprintf(logfile,"[B1 JIT] requested=%u\n",!!(options&OPT_JIT));
    fprintf(logfile,"[B1 OPT] stagecache=%u threadedvm=%u postclean=%u vmprofile=%u\n",!(options&OPT_NOSTAGECACHE),!(options&(OPT_OLDVM|OPT_JIT)),!no_postclean,!!(options&(OPT_VMPROFILE|OPT_PROFILE)));
    fprintf(logfile,"[B1 PRESENT] requested=%s\n",(options&OPT_DMACOPY)?"PL330 checked":(options&OPT_NEONCOPY)?"NEON":"A7 burst");
    fprintf(logfile,"[B1 DESC] cache=%u planefast=%u\n",!!(options&OPT_DESCCACHE),!!(options&OPT_PLANEFAST));
    fprintf(logfile,"[B1 GEOM] early=%u lod2=%u\n",!(options&(OPT_NOGEOMFAST|OPT_OLDSTATS)),!!(options&OPT_LOD2));
    fprintf(logfile,"[B1 VIDEO] idle tick=%u us, RPC idle max %u ms\n",slowvideo?20000u:2000u,fast_rpc&&!slowvideo?2u:20u);
    fprintf(logfile,"[B3c HOST] loading: REQ read at every tick for %u ms after a request; archives read by dos.library\n",LOAD_BURST_TICKS*2u);
    fprintf(logfile,"[B1] mode=%lu p96=%08lx pitch=%lu format=%lu scale=%lu options=%lu slow_poll=%d\n",mode,p96_addr,p96_pitch,p96_format,p96_scale,options,slow_poll);
    fprintf(logfile,"[B1 DEMO] loose four.dm_68 size=%lu; mode=%s\n",sizes[FOUR_SLOT],options&OPT_TIMEDEMO?"timedemo":options&OPT_DEMO?"demo":"map");
    fflush(logfile);
    puts("Starting ZZQuake3 1.0. Esc opens the menu; Ctrl+Esc or Ctrl+C quits. TIMEDEMO exits by itself.");
    if(load_image(image,len,"blob image")) {
        /* once more from scratch, as the VRRIX launcher does */
        arm_stop("before the second load");
        if(load_image(image,len,"blob image, second load")) { puts("The blob does not read back from the ZZ9000. See the log."); goto end; }
    }
    for(int k=0;k<NUM_FILES;k++) write_field(PAK_SIZE+k,sizes[k]);
    write_field(PRESENT_MODE,mode); write_field(P96_ADDR,p96_addr);
    write_field(P96_PITCH,p96_pitch); write_field(OPTIONS,options); write_field(OPTIONS2,options2);
    write_field(P96_FORMAT,p96_format); write_field(P96_SCALE,p96_scale);
    write_field(AUDIO_ENABLE,(audio_on?1UL:0UL)|((ULONG)audio_lead<<8)); write_field(CONFIG_ENABLE,config_enabled);
    music_mode=audio_on?music_choice:MUSIC_MODE_ENGINE;   /* no sound output, no music either */
    write_field(MUSIC_MODE,music_mode);
    fprintf(logfile,"[B3 MUSIC] mode=%s\n",music_mode==MUSIC_MODE_OFF?"none":
        music_mode==MUSIC_MODE_MP3?(music_mhi?"MP3 files in baseq3/music/, played by an MHI driver":"MP3 files in baseq3/music/, decoded by Core0"):
        music_mode==MUSIC_MODE_MP3_OR_WAV?"MP3 file when present, else the WAV track of the pak":"WAV tracks of the paks, mixed by Core1");
    write_field(GAME_JIT,game_jit); write_field(BOTS_ENABLE,bots_enable); write_field(B1A_ABI,B1A_ABI_MAGIC);
    write_field(VID_WIDTH,Q3_W); write_field(P96_BUF1,p96_buf[1]); write_field(P96_BUF2,p96_buf[2]);
    if(mode==PRESENT_P96 && !(options&OPT_SINGLE)) {
        Forbid();
        if(screen_is_front()) { ZZ_WR(0x44,2); pan(p96_addr,0); }
        Permit();
        pan_active=1; grant(render);
    }
    CacheClearU(); run_cpu(ARM_ENTRY); started=1;
    for(int t=0;t<500 && read_field(BOOT)!=BOOT_MAGIC && !read_field(FAULT_MARK);t++) Delay(1);
    if(read_field(BOOT)!=BOOT_MAGIC) { fprintf(logfile,"[B2] BOOT mismatch: %08lx expected %08lx entry=%08lx stage=%lx REQ=%lu\n",read_field(BOOT),(ULONG)BOOT_MAGIC,read_field(ENTRY_SEEN),read_field(EXIT_STAGE),read_field(REQ)); puts("Core1 boot timeout"); goto end; }
    /* The music process is created only once Core1 runs (rule of the ZZQuake
       launchers).  No stream is opened here: the first track of the game does. */
    if((music_mode==MUSIC_MODE_MP3 || music_mode==MUSIC_MODE_MP3_OR_WAV) && music_mhi) {
        /* B3a: the MP3 file goes to an MHI driver (AmiBlaster, AmiGUS, MPegIt...):
           decoding and output are the sound card's, nothing passes through
           Core0, AHI or the Zorro bus.  The driver is named by MHIDRIVER=. */
        mhi_started=1;
        mhi_on=zzq_mhi_init(mhi_driver);
        zzq_mhi_drain_log(logfile);
        fprintf(logfile,"[B3 MUSIC] MHI backend %s (driver %s)\n",mhi_on?"running":"NOT available: no MP3 music",mhi_driver[0]?mhi_driver:"not given: MHIDRIVER=name.library");
        fflush(logfile);
    } else if(music_mode==MUSIC_MODE_MP3 || music_mode==MUSIC_MODE_MP3_OR_WAV) {
        mp3_started=1;
        mp3_on=zzq_mp3_start(board,fb,ahi_unit);
        fprintf(logfile,"[B3 MUSIC] MP3 backend %s (AHI unit %lu)\n",mp3_on?"running":"NOT available: no MP3 music",ahi_unit);
        fflush(logfile);
    }
    ULONG previous=0; unsigned stopping=0; int audio_fail_seen=0;
    while(read_field(PARKED)!=PARK_MAGIC) {
        ULONG req=read_field(REQ);
        if(req!=previous) { serve(req); previous=req; }
        else { idle_wait(&stopping,previous); report(0); if(mp3_on) zzq_mp3_drain_log(logfile); if(mhi_on) zzq_mhi_drain_log(logfile); }
        if(au_failed && !audio_fail_seen) { audio_fail_seen=1; fprintf(logfile,"[B2 AUDIO] output failed while running (code %ld): silence from here\n",au_fail_code); fflush(logfile); }
        if(!stopping && read_field(FAILURE)) { write_field(STOP,1); stopping=1; }
        if(!stopping && !video_poll()) { write_field(STOP,1); stopping=1; } /* Keep the proven A0 RPC polling cadence. */
        if(!stopping && input()) { write_field(STOP,1); stopping=1; }
        if(stopping) { Delay(1); if(++stopping>500) { puts("Stop timeout"); goto end; } }
    }
    rc=(read_field(FAILURE) || ((options&OPT_TIMEDEMO) && !bench_reported))?10:0;
    if(rc) printf("Core1 stopped with an error. See %s.\n",logname);
end:
    /* 0. Music: its process pushes MP3 data to Core0 and plays the PCM.  It is
          stopped first, and nothing restarts Core1 while it lives (rule of the
          ZZQuake launchers: no ARM_RUN of the relaunch check with it alive). */
    if(mp3_started) {
        mp3_stopped=zzq_mp3_shutdown() && zzq_mp3_safe();
        mp3_on=0;
        if(logfile) {
            zzq_mp3_drain_log(logfile); zzq_mp3_summary(logfile);
            fprintf(logfile,"[B3 MUSIC] tracks played=%lu without MP3 file=%lu process %s\n",music_plays,music_missing,mp3_stopped?"stopped":"STILL ALIVE");
        }
    }
    if(mhi_started) {
        mp3_stopped=zzq_mhi_shutdown() && zzq_mhi_safe();
        mhi_on=0;
        if(logfile) {
            zzq_mhi_drain_log(logfile); zzq_mhi_summary(logfile);
            fprintf(logfile,"[B3 MUSIC] tracks played=%lu without MP3 file=%lu MHI process %s\n",music_plays,music_missing,mp3_stopped?"stopped":"STILL ALIVE");
        }
    }
    /* 1. Audio: its process reads the PCM ring and the mailbox. */
    audio_stop();
    if(logfile) {
        if(io_tot_reads) fprintf(logfile,"[B3a IO] session: reads=%lu KiB=%lu disk_ms=%lu zorro_copy_ms=%lu\n",io_tot_reads,io_tot_bytes_k,io_tot_disk_ms,io_tot_copy_ms);
        stage_report();
        audio_log(logfile);
        fprintf(logfile,"[B2 INPUT] overflows=%lu pan_holds=%lu\n",input_overflows,pan_holds);
    }
    for(unsigned j=0;j<8;j++) if(cfg_files[j].file) cfg_close(j,0);
    if(started) {
        /* The card serves these reads through the cache of Core0, refreshed at
           every video interrupt: two ticks, so that the diagnostics below are
           what Core1 wrote last (B2 logs showed stage=2 next to safe=SAFE). */
        Delay(2);
        ULONG parked=read_field(PARKED), safe=read_field(EXIT_SAFE), drain=read_field(EXIT_DRAIN_RC);
        int clean=parked==PARK_MAGIC && safe==EXIT_SAFE_MAGIC && !drain &&
                  read_field(ENTRY_SEEN)==ENTRY_MAGIC && read_field(BOOT)==BOOT_MAGIC;
        int restart=-1;
        fprintf(logfile,"[B2 EXIT] entry=%08lx boot=%08lx park=%08lx fail=%lu\n",read_field(ENTRY_SEEN),read_field(BOOT),parked,read_field(FAILURE));
        report_error_mail();
        fault_report();
        fprintf(logfile,"[B2 RECOVERY] phase=%lu stage=%lu safe=%08lx drain=%08lx strict_map=%lu music_tracks=%lu music_bytes=%lu music_streamed=%lu\n",
            read_field(CORE_PHASE),read_field(EXIT_STAGE),safe,drain,read_field(MAP_STRICT),read_field(MUSIC_TRACKS),read_field(MUSIC_BYTES),read_field(MUSIC_MISSES));
        report(1);
        /* 2. The display goes back to Picasso96. */
        display_release();
        /* 3. End of the Core1 session, whatever the state of the blob: the
              firmware holds CPU1 in reset and flushes L1 and the shared L2.
              After this nothing of ours runs on Core1 and nothing of ours is
              left in the caches: the Picasso96 memory can be given back.
              (B1d either relaunched the blob over an unflushed L2, or, when
              the stop was not confirmed, kept the screen and its bitmaps
              allocated for ever and asked for a power cycle.) */
        arm_stop(clean?"at the end of the session":"at the end of the session (stop of Core1 NOT confirmed by the blob)");
        /* 4. Relaunch check: does Core1 start again and run a fresh image? */
        if(!mp3_stopped) {
            fputs("[B3 MUSIC] the music process did not stop: relaunch check skipped\n",logfile);
            puts("The music process did not stop: relaunch check skipped.");
            if(rc<10) rc=10;
        } else if(!no_postclean) {
            restart=postclean(image,len,0);
            if(!restart) { Delay(10); restart=postclean(image,len,1); }
        }
        if(restart==0) rc=10;
        if(clean && restart!=0) {
            fprintf(logfile,"[B2 VERDICT] clean exit%s\n",restart<0?" (relaunch check skipped)":", Core1 restart confirmed");
            puts(restart<0?"Exit: OK":"Exit: OK, Core1 restart confirmed");
        } else if(restart==0) {
            fputs("[B2 VERDICT] Core1 does not restart after the firmware stop: power cycle before another Core1 program\n",logfile);
            puts("Core1 does not restart. Power cycle before another Core1 program. See the log.");
        } else {
            if(rc<10) rc=10;
            fprintf(logfile,"[B2 VERDICT] Core1 stopped by the firmware%s; the GPU drain was not confirmed: if the next RasterIX program reports an init failure, power cycle\n",
                restart>0?" and restarted correctly":"");
            puts("Core1 did not stop by itself; it was stopped by the firmware. See the log.");
        }
        stack_report("exit");
    } else display_release();
    /* 5. Core1 sits in the firmware idle loop: give everything back. */
    if(logfile) { fclose(logfile); logfile=NULL; }
    close_video_timer();
    clock_close();
    for(unsigned i=0;i<2;i++) if(back[i]) p96FreeBitMap(back[i]);
    if(win) CloseWindow(win);
    if(blank_pointer) FreeMem(blank_pointer,6*sizeof(UWORD));
    if(KeymapBase) CloseLibrary(KeymapBase);
    if(screen) CloseScreen(screen);
    if(P96Base) CloseLibrary(P96Base);
    if(CyberGfxBase) CloseLibrary(CyberGfxBase);
    if(image) FreeMem(image,(len+3)&~3L);
    if(blob) fclose(blob);
    close_paks();
    if(buffer) FreeMem(buffer,IO_BYTES+4);
    /* B3g: the TIMEDEMO score on the Workbench, whether started from the
       Shell or from ZZQuake3GUI (whose output goes to a file) */
    if(bench_reported && bench_text[0]) {
        static char text[400];
        struct EasyStruct es;
        APTR args[1];
        sprintf(text,"Timedemo four  -  %lu x %lu  %s\n\n%s",(unsigned long)Q3_W,(unsigned long)Q3_H,
                (options&OPT_FAST)?"FAST":(options&OPT_NORMAL)?"NORMAL":"QUALITY",bench_text);
        memset(&es,0,sizeof(es));
        es.es_StructSize=sizeof(es);
        es.es_Title=(UBYTE *)"ZZQuake3";
        es.es_TextFormat=(UBYTE *)"%s";
        es.es_GadgetFormat=(UBYTE *)"OK";
        args[0]=(APTR)text;
        EasyRequestArgs(NULL,&es,NULL,args);
    }
    return rc;
}
