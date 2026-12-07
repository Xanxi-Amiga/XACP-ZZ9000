/*
 * zzq3gui_test.c - test of zzq3gui_logic.c (ZZQuake3GUI), outside the
 * Amiga. Built and run by zzq3gui_test.py (m68k-linux-gnu-gcc -m68020,
 * qemu-m68k). Not part of the GUI.
 *
 * The drawer of the GUI and LIBS: are a table of files (name, size);
 * the window gives the same kind of function on the Amiga (Lock +
 * Examine). Each command line is printed as "CMD <name> <line>" for the
 * Python side, which splits it as the Amiga start-up code does and
 * looks every option up in the launcher.
 *
 * ASCII only.
 */
#include <stdio.h>
#include <string.h>
#include "zzq3gui_logic.h"

struct ff { const char *name; long size; };
static const struct ff *g_files;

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

static long fsize(void *ctx, const char *path)
{
    int i;
    (void)ctx;
    for (i = 0; g_files[i].name; i++)
        if (ieq(g_files[i].name, path)) return g_files[i].size;
    return ZQ_ABSENT;
}

static int fails, checks;
static void expect(int ok, const char *what)
{
    checks++;
    printf("  %-4s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}

#define PAKS \
    { "PROGDIR:baseq3/pak0.pk3", 479493658 }, { "PROGDIR:baseq3/pak1.pk3", 2240 }, \
    { "PROGDIR:baseq3/pak2.pk3", 1300 }, { "PROGDIR:baseq3/pak3.pk3", 600 }, \
    { "PROGDIR:baseq3/pak4.pk3", 25600 }, { "PROGDIR:baseq3/pak5.pk3", 3700 }, \
    { "PROGDIR:baseq3/pak6.pk3", 1900 }, { "PROGDIR:baseq3/pak7.pk3", 800 }, \
    { "PROGDIR:baseq3/pak8.pk3", 2900000 }

static const struct ff full[] = {
    { "PROGDIR:ZZQuake3", 180000 }, { "PROGDIR:ZZQuake3GUI", 30000 },
    { "PROGDIR:" ZQ_BLOB, 1105136 }, PAKS,
    { "PROGDIR:baseq3/music", ZQ_DRAWER },
    { "LIBS:MHI/mhiamiblaster.library", 4000 }, { "Work:MHI/mhiamigus.library", 3000 },
    { NULL, 0 }
};
static const struct ff full800[] = {
    { "PROGDIR:ZZQuake3", 180000 }, { "PROGDIR:" ZQ_BLOB800, 1105296 }, PAKS,
    { "PROGDIR:baseq3/music", ZQ_DRAWER }, { NULL, 0 }
};
static const struct ff no_launcher[] = { { "PROGDIR:" ZQ_BLOB, 1 }, PAKS, { NULL, 0 } };
static const struct ff no_blob[] = { { "PROGDIR:ZZQuake3", 1 }, PAKS, { NULL, 0 } };
static const struct ff no_data[] = { { "PROGDIR:ZZQuake3", 1 }, { "PROGDIR:" ZQ_BLOB, 1 }, { NULL, 0 } };
static const struct ff no_pak8[] = {
    { "PROGDIR:ZZQuake3", 1 }, { "PROGDIR:" ZQ_BLOB, 1 },
    { "PROGDIR:baseq3/pak0.pk3", 479493658 }, { "PROGDIR:baseq3/pak1.pk3", 1 },
    { "PROGDIR:baseq3/pak2.pk3", 1 }, { "PROGDIR:baseq3/pak3.pk3", 1 }, { "PROGDIR:baseq3/pak4.pk3", 1 },
    { "PROGDIR:baseq3/pak5.pk3", 1 }, { "PROGDIR:baseq3/pak6.pk3", 1 }, { "PROGDIR:baseq3/pak7.pk3", 1 },
    { "PROGDIR:baseq3/music", ZQ_DRAWER }, { NULL, 0 }
};
static const struct ff no_music[] = {
    { "PROGDIR:ZZQuake3", 1 }, { "PROGDIR:" ZQ_BLOB, 1 }, PAKS,
    { "PROGDIR:baseq3/music", 1234 },             /* a file, not a drawer */
    { NULL, 0 }
};

static int check(const struct ff *f, const struct zq_cfg *c, char *msg)
{
    struct zq_fs fs = { fsize, NULL };
    int r;
    g_files = f;
    r = zq_check(c, &fs, msg, 128);
    if ((int)strlen(msg) > 53) {
        printf("  FAIL status longer than the window line (53): '%s'\n", msg);
        fails++;
    }
    return r;
}

#define L "Work:Games/ZZQuake3/ZZQuake3"

static void cmd(const char *name, const struct zq_cfg *c)
{
    char out[600];
    int  ok = zq_cmdline(c, L, out, 500);
    expect(ok, name);
    if (ok) printf("CMD %s %s\n", name, out);
}

int main(void)
{
    struct zq_cfg c, d;
    char msg[128], tt[300];
    int  i, r;

    printf("[defaults]\n");
    zq_defaults(&c);
    expect(c.res == ZQ_640 && c.profile == ZQ_NORMAL && c.sound == ZQ_AHI
           && c.music == ZQ_MMP3 && !c.showfps && c.start == ZQ_GAME && c.ahiunit == 0,
           "640, Normal, AHI unit 0, MP3 (XACP), no FPS counter, Game");
    r = check(full, &c, msg);
    printf("    status: %s\n", msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 640x480, Normal, AHI, MP3 (XACP)"), "ready");
    cmd("defaults", &c);

    printf("[rules]\n");
    d = c; d.start = ZQ_TIMEDEMO;
    expect(!zq_sound_used(&d) && !zq_music_used(&d) && !zq_ahiunit_used(&d) && !zq_mhi_used(&d), "timedemo: sound, music and unit ghosted");
    d = c; d.sound = ZQ_NOSOUND;
    expect(!zq_music_used(&d) && !zq_ahiunit_used(&d), "no sound: no music, no AHI unit");
    d = c; d.sound = ZQ_PAULA;
    expect(zq_ahiunit_used(&d), "Paula + MP3 (XACP): the AHI unit still plays the music");
    d.music = ZQ_MNONE;
    expect(!zq_ahiunit_used(&d), "Paula + no music: no AHI at all");
    d.music = ZQ_MMHI;
    expect(zq_mhi_used(&d) && !zq_ahiunit_used(&d), "Paula + MHI: driver field, no AHI unit");
    d = c; d.start = ZQ_DEMO;
    expect(zq_music_used(&d), "demo: sound and music");
    d.res = 7; d.profile = 9; d.sound = 5; d.music = 8; d.start = 4; d.ahiunit = 12;
    d.showfps = 5; d.fpscap = 9;
    zq_fix(&d);
    expect(d.res == ZQ_640 && d.profile == ZQ_NORMAL && d.sound == ZQ_AHI
           && d.music == ZQ_MMP3 && d.start == ZQ_GAME && d.ahiunit == 3 && d.showfps == 1 && d.fpscap == ZQ_CAPNONE,
           "zq_fix: every value back in range, AHI unit at most 3");
    d.ahiunit = -2; zq_fix(&d);
    expect(d.ahiunit == 0, "zq_fix: AHI unit at least 0");

    printf("[checks]\n");
    r = check(no_launcher, &c, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "Launcher"), msg);
    r = check(no_blob, &c, msg);
    expect(r == ZQ_BLOCK && strstr(msg, ZQ_BLOB), msg);
    r = check(no_data, &c, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "pak0.pk3"), msg);
    r = check(no_pak8, &c, msg);
    expect(r == ZQ_WARN && strstr(msg, "pak8.pk3"), msg);
    zq_self = "ZZQuake3";
    r = check(no_pak8, &c, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "Launcher"), "the GUI renamed ZZQuake3 is never taken for the launcher");
    zq_self = "ZZQuake3GUI";

    zq_self = "ZZQuake3GUI";
    r = check(no_music, &c, msg);
    expect(r == ZQ_WARN && strstr(msg, "baseq3/music"), msg);
    d = c; d.music = ZQ_MNONE;
    r = check(no_music, &d, msg);
    expect(r == ZQ_OK, "no music: baseq3/music not needed");
    d = c; d.res = ZQ_800;
    r = check(full, &d, msg);
    expect(r == ZQ_BLOCK && strstr(msg, ZQ_BLOB800), msg);
    r = check(full800, &d, msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 800x600, Normal, AHI, MP3 (XACP)"), msg);
    d = c; d.start = ZQ_TIMEDEMO;
    r = check(no_music, &d, msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 640x480, Normal, timedemo (silent)"), msg);
    d = c; d.music = ZQ_MMHI;
    r = check(full, &d, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "choose the MHI driver"), msg);
    strcpy(d.mhidrv, "Work:Drivers/mhiamiblaster.library");
    r = check(full, &d, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "not found: rivers/mhiamiblaster.library"), msg);
    strcpy(d.mhidrv, "Work:MHI/mhiamigus.library");
    r = check(full, &d, msg);
    expect(r == ZQ_OK, "a driver by its path, as the launcher takes it");
    strcpy(d.mhidrv, "mhimas.library");
    r = check(full, &d, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "not found"), msg);
    strcpy(d.mhidrv, "mhi$x.library");
    r = check(full, &d, msg);
    expect(r == ZQ_BLOCK && strstr(msg, "allowed"), msg);
    strcpy(d.mhidrv, "mhiamiblaster.library");
    r = check(full, &d, msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 640x480, Normal, AHI, MP3 (MHI)"), msg);
    d.sound = ZQ_NOSOUND; d.mhidrv[0] = 0;
    r = check(full, &d, msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 640x480, Normal, no sound"), "no sound: an empty MHI field does not block");
    d = c; d.res = ZQ_320; d.profile = ZQ_QUALITY; d.sound = ZQ_PAULA;
    r = check(full, &d, msg);
    expect(r == ZQ_OK && !strcmp(msg, "Ready: 320x240, Quality, Paula, MP3 (XACP)"), msg);

    printf("[command lines]\n");
    cmd("defaults_again", &c);
    d = c; d.profile = ZQ_QUALITY; d.showfps = 1; d.ahiunit = 2;
    cmd("quality_fps_unit2", &d);
    d = c; d.res = ZQ_320; d.profile = ZQ_FAST; d.sound = ZQ_PAULA; d.music = ZQ_MNONE;
    cmd("fast320_paula_nomusic", &d);
    d = c; d.res = ZQ_800; d.profile = ZQ_QUALITY; d.showfps = 1;
    cmd("quality800_fps", &d);
    d = c; d.sound = ZQ_PAULA; d.ahiunit = 1;
    cmd("paula_mp3_unit1", &d);
    d = c; d.music = ZQ_MMHI; strcpy(d.mhidrv, "mhiamiblaster.library"); d.showfps = 1;
    cmd("mhi", &d);
    d = c; d.sound = ZQ_NOSOUND; d.music = ZQ_MMHI; d.showfps = 1;
    cmd("nosound", &d);
    d = c; d.start = ZQ_DEMO; d.showfps = 1;
    cmd("demo", &d);
    d = c; d.start = ZQ_TIMEDEMO; d.profile = ZQ_FAST; d.sound = ZQ_PAULA; d.showfps = 1; d.fpscap = ZQ_CAP20;
    cmd("timedemo", &d);
    d = c; d.music = ZQ_MNONE;
    cmd("nomusic", &d);
    d = c; d.fpscap = ZQ_CAP30;
    cmd("cap30", &d);
    d = c; d.profile = ZQ_QUALITY; d.start = ZQ_DEMO; d.fpscap = ZQ_CAP20;
    cmd("demo_cap20", &d);
    d = c; d.start = ZQ_TIMEDEMO;
    expect(!zq_cap_used(&d), "timedemo: FPS cap ghosted");
    {
        char out[600];
        expect(!zq_cmdline(&c, "Work:Q$3/ZZQuake3", out, 500), "a $ in the drawer: no command line");
        d = c; d.music = ZQ_MMHI; strcpy(d.mhidrv, "a\"b");
        expect(!zq_cmdline(&d, L, out, 500), "a quote in the MHI name: no command line");
        expect(!zq_cmdline(&c, L, out, 30), "too long for the buffer: 0");
    }

    printf("[tooltypes]\n");
    d = c; d.res = ZQ_800; d.profile = ZQ_QUALITY; d.sound = ZQ_PAULA; d.ahiunit = 2;
    d.music = ZQ_MMHI; strcpy(d.mhidrv, "mhiamiblaster.library"); d.showfps = 1; d.fpscap = ZQ_CAP20; d.start = ZQ_DEMO;
    {
        struct zq_cfg e;
        zq_defaults(&e);
        for (i = 0; i < zq_tt_count(); i++) {
            char *eq;
            expect(zq_tt_format(&d, i, tt, sizeof(tt)) && zq_tt_is_ours(tt), tt);
            eq = strchr(tt, '=');
            *eq = 0;
            zq_tt_set(&e, tt, eq + 1);
        }
        expect(e.res == d.res && e.profile == d.profile && e.sound == d.sound
               && e.ahiunit == d.ahiunit && e.music == d.music && !strcmp(e.mhidrv, d.mhidrv)
               && e.showfps == 1 && e.fpscap == ZQ_CAP20 && e.start == ZQ_GAME,
               "every setting read back from its ToolType; Start is not kept (Game)");
        zq_defaults(&e);
        zq_tt_set(&e, "graphics", "quality"); zq_tt_set(&e, "Sound", "none"); zq_tt_set(&e, "SHOWFPS", "off");
        zq_tt_set(&e, "music", "none"); zq_tt_set(&e, "RESOLUTION", "1024");
        expect(e.profile == ZQ_QUALITY && e.sound == ZQ_NOSOUND && !e.showfps && e.music == ZQ_MNONE && e.res == ZQ_640,
               "keys and values in any case; an unknown value leaves the default");
        zq_defaults(&e); zq_tt_set(&e, "MUSIC", "PAK");
        expect(e.music == ZQ_MMP3, "MUSIC=PAK is not a choice: MP3 (XACP)");
        expect(!zq_tt_is_ours("WINDOW=CON:") && !zq_tt_is_ours("STACK=16384") && !zq_tt_is_ours("(MUSIC=MHI)")
               && !zq_tt_is_ours("DREAMCAST"), "other ToolTypes are not ours");
        expect(zq_tt_is_ours("DISPLAY=WINDOW") && zq_tt_is_ours("BOTS=YES") && zq_tt_is_ours("GAMEJIT=NO"),
               "keys of earlier windows are ours: dropped when the icon is saved");
        expect(zq_tt_count() == 8, "8 ToolTypes");
    }

    printf("[details]\n");
    {
        static const char log[] =
            "Log: T:ZZQ3.log\r\n\n"
            "Starting ZZQuake3 1.0. Esc opens the menu; Ctrl+Esc or Ctrl+C quits. TIMEDEMO exits by itself.\n"
            "Core1 stopped with an error. See T:ZZQ3.log.\n";
        char out[400];
        int n = zq_details(log, (long)strlen(log), out, sizeof(out));
        printf("%s\n", out);
        expect(n > 0 && !strncmp(out, "Log: T:ZZQ3.log\n", 16) && strstr(out, "Core1 stopped") && !strchr(out, '\r')
               && strstr(out, "\nStarting ZZQuake3 1.0. Esc opens the menu; Ctrl+Esc or Ctrl+C quits. TIM\n"),
               "Details: every line, cut at 72 characters, no CR");
    }

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
