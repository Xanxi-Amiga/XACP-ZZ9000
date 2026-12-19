/*
 * zzn_machine.cpp - the Neo Geo board for the ZZNeoGeo Core1 main loop (zzc_main.c).
 *
 * Runs the FBNeo Neo Geo driver of the selected set (fbneo/burn/drv/neogeo, unchanged):
 *   init  : the switches (the driver's defaults, then the launcher's System switch = BIOS and the
 *           two DIP switches of the MVS board) BEFORE the driver's Init, which loads the BIOS the
 *           System switch names; then the driver's Init (memory, ROM loading through BurnLoadRom,
 *           decryption, 68000 and Z80 memory maps, YM2610, clock), after the Exit of the previous
 *           game if any;
 *   frame : the driver's Frame (68000 in slices with its scanline interrupts, Z80 driven by the
 *           YM2610 timers, sound of the frame) with the inputs of the launcher. The driver draws
 *           the picture INSIDE its frame, at the start of the vertical blank, when it is given a
 *           buffer (pBurnDraw): the main loop decides before the frame whether this one is shown;
 *   backup memory: the 64 KiB battery-backed RAM of the MVS board is what the driver gives for
 *           ACB_NVRAM. The launcher keeps it in a file: its bytes are put into the driver right
 *           after Init (the board then starts with them, as FBNeo does with its .nv file) and
 *           read back when the launcher asks.
 *
 * Inputs: the launcher's player and system words (zzc_shared.h, ZZC_IN_*) are routed to the
 * driver's input bytes through the driver's own input list (BurnInputInfo, matched by its "p1 up",
 * "p1 fire 1", "service", "diag" ... names).
 *
 * Original ZZNeoGeo code. ASCII only.
 */
#include "burnint.h"
#include "neogeo.h"
#include "m68000_intf.h"
#include "zzc.h"

extern "C" int zzn_driver_select(const char *name);
extern "C" struct BurnDriver *zzn_driver(void);
extern "C" void zzn_arena_reset(void);
extern "C" UINT32 zzn_load_errors(void);
extern "C" UINT32 zzn_last_load_error(void);
extern "C" void zzn_load_reset(void);
extern "C" UINT32 zzn_messages(void);
extern "C" UINT32 zzn_sek_take_cycles(UINT32 *nested_z80);   /* zzn_sek.cpp */
extern "C" UINT32 zzn_zet_take_cycles(void);                  /* zzn_zet.cpp */

static int g_active;
static int g_ready;
static int g_started;
static UINT32 g_renders, g_same_pc_frames, g_last_pc, g_frames, g_drawn, g_blank;
static UINT64 g_t_frame, g_t_drawn, g_t_blank, g_i_frame, g_t_68k, g_t_z80;
static UINT32 g_t_frame_max, g_t_drawn_max;

/* sound of one frame: 22050 / 59.19 = 373 stereo samples, room for the rate control */
#define SND_MAX 1024u
static INT16 g_snd[SND_MAX * 2u];
#define SND_NOMINAL 373

/* ------------------------------------------------------------------------------------------
 * inputs and switches
 * ------------------------------------------------------------------------------------------ */
#define IN_PLAYER_BITS 16
static UINT8 *g_in_player[2][IN_PLAYER_BITS];   /* ZZC_IN_* bit -> driver input byte */
static UINT8 *g_in_service, *g_in_test;

static int name_bit(const char *s)
{
	static const struct { const char *n; int bit; } t[] = {
		{ "right", 0 }, { "left", 1 }, { "down", 2 }, { "up", 3 },
		{ "fire 1", 4 }, { "fire 2", 5 }, { "fire 3", 6 }, { "fire 4", 7 },
		{ "coin", 12 }, { "start", 13 }, { "select", 14 }
	};
	for (UINT32 k = 0; k < sizeof(t) / sizeof(t[0]); k++)
		if (strcmp(s, t[k].n) == 0)
			return t[k].bit;
	return -1;
}

static void inputs_bind(void)
{
	struct BurnInputInfo bii;
	memset(g_in_player, 0, sizeof(g_in_player));
	g_in_service = g_in_test = NULL;
	for (UINT32 i = 0; i < 0x100; i++) {
		memset(&bii, 0, sizeof(bii));
		if (BurnDrvGetInputInfo(&bii, i))
			break;
		if (!bii.szInfo || !bii.pVal || bii.nType != BIT_DIGITAL)
			continue;
		if ((bii.szInfo[0] == 'p') && (bii.szInfo[1] == '1' || bii.szInfo[1] == '2') && bii.szInfo[2] == ' ') {
			int b = name_bit(bii.szInfo + 3);
			if (b >= 0) g_in_player[bii.szInfo[1] - '1'][b] = bii.pVal;
		} else if (strcmp(bii.szInfo, "service") == 0) {
			g_in_service = bii.pVal;
		} else if (strcmp(bii.szInfo, "diag") == 0) {
			g_in_test = bii.pVal;
		}
	}
}

static void inputs_apply(void)
{
	UINT32 w[2], sys = ZZC_SH(ZZC_SH_INPUT_SYS);
	w[0] = ZZC_SH(ZZC_SH_INPUT_P1);
	w[1] = ZZC_SH(ZZC_SH_INPUT_P2);
	for (int p = 0; p < 2; p++)
		for (int b = 0; b < IN_PLAYER_BITS; b++)
			if (g_in_player[p][b])
				*g_in_player[p][b] = (UINT8)((w[p] >> b) & 1u);
	if (g_in_service) *g_in_service = (UINT8)((sys & ZZC_SYS_SERVICE) ? 1 : 0);
	if (g_in_test) *g_in_test = (UINT8)((sys & ZZC_SYS_TEST) ? 1 : 0);
}

/* the driver's defaults (the 0xFF entries of its DIP list, at the input number of the list's
   offset entry), as FBNeo's front end sets them; then the System switch and DIP 1 / DIP 2 */
static void dips_apply(void)
{
	struct BurnDIPInfo bdi;
	struct BurnInputInfo bii;
	INT32 off = 0;
	for (UINT32 i = 0; i < 0x400; i++) {
		memset(&bdi, 0, sizeof(bdi));
		if (BurnDrvGetDIPInfo(&bdi, i)) break;
		if (bdi.nFlags == 0xF0) off = bdi.nInput;
		if (bdi.nFlags == 0xFF) {
			memset(&bii, 0, sizeof(bii));
			if (BurnDrvGetInputInfo(&bii, (UINT32)(bdi.nInput + off)) == 0 && bii.pVal)
				*bii.pVal = (UINT8)((*bii.pVal & ~bdi.nMask) | (bdi.nSetting & bdi.nMask));
		}
	}
	NeoSystem   = (UINT8)ZZC_SH(ZZC_SH_DIP_A);
	NeoInput[4] = (UINT8)ZZC_SH(ZZC_SH_DIP_B);
	NeoInput[5] = (UINT8)ZZC_SH(ZZC_SH_DIP_C);
}

static UINT32 pmu_instr(void)
{
	zzc_u32 v[ZZC_PMU_NEV];
	zzc_pmu_events(v);
	return v[0];
}

/* ------------------------------------------------------------------------------------------
 * backup memory (ACB_NVRAM areas of the driver, in the order the driver gives them)
 * ------------------------------------------------------------------------------------------ */
static UINT8 g_nv_pending[ZZC_NV_MAX];
static UINT32 g_nv_pending_len;            /* bytes waiting for the next board start, 0 = none */
static UINT8 *g_nv_ptr;
static UINT32 g_nv_pos, g_nv_max;
static int g_nv_dir;                       /* 0 = count, 1 = driver -> buffer, 2 = buffer -> driver */

static INT32 __cdecl nv_acb(struct BurnArea *ba)
{
	if (g_nv_dir != 0 && g_nv_pos + ba->nLen <= g_nv_max) {
		if (g_nv_dir == 1) memcpy(g_nv_ptr + g_nv_pos, ba->Data, ba->nLen);
		else memcpy(ba->Data, g_nv_ptr + g_nv_pos, ba->nLen);
	}
	g_nv_pos += ba->nLen;
	return 0;
}

static UINT32 nv_scan(int dir, UINT8 *buf, UINT32 max)
{
	if (!g_active || zzn_driver()->AreaScan == NULL) return 0;
	g_nv_dir = dir; g_nv_ptr = buf; g_nv_pos = 0; g_nv_max = max;
	BurnAcb = nv_acb;
	zzn_driver()->AreaScan(ACB_NVRAM | (dir == 2 ? ACB_WRITE : ACB_READ), NULL);
	BurnAcb = NULL;
	return g_nv_pos;
}

/* the pending bytes into the driver, if they have the size of its backup memory */
static void nv_apply(void)
{
	if (g_nv_pending_len == 0u) return;
	if (nv_scan(0, NULL, 0) == g_nv_pending_len) {
		nv_scan(2, g_nv_pending, g_nv_pending_len);
		ZZC_SH(ZZC_SH_NV_STATE) = 1u;
	} else {
		ZZC_SH(ZZC_SH_NV_STATE) = 2u;
	}
	g_nv_pending_len = 0;
}

extern "C" int zzc_machine_nv_put(const zzc_u8 *src, zzc_u32 len)
{
	if (len == 0u || len > ZZC_NV_MAX) return -1;
	memcpy(g_nv_pending, src, len);
	g_nv_pending_len = len;
	return 0;
}

extern "C" zzc_u32 zzc_machine_nv_get(zzc_u8 *dst, zzc_u32 max)
{
	UINT32 n = nv_scan(0, NULL, 0);
	if (n == 0u || n > max) return 0;
	return nv_scan(1, dst, max);
}

/* ------------------------------------------------------------------------------------------ */
extern "C" int zzc_machine_init(void)
{
	g_ready = 0;
	g_started = 0;
	if (g_active) {
		zzn_driver()->Exit();
		g_active = 0;
	}
	if (!zzn_driver_select(g_zzc_game->engine)) {
		ZZC_SH(ZZC_SH_ERROR_AUX) = 0;
		return -1;
	}
	zzn_arena_reset();
	zzn_load_reset();
	pBurnDraw = NULL;
	nBurnPitch = ZZC_SRC_W * 2;
	nBurnBpp = 2;
	nBurnSoundRate = ZZC_PCM_RATE;
	nBurnSoundLen = SND_NOMINAL;
	pBurnSoundOut = NULL;
	nBurnFPS = 5918;
	nCurrentFrame = 0;
	inputs_bind();
	dips_apply();                        /* the System switch picks the BIOS the Init loads */
	if (zzn_driver()->Init() != 0) {
		if (zzn_load_errors() != 0u)
			ZZC_SH(ZZC_SH_ERROR_AUX) = 0x10000u | zzn_last_load_error();
		zzn_driver()->Exit();
		return -1;
	}
	g_active = 1;
	nv_apply();                          /* before the first frame: the BIOS reads its settings at boot */
	ZZC_SH(ZZC_SH_RESET_PC) = (UINT32)SekGetPC(-1);
	g_ready = 1;
	return 0;
}

extern "C" int zzc_machine_reset(void)
{
	UINT32 dummy;
	if (!g_ready) return -1;
	nv_apply();
	if (g_started) NeoReset = 1;         /* a later START: the driver's next frame resets the board */
	g_started = 1;
	g_renders = g_same_pc_frames = g_last_pc = g_frames = g_drawn = g_blank = 0;
	g_t_frame = g_t_drawn = g_t_blank = g_i_frame = g_t_68k = g_t_z80 = 0;
	g_t_frame_max = g_t_drawn_max = 0;
	(void)zzn_sek_take_cycles(&dummy);
	(void)zzn_zet_take_cycles();
	ZZC_SH(ZZC_SH_PCTRACE_COUNT) = 0;
	zzc_snd_reset();
	return 0;
}

extern "C" zzc_u32 zzc_machine_frame(zzc_u16 *fb)
{
	UINT32 n = zzc_snd_frame_samples(), t0, t1, i0, i1, us, c68k, cz80, nested;
	int nosound = (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_SOUND) != 0;

	if (!g_ready) return 0;
	if (n > SND_MAX) n = SND_MAX;
	if (n < 16u) n = 16u;
	inputs_apply();
	pBurnDraw = (UINT8 *)fb;
	nBurnPitch = nNeoScreenWidth * 2;
	pBurnSoundOut = nosound ? NULL : g_snd;
	nBurnSoundLen = (INT32)n;

	i0 = pmu_instr();
	t0 = zzc_pmu_cycles();
	zzn_driver()->Frame();
	t1 = zzc_pmu_cycles();
	i1 = pmu_instr();
	NeoReset = 0;
	pBurnDraw = NULL;
	pBurnSoundOut = NULL;
	if (nosound) memset(g_snd, 0, n * 2u * sizeof(INT16));
	zzc_snd_queue(g_snd, n);
	zzc_audio_pump();
	nCurrentFrame++;
	g_frames++;

	c68k = zzn_sek_take_cycles(&nested);
	cz80 = zzn_zet_take_cycles();
	g_t_68k += (UINT64)(c68k - nested);
	g_t_z80 += (UINT64)cz80;
	g_t_frame += (UINT64)(t1 - t0);
	g_i_frame += (UINT64)(i1 - i0);
	us = (t1 - t0) / ZZC_PMU_PER_US;
	if (us > g_t_frame_max) g_t_frame_max = us;
	if (fb) {
		g_drawn++;
		g_renders++;
		g_t_drawn += (UINT64)(t1 - t0);
		if (us > g_t_drawn_max) g_t_drawn_max = us;
	} else {
		g_blank++;
		g_t_blank += (UINT64)(t1 - t0);
	}

	/* 68000 PC at the end of each of the first frames, and a "stuck" detector */
	{
		UINT32 pc = (UINT32)SekGetPC(-1);
		UINT32 k = ZZC_SH(ZZC_SH_PCTRACE_COUNT);
		if (k < ZZC_PCTRACE_MAX) {
			ZZC_SH(ZZC_SH_PCTRACE0 + k) = pc;
			ZZC_SH(ZZC_SH_PCTRACE_COUNT) = k + 1;
		}
		if (pc == g_last_pc) g_same_pc_frames++; else g_same_pc_frames = 0;
		g_last_pc = pc;
	}
	return fb ? (zzc_u32)nNeoScreenWidth : 0u;
}

extern "C" void zzc_machine_publish(void)
{
	ZZC_SH(ZZC_SH_SAME_PC_FRAMES) = g_same_pc_frames;
	ZZC_SH(ZZC_SH_NG_MESSAGES) = zzn_messages();
	if (!g_ready)
		return;
	ZZC_SH(ZZC_SH_CPU_PC) = (UINT32)SekGetPC(-1);
	ZZC_SH(ZZC_SH_CPU_CYCLES) = (UINT32)nSekCyclesTotal;
	ZZC_SH(ZZC_SH_NG_WIDTH) = (UINT32)nNeoScreenWidth;
	ZZC_SH(ZZC_SH_NG_SYSTEM) = (UINT32)NeoSystem;
	ZZC_SH(ZZC_SH_NG_RENDERS) = g_renders;
	ZZC_SH(ZZC_SH_NG_T_FRAME_MAX) = g_t_frame_max;
	ZZC_SH(ZZC_SH_NG_T_DRAWN_MAX) = g_t_drawn_max;
	if (g_frames != 0u) {
		ZZC_SH(ZZC_SH_NG_T_FRAME) = (UINT32)(g_t_frame / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_NG_T_68K) = (UINT32)(g_t_68k / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_NG_T_Z80) = (UINT32)(g_t_z80 / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_NG_FRAME_KINSTR) = (UINT32)(g_i_frame / 1000u / g_frames);
	}
	if (g_drawn != 0u) ZZC_SH(ZZC_SH_NG_T_DRAWN) = (UINT32)(g_t_drawn / ZZC_PMU_PER_US / g_drawn);
	if (g_blank != 0u) ZZC_SH(ZZC_SH_NG_T_BLANK) = (UINT32)(g_t_blank / ZZC_PMU_PER_US / g_blank);
}

/* Diagnostic dump into the staging window on a fatal error ('ZDGN'): the launcher saves the
   first 16 KiB as they are (RAM:ZZNeoGeo.diag). Words: 1 layout, 2 error, 3 frame, 4 68000 PC,
   5 68000 cycles of the frame, 6 driver memory used, 7 ROM load errors, 8 last ROM number
   refused, 9 driver messages, 10..41 68000 PC at the end of the first 32 frames, 42 driver
   memory at its peak. */
extern "C" void zzc_diag_dump(zzc_u32 why)
{
	volatile UINT32 *d = (volatile UINT32 *)(uintptr_t)ZZC_ARM_STAGE;
	UINT32 i;

	d[0] = 0u;                                          /* invalid while it is written */
	__asm__ volatile("dsb" ::: "memory");
	for (i = 1; i < 0x1000u; i++) d[i] = 0u;
	d[1] = 1u;
	d[2] = why;
	d[3] = nCurrentFrame;
	d[4] = g_active ? (UINT32)SekGetPC(-1) : 0u;
	d[5] = g_active ? (UINT32)nSekCyclesTotal : 0u;
	d[6] = ZZC_SH(ZZC_SH_ARENA_USED);
	d[7] = zzn_load_errors();
	d[8] = zzn_last_load_error();
	d[9] = zzn_messages();
	for (i = 0; i < 32u; i++)
		d[10 + i] = ZZC_SH(ZZC_SH_PCTRACE0 + i);
	d[42] = ZZC_SH(ZZC_SH_NG_ARENA_PEAK);
	__asm__ volatile("dsb" ::: "memory");
	d[0] = 0x5A44474Eu;                                 /* 'ZDGN' */
	__asm__ volatile("dsb" ::: "memory");
}
