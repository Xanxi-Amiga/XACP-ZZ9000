/* SPDX-License-Identifier: GPL-2.0-or-later
 * ZZQuake3 B3: file played for a music track name of the game.
 *   "music/sonic5.wav" or "music\sonic5.wav"  ->  "baseq3/music/sonic5.mp3"
 * The name comes from game data (a map can name any track): only a relative
 * path under baseq3/ is accepted.  ASCII only.
 */
#ifndef ZZQ3_MUSIC_PATH_H
#define ZZQ3_MUSIC_PATH_H
#include <string.h>

/* 1 = out holds the path; 0 = name refused (out is then an empty string). */
static int music_path(const char *name,char *out,unsigned size) {
    static const char dir[]="baseq3/", ext[]=".mp3";
    unsigned n=0, i, stem, last_slash=0;
    if(size) out[0]=0;
    if(!name || !name[0]) return 0;
    while(name[n]) { if(++n>=64u) return 0; }
    if(name[0]=='/' || name[0]=='\\' || name[0]=='.') return 0;
    for(i=0;i<n;i++) {
        char c=name[i];
        int ok=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'||c=='\\';
        if(!ok) return 0;                                   /* no ':' , no space, no control */
        if(c=='/'||c=='\\') {
            if(i+1u>=n) return 0;                           /* a directory is not a track */
            if(name[i+1]=='/'||name[i+1]=='\\'||name[i+1]=='.') return 0;   /* "//", "/.", "/.." */
            last_slash=i+1u;
        }
    }
    stem=n;                                                 /* drop the extension of the file name */
    for(i=n;i>last_slash;i--) if(name[i-1]=='.') { stem=i-1u; break; }
    if(stem<=last_slash) return 0;
    if(sizeof dir-1u+stem+sizeof ext>size) return 0;
    memcpy(out,dir,sizeof dir-1u);
    for(i=0;i<stem;i++) out[sizeof dir-1u+i]=(name[i]=='\\')?'/':name[i];
    memcpy(out+sizeof dir-1u+stem,ext,sizeof ext);
    return 1;
}
#endif
