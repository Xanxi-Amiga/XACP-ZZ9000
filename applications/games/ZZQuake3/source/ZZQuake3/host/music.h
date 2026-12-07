/* SPDX-License-Identifier: GPL-2.0-or-later
 * ZZQuake3 B3: music requests of the engine, served by the launcher.
 * Included by main.c after its log file and mailbox helpers.  ASCII only.
 */
#include <dos/dos.h>
#include <proto/dos.h>
#include "zzq_mp3.h"
#include "zzq_mhi.h"
#include "music_path.h"
/* B3 music: MP3 files played by a 68k process and decoded by Core0 (XACP
   stream service), the module of the ZZQuake launchers (host/zzq_mp3.c).
   The engine sends the track names; nothing of the music crosses Core1. */
static int mp3_on;                   /* XACP backend process running: MP3 decoded by Core0, PCM through AHI */
static int mhi_on;                   /* B3a, MHI backend running: the MP3 goes to the sound card, which decodes it */
#define music_on (mp3_on || mhi_on)
static ULONG music_plays, music_missing;
static void music_backend_play(int looping,const char *path,const char *next) {
    if(mhi_on) zzq_mhi_play((int)music_plays,looping,path,next);
    else zzq_mp3_cmd(ZZMP3_PLAY,(int)music_plays,looping,path,next);
}
static void music_backend_stop(void) {
    if(mhi_on) zzq_mhi_stop();
    else if(mp3_on) zzq_mp3_cmd(ZZMP3_STOP,0,0,NULL,NULL);
}
/* MHI has no volume call in the module of the ZZQuake launcher: the level
   is the one of the sound card.  s_musicvolume acts on the XACP backend. */
static void music_backend_volume(int v256) {
    if(mp3_on) zzq_mp3_cmd(ZZMP3_VOLUME,v256,0,NULL,NULL);
}
static int music_exists(const char *path) {
    BPTR l=Lock((STRPTR)path,ACCESS_READ);
    if(!l) return 0;
    UnLock(l);
    return 1;
}
/* OP_MUSIC_PLAY: "intro\0loop\0" in the staging buffer.  1 = played here. */
static LONG music_play(volatile UWORD *stage,ULONG len) {
    char names[2u*MUSIC_NAME_MAX+2u], pi[96], pl[96];
    const char *intro, *loop;
    ULONG i, k;
    int hi, hl;
    for(i=0;i<len;i+=2) { UWORD w=stage[i/2]; names[i]=(char)(w>>8); names[i+1]=(char)w; }
    names[len]=0; names[len+1]=0;
    intro=names;
    for(k=0;k<len && names[k];k++) { }
    if(k+1u>=len) return 0;                               /* no second name */
    loop=names+k+1u;
    hi=music_path(intro,pi,sizeof pi) && music_exists(pi);
    hl=music_path(loop,pl,sizeof pl) && music_exists(pl);
    if(!music_on || (!hi && !hl)) {
        music_backend_stop();
        music_missing++;
        if(logfile) {
            if(!music_on) fprintf(logfile,"[B3 MUSIC] %s: MP3 backend not running\n",intro);
            else if(!pl[0] && !pi[0]) fprintf(logfile,"[B3 MUSIC] %s: name refused\n",intro);
            else fprintf(logfile,"[B3 MUSIC] %s: %s not found, no MP3 for this track\n",intro,pl[0]?pl:pi);
            fflush(logfile);
        }
        return 0;
    }
    music_plays++;
    if(hi && hl && strcmp(pi,pl)) music_backend_play(0,pi,pl);     /* intro, then the loop */
    else if(hl)                   music_backend_play(1,pl,NULL);   /* the loop alone */
    else                          music_backend_play(0,pi,NULL);   /* an intro without loop: once */
    if(logfile) { fprintf(logfile,"[B3 MUSIC] play %s%s%s\n",(hi && hl && strcmp(pi,pl))?pi:hl?pl:pi,
                          (hi && hl && strcmp(pi,pl))?" then loop ":hl?" (loop)":" (once)",(hi && hl && strcmp(pi,pl))?pl:""); fflush(logfile); }
    return 1;
}
