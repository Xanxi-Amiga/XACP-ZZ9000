/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ARMv7 aligned word copy, never reads or writes past the requested range.
 * Device/volatile register accesses are not a memcpy contract. Ordinary and
 * Normal-NC DDR are supported; unaligned pairs use a byte fallback. */
#include <stddef.h>
#include <stdint.h>
typedef uint32_t alias32 __attribute__((__may_alias__));
static inline void forward(unsigned char *d,const unsigned char *s,size_t n) {
    if ((((uintptr_t)d ^ (uintptr_t)s)&3u)==0) {
        while(n && ((uintptr_t)d&3u)) { *d++=*s++; --n; }
        while(n>=32) {
            const alias32 *a=(const alias32*)s; alias32 *b=(alias32*)d;
            uint32_t a0=a[0],a1=a[1],a2=a[2],a3=a[3],a4=a[4],a5=a[5],a6=a[6],a7=a[7];
            b[0]=a0;b[1]=a1;b[2]=a2;b[3]=a3;b[4]=a4;b[5]=a5;b[6]=a6;b[7]=a7;
            d+=32;s+=32;n-=32;
        }
        while(n>=4) { *(alias32*)d=*(const alias32*)s;d+=4;s+=4;n-=4; }
    }
    while(n--) *d++=*s++;
}
void *memcpy(void *dst,const void *src,size_t n) {
    forward(dst,src,n);return dst;
}
void *memmove(void *dst,const void *src,size_t n) {
    unsigned char *d=dst; const unsigned char *s=src;
    if((uintptr_t)d<=(uintptr_t)s || (uintptr_t)d-(uintptr_t)s>=n) forward(d,s,n);
    else {
        d+=n;s+=n;
        if((((uintptr_t)d^(uintptr_t)s)&3u)==0) {
            while(n && ((uintptr_t)d&3u)) { *--d=*--s;--n; }
            while(n>=4) { d-=4;s-=4;*(alias32*)d=*(const alias32*)s;n-=4; }
        }
        while(n--) *--d=*--s;
    }
    return dst;
}
void *memset(void *dst,int c,size_t n) {
    unsigned char *d=dst;unsigned char byte=(unsigned char)c;
    uint32_t w=(uint32_t)byte*0x01010101u;
    while(n && ((uintptr_t)d&3u)) { *d++=byte;--n; }
    while(n>=32) {
        alias32 *a=(alias32*)d;
        a[0]=w;a[1]=w;a[2]=w;a[3]=w;a[4]=w;a[5]=w;a[6]=w;a[7]=w;
        d+=32;n-=32;
    }
    while(n>=4) { *(alias32*)d=w;d+=4;n-=4; }
    while(n--) *d++=byte;
    return dst;
}
