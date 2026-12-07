/* ================================================================
 * zzq_mp3.c - MUSIC=MP3 pour ZZQuake
 *
 * Reference : applications/mp3/zzplay-gui.c MULTI8, depot XACP.
 * Protocole, rings, refill, PCM, AHI, EOF/DONE, pause/resume repris
 * tels quels. MULTIPLIER=8, aucun nouveau reglage.
 *
 * DIFFERENCE VOLONTAIRE avec le player de reference : le fichier
 * n'est PAS charge entier en Fast RAM. On garde le BPTR ouvert et on
 * lit par blocs - un morceau ne coute donc que le ring, pas plusieurs
 * megaoctets.
 *
 * Le decodage a lieu sur Core0 dans le firmware XX19b, qui n'est pas
 * modifie. Ce module ne fait que pousser du MP3 et consommer du PCM.
 *
 * ASCII strict.
 *
 * ZZQuake3 B3 : meme module que le launcher ZZQuake. Protocole, rings,
 * refill, prefill, AHI et cycle de vie INCHANGES. Ajouts, tous marques
 * "Q3" dans le code :
 *   - une piste SUIVANTE (boucle) enchainee quand l'intro se termine :
 *     Quake III donne des paires intro / boucle ;
 *   - le volume (s_musicvolume) applique a chaque tampon AHI ;
 *   - l'unite AHI passee par le launcher (AHIUNIT=n) ;
 *   - journal et resume ecrits dans le FILE du launcher (son journal
 *     numerote) au lieu de printf.
 * ================================================================ */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <devices/ahi.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/timer.h>   /* ReadEClock */
#include <string.h>
#include <stdio.h>

#include "zzq_mp3.h"

/* ---- protocole XACP, identique au player de reference ---------- */
#define XACP_STREAM_OFFSET  0x04002000UL
#define XACP_MP3_OFFSET     0x04100000UL
#define XACP_PCM_OFFSET     0x04200000UL

#define MP3_RING_SIZE       (512UL  * 1024UL)
#define PCM_RING_SIZE       (1024UL * 1024UL)
/* MP3_PUSH_SIZE sert desormais UNIQUEMENT au prefill initial, qui
   se fait par blocs. Le REFILL en cours de lecture a sa propre
   taille, bien plus petite - voir MP3_REFILL_SIZE.

   Les 256 Kio venaient de ZZPlayGUI, qui avait deja charge le MP3
   ENTIER en Fast RAM : pousser gros ne lui coutait rien. Ce n'est
   PAS une contrainte du firmware.

   Le firmware XX19 travaille en fait beaucoup plus finement :
       ring 512 Kio, verifie a STREAM_OPEN
       Core0 decode au plus 16 Kio par passe, mp3_staging[16384]
       si le reste passe sous 32 Kio -> mp3_need_refill = 1
       le 68k pousse CE QU'IL VEUT, met a jour mp3_write, efface
       need_refill
   Rien n'impose donc 256 Kio. */
#define MP3_PUSH_SIZE       (256UL  * 1024UL)

/* REFILL en cours de lecture. 64 Kio plutot que 32 : a 32 on
   remettrait juste l'equivalent du seuil firmware, et Core0
   redescendrait aussitot sous LOW_WATER. 64 Kio garde de la marge
   tout en divisant le burst par QUATRE.
   C'est ce qui doit permettre de lire depuis le DISQUE au lieu de
   precharger 56 Mo en RAM. */
/* 16 Kio - DERNIER test de caracterisation avant de changer la
   politique de refill.

   Trois points sur la meme courbe :
       64 Kio   19,3 %% des releves sous 57 img/s, creux toutes les 4 s
       32 Kio    7,0 %%                            toutes les 2 s
       16 Kio    prediction : encore moitie moins, toutes les 1 s

   Les mesures du run a 32 Kio ont ecarte l'hypothese du refill
   tardif : le ring n'est JAMAIS descendu sous 30 468 octets, jamais
   sous 8 Kio. En revanche Read max = 5886 us et ring_push max =
   5679 us, soit 11,6 ms cumulees pour un budget d'image de 16,81 -
   un refill peut consommer les deux tiers d'une image.

   Si 16 Kio ramene ring_push max vers 3 ms ET reduit encore les
   creux, la causalite duree du burst -> saccade sera difficile a
   contester.

   Une seule variable change. Ring 512 Kio, prefill 384 Kio,
   LOW_WATER firmware 32 Kio, priorite +1, source disque : tous
   IDENTIQUES.

   Apres ce test, PAS de 8 Kio : on aura assez de donnees. */
#define MP3_REFILL_SIZE     (16UL   * 1024UL)

/* PREFILL a l'ouverture d'un morceau. Le player de reference en
   met 75 %% du ring, soit 384 Kio - mais il charge le fichier
   ENTIER en Fast RAM et n'a donc pas de contrainte de temps.
   Chez nous ce prefill est une copie SYNCHRONE vers la DDR ZZ9000
   par Zorro, mesuree a environ 7,6 Mo/s : 384 Kio font donc ~50 ms
   pendant lesquelles le jeu ne rend pas. C'est ce qui produit les
   creux a 18-26 images/s observes aux changements de piste.
   Le RAM disk avait supprime la LATENCE DISQUE, pas ce transfert.
   128 Kio ramenent la copie a ~17 ms, et le ring se remplit ensuite
   par les refills normaux, pilotes par mp3_need_refill. */
/* REVERT du 128 Kio : les creux persistaient a 43, 46 et 40 img/s
   apres chaque OP_STREAM_OPEN, donc le prefill n'etait PAS la cause.
   On revient a la valeur eprouvee du player de reference, 75 % du
   ring. */
#define MP3_PREFILL_SIZE    ((MP3_RING_SIZE * 3UL) / 4UL)

#define OP_STREAM_OPEN      4
#define OP_STREAM_CLOSE     5
#define STREAM_DECODE_DONE  2

#define MULTIPLIER          8
#define AHI_BUFSIZE         65536UL

#define REG_CMD             0x64

/* Le 68k est gros-boutien et la structure est deja utilisee ainsi
   par ZZPlayGUI : BE32 est l'identite. */
#define BE32(x) (x)

/* CORRECTIF 2 : chaque champ est VOLATILE. Core0 les modifie de
   facon asynchrone pendant que le 68k les lit. CacheClearU traite la
   coherence de cache ; volatile traite la generation des acces par
   le compilateur - ce sont deux problemes distincts. */
typedef struct {
    volatile ULONG mp3_base;
    volatile ULONG mp3_size;
    volatile ULONG mp3_write;
    volatile ULONG mp3_read;
    volatile ULONG mp3_need_refill;
    volatile ULONG mp3_eof;
    volatile ULONG pcm_base;
    volatile ULONG pcm_size;
    volatile ULONG pcm_write;
    volatile ULONG pcm_read;
    volatile ULONG sample_rate;
    volatile ULONG channels;
    volatile ULONG status;
    volatile ULONG error;
    volatile ULONG underrun_count;
    volatile ULONG frames_decoded;
    volatile ULONG flags;
} XACP_StreamControl;

/* ---- etat du processus ----------------------------------------- */
typedef enum { ST_IDLE = 0, ST_STARTING, ST_PLAYING, ST_PAUSED,
               ST_ERROR, ST_STOPPED } MP3State;

struct ZZMP3Msg {
    struct Message  msg;
    int             cmd, track, looping;
    char            path[192];
    char            next[192];     /* Q3 : boucle a enchainer apres path */
};

/* CORRECTIF 11 : ecrit par le process MP3, lu par le launcher sans
   synchronisation par message. Seul cet objet est reellement
   asynchrone - on ne rend pas tout le module volatile. */
static struct MsgPort * volatile g_srv_port = NULL;

/* CORRECTIF 16 : etat de cycle de vie explicite. CreateNewProcTags
   peut REUSSIR alors que le child n'a pas encore publie son port -
   conclure "backend absent" laisserait un orphelin qui survivrait
   jusqu'au POSTCLEAN. Le parent ne conclut donc JAMAIS sans un etat
   final publie par le child lui-meme. */
#define PROC_STARTING 0
#define PROC_RUNNING  1
#define PROC_FAILED   2
#define PROC_STOPPED  3
static volatile int g_proc_state = PROC_STOPPED;
static struct MsgPort  *g_reply     = NULL;   /* du launcher   */
static struct Process  *g_proc      = NULL;
static volatile UBYTE  *g_board = NULL, *g_fb = NULL;
static int              g_running = 0;
static int              g_startup_unsafe = 0;

/* statistiques, pour le resume final */
static ULONG g_st_tracks = 0, g_st_refills = 0, g_st_bytes = 0;
static ULONG g_st_chunks = 0, g_st_lasttrack = 0, g_st_clean = 0;
static ULONG g_st_frames = 0, g_st_under = 0;

/* CORRECTIF 9, solution A. CreateNewProcTags sans NP_Output donne au
   process une sortie sur NIL: : ses printf seraient invisibles. Il
   depose donc ses lignes ici, et le LAUNCHER les imprime depuis son
   propre Shell. Pas de stdio partagee entre deux process. */
#define ZZMP3_LOGLINES  16
#define ZZMP3_LOGLEN    96
static char  g_log[ZZMP3_LOGLINES][ZZMP3_LOGLEN];
static volatile int g_log_wr = 0;
static int          g_log_rd = 0;

static void mp3_log(const char *fmt, ULONG a, ULONG b)
{
    int w = g_log_wr;
    int nxt = (w + 1) % ZZMP3_LOGLINES;
    if (nxt == g_log_rd) return;            /* plein : on abandonne */
    sprintf(g_log[w], fmt, a, b);
    g_log[w][ZZMP3_LOGLEN - 1] = 0;
    g_log_wr = nxt;
}

static void mp3_logs(const char *fmt, const char *s)
{
    int w = g_log_wr;
    int nxt = (w + 1) % ZZMP3_LOGLINES;
    if (nxt == g_log_rd) return;
    sprintf(g_log[w], fmt, s);
    g_log[w][ZZMP3_LOGLEN - 1] = 0;
    g_log_wr = nxt;
}

/* Appele par le LAUNCHER, depuis son Shell. Q3 : dans son journal. */
void zzq_mp3_drain_log(FILE *f)
{
    while (g_log_rd != g_log_wr) {
        if (f) fprintf(f, "[B3 MP3] %s\n", g_log[g_log_rd]);
        g_log_rd = (g_log_rd + 1) % ZZMP3_LOGLINES;
    }
}

/* ================================================================
 * Le processus musique. Tout ce qui suit s'execute DANS ce
 * processus : il peut bloquer sur WaitIO sans gener le launcher.
 * ================================================================ */

static XACP_StreamControl *sc   = NULL;
static UBYTE  *mring = NULL, *pring = NULL;
static BPTR    fh = 0;
static ULONG   fsize = 0, fpos = 0;
static ULONG   mwr = 0, prd = 0;
static ULONG   sr = 0, ch = 0, chunk = 0;
static int     g_stream_open = 0;  /* un stream a-t-il vraiment tourne */
static int     state = ST_IDLE, loopcur = 0;
static char    nextpath[192];             /* Q3 : boucle en attente   */
static ULONG   g_volume   = 0x10000UL;    /* Q3 : volume AHI, 16.16   */
static ULONG   g_ahi_unit = 0;            /* Q3 : unite AHI           */

static struct MsgPort   *ahi_port = NULL;
static struct AHIRequest *req[2]  = { NULL, NULL };
static BOOL              act[2]   = { FALSE, FALSE };
static int               acur = 0, anext = 1;
static UBYTE            *buf0 = NULL, *buf1 = NULL;
static UBYTE            *tmp  = NULL;
static int               ahi_open = 0;

static ULONG ring_avail(ULONG w, ULONG r, ULONG sz)
{
    return (w >= r) ? (w - r) : (sz - r + w);
}
static ULONG ring_free(ULONG w, ULONG r, ULONG sz)
{
    return (r + sz - w - 1) % sz;
}
static void ring_push(UBYTE *ring, ULONG rsz, ULONG *wp,
                      const UBYTE *src, ULONG len)
{
    ULONG w = *wp, ste = rsz - w;
    if (len <= ste) {
        CopyMem((APTR)src, ring + w, len);
    } else {
        CopyMem((APTR)src, ring + w, ste);
        CopyMem((APTR)(src + ste), ring, len - ste);
    }
    *wp = (w + len) % rsz;
}
static void ring_copy_out(UBYTE *ring, ULONG rsz, ULONG rd,
                          UBYTE *dst, ULONG len)
{
    ULONG ste = rsz - rd;
    if (len <= ste) {
        CopyMem((APTR)(ring + rd), dst, len);
    } else {
        CopyMem((APTR)(ring + rd), dst, ste);
        CopyMem((APTR)ring, dst + ste, len - ste);
    }
}

static void zz_wr(ULONG reg, UWORD v)
{
    *(volatile UWORD *)(g_board + reg) = v;
}

/* ---- AHI, technique validee de ZZPlayGUI ----------------------- */
static void send_ahi_chunk(int slot, UBYTE *b, ULONG len)
{
    ULONG t = (ch == 2) ? AHIST_S16S : AHIST_M16S;
    req[slot]->ahir_Std.io_Command = CMD_WRITE;
    req[slot]->ahir_Std.io_Data    = b;
    req[slot]->ahir_Std.io_Length  = len;
    req[slot]->ahir_Frequency      = sr;
    req[slot]->ahir_Type           = t;
    req[slot]->ahir_Volume         = g_volume;      /* Q3 */
    req[slot]->ahir_Position       = 0x8000L;
    /* ahir_Link : AHI enchaine les deux tampons au niveau
       interruption, donc rien de ce qui suit ne peut creer de trou. */
    req[slot]->ahir_Link = act[slot ^ 1] ? req[slot ^ 1] : NULL;
    SendIO((struct IORequest *)req[slot]);
    act[slot] = TRUE;
    g_st_chunks++;
}

static void ahi_stop_all(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (req[i] && act[i]) {
            if (!CheckIO((struct IORequest *)req[i]))
                AbortIO((struct IORequest *)req[i]);
            WaitIO((struct IORequest *)req[i]);
            act[i] = FALSE;
        }
    }
}

/* CORRECTIF 3 : les DEUX requetes viennent de CreateIORequest,
   exactement comme le player de reference. Chaque chemin d'echec
   ferme ce qui a deja ete ouvert. */
static int ahi_setup(void)
{
    int i;
    if (ahi_open) return 1;
    ahi_port = CreateMsgPort();
    if (!ahi_port) return 0;
    for (i = 0; i < 2; i++) {
        req[i] = (struct AHIRequest *)CreateIORequest(ahi_port,
                                          sizeof(struct AHIRequest));
        if (!req[i]) {
            if (req[0]) { DeleteIORequest((struct IORequest *)req[0]);
                          req[0] = NULL; }
            DeleteMsgPort(ahi_port); ahi_port = NULL;
            return 0;
        }
    }
    req[0]->ahir_Version = 4;
    if (OpenDevice(AHINAME, g_ahi_unit, (struct IORequest *)req[0], 0)) {
        DeleteIORequest((struct IORequest *)req[0]);
        DeleteIORequest((struct IORequest *)req[1]);
        DeleteMsgPort(ahi_port);
        req[0] = req[1] = NULL; ahi_port = NULL;
        return 0;
    }
    CopyMem(req[0], req[1], sizeof(struct AHIRequest));
    ahi_open = 1;
    return 1;
}

static void ahi_teardown(void)
{
    ahi_stop_all();
    if (ahi_open && req[0]) CloseDevice((struct IORequest *)req[0]);
    if (req[0]) { DeleteIORequest((struct IORequest *)req[0]); req[0] = NULL; }
    if (req[1]) { DeleteIORequest((struct IORequest *)req[1]); req[1] = NULL; }
    if (ahi_port) { DeleteMsgPort(ahi_port); ahi_port = NULL; }
    ahi_open = 0;
}

/* Instrumentation des refills. Declarees ici, donc AVANT
   mp3_refill qui les utilise. */
/* TimerBase est ouvert par le launcher, dans ZZQuake.c. ReadEClock
   l'exige : sans lui l'edition de liens echoue. On le declare donc
   extern, et on VERIFIE qu'il est ouvert avant de chronometrer -
   sinon on saute la mesure plutot que de planter. */
extern struct Device *TimerBase;

static ULONG g_rf_min = 0, g_rf_read_max = 0;
static ULONG g_rf_push_max = 0, g_rf_nearempty = 0;

/* ---- refill : lecture PAR BLOCS, jamais le fichier entier ------ */
static void mp3_refill(void)
{
    ULONG rp, freeb, push;
    LONG  got;
    if (!fh || sc->mp3_eof) return;
    rp    = BE32(sc->mp3_read);
    freeb = ring_free(mwr, rp, MP3_RING_SIZE);
    push  = MP3_REFILL_SIZE;
    if (push > freeb) push = freeb;
    if (fsize > fpos && push > (fsize - fpos)) push = fsize - fpos;
    if (!push) return;
    /* INSTRUMENTATION DES REFILLS. On MESURE, on n'imprime rien
       pendant le jeu - seulement le resume a la sortie.
       Trois questions a trancher :
         le ring est-il encore bien rempli quand on refill ?
            si oui et que la video accroche -> 64 est trop gros
            si le ring frole zero -> refill declenche trop tard,
            il faudrait un seuil plus haut, PAS un refill plus petit
         combien de temps prend le Read ?
         combien de temps prend la copie vers la DDR ? */
    {   ULONG avail = ring_avail(mwr, rp, MP3_RING_SIZE);
        if (!g_rf_min || avail < g_rf_min) g_rf_min = avail;
        if (avail < 8192UL) g_rf_nearempty++;
    }
    {   struct EClockVal e0, e1;
        ULONG f = TimerBase ? ReadEClock(&e0) : 0UL;
        got = Read(fh, tmp, (LONG)push);
        if (f) ReadEClock(&e1);
        if (f) {
            ULONG us = (ULONG)((e1.ev_lo - e0.ev_lo) * 1000000UL / f);
            if (us > g_rf_read_max) g_rf_read_max = us;
        }
        if (got <= 0) { sc->mp3_eof = BE32(1); return; }
        if (f) ReadEClock(&e0);
        ring_push(mring, MP3_RING_SIZE, &mwr, tmp, (ULONG)got);
        if (f) ReadEClock(&e1);
        if (f) {
            ULONG us = (ULONG)((e1.ev_lo - e0.ev_lo) * 1000000UL / f);
            if (us > g_rf_push_max) g_rf_push_max = us;
        }
    }
    fpos += (ULONG)got;
    sc->mp3_write = BE32(mwr);
    sc->mp3_need_refill = BE32(0);
    g_st_refills++;
    g_st_bytes += (ULONG)got;
    if (fpos >= fsize) sc->mp3_eof = BE32(1);
}

static void stream_close(void)
{
    ahi_stop_all();
    if (sc) {
        /* Relever les compteurs AVANT de fermer. Ils sont CUMULES :
           stream_open remet le StreamControl a zero a chaque
           morceau, donc prendre la derniere valeur ne donnait que la
           DERNIERE piste.
           C'est ce qui a produit le "0 underrun" trompeur d'un run
           qui s'etait termine six secondes apres un changement de
           piste, contre 19 pour un run ou le dernier morceau avait
           tourne dix-neuf fois plus longtemps. */
        /* UNIQUEMENT si un stream a reellement tourne. stream_close
           est appele des le PREMIER stream_open, alors que le
           StreamControl n'a jamais ete ecrit : on additionnait donc
           de la memoire non initialisee, d'ou les 143 millions de
           trames et 715 millions d'underruns impossibles sur 201 s.
           Les valeurs sont aussi bornees : au-dela, c'est du bruit,
           pas une mesure. */
        if (g_stream_open) {
            ULONG f = BE32(sc->frames_decoded);
            ULONG u = BE32(sc->underrun_count);
            if (f < 10000000UL) g_st_frames += f;
            if (u < 10000000UL) g_st_under  += u;
        }
        g_stream_open = 0;
    }
    if (sc) {
        sc->mp3_eof = BE32(1);
        zz_wr(REG_CMD, OP_STREAM_CLOSE);
        /* CORRECTIF 4 : le Delay(2) est dans le player valide sur
           materiel, AVANT toute reutilisation du StreamControl ou
           des rings. Ne pas l'optimiser pour ce premier build. */
        Delay(2);
    }
    if (fh) { Close(fh); fh = 0; }
    fsize = fpos = mwr = prd = 0;
    sr = ch = chunk = 0;
    state = ST_IDLE;
}

/* Ouvre un morceau. Rend 0 sur echec : jamais fatal. */
static int stream_open(const char *path, int looping)
{
    ULONG pf, w, timeout;
    LONG  got;

    stream_close();
    fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!fh) { mp3_logs("MP3: %s introuvable", path); return 0; }
    Seek(fh, 0, OFFSET_END);
    fsize = (ULONG)Seek(fh, 0, OFFSET_BEGINNING);
    if (!fsize) { Close(fh); fh = 0; return 0; }
    fpos = 0; mwr = 0; prd = 0;
    loopcur = looping;

    memset((void *)sc, 0, sizeof(XACP_StreamControl));
    sc->mp3_base = BE32(XACP_MP3_OFFSET);
    sc->mp3_size = BE32(MP3_RING_SIZE);
    sc->pcm_base = BE32(XACP_PCM_OFFSET);
    sc->pcm_size = BE32(PCM_RING_SIZE);

    /* prefill : 75 % du ring, par blocs depuis le BPTR */
    pf = MP3_PREFILL_SIZE;
    if (pf > fsize) pf = fsize;
    w = 0;
    while (w < pf) {
        ULONG n = pf - w;
        if (n > MP3_PUSH_SIZE) n = MP3_PUSH_SIZE;
        got = Read(fh, tmp, (LONG)n);
        if (got <= 0) break;
        ring_push(mring, MP3_RING_SIZE, &mwr, tmp, (ULONG)got);
        w += (ULONG)got;
    }
    fpos = w;
    g_st_bytes += w;                 /* correctif 12 : compter le prefill */
    sc->mp3_write = BE32(mwr);
    if (fpos >= fsize) sc->mp3_eof = BE32(1);
    mp3_log("MP3: size=%lu prefill=%lu", fsize, w);

    CacheClearU();
    zz_wr(REG_CMD, OP_STREAM_OPEN);
    mp3_logs("MP3: OP_STREAM_OPEN%s", "");

    /* attente BORNEE du sample_rate */
    timeout = 0;
    for (;;) {
        CacheClearU();
        sr = BE32(sc->sample_rate);
        ch = BE32(sc->channels);
        if (sr && (ch == 1 || ch == 2)) break;
        if (++timeout > 250) {            /* environ 5 s */
            mp3_logs("MP3: pas de sample_rate, backend en erreur%s", "");
            zz_wr(REG_CMD, OP_STREAM_CLOSE);
            Delay(2);          /* manquait sur CE chemin d'erreur */
            Close(fh); fh = 0;
            state = ST_ERROR;
            return 0;
        }
        Delay(1);
    }
    chunk = (sr / 50UL) * ch * 2UL * MULTIPLIER;
    if (chunk > AHI_BUFSIZE) chunk = AHI_BUFSIZE;
    mp3_log("MP3: %lu Hz %lu canaux", sr, ch);
    mp3_log("MP3: chunk=%lu", chunk, 0);

    if (!ahi_setup()) { mp3_logs("MP3: AHI indisponible%s", "");
                        stream_close(); return 0; }
    acur = 0; anext = 1;
    state = ST_PLAYING;
    g_stream_open = 1;
    g_st_tracks++;
    return 1;
}

/* Un tour de service audio. Peut bloquer sur WaitIO : c'est le role
   de ce processus, le launcher n'est pas concerne. */
static void mp3_tick(void)
{
    ULONG pcm_w, avail, timeout = 0;
    UBYTE *b;

    if (state != ST_PLAYING || !chunk) return;

    CacheClearU();
    if (BE32(sc->mp3_need_refill)) mp3_refill();

    pcm_w = BE32(sc->pcm_write);
    avail = ring_avail(pcm_w, prd, PCM_RING_SIZE);
    while (avail < chunk) {
        if (BE32(sc->status) == STREAM_DECODE_DONE) break;
        Delay(1);
        CacheClearU();
        if (BE32(sc->mp3_need_refill)) mp3_refill();
        pcm_w = BE32(sc->pcm_write);
        avail = ring_avail(pcm_w, prd, PCM_RING_SIZE);
        if (++timeout > 200) break;       /* environ 4 s : ARM muet */
    }

    {   /* DERNIER CHUNK PARTIEL, comme le player de reference.
           Le code envoyait UNIQUEMENT des chunks pleins : a DONE
           avec par exemple 10 000 octets restants pour un chunk de
           28 224, ces octets n'etaient JAMAIS joues. Soit jusqu'a
           160 ms de fin jetees - et a CHAQUE boucle, donc un trou
           perceptible a chaque tour. */
        ULONG use = chunk;
        int   done = (BE32(sc->status) == STREAM_DECODE_DONE);
        if (done && avail < chunk) use = avail & ~3UL;
        if (use) {
            /* ORDRE CRITIQUE : remplir NEXT et l'ENVOYER avant
               WaitIO. */
            b = (anext == 0) ? buf0 : buf1;
            ring_copy_out(pring, PCM_RING_SIZE, prd, b, use);
            prd = (prd + use) % PCM_RING_SIZE;
            sc->pcm_read = BE32(prd);
            send_ahi_chunk(anext, b, use);
            if (act[acur]) { WaitIO((struct IORequest *)req[acur]);
                             act[acur] = FALSE; }
            { int t = acur; acur = anext; anext = t; }
            return;
        }
        /* use == 0 : plus rien d'utile a jouer. On attend la fin du
           dernier envoi avant de conclure. */
        if (done && act[acur]) {
            WaitIO((struct IORequest *)req[acur]);
            act[acur] = FALSE;
        }
    }

    /* plus de PCM et le decodeur a fini : vraie fin de morceau */
    if (BE32(sc->status) == STREAM_DECODE_DONE) {
        if (loopcur) {
            /* on relit depuis le debut du MEME fichier */
            ahi_stop_all();
            /* Relever les compteurs AVANT le reset du rebouclage :
               sans cela, un morceau qui boucle perdrait ses trames
               et ses underruns a chaque tour. */
            {   ULONG f = BE32(sc->frames_decoded);
                ULONG u = BE32(sc->underrun_count);
                if (f < 10000000UL) g_st_frames += f;
                if (u < 10000000UL) g_st_under  += u;
            }
            sc->mp3_eof = BE32(1);
            zz_wr(REG_CMD, OP_STREAM_CLOSE);
            Delay(2);                      /* correctif 4 */
            Seek(fh, 0, OFFSET_BEGINNING);
            fpos = 0; mwr = 0; prd = 0;
            memset((void *)sc, 0, sizeof(XACP_StreamControl));
            sc->mp3_base = BE32(XACP_MP3_OFFSET);
            sc->mp3_size = BE32(MP3_RING_SIZE);
            sc->pcm_base = BE32(XACP_PCM_OFFSET);
            sc->pcm_size = BE32(PCM_RING_SIZE);
            {   ULONG pf = MP3_PREFILL_SIZE, w = 0;
                LONG got;
                if (pf > fsize) pf = fsize;
                while (w < pf) {
                    ULONG n = pf - w;
                    if (n > MP3_PUSH_SIZE) n = MP3_PUSH_SIZE;
                    got = Read(fh, tmp, (LONG)n);
                    if (got <= 0) break;
                    ring_push(mring, MP3_RING_SIZE, &mwr, tmp, (ULONG)got);
                    w += (ULONG)got;
                }
                fpos = w;
                /* Sans cela, compressed bytes sous-estime les
                   donnees reellement envoyees quand une piste
                   boucle : seul le prefill INITIAL etait compte. */
                g_st_bytes += w;
            }
            sc->mp3_write = BE32(mwr);
            /* CORRECTIF 5 : un MP3 dont la taille tient entierement
               dans le prefill doit signaler sa fin des le second
               passage. stream_open le fait, ce chemin l'oubliait. */
            if (fpos >= fsize) sc->mp3_eof = BE32(1);
            CacheClearU();
            zz_wr(REG_CMD, OP_STREAM_OPEN);
            acur = 0; anext = 1;
        } else if (nextpath[0]) {
            /* Q3 : l'intro est finie, on enchaine la boucle. La copie
               locale est necessaire : stream_open ne doit pas lire un
               chemin qu'on vient d'effacer. */
            char n[192];
            strcpy(n, nextpath);
            nextpath[0] = 0;
            mp3_logs("MP3: boucle=%s", n);
            if (!stream_open(n, 1)) state = ST_ERROR;
        } else {
            stream_close();
        }
    }
}

/* ---- corps du processus ---------------------------------------- */
static void mp3_proc_body(void)
{
    struct MsgPort  *port;
    struct ZZMP3Msg *m;
    int quit = 0;

    port = CreateMsgPort();
    if (!port) { g_proc_state = PROC_FAILED; g_proc_state = PROC_STOPPED;
                 return; }
    g_srv_port = port;

    sc    = (XACP_StreamControl *)(g_fb + XACP_STREAM_OFFSET);
    mring = (UBYTE *)(g_fb + XACP_MP3_OFFSET);
    pring = (UBYTE *)(g_fb + XACP_PCM_OFFSET);

    buf0 = (UBYTE *)AllocMem(AHI_BUFSIZE, MEMF_PUBLIC | MEMF_CLEAR);
    buf1 = (UBYTE *)AllocMem(AHI_BUFSIZE, MEMF_PUBLIC | MEMF_CLEAR);
    tmp  = (UBYTE *)AllocMem(MP3_PUSH_SIZE, MEMF_PUBLIC);
    if (!buf0 || !buf1 || !tmp) {
        /* echec d'initialisation : on publie FAILED, on nettoie, et
           on publie STOPPED avant de disparaitre. */
        g_proc_state = PROC_FAILED;
        quit = 1;
    } else {
        /* RUNNING seulement quand le port existe ET que les
           allocations locales ont reussi. */
        g_proc_state = PROC_RUNNING;
    }

    while (!quit) {
        /* Traiter les commandes en attente, sans bloquer si on joue. */
        while ((m = (struct ZZMP3Msg *)GetMsg(port)) != NULL) {
            switch (m->cmd) {
            case ZZMP3_PLAY:
                mp3_log("MP3: track=%lu loop=%lu", (ULONG)m->track, (ULONG)m->looping);
                mp3_logs("MP3: path=%s", m->path);
                g_st_lasttrack = (ULONG)m->track;
                strcpy(nextpath, m->next);                 /* Q3 */
                if (!stream_open(m->path, m->looping)) { state = ST_ERROR;
                                                         nextpath[0] = 0; }
                break;
            case ZZMP3_STOP:
                nextpath[0] = 0;                           /* Q3 */
                stream_close();
                break;
            case ZZMP3_VOLUME:                             /* Q3 : 0..256 */
                g_volume = (m->track <= 0) ? 0UL
                         : (m->track >= 256) ? 0x10000UL
                         : ((ULONG)m->track << 8);
                break;
            case ZZMP3_PAUSE:
                if (state == ST_PLAYING) { ahi_stop_all(); state = ST_PAUSED; }
                break;
            case ZZMP3_RESUME:
                if (state == ST_PAUSED && chunk) {
                    UBYTE *b = (acur == 0) ? buf0 : buf1;
                    state = ST_PLAYING;
                    send_ahi_chunk(acur, b, chunk);
                }
                break;
            case ZZMP3_SHUTDOWN:
                nextpath[0] = 0;                           /* Q3 */
                stream_close();
                ahi_teardown();
                state = ST_STOPPED;
                g_st_clean = 1;
                quit = 1;
                break;
            }
            ReplyMsg((struct Message *)m);
            if (quit) break;
        }
        if (quit) break;

        if (state == ST_PLAYING) mp3_tick();
        else                     Delay(2);      /* repos, 40 ms */
    }

    stream_close();
    ahi_teardown();
    if (buf0) FreeMem(buf0, AHI_BUFSIZE);
    if (buf1) FreeMem(buf1, AHI_BUFSIZE);
    if (tmp)  FreeMem(tmp,  MP3_PUSH_SIZE);
    /* vider la file avant de disparaitre */
    while ((m = (struct ZZMP3Msg *)GetMsg(port)) != NULL)
        ReplyMsg((struct Message *)m);
    DeleteMsgPort(port);
    g_srv_port = NULL;
    g_proc_state = PROC_STOPPED;
}

/* ================================================================
 * Interface launcher. Ne bloque JAMAIS, sauf SHUTDOWN.
 * ================================================================ */

int zzq_mp3_start(volatile UBYTE *board, volatile UBYTE *fb, ULONG ahi_unit)
{
    int i;
    g_board = board;
    g_fb    = fb;
    g_ahi_unit = ahi_unit;                                 /* Q3 */
    g_reply = CreateMsgPort();
    if (!g_reply) return 0;
    g_proc_state = PROC_STARTING;
    g_proc = CreateNewProcTags(NP_Entry,     (ULONG)mp3_proc_body,
                               NP_Name,      (ULONG)"ZZQuake MP3",
                               NP_StackSize, 16384,
                               NP_Priority,  1,
                               TAG_DONE);
    if (!g_proc) {
        /* la creation elle-meme a echoue : aucun child n'existe. */
        g_proc_state = PROC_STOPPED;
        DeleteMsgPort(g_reply); g_reply = NULL;
        return 0;
    }
    /* Attendre un etat FINAL publie par le child, jamais la simple
       absence de port. Timeout borne a environ 5 s. */
    for (i = 0; i < 250; i++) {
        if (g_proc_state == PROC_RUNNING ||
            g_proc_state == PROC_FAILED  ||
            g_proc_state == PROC_STOPPED) break;
        Delay(1);
    }
    if (g_proc_state == PROC_RUNNING) { g_running = 1; return 1; }
    if (g_proc_state == PROC_STOPPED) {
        /* le child a echoue et s'est proprement retire */
        g_running = 0;
        if (g_reply) { DeleteMsgPort(g_reply); g_reply = NULL; }
        return 0;
    }
    /* Etat inconnu ou FAILED sans STOPPED : le child peut encore
       vivre. On CONSERVE le reply port, on considere le backend
       comme potentiellement vivant, et le POSTCLEAN sera interdit. */
    printf("MP3: STARTUP TIMEOUT - PROCESS STATE UNKNOWN\n");
    printf("MP3: POSTCLEAN SKIPPED\n");
    g_running = 1;          /* pour que shutdown soit tente au quit */
    g_startup_unsafe = 1;
    return 0;
}

void zzq_mp3_cmd(int cmd, int track, int looping, const char *path,
                 const char *next)
{
    struct ZZMP3Msg *m;
    if (!g_running || !g_srv_port) return;
    m = (struct ZZMP3Msg *)AllocMem(sizeof(struct ZZMP3Msg),
                                    MEMF_PUBLIC | MEMF_CLEAR);
    if (!m) return;
    m->msg.mn_Node.ln_Type = NT_MESSAGE;
    m->msg.mn_Length       = sizeof(struct ZZMP3Msg);
    m->msg.mn_ReplyPort    = g_reply;
    m->cmd = cmd; m->track = track; m->looping = looping;
    if (path) { strncpy(m->path, path, sizeof(m->path) - 1);
                m->path[sizeof(m->path) - 1] = 0; }
    if (next) { strncpy(m->next, next, sizeof(m->next) - 1);   /* Q3 */
                m->next[sizeof(m->next) - 1] = 0; }
    PutMsg(g_srv_port, (struct Message *)m);
    /* On ne consomme les reponses que pour liberer la memoire : le
       launcher n'attend PAS, sauf au shutdown. */
    while ((m = (struct ZZMP3Msg *)GetMsg(g_reply)) != NULL)
        FreeMem(m, sizeof(struct ZZMP3Msg));
}

int zzq_mp3_shutdown(void)
{
    int i;
    struct ZZMP3Msg *m;
    if (!g_running) return 1;
    zzq_mp3_cmd(ZZMP3_SHUTDOWN, 0, 0, NULL, NULL);
    /* CORRECTIF 8 : le timeout parent doit etre PLUS LONG que le
       pire wait interne - sample_rate 5 s, PCM 4 s - donc 12 s. */
    for (i = 0; i < 600 && g_srv_port; i++) Delay(1);
    if (g_srv_port) {
        /* CORRECTIF 7 : le process vit encore. On NE detruit PAS le
           port de reponse, sinon il ferait ReplyMsg vers une zone
           liberee. Et on ne pretend pas que le backend est arrete. */
        printf("MP3: SHUTDOWN TIMEOUT - POSTCLEAN SKIPPED\n");
        return 0;
    }
    g_running = 0;
    if (g_reply) {
        while ((m = (struct ZZMP3Msg *)GetMsg(g_reply)) != NULL)
            FreeMem(m, sizeof(struct ZZMP3Msg));
        DeleteMsgPort(g_reply);
        g_reply = NULL;
    }
    printf("MP3: process STOPPED / ACK\n");
    return 1;
}

/* 1 si le backend est dans un etat sur pour un POSTCLEAN. */
int zzq_mp3_safe(void)
{
    if (g_startup_unsafe) return 0;
    return (g_proc_state == PROC_STOPPED) ? 1 : 0;
}

void zzq_mp3_summary(FILE *f)
{
    if (!f || (!g_st_tracks && !g_st_chunks)) return;
    fprintf(f, "[B3 MP3] SUMMARY\n");
    fprintf(f, "  tracks started    : %lu\n", g_st_tracks);
    fprintf(f, "  refills           : %lu\n", g_st_refills);
    fprintf(f, "  compressed bytes  : %lu\n", g_st_bytes);
    fprintf(f, "  frames decoded    : %lu\n", g_st_frames);
    fprintf(f, "  ARM underruns     : %lu\n", g_st_under);
    fprintf(f, "  AHI chunks        : %lu\n", g_st_chunks);
    fprintf(f, "  last track        : %lu\n", g_st_lasttrack);
    fprintf(f, "  clean shutdown    : %s\n", g_st_clean ? "yes" : "no");
    fprintf(f, "  REFILL de %lu Kio :\n", (ULONG)(MP3_REFILL_SIZE / 1024UL));
    fprintf(f, "    ring restant MIN  : %lu octets sur %lu\n",
           g_rf_min, (ULONG)MP3_RING_SIZE);
    fprintf(f, "    ring presque vide : %lu fois  (sous 8 Kio)\n",
           g_rf_nearempty);
    fprintf(f, "    Read max          : %lu us\n", g_rf_read_max);
    fprintf(f, "    ring_push max     : %lu us\n", g_rf_push_max);
    fprintf(f, "    MIN eleve + push long -> refill trop GROS, essayer 32\n");
    fprintf(f, "    MIN bas               -> refill trop TARD, 32 empirerait\n");
}
