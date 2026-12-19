/* burn_ym2413.h - declarations only: the YM2413 boards (Korean System 16B) are not part of ZZSystem16. */
#ifndef ZZS_BURN_YM2413_H
#define ZZS_BURN_YM2413_H
INT32 BurnYM2413Init(INT32 nClockFrequency);
void BurnYM2413SetRoute(INT32 nIndex, double nVolume, INT32 nRouteDir);
void BurnYM2413Reset();
void BurnYM2413Exit();
extern void (*BurnYM2413Render)(INT16* pSoundBuf, INT32 nSegmentLength);
void BurnYM2413Scan(INT32 nAction);
void BurnYM2413Write(INT32 Address, const UINT8 nValue);
#define BURN_SND_YM2413_YM2413_ROUTE_1		0
#define BURN_SND_YM2413_YM2413_ROUTE_2		1
#define BurnYM2413SetAllRoutes(v, d) \
	BurnYM2413SetRoute(BURN_SND_YM2413_YM2413_ROUTE_1, v, d); \
	BurnYM2413SetRoute(BURN_SND_YM2413_YM2413_ROUTE_2, v, d);
#endif
