/*
 * ZZSystem16 - the 8751 of Moonwalker and its link to the System 18 board.
 *
 * Moonwalker carries an Intel 8751 (315-5437) with its own program. As MAME wires it
 * (segas18.cpp system18_i8751, sega/315_5195.cpp) and FBNeo after it:
 *   - the 8751 receives the vertical blank on INT0, the main 68000 does not: the 8751 raises the
 *     68000's interrupt itself, through register 4 of the 315-5195 mapper (negative logic: 0x0B =
 *     level 4);
 *   - its external data space (MOVX, the low 8 address bits) is the mapper's 32 registers:
 *       00, 01   data latches
 *       02       write: 3 holds the 68000 in reset, another value releases it;
 *                read: 0x0F while the 68000 runs, 0x00 while it is held
 *       03       write: a byte for the sound board (latch + NMI of the Z80, as the 68000 does at
 *                FE0007h); read: the last byte the Z80 sent (port C0h)
 *       05       1 = write the latches 00-01 as a word of the 68000 bus at 2 x (0A, 0B, 0C);
 *                2 = read the word at 2 x (07, 08, 09) into 00-01
 *   - a byte the Z80 writes to port C0h interrupts the 8751 on INT1.
 * FB Alpha 2012 has no mapper (fixed memory map) and no 8751 core: the core is FBNeo's MCS-51
 * (arm/fbneo/cpu/i8051, unchanged), the timing of the two interrupts is FBNeo's (a burst of 2000
 * machine cycles with the line held), the frame is arm/zzs_s18_frame.cpp.
 *
 * Licence: FB Alpha / FBNeo licence (see licenses/).
 */

#include "burnint.h"
#include "sys16.h"
#include "mcs51.h"
#include "z80_intf.h"
#include "zzc.h"

void ZetSetOutHandler(void (__fastcall *pHandler)(UINT16, UINT8));
void (__fastcall *ZetGetOutHandler(void))(UINT16, UINT8);
extern UINT32 System16PromSize;          /* sys16_run.cpp: size of the PROM entries loaded */

#define MCS51_ACK   1                   /* FBNeo CPU_IRQSTATUS_ACK / NONE */
#define MCS51_NONE  0
#define MCU_BURST   2000                /* 8751 machine cycles run when an interrupt line is held */

static int g_present;
static UINT8 g_regs[0x20];
static UINT8 g_from_sound;
static int g_m68k_held;                 /* register 2 = 3: the 68000 is held in reset */
static INT32 g_done;                    /* 8751 machine cycles run in this frame */
static INT32 g_total;                   /* 8751 machine cycles of this frame */
static INT32 g_carry;                   /* cycles run past the end of the last frame */
static INT32 g_start;                   /* g_carry at the start of this frame */
static int g_startup;                   /* frames left with finer slices after a reset */
static UINT32 g_irqs, g_words, g_msgs, g_frames, g_cycles;
static void (__fastcall *g_z80_out)(UINT16, UINT8);

static void mapper_write(UINT32 off, UINT8 data)
{
	UINT8 old = g_regs[off];
	g_regs[off] = data;
	switch (off) {
	case 0x02:
		if ((old ^ data) & 3) {
			if ((data & 3) == 3) {
				g_m68k_held = 1;
				SekReset();
			} else
				g_m68k_held = 0;
		}
		break;
	case 0x03:
		System16SoundLatch = data;
		ZetOpen(0);
		ZetNmi();
		ZetClose();
		break;
	case 0x04:
		if ((data & 7) != 7 && !g_m68k_held) {
			SekSetIRQLine(~data & 7, SEK_IRQSTATUS_AUTO);
			g_irqs++;
		}
		break;
	case 0x05:
		if (data == 0x01) {
			SekWriteWord(((UINT32)g_regs[0x0a] << 17) | ((UINT32)g_regs[0x0b] << 9) | ((UINT32)g_regs[0x0c] << 1),
			             (UINT16)((g_regs[0x00] << 8) | g_regs[0x01]));
			g_words++;
		} else if (data == 0x02) {
			UINT16 v = SekReadWord(((UINT32)g_regs[0x07] << 17) | ((UINT32)g_regs[0x08] << 9) |
			                       ((UINT32)g_regs[0x09] << 1));
			g_regs[0x00] = (UINT8)(v >> 8);
			g_regs[0x01] = (UINT8)v;
			g_words++;
		}
		break;
	default:
		break;
	}
}

static UINT8 mapper_read(UINT32 off)
{
	switch (off) {
	case 0x00:
	case 0x01:
		return g_regs[off];
	case 0x02:
		return ((g_regs[0x02] & 3) == 3) ? 0x00 : 0x0f;
	case 0x03:
		return g_from_sound;
	default:
		return 0xff;
	}
}

/* MOVX: the low 8 bits of the address select the register (MAME: global mask 0xff). The ports
   of the 8751 are not wired on the System 18 board (FBNeo reads 0). */
static UINT8 mcu_read(INT32 a)
{
	if (a >= MCS51_PORT_P0)
		return 0;
	if ((a & 0xff) < 0x20)
		return mapper_read((UINT32)a & 0x1f);
	return 0xff;
}

static void mcu_write(INT32 a, UINT8 d)
{
	if (a >= MCS51_PORT_P0)
		return;
	if ((a & 0xff) < 0x20)
		mapper_write((UINT32)a & 0x1f, d);
}

static void burst(INT32 line)
{
	mcs51_set_irq_line(line, MCS51_ACK);
	g_done += mcs51Run(MCU_BURST);
	mcs51_set_irq_line(line, MCS51_NONE);
}

/* the Z80's port C0h goes to the 8751; every other port to the driver's handler */
static void __fastcall z80_out(UINT16 a, UINT8 d)
{
	if ((a & 0xff) == 0xc0) {
		g_from_sound = d;
		g_msgs++;
		burst(MCS51_INT1_LINE);
		return;
	}
	if (g_z80_out)
		g_z80_out(a, d);
}

void zzs_mcu_reset(void)
{
	if (!g_present)
		return;
	memset(g_regs, 0, sizeof(g_regs));
	g_irqs = g_words = g_msgs = g_frames = g_cycles = 0;   /* counted from the last reset */
	g_from_sound = 0;
	g_m68k_held = 0;
	g_startup = 10;                    /* FBNeo: finer slices for the first frames (handshake) */
	g_carry = 0;
	mcs51_reset();
}

/* after the driver's init: the program is the PROM entry of the set (System16Prom, 4 KiB) */
int zzs_mcu_init(void)
{
	g_present = 0;
	g_irqs = g_words = g_msgs = 0;
	if (!System16Prom || System16PromSize < 0x1000)
		return 1;
	mcs51_init();
	mcs51_set_program_data(System16Prom);
	mcs51_set_write_handler(mcu_write);
	mcs51_set_read_handler(mcu_read);
	g_z80_out = ZetGetOutHandler();
	ZetSetOutHandler(z80_out);
	g_present = 1;
	zzs_mcu_reset();
	return 0;
}

void zzs_mcu_exit(void)
{
	if (!g_present)
		return;
	ZetSetOutHandler(g_z80_out);
	mcs51_exit();
	g_present = 0;
}

int zzs_mcu_present(void) { return g_present; }
int zzs_mcu_m68k_held(void) { return g_m68k_held; }

/* the frame: finer slices for the first frames after a reset, the 8751 run to its share of each
   slice, then the vertical blank on INT0 */
int zzs_mcu_take_startup(void)
{
	if (g_startup <= 0)
		return 0;
	g_startup--;
	return 1;
}

/* The bursts of the interrupts count in the 8751's time, as in FBNeo (nExtraCycles): what they
   run past the frame is taken off the next one, so that the 8751 runs its clock on average. */
void zzs_mcu_frame_begin(INT32 total)
{
	g_total = total;
	g_done = g_start = g_carry;
	mcs51NewFrame();
}

void zzs_mcu_run_to(INT32 target)
{
	if (target > g_done)
		g_done += mcs51Run(target - g_done);
}

void zzs_mcu_vblank(void)
{
	burst(MCS51_INT0_LINE);
	g_carry = g_done - g_total;
	if (g_carry < 0)
		g_carry = 0;
	if (g_carry > g_total)               /* a Z80 that talks more than the 8751 can run */
		g_carry = g_total;
	ZZC_SH(ZZC_SH_I8751_IRQ) = g_irqs;
	ZZC_SH(ZZC_SH_I8751_WORDS) = g_words;
	ZZC_SH(ZZC_SH_I8751_MSGS) = g_msgs;
	ZZC_SH(ZZC_SH_I8751_CYCLES) = (UINT32)(g_done - g_start);
	g_frames++;
	g_cycles += (UINT32)(g_done - g_start);
	ZZC_SH(ZZC_SH_I8751_FRAMES) = g_frames;
	ZZC_SH(ZZC_SH_I8751_TOTAL) = g_cycles;
}
