/*
 * ZZQuake3GUI.c - Intuition/GadTools front end for ZZQuake3.
 *
 * A SEPARATE program from the launcher, as ZZQuake2GUI is for ZZQuake2.
 * The GUI never talks to the ZZ9000: it gathers the settings, keeps them
 * in the ToolTypes of its own icon and runs the launcher (ZZQuake3)
 * from its drawer with the right command line. The launcher stays usable
 * from the Shell exactly as before.
 *
 *   Resolution  640x480 / 800x600 / 320x240   (always full screen)
 *   Graphics    Fast / Normal / Quality
 *   Start       Game / Demo / Timedemo
 *   Sound fx    AHI / Paula / None        AHI unit 0..3
 *   Music       MP3 (XACP) / MP3 (MHI) / None
 *   MHI driver  a file of LIBS:MHI/ (its name) or its path
 *   Show FPS    on / off                  FPS cap   None / 30 / 20
 *
 * The rules, the checks, the ToolTypes and the command line are in
 * zzq3gui_logic.c (plain C, tested outside the Amiga). This file is the
 * window and the AmigaOS calls.
 *
 * The output of the launcher goes to T:ZZQuake3GUI.log. Nothing is shown
 * when a launch fails, except one line in the window and the Details
 * button, which shows the last lines of that output.
 *
 * Needs OS 3.0 (gadtools.library 39). ASCII only.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <libraries/gadtools.h>
#include <libraries/asl.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <proto/asl.h>
#include <proto/icon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zzq3gui_logic.h"

/* libnix: the start-up code gives the program this stack (ASL and
   EasyRequest run on it; Workbench gives 4 KB to an icon without STACK) */
unsigned long __stack = 16384UL;

const char zzq3gui_version[] = "$VER: ZZQuake3GUI 1.0 (04.12.2026) Copyright (C) 2026 Xanxi";

struct Library *GadToolsBase = NULL;
struct Library *AslBase = NULL;
struct Library *IconBase = NULL;
struct Library *IntuitionBase_g = NULL;
struct Library *GfxBase_g = NULL;

#define ZQ_LOG_NAME    "T:ZZQuake3GUI.log"
#define ZQ_SCRIPT_NAME "T:ZZQuake3GUI.run"
#define ZQ_RC_NAME     "T:ZZQuake3GUI.rc"
#define ZQ_RUN_STACK   16384L       /* the launcher swaps to its own 100 KB stack */
#define ZQ_CMD_MAX     500          /* a Shell line: about 512 characters on 3.x */

#define ZQ_WIN_W       448
#define ZQ_WIN_H       150
#define ZQ_STATUS_Y    110

/* ZGID_, not GID_: the NDK already has GID_MUSIC, GID_SOUND... (datatypes.h,
   included by proto/icon.h) */
enum {
    ZGID_RES = 1, ZGID_PROF, ZGID_START, ZGID_SOUND, ZGID_AHIUNIT,
    ZGID_MUSIC, ZGID_MHIDRV, ZGID_MHIBR, ZGID_SHOWFPS, ZGID_FPSCAP,
    ZGID_PLAY, ZGID_DETAILS, ZGID_QUIT, ZGID_COUNT
};

static struct Gadget *g_gad[ZGID_COUNT];
static struct Window *g_win = NULL;
static WORD  g_top = 0;

static struct zq_cfg g_cfg;
static char  g_progdir[300] = "";
static char  g_icon[340] = "";          /* the icon of this program, without .info */
static char  g_launcher[340] = "";      /* full path of the launcher */
static char  g_status[128] = "";
static int   g_state = ZQ_BLOCK;
static int   g_failed = 0;              /* last launch failed: Details is on */
static LONG  g_last_rc = 0;

static const char *res_labels[]   = { "640 x 480", "800 x 600", "320 x 240", NULL };
static const char *prof_labels[]  = { "Fast", "Normal", "Quality", NULL };
static const char *start_labels[] = { "Game", "Demo", "Timedemo", NULL };
static const char *sound_labels[] = { "AHI", "Paula", "None", NULL };
static const char *music_labels[] = { "MP3 (XACP)", "MP3 (MHI)", "None", NULL };
static const char *cap_labels[]   = { "None", "30", "20", NULL };

/* ---- files --------------------------------------------------------------- */

/* Size of a file, ZQ_ABSENT, or ZQ_DRAWER. No "insert volume" requester:
   a file on a volume that is not mounted is simply "not found". */
static long probe_size(void *ctx, const char *path)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR  oldwin = me->pr_WindowPtr;
    struct FileInfoBlock *fib;
    long  size = ZQ_ABSENT;
    BPTR  l;
    (void)ctx;
    me->pr_WindowPtr = (APTR)-1;
    l = Lock((STRPTR)path, ACCESS_READ);
    if (l) {
        fib = (struct FileInfoBlock *)AllocDosObject(DOS_FIB, NULL);
        if (fib) {
            if (Examine(l, fib)) size = fib->fib_DirEntryType < 0 ? (long)fib->fib_Size : ZQ_DRAWER;
            FreeDosObject(DOS_FIB, fib);
        }
        UnLock(l);
    }
    me->pr_WindowPtr = oldwin;
    return size;
}

static struct zq_fs g_fs = { probe_size, NULL };

/* PROGDIR: means our drawer only inside this process: the launcher is
   started by its full path, from its drawer. */
static void resolve_progdir(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR  oldwin = me->pr_WindowPtr;
    BPTR  l;
    me->pr_WindowPtr = (APTR)-1;
    l = Lock((STRPTR)"PROGDIR:", ACCESS_READ);
    if (l) {
        if (!NameFromLock(l, (STRPTR)g_progdir, sizeof(g_progdir) - 1)) g_progdir[0] = 0;
        UnLock(l);
    }
    me->pr_WindowPtr = oldwin;
}

static void find_launcher(void)
{
    const char *name = zq_launcher(&g_fs);
    g_launcher[0] = 0;
    if (name && g_progdir[0]) zq_join(g_progdir, name, g_launcher, sizeof(g_launcher));
}

/* ---- ToolTypes ------------------------------------------------------------- */

static void tooltypes_load(void)
{
    struct DiskObject *dob;
    int i;
    if (!IconBase || !g_icon[0]) return;
    dob = GetDiskObject((STRPTR)g_icon);
    if (!dob) return;
    for (i = 0; i < zq_tt_count(); i++) {
        char *v = (char *)FindToolType((CONST_STRPTR *)dob->do_ToolTypes, (CONST_STRPTR)zq_tt_key(i));
        if (v) zq_tt_set(&g_cfg, zq_tt_key(i), v);
    }
    FreeDiskObject(dob);
}

/* Our entries are rewritten, every other ToolType (WINDOW, STACK, DONOTWAIT,
   a disabled "(MUSIC=MHI)"...) is kept in its place. Nothing is written when
   nothing changed. No icon yet (started from the Shell): a default tool
   icon is made, so that the settings are kept. 0 if the icon could not be
   written. */
static int tooltypes_save(void)
{
    static char ours[16][ZQ_PATHLEN + 16];
    struct DiskObject *dob;
    STRPTR *old, *arr;
    int nold = 0, nours = zq_tt_count(), i, k = 0, same = 0, ok = 0;

    if (!IconBase || !g_icon[0]) return 0;
    dob = GetDiskObject((STRPTR)g_icon);
    if (!dob) {
        /* a default icon only if there is no .info at all: an icon that
           could not be read is never written over */
        char info[360];
        sprintf(info, "%s.info", g_icon);
        if (probe_size(NULL, info) != ZQ_ABSENT) return 0;
        dob = GetDefDiskObject(WBTOOL);
        if (!dob) return 0;
        dob->do_StackSize = 16384;
    }
    old = (STRPTR *)dob->do_ToolTypes;
    while (old && old[nold]) nold++;
    for (i = 0; i < nours && i < 16; i++)
        if (!zq_tt_format(&g_cfg, i, ours[i], sizeof(ours[i]))) ours[i][0] = 0;
    /* unchanged? */
    {
        int n_ours_old = 0;
        for (i = 0; i < nold; i++)
            if (zq_tt_is_ours((char *)old[i])) {
                int j, hit = 0;
                n_ours_old++;
                for (j = 0; j < nours; j++) if (!strcmp((char *)old[i], ours[j])) hit = 1;
                same += hit;
            }
        if (n_ours_old == nours && same == nours) { FreeDiskObject(dob); return 1; }
    }
    arr = (STRPTR *)AllocVec((ULONG)(nold + nours + 1) * sizeof(STRPTR), MEMF_ANY | MEMF_CLEAR);
    if (arr) {
        /* NewIcons keep their image in ToolTypes, after a line
           "*** DON'T EDIT THE FOLLOWING LINES!! ***": ours go before it */
        int cut = nold;
        for (i = 0; i < nold; i++)
            if (!strncmp((char *)old[i], "*** ", 4) || !strncmp((char *)old[i], "IM1=", 4)) { cut = i; break; }
        for (i = 0; i < cut; i++)
            if (!zq_tt_is_ours((char *)old[i])) arr[k++] = old[i];
        for (i = 0; i < nours; i++)
            if (ours[i][0]) arr[k++] = (STRPTR)ours[i];
        for (i = cut; i < nold; i++)
            if (!zq_tt_is_ours((char *)old[i])) arr[k++] = old[i];
        arr[k] = NULL;
        dob->do_ToolTypes = (STRPTR *)arr;
        ok = PutDiskObject((STRPTR)g_icon, dob) ? 1 : 0;
        dob->do_ToolTypes = old;              /* FreeDiskObject frees what it read */
        FreeVec(arr);
    }
    FreeDiskObject(dob);
    return ok;
}

/* ---- gadgets <-> settings ---------------------------------------------------- */

/* what each gadget shows, so that it is redrawn only when it changes */
static LONG g_shown[ZGID_COUNT], g_ghosted[ZGID_COUNT];

static ULONG cycle_get(int id)
{
    ULONG v = 0;
    GT_GetGadgetAttrs(g_gad[id], g_win, NULL, GTCY_Active, (LONG)&v, TAG_DONE);
    g_shown[id] = (LONG)v;
    return v;
}

static void cycle_set(int id, int v)
{
    if (g_shown[id] != (LONG)v)
        GT_SetGadgetAttrs(g_gad[id], g_win, NULL, GTCY_Active, (LONG)v, TAG_DONE);
    g_shown[id] = (LONG)v;
}

static void ghost(int id, int off)
{
    LONG v = off ? TRUE : FALSE;
    if (g_ghosted[id] != v)
        GT_SetGadgetAttrs(g_gad[id], g_win, NULL, GA_Disabled, v, TAG_DONE);
    g_ghosted[id] = v;
}

static void string_get(int id, char *dst, int dsz)
{
    STRPTR s = NULL;
    GT_GetGadgetAttrs(g_gad[id], g_win, NULL, GTST_String, (LONG)&s, TAG_DONE);
    if (s) { strncpy(dst, (char *)s, (size_t)dsz - 1); dst[dsz - 1] = 0; }
}

static void string_set(int id, const char *v)
{
    GT_SetGadgetAttrs(g_gad[id], g_win, NULL, GTST_String, (LONG)v, TAG_DONE);
}

static int check_get(int id)
{
    ULONG chk = 0;
    GT_GetGadgetAttrs(g_gad[id], g_win, NULL, GTCB_Checked, (LONG)&chk, TAG_DONE);
    return chk ? 1 : 0;
}

/* the string and number gadgets may have been typed into without Return */
static void read_texts(void)
{
    struct StringInfo *si = (struct StringInfo *)g_gad[ZGID_AHIUNIT]->SpecialInfo;
    LONG n = 0;
    string_get(ZGID_MHIDRV, g_cfg.mhidrv, sizeof(g_cfg.mhidrv));
    /* the text, not GTIN_Number: the number is only updated on Return */
    if (si && si->Buffer) n = atol((char *)si->Buffer);
    else GT_GetGadgetAttrs(g_gad[ZGID_AHIUNIT], g_win, NULL, GTIN_Number, (LONG)&n, TAG_DONE);
    g_cfg.ahiunit = n;
    g_cfg.showfps = check_get(ZGID_SHOWFPS);
}

static struct TextFont *g_font = NULL;     /* topaz 8, as the gadgets */

static void draw_status(void)
{
    struct RastPort *rp;
    WORD x, y;
    if (!g_win) return;
    rp = g_win->RPort;
    if (g_font) SetFont(rp, g_font);
    x = g_win->BorderLeft + 10;
    y = g_top + ZQ_STATUS_Y;
    SetAPen(rp, 0);
    RectFill(rp, x, y, g_win->BorderLeft + ZQ_WIN_W - 8, y + 12);
    SetAPen(rp, 1);
    Move(rp, x, y + 9);
    Text(rp, (STRPTR)g_status, (ULONG)strlen(g_status));
}

/* After every change: the rules, the ghosted gadgets, the check, the
   status line, the Play button. */
static void update_all(void)
{
    zq_fix(&g_cfg);
    /* an AHI unit typed out of 0..3 is shown as it is used */
    {
        struct StringInfo *si = (struct StringInfo *)g_gad[ZGID_AHIUNIT]->SpecialInfo;
        if (si && si->Buffer && atol((char *)si->Buffer) != g_cfg.ahiunit)
            GT_SetGadgetAttrs(g_gad[ZGID_AHIUNIT], g_win, NULL, GTIN_Number, g_cfg.ahiunit, TAG_DONE);
    }
    cycle_set(ZGID_START, g_cfg.start);
    ghost(ZGID_SOUND, !zq_sound_used(&g_cfg));
    ghost(ZGID_MUSIC, !zq_music_used(&g_cfg));
    ghost(ZGID_AHIUNIT, !zq_ahiunit_used(&g_cfg));
    ghost(ZGID_MHIDRV, !zq_mhi_used(&g_cfg));
    ghost(ZGID_FPSCAP, !zq_cap_used(&g_cfg));
    ghost(ZGID_MHIBR, !zq_mhi_used(&g_cfg) || !AslBase);

    find_launcher();
    g_state = zq_check(&g_cfg, &g_fs, g_status, sizeof(g_status));
    if (g_failed && g_state != ZQ_BLOCK)
        snprintf(g_status, sizeof(g_status), "Last launch failed (code %ld) - see Details",
                 (long)g_last_rc);
    ghost(ZGID_PLAY, g_state == ZQ_BLOCK);
    ghost(ZGID_DETAILS, !g_failed);
    draw_status();
}

/* ---- requesters ----------------------------------------------------------------- */

/* The MHI driver: picked in LIBS:MHI/, it is kept by its name (the
   launcher looks for a bare name there); a file elsewhere is kept with
   its path, which the launcher takes as it is. */
static int ask_mhi(char *out, int osz)
{
    struct FileRequester *fr;
    int  taken = 0;

    if (!AslBase) return 0;
    fr = (struct FileRequester *)AllocAslRequestTags(ASL_FileRequest,
            ASLFR_Window,         (LONG)g_win,
            ASLFR_TitleText,      (LONG)"Choose the MHI driver",
            ASLFR_InitialDrawer,  (LONG)"LIBS:MHI",
            ASLFR_InitialFile,    (LONG)(out[0] && !strchr(out, ':') && !strchr(out, '/') ? out : ""),
            ASLFR_InitialPattern, (LONG)"#?.library",
            ASLFR_DoPatterns,     TRUE,
            ASLFR_RejectIcons,    TRUE,
            ASLFR_SleepWindow,    TRUE,
            TAG_DONE);
    if (!fr) return 0;
    if (AslRequestTags(fr, TAG_DONE) && fr->fr_File && fr->fr_File[0]) {
        static const char pre[] = "LIBS:MHI";
        char p[ZQ_PATHLEN + 16];
        int  i, n = (int)strlen(pre), inlibs = 1;
        strncpy(p, (char *)fr->fr_Drawer, sizeof(p) - 1); p[sizeof(p) - 1] = 0;
        /* "LIBS:MHI" or "LIBS:MHI/", any case */
        for (i = 0; i < n; i++) {
            int a = p[i], b = pre[i];
            if (a >= 'a' && a <= 'z') a -= 32;
            if (a != b) { inlibs = 0; break; }
        }
        if (inlibs && !(p[n] == 0 || (p[n] == '/' && p[n + 1] == 0))) inlibs = 0;
        if (inlibs) {
            if ((int)strlen((char *)fr->fr_File) < osz) { strcpy(out, (char *)fr->fr_File); taken = 1; }
        } else if (AddPart((STRPTR)p, fr->fr_File, sizeof(p)) && (int)strlen(p) < osz) {
            strcpy(out, p);
            taken = 1;
        }
    }
    FreeAslRequest(fr);
    return taken;
}

/* ---- launch ----------------------------------------------------------------------- */

static void show_details(void)
{
    static char text[1400];
    static char logbuf[16384];
    struct EasyStruct es;
    BPTR f;
    LONG len = 0, size;
    char *body;

    sprintf(text, "The launcher stopped with code %ld.\n\n", (long)g_last_rc);
    f = Open((STRPTR)ZQ_LOG_NAME, MODE_OLDFILE);
    if (f) {
        Seek(f, 0, OFFSET_END);
        size = Seek(f, 0, OFFSET_BEGINNING);
        if (size > (LONG)sizeof(logbuf)) Seek(f, size - (LONG)sizeof(logbuf), OFFSET_BEGINNING);
        len = Read(f, logbuf, sizeof(logbuf));
        Close(f);
    }
    body = text + strlen(text);
    if (len > 0) zq_details(logbuf, len, body, (int)(sizeof(text) - strlen(text) - 96));
    else strcpy(body, "(no output)");
    strcat(text, "\n\nWhole output: " ZQ_LOG_NAME
                 "\nLog of the game: T:ZZQ3.log");

    memset(&es, 0, sizeof(es));
    es.es_StructSize   = sizeof(es);
    es.es_Flags        = 0;
    es.es_Title        = (UBYTE *)"ZZQuake3 - last launch";
    es.es_TextFormat   = (UBYTE *)"%s";
    es.es_GadgetFormat = (UBYTE *)"OK";
    EasyRequest(g_win, &es, NULL, (LONG)text);
}

static void run_game(void)
{
    static char cmd[1200];
    BPTR in, out, sc;
    LONG rc = -1;

    read_texts();
    update_all();
    if (g_state == ZQ_BLOCK || !g_launcher[0]) { DisplayBeep(g_win->WScreen); return; }
    if (!zq_cmdline(&g_cfg, g_launcher, cmd, ZQ_CMD_MAX) || strpbrk(g_progdir, ZQ_BADCHARS)) {
        strcpy(g_status, "Command line too long, or bad drawer name");
        draw_status();
        return;
    }
    tooltypes_save();

    /* A Shell started by System() from a Workbench program gives its
       commands the default stack (4 KB) and the current drawer of the
       GUI's caller: the launcher is run from a small script that sets
       the stack and goes to the drawer first (the launcher reads baseq3/
       and its blob from there, and writes its log there). */
    sc = Open((STRPTR)ZQ_SCRIPT_NAME, MODE_NEWFILE);
    if (!sc) { strcpy(g_status, "Cannot write " ZQ_SCRIPT_NAME); draw_status(); return; }
    /* the code of the launcher, whatever Execute returns ($RC: the code
       of the last command; FailAt 21 lets the script go on after 10, 20) */
    DeleteFile((STRPTR)ZQ_RC_NAME);
    FPrintf(sc, (STRPTR)"FailAt 21\nStack %ld\nCD \"%s\"\n%s\nEcho >" ZQ_RC_NAME " $RC\n",
            ZQ_RUN_STACK, (LONG)g_progdir, (LONG)cmd);
    Close(sc);

    out = Open((STRPTR)ZQ_LOG_NAME, MODE_NEWFILE);
    if (!out) out = Open((STRPTR)"NIL:", MODE_NEWFILE);
    in = Open((STRPTR)"NIL:", MODE_OLDFILE);

    strcpy(g_status, "Running...");
    draw_status();
    SetWindowPointer(g_win, WA_BusyPointer, TRUE, TAG_DONE);
    if (in && out)
        rc = SystemTags((STRPTR)"Execute " ZQ_SCRIPT_NAME,
                        SYS_Input, (LONG)in, SYS_Output, (LONG)out,
                        SYS_Asynch, FALSE, TAG_DONE);
    SetWindowPointer(g_win, TAG_DONE);
    if (in) Close(in);
    if (out) Close(out);
    {   /* clicks made during the game (a double-click on Play) are dropped */
        struct IntuiMessage *m;
        while ((m = GT_GetIMsg(g_win->UserPort))) GT_ReplyIMsg(m);
    }
    {   BPTR f = Open((STRPTR)ZQ_RC_NAME, MODE_OLDFILE);
        if (f) {
            char t[16];
            LONG n = Read(f, t, sizeof(t) - 1);
            Close(f);
            if (n > 0 && t[0] >= '0' && t[0] <= '9') { t[n] = 0; rc = atol(t); }
        }
    }

    g_last_rc = rc;
    g_failed = rc != 0;
    update_all();
}

/* ---- window -------------------------------------------------------------------- */

static struct Gadget *make(int kind, struct Gadget *prev, struct NewGadget *ng, int id,
                           WORD x, WORD y, WORD w, const char *label, ULONG flags,
                           ULONG t1, ULONG d1, ULONG t2, ULONG d2, ULONG t3, ULONG d3)
{
    struct Gadget *g;
    ng->ng_LeftEdge = x;
    ng->ng_TopEdge = g_top + y;
    ng->ng_Width = w;
    ng->ng_Height = (kind == BUTTON_KIND) ? 16 : 14;
    ng->ng_GadgetText = (STRPTR)label;
    ng->ng_GadgetID = (UWORD)id;
    ng->ng_Flags = flags;
    g = CreateGadget((ULONG)kind, prev, ng, t1, d1, t2, d2, t3, d3, TAG_DONE);
    g_gad[id] = g;
    return g;
}

int main(int argc, char **argv)
{
    struct Screen *pub = NULL;
    struct Gadget *glist = NULL, *gad;
    void *vi = NULL;
    struct NewGadget ng;
    struct TextAttr topaz = { (STRPTR)"topaz.font", 8, 0, 0 };
    int running = 1;

    IntuitionBase_g = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase_g       = OpenLibrary((STRPTR)"graphics.library", 39);
    GadToolsBase    = OpenLibrary((STRPTR)"gadtools.library", 39);
    AslBase         = OpenLibrary((STRPTR)"asl.library", 38);
    IconBase        = OpenLibrary((STRPTR)"icon.library", 36);
    if (!IntuitionBase_g || !GfxBase_g || !GadToolsBase) {
        printf("ZZQuake3GUI needs OS 3.0 or better.\n");
        goto cleanup;
    }

    resolve_progdir();
    /* our icon: from Workbench the name in the startup message, from the
       Shell the program name; both in the program drawer */
    {
        char name[120];
        name[0] = 0;
        if (argc == 0) {
            struct WBStartup *wbs = (struct WBStartup *)argv;
            if (wbs && wbs->sm_NumArgs > 0) strncpy(name, (char *)wbs->sm_ArgList[0].wa_Name, sizeof(name) - 1);
        } else if (GetProgramName((STRPTR)name, sizeof(name) - 1)) {
            memmove(name, FilePart((STRPTR)name), strlen((char *)FilePart((STRPTR)name)) + 1);
        }
        name[sizeof(name) - 1] = 0;
        if (name[0] && g_progdir[0]) zq_join(g_progdir, name, g_icon, sizeof(g_icon));
        if (name[0]) {
            static char self[120];
            strcpy(self, name);
            zq_self = self;              /* never take this program for the launcher */
        }
    }

    {
        int i;
        for (i = 0; i < ZGID_COUNT; i++) { g_shown[i] = -1; g_ghosted[i] = -1; }
    }
    g_failed = 0; g_last_rc = 0;
    zq_defaults(&g_cfg);
    tooltypes_load();
    zq_fix(&g_cfg);

    pub = LockPubScreen(NULL);
    if (!pub) goto cleanup;
    vi = GetVisualInfo(pub, TAG_DONE);
    if (!vi) goto cleanup;
    g_top = pub->WBorTop + pub->Font->ta_YSize + 1;

    gad = CreateContext(&glist);
    memset(&ng, 0, sizeof(ng));
    ng.ng_TextAttr = &topaz;
    ng.ng_VisualInfo = vi;

    gad = make(CYCLE_KIND, gad, &ng, ZGID_RES, 104, 8, 150, "Resolution", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)res_labels, GTCY_Active, (ULONG)g_cfg.res, TAG_IGNORE, 0);
    gad = make(CYCLE_KIND, gad, &ng, ZGID_PROF, 104, 24, 150, "Graphics", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)prof_labels, GTCY_Active, (ULONG)g_cfg.profile, TAG_IGNORE, 0);
    gad = make(CYCLE_KIND, gad, &ng, ZGID_START, 330, 8, 110, "Start", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)start_labels, GTCY_Active, (ULONG)g_cfg.start, TAG_IGNORE, 0);
    gad = make(CYCLE_KIND, gad, &ng, ZGID_SOUND, 104, 40, 150, "Sound fx", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)sound_labels, GTCY_Active, (ULONG)g_cfg.sound, TAG_IGNORE, 0);
    gad = make(INTEGER_KIND, gad, &ng, ZGID_AHIUNIT, 330, 40, 40, "AHI unit", PLACETEXT_LEFT,
               GTIN_Number, (ULONG)g_cfg.ahiunit, GTIN_MaxChars, 1, TAG_IGNORE, 0);
    gad = make(CYCLE_KIND, gad, &ng, ZGID_MUSIC, 104, 56, 150, "Music", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)music_labels, GTCY_Active, (ULONG)g_cfg.music, TAG_IGNORE, 0);
    gad = make(STRING_KIND, gad, &ng, ZGID_MHIDRV, 104, 72, 262, "MHI driver", PLACETEXT_LEFT,
               GTST_String, (ULONG)g_cfg.mhidrv, GTST_MaxChars, sizeof(g_cfg.mhidrv) - 1, TAG_IGNORE, 0);
    gad = make(BUTTON_KIND, gad, &ng, ZGID_MHIBR, 372, 71, 68, "Browse", 0,
               TAG_IGNORE, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    gad = make(CHECKBOX_KIND, gad, &ng, ZGID_SHOWFPS, 104, 88, 26, "Show FPS", PLACETEXT_LEFT,
               GTCB_Checked, (ULONG)g_cfg.showfps, TAG_IGNORE, 0, TAG_IGNORE, 0);
    gad = make(CYCLE_KIND, gad, &ng, ZGID_FPSCAP, 330, 88, 110, "FPS cap", PLACETEXT_LEFT,
               GTCY_Labels, (ULONG)cap_labels, GTCY_Active, (ULONG)g_cfg.fpscap, TAG_IGNORE, 0);
    gad = make(BUTTON_KIND, gad, &ng, ZGID_PLAY, 10, 128, 100, "Play", 0,
               TAG_IGNORE, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    gad = make(BUTTON_KIND, gad, &ng, ZGID_DETAILS, 174, 128, 100, "Details", 0,
               GA_Disabled, TRUE, TAG_IGNORE, 0, TAG_IGNORE, 0);
    gad = make(BUTTON_KIND, gad, &ng, ZGID_QUIT, 340, 128, 100, "Quit", 0,
               TAG_IGNORE, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    if (!gad) goto cleanup;

    g_win = OpenWindowTags(NULL,
                           WA_Title,       (LONG)"ZZQuake3  -  (c) 2026 Xanxi",
                           WA_Left,        40,
                           WA_Top,         40,
                           WA_InnerWidth,  ZQ_WIN_W,
                           WA_InnerHeight, ZQ_WIN_H,
                           WA_PubScreen,   (LONG)pub,
                           WA_Gadgets,     (LONG)glist,
                           WA_IDCMP,       IDCMP_CLOSEWINDOW | IDCMP_REFRESHWINDOW |
                                           IDCMP_ACTIVEWINDOW | BUTTONIDCMP | STRINGIDCMP |
                                           CYCLEIDCMP | INTEGERIDCMP | CHECKBOXIDCMP,
                           WA_AutoAdjust,  TRUE,
                           WA_Flags,       WFLG_DRAGBAR | WFLG_DEPTHGADGET |
                                           WFLG_CLOSEGADGET | WFLG_ACTIVATE,
                           TAG_DONE);
    if (!g_win) goto cleanup;
    GT_RefreshWindow(g_win, NULL);
    g_font = OpenFont(&topaz);

    g_shown[ZGID_START] = g_cfg.start;
    g_ghosted[ZGID_DETAILS] = TRUE;
    update_all();

    while (running) {
        struct IntuiMessage *msg;
        WaitPort(g_win->UserPort);
        while ((msg = GT_GetIMsg(g_win->UserPort))) {
            ULONG cls = msg->Class;
            struct Gadget *g = (struct Gadget *)msg->IAddress;
            int changed = 0;
            GT_ReplyIMsg(msg);

            if (cls == IDCMP_CLOSEWINDOW) {
                running = 0;
            } else if (cls == IDCMP_REFRESHWINDOW) {
                GT_BeginRefresh(g_win);
                GT_EndRefresh(g_win, TRUE);
                draw_status();
            } else if (cls == IDCMP_ACTIVEWINDOW) {
                changed = 1;                     /* files may have been added meanwhile */
            } else if (cls == IDCMP_GADGETUP) {
                int id = g->GadgetID;
                switch (id) {
                case ZGID_RES:   g_cfg.res = (int)cycle_get(ZGID_RES); changed = 1; break;
                case ZGID_PROF:  g_cfg.profile = (int)cycle_get(ZGID_PROF); changed = 1; break;
                case ZGID_START: g_cfg.start = (int)cycle_get(ZGID_START); changed = 1; break;
                case ZGID_SOUND: g_cfg.sound = (int)cycle_get(ZGID_SOUND); changed = 1; break;
                case ZGID_MUSIC: g_cfg.music = (int)cycle_get(ZGID_MUSIC); changed = 1; break;
                case ZGID_FPSCAP: g_cfg.fpscap = (int)cycle_get(ZGID_FPSCAP); changed = 1; break;
                case ZGID_AHIUNIT: case ZGID_MHIDRV: case ZGID_SHOWFPS:
                    changed = 1;                 /* read_texts() below */
                    break;
                case ZGID_MHIBR:
                    read_texts();
                    if (ask_mhi(g_cfg.mhidrv, sizeof(g_cfg.mhidrv)))
                        string_set(ZGID_MHIDRV, g_cfg.mhidrv);
                    changed = 1;
                    break;
                case ZGID_PLAY:
                    run_game();
                    break;
                case ZGID_DETAILS:
                    show_details();
                    break;
                case ZGID_QUIT:
                    running = 0;
                    break;
                default:
                    break;
                }
            }
            if (changed && running) {
                read_texts();
                update_all();
            }
        }
    }

    read_texts();
    zq_fix(&g_cfg);
    tooltypes_save();

cleanup:
    if (g_win) CloseWindow(g_win);
    if (g_font) CloseFont(g_font);
    if (glist) FreeGadgets(glist);
    if (vi) FreeVisualInfo(vi);
    if (pub) UnlockPubScreen(NULL, pub);
    if (IconBase) CloseLibrary(IconBase);
    if (AslBase) CloseLibrary(AslBase);
    if (GadToolsBase) CloseLibrary(GadToolsBase);
    if (GfxBase_g) CloseLibrary(GfxBase_g);
    if (IntuitionBase_g) CloseLibrary(IntuitionBase_g);
    return 0;
}
