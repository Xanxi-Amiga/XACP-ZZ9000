/* ==================================================================
 * zzq_mhi.c - backend MUSIC=MHI pour ZZQuake
 *
 * Joue les MP3 par un driver MHI externe - AmiBlaster, AmiGUS,
 * MPegIt, ZZ9000... Le decodage et la sortie audio sont ENTIEREMENT
 * pris en charge par le materiel du driver : ZZQuake ne fait que
 * lire le fichier et alimenter des tampons.
 *
 * Le decodage est assure par le driver MHI; le 68k alimente les tampons.
 *
 * Organisation des tampons reprise du modele officiel MHIplay :
 *     NUMBUFS 8   BUFSIZE 16 Kio   soit 128 Kio
 * Plusieurs secondes d'avance pour un MP3 normal, et chaque
 * reinjection ne coute que 16 Kio - jamais de rafale.
 *
 * PAS de preload RAM : lecture directe du fichier par petits blocs.
 * Le backend XACP garde son propre chemin, inchange.
 *
 * ASCII strict.
 *
 * ZZQuake3 B3a : meme module que le launcher ZZQuake. Les appels MHI
 * (vecteurs, registres), les huit tampons de 16 Kio, la boucle sur
 * signal et le cycle de vie du process sont INCHANGES. Ajouts, tous
 * marques "Q3" :
 *   - lecture par CHEMIN de fichier (Quake III nomme ses pistes, il
 *     ne les numerote pas) ;
 *   - une piste SUIVANTE (boucle) enchainee a la fin de l'intro, dans
 *     le meme decodeur ;
 *   - traces deposees dans une file que le launcher ecrit dans son
 *     journal : plus de printf depuis le process ;
 *   - l'arret rend son resultat, et ne libere rien si le process vit
 *     encore.
 * ================================================================ */

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dostags.h>   /* NP_Entry, NP_Name, NP_StackSize... */
#include <proto/exec.h>
#include <proto/dos.h>

#include <string.h>
#include <stdio.h>

#include "zzq_mhi.h"

/* Q3 : file de traces, sur le modele de zzq_mp3.c. Le process y
   depose ses lignes, le LAUNCHER les ecrit dans son journal. Pas de
   stdio partagee entre deux process. */
#define ZZMHI_LOGLINES  32
#define ZZMHI_LOGLEN    120
static char  g_log[ZZMHI_LOGLINES][ZZMHI_LOGLEN];
static volatile int g_log_wr = 0;
static int          g_log_rd = 0;

static void mhi_log(const char *fmt, ULONG a, ULONG b)
{
    int w = g_log_wr;
    int nxt = (w + 1) % ZZMHI_LOGLINES;
    if (nxt == g_log_rd) return;            /* plein : on abandonne */
    sprintf(g_log[w], fmt, a, b);
    g_log[w][ZZMHI_LOGLEN - 1] = 0;
    g_log_wr = nxt;
}

static void mhi_logs(const char *fmt, const char *s)
{
    char t[72];
    int w = g_log_wr;
    int nxt = (w + 1) % ZZMHI_LOGLINES;
    if (nxt == g_log_rd) return;
    strncpy(t, s ? s : "", sizeof(t) - 1); t[sizeof(t) - 1] = 0;
    sprintf(g_log[w], fmt, t);
    g_log[w][ZZMHI_LOGLEN - 1] = 0;
    g_log_wr = nxt;
}

void zzq_mhi_drain_log(FILE *f)
{
    while (g_log_rd != g_log_wr) {
        if (f) fprintf(f, "[B3 MHI] %s\n", g_log[g_log_rd]);
        g_log_rd = (g_log_rd + 1) % ZZMHI_LOGLINES;
    }
}

/* ---- ABI MHI reelle, tiree de Include/fd/mhi_lib.fd -------------
   Un simple extern NE SUFFIT PAS sur Amiga : OpenLibrary rend la
   base, mais rien ne transforme l'appel C en saut vers le vecteur.
   Et le kit ne contient AUCUNE libmhi.a - le "-lmhi" que j'avais
   suggere n'existe pas.

   On appelle donc les vecteurs directement, avec les registres
   exacts du .fd :

       ##bias 30, puis un vecteur tous les 6 octets
       MHIAllocDecoder(task,mhisignal)(a0,d0)   -30
       MHIFreeDecoder(handle)(a3)               -36
       MHIQueueBuffer(handle,buffer,size)(a3,a0,d0)  -42
       MHIGetEmpty(handle)(a3)                  -48
       MHIGetStatus(handle)(a3)                 -54
       MHIPlay(handle)(a3)                      -60
       MHIStop(handle)(a3)                      -66
       MHIPause(handle)(a3)                     -72

   a6 porte la base, comme toute bibliotheque Amiga. */
struct Library *MHIBase = NULL;

static APTR MHIAllocDecoder(struct Task *task, ULONG sigmask)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a0 __asm__("a0") = (APTR)task;
    register ULONG           d0 __asm__("d0") = sigmask;
    __asm__ __volatile__ ("jsr a6@(-30:W)"
        : "+r"(a0), "+r"(d0) : "r"(a6)
        : "d1", "a1", "cc", "memory");
    return (APTR)d0;
}

static void MHIFreeDecoder(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    __asm__ __volatile__ ("jsr a6@(-36:W)"
        : : "r"(a6), "r"(a3) : "d0", "d1", "a0", "a1", "memory");
}

static BOOL MHIQueueBuffer(APTR handle, APTR buffer, ULONG size)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    register APTR            a0 __asm__("a0") = buffer;
    register ULONG           d0 __asm__("d0") = size;
    __asm__ __volatile__ ("jsr a6@(-42:W)"
        : "+r"(a0), "+r"(d0) : "r"(a6), "r"(a3)
        : "d1", "a1", "cc", "memory");
    return (BOOL)d0;
}

static APTR MHIGetEmpty(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    register APTR            res __asm__("d0");
    __asm__ __volatile__ ("jsr a6@(-48:W)"
        : "=r"(res) : "r"(a6), "r"(a3)
        : "d1", "a0", "a1", "memory");
    return res;
}

static UBYTE MHIGetStatus(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    register ULONG           res __asm__("d0");
    __asm__ __volatile__ ("jsr a6@(-54:W)"
        : "=r"(res) : "r"(a6), "r"(a3)
        : "d1", "a0", "a1", "memory");
    return (UBYTE)res;
}

static void MHIPlay(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    __asm__ __volatile__ ("jsr a6@(-60:W)"
        : : "r"(a6), "r"(a3) : "d0", "d1", "a0", "a1", "memory");
}

static void MHIStop(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    __asm__ __volatile__ ("jsr a6@(-66:W)"
        : : "r"(a6), "r"(a3) : "d0", "d1", "a0", "a1", "memory");
}

static void MHIPause(APTR handle)
{
    register struct Library *a6 __asm__("a6") = MHIBase;
    register APTR            a3 __asm__("a3") = handle;
    __asm__ __volatile__ ("jsr a6@(-72:W)"
        : : "r"(a6), "r"(a3) : "d0", "d1", "a0", "a1", "memory");
}

/* Etats rendus par MHIGetStatus */
#define MHIF_PLAYING      0
#define MHIF_STOPPED      1
#define MHIF_OUT_OF_DATA  2
#define MHIF_PAUSED       3

/* Modele officiel MHIplay */
#define NUMBUFS   8
#define BUFSIZE   (128 * 128)      /* 16384 octets */

static APTR   g_handle = NULL;
static UBYTE *g_buf[NUMBUFS];
static BPTR   g_fh = 0;
static LONG   g_sig = -1;
static int    g_track = 0, g_loop = 0;
static char   g_next[192];                 /* Q3 : boucle en attente */
static int    g_playing = 0, g_paused = 0;
static int    g_eof = 0;
static ULONG  g_st_gets = 0, g_st_lasttrack = 0;
static char   g_drv[128];

static ULONG  g_st_tracks = 0, g_st_bufs = 0, g_st_bytes = 0;
static ULONG  g_st_starve = 0, g_st_refused = 0, g_st_loops = 0;

/* Lit un bloc et le met en file. Rend 0 a la fin du fichier. */
static int mhi_feed(UBYTE *b)
{
    LONG got = Read(g_fh, b, BUFSIZE);
    if (got <= 0) {
        if (g_loop) {
            /* REBOUCLAGE. On repart du debut du MEME fichier sans
               detruire le decodeur : la doc de MHIGetEmpty autorise
               explicitement a recharger un tampon libere et a le
               remettre en file, et on n'appelle PAS MHIStop, qui lui
               viderait la queue.
               Concretement le decodeur voit le MP3 concatene avec
               lui-meme. C'est la solution la plus simple et elle
               devrait etre continue, mais elle n'est PAS demontree
               sur materiel : surveiller la jonction - clic, silence,
               arret premature. Le compteur ci-dessous permet de la
               reperer dans le log.
               Si elle pose probleme, la sequence documentee est
               MHIStop, repositionnement, requeue, MHIPlay. */
            g_st_loops++;
            Seek(g_fh, 0, OFFSET_BEGINNING);
            got = Read(g_fh, b, BUFSIZE);
            if (got <= 0) { g_eof = 1; return 0; }
        } else if (g_next[0]) {
            /* Q3 : fin de l'intro. On continue dans le MEME decodeur
               avec le fichier de boucle, comme le rebouclage ci-dessus
               continue avec le meme fichier : pas de MHIStop, la queue
               n'est pas videe. */
            Close(g_fh);
            g_fh = Open((STRPTR)g_next, MODE_OLDFILE);
            mhi_logs("MHI: boucle=%s", g_next);
            g_next[0] = 0;
            g_loop = 1;
            if (!g_fh) { g_eof = 1; return 0; }
            got = Read(g_fh, b, BUFSIZE);
            if (got <= 0) { g_eof = 1; return 0; }
        } else {
            g_eof = 1;
            return 0;
        }
    }
    if (!MHIQueueBuffer(g_handle, b, (ULONG)got)) {
        /* Le driver a refuse. Les octets sont deja lus : sans ce
           retour en arriere ils seraient PERDUS et le flux MP3
           aurait un trou. On rembobine pour les relire au prochain
           passage. */
        Seek(g_fh, -got, OFFSET_CURRENT);
        g_st_refused++;
        return 0;
    }
    g_st_bufs++;
    g_st_bytes += (ULONG)got;
    return 1;
}


static void proc_stop(void);
static void mhi_proc_body(void);

/* ---- processus MHI dedie ------------------------------------------
   Reprise fidele de la boucle du MHIplay officiel, dont le test
   materiel vient de prouver qu'elle coexiste sans probleme avec
   ZZQuake.

   La difference avec ma version precedente est la seule qui compte :
   la boucle vit dans SON PROPRE PROCESSUS et attend le signal MHI.
   Elle ne s'execute plus dans la tache du launcher, qui manipule le
   framebuffer, la carte et les interruptions.

   Le launcher n'appelle PLUS JAMAIS MHIGetEmpty, Read ni
   MHIQueueBuffer : il envoie seulement PLAY, STOP, PAUSE, RESUME et
   SHUTDOWN par MsgPort. */

struct ZZMHIMsg {
    struct Message  msg;
    int             cmd, track, looping;
    char            path[192];
    char            next[192];     /* Q3 : boucle a enchainer apres path */
};

#define MHICMD_PLAY      1
#define MHICMD_STOP      2
#define MHICMD_PAUSE     3
#define MHICMD_RESUME    4
#define MHICMD_SHUTDOWN  5

static struct MsgPort * volatile g_srv = NULL;
static struct MsgPort  *g_reply = NULL;
static struct Process  *g_proc  = NULL;
static volatile int     g_pstate = 0;   /* 0 start 1 run 2 fail 3 stop */
static int              g_running = 0;

/* Ouvre le morceau et amorce LES HUIT tampons avant MHIPlay, comme
   le player officiel. */
static void proc_play(const char *path, int looping, const char *next)
{
    int i;
    proc_stop();
    strcpy(g_next, next);                      /* Q3 : apres proc_stop */
    g_fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!g_fh) { mhi_logs("MHI: %s illisible", path); g_next[0] = 0; return; }
    g_loop = looping; g_eof = 0;
    for (i = 0; i < NUMBUFS; i++)
        if (!mhi_feed(g_buf[i])) break;
    MHIPlay(g_handle);
    g_playing = 1; g_paused = 0;
    g_st_tracks++;
}

static void proc_stop(void)
{
    if (g_playing) MHIStop(g_handle);
    if (g_fh) { Close(g_fh); g_fh = 0; }
    g_playing = 0; g_paused = 0; g_eof = 0;
    g_next[0] = 0;                             /* Q3 */
}

/* VIDER TOUS les tampons rendus, comme MHIplay - pas un seul. */
static void proc_drain(void)
{
    APTR  empty;
    int   n = 0;
    while ((empty = MHIGetEmpty(g_handle)) != NULL && n < NUMBUFS) {
        int k, known = 0;
        for (k = 0; k < NUMBUFS; k++)
            if ((UBYTE *)empty == g_buf[k]) { known = 1; break; }
        if (!known) {
            mhi_log("MHI: pointeur inconnu 0x%08lx, arret", (ULONG)empty, 0);
            proc_stop();
            return;
        }
        if (g_st_gets < 4) mhi_log("MHI: GetEmpty -> buffer %ld", (ULONG)k, 0);
        g_st_gets++;
        if (!mhi_feed((UBYTE *)empty)) break;
        n++;
    }
}

/* Point d'entree du processus : il alloue SON signal et SON
   decodeur, car MHIAllocDecoder doit recevoir la tache qui recevra
   le signal - et c'est celle-ci, pas le launcher. */
static void mhi_proc_start(void)
{
    g_sig = AllocSignal(-1L);
    if (g_sig < 0) { g_pstate = 2; g_pstate = 3; return; }
    g_handle = MHIAllocDecoder(FindTask(NULL), 1UL << g_sig);
    if (!g_handle) {
        FreeSignal(g_sig); g_sig = -1;
        g_pstate = 2; g_pstate = 3;
        return;
    }
    mhi_proc_body();
    MHIFreeDecoder(g_handle); g_handle = NULL;
    SetSignal(0L, 1UL << g_sig);
    FreeSignal(g_sig); g_sig = -1;
}

static void mhi_proc_body(void)
{
    struct MsgPort  *port;
    struct ZZMHIMsg *m;
    ULONG            sigs, portmask, mhimask;
    int              quit = 0;

    port = CreateMsgPort();
    if (!port) { g_pstate = 3; return; }
    g_srv = port;
    portmask = 1UL << port->mp_SigBit;
    mhimask  = (g_sig >= 0) ? (1UL << g_sig) : 0UL;
    g_pstate = 1;

    while (!quit) {
        /* ATTENTE SUR SIGNAL, comme le player officiel. Aucune
           interrogation, aucune consommation de CPU au repos. */
        sigs = Wait(portmask | mhimask);

        if (sigs & mhimask) {
            if (g_playing && !g_paused) proc_drain();
        }
        while ((m = (struct ZZMHIMsg *)GetMsg(port)) != NULL) {
            switch (m->cmd) {
            case MHICMD_PLAY:
                mhi_log("MHI: track=%ld loop=%ld",
                        (ULONG)m->track, (ULONG)m->looping);
                mhi_logs("MHI: path=%s", m->path);
                g_st_lasttrack = (ULONG)m->track;
                proc_play(m->path, m->looping, m->next);
                break;
            case MHICMD_STOP:     proc_stop(); break;
            case MHICMD_PAUSE:
                if (g_playing && !g_paused) { MHIPause(g_handle); g_paused = 1; }
                break;
            case MHICMD_RESUME:
                if (g_playing && g_paused) { MHIPlay(g_handle); g_paused = 0; }
                break;
            case MHICMD_SHUTDOWN: proc_stop(); quit = 1; break;
            }
            ReplyMsg((struct Message *)m);
            if (quit) break;
        }
    }
    proc_stop();
    while ((m = (struct ZZMHIMsg *)GetMsg(port)) != NULL)
        ReplyMsg((struct Message *)m);
    DeleteMsgPort(port);
    g_srv = NULL;
    g_pstate = 3;
}


/* ================================================================
 * API vue par le launcher. Il n'appelle JAMAIS MHIGetEmpty, Read ni
 * MHIQueueBuffer : uniquement ces cinq fonctions.
 * ================================================================ */

int zzq_mhi_init(const char *driver)
{
    int i;
    char path[160];

    if (!driver || !driver[0]) {
        mhi_logs("MHI: MHIDRIVER= manquant, exemple MHIDRIVER=%s", "mhiamiblaster.library");
        return 0;
    }
    if (strchr(driver, ':') || strchr(driver, '/'))
        strncpy(path, driver, sizeof(path) - 1);
    else
        sprintf(path, "LIBS:MHI/%s", driver);
    path[sizeof(path) - 1] = 0;
    strncpy(g_drv, path, sizeof(g_drv) - 1);

    MHIBase = OpenLibrary((STRPTR)path, 0L);
    if (!MHIBase) {
        mhi_logs("MHI: cannot open %s, MHI music disabled", path);
        return 0;
    }
    g_reply = CreateMsgPort();
    if (!g_reply) { CloseLibrary(MHIBase); MHIBase = NULL; return 0; }

    for (i = 0; i < NUMBUFS; i++) {
        g_buf[i] = (UBYTE *)AllocMem(BUFSIZE, MEMF_PUBLIC);
        if (!g_buf[i]) {
            while (--i >= 0) { FreeMem(g_buf[i], BUFSIZE); g_buf[i] = NULL; }
            mhi_logs("MHI: memoire insuffisante%s", "");
            DeleteMsgPort(g_reply); g_reply = NULL;
            CloseLibrary(MHIBase); MHIBase = NULL;
            return 0;
        }
    }

    /* Le signal et le decodeur appartiennent au PROCESSUS, pas au
       launcher : MHIAllocDecoder recoit la tache qui recevra le
       signal. On les alloue donc depuis le corps du processus.
       Ici on ne fait que le creer. */
    g_pstate = 0;
    g_proc = CreateNewProcTags(NP_Entry,     (ULONG)mhi_proc_start,
                               NP_Name,      (ULONG)"ZZQuake MHI",
                               NP_StackSize, 16384,
                               /* PRIORITE -1 : le service video du
                                  launcher passe AVANT le prefill
                                  musical. Avec 128 Kio deja en
                                  queue, le process a une marge
                                  considerable avant la famine.
                                  A +1 il preemptait le 68k pendant
                                  les 128 Kio de l amorcage, d ou les
                                  creux a 48 et 41 img/s aux
                                  changements de piste. */
                               NP_Priority,  -1,
                               TAG_DONE);
    if (!g_proc) {
        mhi_logs("MHI: creation du process impossible%s", "");
        for (i = 0; i < NUMBUFS; i++)
            if (g_buf[i]) { FreeMem(g_buf[i], BUFSIZE); g_buf[i] = NULL; }
        DeleteMsgPort(g_reply); g_reply = NULL;
        CloseLibrary(MHIBase); MHIBase = NULL;
        return 0;
    }
    for (i = 0; i < 250 && g_pstate == 0; i++) Delay(1);
    if (g_pstate != 1) {
        mhi_logs("MHI: le process n'a pas demarre, MHI music disabled%s", "");
        /* Q3 : s'il s'est retire proprement (etat 3), on rend tout ;
           sinon il peut encore vivre et zzq_mhi_safe() le dira. */
        if (g_pstate == 3) {
            for (i = 0; i < NUMBUFS; i++)
                if (g_buf[i]) { FreeMem(g_buf[i], BUFSIZE); g_buf[i] = NULL; }
            DeleteMsgPort(g_reply); g_reply = NULL;
            CloseLibrary(MHIBase); MHIBase = NULL;
        }
        return 0;
    }
    g_running = 1;
    mhi_logs("MHI: backend enabled, %s", path);
    mhi_log("MHI: %lu tampons de %lu octets", (ULONG)NUMBUFS, (ULONG)BUFSIZE);
    return 1;
}

static void mhi_send(int cmd, int track, int looping, const char *path,
                     const char *next)
{
    struct ZZMHIMsg *m;
    if (!g_running || !g_srv) return;
    m = (struct ZZMHIMsg *)AllocMem(sizeof(struct ZZMHIMsg),
                                    MEMF_PUBLIC | MEMF_CLEAR);
    if (!m) return;
    m->msg.mn_Node.ln_Type = NT_MESSAGE;
    m->msg.mn_Length       = sizeof(struct ZZMHIMsg);
    m->msg.mn_ReplyPort    = g_reply;
    m->cmd = cmd; m->track = track; m->looping = looping;
    if (path) { strncpy(m->path, path, sizeof(m->path) - 1);
                m->path[sizeof(m->path) - 1] = 0; }
    if (next) { strncpy(m->next, next, sizeof(m->next) - 1);   /* Q3 */
                m->next[sizeof(m->next) - 1] = 0; }
    PutMsg(g_srv, (struct Message *)m);
    while ((m = (struct ZZMHIMsg *)GetMsg(g_reply)) != NULL)
        FreeMem(m, sizeof(struct ZZMHIMsg));
}

/* Q3 : le launcher a deja verifie que le fichier existe ; le
   PROCESSUS l'ouvre lui-meme. next : boucle a enchainer, ou NULL. */
void zzq_mhi_play(int track, int looping, const char *path, const char *next)
{
    mhi_send(MHICMD_PLAY, track, looping, path, next);
}

void zzq_mhi_stop(void)   { mhi_send(MHICMD_STOP,   0, 0, 0, 0); }
void zzq_mhi_pause(void)  { mhi_send(MHICMD_PAUSE,  0, 0, 0, 0); }
void zzq_mhi_resume(void) { mhi_send(MHICMD_RESUME, 0, 0, 0, 0); }

/* Le launcher n'a PLUS RIEN a faire par passage : le processus vit
   sur son signal. Conservee pour ne pas changer l'API. */
void zzq_mhi_service(void) { }

/* Q3 : rend 1 quand le process est arrete. S'il vit encore apres
   5 s, RIEN n'est libere : ses tampons, son port de reponse et la
   bibliotheque lui appartiennent toujours. */
int zzq_mhi_shutdown(void)
{
    int i;
    if (!g_running) {
        if (MHIBase && zzq_mhi_safe()) { CloseLibrary(MHIBase); MHIBase = NULL; }
        return zzq_mhi_safe();
    }
    mhi_send(MHICMD_SHUTDOWN, 0, 0, 0, 0);
    for (i = 0; i < 250 && g_pstate != 3; i++) Delay(1);
    if (g_pstate != 3) return 0;
    g_running = 0;
    if (g_reply) {
        struct ZZMHIMsg *m;
        while ((m = (struct ZZMHIMsg *)GetMsg(g_reply)) != NULL)
            FreeMem(m, sizeof(struct ZZMHIMsg));
        DeleteMsgPort(g_reply); g_reply = NULL;
    }
    for (i = 0; i < NUMBUFS; i++)
        if (g_buf[i]) { FreeMem(g_buf[i], BUFSIZE); g_buf[i] = NULL; }
    if (MHIBase) { CloseLibrary(MHIBase); MHIBase = NULL; }
    mhi_logs("MHI: shutdown%s", "");
    return 1;
}

/* Q3 : 1 si aucun process MHI ne vit (jamais cree, ou arrete). */
int zzq_mhi_safe(void)
{
    return (g_proc == NULL || g_pstate == 3) ? 1 : 0;
}

void zzq_mhi_summary(FILE *f)
{
    if (!f || !g_st_tracks) return;
    fprintf(f, "[B3 MHI] SUMMARY\n");
    fprintf(f, "  driver            : %s\n", g_drv);
    fprintf(f, "  tracks started    : %lu\n", g_st_tracks);
    fprintf(f, "  buffers queued    : %lu\n", g_st_bufs);
    fprintf(f, "  bytes read        : %lu\n", g_st_bytes);
    fprintf(f, "  out of data       : %lu\n", g_st_starve);
    fprintf(f, "  queue refusee     : %lu\n", g_st_refused);
    fprintf(f, "  rebouclages       : %lu\n", g_st_loops);
}
