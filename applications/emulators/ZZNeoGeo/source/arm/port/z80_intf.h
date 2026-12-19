/*
 * z80_intf.h - FBNeo's "Zet" Z80 interface, declared for an implementation on CZ80 (zzn_zet.cpp).
 * Same names and semantics as FBNeo src/cpu/z80_intf.h for what the Neo Geo driver and the FM
 * timers use; one Z80. Original code. ASCII only.
 */
#ifndef _Z80_INTF_H
#define _Z80_INTF_H
#undef __fastcall
#define __fastcall

INT32 ZetInit(INT32 nCount);
void  ZetExit();
void  ZetNewFrame();
void  ZetOpen(INT32 nCPU);
void  ZetClose();
INT32 ZetGetActive();
INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem);
INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem01, UINT8 *Mem02);
void  ZetMapMemory(UINT8 *Mem, INT32 nStart, INT32 nEnd, INT32 nFlags);
INT32 ZetMemCallback(INT32 nStart, INT32 nEnd, INT32 nMode);
void  ZetReset();
UINT32 ZetGetPC(INT32 n);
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
void  ZetSetHALT(INT32 nStatus);
#define ZetSetBUSREQLine ZetSetHALT
void  ZetSetRESETLine(INT32 nStatus);

extern struct cpu_core_config ZetConfig;
#define BurnTimerAttachZet(clock) BurnTimerAttach(&ZetConfig, clock)
#endif
