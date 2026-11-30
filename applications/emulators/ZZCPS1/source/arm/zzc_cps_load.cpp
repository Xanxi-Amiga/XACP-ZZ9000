/*
 * zzc_cps_load.cpp - CPS-1 board data: replaces FB Alpha's cps.cpp for ZZCPS-1.
 *
 * FB Alpha's cps.cpp is mostly ROM loaders for some sixty games and bootlegs, all built on a
 * zip frontend. ZZCPS-1 receives its ROMs through zzc_rom.c, which already decodes them into
 * the layout CpsInit() would have produced. What remains here is the set of board globals the
 * engine expects, and CpsInit() reduced to its bookkeeping.
 *
 * Derived from FB Alpha 2012 cps.cpp (globals, graphics mask computation).
 * ASCII only.
 */
#include "cps.h"
#include "zzc.h"

/* the catalog repeats these engine numbers (zzc_catalog.c, CAT_*): they must agree */
typedef char zzc_check_cps_b_01[(CPS_B_01 == 0) ? 1 : -1];
typedef char zzc_check_mapper_st24m1[(mapper_ST24M1 == 3) ? 1 : -1];
typedef char zzc_check_mapper_dm620[(mapper_DM620 == 2) ? 1 : -1];
typedef char zzc_check_cps_b_02[(CPS_B_02 == 1) ? 1 : -1];
typedef char zzc_check_cps_b_03[(CPS_B_03 == 2) ? 1 : -1];
typedef char zzc_check_cps_b_04[(CPS_B_04 == 3) ? 1 : -1];
typedef char zzc_check_cps_b_11[(CPS_B_11 == 5) ? 1 : -1];
typedef char zzc_check_cps_b_05[(CPS_B_05 == 4) ? 1 : -1];
typedef char zzc_check_cps_b_12[(CPS_B_12 == 6) ? 1 : -1];
typedef char zzc_check_mapper_yi24b[(mapper_YI24B == 10) ? 1 : -1];
typedef char zzc_check_mapper_o224b[(mapper_O224B == 13) ? 1 : -1];
typedef char zzc_check_mapper_dm22a[(mapper_DM22A == 4) ? 1 : -1];
typedef char zzc_check_mapper_st22b[(mapper_ST22B == 6) ? 1 : -1];
typedef char zzc_check_mapper_ar22b[(mapper_AR22B == 12) ? 1 : -1];
typedef char zzc_check_mapper_ca22b[(mapper_CA22B == 18) ? 1 : -1];
typedef char zzc_check_mapper_rt22b[(mapper_RT22B == 21) ? 1 : -1];
typedef char zzc_check_cps_b_13[(CPS_B_13 == 7) ? 1 : -1];
typedef char zzc_check_cps_b_14[(CPS_B_14 == 8) ? 1 : -1];
typedef char zzc_check_cps_b_15[(CPS_B_15 == 9) ? 1 : -1];
typedef char zzc_check_cps_b_16[(CPS_B_16 == 10) ? 1 : -1];
typedef char zzc_check_cps_b_21_bt1[(CPS_B_21_BT1 == 14) ? 1 : -1];
typedef char zzc_check_mapper_tk22b[(mapper_TK22B == 7) ? 1 : -1];
typedef char zzc_check_mapper_wl24b[(mapper_WL24B == 8) ? 1 : -1];
typedef char zzc_check_mapper_s224b[(mapper_S224B == 9) ? 1 : -1];
typedef char zzc_check_mapper_ar24b[(mapper_AR24B == 11) ? 1 : -1];
typedef char zzc_check_mapper_ms24b[(mapper_MS24B == 14) ? 1 : -1];
typedef char zzc_check_mapper_ck24b[(mapper_CK24B == 15) ? 1 : -1];
typedef char zzc_check_mapper_nm24b[(mapper_NM24B == 16) ? 1 : -1];
typedef char zzc_check_mapper_ca24b[(mapper_CA24B == 17) ? 1 : -1];
typedef char zzc_check_mapper_rt24b[(mapper_RT24B == 20) ? 1 : -1];
typedef char zzc_check_cps_b_21_bt2[(CPS_B_21_BT2 == 15) ? 1 : -1];   /* A2c */
typedef char zzc_check_cps_b_21_bt3[(CPS_B_21_BT3 == 16) ? 1 : -1];
typedef char zzc_check_cps_b_21_bt4[(CPS_B_21_BT4 == 17) ? 1 : -1];
typedef char zzc_check_mapper_kd29b[(mapper_KD29B == 22) ? 1 : -1];
typedef char zzc_check_mapper_cc63b[(mapper_CC63B == 23) ? 1 : -1];
typedef char zzc_check_mapper_kr63b[(mapper_KR63B == 24) ? 1 : -1];
typedef char zzc_check_cps_b_17[(CPS_B_17 == 11) ? 1 : -1];           /* A3 */
typedef char zzc_check_cps_b_18[(CPS_B_18 == 12) ? 1 : -1];
typedef char zzc_check_cps_b_21_def[(CPS_B_21_DEF == 13) ? 1 : -1];
typedef char zzc_check_mapper_stf29[(mapper_STF29 == 19) ? 1 : -1];
typedef char zzc_check_mapper_s9263b[(mapper_S9263B == 25) ? 1 : -1];
typedef char zzc_check_cps_b_21_bt5[(CPS_B_21_BT5 == 18) ? 1 : -1];   /* A4 */
typedef char zzc_check_cps_b_21_bt6[(CPS_B_21_BT6 == 19) ? 1 : -1];
typedef char zzc_check_cps_b_21_bt7[(CPS_B_21_BT7 == 20) ? 1 : -1];
typedef char zzc_check_mapper_va63b[(mapper_VA63B == 26) ? 1 : -1];
typedef char zzc_check_mapper_va22b[(mapper_VA22B == 27) ? 1 : -1];
typedef char zzc_check_mapper_q522b[(mapper_Q522B == 28) ? 1 : -1];
typedef char zzc_check_mapper_qd22b[(mapper_QD22B == 33) ? 1 : -1];
typedef char zzc_check_mapper_tn2292[(mapper_TN2292 == 35) ? 1 : -1];
typedef char zzc_check_mapper_rcm63b[(mapper_RCM63B == 36) ? 1 : -1];
typedef char zzc_check_mapper_pkb10b[(mapper_PKB10B == 37) ? 1 : -1];
typedef char zzc_check_cps_b_21_qs1[(CPS_B_21_QS1 == 21) ? 1 : -1];   /* A5 */
typedef char zzc_check_cps_b_21_qs2[(CPS_B_21_QS2 == 22) ? 1 : -1];
typedef char zzc_check_cps_b_21_qs3[(CPS_B_21_QS3 == 23) ? 1 : -1];
typedef char zzc_check_cps_b_21_qs4[(CPS_B_21_QS4 == 24) ? 1 : -1];
typedef char zzc_check_cps_b_21_qs5[(CPS_B_21_QS5 == 25) ? 1 : -1];
typedef char zzc_check_mapper_tk263b[(mapper_TK263B == 29) ? 1 : -1];
typedef char zzc_check_mapper_cd63b[(mapper_CD63B == 30) ? 1 : -1];
typedef char zzc_check_mapper_ps63b[(mapper_PS63B == 31) ? 1 : -1];
typedef char zzc_check_mapper_mb63b[(mapper_MB63B == 32) ? 1 : -1];

extern "C" int zzc_kabuki_decode(unsigned key_index, const zzc_u8 *src, zzc_u8 *dest_op, zzc_u8 *dest_data,
                                 zzc_u32 length);

/* layout of the Z80 store for a QSound board (ZZC_STORE_Z80, 1 MiB):
     0x00000 the ROM file as dumped (0x20000), never modified - banks 0x8000+ are read from it
     0x20000 data view of 0x0000-0x7FFF (Kabuki, zzc_sound.c ZZC_QS_DATA_OFF)
     0x28000 opcode view of 0x0000-0x7FFF (ZZC_QS_OP_OFF)
     0x30000 the 68000's view at 0xF00000-0xF0FFFF (FB Alpha CpsEncZRom: the encrypted bytes,
             spread to the odd addresses by CpsMemInit) */
#define ZZC_QS_DATA_OFF   0x20000u
#define ZZC_QS_OP_OFF     0x28000u
#define ZZC_QS_ENC_OFF    0x30000u

INT32 Cps = 0;							// 1 = CPS1, 2 = CPS2, 3 = CPS Changer
INT32 Cps1Qs = 0;
INT32 Cps1DisablePSnd = 0;				// Disables the Z80 as well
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

INT32 CpsInit(void)
{
	INT32 i;

	const zzc_game_t *g = g_zzc_game;

	Cps = 1;
	Cps1Qs = (g->board == ZZC_BOARD_CPS1_QSOUND) ? 1 : 0;	/* FB Alpha CPS1_QSOUND_SAMPLES */
	Cps1DisablePSnd = 0;
	/* Pang! 3 - EEPROM among the CPS-B registers (FB Alpha Pang3bInit: PangEEP = 1). FB Alpha
	   also doubles the tile length for it (CpsLoadTilesPang overruns into the second half);
	   the ROM store here is laid out as MAME's ROM_START, nothing to double. */
	PangEEP = (!Cps1Qs && (g->quirks & ZZC_Q_EEPROM)) ? 1 : 0;
	int stars = (g->quirks & ZZC_Q_STARS) ? 1 : 0;

	/* Cycles per frame from the catalog: the physical crystal and the budget really given
	   (equal for Strider: 10 MHz x 134 144 / 8 MHz = 167 680). FB Alpha derives them from a
	   rounded frame rate. */
	nCPS68KClockspeed = (INT32)g->m68k_hz;
	nCpsCycles = (INT32)g->m68k_cycles_frame;
	nCpsZ80Cycles = (INT32)(((UINT64)g->z80_hz * ((UINT64)g->htotal * g->vtotal)) / g->pixel_hz);

	/* The decoded ROM store filled by zzc_rom.c. FB Alpha adds 0x2000 to the graphics length
	   for games with a star field (GameHasStars) and keeps the star bytes at its very end. */
	/* like FB Alpha (Cps1LoadRoms), the tile length is the sum of the tile ROMs, not the
	   MAME region: cpst.cpp skips tiles past it. Same value for every entry but Willow, whose
	   0x400000 region holds 0x300000 of ROM (the mask, 0x3FFFFF, is the same either way). */
	{
		UINT32 tiles = 0;
		for (i = 0; i < g->nroms; i++)
			if (g->roms[i].kind == ZZC_RK_GFX_W || g->roms[i].kind == ZZC_RK_GFX_B ||
			    g->roms[i].kind == ZZC_RK_GFX_W_SPLIT)	/* Pang! 3: initialise the tile length before rendering. 
*/
				tiles += g->roms[i].size;
		CpsGfx = g_zzc_gfx;  nCpsGfxLen = tiles + (stars ? ZZC_STAR_SIZE : 0);
	}
	CpsRom = g_zzc_prg;  nCpsRomLen = g->prg_size;
	CpsCode = NULL;      nCpsCodeLen = 0;
	CpsZRom = g_zzc_z80; nCpsZRomLen = g->z80_size;
	CpsQSam = NULL;      nCpsQSamLen = 0;
	CpsEncZRom = NULL;
	if (Cps1Qs) {
		/* FB Alpha Cps1LoadRoms + cps1_decode. FB Alpha doubles nCpsZRomLen and decodes in
		   place; the Z80 side here (zzc_sound.c) reads the views below directly, so the engine
		   only needs CpsEncZRom (68000 0xF00000) and the QSound samples. */
		UINT32 k;
		if (zzc_kabuki_decode((unsigned)ZZC_Q_KABUKI_KEY_OF(g->quirks), g_zzc_z80,
		                      g_zzc_z80 + ZZC_QS_OP_OFF, g_zzc_z80 + ZZC_QS_DATA_OFF, 0x8000u))
			return 1;
		CpsEncZRom = g_zzc_z80 + ZZC_QS_ENC_OFF;
		for (k = 0; k < 0x8000u; k++)			/* CpsMemInit spreads them to 0x10000 bytes */
			CpsEncZRom[k] = g_zzc_z80[k];
		CpsQSam = (INT8 *)g_zzc_qs; nCpsQSamLen = g->qs_size;
	}
	CpsAd = g_zzc_oki;   nCpsAdLen = g->oki_size;
	CpsStar = stars ? (CpsGfx + g->gfx_size) : NULL;	/* zzc_rom.c puts the stars after the region */

	/* Create Gfx addr mask */
	for (i = 0; i < 31; i++)
	{
		if ((1 << i) >= (INT32)nCpsGfxLen)
			break;
	}
	nCpsGfxMask = (1 << i) - 1;

	/* Offset to Scroll tiles (CPS-1: none) */
	nCpsGfxScroll[1] = nCpsGfxScroll[2] = nCpsGfxScroll[3] = 0;

	CpsReset = 0; Cpi01A = Cpi01C = Cpi01E = 0;		  /* blank other inputs */

	/* B-board: CPS-B id (register layout) and graphics mapper PAL */
	/* FB Alpha's 4-way stick filter (cps_rw.cpp, CpsRwGetInp) - MAME PORT_4WAY */
	Ghouls = (g->quirks & ZZC_Q_4WAY) ? 1 : 0;
	Cps1DisableBgHi = (g->quirks & ZZC_Q_NO_BGHI) ? 1 : 0;	/* FB Alpha MercsInit */
	/* FB Alpha nMaxPlayers (CpsRwGetInp applies its opposite-direction filter to P3/P4) */
	nMaxPlayers = (g->ports == ZZC_PORTS_CPS1_4P) ? 4 : (g->ports == ZZC_PORTS_CPS1_3P) ? 3 : 2;
	if (g->ports == ZZC_PORTS_QSOUND)			/* P3/P4 at 0xF1C001/3 (CpsInpc001/c003) */
		nMaxPlayers = (g->players >= 4) ? 4 : (g->players == 3) ? 3 : 2;

	SetCpsBId(g->cps_b_id, stars);
	SetGfxMapper(g->mapper);

	return 0;
}
