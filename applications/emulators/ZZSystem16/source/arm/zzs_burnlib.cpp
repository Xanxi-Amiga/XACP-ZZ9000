/*
 * zzs_burnlib.cpp - the part of the FB Alpha "burn" library that the System 16 driver uses
 * (FB Alpha 2012 burn.cpp, load.cpp, burn_transfer / tiles_generic glue), written for the
 * Core1 blob:
 *
 *   - the driver table: the drivers this blob runs, selected by the catalog's engine name;
 *   - BurnDrvGet*: driver information, as FB Alpha returns it;
 *   - BurnLoadRom: ROM number i of the driver, taken from the ROM store (zzc_rom.c) where the
 *     catalog placed the file with that FB Alpha number, copied with the gap the driver asks;
 *   - the drawing target: pTransDraw is the INDEX16 frame of zzc_video.c, BurnTransferCopy keeps
 *     the driver's palette (BurnHighCol gives 0xFFRRGGBB);
 *   - the globals of the library (sound buffer, rate, CPU speed adjust, layers);
 *   - empty definitions for the chips and boards of the driver files that this blob does not run.
 *
 * Original ZZSystem16 code; the semantics follow the FB Alpha 2012 functions of the same names.
 * ASCII only.
 */
#include "burnint.h"
#include "zzc.h"

/* ------------------------------------------------------------------------------------------
 * library globals
 * ------------------------------------------------------------------------------------------ */
UINT8  *pBurnDraw = NULL;
INT32   nBurnPitch = ZZC_SRC_W * 2;
INT32   nBurnBpp = 2;
UINT8   nBurnLayer = 0xFF;
UINT8   nSpriteEnable = 0xFF;
UINT32  nCurrentFrame = 0;
INT32   nMaxPlayers = 2;
INT32   nBurnCPUSpeedAdjust = 0x0100;
INT32   nBurnSoundRate = ZZC_PCM_RATE;
INT32   nBurnSoundLen = 368;
INT16  *pBurnSoundOut = NULL;
INT32   nFMInterpolation = 0;               /* burn_ym2151: render at the output rate */
INT32   nBurnFPS = 6000;
UINT32  nBurnDrvActive = 0;
UINT8   Debug_GenericTilesInitted = 0;
UINT8   Debug_BurnTransferInitted = 0;

static UINT32 __cdecl zzs_high_col(INT32 r, INT32 g, INT32 b, INT32 i)
{
	(void)i;
	return 0xFF000000u | ((UINT32)(r & 0xFF) << 16) | ((UINT32)(g & 0xFF) << 8) | (UINT32)(b & 0xFF);
}
UINT32 (__cdecl *BurnHighCol)(INT32 r, INT32 g, INT32 b, INT32 i) = zzs_high_col;

static INT32 __cdecl zzs_bprintf(INT32 nStatus, TCHAR *szFormat, ...)
{
	(void)nStatus; (void)szFormat;
	return 0;
}
INT32 (__cdecl *bprintf)(INT32 nStatus, TCHAR *szFormat, ...) = zzs_bprintf;

/* ------------------------------------------------------------------------------------------
 * drivers
 * ------------------------------------------------------------------------------------------ */
#include "zzs_driver_table.h"
#define DRV_COUNT ((UINT32)(sizeof(g_drivers) / sizeof(g_drivers[0])))

/* The driver run: the table's entry, or for a decrypted copy (ZZC_Q_DECRYPTED) a copy of the
   protected set's driver with the decryption flags off, whose ROM list leaves out the ROM numbers
   the catalog entry does not list (the key). FB Alpha finds each kind of ROM by its place in the
   list (the program first, ..., the PROMs, then the key), so the list is closed up: in Moonwalker
   the key comes before the 8751 program, which FB Alpha would otherwise look for at the key's
   number. Where the left-out ROMs are the last ones, which is the case of every other decrypted
   set, the numbers are those of the driver. */
static struct BurnDriver g_copy;
static struct BurnDriver *g_drv;
static INT32 (*g_base_rom_info)(struct BurnRomInfo *, UINT32);
static UINT8 g_map[96];                  /* copy's ROM number -> driver's ROM number */
static UINT32 g_map_n;
static INT32 g_mapped;

static const zzc_rom_t *rom_by_index(INT32 i);

static INT32 copy_rom_info(struct BurnRomInfo *pri, UINT32 i)
{
	if (i >= g_map_n)
		return 1;
	return g_base_rom_info(pri, g_map[i]);
}

static void copy_map(void)
{
	struct BurnRomInfo ri;
	UINT32 i;
	g_map_n = 0;
	for (i = 0; i < 0x100u && g_map_n < sizeof(g_map); i++) {
		memset(&ri, 0, sizeof(ri));
		if (g_base_rom_info(&ri, i) != 0)
			break;
		if (ri.nLen && !rom_by_index((INT32)i))
			continue;
		g_map[g_map_n++] = (UINT8)i;
	}
}

static INT32 driver_index(INT32 i)
{
	if (!g_mapped)
		return i;
	return (i >= 0 && (UINT32)i < g_map_n) ? (INT32)g_map[i] : -1;
}

#define DECRYPT_FLAGS (HARDWARE_SEGA_FD1089A_ENC | HARDWARE_SEGA_FD1089B_ENC | HARDWARE_SEGA_FD1094_ENC | \
                       HARDWARE_SEGA_FD1094_ENC_CPU2 | HARDWARE_SEGA_MC8123_ENC)

extern "C" int zzs_driver_select(const char *name)
{
	UINT32 i;
	for (i = 0; i < DRV_COUNT; i++) {
		if (strcmp(g_drivers[i]->szShortName, name) == 0) {
			nBurnDrvActive = i;
			g_drv = g_drivers[i];
			g_mapped = 0;
			if (g_zzc_game && (g_zzc_game->quirks & ZZC_Q_DECRYPTED)) {
				g_copy = *g_drivers[i];
				g_copy.Hardware &= ~(UINT32)DECRYPT_FLAGS;
				g_base_rom_info = g_drivers[i]->GetRomInfo;
				g_copy.GetRomInfo = copy_rom_info;
				copy_map();
				g_mapped = 1;
				g_drv = &g_copy;
			}
			return 1;
		}
	}
	return 0;
}

#define DRV g_drv
extern "C" struct BurnDriver *zzs_driver(void) { return DRV; }

char *BurnDrvGetTextA(UINT32 i)
{
	switch (i) {
	case DRV_NAME: return DRV->szShortName;
	default:       return DRV->szFullNameA;
	}
}

INT32 BurnDrvGetRomInfo(struct BurnRomInfo *pri, UINT32 i) { return DRV->GetRomInfo(pri, i); }
INT32 BurnDrvGetRomName(char **pszName, UINT32 i, INT32 nAka) { return DRV->GetRomName(pszName, i, nAka); }
INT32 BurnDrvGetInputInfo(struct BurnInputInfo *pii, UINT32 i) { return DRV->GetInputInfo(pii, i); }
INT32 BurnDrvGetDIPInfo(struct BurnDIPInfo *pdi, UINT32 i) { return DRV->GetDIPInfo ? DRV->GetDIPInfo(pdi, i) : 1; }
UINT32 BurnDrvGetHardwareCode() { return DRV->Hardware; }
INT32 BurnDrvGetFlags() { return DRV->Flags; }
INT32 BurnDrvGetMaxPlayers() { return DRV->Players; }

INT32 BurnDrvGetVisibleSize(INT32 *pnWidth, INT32 *pnHeight)
{
	*pnWidth = DRV->nWidth;
	*pnHeight = DRV->nHeight;
	return 0;
}

INT32 BurnDrvGetFullSize(INT32 *pnWidth, INT32 *pnHeight)
{
	if (DRV->Flags & BDF_ORIENTATION_VERTICAL) {
		*pnWidth = DRV->nHeight;
		*pnHeight = DRV->nWidth;
	} else {
		*pnWidth = DRV->nWidth;
		*pnHeight = DRV->nHeight;
	}
	return 0;
}

INT32 BurnSetRefreshRate(double dRefreshRate)
{
	nBurnFPS = (INT32)(100.0 * dRefreshRate);
	return 0;
}

INT32 BurnByteswap(UINT8 *pm, INT32 nLen)
{
	INT32 i;
	nLen >>= 1;
	for (i = 0; i < nLen; i++, pm += 2) {
		UINT8 t = pm[0];
		pm[0] = pm[1];
		pm[1] = t;
	}
	return 0;
}

/* ------------------------------------------------------------------------------------------
 * ROM loading from the store
 * ------------------------------------------------------------------------------------------ */
static UINT32 g_load_errors, g_last_load_error;

extern "C" UINT32 zzs_load_errors(void) { return g_load_errors; }
extern "C" UINT32 zzs_last_load_error(void) { return g_last_load_error; }

static const zzc_rom_t *rom_by_index(INT32 i)
{
	const zzc_game_t *g = g_zzc_game;
	INT32 k;
	for (k = 0; k < g->nroms; k++)
		if ((INT32)g->roms[k].fba_index == i)
			return &g->roms[k];
	return NULL;
}

/* FB Alpha load.cpp: the file is copied to Dest + n * nGap for each of its bytes n (nGap 1 =
   contiguous). Returns 0 on success. */
INT32 BurnLoadRom(UINT8 *Dest, INT32 i, INT32 nGap)
{
	const zzc_rom_t *r = rom_by_index(driver_index(i));
	const UINT8 *src;
	UINT32 n;

	if (!r) {
		g_load_errors++;
		g_last_load_error = (UINT32)i;
		return 1;
	}
	src = g_zzc_store + r->base;
	if (nGap <= 1) {
		memcpy(Dest, src, r->size);
	} else {
		for (n = 0; n < r->size; n++)
			Dest[n * (UINT32)nGap] = src[n];
	}
	return 0;
}

/* ------------------------------------------------------------------------------------------
 * drawing target
 * ------------------------------------------------------------------------------------------ */
UINT16 *pTransDraw = NULL;
INT32 nTransWidth = ZZC_SRC_W, nTransHeight = ZZC_SRC_H;
static UINT16 g_idle_draw[ZZC_SRC_W * ZZC_SRC_H];
static UINT32 g_pal[ZZC_PAL_ENTRIES];

extern "C" void zzs_set_draw(UINT16 *dst) { pTransDraw = dst ? dst : g_idle_draw; }
extern "C" const UINT32 *zzs_palette(void) { return g_pal; }
extern "C" UINT32 *zzs_palette_rw(void) { return g_pal; }

INT32 BurnTransferInit()
{
	INT32 w, h;
	BurnDrvGetFullSize(&w, &h);                /* unrotated: zzc_video.c turns a vertical game */
	nTransWidth = w;
	nTransHeight = h;
	if (w != ZZC_SRC_W || h != ZZC_SRC_H)
		return 1;
	if (!pTransDraw)
		pTransDraw = g_idle_draw;
	Debug_BurnTransferInitted = 1;
	return 0;
}

void BurnTransferExit()
{
	Debug_BurnTransferInitted = 0;
}

void BurnTransferClear()
{
	memset(pTransDraw, 0, ZZC_SRC_W * ZZC_SRC_H * sizeof(UINT16));
}

/* The picture stays INDEX16 in pTransDraw; the palette the driver computed is kept for the
   conversion (zzc_video.c). */
INT32 zzs_palette_extra;                        /* entries after the driver's: the System 18 VDP colours */
INT32 BurnTransferCopy(UINT32 *pPalette)
{
	UINT32 n = DRV->nPaletteEntries + (UINT32)zzs_palette_extra, i;
	if (n > ZZC_PAL_ENTRIES) n = ZZC_PAL_ENTRIES;
	for (i = 0; i < n; i++)
		g_pal[i] = pPalette[i];
	return 0;
}
