/*
 * zzs_zet.cpp - the FB Alpha "Zet" Z80 interface on the CZ80 core, for the System 16 sound board.
 *
 * FB Alpha maps the Z80 in 256-byte pages (ZetMapArea: mode 0 read, 1 write, 2 fetch) and calls
 * the driver's read / write / in / out handlers for everything else. CZ80 decodes data accesses
 * through 1 KiB maps (z80_read_map / z80_write_map) and opcode fetches through its own 1 KiB
 * fetch table. The 256-byte pages are kept here; a 1 KiB CZ80 page points straight at memory when
 * its four 256-byte pages are contiguous in the same block, and at a dispatcher otherwise.
 *
 * Timed sound chips: a chip that must act at a given Z80 cycle (the uPD7759 in slave mode, whose
 * DRQ is an NMI) registers two functions with zzs_zet_set_events(): ZetRun then runs the Z80 in
 * pieces that end at the chip's next event and lets the chip catch up after each piece.
 *
 * ZetRunEnd (FB Alpha: stop the running ZetRun) ends the running piece after the current
 * instruction and makes ZetRun return: the FM timers of the System 18 board call it when the Z80
 * programs a timer, so that the timer module computes its next slice with the new count.
 *
 * One Z80 only (System 16A, 16B and 18). Original ZZSystem16 code, ASCII only.
 */
#include "burnint.h"
#include "z80_intf.h"
#include "zzc.h"

#include "pico/memory.h"
#include "cz80.h"
/* cz80.h names its types with macros (UINT32 -> u32 ...); the FB Alpha typedefs are used below */
#undef UINT8
#undef INT8
#undef UINT16
#undef INT16
#undef UINT32
#undef INT32

#define ZET_PAGES   256u                       /* 256-byte pages */
#define CZ_PAGES    (0x10000u >> Z80_MEM_SHIFT)
#define CZ_SUB      ((1u << Z80_MEM_SHIFT) >> 8) /* 256-byte pages per CZ80 page: 4 */

uptr z80_read_map[CZ_PAGES];
uptr z80_write_map[CZ_PAGES];

static cz80_struc g_z80;
static UINT8 *g_rd[ZET_PAGES], *g_wr[ZET_PAGES], *g_op[ZET_PAGES], *g_arg[ZET_PAGES];
static UINT8 (__fastcall *g_read)(UINT16);
static void  (__fastcall *g_write)(UINT16, UINT8);
static UINT8 (__fastcall *g_in)(UINT16);
static void  (__fastcall *g_out)(UINT16, UINT8);
static INT32 g_total;                          /* cycles of the slices already finished */
static INT32 g_slice;                          /* cycles asked for by the running ZetRun, 0 outside */
static INT32 g_irq_vector = 0xFF;
static INT32 g_irq_auto;                       /* AUTO: released when the Z80 takes it */
static INT32 g_inited;
static UINT32 g_cycles_abs;                    /* Z80 cycles since ZetInit, low 32 bits */
static INT32 g_cut;                            /* cycles removed from the running piece by zzs_zet_cut */
static INT32 g_run_end;                        /* ZetRunEnd during the running piece */
extern "C" void zzs_zet_cut(UINT32 cycles);
static UINT32 (*g_ev_next)(void);              /* timed chip: Z80 cycles to its next event */
static void (*g_ev_sync)(void);                /* timed chip: catch up to zzs_zet_now() */

static unsigned char zet_read(unsigned short a)
{
	UINT8 *p = g_rd[a >> 8];
	if (p) return p[a & 0xFF];
	return g_read ? g_read(a) : 0xFF;
}

static void zet_write(unsigned int a, unsigned char d)
{
	UINT8 *p;
	a &= 0xFFFF;
	p = g_wr[a >> 8];
	if (p) { p[a & 0xFF] = d; return; }
	if (g_write) g_write((UINT16)a, d);
}

static u8   zet_read32(u32 a) { return zet_read((unsigned short)a); }
static void zet_write32(u32 a, u8 d) { zet_write(a, d); }
static u8   zet_in(u16 p) { return g_in ? g_in(p) : 0xFF; }
static void zet_out(u16 p, u8 v) { if (g_out) g_out(p, v); }

static s32 zet_irq_ack(s32 line)
{
	(void)line;
	if (g_irq_auto) {
		g_irq_auto = 0;
		Cz80_Set_IRQ(&g_z80, 0, 0);
	}
	return g_irq_vector;
}

/* a run of CZ_SUB pages forms one block: same base, consecutive offsets */
static UINT8 *block_base(UINT8 **map, UINT32 j)
{
	UINT32 k, first = j * CZ_SUB;
	UINT8 *b = map[first];
	if (!b) return NULL;
	for (k = 1; k < CZ_SUB; k++)
		if (map[first + k] != b + (k << 8)) return NULL;
	return b;
}

/* CZ80 pages first..last (1 KiB each) from the 256-byte pages */
static void rebuild(UINT32 first, UINT32 last)
{
	UINT32 j;
	for (j = first; j <= last; j++) {
		UINT32 page = j << Z80_MEM_SHIFT;
		UINT8 *r = block_base(g_rd, j), *w = block_base(g_wr, j);
		UINT8 *o = block_base(g_op, j), *a = block_base(g_arg, j);
		z80_read_map[j]  = (r && !((uptr)r & 1u)) ? (((uptr)r - page) >> 1) : (((uptr)zet_read >> 1) | MAP_FLAG);
		z80_write_map[j] = (w && !((uptr)w & 1u)) ? (((uptr)w - page) >> 1) : (((uptr)zet_write >> 1) | MAP_FLAG);
		if (o && a) {
			/* CZ80 reads operands through its fetch table and, inside an encrypted range,
			   opcodes from the second copy (FB Alpha: Mem01 opcodes, Mem02 arguments) */
			Cz80_Set_Fetch(&g_z80, page, page + (1u << Z80_MEM_SHIFT) - 1u, (FPTR)a);
			if (o != a)
				Cz80_Set_Encrypt_Range(&g_z80, page, page + (1u << Z80_MEM_SHIFT) - 1u, (u32)(uptr)o);
		}
	}
}

INT32 ZetInit(INT32 nCount)
{
	UINT32 i;
	(void)nCount;
	for (i = 0; i < ZET_PAGES; i++) g_rd[i] = g_wr[i] = g_op[i] = g_arg[i] = NULL;
	g_read = NULL; g_write = NULL; g_in = NULL; g_out = NULL;
	Cz80_Init(&g_z80);
	Cz80_Set_ReadB(&g_z80, zet_read32);
	Cz80_Set_WriteB(&g_z80, zet_write32);
	Cz80_Set_INPort(&g_z80, zet_in);
	Cz80_Set_OUTPort(&g_z80, zet_out);
	Cz80_Set_IRQ_Callback(&g_z80, zet_irq_ack);
	g_total = 0; g_slice = 0; g_irq_auto = 0; g_irq_vector = 0xFF;   /* g_cycles_abs keeps running */
	g_inited = 1;
	rebuild(0, CZ_PAGES - 1u);
	return 0;
}

void  ZetExit() { g_inited = 0; }
void  ZetNewFrame() { g_total = 0; }
void  ZetOpen(INT32 nCPU) { (void)nCPU; }
void  ZetClose() { }
INT32 ZetGetActive() { return 0; }

/* FB Alpha: page i of the area points to Mem + ((i - first page) << 8). Mode 2 (fetch) with two
   blocks: Mem01 holds the opcodes, Mem02 the opcode arguments. */
static void map_pages(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem, UINT8 *Arg)
{
	UINT32 i, s = ((UINT32)nStart >> 8) & 0xFFu, e = ((UINT32)nEnd >> 8) & 0xFFu;
	for (i = s; i <= e; i++) {
		UINT8 *p = Mem ? Mem + ((i - s) << 8) : NULL;
		if (nMode == 0) g_rd[i] = p;
		else if (nMode == 1) g_wr[i] = p;
		else { g_op[i] = p; g_arg[i] = (Arg && Mem) ? Arg + ((i - s) << 8) : p; }
	}
	if (s <= e)
		rebuild(s / CZ_SUB, e / CZ_SUB);
}

INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem)
{
	map_pages(nStart, nEnd, nMode, Mem, NULL);
	return 0;
}

INT32 ZetMapArea(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem01, UINT8 *Mem02)
{
	map_pages(nStart, nEnd, nMode, Mem01, Mem02);
	return 0;
}

INT32 ZetMemCallback(INT32 nStart, INT32 nEnd, INT32 nMode)
{
	map_pages(nStart, nEnd, nMode, NULL, NULL);
	return 0;
}

void ZetReset()
{
	Cz80_Reset(&g_z80);
	Cz80_Set_IRQ(&g_z80, 0, 0);
	Cz80_Set_IRQ(&g_z80, IRQ_LINE_NMI, 0);
	g_irq_auto = 0;
}

INT32 ZetGetPC(INT32 n) { (void)n; return (INT32)Cz80_Get_Reg(&g_z80, CZ80_PC); }
INT32 ZetScan(INT32 nAction) { (void)nAction; return 0; }

INT32 ZetRun(INT32 nCycles)
{
	INT32 done = 0;
	UINT32 t0;
	if (nCycles <= 0) return 0;
	t0 = zzc_pmu_cycles();
	g_run_end = 0;
	while (done < nCycles) {
		INT32 piece = nCycles - done, d;
		if (g_ev_next) {
			UINT32 n = g_ev_next();
			if (n < (UINT32)piece) piece = n ? (INT32)n : 1;
		}
		g_cut = 0;
		g_slice = piece;
		d = Cz80_Exec(&g_z80, piece) - g_cut;
		g_slice = 0;
		if (d <= 0) d = 1;
		g_total += d;
		g_cycles_abs += (UINT32)d;
		done += d;
		if (g_ev_sync) g_ev_sync();
		if (g_run_end) { g_run_end = 0; break; }
	}
	g_zzc_prof_z80 += (zzc_u64)(zzc_pmu_cycles() - t0);
	return done;
}

void ZetRunEnd()
{
	if (!g_slice) return;
	g_run_end = 1;
	zzs_zet_cut(0);
}

void ZetSetIRQLine(const INT32 line, const INT32 status)
{
	if (status == ZET_IRQSTATUS_NONE) {
		g_irq_auto = 0;
		Cz80_Set_IRQ(&g_z80, 0, 0);
		return;
	}
	/* as FB Alpha's Z80 interface, "line" is not the vector: the data bus gives 0xFF (RST 38h,
	   and ignored in IM 1) unless a driver sets another one */
	(void)line;
	g_irq_auto = (status == ZET_IRQSTATUS_AUTO);
	Cz80_Set_IRQ(&g_z80, 0, 1);
}

INT32 ZetNmi()
{
	Cz80_Set_IRQ(&g_z80, IRQ_LINE_NMI, 1);
	return 0;
}

INT32 ZetIdle(INT32 nCycles) { g_total += nCycles; return nCycles; }

INT32 ZetTotalCycles()
{
	if (g_slice) return g_total + (g_slice - (INT32)g_z80.ICount - g_cut);
	return g_total;
}

/* Z80 time (cycles since ZetInit, wrapping), inside a run too */
extern "C" UINT32 zzs_zet_now(void)
{
	if (g_slice) return g_cycles_abs + (UINT32)(g_slice - (INT32)g_z80.ICount - g_cut);
	return g_cycles_abs;
}

/* end the running piece "cycles" from now (after the current instruction at the earliest) */
extern "C" void zzs_zet_cut(UINT32 cycles)
{
	INT32 d;
	if (!g_slice || cycles >= 0x7FFFFFFFu) return;
	d = (INT32)g_z80.ICount - (INT32)cycles;
	if (d > 0) {
		g_z80.ICount -= d;
		g_cut += d;
	}
}

extern "C" void zzs_zet_set_events(UINT32 (*next)(void), void (*sync)(void))
{
	g_ev_next = next;
	g_ev_sync = sync;
}

void ZetSetReadHandler(UINT8 (__fastcall *pHandler)(UINT16)) { g_read = pHandler; }
void ZetSetWriteHandler(void (__fastcall *pHandler)(UINT16, UINT8)) { g_write = pHandler; }
void ZetSetInHandler(UINT8 (__fastcall *pHandler)(UINT16)) { g_in = pHandler; }
void ZetSetOutHandler(void (__fastcall *pHandler)(UINT16, UINT8)) { g_out = pHandler; }
/* the handler in place (arm/zzs_mcu.cpp puts its own in front of the driver's) */
void (__fastcall *ZetGetOutHandler(void))(UINT16, UINT8) { return g_out; }

extern "C" UINT32 zzs_zet_pc(void) { return g_inited ? (UINT32)Cz80_Get_Reg(&g_z80, CZ80_PC) : 0u; }
extern "C" UINT32 zzs_zet_cycles(void) { return g_cycles_abs; }
