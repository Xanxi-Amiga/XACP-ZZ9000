/*
 * dac_test.cpp - host check of arm/zzs_dac.cpp: centred levels and the output high-pass.
 *
 * A quiet level (code 0x80) must not reach the mix at all; a level held away from the centre
 * must give one step of the expected height and then fade out within a fraction of a second.
 * ASCII only.
 */
#include "burnint.h"
#include "dac.h"
#include <string.h>

static INT32 sync_zero(void) { return 0; }

/* Returns 0 when right; *step is the first sample after the write of 0xFF, *after_100ms and
   *after_1s the level 6 and 60 frames later. */
extern "C" int zzs_dac_test(int *step, int *after_100ms, int *after_1s)
{
	static INT16 buf[2 * 1024];
	const INT32 len = 368;
	INT32 saved_len = nBurnSoundLen, saved_rate = nBurnSoundRate;
	INT32 f, i, fail = 0;

	nBurnSoundLen = len;
	nBurnSoundRate = 22050;
	DACInit(0, 0, 1, sync_zero);
	DACSetRoute(0, 0.80, BURN_SND_ROUTE_BOTH);

	/* the chip starts at the centre and code 0x80 is the centre: silence */
	for (f = 0; f < 3; f++) {
		memset(buf, 0, sizeof(buf));
		if (f == 1) DACWrite(0, 0x80);
		DACUpdate(buf, len);
		for (i = 0; i < 2 * len; i++)
			if (buf[i] != 0) fail |= 1;
	}

	/* 0xFF held: (0xFF - 0x80) * 0x101 / 2 * 0.80 = 13055, then the 10 Hz high-pass */
	for (f = 0; f <= 60; f++) {
		memset(buf, 0, sizeof(buf));
		if (f == 0) DACWrite(0, 0xFF);
		DACUpdate(buf, len);
		if (f == 0) *step = buf[0];
		if (f == 6) *after_100ms = buf[2 * (len - 1)];
		if (f == 60) *after_1s = buf[2 * (len - 1)];
		if (buf[0] != buf[1]) fail |= 2;
	}
	if (*step < 12900 || *step > 13200) fail |= 4;
	if (*after_100ms < 0 || *after_100ms > 200) fail |= 8;
	if (*after_1s < -2 || *after_1s > 2) fail |= 16;

	DACExit();
	nBurnSoundLen = saved_len;
	nBurnSoundRate = saved_rate;
	return fail;
}
