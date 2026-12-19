/*
 * zzs_stubs.cpp - definitions for the parts of FB Alpha that the System 16 and 18 driver files name
 * but that this blob does not run: the boards of the other Sega driver files (Hang-On, Out Run,
 * X Board, Y Board), the sound chips of those boards (YM2203, YM2413, Sega PCM), the light gun,
 * and what fm.c needs for the chips it also contains (YM2203, YM2608, YM2610: their SSG and
 * ADPCM parts, update requests and state saving), of which only the YM2612 / YM3438 is used.
 *
 * sys16_run.cpp holds the code of every board of the family; the System 16A, 16B and 18 games of
 * the catalog never reach these functions (zzc_rom.c refuses any other board). Each one does
 * nothing and returns 0 / 0xFF (open bus), so that a wrong board would show as a game that does
 * not start, never as a crash.
 *
 * Original ZZSystem16 code. ASCII only.
 */
#include "burnint.h"
#include "sys16.h"
#include "segapcm.h"
#include "burn_sound.h"

/* library flags of burn.cpp / burn_sound.cpp that the copied files read */
bool  bBurnUseASMCPUEmulation = false;
UINT8 DebugSnd_YM2151Initted = 0;
UINT8 DebugSnd_UPD7759Initted = 0;
UINT8 DebugCPU_I8039Initted = 0;
UINT8 DebugDev_8255PPIInitted = 0;
UINT8 DebugSnd_YM2612Initted = 0;
UINT8 DebugSnd_RF5C68Initted = 0;
INT16 Precalc[4096 * 4];                        /* burn_sound.cpp: used with nFMInterpolation 3 only */

static INT32 __cdecl zzs_acb(struct BurnArea *pba) { (void)pba; return 0; }
INT32 (__cdecl *BurnAcb)(struct BurnArea *pba) = zzs_acb;   /* save states: not used */

/* FBNeo names the MCS-51 core needs (arm/port/zzs_fbneo_compat.h): random numbers of its DS5002FP
   variant, which no game here uses */
unsigned int BurnRandom() { static unsigned int s = 0x5A5A1234u; s = s * 1103515245u + 12345u; return s >> 16; }
void BurnRandomScan(int nAction) { (void)nAction; }

/* --- boards of the other driver files ----------------------------------------------------- */
#define RB(name) UINT8 __fastcall name(UINT32) { return 0xFF; }
#define RW(name) UINT16 __fastcall name(UINT32) { return 0xFFFF; }
#define WB(name) void __fastcall name(UINT32, UINT8) { }
#define WW(name) void __fastcall name(UINT32, UINT16) { }
RB(HangonReadByte) RW(HangonReadWord) WB(HangonWriteByte) WW(HangonWriteWord)
RB(OutrunReadByte) RW(OutrunReadWord) WB(OutrunWriteByte) WW(OutrunWriteWord)
RB(Outrun2ReadByte) WB(Outrun2WriteByte) WW(Outrun2WriteWord)
RB(XBoardReadByte) RW(XBoardReadWord) WB(XBoardWriteByte) WW(XBoardWriteWord)
RB(XBoard2ReadByte) RW(XBoard2ReadWord) WB(XBoard2WriteByte) WW(XBoard2WriteWord)
RB(YBoardReadByte) RW(YBoardReadWord) WB(YBoardWriteByte) WW(YBoardWriteWord)
RW(YBoard2ReadWord) WW(YBoard2WriteWord)
RB(YBoard3ReadByte) RW(YBoard3ReadWord) WW(YBoard3WriteWord)
void HangonPPI0WritePortA(UINT8) { }
void HangonPPI0WritePortB(UINT8) { }
void HangonPPI0WritePortC(UINT8) { }
UINT8 HangonPPI1ReadPortC() { return 0xFF; }
void HangonPPI1WritePortA(UINT8) { }
void OutrunPPI0WritePortC(UINT8) { }

/* --- YM2203, YM2413 ------------------------------------------------------------------------- */
INT32 BurnYM2203Init(INT32, INT32, FM_IRQHANDLER, INT32 (*)(INT32), double (*)(), INT32) { return 0; }
void BurnYM2203SetRoute(INT32, INT32, double, INT32) { }
void BurnYM2203Reset() { }
void BurnYM2203Exit() { }
static void zzs_no_update(INT16 *, INT32) { }
void (*BurnYM2203Update)(INT16 *pSoundBuf, INT32 nSegmentEnd) = zzs_no_update;
void BurnYM2203Scan(INT32, INT32 *) { }

INT32 BurnYM2413Init(INT32) { return 0; }
void BurnYM2413SetRoute(INT32, double, INT32) { }
void BurnYM2413Reset() { }
void BurnYM2413Exit() { }
void (*BurnYM2413Render)(INT16 *pSoundBuf, INT32 nSegmentLength) = zzs_no_update;
void BurnYM2413Scan(INT32) { }
void BurnYM2413Write(INT32, const UINT8) { }

/* --- Sega PCM -------------------------------------------------------------------------------- */
void SegaPCMUpdate(INT16 *, INT32) { }
void SegaPCMInit(INT32, INT32, INT32, UINT8 *, INT32) { }
void SegaPCMSetRoute(INT32, INT32, double, INT32) { }
void SegaPCMExit() { }
INT32 SegaPCMScan(INT32, INT32 *) { return 0; }
UINT8 SegaPCMRead(INT32, UINT32) { return 0xFF; }
void SegaPCMWrite(INT32, UINT32, UINT8) { }

/* --- light gun -------------------------------------------------------------------------------- */
INT32 nBurnGunNumPlayers = 0;
INT32 BurnGunX[MAX_GUNS];
INT32 BurnGunY[MAX_GUNS];
void BurnGunInit(INT32, bool) { }
void BurnGunExit() { }
void BurnGunScan() { }
void BurnGunDrawTarget(INT32, INT32, INT32) { }
void BurnGunMakeInputs(INT32, INT16, INT16) { }
UINT8 BurnGunReturnX(INT32) { return 0; }
UINT8 BurnGunReturnY(INT32) { return 0; }

/* --- fm.c: the parts of the YM2203, YM2608 and YM2610 it also holds --------------------------- */
extern "C" {
INT32 ay8910_index_ym = 0;
void AY8910_set_clock(INT32, INT32) { }
void AY8910Reset(INT32) { }
void AY8910Write(INT32, INT32, INT32) { }
INT32 AY8910Read(INT32) { return 0xFF; }

struct deltat_adpcm_state;
UINT8 YM_DELTAT_ADPCM_Read(struct deltat_adpcm_state *) { return 0; }
void YM_DELTAT_ADPCM_Write(struct deltat_adpcm_state *, int, int) { }
void YM_DELTAT_ADPCM_Reset(struct deltat_adpcm_state *, int, int) { }
void YM_DELTAT_ADPCM_CALC(struct deltat_adpcm_state *) { }
void YM_DELTAT_postload(struct deltat_adpcm_state *, UINT8 *) { }
void YM_DELTAT_savestate(const char *, int, struct deltat_adpcm_state *) { }

void BurnYM2203UpdateRequest() { }
void BurnYM2608UpdateRequest() { }
void BurnYM2610UpdateRequest() { }
}

/* state saving of the FM cores (FB Alpha state.cpp): not used */
extern "C" {
void state_save_register_func_postload(void (*)()) { }
void state_save_register_INT8(const char *, INT32, const char *, INT8 *, unsigned) { }
void state_save_register_UINT8(const char *, INT32, const char *, UINT8 *, unsigned) { }
void state_save_register_INT16(const char *, INT32, const char *, INT16 *, unsigned) { }
void state_save_register_UINT16(const char *, INT32, const char *, UINT16 *, unsigned) { }
void state_save_register_INT32(const char *, INT32, const char *, INT32 *, unsigned) { }
void state_save_register_UINT32(const char *, INT32, const char *, UINT32 *, unsigned) { }
void state_save_register_int(const char *, INT32, const char *, INT32 *) { }
void state_save_register_float(const char *, INT32, const char *, float *, unsigned) { }
void state_save_register_double(const char *, INT32, const char *, double *, unsigned) { }
}
