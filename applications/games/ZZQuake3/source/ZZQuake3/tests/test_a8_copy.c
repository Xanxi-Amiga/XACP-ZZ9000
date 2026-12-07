/* Exercise the exact fallback arithmetic, bounds, contiguous and padded rows. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../core/present_burst.h"
static unsigned src[320*480+32] __attribute__((aligned(32)));
static unsigned dst[320*480+32] __attribute__((aligned(32)));
static unsigned swap16(unsigned v) { return ((v&0x00ff00ffu)<<8)|((v>>8)&0x00ff00ffu); }
int main(void) {
    unsigned n=640*480/2;
    for(unsigned i=0;i<n+32;i++) src[i]=(i&65535u)|((65535u-(i&65535u))<<16);
    for(int swap=0;swap<=1;swap++) {
        memset(dst,0x5a,sizeof(dst));
        zzq3_neon_blocks(dst,src,n/16,swap);
        for(unsigned i=0;i<n;i++) assert(dst[i]==(swap?swap16(src[i]):src[i]));
        for(unsigned i=n;i<n+32;i++) assert(dst[i]==0x5a5a5a5a);
        memset(dst,0x5a,sizeof(dst));
        for(unsigned y=0;y<240;y++) zzq3_neon_blocks(dst+y*320,src+y*320,10,swap);
        for(unsigned y=0;y<240;y++) for(unsigned x=0;x<320;x++)
            assert(dst[y*320+x]==(x>=160?0x5a5a5a5a:swap?swap16(src[y*320+x]):src[y*320+x]));
        zzq3_neon_blocks(dst,src,0,swap);
    }
    puts("A8 fused copy host fallback: 640 full, 320 strided, native/swapped, guards OK");
    return 0;
}
