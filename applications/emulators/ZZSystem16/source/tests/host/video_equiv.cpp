/*
 * video_equiv.cpp - host test: the System 16B, 16A and 18 renderers of zzs_s16b_video.cpp against
 * the FB Alpha 2012 System16BRender, System16ARender and System18Render, on random video states
 * (tile, text, sprite and palette RAM, tile graphics, tile banks, scroll modes, screen flip; on
 * the System 18 also the VDP: registers, VRAM, CRAM, VSRAM, layer on or off and its mixing
 * register). Both must give the same INDEX16 picture, the same palette and leave the sprite RAM
 * in the same state.
 */
#include "burnint.h"
#include "sys16.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

extern UINT16 *pTransDraw;
extern "C" void zzs_set_draw(UINT16 *dst);
extern "C" UINT32 *zzs_palette_rw(void);
extern "C" void zzs_s16b_video_stale(void);
extern "C" void zzs_s16b_render(void);
extern "C" void zzs_s16a_render(void);
extern "C" void zzs_s18_render(void);

static UINT32 g_rng;
static UINT32 rnd(void)
{
	g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5;
	return g_rng;
}

static void fill(UINT8 *p, UINT32 n)
{
	UINT32 i;
	for (i = 0; i < n; i++) p[i] = (UINT8)rnd();
}

#define W 320
#define H 224
static UINT16 g_a[W * H], g_b[W * H];
static UINT32 g_pal_a[0x1840];
static UINT8 g_spr_before[0x1000], g_spr_a[0x1000];

/* text RAM scroll words: plain scrolls, row scroll, column scroll and alternate pages in turn */
static void scroll_mode(INT32 it)
{
	UINT16 *t = (UINT16 *)System16TextRam;
	INT32 mode = it % 6, i;
	for (i = 0; i < 4; i++) {
		if (mode == 0) { t[0xe98 / 2 + i] &= 0x7fff; t[0xe90 / 2 + i] &= 0x7fff; }
		if (mode == 1) { t[0xe98 / 2 + i] |= 0x8000; t[0xe90 / 2 + i] &= 0x7fff; }
		if (mode == 2) { t[0xe90 / 2 + i] |= 0x8000; }
	}
	if (mode <= 2)          /* no alternate page on these */
		for (i = 0; i < 0x40; i++) t[0xf80 / 2 + i] &= 0x7fff;
	if (mode == 5)          /* alternate pages on some bands, at the same scroll as the others */
		for (i = 0; i < 2; i++) {
			t[0xe98 / 2 + i] &= 0x7fff; t[0xe90 / 2 + i] &= 0x7fff;
			t[0xe98 / 2 + i + 2] = t[0xe98 / 2 + i];
			t[0xe90 / 2 + i + 2] = t[0xe90 / 2 + i];
		}
	/* scrolls on a tile boundary: no tile cut by the screen edges, one tile row per band */
	if (it % 7 == 3)
		for (i = 0; i < 4; i++) t[0xe90 / 2 + i] &= 0xfff8;
	if (it % 7 == 5) {
		for (i = 0; i < 4; i++) t[0xe98 / 2 + i] &= 0xfff8;
		for (i = 0; i < 0x40; i++) t[0xf80 / 2 + i] &= 0xfff8;
	}
}

/* tile rows of one priority, as game screens have them, among the random ones; "pri" is the
   priority bit of a tile map entry (0x8000 on the 16B, 0x1000 on the 16A) */
static void tile_rows(UINT16 pri)
{
	UINT16 *v = (UINT16 *)System16TileRam;
	UINT32 r, i;
	for (r = 0; r < 16u * 32u; r++) {
		UINT32 kind = rnd() & 7;
		if (kind > 1) continue;
		for (i = 0; i < 64; i++) {
			if (kind) v[r * 64u + i] |= pri;
			else v[r * 64u + i] &= (UINT16)~pri;
		}
	}
}

/* a random sprite list of n entries, ended by the end bit */
static void sprites(INT32 n)
{
	UINT16 *d = (UINT16 *)System16SpriteRam;
	INT32 i, max = (INT32)(System16SpriteRamSize / 16);
	fill(System16SpriteRam, System16SpriteRamSize);
	if (n > max) n = max;
	for (i = 0; i < n; i++) {
		INT32 top = (INT32)(rnd() % 240), h = 1 + (INT32)(rnd() % 64);
		d[i * 8 + 0] = (UINT16)(((top + h) & 0xff) << 8 | top);
		d[i * 8 + 2] &= (UINT16)~0x8000;
		if (rnd() & 3) d[i * 8 + 2] &= (UINT16)~0x4000;
		d[i * 8 + 4] &= (UINT16)~0x0f00;
		d[i * 8 + 4] |= (UINT16)((rnd() % (System16SpriteRomSize / 0x20000 ? System16SpriteRomSize / 0x20000 : 1)) << 8);
	}
	if (n < max) d[n * 8 + 2] |= 0x8000;
}

/* tile graphics, 3 bits per pixel, with transparent and opaque lines */
static void tiles(void)
{
	UINT32 t, r, x, n = System16NumTiles;
	for (t = 0; t < n; t++) {
		UINT32 kind = rnd() & 7;
		for (r = 0; r < 8; r++) {
			UINT8 *p = System16Tiles + t * 64 + r * 8;
			for (x = 0; x < 8; x++) {
				UINT32 v = rnd() & 7;
				if (kind == 0) v = 0;                         /* empty tile */
				else if (kind == 1) v = 1 + (v % 7);           /* opaque tile */
				else if (kind == 2 && (r & 1)) v = 0;          /* empty lines */
				p[x] = (UINT8)v;
			}
		}
	}
}

extern "C" int zzs_video_equiv_test(UINT32 seed, INT32 iters)
{
	INT32 it, fails = 0;
	UINT32 i;
	clock_t t_new = 0, t_ref = 0, c;
	UINT32 *pal = zzs_palette_rw();

	const INT32 keep_xoff = System16SpriteXOffset, keep_coloff = System16TilemapColorOffset;
	const INT32 keep_bank = System16TileBankSize;
	const bool keep_alt = System16BTileAlt;

	g_rng = seed ? seed : 1u;
	for (it = 0; it < iters; it++) {
		INT32 keep = (it % 3) == 2;       /* same tiles, a few palette words changed: palette deltas */
		if (!keep) {
			fill(System16TileRam, 0x10000);
			tile_rows(0x8000);
			fill(System16TextRam, 0x1000);
			fill(System16PaletteRam, System16PaletteEntries * 2);
			tiles();
			/* sprite data: random pens; a line ends on a group whose last pen is 15, as in the
			   game ROMs (the drawing loop of the hardware and of FB Alpha relies on it) */
			fill(System16Sprites, System16SpriteRomSize);
			for (i = 0; i < 8; i++) System16TileBanks[i] = (INT32)(rnd() & 7);
			zzs_s16b_video_stale();
		} else {
			for (i = 0; i < 40; i++)
				((UINT16 *)System16PaletteRam)[rnd() % (UINT32)System16PaletteEntries] = (UINT16)rnd();
			for (i = 0; i < 2000; i++)
				((UINT16 *)System16TileRam)[rnd() % 0x8000u] = (UINT16)rnd();
		}
		scroll_mode(it);
		sprites((INT32)(rnd() % 128));
		System16ScreenFlip = (it & 8) ? 1 : 0;
		System16VideoEnable = 1;
		/* board options some games set: sprite offset, colour offset of the tiles, small banks */
		System16SpriteXOffset = (it % 4 == 1) ? (INT32)(rnd() % 41u) - 20 : 0;
		System16TilemapColorOffset = (it % 5 == 2) ? 0x1c00 : 0;
		System16TileBankSize = (it % 4 == 3) ? 0x400 : 0x1000;
		System16BTileAlt = (it % 3 == 1);         /* the other attribute layout (Time Scanner) */
		memcpy(g_spr_before, System16SpriteRam, System16SpriteRamSize);
		for (i = 0; i < W * H; i++) g_a[i] = g_b[i] = (UINT16)rnd();

		zzs_set_draw(g_a);
		c = clock(); zzs_s16b_render(); t_new += clock() - c;
		memcpy(g_pal_a, pal, sizeof(g_pal_a));
		memcpy(g_spr_a, System16SpriteRam, System16SpriteRamSize);

		memcpy(System16SpriteRam, g_spr_before, System16SpriteRamSize);
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		zzs_set_draw(g_b);
		c = clock(); if (System16BTileAlt) System16BAltRender(); else System16BRender(); t_ref += clock() - c;
		zzs_set_draw(NULL);

		for (i = 0; i < W * H; i++)
			if (g_a[i] != g_b[i]) break;
		if (i < W * H) {
			printf("video equiv: iteration %d, pixel (%u, %u): %03x, FB Alpha %03x\n", (int)it,
			       (unsigned)(i % W), (unsigned)(i / W), g_a[i], g_b[i]);
			fails++;
		}
		for (i = 0; i < 0x1800; i++)
			if (g_pal_a[i] != pal[i]) break;
		if (i < 0x1800) {
			printf("video equiv: iteration %d, palette %03x: %08x, FB Alpha %08x\n", (int)it, (unsigned)i,
			       (unsigned)g_pal_a[i], (unsigned)pal[i]);
			fails++;
		}
		if (memcmp(g_spr_a, System16SpriteRam, System16SpriteRamSize)) {
			printf("video equiv: iteration %d, sprite RAM differs after the render\n", (int)it);
			fails++;
		}
	}
	System16SpriteXOffset = keep_xoff;
	System16TilemapColorOffset = keep_coloff;
	System16TileBankSize = keep_bank;
	System16BTileAlt = keep_alt;
	printf("s16: video renderer vs FB Alpha: %d random states, %d differences\n", (int)iters, (int)fails);

	/* indicative cost of the tile and text layers alone (no sprite), in host time: the new
	   renderer, FB Alpha with its maps up to date, FB Alpha rebuilding its maps (any tile write) */
	{
		clock_t t_steady = 0;
		const INT32 n = 300, nref = 30;
		((UINT16 *)System16SpriteRam)[2] = 0x8000;
		scroll_mode(0);
		t_new = t_ref = 0;
		zzs_set_draw(g_a);
		c = clock(); for (it = 0; it < n; it++) zzs_s16b_render(); t_new = clock() - c;
		c = clock();
		for (it = 0; it < nref; it++) {
			System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
			System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
			System16BRender();
		}
		t_ref = clock() - c;
		c = clock(); for (it = 0; it < n; it++) System16BRender(); t_steady = clock() - c;
		zzs_set_draw(NULL);
		printf("s16: layers, host time per picture: new %.2f ms, FB Alpha %.2f ms (maps kept) / %.2f ms (maps rebuilt)\n",
		       (double)t_new * 1000.0 / CLOCKS_PER_SEC / n, (double)t_steady * 1000.0 / CLOCKS_PER_SEC / n,
		       (double)t_ref * 1000.0 / CLOCKS_PER_SEC / nref);
		/* the same with column scroll on both layers */
		scroll_mode(2);
		zzs_set_draw(g_a);
		c = clock(); for (it = 0; it < n; it++) zzs_s16b_render(); t_new = clock() - c;
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		System16BRender();
		c = clock(); for (it = 0; it < n; it++) System16BRender(); t_steady = clock() - c;
		zzs_set_draw(NULL);
		printf("s16: layers with column scroll, host time per picture: new %.2f ms, FB Alpha %.2f ms (maps kept)\n",
		       (double)t_new * 1000.0 / CLOCKS_PER_SEC / n, (double)t_steady * 1000.0 / CLOCKS_PER_SEC / n);
	}
	return fails;
}

/* ------------------------------------------------------------------------------------------
 * System 16A
 * ------------------------------------------------------------------------------------------ */

/* a random 16A sprite list of n entries, ended by an entry whose bottom line is above 0xf0 */
static void sprites_16a(INT32 n)
{
	UINT16 *d = (UINT16 *)System16SpriteRam;
	INT32 i, max = (INT32)(System16SpriteRamSize / 16);
	fill(System16SpriteRam, System16SpriteRamSize);
	if (n > max) n = max;
	for (i = 0; i < n; i++) {
		INT32 top = (INT32)(rnd() % 236), bottom = top + 1 + (INT32)(rnd() % 64);
		if (bottom > 0xf0) bottom = 0xf0;
		d[i * 8 + 0] = (UINT16)((bottom << 8) | top);
	}
	if (n < max) d[n * 8 + 0] = 0xff00;
}

/* scroll words of the 16A: row and column scroll as the board switches them, scrolls on a tile
   boundary now and then */
static void scroll_mode_16a(INT32 it)
{
	UINT16 *t = (UINT16 *)System16TextRam;
	INT32 i;
	System16ColScroll = (it & 1) ? 0x04 : 0;
	System16RowScroll = (it & 2) ? 0x02 : 0;
	if (it % 7 == 3)
		for (i = 0; i < 2; i++) t[0xf24 / 2 + i] &= 0xfff8;
	if (it % 7 == 5) {
		for (i = 0; i < 2; i++) t[0xff8 / 2 + i] &= 0xfff8;
		for (i = 0; i < 0x40; i++) t[0xf80 / 2 + i] &= 0xfff8;
	}
}

extern "C" int zzs_video_equiv_test_16a(UINT32 seed, INT32 iters)
{
	INT32 it, fails = 0, k;
	UINT32 i;
	clock_t t_new = 0, t_ref = 0, c;
	UINT32 *pal = zzs_palette_rw();
	const INT32 keep_xoff = System16SpriteXOffset, keep_coloff = System16TilemapColorOffset;
	const INT32 keep_opaque = System16CreateOpaqueTileMaps;
	INT32 keep_banks[8];

	for (k = 0; k < 8; k++) keep_banks[k] = System16SpriteBanks[k];
	g_rng = seed ? seed : 1u;
	System16CreateOpaqueTileMaps = 1;
	for (it = 0; it < iters; it++) {
		INT32 keep = (it % 3) == 2;
		if (!keep) {
			fill(System16TileRam, 0x10000);
			tile_rows(0x1000);
			fill(System16TextRam, 0x1000);
			fill(System16PaletteRam, System16PaletteEntries * 2);
			tiles();
			fill(System16Sprites, System16SpriteRomSize);
			for (k = 0; k < 8; k++) System16SpriteBanks[k] = (INT32)(rnd() & 7);
			zzs_s16b_video_stale();
		} else {
			for (i = 0; i < 40; i++)
				((UINT16 *)System16PaletteRam)[rnd() % (UINT32)System16PaletteEntries] = (UINT16)rnd();
			for (i = 0; i < 2000; i++)
				((UINT16 *)System16TileRam)[rnd() % 0x8000u] = (UINT16)rnd();
		}
		scroll_mode_16a(it);
		sprites_16a((INT32)(rnd() % 128));
		System16ScreenFlip = (it & 8) ? 1 : 0;
		System16VideoEnable = 1;
		System16SpriteXOffset = (it % 4 == 1) ? (INT32)(rnd() % 41u) - 20 : 0;
		System16TilemapColorOffset = (it % 5 == 2) ? 0x1c00 : 0;
		memcpy(g_spr_before, System16SpriteRam, System16SpriteRamSize);
		for (i = 0; i < W * H; i++) g_a[i] = g_b[i] = (UINT16)rnd();

		zzs_set_draw(g_a);
		c = clock(); zzs_s16a_render(); t_new += clock() - c;
		memcpy(g_pal_a, pal, sizeof(g_pal_a));
		memcpy(g_spr_a, System16SpriteRam, System16SpriteRamSize);

		memcpy(System16SpriteRam, g_spr_before, System16SpriteRamSize);
		System16RecalcBgTileMap = System16RecalcFgTileMap = 1;
		zzs_set_draw(g_b);
		c = clock(); System16ARender(); t_ref += clock() - c;
		zzs_set_draw(NULL);

		for (i = 0; i < W * H; i++)
			if (g_a[i] != g_b[i]) break;
		if (i < W * H) {
			printf("video equiv 16A: iteration %d, pixel (%u, %u): %03x, FB Alpha %03x\n", (int)it,
			       (unsigned)(i % W), (unsigned)(i / W), g_a[i], g_b[i]);
			fails++;
		}
		for (i = 0; i < 0x1800; i++)
			if (g_pal_a[i] != pal[i]) break;
		if (i < 0x1800) {
			printf("video equiv 16A: iteration %d, palette %03x: %08x, FB Alpha %08x\n", (int)it, (unsigned)i,
			       (unsigned)g_pal_a[i], (unsigned)pal[i]);
			fails++;
		}
		if (memcmp(g_spr_a, System16SpriteRam, System16SpriteRamSize)) {
			printf("video equiv 16A: iteration %d, sprite RAM differs after the render\n", (int)it);
			fails++;
		}
	}
	System16SpriteXOffset = keep_xoff;
	System16TilemapColorOffset = keep_coloff;
	System16CreateOpaqueTileMaps = keep_opaque;
	System16ColScroll = System16RowScroll = 0;
	System16ScreenFlip = 0;
	for (k = 0; k < 8; k++) System16SpriteBanks[k] = keep_banks[k];
	printf("s16: 16A video renderer vs FB Alpha: %d random states, %d differences (host time %.2f / %.2f ms per picture)\n",
	       (int)iters, (int)fails, (double)t_new * 1000.0 / CLOCKS_PER_SEC / iters,
	       (double)t_ref * 1000.0 / CLOCKS_PER_SEC / iters);
	return fails;
}

/* the protection flags of the driver the blob runs (0 for every catalog entry: the decrypted
   copies run the protected set's driver with them cleared) */
extern "C" int zzs_test_decrypt_flags(void)
{
	return (int)(BurnDrvGetHardwareCode() & (HARDWARE_SEGA_FD1089A_ENC | HARDWARE_SEGA_FD1089B_ENC |
	                                         HARDWARE_SEGA_FD1094_ENC | HARDWARE_SEGA_FD1094_ENC_CPU2 |
	                                         HARDWARE_SEGA_MC8123_ENC));
}

/* ------------------------------------------------------------------------------------------
 * System 18 (run while a System 18 driver is initialised: its RAM, pTempDraw and the VDP)
 * ------------------------------------------------------------------------------------------ */

/* the VDP through its ports: registers, then VRAM, CRAM and VSRAM filled at random */
static void vdp_random(INT32 it)
{
	static const UINT8 regs[][2] = {
		{ 0, 0x04 }, { 1, 0x44 }, { 2, 0x30 }, { 3, 0x3c }, { 4, 0x07 }, { 5, 0x6c }, { 13, 0x37 }, { 15, 0x02 }
	};
	UINT32 i;
	for (i = 0; i < sizeof(regs) / sizeof(regs[0]); i++)
		GenesisVDPWrite(2, (UINT16)(0x8000 | (regs[i][0] << 8) | regs[i][1]));
	GenesisVDPWrite(2, (UINT16)(0x8700 | (rnd() & 0x3f)));               /* background colour */
	GenesisVDPWrite(2, (UINT16)(0x8b00 | (rnd() & 0x07)));               /* scroll modes */
	GenesisVDPWrite(2, (UINT16)(0x8c00 | ((it & 1) ? 0x81 : 0x00)));     /* 40 or 32 columns */
	GenesisVDPWrite(2, (UINT16)(0x9000 | ((it % 3 == 0) ? 0x00 : (it % 3 == 1) ? 0x01 : 0x11)));
	GenesisVDPWrite(2, (UINT16)(0x9100 | (rnd() & 0x9f)));               /* window */
	GenesisVDPWrite(2, (UINT16)(0x9200 | (rnd() & 0x9f)));
	GenesisVDPWrite(2, 0x4000); GenesisVDPWrite(2, 0x0000);              /* VRAM from 0 */
	for (i = 0; i < 0x8000; i++) GenesisVDPWrite(0, (UINT16)rnd());
	GenesisVDPWrite(2, 0xc000); GenesisVDPWrite(2, 0x0000);              /* CRAM */
	for (i = 0; i < 0x40; i++) GenesisVDPWrite(0, (UINT16)rnd());
	GenesisVDPWrite(2, 0x4000); GenesisVDPWrite(2, 0x0010);              /* VSRAM */
	for (i = 0; i < 0x28; i++) GenesisVDPWrite(0, (UINT16)(rnd() & 0x3ff));
}

extern "C" int zzs_video_equiv_test_18(UINT32 seed, INT32 iters, INT32 *vdp_states)
{
	INT32 it, fails = 0, k, with_vdp = 0;
	UINT32 i;
	clock_t t_new = 0, t_ref = 0, c;
	UINT32 *pal = zzs_palette_rw();
	const INT32 keep_enable = System18VdpEnable, keep_mixing = System18VdpMixing;
	INT32 keep_banks[8];

	for (k = 0; k < 8; k++) keep_banks[k] = System16TileBanks[k];
	g_rng = seed ? seed : 1u;
	for (it = 0; it < iters; it++) {
		INT32 keep = (it % 3) == 2;
		if (!keep) {
			fill(System16TileRam, 0x10000);
			tile_rows(0x8000);
			fill(System16TextRam, 0x1000);
			fill(System16PaletteRam, System16PaletteEntries * 2);
			tiles();
			fill(System16Sprites, System16SpriteRomSize);
			for (i = 0; i < 8; i++) System16TileBanks[i] = (INT32)(rnd() & 7);
			zzs_s16b_video_stale();
			vdp_random(it);
		} else {
			for (i = 0; i < 40; i++)
				((UINT16 *)System16PaletteRam)[rnd() % (UINT32)System16PaletteEntries] = (UINT16)rnd();
			for (i = 0; i < 2000; i++)
				((UINT16 *)System16TileRam)[rnd() % 0x8000u] = (UINT16)rnd();
		}
		scroll_mode(it);
		sprites((INT32)(rnd() % 128));
		System16ScreenFlip = (it & 8) ? 1 : 0;
		System16VideoEnable = 1;
		System18VdpEnable = (it % 4 != 3);
		System18VdpMixing = (INT32)(rnd() & 0xff);
		if (System18VdpEnable) with_vdp++;
		memcpy(g_spr_before, System16SpriteRam, System16SpriteRamSize);
		for (i = 0; i < W * H; i++) g_a[i] = g_b[i] = (UINT16)rnd();

		zzs_set_draw(g_a);
		c = clock(); zzs_s18_render(); t_new += clock() - c;
		memcpy(g_pal_a, pal, sizeof(g_pal_a));
		memcpy(g_spr_a, System16SpriteRam, System16SpriteRamSize);

		memcpy(System16SpriteRam, g_spr_before, System16SpriteRamSize);
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		zzs_set_draw(g_b);
		c = clock(); System18Render(); t_ref += clock() - c;
		zzs_set_draw(NULL);

		for (i = 0; i < W * H; i++)
			if (g_a[i] != g_b[i]) break;
		if (i < W * H) {
			printf("video equiv 18: iteration %d (VDP %s, mixing %02x), pixel (%u, %u): %03x, FB Alpha %03x\n", (int)it,
			       System18VdpEnable ? "on" : "off", (unsigned)System18VdpMixing,
			       (unsigned)(i % W), (unsigned)(i / W), g_a[i], g_b[i]);
			fails++;
		}
		for (i = 0; i < 0x1840; i++)
			if (g_pal_a[i] != pal[i]) break;
		if (i < 0x1840) {
			printf("video equiv 18: iteration %d, palette %03x: %08x, FB Alpha %08x\n", (int)it, (unsigned)i,
			       (unsigned)g_pal_a[i], (unsigned)pal[i]);
			fails++;
		}
		if (memcmp(g_spr_a, System16SpriteRam, System16SpriteRamSize)) {
			printf("video equiv 18: iteration %d, sprite RAM differs after the render\n", (int)it);
			fails++;
		}
	}
	for (k = 0; k < 8; k++) System16TileBanks[k] = keep_banks[k];
	System18VdpEnable = keep_enable;
	System18VdpMixing = keep_mixing;
	*vdp_states = with_vdp;
	printf("s16: System 18 video renderer vs FB Alpha: %d random states (%d with the VDP layer), %d differences (host time %.2f / %.2f ms per picture)\n",
	       (int)iters, (int)with_vdp, (int)fails, (double)t_new * 1000.0 / CLOCKS_PER_SEC / iters,
	       (double)t_ref * 1000.0 / CLOCKS_PER_SEC / iters);
	return fails;
}
