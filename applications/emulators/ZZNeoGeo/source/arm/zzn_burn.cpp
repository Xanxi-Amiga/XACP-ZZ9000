/*
 * zzn_burn.cpp - the part of the FBNeo framework that the Neo Geo driver uses, for the ZZNeoGeo
 * Core1 blob.
 *
 * The Neo Geo driver (fbneo/burn/drv/neogeo) is compiled as it is. FBNeo's own burn.cpp, load.cpp
 * and burn_memory.cpp are written for a hosted front end (files, threads, the whole driver list):
 * this file gives the driver the same names with the blob's means instead:
 *   - memory      : BurnMalloc / BurnFree from one arena of the Core1 application window
 *                   (ZZC_ARM_ARENA, 112 MiB), first fit with coalescing: the decryption of the
 *                   largest sets takes 16 MiB work buffers that are given back (The King of
 *                   Fighters 2003: 108 MiB at the peak, 92 MiB kept). Zero-filled, as FBNeo;
 *   - ROM loading : BurnLoadRom reads the file of the catalog entry whose "fba_index" is the
 *                   driver's ROM number (0x80 + n for the BIOS list), from the ROM store
 *                   (zzc_rom.c), with FBNeo's gap rule; an entry not received fails;
 *   - colours     : BurnHighCol gives 16-bit RRRRRGGGGGGBBBBB values: the driver's picture is a
 *                   16-bit frame of these, which zzc_video.c turns into the 32-bit screen;
 *   - the cartridge: BurnDrvCartridgeSetup runs the set's own Init (FBNeo's front end does the
 *                   same for the cartridge system);
 *   - the clock   : BurnGetLocalTime gives the Amiga's date and time (ZZC_SH_DATE / ZZC_SH_TIME),
 *                   read by the uPD4990A at the board start;
 *   - the driver list: the drivers of d_neogeo.cpp the catalog runs, found by their set name;
 *   - Neo Geo CD, the original sound track player and the state save registration: not used by
 *     the cartridge games, empty.
 *
 * Original ZZNeoGeo code. ASCII only.
 */
#include "burnint.h"
#include "cd_interface.h"
#include "zzc.h"

/* --- variables of the framework -------------------------------------------------------------- */
UINT8  *pBurnDraw = NULL;
INT32   nBurnPitch = ZZC_SRC_W * 2;
INT32   nBurnBpp = 2;
UINT8   nBurnLayer = 0xFF;
UINT8   nSpriteEnable = 0xFF;
INT32   nBurnSoundRate = ZZC_PCM_RATE;
INT32   nBurnSoundLen = 373;
INT16  *pBurnSoundOut = NULL;
INT32   nBurnFPS = 5918;
UINT32 *pBurnDrvPalette = NULL;
INT32   nBurnCPUSpeedAdjust = 0x100;
UINT32  nCurrentFrame = 0;
INT32 (__cdecl *BurnAcb)(struct BurnArea *pba) = NULL;
INT32 (__cdecl *BurnExtLoadRom)(UINT8 *Dest, INT32 *pnWrote, INT32 i) = NULL;
UINT8   DebugCPU_SekInitted = 0, DebugCPU_ZetInitted = 0, DebugSnd_YM2610Initted = 0;
RomDataInfo *pRDI = NULL;
BurnRomInfo *pDataRomDesc = NULL;
UINT32  nBurnDrvCount = 1;
UINT32  nBurnDrvActive = 0;
UINT32  nBurnDrvSelect[8] = { 0, ~0U, ~0U, ~0U, ~0U, ~0U, ~0U, ~0U };
INT32   nBurnDrvSubActive = -1;
INT32   nFMInterpolation = 0;
INT32   nSocd[6] = { 0 };
bool    bBurnUseBlend = false;
TCHAR   szAppBlendPath[MAX_PATH] = "";
char   *pszCustomNameA = NULL;
bool    bDoIpsPatch = false;
UINT32  nIpsDrvDefine = 0, nIpsMemExpLen[SND2_ROM + 1] = { 0 };
CDEmuStatusValue CDEmuStatus = idle;

void CpuCheatRegister(INT32, cpu_core_config *) { }
void HiscoreReset(INT32) { }
void BurnDump_(char *, UINT8 *, INT32, INT32) { }
void BurnDumpLoad_(char *, UINT8 *, INT32) { }
INT32 BurnSetProgressRange(double) { return 0; }
INT32 BurnUpdateProgress(double, const TCHAR *, bool) { return 0; }
INT32 BurnSynchroniseStream(INT32) { return 0; }
double BurnGetTime() { return 0.0; }
INT32 BurnByteswap(UINT8 *p, INT32 n)
{
	n >>= 1;
	for (INT32 i = 0; i < n; i++, p += 2) { UINT8 t = p[0]; p[0] = p[1]; p[1] = t; }
	return 0;
}

/* the FM chips of other boards (fm.c holds them all): never asked for here */
extern "C" void BurnYM2203UpdateRequest() { }
extern "C" void BurnYM2608UpdateRequest() { }
extern "C" void BurnYM2612UpdateRequest() { }

/* state saving (fm.c registers its variables): not used */
extern "C" {
void state_save_register_func_postload(void (*)()) { }
void state_save_register_INT8(const char *, INT32, const char *, INT8 *, UINT32) { }
void state_save_register_UINT8(const char *, INT32, const char *, UINT8 *, UINT32) { }
void state_save_register_INT16(const char *, INT32, const char *, INT16 *, UINT32) { }
void state_save_register_UINT16(const char *, INT32, const char *, UINT16 *, UINT32) { }
void state_save_register_INT32(const char *, INT32, const char *, INT32 *, UINT32) { }
void state_save_register_UINT32(const char *, INT32, const char *, UINT32 *, UINT32) { }
void state_save_register_int(const char *, INT32, const char *, INT32 *) { }
void state_save_register_float(const char *, INT32, const char *, float *, UINT32) { }
void state_save_register_double(const char *, INT32, const char *, double *, UINT32) { }
}

/* Neo Geo CD and the original sound track player: the cartridge games never call them */
INT32 CDEmuStop() { return 0; }
INT32 CDEmuPlay(UINT8, UINT8, UINT8) { return 0; }
INT32 CDEmuLoadSector(INT32, char *) { return 0; }
UINT8 *CDEmuReadTOC(INT32) { static UINT8 z[4]; return z; }
UINT8 *CDEmuReadQChannel() { static UINT8 z[16]; return z; }
INT32 CDEmuGetSoundBuffer(INT16 *, INT32) { return 0; }
INT32 CDEmuScan(INT32, INT32 *) { return 0; }
void NeoCDInfo_Exit() { }
INT32 BurnOstInit(const char *, const char *, INT32, void (*)(UINT32)) { return 0; }
void BurnOstExit() { }
void BurnOstReset() { }
INT32 BurnOstActive() { return 0; }
INT32 BurnOstCommand(UINT32 n) { return (INT32)n; }
void BurnOstFrame() { }
void BurnOstRender(INT16 *, INT32) { }
void BurnOstScan(INT32, INT32 *) { }

/* 16-bit colour RRRRRGGGGGGBBBBB from the 8-bit components the driver computes (the MVS palette:
   5 bits per component and a shared "dark" bit, through the board's resistor network) */
static UINT32 __cdecl zzn_high_col(INT32 r, INT32 g, INT32 b, INT32)
{
	return (UINT32)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
UINT32 (__cdecl *BurnHighCol)(INT32 r, INT32 g, INT32 b, INT32 i) = zzn_high_col;

/* The driver's messages are only counted. */
static UINT32 g_messages;
static INT32 __cdecl zzn_bprintf(INT32, TCHAR *, ...)
{
	g_messages++;
	return 0;
}
INT32 (__cdecl *bprintf)(INT32 nStatus, TCHAR *szFormat, ...) = zzn_bprintf;
extern "C" UINT32 zzn_messages(void) { return g_messages; }

/* --- the selected driver --------------------------------------------------------------------- */
#include "zzn_drivers.h"   /* generated with the catalog: extern declarations and the table */

static struct BurnDriver *g_drv;
static INT32 g_vis_w = ZZC_SRC_W, g_vis_h = ZZC_SRC_H;

extern "C" int zzn_driver_select(const char *name)
{
	g_drv = NULL;
	for (UINT32 i = 0; i < sizeof(zzn_driver_table) / sizeof(zzn_driver_table[0]); i++)
		if (strcmp(zzn_driver_table[i]->szShortName, name) == 0) {
			g_drv = zzn_driver_table[i];
			break;
		}
	if (g_drv == NULL)
		return 0;
	g_vis_w = g_drv->nWidth;
	g_vis_h = g_drv->nHeight;
	return 1;
}

extern "C" struct BurnDriver *zzn_driver(void) { return g_drv; }

INT32 BurnDrvGetVisibleSize(INT32 *pnWidth, INT32 *pnHeight) { *pnWidth = g_vis_w; *pnHeight = g_vis_h; return 0; }
INT32 BurnDrvSetVisibleSize(INT32 w, INT32 h)
{
	if (w > 0 && w <= (INT32)ZZC_SRC_W_MAX && h == (INT32)ZZC_SRC_H) { g_vis_w = w; g_vis_h = h; }
	return 0;
}
extern "C" INT32 BurnDrvGetFullSize(INT32 *pnWidth, INT32 *pnHeight)
{
	*pnWidth = g_drv ? g_drv->nWidth : ZZC_SRC_W;
	*pnHeight = g_drv ? g_drv->nHeight : ZZC_SRC_H;
	return 0;
}
INT32 BurnDrvSetAspect(INT32, INT32) { return 0; }

char *BurnDrvGetTextA(UINT32 i)
{
	if (g_drv == NULL) return (char *)"";
	switch (i & 0xFFu) {
	case DRV_NAME:         return g_drv->szShortName;
	case DRV_PARENT:       return g_drv->szParent;
	case DRV_BOARDROM:     return g_drv->szBoardROM;
	case DRV_DATE:         return g_drv->szDate;
	case DRV_FULLNAME:     return g_drv->szFullNameA;
	case DRV_COMMENT:      return g_drv->szCommentA;
	case DRV_MANUFACTURER: return g_drv->szManufacturerA;
	case DRV_SYSTEM:       return g_drv->szSystemA;
	default:               return NULL;
	}
}
TCHAR *BurnDrvGetText(UINT32 i) { return BurnDrvGetTextA(i); }
INT32 BurnDrvGetHardwareCode() { return g_drv ? g_drv->Hardware : 0; }
extern "C" INT32 BurnDrvGetRomInfo(struct BurnRomInfo *pri, UINT32 i) { return g_drv ? g_drv->GetRomInfo(pri, i) : 1; }
extern "C" INT32 BurnDrvGetRomName(char **pszName, UINT32 i, INT32 nAka) { return g_drv ? g_drv->GetRomName(pszName, i, nAka) : 1; }
extern "C" INT32 BurnDrvGetInputInfo(struct BurnInputInfo *pii, UINT32 i) { return g_drv ? g_drv->GetInputInfo(pii, i) : 1; }
extern "C" INT32 BurnDrvGetDIPInfo(struct BurnDIPInfo *pdi, UINT32 i)
{
	if (g_drv == NULL || g_drv->GetDIPInfo == NULL) return 1;
	return g_drv->GetDIPInfo(pdi, i);
}

/* the cartridge system initialises its cartridge through the front end: here, the set's Init */
INT32 BurnDrvCartridgeSetup(BurnCartrigeCommand nCommand)
{
	if (g_drv == NULL) return 1;
	if (nCommand == CART_EXIT) return g_drv->Exit();
	if (nCommand == CART_INIT_START) return g_drv->Init();
	return 0;
}

/* FBNeo keeps the refresh rate in hundredths of Hz (the Neo Geo: 5918) */
INT32 BurnSetRefreshRate(double dFrameRate)
{
	nBurnFPS = (INT32)(100.0 * dFrameRate);
	return 0;
}

/* the Amiga's date and time, given by the launcher before START (or 1 January 2000) */
void BurnGetLocalTime(tm *t)
{
	if (t == NULL) return;
	memset(t, 0, sizeof(*t));
	t->tm_isdst = -1;
	if (ZZC_SH(ZZC_SH_DATE_SET) == 1u) {
		UINT32 d = ZZC_SH(ZZC_SH_DATE), h = ZZC_SH(ZZC_SH_TIME);
		t->tm_year = (INT32)(d >> 16) - 1900;
		t->tm_mon  = (INT32)((d >> 8) & 0xFFu) - 1;
		t->tm_mday = (INT32)(d & 0xFFu);
		t->tm_wday = (INT32)(h >> 24);
		t->tm_hour = (INT32)((h >> 16) & 0xFFu);
		t->tm_min  = (INT32)((h >> 8) & 0xFFu);
		t->tm_sec  = (INT32)(h & 0xFFu);
	} else {
		t->tm_year = 100; t->tm_mday = 1; t->tm_wday = 6;
	}
}

/* --- memory: first fit over a block table, neighbours merged when freed ----------------------- */
#define ARENA_BLOCKS 4096
struct ablock { UINT32 addr, size, used; };
static struct ablock g_blk[ARENA_BLOCKS];
static UINT32 g_nblk, g_arena_top, g_arena_live, g_arena_peak, g_arena_fail;

extern "C" void zzn_arena_reset(void)
{
	g_nblk = 0;
	g_arena_top = ZZC_ARM_ARENA;
	g_arena_live = g_arena_peak = g_arena_fail = 0;
	ZZC_SH(ZZC_SH_ARENA_USED) = 0;
	ZZC_SH(ZZC_SH_NG_ARENA_PEAK) = 0;
}
extern "C" UINT32 zzn_arena_peak(void) { return g_arena_peak; }

static void arena_note(void)
{
	if (g_arena_live > g_arena_peak) g_arena_peak = g_arena_live;
	ZZC_SH(ZZC_SH_ARENA_USED) = g_arena_live;
	ZZC_SH(ZZC_SH_NG_ARENA_PEAK) = g_arena_peak;
}

UINT8 *_BurnMalloc(INT32 size, char *, INT32)
{
	UINT32 n, i, p = 0;
	if (size <= 0) return NULL;
	n = ((UINT32)size + 63u) & ~63u;                 /* cache-line aligned blocks */
	for (i = 0; i < g_nblk; i++)                     /* first free block large enough */
		if (!g_blk[i].used && g_blk[i].size >= n) break;
	if (i < g_nblk) {
		p = g_blk[i].addr;
		if (g_blk[i].size > n && g_nblk < ARENA_BLOCKS) {   /* split: the rest stays free */
			memmove(&g_blk[i + 2], &g_blk[i + 1], (g_nblk - i - 1) * sizeof(g_blk[0]));
			g_blk[i + 1].addr = p + n;
			g_blk[i + 1].size = g_blk[i].size - n;
			g_blk[i + 1].used = 0;
			g_blk[i].size = n;
			g_nblk++;
		}
		g_blk[i].used = 1;
		n = g_blk[i].size;
	} else {
		if (n > ZZC_ARM_ARENA_END - g_arena_top || g_nblk >= ARENA_BLOCKS) {
			g_arena_fail++;
			ZZC_SH(ZZC_SH_ERROR_AUX) = 0x20000u;       /* out of arena */
			return NULL;
		}
		p = g_arena_top;
		g_blk[g_nblk].addr = p; g_blk[g_nblk].size = n; g_blk[g_nblk].used = 1;
		g_nblk++;
		g_arena_top += n;
	}
	g_arena_live += n;
	arena_note();
	memset((void *)p, 0, n);
	return (UINT8 *)p;
}

void _BurnFree(void *ptr)
{
	UINT32 a = (UINT32)(uintptr_t)ptr, i;
	if (ptr == NULL) return;
	for (i = 0; i < g_nblk; i++)
		if (g_blk[i].addr == a && g_blk[i].used) break;
	if (i == g_nblk) return;
	g_blk[i].used = 0;
	g_arena_live -= g_blk[i].size;
	if (i + 1 < g_nblk && !g_blk[i + 1].used) {      /* merge with the next block */
		g_blk[i].size += g_blk[i + 1].size;
		memmove(&g_blk[i + 1], &g_blk[i + 2], (g_nblk - i - 2) * sizeof(g_blk[0]));
		g_nblk--;
	}
	if (i > 0 && !g_blk[i - 1].used) {               /* and with the previous one */
		g_blk[i - 1].size += g_blk[i].size;
		memmove(&g_blk[i], &g_blk[i + 1], (g_nblk - i - 1) * sizeof(g_blk[0]));
		g_nblk--;
		i--;
	}
	if (i == g_nblk - 1) {                           /* a free block at the top: give it back */
		g_arena_top = g_blk[i].addr;
		g_nblk--;
	}
	arena_note();
}

void BurnExitMemoryManager() { }

/* --- ROM loading ----------------------------------------------------------------------------- */
static UINT32 g_load_errors, g_last_load_error;
extern "C" UINT32 zzn_load_errors(void) { return g_load_errors; }
extern "C" UINT32 zzn_last_load_error(void) { return g_last_load_error; }
extern "C" void zzn_load_reset(void) { g_load_errors = 0; g_last_load_error = 0; }

/* FBNeo's rule: gap <= 1 copies the file as it is; otherwise byte k of the file goes to
   dest[k * gap]. */
INT32 BurnLoadRomExt(UINT8 *dest, INT32 i, INT32 nGap, INT32)
{
	const zzc_game_t *g = g_zzc_game;
	const zzc_rom_t *r = NULL;
	struct BurnRomInfo ri;
	const UINT8 *src;
	UINT32 k, n;

	memset(&ri, 0, sizeof(ri));
	if (BurnDrvGetRomInfo(&ri, (UINT32)i) == 0 && ri.nType == 0)
		return 0;                                    /* an empty place of the ROM list: nothing to load */
	for (k = 0; k < g->nroms; k++)
		if ((INT32)g->roms[k].fba_index == i) { r = &g->roms[k]; break; }
	if (r == NULL || !zzc_rom_entry_ok(k) || ri.nLen != r->size) {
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
INT32 BurnLoadRom(UINT8 *dest, INT32 i, INT32 nGap) { return BurnLoadRomExt(dest, i, nGap, 0); }
