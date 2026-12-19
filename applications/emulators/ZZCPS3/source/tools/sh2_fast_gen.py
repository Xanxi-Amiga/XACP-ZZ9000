#!/usr/bin/env python3
"""
sh2_fast_gen.py - writes arm/zz3_sh2.cpp, the SH-2 core of the ZZCPS3 blob, from the FBNeo core
arm/fbneo/cpu/sh2/sh2.cpp, and arm/zz3_cps3run.cpp from arm/fbneo/burn/drv/cps3/cps3run.cpp (both
FBNeo files are kept unchanged next to them, not compiled).

The FBNeo core keeps the whole CPU state in a structure and runs one loop turn per instruction;
on the Cortex-A9 that loop costs about 40 ARM instructions per SH-2 instruction before the
instruction itself. The generated file is the FBNeo file with ONE addition and ONE change:

  - a function sh2_run_fast(), placed before Sh2Run. It runs the instructions that the FBNeo loop
    runs on its fast path (no interrupt to take, no timer event due, CPU not suspended), with the
    program counter, SR, the cycle counters and the delay slot held in local variables, and one
    indirect jump per instruction body. The body of every instruction is the TEXT of the FBNeo
    function of that instruction, with the state names replaced (sh2->pc becomes l_pc ...) and
    the memory functions replaced by macros that read and write mapped memory in line and, for an
    address served by a handler, store the locals back, call the handler and load them again. An
    instruction whose FBNeo text uses anything else (internal registers, exceptions, SLEEP ...)
    is not rewritten: the locals are stored back, the FBNeo function is called, the locals are
    loaded again. Nothing is re-implemented by hand;
  - Sh2Run calls sh2_run_fast() where it would run an instruction on its fast path, and keeps
    its own code for everything else (first instruction of a run, interrupts, timers, DMA,
    suspended CPU, an illegal instruction in a delay slot, code fetched through a handler).

The order of the memory accesses, the cycle counts and the idle-loop detection are those of the
FBNeo text: the two cores are compared state for state (tests/sh2_compare.sh).

  - a function Sh2SetDirectRead(): a driver declares that one of its read handlers returns plain
    memory except for one address or two program counters; the fast path then reads that memory
    in line (the CPS-3 serves its program ROM and the first 64 KiB of its RAM through such
    handlers: one instruction in seven went through them). arm/zz3_cps3run.cpp is the FBNeo
    CPS-3 file with these two declarations added to cps3Init, nothing else.

The generator stops if the FBNeo file does not have the text it expects (another FBNeo version
needs a review of this script). One CPU only: the CPS-3 has one.

Run from the package root:  python3 tools/sh2_fast_gen.py
          --check: only compare arm/zz3_sh2.cpp with what would be written (exit 1 if different)
ASCII only.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "arm/fbneo/cpu/sh2/sh2.cpp"
OUT = ROOT / "arm/zz3_sh2.cpp"

# state held in locals inside sh2_run_fast
LOCALS = [("pc", "l_pc"), ("ppc", "l_ppc"), ("sr", "l_sr"), ("ea", "l_ea"), ("delay", "l_delay"),
          ("sh2_icount", "l_ic")]
# fields an instruction text may use and still be rewritten (the others: call the FBNeo function)
FIELDS_OK = {name for name, _ in LOCALS} | {"sh2_total_cycles", "r", "pr", "gbr", "vbr", "mach", "macl"}
MEM = ("RB", "RW", "RL", "WB", "WW", "WL")
CALLS_OK = set(MEM) | {"change_pc", "SH2_IDLE_CHECK", "SH2_IDLE_EXIT", "if", "for", "while", "switch"}

# text the generator relies on, checked against the FBNeo file
EXPECT = [
    "#define BUSY_LOOP_HACKS     0",
    "#define FAST_OP_FETCH\t\t1",
    "\tif ((UINT32)((disp) + 32) < 32 && --pSh2Ext->idle_wait[SH2_IDLE_SLOT(sh2->ppc)] < 0) "
    "sh2_idle_check(sh2->ppc - 2 + (slot) * 2)",
    "\tif ((INT8)(d) < 0) pSh2Ext->idle[SH2_IDLE_SLOT(sh2->ppc)].gen = pSh2Ext->idle_gen - 1",
    "\t\tsh2->pc = (newpc);\t\t\t\t\t\t\t\t\t\t\t\t\t\t\\\n"
    "\t\treadop_pr = pSh2Ext->MemMap[ (sh2->pc >> SH2_SHIFT) + SH2_WADD * 2 ];\t\\\n"
    "\t\tpSh2Ext->opbase = readop_pr - (sh2->pc & ~SH2_PAGEM);",
    "#define cpu_readop16(A) ((uintptr_t)readop_pr >= SH2_MAXHANDLER) ? "
    "*(unsigned short *)(pSh2Ext->opbase + ((A) ^ 0x02)) : pSh2Ext->ReadWord[(uintptr_t)readop_pr](A);",
    "\t\t\tif (!pSh2Ext->slow && sh2->sh2_icount - sh2->sh2_eat_cycles > pSh2Ext->event_icount) {\n"
    "\t\t\t\tsh2->sh2_total_cycles++;\n"
    "\t\t\t\tsh2->sh2_icount -= sh2->sh2_eat_cycles;\n"
    "\t\t\t\tif (sh2->sh2_icount > 0) continue;\n"
    "\t\t\t\tbreak;\n"
    "\t\t\t}\n",
    "\t\t\tif (in_slot && sh2_is_branch(opcode)) {",
]
# the six memory functions, as the macros below mirror them (comments and blank lines removed)
MEM_EXPECT = {
    "RB": "unsigned char * pr; pr = pSh2Ext->MemMap[ A >> SH2_SHIFT ]; if ( (uintptr_t)pr >= SH2_MAXHANDLER ) { "
          "#ifdef LSB_FIRST A ^= 3; #endif return pr[A & SH2_PAGEM]; } sh2_mem_touched++; "
          "return pSh2Ext->ReadByte[(uintptr_t)pr](A);",
    "RW": "unsigned char * pr; pr = pSh2Ext->MemMap[ A >> SH2_SHIFT ]; if ( (uintptr_t)pr >= SH2_MAXHANDLER ) { "
          "#ifdef LSB_FIRST A ^= 2; #endif return *((unsigned short *)(pr + (A & SH2_PAGEM))); } sh2_mem_touched++; "
          "return pSh2Ext->ReadWord[(uintptr_t)pr](A);",
    "RL": "unsigned char * pr; pr = pSh2Ext->MemMap[ A >> SH2_SHIFT ]; if ( (uintptr_t)pr >= SH2_MAXHANDLER ) { "
          "return *((unsigned int *)(pr + (A & SH2_PAGEM))); } sh2_mem_touched++; "
          "return pSh2Ext->ReadLong[(uintptr_t)pr](A);",
    "WB": "unsigned char* pr; pr = pSh2Ext->MemMap[(A >> SH2_SHIFT) + SH2_WADD]; if ((uintptr_t)pr >= SH2_MAXHANDLER) { "
          "#ifdef LSB_FIRST A ^= 3; #endif pr[A & SH2_PAGEM] = (unsigned char)V; return; } "
          "pSh2Ext->WriteByte[(uintptr_t)pr](A, V);",
    "WW": "unsigned char * pr; pr = pSh2Ext->MemMap[(A >> SH2_SHIFT) + SH2_WADD]; if ((uintptr_t)pr >= SH2_MAXHANDLER) { "
          "#ifdef LSB_FIRST A ^= 2; #endif *((unsigned short *)(pr + (A & SH2_PAGEM))) = (unsigned short)V; return; } "
          "pSh2Ext->WriteWord[(uintptr_t)pr](A, V);",
    "WL": "unsigned char * pr; pr = pSh2Ext->MemMap[(A >> SH2_SHIFT) + SH2_WADD]; if ((uintptr_t)pr >= SH2_MAXHANDLER) { "
          "*((unsigned int *)(pr + (A & SH2_PAGEM))) = (unsigned int)V; return; } "
          "pSh2Ext->WriteLong[(uintptr_t)pr](A, V);",
}

HEADER = """\
/*
 * zz3_sh2.cpp - SH-2 core of the ZZCPS3 Core1 blob.
 *
 * MODIFIED FILE. This is src/cpu/sh2/sh2.cpp of FBNeo (the unchanged file is
 * arm/fbneo/cpu/sh2/sh2.cpp) with:
 *   - the function sh2_run_fast() added before Sh2Run: the fast path of the FBNeo loop with the
 *     program counter, SR, the cycle counters and the delay slot in local variables and one
 *     indirect jump per instruction body; its instruction bodies are the text of the FBNeo
 *     instruction functions;
 *   - Sh2SetDirectRead() added, and its table cleared in Sh2Init: a driver declares that a
 *     read handler returns plain memory, with the exceptions it names, and sh2_run_fast()
 *     then reads that memory in line (every exception still goes through the handler);
 *   - Sh2Run changed to call sh2_run_fast() (the places are marked "ZZCPS3").
 * The result is compared with the unchanged file, state for state: tests/sh2_compare.sh.
 * Generated by tools/sh2_fast_gen.py: do not edit by hand, change the generator and run it again.
 * The notices of the original file follow and apply.
 */
"""

MACROS = r"""
/* ------------------------------------------------------------------------------------------
 * ZZCPS3: fast path of the run loop (see the head of this file and tools/sh2_fast_gen.py)
 * ------------------------------------------------------------------------------------------ */
/* The fast path runs only while one instruction eats one cycle (sh2_eat_cycles == 1, the
   FBNeo default): every cycle taken from icount is then a cycle added to total_cycles (the
   generator checks that each instruction text changes the two together), so the total is not
   counted on the way: l_sum is "total + icount" when the locals are loaded.
   ppc (the address after the instruction being run) is the pc at the start of its body: each
   body has it as a constant, l_ppc. */
#define F_SYNC_OUT() do { cpu->pc = l_pc; cpu->ppc = l_ppc; cpu->sr = l_sr; cpu->ea = l_ea; cpu->delay = l_delay; \
	cpu->sh2_icount = l_ic; cpu->sh2_total_cycles = l_sum - l_ic; readop_pr = l_rpr; ext->opbase = l_opbase; } while (0)
#define F_SYNC_IN() do { l_pc = cpu->pc; l_sr = cpu->sr; l_ea = cpu->ea; l_delay = cpu->delay; \
	l_ic = cpu->sh2_icount; l_sum = cpu->sh2_total_cycles + l_ic; l_rpr = readop_pr; l_opbase = ext->opbase; \
	l_ev = ext->event_icount; l_lim = l_ev > 0 ? l_ev : 0; } while (0)
/* a handler may read or change the state, start an interrupt or suspend the CPU */
#define F_CALL(stmt) do { F_SYNC_OUT(); stmt; F_SYNC_IN(); l_sync = 1; } while (0)

#ifdef LSB_FIRST
#define F_X3 3
#define F_X2 2
#else
#define F_X3 0
#define F_X2 0
#endif
/* the PC as Sh2GetPC gives it to a handler */
#define F_PCNOW() ((l_delay ? l_delay : l_pc) & AM)
/* a read served by a handler: in line when the driver declared it so (Sh2SetDirectRead) and none
   of its exceptions applies, else through the handler */
#define F_DIRECT(q_, a_) ((q_)->base && (a_) != (q_)->addr_x && !*(q_)->off && F_PCNOW() != (q_)->pc_a && F_PCNOW() != (q_)->pc_b)
#define F_RB(A) ({ UINT32 a_ = (A); unsigned char *p_ = mm[a_ >> SH2_SHIFT]; UINT8 v_; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) v_ = p_[(a_ ^ F_X3) & SH2_PAGEM]; \
	else { const SH2DIRECT *q_ = &sh2_direct[(uintptr_t)p_]; sh2_mem_touched++; \
		if (F_DIRECT(q_, a_)) v_ = q_->base[(a_ ^ F_X3) & q_->mask]; \
		else F_CALL(v_ = ext->ReadByte[(uintptr_t)p_](a_)); } v_; })
#define F_RW(A) ({ UINT32 a_ = (A); unsigned char *p_ = mm[a_ >> SH2_SHIFT]; UINT16 v_; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) v_ = *((unsigned short *)(p_ + ((a_ ^ F_X2) & SH2_PAGEM))); \
	else { const SH2DIRECT *q_ = &sh2_direct[(uintptr_t)p_]; sh2_mem_touched++; \
		if (F_DIRECT(q_, a_)) v_ = *((unsigned short *)(q_->base + ((a_ ^ F_X2) & q_->mask))); \
		else F_CALL(v_ = ext->ReadWord[(uintptr_t)p_](a_)); } v_; })
#define F_RL(A) ({ UINT32 a_ = (A); unsigned char *p_ = mm[a_ >> SH2_SHIFT]; UINT32 v_; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) v_ = *((unsigned int *)(p_ + (a_ & SH2_PAGEM))); \
	else { const SH2DIRECT *q_ = &sh2_direct[(uintptr_t)p_]; sh2_mem_touched++; \
		if (F_DIRECT(q_, a_)) v_ = *((unsigned int *)(q_->base + (a_ & q_->mask))); \
		else F_CALL(v_ = ext->ReadLong[(uintptr_t)p_](a_)); } v_; })
#define F_WB(A, V) do { UINT32 a_ = (A); UINT8 d_ = (UINT8)(V); unsigned char *p_ = mm[(a_ >> SH2_SHIFT) + SH2_WADD]; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) p_[(a_ ^ F_X3) & SH2_PAGEM] = (unsigned char)d_; \
	else F_CALL(ext->WriteByte[(uintptr_t)p_](a_, d_)); } while (0)
#define F_WW(A, V) do { UINT32 a_ = (A); UINT16 d_ = (UINT16)(V); unsigned char *p_ = mm[(a_ >> SH2_SHIFT) + SH2_WADD]; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) *((unsigned short *)(p_ + ((a_ ^ F_X2) & SH2_PAGEM))) = (unsigned short)d_; \
	else F_CALL(ext->WriteWord[(uintptr_t)p_](a_, d_)); } while (0)
#define F_WL(A, V) do { UINT32 a_ = (A); UINT32 d_ = (UINT32)(V); unsigned char *p_ = mm[(a_ >> SH2_SHIFT) + SH2_WADD]; \
	if ((uintptr_t)p_ >= SH2_MAXHANDLER) *((unsigned int *)(p_ + (a_ & SH2_PAGEM))) = (unsigned int)d_; \
	else F_CALL(ext->WriteLong[(uintptr_t)p_](a_, d_)); } while (0)

/* change_pc of the FBNeo file; code fetched through a handler leaves the fast path */
#define F_CHANGE_PC(newpc) do { l_pc = (newpc); l_rpr = mm[(l_pc >> SH2_SHIFT) + SH2_WADD * 2]; \
	l_opbase = l_rpr - (l_pc & ~SH2_PAGEM); if ((uintptr_t)l_rpr < SH2_MAXHANDLER) l_sync = 1; } while (0)
#define F_IDLE_CHECK(disp, slot) do { if ((UINT32)((disp) + 32) < 32 && --ext->idle_wait[SH2_IDLE_SLOT(l_ppc)] < 0) \
	F_CALL(sh2_idle_check(l_ppc - 2 + (slot) * 2)); } while (0)
#define F_IDLE_EXIT(d) do { if ((INT8)(d) < 0) ext->idle[SH2_IDLE_SLOT(l_ppc)].gen = ext->idle_gen - 1; } while (0)
#define F_OP16(A) (*(unsigned short *)(l_opbase + ((A) ^ F_X2)))

/* after an instruction that may have called a handler or left mapped code */
#define F_CHECK() do { if (l_sync) { l_sync = 0; if (ext->slow || (uintptr_t)l_rpr < SH2_MAXHANDLER || \
	cpu->sh2_eat_cycles != 1) { x_ppc = l_ppc; goto out_tail; } } } while (0)
/* the fast-path test of the FBNeo loop: "icount - eat > event_icount", then "icount > 0" */
#define F_COUNT() do { INT32 t_ = l_ic - 1; if (t_ <= l_lim) { x_ppc = l_ppc; if (t_ <= l_ev) goto out_tail; \
	l_ic = t_; goto out_end; } l_ic = t_; } while (0)
#define F_SLOT() do { if (l_delay) { x_ppc = l_ppc; goto slot; } } while (0)
#define F_NEXT() do { opcode = F_OP16(l_pc & AM); l_pc += 2; goto *labp[sh2_optab[opcode]]; } while (0)

/* returns 0: an instruction was run and its cycle is not counted yet (Sh2Run goes on with its
   slow tail); 1: the run is over; 2: nothing was run (Sh2Run runs the instruction itself) */
static INT32 sh2_run_fast(void)
{
	SH2 * const cpu = sh2;
	SH2EXT * const ext = pSh2Ext;
	unsigned char ** const mm = ext->MemMap;
	UINT32 l_pc, l_sr, l_ea, l_delay, l_sync = 0, x_ppc;
	INT32 l_ic, l_sum, l_ev, l_lim;
	unsigned char *l_rpr, *l_opbase;
	UINT16 opcode;
	static const void *lab[256];
	const void **labp = lab;

	if (!lab[SH2OP_NOP]) {
		for (INT32 i = 0; i < 256; i++) lab[i] = &&op_none;
@LABELS@
	}
	if (cpu->sh2_eat_cycles != 1) return 2;
	__asm__("" : "+r"(labp));	/* the table base as a plain pointer: one load per jump */
	F_SYNC_IN();
	x_ppc = cpu->ppc;
	if ((uintptr_t)l_rpr < SH2_MAXHANDLER) return 2;
	if (l_delay) goto slot;
	F_NEXT();

slot:
	{
		/* delay slot: the instruction at "delay", then the branch target already in pc */
		unsigned char *tp = mm[((l_pc & AM) >> SH2_SHIFT) + SH2_WADD * 2];
		opcode = F_OP16(l_delay & AM);
		if (sh2_is_branch(opcode) || (uintptr_t)tp < SH2_MAXHANDLER) { const UINT32 l_ppc = x_ppc; F_SYNC_OUT(); return 2; }
		l_pc &= AM;
		l_rpr = tp;
		l_opbase = l_rpr - (l_pc & ~SH2_PAGEM);
		l_delay = 0;
		goto *labp[sh2_optab[opcode]];
	}

op_none:
	{
		const UINT32 l_ppc = l_pc;
		F_COUNT();
		F_NEXT();
	}

@OPS@
out_tail:
	{ const UINT32 l_ppc = x_ppc; F_SYNC_OUT(); }
	return 0;
out_end:
	{ const UINT32 l_ppc = x_ppc; F_SYNC_OUT(); }
	return 1;
}

"""

DIRECT = r"""/* ZZCPS3 */
/* Reads that a driver serves with a handler only to watch ONE address or ONE program counter
   (the CPS-3: the idle-loop read of its speed-up, the two ROM test reads) and that return plain
   memory otherwise. The driver declares them: the fast path then reads "base + (address & mask)"
   in line and calls the handler only for the address addr_x, at the program counters pc_a and
   pc_b, or while *off is not 0. The handler stays the reference: it returns the same value. */
struct SH2DIRECT { UINT8 *base; UINT32 mask, addr_x, pc_a, pc_b; const INT32 *off; };
static SH2DIRECT sh2_direct[SH2_MAXHANDLER];
static const INT32 sh2_direct_never_off = 0;

void Sh2SetDirectRead(INT32 nHandler, UINT8 *base, UINT32 mask, UINT32 addr_x, UINT32 pc_a, UINT32 pc_b, const INT32 *off)
{
	if (nHandler < 0 || nHandler >= SH2_MAXHANDLER) return;
	sh2_direct[nHandler].base = base;
	sh2_direct[nHandler].mask = mask;
	sh2_direct[nHandler].addr_x = addr_x;
	sh2_direct[nHandler].pc_a = pc_a;
	sh2_direct[nHandler].pc_b = pc_b;
	sh2_direct[nHandler].off = off ? off : &sh2_direct_never_off;
}

"""

INIT_OLD = "int Sh2Init(int nCount)\n{\n"
INIT_NEW = (DIRECT + "int Sh2Init(int nCount)\n{\n"
            "\tmemset(sh2_direct, 0, sizeof(sh2_direct));\t/* ZZCPS3: the declarations of the previous game */\n")

# the CPS-3 driver file: its read handlers declared to the SH-2 core, its character DMA
DRV_SRC = ROOT / "arm/fbneo/burn/drv/cps3/cps3run.cpp"
DRV_OUT = ROOT / "arm/zz3_cps3run.cpp"
DRV_HEADER = """\
/*
 * zz3_cps3run.cpp - CPS-3 board of the ZZCPS3 Core1 blob.
 *
 * MODIFIED FILE. This is src/burn/drv/cps3/cps3run.cpp of FBNeo (the unchanged file is
 * arm/fbneo/burn/drv/cps3/cps3run.cpp) with these changes, all marked "ZZCPS3":
 *   - two calls added in cps3Init: the driver declares to the SH-2 core (arm/zz3_sh2.cpp,
 *     Sh2SetDirectRead) that its two busiest read handlers return plain memory except for one
 *     address or two program counters, so that the core reads that memory in line. The handlers
 *     are unchanged and still serve every exception;
 *   - the two character DMA functions rewritten for speed (cps3_do_char_dma,
 *     cps3_do_alt_char_dma). FBNeo's functions are kept unchanged in this file under the names
 *     cps3_do_char_dma_fbneo and cps3_do_alt_char_dma_fbneo, and tests/dma_compare.sh checks
 *     that the new ones leave the same bytes and the same state;
 *   - the character DMA is timed (zz3_dma_begin, zz3_dma_end) for the report of the launcher.
 * Generated by tools/sh2_fast_gen.py: do not edit by hand, change the generator and run it again.
 * The notices of the original file follow and apply.
 */
"""
# the character DMA of the board: FBNeo's two functions are kept under another name, as the
# reference of tests/dma_compare.sh, and the blob calls the ones below
DMA_OLD = "static void cps3_do_char_dma( UINT32 real_source, UINT32 real_destination, UINT32 real_length )\n{\n"
DMA_REF = "static void cps3_do_char_dma_fbneo( UINT32 real_source, UINT32 real_destination, UINT32 real_length )\n{\n"
DMA_NEW = r"""/* ZZCPS3: the character DMA, rewritten for speed. It leaves the same bytes in the character RAM
   and the same last_normal_byte as FBNeo's function, kept unchanged below under the name
   cps3_do_char_dma_fbneo, for every stream, destination and length (tests/dma_compare.sh).
   - The state is in local variables: each byte store of the original makes the compiler reload
     its static variables.
   - While at least ZZ3_DMA_MARGIN bytes are left to transfer and the destination is that far from
     the end of the character RAM, neither exit test of the original can be true during the next
     byte of the stream (it writes 128 bytes at most): the tests are made once per stream byte, on
     the destination alone (destination + length left does not change), and a run is written as
     32-bit words. A run then also fills the positions up to the end of its last word, at most
     three, which the transfer has yet to write: the margin guarantees that it writes them.
   - The last bytes of a transfer, and everything near the end of the RAM, take the original's
     steps one by one, exits included. */
#ifndef LSB_FIRST
#error "the word stores of the ZZCPS3 character DMA are written for a little-endian host"
#endif
#define ZZ3_DMA_MARGIN 132u

/* a run of (b & 0x3f) + 1 times the last pixel from position d; position k of a word is its
   byte 3 - k (the "^ 3" of the original) */
static inline UINT32 zz3_dma_run(UINT32 *cram, UINT32 d, UINT32 b, UINT32 lnb)
{
	const UINT32 vv = (lnb & 0x3f) * 0x01010101u;
	const UINT32 n = (b & 0x3f) + 1;
	const UINT32 h = d & 3;
	const UINT32 m = 0xffffffffu >> (h * 8);        /* positions h to 3 of the first word */
	UINT32 *w = cram + (d >> 2);
	const UINT32 x = *w;
	INT32 left = (INT32)(n + h) - 4;                /* bytes of the run after the first word */
	*w = x ^ ((x ^ vv) & m);
	if (left > 0) {
		UINT32 k = ((UINT32)left + 3) >> 2;
		do { *++w = vv; } while (--k);
	}
	return d + n;
}

/* one byte with the original's exact steps (process_byte, then the tests of its caller) */
#define ZZ3_DMA_STEP(rb) do { \
	UINT32 lp_; \
	if ((rb) & 0x40) { \
		const UINT32 dm_ = real_destination & 0x7fffff; \
		INT32 tc_ = 0, rl_ = ((rb) & 0x3f) + 1, ml_ = length_remaining; \
		for (;;) { \
			dest[((dm_ + tc_) & 0x7fffff) ^ 3] = (UINT8)(lnb & 0x3f); \
			tc_++; rl_--; ml_--; \
			if ((dm_ + tc_) > 0x7fffff) { lp_ = (UINT32)ml_; break; } \
			if (!rl_) { lp_ = (UINT32)tc_; break; } \
		} \
	} else { \
		dest[(real_destination & 0x7fffff) ^ 3] = (UINT8)(rb); lnb = (rb); lp_ = 1; \
	} \
	length_remaining -= lp_; \
	real_destination += lp_; \
	if (real_destination > 0x7fffff) goto done; \
	if (length_remaining <= 0) goto done; \
} while (0)

static void cps3_do_char_dma( UINT32 real_source, UINT32 real_destination, UINT32 real_length )
{
	UINT8 * sourcedata = RomUser;
	UINT8 * dest = (UINT8 *) RamCRam;
	const UINT32 table = chardma_table_address;
	INT32 length_remaining = real_length;
	UINT32 lnb = 0;

	if (length_remaining >= (INT32)ZZ3_DMA_MARGIN && real_destination <= 0x7fffff - ZZ3_DMA_MARGIN &&
	    real_source <= 0xff000000u && table <= 0xffffff00u) {
		const UINT32 total = real_destination + (UINT32)length_remaining;
		const UINT32 d_len = total - ZZ3_DMA_MARGIN;
		const UINT32 d_limit = (d_len < 0x7fffff - ZZ3_DMA_MARGIN) ? d_len : (0x7fffff - ZZ3_DMA_MARGIN);
		const UINT8 * const sp0 = sourcedata + real_source;
		const UINT8 * sp = sp0;
		const UINT8 * const tab = sourcedata + table;
		UINT32 * const cram = RamCRam;
		UINT32 d = real_destination;
		do {
			const UINT32 cb = *sp++;
			if (cb < 0x40) {
				dest[d ^ 3] = (UINT8)cb; lnb = cb; d++;
			} else if (cb < 0x80) {
				d = zz3_dma_run(cram, d, cb, lnb);
			} else {
				const UINT32 b0 = tab[(cb & 0x7f) * 2], b1 = tab[(cb & 0x7f) * 2 + 1];
				if (!((b0 | b1) & 0x40)) {
					dest[d ^ 3] = (UINT8)b0; dest[(d + 1) ^ 3] = (UINT8)b1; lnb = b1; d += 2;
				} else {
					if (b0 & 0x40) d = zz3_dma_run(cram, d, b0, lnb); else { dest[d ^ 3] = (UINT8)b0; lnb = b0; d++; }
					if (b1 & 0x40) d = zz3_dma_run(cram, d, b1, lnb); else { dest[d ^ 3] = (UINT8)b1; lnb = b1; d++; }
				}
			}
		} while (d <= d_limit);
		real_source += (UINT32)(sp - sp0);
		real_destination = d;
		length_remaining = (INT32)(total - d);
	}

	while (length_remaining) {
		UINT32 current_byte = sourcedata[ real_source ];
		real_source++;
		if (current_byte & 0x80) {
			UINT32 real_byte;
			current_byte &= 0x7f;
			real_byte = sourcedata[ (UINT32)(table+current_byte*2+0) ];
			ZZ3_DMA_STEP(real_byte);
			real_byte = sourcedata[ (UINT32)(table+current_byte*2+1) ];
			ZZ3_DMA_STEP(real_byte);
		} else {
			ZZ3_DMA_STEP(current_byte);
		}
	}
done:
	last_normal_byte = (INT32)lnb;
}

/* FBNeo's function, unchanged: the reference of tests/dma_compare.sh, not called by the blob */
"""
ALT_OLD = "static void cps3_do_alt_char_dma(UINT32 src, UINT32 real_dest, UINT32 real_length )\n{\n"
ALT_REF = "static void cps3_do_alt_char_dma_fbneo(UINT32 src, UINT32 real_dest, UINT32 real_length )\n{\n"
ALT_NEW = r"""/* ZZCPS3: the 8-bit character DMA with its state in local variables; the steps are those of
   FBNeo's function, kept unchanged below under the name cps3_do_alt_char_dma_fbneo */
#define ZZ3_DMA_STEP8(b_) do { \
	const UINT8 rb_ = (b_); \
	if (lb == lb2) { \
		INT32 rle_ = (rb_ + 1) & 0xff; \
		for (INT32 k_ = 0; k_ < rle_; ++k_) { destRAM[(ds & 0x7fffff) ^ 3] = (UINT8)lb; ds++; } \
		lb2 = 0xffff; \
	} else { \
		lb2 = lb; lb = rb_; \
		destRAM[(ds & 0x7fffff) ^ 3] = rb_; ds++; \
	} \
} while (0)

static void cps3_do_alt_char_dma(UINT32 src, UINT32 real_dest, UINT32 real_length )
{
	UINT8 * px = RomUser;
	UINT8 * destRAM = (UINT8 *) RamCRam;
	const UINT32 table = chardma_table_address;
	UINT32 start = real_dest;
	UINT32 ds = real_dest;
	UINT32 lb = 0xfffe, lb2 = 0xffff;

	while (1) {
		UINT8 ctrl = px[ src ];
		++src;

		for (INT32 i = 0; i < 8; ++i) {
			UINT8 p = px[ src ];

			if (ctrl & 0x80) {
				p &= 0x7f;
				ZZ3_DMA_STEP8(px[ (UINT32)(table+p*2+0) ]);
				ZZ3_DMA_STEP8(px[ (UINT32)(table+p*2+1) ]);
			} else {
				ZZ3_DMA_STEP8(p);
			}
			++src;
			ctrl <<= 1;

			if ((ds-start) >= real_length)
				goto done;
		}
	}
done:
	lastb = (UINT16)lb;
	lastb2 = (UINT16)lb2;
}

/* FBNeo's function, unchanged: the reference of tests/dma_compare.sh, not called by the blob */
"""

DRV_EDITS = [
    ('#include "sh2_intf.h"\n',
     '#include "sh2_intf.h"\n'
     '/* ZZCPS3: arm/zz3_sh2.cpp */\n'
     'void Sh2SetDirectRead(INT32 nHandler, UINT8 *base, UINT32 mask, UINT32 addr_x, UINT32 pc_a, UINT32 pc_b, '
     'const INT32 *off);\n'
     '/* ZZCPS3: arm/zz3_machine.cpp (the host tests have their own) */\n'
     'extern "C" void zz3_dma_begin(void);\n'
     'extern "C" void zz3_dma_end(void);\n'),
    ("\t\tSh2SetReadLongHandler (5, cps3RamReadLong);\n#endif\n",
     "\t\tSh2SetReadLongHandler (5, cps3RamReadLong);\n"
     "\t\t/* ZZCPS3: handler 5 returns main RAM, and watches the address of the speed-up */\n"
     "\t\tSh2SetDirectRead(5, RamMain, 0x7ffff, cps3_speedup_ram_address, 0xffffffff, 0xffffffff, NULL);\n"
     "#endif\n"
     "\t\t/* ZZCPS3: handler 2 returns the program ROM (the encrypted copy for the \"special\" game),\n"
     "\t\t   except at the two ROM test program counters and while the flash is not in read mode */\n"
     "\t\tSh2SetDirectRead(2, cps3_isSpecial ? RomGame : RomGame_D, 0x00ffffff, 0xffffffff, cps3_bios_test_hack,\n"
     "\t\t\tcps3_game_test_hack, &main_flash.flash_mode);\n"),
    (DMA_OLD, DMA_NEW + DMA_REF),
    (ALT_OLD, ALT_NEW + ALT_REF),
    ("\t\tif (data & 0x0040)\n\t\t\tcps3_process_character_dma( chardma_source | ((data & 0x003f) << 16) );\n",
     "\t\tif (data & 0x0040) {\n"
     "\t\t\tzz3_dma_begin();\t/* ZZCPS3: the time of the character DMAs is reported apart */\n"
     "\t\t\tcps3_process_character_dma( chardma_source | ((data & 0x003f) << 16) );\n"
     "\t\t\tzz3_dma_end();\n"
     "\t\t}\n"),
]

RUN_OLD = "\t\t} else {\n\t\t\tUINT16 opcode;\n"
RUN_NEW = ("\t\t} else {\n"
           "\t\t\t/* ZZCPS3: the fast path runs in sh2_run_fast() */\n"
           "\t\t\tINT32 zz3_fast = 2;\n"
           "\t\t\tif (!pSh2Ext->slow) zz3_fast = sh2_run_fast();\n"
           "\t\t\tif (zz3_fast == 1) break;\n"
           "\t\t\tif (zz3_fast == 2) {\n"
           "\t\t\tUINT16 opcode;\n")
RUN_END_OLD = EXPECT[6] + "\t\t}\n"
RUN_END_NEW = EXPECT[6] + "\t\t\t} /* ZZCPS3: zz3_fast == 2 */\n\t\t}\n"


def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", "", t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


def flat(t):
    return " ".join(strip_comments(t).split())


def generate():
    src = SRC.read_text(encoding="ascii")
    flat_src = " ".join(src.split())
    for e in EXPECT:
        if " ".join(e.split()) not in flat_src:
            sys.exit("sh2_fast_gen: the FBNeo file does not have the expected text:\n" + e)
    funcs = {}
    # a function ends at the first closing brace in column 0 or 1 (CMPSTR is indented by one space,
    # MAC_W has doubled braces)
    for m in re.finditer(r"^SH2_INLINE (\w+) (\w+)\(([^)]*)\)\n ?\{+(.*?)\n ?\}+\n", src, re.S | re.M):
        funcs[m.group(2)] = (m.group(3), m.group(4))
    for name, want in MEM_EXPECT.items():
        if name not in funcs or flat(funcs[name][1]) != want:
            sys.exit("sh2_fast_gen: memory function %s is not the expected one" % name)
    a = src.index("int Sh2Run(int cycles)")
    b = src.index("\n}\n", a)
    run = src[a:b]
    cases = re.findall(r"case (SH2OP_\w+): (\w+)\(([^;]*)\); break;", run)
    if len(cases) != run.count("case SH2OP_") or len(cases) < 140:
        sys.exit("sh2_fast_gen: unexpected dispatch switch")

    ops, labels, rewritten = [], [], 0
    for opid, name, args in cases:
        params, body = funcs[name]
        code = strip_comments(body)
        # BUSY_LOOP_HACKS is 0 in the FBNeo file (checked above): its blocks are not compiled
        code = re.sub(r"#if BUSY_LOOP_HACKS\n.*?#endif[^\n]*\n?", "", code, flags=re.S)
        fields = set(re.findall(r"\bsh2->(\w+)", code))
        calls = set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", code))
        plist = [p.strip() for p in params.split(",")] if params.strip() not in ("", "void") else []
        alist = [x.strip() for x in args.split(",")] if args.strip() else []
        simple = (fields <= FIELDS_OK and calls <= CALLS_OK and "pSh2Ext" not in code and
                  "#if" not in code and "return" not in code and len(plist) == len(alist))
        if simple:
            # cycles: every "icount -= K" must be followed by "total_cycles += K", nothing else
            st = [x.strip() for x in re.split(r"[;{}]", code) if x.strip()]
            for k, x in enumerate(st):
                mi = re.fullmatch(r"sh2->sh2_icount\s*(?:-=\s*(\d+)|--)", x)
                mt = re.fullmatch(r"sh2->sh2_total_cycles\s*\+=\s*(\d+)", x)
                if mi:
                    want = mi.group(1) or "1"
                    nxt = re.fullmatch(r"sh2->sh2_total_cycles\s*\+=\s*(\d+)", st[k + 1]) if k + 1 < len(st) else None
                    if not nxt or nxt.group(1) != want:
                        simple = False
                elif mt:
                    prv = re.fullmatch(r"sh2->sh2_icount\s*(?:-=\s*(\d+)|--)", st[k - 1]) if k else None
                    if not prv or (prv.group(1) or "1") != mt.group(1):
                        simple = False
                elif "sh2_icount" in x or "sh2_total_cycles" in x:
                    simple = False
        labels.append("\t\tlab[%s] = &&op_%s;" % (opid, name))
        out = ["op_%s: /* %s */" % (name, opid), "\t{", "\t\tconst UINT32 l_ppc = l_pc;"]
        touches = False
        if simple:
            rewritten += 1
            for p, x in zip(plist, alist):
                out.append("\t\t%s = (%s);" % (p, x))
            t = re.sub(r"\bsh2->sh2_total_cycles\s*\+=\s*\d+\s*;", "", code)
            for f, l in LOCALS:
                t = re.sub(r"\bsh2->%s\b" % f, l, t)
            t = re.sub(r"\bsh2->", "cpu->", t)
            for f in MEM:
                t = re.sub(r"\b%s\s*\(" % f, "F_%s(" % f, t)
            t = re.sub(r"\bchange_pc\s*\(", "F_CHANGE_PC(", t)
            t = t.replace("SH2_IDLE_CHECK(", "F_IDLE_CHECK(").replace("SH2_IDLE_EXIT(", "F_IDLE_EXIT(")
            out += ["\t" + line for line in t.split("\n") if line.strip()]
            touches = bool(calls & (set(MEM) | {"change_pc", "SH2_IDLE_CHECK"}))
        else:
            out.append("\t\tF_CALL(%s(%s));" % (name, args))
            touches = True
        if touches:
            out.append("\t\tF_CHECK();")
        out.append("\t\tF_COUNT();")
        if (not simple) or "delay" in fields:
            out.append("\t\tF_SLOT();")
        out.append("\t\tF_NEXT();")
        out.append("\t}")
        ops.append("\n".join(out) + "\n")

    fast = MACROS.replace("@LABELS@", "\n".join(labels)).replace("@OPS@", "\n".join(ops))
    if src.count(RUN_OLD) != 1 or src.count(RUN_END_OLD) != 1:
        sys.exit("sh2_fast_gen: unexpected Sh2Run loop")
    dst = src.replace(RUN_OLD, RUN_NEW).replace(RUN_END_OLD, RUN_END_NEW)
    dst = dst.replace("int Sh2Run(int cycles)", fast.lstrip("\n") + "int Sh2Run(int cycles)", 1)
    if dst.count(INIT_OLD) != 1:
        sys.exit("sh2_fast_gen: unexpected Sh2Init")
    dst = dst.replace(INIT_OLD, INIT_NEW)
    return HEADER + dst, rewritten, len(cases)


def generate_driver():
    src = DRV_SRC.read_text(encoding="ascii")
    for old, new in DRV_EDITS:
        if src.count(old) != 1:
            sys.exit("sh2_fast_gen: the FBNeo CPS-3 file does not have the expected text:\n" + old)
        src = src.replace(old, new)
    return DRV_HEADER + src


def main():
    text, rewritten, total = generate()
    if "--check" in sys.argv:
        for path, want in ((OUT, text), (DRV_OUT, generate_driver())):
            if not path.is_file() or path.read_bytes().replace(b"\r\n", b"\n") != want.encode("ascii"):
                sys.exit("%s is not what tools/sh2_fast_gen.py generates" % path.relative_to(ROOT).as_posix())
        return
    OUT.write_text(text, encoding="ascii", newline="\n")
    DRV_OUT.write_text(generate_driver(), encoding="ascii", newline="\n")
    print("sh2_fast_gen: %d instructions, %d rewritten with local state, %d through the FBNeo function -> %s" %
          (total, rewritten, total - rewritten, OUT.relative_to(ROOT)))


if __name__ == "__main__":
    main()
