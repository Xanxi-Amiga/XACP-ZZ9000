/*
 * prog16a.c - SYNTHETIC System 16A 68000 test program (tests only). Not Sega code.
 *
 * Programs the 8255 of the board (mode 0, three outputs), writes a palette and two text tiles,
 * sets the video enable bit through port B, then loops on the vblank interrupt: it copies the
 * input ports and DIP switches into work RAM, and every 30 frames sends a sound command through
 * port A, pulsing bit 7 of port C low (the NMI of the Z80). tests/host/harness16.c checks the
 * results at 0xFFC000.
 * ASCII only.
 */
#define W(a) (*(volatile unsigned short *)(a))
#define B(a) (*(volatile unsigned char *)(a))
#define RES(o) W(0xFFC000 + (o))

#define PALETTE  0x840000
#define TEXT     0x410000
#define PPI_A    0xC40001
#define PPI_B    0xC40003
#define PPI_C    0xC40005
#define PPI_CTRL 0xC40007

static void wait_vbl(void)
{
    unsigned short v = RES(0x00);
    while (RES(0x00) == v) { }
}

int main(void)
{
    int i, n = 0, k = 0;

    for (i = 0; i < 0x800; i++)
        W(PALETTE + 2 * i) = 0x0222;
    W(PALETTE + 2 * (3 * 8 + 7)) = 0x000F;           /* text colour 3 pen 7: red */
    W(PALETTE + 2 * (5 * 8 + 7)) = 0x0F00;           /* text colour 5 pen 7: blue */
    /* 16A text words: priority bit 11, colour bits 8-10, tile bits 0-7 */
    W(TEXT + 2 * (10 * 64 + 30)) = 0x0800 | (3 << 8) | 1;
    W(TEXT + 2 * (20 * 64 + 40)) = (5 << 8) | 2;
    B(PPI_CTRL) = 0x80;                               /* mode 0, ports A, B and C as outputs */
    B(PPI_C) = 0x86;                                  /* no NMI; row and column scroll off */
    B(PPI_B) = 0x10;                                  /* video enable */
    __asm__ volatile("move.w #0x2000,%sr");

    for (;;) {
        wait_vbl();
        n++;
        RES(0x02) = (unsigned short)n;
        RES(0x04) = B(0xC41003);                      /* P1, active low */
        RES(0x06) = B(0xC41001);                      /* system */
        RES(0x08) = B(0xC42001);                      /* DSW 1 */
        RES(0x0A) = B(0xC42003);                      /* DSW 2 */
        RES(0x0E) = B(0xC41007);                      /* P2 */
        if (++k == 30) {
            k = 0;
            B(PPI_A) = 0x5A;                          /* sound command */
            B(PPI_C) = 0x06;                          /* bit 7 low: NMI */
            B(PPI_C) = 0x86;
        }
    }
    return 0;
}
