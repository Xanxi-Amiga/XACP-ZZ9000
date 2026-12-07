/* zzq_mhi.h - backend MUSIC=MHI pour ZZQuake.
   Aucune dependance a un driver particulier : tout driver conforme
   MHI convient - mhiamiblaster, mhiamigus, mhizz9000, mhimpegit...
   Le driver est choisi par l'utilisateur via MHIDRIVER=, jamais
   autodetecte.
   ZZQuake3 B3a : lecture par chemin de fichier, piste suivante,
   traces dans le journal du launcher (voir zzq_mhi.c, "Q3").
   ASCII strict. */
#ifndef ZZQ_MHI_H
#define ZZQ_MHI_H

#include <exec/types.h>
#include <stdio.h>

/* Ouvre le driver et cree le process, qui alloue son decodeur. Rend 0
   sur echec : la musique est alors desactivee, le jeu continue. */
int  zzq_mhi_init(const char *driver);

/* path : fichier MP3 a jouer. next : fichier a enchainer en boucle
   quand path est fini, ou NULL. */
void zzq_mhi_play(int track, int looping, const char *path, const char *next);
void zzq_mhi_stop(void);
void zzq_mhi_pause(void);
void zzq_mhi_resume(void);

/* Conservee pour l'API : le process vit sur son signal. */
void zzq_mhi_service(void);

/* A appeler AVANT tout arret de Core1. 1 = process arrete. */
int  zzq_mhi_shutdown(void);
/* 1 si aucun process MHI ne vit. */
int  zzq_mhi_safe(void);
void zzq_mhi_drain_log(FILE *f);
void zzq_mhi_summary(FILE *f);

#endif
