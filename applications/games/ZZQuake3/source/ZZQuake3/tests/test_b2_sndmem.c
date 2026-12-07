/* The actual sound memory manager of snd_mem.c: a failed allocation must be a
   fatal error, never a list linked through address 0 (the B1d defect). */
#include <assert.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "client/snd_local.h"
#include "client/snd_codec.h"
#include "port.h"
#undef malloc
void *malloc(size_t);   /* the real one: -Dmalloc=zt_malloc renamed the declaration of stdlib.h */
static int fail_big, mallocs, fatal, printed;
static size_t asked;
static jmp_buf jb;
void *zt_malloc(size_t n){ mallocs++; if(n>(1u<<20)) { asked=n; if(fail_big) return NULL; } return malloc(n); }
unsigned zzq3_heap_room(void){ return 11u<<20; }
static cvar_t megs;
cvar_t *Cvar_Get(const char *n,const char *v,int f){ (void)f; assert(!strcmp(n,"com_soundMegs")); megs.integer=atoi(v); return &megs; }
void QDECL Com_Printf(const char *fmt,...){ (void)fmt; printed++; }
void QDECL Com_DPrintf(const char *fmt,...){ (void)fmt; }
void QDECL Com_Error(int code,const char *fmt,...){ (void)fmt; assert(code==ERR_FATAL); fatal++; longjmp(jb,1); }
int Com_Milliseconds(void){ return 0; }
void S_FreeOldestSound(void){ abort(); }
void *S_CodecLoad(const char *f,snd_info_t *i){ (void)f;(void)i; return NULL; }
void *Hunk_AllocateTempMemory(int n){ return malloc(n); }
void Hunk_FreeTempMemory(void *p){ free(p); }
void S_AdpcmEncodeSound(sfx_t *s,short *p){ (void)s;(void)p; }
void encodeMuLaw(sfx_t *s,short *p){ (void)s;(void)p; }
void encodeWavelet(sfx_t *s,short *p){ (void)s;(void)p; }
void Z_Free(void *p){ free(p); }
dma_t dma;
/* one raw stream only: 16384 sample pairs, not 129 x 16384 (16.9 MiB of BSS) */
_Static_assert(MAX_RAW_STREAMS==1, "raw streams");
_Static_assert(sizeof(((sndBuffer*)0)->sndChunk)==2048, "chunk");
int main(void){
    /* allocation refused: fatal error before any chunk is linked */
    fail_big=1;
    if(!setjmp(jb)) { SND_setup(); assert(!"SND_setup went on with a NULL buffer"); }
    assert(fatal==1 && printed==0 && megs.integer==8 && asked==(size_t)8*1536*sizeof(sndBuffer));
    /* allocation granted: every chunk is handed out once, all inside the buffer */
    fail_big=0; fatal=0;
    if(!setjmp(jb)) SND_setup(); else assert(!"fatal on a good allocation");
    assert(!fatal && printed==1);
    { sndBuffer *lo=NULL,*hi=NULL,*prev=NULL; unsigned n=0;
      for(n=0;n<8u*1536u;n++) { sndBuffer *b=SND_malloc(); assert(b && b->next==NULL);
          if(!lo||b<lo) lo=b; if(!hi||b>hi) hi=b; if(prev) assert(b==prev-1); prev=b; }
      assert((size_t)(hi-lo)==8u*1536u-1u); }
    SND_shutdown();
    puts("B2a sound memory: refused allocation is a fatal error, no chunk linked; 12288 chunks handed out once inside the buffer; one raw stream OK");
    return 0;
}
