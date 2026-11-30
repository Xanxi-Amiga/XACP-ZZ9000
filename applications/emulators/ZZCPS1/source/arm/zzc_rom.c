/*
 * zzc_rom.c - ZZCPS-1 ROM reception and decoding on Core1.
 *
 * The game is selected at ROM_BEGIN by its catalog id (zzc_catalog.c); its entry gives every
 * file's size, CRC32, destination and decoding role. Names play no part on this side.
 *
 * Transport: the launcher sends one file at a time - FILE_BEGIN {size, hint}, FILE_CHUNK
 *   {offset, length} for each 64 KiB at most staged at ARM 0x04B00000 (Non-Cacheable), then
 *   FILE_END. Core1 copies every chunk to a cached bounce buffer, adds it to the file's CRC32
 *   and keeps the file in the private incoming buffer (ARM 0x33000000, 8 MiB). At FILE_END the
 *   file is IDENTIFIED by size + CRC32 against the entries still empty and decoded into the ROM
 *   store (ARM 0x34000000). A file that matches nothing is reported, not fatal: the launcher
 *   then tries its next candidate. ROM_COMMIT succeeds only when every entry is filled.
 *   The 68k never computes a CRC (68030) and never needs more than 64 KiB of buffer.
 *
 * Decoding is the FB Alpha 2012 one:
 *   68000  : CPS1_68K_PROGRAM_BYTESWAP pairs -> host-order words (Cps1LoadRoms, d_cps1.cpp),
 *            word files copied as is, or byte-swapped (BurnByteswap, as GhoulsCallback)
 *   tiles  : CpsLoadOne()/CpsLoadTiles()/CpsLoadTilesByte() bit separation (cps.cpp) - SepTable[] below
 *   stars  : CpsLoadStars() (cps.cpp): every second byte of the first 0x2000 bytes of 2 ROMs
 *            (16-bit tile ROMs), CpsLoadStarsByte(): the first 0x1000 bytes (8-bit tile ROMs)
 * Those parts derive from FB Alpha (see licenses/FBAlpha-License.txt); the transport, CRC and
 * bookkeeping are original ZZCPS-1 code.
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

zzc_u8 *g_zzc_gfx = (zzc_u8 *)ZZC_STORE_GFX;
zzc_u8 *g_zzc_prg = (zzc_u8 *)ZZC_STORE_PRG;
zzc_u8 *g_zzc_z80 = (zzc_u8 *)ZZC_STORE_Z80;
zzc_u8 *g_zzc_oki = (zzc_u8 *)ZZC_STORE_OKI;
zzc_u8 *g_zzc_qs  = (zzc_u8 *)ZZC_STORE_QS;     /* A5 */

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

/* --- FB Alpha cps.cpp: Separate() / SepTable[] ------------------------------------------------
 * Spreads the 8 bits of a ROM byte over 8 nibbles, one bit per pixel, inverted (pen 15 of the
 * ROM becomes pen 0 = transparent for the plotters). */
static zzc_u32 g_sep[256];
static int     g_sep_ready;

static zzc_u32 separate(zzc_u32 b)
{
    zzc_u32 a = b;                                          /* 00000000 00000000 00000000 11111111 */
    a = ((a & 0x000000F0u) << 12) | (a & 0x0000000Fu);      /* 00000000 00001111 00000000 00001111 */
    a = ((a & 0x000C000Cu) <<  6) | (a & 0x00030003u);      /* 00000011 00000011 00000011 00000011 */
    a = ((a & 0x02020202u) <<  3) | (a & 0x01010101u);      /* 00010001 00010001 00010001 00010001 */
    return a;
}

static void sep_init(void)
{
    zzc_u32 i;
    for (i = 0; i < 256u; i++)
        g_sep[i] = separate(255u - i);
    g_sep_ready = 1;
}

/* ------------------------------------------------------------------------------------------ */
/* Validate the board configuration supported by the blob. */
static int game_supported(const zzc_game_t *g, zzc_u32 *why)
{
    int i;
    int qs = (g->board == ZZC_BOARD_CPS1_QSOUND);               /* A5 */
    if (g->board != ZZC_BOARD_CPS1 && !qs) { *why = 1u; return 0; }
    if (g->sound != (qs ? ZZC_SND_QSOUND : ZZC_SND_Z80_YM2151_OKI)) { *why = 2u; return 0; }
    if (qs) {   /* the QSound board: its own input ports, a Kabuki Z80 with a known key, the EEPROM */
        zzc_u32 key = ZZC_Q_KABUKI_KEY_OF(g->quirks);
        if (g->ports != ZZC_PORTS_QSOUND && g->ports != ZZC_PORTS_CHANGER) { *why = 3u; return 0; }  /* wofch */
        if (!(g->quirks & ZZC_Q_KABUKI) || !(g->quirks & ZZC_Q_EEPROM) || key < 1u || key > 4u ||
            g->z80_size != 0x20000u || g->qs_size == 0u || g->eeprom != 64u) { *why = 9u; return 0; }
    } else {
        if (g->ports == ZZC_PORTS_QSOUND) { *why = 3u; return 0; }
        /* Pang! 3 - a 64 x 16 EEPROM among the CPS-B registers, nothing else has one */
        if (((g->quirks & ZZC_Q_EEPROM) != 0u) != (g->eeprom == 64u) || (g->eeprom != 0u && g->eeprom != 64u) ||
            ((g->quirks & ZZC_Q_PRG_ENCRYPTED) && (!(g->quirks & ZZC_Q_EEPROM) || g->prg_size < 0x100000u))) {
            *why = 10u; return 0;
        }
    }
    if (g->ports != ZZC_PORTS_CPS1_2P && g->ports != ZZC_PORTS_CPS1_3P &&
        g->ports != ZZC_PORTS_CPS1_4P && g->ports != ZZC_PORTS_CPS1_6B &&
        g->ports != ZZC_PORTS_CPS1_6B_1FD && g->ports != ZZC_PORTS_CPS1_4B &&
        g->ports != ZZC_PORTS_CHANGER && g->ports != ZZC_PORTS_QSOUND) { *why = 3u; return 0; }          /* A2c 4P; A3 SF2; A4 quiz, Changer */
    if (g->quirks & ~(ZZC_Q_STARS | ZZC_Q_4WAY | ZZC_Q_NO_BGHI | ZZC_Q_EEPROM |
                      (qs ? (ZZC_Q_KABUKI | ZZC_Q_KABUKI_KEY_MASK) : ZZC_Q_PRG_ENCRYPTED))) { *why = 4u; return 0; }
    if (g->rotation != ZZC_ROT_0 && g->rotation != ZZC_ROT_90 && g->rotation != ZZC_ROT_270) { *why = 5u; return 0; }
    if (g->vis_w != ZZC_SRC_W || g->vis_h != ZZC_SRC_H || g->pixel_hz == 0u || g->htotal == 0u ||
        g->vtotal == 0u || g->m68k_hz == 0u || g->z80_hz == 0u || g->m68k_cycles_frame == 0u) { *why = 8u; return 0; }
    if (g->nroms == 0 || g->nroms > ZZC_MAX_ROMS) { *why = 6u; return 0; }
    if (g->prg_size > ZZC_STORE_PRG_MAX || g->gfx_size + ZZC_STAR_SIZE > ZZC_STORE_GFX_MAX ||
        g->z80_size > ZZC_STORE_Z80_MAX || g->oki_size > ZZC_STORE_OKI_MAX || g->qs_size > ZZC_STORE_QS_MAX) {
        *why = 7u; return 0;
    }
    for (i = 0; i < g->nroms; i++) {
        const zzc_rom_t *r = &g->roms[i];
        zzc_u32 region;
        switch (r->kind) {
        case ZZC_RK_PRG_EVEN: case ZZC_RK_PRG_ODD: region = g->prg_size; break;
        case ZZC_RK_PRG_WORDS: case ZZC_RK_PRG_WORDS_SWAP: region = g->prg_size; break;
        case ZZC_RK_GFX_W: case ZZC_RK_GFX_B: case ZZC_RK_GFX_W_SPLIT: region = g->gfx_size; break;
        case ZZC_RK_Z80: region = g->z80_size; break;
        case ZZC_RK_OKI: region = g->oki_size; break;
        case ZZC_RK_QSOUND: region = g->qs_size; break;     /* A5 */
        default: *why = 0x100u | (zzc_u32)i; return 0;
        }
        if (r->size == 0 || r->size > ZZC_ROM_FILE_MAX || (r->size & 1u)) { *why = 0x200u | (zzc_u32)i; return 0; }
        {   /* every decoded byte must land inside its region */
            zzc_u32 span = (r->kind == ZZC_RK_PRG_EVEN || r->kind == ZZC_RK_PRG_ODD) ? r->size * 2u :
                           (r->kind == ZZC_RK_GFX_W) ? r->size * 4u - 4u :   /* last word at base + 4n - 8 */
                           (r->kind == ZZC_RK_GFX_B) ? r->size * 8u - 4u :   /* last word at base + 8n - 8 */
                           (r->kind == ZZC_RK_GFX_W_SPLIT) ? r->size * 2u :  /* last word at base + 2n - 4 */
                           r->size;
            if (((r->kind == ZZC_RK_GFX_W || r->kind == ZZC_RK_GFX_W_SPLIT) && r->shift != 0u && r->shift != 2u) ||
                (r->kind == ZZC_RK_GFX_W_SPLIT && ((r->size & 3u) != 0u || r->star != 0u)) ||
                (r->kind == ZZC_RK_GFX_B && r->shift > 3u)) { *why = 0x400u | (zzc_u32)i; return 0; }
            if (r->base > region || span > region - r->base) { *why = 0x300u | (zzc_u32)i; return 0; }
        }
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

    /* The tile decoder ORs bit planes into the store, so it MUST start from zero. */
    zero_words(ZZC_STORE_GFX, g->gfx_size + ZZC_STAR_SIZE);
    zero_words(ZZC_STORE_PRG, g->prg_size);
    zero_words(ZZC_STORE_Z80, g->z80_size);
    zero_words(ZZC_STORE_OKI, g->oki_size);
    zero_words(ZZC_STORE_QS, g->qs_size);
    {   /* a board without sample ROM reads 0xFF there (MAME: OKI region ROMREGION_ERASEFF) */
        int has_oki = 0;
        for (i = 0; i < g->nroms; i++) if (g->roms[i].kind == ZZC_RK_OKI) has_oki = 1;
        if (!has_oki) { zzc_u32 *w = (zzc_u32 *)ZZC_STORE_OKI; for (i = 0; i < g->oki_size / 4u; i++) w[i] = 0xFFFFFFFFu; }
    }

    for (i = 0; i < ZZC_MAX_ROMS / 32u; i++) g_ok[i] = 0u;
    g_nok = 0u;
    g_bytes = g_chunks = g_files_rx = g_unmatched = g_work_cycles = 0u;
    g_open = 1;
    if (!g_sep_ready)
        sep_init();

    /* per-game values the launcher reads, and the DIP defaults it may then override */
    ZZC_SH(ZZC_SH_GAME_ROMS) = g->nroms;
    ZZC_SH(ZZC_SH_DIP_A) = g->dip_default[0];
    ZZC_SH(ZZC_SH_DIP_B) = g->dip_default[1];
    ZZC_SH(ZZC_SH_DIP_C) = g->dip_default[2];
    ZZC_SH(ZZC_SH_M68K_HZ) = g->m68k_hz;
    ZZC_SH(ZZC_SH_M68K_CYC_FRAME) = g->m68k_cycles_frame;
    ZZC_SH(ZZC_SH_EEPROM_SIZE) = (zzc_u32)g->eeprom * 2u;
    ZZC_SH(ZZC_SH_ROM_BAD_FILE) = 0u;
    ZZC_SH(ZZC_SH_ROM_BAD_CRC) = 0u;
    ZZC_SH(ZZC_SH_ROM_PRG_CRC) = 0u;
    ZZC_SH(ZZC_SH_ROM_GFX_CRC) = 0u;
    ZZC_SH(ZZC_SH_ROM_SET) = g->id;
    zzc_timing_select();
    rom_publish();
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_ROM_BEGIN;
}

static void decode(const zzc_rom_t *f, const zzc_u8 *d, zzc_u32 n)
{
    zzc_u32 i;

    switch (f->kind) {
    case ZZC_RK_PRG_EVEN:   /* bytes of the EVEN 68000 addresses (high bytes): host offset + 1 */
        {
            zzc_u8 *dst = g_zzc_prg + f->base + 1u;
            for (i = 0; i < n; i++)
                dst[i * 2u] = d[i];
        }
        break;
    case ZZC_RK_PRG_ODD:    /* bytes of the ODD 68000 addresses (low bytes): host offset + 0 */
        {
            zzc_u8 *dst = g_zzc_prg + f->base;
            for (i = 0; i < n; i++)
                dst[i * 2u] = d[i];
        }
        break;
    case ZZC_RK_PRG_WORDS:  /* ROM_LOAD16_WORD_SWAP: the file already holds host-order words */
        {
            zzc_u8 *dst = g_zzc_prg + f->base;
            for (i = 0; i < n; i++)
                dst[i] = d[i];
        }
        break;
    case ZZC_RK_PRG_WORDS_SWAP: /* ROM_LOAD16_WORD: swap every byte pair (FB Alpha BurnByteswap) */
        {
            zzc_u8 *dst = g_zzc_prg + f->base;
            for (i = 0; i + 1u < n; i += 2u) {
                dst[i] = d[i + 1u];
                dst[i + 1u] = d[i];
            }
        }
        break;
    case ZZC_RK_GFX_B:      /* CpsLoadOne(Tile, nNum, nWord = 0, nShift): one plane per byte */
        {
            zzc_u32 *pt = (zzc_u32 *)(void *)(g_zzc_gfx + f->base);
            zzc_u32 sh = f->shift;
            for (i = 0; i < n; i++) {
                *pt |= g_sep[d[i]] << sh;
                pt += 2;                                /* next 8 pixels: + 8 bytes */
            }
            if (f->star != 0u) {
                /* A2a.1 - CpsLoadStarsByte() (8-bit tile ROM boards, e.g. Strider Hiryu):
                   pStar[k] = rom[k], k < 0x1000 */
                zzc_u8 *star = g_zzc_gfx + g_zzc_game->gfx_size + (zzc_u32)(f->star - 1u) * 0x1000u;
                for (i = 0; i < n && i < 0x1000u; i++)
                    star[i] = d[i];
            }
        }
        break;
    case ZZC_RK_GFX_W:      /* CpsLoadOne(Tile, nNum, nWord = 1, nShift) */
        {
            zzc_u32 *pt = (zzc_u32 *)(void *)(g_zzc_gfx + f->base);
            zzc_u32 sh = f->shift;
            for (i = 0; i + 1u < n; i += 2u) {
                zzc_u32 pix = g_sep[d[i]] | (g_sep[d[i + 1u]] << 1);
                *pt |= pix << sh;
                pt += 2;                                /* next 8 pixels: + 8 bytes */
            }
            if (f->star != 0u) {
                /* CpsLoadStars(): pStar[k] = rom[k << 1], k < 0x1000 */
                zzc_u8 *star = g_zzc_gfx + g_zzc_game->gfx_size + (zzc_u32)(f->star - 1u) * 0x1000u;
                for (i = 0; i < n && i < ZZC_STAR_SIZE; i += 2u)
                    star[i >> 1] = d[i];
            }
        }
        break;
    case ZZC_RK_GFX_W_SPLIT:    /* FB Alpha CpsLoadTilesPang = CpsLoadOne(Tile) on the first half,
                                       CpsLoadOnePang(Tile + 4) on the second half */
        {
            zzc_u32 half = n / 2u, k;
            zzc_u32 sh = f->shift;
            for (k = 0; k < 2u; k++) {
                zzc_u32 *pt = (zzc_u32 *)(void *)(g_zzc_gfx + f->base + k * 4u);
                const zzc_u8 *s = d + k * half;
                for (i = 0; i + 1u < half; i += 2u) {
                    zzc_u32 pix = g_sep[s[i]] | (g_sep[s[i + 1u]] << 1);
                    *pt |= pix << sh;
                    pt += 2;
                }
            }
        }
        break;
    case ZZC_RK_Z80:
        {
            zzc_u8 *dst = g_zzc_z80 + f->base;
            for (i = 0; i < n; i++)
                dst[i] = d[i];
        }
        break;
    case ZZC_RK_QSOUND:     /* QSound samples (FB Alpha BurnLoadRom into CpsQSam) */
        {
            zzc_u8 *dst = g_zzc_qs + f->base;
            for (i = 0; i < n; i++)
                dst[i] = d[i];
        }
        break;
    default:            /* ZZC_RK_OKI (the only other role game_supported() accepts) */
        {
            zzc_u8 *dst = g_zzc_oki + f->base;
            for (i = 0; i < n; i++)
                dst[i] = d[i];
        }
        break;
    }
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

/* FILE_END: identify the file by size + CRC32 and decode it into EVERY entry still empty that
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
        decode(r, d, g_file_size);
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

static zzc_u32 prg_be32(zzc_u32 a)
{
    /* host-order words: the 68000 long at address a */
    const zzc_u16 *w = (const zzc_u16 *)(const void *)(g_zzc_prg + a);
    return ((zzc_u32)w[0] << 16) | (zzc_u32)w[1];
}

int zzc_rom_commit(void)
{
    const zzc_game_t *g = g_zzc_game;
    zzc_u32 ssp, pc;

    if (!g_open || g_file_open) {
        rom_error(ZZC_ERR_ROM_STATE, 0u);
        return 0;
    }
    if (g_nok != g->nroms) {
        rom_error(ZZC_ERR_ROM_INCOMPLETE, g->nroms - g_nok);
        return 0;
    }
    g_open = 0;

    ZZC_SH(ZZC_SH_ROM_PRG_CRC) = zzc_crc32_update(0xFFFFFFFFu, g_zzc_prg, g->prg_size) ^ 0xFFFFFFFFu;
    ZZC_SH(ZZC_SH_ROM_GFX_CRC) = zzc_crc32_update(0xFFFFFFFFu, g_zzc_gfx, g->gfx_size) ^ 0xFFFFFFFFu;

    /* Pang! 3 (MAME init_pang3, FB Alpha Pang3Callback) - only the low 8 bits of every word
       above 0x80000 are encrypted. The store holds host-order (little-endian) words: the low
       byte of the word at A is store[A]. Once per ROM load (COMMIT closes the load). */
    if (g->quirks & ZZC_Q_PRG_ENCRYPTED) {
        zzc_u32 a;
        for (a = 0x80000u; a < 0x100000u; a += 2u) {
            zzc_u32 src = g_zzc_prg[a], dst = 0u;
            if ( src & 0x01u) dst ^= 0x04u;
            if ( src & 0x02u) dst ^= 0x21u;
            if ( src & 0x04u) dst ^= 0x01u;
            if (~src & 0x08u) dst ^= 0x50u;
            if ( src & 0x10u) dst ^= 0x40u;
            if ( src & 0x20u) dst ^= 0x06u;
            if ( src & 0x40u) dst ^= 0x08u;
            if (~src & 0x80u) dst ^= 0x88u;
            g_zzc_prg[a] = (zzc_u8)dst;
        }
    }

    ssp = prg_be32(0u);
    pc  = prg_be32(4u);
    ZZC_SH(ZZC_SH_RESET_SSP) = ssp;
    ZZC_SH(ZZC_SH_RESET_PC) = pc;
    /* With the CRCs right this can only fail if the decoder itself is wrong, which is exactly
       what it guards: the reset PC must be an even address inside the program. The 68000 drives
       24 address lines, so only the low 24 bits count. A2a.2: the SSP is NOT range-checked any
       more - Willow's reset SSP is outside work RAM (its code sets the stack itself), which the
       A2a.1 check refused although the files were right. Only its parity is checked. */
    if ((ssp & 1u) != 0u || (pc & 0x00FFFFFFu) >= g->prg_size || (pc & 1u) != 0u) {
        rom_error(ZZC_ERR_BAD_VECTOR, pc);
        return 0;
    }

    g_ready = 1;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_ROM_COMMIT_OK;
    return 1;
}

int zzc_rom_ready(void) { return g_ready; }
