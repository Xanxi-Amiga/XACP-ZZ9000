/* B3d: the check sum on what Core1 puts in the staging buffer for the 68k.
 * test_b3d_stage.py pastes the functions of host/main.c (HOST_CODE) and of
 * core/system.c (CORE_CODE) as they are. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "stagesum.h"
typedef unsigned short UWORD; typedef unsigned char UBYTE; typedef unsigned int ULONG; typedef int LONG; typedef void *APTR;
#define CACRF_ClearD 0x800u
/* ---- the card as the 68k sees it: big-endian words; the new bytes appear after some event ---- */
static UWORD card[1024];
static UBYTE pending[2048]; static ULONG pending_len;
static int appear_after_ticks=-1, appear_after_clear, ticks, clears, delays;
static void card_put(const UBYTE *b,ULONG n) { for(ULONG i=0;i<n;i+=2) card[i/2]=(UWORD)((b[i]<<8)|(i+1<n?b[i+1]:0)); }
static void arrive(void) { if(pending_len) { card_put(pending,pending_len); pending_len=0; } }
static int timer_opened=1, slowvideo;
static int sleep_video_tick(void) { ticks++; if(appear_after_ticks>=0 && ticks>=appear_after_ticks) arrive(); return 1; }
static void Delay(LONG t) { (void)t; delays++; sleep_video_tick(); }
static void CacheClearE(APTR a,ULONG n,ULONG f) { (void)a; (void)n; assert(f==CACRF_ClearD); clears++; if(appear_after_clear) arrive(); }
static FILE *logfile;
HOST_CODE
/* ---- Core1 ---- */
static unsigned char staging[4096];
static unsigned n_req, last_sum, stale_answers, seen_a, seen_b; static int answer;
static int request(unsigned op,unsigned a,unsigned b,unsigned c) {
    (void)op; n_req++; last_sum=c; seen_a=a; seen_b=b;
    if(stale_answers) { stale_answers--; return (int)RESULT_STALE; }
    return answer;
}
CORE_CODE
static void old_then(const char *old,const char *new_,int after_ticks,int after_clear) {
    memset(card,0,sizeof card); card_put((const UBYTE*)old,strlen(old));
    memcpy(pending,new_,strlen(new_)); pending_len=strlen(new_);
    appear_after_ticks=after_ticks; appear_after_clear=after_clear; ticks=clears=delays=0;
}
int main(void) {
    UBYTE dst[2050]; const char *a="Sarge^7 connected\n", *b="Sarge^7 entered the game\n";
    ULONG sum=zz_stage_sum((const UBYTE*)b,strlen(b));
    logfile=tmpfile();
    assert(zz_stage_sum((const UBYTE*)"",0)!=0 && sum!=zz_stage_sum((const UBYTE*)a,strlen(a)));
    /* the bytes are there: one read, nothing else */
    old_then(a,b,-1,0); arrive();
    assert(stage_take(card,dst,strlen(b),sum,2)==1 && !memcmp(dst,b,strlen(b)) && !ticks && !clears && st_checks==1 && !st_stale);
    /* no sum (older blob, or the unchecked last try): what is there is taken, as before */
    old_then(a,b,-1,0);
    assert(stage_take(card,dst,strlen(b),0,2)==1 && !memcmp(dst,a,strlen(a)) && st_checks==1);
    /* the case of the logs: old bytes at first, the new ones a little later */
    old_then(a,b,3,0);
    assert(stage_take(card,dst,strlen(b),sum,2)==1 && !memcmp(dst,b,strlen(b)));
    assert(st_stale==1 && st_reread_ok==1 && st_reread_max==4 && !clears && !st_failed);
    /* visible only after the data cache of the 68k is cleared */
    old_then(a,b,-1,1);
    assert(stage_take(card,dst,strlen(b),sum,2)==1 && !memcmp(dst,b,strlen(b)));
    assert(st_stale==2 && st_cache_ok==1 && clears==1 && ticks==(int)STAGE_REREADS-1);
    /* never: refused */
    old_then(a,b,-1,0);
    assert(stage_take(card,dst,strlen(b),sum,2)==0 && st_failed==1 && clears==1);
    /* without the 2 ms timer the wait is Delay() */
    timer_opened=0; old_then(a,b,2,0);
    assert(stage_take(card,dst,strlen(b),sum,2)==1 && delays>=1); timer_opened=1;
    /* odd length, a whole block of a file */
    { static UBYTE big[65536], out[65538]; static UWORD bigcard[32769];
      for(unsigned i=0;i<sizeof big;i++) big[i]=(UBYTE)(i*7u+i/251u);
      for(unsigned i=0;i<sizeof big;i+=2) bigcard[i/2]=(UWORD)((big[i]<<8)|big[i+1]);
      assert(stage_take(bigcard,out,65536,zz_stage_sum(big,65536),9)==1 && !memcmp(out,big,65536));
      assert(stage_take(bigcard,out,2047,zz_stage_sum(big,2047),2)==1 && !memcmp(out,big,2047));
      big[40000]^=1; assert(zz_stage_sum(big,65536)!=zz_stage_sum(out,65536)); }
    stage_report();

    /* ---- Core1: the payload is announced with its sum and sent again when refused ---- */
    answer=0; n_req=0; stale_answers=0;
    assert(send_payload(2,24,0,b,24,0)==0 && n_req==1 && last_sum==(unsigned)zz_stage_sum((const UBYTE*)b,24) && !memcmp(staging,b,24) && seen_a==24);
    n_req=0; stale_answers=2; assert(send_payload(2,24,0,b,24,0)==0 && n_req==3 && last_sum!=0);
    n_req=0; stale_answers=3; assert(send_payload(2,24,0,b,24,0)==0 && n_req==4 && last_sum==0);     /* text: last try unchecked */
    n_req=0; stale_answers=9; answer=24;
    assert(send_payload(9,5,24,b,24,1)==-1 && n_req==4 && last_sum!=0 && seen_a==5 && seen_b==24);       /* file: an error, never unchecked */
    stale_answers=0; n_req=0; assert(send_payload(9,5,24,b,24,1)==24 && n_req==1);
    answer=-1; assert(send_payload(9,5,24,b,24,1)==-1);
    puts("B3d stage: check sum, re-reads, cache clear, refusal and resend OK");
    return 0;
}
