/*
 * zzc_cps_run.cpp - CPS-2 machine control for ZZCPS-2: init, reset, one frame, draw, diagnostics.
 * Replaces FB Alpha's cps_run.c (CPS-2 core) and the generic part of d_cps2.c.
 *
 * Frame model: FBNeo's current Cps2Frame / CpsRunRasterFrame (finalburnneo/FBNeo b4547931,
 * cps_run.cpp), which follows MAME: an emulated frame runs from the START OF VBLANK (line 240) to
 * the next one, scanline by scanline, with the CPS-B-21 raster counters:
 *     line 240 : vblank interrupt (IRQ 2; IRQ 6 if a raster interrupt falls on the same line), the
 *                0x400000 registers are latched
 *     line 16  : the latched 0x400000 registers become the ones used to draw
 *     any line : counters #1 / #2 reloaded at line 0 and decremented every line; IRQ 4 when one
 *                reaches 0, 2 x counter #3 pixels into the line; the CPS registers are saved and a
 *                new raster slice starts (drawn with its own scroll registers)
 *     frame end: the sprite list is latched (drawn at the next vblank, as the hardware buffers it)
 * The sound board is brought up to date every ZZC_LINES_PER_SYNC lines and before every access
 * to the QSound shared RAM; the picture is composed afterwards, only when the launcher has
 * authorised a buffer (zzc_video.c).
 *
 * FB Alpha 2012 used 259 lines and scheduled the raster interrupts from the register values.
 * Derived from FBNeo / FB Alpha 2012 cps_run.cpp and ZZCPS-1 1.0 zzc_cps_run.cpp. ASCII only.
 */
#include "cps.h"
#include "zzc.h"

extern "C" void zzc_sek_publish(void);
extern "C" void zzc_sek_note_bad(int is_write, UINT32 a);
extern "C" void zzc_burn_arena_reset(void);
extern "C" UINT32 zzc_sek_reg_a7(void);
extern UINT32 ZzcProfObjCycles, ZzcProfPalCycles, ZzcStarsDrawn, ZzcLayerOrder, ZzcDrawMask, ZzcRasterSlices;
extern UINT32 ZzcPalUpdates, ZzcPalNonBlack;
extern UINT32 *ZzcPalARGB;

/* --- globals FB Alpha keeps in cps_run.c ----------------------------------------------------- */
UINT8 CpsReset = 0;
UINT8 Cpi01A = 0, Cpi01C = 0, Cpi01E = 0;
INT32 CpsDrawSpritesInReverse = 0;
INT32 nIrqLine50, nIrqLine52;
INT32 nCpsNumScanlines = 262;			/* set from the catalog by zzc_machine_init() */
UINT8 PsndCode = 0, PsndFade = 0;			/* latches of the CPS-1 sound board path of zzc_sound.c (unused on CPS-2) */

/* --- ZZCPS-2 state ------------------------------------------------------------------------- */
#define ZZC_LINES_PER_SYNC 26					/* ~10 sound / pump updates per frame, as ZZCPS-1 */

static INT32  nCpsCyclesExtra;
static UINT64 g_m68k_abs;						/* 68000 cycles emulated before the current frame */
static UINT32 g_prof_m68k_pmu;
static UINT32 g_stat_reg_writes, g_stat_port_reads, g_stat_sndcmd, g_stat_raster_irqs;
static UINT32 g_last_pc, g_same_pc_frames;
static int    g_machine_ready;

extern "C" zzc_u32 g_zzc_snd_pmu_nested;	/* PMU cycles spent inside zzc_snd_sync() (zzc_sound.c) */

inline static UINT64 Z80ClockFor(UINT64 m68k_cycles)
{
	return (m68k_cycles * (UINT64)g_zzc_game->z80_hz) / (UINT64)g_zzc_game->m68k_hz;
}

static void SyncSound(void)
{
	/* the QSound Z80 always runs: its shared RAM is part of the game's own state */
	zzc_snd_sync(Z80ClockFor(g_m68k_abs + (UINT64)(UINT32)SekTotalCycles()));
}

/* cps_mem.cpp calls this before every access to the QSound shared RAM (FB Alpha qs.c): the Z80
   is brought up to the 68000's present time. */
void QsndSyncZ80()
{
	SyncSound();
}

/* FB Alpha 2012 / FBNeo cps_run.cpp cps2_eeprom_interface (93C46 as 64 x 16 bits) */
static const eeprom_interface zzc_cps2_eeprom_interface =
{
	6,		/* address bits */
	16,		/* data bits */
	"0110",	/*  read command */
	"0101",	/* write command */
	"0111",	/* erase command */
	0,
	0,
	0,
	0
};

/* --- CPS-B-21 raster counters: FBNeo cps_run.cpp (b4547931), as in MAME --------------------- */
static const INT32 nFirstLine = 0x10;			/* the first scanline of the display */
static INT32 nInterrupt;
static UINT16 nRasterCounter[3], nRasterReload[3];
static INT32 nRasterLineCycles;					/* cycle at which the current line started */

static INT32 CpsLineCycles(INT32 nFrameLine)
{
	return (INT32)((INT64)nFrameLine * nCpsCycles / nCpsNumScanlines);
}

UINT16 CpsRasterRead(INT32 nReg)
{
	if (nReg == 2) {
		INT32 nLineLen = CpsLineCycles(1);
		INT32 nHPos = (nLineLen > 0) ? (INT32)((INT64)(SekTotalCycles() - nRasterLineCycles) * 512 / nLineLen) : 0;
		if (nHPos < 0) nHPos = 0;
		if (nHPos > 511) nHPos = 511;
		return (UINT16)((((nRasterCounter[2] - nHPos / 2) << 1) & 0x1fe) | (BURN_ENDIAN_SWAP_INT16(*((UINT16*)(CpsReg + 0x4E))) & 1));
	}

	return nRasterCounter[nReg] & 0x1ff;
}

void CpsRasterWrite(INT32 nReg, UINT16 d)
{
	if (nReg == 2) {
		nRasterReload[2] = (d >> 1) & 0xff;
		return;
	}

	nRasterReload[nReg] = d & 0x1ff;
	if (d & 0x8000) {
		nRasterCounter[nReg] = nRasterReload[nReg];
	}
}

static void CpsRasterReset()
{
	nRasterCounter[0] = nRasterCounter[1] = nRasterCounter[2] = 0;
	nRasterReload[0] = nRasterReload[1] = 0x1ff;
	nRasterReload[2] = 0;
}

/* Start a scanline: clock the counters, returns true if a raster irq is due on this line */
static bool CpsRasterClock(INT32 nLine)
{
	bool bIrq = false;

	for (INT32 i = 0; i < 2; i++) {
		if (nLine == 0) {
			nRasterCounter[i] = nRasterReload[i];
		} else {
			nRasterCounter[i] = (nRasterCounter[i] - 1) & 0x1ff;
		}
		if (nRasterCounter[i] == 0) bIrq = true;
	}
	nRasterCounter[2] = nRasterReload[2];

	return bIrq;
}

static void CopyCpsReg(INT32 i)
{
	memcpy(CpsSaveReg[i], CpsReg, 0x0100);
}

/* The irq ends the current slice with the registers as they are now, the new one starts at nLine */
static void CpsRasterSplit(INT32 nLine)
{
	INT32 nStart = nLine - nFirstLine;
	if (nStart > 0 && nStart < 224 && nInterrupt < MAX_RASTER - 1) {
		CopyCpsReg(nInterrupt);
		nInterrupt++;
		nRasterline[nInterrupt] = nStart;
	}
}

/* At VBL, latch the F-regs. Don't make them active yet (FBNeo LatchCpsFrg / UnLatchCpsFrg) */
static void LatchCpsFrg()   { memcpy(CpsSaveFrg[1], CpsFrg, 0x0010); }
static void UnLatchCpsFrg() { memcpy(CpsSaveFrg[0], CpsSaveFrg[1], 0x0010); }

/* --- handler 0 wrappers: keep cps_rw.cpp untouched, add the diagnostics around it --------- */
static UINT8 __fastcall ZzcReadByte(UINT32 a)
{
	if ((a & 0xFF8000) == 0x800000)
		g_stat_port_reads++;
	else if (a != 0x664001 && (a & 0xFFFFF0) != 0x400000)
		zzc_sek_note_bad(0, a);
	return CpsReadByte(a);
}

static void __fastcall ZzcWriteByte(UINT32 a, UINT8 d)
{
	if ((a & 0xFF8000) == 0x800000) {
		if ((a & 0x1FF) >= 0x100)
			g_stat_reg_writes++;
	} else if (a != 0x664001 && (a & 0xFFFFF0) != 0x400000) {
		zzc_sek_note_bad(1, a);
	}
	CpsWriteByte(a, d);
}

/* 0x700000-0x701FFF: write-only window onto the object bank being DISPLAYED, the one the
   68000 does not see at 0x708000 (MAME cps2.cpp: cps2_objram_w<0>; FBNeo cps_mem.cpp: handler 4).
   FB Alpha 2012 left the range unmapped, so those writes were dropped (Super Street Fighter II
   Turbo writes about 1800 bytes per second there, Eco Fighters a few). The bank is the one CpsObjGet() latches: CpsRam708 + ((bank ^ 1) << 15).
   Words are kept in host order and a byte lives at offset ^ 1, as in every Sek memory page. */
static UINT32 g_stat_objwin_bytes;

static void __fastcall ZzcObjWindowWriteByte(UINT32 a, UINT8 d)
{
	g_stat_objwin_bytes++;
	CpsRam708[(((nCpsObjectBank ^ 1) << 15) + (a & 0x1FFF)) ^ 1] = d;
}

static void __fastcall ZzcObjWindowWriteWord(UINT32 a, UINT16 d)
{
	g_stat_objwin_bytes += 2;
	*((UINT16 *)(CpsRam708 + ((nCpsObjectBank ^ 1) << 15) + (a & 0x1FFE))) = d;
}

/* ------------------------------------------------------------------------------------------ */
extern "C" int zzc_machine_init(void)
{
	g_machine_ready = 0;
	zzc_burn_arena_reset();

	nCpsNumScanlines = (INT32)g_zzc_game->vtotal;
	if (CpsInit())						/* board data from the decoded ROM store */
		return 1;

	SekInit(0, 0x68000);
	if (CpsMemInit())					/* video / work / object RAM, registers; 68000 memory map */
		return 1;
	/* same handlers as CpsMemInit installed, with the diagnostics wrapped around the bytes */
	SekSetReadByteHandler(0, ZzcReadByte);
	SekSetWriteByteHandler(0, ZzcWriteByte);
	/* the window onto the displayed object bank (reads stay unmapped, as on the board) */
	SekMapHandler(4, 0x700000, 0x701FFF, SM_WRITE);
	SekSetWriteByteHandler(4, ZzcObjWindowWriteByte);
	SekSetWriteWordHandler(4, ZzcObjWindowWriteWord);

	EEPROMInit(&zzc_cps2_eeprom_interface);	/* cells erased (no .nv file yet) */
	ZZC_SH(ZZC_SH_EEPROM_SIZE) = (UINT32)g_zzc_game->eeprom * 2u;

	CpsRwInit();
	if (CpsPalInit())
		return 1;
	if (CpsObjInit())
		return 1;
	if (zzc_snd_init())					/* Z80 + QSound */
		return 1;

	DrawFnInit();

	g_stat_reg_writes = g_stat_port_reads = g_stat_sndcmd = g_stat_raster_irqs = 0;
	g_stat_objwin_bytes = 0;
	g_machine_ready = 1;
	return 0;
}

extern "C" int zzc_machine_reset(void)
{
	if (!g_machine_ready)
		return 1;

	EEPROMReset();						/* FBNeo DrvReset */
	SekOpen(0);
	SekReset();
	SekClose();
	zzc_snd_reset_z80();
	CpsRasterReset();
	SekOpen(0);
	CpsMapObjectBanks(0);				/* CPS-2 uses Object Banks */
	SekClose();

	nCpsCyclesExtra = 0;
	g_m68k_abs = 0;
	nCurrentFrame = 0;
	g_prof_m68k_pmu = 0;
	g_last_pc = 0xFFFFFFFFu;
	g_same_pc_frames = 0;
	ZZC_SH(ZZC_SH_PCTRACE_COUNT) = 0;

	/* The reset vectors published by zzc_rom_commit() must be what the CPU really loaded. */
	if ((UINT32)SekGetPC(0) != ZZC_SH(ZZC_SH_RESET_PC) || zzc_sek_reg_a7() != ZZC_SH(ZZC_SH_RESET_SSP))
		return 1;
	return 0;
}

/* Joystick directions as the player sees them -> as the game reads them. Non-zero only when the
   picture is shown in another orientation than the game's own: with the picture turned 90
   degrees clockwise, the game's "up" is on the right of the screen. */
static UINT32 RotateDirs(UINT32 w, UINT32 deg)
{
	UINT32 r = w & ZZC_IN_RIGHT, l = w & ZZC_IN_LEFT, d = w & ZZC_IN_DOWN, u = w & ZZC_IN_UP, o;
	o = w & ~ZZC_IN_DIRS;
	switch (deg) {
	case 90:  if (r) o |= ZZC_IN_UP;    if (u) o |= ZZC_IN_LEFT;  if (l) o |= ZZC_IN_DOWN;  if (d) o |= ZZC_IN_RIGHT; break;
	case 180: if (r) o |= ZZC_IN_LEFT;  if (u) o |= ZZC_IN_DOWN;  if (l) o |= ZZC_IN_RIGHT; if (d) o |= ZZC_IN_UP;    break;
	case 270: if (r) o |= ZZC_IN_DOWN;  if (u) o |= ZZC_IN_RIGHT; if (l) o |= ZZC_IN_UP;    if (d) o |= ZZC_IN_LEFT;  break;
	default:  return w;
	}
	return o;
}

/* The player words of the shared block (same bits for every game) -> the CPS-2 ports
   (MAME cps2.cpp INPUT_PORTS cps2_2p4b / cps2_2p6b, FB Alpha 2012 d_cps2.c input lists):
     0x804001 (IN0 low)  player 1 : R L D U B1 B2 B3 B4      0x804000 (IN0 high) player 2: same
     0x804011 (IN1 low)  6 buttons: P1 B4 B5 B6 on bits 0-2, P2 B4 B5 on bits 4-5
     0x804020 (IN2 high) start 1 / 2 bits 0-1, coin 1 / 2 bits 4-5, 6 buttons: P2 B6 on bit 6
     0x804021 (IN2 low)  bit 1 test (service mode), bit 2 service coin, bit 0 = EEPROM data out
   FB Alpha keeps one byte per switch and packs them in CpsRwGetInp(); the ports are read
   inverted (active low), so the shared words are active HIGH. */
static void LatchInputs(void)
{
	UINT32 rot = zzc_video_input_rotation();
	UINT32 p1 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P1), rot), p2 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P2), rot);
	UINT32 sys = ZZC_SH(ZZC_SH_INPUT_SYS);
	int six = (g_zzc_game->ports == ZZC_PORTS_CPS2_6B);
	INT32 btn = g_zzc_game->buttons;
	/* only the buttons the game uses reach its ports (MAME IPT_UNUSED lines stay released):
	   IN0 bits 4-7 = B1-B4 (B1-B3 on the 6-button board, whose B4-B6 are in IN1 / IN2) */
	INT32 i, nb = 4 + (six ? (btn < 3 ? btn : 3) : (btn < 4 ? btn : 4));

	for (i = 0; i < 8; i++) {
		CpsInp001[i] = (UINT8)((i < nb) ? ((p1 >> i) & 1) : 0);	/* bit 7 = B4 on the 4-button boards */
		CpsInp000[i] = (UINT8)((i < nb) ? ((p2 >> i) & 1) : 0);
		CpsInp011[i] = 0;
		CpsInp020[i] = 0;
		CpsInp021[i] = 0;
	}
	if (six) {												/* Cyberbots: B4 only */
		CpsInp011[0] = (UINT8)((btn >= 4 && (p1 & ZZC_IN_B4)) ? 1 : 0);
		CpsInp011[1] = (UINT8)((btn >= 5 && (p1 & ZZC_IN_B5)) ? 1 : 0);
		CpsInp011[2] = (UINT8)((btn >= 6 && (p1 & ZZC_IN_B6)) ? 1 : 0);
		CpsInp011[4] = (UINT8)((btn >= 4 && (p2 & ZZC_IN_B4)) ? 1 : 0);
		CpsInp011[5] = (UINT8)((btn >= 5 && (p2 & ZZC_IN_B5)) ? 1 : 0);
		CpsInp020[6] = (UINT8)((btn >= 6 && (p2 & ZZC_IN_B6)) ? 1 : 0);
	}
	CpsInp020[0] = (UINT8)((p1 & ZZC_IN_START) ? 1 : 0);
	CpsInp020[1] = (UINT8)((p2 & ZZC_IN_START) ? 1 : 0);
	CpsInp020[4] = (UINT8)((p1 & ZZC_IN_COIN) ? 1 : 0);
	CpsInp020[5] = (UINT8)((p2 & ZZC_IN_COIN) ? 1 : 0);
	CpsInp021[1] = (UINT8)((sys & ZZC_SYS_TEST) ? 1 : 0);
	CpsInp021[2] = (UINT8)((sys & ZZC_SYS_SERVICE) ? 1 : 0);

	CpsRwGetInp();
}

extern "C" void zzc_machine_frame(void)
{
	INT32 nFrameLine;

	LatchInputs();

	SekOpen(0);
	SekNewFrame();
	SekIdle(nCpsCyclesExtra);			/* cycles the previous frame ran past its end */

	nInterrupt = 0;
	memset(nRasterline, 0, sizeof(nRasterline));

	for (nFrameLine = 0; nFrameLine < nCpsNumScanlines; nFrameLine++) {
		INT32 nLine = (nFrameLine + nFirstLine + 224) % nCpsNumScanlines;
		INT32 nLineEnd = CpsLineCycles(nFrameLine + 1);
		bool bIrq;
		UINT32 t0, nested0;

		nRasterLineCycles = CpsLineCycles(nFrameLine);
		bIrq = CpsRasterClock(nLine);

		if (nLine == nFirstLine + 224) {
			/* raster irq at the same time as vblank: irq6 */
			if (bIrq && nRasterCounter[2] == 0) {
				SekSetIRQLine(6, SEK_IRQSTATUS_AUTO);
				bIrq = false;
			} else {
				SekSetIRQLine(2, SEK_IRQSTATUS_AUTO);
			}
			LatchCpsFrg();
		}
		if (nLine == nFirstLine)
			UnLatchCpsFrg();

		t0 = zzc_pmu_cycles();
		nested0 = g_zzc_snd_pmu_nested;
		if (bIrq) {
			INT32 nIrqCycles = nRasterLineCycles + (INT32)((INT64)nRasterCounter[2] * 2 * CpsLineCycles(1) / 512);
			if (nIrqCycles > SekTotalCycles())
				SekRun(nIrqCycles - SekTotalCycles());
			SekSetIRQLine(4, SEK_IRQSTATUS_AUTO);
			g_stat_raster_irqs++;
			CpsRasterSplit(nLine);
		}
		if (nLineEnd > SekTotalCycles())
			SekRun(nLineEnd - SekTotalCycles());
		/* time inside CycloneRun minus the sound board time spent in shared-RAM syncs */
		g_prof_m68k_pmu += (zzc_pmu_cycles() - t0) - (g_zzc_snd_pmu_nested - nested0);

		if ((nFrameLine % ZZC_LINES_PER_SYNC) == ZZC_LINES_PER_SYNC - 1 || nFrameLine == nCpsNumScanlines - 1) {
			SyncSound();
			zzc_audio_pump();
		}
	}
	CopyCpsReg(nInterrupt);

	/* Next vblank: latch the sprite list (drawn at the next vblank). */
	CpsObjGet();

	nCpsCyclesExtra = SekTotalCycles() - nCpsCycles;
	g_m68k_abs += (UINT64)(UINT32)nCpsCycles;
	SekClose();

	nCurrentFrame++;

	/* PC at the end of each of the first frames, and a "stuck" detector */
	{
		UINT32 pc = (UINT32)SekGetPC(0);
		UINT32 n = ZZC_SH(ZZC_SH_PCTRACE_COUNT);
		if (n < ZZC_PCTRACE_MAX) {
			ZZC_SH(ZZC_SH_PCTRACE0 + n) = pc;
			ZZC_SH(ZZC_SH_PCTRACE_COUNT) = n + 1;
		}
		if (pc == g_last_pc) g_same_pc_frames++; else g_same_pc_frames = 0;
		g_last_pc = pc;
	}
}

extern "C" void zzc_machine_draw(zzc_u16 *index_fb)
{
	pBurnDraw = (UINT8 *)index_fb;
	nBurnPitch = ZZC_SRC_W * 2;
	nBurnBpp = 2;
	CpsDraw();
}

extern "C" const zzc_u32 *zzc_machine_palette(void)
{
	return ZzcPalARGB;
}

extern "C" zzc_u32 zzc_machine_take_obj_cycles(void) { UINT32 v = ZzcProfObjCycles; ZzcProfObjCycles = 0; return v; }
extern "C" zzc_u32 zzc_machine_take_pal_cycles(void) { UINT32 v = ZzcProfPalCycles; ZzcProfPalCycles = 0; return v; }
extern "C" zzc_u32 zzc_machine_take_m68k_cycles_pmu(void) { UINT32 v = g_prof_m68k_pmu; g_prof_m68k_pmu = 0; return v; }

inline static UINT32 Reg16(const UINT8 *base, INT32 off)
{
	return (UINT32)BURN_ENDIAN_SWAP_INT16(*((const UINT16 *)(base + off)));
}

/* Sprites in the bank the game is NOT writing (the one CpsObjGet takes, same end rules). */
static UINT32 CountObjects(void)
{
	UINT8 *Get = CpsRam708 + ((nCpsObjectBank ^ 1) << 15);
	UINT32 n = 0;
	INT32 i;

	for (i = 0; i < 0x400; i++, Get += 8) {
		UINT16 *ps = (UINT16 *)Get;
		if (BURN_ENDIAN_SWAP_INT16(ps[1]) & 0x8000)
			break;
		if (BURN_ENDIAN_SWAP_INT16(ps[3]) >= 0xff00)
			break;
		if ((BURN_ENDIAN_SWAP_INT16(ps[0]) | BURN_ENDIAN_SWAP_INT16(ps[3])) == 0)
			continue;
		n++;
	}
	return n;
}

extern "C" void zzc_machine_publish(void)
{
	const UINT8 *r;

	zzc_sek_publish();
	ZZC_SH(ZZC_SH_M68K_CYCLES) = (UINT32)(g_m68k_abs & 0xFFFFFFFFu);
	ZZC_SH(ZZC_SH_SAME_PC_FRAMES) = g_same_pc_frames;

	if (!g_machine_ready)
		return;

	r = CpsSaveReg[0];
	ZZC_SH(ZZC_SH_CPSA_OBJ)       = Reg16(r, 0x00);
	ZZC_SH(ZZC_SH_CPSA_SCR1)      = Reg16(r, 0x02);
	ZZC_SH(ZZC_SH_CPSA_SCR2)      = Reg16(r, 0x04);
	ZZC_SH(ZZC_SH_CPSA_SCR3)      = Reg16(r, 0x06);
	ZZC_SH(ZZC_SH_CPSA_OTHER)     = Reg16(r, 0x08);
	ZZC_SH(ZZC_SH_CPSA_PAL)       = Reg16(r, 0x0A);
	ZZC_SH(ZZC_SH_CPSA_SCR1_XY)   = (Reg16(r, 0x0C) << 16) | Reg16(r, 0x0E);
	ZZC_SH(ZZC_SH_CPSA_SCR2_XY)   = (Reg16(r, 0x10) << 16) | Reg16(r, 0x12);
	ZZC_SH(ZZC_SH_CPSA_SCR3_XY)   = (Reg16(r, 0x14) << 16) | Reg16(r, 0x16);
	ZZC_SH(ZZC_SH_CPSA_STAR1_XY)  = (Reg16(r, 0x4E) << 16) | Reg16(r, 0x50);	/* CPS-2: raster regs */
	ZZC_SH(ZZC_SH_CPSA_STAR2_XY)  = (UINT32)((CpsSaveFrg[0][4] << 8) | CpsSaveFrg[0][5]);	/* layer / sprite priority */
	ZZC_SH(ZZC_SH_CPSA_VIDEOCTRL) = (Reg16(r, 0x20) << 16) | Reg16(r, 0x22);
	ZZC_SH(ZZC_SH_CPSB_LAYERCTRL) = Reg16(r, nCpsLcReg);
	ZZC_SH(ZZC_SH_CPSB_PRIO01)    = (Reg16(r, MaskAddr[1]) << 16) | Reg16(r, MaskAddr[0]);
	ZZC_SH(ZZC_SH_CPSB_PRIO23)    = (Reg16(r, MaskAddr[3]) << 16) | Reg16(r, MaskAddr[2]);
	ZZC_SH(ZZC_SH_CPSB_PALCTRL)   = (UINT32)r[nCpsPalCtrlReg];
	ZZC_SH(ZZC_SH_CPS_REG_WRITES) = g_stat_reg_writes;
	ZZC_SH(ZZC_SH_PAL_UPDATES)    = ZzcPalUpdates;
	ZZC_SH(ZZC_SH_PAL_NONBLACK)   = ZzcPalNonBlack;
	ZZC_SH(ZZC_SH_SNDCMD_WRITES)  = g_stat_sndcmd;
	ZZC_SH(ZZC_SH_SNDCMD_LAST)    = 0;
	ZZC_SH(ZZC_SH_SNDFADE_WRITES) = 0;
	ZZC_SH(ZZC_SH_PORT_READS)     = g_stat_port_reads;
	ZZC_SH(ZZC_SH_OBJ_COUNT)      = CountObjects();
	ZZC_SH(ZZC_SH_STARS_DRAWN)    = 0;
	ZZC_SH(ZZC_SH_LAYER_ORDER)    = ZzcLayerOrder;
	ZZC_SH(ZZC_SH_DRAW_MASK)      = ZzcDrawMask;
	ZZC_SH(ZZC_SH_EEPROM_READS)   = zzc_eeprom_stat(0);
	ZZC_SH(ZZC_SH_EEPROM_CELLS)   = zzc_eeprom_stat(1);
	ZZC_SH(ZZC_SH_EEPROM_CMDS)    = zzc_eeprom_stat(2);
	ZZC_SH(ZZC_SH_EEPROM_CLOCKS)  = zzc_eeprom_stat(3);
	ZZC_SH(ZZC_SH_RASTER_IRQS)    = g_stat_raster_irqs;
	ZZC_SH(ZZC_SH_RASTER_SLICES)  = ZzcRasterSlices;
	ZZC_SH(ZZC_SH_OBJ_BANK)       = (UINT32)nCpsObjectBank;
	ZZC_SH(ZZC_SH_OBJWIN_BYTES)   = g_stat_objwin_bytes;
}
