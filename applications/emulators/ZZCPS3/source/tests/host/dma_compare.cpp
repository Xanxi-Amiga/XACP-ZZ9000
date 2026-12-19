/*
 * dma_compare.cpp - host program of tests/dma_compare.sh.
 *
 * arm/zz3_cps3run.cpp holds two versions of the character DMA of the CPS-3 board: the functions
 * the blob calls (cps3_do_char_dma, cps3_do_alt_char_dma) and FBNeo's, unchanged, under the names
 * cps3_do_char_dma_fbneo and cps3_do_alt_char_dma_fbneo. This program includes that file, so that
 * it can call the four of them, and runs each pair on the same stream, table, destination and
 * length, into two copies of the character RAM that start with the same contents. After each
 * transfer the two copies and the state the functions keep must be identical.
 *
 * The streams are random bytes of several mixes (plain pixels, runs, table codes); lengths and
 * destinations are drawn around the limits the new function treats apart (the last bytes of a
 * transfer, the end of the RAM), and every length up to 400 bytes is tried at every alignment.
 * One stream is made of table codes that give two runs of 61 to 64 bytes, the most a byte of
 * the stream can write: every length up to 700 bytes is tried on it too.
 * No ROM is needed. Not part of the blob. ASCII only.
 *
 *   dma_compare [random transfers] [seed]
 */
#include "zz3_cps3run.cpp"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define T_RAM_BYTES 0x800000u            /* the character RAM of the board */
#define T_ROM_BYTES 0x400000u            /* random "graphics ROM" the streams and tables are in */
#define T_ROM_PAD   0x1000000u           /* room after it: a stream is read until its length is reached */

#define T_LONG_TABLE  (T_ROM_BYTES - 0x20000u)     /* table: pairs of runs of 61 to 64 bytes, some pixels */
#define T_LONG_STREAM (T_ROM_BYTES - 0x10000u)     /* stream: mostly codes of that table */
#define T_LONG_BYTES  0x8000u

static UINT8 *t_rom;
static UINT32 *t_ram_new, *t_ram_ref;
static UINT32 t_seed = 0x2545F491u;
static unsigned long t_cases, t_bytes;

static UINT32 t_rnd(void)
{
	t_seed ^= t_seed << 13; t_seed ^= t_seed >> 17; t_seed ^= t_seed << 5;
	return t_seed;
}

/* the stream bytes: blocks of 4 KiB, each with its own share of pixels, runs and table codes */
static void t_fill_rom(void)
{
	UINT32 i, k;
	for (i = 0; i < T_ROM_BYTES + T_ROM_PAD; i += 0x1000) {
		UINT32 style = t_rnd() % 6u;
		for (k = 0; k < 0x1000; k++) {
			UINT32 r = t_rnd();
			UINT8 b;
			switch (style) {
			case 0:  b = (UINT8)r; break;                                        /* everything */
			case 1:  b = (UINT8)((r >> 8) % 10u ? (r & 0x3f) : r); break;        /* mostly pixels */
			case 2:  b = (UINT8)((r >> 8) % 3u ? (0x40 | (r & 0x3f)) : (r & 0x3f)); break;   /* mostly runs */
			case 3:  b = (UINT8)((r >> 8) % 4u ? (0x80 | (r & 0x7f)) : r); break;          /* mostly table codes */
			case 4:  b = (UINT8)((r >> 8) % 2u ? (r & 0x3f) : (0x40 | (r & 0x07))); break;  /* pixels and short runs */
			default: b = (UINT8)((r >> 8) % 5u ? (r & 0x7f) : r); break;                    /* no table, mostly */
			}
			t_rom[i + k] = b;
		}
	}
}

/* the longest writes a stream byte can cause: a table whose pairs are two runs of 61 to 64 bytes
   (one pair in eight has a pixel instead of a run), and a stream of its codes with a few pixels
   and short runs between them */
static void t_fill_long(void)
{
	UINT32 k;
	for (k = 0; k < 256u; k++) {
		const UINT32 r = t_rnd();
		UINT8 b = (UINT8)(0x40u | (60u + (r & 3u)));              /* a run of 61 to 64 */
		if (((r >> 4) & 15u) == 0u) b = (UINT8)((r >> 8) & 0x3f);        /* or a pixel */
		if (((r >> 16) & 31u) == 0u) b |= 0x80u;                         /* the table may hold bit 7 */
		t_rom[T_LONG_TABLE + k] = b;
	}
	for (k = 0; k < T_LONG_BYTES + 0x1000u; k++) {
		const UINT32 r = t_rnd();
		UINT8 b = (UINT8)(0x80u | (r & 0x7f));
		if (((r >> 8) & 7u) == 0u) b = (UINT8)((r >> 12) & 0x3f);
		else if (((r >> 8) & 7u) == 1u) b = (UINT8)(0x40u | ((r >> 12) & 3u));
		t_rom[T_LONG_STREAM + k] = b;
	}
}

static int t_fail(const char *what, int alt, UINT32 table, UINT32 src, UINT32 dst, UINT32 len, UINT32 at)
{
	printf("DMA COMPARE: DIFFERENT (%s) after transfer %lu: %s table %08x source %08x destination %08x length %08x, at %08x\n",
	       what, t_cases, alt ? "8-bit" : "normal", (unsigned)table, (unsigned)src, (unsigned)dst, (unsigned)len,
	       (unsigned)at);
	return 1;
}

static int t_same(UINT32 lo, UINT32 hi, UINT32 *at)
{
	const UINT8 *a = (const UINT8 *)t_ram_new, *b = (const UINT8 *)t_ram_ref;
	UINT32 i;
	if (hi > T_RAM_BYTES) hi = T_RAM_BYTES;
	if (lo >= hi) return 1;
	if (memcmp(a + lo, b + lo, hi - lo) == 0) return 1;
	for (i = lo; i < hi; i++) if (a[i] != b[i]) break;
	*at = i;
	return 0;
}

/* one transfer through both functions; 0 = identical */
static int t_one(int alt, UINT32 table, UINT32 src, UINT32 dst, UINT32 len)
{
	const INT32 lnb0 = (INT32)(t_rnd() & 0xff);
	const UINT16 lb0 = (UINT16)t_rnd(), lb20 = (UINT16)t_rnd();
	INT32 lnb_new;
	UINT16 lb_new, lb2_new;
	UINT32 at = 0, base = dst & 0x7fffff, span;

	chardma_table_address = table;

	RamCRam = t_ram_new;
	last_normal_byte = lnb0; lastb = lb0; lastb2 = lb20;
	if (alt) cps3_do_alt_char_dma(src, dst, len); else cps3_do_char_dma(src, dst, len);
	lnb_new = last_normal_byte; lb_new = lastb; lb2_new = lastb2;

	RamCRam = t_ram_ref;
	last_normal_byte = lnb0; lastb = lb0; lastb2 = lb20;
	if (alt) cps3_do_alt_char_dma_fbneo(src, dst, len); else cps3_do_char_dma_fbneo(src, dst, len);

	t_cases++;
	if (lnb_new != last_normal_byte || lb_new != lastb || lb2_new != lastb2)
		return t_fail("state", alt, table, src, dst, len, 0);
	/* around the transfer, and both ends of the RAM (a transfer can wrap or stop at the end) */
	span = ((INT32)len > 0 && len < T_RAM_BYTES) ? len : 0u;
	t_bytes += span;
	if (!t_same(base > 4096u ? base - 4096u : 0u, base + span + 8192u, &at) ||
	    !t_same(0u, 8192u, &at) || !t_same(T_RAM_BYTES - 8192u, T_RAM_BYTES, &at))
		return t_fail("character RAM", alt, table, src, dst, len, at);
	if ((t_cases & 0x3ffu) == 0u && !t_same(0u, T_RAM_BYTES, &at))
		return t_fail("character RAM, whole", alt, table, src, dst, len, at);
	return 0;
}

int main(int argc, char **argv)
{
	unsigned long n = argc > 1 ? strtoul(argv[1], NULL, 0) : 200000ul, i;
	UINT32 at = 0, k, a, len;

	if (argc > 2) t_seed = (UINT32)strtoul(argv[2], NULL, 0) | 1u;
	t_rom = (UINT8 *)malloc(T_ROM_BYTES + T_ROM_PAD);
	t_ram_new = (UINT32 *)malloc(T_RAM_BYTES);
	t_ram_ref = (UINT32 *)malloc(T_RAM_BYTES);
	if (!t_rom || !t_ram_new || !t_ram_ref) { printf("no memory\n"); return 2; }
	t_fill_rom();
	t_fill_long();
	for (k = 0; k < T_RAM_BYTES / 4u; k++) t_ram_new[k] = t_rnd();
	memcpy(t_ram_ref, t_ram_new, T_RAM_BYTES);
	RomUser = t_rom;

	/* every length up to 400 bytes at eight alignments, several streams: the limits of the fast part */
	for (k = 0; k < 24u; k++) {
		const UINT32 table = t_rnd() % (T_ROM_BYTES - 0x200u), src = t_rnd() % T_ROM_BYTES;
		const UINT32 where = (k % 3u == 0u) ? 0u : (t_rnd() % (T_RAM_BYTES - 0x10000u));
		for (len = 0; len <= 400u; len++)
			for (a = 0; a < 8u; a++)
				if (t_one(0, table, src, where + a, len)) return 1;
	}
	/* the longest runs: every length up to 700 bytes at four alignments */
	for (k = 0; k < 24u; k++) {
		const UINT32 src = T_LONG_STREAM + t_rnd() % T_LONG_BYTES;
		const UINT32 where = (k % 4u == 0u) ? (0x7fffffu - 2000u + (t_rnd() % 1900u)) : (t_rnd() % (T_RAM_BYTES - 0x10000u));
		for (len = 0; len <= 700u; len++)
			for (a = 0; a < 4u; a++)
				if (t_one(0, T_LONG_TABLE, src, where + a, len)) return 1;
	}
	/* the end of the RAM: destinations from 700 bytes before it to past it, lengths that reach it or not */
	for (k = 0; k < 8u; k++) {
		const UINT32 table = t_rnd() % (T_ROM_BYTES - 0x200u), src = t_rnd() % T_ROM_BYTES;
		UINT32 d;
		for (d = 0x7fffffu - 700u; d <= 0x7fffffu + 3u; d++) {
			if (t_one(0, table, src, d, 1u + t_rnd() % 16u)) return 1;
			if (t_one(0, table, src, d, 100u + t_rnd() % 100u)) return 1;
			if (t_one(0, table, src, d, 600u + t_rnd() % 4096u)) return 1;
		}
	}
	/* random transfers */
	for (i = 0; i < n; i++) {
		const UINT32 r = t_rnd();
		const int alt = (r % 5u) == 0u;
		const UINT32 table = t_rnd() % (T_ROM_BYTES - 0x200u);
		const UINT32 src = t_rnd() % T_ROM_BYTES;
		UINT32 dst, pick = (r >> 8) % 100u;
		if (pick < 60u)      len = t_rnd() % 2048u;
		else if (pick < 85u) len = 100u + t_rnd() % 80u;                 /* around the margin of the fast part */
		else if (pick < 97u) len = t_rnd() % 0x10000u;
		else if (pick < 99u) len = t_rnd() % 0x100000u;
		else                 len = alt ? (t_rnd() % 64u) : (0x80000000u | t_rnd());   /* a "negative" length */
		pick = (r >> 16) % 100u;
		if (pick < 70u)      dst = t_rnd() % T_RAM_BYTES;
		else if (pick < 85u) dst = 0x7fffffu - (t_rnd() % 3000u);        /* just before the end */
		else if (pick < 95u) dst = t_rnd() % 600u;
		else if (pick < 98u) dst = 0x7fffffu - (t_rnd() % 300000u);
		else                 dst = alt ? (t_rnd() % T_RAM_BYTES) : t_rnd();     /* anywhere, past the RAM too */
		if (t_one(alt, table, src, dst, len)) return 1;
	}
	if (!t_same(0u, T_RAM_BYTES, &at)) return t_fail("character RAM, at the end", 0, 0, 0, 0, 0, at);
	printf("DMA COMPARE: IDENTICAL (%lu transfers, %lu MiB: character RAM and state after each one)\n",
	       t_cases, t_bytes >> 20);
	return 0;
}
