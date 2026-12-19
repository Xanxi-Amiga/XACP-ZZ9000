/*
 * z80_intf.h - the "Zet" Z80 interface of FB Alpha, implemented on CZ80 by zzs_zet.cpp.
 * Same names and semantics as FB Alpha 2012 src/cpu/z80_intf.h, one CPU. ASCII only.
 */
#ifndef ZZS_Z80_INTF_H
#define ZZS_Z80_INTF_H

/* newlib's <sys/cdefs.h> defines __fastcall as an x86 attribute, which ARM GCC ignores with a
   warning: the FB Alpha handlers use no calling convention here */
#include <sys/cdefs.h>
#undef __fastcall
#define __fastcall

#define ZET_IRQSTATUS_NONE 0
#define ZET_IRQSTATUS_ACK  1
#define ZET_IRQSTATUS_AUTO 2

#define ZetRaiseIrq(n) ZetSetIRQLine(n, ZET_IRQSTATUS_AUTO)
#define ZetLowerIrq() ZetSetIRQLine(0, ZET_IRQSTATUS_NONE)

INT32 ZetInit(INT32 nCount);
void  ZetExit();
void  ZetNewFrame();
void  ZetOpen(INT32 nCPU);
void  ZetClose();
INT32 ZetGetActive();
INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem);
INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem01, UINT8 *Mem02);
INT32 ZetMemCallback(INT32 nStart, INT32 nEnd, INT32 nMode);
void  ZetReset();
INT32 ZetGetPC(INT32 n);
INT32 ZetScan(INT32 nAction);
INT32 ZetRun(INT32 nCycles);
void  ZetRunEnd();
void  ZetSetIRQLine(const INT32 line, const INT32 status);
INT32 ZetNmi();
INT32 ZetIdle(INT32 nCycles);
INT32 ZetTotalCycles();
void  ZetSetReadHandler(UINT8 (__fastcall *pHandler)(UINT16));
void  ZetSetWriteHandler(void (__fastcall *pHandler)(UINT16, UINT8));
void  ZetSetInHandler(UINT8 (__fastcall *pHandler)(UINT16));
void  ZetSetOutHandler(void (__fastcall *pHandler)(UINT16, UINT8));

#endif
