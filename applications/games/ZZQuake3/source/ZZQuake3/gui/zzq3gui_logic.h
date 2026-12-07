/*
 * zzq3gui_logic.h - ZZQuake3GUI: the settings, the rules between them,
 * the ToolTypes and the command line of the launcher.
 *
 * No AmigaOS call in here: the window (ZZQuake3GUI.c) gives a function
 * that measures a file, everything else is plain C. That is what lets
 * this part be compiled and run outside the Amiga (gui/zzq3gui_test.py).
 *
 * ASCII only.
 */
#ifndef ZZQ3GUI_LOGIC_H
#define ZZQ3GUI_LOGIC_H

/* screen size (always full screen) */
#define ZQ_640      0
#define ZQ_800      1           /* its own blob: zzq3_800.bin */
#define ZQ_320      2
#define ZQ_NRES     3
/* graphics profile */
#define ZQ_FAST     0
#define ZQ_NORMAL   1
#define ZQ_QUALITY  2
#define ZQ_NPROF    3
/* sound effects */
#define ZQ_AHI      0
#define ZQ_PAULA    1
#define ZQ_NOSOUND  2
#define ZQ_NSOUND   3
/* music */
#define ZQ_MMP3     0           /* MP3 files, decoded by Core0 (XACP) */
#define ZQ_MMHI     1           /* MP3 files, played by an MHI driver */
#define ZQ_MNONE    2
#define ZQ_NMUSIC   3
/* not offered: the WAV tracks of the paks (MUSIC=WAV) cost frames, and the
   launcher's WINDOW mode */
/* what Play starts */
#define ZQ_GAME     0
#define ZQ_DEMO     1           /* demo four, music and sound */
#define ZQ_TIMEDEMO 2           /* benchmark, silent, exits by itself */
#define ZQ_NSTART   3
/* FPS cap: whole numbers of 60 Hz refreshes per frame */
#define ZQ_CAPNONE  0           /* com_maxfps 85, the engine default */
#define ZQ_CAP30    1
#define ZQ_CAP20    2
#define ZQ_NCAP     3

/* what zq_check() says about a set of settings */
#define ZQ_OK       0           /* ready */
#define ZQ_WARN     1           /* can be launched, but look at the message */
#define ZQ_BLOCK    2           /* cannot be launched: the message says why */

/* what the file probe returns besides a size */
#define ZQ_ABSENT   (-1L)
#define ZQ_DRAWER   (-2L)

/* not in a name: '"' and '*' (quotes and their escape), '$' and '`'
   (variables and commands of the Shell) */
#define ZQ_BADCHARS "\"*$`"
#define ZQ_PATHLEN  256
#define ZQ_BLOB     "zzq3.bin"
#define ZQ_BLOB800  "zzq3_800.bin"

struct zq_cfg {
    int  res, profile, sound, music, showfps, fpscap, start;
    long ahiunit;
    char mhidrv[128];
};

/* size of a file in bytes, ZQ_ABSENT or ZQ_DRAWER */
typedef long (*zq_size_fn)(void *ctx, const char *path);
struct zq_fs { zq_size_fn size; void *ctx; };

void zq_defaults(struct zq_cfg *c);
void zq_fix(struct zq_cfg *c);        /* brings every value back inside the rules */

/* which gadgets mean something with these settings (0: ghosted) */
int  zq_sound_used(const struct zq_cfg *c);    /* not in TIMEDEMO */
int  zq_music_used(const struct zq_cfg *c);    /* needs a sound output */
int  zq_mhi_used(const struct zq_cfg *c);
int  zq_cap_used(const struct zq_cfg *c);      /* not in TIMEDEMO */
int  zq_ahiunit_used(const struct zq_cfg *c);  /* AHI for the effects or the MP3 music */

/* A path or name joined to a drawer */
int  zq_join(const char *dir, const char *name, char *out, int osz);

/* ToolTypes (what Play starts is not kept: a session always opens on Game) */
int  zq_tt_count(void);
const char *zq_tt_key(int i);
int  zq_tt_is_ours(const char *tooltype);
int  zq_tt_set(struct zq_cfg *c, const char *key, const char *value);
int  zq_tt_format(const struct zq_cfg *c, int i, char *out, int osz);

/* the launcher: "ZZQuake3" in the drawer (fs probe),
   never the program named zq_self (the GUI itself, if renamed) */
extern const char *zq_self;
const char *zq_launcher(const struct zq_fs *fs);

int  zq_check(const struct zq_cfg *c, const struct zq_fs *fs, char *msg, int msz);
/* the launcher's arguments, after its full path; 0 if it does not fit */
int  zq_cmdline(const struct zq_cfg *c, const char *launcher_abs, char *out, int osz);
/* from the output of the launcher, the lines worth showing */
int  zq_details(const char *log, long len, char *out, int osz);

#endif
