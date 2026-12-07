"""B3f: 800 x 600 - the launcher loads zzq3_800.bin for 800 (full screen
only, no capture), Core1 asks the engine for r_mode 4, the 800 blob draws in
800 x 601 GPU buffers that stay below the firmware staging, its row buffer
holds 400 words, and build.py makes and ships both blobs. The grant check of
include/wire.h is run for 800 x 600 RGB565."""
import os, re, subprocess, tempfile
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rd = lambda p: open(os.path.join(root, p), encoding="latin-1").read()
host, system, gpu, burst, build, wire = (rd("host/main.c"), rd("core/system.c"), rd("core/gpu.c"),
                                         rd("core/present_burst.h"), rd("build.py"), rd("include/wire.h"))
assert 'else if(!strcmp(argv[i],"800")) q3_width=800;' in host
assert 'const char *blob_name=Q3_W==800u?"zzq3_800.bin":"zzq3.bin";' in host and 'blob=fopen(blob_name,"rb");' in host
assert 'if(Q3_W==800u && (mode==PRESENT_WINDOW || (options&OPT_SYNC)))' in host   # build 2: DMACOPY allowed in 800
assert 'if(Q3_W<=640u) { capture=1;' in host
assert "if(q3_width==800u) { char *m=strstr(command,\"r_mode 3\"); if(m) m[7]='4'; }" in system
assert "w==320u || w==640u || w==800u" in wire
assert "#ifdef ZZQ3_GEO800\nstatic unsigned zzq3_row[400]" in burst
assert "#define RIXQ2_GEO_W       800u" in gpu and "{ RIX_FB0_ARM, RIX_FB0_ARM + RIXQ2_FB_STRIDE }" in gpu
assert '("ZZQ3_GEO800",)' in build and '("zzq3_800.bin", "zzq3_800.bin")' in build
# the layout of the 800 blob
stride = (800 * 601 * 2 + 255) & ~255
fb1 = 0x06600000 + stride
assert fb1 == 0x066EAD00 and fb1 + stride <= 0x067F0000, hex(fb1 + stride)   # below RIX_STAGE_ARM
assert 800 * 601 * 2 <= 0x00100000                                           # Z-buffer room
assert 800 % 32 == 0 and (800 * 2) % 32 == 0 and (800 // 2) % 8 == 0         # burst and NEON copies
# the grant check, compiled
src = r'''
#include <stdio.h>
#include <assert.h>
unsigned q3_width;
#include "wire.h"
int main(void) {
    assert(q3_width_ok(800) && q3_width_ok(640) && q3_width_ok(320) && !q3_width_ok(1024));
    assert(p96_grant_ok(0x00400000u, 1600u, OUT_RGB565_BE, 1u, 800u));
    assert(!p96_grant_ok(0x00400000u, 1280u, OUT_RGB565_BE, 1u, 800u));     /* pitch too small */
    assert(!p96_grant_ok(0x04480000u, 1600u, OUT_RGB565_BE, 1u, 800u));     /* runs past P96_HIGH */
    assert(p96_grant_ok(0x00400000u, 1280u, OUT_RGB565_BE, 1u, 640u));
    puts("grant OK"); return 0; }
'''
with tempfile.TemporaryDirectory() as w:
    c = os.path.join(w, "t.c"); open(c, "w").write(src)
    subprocess.check_call(["gcc", "-std=gnu99", "-I" + os.path.join(root, "include"), c, "-o", os.path.join(w, "t")])
    subprocess.check_call([os.path.join(w, "t")])
print("B3f 800 x 600: OK")
