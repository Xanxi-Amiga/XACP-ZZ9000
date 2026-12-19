/*
 * zzc_rom.c - ZZNeoGeo ROM reception on Core1 (the transport of ZZCPS3 1.0, ZZCPS-2 1.0 and
 * ZZSystem16 1.0).
 *
 * The game is selected at ROM_BEGIN by its catalog id (zzc_catalog.c); its entry gives every
 * file's size, CRC32 and place in the ROM store. Names play no part on this side.
 *
 * Transport: the launcher sends one file at a time - FILE_BEGIN {size, hint}, FILE_CHUNK
 *   {offset, length} for each 64 KiB at most staged at ARM 0x04B00000 (Non-Cacheable), then
 *   FILE_END. Core1 copies every chunk to a cached bounce buffer, adds it to the file's CRC32
 *   and keeps the file in the private incoming buffer (ARM 0x32000000, 8 MiB). At FILE_END the
 *   file is IDENTIFIED by size + CRC32 against the entries still empty and copied into the ROM
 *   store (ARM 0x32800000, 96 MiB) at the entry's place. A file that matches nothing is reported, not
 *   fatal: the launcher then tries its next candidate. ROM_COMMIT succeeds only when every
 *   required entry is filled and the 68000 BIOS the System switch names (DIP_A, an entry of kind
 *   ZZC_RK_BIOS) is there. The 68k never computes a CRC and never needs more than 64 KiB of buffer.
 *
 * The files are kept as they are: the FBNeo driver loads, interleaves and decrypts them itself
 * at zzc_machine_init() (BurnLoadRom, zzn_burn.cpp).
 *
 * ASCII only.
 */
#include "zzc.h"

/* The CRC of every file is ALWAYS enforced in a delivered blob. Only the host regression
   harness (tests/), which runs synthetic ROMs, builds this file with ZZC_ROM_CRC_CHECK=0. */
#ifndef ZZC_ROM_CRC_CHECK
#define ZZC_ROM_CRC_CHECK 1
#endif

/* The catalog entry of the selected game (zzc_catalog.c), chosen by ROM_BEGIN. */
const zzc_game_t *g_zzc_game = &zzc_catalog[0];

zzc_u8 *g_zzc_store = (zzc_u8 *)ZZC_ARM_ROMSTORE;

static zzc_u32 g_ok[ZZC_MAX_ROMS / 32];         /* bitmap: catalog entry filled */
static zzc_u32 g_nok;                           /* entries filled */
static int     g_open;                          /* between BEGIN and COMMIT */
static int     g_ready;                         /* COMMIT succeeded */
static zzc_u32 g_bytes, g_chunks, g_files_rx, g_unmatched, g_work_cycles;
/* the file being received */
static int     g_file_open;
static zzc_u32 g_file_size, g_file_rx, g_file_hint, g_file_crc;

static zzc_u32 g_bounce_words[ZZC_STAGE_CHUNK / 4u];

static int  rom_is_ok(zzc_u32 i) { return (g_ok[i >> 5] >> (i & 31u)) & 1u; }
static void rom_set_ok(zzc_u32 i) { g_ok[i >> 5] |= 1u << (i & 31u); }

static void rom_publish(void)
{
    zzc_u32 w;
    for (w = 0; w < ZZC_MAX_ROMS / 32u; w++)
        ZZC_SH(ZZC_SH_ROM_OK(w)) = g_ok[w];
    ZZC_SH(ZZC_SH_ROM_FILES_OK) = g_nok;
    ZZC_SH(ZZC_SH_ROM_BYTES) = g_bytes;
    ZZC_SH(ZZC_SH_ROM_CHUNKS) = g_chunks;
    ZZC_SH(ZZC_SH_ROM_FILES_RX) = g_files_rx;
    ZZC_SH(ZZC_SH_ROM_UNMATCHED) = g_unmatched;
    ZZC_SH(ZZC_SH_ROM_CRC_TIME_US) = g_work_cycles / ZZC_PMU_PER_US;
}

static void rom_error(zzc_u32 err, zzc_u32 aux)
{
    ZZC_SH(ZZC_SH_ERROR_AUX) = aux;
    ZZC_SH(ZZC_SH_ERROR) = err;
}

/* ------------------------------------------------------------------------------------------ */
static zzc_u32 g_crctab[256];
static int     g_crctab_ready;

static void crc_init(void)
{
    zzc_u32 i, j, c;
    for (i = 0; i < 256u; i++) {
        c = i;
        for (j = 0; j < 8u; j++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        g_crctab[i] = c;
    }
    g_crctab_ready = 1;
}

/* crc is the running value: start with 0xFFFFFFFF, invert at the end. */
zzc_u32 zzc_crc32_update(zzc_u32 crc, const zzc_u8 *p, zzc_u32 n)
{
    zzc_u32 i;
    if (!g_crctab_ready)
        crc_init();
    for (i = 0; i < n; i++)
        crc = g_crctab[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    return crc;
}

/* ------------------------------------------------------------------------------------------ */
/* What this blob can run: the Neo Geo cartridge system, files the driver loads itself, a
   horizontal monitor. */
static int game_supported(const zzc_game_t *g, zzc_u32 *why)
{
    zzc_u32 seen[256 / 32];
    int i;
    for (i = 0; i < 8; i++) seen[i] = 0u;
    if (g->board != ZZC_BOARD_NEOGEO) {
        *why = 1u;
        return 0;
    }
    if (g->quirks & ~ZZC_Q_ALL) { *why = 4u; return 0; }
    if (g->rotation != ZZC_ROT_0) { *why = 5u; return 0; }
    if (g->nroms == 0 || g->nroms > ZZC_MAX_ROMS) { *why = 6u; return 0; }
    if (g->store_size == 0u || g->store_size > ZZC_ARM_ROMSTORE_END - ZZC_ARM_ROMSTORE) { *why = 7u; return 0; }
    if ((g->vis_w != 304u && g->vis_w != 320u) || g->vis_h != ZZC_SRC_H || g->pixel_hz == 0u || g->htotal == 0u ||
        g->vtotal == 0u || g->cpu_hz == 0u || g->cpu_cycles_frame == 0u) { *why = 8u; return 0; }
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        if (r->kind != ZZC_RK_FBA && r->kind != ZZC_RK_BIOS) { *why = 0x100u | (zzc_u32)i; return 0; }
        if (r->size == 0 || r->size > ZZC_ROM_FILE_MAX || (r->size & 1u)) { *why = 0x200u | (zzc_u32)i; return 0; }
        if (r->base > g->store_size || r->size > g->store_size - r->base || (r->base & 3u)) { *why = 0x300u | (zzc_u32)i; return 0; }
        if ((seen[r->fba_index >> 5] >> (r->fba_index & 31u)) & 1u) { *why = 0x400u | (zzc_u32)i; return 0; }
        seen[r->fba_index >> 5] |= 1u << (r->fba_index & 31u);
    }
    return 1;
}

static void zero_words(zzc_u32 addr, zzc_u32 bytes)
{
    zzc_u32 *w = (zzc_u32 *)addr, n = (bytes + 3u) / 4u, i;
    for (i = 0; i < n; i++) w[i] = 0u;
}

/* ROM_BEGIN: select the game named by GAME_ID, check that both sides use the same catalog
   entry, and reset the store. */
void zzc_rom_begin(void)
{
    const zzc_game_t *g = zzc_game_by_id(ZZC_SH(ZZC_SH_GAME_ID));
    zzc_u32 i, why = 0, fp;

    g_open = 0;
    g_ready = 0;
    g_file_open = 0;
    ZZC_SH(ZZC_SH_CATALOG_REV) = (zzc_u32)ZZC_CATALOG_REV;
    ZZC_SH(ZZC_SH_CATALOG_COUNT) = (zzc_u32)zzc_catalog_count;
    if (!g) { rom_error(ZZC_ERR_GAME_UNKNOWN, ZZC_SH(ZZC_SH_GAME_ID)); return; }
    fp = zzc_game_fingerprint(g);
    ZZC_SH(ZZC_SH_GAME_FP_BLOB) = fp;
    if (fp != ZZC_SH(ZZC_SH_GAME_FP)) { rom_error(ZZC_ERR_GAME_FP, fp); return; }
    if (!game_supported(g, &why)) { rom_error(ZZC_ERR_GAME_UNSUPPORTED, why); return; }
    g_zzc_game = g;

    zero_words(ZZC_ARM_ROMSTORE, g->store_size);

    for (i = 0; i < ZZC_MAX_ROMS / 32u; i++) g_ok[i] = 0u;
    g_nok = 0u;
    g_bytes = g_chunks = g_files_rx = g_unmatched = g_work_cycles = 0u;
    g_open = 1;

    /* per-game values the launcher reads, and the DIP defaults it may then override */
    ZZC_SH(ZZC_SH_GAME_ROMS) = g->nroms;
    ZZC_SH(ZZC_SH_DIP_A) = g->dip_default[0];
    ZZC_SH(ZZC_SH_DIP_B) = g->dip_default[1];
    ZZC_SH(ZZC_SH_DIP_C) = g->dip_default[2];
    ZZC_SH(ZZC_SH_CPU_HZ) = g->cpu_hz;
    ZZC_SH(ZZC_SH_CPU_CYC_FRAME) = g->cpu_cycles_frame;
    ZZC_SH(ZZC_SH_ROM_BAD_FILE) = 0u;
    ZZC_SH(ZZC_SH_ROM_BAD_CRC) = 0u;
    ZZC_SH(ZZC_SH_ROM_STORE_CRC) = 0u;
    ZZC_SH(ZZC_SH_NV_STATE) = 0u;
    ZZC_SH(ZZC_SH_NV_LEN) = 0u;
    ZZC_SH(ZZC_SH_ROM_SET) = g->id;
    zzc_timing_select();
    rom_publish();
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_ROM_BEGIN;
}

static void store_file(const zzc_rom_t *f, const zzc_u8 *d, zzc_u32 n)
{
    zzc_u8 *dst = g_zzc_store + f->base;
    zzc_u32 i;
    for (i = 0; i < n; i++)
        dst[i] = d[i];
}

/* FILE_BEGIN {LENGTH = size, HINT}: a new file follows, chunk by chunk, into the private
   incoming buffer. Its identity is decided only when it is complete (FILE_END). */
int zzc_rom_file_begin(zzc_u32 size, zzc_u32 hint)
{
    if (!g_open || g_file_open) { rom_error(ZZC_ERR_ROM_STATE, size); return 0; }
    if (size == 0u || size > ZZC_ROM_FILE_MAX || (size & 1u)) { rom_error(ZZC_ERR_ROM_BOUNDS, size); return 0; }
    g_file_open = 1;
    g_file_size = size;
    g_file_rx = 0u;
    g_file_hint = hint;
    g_file_crc = 0xFFFFFFFFu;
    ZZC_SH(ZZC_SH_ROM_MATCHES) = 0u;
    return 1;
}

/* FILE_CHUNK {OFFSET, LENGTH}: the next piece, staged by the 68k at ARM 0x04B00000. */
int zzc_rom_file_chunk(zzc_u32 offset, zzc_u32 length)
{
    const volatile zzc_u32 *stage = (const volatile zzc_u32 *)ZZC_ARM_STAGE;
    zzc_u8 *dst;
    zzc_u32 i, words, t0;

    if (!g_open || !g_file_open) { rom_error(ZZC_ERR_ROM_STATE, offset); return 0; }
    if (length == 0u || length > ZZC_STAGE_CHUNK || (length & 1u) != 0u || (offset & 1u) != 0u ||
        offset > g_file_size || length > g_file_size - offset) {
        rom_error(ZZC_ERR_ROM_BOUNDS, offset);
        return 0;
    }
    if (offset != g_file_rx) { rom_error(ZZC_ERR_ROM_ORDER, g_file_rx); return 0; }

    t0 = zzc_pmu_cycles();
    /* Non-cacheable stage -> cached private bounce buffer, 32 bits at a time. */
    words = (length + 3u) / 4u;
    for (i = 0; i < words; i++)
        g_bounce_words[i] = stage[i];
    g_file_crc = zzc_crc32_update(g_file_crc, (const zzc_u8 *)(const void *)g_bounce_words, length);
    dst = (zzc_u8 *)ZZC_ARM_INCOMING + offset;
    for (i = 0; i < length; i++)
        dst[i] = ((const zzc_u8 *)(const void *)g_bounce_words)[i];
    g_file_rx += length;
    g_bytes += length;
    g_chunks++;
    g_work_cycles += zzc_pmu_cycles() - t0;
    ZZC_SH(ZZC_SH_ROM_BYTES) = g_bytes;
    ZZC_SH(ZZC_SH_ROM_CHUNKS) = g_chunks;
    return 1;
}

/* FILE_END: identify the file by size + CRC32 and store it into EVERY entry still empty that
   has that size and CRC (a set may list the same dump twice). Names play no part. A file that
   matches nothing is not an error: ROM_MATCHES = 0 and the launcher tries its next candidate.
   The host regression test (synthetic ROMs, ZZC_ROM_CRC_CHECK = 0) matches on the hint. */
int zzc_rom_file_end(void)
{
    const zzc_game_t *g = g_zzc_game;
    const zzc_u8 *d = (const zzc_u8 *)ZZC_ARM_INCOMING;
    zzc_u32 crc, matches = 0u, t0, i;

    if (!g_open || !g_file_open) { rom_error(ZZC_ERR_ROM_STATE, 0u); return 0; }
    g_file_open = 0;
    if (g_file_rx != g_file_size) { rom_error(ZZC_ERR_ROM_ORDER, g_file_rx); return 0; }
    t0 = zzc_pmu_cycles();
    crc = g_file_crc ^ 0xFFFFFFFFu;
    g_files_rx++;
    ZZC_SH(ZZC_SH_ROM_CRC) = crc;
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        int same;
        if (rom_is_ok(i) || r->size != g_file_size) continue;
        same = ZZC_ROM_CRC_CHECK ? (r->crc == crc) : (i == g_file_hint);
        if (!same) continue;
        store_file(r, d, g_file_size);
        rom_set_ok(i);
        g_nok++;
        matches++;
    }
    if (matches == 0u) {
        g_unmatched++;
        ZZC_SH(ZZC_SH_ROM_BAD_FILE) = g_file_size;
        ZZC_SH(ZZC_SH_ROM_BAD_CRC) = crc;
    }
    g_work_cycles += zzc_pmu_cycles() - t0;
    ZZC_SH(ZZC_SH_ROM_MATCHES) = matches;
    rom_publish();
    return 1;
}

int zzc_rom_commit(void)
{
    const zzc_game_t *g = g_zzc_game;
    zzc_u32 i, missing = 0u, bios = 0x80u + (ZZC_SH(ZZC_SH_DIP_A) & 0x3Fu), bios_ok = 0u;

    if (!g_open || g_file_open) {
        rom_error(ZZC_ERR_ROM_STATE, 0u);
        return 0;
    }
    for (i = 0; i < g->nroms; i++) {
        if (g->roms[i].kind == ZZC_RK_BIOS) {
            if (g->roms[i].fba_index == bios && rom_is_ok(i)) bios_ok = 1u;
        } else if (!rom_is_ok(i)) {
            missing++;
        }
    }
    if (missing != 0u || !bios_ok) {
        /* AUX: required files missing, bit 31 = the chosen 68000 BIOS is missing */
        rom_error(ZZC_ERR_ROM_INCOMPLETE, missing | (bios_ok ? 0u : 0x80000000u));
        return 0;
    }
    g_open = 0;
    /* CRC32 of the whole store: the same value on every run of the same set */
    ZZC_SH(ZZC_SH_ROM_STORE_CRC) = zzc_crc32_update(0xFFFFFFFFu, g_zzc_store, g->store_size) ^ 0xFFFFFFFFu;
    g_ready = 1;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_ROM_COMMIT_OK;
    return 1;
}

int zzc_rom_ready(void) { return g_ready; }
int zzc_rom_entry_ok(zzc_u32 i) { return i < ZZC_MAX_ROMS && rom_is_ok(i); }
