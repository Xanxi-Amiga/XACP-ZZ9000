"""1.0 build 3: the PL330 programs that librixgpu writes for the presentation
copy are run by a small PL330 interpreter (DMAMOV, DMALP, DMALPEND, DMALD,
DMAST, DMAADDH, DMAWMB, DMAEND; CCR burst size, burst length, address
increment and 16-bit endian swap decoded as in the PL330 TRM).

The real dma_build_sd() (640 x 480 in one transfer, 800 x 600 halves) and
the new dma_build_2d() (320 x 240 window, 240 rows of 640 bytes, source pitch
1280) must move exactly the expected bytes, swapped, and nothing else; the
2D program must fit the 64 bytes of dma_prog; bad parameters are refused."""
import os, subprocess, tempfile
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
lib = os.path.join(root, "vendor/graphics/librixgpu")
s = open(os.path.join(lib, "rixgpu.c"), encoding="latin-1").read()

def cut(start, end):
    a = s.index(start); b = s.index(end, a); return s[a:b]

parts = [cut("static u32 dma_emit32(", "static int dma_build_sd("),
         cut("static int dma_build_sd(", "static int dma_build(u32 addr"),
         cut("static int dma_build_2d(", "int rix_dmacopy2d_checked(")]
ccr = cut("#define PL330_CCR_SWAP16_B8", "\n")

src = r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
typedef unsigned int u32;
typedef unsigned char u8;
#define RIX_HOST_SIM
#include "rix_hw.h"
#include "rixgpu.h"
static u8 prog[64 + 16];
static struct { u32 dma_prog; } g_cfg;
void *sim_ptr(u32 a) { (void)a; return prog; }
void sim_barrier(void) {}
u32 sim_mmio_rd(u32 a) { (void)a; return 0; }
void sim_mmio_wr(u32 a, u32 v) { (void)a; (void)v; }
void sim_wfi(void) {}
#define DMA_PROG_ARM  (g_cfg.dma_prog)
#define DMA_PROG_MAX  64u
''' + ccr + "\n" + "\n".join(parts) + r'''
/* ---- PL330 channel thread interpreter --------------------------------- */
#define MEM (4u << 20)
static u8 mem[MEM];
static int run(int *prog_len) {
    u32 pc = 0, sar = 0, dar = 0, ccr = 0, lc[2] = {0, 0}, steps = 0;
    u8 fifo[256]; u32 fill = 0;
    for (;;) {
        u8 op = prog[pc];
        assert(++steps < 10000000u && pc < 64u);
        if (op == 0xBC) {                               /* DMAMOV rd, imm32 */
            u32 v = prog[pc+2] | prog[pc+3] << 8 | prog[pc+4] << 16 | (u32)prog[pc+5] << 24;
            if (prog[pc+1] == 0) sar = v; else if (prog[pc+1] == 1) ccr = v; else if (prog[pc+1] == 2) dar = v; else return 1;
            pc += 6;
        } else if ((op & 0xFD) == 0x20) {               /* DMALP lc, iter-1 */
            lc[(op >> 1) & 1] = prog[pc+1]; pc += 2;
        } else if ((op & 0xE8) == 0x28) {               /* DMALPEND: 001 nf 1 lc bs x */
            u32 l = (op >> 2) & 1, jump = prog[pc+1];
            if (!(op & 0x10)) return 2;                 /* forever loops never used */
            if (lc[l]) { lc[l]--; pc -= jump; } else pc += 2;
        } else if (op == 0x04 || op == 0x08) {          /* DMALD / DMAST, unconditional */
            u32 ss = 1u << ((ccr >> 1) & 7), sb = ((ccr >> 4) & 15) + 1;
            u32 ds = 1u << ((ccr >> 15) & 7), db = ((ccr >> 18) & 15) + 1;
            u32 es = (ccr >> 28) & 7;
            if (op == 0x04) {
                u32 n = ss * sb; assert(fill + n <= sizeof fifo && sar + n <= MEM);
                memcpy(fifo + fill, mem + sar, n); fill += n;
                if (ccr & 1u) sar += n;
            } else {
                u32 n = ds * db; assert(n <= fill && dar + n <= MEM);
                if (es == 1) for (u32 i = 0; i + 1 < n; i += 2) { u8 t = fifo[i]; fifo[i] = fifo[i+1]; fifo[i+1] = t; }
                else assert(es == 0);
                memcpy(mem + dar, fifo, n); memmove(fifo, fifo + n, fill - n); fill -= n;
                if (ccr & (1u << 14)) dar += n;
            }
            pc += 1;
        } else if (op == 0x54 || op == 0x56) {          /* DMAADDH SAR/DAR, imm16 */
            u32 v = prog[pc+1] | prog[pc+2] << 8;
            if (op == 0x54) sar += v; else dar += v;
            pc += 3;
        } else if (op == 0x13) pc += 1;                 /* DMAWMB */
        else if (op == 0x00) { *prog_len = (int)pc + 1; return fill ? 3 : 0; }   /* DMAEND */
        else return 4;
    }
}
static u32 pat(u32 a) { return (a * 2654435761u) >> 13; }
static void setmem(void) { for (u32 i = 0; i < MEM; i++) mem[i] = (u8)pat(i); }
/* expect: rows of row bytes from s (pitch sp) to d (pitch dp), swapped; every other byte unchanged */
static void check(u32 s, u32 sp, u32 d, u32 dp, u32 row, u32 rows) {
    for (u32 i = 0; i < MEM; i++) {
        u8 want = (u8)pat(i);
        if (i >= d && i < d + (rows - 1) * dp + row) {
            u32 y = (i - d) / dp, x = (i - d) % dp;
            if (x < row) { u32 a = s + y * sp + (x ^ 1u); want = (u8)pat(a); }
        }
        if (mem[i] != want) { printf("byte %08x: %02x want %02x\n", i, mem[i], want); exit(5); }
    }
}
int main(void) {
    int len;
    /* 640 x 480 contiguous, the build 1 program */
    setmem(); assert(dma_build_sd(0x00000000u, 0x00200000u, 614400u, PL330_CCR_SWAP16_B8, 64u) == 0);
    assert(run(&len) == 0); check(0, 1280, 0x00200000u, 1280, 1280, 480); printf("640x480: %d program bytes OK\n", len);
    /* 800 x 600: two halves of 480000 bytes */
    setmem();
    assert(dma_build_sd(0x00000000u, 0x00200000u, 480000u, PL330_CCR_SWAP16_B8, 64u) == 0); assert(run(&len) == 0);
    assert(dma_build_sd(480000u, 0x00200000u + 480000u, 480000u, PL330_CCR_SWAP16_B8, 64u) == 0); assert(run(&len) == 0);
    check(0, 1600, 0x00200000u, 1600, 1600, 600); puts("800x600 in two halves OK");
    /* 320 x 240 window: rows 240..479 of a 640 x 481 buffer to a 320 x 240 screen */
    setmem(); assert(dma_build_2d(307200u, 1280u, 0x00200000u, 640u, 640u, 240u) == 0);
    assert(run(&len) == 0 && len <= 64); check(307200u, 1280u, 0x00200000u, 640u, 640u, 240u);
    printf("320x240 window, 240 rows: %d program bytes OK\n", len);
    /* both pitches wider than the row, and the largest row loop */
    setmem(); assert(dma_build_2d(64u, 16512u, 0x00200040u, 16448u, 256u * 64u, 3u) == 0);
    assert(run(&len) == 0); check(64u, 16512u, 0x00200040u, 16448u, 16384u, 3u);
    assert(dma_build_2d(0, 1280u, 0x00200000u, 640u, 1344u, 2u) != 0);   /* pitch smaller than the row */
    /* refused */
    assert(dma_build_2d(0, 1280u, 0x00200000u, 640u, 640u, 257u) != 0);
    assert(dma_build_2d(0, 1280u, 0x00200000u, 640u, 257u * 64u, 2u) != 0);
    assert(dma_build_2d(0, 0x20000u, 0x00200000u, 640u, 640u, 2u) != 0);
    assert(dma_build_2d(0, 1280u, 0x00200000u, 640u, 600u, 2u) != 0);
    puts("2D program limits OK");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as w:
    c = os.path.join(w, "p.c"); open(c, "w").write(src)
    exe = os.path.join(w, "p")
    subprocess.check_call(["gcc", "-std=gnu99", "-O1", "-Wall", "-Wno-unused-function", "-I" + lib, c, "-o", exe])
    subprocess.check_call([exe])
print("PL330 programs (contiguous and by rows): OK")
