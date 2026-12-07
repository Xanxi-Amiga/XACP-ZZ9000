/*
 * zzq3data.c - ZZQuake3: prepare the Quake III Arena data on a Windows PC.
 *
 * One program, nothing to install: double-click it (it looks for the Steam
 * and GOG installations of Quake III Arena), or drop the Quake III folder
 * (or its baseq3 folder) on it.  It checks baseq3/pak0.pk3 to pak8.pk3,
 * copies them to ZZQuake3_data/baseq3 next to the program, and encodes
 * the music tracks of the paks (the WAV files of their music folder) to
 * ZZQuake3_data/baseq3/music, one MP3 each (22050 Hz stereo, 96 kbit/s, the
 * files ZZQuake3 plays).  Copy that
 * baseq3 folder next to ZZQuake3 on the Amiga.
 *
 * Nothing is downloaded and the source files are only read.  Team Arena
 * (missionpack) is not used.
 *
 * Built with LAME 3.100 (libmp3lame, LGPL 2) and miniz (MIT), see
 * README.txt.  Also builds on Linux for the tests (no registry there).
 *
 * Copyright (C) 2026 Xanxi.  GPL version 2 or later.  ASCII only.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <unistd.h>
#define MKDIR(p) mkdir(p, 0755)
#endif
#include "miniz.h"
#include "lame/lame.h"

#define RETAIL_PAK0_SIZE 479493658L
#ifndef DEMO_PAK0_MAX                      /* the tests build with a smaller limit */
#define DEMO_PAK0_MAX    100000000L
#endif
#define PATHLEN          1024

static const int pak_files[9] = { 3539, 26, 148, 4, 272, 7, 64, 4, 9 };   /* 1.32 point release */
static int interactive = 1;                                               /* wait for Enter at the end */

static void finish(int code)
{
#ifdef _WIN32
    if (interactive) {
        printf("\nPress Enter to close this window.");
        fflush(stdout);
        getchar();
    }
#endif
    exit(code);
}

static void fail(const char *fmt, const char *a)
{
    printf("\nERROR: ");
    printf(fmt, a);
    printf("\n");
    finish(1);
}

static long file_size(const char *p)
{
    struct stat st;
    if (stat(p, &st) != 0 || !(st.st_mode & S_IFREG)) return -1;
    return (long)st.st_size;
}

static int is_dir(const char *p)
{
    struct stat st;
    return stat(p, &st) == 0 && (st.st_mode & S_IFDIR);
}

static void join(char *out, const char *dir, const char *name)
{
    size_t n = strlen(dir);
    snprintf(out, PATHLEN, "%s%s%s", dir, (n && dir[n - 1] != '/' && dir[n - 1] != '\\') ? "/" : "", name);
}

/* baseq3 holding pak0.pk3: the folder itself or its baseq3 (Windows is not case sensitive;
   on Linux, for the tests, both cases are tried) */
static int find_baseq3(const char *root, char *out)
{
    char p[PATHLEN];
    static const char *const sub[] = { "", "baseq3", "BASEQ3", "Baseq3" };
    int i;
    for (i = 0; i < 4; i++) {
        char d[PATHLEN];
        if (sub[i][0]) join(d, root, sub[i]); else snprintf(d, sizeof d, "%s", root);
        join(p, d, "pak0.pk3");
        if (file_size(p) >= 0) { strcpy(out, d); return 1; }
        join(p, d, "PAK0.PK3");
        if (file_size(p) >= 0) { strcpy(out, d); return 1; }
    }
    return 0;
}

static int pak_path(const char *baseq3, int i, char *out)
{
    char n[16];
    sprintf(n, "pak%d.pk3", i);
    join(out, baseq3, n);
    if (file_size(out) >= 0) return 1;
    sprintf(n, "PAK%d.PK3", i);
    join(out, baseq3, n);
    return file_size(out) >= 0;
}

#ifdef _WIN32
/* ---- Steam and GOG, from the registry ---------------------------------------- */

static int reg_string(HKEY root, const char *key, const char *value, char *out, DWORD size)
{
    HKEY h;
    DWORD type, n = size;
    int ok = 0;
    if (RegOpenKeyExA(root, key, 0, KEY_READ | KEY_WOW64_32KEY, &h) == ERROR_SUCCESS) {
        if (RegQueryValueExA(h, value, NULL, &type, (BYTE *)out, &n) == ERROR_SUCCESS && type == REG_SZ && n < size) {
            out[n] = 0;
            ok = 1;
        }
        RegCloseKey(h);
    }
    return ok;
}

static int try_root(const char *root, char *baseq3)
{
    if (!is_dir(root)) return 0;
    if (find_baseq3(root, baseq3)) { printf("Found Quake III Arena in %s\n", root); return 1; }
    return 0;
}

/* each library of libraryfolders.vdf ("path" lines), then the Steam folder itself */
static int find_steam(char *baseq3)
{
    char steam[PATHLEN], vdf[PATHLEN], line[PATHLEN], game[PATHLEN];
    FILE *f;
    if (!reg_string(HKEY_CURRENT_USER, "Software\\Valve\\Steam", "SteamPath", steam, sizeof steam) &&
        !reg_string(HKEY_LOCAL_MACHINE, "SOFTWARE\\Valve\\Steam", "InstallPath", steam, sizeof steam))
        return 0;
    join(game, steam, "steamapps/common/Quake 3 Arena");
    if (try_root(game, baseq3)) return 1;
    join(vdf, steam, "steamapps/libraryfolders.vdf");
    f = fopen(vdf, "r");
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        char *k = strstr(line, "\"path\""), *a, *b, lib[PATHLEN], *s, *d;
        if (!k) continue;
        a = strchr(k + 6, '"');
        if (!a) continue;
        b = strchr(a + 1, '"');
        if (!b) continue;
        /* "D:\\SteamLibrary": the vdf doubles the backslashes */
        for (s = a + 1, d = lib; s < b && d < lib + sizeof lib - 1; s++) {
            if (s[0] == '\\' && s[1] == '\\') s++;
            *d++ = *s;
        }
        *d = 0;
        join(game, lib, "steamapps/common/Quake 3 Arena");
        if (try_root(game, baseq3)) { fclose(f); return 1; }
    }
    fclose(f);
    return 0;
}

/* GOG: HKLM\SOFTWARE\GOG.com\Games\<id>, gameName "Quake III ...", value "path" */
static int find_gog(char *baseq3)
{
    HKEY h;
    char name[256], key[512], game[PATHLEN], path[PATHLEN];
    DWORD i, n;
    int found = 0;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\GOG.com\\Games", 0, KEY_READ | KEY_WOW64_32KEY, &h) != ERROR_SUCCESS)
        return 0;
    for (i = 0; !found; i++) {
        n = sizeof name;
        if (RegEnumKeyExA(h, i, name, &n, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
        snprintf(key, sizeof key, "SOFTWARE\\GOG.com\\Games\\%s", name);
        if (reg_string(HKEY_LOCAL_MACHINE, key, "gameName", game, sizeof game) && strstr(game, "Quake III") &&
            reg_string(HKEY_LOCAL_MACHINE, key, "path", path, sizeof path))
            found = try_root(path, baseq3);
    }
    RegCloseKey(h);
    return found;
}

static int find_default(char *baseq3)
{
    static const char *const dirs[] = {
        "C:/Program Files (x86)/Steam/steamapps/common/Quake 3 Arena",
        "C:/Program Files/Steam/steamapps/common/Quake 3 Arena",
        "C:/GOG Games/Quake III", "C:/GOG Games/Quake III Arena",
        "C:/Program Files (x86)/GOG Galaxy/Games/Quake III",
        "D:/SteamLibrary/steamapps/common/Quake 3 Arena", "D:/GOG Games/Quake III", NULL };
    int i;
    for (i = 0; dirs[i]; i++)
        if (try_root(dirs[i], baseq3)) return 1;
    return 0;
}
#endif

/* ---- checks and copies --------------------------------------------------------- */

static void check_paks(const char *baseq3, char paks[9][PATHLEN])
{
    int i, missing = 0;
    long s0;
    for (i = 0; i < 9; i++)
        if (!pak_path(baseq3, i, paks[i])) { paks[i][0] = 0; missing++; }
    if (!paks[0][0]) fail("pak0.pk3 not found in %s", baseq3);
    if (missing == 8)
        fail("Only pak0.pk3 in %s: a CD installation without the 1.32 point release.\n"
             "Install the Quake III Arena 1.32 point release (pak1.pk3 to pak8.pk3, free from\n"
             "id Software, also offered by ioquake3.org as \"patch data\"), then run this again.", baseq3);
    for (i = 1; i < 9; i++)
        if (!paks[i][0]) { char n[16]; sprintf(n, "pak%d.pk3", i); fail("Missing %s (1.32 point release)", n); }
    s0 = file_size(paks[0]);
    if (s0 < DEMO_PAK0_MAX)
        fail("pak0.pk3 is too small: this is the demo, or a damaged file (%s).\nZZQuake3 needs the full game.", paks[0]);
    if (s0 != RETAIL_PAK0_SIZE)
        printf("Warning: pak0.pk3 is %ld bytes, the full game has %ld.\n", s0, RETAIL_PAK0_SIZE);
    for (i = 0; i < 9; i++) {
        mz_zip_archive z;
        memset(&z, 0, sizeof z);
        if (!mz_zip_reader_init_file(&z, paks[i], 0)) fail("%s is not a valid pk3 (zip) file.", paks[i]);
        if ((int)mz_zip_reader_get_num_files(&z) != pak_files[i])
            printf("Warning: pak%d.pk3 holds %u files, the 1.32 release has %d.\n", i,
                   (unsigned)mz_zip_reader_get_num_files(&z), pak_files[i]);
        mz_zip_reader_end(&z);
    }
}

static void copy_file(const char *src, const char *dst)
{
    static unsigned char buf[1 << 20];
    FILE *in = fopen(src, "rb"), *out;
    size_t n;
    if (!in) fail("Cannot read %s", src);
    out = fopen(dst, "wb");
    if (!out) fail("Cannot write %s", dst);
    while ((n = fread(buf, 1, sizeof buf, in)) > 0)
        if (fwrite(buf, 1, n, out) != n) fail("Cannot write %s (disk full?)", dst);
    fclose(in);
    if (fclose(out) != 0) fail("Cannot write %s (disk full?)", dst);
}

/* ---- music ---------------------------------------------------------------------- */

struct track { char name[64]; int pak; unsigned index; };

static unsigned rd16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned long rd32(const unsigned char *p) { return p[0] | (p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24); }

/* 16-bit PCM WAV -> MP3 22050 Hz stereo 96 kbit/s; 0 on success */
static int encode_wav(const unsigned char *w, size_t len, const char *dst, const char **why)
{
    size_t pos = 12, pcm_len = 0;
    const unsigned char *pcm = NULL;
    unsigned ch = 0, bits = 0;
    unsigned long rate = 0, frames, done;
    lame_global_flags *gf;
    FILE *out;
    static unsigned char mp3[1 << 16];
    int n;

    if (len < 12 || memcmp(w, "RIFF", 4) || memcmp(w + 8, "WAVE", 4)) { *why = "not a WAV file"; return 1; }
    while (pos + 8 <= len) {
        unsigned long sz = rd32(w + pos + 4);
        if (!memcmp(w + pos, "fmt ", 4) && sz >= 16 && pos + 8 + 16 <= len) {
            if (rd16(w + pos + 8) != 1) { *why = "not PCM"; return 1; }
            ch = rd16(w + pos + 10);
            rate = rd32(w + pos + 12);
            bits = rd16(w + pos + 22);
        } else if (!memcmp(w + pos, "data", 4)) {
            pcm = w + pos + 8;
            pcm_len = sz;
            if (pcm_len > len - (pos + 8)) pcm_len = len - (pos + 8);
            break;
        }
        pos += 8 + sz + (sz & 1);
    }
    if (!pcm || (ch != 1 && ch != 2) || bits != 16 || !rate) { *why = "not 16-bit mono or stereo PCM"; return 1; }

    gf = lame_init();
    if (!gf) { *why = "LAME"; return 1; }
    lame_set_in_samplerate(gf, (int)rate);
    lame_set_num_channels(gf, 2);
    lame_set_out_samplerate(gf, 22050);
    lame_set_mode(gf, JOINT_STEREO);
    lame_set_brate(gf, 96);
    lame_set_VBR(gf, vbr_off);
    lame_set_quality(gf, 2);
    lame_set_bWriteVbrTag(gf, 0);
    if (lame_init_params(gf) < 0) { lame_close(gf); *why = "LAME parameters"; return 1; }
    out = fopen(dst, "wb");
    if (!out) { lame_close(gf); *why = "cannot write the MP3"; return 1; }

    frames = pcm_len / (2 * ch);
    for (done = 0; done < frames; ) {
        static short l[4096], r[4096];
        unsigned long k, m = frames - done > 4096 ? 4096 : frames - done;
        for (k = 0; k < m; k++) {
            const unsigned char *s = pcm + (done + k) * 2 * ch;
            l[k] = (short)rd16(s);
            r[k] = ch == 2 ? (short)rd16(s + 2) : l[k];
        }
        n = lame_encode_buffer(gf, l, r, (int)m, mp3, sizeof mp3);
        if (n < 0 || fwrite(mp3, 1, (size_t)n, out) != (size_t)n) { fclose(out); lame_close(gf); *why = "encoding"; return 1; }
        done += m;
    }
    n = lame_encode_flush(gf, mp3, sizeof mp3);
    if (n > 0) fwrite(mp3, 1, (size_t)n, out);
    lame_close(gf);
    if (fclose(out) != 0) { *why = "cannot write the MP3 (disk full?)"; return 1; }
    return 0;
}

static int make_music(char paks[9][PATHLEN], const char *musicdir, double *bytes)
{
    static struct track t[64];
    int nt = 0, i, made = 0;
    unsigned j;
    char dst[PATHLEN];

    /* later paks override earlier ones, as in the game */
    for (i = 0; i < 9; i++) {
        mz_zip_archive z;
        memset(&z, 0, sizeof z);
        if (!mz_zip_reader_init_file(&z, paks[i], 0)) continue;
        for (j = 0; j < mz_zip_reader_get_num_files(&z); j++) {
            char f[256], low[256];
            size_t k, L;
            int x;
            mz_zip_reader_get_filename(&z, j, f, sizeof f);
            for (k = 0; f[k] && k < sizeof low - 1; k++) low[k] = (char)tolower((unsigned char)(f[k] == '\\' ? '/' : f[k]));
            low[k] = 0;
            L = strlen(low);
            if (strncmp(low, "music/", 6) || L < 11 || strcmp(low + L - 4, ".wav") || strchr(low + 6, '/')) continue;
            low[L - 4] = 0;
            if (strlen(low + 6) >= sizeof t[0].name) continue;
            for (x = 0; x < nt && strcmp(t[x].name, low + 6); x++) ;
            if (x == nt) { if (nt == 64) continue; nt++; }
            strcpy(t[x].name, low + 6);
            t[x].pak = i;
            t[x].index = j;
        }
        mz_zip_reader_end(&z);
    }
    if (!nt) { printf("Warning: no music/*.wav in the paks.\n"); return 0; }
    for (i = 0; i < nt; i++) {
        mz_zip_archive z;
        size_t len;
        void *w;
        const char *why = "";
        char fname[80];
        memset(&z, 0, sizeof z);
        snprintf(fname, sizeof fname, "%.60s.mp3", t[i].name);
        join(dst, musicdir, fname);
        if (file_size(dst) > 0) { printf("  kept     music/%s\n", fname); *bytes += file_size(dst); made++; continue; }
        if (!mz_zip_reader_init_file(&z, paks[t[i].pak], 0)) continue;
        w = mz_zip_reader_extract_to_heap(&z, t[i].index, &len, 0);
        mz_zip_reader_end(&z);
        if (!w) { printf("  skipped  %s: cannot read it from pak%d.pk3\n", t[i].name, t[i].pak); continue; }
        printf("  encoding music/%s ...", fname);
        fflush(stdout);
        if (encode_wav((const unsigned char *)w, len, dst, &why)) {
            printf(" skipped (%s)\n", why);
            remove(dst);
        } else {
            printf(" %ld bytes\n", file_size(dst));
            *bytes += file_size(dst);
            made++;
        }
        mz_free(w);
    }
    return made;
}

/* ---- main -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    char baseq3[PATHLEN] = "", paks[9][PATHLEN], outroot[PATHLEN], outq3[PATHLEN], music[PATHLEN], dst[PATHLEN];
    int i, a = 1, tracks;
    double total = 0, mbytes = 0;

    printf("ZZQuake3 data tool 1.0 - Quake III Arena data for ZZQuake3 (Amiga + ZZ9000)\n\n");
    if (a < argc && !strcmp(argv[a], "--batch")) { interactive = 0; a++; }

    /* the output: ZZQuake3_data next to the program (Windows), or the current folder */
#ifdef _WIN32
    {
        char exe[PATHLEN];
        char *s;
        DWORD n = GetModuleFileNameA(NULL, exe, sizeof exe);
        if (n == 0 || n >= sizeof exe) strcpy(exe, ".\\x");
        s = strrchr(exe, '\\');
        if (s) *s = 0;
        join(outroot, exe, "ZZQuake3_data");
    }
#else
    strcpy(outroot, "ZZQuake3_data");
#endif
    if (a + 1 < argc && !strcmp(argv[a], "--out")) { snprintf(outroot, sizeof outroot, "%s", argv[a + 1]); a += 2; }

    if (a < argc) {
        if (!is_dir(argv[a])) fail("Not a folder: %s", argv[a]);
        if (!find_baseq3(argv[a], baseq3)) fail("No baseq3\\pak0.pk3 in %s", argv[a]);
    } else {
#ifdef _WIN32
        if (!find_steam(baseq3) && !find_gog(baseq3) && !find_default(baseq3))
#endif
            fail("%s", "Quake III Arena was not found (Steam or GOG).\n"
                       "Drop the Quake III folder (the one holding baseq3) on this program.");
    }
    printf("Data: %s\n", baseq3);
    check_paks(baseq3, paks);

    MKDIR(outroot);
    join(outq3, outroot, "baseq3");
    MKDIR(outq3);
    join(music, outq3, "music");
    MKDIR(music);
    if (!is_dir(music)) fail("Cannot create %s", music);

    printf("\nCopying the paks to %s\n", outq3);
    for (i = 0; i < 9; i++) {
        char n[16];
        long s = file_size(paks[i]);
        sprintf(n, "pak%d.pk3", i);
        join(dst, outq3, n);
        if (file_size(dst) == s) printf("  kept     %s\n", n);
        else { printf("  copying  %s (%ld bytes)\n", n, s); fflush(stdout); copy_file(paks[i], dst); }
        total += s;
    }
    printf("\nMaking the MP3 music (LAME, 22050 Hz stereo, 96 kbit/s)\n");
    tracks = make_music(paks, music, &mbytes);

    printf("\nDone: %s\n", outq3);
    printf("  pak0.pk3 to pak8.pk3: %.1f MB\n", total / 1e6);
    printf("  music: %d MP3 files, %.1f MB\n", tracks, mbytes / 1e6);
    printf("Copy this baseq3 folder to the Amiga, into the ZZQuake3 drawer,\n"
           "next to ZZQuake3 and zzq3.bin.\n");
    finish(0);
    return 0;
}
