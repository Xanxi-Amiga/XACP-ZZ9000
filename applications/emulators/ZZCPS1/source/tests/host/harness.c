/*
 * harness.c - host regression harness for the ZZCPS-1 Core1 blob (tests only).
 *
 * It links the REAL blob sources (Cyclone, CZ80, the CPS-1 engine, ROM decoder, sound board,
 * video conversion, and the command / frame logic of zzc_main.c, included below) and replaces
 * only what cannot exist under qemu-arm user mode: the MMU, the caches and the PMU counter.
 * The absolute addresses of the memory plan are mapped with mmap, so nothing is re-pointed.
 * It then plays the launcher: INIT, game selection, file by file ROM transfer, COMMIT, START,
 * buffer hand-over.
 *
 * usage: qemu-arm harness.elf <rom directory> <output directory> [frames] [scan|scan448|rot90|rot270|ghouls|cat:<set>]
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
static zzc_u32 g_one_way_on, g_one_way_calls;
int g_zzc_l2_fix = 1;
zzc_u32 zzc_mmu_par(zzc_u32 a) { return (a >= ZZC_ARM_ARENA_LIMIT && a < 0x40000000u) ? 1u : ((a & 0xFFFFF000u) | 0xD4u); }
zzc_u32 zzc_l2_enabled(void) { return 1u; }
zzc_u32 zzc_actlr_one_way(int on) { g_one_way_on = (zzc_u32)on; g_one_way_calls++; return on ? 0x147u : 0x47u; }
void mmu_init(void) { }
void zz_install_vectors(void) { }
static zzc_u32 g_wbwa_calls;
void mmu_set_wbwa(zzc_u32 addr, zzc_u32 len) { (void)addr; (void)len; g_wbwa_calls++; }
zzc_u32 mmu_get_desc(zzc_u32 addr) { (void)addr; return 0; }
void dcache_clean_range(void *addr, zzc_u32 len) { (void)addr; (void)len; }
void dcache_inval_range(void *addr, zzc_u32 len) { (void)addr; (void)len; }

/* Linux mmap2 through a raw syscall (qemu-arm user mode), newlib has no mmap. */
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

#define VRAM_BASE 0x02000000u                      /* fake Picasso96 VRAM, below the blob */
#define VRAM_PITCH (ZZC_SCREEN_W * 4u)
#define VRAM_BUF   (VRAM_PITCH * ZZC_SCREEN_H)

extern unsigned char *CpsRamFF;                    /* 68000 work RAM, host-order words */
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

static void select_game(const zzc_game_t *g)
{
    ZZC_SH(ZZC_SH_GAME_ID) = g->id;
    ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g);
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

/* A1 - ghouls: synthetic files (tests/make_synth_ghouls.py), transfer in reverse order with a
   wrong hint on every file (CRC check is off here, so the hint decides: reverse order proves that
   the transfer order does not matter), then the stores are dumped for check_host.py. */
static int run_ghouls(const char *romdir, const char *outdir)
{
    const zzc_game_t *g = zzc_game_by_set("ghouls");
    int i;
    if (!g) { printf("ghouls not in the catalog\n"); return 2; }
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "ghouls ROM_BEGIN err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR),
          (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    CHECK(ZZC_SH(ZZC_SH_DIP_B) == 0xFDu, "ghouls DIP B default %02x", (unsigned)ZZC_SH(ZZC_SH_DIP_B));
    for (i = (int)g->nroms - 1; i >= 0; i--) {
        zzc_u32 size = (zzc_u32)g->roms[i].size, off = 0;
        unsigned char *d = load(romdir, g->roms[i].name, size);
        if (file_begin(size, (zzc_u32)i) != 0) { printf("FILE_BEGIN rejected\n"); return 2; }
        while (off < size) {
            zzc_u32 n = size - off > 0x10000u ? 0x10000u : size - off;
            if (send_chunk(off, d + off, n) != 0) { printf("chunk rejected\n"); return 2; }
            off += n;
        }
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "ghouls file %d not identified", i);
        free(d);
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "ghouls COMMIT err %u aux %x", (unsigned)ZZC_SH(ZZC_SH_ERROR),
          (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    dump(outdir, "store_gfx.bin", g_zzc_gfx, 0x300000u);
    dump(outdir, "store_prg.bin", g_zzc_prg, 0x100000u);
    dump(outdir, "store_z80.bin", g_zzc_z80, 0x10000u);
    dump(outdir, "store_oki.bin", g_zzc_oki, 0x40000u);
    cmd(ZZC_CMD_START);                                /* the engine accepts the board (4-way, DM620) */
    CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING, "ghouls START status %x err %u",
          (unsigned)ZZC_SH(ZZC_SH_STATUS), (unsigned)ZZC_SH(ZZC_SH_ERROR));
    printf("ghouls: files=%u entries=%u\nharness failures: %d\n", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_RX),
           (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK), g_fail);
    return g_fail ? 1 : 0;
}

/* A2a - cat:<set>: every catalog entry, in its own process. Synthetic files built here with
   the sizes of the entry (pseudo-random bytes, no Capcom data); the 68000 image at 0 holds the
   reset vectors (SSP 0x00FF0000, PC 0x400) and "bra.s *" at 0x400, split over the even / odd /
   word files exactly as the decoders expect. The test proves that the entry is accepted
   (ROM_BEGIN: board, spans, sizes), that every file is identified, that COMMIT finds the
   vectors where the 68000 reads them, and that the engine starts and runs this B-board
   (CPS-B id, mapper) for 30 frames without stopping. */
static zzc_u8 cat_image(zzc_u32 a)
{
    static const zzc_u8 head[8] = { 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00 };
    if (a < 8u) return head[a];
    if (a == 0x400u) return 0x60;
    if (a == 0x401u) return 0xFE;
    return 0xFFu;
}

/* A5 - qsound: the Warriors of Fate entry with a synthetic Kabuki-encrypted Z80 program (built
   below with the wof key, no Capcom code), checking the opcode / data split, the bank, the two
   shared RAMs, the 250 Hz interrupt, the QSound registers and the EEPROM. */
extern int zzc_kabuki_byte(unsigned key_index, zzc_u32 a, int value, int as_opcode);
extern zzc_u8 *CpsZRamC0, *CpsZRamF0;
extern int  EEPROMRead(void);
extern void EEPROMWriteBit(int bit);
extern void EEPROMSetCSLine(int state);
extern void EEPROMSetClockLine(int state);
static int g_qs_mode;
static zzc_u32 g_qs_rd, g_qs_frames;
static int g_qs_lpeak, g_qs_rpeak;
static zzc_u32 g_qs_pos;
static unsigned char *g_qs_file;
/* zzc_kabuki_byte() decodes; find the encrypted byte that decodes to v */
static void qs_put(int v, int op)
{
    int e;
    for (e = 0; e < 256; e++)
        if (zzc_kabuki_byte(1u, g_qs_pos, e, op) == v) break;
    g_qs_file[g_qs_pos++] = (unsigned char)e;
}
static void qs_op(int v) { qs_put(v, 1); }
static void qs_arg(int v) { qs_put(v, 0); }
static void qs_ld_mem_a(zzc_u32 a) { qs_op(0x32); qs_arg((int)(a & 0xFF)); qs_arg((int)(a >> 8)); }
static void qs_ld_a_mem(zzc_u32 a) { qs_op(0x3A); qs_arg((int)(a & 0xFF)); qs_arg((int)(a >> 8)); }
static void qs_ld_a(int v) { qs_op(0x3E); qs_arg(v); }
static void qs_reg(int reg, int val)
{
    qs_ld_a(val >> 8); qs_ld_mem_a(0xD000u);
    qs_ld_a(val & 0xFF); qs_ld_mem_a(0xD001u);
    qs_ld_a(reg); qs_ld_mem_a(0xD002u);
}
static void qs_build(unsigned char *d)
{
    g_qs_file = d;
    g_qs_pos = 0x0000u;
    qs_op(0xF3);                                   /* DI */
    qs_op(0x31); qs_arg(0xF0); qs_arg(0xFF);       /* LD SP,FFF0 */
    qs_op(0xED); qs_op(0x56);                      /* IM 1 */
    qs_ld_a(1); qs_ld_mem_a(0xD003u);              /* bank 1 */
    qs_ld_a_mem(0x8000u); qs_ld_mem_a(0xF000u);    /* first byte of bank 1 -> F000 */
    qs_ld_a_mem(0x0100u); qs_ld_mem_a(0xF001u);    /* data view of 0x0100 -> F001 */
    qs_op(0xFB);                                   /* EI */
    qs_op(0x18); qs_arg(0xFE);                     /* JR $ */
    g_qs_pos = 0x0038u;                            /* IM 1 handler */
    qs_op(0xF5);                                   /* PUSH AF */
    qs_ld_a_mem(0xC001u); qs_op(0x3C); qs_ld_mem_a(0xC001u);   /* interrupts taken -> C001 */
    qs_reg(0x78, 0x0000);                          /* bank of channel 0 (through channel 15) */
    qs_reg(0x01, 0x0000);                          /* start */
    qs_reg(0x05, 0x1000);                          /* end */
    qs_reg(0x04, 0x0800);                          /* loop */
    qs_reg(0x02, 0x1000);                          /* pitch */
    qs_reg(0x80, 0x0010);                          /* pan: full left (A7: the right channel stays silent) */
    qs_reg(0x06, 0x1000);                          /* volume: key on */
    qs_op(0xF1); qs_op(0xFB); qs_op(0xED); qs_op(0x4D);   /* POP AF, EI, RETI */
    g_qs_pos = 0x0100u;
    qs_arg(0x5A);
}

static void ee_clock(int cs, int bit)
{
    EEPROMWriteBit(bit);
    EEPROMSetCSLine(cs ? 0 : 1);                   /* FB Alpha EEPROMWrite: cs set -> CLEAR_LINE */
    EEPROMSetClockLine(0);
    EEPROMSetClockLine(1);
}
static void ee_cmd(const char *bits, int addr, int abits, int data, int dbits)
{
    int i;
    for (i = 0; bits[i]; i++) ee_clock(1, bits[i] == '1');
    for (i = abits - 1; i >= 0; i--) ee_clock(1, (addr >> i) & 1);
    for (i = dbits - 1; i >= 0; i--) ee_clock(1, (data >> i) & 1);
}
static int ee_read_n(int addr, int abits, int dbits)
{
    int i, v = 0;
    ee_cmd("0110", addr, abits, 0, 0);
    for (i = 0; i < dbits; i++) { ee_clock(1, 0); v = (v << 1) | (EEPROMRead() & 1); }
    EEPROMSetCSLine(1);                            /* deselect */
    return v;
}
static int ee_read(int addr) { return ee_read_n(addr, 7, 8); }

/* Pang! 3, 93C46 as 64 x 16 bits */
static void pang3_eeprom_checks(void)
{
    int v;
    CHECK(ZZC_SH(ZZC_SH_EEPROM_SIZE) == 128u, "pang3 eeprom size %u", (unsigned)ZZC_SH(ZZC_SH_EEPROM_SIZE));
    v = ee_read_n(0x21, 6, 16);
    CHECK(v == 0xFFFF, "pang3 eeprom erased cell %04x", v);
    ee_cmd("0101", 0x21, 6, 0xBEEF, 16); EEPROMSetCSLine(1);
    ee_cmd("0101", 0x3F, 6, 0x1234, 16); EEPROMSetCSLine(1);
    v = ee_read_n(0x21, 6, 16);
    CHECK(v == 0xBEEF, "pang3 eeprom cell 21 %04x", v);
    v = ee_read_n(0x3F, 6, 16);
    CHECK(v == 0x1234, "pang3 eeprom cell 3F %04x", v);
    printf("pang3: eeprom 64 x 16 write / read %s\n", g_fail ? "FAIL" : "ok");
}

static void qs_checks(const zzc_game_t *g)
{
    zzc_u32 irqs = ZZC_SH(ZZC_SH_YM_IRQS), expect;
    int v;
    expect = (zzc_u32)(((zzc_u64)ZZC_SH(ZZC_SH_FRAME) * g->m68k_cycles_frame * g->z80_hz / g->m68k_hz) / 32000u);
    CHECK(CpsZRamF0[0] == g_zzc_z80[0xC000u], "qsound bank 1: F000 %02x, ROM 0xC000 %02x", CpsZRamF0[0], g_zzc_z80[0xC000u]);
    CHECK(CpsZRamF0[1] == 0x5Au, "qsound data view: F001 %02x", CpsZRamF0[1]);
    CHECK(irqs + 2u >= expect && irqs <= expect + 2u, "qsound irqs %u, expected %u", (unsigned)irqs, (unsigned)expect);
    CHECK(((CpsZRamC0[1] - (irqs & 0xFFu)) & 0xFFu) <= 1u || ((irqs & 0xFFu) - CpsZRamC0[1]) <= 1u,
          "qsound irqs taken %u raised %u", CpsZRamC0[1], (unsigned)irqs);
    CHECK(ZZC_SH(ZZC_SH_YM_WRITES) >= 7u * (irqs - 1u), "qsound register writes %u", (unsigned)ZZC_SH(ZZC_SH_YM_WRITES));
    CHECK(ZZC_SH(ZZC_SH_YM_KEYON) == 1u && ZZC_SH(ZZC_SH_OKI_STATUS) == 1u, "qsound key-on %u playing %u",
          (unsigned)ZZC_SH(ZZC_SH_YM_KEYON), (unsigned)ZZC_SH(ZZC_SH_OKI_STATUS));
    CHECK(ZZC_SH(ZZC_SH_SND_PEAK) > 1000u, "qsound peak %u", (unsigned)ZZC_SH(ZZC_SH_SND_PEAK));
    CHECK(ZZC_SH(ZZC_SH_EEPROM_SIZE) == 128u, "eeprom size %u", (unsigned)ZZC_SH(ZZC_SH_EEPROM_SIZE));
    CHECK(ZZC_SH(ZZC_SH_PCM_CHANNELS) == 2u, "qsound PCM channels %u (A7: stereo)", (unsigned)ZZC_SH(ZZC_SH_PCM_CHANNELS));
    CHECK(g_qs_frames > 20000u && g_qs_lpeak > 1000 && g_qs_rpeak == 0, "qsound stereo ring: %u frames, L peak %d, R peak %d",
          (unsigned)g_qs_frames, g_qs_lpeak, g_qs_rpeak);
    v = ee_read(0x05);
    CHECK(v == 0xFF, "eeprom erased cell %02x", v);
    ee_cmd("0101", 0x05, 7, 0xA6, 8); EEPROMSetCSLine(1);
    ee_cmd("0101", 0x7F, 7, 0x3C, 8); EEPROMSetCSLine(1);
    v = ee_read(0x05);
    CHECK(v == 0xA6, "eeprom cell 5 %02x", v);
    v = ee_read(0x7F);
    CHECK(v == 0x3C, "eeprom cell 7F %02x", v);
    ee_cmd("0111", 0x05, 7, 0, 0); EEPROMSetCSLine(1);
    v = ee_read(0x05);
    CHECK(v == 0xFF, "eeprom erase %02x", v);
    printf("qsound: irqs %u taken %u, writes %u, key-on %u, peak %u, F000 %02x F001 %02x, stereo %u frames L %d R %d, eeprom ok%s\n",
           (unsigned)irqs, CpsZRamC0[1], (unsigned)ZZC_SH(ZZC_SH_YM_WRITES), (unsigned)ZZC_SH(ZZC_SH_YM_KEYON),
           (unsigned)ZZC_SH(ZZC_SH_SND_PEAK), CpsZRamF0[0], CpsZRamF0[1], (unsigned)g_qs_frames, g_qs_lpeak, g_qs_rpeak,
           g_fail ? " FAIL" : "");
}

static int run_catalog(const char *set, const char *outdir)
{
    const zzc_game_t *g = zzc_game_by_set(set);
    zzc_u32 i, f, seed = 0x1234567u;
    /* willow (4 word + 8 byte tile files of 128 KiB, two sample files) and unsquad (one sample
       file in a 256 KiB region): files and stores are dumped for an independent layout check */
    int cat_dump = (strcmp(set, "willow") == 0 || strcmp(set, "unsquad") == 0 ||
                    strcmp(set, "pang3") == 0);          /* split tiles, decrypted program */
    if (!g) { printf("%s not in the catalog\n", set); return 2; }
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "%s ROM_BEGIN err %u aux %x", set, (unsigned)ZZC_SH(ZZC_SH_ERROR),
          (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    if (g_fail) return 1;
    CHECK(ZZC_SH(ZZC_SH_DIP_A) == g->dip_default[0] && ZZC_SH(ZZC_SH_DIP_B) == g->dip_default[1] &&
          ZZC_SH(ZZC_SH_DIP_C) == g->dip_default[2], "%s DIP defaults", set);
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        zzc_u32 size = (zzc_u32)r->size, off = 0, k;
        unsigned char *d = malloc(size);
        if (!d) return 2;
        for (k = 0; k < size; k++) {
            seed = seed * 1103515245u + 12345u;
            d[k] = (unsigned char)(seed >> 16);
        }
        for (k = 0; k < 0x402u; k++) {               /* the 68000 image */
            zzc_u32 a = r->base;
            if (r->kind == ZZC_RK_PRG_EVEN && (k & 1u) == 0u && k / 2u < size && a + k < 0x402u)
                d[k / 2u] = cat_image(a + k);
            if (r->kind == ZZC_RK_PRG_ODD && (k & 1u) == 1u && k / 2u < size && a + k < 0x402u)
                d[k / 2u] = cat_image(a + k);
            if (r->kind == ZZC_RK_PRG_WORDS && a + k < 0x402u && k < size)
                d[k ^ 1u] = cat_image(a + k);        /* the file holds host-order (LE) words */
            if (r->kind == ZZC_RK_PRG_WORDS_SWAP && a + k < 0x402u && k < size)
                d[k] = cat_image(a + k);
        }
        if (g_qs_mode && r->kind == ZZC_RK_Z80)
            qs_build(d);
        if (cat_dump) dump(outdir, r->name, d, size);   /* for check_host.py's layout check */
        if (file_begin(size, i) != 0) { printf("%s FILE_BEGIN rejected %u\n", set, (unsigned)i); return 2; }
        while (off < size) {
            zzc_u32 n = size - off > 0x10000u ? 0x10000u : size - off;
            if (send_chunk(off, d + off, n) != 0) { printf("%s chunk rejected\n", set); return 2; }
            off += n;
        }
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "%s file %s not identified", set, r->name);
        free(d);
    }
    CHECK(ZZC_SH(ZZC_SH_ROM_BYTES) == zzc_game_rom_bytes(g), "%s byte count", set);
    cmd(ZZC_CMD_ROM_COMMIT);
    if (cat_dump) {
        dump(outdir, "store_gfx.bin", g_zzc_gfx, g->gfx_size);
        dump(outdir, "store_prg.bin", g_zzc_prg, g->prg_size);
        dump(outdir, "store_oki.bin", g_zzc_oki, g->oki_size);
    }
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_RESET_PC) == 0x400u, "%s COMMIT err %u ssp %08x pc %08x",
          set, (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_RESET_SSP), (unsigned)ZZC_SH(ZZC_SH_RESET_PC));
    if (g_fail) return 1;
    ZZC_SH(ZZC_SH_P96_W) = ZZC_SCREEN_W;
    ZZC_SH(ZZC_SH_P96_H) = ZZC_SCREEN_H;
    ZZC_SH(ZZC_SH_P96_PITCH) = VRAM_PITCH;
    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE;
    ZZC_SH(ZZC_SH_RENDER_SEQ) = 1;
    ZZC_SH(ZZC_SH_P96_ENABLE) = 1;
    cmd(ZZC_CMD_START);
    CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING, "%s START status %x err %u aux %08x", set,
          (unsigned)ZZC_SH(ZZC_SH_STATUS), (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
    if (g_qs_mode) ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;        /* the stereo ring is read below */
    for (f = 0; f < (g_qs_mode ? 60u : 30u) && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING; f++) {
        run_one_frame();
        if (g_qs_mode) {   /* AHI's part, stereo frames L,R */
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
            while (g_qs_rd != wr) {
                zzc_u8 *r = (zzc_u8 *)ZZC_ARM_PCM + g_qs_rd;
                int l = (short)(r[0] | (r[1] << 8)), rr = (short)(r[2] | (r[3] << 8));
                g_qs_frames++;
                if ((l < 0 ? -l : l) > g_qs_lpeak) g_qs_lpeak = (l < 0 ? -l : l);
                if ((rr < 0 ? -rr : rr) > g_qs_rpeak) g_qs_rpeak = (rr < 0 ? -rr : rr);
                g_qs_rd = (g_qs_rd + 4u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = g_qs_rd;
        }
        ZZC_SH(ZZC_SH_RENDER_SEQ)++;
    }
    /* a vertical game is shown turned by its own rotation, its joystick is not turned */
    CHECK(ZZC_SH(ZZC_SH_ROT_ACTIVE) == g->rotation && ZZC_SH(ZZC_SH_INPUT_ROT_DEG) == 0u,
          "%s rotation %u (game %u) input %u", set, (unsigned)ZZC_SH(ZZC_SH_ROT_ACTIVE), (unsigned)g->rotation,
          (unsigned)ZZC_SH(ZZC_SH_INPUT_ROT_DEG));
    CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING && ZZC_SH(ZZC_SH_FRAME) >= 30u, "%s stopped at frame %u err %u",
          set, (unsigned)ZZC_SH(ZZC_SH_FRAME), (unsigned)ZZC_SH(ZZC_SH_ERROR));
    {   /* the engine's tile length = every tile file (Pang! 3 A6 regression: 0 -> black) */
        extern unsigned int nCpsGfxLen;
        zzc_u32 tiles = 0;
        for (i = 0; i < g->nroms; i++)
            if (g->roms[i].kind == ZZC_RK_GFX_W || g->roms[i].kind == ZZC_RK_GFX_B ||
                g->roms[i].kind == ZZC_RK_GFX_W_SPLIT)
                tiles += (zzc_u32)g->roms[i].size;
        CHECK(tiles != 0u && nCpsGfxLen == tiles + ((g->quirks & ZZC_Q_STARS) ? ZZC_STAR_SIZE : 0u),
              "%s tile length %u, files %u", set, (unsigned)nCpsGfxLen, (unsigned)tiles);
    }
    if (g_qs_mode)
        qs_checks(g);
    if (strcmp(set, "pang3") == 0)
        pang3_eeprom_checks();
    printf("catalog %-9s id %08x fp %08x files %u bytes %u frames %u pc %08x: %s\n", set, (unsigned)g->id,
           (unsigned)zzc_game_fingerprint(g), (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK), (unsigned)zzc_game_rom_bytes(g),
           (unsigned)ZZC_SH(ZZC_SH_FRAME), (unsigned)ZZC_SH(ZZC_SH_RESET_PC), g_fail ? "FAIL" : "ok");
    return g_fail ? 1 : 0;
}

static zzc_u16 ram16(zzc_u32 a) { return *(zzc_u16 *)(void *)(CpsRamFF + (a & 0xFFFFu)); }

int main(int argc, char **argv)
{
    const char *romdir = argc > 1 ? argv[1] : ".";
    const char *outdir = argc > 2 ? argv[2] : ".";
    zzc_u32 frames = argc > 3 ? (zzc_u32)atoi(argv[3]) : 130u;
    const char *mode = argc > 4 ? argv[4] : "";
    zzc_u32 rows = (mode[0] == 's') ? ((mode[4] == '4') ? 224u : 240u) : ZZC_SCREEN_H; /* scan / scan448 */
    zzc_u32 rot = (mode[0] == 'r') ? (zzc_u32)atoi(mode + 3) : ZZC_ROT_REQ_NATIVE;   /* rot90 / rot270 */
    const zzc_game_t *g = zzc_game_by_set("strider");
    zzc_u32 f, i, last_ready = 0, panned = 0, buf = 0, pcm_rd = 0;
    static const zzc_u32 sizes[4] = { 0x10000u, 0x7FFEu, 0x2u, 0xFFFEu };
    char name[512];
    FILE *pcm;

    if (sys_mmap_fixed(ZZC_ARM_SHARED, 0x1000) != (long)ZZC_ARM_SHARED ||
        sys_mmap_fixed(ZZC_ARM_STAGE, ZZC_STAGE_CHUNK) != (long)ZZC_ARM_STAGE ||
        sys_mmap_fixed(ZZC_ARM_PCM, ZZC_PCM_SIZE) != (long)ZZC_ARM_PCM ||
        sys_mmap_fixed(ZZC_ARM_ARENA_BASE, ZZC_ARM_ROMSTORE_END - ZZC_ARM_ARENA_BASE) != (long)ZZC_ARM_ARENA_BASE ||
        sys_mmap_fixed(VRAM_BASE, 3u * VRAM_BUF) != (long)VRAM_BASE) {
        printf("mmap of the fixed plan failed\n");
        return 2;
    }

    shared_defaults();
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;

    if (mode[0] == 'g')                                /* decoders of the "ghouls" entry */
        return run_ghouls(romdir, outdir);
    if (mode[0] == 'c' && mode[1] == 'a' && mode[2] == 't' && mode[3] == ':')   /* one entry */
        return run_catalog(mode + 4, outdir);
    if (strcmp(mode, "qsound") == 0) {                 /* QSound board */
        g_qs_mode = 1;
        return run_catalog("wof", outdir);
    }

    /* ---- protocol error paths ---- */
    cmd(ZZC_CMD_INIT);
    CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_READY && ZZC_SH(ZZC_SH_ERROR) == 0, "INIT");
    cmd(ZZC_CMD_START);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_NOT_READY && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_ERROR, "START without ROM");
    cmd(ZZC_CMD_INIT);
    CHECK(send_chunk(0, (const unsigned char *)"....", 4) == ZZC_ERR_ROM_STATE, "CHUNK before BEGIN");
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = 0x7FFFFFFFu;
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_UNKNOWN, "unknown game id");
    cmd(ZZC_CMD_INIT);
    ZZC_SH(ZZC_SH_GAME_ID) = g->id; ZZC_SH(ZZC_SH_GAME_FP) = zzc_game_fingerprint(g) ^ 1u;
    cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_GAME_FP, "catalog fingerprint mismatch");
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_GAME_ROMS) == g->nroms, "ROM_BEGIN");
    CHECK(file_begin(3, 0) == ZZC_ERR_ROM_BOUNDS, "odd file size");
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(file_begin(0x100, 0) == 0 && send_chunk(0x10, (const unsigned char *)"....", 4) == ZZC_ERR_ROM_ORDER, "out of order chunk");
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    CHECK(file_begin(0x100, 0) == 0 && send_chunk(0, (const unsigned char *)"....", 3) == ZZC_ERR_ROM_BOUNDS, "odd length");
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    {   /* a file of a size the game has, with the wrong hint: identified as nothing, not an error */
        static unsigned char junk[0x10000];
        CHECK(file_begin(0x10000, 0) == 0 && send_chunk(0, junk, 0x10000) == 0, "junk file");
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 0 && ZZC_SH(ZZC_SH_ROM_UNMATCHED) == 1,
              "a file matching nothing must be reported, not fatal");
    }
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == ZZC_ERR_ROM_INCOMPLETE, "COMMIT of an incomplete set");

    /* ---- real transfer, file by file, with uneven chunk sizes ---- */
    cmd(ZZC_CMD_INIT); select_game(g); cmd(ZZC_CMD_ROM_BEGIN);
    for (i = 0; i < g->nroms; i++) {
        zzc_u32 size = (zzc_u32)g->roms[i].size;
        unsigned char *d = load(romdir, g->roms[i].name, size);
        zzc_u32 off = 0, k = i;
        if (file_begin(size, i) != 0) { printf("FILE_BEGIN rejected: %u\n", (unsigned)i); return 2; }
        while (off < size) {
            zzc_u32 n = sizes[k++ & 3u];
            if (n > size - off) n = size - off;
            if (send_chunk(off, d + off, n) != 0) {
                printf("chunk rejected: file %u off %u err %u aux %08x\n", (unsigned)i, (unsigned)off,
                       (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
                return 2;
            }
            off += n;
        }
        cmd(ZZC_CMD_FILE_END);
        CHECK(ZZC_SH(ZZC_SH_ERROR) == 0 && ZZC_SH(ZZC_SH_ROM_MATCHES) == 1, "file %u not identified", (unsigned)i);
        free(d);
    }
    CHECK(ZZC_SH(ZZC_SH_ROM_FILES_OK) == g->nroms && ZZC_SH(ZZC_SH_ROM_OK(0)) == 0xFFFFu,
          "entries filled %u mask %08x", (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_OK), (unsigned)ZZC_SH(ZZC_SH_ROM_OK(0)));
    CHECK(ZZC_SH(ZZC_SH_ROM_BYTES) == zzc_game_rom_bytes(g), "byte count");
    cmd(ZZC_CMD_ROM_COMMIT);
    CHECK(ZZC_SH(ZZC_SH_ERROR) == 0, "COMMIT err %u", (unsigned)ZZC_SH(ZZC_SH_ERROR));
    printf("commit: ssp=%08x pc=%08x chunks=%u files=%u core1_us=%u\n", (unsigned)ZZC_SH(ZZC_SH_RESET_SSP),
           (unsigned)ZZC_SH(ZZC_SH_RESET_PC), (unsigned)ZZC_SH(ZZC_SH_ROM_CHUNKS),
           (unsigned)ZZC_SH(ZZC_SH_ROM_FILES_RX), (unsigned)ZZC_SH(ZZC_SH_ROM_CRC_TIME_US));
    dump(outdir, "store_gfx.bin", g_zzc_gfx, 0x402000u);
    dump(outdir, "store_prg.bin", g_zzc_prg, 0x100000u);
    dump(outdir, "store_z80.bin", g_zzc_z80, 0x10000u);
    dump(outdir, "store_oki.bin", g_zzc_oki, 0x40000u);
    cmd(ZZC_CMD_INIT);                                 /* the PAR of the arena regions */
    CHECK(ZZC_SH(ZZC_SH_PAR_GUARD) & 1u, "guard PAR must report a fault");

    /* ---- run, playing the launcher's part ---- */
    ZZC_SH(ZZC_SH_P96_W) = ZZC_SCREEN_W;
    ZZC_SH(ZZC_SH_P96_H) = rows;
    ZZC_SH(ZZC_SH_P96_PITCH) = VRAM_PITCH;
    ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE;
    ZZC_SH(ZZC_SH_RENDER_SEQ) = 1;
    ZZC_SH(ZZC_SH_P96_ENABLE) = 1;
    ZZC_SH(ZZC_SH_INPUT_P1) = ZZC_IN_RIGHT | ZZC_IN_LEFT | ZZC_IN_B1 | ZZC_IN_COIN | ZZC_IN_START;
    ZZC_SH(ZZC_SH_INPUT_P2) = ZZC_IN_B2;
    ZZC_SH(ZZC_SH_INPUT_SYS) = 0;
    ZZC_SH(ZZC_SH_ROT_REQUEST) = rot;
    cmd(ZZC_CMD_START);
    if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
        printf("START failed: status %x error %u aux %08x\n", (unsigned)ZZC_SH(ZZC_SH_STATUS),
               (unsigned)ZZC_SH(ZZC_SH_ERROR), (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
        return 2;
    }
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 1;                   /* the launcher does this once AHI is up */
    snprintf(name, sizeof(name), "%s/audio_s16le_22050_mono.raw", outdir);
    pcm = fopen(name, "wb");

    for (f = 0; f < frames; f++) {
        run_one_frame();
        if (ZZC_SH(ZZC_SH_STATUS) != ZZC_ST_RUNNING) {
            printf("stopped at frame %u: status %x error %u aux %08x\n", (unsigned)f,
                   (unsigned)ZZC_SH(ZZC_SH_STATUS), (unsigned)ZZC_SH(ZZC_SH_ERROR),
                   (unsigned)ZZC_SH(ZZC_SH_ERROR_AUX));
            g_fail++;
            break;
        }
        if (ZZC_SH(ZZC_SH_FRAME_READY) != last_ready) {      /* "PAN", then hand the next buffer */
            last_ready = ZZC_SH(ZZC_SH_FRAME_READY);
            panned++;
            if (f == 25u || f == 50u || f == 80u || f == 110u) {
                snprintf(name, sizeof(name), "native_%03u.idx", (unsigned)f);
                dump(outdir, name, zzc_video_index_frame(), ZZC_SRC_W * ZZC_SRC_H * 2u);
                snprintf(name, sizeof(name), "palette_%03u.bin", (unsigned)f);
                dump(outdir, name, zzc_machine_palette(), 0x1000u * 4u);
                snprintf(name, sizeof(name), "screen_%03u.argb", (unsigned)f);
                dump(outdir, name, (void *)(VRAM_BASE + buf * VRAM_BUF), VRAM_PITCH * rows);
            }
            buf = (buf + 1u) % 3u;
            ZZC_SH(ZZC_SH_P96_BASE) = VRAM_BASE + buf * VRAM_BUF;
            ZZC_SH(ZZC_SH_RENDER_SEQ)++;
        }
        {   /* AHI's part: consume what was produced */
            zzc_u32 wr = ZZC_SH(ZZC_SH_PCM_WRITE);
            while (pcm_rd != wr) {
                fputc(((unsigned char *)ZZC_ARM_PCM)[pcm_rd], pcm);
                pcm_rd = (pcm_rd + 1u) % ZZC_PCM_SIZE;
            }
            ZZC_SH(ZZC_SH_PCM_READ) = pcm_rd;
        }
    }
    fclose(pcm);
    cmd(ZZC_CMD_STOP);
    CHECK(ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_STOPPING, "STOP");

    printf("frames emulated=%u rendered=%u presented=%u wbwa_calls=%u\n", (unsigned)ZZC_SH(ZZC_SH_FRAME),
           (unsigned)ZZC_SH(ZZC_SH_RENDERED), (unsigned)panned, (unsigned)g_wbwa_calls);
    CHECK(g_one_way_on == 0u && g_one_way_calls == 2u * ZZC_SH(ZZC_SH_RENDERED), "one-way allocation left on or unbalanced");
    printf("conversion method=%u one_way_calls=%u pump_calls=%u rate=%u..%u backlog=%u (%u..%u) fifo_drop=%u\n",
           (unsigned)ZZC_SH(ZZC_SH_CONV_METHOD), (unsigned)g_one_way_calls, (unsigned)ZZC_SH(ZZC_SH_PUMP_CALLS),
           (unsigned)ZZC_SH(ZZC_SH_SND_RATE_MIN), (unsigned)ZZC_SH(ZZC_SH_SND_RATE_MAX), (unsigned)ZZC_SH(ZZC_SH_SND_BACKLOG),
           (unsigned)ZZC_SH(ZZC_SH_SND_BACKLOG_MIN), (unsigned)ZZC_SH(ZZC_SH_SND_BACKLOG_MAX), (unsigned)ZZC_SH(ZZC_SH_AQ_DROP_OLD));
    printf("ram: in1=%04x in0=%04x dswa=%04x dswb=%04x dswc=%04x f=%u mid=%04x,%04x hi=%04x,%04x magic=%04x trap=%04x\n",
           ram16(0x8000), ram16(0x8002), ram16(0x8004), ram16(0x8006), ram16(0x8008), ram16(0x800A),
           ram16(0x800C), ram16(0x800E), ram16(0x8010), ram16(0x8012), ram16(0x8020), ram16(0x8100));
    for (i = 0; i < ZZC_SH_PCTRACE0; i++)
        printf("slot %3u = %08x%s", (unsigned)i, (unsigned)ZZC_SH(i), (i % 4u) == 3u ? "\n" : "   ");
    printf("\n");
    for (i = ZZC_SH_GAME_ID; i < ZZC_SH_SLOT_COUNT; i++)
        printf("slot %3u = %08x%s", (unsigned)i, (unsigned)ZZC_SH(i), (i % 4u) == 3u ? "\n" : "   ");
    printf("\nharness failures: %d\n", g_fail);
    return g_fail ? 1 : 0;
}
