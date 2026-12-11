/*
 * harness2.c - host regression harness for the ZZCPS-2 Core1 blob (tests only).
 *
 * Same principle as the ZZCPS-1 harness: it links the REAL blob sources (Cyclone, CZ80, the CPS-2
 * engine, ROM decoder and decryption, QSound board, video conversion, and the command / frame
 * logic of zzc_main.c, included below) and replaces only what cannot exist under qemu-arm user
 * mode: the MMU, the caches and the PMU counter. The absolute addresses of the memory plan are
 * mapped with mmap, so nothing is re-pointed. It then plays the launcher on the synthetic set
 * built by tests/make_synth_cps2.py (catalog entry "ssf2", CRC check off: files matched on the
 * hint), and checks what the synthetic program (tests/synth2/prog.c) reports in work RAM and
 * what the picture, the raster split, the QSound board and the EEPROM show.
 *
 * usage: qemu-arm harness2.elf <rom directory> <output directory> [frames]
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

extern unsigned char *CpsRamFF;
extern zzc_u8 *CpsZRamC0, *CpsZRamF0;
extern zzc_u8 *g_zzc_code;
extern int nRasterline[];
extern unsigned int nCpsGfxLen;
const zzc_u16 *zzc_video_index_frame(void);
const zzc_u32 *zzc_machine_palette(void);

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

static zzc_u16 res(zzc_u32 off) { return *(zzc_u16 *)(void *)(CpsRamFF + 0x8000u + off); }

/* the synthetic palette (prog.c): word = 0xF000 | (2 page + 3) << 8 | pen << 4 | (group & 15) */
static zzc_u32 pal_argb(zzc_u32 page, zzc_u32 group, zzc_u32 pen)
{
    zzc_u32 w = 0xF000u | ((page * 2u + 3u) << 8) | (pen << 4) | (group & 15u);
    zzc_u32 bright = 0x0Fu + ((w >> 12) << 1);
    zzc_u32 r = ((w >> 8) & 15u) * 0x11u * bright / 0x2Du;
    zzc_u32 g = ((w >> 4) & 15u) * 0x11u * bright / 0x2Du;
    zzc_u32 b = (w & 15u) * 0x11u * bright / 0x2Du;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

int main(int argc, char **argv)
{
    const char *romdir = argc > 1 ? argv[1] : ".";
    const char *outdir = argc > 2 ? argv[2] : ".";
    zzc_u32 frames = argc > 3 ? (zzc_u32)atoi(argv[3]) : 60u;
    const zzc_game_t *g = zzc_game_by_set("ssf2");
    zzc_u32 f, i, last_ready = 0, buf = 0, rd = 0, nfr = 0;
    int lpeak = 0, rpeak = 0;
    static const zzc_u32 sizes[4] = { 0x10000u, 0x7FFEu, 0x2u, 0xFFFEu };

    if (sys_mmap_fixed(ZZC_ARM_SHARED, 0x1000) != (long)ZZC_ARM_SHARED ||
        sys_mmap_fixed(ZZC_ARM_STAGE, ZZC_STAGE_CHUNK) != (long)ZZC_ARM_STAGE ||
        sys_mmap_fixed(ZZC_ARM_PCM, ZZC_PCM_SIZE) != (long)ZZC_ARM_PCM ||
        sys_mmap_fixed(ZZC_ARM_ARENA_BASE, ZZC_ARM_ROMSTORE_END - ZZC_ARM_ARENA_BASE) != (long)ZZC_ARM_ARENA_BASE ||
        sys_mmap_fixed(VRAM_BASE, 3u * VRAM_BUF) != (long)VRAM_BASE) {
        printf("mmap of the fixed plan failed\n");
        return 2;
    }
    if (!g) { printf("ssf2 not in the catalog\n"); return 2; }

    shared_defaults();
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;

    /* ---- protocol: a ZZCPS-1 catalog id is unknown, a wrong fingerprint refused ---- */
    cmd(ZZC_CMD_INIT);
    CHECK(ZZC_SH(ZZC_SH_MAGIC) == 0x5A435032u && ZZC_SH(ZZC_SH_VERSION) == ZZC_VERSION, "magic / version");
    ZZC_SH(ZZC_SH_GAME_ID) = 0x00000101u;                       /* "strider" in ZZCPS-1 */
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_UNKNOWN, "ZZCPS-1 id must be unknown");
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g) ^ 1u;
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_FP, "catalog fingerprint mismatch");

    /* ---- every entry of the catalog is accepted by the blob ---- */
    for (i = 0; i < (zzc_u32)zzc_catalog_count; i++) {
        cmd(ZZC_CMD_INIT);
        ZZC_SH(ZZC_SH_GAME_ID) = zzc_catalog[i].id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(&zzc_catalog[i]);
        cmd(ZZC_CMD_ROM_BEGIN);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "entry %s refused: aux %x", zzc_catalog[i].set, (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    }

    /* ---- transfer, reverse order, uneven chunks ---- */
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g);
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_EEPROM_SIZE) == 128u, "ROM_BEGIN");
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
        free(d);
    }
    CHECK(ZZC_SH(ZZC_SH_ROM_FILES_OK) == g->nroms, "entries filled %u", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK));
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    CHECK(ZZC_SH(ZZC_SH_CPS2_KEY0) == 0x0BADF00Du && ZZC_SH(ZZC_SH_CPS2_KEY1) == 0x5EED1234u &&
          ZZC_SH(ZZC_SH_CPS2_UPPER) == 0x100000u, "key file decoding: %08x %08x upper %x",
          (unsigned)ZZC_SH(ZZC_SH_CPS2_KEY0), (unsigned)ZZC_SH(ZZC_SH_CPS2_KEY1), (unsigned)ZZC_SH(ZZC_SH_CPS2_UPPER));
    CHECK(ZZC_SH(ZZC_SH_CPS2_OPCODE) == 0x46FCu, "decrypted opcode at the reset PC %04x (move.w #imm,sr)",
          (unsigned)ZZC_SH(ZZC_SH_CPS2_OPCODE));
    printf("commit: ssp=%08x pc=%08x key %08x %08x upper %x, opcode at pc %04x\n", (unsigned)ZZC_SH(ZZC_SH_RESET_SSP),
           (unsigned)ZZC_SH(ZZC_SH_RESET_PC), (unsigned)ZZC_SH(ZZC_SH_CPS2_KEY0), (unsigned)ZZC_SH(ZZC_SH_CPS2_KEY1),
           (unsigned)ZZC_SH(ZZC_SH_CPS2_UPPER), (unsigned)ZZC_SH(ZZC_SH_CPS2_OPCODE));
    dump(outdir, "store_gfx.bin", g_zzc_gfx, g->gfx_size);
    dump(outdir, "store_code.bin", g_zzc_code, g->prg_size);
    dump(outdir, "store_prg.bin", g_zzc_prg, g->prg_size);
    dump(outdir, "store_qs.bin", g_zzc_qs, g->qs_size);
    if (g_fail) return 1;

    /* ---- run, playing the launcher's part ---- */
    ZZC_SH(ZZC_SH_P96_W) = ZZC_SCREEN_W;
    ZZC_SH(ZZC_SH_P96_H) = ZZC_SCREEN_H;
    ZZC_SH(ZZC_SH_P96_PITCH) = VRAM_PITCH;
    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE;
    ZZC_SH(ZZC_SH_RENDER_SEQ) = 1;
    ZZC_SH(ZZC_SH_P96_ENABLE) = 1;
    ZZC_SH(ZZC_SH_INPUT_P1) = ZZC_IN_RIGHT | ZZC_IN_B1 | ZZC_IN_B4 | ZZC_IN_B6 | ZZC_IN_START;
    ZZC_SH(ZZC_SH_INPUT_P2) = ZZC_IN_UP | ZZC_IN_B3 | ZZC_IN_B5 | ZZC_IN_B6 | ZZC_IN_COIN;
    ZZC_SH(ZZC_SH_INPUT_SYS) = ZZC_SYS_SERVICE;
    cmd(ZZC_CMD_START);
    if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
        printf("START failed: status %x error %u aux %08x\n", (unsigned)ZZC_SH(ZZC_SH_STATUS),
               (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        return 2;
    }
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
        {   /* AHI's part, stereo frames L,R */
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
            while (rd != wr) {
                zzc_u8 *r = (zzc_u8 *)ZZC_ARM_PCM + rd;
                int l = (short)(r[0] | (r[1] << 8)), rr = (short)(r[2] | (r[3] << 8));
                nfr++;
                if ((l < 0 ? -l : l) > lpeak) lpeak = (l < 0 ? -l : l);
                if ((rr < 0 ? -rr : rr) > rpeak) rpeak = (rr < 0 ? -rr : rr);
                rd = (rd + 4u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = rd;
        }
    }
    zzc_machine_publish();
    zzc_snd_publish();
    dump(outdir, "native.idx", zzc_video_index_frame(), ZZC_SRC_W * ZZC_SRC_H * 2u);
    dump(outdir, "palette.bin", zzc_machine_palette(), 0x1000u * 4u);

    /* ---- the program's own results ---- */
    CHECK(res(0x00) == 0x1357u, "PC-relative read %04x (decrypted through the fetch map)", res(0x00));
    CHECK(res(0x02) == 0x00D4u, "switch / PC-relative jump table sum %04x", res(0x02));
    CHECK(res(0x04) == 0x2468u, "absolute read of clear data %04x", res(0x04));
    CHECK(res(0x06) == *(zzc_u16 *)(void *)(g_zzc_prg + 0x400u) && res(0x06) != 0x46FCu,
          "data read of 0x400 %04x must be the raw ROM word %04x", res(0x06), *(zzc_u16 *)(void *)(g_zzc_prg + 0x400u));
    CHECK(res(0x08) == 0xBEEFu && res(0x0A) == 0xFFFFu, "EEPROM 64 x 16 by the 68000: cell 5 %04x cell 6 %04x",
          res(0x08), res(0x0A));
    CHECK(res(0x0C) + 6u >= frames && res(0x0E) + 6u >= frames && res(0x0C) <= frames, "vblank %u raster %u interrupts for %u frames",
          res(0x0C), res(0x0E), (unsigned)frames);
    /* inputs, active low: IN0 = P2 (high byte) | P1; IN1 kicks; IN2 starts, coins, P2 kick 3, service */
    CHECK(res(0x10) == (zzc_u16)~((0x01u | 0x10u) | ((0x08u | 0x40u) << 8)), "IN0 %04x", res(0x10));
    CHECK(res(0x12) == (zzc_u16)~(0x01u | 0x04u | 0x20u), "IN1 %04x", res(0x12));
    CHECK((res(0x14) & 0xFFFEu) == (zzc_u16)(~(0x0100u | 0x2000u | 0x4000u | 0x0004u) & 0xFFFEu), "IN2 %04x", res(0x14));

    /* ---- picture: sprite above scroll 1, sprite hidden below it, raster split ---- */
    {
        const zzc_u16 *ix = zzc_video_index_frame();
        const zzc_u32 *pal = zzc_machine_palette();
        zzc_u16 a = ix[104 * ZZC_SRC_W + 104], b = ix[104 * ZZC_SRC_W + 204];
        zzc_u16 top = ix[50 * ZZC_SRC_W + 2], low = ix[150 * ZZC_SRC_W + 2];
        CHECK(a == 0x015u, "sprite above scroll 1: index %03x (palette 1, pen 5)", a);
        CHECK(b == 0x203u, "sprite below scroll 1 must be hidden: index %03x (lower slice, column 26: pen 3)", b);
        CHECK(top == 0x203u && low == 0x206u, "raster split: top slice %03x (pen 3), lower slice %03x (pen 6, +8 px)",
              top, low);
        CHECK(pal[0x015] == pal_argb(0, 1, 15u - 5u) && pal[0x203] == pal_argb(1, 0, 15u - 3u),
              "colours %08x %08x", (unsigned)pal[0x015], (unsigned)pal[0x203]);
        CHECK(ZZC_SH(ZZC_SH_RASTER_SLICES) == 2u && nRasterline[1] == 100 - 16,
              "raster slices %u, second starts at %d", (unsigned)ZZC_SH(ZZC_SH_RASTER_SLICES), nRasterline[1]);
        CHECK(ix[0] == 0x203u && ix[223 * ZZC_SRC_W + 383] != 0xC00u, "frame corners %03x %03x", ix[0], ix[223 * ZZC_SRC_W + 383]);
        CHECK(ZZC_SH(ZZC_SH_OBJ_BANK) == 1u && ZZC_SH(ZZC_SH_OBJ_COUNT) == 3u, "object bank %u, sprites %u",
              (unsigned)ZZC_SH(ZZC_SH_OBJ_BANK), (unsigned)ZZC_SH(ZZC_SH_OBJ_COUNT));
        /* the sprite written through the 0x700000 window into the bank being shown */
        CHECK(ix[54 * ZZC_SRC_W + 304] == 0x035u, "sprite added through the object window: index %03x (palette 3, pen 5)",
              ix[54 * ZZC_SRC_W + 304]);
        CHECK(pal[0x035] == pal_argb(0, 3, 15u - 5u), "its colour %08x", (unsigned)pal[0x035]);
        CHECK(ZZC_SH(ZZC_SH_OBJWIN_BYTES) == 10u && ZZC_SH(ZZC_SH_BAD_WRITES) == 0u,
              "object window bytes %u (3 words + 2 bytes + 1 word), writes to no device %u last %06x",
              (unsigned)ZZC_SH(ZZC_SH_OBJWIN_BYTES), (unsigned)ZZC_SH(ZZC_SH_BAD_WRITES),
              (unsigned)ZZC_SH(ZZC_SH_LAST_BAD_ADDR));
        CHECK(nCpsGfxLen == 0xC00000u, "tile length %x", nCpsGfxLen);
    }

    /* ---- sound: the QSound Z80 took the command, keyed a voice on, full left ---- */
    CHECK(CpsZRamC0[1] == 0x42u, "QSound Z80 acknowledge %02x", CpsZRamC0[1]);
    CHECK(CpsZRamF0[1] > 100u, "Z80 interrupts counted %u", CpsZRamF0[1]);
    CHECK(ZZC_SH(ZZC_SH_YM_KEYON) == 1u && ZZC_SH(ZZC_SH_SND_PEAK) > 1000u, "QSound key-on %u peak %u",
          (unsigned)ZZC_SH(ZZC_SH_YM_KEYON), (unsigned)ZZC_SH(ZZC_SH_SND_PEAK));
    CHECK(ZZC_SH(ZZC_SH_PCM_CHANNELS) == 2u && nfr > 20000u && lpeak > 1000 && rpeak == 0,
          "stereo ring: %u frames, L peak %d, R peak %d", (unsigned)nfr, lpeak, rpeak);

    printf("cps2: frames %u, vblank %u raster %u, slices %u, sprites %u, keyon %u peak %u, eeprom cell %04x, "
           "pcrel %04x, decrypt %u us\n", (unsigned)ZZC_SH(ZZC_SH_FRAME), res(0x0C), res(0x0E),
           (unsigned)ZZC_SH(ZZC_SH_RASTER_SLICES), (unsigned)ZZC_SH(ZZC_SH_OBJ_COUNT), (unsigned)ZZC_SH(ZZC_SH_YM_KEYON),
           (unsigned)ZZC_SH(ZZC_SH_SND_PEAK), res(0x08), res(0x00), (unsigned)ZZC_SH(ZZC_SH_CPS2_DECRYPT_US));
    /* no error may be left in the shared block, even one raised during the reset with the game
       otherwise fine: the launcher stops on ANY error. */
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0u, "error %u left in the shared block, aux %08x",
          (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    CHECK(ZZC_SH(ZZC_SH_EXEC_BAD_COUNT) == 0u, "68000 executed unmapped memory %u times, last %06x",
          (unsigned)ZZC_SH(ZZC_SH_EXEC_BAD_COUNT), (unsigned)ZZC_SH(ZZC_SH_LAST_EXEC_ADDR));
    zzc_diag_dump(0u);                                   /* the dump the launcher saves */
    dump(outdir, "diag.bin", (const void *)(zzc_u32)ZZC_ARM_STAGE, 0x4000u);
    /* level 100 % and the limiter. The synthetic game stays within 16 bits: the limiter
       must not touch a sample (tests/limiter_test.c covers the limiter itself). */
    {
        zzc_u32 raw = ZZC_SH(ZZC_SH_SND_PEAK_RAW), out = ZZC_SH(ZZC_SH_SND_PEAK);
        CHECK(ZZC_SH(ZZC_SH_SND_LEVEL) == 100u && raw != 0u && raw <= 32767u && out == raw &&
              ZZC_SH(ZZC_SH_SND_CLIPPED) == 0u, "sound level %u raw peak %u peak %u clipped %u",
              (unsigned)ZZC_SH(ZZC_SH_SND_LEVEL), (unsigned)raw, (unsigned)out, (unsigned)ZZC_SH(ZZC_SH_SND_CLIPPED));
        CHECK(ZZC_SH(ZZC_SH_SND_LIM_SCALED) == 0u && ZZC_SH(ZZC_SH_SND_LIM_STARTS) == 0u &&
              ZZC_SH(ZZC_SH_SND_LIM_MIN) == 65536u, "limiter touched the sound: scaled %u starts %u lowest gain %u",
              (unsigned)ZZC_SH(ZZC_SH_SND_LIM_SCALED), (unsigned)ZZC_SH(ZZC_SH_SND_LIM_STARTS),
              (unsigned)ZZC_SH(ZZC_SH_SND_LIM_MIN));
        printf("cps2: sound level %u %%, raw peak %u, output peak %u, limiter idle; object window bytes %u\n",
               (unsigned)ZZC_SH(ZZC_SH_SND_LEVEL), (unsigned)raw, (unsigned)out, (unsigned)ZZC_SH(ZZC_SH_OBJWIN_BYTES));
    }
    printf("cps2: 68000 at the end: PC %06x SP %08x SR %04x\n", (unsigned)ZZC_SH(ZZC_SH_M68K_PC),
           (unsigned)ZZC_SH(ZZC_SH_M68K_SP), (unsigned)ZZC_SH(ZZC_SH_M68K_SR));
    printf("HOST TEST CPS2: %s\n", g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}
