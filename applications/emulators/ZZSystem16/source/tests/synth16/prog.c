/*
 * prog.c - SYNTHETIC System 16B 68000 test program (tests only). Not Sega code.
 *
 * Writes a palette, a line of text tiles and the video enable bit, then loops on the vblank
 * interrupt: it copies the input ports and DIP switches into work RAM, and every 30 frames sends
 * a sound command through the mailbox of the MCU simulation of the "altbeast" driver (word at
 * 0xFFF0C4, high byte = command). tests/host/harness16.c checks the results at 0xFFC000.
 * ASCII only.
 */
#define W(a) (*(volatile unsigned short *)(a))
#define B(a) (*(volatile unsigned char *)(a))
#define RES(o) W(0xFFC000 + (o))

#define PALETTE 0x840000
#define TEXT    0x410000

static void wait_vbl(void)
{
    unsigned short v = RES(0x00);
    while (RES(0x00) == v) { }
}

int main(void)
{
    int i, n = 0, k = 0;

    /* palette: pen 0 of every group dark grey, text colour 3 pen 7 = pure red (5 bits = 0x0F << 1) */
    for (i = 0; i < 0x800; i++)
        W(PALETTE + 2 * i) = 0x0222;
    W(PALETTE + 2 * (3 * 8 + 7)) = 0x000F;
    W(PALETTE + 2 * (5 * 8 + 7)) = 0x0F00;           /* text colour 5 pen 7: blue */
    /* text: colour 3 tile 1 at column 30 row 10 (screen x 48, y 80), priority 1;
       colour 5 tile 2 at column 40 row 20 (x 128, y 160), priority 0 */
    W(TEXT + 2 * (10 * 64 + 30)) = 0x8000 | (3 << 9) | 1;
    W(TEXT + 2 * (20 * 64 + 40)) = (5 << 9) | 2;
    B(0xC40001) = 0x20;                               /* video enable */
    __asm__ volatile("move.w #0x2000,%sr");

    for (;;) {
        wait_vbl();
        n++;
        RES(0x02) = (unsigned short)n;
        RES(0x04) = B(0xC41003);                      /* P1, active low */
        RES(0x06) = B(0xC41001);                      /* system: coins, starts, service, test */
        RES(0x08) = B(0xC42001);                      /* DSW 1 */
        RES(0x0A) = B(0xC42003);                      /* DSW 2 */
        RES(0x0C) = W(0xFFF0C2);                      /* system inputs given by the MCU simulation */
        RES(0x0E) = B(0xC41007);                      /* P2 */
        if (++k == 30) {
            k = 0;
            W(0xFFF0C4) = 0x5A00;                     /* sound command 0x5A for the MCU simulation */
        }
    }
    return 0;
}
