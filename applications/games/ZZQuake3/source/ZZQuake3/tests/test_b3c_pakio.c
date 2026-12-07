/* B3c: core/pakio.c under the real minizip of the engine (vendor unzip.c),
 * against the single-window reader of B3b on the same accesses.
 *
 * usage: test_b3c_pakio <dir>
 *   <dir>/main.zip + main.txt   archive of the size of a game pak + "name size crc" lines
 *   <dir>/tiny.zip + tiny.txt   archive smaller than one request
 *   <dir>/comment.zip + .txt    end record as far from the end as minizip accepts
 *   <dir>/many.zip + .txt       central directory larger than DIR_MAX
 *   <dir>/raw.bin               not an archive (the loose demo slot)
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int malloc_fails;
static void *test_malloc(size_t n) { return malloc_fails?NULL:malloc(n); }
#define malloc test_malloc
#include "../core/pakio.c"
#undef malloc

#include "unzip.h"
#include "zlib.h"

void *Z_Malloc(int size) { return calloc(1,(size_t)size); }
void Z_Free(void *p) { free(p); }

/* ---- the launcher: bytes of the files, counted ---- */
static FILE *slotfile[NUM_FILES];
static unsigned slotsize[NUM_FILES];
static unsigned f_requests, f_bytes, f_fail_next;
int port_pak_fetch(unsigned slot,unsigned pos,unsigned want,void *dst) {
    assert(slot<NUM_FILES && slotfile[slot]);
    assert(want>=1u && want<=IO_BYTES);
    assert(pos<slotsize[slot] && want<=slotsize[slot]-pos);
    if(f_fail_next) { f_fail_next--; return -1; }
    assert(!fseek(slotfile[slot],(long)pos,SEEK_SET));
    assert(fread(dst,1,want,slotfile[slot])==want);
    f_requests++; f_bytes+=want;
    return 0;
}
/* ---- B3b reader: one window per archive, always IO_BYTES ---- */
static int old_read(unsigned slot,unsigned size,unsigned pos,void *buf,unsigned len) {
    static struct { unsigned start, used; unsigned char data[IO_BYTES]; } cache[NUM_FILES];
    unsigned left, off;
    if(pos>=size || !len) return 0;
    left=size-pos;
    if(len>left) len=left;
    if(len>IO_BYTES) len=IO_BYTES;
    if(pos<cache[slot].start || pos-cache[slot].start>=cache[slot].used) {
        unsigned want=left<IO_BYTES?left:IO_BYTES;
        if(port_pak_fetch(slot,pos,want,cache[slot].data)) return -1;
        cache[slot].start=pos; cache[slot].used=want;
    }
    off=pos-cache[slot].start;
    if(len>cache[slot].used-off) len=cache[slot].used-off;
    memcpy(buf,cache[slot].data+off,len);
    return (int)len;
}
static int use_new;
static int backend(unsigned slot,unsigned pos,void *buf,unsigned len) {
    return use_new?pakio_read(slot,slotsize[slot],pos,buf,len):old_read(slot,slotsize[slot],pos,buf,len);
}
/* ---- a buffered stream as the C library of the blob gives one: 1 KiB
        buffer, a seek refills from the block that holds the target ---- */
typedef struct { unsigned slot, pos, bstart, bused, sought; unsigned char b[1024]; } sfile;
static unsigned open_slot;
static voidpf ZCALLBACK s_open(voidpf o,const char *name,int mode) {
    sfile *f=calloc(1,sizeof *f); (void)o; (void)name; (void)mode;
    f->slot=open_slot; return f;
}
static uLong ZCALLBACK s_read(voidpf o,voidpf stream,void *buf,uLong size) {
    sfile *f=stream; unsigned char *out=buf; uLong done=0; (void)o;
    while(done<size) {
        if(f->pos>=f->bstart && f->pos-f->bstart<f->bused) {
            unsigned n=f->bused-(f->pos-f->bstart);
            if(n>size-done) n=(unsigned)(size-done);
            memcpy(out+done,f->b+(f->pos-f->bstart),n); done+=n; f->pos+=n;
            continue;
        }
        {
            unsigned at=f->sought?(f->pos&~1023u):f->pos;
            int n=backend(f->slot,at,f->b,sizeof f->b);
            f->sought=0;
            if(n<=0) break;
            f->bstart=at; f->bused=(unsigned)n;
            if(f->pos-at>=(unsigned)n) {             /* short answer that stops before the target */
                n=backend(f->slot,f->pos,f->b,sizeof f->b);
                if(n<=0) break;
                f->bstart=f->pos; f->bused=(unsigned)n;
            }
        }
    }
    return done;
}
static long ZCALLBACK s_tell(voidpf o,voidpf stream) { (void)o; return (long)((sfile*)stream)->pos; }
static long ZCALLBACK s_seek(voidpf o,voidpf stream,uLong offset,int origin) {
    sfile *f=stream; (void)o;
    if(origin==ZLIB_FILEFUNC_SEEK_SET) f->pos=(unsigned)offset;
    else if(origin==ZLIB_FILEFUNC_SEEK_CUR) f->pos+=(unsigned)offset;
    else if(origin==ZLIB_FILEFUNC_SEEK_END) f->pos=slotsize[f->slot]+(unsigned)offset;
    else return -1;
    f->sought=1;
    return 0;
}
static int ZCALLBACK s_close(voidpf o,voidpf stream) { (void)o; free(stream); return 0; }
static int ZCALLBACK s_error(voidpf o,voidpf stream) { (void)o; (void)stream; return 0; }
static zlib_filefunc_def funcs={ s_open, s_read, NULL, s_tell, s_seek, s_close, s_error, NULL };

void zzq3_pak_hint(void *stream,unsigned pos,unsigned bytes) {
    if(use_new) pakio_hint(((sfile*)stream)->slot,pos,bytes);
}

/* ---- the archive under test ---- */
typedef struct { char name[64]; unsigned size, crc, offset, packed; } member;
static member *mem; static unsigned n_mem;
static void load_list(const char *dir,const char *base) {
    char path[512]; FILE *f; unsigned n=0, cap=0;
    snprintf(path,sizeof path,"%s/%s.txt",dir,base);
    f=fopen(path,"r"); assert(f);
    free(mem); mem=NULL;
    for(;;) {
        member m; memset(&m,0,sizeof m);
        if(fscanf(f,"%63s %u %x",m.name,&m.size,&m.crc)!=3) break;
        if(n==cap) { cap=cap?cap*2:256; mem=realloc(mem,cap*sizeof *mem); }
        mem[n++]=m;
    }
    fclose(f); n_mem=n;
}
static void attach(unsigned slot,const char *dir,const char *file) {
    char path[512]; long n;
    snprintf(path,sizeof path,"%s/%s",dir,file);
    if(slotfile[slot]) fclose(slotfile[slot]);
    slotfile[slot]=fopen(path,"rb"); assert(slotfile[slot]);
    fseek(slotfile[slot],0,SEEK_END); n=ftell(slotfile[slot]); assert(n>0);
    slotsize[slot]=(unsigned)n;
}
static unzFile zip_open(unsigned slot) { open_slot=slot; return unzOpen2("pak",&funcs); }
/* the pass of FS_LoadZipFile: every entry of the central directory */
static unzFile directory_pass(unsigned slot) {
    unzFile uf=zip_open(slot); unz_global_info gi; unsigned i;
    if(!uf) return NULL;
    assert(unzGetGlobalInfo(uf,&gi)==UNZ_OK);
    assert(gi.number_entry==n_mem);
    assert(unzGoToFirstFile(uf)==UNZ_OK);
    for(i=0;i<n_mem;i++) {
        unz_file_info info; char name[256];
        assert(unzGetCurrentFileInfo(uf,&info,name,sizeof name,NULL,0,NULL,0)==UNZ_OK);
        assert(!strcmp(name,mem[i].name));
        assert(info.uncompressed_size==mem[i].size && info.crc==mem[i].crc);
        mem[i].offset=(unsigned)unzGetOffset(uf);
        mem[i].packed=(unsigned)info.compressed_size;
        if(i+1<n_mem) assert(unzGoToNextFile(uf)==UNZ_OK);
    }
    return uf;
}
/* FS_FOpenFileRead + FS_Read + FS_FCloseFile on one member */
static void load_member(unzFile uf,const member *m) {
    static unsigned char out[16000];
    unsigned total=0; uLong crc=crc32(0L,Z_NULL,0);
    assert(unzSetOffset(uf,m->offset)==UNZ_OK);
    assert(unzOpenCurrentFile(uf)==UNZ_OK);
    for(;;) {
        int n=unzReadCurrentFile(uf,out,sizeof out);
        assert(n>=0);
        if(!n) break;
        crc=crc32(crc,out,(uInt)n); total+=(unsigned)n;
    }
    assert(total==m->size);
    assert((unsigned)crc==m->crc);
    assert(unzCloseCurrentFile(uf)==UNZ_OK);       /* minizip checks the CRC as well */
}
static unsigned rnd_state=12345u;
static unsigned rnd(void) { rnd_state=rnd_state*1664525u+1013904223u; return rnd_state>>8; }

typedef struct { unsigned dir_req, dir_bytes, shared_req, shared_bytes, unique_req, unique_bytes; } tally;
#define N_SHARED 400u
#define N_UNIQUE 150u
static unsigned picked_big, picked_packed;
static tally run_main(void) {
    tally t; unzFile uf; unsigned k;
    f_requests=f_bytes=0; rnd_state=777u; picked_big=picked_packed=0;
    uf=directory_pass(0); assert(uf);
    t.dir_req=f_requests; t.dir_bytes=f_bytes; f_requests=f_bytes=0;
    for(k=0;k<N_SHARED;k++) {                      /* textures, models, shaders: the handle of the pak */
        const member *m=&mem[rnd()%n_mem];
        load_member(uf,m);
        picked_big+=(m->packed+2048u)/IO_BYTES; picked_packed+=m->packed;
    }
    t.shared_req=f_requests; t.shared_bytes=f_bytes; f_requests=f_bytes=0;
    for(k=0;k<N_UNIQUE;k++) {                      /* sounds: a private handle per file */
        const member *m=&mem[rnd()%n_mem];
        unzFile u2=zip_open(0); assert(u2);
        load_member(u2,m);
        picked_big+=(m->packed+2048u)/IO_BYTES; picked_packed+=m->packed;
        assert(unzClose(u2)==UNZ_OK);
    }
    t.unique_req=f_requests; t.unique_bytes=f_bytes;
    assert(unzClose(uf)==UNZ_OK);
    return t;
}
/* any position, any length, any hint: the bytes are those of the file */
static void fuzz(unsigned slot,unsigned rounds) {
    static unsigned char got[70000], want[70000];
    unsigned i;
    for(i=0;i<rounds;i++) {
        unsigned pos=rnd()%(slotsize[slot]+10u), len=rnd()%3u?rnd()%3000u:rnd()%70000u, done=0;
        if(!(rnd()%3u)) pakio_hint(rnd()%4u?slot:(slot+1u)%NUM_FILES,rnd()%2u?pos+rnd()%5000u:rnd(),rnd()%4u?rnd()%200000u:0xfffffff0u);
        while(done<len) {
            int n=pakio_read(slot,slotsize[slot],pos+done,got+done,len-done);
            assert(n>=0 && (unsigned)n<=len-done);
            if(!n) break;
            done+=(unsigned)n;
        }
        if(pos>=slotsize[slot]) { assert(!done); continue; }
        assert(done==(len<slotsize[slot]-pos?len:slotsize[slot]-pos));
        assert(!fseek(slotfile[slot],(long)pos,SEEK_SET));
        assert(fread(want,1,done,slotfile[slot])==done);
        assert(!memcmp(got,want,done));
    }
}
int main(int argc,char **argv) {
    const char *dir; tally o, n; unsigned req, bytes, sized, dirs, before;
    unzFile uf;
    assert(argc==2); dir=argv[1];

    /* ---- 1. the same loads with the B3b reader and with pakio ---- */
    attach(0,dir,"main.zip"); load_list(dir,"main");
    use_new=0; o=run_main();
    use_new=1; n=run_main();
    pakio_stats(&req,&bytes,&sized,&dirs);
    printf("archive %u bytes, %u members, %u + %u loads\n",slotsize[0],n_mem,N_SHARED,N_UNIQUE);
    printf("            directory pass     shared handle      private handles\n");
    printf("B3b reader  %5u req %8u B  %5u req %8u B  %5u req %8u B\n",o.dir_req,o.dir_bytes,o.shared_req,o.shared_bytes,o.unique_req,o.unique_bytes);
    printf("pakio       %5u req %8u B  %5u req %8u B  %5u req %8u B\n",n.dir_req,n.dir_bytes,n.shared_req,n.shared_bytes,n.unique_req,n.unique_bytes);
    printf("picked: %u bytes compressed, %u further 64 KiB parts; cut requests %u; directory kept %u bytes\n",picked_packed,picked_big,sized,dirs);
    fflush(stdout);
    assert(dirs>0 && dirs<=DIR_MAX);
    assert(n.dir_req<=o.dir_req+1u);                        /* reading the directory costs what it cost */
    /* one request per file, plus one per further 64 KiB of a large one */
    assert(n.shared_req+n.unique_req<=N_SHARED+N_UNIQUE+picked_big);
    /* bytes: the compressed data, headers and the rounding of each request */
    assert(n.shared_bytes+n.unique_bytes<=picked_packed+(N_SHARED+N_UNIQUE+picked_big)*(FETCH_ROUND+1024u+30u+64u+256u));
    assert(o.shared_req>=2u*N_SHARED-2u);                   /* what B3b measured: directory + data per file */
    assert(o.unique_req>=3u*N_UNIQUE-2u);
    assert(req==n.dir_req+n.shared_req+n.unique_req && sized>=N_SHARED/2u);
    fuzz(0,4000);

    /* ---- 2. an archive smaller than one request ---- */
    attach(1,dir,"tiny.zip"); load_list(dir,"tiny");
    f_requests=0; uf=directory_pass(1); assert(uf);
    { unsigned i; for(i=0;i<n_mem;i++) load_member(uf,&mem[i]); }
    assert(unzClose(uf)==UNZ_OK);
    assert(f_requests==1u);                                 /* the whole file came with the tail */
    fuzz(1,500);

    /* ---- 3. a long archive comment: end record at the far end of what minizip
            itself searches (65535 bytes), found all the same ---- */
    attach(2,dir,"comment.zip"); load_list(dir,"comment");
    pakio_stats(&req,&bytes,&sized,&before);
    uf=directory_pass(2); assert(uf);
    { unsigned i; for(i=0;i<n_mem;i++) load_member(uf,&mem[i]); }
    assert(unzClose(uf)==UNZ_OK);
    pakio_stats(&req,&bytes,&sized,&dirs); assert(dirs>before+65500u);
    before=dirs;
    fuzz(2,500);

    /* ---- 4. directory larger than DIR_MAX: not kept, still right ---- */
    attach(3,dir,"many.zip"); load_list(dir,"many");
    uf=directory_pass(3); assert(uf);
    { unsigned i; for(i=0;i<n_mem;i+=997u) load_member(uf,&mem[i]); }
    assert(unzClose(uf)==UNZ_OK);
    pakio_stats(&req,&bytes,&sized,&dirs); assert(dirs==before);

    /* ---- 5. no memory for the directory: as B3b, still right ---- */
    attach(4,dir,"main.zip"); load_list(dir,"main");
    malloc_fails=1;
    uf=directory_pass(4); assert(uf);
    malloc_fails=0;
    { unsigned k; for(k=0;k<40u;k++) load_member(uf,&mem[rnd()%n_mem]); }
    assert(unzClose(uf)==UNZ_OK);
    pakio_stats(&req,&bytes,&sized,&dirs); assert(dirs==before);
    fuzz(4,500);

    /* ---- 6. failed requests: no directory kept, an error for the read that needed the bytes ---- */
    attach(5,dir,"main.zip");
    pakio_stats(&req,&bytes,&sized,&before);
    f_fail_next=1;                                          /* the tail of the archive does not come */
    { unsigned char b[16], w[16];
      assert(pakio_read(5,slotsize[5],100u,b,16u)==16);     /* the read itself is served */
      assert(!f_fail_next);
      assert(!fseek(slotfile[5],100L,SEEK_SET) && fread(w,1,16,slotfile[5])==16 && !memcmp(b,w,16)); }
    uf=directory_pass(5); assert(uf);                       /* works, without a kept directory */
    pakio_stats(&req,&bytes,&sized,&dirs); assert(dirs==before);
    f_fail_next=1;
    { unsigned char b[16]; assert(pakio_read(5,slotsize[5],slotsize[5]/2u,b,16u)==-1); }
    load_member(uf,&mem[3]); load_member(uf,&mem[n_mem-1u]);
    assert(unzClose(uf)==UNZ_OK);
    fuzz(5,300);

    /* ---- 7. the loose demo slot is not an archive, whatever it holds ---- */
    attach(FOUR_SLOT,dir,"raw.bin");
    pakio_stats(&req,&bytes,&sized,&before);
    fuzz(FOUR_SLOT,1500);
    pakio_stats(&req,&bytes,&sized,&dirs); assert(dirs==before);

    /* ---- 8. limits ---- */
    { unsigned char b[4];
      assert(pakio_read(NUM_FILES,100u,0u,b,4u)==-1);
      assert(pakio_read(0,slotsize[0],slotsize[0],b,4u)==0);
      assert(pakio_read(0,slotsize[0],0u,b,0u)==0); }
    puts("B3c pakio: the bytes are those of the archives in every case");
    return 0;
}
