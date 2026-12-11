/*
 * zzc_cps_load.cpp - CPS-2 board data: replaces FB Alpha's cps.c (CpsInit / Cps2Init) for ZZCPS-2.
 *
 * FB Alpha's cps.c is the ROM loaders of every CPS-2 game, built on a zip frontend. ZZCPS-2
 * receives its ROMs through zzc_rom.c, which already decodes them into the layout CpsInit()
 * would have produced and decrypts the program at ROM_COMMIT. What remains here is the set of
 * board globals the engine expects, and CpsInit() reduced to its bookkeeping.
 *
 * Derived from FB Alpha 2012 CPS-2 core cps.c (globals, graphics mask, scroll tile offsets) and
 * from ZZCPS-1 1.0 zzc_cps_load.cpp. ASCII only.
 */
#include "cps.h"
#include "zzc.h"

/* the catalog repeats these engine numbers (zzc_catalog.c, CAT_*): they must agree */
typedef char zzc_check_cps_b_21_def[(CPS_B_21_DEF == 13) ? 1 : -1];
typedef char zzc_check_mapper_cps2[(mapper_cps2 == 40) ? 1 : -1];

extern zzc_u8 *g_zzc_code;			/* zzc_rom.c: decrypted opcodes */
extern zzc_u32 g_zzc_code_len;

/* Layout of the Z80 store for the QSound board (ZZC_STORE_Z80, 1 MiB), as in ZZCPS-1 - the CPS-2
   Z80 is NOT encrypted (MAME cps2.cpp: "Capcom chose not to use the Kabuki encryption"), so both
   views are plain copies of 0x0000-0x7FFF:
     0x00000 the ROM files as dumped, one after the other (up to 0x40000: ssf2t and later have
             two files), never modified - banks 0x8000+ are read from them
     0x80000 data view of 0x0000-0x7FFF (zzc_sound.c ZZC_QS_DATA_OFF)
     0x88000 opcode view of 0x0000-0x7FFF (ZZC_QS_OP_OFF) */
#define ZZC_QS_DATA_OFF   0x80000u
#define ZZC_QS_OP_OFF     0x88000u

INT32 Cps = 0;							// 1 = CPS1, 2 = CPS2, 3 = CPS Changer
INT32 Cps1Qs = 0;						/* ZZCPS-1 name kept for zzc_sound.c: the QSound board is on */
INT32 Cps2DisableQSnd = 0;				// Disables the Z80 as well

INT32 nCPS68KClockspeed = 0;
INT32 nCpsCycles = 0;					// 68K Cycles per frame
INT32 nCpsZ80Cycles;

UINT8 *CpsGfx =NULL; UINT32 nCpsGfxLen =0; // All the graphics
UINT8 *CpsRom =NULL; UINT32 nCpsRomLen =0; // Program Rom (as in rom)
UINT8 *CpsCode=NULL; UINT32 nCpsCodeLen=0; // Program Rom (decrypted)
UINT8 *CpsZRom=NULL; UINT32 nCpsZRomLen=0; // Z80 Roms
INT8 *CpsQSam=NULL; UINT32 nCpsQSamLen=0;	// QSound Sample Roms
UINT8 *CpsAd  =NULL; UINT32 nCpsAdLen  =0; // ADPCM Data
UINT8 *CpsStar=NULL;
UINT32 nCpsGfxScroll[4]={0,0,0,0}; // Offset to Scroll tiles
UINT32 nCpsGfxMask=0;	  // Address mask

/* FB Alpha 2012 CPS-2 core cps_run.c: the digital volume the game reads at 0x804030 */
INT32 Cps2Volume = 39;
INT32 Cps2DisableDigitalVolume = 0;
UINT8 Cps2VolUp = 0;
UINT8 Cps2VolDwn = 0;
UINT16 Cps2VolumeStates[40] = {
	0xf010, 0xf008, 0xf004, 0xf002, 0xf001, 0xe810, 0xe808, 0xe804, 0xe802, 0xe801,
	0xe410, 0xe408, 0xe404, 0xe402, 0xe401, 0xe210, 0xe208, 0xe204, 0xe202, 0xe201,
	0xe110, 0xe108, 0xe104, 0xe102, 0xe101, 0xe090, 0xe088, 0xe084, 0xe082, 0xe081,
	0xe050, 0xe048, 0xe044, 0xe042, 0xe041, 0xe030, 0xe028, 0xe024, 0xe022, 0xe021
};

INT32 CpsInit(void)
{
	INT32 i;
	const zzc_game_t *g = g_zzc_game;

	Cps = 2;
	Cps1Qs = 1;
	Cps2DisableQSnd = 0;

	nCPS68KClockspeed = (INT32)g->m68k_hz;
	nCpsCycles = (INT32)g->m68k_cycles_frame;
	nCpsZ80Cycles = (INT32)(((UINT64)g->z80_hz * ((UINT64)g->htotal * g->vtotal)) / g->pixel_hz);

	/* FB Alpha CpsGetROMs: the tile length is the sum of the tile ROMs */
	/* the tile area is the MAME "gfx" region, not the sum of the files. Street Fighter
	   Alpha leaves its first 8 MiB empty (ROM_FILL) and has its 8 MiB of tiles from 0x800000:
	   with the sum of the files (8 MiB) every tile at or above 0x800000 would be refused by
	   cpst.cpp (nCpstTile >= nCpsGfxLen) and the screen would stay black. The SIMM tiles
	   (Mighty! Pang, Progear sets) are not tile ROM files at all. */
	CpsGfx = g_zzc_gfx;  nCpsGfxLen = g->gfx_size;
	CpsRom = g_zzc_prg;  nCpsRomLen = g->prg_size;
	CpsCode = g_zzc_code; nCpsCodeLen = g_zzc_code_len;
	if (nCpsCodeLen == 0 || nCpsCodeLen > nCpsRomLen)
		return 1;
	CpsZRom = g_zzc_z80; nCpsZRomLen = g->z80_size;
	{	/* plain Z80: data and opcode views are the first 0x8000 bytes of the file */
		UINT32 k;
		for (k = 0; k < 0x8000u; k++) {
			g_zzc_z80[ZZC_QS_DATA_OFF + k] = g_zzc_z80[k];
			g_zzc_z80[ZZC_QS_OP_OFF + k] = g_zzc_z80[k];
		}
	}
	CpsQSam = (INT8 *)g_zzc_qs; nCpsQSamLen = g->qs_size;
	CpsAd = NULL;        nCpsAdLen = 0;
	CpsStar = NULL;

	/* Create Gfx addr mask */
	for (i = 0; i < 31; i++)
	{
		if ((1 << i) >= (INT32)nCpsGfxLen)
			break;
	}
	nCpsGfxMask = (1 << i) - 1;

	/* Offset to Scroll tiles (FB Alpha CpsInit for CPS-2); Ssf2Init clears the scroll 3 one */
	nCpsGfxScroll[1] = nCpsGfxScroll[2] = nCpsGfxScroll[3] = 0x800000;
	if (g->quirks & ZZC_Q_SCR3_NOOFS)
		nCpsGfxScroll[3] = 0;
	/* FB Alpha 2012 Ssf2tInit / XmcotaInit (scroll 3 tile banks, cps_draw.cpp) */
	Ssf2t = (g->quirks & ZZC_Q_SSF2T) ? 1 : 0;
	Xmcota = (g->quirks & ZZC_Q_XMCOTA) ? 1 : 0;

	CpsReset = 0; Cpi01A = Cpi01C = Cpi01E = 0;		  /* blank other inputs */

	/* two players on the Amiga (the 3- and 4-player games keep players 3 and 4 idle) */
	nMaxPlayers = 2;

	/* "Use this as default - all CPS-2 games use it" */
	SetCpsBId(CPS_B_21_DEF, 0);
	SetGfxMapper(mapper_cps2);

	return 0;
}
