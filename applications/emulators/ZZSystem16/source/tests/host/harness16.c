/*
 * harness16.c - host regression harness for the ZZSystem16 Core1 blob (tests only).
 *
 * It links the REAL blob sources (Cyclone, CZ80, the FB Alpha System 16 driver and its framework,
 * ROM store, sound output, video conversion, and the command / frame logic of zzc_main.c,
 * included below) and replaces only what cannot exist under qemu-arm user mode: the MMU, the
 * caches and the PMU counter. The absolute addresses of the memory plan are mapped with mmap, so
 * nothing is re-pointed. It then plays the launcher on the synthetic set built by
 * tests/make_synth_s16.py (catalog entry "altbeast", CRC check off: files matched on the hint),
 * and checks what the synthetic program (tests/synth16/prog.c) reports in work RAM, what the Z80
 * received, the picture and the sound.
 *
 * usage: qemu-arm harness16.elf <rom directory> <output directory> [frames]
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

#define VRAM_BASE 0x02000000u
#define VRAM_PITCH (ZZC_SCREEN_W * 4u)
#define VRAM_BUF   (VRAM_PITCH * ZZC_SCREEN_H)

/* the driver's memory (sys16.h) */
extern unsigned char *System16Ram, *System16Z80Ram;
extern int System16SoundLatch;
int zzs_test_decrypt_flags(void);       /* video_equiv.cpp: protection flags of the driver run */

extern int System16VideoEnable;
const zzc_u16 *zzc_video_index_frame(void);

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

static void dump(const char *dir, const char *name, const void *p, zzc_u32 n)
{
    char path[512];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); exit(2); }
    fwrite(p, 1, n, f);
    fclose(f);
}

/* work RAM word of the synthetic program (host-order words, base 0xFFC000) */
static zzc_u16 res(zzc_u32 off) { return *(zzc_u16 *)(void *)(System16Ram + off); }

/* FB Alpha System16CalcPalette for a palette word (normal entry) */
static zzc_u32 s16_argb(zzc_u32 c)
{
    zzc_u32 r = (c & 0x00Fu) << 1, g = (c & 0x0F0u) >> 2, b = (c & 0xF00u) >> 7;
    if (c & 0x1000u) r |= 1u;
    if (c & 0x2000u) g |= 2u;
    if (c & 0x8000u) g |= 1u;
    if (c & 0x4000u) b |= 1u;
    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

/* ---- one run of the synthetic System 18 board (the "shdancer" set, tests/make_synth_s16.py,
   z80_program_18): load, start with the given RUN_FLAGS, run, sort the sound into the phases of
   the program and keep a hash of each frame (its sound, the Z80 RAM, the cycles of both CPUs) ---- */
extern int nSystem16CyclesDone[4];
extern int nBurnSoundLen;
typedef struct {
    zzc_u32 frames, count60, switch_at, loud_at;
    zzc_u32 n_ym, n_pcm, x_ym, x_pcm, n_loud;
    int peak_ym, peak_pcm, loud_min, loud_max;
    zzc_u32 cyc68_min, cyc68_max, len_min, len_max, nlen;
    double len_sum, rate_sum;                   /* samples per frame and production rate, from frame 10 */
    zzc_u32 hash[200];
} s18_run_t;

static void s18_run(const char *romdir, zzc_u32 flags, zzc_u32 frames18, zzc_u32 *last_ready, zzc_u32 *buf,
                    s18_run_t *r)
{
    const zzc_game_t *gs = zzc_game_by_set("shdancer");
    char dir[512];
    zzc_u32 f, i, rd;
    int lev = -1;
    memset(r, 0, sizeof(*r));
    r->loud_min = 32767; r->loud_max = -32768;
    r->cyc68_min = r->len_min = 0xFFFFFFFFu;
    snprintf(dir, sizeof(dir), "%s/shdancer", romdir);
    CHECK(gs != 0 && gs->board == ZZC_BOARD_SYS18, "shdancer: no System 18 entry");
    if (!gs) return;
    cmd(ZZC_CMD_STOP);
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_RUN_FLAGS) = flags;                 /* before ROM_BEGIN, as the launcher */
    ZZC_SH(ZZC_SH_GAME_ID) = gs->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(gs);
    cmd(ZZC_CMD_ROM_BEGIN);
    for (i = 0; i < gs->nroms; i++) {           /* files of 256 KiB: read and sent in pieces */
        static unsigned char piece[0x10000];
        zzc_u32 size = (zzc_u32)gs->roms[i].size, off = 0, n;
        char path[600];
        FILE *fp;
        snprintf(path, sizeof(path), "%s/%s", dir, gs->roms[i].name);
        fp = fopen(path, "rb");
        if (!fp) { printf("cannot read %s\n", path); exit(2); }
        file_begin(size, i);
        while (off < size) {
            n = 0x10000u > size - off ? size - off : 0x10000u;
            if (fread(piece, 1, n, fp) != n) { printf("cannot read %s\n", path); exit(2); }
            send_chunk(off, piece, n);
            off += n;
        }
        fclose(fp);
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "shdancer file %s not identified",
              gs->roms[i].name);
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "shdancer COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR),
          (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    ZZC_SH(ZZC_SH_RENDER_SEQ)++;
    ZZC_SH(ZZC_SH_INPUT_P1) = 0;
    ZZC_SH(ZZC_SH_INPUT_P2) = 0;
    cmd(ZZC_CMD_START);
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;
    rd = ZZC_SH(ZZC_SH_PCM_WRITE);
    for (f = 0; f < frames18 && f < 200u && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
        int phase;
        zzc_u32 h = 2166136261u;
        run_one_frame();
        if (ZZC_SH(ZZC_SH_FRAME_READY) != *last_ready) {
            *last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
            *buf = (*buf + 1u) % 3u;
            ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + *buf * VRAM_BUF;
            ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        }
        if (f + 1u == 60u)
            r->count60 = System16Z80Ram[0x1000] | ((zzc_u32)System16Z80Ram[0x1001] << 8);
        if (!r->switch_at && System16Z80Ram[0x1002] == 1u)
            r->switch_at = f + 1u;
        if (!r->loud_at && System16Z80Ram[0x1002] == 2u)
            r->loud_at = f + 1u;
        if (f >= 10u) {
            zzc_u32 c = (zzc_u32)nSystem16CyclesDone[0], l = (zzc_u32)nBurnSoundLen;
            if (c < r->cyc68_min) r->cyc68_min = c;
            if (c > r->cyc68_max) r->cyc68_max = c;
            if (l < r->len_min) r->len_min = l;
            if (l > r->len_max) r->len_max = l;
            r->len_sum += (double)l;
            r->rate_sum += (double)ZZC_SH(ZZC_SH_SND_RATE_HZ);
            r->nlen++;
        }
        /* phase 1: frames 20..79 (YM3438 tone); phase 2: from 10 frames after the switch to the
           loud phase; phase 3: from 5 frames after the start of the loud phase */
        phase = (f >= 20u && f < 80u) ? 1 : (r->switch_at && !r->loud_at && f >= r->switch_at + 10u) ? 2 :
                (r->loud_at && f >= r->loud_at + 5u) ? 3 : 0;
        {
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
            while (rd != wr) {
                zzc_u8 *q = (zzc_u8 *)ZZC_ARM_PCM + rd;
                int v = (short)(q[0] | (q[1] << 8)), a = v < 0 ? -v : v;
                h = (h ^ (zzc_u32)(v & 0xFFFF)) * 16777619u;
                if (phase == 3) {
                    r->n_loud++;
                    if (v < r->loud_min) r->loud_min = v;
                    if (v > r->loud_max) r->loud_max = v;
                } else if (phase) {
                    int th = phase == 1 ? 1000 : 150;
                    if (phase == 1) { r->n_ym++; if (a > r->peak_ym) r->peak_ym = a; }
                    else { r->n_pcm++; if (a > r->peak_pcm) r->peak_pcm = a; }
                    if (v > th && lev == 0) { if (phase == 1) r->x_ym++; else r->x_pcm++; lev = 1; }
                    else if (v < -th) lev = 0;
                } else {
                    lev = -1;
                }
                rd = (rd + 2u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
        for (i = 0; i < 0x800u; i++) h = (h ^ System16Z80Ram[i]) * 16777619u;
        h = (h ^ (zzc_u32)nSystem16CyclesDone[0]) * 16777619u;
        h = (h ^ (zzc_u32)nSystem16CyclesDone[1]) * 16777619u;
        r->hash[f] = h;
    }
    r->frames = f;
}

/* load a set of the synthetic ROM directory (drawer = its game) and start it */
static void load_start(const char *romdir, const char *set, const char *drawer, zzc_u32 flags)
{
    const zzc_game_t *gs = zzc_game_by_set(set);
    char dir[512];
    zzc_u32 i;
    CHECK(gs != 0, "%s: not in the catalog", set);
    if (!gs) return;
    snprintf(dir, sizeof(dir), "%s/%s", romdir, drawer);
    cmd(ZZC_CMD_STOP);
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_RUN_FLAGS) = flags;
    ZZC_SH(ZZC_SH_GAME_ID) = gs->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(gs);
    cmd(ZZC_CMD_ROM_BEGIN);
    for (i = 0; i < gs->nroms; i++) {
        static unsigned char piece[0x10000];
        zzc_u32 size = (zzc_u32)gs->roms[i].size, off = 0, n;
        char path[600];
        FILE *fp;
        snprintf(path, sizeof(path), "%s/%s", dir, gs->roms[i].name);
        fp = fopen(path, "rb");
        if (!fp) { printf("cannot read %s\n", path); exit(2); }
        file_begin(size, i);
        while (off < size) {
            n = 0x10000u > size - off ? size - off : 0x10000u;
            if (fread(piece, 1, n, fp) != n) { printf("cannot read %s\n", path); exit(2); }
            send_chunk(off, piece, n);
            off += n;
        }
        fclose(fp);
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "%s file %s not identified", set,
              gs->roms[i].name);
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "%s COMMIT err %u aux %x", set, (unsigned)ZZC_SH(ZZC_SH_ERROR),
          (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    ZZC_SH(ZZC_SH_RENDER_SEQ)++;
    ZZC_SH(ZZC_SH_INPUT_P1) = 0;
    ZZC_SH(ZZC_SH_INPUT_P2) = 0;
    cmd(ZZC_CMD_START);
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;
}

int main(int argc, char **argv)
{
    const char *romdir = argc > 1 ? argv[1] : ".";
    const char *outdir = argc > 2 ? argv[2] : ".";
    zzc_u32 frames = argc > 3 ? (zzc_u32)atoi(argv[3]) : 120u;
    const zzc_game_t *g = zzc_game_by_set("altbeast");
    zzc_u32 f, i, last_ready = 0, buf = 0, rd = 0, nsamp = 0;
    int peak = 0;
    static const zzc_u32 sizes[4] = { 0x10000u, 0x7FFEu, 0x2u, 0xFFFEu };

    if (sys_mmap_fixed(ZZC_ARM_SHARED, 0x1000) != (long)ZZC_ARM_SHARED ||
        sys_mmap_fixed(ZZC_ARM_STAGE, ZZC_STAGE_CHUNK) != (long)ZZC_ARM_STAGE ||
        sys_mmap_fixed(ZZC_ARM_PCM, ZZC_PCM_SIZE) != (long)ZZC_ARM_PCM ||
        sys_mmap_fixed(ZZC_ARM_ARENA_BASE, ZZC_ARM_ARENA_END - ZZC_ARM_ARENA_BASE) != (long)ZZC_ARM_ARENA_BASE ||
        sys_mmap_fixed(VRAM_BASE, 3u * VRAM_BUF) != (long)VRAM_BASE) {
        printf("mmap of the fixed plan failed\n");
        return 2;
    }
    if (!g) { printf("altbeast not in the catalog\n"); return 2; }

    shared_defaults();
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;

    /* ---- protocol: magic, unknown id, wrong fingerprint ---- */
    cmd(ZZC_CMD_INIT);
    CHECK(ZZC_SH(ZZC_SH_MAGIC) == 0x5A533136u && ZZC_SH(ZZC_SH_VERSION) == ZZC_VERSION, "magic / version");
    CHECK(ZZC_SH(ZZC_SH_PACE_PERIOD) == 11101048u, "frame period %u", (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD));
    ZZC_SH(ZZC_SH_GAME_ID) = 0x00000201u;                       /* a ZZCPS-2 id */
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_UNKNOWN, "foreign id must be unknown");
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g) ^ 1u;
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_FP, "catalog fingerprint mismatch");

    /* ---- every entry of the catalog is accepted by the blob and names a driver it has ---- */
    for (i = 0; i < (zzc_u32)zzc_catalog_count; i++) {
        extern int zzs_driver_select(const char *name);
        cmd(ZZC_CMD_INIT);
        ZZC_SH(ZZC_SH_GAME_ID) = zzc_catalog[i].id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(&zzc_catalog[i]);
        cmd(ZZC_CMD_ROM_BEGIN);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "entry %s refused: aux %x", zzc_catalog[i].set, (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        CHECK(zzs_driver_select(zzc_catalog[i].engine), "entry %s: no driver %s", zzc_catalog[i].set,
              zzc_catalog[i].engine);
    }

    /* ---- transfer, reverse order, uneven chunks ---- */
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g);
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_DIP_A) == 0xFDu && ZZC_SH(ZZC_SH_DIP_B) == 0xFFu,
          "ROM_BEGIN, DIP defaults %02x %02x", (unsigned)ZZC_SH(ZZC_SH_DIP_A), (unsigned)ZZC_SH(ZZC_SH_DIP_B));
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
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "file %s not identified", g->roms[i].name);
        CHECK(memcmp(g_zzc_store + g->roms[i].base, d, size) == 0, "file %s not stored as received", g->roms[i].name);
        free(d);
    }
    CHECK(ZZC_SH(ZZC_SH_ROM_FILES_OK) == g->nroms, "entries filled %u", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK));
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    if (g_fail) return 1;

    /* ---- run, playing the launcher's part ---- */
    ZZC_SH(ZZC_SH_P96_W) = ZZC_SCREEN_W;
    ZZC_SH(ZZC_SH_P96_H) = ZZC_SCREEN_H;
    ZZC_SH(ZZC_SH_P96_PITCH) = VRAM_PITCH;
    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE;
    ZZC_SH(ZZC_SH_RENDER_SEQ) = 1;
    ZZC_SH(ZZC_SH_P96_ENABLE) = 1;
    ZZC_SH(ZZC_SH_DIP_A) = 0xF5u;                                 /* lives "4" (0x04 in 0x0C) */
    ZZC_SH(ZZC_SH_INPUT_P1) = ZZC_IN_RIGHT | ZZC_IN_B1 | ZZC_IN_B3 | ZZC_IN_START;
    ZZC_SH(ZZC_SH_INPUT_P2) = ZZC_IN_UP | ZZC_IN_B2 | ZZC_IN_COIN;
    ZZC_SH(ZZC_SH_INPUT_SYS) = ZZC_SYS_SERVICE;
    cmd(ZZC_CMD_START);
    if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
        printf("START failed: status %x error %u aux %08x\n", (unsigned)ZZC_SH(ZZC_SH_STATUS),
               (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        return 2;
    }
    CHECK(ZZC_SH(ZZC_SH_ARENA_USED) > 0x100000u, "engine memory used %u", (unsigned)ZZC_SH(ZZC_SH_ARENA_USED));
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;
    for (f = 0; f < frames; f++) {
        run_one_frame();
        if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
            printf("stopped at frame %u: status %x error %u aux %08x pc %08x\n", (unsigned)f,
                   (unsigned)ZZC_SH(ZZC_SH_STATUS), (unsigned)ZZC_SH(ZZC_SH_ERROR),
                   (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX), (unsigned)ZZC_SH(ZZC_SH_M68K_PC));
            g_fail++;
            break;
        }
        if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {      /* "PAN", then hand the next buffer */
            last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
            buf = (buf + 1u) % 3u;
            ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
            ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        }
        {   /* AHI's part, mono S16 LE */
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
            while (rd != wr) {
                zzc_u8 *r = (zzc_u8 *)ZZC_ARM_PCM + rd;
                int v = (short)(r[0] | (r[1] << 8));
                nsamp++;
                if ((v < 0 ? -v : v) > peak) peak = (v < 0 ? -v : v);
                rd = (rd + 2u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
    }
    zzc_machine_publish();
    zzc_snd_publish();
    dump(outdir, "native.idx", zzc_video_index_frame(), ZZC_SRC_W * ZZC_SRC_H * 2u);
    dump(outdir, "palette.bin", zzc_machine_palette(), ZZC_PAL_ENTRIES * 4u);

    /* ---- the program's own results ---- */
    CHECK(res(0x00) + 2u >= frames && res(0x00) <= frames, "vblank interrupts %u for %u frames", res(0x00), (unsigned)frames);
    CHECK(res(0x02) + 3u >= frames, "main loop frames %u", res(0x02));
    CHECK(res(0x1E) == 0u, "unexpected 68000 exceptions %u", res(0x1E));
    /* System16bfire3 input list: P1 bits 0-2 buttons, 4 down 5 up 6 right 7 left (active low) */
    CHECK(res(0x04) == (zzc_u16)(0xFFu & ~(0x40u | 0x01u | 0x04u)), "P1 %02x", res(0x04));
    CHECK(res(0x0E) == (zzc_u16)(0xFFu & ~(0x20u | 0x02u)), "P2 %02x", res(0x0E));
    /* system: bit 0 coin 1, 1 coin 2, 2 test, 3 service, 4 start 1, 5 start 2 */
    CHECK(res(0x06) == (zzc_u16)(0xFFu & ~(0x02u | 0x08u | 0x10u)), "system port %02x", res(0x06));
    CHECK(res(0x08) == 0xF5u && res(0x0A) == 0xFFu, "DIP %02x %02x", res(0x08), res(0x0A));
    CHECK(res(0x0C) == (zzc_u16)((0x02u | 0x08u | 0x10u) << 8), "system inputs given by the MCU simulation %04x",
          res(0x0C));
    CHECK(ZZC_SH(ZZC_SH_S16_MCU_SIM) == frames, "MCU simulation ran %u times", (unsigned)ZZC_SH(ZZC_SH_S16_MCU_SIM));

    /* ---- sound board: the commands reached the Z80, the YM2151 tone reached the ring ---- */
    CHECK(System16Z80Ram[0] == 0x5Au, "last sound command seen by the Z80 %02x", System16Z80Ram[0]);
    CHECK(System16Z80Ram[1] + 1u >= frames / 30u && System16Z80Ram[1] <= frames / 30u + 1u,
          "sound commands taken by the Z80 %u for %u frames", System16Z80Ram[1], (unsigned)frames);
    CHECK(ZZC_SH(ZZC_SH_S16_SOUND_LATCH) == 0x5Au, "latch %02x", (unsigned)ZZC_SH(ZZC_SH_S16_SOUND_LATCH));
    {   /* uPD7759 in slave mode: the Z80 fed it on DRQ at the rate of the block headers
           (8000 nibbles/s: 4062.5 bytes/s; the driver runs 5 MHz / 60 Z80 cycles per frame) */
        zzc_u32 bytes = System16Z80Ram[2] | ((zzc_u32)System16Z80Ram[3] << 8);
        double expect = (double)frames * 4062.5 / 60.0;
        CHECK(bytes > expect * 0.98 && bytes < expect * 1.02, "uPD7759 bytes fed %u, expected %.0f", (unsigned)bytes, expect);
        printf("s16: uPD7759 slave mode: %u bytes fed in %u frames (%.0f expected)\n", (unsigned)bytes, (unsigned)frames, expect);
    }
    CHECK(ZZC_SH(ZZC_SH_PCM_CHANNELS) == 1u && nsamp > frames * 300u && peak > 1000,
          "mono ring: %u samples, peak %d", (unsigned)nsamp, peak);
    CHECK(ZZC_SH(ZZC_SH_SND_CLIPPED) == 0u && ZZC_SH(ZZC_SH_AQ_DROP_OLD) == 0u, "clipped %u dropped %u",
          (unsigned)ZZC_SH(ZZC_SH_SND_CLIPPED), (unsigned)ZZC_SH(ZZC_SH_AQ_DROP_OLD));

    /* ---- picture: background (tile 0 opaque, pen 0), two text tiles (pen 7) ---- */
    {
        const zzc_u16 *ix = zzc_video_index_frame();
        const zzc_u32 *pal = zzc_machine_palette();
        const zzc_u32 *fb = (const zzc_u32 *)(VRAM_BASE + ((buf + 2u) % 3u) * VRAM_BUF);
        zzc_u16 t1 = ix[84 * ZZC_SRC_W + 52], t2 = ix[164 * ZZC_SRC_W + 132], bg = ix[30 * ZZC_SRC_W + 30];
        CHECK(System16VideoEnable != 0 && ZZC_SH(ZZC_SH_S16_VIDEO_ENABLE) != 0u, "video enable");
        CHECK(t1 == 3u * 8u + 7u, "text tile, colour 3: index %03x", t1);
        CHECK(t2 == 5u * 8u + 7u, "text tile, colour 5: index %03x", t2);
        CHECK(ix[84 * ZZC_SRC_W + 47] != t1 && ix[84 * ZZC_SRC_W + 56] != t1, "text tile is 8 pixels wide");
        CHECK(pal[t1] == s16_argb(0x000F) && pal[t2] == s16_argb(0x0F00) && pal[bg] == s16_argb(0x0222),
              "colours %08x %08x background %08x", (unsigned)pal[t1], (unsigned)pal[t2], (unsigned)pal[bg]);
        /* the last converted buffer (640 x 480: x 2, lines 7 -> 15) */
        CHECK(fb[(84u * 15u / 7u + 1u) * 640u + 52u * 2u] == pal[t1] && fb[(84u * 15u / 7u + 1u) * 640u + 52u * 2u + 1u] == pal[t1],
              "converted pixel %08x", (unsigned)fb[(84u * 15u / 7u + 1u) * 640u + 52u * 2u]);
        CHECK(ZZC_SH(ZZC_SH_RENDERED) > frames / 2u, "pictures rendered %u", (unsigned)ZZC_SH(ZZC_SH_RENDERED));
        /* the report's time slots are fed (the host clock is a counter: only "not zero" means something) */
        CHECK(ZZC_SH(ZZC_SH_S16_T_TILES) != 0u && ZZC_SH(ZZC_SH_S16_T_MAX) != 0u && ZZC_SH(ZZC_SH_S16_T_MAX_AT) != 0u,
              "picture times: tiles %u max %u at %u", (unsigned)ZZC_SH(ZZC_SH_S16_T_TILES),
              (unsigned)ZZC_SH(ZZC_SH_S16_T_MAX), (unsigned)ZZC_SH(ZZC_SH_S16_T_MAX_AT));
        CHECK(ZZC_SH(ZZC_SH_PROF_YM_US) != 0u && ZZC_SH(ZZC_SH_S16_T_UPD) != 0u &&
              ZZC_SH(ZZC_SH_S16_T_FRAME) > ZZC_SH(ZZC_SH_PROF_YM_US) + ZZC_SH(ZZC_SH_S16_T_UPD),
              "driver frame times: frame %u YM2151 %u UPD7759 %u", (unsigned)ZZC_SH(ZZC_SH_S16_T_FRAME),
              (unsigned)ZZC_SH(ZZC_SH_PROF_YM_US), (unsigned)ZZC_SH(ZZC_SH_S16_T_UPD));
        dump(outdir, "screen.argb", fb, VRAM_BUF);
    }

    printf("s16: frames %u, vblank %u, renders %u, z80 commands %u, ring samples %u peak %d, arena %u KiB\n",
           (unsigned)ZZC_SH(ZZC_SH_FRAME), res(0x00), (unsigned)ZZC_SH(ZZC_SH_S16_RENDERS), System16Z80Ram[1],
           (unsigned)nsamp, peak, (unsigned)(ZZC_SH(ZZC_SH_ARENA_USED) / 1024u));
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0u, "error %u left in the shared block, aux %08x",
          (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    CHECK(ZZC_SH(ZZC_SH_EXEC_BAD_COUNT) == 0u, "68000 executed unmapped memory %u times, last %06x",
          (unsigned)ZZC_SH(ZZC_SH_EXEC_BAD_COUNT), (unsigned)ZZC_SH(ZZC_SH_LAST_EXEC_ADDR));
    zzc_diag_dump(0u);
    dump(outdir, "diag.bin", (const void *)(zzc_u32)ZZC_ARM_STAGE, 0x4000u);

    /* ---- the picture renderer against the FB Alpha one, on random video states ---- */
    {
        extern int zzs_video_equiv_test(unsigned seed, int iters);
        CHECK(zzs_video_equiv_test(0x5316u, 60) == 0, "System 16B renderer differs from FB Alpha");
    }
    {
        extern int zzs_video_equiv_test_16a(unsigned seed, int iters);
        CHECK(zzs_video_equiv_test_16a(0x516Au, 60) == 0, "System 16A renderer differs from FB Alpha");
    }

    /* ---- the rotated conversion: same game restarted with the picture turned 270 degrees; each
       sampled screen pixel must be the colour of its source pixel (MAME ROT270: source (sx, sy)
       to screen (sy, 319 - sx), 224 -> 360 columns, 320 -> 480 lines, centred) ---- */
    {
        zzc_u32 bad = 0, n = 0, x, y;
        cmd(ZZC_CMD_STOP);
        ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
        ZZC_SH(ZZC_SH_ROT_REQUEST) = 270u;
        ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        cmd(ZZC_CMD_START);
        for (f = 0; f < 40u && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
            run_one_frame();
            if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {
                last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
                buf = (buf + 1u) % 3u;
                ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
                ZZC_SH(ZZC_SH_RENDER_SEQ)++;
            }
        }
        {
            const zzc_u16 *ix = zzc_video_index_frame();
            const zzc_u32 *pal = zzc_machine_palette();
            const zzc_u32 *fb = (const zzc_u32 *)(VRAM_BASE + ((buf + 2u) % 3u) * VRAM_BUF);
            for (y = 0; y < 480u; y += 7u)
                for (x = 0; x < 360u; x += 5u) {
                    zzc_u32 sx = 319u - ((2u * y + 1u) * 320u) / 960u, sy = ((2u * x + 1u) * 224u) / 720u;
                    n++;
                    if (fb[y * 640u + 140u + x] != pal[ix[sy * 320u + sx] & 0x1FFFu]) bad++;
                }
            CHECK(ZZC_SH(ZZC_SH_ROT_ACTIVE) == 270u && bad == 0 && fb[100u * 640u + 10u] == 0xFF000000u,
                  "rotated picture: %u of %u sampled pixels wrong, rotation %u", (unsigned)bad, (unsigned)n,
                  (unsigned)ZZC_SH(ZZC_SH_ROT_ACTIVE));
            printf("s16: rotated conversion (270): %u pixels sampled, %u wrong\n", (unsigned)n, (unsigned)bad);
        }
        ZZC_SH(ZZC_SH_ROT_REQUEST) = ZZC_ROT_REQ_NATIVE;
    }

    /* ---- every set of the catalog in the same session: Exit of the previous driver, Init of the
       next (decrypted copies through the protected set's driver), a few frames each. The 68000
       program is "BRA.S *" at 0x400 (vectors SSP 0x00FF0000, PC 0x400) in the first pair of
       program files (ROM numbers 0 and 1: high and low bytes), every other file blank. ---- */
    {
        static unsigned char blank[0x10000];
        zzc_u32 gi, ok = 0, rotated = 0;
        for (gi = 0; gi < (zzc_u32)zzc_catalog_count; gi++) {
            const zzc_game_t *g2 = &zzc_catalog[gi];
            zzc_u32 err = 0, renders0;
            cmd(ZZC_CMD_STOP);
            ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
            cmd(ZZC_CMD_INIT);
            ZZC_SH(ZZC_SH_GAME_ID) = g2->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g2);
            cmd(ZZC_CMD_ROM_BEGIN);
            for (i = 0; i < g2->nroms; i++) {
                zzc_u32 size = (zzc_u32)g2->roms[i].size, off = 0, n, k;
                file_begin(size, i);
                while (off < size) {
                    n = 0x10000u > size - off ? size - off : 0x10000u;
                    memset(blank, 0, sizeof(blank));
                    if (g2->roms[i].fba_index <= 1u) {
                        int hi = g2->roms[i].fba_index == 0u;          /* even 68000 addresses */
                        for (k = 0; k < n; k++) {
                            zzc_u32 a = off + k;                        /* byte n of the file: address 2n */
                            if (a >= 0x200u) blank[k] = hi ? 0x60u : 0xFEu;
                            else if (a < 4u) blank[k] = hi ? (zzc_u8)(a == 3u ? 0x04u : 0x00u)
                                                           : (zzc_u8)(a == 0u ? 0xFFu : 0x00u);
                        }
                    }
                    send_chunk(off, blank, n);
                    off += n;
                }
                cmd(ZZC_CMD_FILE_END);
            }
            cmd(ZZC_CMD_ROM_COMMIT);
            if (ZZC_SH(ZZC_SH_ERROR)) err = 0x100u | ZZC_SH(ZZC_SH_ERROR);
            if (!err) {
                ZZC_SH(ZZC_SH_RENDER_SEQ)++;
                cmd(ZZC_CMD_START);
                if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) err = 0x200u | ZZC_SH(ZZC_SH_ERROR);
            }
            renders0 = ZZC_SH(ZZC_SH_RENDERED);
            for (f = 0; f < 6u && !err; f++) {
                run_one_frame();
                if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) err = 0x300u | ZZC_SH(ZZC_SH_ERROR);
                if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {
                    last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
                    buf = (buf + 1u) % 3u;
                    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
                    ZZC_SH(ZZC_SH_RENDER_SEQ)++;
                }
            }
            if (!err && ZZC_SH(ZZC_SH_RENDERED) == renders0) err = 0x400u;
            if (!err && ZZC_SH(ZZC_SH_M68K_PC) != 0x400u) err = 0x500u;
            if (!err && ZZC_SH(ZZC_SH_ROT_ACTIVE) != g2->rotation) err = 0x600u;
            if (!err && zzs_test_decrypt_flags() != 0) err = 0x700u;
            CHECK(err == 0, "set %s (driver %s): error %x aux %08x pc %06x", g2->set, g2->engine, (unsigned)err,
                  (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX), (unsigned)ZZC_SH(ZZC_SH_M68K_PC));
            if (!err) { ok++; if (g2->rotation) rotated++; }
        }
        printf("s16: catalog: %u of %d sets started and drawn (%u on a vertical screen), arena %u KiB last\n",
               (unsigned)ok, zzc_catalog_count, (unsigned)rotated, (unsigned)(ZZC_SH(ZZC_SH_ARENA_USED) / 1024u));
    }
    /* ---- the System 16A board: the synthetic "alexkidd" set (tests/synth16/prog16a.c, the Z80 and
       N7751 programs of tests/make_synth_s16.py). The 68000 drives the 8255 (video enable, sound
       command, Z80 NMI), the Z80 releases the N7751 through the YM2151 port, the N7751 writes a
       square wave to the DAC; the YM2151 stays silent, so the ring carries the DAC alone. ---- */
    {
        const zzc_game_t *ga = zzc_game_by_set("alexkidd");
        char dir[512];
        zzc_u32 n16 = 0, high = 0, low = 0, frames16 = 120u, edges = 0, measured = 0;
        int peak16 = 0, level = -1;
        long long sum16 = 0;
        snprintf(dir, sizeof(dir), "%s/alexkidd", romdir);
        CHECK(ga != 0 && ga->board == ZZC_BOARD_SYS16A, "alexkidd: no System 16A entry");
        cmd(ZZC_CMD_STOP);
        ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
        cmd(ZZC_CMD_INIT);
        ZZC_SH(ZZC_SH_GAME_ID) = ga->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(ga);
        cmd(ZZC_CMD_ROM_BEGIN);
        for (i = 0; i < ga->nroms; i++) {
            zzc_u32 size = (zzc_u32)ga->roms[i].size, off = 0, n;
            unsigned char *d = load(dir, ga->roms[i].name, size);
            file_begin(size, i);
            while (off < size) {
                n = 0x10000u > size - off ? size - off : 0x10000u;
                send_chunk(off, d + off, n);
                off += n;
            }
            cmd(ZZC_CMD_FILE_END);
            CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "alexkidd file %s not identified",
                  ga->roms[i].name);
            free(d);
        }
        cmd(ZZC_CMD_ROM_COMMIT);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "alexkidd COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR),
              (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        ZZC_SH(ZZC_SH_INPUT_P1) = ZZC_IN_LEFT | ZZC_IN_B1;
        ZZC_SH(ZZC_SH_INPUT_P2) = 0;
        cmd(ZZC_CMD_START);
        ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;                      /* the launcher's part: AHI is up */
        rd = ZZC_SH(ZZC_SH_PCM_WRITE);
        for (f = 0; f < frames16 && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
            run_one_frame();
            if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {
                last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
                buf = (buf + 1u) % 3u;
                ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
                ZZC_SH(ZZC_SH_RENDER_SEQ)++;
            }
            {
                zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
                while (rd != wr) {
                    zzc_u8 *r = (zzc_u8 *)ZZC_ARM_PCM + rd;
                    int v = (short)(r[0] | (r[1] << 8)), a = v < 0 ? -v : v;
                    if (f >= 20u) {                         /* past the start of the stream */
                        n16++;
                        sum16 += v;
                        if (a > peak16) peak16 = a;
                        if (v > 4000) high++;
                        else if (v < -4000) low++;
                        if (v > 4000 && level == 0) { edges++; level = 1; }
                        else if (v < -4000 && level != 0) { if (level == 1) edges++; level = 0; }
                    }
                    rd = (rd + 2u) % ZZC_PCM_SIZE;
                }
                ZZC_SH(ZZC_SH_PCM_READ) = rd;
            }
        }
        measured = f > 20u ? f - 20u : 0u;
        zzc_machine_publish();
        {
            const zzc_u16 *ix = zzc_video_index_frame();
            const zzc_u32 *pal = zzc_machine_palette();
            zzc_u16 t1 = ix[84 * ZZC_SRC_W + 52], t2 = ix[164 * ZZC_SRC_W + 132];
            CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING && f == frames16, "alexkidd stopped at frame %u", (unsigned)f);
            CHECK(res(0x02) + 3u >= frames16 && res(0x1E) == 0u, "16A program: frames %u, exceptions %u",
                  res(0x02), res(0x1E));
            CHECK(System16VideoEnable != 0 && ZZC_SH(ZZC_SH_S16_VIDEO_ENABLE) != 0u, "16A video enable (8255 port B)");
            CHECK(t1 == 3u * 8u + 7u && t2 == 5u * 8u + 7u, "16A text tiles: index %03x %03x", t1, t2);
            CHECK(pal[t1] == s16_argb(0x000F) && pal[t2] == s16_argb(0x0F00), "16A colours %08x %08x",
                  (unsigned)pal[t1], (unsigned)pal[t2]);
            CHECK(res(0x04) != 0xFFu && res(0x08) == 0xFFu, "16A inputs: P1 %02x DIP %02x", res(0x04), res(0x08));
            CHECK(System16Z80Ram[0] == 0x5Au && System16Z80Ram[1] + 1u >= frames16 / 30u &&
                  System16Z80Ram[1] <= frames16 / 30u + 1u, "16A sound commands: last %02x, taken %u",
                  System16Z80Ram[0], System16Z80Ram[1]);
            /* Levels 0xC0 and 0x00, centred on 0x80 at 0.80: +6579 and -13158; the output
               high-pass removes the mean (-3290), so the wave swings by about +-9868 (10 %
               allowed for the settling of the filter and the slope within each half period). */
            CHECK(n16 > (frames16 - 20u) * 300u && peak16 > 8880 && peak16 < 10860 &&
                  high > n16 / 3u && low > n16 / 3u,
                  "16A N7751 square wave through the DAC: %u samples, peak %d, high %u, low %u",
                  (unsigned)n16, peak16, (unsigned)high, (unsigned)low);
            CHECK(n16 != 0 && sum16 / (long long)n16 > -300 && sum16 / (long long)n16 < 300,
                  "16A DAC: mean level %lld (no offset expected)", n16 ? sum16 / (long long)n16 : 0);
            /* The loop of the synthetic N7751 program takes 270 machine cycles (2 + 2 + 2 + 64 x 2
               + 2 + 2 + 2 + 64 x 2 + 2), so at 6 MHz / 15 the square wave has 400000 / 270 =
               1481.5 periods per second: 6666 / 270 = 24.69 per frame, two level changes each. */
            {
                double per_frame = measured ? (double)edges / 2.0 / (double)measured : 0.0;
                CHECK(per_frame > 24.69 * 0.98 && per_frame < 24.69 * 1.02,
                      "16A N7751 square wave: %.2f periods per frame (24.69 expected)", per_frame);
                printf("s16: System 16A board: text and colours right, %u sound commands, N7751 square wave: %u samples, peak %d (%u high, %u low), mean %lld, %.2f periods per frame (24.69 expected)\n",
                       System16Z80Ram[1], (unsigned)n16, peak16, (unsigned)high, (unsigned)low,
                       sum16 / (long long)n16, per_frame);
            }
        }
    }

    /* ---- the System 18 board: the synthetic "shdancer" set (tests/make_synth_s16.py,
       z80_program_18). The Z80 counts the overflows of timer A of the YM3438 (9 ms each: 1.852 per
       frame of 1/60 s), plays a 439.98 Hz tone on the YM3438 (0.019954 periods per sample at
       22050 Hz), then after 160 overflows a loop of 32 wave samples on the RF5C68 at step 1.0:
       10 MHz / 384 / 22050 = 1.1807 wave samples per output sample, and the loop restarts at its
       first sample without the fraction (FB Alpha and MAME), so one loop is exactly 28 output
       samples. After 250 overflows the YM3438 tone comes back on top of RF5C68 channels 1..3 held
       at +126: the RF5C68 saturates (32704) and the sum must saturate too, never wrap to the
       negative side (zzs_machine.cpp mixes with saturation).
       Three runs: the frame of zzs_s18_frame.cpp at 60 frames per second (the checks above), FB
       Alpha's System18Frame (each frame must be the same), and the board's 57.23 Hz. ---- */
    {
        static s18_run_t ra, rb, rc;
        zzc_u32 same = 0;
        s18_run(romdir, 0u, 200u, &last_ready, &buf, &ra);
        {
            double s_ym = ra.n_ym ? (double)ra.n_ym / (double)ra.x_ym : 0.0;
            double s_pcm = ra.n_pcm ? (double)ra.n_pcm / (double)ra.x_pcm : 0.0;
            CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING && ra.frames == 200u, "shdancer stopped at frame %u",
                  (unsigned)ra.frames);
            CHECK(ZZC_SH(ZZC_SH_RATE_ACTIVE) == 6005u && ZZC_SH(ZZC_SH_PACE_PERIOD) == 11101048u &&
                  ra.cyc68_min >= 166666u && ra.cyc68_max < 166666u + 64u,
                  "System 18 at 60 Hz: rate %u, period %u, 68000 %u..%u cycles per frame",
                  (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE), (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD),
                  (unsigned)ra.cyc68_min, (unsigned)ra.cyc68_max);
            CHECK(ra.count60 >= 109u && ra.count60 <= 113u, "System 18 timer A: %u overflows in 60 frames (111 expected)",
                  (unsigned)ra.count60);
            CHECK(ra.switch_at >= 84u && ra.switch_at <= 89u, "System 18: RF5C68 started at frame %u (87 expected)",
                  (unsigned)ra.switch_at);
            CHECK(ra.x_ym && s_ym > 50.116 * 0.99 && s_ym < 50.116 * 1.01 && ra.peak_ym > 2000,
                  "System 18 YM3438 tone: %.2f samples per period (50.12 expected), peak %d", s_ym, ra.peak_ym);
            CHECK(ra.x_pcm && s_pcm > 28.0 * 0.995 && s_pcm < 28.0 * 1.005 && ra.peak_pcm > 300,
                  "System 18 RF5C68 wave: %.2f samples per loop (28 expected), peak %d", s_pcm, ra.peak_pcm);
            CHECK(ra.loud_at >= 130u && ra.loud_at <= 140u && ra.n_loud > 10000u && ra.loud_min > 20000 &&
                  ra.loud_max == 32767 && ZZC_SH(ZZC_SH_S18_MIX_CLIP) > 0u,
                  "System 18 saturated mix: loud phase at frame %u, %u samples from %d to %d, %u saturated",
                  (unsigned)ra.loud_at, (unsigned)ra.n_loud, ra.loud_min, ra.loud_max,
                  (unsigned)ZZC_SH(ZZC_SH_S18_MIX_CLIP));
            printf("s16: System 18 saturated mix: from frame %u, %u samples between %d and %d, %u saturated\n",
                   (unsigned)ra.loud_at, (unsigned)ra.n_loud, ra.loud_min, ra.loud_max,
                   (unsigned)ZZC_SH(ZZC_SH_S18_MIX_CLIP));
            printf("s16: System 18 board: timer A %u overflows in 60 frames (111 expected), YM3438 tone %.2f samples per period (50.12 expected, peak %d), RF5C68 from frame %u, %.2f samples per loop (28 expected, peak %d)\n",
                   (unsigned)ra.count60, s_ym, ra.peak_ym, (unsigned)ra.switch_at, s_pcm, ra.peak_pcm);
        }
        /* the picture, while this System 18 driver is up: against System18Render */
        {
            extern int zzs_video_equiv_test_18(unsigned seed, int iters, int *vdp_states);
            int vdp_states = 0;
            CHECK(zzs_video_equiv_test_18(0x5318u, 60, &vdp_states) == 0 && vdp_states >= 40,
                  "System 18 renderer differs from FB Alpha (%d states with the VDP layer)", vdp_states);
        }
        /* FB Alpha's own System18Frame: the same frames, sound and Z80 state */
        s18_run(romdir, ZZC_RUNF_FBA_FRAME, 200u, &last_ready, &buf, &rb);
        for (i = 0; i < 200u; i++) if (ra.hash[i] == rb.hash[i]) same++;
        CHECK(rb.frames == 200u && same == 200u, "System 18 frame differs from FB Alpha's: %u of 200 frames the same",
              (unsigned)same);
        printf("s16: System 18 frame vs FB Alpha's System18Frame at 60 Hz: %u of 200 frames identical (sound, Z80 RAM, cycles)\n",
               (unsigned)same);
        /* the board's 57.23 Hz: frames of 17.473 ms, 1.9417 overflows of timer A per frame (116.5
           in 60 frames), 174733 cycles of 68000 and 385.29 samples per frame; the pitch of the
           YM3438 and of the RF5C68 (samples per period) does not change */
        s18_run(romdir, ZZC_RUNF_S18_57HZ, 200u, &last_ready, &buf, &rc);
        {
            double s_ym = rc.n_ym ? (double)rc.n_ym / (double)rc.x_ym : 0.0;
            double s_pcm = rc.n_pcm ? (double)rc.n_pcm / (double)rc.x_pcm : 0.0;
            zzc_u32 period = (zzc_u32)(((zzc_u64)ZZC_PMU_HZ * 89604u + 5128037u / 2u) / 5128037u);
            CHECK(rc.frames == 200u && ZZC_SH(ZZC_SH_RATE_ACTIVE) == 5723u && ZZC_SH(ZZC_SH_PACE_PERIOD) == period &&
                  ZZC_SH(ZZC_SH_M68K_CYC_FRAME) == 174733u,
                  "System 18 at 57.23 Hz: %u frames, rate %u, period %u (%u expected), 68000 %u per frame",
                  (unsigned)rc.frames, (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE), (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD),
                  (unsigned)period, (unsigned)ZZC_SH(ZZC_SH_M68K_CYC_FRAME));
            /* samples per frame: the production rate (22050 Hz, moved a little by the rate control)
               x 342 x 262 / 5128037, i.e. rate / 57.23 */
            {
                double len = rc.nlen ? rc.len_sum / rc.nlen : 0.0, want = rc.nlen ? rc.rate_sum / rc.nlen / 57.23 : 0.0;
                double len60 = ra.nlen ? ra.len_sum / ra.nlen : 0.0, want60 = ra.nlen ? ra.rate_sum / ra.nlen * 104800.0 / 6293700.0 : 0.0;
                CHECK(rc.cyc68_min >= 174733u && rc.cyc68_max < 174733u + 64u && len > want - 0.05 && len < want + 0.05 &&
                      len60 > want60 - 0.05 && len60 < want60 + 0.05,
                      "System 18 at 57.23 Hz: 68000 %u..%u cycles per frame (174733), %.3f samples per frame (%.3f expected; at 60 Hz %.3f for %.3f)",
                      (unsigned)rc.cyc68_min, (unsigned)rc.cyc68_max, len, want, len60, want60);
                printf("s16: System 18 samples per frame: %.3f at 57.23 Hz (%.3f expected), %.3f at 60.05 Hz (%.3f expected)\n",
                       len, want, len60, want60);
            }
            CHECK(rc.count60 >= 115u && rc.count60 <= 118u && rc.switch_at >= 80u && rc.switch_at <= 85u,
                  "System 18 at 57.23 Hz: timer A %u overflows in 60 frames (116.5 expected), RF5C68 from frame %u (83 expected)",
                  (unsigned)rc.count60, (unsigned)rc.switch_at);
            CHECK(rc.x_ym && s_ym > 50.116 * 0.99 && s_ym < 50.116 * 1.01 && rc.x_pcm && s_pcm > 28.0 * 0.995 &&
                  s_pcm < 28.0 * 1.005,
                  "System 18 at 57.23 Hz: YM3438 %.2f samples per period (50.12), RF5C68 %.2f per loop (28)", s_ym, s_pcm);
            printf("s16: System 18 at 57.23 Hz: period %u PMU cycles, 68000 %u cycles and %u..%u samples per frame, timer A %u overflows in 60 frames (116.5 expected), RF5C68 from frame %u, YM3438 %.2f and RF5C68 %.2f samples per period (pitch unchanged)\n",
                   (unsigned)ZZC_SH(ZZC_SH_PACE_PERIOD), (unsigned)rc.cyc68_min, (unsigned)rc.len_min,
                   (unsigned)rc.len_max, (unsigned)rc.count60, (unsigned)rc.switch_at, s_ym, s_pcm);
        }
        ZZC_SH(ZZC_SH_RUN_FLAGS) = 0u;
    }

    /* ---- Moonwalker: the 8751 and its link to the board (arm/zzs_mcu.cpp), on the synthetic
       "mwalkd" set (tests/make_synth_s16.py): the 8751 (i8751_program_mwalk) gives the 68000 its
       interrupt 4 at every vertical blank and counts them at FFC002h, reads the 68000's own count
       (FFC000h, its interrupt handler) and writes it back at FFC004h; the Z80 sends a count to the
       8751 on port C0h once a frame, which the 8751 writes at FFC006h and sends back to the Z80
       (latch and NMI, counted at F002h); at reset the 8751 holds the 68000 for about 12 frames and
       writes its two readings of register 2 at FFC008h. ---- */
    {
        zzc_u32 frames_mw = 120u, irq, words, msgs, z80count, taken, replies;
        load_start(romdir, "mwalkd", "mwalk", 0u);
        rd = ZZC_SH(ZZC_SH_PCM_WRITE);
        for (f = 0; f < frames_mw && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
            run_one_frame();
            if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {
                last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
                buf = (buf + 1u) % 3u;
                ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
                ZZC_SH(ZZC_SH_RENDER_SEQ)++;
            }
            rd = ZZC_SH(ZZC_SH_PCM_WRITE);
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
        irq = ZZC_SH(ZZC_SH_I8751_IRQ);
        words = ZZC_SH(ZZC_SH_I8751_WORDS);
        msgs = ZZC_SH(ZZC_SH_I8751_MSGS);
        z80count = System16Z80Ram[0x1000];
        replies = (zzc_u32)System16Z80Ram[0x1002] | ((zzc_u32)System16Z80Ram[0x1003] << 8);
        taken = res(0x0);
        CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING && f == frames_mw, "mwalkd stopped at frame %u", (unsigned)f);
        /* the 8751 holds the 68000 for about 131600 of its cycles (11.8 frames at 8 MHz / 12, the
           bursts of the interrupts included) after the reset frame, then gives one interrupt per
           vertical blank; the 68000 takes each one at the start of the next frame */
        CHECK(irq + 12u == frames_mw && taken + 1u == irq,
              "8751: %u interrupts raised, %u taken by the 68000 in %u frames (68000 held about 12)",
              (unsigned)irq, (unsigned)taken, (unsigned)frames_mw);
        CHECK(res(0x8) == 0x000Fu, "8751 register 2: %04x read (00 held, 0F running expected)", (unsigned)res(0x8));
        /* starts of the 68000: the board's reset, its restart with the 8751 after the reset frame,
           the release by the 8751 */
        CHECK(res(0xA) == 3u, "68000 started %u times (3 expected: reset, with the 8751, released)",
              (unsigned)res(0xA));
        CHECK((res(0x2) & 0xFFu) == (irq & 0xFFu) && res(0x4) == taken,
              "8751 writes to the 68000: count %u (%u expected), read back %u (%u expected)",
              (unsigned)res(0x2), (unsigned)(irq & 0xFFu), (unsigned)res(0x4), (unsigned)taken);
        /* bytes sent while the 8751 had not enabled its interrupts yet are not answered */
        CHECK(msgs + 4u >= frames_mw && msgs <= frames_mw + 4u && replies + 14u >= msgs && replies + 9u <= msgs &&
              (res(0x6) & 0xFFu) == (z80count & 0xFFu) && System16SoundLatch == (z80count & 0xFFu),
              "Z80 <-> 8751: %u bytes sent, %u answered, last %u and latch %u (Z80 count %u)", (unsigned)msgs,
              (unsigned)replies, (unsigned)res(0x6), (unsigned)System16SoundLatch, (unsigned)z80count);
        {
            zzc_u32 nf = ZZC_SH(ZZC_SH_I8751_FRAMES), tot = ZZC_SH(ZZC_SH_I8751_TOTAL), want = 11111u * nf;
            CHECK(nf + 1u == frames_mw && tot + 2100u >= want && tot <= want + 2100u &&
                  ZZC_SH(ZZC_SH_I8751_CYCLES) + 2100u >= 11111u && ZZC_SH(ZZC_SH_I8751_CYCLES) <= 11111u + 2100u,
                  "8751: %u machine cycles in %u frames (%u expected), %u in the last frame (11111 expected)",
                  (unsigned)tot, (unsigned)nf, (unsigned)want, (unsigned)ZZC_SH(ZZC_SH_I8751_CYCLES));
        }
        CHECK(words == 3u * irq + 1u + replies, "8751 68000 words: %u (%u expected)", (unsigned)words,
              (unsigned)(3u * irq + 1u + replies));
        printf("s16: Moonwalker 8751: 68000 held then released, %u vertical blanks -> %u interrupts taken by the 68000, 68000 words read/written %u, %u bytes from the Z80 and %u answered by NMI (last %u), %u machine cycles in the last frame\n",
               (unsigned)irq, (unsigned)taken, (unsigned)words, (unsigned)msgs, (unsigned)replies,
               (unsigned)(res(0x6) & 0xFFu), (unsigned)ZZC_SH(ZZC_SH_I8751_CYCLES));

        /* at 57.23 Hz the 8751 keeps its clock: 8 MHz / 12 / 57.23 = 11649 cycles a frame */
        load_start(romdir, "mwalkd", "mwalk", ZZC_RUNF_S18_57HZ);
        for (f = 0; f < 60u && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
            run_one_frame();
            if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {
                last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
                buf = (buf + 1u) % 3u;
                ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
                ZZC_SH(ZZC_SH_RENDER_SEQ)++;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = ZZC_SH(ZZC_SH_PCM_WRITE);
        }
        {
            zzc_u32 nf = ZZC_SH(ZZC_SH_I8751_FRAMES), tot = ZZC_SH(ZZC_SH_I8751_TOTAL), want = 11649u * nf;
            CHECK(f == 60u && nf == 59u && ZZC_SH(ZZC_SH_RATE_ACTIVE) == 5723u && tot + 2100u >= want &&
                  tot <= want + 2100u && res(0x8) == 0x000Fu,
                  "8751 at 57.23 Hz: %u machine cycles in %u frames (%u expected), rate %u, register 2 %04x",
                  (unsigned)tot, (unsigned)nf, (unsigned)want, (unsigned)ZZC_SH(ZZC_SH_RATE_ACTIVE),
                  (unsigned)res(0x8));
            printf("s16: Moonwalker 8751 at 57.23 Hz: %u machine cycles in %u frames (%u expected)\n",
                   (unsigned)tot, (unsigned)nf, (unsigned)want);
        }
        ZZC_SH(ZZC_SH_RUN_FLAGS) = 0u;
    }

    /* ---- DAC of the 16A sound board: silence at the centre, held levels fade out ---- */
    {
        extern int zzs_dac_test(int *step, int *after_100ms, int *after_1s);
        int step = 0, a100 = 0, a1000 = 0, r = zzs_dac_test(&step, &a100, &a1000);
        CHECK(r == 0, "DAC: code %d, step %d, after 100 ms %d, after 1 s %d", r, step, a100, a1000);
        printf("s16: DAC: code 0x80 silent, 0xFF held: step %d (13055 expected), %d after 100 ms, %d after 1 s\n",
               step, a100, a1000);
    }

    printf("HOST TEST SYSTEM16: %s\n", g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}
