/* Exercise the exact A6 routines against libc, including overlap and canaries. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
void *a6_memcpy(void *,const void *,size_t);
void *a6_memmove(void *,const void *,size_t);
void *a6_memset(void *,int,size_t);
int main(void) {
 unsigned char x[512],y[512],s[512];
 for(size_t i=0;i<sizeof s;i++) s[i]=(unsigned char)(i*137u+41u);
 for(unsigned a=0;a<8;a++) for(unsigned b=0;b<8;b++) for(unsigned n=0;n<257;n++) {
  memset(x,0xCC,sizeof x);memcpy(y,x,sizeof x);
  assert(a6_memcpy(x+32+a,s+32+b,n)==x+32+a);
  memcpy(y+32+a,s+32+b,n);assert(!memcmp(x,y,sizeof x));
  memcpy(x,s,sizeof x);memcpy(y,s,sizeof y);
  assert(a6_memset(x+32+a,0x1e7,n)==x+32+a);
  memset(y+32+a,0x1e7,n);assert(!memcmp(x,y,sizeof x));
  memcpy(x,s,sizeof x);memcpy(y,s,sizeof y);
  assert(a6_memmove(x+32+a,x+32+b,n)==x+32+a);
  memmove(y+32+a,y+32+b,n);assert(!memcmp(x,y,sizeof x));
 }
 for(unsigned a=0;a<32;a++) for(unsigned n=0;n<257;n++) {
  memcpy(x,s,sizeof x);memcpy(y,s,sizeof y);
  a6_memmove(x+32+a,x+128,n);memmove(y+32+a,y+128,n);assert(!memcmp(x,y,sizeof x));
  a6_memmove(x+128,x+32+a,n);memmove(y+128,y+32+a,n);assert(!memcmp(x,y,sizeof x));
 }
 puts("A6 memory: copy, move, set, alignments, lengths and overlap passed");
}
