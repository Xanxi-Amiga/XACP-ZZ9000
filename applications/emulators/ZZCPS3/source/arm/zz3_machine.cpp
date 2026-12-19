/*
 * zz3_machine.cpp - the CPS-3 board for the ZZCPS3 Core1 main loop (zzc_main.c).
 *
 * Runs the FBNeo CPS-3 driver of the selected game, with the marked ZZCPS3 adaptations:
 *   init  : the driver's Init (memory, ROM loading through BurnLoadRom, program and BIOS
 *           decryption, SH-2 memory map, sound chip), after the Exit of the previous game if
 *           any. The region switch and the driver's second switch are given to the driver
 *           BEFORE its Init: its board reset writes the region into the BIOS;
 *   frame : the driver's Frame (SH-2 in four slices with the board's DMA, interrupts 10 and
 *           12) with the inputs of the launcher. The picture is NOT drawn there (pBurnDraw
 *           stays NULL) and the sound chip is NOT run there (pBurnSoundOut stays NULL: the
 *           driver's cps3SndUpdate then returns at once): it is run right after, with the
 *           sound buffer of this frame, which is where the driver itself runs it, so that its
 *           time is measured on its own;
 *   draw  : the driver's renderer (DrvCps3Draw) into the 16-bit frame of zzc_video.c, only for
 *           the frames that are shown;
 *   settings: the EEPROM of the board is what the driver gives for ACB_NVRAM (512 bytes). The
 *           launcher keeps it in a file: its bytes are put into the driver right after Init
 *           (the board then starts with them, as FBNeo does with its .nv file) and read back
 *           when the launcher asks.
 *
 * Inputs: the launcher's player and system words (zzc_shared.h, ZZC_IN_*) are routed to the
 * driver's input bytes through the driver's own input list (BurnInputInfo, matched by its "p1 up",
 * "p1 fire 1", "service" ... names). The two "dip" entries of the list (region, second switch)
 * take DIP_A and DIP_B.
 *
 * Original ZZCPS3 code. ASCII only.
 */
#include "burnint.h"
#include "state.h"
#include "cps3.h"
#include "sh2_intf.h"
#include "zzc.h"

extern "C" int zz3_driver_select(const char *name);
extern "C" struct BurnDriver *zz3_driver(void);
extern "C" INT32 zz3_width(void);
extern "C" UINT32 zz3_take_video_reinit(void);
extern "C" void zz3_arena_reset(void);
extern "C" UINT32 zz3_load_errors(void);
extern "C" UINT32 zz3_last_load_error(void);
extern "C" void zz3_load_reset(void);
extern "C" UINT32 zz3_messages(void);

static int g_active;
static int g_ready;
static UINT32 g_renders, g_wide_pics, g_same_pc_frames, g_last_pc, g_frames;
static UINT64 g_t_frame, g_t_draw, g_t_sound, g_i_frame, g_i_draw;
static UINT32 g_t_frame_max, g_t_draw_max, g_t_draw_max_at;
/* character DMAs of the board: the driver file calls zz3_dma_begin / zz3_dma_end around each */
static UINT64 g_t_dma;
static UINT32 g_dma_count, g_dma_t0, g_dma_frame, g_dma_frame_max;

/* sound of one frame: at most 22050 * 1.015 / 59.6 = 376 stereo samples, room for slower rates */
#define SND_MAX 1024u
static INT16 g_snd[SND_MAX * 2u];
/* samples per frame at 22050 Hz and 59.60 frames per second: the length the sound chip is
   initialised with (its step per sample is fixed then, as in FBNeo) */
#define SND_NOMINAL 370

/* ------------------------------------------------------------------------------------------
 * inputs
 * ------------------------------------------------------------------------------------------ */
#define IN_PLAYER_BITS 16
static UINT8 *g_in_player[2][IN_PLAYER_BITS];   /* ZZC_IN_* bit -> driver input byte */
static UINT8 *g_in_service, *g_in_test;
static UINT8 *g_dip[3];

static int name_bit(const char *s)
{
	static const struct { const char *n; int bit; } t[] = {
		{ "right", 0 }, { "left", 1 }, { "down", 2 }, { "up", 3 },
		{ "fire 1", 4 }, { "fire 2", 5 }, { "fire 3", 6 }, { "fire 4", 7 }, { "fire 5", 8 }, { "fire 6", 9 },
		{ "coin", 12 }, { "start", 13 }
	};
	UINT32 k;
	for (k = 0; k < sizeof(t) / sizeof(t[0]); k++)
		if (strcmp(s, t[k].n) == 0)
			return t[k].bit;
	return -1;
}

static void inputs_bind(void)
{
	struct BurnInputInfo bii;
	UINT32 i;
	int ndip = 0;

	memset(g_in_player, 0, sizeof(g_in_player));
	g_in_service = g_in_test = NULL;
	g_dip[0] = g_dip[1] = g_dip[2] = NULL;
	for (i = 0; i < 0x100; i++) {
		memset(&bii, 0, sizeof(bii));
		if (BurnDrvGetInputInfo(&bii, i))
			break;
		if (!bii.szInfo || !bii.pVal)
			continue;
		if (bii.nType == BIT_DIPSWITCH) {
			if (ndip < 3) g_dip[ndip++] = bii.pVal;
			continue;
		}
		if (bii.nType != BIT_DIGITAL)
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
	int p, b;
	w[0] = ZZC_SH(ZZC_SH_INPUT_P1);
	w[1] = ZZC_SH(ZZC_SH_INPUT_P2);
	for (p = 0; p < 2; p++)
		for (b = 0; b < IN_PLAYER_BITS; b++)
			if (g_in_player[p][b])
				*g_in_player[p][b] = (UINT8)((w[p] >> b) & 1u);
	if (g_in_service) *g_in_service = (UINT8)((sys & ZZC_SYS_SERVICE) ? 1 : 0);
	if (g_in_test) *g_in_test = (UINT8)((sys & ZZC_SYS_TEST) ? 1 : 0);
}

static void dips_apply(void)
{
	if (g_dip[0]) *g_dip[0] = (UINT8)ZZC_SH(ZZC_SH_DIP_A);
	if (g_dip[1]) *g_dip[1] = (UINT8)ZZC_SH(ZZC_SH_DIP_B);
	if (g_dip[2]) *g_dip[2] = (UINT8)ZZC_SH(ZZC_SH_DIP_C);
}

static UINT32 pmu_instr(void)
{
	zzc_u32 v[ZZC_PMU_NEV];
	zzc_pmu_events(v);
	return v[0];
}

/* ------------------------------------------------------------------------------------------
 * settings memory (ACB_NVRAM areas of the driver, in the order the driver gives them)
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
	if (!g_active || zz3_driver()->AreaScan == NULL) return 0;
	g_nv_dir = dir; g_nv_ptr = buf; g_nv_pos = 0; g_nv_max = max;
	BurnAcb = nv_acb;
	zz3_driver()->AreaScan(ACB_NVRAM | (dir == 2 ? ACB_WRITE : ACB_READ), NULL);
	BurnAcb = NULL;
	return g_nv_pos;
}

/* the pending bytes into the driver, if they have the size of its settings memory */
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
	if (g_active) {
		zz3_driver()->Exit();
		g_active = 0;
	}
	if (!zz3_driver_select(g_zzc_game->engine)) {
		ZZC_SH(ZZC_SH_ERROR_AUX) = 0;
		return -1;
	}
	zz3_arena_reset();
	zz3_load_reset();
	pBurnDraw = NULL;
	nBurnPitch = zz3_width() * 2;
	nBurnSoundRate = ZZC_PCM_RATE;
	nBurnSoundLen = SND_NOMINAL;
	pBurnSoundOut = NULL;
	nBurnFPS = 6000;
	nCurrentFrame = 0;
	inputs_bind();
	dips_apply();                        /* region: read by the board reset inside Init */
	if (zz3_driver()->Init() != 0) {
		if (zz3_load_errors() != 0u)
			ZZC_SH(ZZC_SH_ERROR_AUX) = 0x10000u | zz3_last_load_error();
		zz3_driver()->Exit();
		return -1;
	}
	g_active = 1;
	nv_apply();                          /* before the first frame: the BIOS reads its settings at boot */
	ZZC_SH(ZZC_SH_RESET_PC) = (UINT32)Sh2GetPC(0);
	g_ready = 1;
	return 0;
}

extern "C" int zzc_machine_reset(void)
{
	if (!g_ready) return -1;
	dips_apply();
	nv_apply();
	cps3_reset = 1;                      /* the driver's frame resets the board first (the EEPROM is kept) */
	g_renders = g_wide_pics = g_same_pc_frames = g_last_pc = g_frames = 0;
	g_t_frame = g_t_draw = g_t_sound = g_i_frame = g_i_draw = 0;
	g_t_frame_max = g_t_draw_max = g_t_draw_max_at = 0;
	g_t_dma = 0;
	g_dma_count = g_dma_frame = g_dma_frame_max = 0;
	ZZC_SH(ZZC_SH_PCTRACE_COUNT) = 0;
	zzc_snd_reset();
	return 0;
}

extern "C" void zzc_machine_frame(void)
{
	UINT32 n = zzc_snd_frame_samples(), t0, t1, t2, i0, i1, us;

	if (!g_ready) return;
	if (n > SND_MAX) n = SND_MAX;
	if (n < 16u) n = 16u;
	inputs_apply();
	dips_apply();
	pBurnDraw = NULL;
	pBurnSoundOut = NULL;
	nBurnSoundLen = (INT32)n;

	g_dma_frame = 0;
	i0 = pmu_instr();
	t0 = zzc_pmu_cycles();
	zz3_driver()->Frame();
	t1 = zzc_pmu_cycles();
	i1 = pmu_instr();
	if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_SOUND) {
		memset(g_snd, 0, n * 2u * sizeof(INT16));
	} else {
		pBurnSoundOut = g_snd;
		cps3SndUpdate();                     /* clears the buffer, then adds the 16 voices */
		pBurnSoundOut = NULL;
	}
	t2 = zzc_pmu_cycles();
	zzc_snd_queue(g_snd, n);
	zzc_audio_pump();
	nCurrentFrame++;
	g_frames++;

	g_t_frame += (UINT64)(t1 - t0);
	g_i_frame += (UINT64)(i1 - i0);
	g_t_sound += (UINT64)(t2 - t1);
	us = (t1 - t0) / ZZC_PMU_PER_US;
	if (us > g_t_frame_max) g_t_frame_max = us;
	if (g_dma_frame > g_dma_frame_max) g_dma_frame_max = g_dma_frame;

	/* SH-2 PC at the end of each of the first frames, and a "stuck" detector */
	{
		UINT32 pc = (UINT32)Sh2GetPC(0);
		UINT32 k = ZZC_SH(ZZC_SH_PCTRACE_COUNT);
		if (k < ZZC_PCTRACE_MAX) {
			ZZC_SH(ZZC_SH_PCTRACE0 + k) = pc;
			ZZC_SH(ZZC_SH_PCTRACE_COUNT) = k + 1;
		}
		if (pc == g_last_pc) g_same_pc_frames++; else g_same_pc_frames = 0;
		g_last_pc = pc;
	}
}

/* The driver's picture of the current state, 15-bit colours, zz3_width() pixels per line,
   ZZC_SRC_H lines, lines contiguous. Returns the width drawn. The driver changes the width itself
   when the game switches its wide mode: that call only resizes and draws nothing, so the picture
   is asked for again at the new width. */
extern "C" zzc_u32 zzc_machine_draw(zzc_u16 *fb)
{
	UINT32 t0, t1, i0, i1, us;
	INT32 r;

	if (!g_ready) return 0;
	pBurnDraw = (UINT8 *)fb;
	nBurnPitch = zz3_width() * 2;
	i0 = pmu_instr();
	t0 = zzc_pmu_cycles();
	r = zz3_driver()->Redraw();
	if (r != 0 && zz3_take_video_reinit() != 0u) {
		nBurnPitch = zz3_width() * 2;
		r = zz3_driver()->Redraw();
	}
	t1 = zzc_pmu_cycles();
	i1 = pmu_instr();
	pBurnDraw = NULL;
	if (r != 0) return 0;

	g_renders++;
	if (zz3_width() != (INT32)ZZC_SRC_W) g_wide_pics++;
	g_t_draw += (UINT64)(t1 - t0);
	g_i_draw += (UINT64)(i1 - i0);
	us = (t1 - t0) / ZZC_PMU_PER_US;
	if (us > g_t_draw_max) { g_t_draw_max = us; g_t_draw_max_at = g_renders; }
	return (zzc_u32)zz3_width();
}

extern "C" void zz3_dma_begin(void)
{
	g_dma_t0 = zzc_pmu_cycles();
}

extern "C" void zz3_dma_end(void)
{
	UINT32 c = zzc_pmu_cycles() - g_dma_t0;
	g_dma_count++;
	g_dma_frame += c;
	g_t_dma += (UINT64)c;
}

extern "C" void zzc_machine_publish(void)
{
	ZZC_SH(ZZC_SH_SAME_PC_FRAMES) = g_same_pc_frames;
	ZZC_SH(ZZC_SH_C3_MESSAGES) = zz3_messages();
	if (!g_ready)
		return;
	ZZC_SH(ZZC_SH_CPU_PC) = (UINT32)Sh2GetPC(0);
	ZZC_SH(ZZC_SH_CPU_CYCLES) = (UINT32)Sh2TotalCycles();
	ZZC_SH(ZZC_SH_C3_WIDTH) = (UINT32)zz3_width();
	ZZC_SH(ZZC_SH_C3_REGION) = (UINT32)cps3_dip;
	ZZC_SH(ZZC_SH_C3_RENDERS) = g_renders;
	ZZC_SH(ZZC_SH_C3_WIDE_PICS) = g_wide_pics;
	ZZC_SH(ZZC_SH_C3_T_FRAME_MAX) = g_t_frame_max;
	ZZC_SH(ZZC_SH_C3_T_DRAW_MAX) = g_t_draw_max;
	ZZC_SH(ZZC_SH_C3_T_DRAW_MAX_AT) = g_t_draw_max_at;
	ZZC_SH(ZZC_SH_C3_DMA_COUNT) = g_dma_count;
	ZZC_SH(ZZC_SH_C3_T_DMA_MAX) = g_dma_frame_max / ZZC_PMU_PER_US;
	if (g_frames != 0u) {
		ZZC_SH(ZZC_SH_C3_T_FRAME) = (UINT32)(g_t_frame / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_C3_T_SOUND) = (UINT32)(g_t_sound / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_C3_T_DMA) = (UINT32)(g_t_dma / ZZC_PMU_PER_US / g_frames);
		ZZC_SH(ZZC_SH_C3_FRAME_KINSTR) = (UINT32)(g_i_frame / 1000u / g_frames);
	}
	if (g_renders != 0u) {
		ZZC_SH(ZZC_SH_C3_T_DRAW) = (UINT32)(g_t_draw / ZZC_PMU_PER_US / g_renders);
		ZZC_SH(ZZC_SH_C3_DRAW_KINSTR) = (UINT32)(g_i_draw / 1000u / g_renders);
	}
}

/* Diagnostic dump into the staging window on a fatal error ('ZDG3'): the launcher saves the
   first 16 KiB as they are (RAM:ZZCPS3.diag). Words: 1 layout, 2 error, 3 frame, 4 SH-2 PC,
   5 SH-2 cycles of the last frame, 6 driver memory used, 7 ROM load errors, 8 last ROM number
   refused, 9 driver messages, 10..41 SH-2 PC at the end of the first 32 frames. */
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
	d[4] = g_active ? (UINT32)Sh2GetPC(0) : 0u;
	d[5] = g_active ? (UINT32)Sh2TotalCycles() : 0u;
	d[6] = ZZC_SH(ZZC_SH_ARENA_USED);
	d[7] = zz3_load_errors();
	d[8] = zz3_last_load_error();
	d[9] = zz3_messages();
	for (i = 0; i < 32u; i++)
		d[10 + i] = ZZC_SH(ZZC_SH_PCTRACE0 + i);
	__asm__ volatile("dsb" ::: "memory");
	d[0] = 0x5A444733u;                                 /* 'ZDG3' */
	__asm__ volatile("dsb" ::: "memory");
}
