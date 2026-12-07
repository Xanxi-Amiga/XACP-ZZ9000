/*
 * zzq3gui_logic.c - ZZQuake3GUI: settings, rules, ToolTypes, command
 * line. Plain C, no AmigaOS call (see zzq3gui_logic.h).
 *
 * The rules come from what the launcher does (ZZQuake3 B3e):
 *   - no sound output, no music either (the launcher keeps the music
 *     off when no sound output opens);
 *   - MP3 music decoded by Core0 plays through AHI, on the AHI unit of
 *     AHIUNIT=, even when the effects go to Paula;
 *   - an MHI driver is looked for in LIBS:MHI/ by its name, or taken
 *     at the path given (a name with ':' or '/');
 *   - TIMEDEMO is the benchmark: silent, no config, exits by itself;
 *   - bots are on by default in the launcher and the game code runs in
 *     the interpreter (both stay options of the Shell, not of the window);
 *   - SHOWFPS / NOSHOWFPS always given: the window decides cg_drawfps,
 *     not a value saved by an earlier console command;
 *   - FPS cap 30 or 20 (2 or 3 refreshes of a 60 Hz screen per frame):
 *     MAXFPS=n; none: the launcher sets com_maxfps 85; not in TIMEDEMO
 *     (the engine ignores it there);
 *   - the launcher reads baseq3/ and its blob from its current drawer
 *     (zzq3.bin, or zzq3_800.bin for 800 x 600): the GUI runs it
 *     from its own drawer;
 *   - always full screen; the WAV music of the paks is not offered (it
 *     costs frames).
 *
 * ASCII only.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "zzq3gui_logic.h"

/* ---- small helpers --------------------------------------------------- */

static int zq_up(int ch) { return (ch >= 'a' && ch <= 'z') ? ch - 32 : ch; }

static int zq_ieq(const char *a, const char *b)
{
    while (*a && *b) {
        if (zq_up((unsigned char)*a) != zq_up((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

static void zq_copy(char *dst, const char *src, int dsz)
{
    if (dsz <= 0) return;
    strncpy(dst, src, (size_t)dsz - 1);
    dst[dsz - 1] = 0;
}

/* the end of a long name, so that a message fits the status line */
static const char *zq_tail(const char *p, int keep)
{
    int n = (int)strlen(p);
    return n > keep ? p + n - keep : p;
}

/* ---- defaults and rules ---------------------------------------------- */

void zq_defaults(struct zq_cfg *c)
{
    memset(c, 0, sizeof(*c));
    c->res     = ZQ_640;
    c->profile = ZQ_NORMAL;
    c->sound   = ZQ_AHI;
    c->music   = ZQ_MMP3;
    c->showfps = 0;
    c->fpscap  = ZQ_CAPNONE;
    c->start   = ZQ_GAME;
    c->ahiunit = 0;
    c->mhidrv[0] = 0;
}

void zq_fix(struct zq_cfg *c)
{
    if (c->res < 0 || c->res >= ZQ_NRES)            c->res = ZQ_640;
    if (c->profile < 0 || c->profile >= ZQ_NPROF)  c->profile = ZQ_NORMAL;
    if (c->sound < 0 || c->sound >= ZQ_NSOUND)     c->sound = ZQ_AHI;
    if (c->music < 0 || c->music >= ZQ_NMUSIC)     c->music = ZQ_MMP3;
    if (c->start < 0 || c->start >= ZQ_NSTART)     c->start = ZQ_GAME;
    if (c->ahiunit < 0) c->ahiunit = 0;
    if (c->ahiunit > 3) c->ahiunit = 3;
    c->showfps = c->showfps ? 1 : 0;
    if (c->fpscap < 0 || c->fpscap >= ZQ_NCAP)    c->fpscap = ZQ_CAPNONE;
}

int zq_sound_used(const struct zq_cfg *c) { return c->start != ZQ_TIMEDEMO; }
int zq_music_used(const struct zq_cfg *c) { return zq_sound_used(c) && c->sound != ZQ_NOSOUND; }
int zq_mhi_used(const struct zq_cfg *c)   { return zq_music_used(c) && c->music == ZQ_MMHI; }
int zq_cap_used(const struct zq_cfg *c)     { return c->start != ZQ_TIMEDEMO; }
int zq_ahiunit_used(const struct zq_cfg *c)
{
    return zq_sound_used(c) && (c->sound == ZQ_AHI || (zq_music_used(c) && c->music == ZQ_MMP3));
}

/* ---- paths ----------------------------------------------------------- */

int zq_join(const char *dir, const char *name, char *out, int osz)
{
    int n = (int)strlen(dir);
    int need = n + 1 + (int)strlen(name) + 1;
    if (need > osz) return 0;
    strcpy(out, dir);
    if (n && dir[n - 1] != '/' && dir[n - 1] != ':') strcat(out, "/");
    strcat(out, name);
    return 1;
}

/* ---- ToolTypes --------------------------------------------------------- */

static const char *const zq_keys[] = {
    "RESOLUTION", "GRAPHICS", "SOUND", "AHIUNIT", "MUSIC", "MHIDRIVER",
    "SHOWFPS", "FPSCAP", NULL
};
/* keys of earlier versions of the window: removed from the icon when it is saved */
static const char *const zq_old_keys[] = { "DISPLAY", "BOTS", "GAMEJIT", NULL };

int zq_tt_count(void)
{
    int n = 0;
    while (zq_keys[n]) n++;
    return n;
}

const char *zq_tt_key(int i)
{
    return (i >= 0 && i < zq_tt_count()) ? zq_keys[i] : NULL;
}

int zq_tt_is_ours(const char *tt)
{
    char key[32];
    int  i, n = 0;
    while (tt[n] && tt[n] != '=' && n < (int)sizeof(key) - 1) { key[n] = tt[n]; n++; }
    key[n] = 0;
    for (i = 0; zq_keys[i]; i++)
        if (zq_ieq(key, zq_keys[i])) return 1;
    for (i = 0; zq_old_keys[i]; i++)
        if (zq_ieq(key, zq_old_keys[i])) return 1;
    return 0;
}

static const char *const zq_res_tt[]   = { "640", "800", "320" };
static const char *const zq_prof_tt[]  = { "FAST", "NORMAL", "QUALITY" };
static const char *const zq_sound_tt[] = { "AHI", "PAULA", "NONE" };
static const char *const zq_mus_tt[]   = { "MP3", "MHI", "NONE" };
static const char *const zq_cap_tt[]   = { "NONE", "30", "20" };

static int zq_pick(const char *v, const char *const *names, int n, int *out)
{
    int i;
    for (i = 0; i < n; i++)
        if (zq_ieq(v, names[i])) { *out = i; return 1; }
    return 0;
}

static int zq_yes(const char *v)
{
    return !(zq_ieq(v, "NO") || zq_ieq(v, "OFF") || zq_ieq(v, "0"));
}

int zq_tt_set(struct zq_cfg *c, const char *key, const char *v)
{
    if (zq_ieq(key, "RESOLUTION"))     zq_pick(v, zq_res_tt, ZQ_NRES, &c->res);
    else if (zq_ieq(key, "GRAPHICS"))  zq_pick(v, zq_prof_tt, ZQ_NPROF, &c->profile);
    else if (zq_ieq(key, "SOUND"))     zq_pick(v, zq_sound_tt, ZQ_NSOUND, &c->sound);
    else if (zq_ieq(key, "AHIUNIT"))   c->ahiunit = atol(v);
    else if (zq_ieq(key, "MUSIC"))     zq_pick(v, zq_mus_tt, ZQ_NMUSIC, &c->music);
    else if (zq_ieq(key, "MHIDRIVER")) zq_copy(c->mhidrv, v, sizeof(c->mhidrv));
    else if (zq_ieq(key, "SHOWFPS"))   c->showfps = zq_yes(v);
    else if (zq_ieq(key, "FPSCAP"))    zq_pick(v, zq_cap_tt, ZQ_NCAP, &c->fpscap);
    else return 0;
    return 1;
}

int zq_tt_format(const struct zq_cfg *c, int i, char *out, int osz)
{
    const char *k = zq_tt_key(i);
    char v[ZQ_PATHLEN];
    int  need;
    if (!k) return 0;
    v[0] = 0;
    switch (i) {
    case 0:  strcpy(v, zq_res_tt[c->res]); break;
    case 1:  strcpy(v, zq_prof_tt[c->profile]); break;
    case 2:  strcpy(v, zq_sound_tt[c->sound]); break;
    case 3:  sprintf(v, "%ld", c->ahiunit); break;
    case 4:  strcpy(v, zq_mus_tt[c->music]); break;
    case 5:  zq_copy(v, c->mhidrv, sizeof(v)); break;
    case 6:  strcpy(v, c->showfps ? "YES" : "NO"); break;
    default: strcpy(v, zq_cap_tt[c->fpscap]); break;
    }
    need = (int)strlen(k) + 1 + (int)strlen(v) + 1;
    if (need > osz) return 0;
    sprintf(out, "%s=%s", k, v);
    return 1;
}

/* ---- the launcher in the drawer --------------------------------------- */

const char *zq_self = NULL;

const char *zq_launcher(const struct zq_fs *fs)
{
    static const char *const names[] = { "ZZQuake3", NULL };
    char p[40];
    int  i;
    for (i = 0; names[i]; i++) {
        if (zq_self && zq_ieq(zq_self, names[i])) continue;
        sprintf(p, "PROGDIR:%s", names[i]);
        if (fs->size(fs->ctx, p) > 0) return names[i];
    }
    return NULL;
}

/* ---- check ------------------------------------------------------------- */

static const char *const zq_res_name[]   = { "640x480", "800x600", "320x240" };
static const char *const zq_prof_name[]  = { "Fast", "Normal", "Quality" };
static const char *const zq_sound_name[] = { "AHI", "Paula", "no sound" };
static const char *const zq_mus_name[]   = { "MP3 (XACP)", "MP3 (MHI)", "no music" };

#define ZQ_FAIL(...) do { snprintf(msg, (size_t)msz, __VA_ARGS__); return ZQ_BLOCK; } while (0)

int zq_check(const struct zq_cfg *c, const struct zq_fs *fs, char *msg, int msz)
{
    char path[ZQ_PATHLEN + 16], what[64];
    long sz;
    int  p, warn = 0;
    char wmsg[96];

    wmsg[0] = 0;
    if (!zq_launcher(fs))
        ZQ_FAIL("Launcher ZZQuake3 not found in this drawer");
    if (fs->size(fs->ctx, c->res == ZQ_800 ? "PROGDIR:" ZQ_BLOB800 : "PROGDIR:" ZQ_BLOB) <= 0)
        ZQ_FAIL("Missing %s in this drawer", c->res == ZQ_800 ? ZQ_BLOB800 : ZQ_BLOB);
    sz = fs->size(fs->ctx, "PROGDIR:baseq3/pak0.pk3");
    if (sz <= 0)
        ZQ_FAIL("No baseq3/pak0.pk3: copy the game data here");
    /* pak1..pak8: the 1.32 point release (the menus and game code of
       pak8 are the ones the port is tested with) */
    for (p = 8; p >= 1 && !warn; p--) {
        /* a long and a long conversion: with -lamiga the sprintf linked
           may be the amiga.lib one (RawDoFmt), where a plain d conversion
           reads a 16-bit word */
        sprintf(path, "PROGDIR:baseq3/pak%ld.pk3", (long)p);
        if (fs->size(fs->ctx, path) <= 0) {
            warn = 1;
            snprintf(wmsg, sizeof(wmsg), "Warning: baseq3/pak%ld.pk3 missing (1.32 point release)", (long)p);
        }
    }

    if (zq_mhi_used(c)) {
        if (!c->mhidrv[0])
            ZQ_FAIL("MP3 (MHI): choose the MHI driver");
        if (strpbrk(c->mhidrv, ZQ_BADCHARS))
            ZQ_FAIL("MHI driver: no \" * $ ` allowed");
        /* as the launcher: a bare name is looked for in LIBS:MHI/, a
           name with ':' or '/' is a path */
        if (strchr(c->mhidrv, ':') || strchr(c->mhidrv, '/')) {
            if ((int)strlen(c->mhidrv) > 159 || fs->size(fs->ctx, c->mhidrv) < 0)
                ZQ_FAIL("MHI driver not found: %s", zq_tail(c->mhidrv, 28));
        } else if (!zq_join("LIBS:MHI", c->mhidrv, path, sizeof(path)) || fs->size(fs->ctx, path) < 0)
            ZQ_FAIL("MHI driver not found: LIBS:MHI/%s", zq_tail(c->mhidrv, 22));
    }
    if (zq_music_used(c) && (c->music == ZQ_MMP3 || c->music == ZQ_MMHI) && !warn
        && fs->size(fs->ctx, "PROGDIR:baseq3/music") != ZQ_DRAWER) {
        warn = 1;
        snprintf(wmsg, sizeof(wmsg), "Warning: no baseq3/music drawer, no MP3 music");
    }

    if (warn) {
        snprintf(msg, (size_t)msz, "%s", wmsg);
        return ZQ_WARN;
    }
    /* the status line holds 53 characters of topaz 8 */
    if (c->start == ZQ_TIMEDEMO)
        snprintf(what, sizeof(what), "timedemo (silent)");
    else if (!zq_music_used(c))
        snprintf(what, sizeof(what), "%s", zq_sound_name[c->sound]);
    else
        snprintf(what, sizeof(what), "%s, %s", zq_sound_name[c->sound], zq_mus_name[c->music]);
    snprintf(msg, (size_t)msz, "Ready: %s, %s, %s", zq_res_name[c->res], zq_prof_name[c->profile], what);
    return ZQ_OK;
}

#undef ZQ_FAIL

/* ---- command line ------------------------------------------------------ */

static int zq_add(char *out, int osz, const char *s)
{
    if ((int)(strlen(out) + strlen(s)) + 1 > osz) return 0;
    strcat(out, s);
    return 1;
}

int zq_cmdline(const struct zq_cfg *c, const char *launcher_abs, char *out, int osz)
{
    char a[ZQ_PATHLEN + 32];
    int ok = 1;

    if (osz < 1) return 0;
    if ((int)strlen(launcher_abs) > ZQ_PATHLEN || strpbrk(launcher_abs, ZQ_BADCHARS)) return 0;
    if (strpbrk(c->mhidrv, ZQ_BADCHARS)) return 0;
    out[0] = 0;
    sprintf(a, "\"%s\"", launcher_abs);                   ok &= zq_add(out, osz, a);
    ok &= zq_add(out, osz, c->res == ZQ_320 ? " 320" : c->res == ZQ_800 ? " 800" : " 640");
    ok &= zq_add(out, osz, c->profile == ZQ_FAST ? " FAST" : c->profile == ZQ_QUALITY ? " QUALITY" : " NORMAL");

    if (c->start == ZQ_TIMEDEMO) {
        ok &= zq_add(out, osz, " NOSOUND MUSIC=NONE TIMEDEMO");
        ok &= zq_add(out, osz, c->showfps ? " SHOWFPS" : " NOSHOWFPS");
        return ok;
    }
    if (c->sound == ZQ_NOSOUND) {
        ok &= zq_add(out, osz, " NOSOUND MUSIC=NONE");
    } else {
        ok &= zq_add(out, osz, c->sound == ZQ_PAULA ? " PAULA" : " AHI");
        if (zq_ahiunit_used(c)) {
            sprintf(a, " AHIUNIT=%ld", c->ahiunit);
            ok &= zq_add(out, osz, a);
        }
        switch (c->music) {
        case ZQ_MMP3:
            ok &= zq_add(out, osz, " MUSIC=MP3");
            break;
        case ZQ_MMHI:
            sprintf(a, " MUSIC=MHI \"MHIDRIVER=%s\"", c->mhidrv);
            ok &= zq_add(out, osz, a);
            break;
        default:
            ok &= zq_add(out, osz, " MUSIC=NONE");
            break;
        }
    }
    if (c->start == ZQ_DEMO) ok &= zq_add(out, osz, " DEMO");
    ok &= zq_add(out, osz, c->showfps ? " SHOWFPS" : " NOSHOWFPS");
    if (c->fpscap == ZQ_CAP30) ok &= zq_add(out, osz, " MAXFPS=30");
    if (c->fpscap == ZQ_CAP20) ok &= zq_add(out, osz, " MAXFPS=20");
    return ok;
}

/* ---- failure report ----------------------------------------------------- */

/* The last 10 lines of the launcher output that are not empty (its
   messages are short: the name of its log, then what stopped it), each
   cut at 72 characters. */
int zq_details(const char *log, long len, char *out, int osz)
{
    long p, e;
    int  n = 0, first, idx, used = 0;

    if (osz < 1) return 0;
    out[0] = 0;
    for (p = 0; p < len; p = e + 1) {
        for (e = p; e < len && log[e] != '\n'; e++) ;
        if (e - p > 1 || (e - p == 1 && log[p] != '\r')) n++;
    }
    first = n > 10 ? n - 10 : 0;
    idx = 0;
    for (p = 0; p < len; p = e + 1) {
        long k;
        for (e = p; e < len && log[e] != '\n'; e++) ;
        if (!(e - p > 1 || (e - p == 1 && log[p] != '\r'))) continue;
        if (idx >= first) {
            k = e - p;
            if (k > 0 && log[p + k - 1] == '\r') k--;
            if (k > 72) k = 72;
            if (used + k + 2 > osz) break;
            memcpy(out + used, log + p, (size_t)k);
            used += (int)k;
            out[used++] = '\n';
            out[used] = 0;
        }
        idx++;
    }
    if (used && out[used - 1] == '\n') out[--used] = 0;
    return used;
}
