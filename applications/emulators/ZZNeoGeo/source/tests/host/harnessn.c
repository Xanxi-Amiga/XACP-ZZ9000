/*
 * harnessn.c - host harness for the ZZNeoGeo Core1 blob (tests only).
 *
 * It links the REAL blob sources (the FBNeo Neo Geo driver with its YM2610, the Cyclone 68000
 * and CZ80 behind FBNeo's interfaces, the framework part of zzn_burn.cpp, the board glue, ROM
 * store, sound output, video conversion, and the command / frame logic of zzc_main.c, included
 * below) and replaces only what cannot exist under qemu-arm user mode: the MMU, the caches and
 * the PMU counter. The absolute addresses of the memory plan are mapped with mmap, so nothing is
 * re-pointed. It then plays the launcher's part:
 *   - protocol: magic, unknown game, wrong catalog fingerprint, every catalog entry accepted and
 *     its driver present in the blob;
 *   - transfer of the files of one set (the game's from the game drawer, the BIOS files from the
 *     BIOS drawer), in reverse order and in uneven chunks, each one identified by size and CRC32;
 *     a file of no entry is reported and set aside; COMMIT refused while the 68000 BIOS chosen is
 *     missing, accepted once it is there;
 *   - START, then frames with a scripted player 1 (from frame 1400: coin, start, then right and
 *     button A), the Picasso96 buffers of the launcher's 640 x 224 mode handed in turn, the PCM
 *     ring read as AHI does (stereo); the Amiga date given to the board clock;
 *   - the backup memory: NV_PUT before START (wrong CRC refused), NV_GET at the end;
 *   - the frame skip rule (pacing on, the clock pushed ahead);
 *   - output: the driver's 16-bit picture and the converted 640 x 224 screen every N frames
 *     (PPM), the sound as a WAV file, the counters of the blob.
 * The ROM files must be supplied: no ROM is part of ZZNeoGeo.
 *
 * usage: qemu-arm harnessn.elf <game drawer> <BIOS drawer> <output drawer> <frames> [set] [every]
 *                              [bios index] [nv in|-] [nv out|-]
 * ASCII only.
 */
#define zzc_core1_main zzc_core1_main_blob     /* the bare-metal entry is not used on the host */
#include "../../arm/zzc_main.c"
#undef zzc_core1_main

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char _bss_start, _bss_end, _zzc_stack_bottom, _zzc_stack_top;

/* ---- replaced hardware ------------------------------------------------------------------ */
static zzc_u32 g_fake_pmu;
zzc_u32 zzc_pmu_cycles(void) { g_fake_pmu += 20000u; return g_fake_pmu; }
void zzc_pmu_enable(void) { }
void zzc_pmu_events(zzc_u32 *v) { int i; for (i = 0; i < ZZC_PMU_NEV; i++) v[i] = g_fake_pmu / (zzc_u32)(i + 2); }
int g_zzc_l2_fix = 1;
zzc_u32 zzc_mmu_par(zzc_u32 a) { return (a >= ZZC_ARM_ARENA_LIMIT && a < 0x40000000u) ? 1u : ((a & 0xFFFFF000u) | 0xD4u); }
zzc_u32 zzc_l2_enabled(void) { return 1u; }
zzc_u32 zzc_actlr_one_way(int on) { return on ? 0x147u : 0x47u; }
void mmu_init(void) { }
void zz_install_vectors(void) { }
void mmu_set_wbwa(zzc_u32 addr, zzc_u32 len) { (void)addr; (void)len; }
zzc_u32 mmu_get_desc(zzc_u32 addr) { (void)addr; return 0; }
void dcache_clean_range(void *addr, zzc_u32 len) { (void)addr; (void)len; }
void dcache_inval_range(void *addr, zzc_u32 len) { (void)addr; (void)len; }

static long sys_mmap_fixed(unsigned long addr, unsigned long len)
{
    register long r0 __asm__("r0") = (long)addr;
    register long r1 __asm__("r1") = (long)len;
    register long r2 __asm__("r2") = 3;            /* PROT_READ | PROT_WRITE */
    register long r3 __asm__("r3") = 0x32;         /* MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED */
    register long r4 __asm__("r4") = -1;
    register long r5 __asm__("r5") = 0;
    register long r7 __asm__("r7") = 192;          /* mmap2 */
    __asm__ volatile("svc 0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5), "r"(r7) : "memory");
    return r0;
}

#define VRAM_BASE  0x02000000u
#define SCR_W      640u
#define SCR_H      224u                 /* the launcher's 640 x 224 buffer, doubled by the card */
#define VRAM_PITCH (SCR_W * 4u)
#define VRAM_BUF   (VRAM_PITCH * SCR_H)

const zzc_u16 *zzc_video_frame(void);
zzc_u32 zzc_video_frame_width(void);
zzc_u32 zzc_video_colour(zzc_u16 p);
int zzn_driver_select(const char *name);

static int g_fail;
#define CHECK(cond, ...) do { if (!(cond)) { g_fail++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static void cmd(zzc_u32 c)
{
    ZZC_SH(ZZC_SH_COMMAND) = c;
    ZZC_SH(ZZC_SH_CMD_SEQ)++;
    process_command(c);
    ZZC_SH(ZZC_SH_ACK_SEQ) = ZZC_SH(ZZC_SH_CMD_SEQ);
}

static int file_begin(zzc_u32 size, zzc_u32 hint)
{
    ZZC_SH(ZZC_SH_ROM_LENGTH) = size;
    ZZC_SH(ZZC_SH_ROM_HINT) = hint;
    cmd(ZZC_CMD_FILE_BEGIN);
    return (int)ZZC_SH(ZZC_SH_ERROR);
}

static int send_chunk(zzc_u32 off, const unsigned char *data, zzc_u32 len)
{
    memcpy((void *)ZZC_ARM_STAGE, data, len);
    ZZC_SH(ZZC_SH_ROM_OFFSET) = off;
    ZZC_SH(ZZC_SH_ROM_LENGTH) = len;
    cmd(ZZC_CMD_FILE_CHUNK);
    return (int)ZZC_SH(ZZC_SH_ERROR);
}

static const char *g_dirs[2];
static unsigned char *load(const char *name, zzc_u32 size)
{
    char path[512];
    unsigned char *p = malloc(size);
    FILE *f = 0;
    int d;
    for (d = 0; d < 2 && !f; d++) {
        snprintf(path, sizeof(path), "%s/%s", g_dirs[d], name);
        f = fopen(path, "rb");
    }
    if (!f || !p || fread(p, 1, size, f) != size) { printf("cannot read %s\n", name); exit(2); }
    fclose(f);
    return p;
}

static const zzc_u32 sizes[4] = { 0x10000u, 0x7FFEu, 0x2u, 0xFFFEu };

/* one file, in uneven chunks; returns the number of entries it filled */
static zzc_u32 send_file(const unsigned char *d, zzc_u32 size, zzc_u32 hint)
{
    zzc_u32 off = 0, k = hint;
    if (file_begin(size, hint) != 0) { printf("FILE_BEGIN rejected: %u\n", (unsigned)hint); exit(2); }
    while (off < size) {
        zzc_u32 n = sizes[k++ & 3u];
        if (n > size - off) n = size - off;
        if (send_chunk(off, d + off, n) != 0) { printf("chunk rejected: file %u\n", (unsigned)hint); exit(2); }
        off += n;
    }
    cmd(ZZC_CMD_FILE_END);
    return ZZC_SH(ZZC_SH_ROM_MATCHES);
}

static FILE *open_out(const char *dir, const char *name)
{
    char path[512];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); exit(2); }
    return f;
}

/* the driver's picture, 5-bit components expanded as the blob does */
static void dump_frame(const char *dir, zzc_u32 frame)
{
    char name[64];
    const zzc_u16 *p = zzc_video_frame();
    zzc_u32 w = zzc_video_frame_width(), i;
    FILE *f;
    snprintf(name, sizeof(name), "f%05u.ppm", (unsigned)frame);
    f = open_out(dir, name);
    fprintf(f, "P6 %u %u 255\n", (unsigned)w, (unsigned)ZZC_SRC_H);
    for (i = 0; i < w * ZZC_SRC_H; i++) {
        zzc_u32 c = zzc_video_colour(p[i]);
        unsigned char rgb[3];
        rgb[0] = (unsigned char)(c >> 16); rgb[1] = (unsigned char)(c >> 8); rgb[2] = (unsigned char)c;
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void dump_screen(const char *dir, zzc_u32 frame, zzc_u32 base)
{
    char name[64];
    const zzc_u32 *p = (const zzc_u32 *)base;
    zzc_u32 i;
    FILE *f;
    snprintf(name, sizeof(name), "s%05u.ppm", (unsigned)frame);
    f = open_out(dir, name);
    fprintf(f, "P6 %u %u 255\n", (unsigned)SCR_W, (unsigned)SCR_H);
    for (i = 0; i < SCR_W * SCR_H; i++) {
        unsigned char rgb[3];
        rgb[0] = (unsigned char)(p[i] >> 16); rgb[1] = (unsigned char)(p[i] >> 8); rgb[2] = (unsigned char)p[i];
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void wav_u32(FILE *f, zzc_u32 v) { fputc((int)(v & 255u), f); fputc((int)((v >> 8) & 255u), f); fputc((int)((v >> 16) & 255u), f); fputc((int)(v >> 24), f); }
static void wav_u16(FILE *f, zzc_u32 v) { fputc((int)(v & 255u), f); fputc((int)((v >> 8) & 255u), f); }


/* ---- the colour tables against a plain computation of RRRRRGGGGGGBBBBB ---- */
static void check_video_rules(void)
{
    zzc_u32 v, bad = 0;
    for (v = 0; v < 0x10000u; v++) {
        zzc_u32 r = v >> 11, g = (v >> 5) & 63u, b = v & 31u;
        zzc_u32 want = 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
        if (zzc_video_colour((zzc_u16)v) != want) bad++;
    }
    CHECK(bad == 0, "colour tables: %u of 65536 colours wrong", (unsigned)bad);
}

/* ---- the converted screen against the picture: every pixel twice, black bands for 304 ---- */
static void check_screen(zzc_u32 shown)
{
    const zzc_u16 *p = zzc_video_frame();
    const zzc_u32 *s = (const zzc_u32 *)shown;
    zzc_u32 w = zzc_video_frame_width(), band = (640u - 2u * w) / 2u, x, y, bad = 0;
    for (y = 0; y < SCR_H; y++)
        for (x = 0; x < 640u; x++) {
            zzc_u32 want = (x < band || x >= 640u - band) ? 0xFF000000u : zzc_video_colour(p[y * w + (x - band) / 2u]);
            if (s[y * 640u + x] != want) bad++;
        }
    CHECK(bad == 0, "screen: %u pixels differ from the picture (width %u)", (unsigned)bad, (unsigned)w);
}

int main(int argc, char **argv)
{
    const char *outdir = argc > 3 ? argv[3] : ".";
    zzc_u32 frames = argc > 4 ? (zzc_u32)atoi(argv[4]) : 600u;
    const char *set = argc > 5 ? argv[5] : "mslug";
    zzc_u32 every = argc > 6 ? (zzc_u32)atoi(argv[6]) : 100u;
    int bios = argc > 7 ? atoi(argv[7]) : -1;
    const char *nv_in = argc > 8 ? argv[8] : "-", *nv_out = argc > 9 ? argv[9] : "-";
    const zzc_game_t *g = zzc_game_by_set(set);
    zzc_u32 f, i, last_ready = 0, buf = 0, rd = 0, nsamp = 0, shown = VRAM_BASE, ch, nv_len = 0, bios_entry = 0xFFFFu;
    int peak_l = 0, peak_r = 0;
    static unsigned char nv[ZZC_NV_MAX];
    FILE *wav;

    g_dirs[0] = argc > 1 ? argv[1] : ".";
    g_dirs[1] = argc > 2 ? argv[2] : ".";
    if (sys_mmap_fixed(ZZC_ARM_SHARED, 0x1000) != (long)ZZC_ARM_SHARED ||
        sys_mmap_fixed(ZZC_ARM_STAGE, ZZC_STAGE_CHUNK) != (long)ZZC_ARM_STAGE ||
        sys_mmap_fixed(ZZC_ARM_PCM, ZZC_PCM_SIZE) != (long)ZZC_ARM_PCM ||
        sys_mmap_fixed(ZZC_ARM_ARENA_BASE, ZZC_ARM_ARENA_END - ZZC_ARM_ARENA_BASE) != (long)ZZC_ARM_ARENA_BASE ||
        sys_mmap_fixed(VRAM_BASE, 3u * VRAM_BUF) != (long)VRAM_BASE) {
        printf("mmap of the fixed plan failed\n");
        return 2;
    }
    if (!g) { printf("%s not in the catalog\n", set); return 2; }

    shared_defaults();
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;

    /* ---- protocol: magic, unknown id, wrong fingerprint ---- */
    cmd(ZZC_CMD_INIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "INIT error %u", (unsigned)ZZC_SH(ZZC_SH_ERROR));
    CHECK(ZZC_SH(ZZC_SH_MAGIC) == 0x5A4E454Fu && ZZC_SH(ZZC_SH_VERSION) == ZZC_VERSION, "magic / version");
    ZZC_SH(ZZC_SH_GAME_ID) = 0x0000FF01u;                       /* not a catalog id */
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_UNKNOWN, "foreign id must be unknown");
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g) ^ 1u;
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_FP, "catalog fingerprint mismatch");

    /* ---- every entry of the catalog is accepted by the blob and names a driver it has ---- */
    for (i = 0; i < (zzc_u32)zzc_catalog_count; i++) {
        cmd(ZZC_CMD_INIT);
        ZZC_SH(ZZC_SH_GAME_ID) = zzc_catalog[i].id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(&zzc_catalog[i]);
        cmd(ZZC_CMD_ROM_BEGIN);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "entry %s refused: aux %x", zzc_catalog[i].set, (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        CHECK(zzn_driver_select(zzc_catalog[i].engine), "entry %s: no driver %s", zzc_catalog[i].set,
              zzc_catalog[i].engine);
    }
    printf("catalog: %d sets accepted, frame period %u PMU cycles, %u.%02u Hz\n", zzc_catalog_count,
           (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD), (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE) / 100u,
           (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE) % 100u);
    CHECK(ZZC_SH(ZZC_SH_PACE_PERIOD) == 11264000u, "frame period %u", (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD));
    CHECK(ZZC_SH(ZZC_SH_RATE_ACTIVE) == 5919u, "frame rate x100 %u", (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE));

    /* ---- transfer: the game's files and the required BIOS files, reverse order, uneven chunks ---- */
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g);
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_DIP_A) == g->dip_default[0] && ZZC_SH(ZZC_SH_DIP_B) == g->dip_default[1],
          "ROM_BEGIN, switch defaults %02x %02x", (unsigned)ZZC_SH(ZZC_SH_DIP_A), (unsigned)ZZC_SH(ZZC_SH_DIP_B));
    if (bios >= 0) ZZC_SH(ZZC_SH_DIP_A) = (ZZC_SH(ZZC_SH_DIP_A) & ~0x3Fu) | (zzc_u32)bios;
    for (i = 0; i < g->nroms; i++)
        if (g->roms[i].kind == ZZC_RK_BIOS && g->roms[i].fba_index == 0x80u + (ZZC_SH(ZZC_SH_DIP_A) & 0x3Fu)) bios_entry = i;
    CHECK(bios_entry != 0xFFFFu, "BIOS %u is not a choice of %s", (unsigned)(ZZC_SH(ZZC_SH_DIP_A) & 0x3Fu), set);
    for (i = g->nroms; i-- > 0;) {
        zzc_u32 size = (zzc_u32)g->roms[i].size;
        unsigned char *d;
        if (g->roms[i].kind == ZZC_RK_BIOS) continue;
        d = load(g->roms[i].name, size);
        CHECK(send_file(d, size, i) == 1 && ZZC_SH(ZZC_SH_ERROR) == 0, "file %s not identified (CRC %08x)",
              g->roms[i].name, (unsigned)ZZC_SH(ZZC_SH_ROM_CRC));
        CHECK(memcmp(g_zzc_store + g->roms[i].base, d, size) == 0, "file %s not stored as received", g->roms[i].name);
        free(d);
    }
    {   /* a file of no entry: reported, set aside */
        static unsigned char junk[0x20000];
        for (i = 0; i < sizeof(junk); i++) junk[i] = (unsigned char)(i * 13u);
        CHECK(send_file(junk, sizeof(junk), 0xFFFFFFFFu) == 0 && ZZC_SH(ZZC_SH_ROM_UNMATCHED) == 1u && ZZC_SH(ZZC_SH_ERROR) == 0,
              "a foreign file must match nothing");
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_ROM_INCOMPLETE && ZZC_SH(ZZC_SH_ERROR_AUX) == 0x80000000u,
          "COMMIT without the 68000 BIOS: err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    ZZC_SH(ZZC_SH_ERROR) = 0; ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
    {
        unsigned char *d = load(g->roms[bios_entry].name, g->roms[bios_entry].size);
        CHECK(send_file(d, g->roms[bios_entry].size, bios_entry) == 1, "BIOS %s not identified", g->roms[bios_entry].name);
        free(d);
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    printf("store: %u files, %u bytes, CRC32 %08x, BIOS %s\n", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK),
           (unsigned)g->store_size, (unsigned)ZZC_SH(ZZC_SH_ROM_STORE_CRC), g->roms[bios_entry].name);
    if (g_fail) return 1;

    /* ---- backup memory: wrong CRC refused, then the bytes for the board ---- */
    if (strcmp(nv_in, "-") != 0) {
        FILE *nf = fopen(nv_in, "rb");
        if (!nf) { printf("cannot read %s\n", nv_in); return 2; }
        nv_len = (zzc_u32)fread(nv, 1, sizeof(nv), nf);
        fclose(nf);
    }
    if (nv_len != 0u) {
        memcpy((void *)ZZC_ARM_STAGE, nv, nv_len);
        ZZC_SH(ZZC_SH_NV_LEN) = nv_len;
        ZZC_SH(ZZC_SH_NV_CRC) = 0x12345678u;
        cmd(ZZC_CMD_NV_PUT);
        CHECK(ZZC_SH(ZZC_SH_NV_STATE) == 2u, "backup memory with a wrong CRC must be refused");
        ZZC_SH(ZZC_SH_NV_CRC) = zzc_crc32_update(0xFFFFFFFFu, nv, nv_len) ^ 0xFFFFFFFFu;
        cmd(ZZC_CMD_NV_PUT);
        CHECK(ZZC_SH(ZZC_SH_NV_STATE) == 0u, "backup memory refused");
    }

    /* ---- run, playing the launcher's part ---- */
    ZZC_SH(ZZC_SH_DATE) = (2026u << 16) | (12u << 8) | 19u;
    ZZC_SH(ZZC_SH_TIME) = (6u << 24) | (1u << 16) | (30u << 8) | 0u;
    ZZC_SH(ZZC_SH_DATE_SET) = 1u;
    ZZC_SH(ZZC_SH_P96_W) = SCR_W;
    ZZC_SH(ZZC_SH_P96_H) = SCR_H;
    ZZC_SH(ZZC_SH_P96_PITCH) = VRAM_PITCH;
    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE;
    ZZC_SH(ZZC_SH_RENDER_SEQ) = 1;
    ZZC_SH(ZZC_SH_P96_ENABLE) = 1;
    ZZC_SH(ZZC_SH_RUN_FLAGS) = ZZC_RUNF_NO_PACE;
    cmd(ZZC_CMD_START);
    if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
        printf("START failed: status %x error %u aux %08x\n", (unsigned)ZZC_SH(ZZC_SH_STATUS),
               (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        return 2;
    }
    check_video_rules();                       /* the tables are built by START (zzc_video_reset) */
    printf("START: driver memory %u bytes (peak %u), 68000 PC after reset %06x, System %02x\n",
           (unsigned)ZZC_SH(ZZC_SH_ARENA_USED), (unsigned)ZZC_SH(ZZC_SH_NG_ARENA_PEAK),
           (unsigned)ZZC_SH(ZZC_SH_RESET_PC), (unsigned)ZZC_SH(ZZC_SH_DIP_A));
    CHECK(ZZC_SH(ZZC_SH_NV_STATE) == (nv_len ? 1u : 0u), "backup memory state %u", (unsigned)ZZC_SH(ZZC_SH_NV_STATE));
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;
    ch = ZZC_SH(ZZC_SH_PCM_CHANNELS);
    CHECK(ch == 2u, "PCM channels %u", (unsigned)ch);
    wav = open_out(outdir, "sound.wav");
    fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, wav);
    wav_u32(wav, 16u); wav_u16(wav, 1u); wav_u16(wav, ch); wav_u32(wav, 22050u); wav_u32(wav, 44100u * ch);
    wav_u16(wav, 2u * ch); wav_u16(wav, 16u);
    fwrite("data\0\0\0\0", 1, 8, wav);
    for (f = 0; f < frames; f++) {
        zzc_u32 p1 = 0;
        int t = (int)f - 1400;
        if ((t >= 0 && t < 8) || (t >= 40 && t < 48)) p1 |= ZZC_IN_COIN;
        if (t >= 120 && t < 128) p1 |= ZZC_IN_START;
        if (t >= 400 && ((t / 90) % 3) != 2) p1 |= ZZC_IN_RIGHT;
        if (t >= 400 && (t % 14) < 4) p1 |= ZZC_IN_B1;
        if (t >= 400 && (t % 150) < 6) p1 |= ZZC_IN_B2;
        ZZC_SH(ZZC_SH_INPUT_P1) = p1;
        run_one_frame();
        if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
            printf("stopped at frame %u: status %x error %u aux %08x pc %08x\n", (unsigned)f,
                   (unsigned)ZZC_SH(ZZC_SH_STATUS), (unsigned)ZZC_SH(ZZC_SH_ERROR),
                   (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX), (unsigned)ZZC_SH(ZZC_SH_CPU_PC));
            g_fail++;
            break;
        }
        if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {      /* "PAN", then hand the next buffer */
            last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
            shown = ZZC_SH(ZZC_SH_P96_BASE);
            buf = (buf + 1u) % 3u;
            ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
            ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        }
        {   /* AHI's part: S16 LE, left then right */
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE), k = 0;
            while (rd != wr) {
                zzc_u8 *r = (zzc_u8 *)ZZC_ARM_PCM + rd;
                int v = (short)(r[0] | (r[1] << 8));
                fputc(r[0], wav); fputc(r[1], wav);
                nsamp++;
                if (v < 0) v = -v;
                if ((k++ & 1u) == 0u) { if (v > peak_l) peak_l = v; } else if (v > peak_r) peak_r = v;
                rd = (rd + 2u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
        if (every != 0u && (f % every) == every - 1u) {
            dump_frame(outdir, f + 1u);
            dump_screen(outdir, f + 1u, shown);
            check_screen(shown);
        }
    }
    nsamp /= ch;
    fseek(wav, 4, SEEK_SET); wav_u32(wav, 36u + 2u * ch * nsamp);
    fseek(wav, 40, SEEK_SET); wav_u32(wav, 2u * ch * nsamp);
    fclose(wav);
    zzc_machine_publish();
    zzc_snd_publish();
    printf("frames %u  pictures %u  width %u  sound samples %u peak L %d R %d  68000 PC %06x  driver messages %u\n",
           (unsigned)ZZC_SH(ZZC_SH_FRAME), (unsigned)ZZC_SH(ZZC_SH_NG_RENDERS), (unsigned)ZZC_SH(ZZC_SH_NG_WIDTH),
           (unsigned)nsamp, peak_l, peak_r, (unsigned)ZZC_SH(ZZC_SH_CPU_PC), (unsigned)ZZC_SH(ZZC_SH_NG_MESSAGES));
    CHECK(ZZC_SH(ZZC_SH_NG_RENDERS) == ZZC_SH(ZZC_SH_FRAME), "pictures %u for %u frames",
          (unsigned)ZZC_SH(ZZC_SH_NG_RENDERS), (unsigned)ZZC_SH(ZZC_SH_FRAME));
    CHECK(frames < 1200u || (peak_l > 1000 && peak_r > 1000), "sound peak L %d R %d", peak_l, peak_r);
    CHECK(ZZC_SH(ZZC_SH_SAME_PC_FRAMES) < 600u, "the 68000 seems stuck at %06x", (unsigned)ZZC_SH(ZZC_SH_CPU_PC));

    /* ---- backup memory back ---- */
    cmd(ZZC_CMD_NV_GET);
    {
        zzc_u32 n = ZZC_SH(ZZC_SH_NV_LEN);
        const unsigned char *st = (const unsigned char *)ZZC_ARM_STAGE;
        int mvs = (ZZC_SH(ZZC_SH_DIP_A) & 0x3Fu) < 15u || (ZZC_SH(ZZC_SH_DIP_A) & 0x3Fu) > 16u;
        CHECK(!mvs || n == 0x10000u, "backup memory: %u bytes", (unsigned)n);
        CHECK(n <= ZZC_NV_MAX && (zzc_crc32_update(0xFFFFFFFFu, st, n) ^ 0xFFFFFFFFu) == ZZC_SH(ZZC_SH_NV_CRC), "backup memory CRC");
        printf("backup memory: %u bytes, CRC32 %08x\n", (unsigned)n, (unsigned)ZZC_SH(ZZC_SH_NV_CRC));
        if (strcmp(nv_out, "-") != 0 && n != 0u) {
            FILE *nf = fopen(nv_out, "wb");
            if (nf) { fwrite(st, 1, n, nf); fclose(nf); }
        }
    }

    /* ---- frame skip: pacing on, and the clock pushed two frames ahead before every frame, so
            that every picture is late: three are left out, the fourth is drawn, and so on ---- */
    {
        zzc_u32 fr0 = ZZC_SH(ZZC_SH_FRAME), pic0, k;
#define NEXT_BUFFER() do { if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) { last_ready = ZZC_SH(ZZC_SH_FRAME_READY); \
        buf = (buf + 1u) % 3u; ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF; ZZC_SH(ZZC_SH_RENDER_SEQ)++; } } while (0)
        zzc_machine_publish();
        pic0 = ZZC_SH(ZZC_SH_NG_RENDERS);
        ZZC_SH(ZZC_SH_RUN_FLAGS) = 0u;
        g_next_deadline = g_fake_pmu + g_zzc_pace_period;
        for (k = 0; k < 12u; k++) { g_fake_pmu += 2u * g_zzc_pace_period; run_one_frame(); NEXT_BUFFER(); }
        zzc_machine_publish();
        CHECK(ZZC_SH(ZZC_SH_FRAME) == fr0 + 12u, "skip: %u frames run", (unsigned)(ZZC_SH(ZZC_SH_FRAME) - fr0));
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_SKIP_RUN_MAX) == 3u && ZZC_SH(ZZC_SH_NG_RENDERS) == pic0 + 3u,
              "skip: %u skipped, longest run %u, %u pictures", (unsigned)ZZC_SH(ZZC_SH_SKIPPED),
              (unsigned)ZZC_SH(ZZC_SH_SKIP_RUN_MAX), (unsigned)(ZZC_SH(ZZC_SH_NG_RENDERS) - pic0));
        /* frames on time: every picture is drawn again */
        g_next_deadline = g_fake_pmu + g_zzc_pace_period;
        for (k = 0; k < 4u; k++) { run_one_frame(); NEXT_BUFFER(); }
        zzc_machine_publish();
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_NG_RENDERS) == pic0 + 7u, "skip: on time, %u skipped, %u pictures",
              (unsigned)ZZC_SH(ZZC_SH_SKIPPED), (unsigned)(ZZC_SH(ZZC_SH_NG_RENDERS) - pic0));
        /* late again with the option noskip: nothing is left out */
        ZZC_SH(ZZC_SH_RUN_FLAGS) = ZZC_RUNF_NO_SKIP;
        for (k = 0; k < 4u; k++) { g_fake_pmu += 2u * g_zzc_pace_period; run_one_frame(); NEXT_BUFFER(); }
        zzc_machine_publish();
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_NG_RENDERS) == pic0 + 11u, "noskip: %u skipped, %u pictures",
              (unsigned)ZZC_SH(ZZC_SH_SKIPPED), (unsigned)(ZZC_SH(ZZC_SH_NG_RENDERS) - pic0));
        CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING, "skip: status %x", (unsigned)ZZC_SH(ZZC_SH_STATUS));
        printf("frame skip: %u of %u late pictures left out, longest run %u\n", (unsigned)ZZC_SH(ZZC_SH_SKIPPED), 12u,
               (unsigned)ZZC_SH(ZZC_SH_SKIP_RUN_MAX));
    }
    printf(g_fail ? "HARNESS: %d FAILURE(S)\n" : "HARNESS: OK\n", g_fail);
    return g_fail ? 1 : 0;
}
