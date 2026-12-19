/*
 * ZZSystem16 - the System 18 frame.
 *
 * System18Frame() of FB Alpha 2012 (sega/sys16_run.cpp), with the frame rate as a parameter.
 * FB Alpha 2012 gives each frame 10 MHz / 60 cycles of 68000 and 8 MHz / 60 of Z80, the rate
 * of the System 16B; the System 18 board runs at 57.23 Hz (MAME, measured on a board; FBNeo
 * uses the same value). g_zzc_s18_rate_x100 (zzc_main.c) is 6000 by default, which gives exactly
 * FB Alpha's numbers, or 5723 with ZZC_RUNF_S18_57HZ.
 *
 * The rest is FB Alpha's frame unchanged: one slice per sound sample, the 68000 then the Z80
 * through the FM timers, the RF5C68 in the same slices, the 68000 interrupt 4 at the end, then
 * the two YM3438. A frame with the reset line set, or a game with a light gun, goes through
 * FB Alpha's own function (its reset is static in sys16_run.cpp; no game of the catalog uses a
 * gun, and the launcher never sets the reset line).
 *
 * With the 8751 of Moonwalker (arm/zzs_mcu.cpp), as FBNeo: the 8751 runs at 8 MHz / 12 in the
 * same slices as the 68000, the 68000 idles while the 8751 holds it in reset, and at the end of
 * the frame the vertical blank goes to the 8751 (INT0), which raises the 68000's interrupt
 * itself. For the first frames after a reset each slice is cut in three (FBNeo: "mwalk needs
 * huge interleave at startup").
 *
 * Licence: FB Alpha licence (see licenses/), as sys16_run.cpp.
 */

#include "sys16.h"        /* with burn_ym2612.h, rf5c68.h, burn_gun.h */
#include "zzc.h"

INT32 System18Frame();
int  zzs_mcu_present(void);
void zzs_mcu_reset(void);
int  zzs_mcu_m68k_held(void);
int  zzs_mcu_take_startup(void);
void zzs_mcu_frame_begin(INT32 total);
void zzs_mcu_run_to(INT32 target);
void zzs_mcu_vblank(void);

INT32 zzs_system18_frame(void)
{
	INT32 nInterleave = nBurnSoundLen;
	INT32 nCyclesTotal[2], nCyclesSegment;
	INT32 nSoundBufferPos = 0;
	INT64 rate = (INT64)g_zzc_s18_rate_x100;
	INT32 mcu = zzs_mcu_present(), mcuTotal = 0, sub = 1;

	if (System16Reset || nBurnGunNumPlayers || rate <= 0) {
		INT32 r;
		if (mcu && System16Reset)
			zzs_mcu_reset();
		r = System18Frame();
		if (mcu && !nBurnGunNumPlayers && rate > 0) {
			/* the reset frame of FB Alpha has no 8751: its vertical blank is cancelled and the
			   68000 starts again with the 8751 at the next frame, as on the board */
			SekOpen(0);
			SekSetIRQLine(4, SEK_IRQSTATUS_NONE);
			SekReset();
			SekClose();
			zzs_mcu_reset();
		}
		return r;
	}

	/* System16MakeInputs() (static inline in sys16_run.cpp) */
	System16Input[0] = System16Input[1] = System16Input[2] = System16Input[3] = 0;
	System16Input[4] = System16Input[5] = System16Input[6] = 0;
	for (INT32 i = 0; i < 8; i++) {
		System16Input[0] |= (System16InputPort0[i] & 1) << i;
		System16Input[1] |= (System16InputPort1[i] & 1) << i;
		System16Input[2] |= (System16InputPort2[i] & 1) << i;
		System16Input[3] |= (System16InputPort3[i] & 1) << i;
		System16Input[4] |= (System16InputPort4[i] & 1) << i;
		System16Input[5] |= (System16InputPort5[i] & 1) << i;
		System16Input[6] |= (System16InputPort6[i] & 1) << i;
	}
	if (System16MakeAnalogInputsDo) System16MakeAnalogInputsDo();

	/* 6000: 10000000 * adjust / (0x100 * 60) and 8000000 / 60, as FB Alpha */
	nCyclesTotal[0] = (INT32)((INT64)10000000 * nBurnCPUSpeedAdjust * 100 / (0x0100 * rate));
	nCyclesTotal[1] = (INT32)((INT64)8000000 * 100 / rate);
	nSystem16CyclesDone[0] = nSystem16CyclesDone[1] = 0;
	if (mcu) {
		mcuTotal = (INT32)((INT64)(8000000 / 12) * 100 / rate);
		if (zzs_mcu_take_startup()) sub = 3;
		zzs_mcu_frame_begin(mcuTotal);
	}

	SekNewFrame();
	ZetNewFrame();

	SekOpen(0);
	for (INT32 i = 0; i < nInterleave; i++) {
		INT32 nCurrentCPU, nNext;

		nCurrentCPU = 0;
		for (INT32 k = 0; k < sub; k++) {          /* sub = 1 without the 8751: FB Alpha's slice */
			INT32 step = i * sub + k + 1, steps = nInterleave * sub;
			nNext = step * nCyclesTotal[nCurrentCPU] / steps;
			nCyclesSegment = nNext - nSystem16CyclesDone[nCurrentCPU];
			if (mcu && zzs_mcu_m68k_held())
				nSystem16CyclesDone[nCurrentCPU] += SekIdle(nCyclesSegment);
			else
				nSystem16CyclesDone[nCurrentCPU] += SekRun(nCyclesSegment);
			if (mcu)
				zzs_mcu_run_to((INT32)((INT64)step * mcuTotal / steps));
		}

		nCurrentCPU = 1;
		ZetOpen(0);
		BurnTimerUpdate(i * (nCyclesTotal[nCurrentCPU] / nInterleave));
		ZetClose();

		if (pBurnSoundOut) {
			INT32 nSegmentLength = nBurnSoundLen / nInterleave;
			INT16* pSoundBuf = pBurnSoundOut + (nSoundBufferPos << 1);
			RF5C68PCMUpdate(pSoundBuf, nSegmentLength);
			nSoundBufferPos += nSegmentLength;
		}
	}

	if (mcu)
		zzs_mcu_vblank();                       /* the 8751 raises the 68000's interrupt */
	else
		SekSetIRQLine(4, SEK_IRQSTATUS_AUTO);
	SekClose();

	ZetOpen(0);
	BurnTimerEndFrame(nCyclesTotal[1]);
	ZetClose();

	if (pBurnSoundOut) {
		INT32 nSegmentLength = nBurnSoundLen - nSoundBufferPos;
		INT16* pSoundBuf = pBurnSoundOut + (nSoundBufferPos << 1);

		if (nSegmentLength) {
			RF5C68PCMUpdate(pSoundBuf, nSegmentLength);
		}
	}

	ZetOpen(0);
	if (pBurnSoundOut) BurnYM3438Update(pBurnSoundOut, nBurnSoundLen);
	ZetClose();

	if (pBurnDraw) {
		System18Render();
	}

	return 0;
}
