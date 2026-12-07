/* SPDX-License-Identifier: GPL-2.0-or-later */
/* 32-byte LDM/STM transfers on Normal non-cacheable surfaces, following
 * ZZQuakeGL's nc_burst_copy. The intermediate row is cached and aligned.
 * No change to the GPU/scanout mappings, no speculative capture. */
#ifndef ZZQ3_PRESENT_BURST_H
#define ZZQ3_PRESENT_BURST_H
static inline void zzq3_copy_blocks(unsigned *dst,const unsigned *src,unsigned n) {
#if defined(__arm__)
    if(!n) return;
    __asm__ volatile(
        "1:\n\t"
        "ldmia %1!, {r3,r4,r5,r6,r8,r9,r10,r12}\n\t"
        "stmia %0!, {r3,r4,r5,r6,r8,r9,r10,r12}\n\t"
        "subs %2,%2,#1\n\t"
        "bne 1b"
        : "+&r"(dst), "+&r"(src), "+&r"(n)
        : : "r3","r4","r5","r6","r8","r9","r10","r12","cc","memory");
#else
    for(unsigned i=0;i<n*8u;i++) dst[i]=src[i];
#endif
}
/* one row of words: 320 for 640 pixels, 400 for the 800 x 600 blob (B3e) */
#ifdef ZZQ3_GEO800
static unsigned zzq3_row[400] __attribute__((aligned(32)));
#else
static unsigned zzq3_row[320] __attribute__((aligned(32)));
#endif
static inline void zzq3_burst_row(unsigned *dst,const unsigned *src,int swap,unsigned words) {
    if(!swap) { zzq3_copy_blocks(dst,src,words/8); return; }
    zzq3_copy_blocks(zzq3_row,src,words/8);
    for(unsigned x=0;x<words;x++) {
        unsigned v=zzq3_row[x];
#if defined(__arm__)
        __asm__("rev16 %0,%1":"=r"(v):"r"(v));
#else
        v=((v&0x00ff00ffu)<<8)|((v>>8)&0x00ff00ffu);
#endif
        zzq3_row[x]=v;
    }
    zzq3_copy_blocks(dst,zzq3_row,words/8);
}
/* A8: fuse byte reversal with the transfer. Four 16-byte vectors per
 * iteration, no intermediate cached row. n is the number of 64-byte blocks.
 * Source and destination are disjoint, 32-byte-aligned Normal NC memory.
 * Caller completes the DSB before publishing the P96 grant. */
static inline void zzq3_neon_blocks(unsigned *dst,const unsigned *src,unsigned n,int swap) {
#if defined(__arm__) && defined(__ARM_NEON)
    if(!n) return;
    if(swap) {
        __asm__ volatile(
            "1:\n\t"
            "vld1.8 {d0-d3}, [%1]!\n\t"
            "vld1.8 {d4-d7}, [%1]!\n\t"
            "vrev16.8 q0, q0\n\t"
            "vrev16.8 q1, q1\n\t"
            "vrev16.8 q2, q2\n\t"
            "vrev16.8 q3, q3\n\t"
            "vst1.8 {d0-d3}, [%0]!\n\t"
            "vst1.8 {d4-d7}, [%0]!\n\t"
            "subs %2, %2, #1\n\t"
            "bne 1b"
            : "+&r"(dst), "+&r"(src), "+&r"(n)
            : : "d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
    } else {
        __asm__ volatile(
            "1:\n\t"
            "vld1.8 {d0-d3}, [%1]!\n\t"
            "vld1.8 {d4-d7}, [%1]!\n\t"
            "vst1.8 {d0-d3}, [%0]!\n\t"
            "vst1.8 {d4-d7}, [%0]!\n\t"
            "subs %2, %2, #1\n\t"
            "bne 1b"
            : "+&r"(dst), "+&r"(src), "+&r"(n)
            : : "d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
    }
#else
    for(unsigned i=0;i<n*16u;i++) {
        unsigned v=src[i];
        dst[i]=swap?((v&0x00ff00ffu)<<8)|((v>>8)&0x00ff00ffu):v;
    }
#endif
}
#endif
