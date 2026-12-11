/*
 * prog.c - SYNTHETIC CPS-2 test program (tests only, no Capcom code, ASCII only).
 *
 * Built by tests/run_host_test.sh, encrypted by tests/make_synth_cps2.py with a test key, run by
 * the ZZCPS-2 blob in tests/host/harness2.c. It exercises what is new on the CPS-2 board and
 * leaves its results in work RAM at 0xFF8000 (RES) for the harness:
 *   RES+0x00  word read PC-relatively (decrypted like the opcodes)           expect 0x1357
 *   RES+0x02  sum of a switch() through a PC-relative jump table             expect 0x00D2
 *   RES+0x04  word of a constant table read with an absolute address (clear) expect 0x2468
 *   RES+0x06  word at 0x000400 read as DATA (the raw, encrypted ROM word)
 *   RES+0x08  EEPROM cell 5 written then read back (93C46, 64 x 16)         expect 0xBEEF
 *   RES+0x0A  EEPROM cell 6, never written                                    expect 0xFFFF
 *   RES+0x0C  frames seen (vblank interrupts)
 *   RES+0x0E  raster interrupts seen
 *   RES+0x10  IN0 (0x804000)  RES+0x12  IN1 (0x804010)  RES+0x14  IN2 (0x804020)
 * Video: palette at 0x920000, scroll 1 at 0x908000 (alternate columns of tiles 0x40 / 0x41),
 * two sprites of tile 0x10 (one above scroll 1, one below it), a raster interrupt at line 100
 * that moves scroll 1 by 8 pixels for the lower slice. Sound: command 0x42 to the QSound Z80.
 * A third sprite is added to the list being SHOWN through the write-only window at
 * 0x700000 (word and byte writes), after the bank swap.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
#define W(a) (*(volatile u16 *)(a))
#define B(a) (*(volatile u8 *)(a))

volatile u16 vbl, rast;
const u16 plain_table[2] = { 0x2468, 0x1111 };       /* .rodata, at 0x200000, in clear */

#define CPSA  0x804100ul
#define OBJ   0x708000ul
#define OBJWIN 0x700000ul     /* write-only window onto the object bank being displayed */
#define SCR1  0x908000ul
#define PAL   0x920000ul
#define RES   0xFF8000ul
#define EEP   0x804040ul
#define EE_DI  0x10
#define EE_CLK 0x20
#define EE_CS  0x40

static u16 pcrel(void)
{
    u16 r;
    __asm__ volatile("move.w 1f(%%pc),%0\n\tbra.s 2f\n1:\t.word 0x1357\n2:" : "=d"(r));
    return r;
}

static u16 __attribute__((noinline)) sw(u16 i)
{
    switch (i) {
    case 0: return 3;  case 1: return 7;  case 2: return 11; case 3: return 19;
    case 4: return 29; case 5: return 37; case 6: return 47; case 7: return 59;
    default: return 0;
    }
}

static void ee_clock(u8 bit)
{
    u8 d = EE_CS | (bit ? EE_DI : 0);
    B(EEP) = d;
    B(EEP) = d | EE_CLK;
}

static void ee_send(u16 v, int n)
{
    int i;
    for (i = n - 1; i >= 0; i--) ee_clock((u8)((v >> i) & 1));
}

static void ee_deselect(void) { B(EEP) = 0; }

static void ee_write(u16 addr, u16 v)
{
    ee_send(0x5, 4);            /* "0101" */
    ee_send(addr, 6);
    ee_send(v, 16);
    ee_deselect();
}

static u16 ee_read(u16 addr)
{
    u16 v = 0;
    int i;
    ee_send(0x6, 4);            /* "0110" */
    ee_send(addr, 6);
    for (i = 0; i < 16; i++) {
        B(EEP) = EE_CS;
        B(EEP) = EE_CS | EE_CLK;
        v = (u16)((v << 1) | (B(0x804021ul) & 1));
    }
    ee_deselect();
    return v;
}

static void wait_vbl(void) { u16 v = vbl; while (vbl == v) { } }

static void put_sprite(u16 n, u16 x, u16 y, u16 level, u16 code, u16 attr)
{
    volatile u16 *p = (volatile u16 *)(OBJ + ((u32)n << 3));
    p[0] = (u16)((level << 13) | x); p[1] = y; p[2] = code; p[3] = attr;
}

void main(void)
{
    volatile u16 *q;
    u16 p, g, c, fx, fy, f, s;

    W(RES + 0x00) = pcrel();
    for (s = 0, f = 0; f < 8; f++) s = (u16)(s + sw(f));
    W(RES + 0x02) = s;
    W(RES + 0x04) = plain_table[0];
    W(RES + 0x06) = W(0x000400ul);
    ee_write(5, 0xBEEF);
    W(RES + 0x08) = ee_read(5);
    W(RES + 0x0A) = ee_read(6);

    q = (volatile u16 *)PAL;                         /* colour = f(page, group, pen) */
    for (p = 0; p < 6; p++)
        for (g = 0; g < 32; g++)
            for (c = 0; c < 16; c++)
                *q++ = 0xF000 | ((u16)(p + p + 3) << 8) | (c << 4) | (g & 15);
    for (fy = 0; fy < 64; fy++)
        for (fx = 0; fx < 64; fx++) {
            q = (volatile u16 *)(SCR1 + ((((u32)(fy & 0x20) << 8) | ((u32)(fx & 0x3F) << 7) | ((u32)(fy & 0x1F) << 2)) & 0x3FFF));
            q[0] = (fx & 1) ? 0x0041 : 0x0040;
            q[1] = 0;
        }

    W(CPSA + 0x02) = (u16)(SCR1 >> 8);               /* scroll 1 base */
    W(CPSA + 0x0C) = 0xFFC0;                         /* scroll 1 X: -0x40 -> 0 on screen */
    W(CPSA + 0x0E) = 0xFFF0;                         /* scroll 1 Y: -0x10 -> 0 */
    W(CPSA + 0x66) = (0u << 12) | (1u << 10) | (2u << 8) | (3u << 6) | 0x02;   /* layers, scroll 1 on */
    W(CPSA + 0x70) = 0x003F;                         /* palette control: six pages */
    W(0x400004ul) = 0;                               /* layer / sprite priorities */
    W(CPSA + 0x0A) = (u16)(PAL >> 8);                /* palette base: latches the palette */

    put_sprite(0, 100, 100, 7, 0x0010, 0x0001);      /* above scroll 1, palette 1 */
    put_sprite(1, 200, 100, 0, 0x0010, 0x0002);      /* below scroll 1: hidden */
    W(OBJ + 16 + 2) = 0x8000;                        /* end of list */
    W(0x8040E0ul) = 1;                               /* bank swap: the list just written is shown */
    q = (volatile u16 *)(OBJWIN + 16);               /* entry 2 of the list being shown */
    q[0] = (u16)((7u << 13) | 300); q[1] = 50; q[2] = 0x0010;     /* above scroll 1 */
    B(OBJWIN + 16 + 6) = 0x00; B(OBJWIN + 16 + 7) = 0x03;        /* attribute by bytes: palette 3 */
    W(OBJWIN + 24 + 2) = 0x8000;                     /* the end of the list moves to entry 3 */

    W(CPSA + 0x50) = 0x8000 | 100;                   /* raster counter 1: irq 4 at line 100 */

    __asm__ volatile("move.w #0x2000,%sr");          /* interrupts on */
    for (f = 0;; f++) {
        wait_vbl();
        W(CPSA + 0x0A) = (u16)(PAL >> 8);
        if (f == 10) B(0x618001ul) = 0x42;           /* sound command to the QSound Z80 */
        W(RES + 0x0C) = vbl;
        W(RES + 0x0E) = rast;
        W(RES + 0x10) = W(0x804000ul);
        W(RES + 0x12) = W(0x804010ul);
        W(RES + 0x14) = W(0x804020ul);
    }
}
