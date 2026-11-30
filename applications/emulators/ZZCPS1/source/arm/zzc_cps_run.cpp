/*
 * zzc_cps_run.cpp - CPS-1 machine control for ZZCPS-1: init, reset, one frame, draw, diagnostics.
 * Replaces FB Alpha's cps_run.cpp, ps.cpp and the generic part of d_cps1.cpp.
 *
 * Frame model (FBNeo's current Cps1Frame, which follows MAME): an emulated frame runs from the
 * START OF VBLANK (line 240) to the next one.
 *     frame start : assert IRQ2 (vblank interrupt, auto-acknowledged)
 *     ...           run the 68000 for one frame of cycles, in slices, with the sound board
 *                   brought up to date after every slice and before every sound latch write
 *     frame end   : latch the CPS registers and the sprite list (the hardware and MAME buffer
 *                   the sprites for one frame: the list latched now is drawn at the NEXT vblank)
 * The picture is composed right after the frame end, from that latched state, only when the
 * launcher has authorised a buffer (zzc_video.c) - skipping a render never disturbs the latch.
 *
 * FB Alpha 2012 used 259 scanlines, latched the sprites at line 16 and raised the interrupt in
 * the middle of its frame. Timing here comes from the crystals: 10 MHz, 262 lines, 59.637 Hz.
 *
 * Derived from FB Alpha 2012 / FBNeo cps_run.cpp. ASCII only.
 */
#include "cps.h"
#include "zzc.h"

extern "C" void zzc_sek_publish(void);
extern "C" void zzc_sek_note_bad(int is_write, UINT32 a);
extern "C" void zzc_burn_arena_reset(void);
extern "C" UINT32 zzc_sek_reg_a7(void);
extern UINT32 ZzcProfObjCycles, ZzcProfPalCycles, ZzcStarsDrawn, ZzcLayerOrder, ZzcDrawMask;
extern UINT32 ZzcPalUpdates, ZzcPalNonBlack;
extern UINT32 *ZzcPalARGB;

/* --- globals FB Alpha keeps in cps_run.cpp / ps.cpp ------------------------------------------ */
UINT8 CpsReset = 0;
UINT8 Cpi01A = 0, Cpi01C = 0, Cpi01E = 0;
INT32 CpsDrawSpritesInReverse = 0;
INT32 nIrqLine50, nIrqLine52;
INT32 nCpsNumScanlines = 262;			/* set from the catalog by zzc_machine_init() */
INT32 Cps1VBlankIRQLine = 2;
UINT8 PsndCode = 0, PsndFade = 0;			/* sound latches read by the Z80 at 0xF008 / 0xF00A */

/* --- ZZCPS-1 state ------------------------------------------------------------------------- */
#define ZZC_SLICES 10							/* as ZZRastan: ~600 sound/pump updates per second */

static INT32  nCpsCyclesExtra;
static UINT64 g_m68k_abs;						/* 68000 cycles emulated before the current frame */
static UINT32 g_prof_m68k_pmu;
static UINT32 g_stat_reg_writes, g_stat_port_reads, g_stat_sndcmd, g_stat_sndcmd_last, g_stat_sndfade;
static UINT32 g_last_pc, g_same_pc_frames;
static int    g_machine_ready;

extern "C" zzc_u32 g_zzc_snd_pmu_nested;	/* PMU cycles spent inside zzc_snd_sync() (zzc_sound.c) */

inline static UINT64 Z80ClockFor(UINT64 m68k_cycles)
{
	return (m68k_cycles * (UINT64)g_zzc_game->z80_hz) / (UINT64)g_zzc_game->m68k_hz;
}

/* cps_rw.cpp calls this just before it stores a new sound code or fade value: bring the Z80 up
   to the 68000's present time first, exactly as FB Alpha does. The argument (cycles into the
   frame, computed from rounded per-frame counts) is ignored in favour of the absolute clock. */
INT32 PsndSyncZ80(INT32)
{
	/* the QSound Z80 always runs - its shared RAM is part of the game's own state */
	if (Cps1Qs || (!(ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_SOUND) && ZZC_SH(ZZC_SH_SND_ENABLE)))
		zzc_snd_sync(Z80ClockFor(g_m68k_abs + (UINT64)(UINT32)SekTotalCycles()));
	return 0;
}

/* the 68000 handlers of the QSound shared RAM (cps_mem.cpp) call this before every access,
   as FB Alpha's qs.cpp does: the Z80 is brought up to the 68000's present time. */
void QsndSyncZ80()
{
	PsndSyncZ80(0);
}

/* FB Alpha cps_run.cpp qsound_eeprom_interface (93C46 as 128 x 8 bits) */
static const eeprom_interface zzc_qsound_eeprom_interface =
{
	7,		/* address bits */
	8,		/* data bits */
	"0110",	/*  read command */
	"0101",	/* write command */
	"0111",	/* erase command */
	0,
	0,
	0,
	0
};

/* FB Alpha cps_run.cpp cps2_eeprom_interface, used for Pang! 3 (93C46 as 64 x 16 bits) */
static const eeprom_interface zzc_pang3_eeprom_interface =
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

/* --- handler 0 wrappers: keep cps_rw.cpp untouched, add the A1 diagnostics around it --------- */
static UINT8 __fastcall ZzcReadByte(UINT32 a)
{
	if ((a & 0xFF8000) == 0x800000)
		g_stat_port_reads++;
	else if (!(Cps1Qs && a >= 0xF1C000 && a <= 0xF1C007))	/* QSound board ports */
		zzc_sek_note_bad(0, a);
	return CpsReadByte(a);
}

static void __fastcall ZzcWriteByte(UINT32 a, UINT8 d)
{
	if ((a & 0xFF8000) == 0x800000) {
		UINT32 ia = a & 0x1FF;
		if (ia >= 0x100) {
			g_stat_reg_writes++;
			if (ia == 0x181) { g_stat_sndcmd++; g_stat_sndcmd_last = d; }
			if (ia == 0x189) g_stat_sndfade++;
		}
	} else if (!(Cps1Qs && a >= 0xF1C004 && a <= 0xF1C007)) {	/* coin control 2, EEPROM */
		zzc_sek_note_bad(1, a);
	}
	CpsWriteByte(a, d);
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
	if (CpsMemInit())					/* video RAM, work RAM, registers; 68000 memory map */
		return 1;
	/* same handlers as CpsMemInit installed, with the diagnostics wrapped around the bytes */
	SekSetReadByteHandler(0, ZzcReadByte);
	SekSetWriteByteHandler(0, ZzcWriteByte);

	if (Cps1Qs)
		EEPROMInit(&zzc_qsound_eeprom_interface);	/* cells erased (no .nv file) */
	else if (PangEEP)
		EEPROMInit(&zzc_pang3_eeprom_interface);	/* Pang! 3 */
	ZZC_SH(ZZC_SH_EEPROM_SIZE) = (Cps1Qs || PangEEP) ? (UINT32)g_zzc_game->eeprom * 2u : 0u;

	CpsRwInit();
	if (CpsPalInit())
		return 1;
	if (CpsObjInit())
		return 1;
	if (zzc_snd_init())					/* Z80 + YM2151 + MSM6295 */
		return 1;

	DrawFnInit();
	Cps1VBlankIRQLine = 2;

	g_stat_reg_writes = g_stat_port_reads = 0;
	g_stat_sndcmd = g_stat_sndcmd_last = g_stat_sndfade = 0;
	g_machine_ready = 1;
	return 0;
}

extern "C" int zzc_machine_reset(void)
{
	if (!g_machine_ready)
		return 1;

	if (Cps1Qs || PangEEP)
		EEPROMReset();					/* FB Alpha DrvReset */
	SekOpen(0);
	SekReset();
	SekClose();
	zzc_snd_reset_z80();

	nCpsCyclesExtra = 0;
	g_m68k_abs = 0;
	nCurrentFrame = 0;
	PsndCode = 0; PsndFade = 0;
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
   picture is shown in another orientation than the game's own (the forced-rotation test):
   with the picture turned 90 degrees clockwise, the game's "up" is on the right of the screen. */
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

/* The player words of the shared block (same bits for every game) -> the ports of this board.
   ZZC_PORTS_CPS1_2P (FB Alpha CpsInp000/001/018, MAME IN0/IN1):
     0x800001 player 1 : R L D U B1 B2 B3       0x800000 player 2 : same bits
     0x800018 system   : coin 1, coin 2, service, -, start 1, start 2
   3 and 4 players: below (A2b, A2c). SF2 kicks: refused at ROM_BEGIN until A3. */
static void LatchInputs(void)
{
	UINT32 rot = zzc_video_input_rotation();
	UINT32 p1 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P1), rot), p2 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P2), rot);
	UINT32 sys = ZZC_SH(ZZC_SH_INPUT_SYS), port18 = 0;
	INT32 i;

	if (p1 & ZZC_IN_COIN)  port18 |= 0x01;
	if (p2 & ZZC_IN_COIN)  port18 |= 0x02;
	if (sys & ZZC_SYS_SERVICE) port18 |= 0x04;
	if (p1 & ZZC_IN_START) port18 |= 0x10;
	if (p2 & ZZC_IN_START) port18 |= 0x20;
	/* FB Alpha keeps one byte per switch and packs them in CpsRwGetInp(); the ports are read
	   inverted (active low), so the shared words are active HIGH. */
	for (i = 0; i < 7; i++) {
		CpsInp001[i] = (UINT8)((p1 >> i) & 1);		/* 0x800001: player 1 */
		CpsInp000[i] = (UINT8)((p2 >> i) & 1);		/* 0x800000: player 2 */
	}
	CpsInp001[7] = 0; CpsInp000[7] = 0;
	/* quiz games (FB Alpha QadInputList) and the CPS Changer (SfzchInputList): button 4 on
	   bit 7 of the player ports - ZZC_IN_B4 is bit 7 of the shared word */
	if (g_zzc_game->ports == ZZC_PORTS_CPS1_4B || g_zzc_game->ports == ZZC_PORTS_CHANGER) {
		CpsInp001[7] = (UINT8)((p1 >> 7) & 1);
		CpsInp000[7] = (UINT8)((p2 >> 7) & 1);
	}
	/* CPS Changer (MAME INPUT_PORTS sfzch, IN0 at 0x800018): no coin and no service;
	   bit 0/1 = button 5 of P1/P2, 2/3 = select of P1/P2 (unused here), 4/5 = start 1/2,
	   6/7 = button 6 of P1/P2 */
	if (g_zzc_game->ports == ZZC_PORTS_CHANGER) {
		port18 = 0;
		if (p1 & ZZC_IN_B5)    port18 |= 0x01;
		if (p2 & ZZC_IN_B5)    port18 |= 0x02;
		if (p1 & ZZC_IN_START) port18 |= 0x10;
		if (p2 & ZZC_IN_START) port18 |= 0x20;
		if (p1 & ZZC_IN_B6)    port18 |= 0x40;
		if (p2 & ZZC_IN_B6)    port18 |= 0x80;
	}
	/* player 3 (Mercs; King of Dragons, Knights later) at 0x800177, FB Alpha MercsInputList:
	   bits 0-5 = right left down up button1 button2, bit 6 = coin, bit 7 = start */
	if (g_zzc_game->ports == ZZC_PORTS_CPS1_3P || g_zzc_game->ports == ZZC_PORTS_CPS1_4P) {
		UINT32 p3 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P3), rot);
		for (i = 0; i < 6; i++) CpsInp177[i] = (UINT8)((p3 >> i) & 1);
		CpsInp177[6] = (UINT8)((p3 & ZZC_IN_COIN) ? 1 : 0);
		CpsInp177[7] = (UINT8)((p3 & ZZC_IN_START) ? 1 : 0);
	}
	/* player 4 (Captain Commando) at 0x800179, FB Alpha CaptcommInputList, same bits.
	   The launcher keeps players 3 and 4 at rest (two players on an Amiga). */
	/* Street Fighter II, buttons 4-6 (kicks) of both players on one port, FB Alpha
	   Sf2InputList: bits 0-2 = player 1 weak / medium / strong kick, bits 4-6 = player 2.
	   0x800177 on most boards, 0x8001FD on the CPS-B-18 ones (sf2ee, sf2ue; FBNeo). */
	if (g_zzc_game->ports == ZZC_PORTS_CPS1_6B || g_zzc_game->ports == ZZC_PORTS_CPS1_6B_1FD) {
		UINT8 *kp = (g_zzc_game->ports == ZZC_PORTS_CPS1_6B) ? CpsInp177 : CpsInp1fd;
		for (i = 0; i < 3; i++) {
			kp[i]     = (UINT8)((p1 >> (7 + i)) & 1);	/* ZZC_IN_B4..B6 = bits 7-9 */
			kp[4 + i] = (UINT8)((p2 >> (7 + i)) & 1);
		}
		kp[3] = 0; kp[7] = 0;
	}
	/* QSound boards, P3 / P4 at 0xF1C001 / 0xF1C003 (FB Alpha WofInputList,
	   SlammastInputList: CpsInpc001 / CpsInpc003, same bits as 0x800177). Slam Masters: the
	   third button of P3 / P4 is bit 7 of the P1 / P2 ports (MAME INPUT_PORTS slammast). */
	if (g_zzc_game->ports == ZZC_PORTS_QSOUND && g_zzc_game->players >= 3) {
		UINT32 p3 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P3), rot);
		for (i = 0; i < 6; i++) CpsInpc001[i] = (UINT8)((p3 >> i) & 1);
		CpsInpc001[6] = (UINT8)((p3 & ZZC_IN_COIN) ? 1 : 0);
		CpsInpc001[7] = (UINT8)((p3 & ZZC_IN_START) ? 1 : 0);
		if (g_zzc_game->players >= 4) {
			UINT32 p4 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P4), rot);
			for (i = 0; i < 6; i++) CpsInpc003[i] = (UINT8)((p4 >> i) & 1);
			CpsInpc003[6] = (UINT8)((p4 & ZZC_IN_COIN) ? 1 : 0);
			CpsInpc003[7] = (UINT8)((p4 & ZZC_IN_START) ? 1 : 0);
			if (g_zzc_game->buttons_wired >= 3) {
				CpsInp001[7] = (UINT8)((p3 & ZZC_IN_B3) ? 1 : 0);
				CpsInp000[7] = (UINT8)((p4 & ZZC_IN_B3) ? 1 : 0);
			}
		}
	}
	if (g_zzc_game->ports == ZZC_PORTS_CPS1_4P) {
		UINT32 p4 = RotateDirs(ZZC_SH(ZZC_SH_INPUT_P4), rot);
		for (i = 0; i < 6; i++) CpsInp179[i] = (UINT8)((p4 >> i) & 1);
		CpsInp179[6] = (UINT8)((p4 & ZZC_IN_COIN) ? 1 : 0);
		CpsInp179[7] = (UINT8)((p4 & ZZC_IN_START) ? 1 : 0);
	}
	for (i = 0; i < 8; i++)
		CpsInp018[i] = (UINT8)((port18 >> i) & 1);	/* 0x800018: coins, start, service */
	/* DIP switches: the shared slots hold the RAW port values; CpsReadPort returns ~Cpi01x. */
	Cpi01A = (UINT8)~ZZC_SH(ZZC_SH_DIP_A);
	Cpi01C = (UINT8)~ZZC_SH(ZZC_SH_DIP_B);
	Cpi01E = (UINT8)~ZZC_SH(ZZC_SH_DIP_C);

	CpsRwGetInp();
}

extern "C" void zzc_machine_frame(void)
{
	INT32 i, nNext;
	int sound_on = !(ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_SOUND) && ZZC_SH(ZZC_SH_SND_ENABLE);

	LatchInputs();

	SekOpen(0);
	SekNewFrame();
	SekIdle(nCpsCyclesExtra);			/* cycles the previous frame ran past its end */

	SekSetIRQLine(Cps1VBlankIRQLine, SEK_IRQSTATUS_AUTO);	/* vblank: the frame starts at line 240 */

	for (i = 0; i < ZZC_SLICES; i++) {
		UINT32 t0, nested0;

		nNext = (INT32)(((INT64)(i + 1) * nCpsCycles) / ZZC_SLICES);

		t0 = zzc_pmu_cycles();
		nested0 = g_zzc_snd_pmu_nested;
		SekRun(nNext - SekTotalCycles());
		/* time inside CycloneRun minus the sound board time spent in latch-write syncs */
		g_prof_m68k_pmu += (zzc_pmu_cycles() - t0) - (g_zzc_snd_pmu_nested - nested0);

		if (sound_on || Cps1Qs)
			zzc_snd_sync(Z80ClockFor(g_m68k_abs + (UINT64)(UINT32)SekTotalCycles()));
		zzc_audio_pump();
	}

	/* Next vblank: latch the registers and the sprite list. */
	memcpy(CpsSaveReg[0], CpsReg, 0x100);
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

/* Sprites in the list the game is building (same end and blank rules as CpsObjGet). */
static UINT32 CountObjects(void)
{
	INT32 nOff = BURN_ENDIAN_SWAP_INT16(*((UINT16 *)(CpsReg + 0x00))) << 8;
	UINT8 *Get;
	UINT32 n = 0;
	INT32 i;

	nOff &= 0xfff800;
	Get = CpsFindGfxRam(nOff, 0x800);
	if (!Get)
		return 0xFFFFFFFFu;				/* the object base register points outside gfx RAM */
	for (i = 0; i < 0x100; i++, Get += 8) {
		UINT16 *ps = (UINT16 *)Get;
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
	ZZC_SH(ZZC_SH_CPSA_STAR1_XY)  = (Reg16(r, 0x18) << 16) | Reg16(r, 0x1A);
	ZZC_SH(ZZC_SH_CPSA_STAR2_XY)  = (Reg16(r, 0x1C) << 16) | Reg16(r, 0x1E);
	ZZC_SH(ZZC_SH_CPSA_VIDEOCTRL) = (Reg16(r, 0x20) << 16) | Reg16(r, 0x22);
	ZZC_SH(ZZC_SH_CPSB_LAYERCTRL) = Reg16(r, nCpsLcReg);
	ZZC_SH(ZZC_SH_CPSB_PRIO01)    = (Reg16(r, MaskAddr[1]) << 16) | Reg16(r, MaskAddr[0]);
	ZZC_SH(ZZC_SH_CPSB_PRIO23)    = (Reg16(r, MaskAddr[3]) << 16) | Reg16(r, MaskAddr[2]);
	ZZC_SH(ZZC_SH_CPSB_PALCTRL)   = (UINT32)r[nCpsPalCtrlReg];
	ZZC_SH(ZZC_SH_CPS_REG_WRITES) = g_stat_reg_writes;
	ZZC_SH(ZZC_SH_PAL_UPDATES)    = ZzcPalUpdates;
	ZZC_SH(ZZC_SH_PAL_NONBLACK)   = ZzcPalNonBlack;
	ZZC_SH(ZZC_SH_SNDCMD_WRITES)  = g_stat_sndcmd;
	ZZC_SH(ZZC_SH_SNDCMD_LAST)    = g_stat_sndcmd_last;
	ZZC_SH(ZZC_SH_SNDFADE_WRITES) = g_stat_sndfade;
	ZZC_SH(ZZC_SH_PORT_READS)     = g_stat_port_reads;
	ZZC_SH(ZZC_SH_OBJ_COUNT)      = CountObjects();
	ZZC_SH(ZZC_SH_STARS_DRAWN)    = ZzcStarsDrawn;
	ZZC_SH(ZZC_SH_LAYER_ORDER)    = ZzcLayerOrder;
	ZZC_SH(ZZC_SH_DRAW_MASK)      = ZzcDrawMask;
	if (Cps1Qs || PangEEP) {				/* A6.1 */
		ZZC_SH(ZZC_SH_EEPROM_READS)  = zzc_eeprom_stat(0);
		ZZC_SH(ZZC_SH_EEPROM_CELLS)  = zzc_eeprom_stat(1);
		ZZC_SH(ZZC_SH_EEPROM_CMDS)   = zzc_eeprom_stat(2);
		ZZC_SH(ZZC_SH_EEPROM_CLOCKS) = zzc_eeprom_stat(3);
	}
}
