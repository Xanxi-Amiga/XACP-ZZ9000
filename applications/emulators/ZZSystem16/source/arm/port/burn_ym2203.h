/* burn_ym2203.h - declarations only: the YM2203 boards (Hang-On family) are not part of ZZSystem16
   (fm.c holds the chip, the FB Alpha wrapper burn_ym2203.cpp is not built). */
#ifndef ZZS_BURN_YM2203_H
#define ZZS_BURN_YM2203_H
typedef void (*FM_IRQHANDLER)(INT32, INT32);
INT32 BurnYM2203Init(INT32 num, INT32 nClockFrequency, FM_IRQHANDLER IRQCallback, INT32 (*StreamCallback)(INT32), double (*GetTimeCallback)(), INT32 bAddSignal);
void BurnYM2203SetRoute(INT32 nChip, INT32 nIndex, double nVolume, INT32 nRouteDir);
void BurnYM2203Reset();
void BurnYM2203Exit();
extern void (*BurnYM2203Update)(INT16* pSoundBuf, INT32 nSegmentEnd);
void BurnYM2203Scan(INT32 nAction, INT32* pnMin);
extern "C" UINT8 YM2203Read(INT32 n, INT32 a);          /* fm.c */
extern "C" INT32 YM2203Write(INT32 n, INT32 a, UINT8 v);
#define BURN_SND_YM2203_YM2203_ROUTE		0
#define BURN_SND_YM2203_AY8910_ROUTE_1		1
#define BURN_SND_YM2203_AY8910_ROUTE_2		2
#define BURN_SND_YM2203_AY8910_ROUTE_3		3
/* the timer interface the YM2203 / YM2612 boards drive (burn/timer.h) */
INT32 BurnTimerAttachZet(INT32 nClockspeed);
INT32 BurnTimerUpdate(INT32 nCycles);
void BurnTimerEndFrame(INT32 nCycles);
#define BurnYM2203Read(i, a) YM2203Read(i, a)
#define BurnYM2203Write(i, a, n) YM2203Write(i, a, n)
#endif
