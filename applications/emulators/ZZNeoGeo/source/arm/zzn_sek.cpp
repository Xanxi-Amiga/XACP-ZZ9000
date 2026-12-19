/*
 * zzn_sek.cpp - FBNeo's "Sek" 68000 interface on the Cyclone 68000 core (one CPU), for the Neo
 * Geo driver. The bus code is the ZZSystem16 one (paged map + handlers, host-order words); the
 * run / IRQ / cycle accounting follows FBNeo's m68000_intf.cpp (Musashi build):
 *   SekRun(n)        runs n cycles; returns the cycles done
 *   SekTotalCycles() total of the frame, inside a run too
 *   SekRunEnd()      ends the running slice after the current instruction
 *   SekRunAdjust(n)  lengthens or shortens the running slice
 *   SekSetIRQLine()  ACK: level held until cleared; AUTO/HOLD: released when taken. A level set
 *                    during a run ends the slice, so that it is taken before the next instruction
 *                    (the driver loops on SekTotalCycles and runs the rest).
 * The time spent in the 68000 (PMU cycles, handlers included) and the part of it the Z80 took
 * inside the handlers (zzn_zet.cpp) are kept for the report (zzn_sek_take_cycles).
 * Original ZZNeoGeo code (the bus part from ZZSystem16). ASCII only.
 */
#include "burnint.h"
#include "m68000_intf.h"

extern "C" unsigned int zzc_pmu_cycles(void);
static UINT32 g_run_cycles;               /* PMU cycles inside SekRun */
UINT32 zzn_z80_nested_cycles;             /* PMU cycles of the Z80 runs made inside SekRun (zzn_zet.cpp) */
extern "C" UINT32 zzn_sek_take_cycles(UINT32 *nested_z80)
{
	UINT32 v = g_run_cycles;
	*nested_z80 = zzn_z80_nested_cycles;
	g_run_cycles = 0;
	zzn_z80_nested_cycles = 0;
	return v;
}

static struct SekExt g_ext;
struct SekExt *pSekExt = &g_ext;
INT32 nSekActive = -1;
INT32 nSekCyclesTotal, nSekCyclesScanline = 1, nSekCyclesSegment, nSekCyclesDone, nSekCyclesToDo;
struct Cyclone zzn_cyc;
INT32 zzn_cyc_running;
static int g_irq_auto, g_in_reset;
static UINT16 g_trap_page[SEK_PAGE_SIZE / 2];
UINT32 zzn_sek_bad_exec, zzn_sek_irq_taken;

#define FIND_R(a) (g_ext.MemMap[(a) >> SEK_SHIFT])
#define FIND_W(a) (g_ext.MemMap[((a) >> SEK_SHIFT) + SEK_WADD])
#define FIND_F(a) (g_ext.MemMap[((a) >> SEK_SHIFT) + SEK_WADD * 2])

static UINT8 __fastcall DefReadByte(UINT32) { return 0xFF; }
static void  __fastcall DefWriteByte(UINT32, UINT8) { }

static inline UINT16 HRW(uintptr_t h, UINT32 a)
{
	if (g_ext.ReadWord[h]) return g_ext.ReadWord[h](a);
	return (UINT16)((g_ext.ReadByte[h](a) << 8) | g_ext.ReadByte[h](a + 1));
}
static inline void HWW(uintptr_t h, UINT32 a, UINT16 d)
{
	if (g_ext.WriteWord[h]) { g_ext.WriteWord[h](a, d); return; }
	g_ext.WriteByte[h](a, (UINT8)(d >> 8));
	g_ext.WriteByte[h](a + 1, (UINT8)d);
}

static unsigned int cyc_read8(unsigned int a)
{
	UINT8 *pr; a &= 0xFFFFFF; pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) return pr[(a ^ 1) & SEK_PAGEM];
	return g_ext.ReadByte[(uintptr_t)pr](a);
}
static unsigned int cyc_read16(unsigned int a)
{
	UINT8 *pr; a &= 0xFFFFFE; pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) return *((UINT16 *)(pr + (a & SEK_PAGEM)));
	return HRW((uintptr_t)pr, a);
}
static unsigned int cyc_read32(unsigned int a)
{
	UINT8 *pr; a &= 0xFFFFFE; pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER && (a & SEK_PAGEM) <= SEK_PAGE_SIZE - 4) {
		UINT16 *pw = (UINT16 *)(pr + (a & SEK_PAGEM));
		return ((UINT32)pw[0] << 16) | pw[1];
	}
	if ((uintptr_t)pr < SEK_MAXHANDLER && g_ext.ReadLong[(uintptr_t)pr]) return g_ext.ReadLong[(uintptr_t)pr](a);
	return (cyc_read16(a) << 16) | cyc_read16(a + 2);
}
static void cyc_write8(unsigned int a, unsigned char d)
{
	UINT8 *pr; a &= 0xFFFFFF; pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) { pr[(a ^ 1) & SEK_PAGEM] = d; return; }
	g_ext.WriteByte[(uintptr_t)pr](a, d);
}
static void cyc_write16(unsigned int a, unsigned short d)
{
	UINT8 *pr; a &= 0xFFFFFE; pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) { *((UINT16 *)(pr + (a & SEK_PAGEM))) = d; return; }
	HWW((uintptr_t)pr, a, d);
}
static void cyc_write32(unsigned int a, unsigned int d)
{
	UINT8 *pr; a &= 0xFFFFFE; pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER && (a & SEK_PAGEM) <= SEK_PAGE_SIZE - 4) {
		UINT16 *pw = (UINT16 *)(pr + (a & SEK_PAGEM));
		pw[0] = (UINT16)(d >> 16); pw[1] = (UINT16)d; return;
	}
	if ((uintptr_t)pr < SEK_MAXHANDLER && g_ext.WriteLong[(uintptr_t)pr]) { g_ext.WriteLong[(uintptr_t)pr](a, d); return; }
	cyc_write16(a, (unsigned short)(d >> 16));
	cyc_write16(a + 2, (unsigned short)d);
}
static unsigned int cyc_fetch8(unsigned int a)
{
	UINT8 *pf; a &= 0xFFFFFF; pf = FIND_F(a);
	if ((uintptr_t)pf >= SEK_MAXHANDLER) return pf[(a ^ 1) & SEK_PAGEM];
	return cyc_read8(a);
}
static unsigned int cyc_fetch16(unsigned int a)
{
	UINT8 *pf; a &= 0xFFFFFE; pf = FIND_F(a);
	if ((uintptr_t)pf >= SEK_MAXHANDLER) return *((UINT16 *)(pf + (a & SEK_PAGEM)));
	return cyc_read16(a);
}
static unsigned int cyc_fetch32(unsigned int a) { return (cyc_fetch16(a) << 16) | cyc_fetch16(a + 2); }

static unsigned int cyc_checkpc(unsigned int pc)
{
	UINT32 a = (pc - (UINT32)zzn_cyc.membase) & 0xFFFFFF;
	UINT8 *pf = FIND_F(a);
	if (g_in_reset || (uintptr_t)pf < SEK_MAXHANDLER) {
		if (!g_in_reset) zzn_sek_bad_exec++;
		zzn_cyc.membase = (int)((UINT32)(uintptr_t)g_trap_page - (a & ~(UINT32)SEK_PAGEM));
		return (UINT32)zzn_cyc.membase + (a & ~1u);
	}
	zzn_cyc.membase = (int)((UINT32)(uintptr_t)pf - (a & ~(UINT32)SEK_PAGEM));
	return (UINT32)zzn_cyc.membase + a;
}

static int cyc_irq_ack(int level)
{
	zzn_sek_irq_taken++;
	if (g_irq_auto) { zzn_cyc.irq = 0; g_irq_auto = 0; }
	if (g_ext.IrqCallback) {
		INT32 v = g_ext.IrqCallback(level);
		if (v >= 0) return v;
	}
	return CYCLONE_INT_ACK_AUTOVECTOR;
}
static void cyc_reset_callback(void) { if (g_ext.ResetCallback) g_ext.ResetCallback(); }
static int cyc_unrecognized_callback(void) { return 0; }

INT32 SekInit(INT32, INT32)
{
	memset(&g_ext, 0, sizeof g_ext);
	for (INT32 i = 0; i < SEK_MAXHANDLER; i++) { g_ext.ReadByte[i] = DefReadByte; g_ext.WriteByte[i] = DefWriteByte; }
	for (INT32 i = 0; i < SEK_PAGE_SIZE / 2; i++) g_trap_page[i] = 0x60FE;
	CycloneInit();
	memset(&zzn_cyc, 0, sizeof zzn_cyc);
	zzn_cyc.checkpc = cyc_checkpc;
	zzn_cyc.read8 = cyc_read8; zzn_cyc.read16 = cyc_read16; zzn_cyc.read32 = cyc_read32;
	zzn_cyc.write8 = cyc_write8; zzn_cyc.write16 = cyc_write16; zzn_cyc.write32 = cyc_write32;
	zzn_cyc.fetch8 = cyc_fetch8; zzn_cyc.fetch16 = cyc_fetch16; zzn_cyc.fetch32 = cyc_fetch32;
	zzn_cyc.IrqCallback = cyc_irq_ack;
	zzn_cyc.ResetCallback = cyc_reset_callback;
	zzn_cyc.UnrecognizedCallback = cyc_unrecognized_callback;
	nSekCyclesTotal = nSekCyclesToDo = 0; zzn_cyc_running = 0;
	return 0;
}
void  SekExit() { }
void  SekOpen(const INT32 i) { nSekActive = i; }
void  SekClose() { nSekActive = -1; }
INT32 SekGetActive() { return nSekActive; }
void  SekNewFrame() { nSekCyclesTotal = 0; nSekCyclesToDo = 0; }
void  SekSetCyclesScanline(INT32 n) { nSekCyclesScanline = n; }
INT32 SekScan(INT32) { return 0; }

UINT32 SekReadByte(UINT32 a) { return cyc_read8(a); }
UINT32 SekReadWord(UINT32 a) { return cyc_read16(a); }
UINT32 SekReadLong(UINT32 a) { return cyc_read32(a); }
void SekWriteByte(UINT32 a, UINT8 d) { cyc_write8(a, d); }
void SekWriteWord(UINT32 a, UINT16 d) { cyc_write16(a, d); }
void SekWriteLong(UINT32 a, UINT32 d) { cyc_write32(a, d); }

/* writes into what the 68000 reads (ROM patches) */
void SekWriteByteROM(UINT32 a, UINT8 d) { a &= 0xFFFFFF; UINT8 *p = FIND_R(a); if ((uintptr_t)p >= SEK_MAXHANDLER) p[(a ^ 1) & SEK_PAGEM] = d; }
void SekWriteWordROM(UINT32 a, UINT16 d) { a &= 0xFFFFFE; UINT8 *p = FIND_R(a); if ((uintptr_t)p >= SEK_MAXHANDLER) *(UINT16 *)(p + (a & SEK_PAGEM)) = d; }
void SekWriteLongROM(UINT32 a, UINT32 d) { SekWriteWordROM(a, (UINT16)(d >> 16)); SekWriteWordROM(a + 2, (UINT16)d); }

void SekReset()
{
	g_in_reset = 1;
	CycloneReset(&zzn_cyc);
	g_in_reset = 0;
	zzn_cyc.a[7] = cyc_fetch32(0);
	zzn_cyc.membase = 0;
	zzn_cyc.pc = cyc_checkpc(cyc_fetch32(4));
	if (g_ext.ResetCallback) { }
}

/* end the running slice: what is left is not done */
void SekRunEnd()
{
	if (!zzn_cyc_running) return;
	nSekCyclesToDo -= zzn_cyc.cycles;
	zzn_cyc.cycles = 0;
}
void SekRunAdjust(const INT32 n)
{
	if (!zzn_cyc_running) return;
	if (n < 0 && zzn_cyc.cycles < -n) { SekRunEnd(); return; }
	nSekCyclesToDo += n;
	zzn_cyc.cycles += n;
}
void SekCyclesBurnRun(INT32 n) { if (zzn_cyc_running) zzn_cyc.cycles -= n; }

void SekSetIRQLine(const INT32 line, INT32 status)
{
	if (status == CPU_IRQSTATUS_NONE) {
		zzn_cyc.irq = 0; g_irq_auto = 0;
		return;
	}
	zzn_cyc.irq = (unsigned char)(line & 7);
	g_irq_auto = (status != CPU_IRQSTATUS_ACK);
	/* taken before the next instruction, as Musashi does: end the running slice */
	if (zzn_cyc_running && (int)(line & 7) > (int)((zzn_cyc.srh >> 0) & 7)) SekRunEnd();
}

INT32 SekRun(const INT32 nCycles)
{
	if (nCycles <= 0) return 0;
	UINT32 t0 = zzc_pmu_cycles();
	nSekCyclesToDo = nCycles;
	zzn_cyc.cycles = nCycles;
	zzn_cyc_running = 1;
	CycloneRun(&zzn_cyc);
	zzn_cyc_running = 0;
	g_run_cycles += zzc_pmu_cycles() - t0;
	INT32 done = nSekCyclesToDo - zzn_cyc.cycles;
	nSekCyclesTotal += done;
	nSekCyclesToDo = 0;
	zzn_cyc.cycles = 0;
	return done;
}

INT32 SekMapMemory(UINT8 *pMemory, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
	UINT8 *Ptr = pMemory - nStart;
	for (UINT32 i = (nStart & ~(UINT32)SEK_PAGEM); i <= nEnd; i += SEK_PAGE_SIZE) {
		UINT8 *page = Ptr + i;
		if (nType & SM_READ)  g_ext.MemMap[i >> SEK_SHIFT] = page;
		if (nType & SM_WRITE) g_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD] = page;
		if (nType & SM_FETCH) g_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD * 2] = page;
	}
	/* a jump target may now live elsewhere: Cyclone re-reads the page at its next jump */
	return 0;
}
INT32 SekMapHandler(uintptr_t nHandler, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
	for (UINT32 i = (nStart & ~(UINT32)SEK_PAGEM); i <= nEnd; i += SEK_PAGE_SIZE) {
		if (nType & SM_READ)  g_ext.MemMap[i >> SEK_SHIFT] = (UINT8 *)nHandler;
		if (nType & SM_WRITE) g_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD] = (UINT8 *)nHandler;
		if (nType & SM_FETCH) g_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD * 2] = (UINT8 *)nHandler;
	}
	return 0;
}
INT32 SekSetReadByteHandler(INT32 i, pSekReadByteHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.ReadByte[i]  = p ? p : DefReadByte;  return 0; }
INT32 SekSetWriteByteHandler(INT32 i, pSekWriteByteHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.WriteByte[i] = p ? p : DefWriteByte; return 0; }
INT32 SekSetReadWordHandler(INT32 i, pSekReadWordHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.ReadWord[i]  = p; return 0; }
INT32 SekSetWriteWordHandler(INT32 i, pSekWriteWordHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.WriteWord[i] = p; return 0; }
INT32 SekSetReadLongHandler(INT32 i, pSekReadLongHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.ReadLong[i]  = p; return 0; }
INT32 SekSetWriteLongHandler(INT32 i, pSekWriteLongHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_ext.WriteLong[i] = p; return 0; }
INT32 SekSetResetCallback(pSekResetCallback p) { g_ext.ResetCallback = p; return 0; }
INT32 SekSetRTECallback(pSekRTECallback p) { g_ext.RTECallback = p; return 0; }
INT32 SekSetIrqCallback(pSekIrqCallback p) { g_ext.IrqCallback = p; return 0; }
INT32 SekSetCmpCallback(pSekCmpCallback p) { g_ext.CmpCallback = p; return 0; }
INT32 SekGetPC(INT32) { return (INT32)(zzn_cyc.pc - (UINT32)zzn_cyc.membase); }
