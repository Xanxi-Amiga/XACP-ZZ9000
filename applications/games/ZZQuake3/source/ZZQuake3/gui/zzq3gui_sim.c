/*
 * zzq3gui_sim.c - a scripted Workbench session of ZZQuake3GUI, outside
 * the Amiga. Built by zzq3gui_sim.py with ZZQuake3GUI.c and
 * zzq3gui_logic.c against small stand-in headers (gui/ndkstub/), run
 * with qemu-m68k. Not part of the GUI.
 *
 * Every AmigaOS call of the window is played by this file: a table of
 * files, an icon with ToolTypes, GadTools gadgets that keep their
 * attributes, a queue of user actions (a click on a cycle gadget moves
 * it as GadTools does, then sends GADGETUP), a file requester that
 * answers what the script says, System() that records the script it is
 * given and returns the code the scenario wants.
 *
 * What it does NOT prove: that the window compiles with m68k-amigaos-gcc
 * against the real NDK, or how it looks.
 *
 * ASCII only.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "ndkstub.h"

int gui_main(int argc, char **argv);

static int fails, checks;
static void expect(int ok, const char *what)
{
    checks++;
    printf("  %-4s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}

static int ieq(const char *a, const char *b)
{
    while (*a && *b) {
        int x = *a, y = *b;
        if (x >= 'a' && x <= 'z') x -= 32;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != y) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* ---- files ---------------------------------------------------------------- */
struct ff { const char *name; long size; };
static struct ff files[24] = {
    { "PROGDIR:", -2 }, { "PROGDIR:ZZQuake3", 180000 }, { "PROGDIR:ZZQuake3GUI", 30000 },
    { "PROGDIR:zzq3.bin", 1105136 },
    { "PROGDIR:baseq3/pak0.pk3", 479493658 }, { "PROGDIR:baseq3/pak1.pk3", 1 }, { "PROGDIR:baseq3/pak2.pk3", 1 },
    { "PROGDIR:baseq3/pak3.pk3", 1 }, { "PROGDIR:baseq3/pak4.pk3", 1 }, { "PROGDIR:baseq3/pak5.pk3", 1 },
    { "PROGDIR:baseq3/pak6.pk3", 1 }, { "PROGDIR:baseq3/pak7.pk3", 1 }, { "PROGDIR:baseq3/pak8.pk3", 1 },
    { "LIBS:MHI/mhiamiblaster.library", 4000 },
    { NULL, 0 }
};
static int volume_requesters;          /* Lock of an unknown volume with pr_WindowPtr != -1 */
static struct Process me;
struct Task *FindTask(CONST_STRPTR n) { (void)n; return &me.pr_Task; }
struct Library *OpenLibrary(CONST_STRPTR n, ULONG v) { static struct Library l; (void)n; (void)v; return &l; }
void CloseLibrary(struct Library *l) { (void)l; }
APTR AllocVec(ULONG n, ULONG f) { (void)f; return calloc(1, n); }
void FreeVec(APTR p) { free(p); }
static void user_turn(void);
struct Message *WaitPort(struct MsgPort *p) { (void)p; user_turn(); return NULL; }

BPTR Lock(CONST_STRPTR n, LONG m)
{
    int i;
    (void)m;
    for (i = 0; files[i].name; i++) if (ieq(files[i].name, n)) return i + 1;
    if (strncmp(n, "PROGDIR:", 8) && strncmp(n, "LIBS:", 5) && strncmp(n, "Work:", 5)
        && me.pr_WindowPtr != (APTR)-1) volume_requesters++;
    return 0;
}
void UnLock(BPTR l) { (void)l; }
LONG Examine(BPTR l, struct FileInfoBlock *fib)
{
    long s = files[l - 1].size;
    fib->fib_DirEntryType = s == -2 ? 2 : -3;
    fib->fib_Size = s < 0 ? 0 : s;
    return 1;
}
APTR AllocDosObject(ULONG t, const struct TagItem *x) { (void)t; (void)x; return calloc(1, sizeof(struct FileInfoBlock)); }
void FreeDosObject(ULONG t, APTR p) { (void)t; free(p); }
LONG NameFromLock(BPTR l, STRPTR b, LONG n) { (void)l; strncpy(b, "Work:Games/ZZQuake3", n); return 1; }
BOOL GetProgramName(STRPTR b, LONG n) { strncpy(b, "Work:Games/ZZQuake3/ZZQuake3GUI", n); return 1; }
STRPTR FilePart(CONST_STRPTR p)
{
    const char *a = strrchr(p, '/'), *b = strrchr(p, ':');
    const char *x = a > b ? a : b;
    return (STRPTR)(x ? x + 1 : p);
}
STRPTR PathPart(CONST_STRPTR p)
{
    const char *a = strrchr(p, '/');
    if (a) return (STRPTR)a;
    return FilePart(p);
}
BOOL AddPart(STRPTR d, CONST_STRPTR f, ULONG sz)
{
    size_t n = strlen(d);
    if (n + strlen(f) + 2 > sz) return 0;
    if (n && d[n - 1] != ':' && d[n - 1] != '/') strcat(d, "/");
    strcat(d, f);
    return 1;
}

/* in-memory files: the script and the log */
static char f_script[2048], f_log[8192], f_rc[16];
static int  rc_exists;
#define FH_RC 105
LONG DeleteFile(CONST_STRPTR n) { if (!strcmp(n, "T:ZZQuake3GUI.rc")) rc_exists = 0; return 1; }
static long f_loglen;
static int  log_pos;
#define FH_SCRIPT 101
#define FH_LOGW   102
#define FH_LOGR   103
#define FH_NIL    104
static int nil_opens, nil_closes, other_closes;
BPTR Open(CONST_STRPTR n, LONG m)
{
    if (!strcmp(n, "T:ZZQuake3GUI.run") && m == MODE_NEWFILE) { f_script[0] = 0; return FH_SCRIPT; }
    if (!strcmp(n, "T:ZZQuake3GUI.log") && m == MODE_NEWFILE) { f_loglen = 0; return FH_LOGW; }
    if (!strcmp(n, "T:ZZQuake3GUI.log") && m == MODE_OLDFILE) { log_pos = 0; return FH_LOGR; }
    if (!strcmp(n, "NIL:")) { nil_opens++; return FH_NIL; }
    if (!strcmp(n, "T:ZZQuake3GUI.rc") && m == MODE_OLDFILE && rc_exists) return FH_RC;
    return 0;
}
LONG Close(BPTR f) { if (f == FH_NIL) nil_closes++; else other_closes++; return 1; }
LONG Seek(BPTR f, LONG p, LONG m)
{
    LONG old = log_pos;
    (void)f;
    if (m == OFFSET_END) log_pos = (int)f_loglen + p;
    else log_pos = p;
    return old;
}
LONG Read(BPTR f, APTR b, LONG n)
{
    long k = f_loglen - log_pos;
    if (f == FH_RC) {
        long r = (long)strlen(f_rc);
        if (r > n) r = n;
        memcpy(b, f_rc, (size_t)r);
        return r;
    }
    if (k > n) k = n;
    if (k < 0) k = 0;
    memcpy(b, f_log + log_pos, (size_t)k);
    log_pos += (int)k;
    return k;
}
LONG FPrintf(BPTR f, CONST_STRPTR fmt, ...)
{
    /* the GUI uses %ld and %s only, as RawDoFmt understands them */
    va_list ap;
    va_start(ap, fmt);
    if (f == FH_SCRIPT) vsprintf(f_script + strlen(f_script), fmt, ap);
    va_end(ap);
    return 0;
}

/* System(): records what it was given; the "launcher" writes its log */
static char sys_cmd[256];
static int  sys_calls, sys_rc, sys_in_ok, sys_out_ok, sys_sync_ok;
static int  launcher_rc, double_click;
static const char *sys_log_text = "";
LONG SystemTags(CONST_STRPTR cmd, ULONG tag, ...)
{
    va_list ap;
    ULONG t = tag, d;
    sys_calls++;
    strncpy(sys_cmd, cmd, sizeof(sys_cmd) - 1);
    sys_in_ok = sys_out_ok = sys_sync_ok = 0;
    va_start(ap, tag);
    while (t != TAG_DONE) {
        d = va_arg(ap, ULONG);
        if (t == SYS_Input && d == FH_NIL) sys_in_ok = 1;
        if (t == SYS_Output && d == FH_LOGW) sys_out_ok = 1;
        if (t == SYS_Asynch && d == FALSE) sys_sync_ok = 1;
        t = va_arg(ap, ULONG);
    }
    va_end(ap);
    strcpy(f_log, sys_log_text);
    f_loglen = (long)strlen(f_log);
    /* the last line of the script: Echo >T:ZZQuake3GUI.rc $RC */
    if (strstr(f_script, "\nEcho >T:ZZQuake3GUI.rc $RC\n")) { sprintf(f_rc, "%d\n", launcher_rc); rc_exists = 1; }
    if (double_click) {               /* a second click on Play during the game */
        extern void sim_queue_play(void);
        sim_queue_play();
    }
    return sys_rc;
}

/* ---- icon ---------------------------------------------------------------- */
static char *icon_tt[32];
static int  icon_n, put_calls, icon_exists = 1;
static char icon_name_seen[200];
static struct DiskObject dob;
static void icon_set(const char *const *tt)
{
    int i;
    for (i = 0; i < icon_n; i++) free(icon_tt[i]);
    for (icon_n = 0; tt[icon_n]; icon_n++) icon_tt[icon_n] = strdup(tt[icon_n]);
    icon_tt[icon_n] = NULL;
}
static int defobj_calls;
struct DiskObject *GetDefDiskObject(LONG type)
{
    defobj_calls += (type == WBTOOL);
    icon_set((const char *const[]){ NULL });
    icon_exists = 1;                      /* PutDiskObject will create it */
    dob.do_ToolTypes = icon_tt;
    return &dob;
}
struct DiskObject *GetDiskObject(CONST_STRPTR n)
{
    strncpy(icon_name_seen, n, sizeof(icon_name_seen) - 1);
    if (!icon_exists) return NULL;
    dob.do_ToolTypes = icon_tt;
    return &dob;
}
BOOL PutDiskObject(CONST_STRPTR n, const struct DiskObject *d)
{
    char *keep[32];
    int  k;
    (void)n;
    put_calls++;
    for (k = 0; d->do_ToolTypes[k]; k++) keep[k] = strdup(d->do_ToolTypes[k]);
    keep[k] = NULL;
    icon_set((const char *const *)keep);
    for (k = 0; keep[k]; k++) free(keep[k]);
    return 1;
}
void FreeDiskObject(struct DiskObject *d) { if (d->do_ToolTypes != icon_tt) printf("  FAIL do_ToolTypes not restored\n"), fails++; }
STRPTR FindToolType(CONST_STRPTR *tt, CONST_STRPTR key)
{
    size_t n = strlen(key);
    int i;
    for (i = 0; tt && tt[i]; i++) {
        char k2[40];
        size_t j;
        for (j = 0; tt[i][j] && tt[i][j] != '=' && j < sizeof(k2) - 1; j++) k2[j] = tt[i][j];
        k2[j] = 0;
        if (j == n && ieq(k2, key)) return (STRPTR)(tt[i][j] == '=' ? tt[i] + j + 1 : tt[i] + j);
    }
    return NULL;
}
static int icon_index(const char *s)
{
    int i;
    for (i = 0; i < icon_n; i++) if (!strcmp(icon_tt[i], s)) return i;
    return -1;
}

/* ---- screen, window, gadgets -------------------------------------------- */
static struct TextAttr wbfont = { "topaz.font", 8, 0, 0 };
static struct Screen scr;
static struct RastPort rp;
static struct MsgPort port;
static struct Window win;
struct Screen *LockPubScreen(CONST_STRPTR n) { (void)n; scr.WBorTop = 11; scr.Font = &wbfont; return &scr; }
void UnlockPubScreen(CONST_STRPTR n, struct Screen *s) { (void)n; (void)s; }
struct Window *OpenWindowTags(const struct NewWindow *nw, ULONG tag, ...)
{
    (void)nw; (void)tag;
    win.RPort = &rp; win.UserPort = &port; win.WScreen = &scr; win.BorderLeft = 4;
    return &win;
}
static int closed, beeps;
void CloseWindow(struct Window *w) { (void)w; closed++; }
void DisplayBeep(struct Screen *s) { (void)s; beeps++; }
static char easy_text[2000];
static int  easy_calls;
LONG EasyRequest(struct Window *w, const struct EasyStruct *es, ULONG *i, ...)
{
    va_list ap;
    (void)w; (void)i;
    easy_calls++;
    va_start(ap, i);
    if (!strcmp(es->es_TextFormat, "%s")) strncpy(easy_text, va_arg(ap, char *), sizeof(easy_text) - 1);
    else strcpy(easy_text, "(format is not %s)");
    va_end(ap);
    return 1;
}
static int busy;
void SetWindowPointer(struct Window *w, ULONG tag, ...)
{
    va_list ap;
    (void)w;
    va_start(ap, tag);
    busy = (tag == WA_BusyPointer) ? (int)va_arg(ap, ULONG) : 0;
    va_end(ap);
}

struct sgad {
    struct Gadget g;
    struct StringInfo si;
    ULONG kind;
    LONG active, number, checked, disabled, nlabels;
    char str[300];
    char label[40];
    WORD x, y, w, h;
};
static struct sgad gads[32];
static int ngads;
static struct sgad *by_id(int id)
{
    int i;
    for (i = 0; i < ngads; i++) if (gads[i].g.GadgetID == id) return &gads[i];
    return NULL;
}
static void apply_tags(struct sgad *s, ULONG t, va_list ap)
{
    while (t != TAG_DONE) {
        ULONG d = va_arg(ap, ULONG);
        if (t == GTCY_Labels) { const char **l = (const char **)d; s->nlabels = 0; while (l[s->nlabels]) s->nlabels++; }
        if (t == GTCY_Active) s->active = (LONG)d;
        if (t == GTST_String) { strncpy(s->str, d ? (const char *)d : "", sizeof(s->str) - 1); }
        if (t == GTIN_Number) { s->number = (LONG)d; sprintf(s->str, "%ld", (long)d); }
        if (t == GTCB_Checked) s->checked = (LONG)d;
        if (t == GA_Disabled) s->disabled = (LONG)d;
        t = va_arg(ap, ULONG);
    }
}
struct Gadget *CreateContext(struct Gadget **gl) { static struct Gadget ctx; *gl = &ctx; ngads = 0; return &ctx; }
struct Gadget *CreateGadget(ULONG kind, struct Gadget *prev, const struct NewGadget *ng, ULONG tag, ...)
{
    struct sgad *s = &gads[ngads++];
    va_list ap;
    if (!prev) return NULL;
    memset(s, 0, sizeof(*s));
    s->kind = kind;
    s->g.GadgetID = ng->ng_GadgetID;
    strncpy(s->label, ng->ng_GadgetText ? ng->ng_GadgetText : "", sizeof(s->label) - 1);
    s->x = ng->ng_LeftEdge; s->y = ng->ng_TopEdge; s->w = ng->ng_Width; s->h = ng->ng_Height;
    s->si.Buffer = (UBYTE *)s->str;
    s->g.SpecialInfo = &s->si;
    va_start(ap, tag);
    apply_tags(s, tag, ap);
    va_end(ap);
    prev->NextGadget = &s->g;
    return &s->g;
}
void FreeGadgets(struct Gadget *g) { (void)g; }
APTR GetVisualInfo(struct Screen *s, ULONG t, ...) { static int vi; (void)s; (void)t; return &vi; }
void FreeVisualInfo(APTR v) { (void)v; }
void GT_SetGadgetAttrs(struct Gadget *g, struct Window *w, struct Requester *r, ULONG tag, ...)
{
    va_list ap;
    (void)w; (void)r;
    va_start(ap, tag);
    apply_tags((struct sgad *)g, tag, ap);
    va_end(ap);
}
LONG GT_GetGadgetAttrs(struct Gadget *g, struct Window *w, struct Requester *r, ULONG tag, ...)
{
    struct sgad *s = (struct sgad *)g;
    va_list ap;
    ULONG t = tag;
    int n = 0;
    (void)w; (void)r;
    va_start(ap, tag);
    while (t != TAG_DONE) {
        ULONG d = va_arg(ap, ULONG);
        if (t == GTCY_Active)  { *(ULONG *)d = (ULONG)s->active; n++; }
        if (t == GTST_String)  { *(STRPTR *)d = s->str; n++; }
        if (t == GTIN_Number)  { *(LONG *)d = s->number; n++; }
        if (t == GTCB_Checked) { *(ULONG *)d = (ULONG)s->checked; n++; }
        t = va_arg(ap, ULONG);
    }
    va_end(ap);
    return n;
}
void GT_RefreshWindow(struct Window *w, struct Requester *r) { (void)w; (void)r; }
void GT_BeginRefresh(struct Window *w) { (void)w; }
void GT_EndRefresh(struct Window *w, LONG c) { (void)w; (void)c; }
static char status[200];
static int fonts_open, setfont_calls;
struct TextFont *OpenFont(struct TextAttr *t) { static struct TextFont f; fonts_open++; (void)t; return &f; }
void CloseFont(struct TextFont *f) { (void)f; fonts_open--; }
LONG SetFont(struct RastPort *r, struct TextFont *f) { (void)r; (void)f; setfont_calls++; return 0; }
void SetAPen(struct RastPort *r, ULONG p) { (void)r; (void)p; }
void RectFill(struct RastPort *r, LONG a, LONG b, LONG c, LONG d) { (void)r; (void)a; (void)b; (void)c; (void)d; }
void Move(struct RastPort *r, LONG x, LONG y) { (void)r; (void)x; (void)y; }
LONG Text(struct RastPort *r, CONST_STRPTR s, ULONG n)
{
    (void)r;
    memcpy(status, s, n); status[n] = 0;
    return 0;
}

/* file requester */
static const char *asl_drawer, *asl_file;
static char asl_title[100], asl_init_drawer[200], asl_init_file[120], asl_pattern[40];
static struct FileRequester fr;
APTR AllocAslRequestTags(ULONG k, ULONG tag, ...)
{
    va_list ap;
    ULONG t = tag;
    (void)k;
    va_start(ap, tag);
    while (t != TAG_DONE) {
        ULONG d = va_arg(ap, ULONG);
        if (t == ASLFR_TitleText) strcpy(asl_title, (char *)d);
        if (t == ASLFR_InitialDrawer) strcpy(asl_init_drawer, (char *)d);
        if (t == ASLFR_InitialFile) strcpy(asl_init_file, (char *)d);
        if (t == ASLFR_InitialPattern) strcpy(asl_pattern, (char *)d);
        t = va_arg(ap, ULONG);
    }
    va_end(ap);
    return &fr;
}
BOOL AslRequestTags(APTR r, ULONG tag, ...)
{
    (void)r; (void)tag;
    if (!asl_file) return 0;
    fr.fr_Drawer = (STRPTR)asl_drawer;
    fr.fr_File = (STRPTR)asl_file;
    return 1;
}
void FreeAslRequest(APTR r) { (void)r; }

/* ---- the user ------------------------------------------------------------------ */
static struct IntuiMessage im;
static int step;
typedef void (*act_fn)(void);
static act_fn *script;
static ULONG pending_class;
static int   pending_id;

static void click_cycle(int id)          /* GadTools: next label, wraps */
{
    struct sgad *s = by_id(id);
    if (s->disabled) { printf("  FAIL click on a ghosted cycle gadget %d\n", id); fails++; }
    s->active = (s->active + 1) % s->nlabels;
    pending_class = IDCMP_GADGETUP; pending_id = id;
}
void sim_queue_play(void);
static void click(int id)
{
    struct sgad *s = by_id(id);
    if (s->disabled) { printf("  FAIL click on a ghosted gadget %d (%s)\n", id, s->label); fails++; }
    pending_class = IDCMP_GADGETUP; pending_id = id;
}

void sim_queue_play(void) { pending_class = IDCMP_GADGETUP; pending_id = 11; }

/* The user acts only while the program waits (WaitPort): the script runs
   there, check after check, until an action puts a message in the queue.
   GT_GetIMsg only takes what is queued, NULL when it is empty. */
static int end_sent;
static void user_turn(void)
{
    while (!pending_class) {
        if (!script[step]) {
            if (!end_sent) { end_sent = 1; pending_class = IDCMP_CLOSEWINDOW; pending_id = 0; }
            return;
        }
        script[step++]();
    }
}
struct IntuiMessage *GT_GetIMsg(struct MsgPort *p)
{
    (void)p;
    if (!pending_class) return NULL;
    im.Class = pending_class;
    im.IAddress = pending_id ? &by_id(pending_id)->g : NULL;
    pending_class = 0; pending_id = 0;
    return &im;
}
void GT_ReplyIMsg(struct IntuiMessage *m) { (void)m; }

/* gadget ids, as in ZZQuake3GUI.c */
enum { RES = 1, PROF, START, SOUND, AHIUNIT, MUSIC, MHIDRV, MHIBR, SHOWFPS, FPSCAP,
       PLAY, DETAILS, QUIT };
#define G(id) by_id(id)

static void add_file(const char *name, long size)
{
    int i;
    for (i = 0; files[i].name; i++) ;
    files[i].name = name; files[i].size = size;
    files[i + 1].name = NULL;
}

/* ---- session 1 ------------------------------------------------------------------- */
static const char *const icon1[] = {
    "WINDOW=CON:0/0/640/200/ZZQuake3", "GRAPHICS=QUALITY", "MUSIC=MHI", "SOUND=PAULA", "AHIUNIT=7",
    "DREAMCAST", "BOTS=YES", "GAMEJIT=NO", "*** DON'T EDIT THE FOLLOWING LINES!! ***", "IM1=xxxx", NULL };

static void c_start(void)
{
    printf("[start] icon: Quality, Paula, MHI music without a driver, AHI unit 7, no baseq3/music\n");
    expect(!strcmp(icon_name_seen, "Work:Games/ZZQuake3/ZZQuake3GUI"), "icon of the program, in its drawer");
    expect(G(PROF)->active == 2 && G(SOUND)->active == 1 && G(MUSIC)->active == 1 && G(START)->active == 0,
           "Quality, Paula, MP3 (MHI), Game");
    expect(G(AHIUNIT)->number == 3 && G(AHIUNIT)->disabled, "AHI unit 7 brought back to 3; Paula + MHI: ghosted");
    expect(!G(MHIDRV)->disabled && !G(MHIBR)->disabled, "MHI: driver field and Browse open");
    expect(G(PLAY)->disabled && strstr(status, "choose the MHI driver"), "no driver: Play ghosted, status says why");
    expect(G(DETAILS)->disabled && !G(SHOWFPS)->disabled && !G(SHOWFPS)->checked, "Details ghosted, Show FPS open and off");
    printf("    status: %s\n", status);
}
static void a_music(void) { click_cycle(MUSIC); }
static void c_music_none(void)
{
    expect(G(MUSIC)->active == 2 && G(MHIDRV)->disabled && G(MHIBR)->disabled && G(AHIUNIT)->disabled,
           "music -> None: MHI ghosted, Paula only: AHI unit ghosted");
    expect(!G(PLAY)->disabled && !strcmp(status, "Ready: 640x480, Quality, Paula, no music"), "ready, Play on");
}
static void c_music_mp3(void)
{
    expect(G(MUSIC)->active == 0 && !G(AHIUNIT)->disabled, "music -> MP3 (XACP): the AHI unit plays it, open");
    expect(!G(PLAY)->disabled && strstr(status, "baseq3/music"), "no baseq3/music: a warning, Play still on");
}
static void a_sound(void) { click_cycle(SOUND); }
static void c_sound_none(void)
{
    expect(G(SOUND)->active == 2 && G(MUSIC)->disabled && G(AHIUNIT)->disabled && G(MHIDRV)->disabled,
           "sound -> None: music and AHI unit ghosted");
    expect(!strcmp(status, "Ready: 640x480, Quality, no sound"), "no sound, no music warning");
}
static void c_sound_ahi(void)
{
    expect(G(SOUND)->active == 0 && !G(MUSIC)->disabled && !G(AHIUNIT)->disabled, "sound -> AHI: music and unit open");
}
static void a_start(void) { click_cycle(START); }
static void c_demo(void)
{
    expect(G(START)->active == 1 && !G(SOUND)->disabled && !G(SHOWFPS)->disabled,
           "start -> Demo: sound and Show FPS open");
}
static void c_timedemo(void)
{
    expect(G(START)->active == 2 && G(SOUND)->disabled && G(MUSIC)->disabled && G(AHIUNIT)->disabled,
           "start -> Timedemo: sound, music, unit ghosted");
    expect(!strcmp(status, "Ready: 640x480, Quality, timedemo (silent)"), "timedemo: silent, no music warning");
}
static void c_game(void)
{
    expect(G(START)->active == 0 && !G(SOUND)->disabled, "start -> Game again");
}
static void a_fps(void) { G(SHOWFPS)->checked = 1; click(SHOWFPS); }
static void a_to_mhi(void) { click_cycle(MUSIC); }    /* MP3 (XACP) -> MP3 (MHI) */
static void a_mhibr(void) { asl_drawer = "LIBS:MHI/"; asl_file = "mhiamiblaster.library"; click(MHIBR); }
static void c_mhibr(void)
{
    expect(!strcmp(G(MHIDRV)->str, "mhiamiblaster.library"), "driver picked in LIBS:MHI/: kept by its name");
    expect(!strcmp(asl_pattern, "#?.library") && !strcmp(asl_init_drawer, "LIBS:MHI"), "requester opens on LIBS:MHI");
    expect(!G(PLAY)->disabled && strstr(status, "baseq3/music"), "Play on (music warning)");
}
static void a_play(void)
{
    sys_rc = 0;                 /* what Execute may return */
    launcher_rc = 10;           /* what the launcher returned ($RC) */
    double_click = 1;
    sys_log_text =
        "Log: T:ZZQ3.log\n"
        "Starting ZZQuake3 1.0. Esc opens the menu; Ctrl+Esc or Ctrl+C quits. TIMEDEMO exits by itself.\n"
        "Core1 stopped with an error. See T:ZZQ3.log.\n";
    put_calls = 0;
    click(PLAY);
}
static void c_play(void)
{
    printf("[play]\n    script:\n%s", f_script);
    expect(sys_calls == 1 && !strcmp(sys_cmd, "Execute T:ZZQuake3GUI.run"), "System(): Execute of the script");
    expect(sys_in_ok && sys_out_ok && sys_sync_ok, "input NIL:, output T:ZZQuake3GUI.log, synchronous");
    expect(!strcmp(f_script, "FailAt 21\nStack 16384\nCD \"Work:Games/ZZQuake3\"\n"
                   "\"Work:Games/ZZQuake3/ZZQuake3\" 640 QUALITY AHI AHIUNIT=3 "
                   "MUSIC=MHI \"MHIDRIVER=mhiamiblaster.library\" SHOWFPS\n"
                   "Echo >T:ZZQuake3GUI.rc $RC\n"),
           "script: stack, CD to the drawer, the launcher with its options, then its code to T:");
    expect(sys_calls == 1 && !pending_class, "double-click on Play during the game: dropped, one launch only");
    double_click = 0;
    expect(nil_opens == nil_closes && busy == 0, "handles closed, busy pointer off");
    expect(put_calls == 1, "ToolTypes written before the launch");
    expect(icon_index("WINDOW=CON:0/0/640/200/ZZQuake3") == 0 && icon_index("DREAMCAST") == 1
           && icon_index("GRAPHICS=QUALITY") > 0 && icon_index("SOUND=AHI") > 0 && icon_index("AHIUNIT=3") > 0
           && icon_index("MUSIC=MHI") > 0 && icon_index("MHIDRIVER=mhiamiblaster.library") > 0
           && icon_index("SHOWFPS=YES") > 0 && icon_index("BOTS=YES") < 0 && icon_index("GAMEJIT=NO") < 0
           && icon_index("*** DON'T EDIT THE FOLLOWING LINES!! ***") == icon_n - 2
           && icon_index("IM1=xxxx") == icon_n - 1 && icon_n == 2 + 8 + 2,
           "icon: other ToolTypes kept first, our 8 entries once (old BOTS, GAMEJIT dropped), NewIcons lines kept last");
    expect(!G(DETAILS)->disabled && !strcmp(status, "Last launch failed (code 10) - see Details"),
           "failure: one line in the window, Details on, no requester");
    expect(easy_calls == 0, "no requester opened by itself");
}
static void a_details(void) { click(DETAILS); }
static void c_details(void)
{
    printf("    Details:\n%s\n", easy_text);
    expect(easy_calls == 1 && strstr(easy_text, "code 10") && strstr(easy_text, "Log: T:ZZQ3.log")
           && strstr(easy_text, "Core1 stopped with an error") && strstr(easy_text, "T:ZZQuake3GUI.log"),
           "Details: code, the launcher's lines, where the whole output is");
}
static void a_mhi_elsewhere(void) { asl_drawer = "Work:Drivers"; asl_file = "mhifoo.library"; click(MHIBR); }
static void c_mhi_elsewhere(void)
{
    expect(!strcmp(G(MHIDRV)->str, "Work:Drivers/mhifoo.library") && G(PLAY)->disabled
           && strstr(status, "not found"), "a driver outside LIBS:MHI/ is kept with its path; absent: Play ghosted");
}
static void a_typed(void)
{
    /* typed without Return, then the window is closed */
    strcpy(G(MHIDRV)->str, "mhiamiblaster.library");
    strcpy(G(AHIUNIT)->str, "1");
}
static void c_end1(void) { }

static act_fn script1[] = {
    c_start, a_music, c_music_none, a_music, c_music_mp3,
    a_sound, c_sound_none, a_sound, c_sound_ahi,
    a_start, c_demo, a_start, c_timedemo, a_start, c_game, a_fps,
    a_to_mhi, a_mhibr, c_mhibr, a_play, c_play, a_details, c_details,
    a_mhi_elsewhere, c_mhi_elsewhere, a_typed, c_end1, NULL
};

/* ---- session 2: started again, music drawer added, Play OK -------------------- */
static void c_start2(void)
{
    printf("[second start] the ToolTypes written by the first session\n");
    expect(G(PROF)->active == 2 && G(SOUND)->active == 0 && G(MUSIC)->active == 1
           && !strcmp(G(MHIDRV)->str, "mhiamiblaster.library") && G(AHIUNIT)->number == 1
           && G(SHOWFPS)->checked == 1 && G(START)->active == 0,
           "settings back as they were left (typed text included); Start back on Game");
}
static void a_musicdir(void)
{
    add_file("PROGDIR:baseq3/music", -2);
    pending_class = IDCMP_ACTIVEWINDOW; pending_id = 0;
}
static void c_active(void)
{
    printf("    status: %s\n", status);
    expect(!strcmp(status, "Ready: 640x480, Quality, AHI, MP3 (MHI)"), "window activated: the music drawer is seen");
}
static void a_play2(void) { sys_rc = 0; launcher_rc = 0; sys_log_text = "Log: x.log\n"; put_calls = 0; sys_calls = 0; click(PLAY); }
static void c_play2(void)
{
    printf("    script:\n%s", f_script);
    expect(sys_calls == 1 && strstr(f_script, " AHIUNIT=1 MUSIC=MHI \"MHIDRIVER=mhiamiblaster.library\" SHOWFPS\n"),
           "unit 1, MHI driver by name, FPS counter");
    expect(put_calls == 0, "nothing changed: icon not rewritten");
    expect(G(DETAILS)->disabled && !strncmp(status, "Ready", 5), "code 0: Details off again, status ready");
}
static void a_res800(void) { click_cycle(RES); }
static void c_res800(void)
{
    expect(G(RES)->active == 1 && G(PLAY)->disabled && strstr(status, "zzq3_800.bin"),
           "800 x 600 without its blob: Play ghosted, status names the blob");
}
static void a_blob800(void)
{
    add_file("PROGDIR:zzq3_800.bin", 1105296);
    pending_class = IDCMP_ACTIVEWINDOW; pending_id = 0;
}
static void c_blob800(void)
{
    expect(!G(PLAY)->disabled && !strcmp(status, "Ready: 800x600, Quality, AHI, MP3 (MHI)"), "blob copied: ready in 800 x 600");
}
static void a_cap2(void) { click_cycle(FPSCAP); }
static void a_timedemo2(void) { click_cycle(START); click_cycle(START); }
static void a_play3(void) { put_calls = 0; sys_calls = 0; click(PLAY); }
static void c_play3(void)
{
    expect(G(START)->active == 2 && sys_calls == 1
           && strstr(f_script, "ZZQuake3\" 800 QUALITY NOSOUND MUSIC=NONE TIMEDEMO SHOWFPS\n"), "800 x 600 timedemo: silent benchmark line, no FPS cap");
    expect(G(FPSCAP)->active == 1 && G(FPSCAP)->disabled && icon_index("FPSCAP=30") >= 0, "FPS cap 30 kept in the icon, ghosted in timedemo");
    expect(put_calls == 1 && icon_index("RESOLUTION=800") >= 0, "the resolution is kept, Start is not");
}
static act_fn script2[] = { c_start2, a_musicdir, c_active, a_play2, c_play2, a_res800, c_res800, a_blob800, c_blob800,
                            a_cap2, a_timedemo2, a_play3, c_play3, NULL };

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    icon_set(icon1);
    script = script1; step = 0; end_sent = 0;
    gui_main(1, (char *[]){ "ZZQuake3GUI", NULL });
    printf("[quit]\n");
    expect(closed == 1 && fonts_open == 0 && setfont_calls > 0, "window closed, topaz 8 used for the status line and closed");
    expect(icon_index("MHIDRIVER=mhiamiblaster.library") > 0 && icon_index("AHIUNIT=1") > 0,
           "on quit: the last settings are in the icon (text typed without Return included)");
    expect(volume_requesters == 0, "no 'insert volume' requester from the checks");
    {
        int i;
        for (i = 0; i < ngads; i++)
            if (gads[i].kind != BUTTON_KIND && gads[i].label[0] && gads[i].x - 8 * (int)strlen(gads[i].label) - 4 < 4)
                { printf("  FAIL label '%s' runs out of the window\n", gads[i].label); fails++; }
        for (i = 0; i < ngads; i++) {
            int j;
            for (j = i + 1; j < ngads; j++) {
                struct sgad *a = &gads[i], *b = &gads[j];
                int ax0 = a->x - (a->kind != BUTTON_KIND && a->label[0] ? 8 * (int)strlen(a->label) + 4 : 0);
                int bx0 = b->x - (b->kind != BUTTON_KIND && b->label[0] ? 8 * (int)strlen(b->label) + 4 : 0);
                if (ax0 < b->x + b->w && bx0 < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h)
                    { printf("  FAIL gadgets '%s' and '%s' overlap\n", a->label, b->label); fails++; }
            }
            /* the status line: y 110..122 under the title bar (20) */
            if (gads[i].y < 20 + 123 && gads[i].y + gads[i].h > 20 + 110)
                { printf("  FAIL gadget '%s' on the status line\n", gads[i].label); fails++; }
            if (gads[i].x + gads[i].w > 4 + 448 || gads[i].y + gads[i].h > 20 + 150)
                { printf("  FAIL gadget '%s' outside the window\n", gads[i].label); fails++; }
        }
        for (i = 0; i < ngads; i++)
            if (gads[i].kind == CYCLE_KIND && gads[i].w < 110)
                { printf("  FAIL cycle gadget '%s' too narrow\n", gads[i].label); fails++; }
        expect(1, "layout: labels inside, no overlap, status line free, all inside 448 x 150");
    }

    /* second session */
    closed = 0;
    script = script2; step = 0; end_sent = 0;
    gui_main(1, (char *[]){ "ZZQuake3GUI", NULL });

    /* third session: started from the Shell, no icon yet */
    printf("[no icon] started from the Shell without ZZQuake3GUI.info\n");
    icon_set((const char *const[]){ NULL });
    icon_exists = 0; put_calls = 0; closed = 0;
    {
        static act_fn script3[] = { NULL };
        script = script3; step = 0; end_sent = 0;
    }
    gui_main(1, (char *[]){ "ZZQuake3GUI", NULL });
    expect(defobj_calls == 1 && put_calls == 1 && icon_n == 8 && icon_index("RESOLUTION=640") == 0
           && icon_index("GRAPHICS=NORMAL") == 1 && icon_index("MUSIC=MP3") == 4 && dob.do_StackSize == 16384,
           "a default tool icon is made, stack 16384, with the 8 ToolTypes (defaults)");
    /* an icon that exists but cannot be read is never replaced */
    printf("[unreadable icon] ZZQuake3GUI.info there, GetDiskObject fails\n");
    add_file("Work:Games/ZZQuake3/ZZQuake3GUI.info", 900);
    icon_set((const char *const[]){ "MY=OWN", NULL });
    icon_exists = 0; put_calls = 0; defobj_calls = 0; closed = 0;
    script = (act_fn[]){ NULL }; step = 0; end_sent = 0;
    gui_main(1, (char *[]){ "ZZQuake3GUI", NULL });
    expect(put_calls == 0 && defobj_calls == 0 && icon_index("MY=OWN") == 0, "the icon is left alone");

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
