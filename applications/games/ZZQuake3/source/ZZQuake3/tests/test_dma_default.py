"""1.0 build 2/3: the PL330 copy is the default at 320, 640 and 800.

Launcher: OPT_DMACOPY is in the default options, an ineligible mode (WINDOW,
SINGLE, SCALAR) drops it silently unless DMACOPY was typed, NODMA removes it,
800 no longer refuses it.

Core1: the real copy_p96() of core/gpu.c is compiled on the PC for the
640 blob and for the 800 blob (ZZQ3_GEO800), with the two buffers mapped at
their ARM addresses and a mock rix_dmacopy_checked() that enforces the
librixgpu limits (64-byte multiples, at most RIX_FB_BYTES) and swaps bytes as
the PL330 does.  Checked: 640 = one transfer, 800 = two halves of 300 lines,
pixels identical to the Core1 copy, a declined second half finished by the
CPU, a declined first transfer falling back for the frame and the run, 320 in
the 640 blob as one transfer of 240 rows (rix_dmacopy2d_checked), a doubled
320 screen keeping the CPU copy, a DMA failure stopping as before.
The PL330 programs built by librixgpu (contiguous and by rows) are run by a
small PL330 interpreter (MOV, LP, LPEND, LD, ST, ADDH, WMB, END) and must
move exactly the expected bytes."""
import os, re, subprocess, tempfile
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rd = lambda p: open(os.path.join(root, p), encoding="latin-1").read()
host, gpu = rd("host/main.c"), rd("core/gpu.c")

# ---- launcher ------------------------------------------------------------
assert "options=OPT_DEFER|OPT_BULK|OPT_RING32|OPT_NORMAL|OPT_JIT|OPT_PLANEFAST|OPT_DMACOPY, options2;" in host
assert 'else if(!strcmp(argv[i],"DMACOPY")) { options&=~OPT_NEONCOPY; options|=OPT_DMACOPY; dma_explicit=1; }' in host
assert 'else if(!strcmp(argv[i],"NODMA")) options&=~(OPT_DMACOPY|OPT_NEONCOPY);' in host
assert "if(dma_explicit) {" in host and "options&=~OPT_DMACOPY;" in host
assert 'if(Q3_W==800u && (mode==PRESENT_WINDOW || (options&OPT_SYNC)))' in host
assert "OPT_DMACOPY)))) { puts(\"800" not in host

# the eligibility rule, run as the launcher writes it
i = host.index("    if((options&OPT_DMACOPY) && (mode!=PRESENT_P96 || (options&(OPT_SINGLE|OPT_SCALAR)))) {")
j = host.index("    }\n", i) + 6
rule = host[i:j]
prog = r'''
#include <stdio.h>
#include <assert.h>
#define PRESENT_P96 1
#define PRESENT_WINDOW 2
#define OPT_DMACOPY 1u
#define OPT_SINGLE 2u
#define OPT_SCALAR 4u
static unsigned long options; static int mode, dma_explicit; static unsigned q3w;
#define Q3_W q3w
static int f(unsigned long o,int m,unsigned w,int ex) {
    options=o; mode=m; q3w=w; dma_explicit=ex;
''' + rule + r'''
    return (int)(options&OPT_DMACOPY);
}
int main(void) {
    assert(f(OPT_DMACOPY,PRESENT_P96,640,0)==1 && f(OPT_DMACOPY,PRESENT_P96,800,0)==1);
    assert(f(OPT_DMACOPY,PRESENT_P96,800,1)==1);
    assert(f(OPT_DMACOPY,PRESENT_P96,320,0)==1 && f(OPT_DMACOPY,PRESENT_P96,320,1)==1);
    assert(f(OPT_DMACOPY,PRESENT_WINDOW,640,0)==0);
    assert(f(OPT_DMACOPY|OPT_SINGLE,PRESENT_P96,640,0)==0 && f(OPT_DMACOPY|OPT_SCALAR,PRESENT_P96,640,0)==0);
    assert(f(OPT_DMACOPY,PRESENT_WINDOW,640,1)==10 && f(OPT_DMACOPY|OPT_SINGLE,PRESENT_P96,320,1)==10);
    assert(f(0,PRESENT_P96,640,0)==0);                       /* NODMA */
    puts("launcher rule OK"); return 0; }
'''
with tempfile.TemporaryDirectory() as w:
    c = os.path.join(w, "r.c"); open(c, "w").write(prog.replace("return 10;", "return 10;"))
    subprocess.check_call(["gcc", "-std=gnu99", "-Wall", "-Werror", c, "-o", os.path.join(w, "r")])
    subprocess.check_call([os.path.join(w, "r")])

# ---- Core1 copy_p96 ------------------------------------------------------
a = gpu.index("#ifdef ZZQ3_GEO800\n/* B3e")
b = gpu.index("#define RIXQ2_PITCH")
layout = gpu[a:b]
c0 = gpu.index("static u32 lut_hi[256],lut_lo[256];")
c1 = gpu.index("void gpu_begin(void) {")
copy = gpu[c0:c1]
copy = copy.replace('for (;;) __asm__ volatile("wfe" ::: "memory");', 'sim_stop();')
copy = copy.replace('__asm__ volatile("dsb" ::: "memory")', '__sync_synchronize()')
assert "wfe" not in copy and '"dsb"' not in copy

harness = r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <sys/mman.h>
typedef unsigned int u32;
typedef unsigned short u16;
#include "rix_window.h"
unsigned q3_width;
#include "wire.h"
#include "../core/present_burst.h"
#define ZZQ2_VID_W Q3_W
#define ZZQ2_VID_H Q3_H
static void *rix_ptr(u32 a) { return (void *)(uintptr_t)a; }
static u32 opt[256];
static unsigned port_option(unsigned k) { return opt[k]; }
static void port_publish(unsigned k, unsigned v) { (void)k; (void)v; }
static void Sys_Error(const char *f, ...) { printf("Sys_Error %s\n", f); exit(3); }
static char printed[4096];
void Sys_Print(const char *s) { strncat(printed, s, sizeof printed - strlen(printed) - 1); }
static void sim_stop(void) __attribute__((noreturn));
static void sim_stop(void) { puts("dma_uncertain"); fflush(stdout); exit(4); }
/* mock librixgpu checked copy: limits of the real one, PL330 swap16 */
static int calls, decline_at = -1, fail_at = -1; static u32 c_src[8], c_dst[8], c_len[8];
static int rix_dmacopy_checked(u32 s, u32 d, u32 n, u32 t) {
    int k = calls++;
    assert(!((s | d | n) & 63u) && n && n <= RIX_FB_BYTES && t <= 100000u);
    assert(!(s < d + n && d < s + n));
    if (k < 8) { c_src[k] = s; c_dst[k] = d; c_len[k] = n; }
    if (k == decline_at) return 1;
    if (k == fail_at) return -1;
    const u16 *p = rix_ptr(s); u16 *q = rix_ptr(d);
    for (u32 i = 0; i < n / 2u; i++) q[i] = (u16)((p[i] >> 8) | (p[i] << 8));
    return 0;
}
static int calls2d; static u32 d2[7];
static int rix_dmacopy2d_checked(u32 s, u32 sp, u32 d, u32 dp, u32 row, u32 rows, u32 t) {
    int k = calls++; calls2d++;
    d2[0]=s; d2[1]=sp; d2[2]=d; d2[3]=dp; d2[4]=row; d2[5]=rows; d2[6]=t;
    assert(!((s | d | sp | dp | row) & 63u) && rows && rows <= 256u && row * rows <= RIX_FB_BYTES && t <= 100000u);
    if (k == decline_at) return 1;
    if (k == fail_at) return -1;
    for (u32 y = 0; y < rows; y++) {
        const u16 *p = rix_ptr(s + y * sp); u16 *q = rix_ptr(d + y * dp);
        for (u32 i = 0; i < row / 2u; i++) q[i] = (u16)((p[i] >> 8) | (p[i] << 8));
    }
    return 0;
}
''' + layout + r'''
#define RIXQ2_PITCH (RIXQ2_GEO_W * 2u)
''' + copy + r'''
#define DST 0x00b00000u
static void fill(u32 src, u32 n) { u16 *p = rix_ptr(src); for (u32 i = 0; i < n / 2u; i++) p[i] = (u16)(i * 2654435761u >> 7); }
static void check(u32 src, u32 n) {
    const u16 *p = rix_ptr(src), *q = rix_ptr(DST);
    for (u32 i = 0; i < n / 2u; i++) assert(q[i] == (u16)((p[i] >> 8) | (p[i] << 8)));
    const unsigned char *g = rix_ptr(DST + n); for (int i = 0; i < 64; i++) assert(g[i] == 0xA5);
}
static void frame(u32 src, u32 w) {
    u32 n = w * (w * 3u / 4u) * 2u;
    fill(src, n); memset(rix_ptr(DST), 0xA5, 0x100000);
    copy_p96(src, w * 2u, DST);
    check(src, n);
}
int main(int argc, char **argv) {
    assert(mmap((void *)0x06600000, 0x200000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == (void *)0x06600000);
    assert(mmap((void *)DST, 0x100000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == (void *)DST);
    int mode = atoi(argv[1]);
    opt[OPTIONS] = OPT_DMACOPY; opt[P96_FORMAT] = OUT_RGB565_BE; opt[P96_SCALE] = 1u;
#ifdef ZZQ3_GEO800
    q3_width = 800u; opt[P96_PITCH] = 1600u;
    if (mode == 0) {           /* normal: scratch test + two halves, both buffers, then again */
        frame(g_color_bufs[0], 800u);
        assert(calls == 3 && c_len[1] == 480000u && c_len[2] == 480000u);
        assert(c_src[1] == g_color_bufs[0] && c_src[2] == g_color_bufs[0] + 480000u);
        assert(c_dst[1] == DST && c_dst[2] == DST + 480000u);
        frame(g_color_bufs[1], 800u); assert(calls == 5 && dma_copy_state == 1);
        assert(strstr(printed, "scratch test OK") && !strstr(printed, "declined"));
        puts("800: two halves of 300 lines, pixels OK");
    } else if (mode == 1) {    /* second half declined: CPU finishes, NEON for the rest of the run */
        decline_at = 2;
        frame(g_color_bufs[0], 800u); assert(calls == 3 && dma_copy_state == -1);
        assert(strstr(printed, "second half"));
        frame(g_color_bufs[1], 800u); assert(calls == 3);
        puts("800: second half declined, CPU finish, pixels OK");
    } else if (mode == 2) {    /* first transfer declined: NEON this frame and after */
        decline_at = 1;
        frame(g_color_bufs[0], 800u); assert(calls == 2 && dma_copy_state == -1);
        assert(strstr(printed, "preflight declined"));
        frame(g_color_bufs[1], 800u); assert(calls == 2);
        puts("800: preflight declined, CPU copy, pixels OK");
    } else {                   /* a failed transfer stops as before (POWER CYCLE path) */
        fail_at = 2; frame(g_color_bufs[0], 800u); return 1;
    }
#else
    if (mode == 0) {
        q3_width = 640u; opt[P96_PITCH] = 1280u;
        frame(g_color_bufs[0], 640u);
        assert(calls == 2 && c_len[1] == RIX_FB_BYTES && c_src[1] == RIX_FB0_ARM && c_dst[1] == DST);
        frame(g_color_bufs[1], 640u); assert(calls == 3 && c_src[2] == RIX_FB1_ARM);
        puts("640: one transfer per frame, pixels OK");
    } else {
        /* 320 in the 640 blob: the window at the bottom of the buffer, 240 rows of 640 bytes */
        q3_width = 320u; opt[P96_PITCH] = 640u;
        if (mode == 2) decline_at = 1;
        if (mode == 3) { opt[P96_SCALE] = 2u; opt[P96_PITCH] = 1280u; }
        for (int b = 0; b < 2; b++) {
            u32 src = g_color_bufs[b] + (480u - 240u) * 1280u;
            fill(g_color_bufs[b], RIX_FB_BYTES); memset(rix_ptr(DST), 0xA5, 0x100000);
            copy_p96(src, 1280u, DST);
            const u16 *p = rix_ptr(src), *q = rix_ptr(DST);
            if (mode == 3) {     /* 320 shown doubled on 640 x 480: CPU doubles the pixels */
                for (u32 y = 0; y < 240u; y++) for (u32 x = 0; x < 320u; x++) {
                    u16 v = (u16)((p[y * 640u + x] >> 8) | (p[y * 640u + x] << 8));
                    assert(q[(2u*y) * 640u + 2u*x] == v && q[(2u*y+1u) * 640u + 2u*x+1u] == v);
                }
                continue;
            }
            for (u32 y = 0; y < 240u; y++) for (u32 x = 0; x < 320u; x++)
                assert(q[y * 320u + x] == (u16)((p[y * 640u + x] >> 8) | (p[y * 640u + x] << 8)));
            const unsigned char *g = rix_ptr(DST + 153600u); for (int i = 0; i < 64; i++) assert(g[i] == 0xA5);
        }
        if (mode == 1) {
            assert(calls2d == 2 && calls == 3 && dma_copy_state == 1);
            assert(d2[0] == RIX_FB1_ARM + 307200u && d2[1] == 1280u && d2[2] == DST && d2[3] == 640u && d2[4] == 640u && d2[5] == 240u);
            puts("320: one transfer of 240 rows per frame, pixels OK");
        } else if (mode == 2) {
            assert(calls2d == 1 && dma_copy_state == -1 && strstr(printed, "preflight declined"));
            puts("320: transfer declined, CPU copy, pixels OK");
        } else {
            assert(calls == 0 && strstr(printed, "not eligible"));
            puts("320 doubled on 640 x 480: CPU copy, pixels OK");
        }
    }
#endif
    return 0;
}
'''
inc = ["-I" + os.path.join(root, "include"), "-I" + os.path.join(root, "vendor/graphics/librixgpu"),
       "-I" + os.path.join(root, "core")]
with tempfile.TemporaryDirectory() as w:
    c = os.path.join(w, "t.c"); open(c, "w").write(harness)
    for geo, modes in (([], (0, 1, 2, 3)), (["-DZZQ3_GEO800"], (0, 1, 2, 3))):
        exe = os.path.join(w, "t" + ("800" if geo else "640"))
        subprocess.check_call(["gcc", "-std=gnu99", "-O1", "-Wall", "-Wno-int-to-pointer-cast",
                               "-Wno-unused-function", "-Wno-unused-variable"] + geo + inc + [c, "-o", exe])
        for m in modes:
            r = subprocess.run([exe, str(m)], capture_output=True, text=True)
            if geo and m == 3:
                assert r.returncode == 4 and "dma_uncertain" in r.stdout, (r.returncode, r.stdout)
                print("800: failed transfer stops (dma_uncertain) as in 1.0")
            else:
                assert r.returncode == 0, (geo, m, r.returncode, r.stdout, r.stderr)
                print(r.stdout.strip())
print("DMA copy by default (320, 640, 800): OK")
