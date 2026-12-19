/*
 * sh2_compare.cpp - host program of tests/sh2_compare.sh.
 *
 * Runs a CPS-3 set with the FBNeo driver on the build machine and writes, after every frame, a
 * hash of the whole machine state (every area of the driver's state scan), of the picture and
 * of the sound. tests/sh2_compare.sh links it twice - with FBNeo's SH-2 interpreter as it is,
 * and with arm/zz3_sh2.cpp + arm/zz3_cps3run.cpp - and compares the two lists: they must be
 * identical. Not part of the blob. ASCII only.
 *
 *   sh2_compare <rom drawer> <set> <frames> <hash list>
 */
#include "burnint.h"
#include "cps3.h"
#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "zz3_drivers.h"

static struct BurnDriver *drv;
static const char *romdir;

/* ---- the part of the FBNeo framework the driver needs ---- */
UINT8 *pBurnDraw = NULL;
INT32 nBurnPitch = 384 * 2, nBurnBpp = 2;
UINT8 nBurnLayer = 0xff, nSpriteEnable = 0xff;
INT32 nBurnSoundRate = 22050, nBurnSoundLen = 370;
INT16 *pBurnSoundOut = NULL;
INT32 nBurnFPS = 6000;
UINT32 *pBurnDrvPalette = NULL;
INT32 nBurnCPUSpeedAdjust = 0x100;
INT32 (__cdecl *BurnAcb)(struct BurnArea *pba) = NULL;
UINT8 DebugCPU_SH2Initted = 0;
void CpuCheatRegister(INT32, cpu_core_config *) {}
static UINT32 hc(INT32 r, INT32 g, INT32 b, INT32) { return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); }
UINT32 (__cdecl *BurnHighCol)(INT32, INT32, INT32, INT32) = hc;
static INT32 __cdecl bp(INT32, TCHAR *, ...) { return 0; }
INT32 (__cdecl *bprintf)(INT32 nStatus, TCHAR *szFormat, ...) = bp;
static INT32 vis_w = 384, vis_h = 224;
INT32 BurnDrvGetVisibleSize(INT32 *w, INT32 *h) { *w = vis_w; *h = vis_h; return 0; }
INT32 BurnDrvSetVisibleSize(INT32 w, INT32 h) { vis_w = w; vis_h = h; return 0; }
INT32 BurnDrvSetAspect(INT32, INT32) { return 0; }
void ReinitialiseVideo() {}
char *BurnDrvGetTextA(UINT32) { return (char *)drv->szShortName; }
INT32 BurnDrvGetHardwareCode() { return drv->Hardware; }
INT32 BurnDrvGetRomInfo(struct BurnRomInfo *pri, UINT32 i) { return drv->GetRomInfo(pri, i); }
INT32 BurnSetRefreshRate(double r) { nBurnFPS = (INT32)(r * 100); return 0; }
void BurnSoundClear() { if (pBurnSoundOut) memset(pBurnSoundOut, 0, nBurnSoundLen * 4); }
UINT8 *_BurnMalloc(INT32 size, char *, INT32) { return (UINT8 *)calloc(1, size); }
void _BurnFree(void *p) { free(p); }
INT32 BurnLoadRom(UINT8 *dest, INT32 i, INT32 gap)
{
	char *name; struct BurnRomInfo ri;
	if (drv->GetRomName(&name, i, 0) || drv->GetRomInfo(&ri, i)) return 1;
	char path[512]; snprintf(path, sizeof(path), "%s/%s", romdir, name);
	FILE *f = fopen(path, "rb"); if (!f) { printf("missing %s\n", path); return 1; }
	UINT8 *buf = (UINT8 *)malloc(ri.nLen); size_t n = fread(buf, 1, ri.nLen, f); fclose(f);
	if (n != ri.nLen) { printf("short %s\n", path); return 1; }
	if (gap <= 1) memcpy(dest, buf, n); else for (size_t k = 0; k < n; k++) dest[k * gap] = buf[k];
	free(buf); return 0;
}

static void dip_defaults()
{
	struct BurnDIPInfo d; struct BurnInputInfo ii;
	for (int i = 0; drv->GetDIPInfo && drv->GetDIPInfo(&d, i) == 0; i++) {
		if (d.nFlags != 0xff) continue;
		if (drv->GetInputInfo(&ii, d.nInput) == 0 && ii.pVal) *ii.pVal = (*ii.pVal & ~d.nMask) | (d.nSetting & d.nMask);
	}
}


/* ---- one hash per frame ---- */
static unsigned long long g_h;
static void hmix(const unsigned char *p, unsigned n) { unsigned long long h = g_h; unsigned i = 0; for (; i + 8 <= n; i += 8) { unsigned long long v; memcpy(&v, p + i, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ULL; h ^= h >> 29; } for (; i < n; i++) h = (h ^ p[i]) * 0x100000001B3ULL; g_h = h; }
static INT32 __cdecl acb_hash(struct BurnArea *ba) { hmix((const unsigned char *)ba->Data, ba->nLen); return 0; }

int main(int argc, char **argv)
{
	static UINT16 fb[496 * 224];
	static INT16 snd[2048 * 2];
	unsigned i;
	int f, frames;
	FILE *hf;
	if (argc < 5) { printf("usage: sh2_compare <rom drawer> <set> <frames> <hash list>\n"); return 2; }
	romdir = argv[1];
	for (i = 0; i < sizeof(zz3_driver_table) / sizeof(zz3_driver_table[0]); i++)
		if (!strcmp(zz3_driver_table[i]->szShortName, argv[2])) drv = zz3_driver_table[i];
	if (!drv) { printf("unknown set %s\n", argv[2]); return 2; }
	frames = atoi(argv[3]);
	hf = fopen(argv[4], "w");
	if (!hf) { printf("cannot write %s\n", argv[4]); return 2; }
	dip_defaults();
	if (drv->Init()) { printf("init failed (a file of the set is missing?)\n"); return 1; }
	for (f = 0; f < frames; f++) {
		int t = f % 600;
		unsigned long long hs, hp, ha;
		memset(Cps3But1, 0, sizeof(Cps3But1));
		memset(Cps3But2, 0, sizeof(Cps3But2));
		if (f > 900 && t < 4) Cps3But2[8] = 1;                  /* coin */
		if (f > 900 && t >= 60 && t < 64) Cps3But2[12] = 1;     /* start */
		if (f > 900 && (t % 20) < 3) Cps3But1[4] = 1;           /* first button */
		pBurnDraw = (UINT8 *)fb;
		pBurnSoundOut = snd;
		drv->Frame();
		g_h = 1; BurnAcb = acb_hash; drv->AreaScan(ACB_FULLSCAN | ACB_READ, NULL); BurnAcb = NULL; hs = g_h;
		g_h = 1; hmix((const unsigned char *)fb, vis_w * vis_h * 2); hp = g_h;
		g_h = 1; hmix((const unsigned char *)snd, nBurnSoundLen * 4); ha = g_h;
		fprintf(hf, "%d %016llx %016llx %016llx\n", f + 1, hs, hp, ha);
	}
	fclose(hf);
	printf("%s: %d frames\n", argv[2], frames);
	return 0;
}

/* the timing calls of arm/zz3_cps3run.cpp: nothing to time here */
extern "C" void zz3_dma_begin(void) {}
extern "C" void zz3_dma_end(void) {}

RomDataInfo *pRDI = NULL;
BurnRomInfo *pDataRomDesc = NULL;
void HiscoreReset(INT32) {}
