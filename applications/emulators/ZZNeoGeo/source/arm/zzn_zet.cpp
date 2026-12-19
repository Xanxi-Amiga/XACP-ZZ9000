/*
 * zzn_zet.cpp - FBNeo's "Zet" Z80 interface on the CZ80 core (one CPU), for the Neo Geo sound
 * board. Memory mapping as ZZSystem16's zzs_zet.cpp (FBNeo 256-byte pages mapped onto CZ80's
 * 1 KiB pages, a dispatcher where they are not contiguous). Run / IRQ semantics follow FBNeo's
 * z80_intf.cpp:
 *   - ZetSetIRQLine(0x20 = NMI, ACK) latches an NMI (edge); NONE on the NMI line does nothing;
 *   - another line: ACK holds the IRQ, AUTO raises it until taken, NONE releases it;
 *   - ZetSetHALT (BUSREQ) / ZetSetRESETLine: the Z80 does not run, its time still passes;
 *   - ZetRunEnd ends the running slice after the current instruction.
 * ZetConfig is the cpu_core_config the FM timers (burn/timer.cpp) drive the Z80 through.
 * The time spent in ZetRun (PMU cycles) is kept for the report (zzn_zet_take_cycles), and the
 * part of it spent inside a 68000 run for zzn_sek.cpp.
 * Original ZZNeoGeo code (the memory map part from ZZSystem16). ASCII only.
 */
#include "burnint.h"
#include "z80_intf.h"
#include "pico/memory.h"
#include "cz80.h"
#undef UINT8
#undef INT8
#undef UINT16
#undef INT16
#undef UINT32
#undef INT32

#define ZET_PAGES   256u
#define CZ_PAGES    (0x10000u >> Z80_MEM_SHIFT)
#define CZ_SUB      ((1u << Z80_MEM_SHIFT) >> 8)

uptr z80_read_map[CZ_PAGES];
uptr z80_write_map[CZ_PAGES];

static cz80_struc g_z80;
static UINT8 *g_rd[ZET_PAGES], *g_wr[ZET_PAGES], *g_op[ZET_PAGES], *g_arg[ZET_PAGES];
static UINT8 (__fastcall *g_read)(UINT16);
static void  (__fastcall *g_write)(UINT16, UINT8);
static UINT8 (__fastcall *g_in)(UINT16);
static void  (__fastcall *g_out)(UINT16, UINT8);
static INT32 g_total, g_slice, g_cut, g_run_end, g_irq_auto, g_halt, g_reset_line, g_open = -1;
extern "C" unsigned int zzc_pmu_cycles(void);
extern INT32 zzn_cyc_running;              /* zzn_sek.cpp: inside a 68000 run */
extern UINT32 zzn_z80_nested_cycles;
static UINT32 g_run_cycles;
extern "C" UINT32 zzn_zet_take_cycles(void) { UINT32 v = g_run_cycles; g_run_cycles = 0; return v; }

static unsigned char zet_read(unsigned short a)
{
	UINT8 *p = g_rd[a >> 8];
	if (p) return p[a & 0xFF];
	return g_read ? g_read(a) : 0;
}
static void zet_write(unsigned int a, unsigned char d)
{
	a &= 0xFFFF;
	UINT8 *p = g_wr[a >> 8];
	if (p) { p[a & 0xFF] = d; return; }
	if (g_write) g_write((UINT16)a, d);
}
static u8   zet_read32(u32 a) { return zet_read((unsigned short)a); }
static void zet_write32(u32 a, u8 d) { zet_write(a, d); }
static u8   zet_in(u16 p) { return g_in ? g_in(p) : 0; }
static void zet_out(u16 p, u8 v) { if (g_out) g_out(p, v); }
static s32 zet_irq_ack(s32)
{
	if (g_irq_auto) { g_irq_auto = 0; Cz80_Set_IRQ(&g_z80, 0, 0); }
	return 0xFF;
}

static UINT8 *block_base(UINT8 **map, UINT32 j)
{
	UINT32 first = j * CZ_SUB;
	UINT8 *b = map[first];
	if (!b) return NULL;
	for (UINT32 k = 1; k < CZ_SUB; k++) if (map[first + k] != b + (k << 8)) return NULL;
	return b;
}
static void rebuild(UINT32 first, UINT32 last)
{
	for (UINT32 j = first; j <= last; j++) {
		UINT32 page = j << Z80_MEM_SHIFT;
		UINT8 *r = block_base(g_rd, j), *w = block_base(g_wr, j), *o = block_base(g_op, j), *a = block_base(g_arg, j);
		z80_read_map[j]  = (r && !((uptr)r & 1u)) ? (((uptr)r - page) >> 1) : (((uptr)zet_read >> 1) | MAP_FLAG);
		z80_write_map[j] = (w && !((uptr)w & 1u)) ? (((uptr)w - page) >> 1) : (((uptr)zet_write >> 1) | MAP_FLAG);
		if (o && a) {
			Cz80_Set_Fetch(&g_z80, page, page + (1u << Z80_MEM_SHIFT) - 1u, (FPTR)a);
			if (o != a) Cz80_Set_Encrypt_Range(&g_z80, page, page + (1u << Z80_MEM_SHIFT) - 1u, (u32)(uptr)o);
		}
	}
}

INT32 ZetInit(INT32)
{
	for (UINT32 i = 0; i < ZET_PAGES; i++) g_rd[i] = g_wr[i] = g_op[i] = g_arg[i] = NULL;
	g_read = NULL; g_write = NULL; g_in = NULL; g_out = NULL;
	Cz80_Init(&g_z80);
	Cz80_Set_ReadB(&g_z80, zet_read32);
	Cz80_Set_WriteB(&g_z80, zet_write32);
	Cz80_Set_INPort(&g_z80, zet_in);
	Cz80_Set_OUTPort(&g_z80, zet_out);
	Cz80_Set_IRQ_Callback(&g_z80, zet_irq_ack);
	g_total = g_slice = g_cut = g_run_end = g_irq_auto = g_halt = g_reset_line = 0;
	rebuild(0, CZ_PAGES - 1u);
	return 0;
}
void  ZetExit() { }
void  ZetNewFrame() { g_total = 0; }
void  ZetOpen(INT32 n) { g_open = n; }
void  ZetClose() { g_open = -1; }
INT32 ZetGetActive() { return g_open; }

static void map_pages(INT32 nStart, INT32 nEnd, INT32 nMode, UINT8 *Mem, UINT8 *Arg)
{
	UINT32 s = ((UINT32)nStart >> 8) & 0xFFu, e = ((UINT32)nEnd >> 8) & 0xFFu;
	for (UINT32 i = s; i <= e; i++) {
		UINT8 *p = Mem ? Mem + ((i - s) << 8) : NULL;
		if (nMode == 0) g_rd[i] = p;
		else if (nMode == 1) g_wr[i] = p;
		else { g_op[i] = p; g_arg[i] = (Arg && Mem) ? Arg + ((i - s) << 8) : p; }
	}
	if (s <= e) rebuild(s / CZ_SUB, e / CZ_SUB);
}
INT32 ZetMapArea(INT32 s, INT32 e, INT32 m, UINT8 *Mem) { map_pages(s, e, m, Mem, NULL); return 0; }
INT32 ZetMapArea(INT32 s, INT32 e, INT32 m, UINT8 *M1, UINT8 *M2) { map_pages(s, e, m, M1, M2); return 0; }
void  ZetMapMemory(UINT8 *Mem, INT32 s, INT32 e, INT32 f)
{
	if (f & 1) map_pages(s, e, 0, Mem, NULL);
	if (f & 2) map_pages(s, e, 1, Mem, NULL);
	if (f & 4) map_pages(s, e, 2, Mem, NULL);
}
INT32 ZetMemCallback(INT32 s, INT32 e, INT32 m) { map_pages(s, e, m, NULL, NULL); return 0; }

void ZetReset()
{
	Cz80_Reset(&g_z80);
	Cz80_Set_IRQ(&g_z80, 0, 0);
	Cz80_Set_IRQ(&g_z80, IRQ_LINE_NMI, 0);
	g_irq_auto = 0;
}
UINT32 ZetGetPC(INT32) { return (UINT32)Cz80_Get_Reg(&g_z80, CZ80_PC); }
INT32 ZetScan(INT32) { return 0; }

INT32 ZetRun(INT32 nCycles)
{
	if (nCycles <= 0) return 0;
	if (g_halt || g_reset_line) { g_total += nCycles; return nCycles; }
	UINT32 t0 = zzc_pmu_cycles();
	g_run_end = 0; g_cut = 0;
	g_slice = nCycles;
	/* CZ80 keeps the host address of the running code (PC + BasePC of its page) and takes a new
	   base only on jumps. FBNeo's Z80 reads every opcode through the current map, so a map change
	   between two runs (the 68000 banking the cartridge Z80 ROM in place of the board's Z80 BIOS,
	   register 0x3A001B) acts at once there. Re-basing PC on the current map at each run start
	   gives the same behaviour: without it the Z80 stays in the BIOS code it was looping in, and
	   the game has no sound (BIOSes with a Z80 BIOS: all but MVS Asia/Europe ver. 6). */
	Cz80_Set_Reg(&g_z80, CZ80_PC, Cz80_Get_Reg(&g_z80, CZ80_PC));
	INT32 d = Cz80_Exec(&g_z80, nCycles) - g_cut;
	g_slice = 0;
	t0 = zzc_pmu_cycles() - t0;
	g_run_cycles += t0;
	if (zzn_cyc_running) zzn_z80_nested_cycles += t0;
	if (d <= 0) d = 1;
	g_total += d;
	return d;
}
void ZetRunEnd()
{
	if (!g_slice) return;
	g_run_end = 1;
	INT32 left = (INT32)g_z80.ICount;
	if (left > 0) { g_z80.ICount = 0; g_cut += left; }
}

void ZetSetIRQLine(const INT32 line, const INT32 status)
{
	if (line == 0x20) {                                     /* NMI: edge */
		if (status != CPU_IRQSTATUS_NONE) Cz80_Set_IRQ(&g_z80, IRQ_LINE_NMI, 1);
		return;
	}
	if (status == CPU_IRQSTATUS_NONE) { g_irq_auto = 0; Cz80_Set_IRQ(&g_z80, 0, 0); return; }
	g_irq_auto = (status != CPU_IRQSTATUS_ACK);
	Cz80_Set_IRQ(&g_z80, 0, 1);
}
INT32 ZetNmi() { Cz80_Set_IRQ(&g_z80, IRQ_LINE_NMI, 1); return 0; }
INT32 ZetIdle(INT32 n) { g_total += n; return n; }
INT32 ZetTotalCycles()
{
	if (g_slice) return g_total + (g_slice - (INT32)g_z80.ICount - g_cut);
	return g_total;
}
void ZetSetHALT(INT32 s) { g_halt = s; if (s) ZetRunEnd(); }
void ZetSetRESETLine(INT32 s) { if (g_reset_line && !s) ZetReset(); g_reset_line = s; if (s) ZetRunEnd(); }
void ZetSetReadHandler(UINT8 (__fastcall *p)(UINT16)) { g_read = p; }
void ZetSetWriteHandler(void (__fastcall *p)(UINT16, UINT8)) { g_write = p; }
void ZetSetInHandler(UINT8 (__fastcall *p)(UINT16)) { g_in = p; }
void ZetSetOutHandler(void (__fastcall *p)(UINT16, UINT8)) { g_out = p; }

static void cfg_open(INT32 n) { ZetOpen(n); }
static void cfg_irq(INT32, INT32 line, INT32 status) { ZetSetIRQLine(line, status); }
static UINT8 cfg_read(UINT32 a) { return zet_read((unsigned short)a); }
static void cfg_write(UINT32 a, UINT8 d) { zet_write(a, d); }
static INT32 cfg_scan(INT32) { return 0; }
static void cfg_exit() { }
struct cpu_core_config ZetConfig = {
	"Z80", cfg_open, ZetClose, cfg_read, cfg_write, ZetGetActive, ZetTotalCycles, ZetNewFrame, ZetIdle,
	cfg_irq, ZetRun, ZetRunEnd, ZetReset, cfg_scan, cfg_exit, 0x10000, 0
};
