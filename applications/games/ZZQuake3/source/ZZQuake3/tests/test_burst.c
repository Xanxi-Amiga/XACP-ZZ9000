/* Host fallback checks exact pixel bytes; ARM assembly must also be compiled. */
#include <assert.h>
#include <stdio.h>
#include "../core/present_burst.h"
static unsigned src[320] __attribute__((aligned(32)));
static unsigned dst[322] __attribute__((aligned(32)));
int main(void) {
    for(unsigned words=160;words<=320;words+=160) for(unsigned i=0;i<65536;i+=words) {
        for(unsigned j=0;j<words;j++) {
            unsigned a=(i+j)&65535u,b=65535u-a;
            src[j]=a|(b<<16);
        }
        for(int swap=0;swap<2;swap++) {
            dst[words]=0xdeadbeef; dst[words+1]=0x12345678;
            zzq3_burst_row(dst,src,swap,words);
            for(unsigned j=0;j<words;j++) {
                unsigned v=src[j];
                unsigned expected=swap?((v&0xff00ffu)<<8)|((v>>8)&0xff00ffu):v;
                assert(dst[j]==expected);
            }
            assert(dst[words]==0xdeadbeef && dst[words+1]==0x12345678);
        }
    }
    puts("RGB565 native and swapped: all 65536 values, row guards OK");
    return 0;
}
