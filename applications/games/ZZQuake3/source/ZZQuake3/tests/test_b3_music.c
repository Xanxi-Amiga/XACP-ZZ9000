/* B3 music, both ends in one native harness: the actual core/hostmusic.c
   (engine side), host/music_path.h and host/music.h (launcher side), joined
   by a mocked RPC that lays the staging buffer out as the 68k reads it.
   The MP3 process itself (host/zzq_mp3.c) and Core0 are not simulated. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ndkstub.h"
#include "wire.h"
#include "port.h"
static FILE *logfile;
/* ---- launcher side mocks ---- */
static const char *files[8]; static int n_files, locks;
BPTR Lock(const char *p,LONG m){ (void)m; locks++; for(int i=0;i<n_files;i++) if(!strcmp(files[i],p)) return 1; return 0; }
void UnLock(BPTR l){ (void)l; }
static struct { int cmd, track, looping; char path[192], next[192]; } sent[16]; static int n_sent;
void zzq_mp3_cmd(int cmd,int track,int looping,const char *path,const char *next){
    assert(n_sent<16); sent[n_sent].cmd=cmd; sent[n_sent].track=track; sent[n_sent].looping=looping;
    strcpy(sent[n_sent].path,path?path:""); strcpy(sent[n_sent].next,next?next:""); n_sent++; }
/* MHI backend of the launcher: same capture, cmd = 100 + command */
void zzq_mhi_play(int track,int looping,const char *path,const char *next){
    assert(n_sent<16); sent[n_sent].cmd=101; sent[n_sent].track=track; sent[n_sent].looping=looping;
    strcpy(sent[n_sent].path,path?path:""); strcpy(sent[n_sent].next,next?next:""); n_sent++; }
void zzq_mhi_stop(void){ assert(n_sent<16); sent[n_sent].cmd=102; sent[n_sent].path[0]=0; sent[n_sent].next[0]=0; n_sent++; }
#include "../host/music.h"
/* ---- the RPC between the two ---- */
static unsigned mode, rpcs, last_op, last_arg;
static UWORD stage[2u*MUSIC_NAME_MAX];
unsigned port_option(unsigned k){ return k==MUSIC_MODE?mode:0; }
int port_music(unsigned op,const void *data,unsigned arg){
    rpcs++; last_op=op; last_arg=arg;
    if(data) { const unsigned char *b=data; assert(arg<=2u*MUSIC_NAME_MAX);
               for(unsigned i=0;i<arg;i+=2) stage[i/2]=(UWORD)((b[i]<<8)|(i+1<arg?b[i+1]:0)); }
    if(op==OP_MUSIC_PLAY) return (arg>=2 && arg<=2u*MUSIC_NAME_MAX)?(int)music_play(stage,arg):-1;
    if(op==OP_MUSIC_STOP) { music_backend_stop(); return 0; }
    if(op==OP_MUSIC_VOLUME) { assert(arg<=256); music_backend_volume((int)arg); return 0; }
    return -1;
}
#include "../core/hostmusic.c"
static void path_is(const char *name,const char *want){
    char out[96]; int ok=music_path(name,out,sizeof out);
    if(want) { assert(ok && !strcmp(out,want)); } else { assert(!ok && !out[0]); }
}
int main(void){
    /* ---- names ---- */
    path_is("music/sonic5.wav","baseq3/music/sonic5.mp3");
    path_is("music\\sonic5.wav","baseq3/music/sonic5.mp3");          /* as cgame sends it */
    path_is("music/fla22k_01_intro.wav","baseq3/music/fla22k_01_intro.mp3");
    path_is("music/sonic5","baseq3/music/sonic5.mp3");               /* no extension */
    path_is("music/a.b.wav","baseq3/music/a.b.mp3");                 /* only the last extension goes */
    path_is("sonic5.ogg","baseq3/sonic5.mp3");
    path_is("",NULL); path_is(NULL,NULL);
    path_is("/music/x.wav",NULL); path_is("\\x.wav",NULL); path_is("../x.wav",NULL); path_is("music/../x.wav",NULL);
    path_is("music//x.wav",NULL); path_is("music/",NULL); path_is("music/.wav",NULL); path_is("music/.x",NULL);
    path_is("DH0:x.wav",NULL); path_is("music/a b.wav",NULL); path_is("music/x\n.wav",NULL);
    { char big[80]; memset(big,'a',sizeof big); big[79]=0; path_is(big,NULL); }
    { char out[20]; assert(!music_path("music/sonic5.wav",out,sizeof out) && !out[0]); }    /* does not fit */
    /* ---- mode ENGINE: the engine keeps its WAV path, no RPC at all ---- */
    mode=MUSIC_MODE_ENGINE; mp3_on=1;
    assert(zzq3_music_start("music/sonic5.wav","music/sonic5.wav")==0 && rpcs==0 && n_sent==0);
    zzq3_music_volume(0.5f); zzq3_music_stop(); assert(rpcs==0);
    /* ---- mode OFF (MUSIC=NONE): no request at all, and no engine stream ---- */
    mode=MUSIC_MODE_OFF;
    assert(zzq3_music_start("music/sonic5.wav","music/sonic5.wav")==-2 && rpcs==0 && n_sent==0);
    zzq3_music_volume(0.5f); zzq3_music_stop(); assert(rpcs==0);
    /* ---- mode MP3, file present: one track, looping ---- */
    mode=MUSIC_MODE_MP3; files[0]="baseq3/music/sonic5.mp3"; n_files=1;
    assert(zzq3_music_start("music\\sonic5.wav","music\\sonic5.wav")==1 && rpcs==1 && last_op==OP_MUSIC_PLAY && last_arg==2u*17u+0u);
    assert(n_sent==1 && sent[0].cmd==ZZMP3_PLAY && sent[0].looping==1 && !strcmp(sent[0].path,"baseq3/music/sonic5.mp3") && !sent[0].next[0]);
    /* volume: sent when it changes, not again for the same value */
    zzq3_music_volume(0.25f); assert(rpcs==2 && sent[1].cmd==ZZMP3_VOLUME && sent[1].track==64);
    zzq3_music_volume(0.25f); zzq3_music_volume(0.2501f); assert(rpcs==2);
    zzq3_music_volume(2.0f); assert(rpcs==3 && sent[2].track==256);
    zzq3_music_volume(-1.0f); assert(rpcs==4 && sent[3].track==0);
    /* an empty loop name means the intro loops (S_StartBackgroundTrack) */
    assert(zzq3_music_start("music/sonic5.wav","")==1 && sent[4].cmd==ZZMP3_PLAY && sent[4].looping==1);
    zzq3_music_volume(0.0f); assert(sent[5].cmd==ZZMP3_VOLUME && sent[5].track==0);     /* resent after a new track */
    /* stop: once */
    { unsigned r=rpcs; zzq3_music_stop(); assert(rpcs==r+1 && sent[6].cmd==ZZMP3_STOP); zzq3_music_stop(); assert(rpcs==r+1);
      zzq3_music_volume(1.0f); assert(rpcs==r+1); }                                     /* nothing playing: no volume RPC */
    /* ---- intro and loop ---- */
    n_sent=0; files[0]="baseq3/music/fla22k_01_intro.mp3"; files[1]="baseq3/music/fla22k_01_loop.mp3"; n_files=2;
    assert(zzq3_music_start("music/fla22k_01_intro.wav","music/fla22k_01_loop.wav")==1);
    assert(n_sent==1 && sent[0].looping==0 && !strcmp(sent[0].path,files[0]) && !strcmp(sent[0].next,files[1]));
    n_files=1; files[0]="baseq3/music/fla22k_01_loop.mp3"; n_sent=0;                    /* loop only */
    assert(zzq3_music_start("music/fla22k_01_intro.wav","music/fla22k_01_loop.wav")==1 && sent[0].looping==1 && !strcmp(sent[0].path,files[0]) && !sent[0].next[0]);
    files[0]="baseq3/music/fla22k_01_intro.mp3"; n_sent=0;                              /* intro only: played once */
    assert(zzq3_music_start("music/fla22k_01_intro.wav","music/fla22k_01_loop.wav")==1 && sent[0].looping==0 && !strcmp(sent[0].path,files[0]) && !sent[0].next[0]);
    /* ---- no file: MP3 mode gives no music and stops the previous track; MP3_OR_WAV hands back to the engine ---- */
    n_files=0; n_sent=0;
    assert(zzq3_music_start("music/sonic1.wav","music/sonic1.wav")==-1 && n_sent==1 && sent[0].cmd==ZZMP3_STOP && music_missing==1);
    { unsigned r=rpcs; zzq3_music_stop(); zzq3_music_volume(0.3f); assert(rpcs==r); }
    mode=MUSIC_MODE_MP3_OR_WAV; assert(zzq3_music_start("music/sonic1.wav","music/sonic1.wav")==0);
    /* ---- backend not running: never claims the track ---- */
    mp3_on=0; files[0]="baseq3/music/sonic5.mp3"; n_files=1; n_sent=0; mode=MUSIC_MODE_MP3;
    assert(zzq3_music_start("music/sonic5.wav","music/sonic5.wav")==-1 && n_sent==0);
    mp3_on=1;
    /* ---- names the launcher refuses, names too long for the RPC ---- */
    n_sent=0; assert(zzq3_music_start("music/../s.wav","music/../s.wav")==-1 && sent[0].cmd==ZZMP3_STOP);
    { char big[100]; memset(big,'a',sizeof big); big[99]=0; unsigned r=rpcs; n_sent=0;
      assert(zzq3_music_start(big,big)==-1 && rpcs==r+1 && last_op==OP_MUSIC_STOP && sent[0].cmd==ZZMP3_STOP); }
    /* ---- B3a, MHI backend: same requests, sent to the sound card driver; no volume command ---- */
    mp3_on=0; mhi_on=1; mode=MUSIC_MODE_MP3; n_sent=0;
    files[0]="baseq3/music/fla22k_01_intro.mp3"; files[1]="baseq3/music/fla22k_01_loop.mp3"; n_files=2;
    assert(zzq3_music_start("music/fla22k_01_intro.wav","music/fla22k_01_loop.wav")==1);
    assert(n_sent==1 && sent[0].cmd==101 && sent[0].looping==0 && !strcmp(sent[0].path,files[0]) && !strcmp(sent[0].next,files[1]));
    { unsigned r=rpcs; zzq3_music_volume(0.5f); assert(rpcs==r+1 && n_sent==1); }           /* RPC made, nothing sent to MHI */
    zzq3_music_stop(); assert(n_sent==2 && sent[1].cmd==102);
    n_files=0; n_sent=0; assert(zzq3_music_start("music/sonic1.wav","music/sonic1.wav")==-1 && n_sent==1 && sent[0].cmd==102);
    mhi_on=0; mp3_on=1;
    /* ---- a malformed request from Core1 cannot make the launcher read outside its buffer ---- */
    { UWORD raw[2u*MUSIC_NAME_MAX]; for(unsigned i=0;i<2u*MUSIC_NAME_MAX;i++) raw[i]=0x4141;   /* no NUL at all */
      assert(music_play(raw,2u*MUSIC_NAME_MAX)==0); }
    puts("B3 music: track names to baseq3/<name>.mp3 (refusals), engine modes, play/loop/intro then loop, volume on change only, stop once, missing file, backend down, MHI backend, malformed request OK");
    return 0;
}
