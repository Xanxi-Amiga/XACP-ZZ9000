/* The actual music cache of snd_codec.c against a fake WAV codec. */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "client/client.h"
#include "client/snd_codec.h"
#include "wire.h"
#include "port.h"
unsigned q3_width;
static unsigned opt2, pub[1024];
unsigned port_option(unsigned k){return k==OPTIONS2?opt2:0;}
void port_publish(unsigned k,unsigned v){pub[k]=v;}
/* heap model: what is left once the cached tracks are counted */
static unsigned heap_cap=1u<<30;
unsigned zzq3_heap_room(void){return heap_cap>pub[MUSIC_BYTES]?heap_cap-pub[MUSIC_BYTES]:0;}
void QDECL Com_Printf(const char *fmt,...){(void)fmt;}
void QDECL Com_DPrintf(const char *fmt,...){(void)fmt;}
void QDECL Com_Error(int code,const char *fmt,...){(void)code;(void)fmt;abort();}
void *Z_Malloc(int size){return calloc(1,size);}
void Z_Free(void *p){free(p);}
long FS_FOpenFileRead(const char *n,fileHandle_t *f,qboolean u){(void)n;(void)u;*f=0;return -1;}
void FS_FCloseFile(fileHandle_t f){(void)f;}
/* fake codec: "music/tNN.wav" holds NN * 1 MiB of a byte pattern; missing.wav is absent */
static int opens, closes, reads, unknown_size;
static int track_size(const char *name){int n=0; if(sscanf(name,"music/t%d.wav",&n)!=1) return -1; return n<<20;}
static unsigned char pat(const char *name,int pos){return (unsigned char)(pos*31+name[7]*7+(pos>>12));}
typedef struct { char name[MAX_QPATH]; } fake_t;
static snd_stream_t *fake_open(const char *name){
    int size=track_size(name); if(size<0) return NULL;
    snd_stream_t *s=calloc(1,sizeof *s); fake_t *f=calloc(1,sizeof *f); strcpy(f->name,name);
    s->codec=&wav_codec; s->ptr=f; s->info.rate=22050; s->info.width=2; s->info.channels=2; s->info.size=unknown_size?0:size; s->length=size; opens++; return s;
}
static int fake_read(snd_stream_t *s,int bytes,void *buffer){
    fake_t *f=s->ptr; int left=s->length-s->pos; if(bytes>left) bytes=left; if(bytes<=0) return 0;
    for(int i=0;i<bytes;i++) ((unsigned char*)buffer)[i]=pat(f->name,s->pos+i);
    s->pos+=bytes; reads++; return bytes;
}
static void fake_close(snd_stream_t *s){free(s->ptr);free(s);closes++;}
snd_codec_t wav_codec={"wav",NULL,fake_open,fake_read,fake_close,NULL};
static void play(const char *name,int expect_cached){
    static unsigned char buf[30000];
    int before=reads, size=track_size(name), pos=0, n;
    snd_stream_t *s=S_CodecOpenStream(name); assert(s);
    assert(s->info.rate==22050 && s->info.channels==2 && s->info.width==2);
    int open_reads=reads-before;
    while((n=S_CodecReadStream(s,sizeof buf,buf))>0) { for(int i=0;i<n;i+=97) assert(buf[i]==pat(name,pos+i)); pos+=n; }
    assert(pos==size);
    if(expect_cached==1) assert(reads==before);                    /* already in memory: no file access at all */
    if(expect_cached==2) assert(reads-before==open_reads && open_reads==(size+65535)/65536); /* read once, at open */
    if(expect_cached==0) assert(reads-before>open_reads);          /* streamed */
    S_CodecCloseStream(s);
}
int main(void){
    S_CodecRegister(&wav_codec);
    assert(!S_CodecOpenStream("music/missing.wav") && opens==0);
    play("music/t03.wav",2); assert(opens==1 && closes==1 && pub[MUSIC_TRACKS]==1 && pub[MUSIC_BYTES]==3u<<20);
    play("music/t03.wav",1); play("music/T03.WAV",1); assert(opens==1);
    S_CodecPreload("music/t04.wav"); assert(opens==2 && closes==2 && pub[MUSIC_TRACKS]==2 && pub[MUSIC_BYTES]==7u<<20);
    play("music/t04.wav",1); S_CodecPreload("music/t04.wav"); assert(opens==2);
    /* the budget is 24 MiB: the least recently used track goes */
    play("music/t03.wav",1);                                       /* t03 is now the most recent */
    play("music/t09.wav",2); assert(pub[MUSIC_BYTES]==16u<<20 && pub[MUSIC_TRACKS]==3);
    play("music/t10.wav",2); assert(pub[MUSIC_TRACKS]==3 && pub[MUSIC_BYTES]==22u<<20);   /* t04 dropped */
    { int o=opens; play("music/t03.wav",1); assert(opens==o); play("music/t04.wav",2); assert(opens==o+1); }
    assert(pub[MUSIC_BYTES]==17u<<20 && pub[MUSIC_TRACKS]==3);     /* t09 dropped for t04 */
    /* an open stream pins its track */
    { snd_stream_t *held=S_CodecOpenStream("music/t04.wav"); int o=opens; assert(held && opens==o);
      play("music/t08.wav",2); play("music/t07.wav",2); play("music/t06.wav",2); play("music/t05.wav",2);
      static unsigned char b[4096]; assert(S_CodecReadStream(held,sizeof b,b)==sizeof b && b[0]==pat("music/t04.wav",0) && b[4095]==pat("music/t04.wav",4095));
      S_CodecCloseStream(held); }
    /* one track may take the whole budget: the 17.3 MB track of q3dm1 is held (B2a refused over 12 MiB) */
    play("music/t17.wav",2); play("music/t17.wav",1); assert(pub[MUSIC_BYTES]>=17u<<20);
    /* too big for the cache, or of unknown size: streamed as before, counted */
    { unsigned miss=pub[MUSIC_MISSES]; play("music/t25.wav",0); assert(pub[MUSIC_MISSES]==miss+1);
      unknown_size=1; snd_stream_t *s=S_CodecOpenStream("music/t02.wav"); assert(s && s->codec==&wav_codec && pub[MUSIC_MISSES]==miss+2); S_CodecCloseStream(s); unknown_size=0; }
    /* the heap bounds the cache: 2 MiB must stay free after a cached track */
    { unsigned held=pub[MUSIC_BYTES], n=pub[MUSIC_TRACKS], miss=pub[MUSIC_MISSES]; assert(n>=2 && held>(6u<<20));
      heap_cap=held+(5u<<20);                       /* 5 MiB free: 4 + 2 does not fit until something goes */
      play("music/t01.wav",2); assert(pub[MUSIC_TRACKS]==n+1);          /* 1 + 2 fits as is */
      play("music/t04.wav",2); assert(pub[MUSIC_TRACKS]<=n+1 && pub[MUSIC_BYTES]+(2u<<20)<=heap_cap && pub[MUSIC_MISSES]==miss);
      heap_cap=5u<<20;                              /* the engine took the rest: unused tracks go, 4 MiB cannot stay */
      play("music/t04.wav",1);                      /* still held: nothing new was needed */
      play("music/t03.wav",2); assert(pub[MUSIC_BYTES]==3u<<20 && pub[MUSIC_TRACKS]==1);
      play("music/t05.wav",0); assert(pub[MUSIC_MISSES]==miss+1 && pub[MUSIC_TRACKS]==0);   /* 5 + 2 > 5: streamed */
      heap_cap=1u<<30; play("music/t02.wav",2); play("music/t03.wav",2);
      { snd_stream_t *playing=S_CodecOpenStream("music/t02.wav"); assert(playing && pub[MUSIC_TRACKS]==2);
        zzq3_heap_pressure(); assert(pub[MUSIC_TRACKS]==1 && pub[MUSIC_BYTES]==2u<<20);       /* only the track in use stays */
        S_CodecCloseStream(playing); zzq3_heap_pressure(); assert(pub[MUSIC_TRACKS]==0 && pub[MUSIC_BYTES]==0); } }
    /* NOMUSICCACHE: the B1d path */
    opt2=OPT2_NOMUSICCACHE; { int o=opens; snd_stream_t *s=S_CodecOpenStream("music/t01.wav"); assert(s && s->codec==&wav_codec && opens==o+1); S_CodecCloseStream(s);
      S_CodecPreload("music/t01.wav"); assert(opens==o+1); }
    puts("B2 music cache: read once at open, replay and preload without file access, case-insensitive, LRU within 24 MiB, one 17 MiB track held, pinned while open, bounded by heap room with a 2 MiB reserve, released under heap pressure, fallback to streaming, NOMUSICCACHE OK");
    return 0;
}
