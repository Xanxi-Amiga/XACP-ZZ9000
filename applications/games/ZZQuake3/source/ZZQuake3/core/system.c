/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "q_shared.h"
#include "qcommon.h"
#include "client/keycodes.h"
#include "client/keys.h"
#include "wire.h"
#include "port.h"
#include "pakio.h"
#include "stagesum.h"
#include "rixdesc.h"
#include "zzq2rix_mmu.h"
#include <errno.h>
#include <malloc.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>

unsigned q3_width, q3_vm_us;
static volatile unsigned *const mail=(volatile unsigned *)ARM_MAIL;
static int bench_finished;
static unsigned char *const staging=(unsigned char *)ARM_IO;
extern void mmu_init_zzquake(unsigned,unsigned,unsigned);
extern void zzq_park(void) __attribute__((noreturn));
extern unsigned char _bss_start[], _bss_end[];
static inline void barrier(void) { __asm__ volatile("dsb" ::: "memory"); }

static uint64_t ticks(void) {
    volatile unsigned *timer=(volatile unsigned *)0xF8F00200;
    unsigned hi, lo;
    do { hi=timer[1]; lo=timer[0]; } while(hi!=timer[1]);
    return ((uint64_t)hi<<32)|lo;
}
unsigned zzq_us_now(void) { return ticks()/333; }
int Sys_Milliseconds(void) { return (int)(ticks()/333000); }
static unsigned rpc_wait_us, rpc_calls;
static int request(unsigned op, unsigned a, unsigned b, unsigned c) {
    unsigned seq=mail[REQ]^1u, t0=zzq_us_now();
    mail[OP]=op; mail[ARG0]=a; mail[ARG1]=b; mail[ARG2]=c;
    barrier(); mail[REQ]=seq; barrier();
    while(mail[ACK]!=seq) { }
    barrier();
    rpc_wait_us+=zzq_us_now()-t0; rpc_calls++;
    return (int)mail[RESULT];
}
/* B3a: time Core1 spent waiting for the 68k since the last call, and in how many requests. */
void port_rpc_stats(unsigned *ms,unsigned *calls) {
    *ms=rpc_wait_us/1000u; *calls=rpc_calls;
    rpc_wait_us=0; rpc_calls=0;
}
unsigned port_option(unsigned k) { return mail[k]; }
/* B3d: a payload for the 68k, with its check sum in ARG2.  When the launcher
   answers RESULT_STALE it did not see these bytes in the staging buffer:
   they are written and announced again.  'must' = the bytes must not be
   taken unchecked (a configuration file); otherwise the fourth try goes
   without a sum, as every payload did before B3d. */
static int send_payload(unsigned op,unsigned a,unsigned b,const void *data,unsigned len,int must) {
    unsigned sum=(unsigned)zz_stage_sum(data,len);
    for(int attempt=0;;attempt++) {
        memcpy(staging,data,len);
        int r=request(op,a,b,(must || attempt<3)?sum:0u);
        if((unsigned)r!=(unsigned)RESULT_STALE) return r;
        if(must && attempt>=3) return -1;
    }
}
/* B3 music RPC: data (when given) goes to the staging buffer, arg is its length or the value. */
int port_music(unsigned op,const void *data,unsigned arg) {
    if(data) { if(arg>2u*MUSIC_NAME_MAX) return -1; return send_payload(op,arg,0,data,arg,0); }
    return request(op,arg,0,0);
}
void port_publish(unsigned k,unsigned v) { barrier(); mail[k]=v; barrier(); }
void port_perf(unsigned frames,unsigned gpu,unsigned copy,unsigned rpc,unsigned total,unsigned draw,unsigned tris,unsigned verts,unsigned drops,unsigned copied,unsigned deform,unsigned vm,unsigned xformed) {
    /* A 16-bit even/odd generation protects the split 68k bus reads.
       Only ARM writes PERF_SEQ. Wrap is harmless over a short snapshot. */
    unsigned seq=(mail[PERF_SEQ]+1u)&0xffffu;
    mail[PERF_SEQ]=seq; barrier();
    mail[PERF_GPU_US]=gpu; mail[PERF_COPY_US]=copy; mail[PERF_RPC_US]=rpc;
    mail[PERF_FRAME_US]=total; mail[PERF_DRAW_US]=draw; mail[PERF_TRIS]=tris; mail[PERF_VERTS]=verts; mail[PERF_DROPS]=drops; mail[PERF_COPIED]=copied; mail[PERF_DEFORM_US]=deform; mail[PERF_VM_US]=vm; mail[PERF_XFORMED]=xformed; mail[PERF_GEO_HITS]=rix_geo_cache_hits; mail[PERF_GEO_MISSES]=rix_geo_cache_misses; barrier(); mail[PERF_FRAMES]=frames; barrier();
    mail[PERF_SEQ]=(seq+1u)&0xffffu; barrier();
}
void port_frame(unsigned addr,unsigned stride) {
    if(request(OP_FRAME,addr,stride,0)!=0) Sys_Error("Host rejected frame %08x pitch %u",addr,stride);
}
void port_frame_maybe(unsigned addr,unsigned stride) {
    /* P96 already scans the copied screen. No per-frame host permission
       needed with the single buffer. Capture remains synchronous so the
       GPU buffer cannot be reused while the host reads it. */
    if(mail[PRESENT_MODE]==PRESENT_WINDOW || (mail[OPTIONS]&OPT_SYNC) || mail[CAPTURE_PENDING])
        port_frame(addr,stride);
}
void Sys_Print(const char *s) {
    while(*s) {
        size_t n=strnlen(s,2048);
        send_payload(OP_PRINT,n,0,s,n,0);
        s+=n;
    }
}
/* Only the CLI TIMEDEMO mode terminates automatically. Normal demo playback is unchanged. */
int port_bench_result(const char *result) {
    if (!(mail[OPTIONS]&OPT_TIMEDEMO)) return 0;
    if (bench_finished) return 1;
    if (!result) {
        mail[FAILURE]=1;
        result="TIMEDEMO ended without a valid result\n";
    }
    size_t n=strnlen(result,2048);
    if(send_payload(OP_BENCH_RESULT,n,0,result,n,0)!=0) mail[FAILURE]=1;
    bench_finished=1;
    return 1;
}
/* Diagnostic mailbox is independent of the RPC staging buffer. Publish
   length last, so a failed host RPC cannot hide the original error. */
void port_record_error(unsigned kind,const char *msg) {
    unsigned n=(unsigned)strnlen(msg,ERROR_TEXT_BYTES-1u);
    if(!n) return;
    /* Preserve an original engine fatal if its cleanup fails recursively. */
    if(kind==ERROR_SYS_FATAL && mail[ERROR_LEN] && mail[ERROR_KIND]==1u) return;
    port_publish(ERROR_LEN,0);
    for(unsigned i=0;i<n;i+=4u) {
        unsigned word=0;
        for(unsigned j=0;j<4u && i+j<n;j++) word|=(unsigned)(unsigned char)msg[i+j]<<(8u*j);
        mail[ERROR_TEXT+i/4u]=word;
    }
    mail[ERROR_KIND]=kind;
    port_publish(ERROR_LEN,n);
}
/* End of the run.  EXIT_STAGE tells the 68k how far the exit went:
   1 entered, 2 last frame fenced (or not: EXIT_DRAIN_RC), 3 GPU closed and
   the release MMU attributes back, as ZZQuakeGL and ZZQuake2 do in
   zz_rix_close().  EXIT_SAFE is published last, then Core1 parks. */
void Sys_Quit(void) {
    static int exiting;
    port_publish(CORE_PHASE,PHASE_EXIT);
    if(exiting) { port_publish(FAILURE,1); port_publish(EXIT_DRAIN_RC,0xffffffffu); zzq_park(); }
    exiting=1;
    port_publish(EXIT_STAGE,1);
    int drain=gpu_shutdown_safe();
    port_publish(EXIT_DRAIN_RC,(unsigned)drain);
    port_publish(EXIT_STAGE,2);
    if(!drain) {
        gpu_close();
        port_publish(EXIT_STAGE,3);
        port_publish(EXIT_SAFE,EXIT_SAFE_MAGIC);
    }
    else port_publish(FAILURE,1);
    zzq_park();
}
void Sys_Error(const char *fmt,...) {
    char msg[1024]; va_list ap;
    va_start(ap,fmt); vsnprintf(msg,sizeof msg,fmt,ap); va_end(ap);
    port_record_error(ERROR_SYS_FATAL,msg);
    port_publish(FAILURE,1);
    Sys_Quit();
}
void core1_entry(void) {
    /* Entry is physical with MMU off. Read the host grant before installing our MMU. */
    unsigned fb=mail[PRESENT_MODE]==PRESENT_P96?mail[P96_ADDR]:0;
    unsigned pitch=mail[P96_PITCH];
    unsigned scale=mail[P96_SCALE], fmt=mail[P96_FORMAT];
    unsigned w=mail[VID_WIDTH], lo=fb, hi=0;
    unsigned span=(w*3u/4u)*scale*pitch;
    if(!q3_width_ok(w)) fb=0;
    if(fb && !p96_grant_ok(fb,pitch,fmt,scale,w)) fb=0;
    if(fb) {
        hi=fb+span;
        if(!(mail[OPTIONS]&OPT_SINGLE)) {
            unsigned a=mail[P96_BUF1], b=mail[P96_BUF2];
            if(!p96_grant_ok(a,pitch,fmt,scale,w) || !p96_grant_ok(b,pitch,fmt,scale,w) ||
               (fb<a+span && a<fb+span) || (fb<b+span && b<fb+span) || (a<b+span && b<a+span)) fb=0;
            else { if(a<lo) lo=a; if(b<lo) lo=b; if(a+span>hi) hi=a+span; if(b+span>hi) hi=b+span; }
        }
    }
    unsigned legacy=mail[OPTIONS2]&OPT2_LEGACYMAP;
    mail[EXIT_STAGE]=0x10u; barrier();           /* entry reached C, MMU still off */
    mmu_init_zzquake(fb?lo:0,fb?hi-lo:0,legacy);
    mail[RESTORE]=1;
    mail[MAP_STRICT]=!legacy;
    mail[EXIT_STAGE]=0x11u; barrier();           /* MMU and caches on */
    memset(_bss_start,0,(uintptr_t)_bss_end-(uintptr_t)_bss_start);
    mail[EXIT_STAGE]=0x12u; barrier();           /* BSS cleared */
    if(mail[POST_MODE]) {
        /* Q1-style passive postclean: fresh blob/.data and BSS, same allocator.
           No renderer, P96, filesystem RPC or engine initialization. */
        mail[POST_ENTERED]=POST_MAGIC_IN; barrier();
        void *p=malloc(8u*1024u*1024u);
        mail[POST_ALLOC]=(unsigned)(uintptr_t)p;
        if(p) free(p);
        mail[POST_DONE]=POST_MAGIC_OUT; barrier();
        zzq_park();
    }
    q3_width=q3_width_ok(w)?w:320u;
    mail[EXIT_STAGE]=0; barrier();
    mail[BOOT]=BOOT_MAGIC; barrier();
    if(mail[B1A_ABI]!=B1A_ABI_MAGIC) Sys_Error("B3 launcher/blob ABI mismatch");
    port_publish(CORE_PHASE,PHASE_INIT);
    char command[1024]="+set fs_basepath . +set com_hunkMegs 128 +set com_zoneMegs 24 "
      "+set vm_game 1 +set vm_cgame 1 +set vm_ui 1 "
      "+set r_primitives 2 +set r_ext_multitexture 0 +set r_mode 3 "
      "+set s_useOpenAL 0 +set sv_pure 0 +set cl_allowDownload 0 "
      "+set r_fastsky 0 +set r_flares 0 +set com_introplayed 1 "
      "+set g_log \"\"";   /* B3d: no games.log, the port has no file for it */
    strcat(command,(mail[AUDIO_ENABLE]&1u)?" +set s_initsound 1":" +set s_initsound 0");
    strcat(command,mail[BOTS_ENABLE] && !(mail[OPTIONS]&(OPT_TIMEDEMO|OPT_DEMO))?" +set bot_enable 1":" +set bot_enable 0");
    if(mail[OPTIONS2]&OPT2_SHOWFPS) strcat(command," +set cg_drawfps 1");          /* 1.0: SHOWFPS */
    else if(mail[OPTIONS2]&OPT2_NOSHOWFPS) strcat(command," +set cg_drawfps 0");   /* 1.0: NOSHOWFPS */
    {   /* 1.0: MAXFPS=n; without it 85, the engine default, so that a value typed in the
           console (and saved) does not stay.  TIMEDEMO ignores com_maxfps. */
        unsigned mf=(mail[OPTIONS2]>>OPT2_MAXFPS_SHIFT)&0xFFu;
        char t[32];
        sprintf(t," +set com_maxfps %u",mf?mf:85u);
        strcat(command,t);
    }
    if(mail[OPTIONS]&OPT_JIT) {
        strcat(command," +set vm_cgame 2 +set vm_ui 2");
        if(mail[GAME_JIT]) strcat(command," +set vm_game 2");
    }
    if(mail[OPTIONS]&(OPT_NORMAL|OPT_FAST)) {
        strcat(command," +set cg_simpleItems 1 +set r_lodbias 1 +set r_subdivisions 12 +set r_dynamiclight 0 +set cg_shadows 0");
        if(mail[OPTIONS]&OPT_FAST) strcat(command," +set r_vertexLight 1 +set r_lodbias 2");
        else strcat(command," +set r_vertexLight 0");
    } else strcat(command," +set r_vertexLight 0 +set cg_simpleItems 0 +set r_lodbias 0 +set r_subdivisions 4 +set r_dynamiclight 1 +set cg_shadows 1");
    if(mail[OPTIONS]&OPT_LOD2) strcat(command," +set r_lodbias 2");
    if(mail[OPTIONS]&OPT_TIMEDEMO) strcat(command," +set timedemo 1 +demo four.dm_68");
    else if(mail[OPTIONS]&OPT_DEMO) strcat(command," +set timedemo 0 +demo four.dm_68");
    else strcat(command," +echo ZZQuake3"); /* skip auto intro, native menu */
    if(mail[OPTIONS2]&OPT2_ZONE48) { char *z=strstr(command,"com_zoneMegs 24"); if(z) memcpy(z+13,"48",2); }
    Sys_Print("ZZQuake3 1.0 Core1 / Com_Init\n");
    if(mail[PRESENT_MODE]==PRESENT_P96 && !fb) Sys_Error("Invalid P96 framebuffer grant");
    if(q3_width==320u) { char *m=strstr(command,"r_mode 3"); if(m) m[7]='0'; }
    if(q3_width==800u) { char *m=strstr(command,"r_mode 3"); if(m) m[7]='4'; }   /* B3e: 800 x 600 */
    Com_Init(command);
    Com_Printf("[B2 HEAP] room after init: %u bytes\n",zzq3_heap_room());
    if(!(mail[OPTIONS]&(OPT_TIMEDEMO|OPT_DEMO))) {
        static const struct { int key; const char *action; } movement[]={
            {'w',"+forward"},{'a',"+moveleft"},{'s',"+back"},{'d',"+moveright"}
        };
        for(unsigned i=0;i<sizeof movement/sizeof movement[0];i++) {
            const char *binding=Key_GetBinding(movement[i].key);
            if(!binding || !*binding) Key_SetBinding(movement[i].key,movement[i].action);
        }
    }
    NET_Init();
    port_publish(CORE_PHASE,PHASE_RUNNING);
    while (!mail[STOP] && !bench_finished) Com_Frame();
    Sys_Quit();
}

static const char *relative(const char *s) {
    while(*s=='/' || (s[0]=='.' && s[1]=='/')) s+=(*s=='/')?1:2;
    return s;
}
static int pak_index(const char *name) {
    const char *s=relative(name);
    if(strncmp(s,"baseq3/",7)) return -1;
    s=relative(s+7);
    if(!strcmp(s,"demos/four.dm_68") && mail[PAK_SIZE+FOUR_SLOT]) return FOUR_SLOT;
    if(strlen(s)!=8 || strncmp(s,"pak",3) || strcmp(s+4,".pk3")) return -1;
    int p=s[3]-'0';
    return (unsigned)p<NUM_PAK && mail[PAK_SIZE+p] ? p : -1;
}
/* Allow only these fixed loose files; host maps persistent files to B1-specific names. */
static int config_index(const char *name) {
    const char *s=relative(name);
    /* B3d: the engine keeps qkey beside the game directory ("./qkey"), not in it */
    if(!strcmp(s,"qkey")) return 2;
    if(strncmp(s,"baseq3/",7)) return -1;
    s=relative(s+7);
    static const char *const names[CFG_COUNT]={"q3config.cfg","autoexec.cfg","qkey","q3history"};
    for(unsigned i=0;i<CFG_COUNT;i++) if(!strcmp(s,names[i])) return (int)i;
    return -1;
}
typedef struct { int active, pak; long pos; int remote; } file_t;
static file_t handles[64];
static file_t *handle(int fd) {
    if(fd<3 || fd>=3+64 || !handles[fd-3].active) { errno=EBADF; return NULL; }
    return &handles[fd-3];
}
int _open(const char *name,int flags,...) {
    int i,p=pak_index(name),remote=-1;
    for(i=0;i<64;i++) if(!handles[i].active) break;
    if(i==64) { errno=EMFILE; return -1; }
    if(p>=0) {
        if((flags&O_ACCMODE)!=O_RDONLY) { errno=EROFS; return -1; }
    } else {
        int cfg=config_index(name),mode=CFG_READ;
        if(cfg<0 || !mail[CONFIG_ENABLE]) { errno=ENOENT; return -1; }
        if((flags&O_ACCMODE)!=O_RDONLY) {
            if(cfg==1 || (flags&O_ACCMODE)!=O_WRONLY || !(flags&(O_TRUNC|O_APPEND))) { errno=EROFS; return -1; }
            mode=(flags&O_APPEND)?CFG_APPEND:CFG_WRITE;
        }
        remote=request(OP_FILE_OPEN,cfg,mode,0);
        if(remote<0) { errno=mode==CFG_READ?ENOENT:EIO; return -1; }
    }
    handles[i]=(file_t){1,p,0,remote}; return 3+i;
}
int _close(int fd) {
    file_t *f=handle(fd); if(!f) return -1;
    int rc=f->remote>=0?request(OP_FILE_CLOSE,f->remote,0,0):0;
    f->active=0; if(rc<0) errno=EIO; return rc;
}
long _lseek(int fd,long off,int whence) {
    file_t *f=handle(fd); if(!f) return -1;
    if(f->remote>=0) { int n=request(OP_FILE_SEEK,f->remote,(unsigned)off,whence); if(n<0) errno=EINVAL; return n; }
    int64_t base;
    if(whence==SEEK_SET) base=0;
    else if(whence==SEEK_CUR) base=f->pos;
    else if(whence==SEEK_END) base=mail[PAK_SIZE+f->pak];
    else { errno=EINVAL; return -1; }
    int64_t pos=base+off;
    if(pos<0 || pos>INT32_MAX) { errno=EINVAL; return -1; }
    return f->pos=(long)pos;
}
int _read(int fd,void *buf,size_t len) {
    file_t *f=handle(fd); if(!f) return -1;
    if(f->remote>=0) {
        if(len>IO_BYTES) len=IO_BYTES;
        int n=request(OP_FILE_READ,f->remote,len,0);
        if(n<0 || (unsigned)n>len) { errno=EIO; return -1; }
        memcpy(buf,staging,n); return n;
    }
    /* B3c: which bytes are asked from the launcher is decided in pakio.c */
    int n=pakio_read((unsigned)f->pak,mail[PAK_SIZE+f->pak],(unsigned)f->pos,buf,len>0x7fffffffu?0x7fffffffu:(unsigned)len);
    if(n<0) { errno=EIO; return -1; }
    f->pos+=n;
    return n;
}
int port_pak_fetch(unsigned slot,unsigned pos,unsigned want,void *dst) {
    if(!want || want>IO_BYTES) return -1;
    if(request(OP_READ,slot,pos,want)!=(int)want) return -1;
    memcpy(dst,staging,want);
    return 0;
}
/* Called by unzOpenCurrentFile: 'stream' is the FILE of the archive. */
void zzq3_pak_hint(void *stream,unsigned pos,unsigned bytes) {
    int fd=stream?fileno((FILE*)stream):-1;
    if(fd<3 || fd>=3+64 || !handles[fd-3].active || handles[fd-3].remote>=0) return;
    pakio_hint((unsigned)handles[fd-3].pak,pos,bytes);
}
void port_pak_stats(unsigned *requests,unsigned *bytes,unsigned *sized,unsigned *dir_bytes) {
    pakio_stats(requests,bytes,sized,dir_bytes);
}
int _fstat(int fd,struct stat *s) {
    memset(s,0,sizeof *s);
    if(fd>=0 && fd<3) { s->st_mode=S_IFCHR; return 0; }
    file_t *f=handle(fd); if(!f) return -1;
    s->st_mode=S_IFREG|0444;
    if(f->remote>=0) { int n=request(OP_FILE_SIZE,f->remote,0,0); if(n<0) { errno=EIO; return -1; } s->st_size=n; }
    else s->st_size=mail[PAK_SIZE+f->pak];
    return 0;
}
int _isatty(int fd) { return fd>=0 && fd<3; }
int _write(int fd,const char *s,size_t len) {
    if(fd!=1 && fd!=2) {
        file_t *f=handle(fd); if(!f || f->remote<0) { errno=EROFS; return -1; }
        if(len>IO_BYTES) len=IO_BYTES;
        int n=send_payload(OP_FILE_WRITE,f->remote,len,s,len,1);
        if(n<0 || (unsigned)n>len) { errno=EIO; return -1; }
        return n;
    }
    size_t n=0;
    while(n<len) { size_t part=len-n; if(part>2048) part=2048;
        send_payload(OP_PRINT,part,0,s+n,part,0); n+=part; }
    return n;
}
/* Core1 heap: from the end of the BSS to the RasterIX pool at 0x3D800000. */
#define ZZQ3_HEAP_TOP 0x3d800000u
static uintptr_t zz_brk;
void *_sbrk(ptrdiff_t n) {
    uintptr_t floor=((uintptr_t)_bss_end+15)&~(uintptr_t)15;
    if(!zz_brk) zz_brk=floor;
    int64_t next=(int64_t)zz_brk+n;
    if(next<floor || next>ZZQ3_HEAP_TOP) { errno=ENOMEM; return (void*)-1; }
    void *p=(void*)zz_brk; zz_brk=next; return p;
}
/* Bytes malloc can still hand out: never requested from _sbrk, plus free
   inside the arena (an upper bound: fragmentation is not counted). */
unsigned zzq3_heap_room(void) {
    uintptr_t floor=((uintptr_t)_bss_end+15)&~(uintptr_t)15;
    uintptr_t brk=zz_brk?zz_brk:floor;
    struct mallinfo mi=mallinfo();
    return (unsigned)(ZZQ3_HEAP_TOP-brk)+(unsigned)mi.fordblks;
}
FILE *Sys_FOpen(const char *p,const char *m) { return fopen(p,m); }
char **Sys_ListFiles(const char *dir,const char *ext,char *filter,int *count,qboolean subs) {
    *count=0;
    const char *path=relative(dir);
    if((strcmp(path,"baseq3") && strcmp(path,"baseq3/")) ||
       !ext || Q_stricmp(ext,".pk3") || filter || subs) return NULL;
    char **list=Z_Malloc((NUM_PAK+1)*sizeof *list);
    for(int i=0;i<NUM_PAK;i++) if(mail[PAK_SIZE+i]) {
        char n[]="pak0.pk3"; n[3]+=(char)i; list[(*count)++]=CopyString(n);
    }
    list[*count]=NULL; return list;
}
void Sys_FreeFileList(char **list) {
    if(list) { for(int i=0;list[i];i++) Z_Free(list[i]); Z_Free(list); }
}
char *Sys_DefaultInstallPath(void) { return "."; }
char *Sys_DefaultHomeConfigPath(void) { return "."; }
char *Sys_DefaultHomeDataPath(void) { return "."; }
char *Sys_DefaultHomeStatePath(void) { return "."; }
char *Sys_SteamPath(void) { return ""; }
char *Sys_GogPath(void) { return ""; }
char *Sys_MicrosoftStorePath(void) { return ""; }
char *Sys_GetCurrentUser(void) { return "Amiga"; }
char *Sys_GetClipboardData(void) { return NULL; }
char *Sys_ConsoleInput(void) { return NULL; }
void Sys_SetEnv(const char *name,const char *value) {}
void Sys_InitPIDFile(const char *p) {}
void Sys_RemovePIDFile(const char *p) {}
qboolean Sys_DllExtension(const char *p) { return COM_CompareExtension(p,DLL_EXT); }
void *Sys_LoadGameDll(const char *p,vmMainProc *ep,intptr_t (*sys)(intptr_t,...)) { return NULL; }
void Sys_UnloadDll(void *h) {}
qboolean Sys_LowPhysicalMemory(void) { return qfalse; }
cpuFeatures_t Sys_GetProcessorFeatures(void) { return 0; }
qboolean Sys_Mkdir(const char *p) {
    p=relative(p);
    return !*p || !strcmp(p,".") || !strcmp(p,"baseq3");
}
qboolean Sys_RandomBytes(byte *s,int n) { return qfalse; }
void Sys_Sleep(int ms) { if(mail[STOP]) Sys_Quit(); }
void IN_Init(void *p) {}
void IN_Shutdown(void) {}
void IN_Restart(void) {}
void IN_Frame(void) {
    gpu_poll();
    static unsigned reset_seen;
    unsigned reset=mail[INPUT_RESET]&0xffffu;
    if(reset!=reset_seen) {
        reset_seen=reset;
        port_publish(INPUT_RD,mail[INPUT_WR]&0xffffu);
        Key_ClearStates();
    }
    unsigned rd=mail[INPUT_RD]&0xffffu, wr=mail[INPUT_WR]&0xffffu;
    while(rd!=wr) {
        unsigned at=INPUT_BASE+(rd&(INPUT_COUNT-1u))*3u;
        unsigned type=mail[at]; int a=(int)mail[at+1], b=(int)mail[at+2];
        if(type==INPUT_KEY && a>0 && a<MAX_KEYS) Com_QueueEvent(0,SE_KEY,a,!!b,0,NULL);
        else if(type==INPUT_CHAR && a>=32 && a<127) Com_QueueEvent(0,SE_CHAR,a,0,0,NULL);
        else if(type==INPUT_MOUSE) Com_QueueEvent(0,SE_MOUSE,a,b,0,NULL);
        rd=(rd+1u)&0xffffu; port_publish(INPUT_RD,rd);
    }
    if(mail[STOP]) Sys_Quit();
}
void NET_Init(void) {}
void NET_Shutdown(void) {}
void NET_Restart_f(void) {}
void NET_JoinMulticast6(void) {}
void NET_LeaveMulticast6(void) {}
void NET_Sleep(int ms) { Sys_Sleep(ms); }
void Sys_SendPacket(int n,const void *p,netadr_t a) {}
qboolean Sys_StringToAdr(const char *s,netadr_t *a,netadrtype_t f) { return qfalse; }
qboolean Sys_IsLANAddress(netadr_t a) { return a.type==NA_LOOPBACK; }
void Sys_ShowIP(void) {}
void _exit(int status) { Sys_Quit(); }
const char *NET_AdrToString(netadr_t a) { return a.type==NA_LOOPBACK?"loopback":"offline"; }
const char *NET_AdrToStringwPort(netadr_t a) { return NET_AdrToString(a); }
qboolean NET_IsLocalAddress(netadr_t a) { return a.type==NA_LOOPBACK; }
qboolean NET_CompareBaseAdrMask(netadr_t a, netadr_t b, int mask) { return a.type==NA_LOOPBACK && b.type==a.type; }
qboolean NET_CompareBaseAdr(netadr_t a,netadr_t b) { return NET_CompareBaseAdrMask(a,b,-1); }
qboolean NET_CompareAdr(netadr_t a,netadr_t b) { return NET_CompareBaseAdr(a,b); }
void Sys_GLimpInit(void) {}
void Sys_GLimpSafeInit(void) {}
void Sys_Init(void) { Cvar_Set("arch","XACP armv7-a"); Cvar_Set("username","Amiga"); }
FILE *Sys_Mkfifo(const char *p) { return NULL; }
qboolean Sys_OpenFolderInFileManager(const char *p,qboolean create) { return qfalse; }
int _getpid(void) { return 1; }
int _kill(int pid,int sig) { errno=EINVAL; return -1; }
int _gettimeofday(struct timeval *tv,void *tz) {
    uint64_t us=ticks()/333; tv->tv_sec=us/1000000; tv->tv_usec=us%1000000; return 0;
}
#include <sys/times.h>
clock_t _times(struct tms *t) {
    clock_t now=ticks()/(333000000/CLOCKS_PER_SEC);
    if(t) { memset(t,0,sizeof *t); t->tms_utime=now; }
    return now;
}
int _link(const char *a,const char *b) { errno=EROFS; return -1; }
int _unlink(const char *p) { errno=EROFS; return -1; }
mode_t umask(mode_t mode) { static mode_t mask; mode_t old=mask; mask=mode; return old; }
