/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

// B2 XACP PCM bridge.  The engine mixes on Core1; the 68k audio process
// plays the ring through AHI or Paula.
//
// Transport (include/wire.h): a ring of AUDIO_SLOTS blocks of AUDIO_BLOCK
// stereo frames in the PCM window, samples stored big-endian so that the
// 68k copies a block as it is.  Core1 publishes AUDIO_WR, the count of
// blocks written; the 68k publishes AUDIO_RD, the count of blocks it has
// taken; both modulo 65536, both monotonic for the whole run.  The sound
// time of the engine is the number of frames the 68k has really taken
// (audio-slaving on the ring drainage, as in the other XACP ports): when
// the 68k plays silence because nothing is ready, the time does not move.
// No RPC is used: neither side ever waits for the other.
#include "../client/client.h"
#include "../client/snd_local.h"
#include "wire.h"
#include "port.h"

#define MIX_FRAMES (AUDIO_BLOCK*AUDIO_SLOTS)
static short mixbuf[MIX_FRAMES*2] __attribute__((aligned(32)));
static volatile unsigned *const audio_mail=(volatile unsigned *)ARM_MAIL;
static unsigned base_blocks;   /* 68k read count when the mixer started */
static unsigned wr_blocks;     /* blocks published, same origin as the read count */
static unsigned rd_blocks;     /* 68k read count, extended to 32 bits */
static unsigned late_count;
static int active;
static inline void audio_barrier(void) {
#ifdef __arm__
    __asm__ volatile("dsb" ::: "memory");
#else
    __asm__ volatile("" ::: "memory"); /* host protocol test only */
#endif
}
/* The 68k count is 16 bits wide on the wire; it only moves forward. */
static unsigned read_blocks(void) {
    unsigned lo=audio_mail[AUDIO_RD]&0xffffu;
    rd_blocks+=(lo-rd_blocks)&0xffffu;
    return rd_blocks;
}
unsigned zzq3_audio_lead(void) {
    unsigned n=(audio_mail[AUDIO_ENABLE]>>8)&0xffu;
    if(!n) n=AUDIO_TARGET;
    if(n<2u) n=2u;
    if(n>AUDIO_SLOTS-4u) n=AUDIO_SLOTS-4u;
    return n*AUDIO_BLOCK;
}
unsigned zzq3_soundtime(void) { return active ? (read_blocks()-base_blocks)*AUDIO_BLOCK : 0; }
qboolean SNDDMA_Init(void) {
    if(!(audio_mail[AUDIO_ENABLE]&1u)) return qfalse;
    memset(mixbuf,0,sizeof mixbuf);
    rd_blocks=audio_mail[AUDIO_RD]&0xffffu;
    base_blocks=wr_blocks=rd_blocks; late_count=0; active=1;
    dma.channels=2; dma.samples=MIX_FRAMES*2; dma.fullsamples=MIX_FRAMES;
    dma.submission_chunk=AUDIO_BLOCK; dma.samplebits=16; dma.isfloat=0;
    dma.speed=AUDIO_RATE; dma.buffer=(byte*)mixbuf;
    /* empty ring first, then ready: the 68k never sees old blocks */
    port_publish(AUDIO_WR,wr_blocks&0xffffu);
    port_publish(AUDIO_READY,1);
    Com_Printf("[B2 AUDIO] Core1 stereo PCM %u Hz, ring %u x %u frames, lead %u frames\n",AUDIO_RATE,AUDIO_SLOTS,AUDIO_BLOCK,zzq3_audio_lead());
    return qtrue;
}
int SNDDMA_GetDMAPos(void) { return (zzq3_soundtime()%(unsigned)MIX_FRAMES)*2u; }
void SNDDMA_Shutdown(void) {
    if(active) port_publish(AUDIO_READY,0);
    active=0;
    /* dma.buffer stays valid: a late mixer call must never write through a
       null pointer (B1d cleared it) */
}
void SNDDMA_BeginPainting(void) {}
void SNDDMA_Submit(void) {
    if(!active) return;
    unsigned end=base_blocks+(unsigned)s_paintedtime/AUDIO_BLOCK;   /* complete blocks painted */
    unsigned read=read_blocks();
    if((int)(end-wr_blocks)<=0) return;
    if(wr_blocks==read && wr_blocks!=base_blocks) port_publish(AUDIO_LATE,++late_count);
    /* never over a block the 68k has not taken yet */
    if((int)(end-(read+AUDIO_SLOTS-1u))>0) end=read+AUDIO_SLOTS-1u;
    for(unsigned n=wr_blocks;(int)(end-n)>0;n++) {
        unsigned slot=n&(AUDIO_SLOTS-1u);
        unsigned frame=((n-base_blocks)*AUDIO_BLOCK)&(MIX_FRAMES-1u);
        volatile unsigned *dst=(volatile unsigned *)(uintptr_t)(AUDIO_ADDR+slot*AUDIO_BYTES);
        const unsigned *src=(const unsigned *)(mixbuf+frame*2u);
        for(unsigned i=0;i<AUDIO_BYTES/4u;i++) {
            unsigned v=src[i];      /* L,R little-endian -> big-endian in place */
            dst[i]=((v&0x00ff00ffu)<<8)|((v>>8)&0x00ff00ffu);
        }
        audio_barrier();
        wr_blocks=n+1u;
        audio_mail[AUDIO_WR]=wr_blocks&0xffffu;
        audio_barrier();
    }
}
