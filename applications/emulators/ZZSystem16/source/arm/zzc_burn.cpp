/*
 * zzc_burn.cpp - the 68000 side of the FB Alpha "burn" framework, on the ZZCPS-2 1.0 Core1
 * infrastructure:
 *
 *   - the "Sek" 68000 bus (paged memory map + handlers) on top of the Cyclone 68000 core,
 *     with the same configuration and generated Cyclone.s as ZZCPS-2 1.0;
 *   - BurnMalloc as a bump allocator in the private arena;
 *   - the diagnostic dump written on a fatal error.
 *
 * The Sek interface semantics follow FB Alpha's m68000_intf.cpp, so that the System 16 driver
 * compiles and behaves unchanged. Original ZZCPS-1 code, ASCII only.
 */
#include "burnint.h"
#include "m68000_intf.h"
#include "z80_intf.h"
#include "zzc.h"
extern "C" {
#include "Cyclone.h"
}

/* ------------------------------------------------------------------------------------------
 * burn globals
 * ------------------------------------------------------------------------------------------ */
static UINT32 g_arena_ptr = ZZC_ARM_ARENA;

UINT8 *BurnMalloc(INT32 size)
{
	UINT32 n, p;
	if (size <= 0)
		return NULL;
	n = ((UINT32)size + 63u) & ~63u;                    /* 64-byte granularity: 2 cache lines */
	p = g_arena_ptr;
	if (n > ZZC_ARM_ARENA_END - p)
		return NULL;
	g_arena_ptr = p + n;
	memset((void *)(uintptr_t)p, 0, n);
	ZZC_SH(ZZC_SH_ARENA_USED) = g_arena_ptr - ZZC_ARM_ARENA;
	return (UINT8 *)(uintptr_t)p;
}

void _BurnFree(void *ptr)
{
	(void)ptr;                                          /* the arena lives as long as the blob */
}

extern "C" void zzc_burn_arena_reset(void)
{
	g_arena_ptr = ZZC_ARM_ARENA;
	ZZC_SH(ZZC_SH_ARENA_USED) = 0u;
}

/* ------------------------------------------------------------------------------------------
 * Sek on Cyclone
 * ------------------------------------------------------------------------------------------ */
static struct SekExt g_sek_ext;
struct SekExt *pSekExt = &g_sek_ext;
INT32 nSekCyclesTotal = 0, nSekCyclesToDo = 0;
INT32 nSekActive = -1;                                  /* one 68000: 0 between SekOpen and SekClose */
static int g_irq_auto;                                  /* the pending line is released when taken */
static UINT32 g_run_pmu;                                /* PMU cycles spent in CycloneRun */
static UINT32 g_runs;

static struct Cyclone g_cyc;
static int g_cyc_running;                               /* inside CycloneRun */
static int g_in_reset;                                  /* inside CycloneReset (SekReset) */

/* A page of "BRA.S *" (0x60FE): where the 68000 is parked if it ever jumps into unmapped
   memory, so that Cyclone can never fetch outside a buffer we own. */
static UINT16 g_trap_page[SEK_PAGE_SIZE / 2];

static UINT32 g_stat_bad_reads, g_stat_bad_writes, g_stat_last_bad;
static UINT32 g_stat_illegal, g_stat_exec_bad, g_stat_exec_ram, g_stat_last_exec;
static UINT32 g_stat_reset_instr, g_stat_irq_acks;
static UINT32 g_irq_count[8];

#define FIND_R(a) (g_sek_ext.MemMap[(a) >> SEK_SHIFT])
#define FIND_W(a) (g_sek_ext.MemMap[((a) >> SEK_SHIFT) + SEK_WADD])
#define FIND_F(a) (g_sek_ext.MemMap[((a) >> SEK_SHIFT) + SEK_WADD * 2])

/* Diagnostic: history of the 68000 jumps (every checkpc), interrupts and resets, and a dump
   into the staging window (NC, readable by the launcher) on a fatal error. */
#define DG_RING 128u
static UINT32 g_dg_ring[DG_RING][4];
static UINT32 g_dg_n;

static void dg_note(UINT32 kind, UINT32 v)
{
	UINT32 *e = g_dg_ring[g_dg_n & (DG_RING - 1u)];
	e[0] = (kind << 24) | (nCurrentFrame & 0x00FFFFFFu);
	e[1] = v;
	e[2] = g_cyc.a[7];
	e[3] = ((UINT32)g_cyc.srh << 24) | ((UINT32)(g_cyc.irq & 7) << 16) | ((UINT32)g_cyc.cycles & 0xFFFFu);
	g_dg_n++;
}

/* a 68000 word through the data map, only where memory backs it (never a handler: no side effect) */
static UINT32 dg_peek16(UINT32 a)
{
	UINT8 *p;
	a &= 0xFFFFFE;
	p = FIND_R(a);
	if ((uintptr_t)p < SEK_MAXHANDLER)
		return 0xDEADu;
	return *((UINT16 *)(p + (a & SEK_PAGEM)));
}

static UINT32 dg_peek32(UINT32 a)
{
	return (dg_peek16(a) << 16) | dg_peek16(a + 2u);
}

/* the same through the fetch map: what the 68000 executes */
static UINT32 dg_fetch16(UINT32 a)
{
	UINT8 *p;
	a &= 0xFFFFFE;
	p = FIND_F(a);
	if ((uintptr_t)p < SEK_MAXHANDLER)
		return 0xDEADu;
	return *((UINT16 *)(p + (a & SEK_PAGEM)));
}

extern "C" void zzc_diag_dump(UINT32 why)
{
	volatile UINT32 *d = (volatile UINT32 *)(uintptr_t)ZZC_ARM_STAGE;
	volatile UINT16 *h = (volatile UINT16 *)(uintptr_t)ZZC_ARM_STAGE;
	UINT32 i, j, n, first;

	d[0] = 0u;                                          /* invalid while it is written */
	__asm__ volatile("dsb" ::: "memory");
	d[1] = 1u;                                          /* layout version */
	d[2] = why;
	d[3] = nCurrentFrame;
	for (i = 0; i < 8; i++) {
		d[4 + i] = g_cyc.d[i];
		d[12 + i] = g_cyc.a[i];
	}
	d[20] = g_cyc.osp;
	d[21] = CycloneGetSr(&g_cyc);
	d[22] = g_cyc.pc - (UINT32)g_cyc.membase;
	d[23] = g_dg_n;
	d[24] = g_stat_irq_acks;
	d[25] = g_irq_count[2];
	d[26] = g_irq_count[4];
	d[27] = g_irq_count[6];
	d[28] = g_stat_illegal;
	d[29] = g_stat_exec_bad;
	d[30] = g_stat_last_exec;
	d[31] = 0u;
	for (i = 0; i < 32; i++) {                          /* 0x080: 32 longs at A7, 0x100: at the other SP */
		d[32 + i] = dg_peek32(g_cyc.a[7] + 4u * i);
		d[64 + i] = dg_peek32(g_cyc.osp + 4u * i);
	}
	n = g_dg_n < DG_RING ? g_dg_n : DG_RING;            /* 0x200: the ring, oldest first */
	first = g_dg_n - n;
	for (i = 0; i < DG_RING; i++)
		for (j = 0; j < 4; j++)
			d[128 + i * 4 + j] = (i < n) ? g_dg_ring[(first + i) & (DG_RING - 1u)][j] : 0u;
	for (i = 0; i < 0x1000; i++)                        /* 0x1000: program 0x0000-0x1FFF, as executed */
		h[0x800 + i] = (UINT16)dg_fetch16(2u * i);
	for (i = 0; i < 0x200; i++)                         /* 0x3000: data view 0x000-0x3FF */
		h[0x1800 + i] = (UINT16)dg_peek16(2u * i);
	for (i = 0; i < 0x200; i++)                         /* 0x3400: work RAM 0xFFFC00-0xFFFFFF */
		h[0x1A00 + i] = (UINT16)dg_peek16(0xFFFC00u + 2u * i);
	for (i = 0; i < 16; i++) {                          /* 0x3800: 64 program bytes around the */
		UINT32 t = 0u, base;                            /* last 16 jump targets, 0x3C00: their addresses */
		for (j = g_dg_n, n = 0; j > 0 && g_dg_n - j < DG_RING; j--) {
			UINT32 *e = g_dg_ring[(j - 1u) & (DG_RING - 1u)];
			if ((e[0] >> 24) == 1u && n++ == i) { t = e[1]; break; }
		}
		base = (t & 0xFFFFFEu) >= 0x20u ? (t & 0xFFFFFEu) - 0x20u : 0u;
		d[0xF00 + i] = t;
		for (j = 0; j < 32; j++)
			h[0x1C00 + i * 32 + j] = (UINT16)dg_fetch16(base + 2u * j);
	}
	__asm__ volatile("dsb" ::: "memory");
	d[0] = 0x5A444732u;                                 /* 'ZDG2' */
	__asm__ volatile("dsb" ::: "memory");
}

static UINT8 __fastcall DefReadByte(UINT32) { return 0; }
static void  __fastcall DefWriteByte(UINT32, UINT8) { }

inline static UINT16 HandlerReadWord(uintptr_t h, UINT32 a)
{
	if (g_sek_ext.ReadWord[h])
		return g_sek_ext.ReadWord[h](a);
	return (UINT16)((g_sek_ext.ReadByte[h](a) << 8) | g_sek_ext.ReadByte[h](a + 1));
}

inline static void HandlerWriteWord(uintptr_t h, UINT32 a, UINT16 d)
{
	if (g_sek_ext.WriteWord[h]) {
		g_sek_ext.WriteWord[h](a, d);
		return;
	}
	g_sek_ext.WriteByte[h](a, (UINT8)(d >> 8));
	g_sek_ext.WriteByte[h](a + 1, (UINT8)d);
}

/* --- handlers given to Cyclone. The address is NOT masked by the core (config). --- */
static unsigned int cyc_read8(unsigned int a)
{
	UINT8 *pr;
	a &= 0xFFFFFF;
	pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER)
		return pr[(a ^ 1) & SEK_PAGEM];
	return g_sek_ext.ReadByte[(uintptr_t)pr](a);
}

static unsigned int cyc_read16(unsigned int a)
{
	UINT8 *pr;
	a &= 0xFFFFFE;
	pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER)
		return *((UINT16 *)(pr + (a & SEK_PAGEM)));
	return HandlerReadWord((uintptr_t)pr, a);
}

static unsigned int cyc_read32(unsigned int a)
{
	UINT8 *pr;
	a &= 0xFFFFFE;
	pr = FIND_R(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER && (a & SEK_PAGEM) <= SEK_PAGE_SIZE - 4) {
		UINT16 *pw = (UINT16 *)(pr + (a & SEK_PAGEM));
		return ((UINT32)pw[0] << 16) | pw[1];
	}
	/* handler, or a long that straddles two pages */
	return (cyc_read16(a) << 16) | cyc_read16(a + 2);
}

static void cyc_write8(unsigned int a, unsigned char d)
{
	UINT8 *pr;
	a &= 0xFFFFFF;
	pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) {
		pr[(a ^ 1) & SEK_PAGEM] = d;
		return;
	}
	g_sek_ext.WriteByte[(uintptr_t)pr](a, d);
}

static void cyc_write16(unsigned int a, unsigned short d)
{
	UINT8 *pr;
	a &= 0xFFFFFE;
	pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER) {
		*((UINT16 *)(pr + (a & SEK_PAGEM))) = d;
		return;
	}
	HandlerWriteWord((uintptr_t)pr, a, d);
}

static void cyc_write32(unsigned int a, unsigned int d)
{
	UINT8 *pr;
	a &= 0xFFFFFE;
	pr = FIND_W(a);
	if ((uintptr_t)pr >= SEK_MAXHANDLER && (a & SEK_PAGEM) <= SEK_PAGE_SIZE - 4) {
		UINT16 *pw = (UINT16 *)(pr + (a & SEK_PAGEM));
		pw[0] = (UINT16)(d >> 16);
		pw[1] = (UINT16)d;
		return;
	}
	cyc_write16(a, (unsigned short)(d >> 16));
	cyc_write16(a + 2, (unsigned short)d);
}

/* PC-relative operand reads (d16(PC), d8(PC,Xn)) go through Cyclone's fetch handlers (Cyclone
   Ea.cpp: MemHandler type 2 for ea 0x3a / 0x3b). On the 68000 they are PROGRAM space accesses,
   which an encrypted board decrypts like opcodes: FB Alpha routes them to its fetch map
   (m68000_intf: m68k_read_pcrelative_xx = FetchByte / FetchWord). Same here. */
static unsigned int cyc_fetch8(unsigned int a)
{
	UINT8 *pf;
	a &= 0xFFFFFF;
	pf = FIND_F(a);
	if ((uintptr_t)pf >= SEK_MAXHANDLER)
		return pf[(a ^ 1) & SEK_PAGEM];
	return cyc_read8(a);
}

static unsigned int cyc_fetch16(unsigned int a)
{
	UINT8 *pf;
	a &= 0xFFFFFE;
	pf = FIND_F(a);
	if ((uintptr_t)pf >= SEK_MAXHANDLER)
		return *((UINT16 *)(pf + (a & SEK_PAGEM)));
	return cyc_read16(a);
}

static unsigned int cyc_fetch32(unsigned int a)
{
	return (cyc_fetch16(a) << 16) | cyc_fetch16(a + 2);
}

/* Cyclone keeps pc as a HOST pointer (membase + 68k pc) and fetches opcodes through it.
   Called on jumps: pick the host block that backs the new pc. */
static unsigned int cyc_checkpc(unsigned int pc)
{
	UINT32 a = (pc - (UINT32)g_cyc.membase) & 0xFFFFFF;
	UINT8 *pf = FIND_F(a);

	if (g_in_reset) {
		/* CycloneReset reads the reset PC through read32 (data view) and calls checkpc with
		   it. SekReset reloads the vectors through the fetch map right after: this first call
		   must not count nor raise an error. */
		g_cyc.membase = (int)((UINT32)(uintptr_t)g_trap_page - (a & ~(UINT32)SEK_PAGEM));
		return (UINT32)g_cyc.membase + (a & ~1u);
	}
	dg_note(1u, a);
	if ((uintptr_t)pf < SEK_MAXHANDLER) {
		/* Nothing executable there. Report it and park the CPU on the trap page. */
		g_stat_exec_bad++;
		g_stat_last_exec = a;
		zzc_fatal(ZZC_ERR_EXEC_UNMAPPED, a);            /* zzc_fatal dumps the diagnostic */
		g_cyc.membase = (int)((UINT32)(uintptr_t)g_trap_page - (a & ~(UINT32)SEK_PAGEM));
		return (UINT32)g_cyc.membase + (a & ~1u);
	}
	if (FIND_W(a) == pf) {                              /* writable memory (RAM): legal, noted */
		g_stat_exec_ram++;
		g_stat_last_exec = a;
	}
	g_cyc.membase = (int)((UINT32)(uintptr_t)pf - (a & ~(UINT32)SEK_PAGEM));
	return (UINT32)g_cyc.membase + a;
}

static int cyc_irq_ack(int level)
{
	dg_note(2u, (UINT32)level);
	if (g_irq_auto) {                                   /* SEK_IRQSTATUS_AUTO: cleared when taken */
		g_cyc.irq = 0;
		g_irq_auto = 0;
	}
	g_stat_irq_acks++;
	if (g_sek_ext.IrqCallback)
		g_sek_ext.IrqCallback(level);
	return CYCLONE_INT_ACK_AUTOVECTOR;
}

static void cyc_reset_callback(void)
{
	g_stat_reset_instr++;
	dg_note(3u, 0u);
	if (g_sek_ext.ResetCallback)
		g_sek_ext.ResetCallback();
}

static int cyc_unrecognized_callback(void)
{
	g_stat_illegal++;
	dg_note(4u, g_cyc.pc - (UINT32)g_cyc.membase);
	return 0;                                           /* take the 68000 exception, as hardware */
}

INT32 SekInit(INT32 nCount, INT32 nCPUType)
{
	INT32 i;
	(void)nCount; (void)nCPUType;

	memset(&g_sek_ext, 0, sizeof(g_sek_ext));
	for (i = 0; i < SEK_MAXHANDLER; i++) {
		g_sek_ext.ReadByte[i] = DefReadByte;
		g_sek_ext.WriteByte[i] = DefWriteByte;
	}
	for (i = 0; i < SEK_PAGE_SIZE / 2; i++)
		g_trap_page[i] = 0x60FE;

	CycloneInit();
	memset(&g_cyc, 0, sizeof(g_cyc));
	g_cyc.checkpc = cyc_checkpc;
	g_cyc.read8 = cyc_read8;
	g_cyc.read16 = cyc_read16;
	g_cyc.read32 = cyc_read32;
	g_cyc.write8 = cyc_write8;
	g_cyc.write16 = cyc_write16;
	g_cyc.write32 = cyc_write32;
	g_cyc.fetch8 = cyc_fetch8;					/* PC-relative reads: program space */
	g_cyc.fetch16 = cyc_fetch16;
	g_cyc.fetch32 = cyc_fetch32;
	g_cyc.IrqCallback = cyc_irq_ack;
	g_cyc.ResetCallback = cyc_reset_callback;
	g_cyc.UnrecognizedCallback = cyc_unrecognized_callback;

	nSekCyclesTotal = 0;
	nSekCyclesToDo = 0;
	g_cyc_running = 0;
	g_stat_bad_reads = g_stat_bad_writes = g_stat_last_bad = 0;
	g_stat_illegal = g_stat_exec_bad = g_stat_exec_ram = g_stat_last_exec = 0;
	g_stat_reset_instr = g_stat_irq_acks = 0;
	memset(g_irq_count, 0, sizeof(g_irq_count));
	return 0;
}

INT32 SekExit() { return 0; }
void  SekOpen(const INT32 i) { nSekActive = i; }
void  SekClose() { nSekActive = -1; }
INT32 SekGetActive() { return nSekActive; }

UINT16 SekReadWord(UINT32 a) { return (UINT16)cyc_read16(a); }
void SekWriteWord(UINT32 a, UINT16 d) { cyc_write16(a, d); }

void SekNewFrame()
{
	nSekCyclesTotal = 0;
}

INT32 SekRemainingCycles(void)
{
	return g_cyc_running ? g_cyc.cycles : 0;
}

void SekReset()
{
	g_in_reset = 1;
	CycloneReset(&g_cyc);
	g_in_reset = 0;
	/* the 68000 reads the RESET vectors in program space (FC=6), so on an encrypted board
	   they go through the decryption, as FB Alpha's FetchLong(0) / m68k_pulse_reset. CycloneReset
	   read them through read32 (data view): reload them through the fetch map. On a plain board
	   the fetch and data views are the same, nothing changes. The other vectors (IRQ, traps)
	   stay data reads (FC=5), as Cyclone does them. */
	g_cyc.a[7] = cyc_fetch32(0);
	g_cyc.membase = 0;
	g_cyc.pc = cyc_checkpc(cyc_fetch32(4));
	g_dg_n = 0u;                                        /* the checkpc above is the first entry */
	dg_note(5u, g_cyc.a[7]);
}

void SekSetIRQLine(const INT32 line, const INT32 status)
{
	if (status == SEK_IRQSTATUS_NONE) {
		g_cyc.irq = 0;
		g_irq_auto = 0;
		return;
	}
	g_cyc.irq = (unsigned char)(line & 7);
	g_irq_auto = (status == SEK_IRQSTATUS_AUTO);
	g_irq_count[line & 7]++;
	/* Taken at the top of the next CycloneRun() if the interrupt mask allows it, otherwise
	   it stays pending until the 68000 lowers its mask (Cyclone re-checks on SR changes). */
}

INT32 SekRun(const INT32 nCycles)
{
	INT32 done;
	if (nCycles <= 0)
		return 0;
	UINT32 t0 = zzc_pmu_cycles();
	nSekCyclesToDo = nCycles;
	g_cyc.cycles = nCycles;
	g_cyc_running = 1;
	CycloneRun(&g_cyc);
	g_cyc_running = 0;
	g_run_pmu += zzc_pmu_cycles() - t0;
	if ((++g_runs & 15u) == 0u)
		zzc_audio_pump();                               /* keep the PCM ring fed during the frame */
	done = nCycles - g_cyc.cycles;
	nSekCyclesTotal += done;
	nSekCyclesToDo = 0;
	return done;
}

INT32 SekMapMemory(UINT8 *pMemory, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
	UINT8 *Ptr = pMemory - nStart;
	UINT32 i;

	for (i = (nStart & ~(UINT32)SEK_PAGEM); i <= nEnd; i += SEK_PAGE_SIZE) {
		UINT8 *page = Ptr + i;                          /* host address of this page */
		if (nType & SM_READ)
			g_sek_ext.MemMap[i >> SEK_SHIFT] = page;
		if (nType & SM_WRITE)
			g_sek_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD] = page;
		if (nType & SM_FETCH)
			g_sek_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD * 2] = page;
	}
	return 0;
}

INT32 SekMapHandler(uintptr_t nHandler, UINT32 nStart, UINT32 nEnd, INT32 nType)
{
	UINT32 i;
	for (i = (nStart & ~(UINT32)SEK_PAGEM); i <= nEnd; i += SEK_PAGE_SIZE) {
		if (nType & SM_READ)
			g_sek_ext.MemMap[i >> SEK_SHIFT] = (UINT8 *)nHandler;
		if (nType & SM_WRITE)
			g_sek_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD] = (UINT8 *)nHandler;
		if (nType & SM_FETCH)
			g_sek_ext.MemMap[(i >> SEK_SHIFT) + SEK_WADD * 2] = (UINT8 *)nHandler;
	}
	return 0;
}

INT32 SekSetReadByteHandler(INT32 i, pSekReadByteHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.ReadByte[i]  = p ? p : DefReadByte;  return 0; }
INT32 SekSetWriteByteHandler(INT32 i, pSekWriteByteHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.WriteByte[i] = p ? p : DefWriteByte; return 0; }
INT32 SekSetReadWordHandler(INT32 i, pSekReadWordHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.ReadWord[i]  = p; return 0; }
INT32 SekSetWriteWordHandler(INT32 i, pSekWriteWordHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.WriteWord[i] = p; return 0; }
INT32 SekSetReadLongHandler(INT32 i, pSekReadLongHandler p)   { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.ReadLong[i]  = p; return 0; }
INT32 SekSetWriteLongHandler(INT32 i, pSekWriteLongHandler p) { if (i < 0 || i >= SEK_MAXHANDLER) return 1; g_sek_ext.WriteLong[i] = p; return 0; }
INT32 SekSetResetCallback(pSekResetCallback p) { g_sek_ext.ResetCallback = p; return 0; }
/* kept for the FD1094 boards; the CMPI.L and RTE hooks are not wired into Cyclone in this build */
INT32 SekSetCmpCallback(pSekCmpCallback p) { g_sek_ext.CmpCallback = p; return 0; }
INT32 SekSetRTECallback(pSekRTECallback p) { g_sek_ext.RTECallback = p; return 0; }
INT32 SekSetIrqCallback(pSekIrqCallback p) { g_sek_ext.IrqCallback = p; return 0; }

INT32 SekGetPC(INT32)
{
	return (INT32)(g_cyc.pc - (UINT32)g_cyc.membase);
}

/* --- diagnostics for zzs_machine.cpp ------------------------------------------------------- */
extern "C" void zzc_sek_publish(void)
{
	ZZC_SH(ZZC_SH_M68K_PC) = g_cyc.pc - (UINT32)g_cyc.membase;
	ZZC_SH(ZZC_SH_M68K_SP) = g_cyc.a[7];
	ZZC_SH(ZZC_SH_M68K_SR) = CycloneGetSr(&g_cyc);
	ZZC_SH(ZZC_SH_CPU_STATE) = (UINT32)g_cyc.state_flags;
	ZZC_SH(ZZC_SH_IRQ_RAISED) = g_irq_count[1] + g_irq_count[2] + g_irq_count[3] + g_irq_count[4] +
	                            g_irq_count[5] + g_irq_count[6] + g_irq_count[7];
	ZZC_SH(ZZC_SH_IRQ_ACKS) = g_stat_irq_acks;
	ZZC_SH(ZZC_SH_ILLEGAL_COUNT) = g_stat_illegal;
	ZZC_SH(ZZC_SH_BAD_READS) = g_stat_bad_reads;
	ZZC_SH(ZZC_SH_BAD_WRITES) = g_stat_bad_writes;
	ZZC_SH(ZZC_SH_LAST_BAD_ADDR) = g_stat_last_bad;
	ZZC_SH(ZZC_SH_EXEC_BAD_COUNT) = g_stat_exec_bad;
	ZZC_SH(ZZC_SH_EXEC_RAM_COUNT) = g_stat_exec_ram;
	ZZC_SH(ZZC_SH_LAST_EXEC_ADDR) = g_stat_last_exec;
	ZZC_SH(ZZC_SH_RESET_INSTR) = g_stat_reset_instr;
}

extern "C" void zzc_sek_note_bad(int is_write, UINT32 a)
{
	if (is_write) g_stat_bad_writes++; else g_stat_bad_reads++;
	g_stat_last_bad = a;
}

extern "C" UINT32 zzc_sek_reg_a7(void) { return g_cyc.a[7]; }


extern "C" UINT32 zzc_sek_take_pmu(void) { UINT32 v = g_run_pmu; g_run_pmu = 0; return v; }
