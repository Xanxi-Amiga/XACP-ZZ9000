/*
 * harness3.c - host harness for the ZZCPS3 Core1 blob (tests only).
 *
 * It links the REAL blob sources (the FBNeo CPS-3 driver and SH-2 core, the framework part of
 * zz3_burn.cpp, the board glue, ROM store, sound output, video conversion, and the command / frame
 * logic of zzc_main.c, included below) and replaces only what cannot exist under qemu-arm user
 * mode: the MMU, the caches and the PMU counter. The absolute addresses of the memory plan are
 * mapped with mmap, so nothing is re-pointed. It then plays the launcher's part:
 *   - protocol: magic, unknown game, wrong catalog fingerprint, every catalog entry accepted and
 *     its driver present in the blob;
 *   - transfer of the files of one set (named as in the catalog, read from the given drawer),
 *     in reverse order and in uneven chunks, each one identified by size and CRC32;
 *   - START, then frames with a scripted player 1 (from frame 901: coin, start, light punch),
 *     the Picasso96 buffers of the launcher's 640 x 224 mode handed in turn, the PCM ring read as
 *     AHI does (stereo);
 *   - the settings memory: NV_PUT before START, NV_GET at the end;
 *   - output: the driver's 16-bit picture and the converted 640 x 224 screen every N frames
 *     (PPM), the sound as a WAV file, the counters of the blob.
 * The files must be supplied: no ROM is part of ZZCPS3. tests/run_host_test.sh builds it with
 * ZZ3_SYNTH and the CRC check off and runs it on the synthetic set of tests/make_synth_cps3.py,
 * whose program draws known colours, plays a known sound and follows player 1's button 1: the
 * harness then checks the picture (driver frame and converted screen), the input and the sound.
 *
 * usage: qemu-arm harness3.elf <rom drawer> <output drawer> <frames> [set] [every] [nv in|-] [nv out|-]
 *        nv in: a settings file given to the board before START; nv out: written at the end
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
int zz3_driver_select(const char *name);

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

static unsigned char *load(const char *dir, const char *name, zzc_u32 size)
{
    char path[512];
    unsigned char *p = malloc(size);
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "rb");
    if (!f || !p || fread(p, 1, size, f) != size) { printf("cannot read %s\n", path); exit(2); }
    fclose(f);
    return p;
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

#ifdef ZZ3_SYNTH
/* ---- what the synthetic program (tests/make_synth_cps3.py) must show ---- */
#define C_BLUE  0x001Fu                     /* 15-bit picture colours (xRRRRRGGGGGBBBBB) */
#define C_GREEN 0x03E0u
#define C_RED   0x7C00u
static zzc_u32 scr_px(zzc_u32 base, zzc_u32 x, zzc_u32 y) { return ((const zzc_u32 *)base)[y * SCR_W + x] & 0xFFFFFFu; }
static void check_synth(zzc_u32 f, zzc_u32 shown)
{
    const zzc_u16 *p = zzc_video_frame();
    zzc_u32 w = zzc_video_frame_width();
    if (f == 30u) {
        CHECK(w == 384u, "synthetic: width %u", (unsigned)w);
        CHECK(p[0] == C_BLUE && p[223u * w + 383u] == C_BLUE, "synthetic: background %04x", (unsigned)p[0]);
        CHECK(p[80u * w + 80u] == C_GREEN && p[87u * w + 87u] == C_GREEN && p[79u * w + 80u] == C_BLUE &&
              p[80u * w + 88u] == C_BLUE, "synthetic: text tile at 80..87 %04x %04x", (unsigned)p[80u * w + 80u],
              (unsigned)p[87u * w + 87u]);
        /* screen: source 80 -> columns 133, 134 (a a b c c), source 87 -> 145, 146 */
        CHECK(scr_px(shown, 10u, 10u) == 0x0000FFu && scr_px(shown, 133u, 80u) == 0x00FF00u &&
              scr_px(shown, 146u, 87u) == 0x00FF00u && scr_px(shown, 132u, 80u) == 0x0000FFu &&
              scr_px(shown, 147u, 87u) == 0x0000FFu, "synthetic: converted screen %06x %06x %06x",
              (unsigned)scr_px(shown, 10u, 10u), (unsigned)scr_px(shown, 133u, 80u), (unsigned)scr_px(shown, 132u, 80u));
    }
    if (f == 45u) CHECK(p[0] == C_RED, "synthetic: button 1 not seen (background %04x)", (unsigned)p[0]);
    if (f == 70u) CHECK(p[0] == C_BLUE, "synthetic: button 1 still seen (background %04x)", (unsigned)p[0]);
}
#endif

/* ---- the colour tables and the 384 -> 640 line rule, against a plain computation ---- */
static void check_video_rules(void)
{
    zzc_u32 v, bad = 0;
    for (v = 0; v < 0x8000u; v++) {
        zzc_u32 r = (v >> 10) & 31u, g = (v >> 5) & 31u, b = v & 31u;
        zzc_u32 want = 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 3) | (g >> 2)) << 8) | ((b << 3) | (b >> 2));
        if (zzc_video_colour((zzc_u16)v) != want) bad++;
    }
    CHECK(bad == 0, "colour tables: %u of 32768 colours wrong", (unsigned)bad);
}

int main(int argc, char **argv)
{
    const char *romdir = argc > 1 ? argv[1] : ".";
    const char *outdir = argc > 2 ? argv[2] : ".";
    zzc_u32 frames = argc > 3 ? (zzc_u32)atoi(argv[3]) : 600u;
    const char *set = argc > 4 ? argv[4] : "sfiii3";
    zzc_u32 every = argc > 5 ? (zzc_u32)atoi(argv[5]) : 100u;
    const zzc_game_t *g = zzc_game_by_set(set);
    const char *nv_in = argc > 6 ? argv[6] : "-", *nv_out = argc > 7 ? argv[7] : "-";
    zzc_u32 f, i, last_ready = 0, buf = 0, rd = 0, nsamp = 0, shown = VRAM_BASE, ch, nv_len = 0;
    int peak = 0, peak_l = 0, peak_r = 0;
    static unsigned char nv[ZZC_NV_MAX];
    FILE *wav;
    static const zzc_u32 sizes[4] = { 0x10000u, 0x7FFEu, 0x2u, 0xFFFEu };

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
    CHECK(ZZC_SH(ZZC_SH_MAGIC) == 0x5A435033u && ZZC_SH(ZZC_SH_VERSION) == ZZC_VERSION, "magic / version");
    CHECK(ZZC_SH(ZZC_SH_PACE_PERIOD) == 11185778u, "frame period %u", (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD));
    CHECK(ZZC_SH(ZZC_SH_RATE_ACTIVE) == 5960u, "frame rate x100 %u", (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE));
    ZZC_SH(ZZC_SH_GAME_ID) = 0x00001601u;                       /* not a catalog id */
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
        CHECK(zz3_driver_select(zzc_catalog[i].engine), "entry %s: no driver %s", zzc_catalog[i].set,
              zzc_catalog[i].engine);
    }

    /* ---- transfer, reverse order, uneven chunks ---- */
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g);
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_DIP_A) == g->dip_default[0] && ZZC_SH(ZZC_SH_DIP_B) == g->dip_default[1],
          "ROM_BEGIN, switch defaults %02x %02x", (unsigned)ZZC_SH(ZZC_SH_DIP_A), (unsigned)ZZC_SH(ZZC_SH_DIP_B));
    for (i = g->nroms; i-- > 0;) {
        zzc_u32 size = (zzc_u32)g->roms[i].size, off = 0, k = i;
        unsigned char *d = load(romdir, g->roms[i].name, size);
        if (file_begin(size, i) != 0) { printf("FILE_BEGIN rejected: %u\n", (unsigned)i); return 2; }
        while (off < size) {
            zzc_u32 n = sizes[k++ & 3u];
            if (n > size - off) n = size - off;
            if (send_chunk(off, d + off, n) != 0) { printf("chunk rejected: file %u\n", (unsigned)i); return 2; }
            off += n;
        }
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "file %s not identified (CRC %08x)",
              g->roms[i].name, (unsigned)ZZC_SH(ZZC_SH_ROM_CRC));
        CHECK(memcmp(g_zzc_store + g->roms[i].base, d, size) == 0, "file %s not stored as received", g->roms[i].name);
        free(d);
    }
    CHECK(ZZC_SH(ZZC_SH_ROM_FILES_OK) == g->nroms, "entries filled %u", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK));
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    printf("store: %u files, %u bytes, CRC32 %08x\n", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK),
           (unsigned)g->store_size, (unsigned)ZZC_SH(ZZC_SH_ROM_STORE_CRC));
    if (g_fail) return 1;

    /* ---- settings memory: wrong CRC refused, then the bytes for the board ---- */
#ifdef ZZ3_SYNTH
    nv_len = 512u;
    for (i = 0; i < nv_len; i++) nv[i] = (unsigned char)(i * 7u + 3u);
#else
    if (strcmp(nv_in, "-") != 0) {
        FILE *nf = fopen(nv_in, "rb");
        if (!nf) { printf("cannot read %s\n", nv_in); return 2; }
        nv_len = (zzc_u32)fread(nv, 1, sizeof(nv), nf);
        fclose(nf);
    }
#endif
    if (nv_len != 0u) {
        memcpy((void *)ZZC_ARM_STAGE, nv, nv_len);
        ZZC_SH(ZZC_SH_NV_LEN) = nv_len;
        ZZC_SH(ZZC_SH_NV_CRC) = 0x12345678u;
        cmd(ZZC_CMD_NV_PUT);
        CHECK(ZZC_SH(ZZC_SH_NV_STATE) == 2u, "settings with a wrong CRC must be refused");
        ZZC_SH(ZZC_SH_NV_CRC) = zzc_crc32_update(0xFFFFFFFFu, nv, nv_len) ^ 0xFFFFFFFFu;
        cmd(ZZC_CMD_NV_PUT);
        CHECK(ZZC_SH(ZZC_SH_NV_STATE) == 0u, "settings refused");
    }

    /* ---- run, playing the launcher's part ---- */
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
    printf("START: driver memory %u bytes, SH-2 PC after reset %08x\n", (unsigned)ZZC_SH(ZZC_SH_ARENA_USED),
           (unsigned)ZZC_SH(ZZC_SH_RESET_PC));
    CHECK(ZZC_SH(ZZC_SH_NV_STATE) == (nv_len ? 1u : 0u), "settings state %u", (unsigned)ZZC_SH(ZZC_SH_NV_STATE));
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;
    ch = ZZC_SH(ZZC_SH_PCM_CHANNELS);
    CHECK(ch == 2u, "PCM channels %u", (unsigned)ch);
    wav = open_out(outdir, "sound.wav");
    fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, wav);
    wav_u32(wav, 16u); wav_u16(wav, 1u); wav_u16(wav, ch); wav_u32(wav, 22050u); wav_u32(wav, 44100u * ch);
    wav_u16(wav, 2u * ch); wav_u16(wav, 16u);
    fwrite("data\0\0\0\0", 1, 8, wav);
    for (f = 0; f < frames; f++) {
        zzc_u32 t = f % 600u, p1 = 0;
#ifdef ZZ3_SYNTH
        if (f >= 40u && f < 50u) p1 |= ZZC_IN_B1;
        (void)t;
#else
        if (f > 900u && t < 4u) p1 |= ZZC_IN_COIN;
        if (f > 900u && t >= 60u && t < 64u) p1 |= ZZC_IN_START;
        if (f > 900u && (t % 20u) < 3u) p1 |= ZZC_IN_B1;
#endif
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
                if (v > peak) peak = v;
                if ((k++ & 1u) == 0u) { if (v > peak_l) peak_l = v; } else if (v > peak_r) peak_r = v;
                rd = (rd + 2u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
#ifdef ZZ3_SYNTH
        check_synth(f, shown);
#endif
        if (every != 0u && (f % every) == every - 1u) {
            dump_frame(outdir, f + 1u);
            dump_screen(outdir, f + 1u, shown);
        }
    }
    nsamp /= ch;
    fseek(wav, 4, SEEK_SET); wav_u32(wav, 36u + 2u * ch * nsamp);
    fseek(wav, 40, SEEK_SET); wav_u32(wav, 2u * ch * nsamp);
    fclose(wav);
    zzc_machine_publish();
    zzc_snd_publish();
    printf("frames %u  pictures %u  width %u  sound samples %u peak L %d R %d  SH-2 PC %08x  driver messages %u\n",
           (unsigned)ZZC_SH(ZZC_SH_FRAME), (unsigned)ZZC_SH(ZZC_SH_C3_RENDERS), (unsigned)ZZC_SH(ZZC_SH_C3_WIDTH),
           (unsigned)nsamp, peak_l, peak_r, (unsigned)ZZC_SH(ZZC_SH_CPU_PC), (unsigned)ZZC_SH(ZZC_SH_C3_MESSAGES));
    printf("character DMAs %u\n", (unsigned)ZZC_SH(ZZC_SH_C3_DMA_COUNT));
#ifndef ZZ3_SYNTH
    if (frames >= 1000u) CHECK(ZZC_SH(ZZC_SH_C3_DMA_COUNT) != 0u, "no character DMA counted in %u frames", (unsigned)frames);
#endif
    /* ---- settings memory back ---- */
    cmd(ZZC_CMD_NV_GET);
    {
        zzc_u32 n = ZZC_SH(ZZC_SH_NV_LEN);
        const unsigned char *st = (const unsigned char *)ZZC_ARM_STAGE;
        CHECK(n == 512u, "settings memory: %u bytes", (unsigned)n);
        CHECK(n <= ZZC_NV_MAX && (zzc_crc32_update(0xFFFFFFFFu, st, n) ^ 0xFFFFFFFFu) == ZZC_SH(ZZC_SH_NV_CRC), "settings CRC");
        printf("settings memory: %u bytes, CRC32 %08x\n", (unsigned)n, (unsigned)ZZC_SH(ZZC_SH_NV_CRC));
#ifdef ZZ3_SYNTH
        {   /* the synthetic program never writes it; the board reset clears the high byte of words 0x11
               and 0x29 (FBNeo: the 4:3 / wide switch) */
            zzc_u32 bad = 0;
            for (i = 0; i < 512u && n == 512u; i++)
                if (st[i] != nv[i] && i != 0x11u * 2u + 1u && i != 0x29u * 2u + 1u) bad++;
            CHECK(bad == 0u, "settings memory: %u bytes differ from those given", (unsigned)bad);
        }
#else
        if (strcmp(nv_out, "-") != 0 && n != 0u) {
            FILE *nf = fopen(nv_out, "wb");
            if (nf) { fwrite(st, 1, n, nf); fclose(nf); }
        }
#endif
    }
    CHECK(ZZC_SH(ZZC_SH_C3_RENDERS) == ZZC_SH(ZZC_SH_FRAME), "pictures %u for %u frames",
          (unsigned)ZZC_SH(ZZC_SH_C3_RENDERS), (unsigned)ZZC_SH(ZZC_SH_FRAME));
#ifdef ZZ3_SYNTH
    CHECK(frames < 100u || (peak_l > 2000 && peak_r > 2000), "synthetic: sound peak L %d R %d", peak_l, peak_r);
    CHECK(ZZC_SH(ZZC_SH_CPU_PC) >= 0x06000300u && ZZC_SH(ZZC_SH_CPU_PC) < 0x06002000u,
          "synthetic: SH-2 PC %08x outside the program", (unsigned)ZZC_SH(ZZC_SH_CPU_PC));
#endif
#ifdef ZZ3_SYNTH
    /* ---- frame skip: pacing on, and the clock pushed two frames ahead before every frame, so
            that every picture is late: three are left out, the fourth is drawn, and so on ---- */
    {
        zzc_u32 fr0 = ZZC_SH(ZZC_SH_FRAME), pic0 = ZZC_SH(ZZC_SH_C3_RENDERS), k;
#define NEXT_BUFFER() do { if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) { last_ready = ZZC_SH(ZZC_SH_FRAME_READY); \
        buf = (buf + 1u) % 3u; ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF; ZZC_SH(ZZC_SH_RENDER_SEQ)++; } } while (0)
        ZZC_SH(ZZC_SH_RUN_FLAGS) = 0u;
        g_next_deadline = g_fake_pmu + g_zzc_pace_period;
        for (k = 0; k < 12u; k++) { g_fake_pmu += 2u * g_zzc_pace_period; run_one_frame(); NEXT_BUFFER(); }
        CHECK(ZZC_SH(ZZC_SH_FRAME) == fr0 + 12u, "skip: %u frames run", (unsigned)(ZZC_SH(ZZC_SH_FRAME) - fr0));
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_SKIP_RUN_MAX) == 3u && ZZC_SH(ZZC_SH_C3_RENDERS) == pic0 + 3u,
              "skip: %u skipped, longest run %u, %u pictures", (unsigned)ZZC_SH(ZZC_SH_SKIPPED),
              (unsigned)ZZC_SH(ZZC_SH_SKIP_RUN_MAX), (unsigned)(ZZC_SH(ZZC_SH_C3_RENDERS) - pic0));
        /* frames on time: every picture is drawn again */
        for (k = 0; k < 4u; k++) { run_one_frame(); NEXT_BUFFER(); }
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_C3_RENDERS) == pic0 + 7u, "skip: on time, %u skipped, %u pictures",
              (unsigned)ZZC_SH(ZZC_SH_SKIPPED), (unsigned)(ZZC_SH(ZZC_SH_C3_RENDERS) - pic0));
        /* late again with the option noskip: nothing is left out */
        ZZC_SH(ZZC_SH_RUN_FLAGS) = ZZC_RUNF_NO_SKIP;
        for (k = 0; k < 4u; k++) { g_fake_pmu += 2u * g_zzc_pace_period; run_one_frame(); NEXT_BUFFER(); }
        CHECK(ZZC_SH(ZZC_SH_SKIPPED) == 9u && ZZC_SH(ZZC_SH_C3_RENDERS) == pic0 + 11u, "noskip: %u skipped, %u pictures",
              (unsigned)ZZC_SH(ZZC_SH_SKIPPED), (unsigned)(ZZC_SH(ZZC_SH_C3_RENDERS) - pic0));
        CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING, "skip: status %x", (unsigned)ZZC_SH(ZZC_SH_STATUS));
        printf("frame skip: %u of %u late pictures left out, longest run %u\n", (unsigned)ZZC_SH(ZZC_SH_SKIPPED), 12u,
               (unsigned)ZZC_SH(ZZC_SH_SKIP_RUN_MAX));
    }
#endif
    printf(g_fail ? "HARNESS: %d FAILURE(S)\n" : "HARNESS: OK\n", g_fail);
    return g_fail ? 1 : 0;
}
