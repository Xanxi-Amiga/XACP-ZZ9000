/*
 * m68000_intf.h - FBNeo's "Sek" 68000 interface, declared for an implementation on the Cyclone
 * 68000 core (zzn_sek.cpp). Same names and semantics as FBNeo src/cpu/m68000_intf.h for what
 * the Neo Geo driver uses; one 68000. Memory as FBNeo: host-order 16-bit words (byte A at A ^ 1).
 * Original code. ASCII only.
 */
#pragma once
#ifndef _M68000_INTF_H
#define _M68000_INTF_H
#include <stdint.h>
#undef __fastcall
#define __fastcall
extern "C" {
#include "Cyclone.h"
}

#define SEK_MAX         (1)
#define SEK_BITS        (10)
#define SEK_PAGE_COUNT  (1 << (24 - SEK_BITS))
#define SEK_SHIFT       (SEK_BITS)
#define SEK_PAGE_SIZE   (1 << SEK_BITS)
#define SEK_PAGEM       (SEK_PAGE_SIZE - 1)
#define SEK_WADD        (SEK_PAGE_COUNT)
#define SEK_MASK        (SEK_WADD - 1)
#define SEK_MAXHANDLER  (10)

typedef UINT8  (__fastcall *pSekReadByteHandler)(UINT32 a);
typedef void   (__fastcall *pSekWriteByteHandler)(UINT32 a, UINT8 d);
typedef UINT16 (__fastcall *pSekReadWordHandler)(UINT32 a);
typedef void   (__fastcall *pSekWriteWordHandler)(UINT32 a, UINT16 d);
typedef UINT32 (__fastcall *pSekReadLongHandler)(UINT32 a);
typedef void   (__fastcall *pSekWriteLongHandler)(UINT32 a, UINT32 d);
typedef INT32  (__fastcall *pSekResetCallback)();
typedef INT32  (__fastcall *pSekRTECallback)();
typedef INT32  (__fastcall *pSekIrqCallback)(INT32 irq);
typedef INT32  (__fastcall *pSekCmpCallback)(UINT32 val, INT32 reg);
typedef INT32  (__fastcall *pSekTASCallback)();

struct SekExt {
	UINT8 *MemMap[SEK_PAGE_COUNT * 3];
	pSekReadByteHandler  ReadByte[SEK_MAXHANDLER];
	pSekWriteByteHandler WriteByte[SEK_MAXHANDLER];
	pSekReadWordHandler  ReadWord[SEK_MAXHANDLER];
	pSekWriteWordHandler WriteWord[SEK_MAXHANDLER];
	pSekReadLongHandler  ReadLong[SEK_MAXHANDLER];
	pSekWriteLongHandler WriteLong[SEK_MAXHANDLER];
	pSekResetCallback    ResetCallback;
	pSekRTECallback      RTECallback;
	pSekIrqCallback      IrqCallback;
	pSekCmpCallback      CmpCallback;
	pSekTASCallback      TASCallback;
};

#define SEK_DEF_READ_WORD(i, a) { UINT16 d; d = (UINT16)(pSekExt->ReadByte[i](a) << 8); d |= (UINT16)(pSekExt->ReadByte[i]((a) + 1)); return d; }
#define SEK_DEF_WRITE_WORD(i, a, d) { pSekExt->WriteByte[i]((a),(UINT8)((d) >> 8)); pSekExt->WriteByte[i]((a) + 1, (UINT8)((d) & 0xff)); }
#define SEK_DEF_READ_LONG(i, a) { UINT32 d; d = pSekExt->ReadWord[i](a) << 16; d |= pSekExt->ReadWord[i]((a) + 2); return d; }
#define SEK_DEF_WRITE_LONG(i, a, d) { pSekExt->WriteWord[i]((a),(UINT16)((d) >> 16)); pSekExt->WriteWord[i]((a) + 2,(UINT16)((d) & 0xffff)); }

#define M68K_INT_ACK_AUTOVECTOR (-1)

extern struct SekExt *pSekExt;
extern INT32 nSekActive;
extern INT32 nSekCyclesTotal, nSekCyclesScanline, nSekCyclesSegment, nSekCyclesDone, nSekCyclesToDo;
extern struct Cyclone zzn_cyc;
extern INT32 zzn_cyc_running;

UINT32 SekReadByte(UINT32 a);
UINT32 SekReadWord(UINT32 a);
UINT32 SekReadLong(UINT32 a);
void SekWriteByte(UINT32 a, UINT8 d);
void SekWriteWord(UINT32 a, UINT16 d);
void SekWriteLong(UINT32 a, UINT32 d);
void SekWriteByteROM(UINT32 a, UINT8 d);
void SekWriteWordROM(UINT32 a, UINT16 d);
void SekWriteLongROM(UINT32 a, UINT32 d);

INT32 SekInit(INT32 nCount, INT32 nCPUType);
void  SekExit();
void  SekNewFrame();
void  SekSetCyclesScanline(INT32 nCycles);
void  SekClose();
void  SekOpen(const INT32 i);
INT32 SekGetActive();
void  SekSetIRQLine(const INT32 line, INT32 status);
void  SekReset();
void  SekRunEnd();
void  SekRunAdjust(const INT32 nCycles);
INT32 SekRun(const INT32 nCycles);
void  SekCyclesBurnRun(INT32 nCycles);

inline static INT32 SekIdle(INT32 nCycles) { nSekCyclesTotal += nCycles; return nCycles; }
inline static INT32 SekTotalCycles()
{
	return nSekCyclesTotal + nSekCyclesToDo - (zzn_cyc_running ? zzn_cyc.cycles : 0);
}
inline static INT32 SekCurrentScanline() { return SekTotalCycles() / nSekCyclesScanline; }

#define SM_READ  (1)
#define SM_WRITE (2)
#define SM_FETCH (4)
#define SM_ROM   (SM_READ | SM_FETCH)
#define SM_RAM   (SM_READ | SM_WRITE | SM_FETCH)

INT32 SekMapMemory(UINT8 *pMemory, UINT32 nStart, UINT32 nEnd, INT32 nType);
INT32 SekMapHandler(uintptr_t nHandler, UINT32 nStart, UINT32 nEnd, INT32 nType);
INT32 SekSetReadByteHandler(INT32 i, pSekReadByteHandler pHandler);
INT32 SekSetWriteByteHandler(INT32 i, pSekWriteByteHandler pHandler);
INT32 SekSetReadWordHandler(INT32 i, pSekReadWordHandler pHandler);
INT32 SekSetWriteWordHandler(INT32 i, pSekWriteWordHandler pHandler);
INT32 SekSetReadLongHandler(INT32 i, pSekReadLongHandler pHandler);
INT32 SekSetWriteLongHandler(INT32 i, pSekWriteLongHandler pHandler);
INT32 SekSetResetCallback(pSekResetCallback pCallback);
INT32 SekSetRTECallback(pSekRTECallback pCallback);
INT32 SekSetIrqCallback(pSekIrqCallback pCallback);
INT32 SekSetCmpCallback(pSekCmpCallback pCallback);
INT32 SekGetPC(INT32 n);
INT32 SekScan(INT32 nAction);

#endif
