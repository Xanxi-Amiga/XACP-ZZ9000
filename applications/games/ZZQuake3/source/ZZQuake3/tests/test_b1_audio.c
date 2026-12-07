/* Exercise the actual Core1 PCM driver (B2 block ring) with a host mailbox. */
#include <assert.h>
#include <sys/mman.h>
#include <stdarg.h>
#include <stdint.h>
#include "client/client.h"
#include "client/snd_local.h"
#include "wire.h"
#include "port.h"
dma_t dma;
int s_paintedtime;
unsigned q3_width;
static unsigned *m;
void port_publish(unsigned k,unsigned v){m[k]=v;}
void QDECL Com_Printf(const char *fmt,...){(void)fmt;}
/* The mixer writes frame f at (f % fullsamples) of dma.buffer, little-endian. */
static short sample(unsigned frame,unsigned ch){return (short)(frame*7u+ch*3u+1u);}
static void paint(unsigned from,unsigned to) {
    short *p=(short*)dma.buffer;
    for(unsigned f=from;f<to;f++) for(unsigned c=0;c<2;c++) p[(f%(unsigned)dma.fullsamples)*2u+c]=sample(f,c);
    s_paintedtime=(int)to; SNDDMA_BeginPainting(); SNDDMA_Submit();
}
/* Block n of this mixer run, as the 68k sees it: big-endian samples. */
static void check(unsigned base,unsigned n) {
    unsigned slot=(base+n)&(AUDIO_SLOTS-1);
    const unsigned char *p=(const unsigned char*)(uintptr_t)(AUDIO_ADDR+slot*AUDIO_BYTES);
    for(unsigned i=0;i<AUDIO_BLOCK;i++) for(unsigned c=0;c<2;c++) {
        short v=(short)((p[(i*2u+c)*2u]<<8)|p[(i*2u+c)*2u+1u]);
        assert(v==sample(n*AUDIO_BLOCK+i,c));
    }
}
int main(void) {
    m=mmap((void*)(uintptr_t)ARM_MAIL,0x100000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    assert(m==(void*)(uintptr_t)ARM_MAIL);
    assert(!SNDDMA_Init()); m[AUDIO_ENABLE]=1; assert(SNDDMA_Init()); assert(m[AUDIO_READY]==1 && m[AUDIO_WR]==0);
    assert(dma.channels==2&&dma.speed==22050&&dma.fullsamples==8192&&dma.samplebits==16&&dma.submission_chunk==512);
    assert(zzq3_audio_lead()==AUDIO_TARGET*AUDIO_BLOCK);
    m[AUDIO_ENABLE]=1u|(4u<<8); assert(zzq3_audio_lead()==4u*AUDIO_BLOCK);
    m[AUDIO_ENABLE]=1u|(1u<<8); assert(zzq3_audio_lead()==2u*AUDIO_BLOCK);
    m[AUDIO_ENABLE]=1u|(200u<<8); assert(zzq3_audio_lead()==(AUDIO_SLOTS-4u)*AUDIO_BLOCK);
    m[AUDIO_ENABLE]=1;
    /* four blocks; a partial fifth one is not published */
    paint(0,4*AUDIO_BLOCK+100); assert(m[AUDIO_WR]==4); for(unsigned n=0;n<4;n++) check(0,n);
    assert(zzq3_soundtime()==0 && !m[AUDIO_LATE]);
    m[AUDIO_RD]=2; assert(zzq3_soundtime()==2*AUDIO_BLOCK && SNDDMA_GetDMAPos()==2*AUDIO_BLOCK*2);
    paint(4*AUDIO_BLOCK+100,6*AUDIO_BLOCK); assert(m[AUDIO_WR]==6); check(0,4); check(0,5); check(0,2); check(0,3);
    /* the 68k took everything: the next submit is counted late */
    m[AUDIO_RD]=6; paint(6*AUDIO_BLOCK,8*AUDIO_BLOCK); assert(m[AUDIO_WR]==8 && m[AUDIO_LATE]==1); check(0,6); check(0,7);
    /* never over a block the 68k has not taken: at most AUDIO_SLOTS-1 ahead */
    paint(8*AUDIO_BLOCK,8*AUDIO_BLOCK+(AUDIO_SLOTS-1u)*AUDIO_BLOCK);
    assert(m[AUDIO_WR]==6+AUDIO_SLOTS-1u); for(unsigned n=8;n<6+AUDIO_SLOTS-1u;n++) check(0,n);
    /* the 16-bit wire counters wrap; the sound time does not */
    SNDDMA_Shutdown(); assert(!m[AUDIO_READY] && dma.buffer);
    m[AUDIO_RD]=65530; assert(SNDDMA_Init()); assert(m[AUDIO_WR]==65530 && zzq3_soundtime()==0);
    s_paintedtime=0;
    for(unsigned n=0;n<12;n++) {
        paint(n*AUDIO_BLOCK,(n+1u)*AUDIO_BLOCK);
        assert(m[AUDIO_WR]==((65530u+n+1u)&0xffffu)); check(65530u,n);
        m[AUDIO_RD]=(65530u+n+1u)&0xffffu;
        assert(zzq3_soundtime()==(n+1u)*AUDIO_BLOCK);
    }
    SNDDMA_Shutdown(); assert(!m[AUDIO_READY]);
    /* restart on a ring the 68k has left in the middle */
    m[AUDIO_RD]=7; assert(SNDDMA_Init() && m[AUDIO_WR]==7 && zzq3_soundtime()==0);
    s_paintedtime=0; paint(0,2*AUDIO_BLOCK); assert(m[AUDIO_WR]==9); check(7,0); check(7,1);
    SNDDMA_Shutdown();
    munmap(m,0x100000);
    puts("B2 actual PCM driver: disabled/init, big-endian stereo payload, partial block, late count, ring bound, 16-bit wrap, restart OK");
}
