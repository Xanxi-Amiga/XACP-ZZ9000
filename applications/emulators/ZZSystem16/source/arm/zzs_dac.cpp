/*
 * zzs_dac.cpp - the DAC of the System 16A sound board (fed by the N7751), FB Alpha interface.
 *
 * Built on FB Alpha 2012 burn/snd/dac.cpp: each chip holds its output level; a write first
 * extends the current level up to the sample position the sync callback gives (the time of the
 * N7751 in the frame), DACUpdate extends every chip to the end of the frame and adds the levels
 * into the frame's sound buffer (or copies them), with clipping.
 *
 * Three differences:
 *  - the levels of an unsigned DAC are centred on code 0x80, as in MAME, with the same swing
 *    as FB Alpha (FB Alpha maps 0..255 to 0..32767, a constant offset in the mix); a chip
 *    starts at the centre, so the first write of a quiet level is not a step;
 *  - the DAC output goes through a first-order high-pass at 10 Hz, the coupling capacitor of
 *    the board's output: a level the N7751 leaves held between two voices fades out in a few
 *    tens of milliseconds instead of staying in the mix, where every break of the sound
 *    stream (start, underrun, exit) turned it into a click;
 *  - the two mixing buffers are static and sized for the longest frame the blob ever asks for
 *    (FB Alpha allocates them once, at the length of the first frame, while the sound length
 *    here follows the rate of the Amiga side from frame to frame), and nothing is allocated in
 *    the arena that is reused by the next game.
 *
 * Distributed under the FB Alpha licence (licenses/FBAlpha-License.txt), as the code it is
 * derived from. ASCII only.
 */
#include "burnint.h"
#include "burn_sound.h"
#include "dac.h"

#define DAC_NUM  8
#define DAC_LEN  1024                           /* zzs_machine.cpp: SND_MAX */
#define DAC_HPF_HZ 10.0                         /* output coupling of the sound board */

struct dac_info {
	INT16 Output;
	double nVolume;
	INT32 nCurrentPosition;
	INT32 Initialized;
	INT32 OutputDir;
	INT32 (*pSyncCallback)();
};

static struct dac_info dac_table[DAC_NUM];
static INT16 UnsignedVolTable[256];
static INT16 SignedVolTable[256];
static INT16 lBuffer[DAC_LEN];
static INT16 rBuffer[DAC_LEN];
static INT32 NumChips;
static INT32 bAddSignal;
static float hp_in[2], hp_out[2];               /* high-pass state, left and right */

static INT32 frame_len(void)
{
	return (nBurnSoundLen < DAC_LEN) ? nBurnSoundLen : DAC_LEN;
}

static void UpdateStream(INT32 chip, INT32 length)
{
	struct dac_info *ptr = &dac_table[chip];
	INT16 *lbuf, *rbuf;
	INT16 lOut, rOut;

	if (ptr->Initialized == 0) return;
	if (length > frame_len()) length = frame_len();
	length -= ptr->nCurrentPosition;
	if (length <= 0) return;

	lbuf = lBuffer + ptr->nCurrentPosition;
	rbuf = rBuffer + ptr->nCurrentPosition;
	lOut = ((ptr->OutputDir & BURN_SND_ROUTE_LEFT) == BURN_SND_ROUTE_LEFT) ? ptr->Output : 0;
	rOut = ((ptr->OutputDir & BURN_SND_ROUTE_RIGHT) == BURN_SND_ROUTE_RIGHT) ? ptr->Output : 0;
	ptr->nCurrentPosition += length;

	while (length--) {
		*lbuf = (INT16)(*lbuf + lOut); lbuf++;
		*rbuf = (INT16)(*rbuf + rOut); rbuf++;
	}
}

/* y[n] = x[n] - x[n-1] + k * y[n-1], k = 1 - 2 pi f / rate */
static INT32 high_pass(INT32 ch, INT32 x, float k)
{
	float y = (float)x - hp_in[ch] + k * hp_out[ch];
	hp_in[ch] = (float)x;
	hp_out[ch] = y;
	if (y > 32767.0f) return 32767;
	if (y < -32768.0f) return -32768;
	return (INT32)y;
}

void DACUpdate(INT16 *Buffer, INT32 Length)
{
	INT32 i, l, r;
	float k = 1.0f - (float)(6.283185307 * DAC_HPF_HZ / (double)(nBurnSoundRate > 0 ? nBurnSoundRate : 22050));

	for (i = 0; i < NumChips; i++)
		UpdateStream(i, frame_len());
	if (Length > DAC_LEN) Length = DAC_LEN;
	for (i = 0; i < Length; i++) {
		l = high_pass(0, lBuffer[i], k);
		r = high_pass(1, rBuffer[i], k);
		if (bAddSignal) {
			Buffer[0] = BURN_SND_CLIP((INT32)(l + Buffer[0]));
			Buffer[1] = BURN_SND_CLIP((INT32)(r + Buffer[1]));
		} else {
			Buffer[0] = (INT16)l;
			Buffer[1] = (INT16)r;
		}
		Buffer += 2;
		lBuffer[i] = 0;
		rBuffer[i] = 0;
	}
	for (i = 0; i < NumChips; i++)
		dac_table[i].nCurrentPosition = 0;
}

void DACWrite(INT32 Chip, UINT8 Data)
{
	struct dac_info *ptr = &dac_table[Chip];
	UpdateStream(Chip, ptr->pSyncCallback());
	ptr->Output = (INT16)(UnsignedVolTable[Data] * ptr->nVolume);
}

void DACSignedWrite(INT32 Chip, UINT8 Data)
{
	struct dac_info *ptr = &dac_table[Chip];
	UpdateStream(Chip, ptr->pSyncCallback());
	ptr->Output = (INT16)(SignedVolTable[Data] * ptr->nVolume);
}

void DACInit(INT32 Num, UINT32 Clock, INT32 bAdd, INT32 (*pSyncCB)())
{
	struct dac_info *ptr = &dac_table[Num];
	INT32 i;

	(void)Clock;
	NumChips = Num + 1;
	memset(ptr, 0, sizeof(*ptr));
	ptr->Initialized = 1;
	ptr->nVolume = 1.00;
	ptr->OutputDir = BURN_SND_ROUTE_BOTH;
	ptr->pSyncCallback = pSyncCB;
	for (i = 0; i < 256; i++) {
		UnsignedVolTable[i] = (INT16)((i - 0x80) * 0x101 / 2);
		SignedVolTable[i] = (INT16)(i * 0x101 - 0x8000);
	}
	bAddSignal = bAdd;
	memset(lBuffer, 0, sizeof(lBuffer));
	memset(rBuffer, 0, sizeof(rBuffer));
	hp_in[0] = hp_in[1] = hp_out[0] = hp_out[1] = 0.0f;
}

void DACSetRoute(INT32 Chip, double nVolume, INT32 nRouteDir)
{
	dac_table[Chip].nVolume = nVolume;
	dac_table[Chip].OutputDir = nRouteDir;
}

void DACReset()
{
	INT32 i;
	for (i = 0; i < NumChips; i++) {
		dac_table[i].nCurrentPosition = 0;
		dac_table[i].Output = 0;                /* the centre: code 0x80 */
	}
	hp_in[0] = hp_in[1] = hp_out[0] = hp_out[1] = 0.0f;
}

void DACExit()
{
	INT32 i;
	for (i = 0; i < DAC_NUM; i++) {
		dac_table[i].Initialized = 0;
		dac_table[i].pSyncCallback = NULL;
	}
	NumChips = 0;
}

INT32 DACScan(INT32 nAction, INT32 *pnMin)
{
	(void)nAction;
	if (pnMin) *pnMin = 0x029719;
	return 0;
}
