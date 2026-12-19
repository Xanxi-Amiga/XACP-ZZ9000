/*
 * zzc_video.c - ZZNeoGeo presentation: 16-bit picture of the driver -> Picasso96 buffer.
 *
 * Architecture kept from ZZCPS3 1.0, ZZCPS-2 1.0 and ZZSystem16 1.0:
 *   - the driver draws its picture into a private 16-bit frame in BSS (WB/WA, Core1 only, no
 *     flush); the FBNeo Neo Geo renderer writes RRRRRGGGGGGBBBBB colours (zzn_burn.cpp). It
 *     draws INSIDE its frame (at the start of the vertical blank): the main loop asks
 *     zzc_video_target() for the buffer before the frame runs, then calls zzc_video_present();
 *   - ONE pass converts the frame to 0xFFRRGGBB into the Picasso96 buffer the 68k authorised
 *     (SH_RENDER_SEQ / SH_P96_BASE: never FRONT, never PENDING), then dcache_clean_range;
 *   - render_done_seq / frame_ready are published last, with barriers;
 *   - averages are taken over RENDERED frames only.
 *
 * Colours: a 16-bit value is split into its two bytes; two tables of 256 words give the 32-bit
 * colour of each byte, and the two are ORed: g_hi[high byte] holds red and the bits of green
 * that the high byte decides, g_lo[low byte] the rest of green and blue. A 5-bit component
 * becomes (c << 3) | (c >> 2), the 6-bit green (g << 2) | (g >> 4), exactly. The tables (2 KiB)
 * stay in the L1 data cache.
 *
 * The Neo Geo picture is 320 x 224 (or its 304 middle pixels, FBNeo's default for most games),
 * shown 4:3 on the arcade monitor. On the 640-wide screen every source pixel becomes two (320 ->
 * 640; 304 -> 608 between two black bands of 16 pixels).
 *   - 640 x 224 or 640 x 240 buffer, doubled vertically by the ZZ9000 (scale mode bit 1), so that
 *     the ZZScanlines logic of the video formatter applies: every arcade line becomes exactly two
 *     screen lines. 240 lines: the 224 game lines in rows 8..231;
 *   - 640 x 480 buffer: the seven source lines of a group shown 2,2,2,3,2,2,2 times (224 -> 480);
 *   - any other buffer geometry goes through a nearest-neighbour table path.
 *
 * ASCII only.
 */
#include "zzc.h"

#define SRC_H ZZC_SRC_H
#define SRC_WMAX ZZC_SRC_W_MAX
#define GUARD_ROWS 8u
#define MAX_W 1280u
#define MAX_H 1024u

/* Private frame, with guard rows on both sides: the driver's text layer may start a tile a few
   pixels left of the picture, which writes just before the line (as in FBNeo); before line 0
   that is the guard. */
static zzc_u16 g_frame_store[SRC_WMAX * (SRC_H + 2u * GUARD_ROWS)] __attribute__((aligned(32)));
#define frame_rgb (g_frame_store + SRC_WMAX * GUARD_ROWS)
static zzc_u32 g_src_w = ZZC_SRC_W;         /* width of the picture in frame_rgb */

static zzc_u32 g_hi[256] __attribute__((aligned(32)));
static zzc_u32 g_lo[256] __attribute__((aligned(32)));

static zzc_u32 g_line[MAX_W] __attribute__((aligned(32)));
static zzc_u16 g_xmap[MAX_W];
static zzc_u16 g_ymap[MAX_H];
static zzc_u32 g_map_w, g_map_h, g_map_src_w;

static zzc_u32 g_last_render_seq;
static zzc_u32 g_last_cost;              /* PMU cycles of the last picture shown */
static zzc_u32 g_frame_seq;
static zzc_u32 g_gate_block_run;
static zzc_u32 g_rendered;
static zzc_u64 g_sum_video, g_sum_layers, g_sum_convert, g_sum_clean;
static zzc_u32 g_video_max;
static zzc_u32 g_conv_hist[6], g_conv_max, g_block_run_total;
static zzc_u64 g_conv_l1d, g_conv_dstall;
static zzc_u32 g_mapped[4];
static int g_nmap;
static zzc_u32 g_buf_n[4], g_buf_max[4], g_buf_bad[4];
static zzc_u64 g_buf_sum[4];

static zzc_u32 c5(zzc_u32 c) { return (c << 3) | (c >> 2); }

static void colour_tables(void)
{
    zzc_u32 v;
    for (v = 0; v < 256u; v++) {
        /* high byte: bits 7..3 red, bits 2..0 = green bits 5..3 */
        zzc_u32 r = v >> 3, gh = v & 7u;
        /* low byte: bits 7..5 = green bits 2..0, bits 4..0 blue */
        zzc_u32 gl = v >> 5, b = v & 31u;
        /* green 8 bits = g6 << 2 | g6 >> 4, with g6 = gh << 3 | gl:
           bits 7..5 = gh, bits 4..2 = gl, bits 1..0 = the two top bits of gh */
        g_hi[v] = 0xFF000000u | (c5(r) << 16) | (((gh << 5) | (gh >> 1)) << 8);
        g_lo[v] = ((gl << 2) << 8) | c5(b);
    }
}

#define RGB(p) (g_hi[(zzc_u32)(p) >> 8] | g_lo[(zzc_u32)(p) & 0xFFu])

void zzc_video_reset(void)
{
    zzc_u32 i;
    g_last_render_seq = 0;
    g_last_cost = 0;
    g_frame_seq = 0;
    g_gate_block_run = 0;
    g_rendered = 0;
    g_sum_video = g_sum_layers = g_sum_convert = g_sum_clean = 0;
    g_video_max = 0;
    for (i = 0; i < 6u; i++) g_conv_hist[i] = 0;
    g_conv_max = 0; g_block_run_total = 0; g_conv_l1d = 0; g_conv_dstall = 0;
    g_nmap = 0;
    for (i = 0; i < 4u; i++) { g_buf_n[i] = 0; g_buf_max[i] = 0; g_buf_sum[i] = 0; g_buf_bad[i] = 0; }
    g_map_w = g_map_h = g_map_src_w = 0;
    g_src_w = ZZC_SRC_W;
    for (i = 0; i < sizeof(g_frame_store) / sizeof(g_frame_store[0]); i++) g_frame_store[i] = 0;
    colour_tables();
    ZZC_SH(ZZC_SH_ROT_ACTIVE) = 0;
    ZZC_SH(ZZC_SH_INPUT_ROT_DEG) = 0;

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

/* one source line of 320 pixels -> 640 colours, every pixel twice; 304 pixels -> 608 between
   two black bands of 16 */
static void scale_line_2x(zzc_u32 *d, const zzc_u16 *s, zzc_u32 src_w)
{
    zzc_u32 i, band = (640u - 2u * src_w) / 2u;
    for (i = 0; i < band; i++) { d[i] = 0xFF000000u; d[640u - 1u - i] = 0xFF000000u; }
    d += band;
    for (i = 0; i < src_w; i += 2u) {
        zzc_u32 a = RGB(s[i]), b = RGB(s[i + 1u]);
        d[0] = a; d[1] = a; d[2] = b; d[3] = b;
        d += 4;
    }
}

/* any other source width -> 640, nearest neighbour at pixel centres */
static zzc_u16 g_xmap640[640];
static zzc_u32 g_xmap640_w;
static void scale_line_map(zzc_u32 *d, const zzc_u16 *s, zzc_u32 src_w)
{
    zzc_u32 i;
    if (g_xmap640_w != src_w) {
        for (i = 0; i < 640u; i++) g_xmap640[i] = (zzc_u16)(((2u * i + 1u) * src_w) / 1280u);
        g_xmap640_w = src_w;
    }
    for (i = 0; i < 640u; i++) d[i] = RGB(s[g_xmap640[i]]);
}

static void scale_line(zzc_u32 *d, const zzc_u16 *s)
{
    if (g_src_w == 320u || g_src_w == 304u) scale_line_2x(d, s, g_src_w);
    else scale_line_map(d, s, g_src_w);
}

/* 640 x 480: vertical 7 -> 15, the seven source lines of a group shown 2,2,2,3,2,2,2 times. */
static void convert_640x480(zzc_u32 *fb, zzc_u32 stride_px)
{
    static const zzc_u8 reps[7] = { 2, 2, 2, 3, 2, 2, 2 };
    zzc_u32 sy, y = 0, r;

    for (sy = 0; sy < SRC_H; sy++) {
        scale_line(g_line, frame_rgb + sy * g_src_w);
        for (r = reps[sy % 7u]; r != 0u; r--) {
            copy_row(fb + y * stride_px, g_line, 640u);
            y++;
        }
        if ((sy & 31u) == 31u) zzc_audio_pump();
    }
}

/* The same picture, written as ONE sequential stream (ZZCPS-2 1.0): the tables and the line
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

static void touch_tables(void)
{
    volatile zzc_u32 sink = 0;
    zzc_u32 i, acc = 0;
    for (i = 0; i < 256u; i += 8u) acc += g_hi[i] + g_lo[i];      /* one touch per cache line */
    for (i = 0; i < 640u; i += 8u) acc += g_line[i];
    sink = acc; (void)sink;
}

static void convert_640x480_stream(zzc_u32 *fb, int prefetch)
{
    static const zzc_u8 reps[7] = { 2, 2, 2, 3, 2, 2, 2 };
    const zzc_u32 *limit = fb + 640u * 480u;
    zzc_u32 sy, i, r;

    touch_tables();
    ZZC_SH(ZZC_SH_ACTLR) = zzc_actlr_one_way(1);
    for (sy = 0; sy < SRC_H; sy++) {
        const zzc_u16 *s = frame_rgb + sy * g_src_w;
        if (prefetch && sy + 1u < SRC_H)
            for (i = 0; i < g_src_w; i += 16u) __builtin_prefetch(s + g_src_w + i, 0);
        scale_line(g_line, s);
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
 * 640 x 448 output, no border at all. Requires stride == 640. The 320-wide picture is written
 * straight into the buffer, every pixel twice (304 wide: between two black bands of 16). */
static void convert_640xN_stream(zzc_u32 *fb, zzc_u32 rows, int prefetch)
{
    const zzc_u32 *limit = fb + 640u * rows;
    zzc_u32 border = (rows - SRC_H) / 2u;
    zzc_u32 sy, i, *row;

    touch_tables();
    ZZC_SH(ZZC_SH_ACTLR) = zzc_actlr_one_way(1);
    for (row = fb, i = 0; i < 640u * border; i++) row[i] = 0xFF000000u;        /* top border */
    for (row = fb + 640u * (border + SRC_H), i = 0; i < 640u * (rows - SRC_H - border); i++) row[i] = 0xFF000000u;
    fb += 640u * border;
    for (sy = 0; sy < SRC_H; sy++) {
        const zzc_u16 *s = frame_rgb + sy * g_src_w;
        zzc_u32 *d = fb;
        if (prefetch && sy + 1u < SRC_H)
            for (i = 0; i < g_src_w; i += 16u) __builtin_prefetch(s + g_src_w + i, 0);
        if (g_src_w == 320u || g_src_w == 304u) {
            zzc_u32 band = (640u - 2u * g_src_w) / 2u;
            for (i = 0; i < band; i++) { d[i] = 0xFF000000u; d[640u - 1u - i] = 0xFF000000u; }
            d += band;
            for (i = 0; i < g_src_w; i += 4u) {
                zzc_u32 a = RGB(s[i]), b = RGB(s[i + 1u]), c = RGB(s[i + 2u]), e = RGB(s[i + 3u]);
                if (prefetch && d + 40 < limit) __builtin_prefetch(d + 40, 1);
                d[0] = a; d[1] = a; d[2] = b; d[3] = b;
                d[4] = c; d[5] = c; d[6] = e; d[7] = e;
                d += 8;
            }
        } else {
            scale_line_map(d, s, g_src_w);
        }
        fb += 640u;
        if ((sy & 31u) == 31u) zzc_audio_pump();
    }
    (void)zzc_actlr_one_way(0);
}

static void build_maps(zzc_u32 w, zzc_u32 h)
{
    zzc_u32 i;
    for (i = 0; i < w; i++) g_xmap[i] = (zzc_u16)(((2u * i + 1u) * g_src_w) / (2u * w));
    for (i = 0; i < h; i++) g_ymap[i] = (zzc_u16)(((2u * i + 1u) * SRC_H) / (2u * h));
    g_map_w = w;
    g_map_h = h;
    g_map_src_w = g_src_w;
}

static void convert_generic(zzc_u32 *fb, zzc_u32 stride_px, zzc_u32 w, zzc_u32 h)
{
    zzc_u32 y, x, last = 0xFFFFFFFFu;
    if (g_map_w != w || g_map_h != h || g_map_src_w != g_src_w)
        build_maps(w, h);
    for (y = 0; y < h; y++) {
        zzc_u32 sy = g_ymap[y];
        if (sy != last) {
            const zzc_u16 *s = frame_rgb + sy * g_src_w;
            for (x = 0; x < w; x++)
                g_line[x] = RGB(s[g_xmap[x]]);
            last = sy;
        }
        copy_row(fb + y * stride_px, g_line, w);
    }
}

/* Before the frame: the buffer the driver may draw this frame's picture into, or 0.
   P2A gate: a picture is drawn whenever the 68k has AUTHORISED a new frame, whether or not a PAN
   is still in flight. The 68k guarantees SH_P96_BASE is neither FRONT nor PENDING. */
zzc_u16 *zzc_video_target(void)
{
    if (!ZZC_SH(ZZC_SH_P96_ENABLE)) return 0;
    if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_VIDEO) return 0;
    ZZC_SH(ZZC_SH_VP_CALLS)++;
    if (ZZC_SH(ZZC_SH_RENDER_SEQ) == g_last_render_seq) {
        ZZC_SH(ZZC_SH_VP_GATE_BLOCK)++;
        g_gate_block_run++;
        if (g_rendered != 0u) { g_block_run_total++; ZZC_SH(ZZC_SH_VP_BLOCK_RUN) = g_block_run_total; }
        if (g_gate_block_run > ZZC_SH(ZZC_SH_VP_BLOCK_CONS_MAX))
            ZZC_SH(ZZC_SH_VP_BLOCK_CONS_MAX) = g_gate_block_run;
        return 0;
    }
    return frame_rgb;
}

/* After the frame: the picture it drew (width 304 or 320) into the authorised buffer. */
void zzc_video_present(zzc_u32 width)
{
    zzc_u32 base, pitch, stride, w, h, t0, t1, tc, t2, total;
    int bufk;
    if (width == 0u) return;
    g_src_w = width;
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

    t0 = zzc_pmu_cycles();                         /* the picture itself was drawn in the frame */
    {
        zzc_u32 flags = ZZC_SH(ZZC_SH_RUN_FLAGS), e0[ZZC_PMU_NEV], e1[ZZC_PMU_NEV], us, bucket;
        zzc_u32 method = (flags & ZZC_RUNF_CONV_PLAIN) ? 0u : ((flags & ZZC_RUNF_CONV_NOPLD) ? 1u : 2u);

        zzc_audio_pump();
        zzc_pmu_events(e0);
        t1 = zzc_pmu_cycles();
        if (w == 640u && (h == 240u || h == 224u) && stride == 640u)   /* doubled by the card */
            convert_640xN_stream((zzc_u32 *)base, h, method == 2u);
        else if (w == 640u && h == 480u && stride == 640u && method != 0u)
            convert_640x480_stream((zzc_u32 *)base, method == 2u);
        else if (w == 640u && h == 480u)
            convert_640x480((zzc_u32 *)base, stride);
        else
            convert_generic((zzc_u32 *)base, stride, w, h);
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

    total = t2 - t0;
    g_last_cost = total;
    g_rendered++;
    g_sum_video   += (zzc_u64)total;
    g_sum_layers  += (zzc_u64)(t1 - t0);
    g_sum_convert += (zzc_u64)(tc - t1);
    g_sum_clean   += (zzc_u64)(t2 - tc);
    if (total > g_video_max) g_video_max = total;
    ZZC_SH(ZZC_SH_PROF_VIDEO_US)     = (zzc_u32)(g_sum_video   / g_rendered / ZZC_PMU_PER_US);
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

zzc_u32 zzc_video_last_cost(void) { return g_last_cost; }

/* test harness access (tests/ only; not used by the blob) */
const zzc_u16 *zzc_video_frame(void) { return frame_rgb; }
zzc_u32 zzc_video_frame_width(void) { return g_src_w; }
zzc_u32 zzc_video_colour(zzc_u16 p) { return RGB(p); }
