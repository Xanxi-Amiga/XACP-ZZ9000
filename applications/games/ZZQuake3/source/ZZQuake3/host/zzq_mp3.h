/* ================================================================
 * zzq_mp3.h - MUSIC=MP3 pour ZZQuake : interface du launcher.
 * Reconstitue pour ZZQuake3 B3 a partir de zzq_mp3.c (les valeurs des
 * commandes ne sont connues que de ces deux fichiers).
 * ASCII strict.
 * ================================================================ */
#ifndef ZZQ_MP3_H
#define ZZQ_MP3_H

#include <exec/types.h>
#include <stdio.h>

#define ZZMP3_PLAY      1
#define ZZMP3_STOP      2
#define ZZMP3_PAUSE     3
#define ZZMP3_RESUME    4
#define ZZMP3_SHUTDOWN  5
#define ZZMP3_VOLUME    6      /* Q3 : track = volume 0..256 */

/* Cree le process musique. A appeler APRES le demarrage de Core1.
   1 = backend disponible. */
int  zzq_mp3_start(volatile UBYTE *board, volatile UBYTE *fb, ULONG ahi_unit);
/* Ne bloque jamais. next (Q3) : fichier a enchainer en boucle apres path. */
void zzq_mp3_cmd(int cmd, int track, int looping, const char *path,
                 const char *next);
/* Arrete le process. 1 = arrete et acquitte. Peut attendre 12 s. */
int  zzq_mp3_shutdown(void);
/* 1 si aucun process musique ne vit : condition du POSTCLEAN. */
int  zzq_mp3_safe(void);
void zzq_mp3_drain_log(FILE *f);
void zzq_mp3_summary(FILE *f);

#endif
