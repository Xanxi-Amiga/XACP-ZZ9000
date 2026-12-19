/*
 * zzs_machine.cpp - the System 16 board for the ZZSystem16 Core1 main loop (zzc_main.c).
 *
 * Runs the FB Alpha 2012 driver of the selected game (arm/fba/sega):
 *   init  : the driver's Init (System16Init: memory, ROM loading through BurnLoadRom, 68000
 *           and Z80 maps, YM2151 and UPD7759), after the Exit of the previous game if any;
 *   frame : the driver's Frame (System16BFrame: 68000, Z80 and the sound chips in 183 slices;
 *           System16AFrame: 68000, Z80 and the N7751 in 100 slices, then the DAC;
 *           System18Frame: 68000 and the Z80 through the FM timers in one slice per sound
 *           sample, the RF5C68 in the same slices, then the two YM3438, mixed with saturation
 *           here (ym2612_update_timed); the MCU simulation),
 *           with the inputs of the launcher and the sound buffer of this frame; the picture is
 *           NOT drawn here (pBurnDraw stays NULL);
 *   draw  : the board's picture into the INDEX16 frame, only for the frames zzc_video.c shows:
 *           zzs_s16b_video.cpp for the System 16B, 16A and 18 (the FB Alpha renderer on request,
 *           or for the boards it does not cover).
 *
 * Inputs: the launcher's player and system words (zzc_shared.h, ZZC_IN_*) are routed to the
 * driver's input bytes through the driver's own input list (BurnInputInfo, matched by its "p1 up",
 * "p1 fire 1", "service" ... names), so every input layout of the driver file is handled the same
 * way. The DIP switches go to the driver's "dip" entries, in order.
 *
 * Original ZZSystem16 code. ASCII only.
 */
#include "burnint.h"
#include "sys16.h"
#include "zzc.h"

extern "C" int zzs_driver_select(const char *name);
extern "C" struct BurnDriver *zzs_driver(void);
extern "C" void zzs_set_draw(UINT16 *dst);
extern "C" const UINT32 *zzs_palette(void);
extern "C" UINT32 zzs_load_errors(void);
extern "C" UINT32 zzs_last_load_error(void);
extern "C" void zzc_burn_arena_reset(void);
extern "C" void zzc_sek_publish(void);
extern "C" UINT32 zzc_sek_take_pmu(void);
extern "C" UINT32 zzs_zet_pc(void);
extern "C" UINT32 zzs_zet_cycles(void);
extern "C" void zzs_s16b_video_reset(void);
extern "C" INT32 zzs_s16b_video_prepare(void);
extern "C" void zzs_s16b_render(void);
extern "C" void zzs_s16a_render(void);
extern "C" void zzs_s18_render(void);
extern INT32 zzs_palette_extra;

static int g_active;
static int g_board16a;                   /* the driver is a System 16A board */
static int g_board18;                    /* the driver is a System 18 board */
static int g_ready;
static UINT32 g_renders, g_mcu_frames, g_same_pc_frames, g_last_pc;
static UINT64 g_m68k_abs;

/* time of the driver's frame and, inside it, of the FM chips (YM2151, or the two YM3438 of the
   System 18): FB Alpha calls them through a pointer, which goes through here */
static UINT64 g_t_frame, g_t_ym;
static void (*g_ym_render)(INT16 *, INT32);
static void ym_render_timed(INT16 *pSoundBuf, INT32 nSegmentLength)
{
	zzc_u32 t0 = zzc_pmu_cycles();
	g_ym_render(pSoundBuf, nSegmentLength);
	g_t_ym += (UINT64)(zzc_pmu_cycles() - t0);
}
/* sound of one frame: at most 22050 * 1.015 / 60 = 374 stereo samples, room for slower rates */
#define SND_MAX 1024u
static INT16 g_snd[SND_MAX * 2u];

/* System 18 mix. System18Frame writes the RF5C68 into the buffer, then the two YM3438 are added
   to it by BurnYM2612Update (bAddSignal) with a 16-bit "+=": a sum above 32767 wraps to the other
   side (a loud crack) where the board's analog mix saturates. Here the YM3438 are added to a
   silent buffer instead, then the RF5C68 part is added back with saturation, as MAME mixes its
   streams. Samples the YM3438 leave alone keep the RF5C68 value, as before. */
static INT16 g_s18_pcm[SND_MAX * 2u];
static UINT32 g_s18_clipped;
static void (*g_ym2612_update)(INT16 *, INT32);
INT32 zzs_system18_frame(void);
int  zzs_mcu_init(void);
void zzs_mcu_exit(void);
static void ym2612_update_timed(INT16 *pSoundBuf, INT32 nSegmentEnd)
{
	zzc_u32 t0 = zzc_pmu_cycles();
	UINT32 n = (UINT32)(nBurnSoundLen > 0 ? nBurnSoundLen : 0), i, c;
	if (pSoundBuf != g_snd || n > SND_MAX) {     /* not the frame buffer: FB Alpha's own mix */
		g_ym2612_update(pSoundBuf, nSegmentEnd);
		g_t_ym += (UINT64)(zzc_pmu_cycles() - t0);
		return;
	}
	memcpy(g_s18_pcm, pSoundBuf, n * 2u * sizeof(INT16));
	memset(pSoundBuf, 0, n * 2u * sizeof(INT16));
	g_ym2612_update(pSoundBuf, nSegmentEnd);
	for (i = 0; i < n; i++) {                    /* one stereo sample: counted once if clipped */
		int clipped = 0;
		for (c = 0; c < 2u; c++) {
			INT32 v = (INT32)pSoundBuf[2u * i + c] + (INT32)g_s18_pcm[2u * i + c];
			if (v > 32767) { v = 32767; clipped = 1; }
			else if (v < -32768) { v = -32768; clipped = 1; }
			pSoundBuf[2u * i + c] = (INT16)v;
		}
		g_s18_clipped += (UINT32)clipped;
	}
	ZZC_SH(ZZC_SH_S18_MIX_CLIP) = g_s18_clipped;
	g_t_ym += (UINT64)(zzc_pmu_cycles() - t0);
}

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

/* ------------------------------------------------------------------------------------------ */
extern "C" int zzc_machine_init(void)
{
	g_ready = 0;
	if (g_active) {
		zzs_mcu_exit();
		zzs_driver()->Exit();
		g_active = 0;
	}
	if (!zzs_driver_select(g_zzc_game->engine)) {
		ZZC_SH(ZZC_SH_ERROR_AUX) = 0;
		return -1;
	}
	zzc_burn_arena_reset();
	zzs_s16b_video_reset();
	zzs_set_draw(NULL);
	pBurnDraw = NULL;
	nBurnSoundRate = ZZC_PCM_RATE;
	nBurnSoundLen = 368;
	pBurnSoundOut = g_snd;
	nCurrentFrame = 0;
	if (zzs_driver()->Init() != 0) {
		if (zzs_load_errors() != 0u)
			ZZC_SH(ZZC_SH_ERROR_AUX) = 0x10000u | zzs_last_load_error();
		zzs_driver()->Exit();
		return -1;
	}
	g_active = 1;
	g_board16a = ((BurnDrvGetHardwareCode() & HARDWARE_PUBLIC_MASK) == HARDWARE_SEGA_SYSTEM16A);
	g_board18 = ((BurnDrvGetHardwareCode() & HARDWARE_PUBLIC_MASK) == HARDWARE_SEGA_SYSTEM18);
	zzs_palette_extra = g_board18 ? 0x40 : 0;
	inputs_bind();
	dips_apply();
	if (!bSystem16BootlegRender)
		(void)zzs_s16b_video_prepare();          /* tables of the picture: not during a frame */
	if (BurnYM2151Render && BurnYM2151Render != ym_render_timed) {
		g_ym_render = BurnYM2151Render;
		BurnYM2151Render = ym_render_timed;
	}
	if (g_board18 && BurnYM2612Update && BurnYM2612Update != ym2612_update_timed) {
		g_ym2612_update = BurnYM2612Update;
		BurnYM2612Update = ym2612_update_timed;
	}
	if ((g_zzc_game->quirks & ZZC_Q_I8751) && (!g_board18 || zzs_mcu_init() != 0)) {
		ZZC_SH(ZZC_SH_ERROR_AUX) = 0x8751u;      /* no 8751 program in the set */
		zzs_driver()->Exit();
		g_active = 0;
		return -1;
	}
	g_ready = 1;
	return 0;
}

extern "C" int zzc_machine_reset(void)
{
	if (!g_ready) return -1;
	dips_apply();
	System16Reset = 1;                   /* the driver's frame resets the board first */
	g_renders = g_mcu_frames = g_same_pc_frames = g_last_pc = 0;
	g_m68k_abs = 0;
	g_t_ym = g_t_frame = 0;
	g_s18_clipped = 0;
	ZZC_SH(ZZC_SH_S18_MIX_CLIP) = 0;
	ZZC_SH(ZZC_SH_PCTRACE_COUNT) = 0;
	zzc_snd_reset();
	return 0;
}

extern "C" void zzc_machine_frame(void)
{
	UINT32 n = zzc_snd_frame_samples();

	if (!g_ready) return;
	if (n > SND_MAX) n = SND_MAX;
	if (n < 16u) n = 16u;
	inputs_apply();
	dips_apply();
	pBurnDraw = NULL;
	pBurnSoundOut = g_snd;
	nBurnSoundLen = (INT32)n;
	/* the System 18 frame adds its chips into the buffer and the RF5C68 leaves it alone while it
	   is off: the buffer starts silent, as the FB Alpha front ends give it */
	memset(g_snd, 0, n * 2u * sizeof(INT16));
	if (Simulate8751) g_mcu_frames++;
	{
		zzc_u32 t0 = zzc_pmu_cycles();
		if (g_board18 && !(ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_FBA_FRAME))
			zzs_system18_frame();                /* zzs_s18_frame.cpp: 60 or 57.23 frames/s */
		else
			zzs_driver()->Frame();
		g_t_frame += (zzc_u64)(zzc_pmu_cycles() - t0);
	}
	System16Reset = 0;
	if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_SOUND)
		memset(g_snd, 0, n * 2u * sizeof(INT16));
	zzc_snd_queue(g_snd, n);
	zzc_audio_pump();
	g_m68k_abs += (UINT64)(UINT32)nSystem16CyclesDone[0];
	nCurrentFrame++;

	/* PC at the end of each of the first frames, and a "stuck" detector */
	{
		UINT32 pc = (UINT32)SekGetPC(0);
		UINT32 k = ZZC_SH(ZZC_SH_PCTRACE_COUNT);
		if (k < ZZC_PCTRACE_MAX) {
			ZZC_SH(ZZC_SH_PCTRACE0 + k) = pc;
			ZZC_SH(ZZC_SH_PCTRACE_COUNT) = k + 1;
		}
		if (pc == g_last_pc) g_same_pc_frames++; else g_same_pc_frames = 0;
		g_last_pc = pc;
	}
}

extern "C" void zzc_machine_draw(zzc_u16 *index_fb)
{
	if (!g_ready) return;
	zzs_set_draw(index_fb);
	if (bSystem16BootlegRender)
		System16BootlegRender();
	else if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_REF_VIDEO) {
		/* FB Alpha draws from its tile maps, rebuilt only when it saw a change: rebuild them
		   all, so that switching renderers never shows stale maps */
		System16RecalcBgTileMap = System16RecalcBgAltTileMap = 1;
		System16RecalcFgTileMap = System16RecalcFgAltTileMap = 1;
		if (g_board16a) System16ARender();
		else if (g_board18) System18Render();
		else if (System16BTileAlt) System16BAltRender(); else System16BRender();
	} else if (g_board16a)
		zzs_s16a_render();
	else if (g_board18)
		zzs_s18_render();
	else
		zzs_s16b_render();
	zzs_set_draw(NULL);
	g_renders++;
}

extern "C" const zzc_u32 *zzc_machine_palette(void)
{
	return zzs_palette();
}

extern "C" zzc_u32 zzc_machine_take_obj_cycles(void) { return 0u; }
extern "C" zzc_u32 zzc_machine_take_pal_cycles(void) { return 0u; }
extern "C" zzc_u32 zzc_machine_take_m68k_cycles_pmu(void) { return zzc_sek_take_pmu(); }

extern "C" void zzc_machine_publish(void)
{
	zzc_sek_publish();
	ZZC_SH(ZZC_SH_M68K_CYCLES) = (UINT32)(g_m68k_abs & 0xFFFFFFFFu);
	ZZC_SH(ZZC_SH_SAME_PC_FRAMES) = g_same_pc_frames;
	if (!g_ready)
		return;
	ZZC_SH(ZZC_SH_S16_VIDEO_ENABLE) = (UINT32)System16VideoEnable;
	ZZC_SH(ZZC_SH_S16_SCREEN_FLIP) = (UINT32)System16ScreenFlip;
	ZZC_SH(ZZC_SH_S16_TILE_BANKS) = ((UINT32)(System16TileBanks[0] & 0xFFFF) << 16) | (UINT32)(System16TileBanks[1] & 0xFFFF);
	ZZC_SH(ZZC_SH_S16_FG_SCROLL) = ((UINT32)(System16ScrollX[0] & 0xFFFF) << 16) | (UINT32)(System16ScrollY[0] & 0xFFFF);
	ZZC_SH(ZZC_SH_S16_BG_SCROLL) = ((UINT32)(System16ScrollX[1] & 0xFFFF) << 16) | (UINT32)(System16ScrollY[1] & 0xFFFF);
	ZZC_SH(ZZC_SH_S16_PAGES) = ((UINT32)(System16Page[0] & 0xFF) << 24) | ((UINT32)(System16Page[1] & 0xFF) << 16) |
	                           ((UINT32)(System16Page[2] & 0xFF) << 8) | (UINT32)(System16Page[3] & 0xFF);
	{
		UINT32 v = 0;
		int k;
		for (k = 0; k < 8; k++) v |= (UINT32)(System16SpriteBanks[k] & 0xF) << (28 - 4 * k);
		ZZC_SH(ZZC_SH_S16_SPRITE_BANKS) = v;
	}
	ZZC_SH(ZZC_SH_S16_MCU_SIM) = g_mcu_frames;
	ZZC_SH(ZZC_SH_S16_VIDEO_CONTROL) = (UINT32)System16VideoControl;
	ZZC_SH(ZZC_SH_S16_SOUND_LATCH) = (UINT32)System16SoundLatch;
	ZZC_SH(ZZC_SH_S16_RENDERS) = g_renders;
	{
		UINT32 f = ZZC_SH(ZZC_SH_PROF_FRAMES);
		if (f == 0u) f = 1u;
		ZZC_SH(ZZC_SH_PROF_YM_US) = (UINT32)(g_t_ym / ZZC_PMU_PER_US / f);
		ZZC_SH(ZZC_SH_S16_T_UPD) = (UINT32)(g_zzc_prof_upd / ZZC_PMU_PER_US / f);
		ZZC_SH(ZZC_SH_S16_T_FRAME) = (UINT32)(g_t_frame / ZZC_PMU_PER_US / f);
	}
	ZZC_SH(ZZC_SH_Z80_PC) = zzs_zet_pc();
	ZZC_SH(ZZC_SH_Z80_CYCLES) = zzs_zet_cycles();
}
