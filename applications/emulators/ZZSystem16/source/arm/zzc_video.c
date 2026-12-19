/*
 * zzc_video.c - ZZSystem16 presentation: INDEX16 picture of the driver -> Picasso96 buffer.
 *
 * Architecture kept from ZZCPS-2 1.0:
 *   - the driver composes PALETTE INDICES into a private INDEX16 frame in BSS (WB/WA, Core1
 *     only, no flush);
 *   - ONE pass converts index -> 0xFFRRGGBB into the Picasso96 buffer the 68k authorised
 *     (SH_RENDER_SEQ / SH_P96_BASE: never FRONT, never PENDING), then dcache_clean_range;
 *   - render_done_seq / frame_ready are published last, with barriers;
 *   - averages are taken over RENDERED frames only.
 *
 * The System 16 picture is 320 x 224, shown 4:3 on the arcade monitor. Each source pixel becomes
 * two screen pixels (640 wide):
 *   - 640 x 224 (scan448) or 640 x 240 buffer, doubled vertically by the ZZ9000 (scale mode
 *     bit 1), so that the ZZScanlines logic of the video formatter applies: every arcade line
 *     becomes exactly two screen lines. 240 lines: the 224 game lines in rows 8..231;
 *   - 640 x 480 buffer: the seven source lines of a group shown 2,2,2,3,2,2,2 times (224 -> 480);
 *   - any other geometry goes through a generic nearest-neighbour table path.
 *
 * Rotation (as ZZCPS-2 1.0). A game whose monitor stood vertically (catalog rotation 90 or 270,
 * as MAME ROT90 / ROT270) is shown upright on the 640 x 480 screen, without hardware line
 * doubling: the 224 x 320 picture becomes 360 x 480, the 3:4 portrait of the arcade tube inside
 * the 4:3 screen, centred, black on both sides. The same path can be forced on any game (shared
 * slot ROT_REQUEST) to measure its cost.
 *
 * ASCII only.
 */
#include "zzc.h"

#define SRC_W ZZC_SRC_W
#define SRC_H ZZC_SRC_H
#define GUARD_ROWS 32u
#define MAX_W 1280u
#define MAX_H 1024u

/* Private INDEX16 frame, with guard rows on both sides: the driver's plotters clip, the guard is
   there so that a clipping mistake could only ever scribble on memory nobody reads. */
static zzc_u16 g_index_store[SRC_W * (SRC_H + 2u * GUARD_ROWS)];
#define frame_index (g_index_store + SRC_W * GUARD_ROWS)

static zzc_u32 g_line[MAX_W] __attribute__((aligned(32)));
static zzc_u16 g_xmap[MAX_W];
static zzc_u16 g_ymap[MAX_H];
static zzc_u32 g_map_w, g_map_h;

static zzc_u32 g_last_render_seq;
static zzc_u32 g_frame_seq;
static zzc_u32 g_gate_block_run;
static zzc_u32 g_rendered;
static zzc_u64 g_sum_video, g_sum_layers, g_sum_sprites, g_sum_convert, g_sum_clean;
static zzc_u32 g_video_max;
static zzc_u32 g_conv_hist[6], g_conv_max, g_block_run_total;
static zzc_u64 g_conv_l1d, g_conv_dstall;
static zzc_u32 g_mapped[4];
static int g_nmap;
static zzc_u32 g_buf_n[4], g_buf_max[4], g_buf_bad[4];
static zzc_u64 g_buf_sum[4];

/* rotation */
#define ROT_W 360u                       /* 224 source rows -> 360 columns (3:4 in 480 lines) */
#define ROT_H 480u                       /* 320 source columns -> 480 lines */
#define ROT_X0 ((640u - ROT_W) / 2u)     /* 140 */
static zzc_u32 g_rot;
static zzc_u32 g_rot_rowoff[ROT_W];      /* screen column -> source row (index in a transposed column) */
/* the frame transposed and already in colours, one source COLUMN of 224 pixels after another
   (280 KiB): reading the columns of the frame itself (stride 640 bytes) would use a fraction of
   the sets of the L1 data cache and miss on almost every read. */
static zzc_u32 g_rot_c[SRC_W * SRC_H];
/* g_rot_rep[k] = how many screen columns (1 or 2) show the k-th pixel of a column, in screen
   order (224 -> 360 nearest neighbour). The last is 2, so a pixel can always be written twice
   and the pointer advanced by g_rot_rep[k]: a single copy is overwritten by the next pixel, and
   nothing is written past the 360 columns (checked in rot_select: g_rot_pair_ok). */
static zzc_u8  g_rot_rep[SRC_H];
static int     g_rot_pair_ok;
static zzc_u16 g_rot_col[ROT_H];         /* screen line -> source column */
static int     g_rot_border[4];          /* black side bands written in that buffer */

static void rot_select(void)
{
    zzc_u32 req = ZZC_SH(ZZC_SH_ROT_REQUEST), native = g_zzc_game->rotation, i;
    g_rot = (req == 0u || req == 90u || req == 270u) ? req : native;
    for (i = 0; i < SRC_H; i++) g_rot_rep[i] = 0;
    for (i = 0; i < ROT_W; i++) {
        zzc_u32 k = ((2u * i + 1u) * SRC_H) / (2u * ROT_W);          /* 0..223, left to right */
        zzc_u32 sy = (g_rot == 90u) ? (SRC_H - 1u - k) : k;
        g_rot_rowoff[i] = sy;                                         /* transposed */
        g_rot_rep[k]++;
    }
    g_rot_pair_ok = (g_rot_rep[SRC_H - 1u] == 2u);
    for (i = 0; i < SRC_H; i++) if (g_rot_rep[i] < 1u || g_rot_rep[i] > 2u) g_rot_pair_ok = 0;
    for (i = 0; i < ROT_H; i++) {
        zzc_u32 k = ((2u * i + 1u) * SRC_W) / (2u * ROT_H);          /* 0..319, top to bottom */
        g_rot_col[i] = (zzc_u16)((g_rot == 90u) ? k : (SRC_W - 1u - k));
    }
    for (i = 0; i < 4u; i++) g_rot_border[i] = 0;
    ZZC_SH(ZZC_SH_ROT_ACTIVE) = g_rot;
    ZZC_SH(ZZC_SH_INPUT_ROT_DEG) = (g_rot + 360u - native) % 360u;
}

void zzc_video_reset(void)
{
    zzc_u32 i;
    g_last_render_seq = 0;
    g_frame_seq = 0;
    g_gate_block_run = 0;
    g_rendered = 0;
    g_sum_video = g_sum_layers = g_sum_sprites = g_sum_convert = g_sum_clean = 0;
    g_video_max = 0;
    for (i = 0; i < 6u; i++) g_conv_hist[i] = 0;
    g_conv_max = 0; g_block_run_total = 0; g_conv_l1d = 0; g_conv_dstall = 0;
    g_nmap = 0;
    for (i = 0; i < 4u; i++) { g_buf_n[i] = 0; g_buf_max[i] = 0; g_buf_sum[i] = 0; g_buf_bad[i] = 0; }
    g_map_w = g_map_h = 0;
    for (i = 0; i < sizeof(g_index_store) / sizeof(g_index_store[0]); i++) g_index_store[i] = 0;
    rot_select();

    ZZC_SH(ZZC_SH_FRAME_READY) = 0;
    ZZC_SH(ZZC_SH_RENDER_DONE) = 0;
    ZZC_SH(ZZC_SH_RENDERED) = 0;
    ZZC_SH(ZZC_SH_VP_CALLS) = 0;
    ZZC_SH(ZZC_SH_VP_GATE_PASS) = 0;
    ZZC_SH(ZZC_SH_VP_GATE_BLOCK) = 0;
    ZZC_SH(ZZC_SH_VP_BLOCK_CONS_MAX) = 0;
    ZZC_SH(ZZC_SH_MMU_BSS_DESC) = mmu_get_desc(ZZC_ARM_BSS);
    ZZC_SH(ZZC_SH_MMU_ROM_DESC) = mmu_get_desc(ZZC_ARM_ROMSTORE);
    ZZC_SH(ZZC_SH_MMU_STAGE_DESC) = mmu_get_desc(ZZC_ARM_STAGE);
}

static int ensure_wbwa(zzc_u32 base, zzc_u32 len)
{
    int k;
    for (k = 0; k < g_nmap; k++)
        if (g_mapped[k] == base)
            return k;
    if (g_nmap < 4) {
        g_zzc_l2_fix = (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_L2FIX) ? 0 : 1;
        ZZC_SH(ZZC_SH_L2_FIX) = (zzc_u32)g_zzc_l2_fix;
        ZZC_SH(ZZC_SH_L2_ENABLED) = zzc_l2_enabled();
        mmu_set_wbwa(base, len);
        g_mapped[g_nmap] = base;
        if (g_nmap < 3) ZZC_SH(ZZC_SH_BUF_BASE(g_nmap)) = base;
        ZZC_SH(ZZC_SH_MMU_P96_DESC) = mmu_get_desc(base);
        return g_nmap++;
    }
    return -1;
}

static void copy_row(zzc_u32 *dst, const zzc_u32 *src, zzc_u32 n)
{
    while (n >= 8u) {
        dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3];
        dst[4] = src[4]; dst[5] = src[5]; dst[6] = src[6]; dst[7] = src[7];
        dst += 8; src += 8; n -= 8u;
    }
    while (n-- != 0u) *dst++ = *src++;
}

#define PAL_MASK (ZZC_PAL_ENTRIES - 1u)

/* 320 x 224 -> 640 x 480. Horizontal 1 -> 2. Vertical 7 -> 15: the seven source lines of a group
   are shown 2,2,2,3,2,2,2 times. */
static void convert_640x480(const zzc_u32 *pal, zzc_u32 *fb, zzc_u32 stride_px)
{
    static const zzc_u8 reps[7] = { 2, 2, 2, 3, 2, 2, 2 };
    zzc_u32 sy, y = 0;

    for (sy = 0; sy < SRC_H; sy++) {
        const zzc_u16 *s = frame_index + sy * SRC_W;
        zzc_u32 *d = g_line;
        zzc_u32 i, r;

        for (i = 0; i < SRC_W; i++) {
            zzc_u32 a = pal[s[i] & PAL_MASK];
            d[0] = a; d[1] = a;
            d += 2;
        }
        for (r = reps[sy % 7u]; r != 0u; r--) {
            copy_row(fb + y * stride_px, g_line, 640u);
            y++;
        }
        if ((sy & 31u) == 31u) zzc_audio_pump();
    }
}

/* The same picture, written as ONE sequential stream (ZZCPS-2 1.0): the palette and the line
 * buffer are touched first; ACTLR "Alloc in one way" is set for the conversion (Cortex-A9 TRM
 * 4.3.10) so that the destination lines can only replace one way of the L1 data cache and the
 * others keep the tables; with prefetch, every destination line is requested ahead with PLD.
 * Requires stride == 640 (rows contiguous). */
static void copy_row_stream(zzc_u32 *dst, const zzc_u32 *src, const zzc_u32 *limit, int prefetch)
{
    zzc_u32 n = 640u / 8u;
    while (n-- != 0u) {
        if (prefetch && dst + 32 < limit) __builtin_prefetch(dst + 32, 1);
        dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3];
        dst[4] = src[4]; dst[5] = src[5]; dst[6] = src[6]; dst[7] = src[7];
        dst += 8; src += 8;
    }
}

static void touch_tables(const zzc_u32 *pal)
{
    volatile zzc_u32 sink = 0;
    zzc_u32 i, acc = 0;
    for (i = 0; i < ZZC_PAL_ENTRIES; i += 8u) acc += pal[i];      /* one touch per cache line */
    for (i = 0; i < 640u; i += 8u) acc += g_line[i];
    sink = acc; (void)sink;
}

static void convert_640x480_stream(const zzc_u32 *pal, zzc_u32 *fb, int prefetch)
{
    static const zzc_u8 reps[7] = { 2, 2, 2, 3, 2, 2, 2 };
    const zzc_u32 *limit = fb + 640u * 480u;
    zzc_u32 sy, i;

    touch_tables(pal);
    ZZC_SH(ZZC_SH_ACTLR) = zzc_actlr_one_way(1);
    for (sy = 0; sy < SRC_H; sy++) {
        const zzc_u16 *s = frame_index + sy * SRC_W;
        zzc_u32 *d = g_line;
        zzc_u32 r;

        if (prefetch && sy + 1u < SRC_H)
            for (i = 0; i < SRC_W; i += 16u) __builtin_prefetch(s + SRC_W + i, 0);
        for (i = 0; i < SRC_W; i++) {
            zzc_u32 a = pal[s[i] & PAL_MASK];
            d[0] = a; d[1] = a;
            d += 2;
        }
        for (r = reps[sy % 7u]; r != 0u; r--) {
            copy_row_stream(fb, g_line, limit, prefetch);
            fb += 640u;
        }
        if ((sy & 31u) == 31u) zzc_audio_pump();
    }
    (void)zzc_actlr_one_way(0);
}

/* 640 x 240 or 640 x 224 picture, doubled vertically by the ZZ9000. rows = 240: 640 x 480
 * output, the 224 game lines in rows 8..231, black borders. rows = 224 (scan448): custom
 * 640 x 448 output, no border at all. Requires stride == 640. */
static void convert_640xN_stream(const zzc_u32 *pal, zzc_u32 *fb, zzc_u32 rows, int prefetch)
{
    const zzc_u32 *limit = fb + 640u * rows;
    zzc_u32 border = (rows - SRC_H) / 2u;
    zzc_u32 sy, i, *row;

    touch_tables(pal);
    ZZC_SH(ZZC_SH_ACTLR) = zzc_actlr_one_way(1);
    for (row = fb, i = 0; i < 640u * border; i++) row[i] = 0xFF000000u;        /* top border */
    for (row = fb + 640u * (border + SRC_H), i = 0; i < 640u * (rows - SRC_H - border); i++) row[i] = 0xFF000000u;
    fb += 640u * border;
    for (sy = 0; sy < SRC_H; sy++) {
        const zzc_u16 *s = frame_index + sy * SRC_W;
        zzc_u32 *d = fb;
        if (prefetch && sy + 1u < SRC_H)
            for (i = 0; i < SRC_W; i += 16u) __builtin_prefetch(s + SRC_W + i, 0);
        for (i = 0; i < SRC_W; i += 4u) {
            zzc_u32 a = pal[s[i] & PAL_MASK];
            zzc_u32 b = pal[s[i + 1u] & PAL_MASK];
            zzc_u32 c = pal[s[i + 2u] & PAL_MASK];
            zzc_u32 e = pal[s[i + 3u] & PAL_MASK];
            if (prefetch && (i & 7u) == 0u && d + 40 < limit) __builtin_prefetch(d + 40, 1);
            d[0] = a; d[1] = a; d[2] = b; d[3] = b; d[4] = c; d[5] = c; d[6] = e; d[7] = e;
            d += 8;
        }
        fb += 640u;
        if ((sy & 31u) == 31u) zzc_audio_pump();
    }
    (void)zzc_actlr_one_way(0);
}

/* Rotated picture, 640 x 480 screen, rows contiguous (stride 640). A source pixel (sx, sy) of the
   320 x 224 frame goes to (223 - sy, sx) for ROT90 (clockwise) and to (sy, 319 - sx) for ROT270,
   then 224 -> 360 and 320 -> 480, nearest neighbour at pixel centres. One screen line reads one
   source column, from the transposed copy g_rot_c (contiguous). */
/* blocked transpose of the frame, 16 x 16 pixels at a time, the palette applied once per source
   pixel */
static void rot_transpose(const zzc_u32 *pal)
{
    zzc_u32 by, bx, r, c;
    for (by = 0; by < SRC_H; by += 16u) {
        for (bx = 0; bx < SRC_W; bx += 16u) {
            const zzc_u16 *s = frame_index + by * SRC_W + bx;
            zzc_u32 *t = g_rot_c + bx * SRC_H + by;
            for (r = 0; r < 16u; r++) {
                const zzc_u16 *sr = s + r * SRC_W;
                zzc_u32 *tr = t + r;
                for (c = 0; c < 16u; c += 4u) {
                    tr[(c + 0u) * SRC_H] = pal[sr[c + 0u] & PAL_MASK];
                    tr[(c + 1u) * SRC_H] = pal[sr[c + 1u] & PAL_MASK];
                    tr[(c + 2u) * SRC_H] = pal[sr[c + 2u] & PAL_MASK];
                    tr[(c + 3u) * SRC_H] = pal[sr[c + 3u] & PAL_MASK];
                }
            }
        }
        if ((by & 63u) == 48u) zzc_audio_pump();
    }
}

static void convert_rot_640x480(const zzc_u32 *pal, zzc_u32 *fb, int bufk, int prefetch)
{
    const zzc_u32 *limit = fb + 640u * 480u;
    volatile zzc_u32 sink = 0;
    zzc_u32 y, x, k, acc = 0, *row;

    for (x = 0; x < ZZC_PAL_ENTRIES; x += 8u) acc += pal[x];
    for (x = 0; x < ROT_W; x += 8u) acc += g_rot_rowoff[x];
    sink = acc; (void)sink;
    if (bufk < 0 || bufk > 3 || !g_rot_border[bufk]) {
        for (y = 0; y < 480u; y++) {
            row = fb + y * 640u;
            for (x = 0; x < ROT_X0; x++) { row[x] = 0xFF000000u; row[ROT_X0 + ROT_W + x] = 0xFF000000u; }
        }
        if (bufk >= 0 && bufk <= 3) g_rot_border[bufk] = 1;
    }
    rot_transpose(pal);                       /* before the one-way (streaming) write mode */
    ZZC_SH(ZZC_SH_ACTLR) = zzc_actlr_one_way(1);
    for (y = 0; y < ROT_H; y++) {
        const zzc_u32 *col = g_rot_c + (zzc_u32)g_rot_col[y] * SRC_H;   /* 896 contiguous bytes */
        zzc_u32 *d = fb + y * 640u + ROT_X0;
        if (prefetch && d + 40 < limit) __builtin_prefetch(d + 40, 1);
        if (g_rot_pair_ok) {
            /* each column pixel written twice, the pointer moved by 1 or 2 (g_rot_rep) */
            if (g_rot == 90u) {
                const zzc_u32 *sp = col + SRC_H - 1u;
                for (k = 0; k < SRC_H; k += 4u) {
                    zzc_u32 a = sp[-(int)k], b = sp[-(int)k - 1], c = sp[-(int)k - 2], e = sp[-(int)k - 3];
                    if (prefetch && (k & 7u) == 0u && d + 48 < limit) __builtin_prefetch(d + 48, 1);
                    d[0] = a; d[1] = a; d += g_rot_rep[k];
                    d[0] = b; d[1] = b; d += g_rot_rep[k + 1u];
                    d[0] = c; d[1] = c; d += g_rot_rep[k + 2u];
                    d[0] = e; d[1] = e; d += g_rot_rep[k + 3u];
                }
            } else {
                for (k = 0; k < SRC_H; k += 4u) {
                    zzc_u32 a = col[k], b = col[k + 1u], c = col[k + 2u], e = col[k + 3u];
                    if (prefetch && (k & 7u) == 0u && d + 48 < limit) __builtin_prefetch(d + 48, 1);
                    d[0] = a; d[1] = a; d += g_rot_rep[k];
                    d[0] = b; d[1] = b; d += g_rot_rep[k + 1u];
                    d[0] = c; d[1] = c; d += g_rot_rep[k + 2u];
                    d[0] = e; d[1] = e; d += g_rot_rep[k + 3u];
                }
            }
        } else {
            for (x = 0; x < ROT_W; x++) d[x] = col[g_rot_rowoff[x]];
        }
        if ((y & 31u) == 31u) zzc_audio_pump();
    }
    (void)zzc_actlr_one_way(0);
}

static void build_maps(zzc_u32 w, zzc_u32 h)
{
    zzc_u32 i;
    for (i = 0; i < w; i++) g_xmap[i] = (zzc_u16)(((2u * i + 1u) * SRC_W) / (2u * w));
    for (i = 0; i < h; i++) g_ymap[i] = (zzc_u16)(((2u * i + 1u) * SRC_H) / (2u * h));
    g_map_w = w;
    g_map_h = h;
}

static void convert_generic(const zzc_u32 *pal, zzc_u32 *fb, zzc_u32 stride_px, zzc_u32 w, zzc_u32 h)
{
    zzc_u32 y, x, last = 0xFFFFFFFFu;
    if (g_map_w != w || g_map_h != h)
        build_maps(w, h);
    for (y = 0; y < h; y++) {
        zzc_u32 sy = g_ymap[y];
        if (sy != last) {
            const zzc_u16 *s = frame_index + sy * SRC_W;
            for (x = 0; x < w; x++)
                g_line[x] = pal[s[g_xmap[x]] & PAL_MASK];
            last = sy;
        }
        copy_row(fb + y * stride_px, g_line, w);
    }
}

void zzc_video_present(void)
{
    zzc_u32 base, pitch, stride, w, h, t0, t1, tc, t2, obj, total;
    int bufk;

    if (!ZZC_SH(ZZC_SH_P96_ENABLE)) return;
    if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_VIDEO) return;

    ZZC_SH(ZZC_SH_VP_CALLS)++;
    /* P2A gate: render whenever the 68k has AUTHORISED a new frame, whether or not a PAN is
       still in flight. The 68k guarantees SH_P96_BASE is neither FRONT nor PENDING. */
    if (ZZC_SH(ZZC_SH_RENDER_SEQ) == g_last_render_seq) {
        ZZC_SH(ZZC_SH_VP_GATE_BLOCK)++;
        g_gate_block_run++;
        if (g_rendered != 0u) { g_block_run_total++; ZZC_SH(ZZC_SH_VP_BLOCK_RUN) = g_block_run_total; }
        if (g_gate_block_run > ZZC_SH(ZZC_SH_VP_BLOCK_CONS_MAX))
            ZZC_SH(ZZC_SH_VP_BLOCK_CONS_MAX) = g_gate_block_run;
        return;
    }
    g_gate_block_run = 0;
    ZZC_SH(ZZC_SH_VP_GATE_PASS)++;
    g_last_render_seq = ZZC_SH(ZZC_SH_RENDER_SEQ);

    base  = ZZC_SH(ZZC_SH_P96_BASE);
    pitch = ZZC_SH(ZZC_SH_P96_PITCH);
    w     = ZZC_SH(ZZC_SH_P96_W);
    h     = ZZC_SH(ZZC_SH_P96_H);
    stride = pitch >> 2;
    if (base == 0u) return;
    if (w < 320u || h < 200u || w > MAX_W || h > MAX_H || stride < w || (pitch & 3u) != 0u ||
        base < ZZC_ARM_FB_PHYS || base >= ZZC_ARM_BLOB || h * pitch > ZZC_ARM_BLOB - base) {
        /* The 68k published a buffer that is not a 32-bit Picasso96 bitmap below our own
           windows: refuse to write anything. */
        zzc_fatal(ZZC_ERR_P96_GEOMETRY, (w << 16) | h);
        return;
    }

    bufk = ensure_wbwa(base, h * pitch);
    __asm__ volatile("dsb" ::: "memory");
    if (bufk >= 0 && bufk < 3) {                /* both ends of the buffer, as the MMU sees them */
        zzc_u32 p0 = zzc_mmu_par(base), p1 = zzc_mmu_par(base + h * pitch - 4u);
        zzc_u32 bad = ((p0 & 1u) || ((p0 >> 4) & 7u) != 5u) ? p0 :
                      (((p1 & 1u) || ((p1 >> 4) & 7u) != 5u) ? p1 : 0u);   /* 5 = WB/WA */
        if (bad) { g_buf_bad[bufk]++; ZZC_SH(ZZC_SH_BUF_PAR(bufk)) = bad; }      /* sticky: first wrong */
        else if (g_buf_bad[bufk] == 0u) ZZC_SH(ZZC_SH_BUF_PAR(bufk)) = p0;
        ZZC_SH(ZZC_SH_BUF_BAD(bufk)) = g_buf_bad[bufk];
    }

    t0 = zzc_pmu_cycles();
    (void)zzc_machine_take_obj_cycles();
    zzc_machine_draw(frame_index);
    {
        zzc_u32 flags = ZZC_SH(ZZC_SH_RUN_FLAGS), e0[ZZC_PMU_NEV], e1[ZZC_PMU_NEV], us, bucket;
        zzc_u32 method = (flags & ZZC_RUNF_CONV_PLAIN) ? 0u : ((flags & ZZC_RUNF_CONV_NOPLD) ? 1u : 2u);
        const zzc_u32 *pal = zzc_machine_palette();

        zzc_audio_pump();
        zzc_pmu_events(e0);
        t1 = zzc_pmu_cycles();
        if (g_rot != 0u) {
            if (w != 640u || h != 480u || stride != 640u) {
                zzc_fatal(ZZC_ERR_P96_GEOMETRY, (w << 16) | h | 0x8000u);   /* rotation needs 640 x 480 */
                return;
            }
            convert_rot_640x480(pal, (zzc_u32 *)base, bufk, method == 2u);
        } else if (w == 640u && (h == 240u || h == 224u) && stride == 640u)   /* doubled by the card */
            convert_640xN_stream(pal, (zzc_u32 *)base, h, method == 2u);
        else if (w == 640u && h == 480u && stride == 640u && method != 0u)
            convert_640x480_stream(pal, (zzc_u32 *)base, method == 2u);
        else if (w == 640u && h == 480u)
            convert_640x480(pal, (zzc_u32 *)base, stride);
        else
            convert_generic(pal, (zzc_u32 *)base, stride, w, h);
        tc = zzc_pmu_cycles();
        zzc_pmu_events(e1);
        g_conv_l1d    += (zzc_u64)(e1[2] - e0[2]);
        g_conv_dstall += (zzc_u64)(e1[4] - e0[4]);
        us = (tc - t1) / ZZC_PMU_PER_US;
        bucket = (us < 3000u) ? 0u : (us < 5000u) ? 1u : (us < 8000u) ? 2u : (us < 12000u) ? 3u : (us < 16000u) ? 4u : 5u;
        g_conv_hist[bucket]++;
        if (bufk >= 0 && bufk < 3) {
            g_buf_n[bufk]++;
            g_buf_sum[bufk] += (zzc_u64)us;
            if (us > g_buf_max[bufk]) g_buf_max[bufk] = us;
            ZZC_SH(ZZC_SH_BUF_COUNT(bufk))  = g_buf_n[bufk];
            ZZC_SH(ZZC_SH_BUF_AVG_US(bufk)) = (zzc_u32)(g_buf_sum[bufk] / g_buf_n[bufk]);
            ZZC_SH(ZZC_SH_BUF_MAX_US(bufk)) = g_buf_max[bufk];
        }
        if (us > g_conv_max) g_conv_max = us;
        ZZC_SH(ZZC_SH_CONV_H0 + bucket) = g_conv_hist[bucket];
        ZZC_SH(ZZC_SH_CONV_MAX_US) = g_conv_max;
        ZZC_SH(ZZC_SH_CONV_METHOD) = method;
    }
    dcache_clean_range((void *)base, h * pitch);
    t2 = zzc_pmu_cycles();

    obj = zzc_machine_take_obj_cycles();
    total = t2 - t0;
    g_rendered++;
    g_sum_video   += (zzc_u64)total;
    g_sum_sprites += (zzc_u64)obj;
    g_sum_layers  += (zzc_u64)((t1 - t0) - obj);
    g_sum_convert += (zzc_u64)(tc - t1);
    g_sum_clean   += (zzc_u64)(t2 - tc);
    if (total > g_video_max) g_video_max = total;
    ZZC_SH(ZZC_SH_PROF_VIDEO_US)     = (zzc_u32)(g_sum_video   / g_rendered / ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_PROF_SPRITES_US)   = (zzc_u32)(g_sum_sprites / g_rendered / ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_PROF_LAYERS_US)    = (zzc_u32)(g_sum_layers  / g_rendered / ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_PROF_CONVERT_US)   = (zzc_u32)(g_sum_convert / g_rendered / ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_PROF_CLEAN_US)     = (zzc_u32)(g_sum_clean   / g_rendered / ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_PROF_VIDEO_MAX_US) = g_video_max / ZZC_PMU_PER_US;
    ZZC_SH(ZZC_SH_CONV_L1D)          = (zzc_u32)(g_conv_l1d / g_rendered);
    ZZC_SH(ZZC_SH_CONV_DSTALL_US)    = (zzc_u32)(g_conv_dstall / g_rendered / ZZC_PMU_PER_US);

    g_frame_seq++;
    ZZC_SH(ZZC_SH_RENDERED) = g_frame_seq;
    __asm__ volatile("dsb" ::: "memory");
    ZZC_SH(ZZC_SH_RENDER_DONE) = g_last_render_seq;
    __asm__ volatile("dsb" ::: "memory");
    ZZC_SH(ZZC_SH_FRAME_READY) = g_last_render_seq;     /* publish the authorisation we completed */
    __asm__ volatile("dsb" ::: "memory");
}

/* test harness access (tests/ only; not used by the blob) */
const zzc_u16 *zzc_video_index_frame(void) { return frame_index; }
