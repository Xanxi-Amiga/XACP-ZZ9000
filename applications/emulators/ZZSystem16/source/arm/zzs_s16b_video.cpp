/*
 * zzs_s16b_video.cpp - the System 16B and System 16A pictures, drawn directly from the video RAM.
 *
 * Same output as FB Alpha 2012 System16BRender and System16ARender (arm/fba/sega/sys16_gfx.cpp),
 * pixel for pixel (tests/host/video_equiv.cpp compares them on random video states), without
 * their cost.
 * FB Alpha keeps each tile layer as full 1024 x 512 bitmaps (two priorities, opaque, and the
 * same for the alternate pages: up to 10 MiB), draws them again COMPLETELY whenever one tile of
 * the layer changes, then reads 320 x 224 pixels of them in each of its five layer passes.
 *
 * Here:
 *   - tile layers: each layer is described once per picture as segments, a run of screen lines
 *     inside one tile row with the 41 tiles it meets decoded (tile, colour, priority, empty or
 *     full). A pass draws whole tiles from a 16-bit copy of the tile graphics, two pixels per
 *     store; empty tiles, empty tile lines and rows without a tile of the wanted priority cost
 *     nothing.
 *   - the two transparent background passes can only repeat pixels the opaque background pass
 *     wrote: they change the picture only where a sprite was drawn in between, so they are
 *     limited to the columns the sprites of the two lowest priorities covered on each line.
 *   - text layer: only the 40 x 28 tiles that can be seen (FB Alpha walks all 64 x 32).
 *   - palette: only the entries whose palette RAM word changed (FB Alpha: all 2048, three
 *     colours each, every frame), written straight into the conversion table.
 * The sprites follow the FB Alpha routine step for step (same pixels, same side effects on the
 * sprite RAM), with the pixel plot inlined and the words of 4 transparent pixels only counted.
 * The time of each part is published for the exit report (ZZC_SH_S16_T_*).
 *
 * The order of the passes, the scroll rules (row scroll, column scroll, alternate pages) and the
 * colour arithmetic are those of sys16_gfx.cpp: System16BRender, and System16BAltRender for the
 * boards with the other tile attribute layout (System16BTileAlt: colour from bit 5, text tiles of
 * 256 codes and 8 colours). The System 16A (System16ARender) shares the passes with its own
 * layouts: tile code from bits 0-11 and 13, colour from bit 5, priority bit 12, text tiles of 256
 * codes with priority bit 11, layers offset by 200 pixels, row and column scroll switched by the
 * board for both layers, sprites without zoom in banks of 0x8000 words. The System 18
 * (System18Render) is the 16B picture with the layer of its Genesis VDP: the VDP draws its lines
 * with FB Alpha's own code (UpdateSystem18VDP, genesis_vid.cpp), and they are laid over the
 * picture at the place the mixing register gives, between the same passes as System18Render;
 * while the VDP layer is on, the transparent background passes are not limited to the sprite
 * columns (the VDP pixels below them would otherwise stay). The VDP colours, which the VDP
 * writes after the 3 x 2048 board colours, are copied into the conversion table with them. The
 * bootleg boards keep the FB Alpha render.
 * The tables made from the tile graphics follow System16Tiles as the driver's Init left it.
 *
 * Distributed under the FB Alpha licence (licenses/FBAlpha-License.txt), as the code it is
 * derived from. ASCII only.
 */
#include "burnint.h"
#include "sys16.h"
#include "zzc.h"

extern UINT16 *pTransDraw;
extern "C" UINT32 *zzs_palette_rw(void);
void UpdateSystem18VDP();                      /* sys16_gfx.cpp: the VDP lines into pTempDraw */

#define SCR_W 320
#define SCR_H 224

/* two pixels of the picture in one word; the second type for any pixel address */
typedef UINT32 __attribute__((may_alias)) pix2;
typedef UINT32 __attribute__((may_alias, aligned(2))) pix2u;

/* ------------------------------------------------------------------------------------------
 * tables made once from the tile graphics
 * ------------------------------------------------------------------------------------------ */
#define TF_ANY   1u                            /* the tile has a pixel that is not pen 0 */
#define TF_FULL  2u                            /* no pixel of the tile is pen 0 */
#define TF_PRI   4u                            /* priority bit of the tile map entry (decoded rows) */

static UINT8  *g_masks;                        /* per tile line: bit i set when pixel i is not pen 0 */
static UINT8  *g_tflags;                       /* per tile: TF_ANY, TF_FULL */
static UINT16 *g_tiles16;                      /* the tile pixels as 16-bit words, 64 per tile */
static UINT32 g_prep_tiles;                    /* tiles the tables have room for */
static INT32 g_prep_valid;

extern "C" INT32 zzs_s16b_video_prepare(void)
{
	UINT32 t, n = System16NumTiles;

	if (g_prep_valid && g_prep_tiles == n)
		return 0;
	g_prep_valid = 0;
	if (n == 0 || System16Tiles == NULL)
		return -1;
	if (g_prep_tiles != n) {
		g_prep_tiles = 0;
		g_masks = (UINT8 *)BurnMalloc(n * 8u);
		g_tflags = (UINT8 *)BurnMalloc(n);
		g_tiles16 = (UINT16 *)BurnMalloc(n * 64u * sizeof(UINT16));
		if (!g_masks || !g_tflags || !g_tiles16)
			return -1;
		g_prep_tiles = n;
	}
	for (t = 0; t < n; t++) {
		const UINT8 *p = System16Tiles + t * 64u;
		UINT16 *q = g_tiles16 + t * 64u;
		UINT32 r, any = 0, all = 0xff;
		for (r = 0; r < 8; r++) {
			UINT32 m = 0, i;
			for (i = 0; i < 8; i++) {
				UINT32 v = p[r * 8u + i];
				q[r * 8u + i] = (UINT16)v;
				if (v) m |= 1u << i;
			}
			g_masks[t * 8u + r] = (UINT8)m;
			any |= m;
			all &= m;
		}
		g_tflags[t] = (UINT8)((any ? TF_ANY : 0u) | (all == 0xff ? TF_FULL : 0u));
	}
	g_prep_valid = 1;
	return 0;
}

/* lines l0 .. l0 + n - 1 of a tile that is entirely on the screen, every pixel written */
static inline void tile_opaque(UINT16 *d, UINT32 code, UINT32 base, UINT32 l0, UINT32 n)
{
	const pix2 *s = (const pix2 *)(g_tiles16 + (code << 6) + (l0 << 3));
	UINT32 b2 = base | (base << 16);
	do {
		pix2u *w = (pix2u *)d;
		w[0] = s[0] | b2; w[1] = s[1] | b2; w[2] = s[2] | b2; w[3] = s[3] | b2;
		s += 4;
		d += SCR_W;
	} while (--n);
}

/* the same with pen 0 transparent */
#define S16_TP(i) if (s[i]) d[i] = (UINT16)(base | s[i]);
static inline void tile_masked(UINT16 *d, UINT32 code, UINT32 base, UINT32 l0, UINT32 n)
{
	const UINT16 *s = g_tiles16 + (code << 6) + (l0 << 3);
	const UINT8 *m = g_masks + (code << 3) + l0;
	UINT32 b2 = base | (base << 16);
	do {
		UINT32 mm = *m++;
		if (mm == 0xff) {
			const pix2 *sw = (const pix2 *)s;
			pix2u *w = (pix2u *)d;
			w[0] = sw[0] | b2; w[1] = sw[1] | b2; w[2] = sw[2] | b2; w[3] = sw[3] | b2;
		} else if (mm) {
			S16_TP(0) S16_TP(1) S16_TP(2) S16_TP(3) S16_TP(4) S16_TP(5) S16_TP(6) S16_TP(7)
		}
		s += 8;
		d += SCR_W;
	} while (--n);
}

/* a tile cut by the left or right edge of the screen: its pixels i0 .. i1 - 1, at column x */
static void tile_clipped(UINT16 *line, INT32 x, UINT32 code, UINT32 base, UINT32 l0, UINT32 n,
                         INT32 i0, INT32 i1, INT32 transparent)
{
	const UINT16 *s = g_tiles16 + (code << 6) + (l0 << 3);
	do {
		INT32 i;
		for (i = i0; i < i1; i++)
			if (!transparent || s[i]) line[x + i] = (UINT16)(base | s[i]);
		s += 8;
		line += SCR_W;
	} while (--n);
}

/* ------------------------------------------------------------------------------------------
 * tile layers
 * ------------------------------------------------------------------------------------------ */
static INT32 g_bank_shift;                     /* log2(System16TileBankSize) */
static INT32 g_alt;                            /* System16BTileAlt: the other attribute layout */
static INT32 g_a16;                            /* System 16A board: its tile, text and sprite layouts */
static INT32 g_pri_shift = 15;                 /* priority bit of a tile map entry: 15, 12 on the 16A */
static INT32 g_xoff = 192;                     /* horizontal offset of the tile layers: 192, 200 on the 16A */

static inline UINT32 tile_code(UINT32 attr)
{
	UINT32 code;
	if (g_a16)
		return (((attr >> 1) & 0x1000) | (attr & 0xfff)) & (System16NumTiles - 1u);
	code = attr & 0x1fff;
	code = ((UINT32)System16TileBanks[code >> g_bank_shift] << g_bank_shift) | (code & ((1u << g_bank_shift) - 1u));
	return code & (System16NumTiles - 1u);
}

static inline UINT32 tile_base(UINT32 attr)
{
	UINT32 colour = (attr >> ((g_alt || g_a16) ? 5 : 6)) & 0x7f;
	UINT32 off = (UINT32)System16TilemapColorOffset;
	if (colour >= 0x60) off |= 0x300;
	else if (colour >= 0x40) off |= 0x200;
	else if (colour >= 0x20) off |= 0x100;
	return (colour << 3) | off;
}

/* attribute of the tile at (xs, ys) of the 1024 x 512 layer made of the four pages "pages" */
static inline UINT32 tile_attr(UINT32 pages, UINT32 xs, UINT32 ys)
{
	const UINT16 *vram = (const UINT16 *)System16TileRam;
	UINT32 q = ((ys >> 7) & 2u) | (xs >> 9);
	UINT32 act = (pages >> (4u * q)) & 0x0f;
	return vram[act * 2048u + ((ys & 0xff) >> 3) * 64u + ((xs & 511u) >> 3)];
}

/* columns a sprite pass covered on each screen line: lo <= x < hi */
typedef struct { INT16 lo, hi; } span_t;
static span_t g_span[SCR_H];

/* A layer as one picture shows it. A row holds the 41 tiles one screen line can meet, from a
   tile row of the 128 x 64 tile layer; a segment is a run of screen lines inside one row. The
   scroll registers change every 8 screen lines, so a band of 8 lines makes one or two segments. */
#define ROW_TILES 41
#define ROWS_MAX  56
typedef struct {
	UINT32 pages, row, col;                    /* the four pages, tile row, first tile column */
	UINT32 code[ROW_TILES];                    /* tile number */
	UINT16 base[ROW_TILES];                    /* colour bits of its pixels */
	UINT8 flag[ROW_TILES];                     /* TF_* */
	UINT8 count[2];                            /* tiles that are not empty, per priority */
} trow_t;
typedef struct {
	UINT8 y0, n, l0, sub;                      /* first screen line, lines, first tile line, pixels
	                                              of the first tile left of the screen */
	const trow_t *row;
} seg_t;
typedef struct {
	INT32 columns;                             /* column scroll: drawn pixel by pixel */
	INT32 nseg, nrow;
	seg_t seg[ROWS_MAX];
	trow_t row[ROWS_MAX];
} layer_t;
static layer_t g_layer[2];                     /* FB Alpha "Page": 0 foreground, 1 background */

static const trow_t *row_get(layer_t *L, UINT32 pages, UINT32 row, UINT32 col)
{
	const UINT16 *vram = (const UINT16 *)System16TileRam;
	const UINT16 *left, *right;
	UINT32 k, shift = (row & 32u) ? 8u : 0u;
	trow_t *r;
	INT32 i;

	for (i = L->nrow - 1; i >= 0; i--)
		if (L->row[i].row == row && L->row[i].col == col && L->row[i].pages == pages)
			return &L->row[i];
	r = &L->row[L->nrow++];
	r->pages = pages; r->row = row; r->col = col;
	r->count[0] = r->count[1] = 0;
	left  = vram + ((pages >> shift) & 0x0f) * 2048u + (row & 31u) * 64u;
	right = vram + ((pages >> (shift + 4u)) & 0x0f) * 2048u + (row & 31u) * 64u;
	for (k = 0; k < ROW_TILES; k++) {
		UINT32 c = (col + k) & 127u;
		UINT32 attr = (c & 64u) ? right[c & 63u] : left[c];
		UINT32 code = tile_code(attr), pri = (attr >> g_pri_shift) & 1u;
		UINT32 f = g_tflags[code];
		r->code[k] = code;
		r->base[k] = (UINT16)tile_base(attr);
		r->flag[k] = (UINT8)(f | (pri ? TF_PRI : 0u));
		if (f & TF_ANY) r->count[pri]++;
	}
	return r;
}

/* the segments of one band of 8 screen lines at one scroll */
static void band_segments(layer_t *L, INT32 band, INT32 xEff, INT32 yEff, UINT32 pages)
{
	UINT32 xs = (UINT32)(0 - xEff + g_xoff) & 0x3ff;
	INT32 y = band * 8, left = 8;

	while (left > 0) {
		UINT32 ys = (UINT32)(y + yEff) & 0x1ff;
		INT32 l0 = (INT32)(ys & 7u), n = 8 - l0;
		seg_t *sg = &L->seg[L->nseg++];
		if (n > left) n = left;
		sg->y0 = (UINT8)y; sg->n = (UINT8)n; sg->l0 = (UINT8)l0; sg->sub = (UINT8)(xs & 7u);
		sg->row = row_get(L, pages, ys >> 3, xs >> 3);
		y += n;
		left -= n;
	}
}

/* the four pages of a 16A layer, in the order of the 16B page register (FB Alpha
   System16ACreateBgTileMaps / FgTileMaps) */
static inline UINT32 pages_16a(INT32 Page)
{
	UINT32 p = (UINT32)System16Page[Page] & 0xffffu;
	return ((p >> 4) & 0x0707u) | ((p << 4) & 0x7070u);
}

/* FB Alpha System16BRenderTileLayer, the scroll rules of one layer for this picture; on the 16A,
   System16ARenderTileLayer: row scroll and column scroll are switched by the board for both
   layers, without alternate pages */
static void layer_setup(INT32 Page)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	layer_t *L = &g_layer[Page];
	INT32 xScroll = System16ScrollX[Page];
	INT32 yScroll = System16ScrollY[Page];
	INT32 band;

	L->nseg = L->nrow = 0;
	if (g_a16) {
		L->columns = System16ColScroll ? 1 : 0;
		if (L->columns)
			return;
		for (band = 0; band < SCR_H / 8; band++)
			band_segments(L, band, System16RowScroll ? (TextRam[0xf80 / 2 + band * 2 + Page] & 0x1ff) : xScroll,
			              yScroll, pages_16a(Page));
		return;
	}
	L->columns = (yScroll & 0x8000) ? 1 : 0;
	if (L->columns)
		return;
	for (band = 0; band < SCR_H / 8; band++) {
		INT32 RowScroll = TextRam[0xf80 / 2 + 0x40 / 2 * Page + band];
		if (RowScroll & 0x8000)
			band_segments(L, band, System16ScrollX[Page + 2], System16ScrollY[Page + 2], (UINT32)System16Page[Page + 2]);
		else
			band_segments(L, band, (xScroll & 0x8000) ? RowScroll : xScroll, yScroll, (UINT32)System16Page[Page]);
	}
}

/* the tiles k0 .. k1 of a segment whose flags give "want" under "mask" */
static void seg_draw(const seg_t *sg, INT32 k0, INT32 k1, UINT32 want, UINT32 mask, INT32 transparent)
{
	const trow_t *r = sg->row;
	UINT16 *line = pTransDraw + sg->y0 * SCR_W;
	INT32 k, x = k0 * 8 - (INT32)sg->sub;

	for (k = k0; k <= k1; k++, x += 8) {
		UINT32 f = r->flag[k];
		if ((f & mask) != want)
			continue;
		if (x < 0 || x > SCR_W - 8)
			tile_clipped(line, x, r->code[k], r->base[k], sg->l0, sg->n, (x < 0) ? -x : 0,
			             (x > SCR_W - 8) ? SCR_W - x : 8, transparent);
		else if (!transparent || (f & TF_FULL))
			tile_opaque(line + x, r->code[k], r->base[k], sg->l0, sg->n);
		else
			tile_masked(line + x, r->code[k], r->base[k], sg->l0, sg->n);
	}
}

/* screen lines y0 .. y0 + 7, columns xa .. xb, of a layer at one scroll: the tiles they meet,
   cut to those columns */
static void cell_draw(INT32 y0, INT32 xa, INT32 xb, INT32 xE, INT32 yE, UINT32 pages,
                      INT32 PriorityDraw, INT32 Transparent)
{
	INT32 y = y0, left = 8;

	while (left > 0) {
		UINT32 ys = (UINT32)(y + yE) & 0x1ff;
		INT32 l0 = (INT32)(ys & 7u), n = 8 - l0, x = xa;
		UINT16 *line = pTransDraw + y * SCR_W;
		if (n > left) n = left;
		while (x <= xb) {
			UINT32 xs = (UINT32)(x - xE + g_xoff) & 0x3ff;
			INT32 i0 = (INT32)(xs & 7u), i1 = i0 + (xb - x + 1);
			UINT32 attr = tile_attr(pages, xs, ys), code, f;
			if (i1 > 8) i1 = 8;
			code = tile_code(attr);
			f = g_tflags[code];
			if (!Transparent) {
				if (i0 == 0 && i1 == 8)
					tile_opaque(line + x, code, tile_base(attr), (UINT32)l0, (UINT32)n);
				else
					tile_clipped(line, x - i0, code, tile_base(attr), (UINT32)l0, (UINT32)n, i0, i1, 0);
			} else if ((INT32)((attr >> g_pri_shift) & 1u) == PriorityDraw && (f & TF_ANY)) {
				if (i0 == 0 && i1 == 8)
					tile_masked(line + x, code, tile_base(attr), (UINT32)l0, (UINT32)n);
				else
					tile_clipped(line, x - i0, code, tile_base(attr), (UINT32)l0, (UINT32)n, i0, i1, 1);
			}
			x += i1 - i0;
		}
		y += n;
		left -= n;
	}
}

/* column scroll: the vertical scroll changes every 16 pixels (column c covers the screen
   columns 16c - 9 .. 16c + 6), the horizontal one every 8 lines, so the layer is drawn in cells
   of 8 lines by one column, each at a single scroll. A band on the alternate pages has no
   column scroll. With "spans", a band is drawn over the columns its lines' spans cover. */
static void layer_pass_columns(INT32 Page, INT32 PriorityDraw, INT32 Transparent, const span_t *spans)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	INT32 xScroll = System16ScrollX[Page];
	INT32 band;

	for (band = 0; band < SCR_H / 8; band++) {
		INT32 RowScroll = TextRam[0xf80 / 2 + 0x40 / 2 * Page + band];
		INT32 y0 = band * 8, lo = 0, hi = SCR_W, c;
		if (spans) {
			INT32 y;
			lo = SCR_W; hi = 0;
			for (y = y0; y < y0 + 8; y++) {
				if (spans[y].lo < lo) lo = spans[y].lo;
				if (spans[y].hi > hi) hi = spans[y].hi;
			}
			if (lo >= hi)
				continue;
		}
		if (g_a16) {                           /* column c: screen columns 16c .. 16c + 15 */
			INT32 xE = System16RowScroll ? (TextRam[0xf80 / 2 + band * 2 + Page] & 0x1ff) : xScroll;
			for (c = 0; c < SCR_W / 16; c++) {
				INT32 xa = 16 * c, xb = 16 * c + 15;
				if (xa < lo) xa = lo;
				if (xb > hi - 1) xb = hi - 1;
				if (xa > xb)
					continue;
				cell_draw(y0, xa, xb, xE, TextRam[0xf30 / 2 + c * 2 + Page] & 0xff, pages_16a(Page),
				          PriorityDraw, Transparent);
			}
			continue;
		}
		if (RowScroll & 0x8000) {
			cell_draw(y0, lo, hi - 1, System16ScrollX[Page + 2], System16ScrollY[Page + 2],
			          (UINT32)System16Page[Page + 2], PriorityDraw, Transparent);
			continue;
		}
		for (c = 0; c <= (SCR_W + 8) / 16; c++) {
			INT32 xa = 16 * c - 9, xb = 16 * c + 6;
			if (xa < lo) xa = lo;
			if (xb > hi - 1) xb = hi - 1;
			if (xa > xb)
				continue;
			cell_draw(y0, xa, xb, (xScroll & 0x8000) ? RowScroll : xScroll,
			          TextRam[0xf16 / 2 + 0x40 / 2 * Page + c], (UINT32)System16Page[Page],
			          PriorityDraw, Transparent);
		}
	}
}

/* one pass of a layer; with "spans", only the columns they give on each line */
static void layer_pass(INT32 Page, INT32 PriorityDraw, INT32 Transparent, const span_t *spans)
{
	const layer_t *L = &g_layer[Page];
	UINT32 mask = Transparent ? (TF_PRI | TF_ANY) : 0u;
	UINT32 want = Transparent ? ((PriorityDraw ? TF_PRI : 0u) | TF_ANY) : 0u;
	INT32 i;

	if (L->columns) {
		layer_pass_columns(Page, PriorityDraw, Transparent, spans);
		return;
	}
	for (i = 0; i < L->nseg; i++) {
		const seg_t *sg = &L->seg[i];
		INT32 k0 = 0, k1 = (SCR_W - 1 + (INT32)sg->sub) >> 3;
		if (Transparent && sg->row->count[PriorityDraw] == 0)
			continue;
		if (spans) {
			INT32 lo = SCR_W, hi = 0, y;
			for (y = sg->y0; y < sg->y0 + sg->n; y++) {
				if (spans[y].lo < lo) lo = spans[y].lo;
				if (spans[y].hi > hi) hi = spans[y].hi;
			}
			if (lo >= hi)
				continue;
			k0 = (lo + (INT32)sg->sub) >> 3;
			k1 = (hi - 1 + (INT32)sg->sub) >> 3;
		}
		seg_draw(sg, k0, k1, want, mask, Transparent);
	}
}

/* FB Alpha System16BRenderTextLayer (System16BAltRenderTextLayer with the other layout),
   visible tiles only: columns 24..63 (x = 8 * mx - 192), rows 0..27 */
static void text_pass(INT32 PriorityDraw)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	UINT32 bank = (UINT32)System16TileBanks[0] * 0x1000u;
	INT32 mx, my;

	for (my = 0; my < SCR_H / 8; my++) {
		UINT16 *d = pTransDraw + my * 8 * SCR_W;
		for (mx = 24; mx < 64; mx++, d += 8) {
			UINT32 w = TextRam[my * 64 + mx], code, base, f;
			if ((INT32)((w >> (g_a16 ? 11 : 15)) & 1u) != PriorityDraw)
				continue;
			if (g_a16) {                       /* System16ARenderTextLayer: no bank */
				code = w & 0xff;
				base = (((w >> 8) & 7u) << 3) | (UINT32)System16TilemapColorOffset;
			} else if (g_alt) {
				code = ((w & 0xff) + bank) & (System16NumTiles - 1u);
				base = (((w >> 8) & 7u) << 3) | (UINT32)System16TilemapColorOffset;
			} else {
				code = ((w & 0x1ff) + bank) & (System16NumTiles - 1u);
				base = (((w >> 9) & 7u) << 3) | (UINT32)System16TilemapColorOffset;
			}
			f = g_tflags[code];
			if (!(f & TF_ANY))
				continue;
			if (f & TF_FULL)
				tile_opaque(d, code, base, 0, 8);
			else
				tile_masked(d, code, base, 0, 8);
		}
	}
}

/* ------------------------------------------------------------------------------------------
 * sprites: FB Alpha 2012 System16BRenderSpriteLayer and System16DrawPixel, same steps
 * ------------------------------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void draw_pixel(INT32 x, INT32 pix, INT32 colour, UINT16 *pPixel)
{
	if ((UINT32)x <= 319u && pix != 0 && pix != 15) {
		if (colour == (0x3f << 4)) {
			pPixel[x] &= (System16PaletteEntries - 1);
			pPixel[x] += ((((System16PaletteRam[pPixel[x] + 1] << 8) | System16PaletteRam[pPixel[x] + 0]) & 0x8000) ? (System16PaletteEntries * 2) : System16PaletteEntries);
		} else {
			pPixel[x] = (pix | colour | 0x400) & (System16PaletteEntries - 1);
		}
	}
}

/* one pixel of a group: the zoom accumulator decides whether it takes a screen column */
#define S16_PIX(sh) \
	pix = (pixels >> (sh)) & 0xf; xacc = (xacc & 0x3f) + hzoom; \
	if (xacc < 0x40) { draw_pixel(x + xo, pix, color, pPixel); x++; }
/* the same for a transparent pixel: only the column count moves */
#define S16_SKIP \
	xacc = (xacc & 0x3f) + hzoom; if (xacc < 0x40) x++;

/* one line of a sprite: groups of 4 pixels until a group ends on pen 15 or the line wrapped
   around the 512 columns; data[7] keeps the address of the last group, as on the board.
   "span", when given, is widened to the columns the line went through. */
static void sprite_row(UINT16 *pPixel, const UINT16 *spritedata, UINT16 *data, UINT16 addr, INT32 xpos,
                       INT32 flip, INT32 hzoom, INT32 color, span_t *span)
{
	INT32 x, pix, xacc = 4 * hzoom, xo = System16SpriteXOffset;

	if (!flip) {
		data[7] = addr - 1;
		for (x = xpos; ((xpos - x) & 0x1ff) != 1; ) {
			UINT16 pixels = BURN_ENDIAN_SWAP_INT16(spritedata[++data[7]]);
			if (pixels == 0) { S16_SKIP S16_SKIP S16_SKIP S16_SKIP continue; }
			S16_PIX(12) S16_PIX(8) S16_PIX(4) S16_PIX(0)
			if (pix == 15) break;
		}
	} else {
		data[7] = addr + 1;
		for (x = xpos; ((xpos - x) & 0x1ff) != 1; ) {
			UINT16 pixels = BURN_ENDIAN_SWAP_INT16(spritedata[--data[7]]);
			if (pixels == 0) { S16_SKIP S16_SKIP S16_SKIP S16_SKIP continue; }
			S16_PIX(0) S16_PIX(4) S16_PIX(8) S16_PIX(12)
			if (pix == 15) break;
		}
	}
	if (span) {
		INT32 a = xpos + xo, b = x + xo;
		if (a < 0) a = 0;
		if (b > SCR_W) b = SCR_W;
		if (a < b) {
			if (a < span->lo) span->lo = (INT16)a;
			if (b > span->hi) span->hi = (INT16)b;
		}
	}
}

static void System16BRenderSpriteLayer(INT32 Priority, span_t *spans)
{
	UINT8 numbanks;
	const UINT16 *spritebase;
	UINT16 *data;

	spritebase = (const UINT16 *)System16Sprites;
	numbanks = System16SpriteRomSize / 0x20000;

	for (data = (UINT16*)System16SpriteRam; data < (UINT16*)System16SpriteRam + System16SpriteRamSize / 2; data += 8) {
		if (BURN_ENDIAN_SWAP_INT16(data[2]) & 0x8000) break;
		INT32 sprpri  = 1 << ((BURN_ENDIAN_SWAP_INT16(data[4]) >> 6) & 0x3);

		if (sprpri != Priority) continue;

		INT32 bottom  = BURN_ENDIAN_SWAP_INT16(data[0]) >> 8;
		INT32 top     = BURN_ENDIAN_SWAP_INT16(data[0]) & 0xff;
		INT32 xpos    = (BURN_ENDIAN_SWAP_INT16(data[1]) & 0x1ff) - 0xb8;
		INT32 hide    = BURN_ENDIAN_SWAP_INT16(data[2]) & 0x4000;
		INT32 flip    = BURN_ENDIAN_SWAP_INT16(data[2]) & 0x100;
		INT32 pitch   = (INT8)(BURN_ENDIAN_SWAP_INT16(data[2]) & 0xff);
		UINT16 addr = BURN_ENDIAN_SWAP_INT16(data[3]);
		INT32 bank    = System16SpriteBanks[(BURN_ENDIAN_SWAP_INT16(data[4]) >> 8) & 0xf];
		INT32 color   = ((BURN_ENDIAN_SWAP_INT16(data[4]) & 0x3f) << 4);
		INT32 vzoom   = (BURN_ENDIAN_SWAP_INT16(data[5]) >> 5) & 0x1f;
		INT32 hzoom   = BURN_ENDIAN_SWAP_INT16(data[5]) & 0x1f;
		const UINT16 *spritedata;
		INT32 y;

		/* initialize the end address to the start address */
		data[7] = addr;

		/* if hidden, or top greater than/equal to bottom, or invalid bank, punt */
		if (hide || (top >= bottom) || bank == 255)
			continue;

		/* clamp to within the memory region size */
		if (numbanks)
			bank %= numbanks;
		spritedata = spritebase + 0x10000 * bank;

		/* reset the yzoom counter */
		data[5] &= 0x03ff;

		/* top to bottom, or bottom to top on a flipped screen */
		for (y = System16ScreenFlip ? bottom : top; System16ScreenFlip ? (y > top) : (y < bottom); y += System16ScreenFlip ? -1 : 1) {
			/* advance a row */
			addr += pitch;

			/* accumulate zoom factors; if we carry into the high bit, skip an extra row */
			data[5] += vzoom << 10;
			if (data[5] & 0x8000) {
				addr += pitch;
				data[5] &= ~0x8000;
			}

			/* skip drawing if not within the cliprect */
			if (y >= 0 && y <= 223)
				sprite_row(pTransDraw + (y * 320), spritedata, data, addr, xpos, flip, hzoom, color,
				           spans ? &spans[y] : NULL);
		}
	}
}

/* FB Alpha System16ARenderSpriteLayer, same steps: no zoom, the direction of a line taken from
   bit 15 of its address, banks of 0x8000 words */
static void sprite_row_16a(UINT16 *pPixel, const UINT16 *spritedata, UINT16 *data, UINT16 addr, INT32 xpos,
                           INT32 color, span_t *span)
{
	INT32 x, pix, xo = System16SpriteXOffset;

	if (!(addr & 0x8000)) {
		data[7] = addr - 1;
		for (x = xpos; ((xpos - x) & 0x1ff) != 1; ) {
			UINT16 pixels = BURN_ENDIAN_SWAP_INT16(spritedata[++data[7] & 0x7fff]);
			if (pixels == 0) { x += 4; continue; }
			pix = (pixels >> 12) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >>  8) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >>  4) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >>  0) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			if (pix == 15) break;
		}
	} else {
		data[7] = addr + 1;
		for (x = xpos; ((xpos - x) & 0x1ff) != 1; ) {
			UINT16 pixels = BURN_ENDIAN_SWAP_INT16(spritedata[--data[7] & 0x7fff]);
			if (pixels == 0) { x += 4; continue; }
			pix = (pixels >>  0) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >>  4) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >>  8) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			pix = (pixels >> 12) & 0xf; draw_pixel(x + xo, pix, color, pPixel); x++;
			if (pix == 15) break;
		}
	}
	if (span) {
		INT32 a = xpos + xo, b = x + xo;
		if (a < 0) a = 0;
		if (b > SCR_W) b = SCR_W;
		if (a < b) {
			if (a < span->lo) span->lo = (INT16)a;
			if (b > span->hi) span->hi = (INT16)b;
		}
	}
}

static void System16ARenderSpriteLayer(INT32 Priority, span_t *spans)
{
	UINT8 numbanks = System16SpriteRomSize / 0x10000;
	const UINT16 *spritebase = (const UINT16 *)System16Sprites;
	UINT16 *data;

	for (data = (UINT16*)System16SpriteRam; data < (UINT16*)System16SpriteRam + System16SpriteRamSize / 2; data += 8) {
		if ((BURN_ENDIAN_SWAP_INT16(data[0]) >> 8) > 0xf0) break;
		INT32 sprpri  = 1 << ((BURN_ENDIAN_SWAP_INT16(data[4]) >> 0) & 0x3);

		if (sprpri != Priority) continue;

		INT32 bottom  = (BURN_ENDIAN_SWAP_INT16(data[0]) >> 8) + 1;
		INT32 top     = (BURN_ENDIAN_SWAP_INT16(data[0]) & 0xff) + 1;
		INT32 xpos    = (BURN_ENDIAN_SWAP_INT16(data[1]) & 0x1ff) - 0xbd;
		INT32 pitch   = (INT16)BURN_ENDIAN_SWAP_INT16(data[2]);
		UINT16 addr = BURN_ENDIAN_SWAP_INT16(data[3]);
		INT32 color   = ((BURN_ENDIAN_SWAP_INT16(data[4]) >> 8) & 0x3f) << 4;
		INT32 bank    = System16SpriteBanks[(BURN_ENDIAN_SWAP_INT16(data[4]) >> 4) & 0x7];
		const UINT16 *spritedata;
		INT32 y;

		/* initialize the end address to the start address */
		data[7] = addr;

		/* if hidden, or top greater than/equal to bottom, or invalid bank, punt */
		if ((top >= bottom) || bank == 255)
			continue;

		/* clamp to within the memory region size */
		if (numbanks)
			bank %= numbanks;
		spritedata = spritebase + 0x8000 * bank;

		if (!System16ScreenFlip) {
			for (y = top; y < bottom; y++) {
				addr += pitch;
				if (y >= 0 && y <= 223)
					sprite_row_16a(pTransDraw + (y * 320), spritedata, data, addr, xpos, color, spans ? &spans[y] : NULL);
			}
		} else {
			for (y = bottom - 3; y > top - 3; y--) {
				addr += pitch;
				if (y >= 0 && y <= 223)
					sprite_row_16a(pTransDraw + (y * 320), spritedata, data, addr, xpos, color, spans ? &spans[y] : NULL);
			}
		}
	}
}

static void sprite_pass(INT32 Priority, span_t *spans)
{
	if (g_a16) System16ARenderSpriteLayer(Priority, spans);
	else System16BRenderSpriteLayer(Priority, spans);
}

/* ------------------------------------------------------------------------------------------
 * palette: System16CalcPalette, for the changed entries only
 * ------------------------------------------------------------------------------------------ */
static UINT16 g_pal_seen[0x800];
static INT32 g_pal_valid;

static void palette_update(void)
{
	UINT32 *pal = zzs_palette_rw();
	const UINT16 *ram = (const UINT16 *)System16PaletteRam;
	INT32 n = System16PaletteEntries, i;

	if (n > 0x800) n = 0x800;
	for (i = 0; i < n; i++) {
		INT32 c = ram[i], r, g, b;
		if (g_pal_valid && g_pal_seen[i] == (UINT16)c)
			continue;
		g_pal_seen[i] = (UINT16)c;
		r = (c & 0x00f) << 1;
		g = (c & 0x0f0) >> 2;
		b = (c & 0xf00) >> 7;
		if (c & 0x1000) r |= 1;
		if (c & 0x2000) g |= 2;
		if (c & 0x8000) g |= 1;
		if (c & 0x4000) b |= 1;
		r = (r << 3) | (r >> 2);
		g = (g << 2) | (g >> 4);
		b = (b << 3) | (b >> 2);
		pal[i] = BurnHighCol(r, g, b, 0);
		r = r * 160 / 256;
		g = g * 160 / 256;
		b = b * 160 / 256;
		pal[i + System16PaletteEntries] = BurnHighCol(r, g, b, 0);
		pal[i + System16PaletteEntries * 2] = BurnHighCol(r, g, b, 0);
	}
	g_pal_valid = 1;
}

/* ------------------------------------------------------------------------------------------ */
static zzc_u64 g_t_part[4];                    /* tiles, sprites, text, palette: PMU cycles */
static UINT32 g_t_n, g_t_max;
static UINT32 g_cols[2];                       /* pictures with column scroll: foreground, background */
static UINT32 g_vdp_pics;                      /* System 18 pictures with the VDP layer */

/* a new game: the arena the tables were in is gone */
extern "C" void zzs_s16b_video_reset(void)
{
	INT32 i;
	g_masks = NULL; g_tflags = NULL; g_tiles16 = NULL;
	g_prep_tiles = 0;
	g_prep_valid = 0;
	g_pal_valid = 0;
	g_vdp_pics = 0;
	for (i = 0; i < 4; i++) g_t_part[i] = 0;
	g_t_n = g_t_max = 0;
	g_cols[0] = g_cols[1] = 0;
}

/* the tile graphics or the palette table were changed from outside */
extern "C" void zzs_s16b_video_stale(void)
{
	g_prep_valid = 0;
	g_pal_valid = 0;
}

static void publish_times(const zzc_u32 *pt)
{
	zzc_u32 total = pt[0] + pt[1] + pt[2] + pt[3];
	INT32 i;

	for (i = 0; i < 4; i++) g_t_part[i] += (zzc_u64)pt[i];
	g_t_n++;
	if (total > g_t_max) {
		g_t_max = total;
		ZZC_SH(ZZC_SH_S16_T_MAX) = total / ZZC_PMU_PER_US;
		ZZC_SH(ZZC_SH_S16_T_MAX_AT) = g_t_n;
	}
	if (g_t_n & 15u) return;
	for (i = 0; i < 4; i++)
		ZZC_SH(ZZC_SH_S16_T_TILES + i) = (zzc_u32)(g_t_part[i] / g_t_n / ZZC_PMU_PER_US);
}

/* the passes of System16BRender / System16ARender, in their order */
/* ------------------------------------------------------------------------------------------
 * System 18: the layer of the Genesis VDP (System18DrawVDP of sys16_gfx.cpp)
 * ------------------------------------------------------------------------------------------ */
static INT32 g_vdp_at = -1;                    /* place of the VDP layer in the passes, -1 none */

static void vdp_draw(void)
{
	INT32 x, y;
	for (y = 0; y < SCR_H; y++) {
		const UINT16 *src = pTempDraw + y * SCR_W;
		UINT16 *dst = pTransDraw + y * SCR_W;
		for (x = 0; x < SCR_W; x++)
			if (src[x] != 0xffff) dst[x] = src[x];
	}
}

/* "at" is the place of a VDP draw in System18Render: 2 * layer + (1 after the sprite pass) */
static inline void vdp_at(INT32 at)
{
	if (g_vdp_at == at) vdp_draw();
}

static void compose(void)
{
	zzc_u32 t0, t1, pt[4] = { 0, 0, 0, 0 };
	span_t *sp = (g_vdp_at >= 0) ? NULL : g_span;
	INT32 i;

	t0 = zzc_pmu_cycles(); palette_update();
	t1 = zzc_pmu_cycles(); pt[3] += t1 - t0;
	for (i = 0; i < SCR_H; i++) { g_span[i].lo = SCR_W; g_span[i].hi = 0; }
	layer_setup(1);
	layer_setup(0);
	for (i = 0; i < 2; i++)
		if (g_layer[i].columns) ZZC_SH(ZZC_SH_S16_COLS_FG + i) = ++g_cols[i];
	layer_pass(1, 0, 0, NULL);
	vdp_at(0);
	t0 = zzc_pmu_cycles(); pt[0] += t0 - t1;
	sprite_pass(1, sp);
	vdp_at(1);
	t1 = zzc_pmu_cycles(); pt[1] += t1 - t0;
	layer_pass(1, 0, 1, sp);
	vdp_at(2);
	t0 = zzc_pmu_cycles(); pt[0] += t0 - t1;
	sprite_pass(2, sp);
	vdp_at(3);
	t1 = zzc_pmu_cycles(); pt[1] += t1 - t0;
	layer_pass(1, 1, 1, sp);
	layer_pass(0, 0, 1, NULL);
	vdp_at(4);
	t0 = zzc_pmu_cycles(); pt[0] += t0 - t1;
	sprite_pass(4, NULL);
	vdp_at(5);
	t1 = zzc_pmu_cycles(); pt[1] += t1 - t0;
	layer_pass(0, 1, 1, NULL);
	t0 = zzc_pmu_cycles(); pt[0] += t0 - t1;
	text_pass(0);
	vdp_at(6);
	t1 = zzc_pmu_cycles(); pt[2] += t1 - t0;
	sprite_pass(8, NULL);
	vdp_at(7);
	t0 = zzc_pmu_cycles(); pt[1] += t0 - t1;
	text_pass(1);
	t1 = zzc_pmu_cycles(); pt[2] += t1 - t0;
	publish_times(pt);
}

/* the System16BRender of FB Alpha, same passes in the same order */
extern "C" void zzs_s16b_render(void)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	INT32 i;

	g_vdp_at = -1;
	g_a16 = 0; g_pri_shift = 15; g_xoff = 192;
	g_alt = System16BTileAlt ? 1 : 0;
	if ((g_alt || !System16IgnoreVideoEnable) && !System16VideoEnable) {
		BurnTransferClear();
		return;
	}
	if (zzs_s16b_video_prepare() != 0) {       /* no room for the tables: the FB Alpha picture */
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		if (g_alt) System16BAltRender(); else System16BRender();
		return;
	}
	for (g_bank_shift = 0; (1 << g_bank_shift) < System16TileBankSize; g_bank_shift++) { }

	/* System16BUpdateTileValues: pages and scrolls from the text RAM */
	for (i = 0; i < 4; i++) {
		System16OldPage[i] = System16Page[i];
		System16Page[i] = TextRam[(0xe80 >> 1) + i];
		System16ScrollX[i] = TextRam[(0xe98 >> 1) + i];
		System16ScrollY[i] = TextRam[(0xe90 >> 1) + i];
	}
	compose();
}

/* the System16ARender of FB Alpha, same passes in the same order */
extern "C" void zzs_s16a_render(void)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	INT32 i;

	g_vdp_at = -1;
	g_a16 = 1; g_pri_shift = 12; g_xoff = 200; g_alt = 0;
	if (!System16VideoEnable) {
		BurnTransferClear();
		return;
	}
	if (zzs_s16b_video_prepare() != 0) {       /* no room for the tables: the FB Alpha picture */
		System16RecalcBgTileMap = System16RecalcFgTileMap = 1;
		System16ARender();
		return;
	}

	/* System16AUpdateTileValues: pages and scrolls from the text RAM */
	for (i = 0; i < 2; i++) {
		System16OldPage[i] = System16Page[i];
		System16Page[i] = System16ScreenFlip ? TextRam[0xe8e / 2 - i] : TextRam[0xe9e / 2 - i];
		System16ScrollX[i] = TextRam[0xff8 / 2 + i] & 0x1ff;
		System16ScrollY[i] = TextRam[0xf24 / 2 + i] & 0x0ff;
	}
	compose();
}

/* the System18Render of FB Alpha: the 16B passes with the VDP layer between them */
extern "C" void zzs_s18_render(void)
{
	const UINT16 *TextRam = (const UINT16 *)System16TextRam;
	UINT32 *pal = zzs_palette_rw();
	INT32 i, layer;

	g_a16 = 0; g_pri_shift = 15; g_xoff = 192; g_alt = 0;
	if (!System16VideoEnable) {
		BurnTransferClear();
		return;
	}
	if (zzs_s16b_video_prepare() != 0) {       /* no room for the tables: the FB Alpha picture */
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		System18Render();
		return;
	}
	for (g_bank_shift = 0; (1 << g_bank_shift) < System16TileBankSize; g_bank_shift++) { }
	for (i = 0; i < 4; i++) {
		System16OldPage[i] = System16Page[i];
		System16Page[i] = TextRam[(0xe80 >> 1) + i];
		System16ScrollX[i] = TextRam[(0xe98 >> 1) + i];
		System16ScrollY[i] = TextRam[(0xe90 >> 1) + i];
	}
	g_vdp_at = -1;
	if (System18VdpEnable) {
		layer = (System18VdpMixing >> 1) & 3;
		g_vdp_at = 2 * layer + ((System18VdpMixing & 1) ? 1 : 0);
		UpdateSystem18VDP();
		ZZC_SH(ZZC_SH_S18_VDP_PICS) = ++g_vdp_pics;
	}
	ZZC_SH(ZZC_SH_S18_VDP) = (System18VdpEnable ? 0x100u : 0u) | ((UINT32)System18VdpMixing & 0xFFu);
	compose();
	for (i = 0; i < 0x40; i++)                 /* the VDP colours (GenesisPaletteBase 0x1800) */
		pal[System16PaletteEntries * 3 + i] = System16Palette[System16PaletteEntries * 3 + i];
	g_vdp_at = -1;
}
