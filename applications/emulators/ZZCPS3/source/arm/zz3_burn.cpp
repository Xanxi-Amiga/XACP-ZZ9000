/*
 * zz3_burn.cpp - the part of the FBNeo framework that the CPS-3 driver uses, for the ZZCPS3 Core1
 * blob.
 *
 * The CPS-3 driver uses the upstream files and the marked ZZCPS3 adaptations.
 * FBNeo's own burn.cpp, load.cpp and
 * burn_memory.cpp are written for a hosted front end (files, threads, the whole driver list):
 * this file gives the driver the same names with the blob's means instead:
 *   - memory      : BurnMalloc from one arena of the Core1 application window (ZZC_ARM_ARENA,
 *                   120 MiB, zero-filled as FBNeo does); emptied when a game is initialised;
 *   - ROM loading : BurnLoadRom reads the file of the catalog entry whose "fba_index" is the
 *                   driver's ROM number, from the ROM store (zzc_rom.c), with FBNeo's gap rule;
 *   - colours     : BurnHighCol gives 15-bit xRRRRRGGGGGBBBBB values, the CPS-3 palette format:
 *                   the driver's picture is a 16-bit frame of these, which zzc_video.c turns into
 *                   the 32-bit screen with two small tables;
 *   - picture size: BurnDrvGet/SetVisibleSize keep the width the driver asks for (384, or 496);
 *   - the driver list: the drivers of d_cps3.cpp, found by their set name.
 *
 * Original ZZCPS3 code. ASCII only.
 */
#include "burnint.h"
#include "zzc.h"

/* --- variables of the framework -------------------------------------------------------------- */
UINT8  *pBurnDraw = NULL;
INT32   nBurnPitch = ZZC_SRC_W * 2;
INT32   nBurnBpp = 2;
UINT8   nBurnLayer = 0xFF;
UINT8   nSpriteEnable = 0xFF;
INT32   nBurnSoundRate = ZZC_PCM_RATE;
INT32   nBurnSoundLen = 370;
INT16  *pBurnSoundOut = NULL;
INT32   nBurnFPS = 6000;
UINT32 *pBurnDrvPalette = NULL;
INT32   nBurnCPUSpeedAdjust = 0x100;
UINT32  nCurrentFrame = 0;
INT32 (__cdecl *BurnAcb)(struct BurnArea *pba) = NULL;
UINT8   DebugCPU_SH2Initted = 0;
RomDataInfo *pRDI = NULL;
BurnRomInfo *pDataRomDesc = NULL;

void CpuCheatRegister(INT32, cpu_core_config *) { }
void HiscoreReset(INT32) { }

/* 15-bit colour, the format of the CPS-3 palette RAM: exact, nothing is lost */
static UINT32 __cdecl zz3_high_col(INT32 r, INT32 g, INT32 b, INT32)
{
	return (UINT32)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
}
UINT32 (__cdecl *BurnHighCol)(INT32 r, INT32 g, INT32 b, INT32 i) = zz3_high_col;

/* The driver's messages (region switch, unknown accesses) are only counted. */
static UINT32 g_messages;
static INT32 __cdecl zz3_bprintf(INT32, TCHAR *, ...)
{
	g_messages++;
	return 0;
}
INT32 (__cdecl *bprintf)(INT32 nStatus, TCHAR *szFormat, ...) = zz3_bprintf;
extern "C" UINT32 zz3_messages(void) { return g_messages; }

/* --- the selected driver --------------------------------------------------------------------- */
#include "zz3_drivers.h"   /* generated with the catalog: extern declarations and the table */

static struct BurnDriver *g_drv;
static INT32 g_vis_w = ZZC_SRC_W, g_vis_h = ZZC_SRC_H;
static UINT32 g_video_reinit;

extern "C" int zz3_driver_select(const char *name)
{
	UINT32 i;
	g_drv = NULL;
	for (i = 0; i < sizeof(zz3_driver_table) / sizeof(zz3_driver_table[0]); i++)
		if (strcmp(zz3_driver_table[i]->szShortName, name) == 0) {
			g_drv = zz3_driver_table[i];
			break;
		}
	if (g_drv == NULL)
		return 0;
	g_vis_w = g_drv->nWidth;
	g_vis_h = g_drv->nHeight;
	return 1;
}

extern "C" struct BurnDriver *zz3_driver(void) { return g_drv; }
extern "C" INT32 zz3_width(void) { return g_vis_w; }
extern "C" UINT32 zz3_take_video_reinit(void) { UINT32 v = g_video_reinit; g_video_reinit = 0; return v; }

INT32 BurnDrvGetVisibleSize(INT32 *pnWidth, INT32 *pnHeight)
{
	*pnWidth = g_vis_w;
	*pnHeight = g_vis_h;
	return 0;
}

/* the picture buffer (zzc_video.c) holds ZZC_SRC_W_MAX x ZZC_SRC_H: a wider request is refused */
INT32 BurnDrvSetVisibleSize(INT32 pnWidth, INT32 pnHeight)
{
	if (pnWidth > 0 && pnWidth <= (INT32)ZZC_SRC_W_MAX && pnHeight == (INT32)ZZC_SRC_H) {
		g_vis_w = pnWidth;
		g_vis_h = pnHeight;
	}
	return 0;
}

INT32 BurnDrvSetAspect(INT32, INT32) { return 0; }
void ReinitialiseVideo() { g_video_reinit++; }

char *BurnDrvGetTextA(UINT32 i)
{
	if (g_drv == NULL) return (char *)"";
	switch (i) {
	case DRV_NAME:      return g_drv->szShortName;
	case DRV_PARENT:    return g_drv->szParent;
	case DRV_DATE:      return g_drv->szDate;
	case DRV_FULLNAME:  return g_drv->szFullNameA;
	case DRV_MANUFACTURER: return g_drv->szManufacturerA;
	case DRV_SYSTEM:    return g_drv->szSystemA;
	default:            return NULL;
	}
}

INT32 BurnDrvGetHardwareCode() { return g_drv ? g_drv->Hardware : 0; }
INT32 BurnDrvGetRomInfo(struct BurnRomInfo *pri, UINT32 i) { return g_drv ? g_drv->GetRomInfo(pri, i) : 1; }
INT32 BurnDrvGetInputInfo(struct BurnInputInfo *pii, UINT32 i) { return g_drv ? g_drv->GetInputInfo(pii, i) : 1; }
INT32 BurnDrvGetDIPInfo(struct BurnDIPInfo *pdi, UINT32 i)
{
	if (g_drv == NULL || g_drv->GetDIPInfo == NULL) return 1;
	return g_drv->GetDIPInfo(pdi, i);
}

/* FBNeo keeps the refresh rate in hundredths of Hz (the CPS-3: 5959); its sound chip divides
   by it at init. */
INT32 BurnSetRefreshRate(double dFrameRate)
{
	nBurnFPS = (INT32)(100.0 * dFrameRate);
	return 0;
}

void BurnSoundClear()
{
	if (pBurnSoundOut && nBurnSoundLen > 0)
		memset(pBurnSoundOut, 0, (size_t)nBurnSoundLen * 2u * sizeof(INT16));
}

/* --- memory ---------------------------------------------------------------------------------- */
static UINT32 g_arena_next = ZZC_ARM_ARENA;
static UINT32 g_arena_blocks;

extern "C" void zz3_arena_reset(void)
{
	g_arena_next = ZZC_ARM_ARENA;
	g_arena_blocks = 0;
	ZZC_SH(ZZC_SH_ARENA_USED) = 0;
}

UINT8 *_BurnMalloc(INT32 size, char *, INT32)
{
	UINT32 n, p;
	if (size <= 0) return NULL;
	n = ((UINT32)size + 63u) & ~63u;                 /* cache-line aligned blocks */
	p = g_arena_next;
	if (n > ZZC_ARM_ARENA_END - p) {
		ZZC_SH(ZZC_SH_ERROR_AUX) = 0x20000u;           /* out of arena */
		return NULL;
	}
	g_arena_next = p + n;
	g_arena_blocks++;
	memset((void *)p, 0, n);
	ZZC_SH(ZZC_SH_ARENA_USED) = g_arena_next - ZZC_ARM_ARENA;
	return (UINT8 *)p;
}

/* The driver frees everything at once in its Exit; the arena is emptied at the next game init. */
void _BurnFree(void *ptr)
{
	(void)ptr;
}

/* --- ROM loading ----------------------------------------------------------------------------- */
static UINT32 g_load_errors, g_last_load_error;
extern "C" UINT32 zz3_load_errors(void) { return g_load_errors; }
extern "C" UINT32 zz3_last_load_error(void) { return g_last_load_error; }
extern "C" void zz3_load_reset(void) { g_load_errors = 0; g_last_load_error = 0; }

/* FBNeo's rule: gap <= 1 copies the file as it is; otherwise byte k of the file goes to
   dest[k * gap]. */
INT32 BurnLoadRom(UINT8 *dest, INT32 i, INT32 nGap)
{
	const zzc_game_t *g = g_zzc_game;
	const zzc_rom_t *r = NULL;
	struct BurnRomInfo ri;
	const UINT8 *src;
	UINT32 k, n;

	for (k = 0; k < g->nroms; k++)
		if ((INT32)g->roms[k].fba_index == i) { r = &g->roms[k]; break; }
	memset(&ri, 0, sizeof(ri));
	if (r == NULL || BurnDrvGetRomInfo(&ri, (UINT32)i) != 0 || ri.nLen != r->size) {
		g_load_errors++;
		g_last_load_error = (UINT32)i;
		return 1;
	}
	src = g_zzc_store + r->base;
	n = r->size;
	if (nGap <= 1) {
		memcpy(dest, src, n);
	} else {
		for (k = 0; k < n; k++)
			dest[k * (UINT32)nGap] = src[k];
	}
	return 0;
}
