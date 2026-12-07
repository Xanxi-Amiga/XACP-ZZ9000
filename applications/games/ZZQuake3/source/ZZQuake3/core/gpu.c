/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ZZQuake3 adaptation of Xanxi ZZQuake2RIX. */
#include <string.h>
#include "rixgpu.h"
#include "rixframe.h"
#include "rixtex.h"
#include "rixdesc.h"
#include "rix_diag.h"
#include "rix_window.h"
#include "zzgl.h"
#include "zzq2rix_mmu.h"
#include "port.h"
#include "wire.h"
#include "present_burst.h"
#define ZZQ2_VID_W Q3_W
#define ZZQ2_VID_H Q3_H
#define RIXQ2_POOL_BASE   0x3D800000u
#define RIXQ2_POOL_PAGES  8192u            /* 16 MiB */
#define RIXQ2_POOL_CACHE  1
#define RIXQ2_RING_BASE   0x3E800000u
#define RIXQ2_ZBUF        0x3E880000u
#define RIXQ2_BIND_BASE   0x3E980000u
static u32 g_ring_slots = 8u, g_chunk_bytes = 65536u;
static int g_open, g_initializing, g_fence_failed;
#define RIXQ2_RING_SLOTS  g_ring_slots
#define RIXQ2_CHUNK_BYTES g_chunk_bytes
static volatile u32 g_rs[RS_COUNT];
static volatile u32 g_sd[SD_COUNT];
static volatile u32 g_caps_out, g_timer_hz;
static u32 g_probe_desc[RIX_TRI_DESC_WORDS];
#ifdef ZZQ3_GEO800
/* B3e: the 800 x 600 blob (zzq3_800.bin), as ZZQuake2RIX 0.10 zzq2rix_800.bin: 800 x 601 buffers
   set by rix_set_geometry after the ladder (which still runs at 640 x 481), FB0 0x06600000,
   FB1 0x066EAD00 (ends 0x067D5940, below the firmware staging 0x067F0000), Z-buffer 800 x 601
   in its 1 MiB.  The 640 x 480 blob is built without ZZQ3_GEO800 and is unchanged. */
#define RIXQ2_GEO_W       800u
#define RIXQ2_GEO_H       600u
#define RIXQ2_FB_STRIDE   ((RIXQ2_GEO_W * (RIXQ2_GEO_H + 1u) * 2u + 255u) & ~255u)
static const u32 g_color_bufs[2] = { RIX_FB0_ARM, RIX_FB0_ARM + RIXQ2_FB_STRIDE };
#else
#define RIXQ2_GEO_W       RIX_W
#define RIXQ2_GEO_H       RIX_H
#define RIXQ2_FB_STRIDE   RIX_FB_STRIDE
static const u32 g_color_bufs[2] = { RIX_FB0_ARM, RIX_FB1_ARM };
#endif
#define RIXQ2_ZBUF_BYTES  0x00100000u      /* Z-buffer room (bind lists above) */
/* first byte of the picture shown (ref_gl's top line): the window is at the bottom of the buffer in
   RasterIX coordinates (y up, line 0 = top), so it starts (h_alloc - 1 - height) lines down */
#define RIXQ2_SHOW_OFF    ((RIXQ2_GEO_H - (u32)ZZQ2_VID_H) * RIXQ2_GEO_W * 2u)
#define RIXQ2_PITCH       (RIXQ2_GEO_W * 2u)
static zz_mmu_report g_mmu;
static int g_bind_mode, g_init_rc;   /* g_open: above (0.9.2) */
static u32 g_cur, g_fence_seq, g_frames, g_frames_dropped;
static u32 g_frame_fence, g_frame_buf;

/* a 256x256 RGB565 pattern for the ladder's texture stages (L11..L15) */
static void probe_texture_fill(u32 base)
{
    volatile u16 *p = (volatile u16 *)rix_ptr(base);
    u32 x, y;
    for (y = 0; y < 256u; y++)
        for (x = 0; x < 256u; x++)
            p[y * 256u + x] = (u16)(((x & 31u) << 11) | ((y & 63u) << 5) | ((x ^ y) & 31u));
}

static int probe_triangle(void)
{
    rix_vertex a, b, c;
    a.sx = 200.0f; a.sy = 151.0f; a.z = 0.5f; a.invw = 1.0f; a.u = 0.0f; a.v = 0.0f; a.r = a.g = a.b = a.a = 1.0f;
    b = a; b.sx = 440.0f; b.sy = 151.0f; b.u = 1.0f; b.v = 0.0f;
    c = a; c.sx = 320.0f; c.sy = 401.0f; c.u = 0.5f; c.v = 1.0f;
    return rix_tri_desc(&a, &b, &c, g_probe_desc);
}

static void why_set(char *why, int cap, const char *s)
{
    int i;
    if (!why || cap <= 0) return;
    for (i = 0; i < cap - 1 && s[i]; i++) why[i] = s[i];
    why[i] = 0;
}

/* ---- open ------------------------------------------------------------------ */
int zz_rix_open(int w, int h, char *why, int why_cap)
{
    rix_config cfg;
    rix_ring_cfg rc;
    zzgl_config gc;
    int rc_i;
    u32 caps;

    if (g_open) return 1;
    if (w != ZZQ2_VID_W || h != ZZQ2_VID_H) { why_set(why, why_cap, "not the size of this blob"); return 0; }
    /* B3e: 320 and 640 inside the 640 x 481 buffers, 800 only with the 800 x 600 blob */
    if ((u32)w > RIXQ2_GEO_W || (RIXQ2_GEO_W != RIX_W && (u32)w != RIXQ2_GEO_W))
        Sys_Error("%u x %u needs %s", (unsigned)w, (unsigned)h, w == 800 ? "zzq3_800.bin" : "zzq3.bin");
    /* 0.10: the buffers of the build stay in the window, below the firmware staging; the Z-buffer in its room */
    if (g_color_bufs[1] + RIXQ2_FB_STRIDE > RIX_STAGE_ARM || RIXQ2_GEO_W * (RIXQ2_GEO_H + 1u) * 2u > RIXQ2_ZBUF_BYTES)
        Sys_Error("RIX layout: FB1 end %08x, Z %u bytes", g_color_bufs[1] + RIXQ2_FB_STRIDE, RIXQ2_GEO_W * (RIXQ2_GEO_H + 1u) * 2u);

    rc_i = zzq2rix_mmu_setup(&g_mmu);
    if (rc_i)   /* the launcher shows 60 characters: the values first */
        Sys_Error("RIX MMU e%d ttbr0 %08x sctlr %08x i%03x d%08x ttbcr %x",
                  rc_i, g_mmu.ttbr0, g_mmu.sctlr, g_mmu.bad_index, g_mmu.bad_desc, g_mmu.ttbcr);

    /* 3. librixgpu init: ID, FIFO, ladder L0..L15 (textured stages with a
          pattern in the window's texture area), no PL330, no WFI */
    memset(&cfg, 0, sizeof cfg);
    cfg.flags = RIXF_SPIN | RIXF_NODMA | RIXF_NOSWAP;
    cfg.idle_tick_us = 100u;
    cfg.stats = g_rs; cfg.sd = g_sd; cfg.caps_out = &g_caps_out; cfg.timer_hz_out = &g_timer_hz;
    cfg.dma_prog = RIX_DL1_ARM; /* init ladder uses DL2; A8 optional copy uses DL1 only after init */
    probe_texture_fill(RIX_TEX_ARM);
    if (probe_triangle()) {
        cfg.probe_tri = g_probe_desc; cfg.probe_x = 320u; cfg.probe_y = (RIX_H_ALLOC - 1u) - 230u;
        cfg.tmu_env = RIX_TMU_ENV_REPLACE; cfg.tmu_env_color = 0u;
        cfg.tmu_cfg = RIX_TMU_CFG_RGB565(8u, 8u, 1);
        cfg.tex_pages = 64u; cfg.tex_base = RIX_TEX_ARM;
    }
    g_initializing = 1;
    g_init_rc = rix_init(&cfg);
    caps = rix_caps();
    if (!(caps & RIXCAP_ID))
        Sys_Error("RIX: no RasterIX (magic %08x ver %08x)", g_sd[SD_ID_MAGIC], g_sd[SD_ID_VERSION]);
    if (!(caps & RIXCAP_FENCE_MEM) || !(caps & RIXCAP_TEX) || !(caps & RIXCAP_TRI_DDR))
        Sys_Error("RIX init E%04x ladder L%u failed caps %04x (power cycle?)",
                  (unsigned)g_init_rc & 0xFFFFu, g_sd[SD_LADDER_FAILED] ? g_sd[SD_LADDER_FAILED] - 1u : 99u, caps);

    /* 3b. 0.10: the frame geometry of the build, after the ladder (640 x 481) and before the ring (which
          zeroes the fence pixels of the buffers on their fence line); nothing at all for 640 and 320 */
    if (RIXQ2_GEO_W != RIX_W || RIXQ2_GEO_H != RIX_H) {
        rc_i = rix_set_geometry(RIXQ2_GEO_W, RIXQ2_GEO_H);
        if (rc_i) Sys_Error("RIX geometry %ux%u E%04x", RIXQ2_GEO_W, RIXQ2_GEO_H, (unsigned)rc_i & 0xFFFFu);
    }

    /* 4. the chunk ring and the bind transport */
    if(port_option(OPTIONS)&OPT_RING32) { g_ring_slots=32u;g_chunk_bytes=16384u; }
    if(RIXQ2_RING_BASE+g_ring_slots*g_chunk_bytes>RIXQ2_ZBUF) Sys_Error("RIX ring overlap");
    memset(&rc, 0, sizeof rc);
    rc.ring_base = RIXQ2_RING_BASE; rc.ring_slots = RIXQ2_RING_SLOTS; rc.chunk_bytes = RIXQ2_CHUNK_BYTES;
    rc.fence_x = RIX_CHUNK_FENCE_X; rc.color_bufs = g_color_bufs; rc.color_count = 2u; rc.ring_cacheable = 0u;
    rc.bind_base = RIXQ2_BIND_BASE; rc.bind_cacheable = 0u;
    rc_i = rix_ring_init(&rc);
    if (rc_i) Sys_Error("RIX ring E%04x", (unsigned)rc_i & 0xFFFFu);
    g_bind_mode = (caps & RIXCAP_TEX_DDR) ? RIX_BIND_LIST : RIX_BIND_FIFO;
    rc_i = rix_frame_set_bind_mode(g_bind_mode);
    if (rc_i) { g_bind_mode = RIX_BIND_FIFO; (void)rix_frame_set_bind_mode(RIX_BIND_FIFO); }

    /* 5. ZZGL: pool, Z-buffer, the size of the build */
    memset(&gc, 0, sizeof gc);
    gc.pool_base = RIXQ2_POOL_BASE; gc.pool_pages = RIXQ2_POOL_PAGES; gc.pool_cacheable = RIXQ2_POOL_CACHE;
    gc.zbuf = RIXQ2_ZBUF; gc.width = (u32)ZZQ2_VID_W; gc.height = (u32)ZZQ2_VID_H; gc.ztrick = 0;
    rc_i = zzgl_init(&gc);
    if (rc_i) Sys_Error("RIX ZZGL init E%04x", (unsigned)rc_i & 0xFFFFu);

    g_cur = 0u; g_fence_seq = 0u; g_frames = 0u;
    /* ZZQuakeGL's tested deferred path is opt-in for the A2 comparison. */
    if (port_option(OPTIONS)&OPT_DEFER) {
        zzgl_set_deferred(1); zzgl_set_clear_flush(1); rix_frame_set_pump_interval(32);
    }
    zzgl_set_origin_stats(!!(port_option(OPTIONS)&(OPT_OLDSTATS|OPT_PROFILE)));
    zzgl_q3_geometry_fast(!(port_option(OPTIONS)&(OPT_NOGEOMFAST|OPT_OLDSTATS)));
    rix_dl_burst=!(port_option(OPTIONS)&(OPT_OLDSTATS|OPT_NOBURST));
    if(port_option(OPTIONS)&OPT_CULL) { zzgl_set_early_cull(1,~0u);zzgl_set_batch_reject(1); }
    rix_plane_fast=!!(port_option(OPTIONS)&OPT_PLANEFAST);
    if(port_option(OPTIONS)&OPT_BOXFIT) rix_box_fit=1;
    if(port_option(OPTIONS)&OPT_PIPE) zzgl_set_pipelined(1);
    g_open = 1; g_initializing = 0;
    return 1;
}
static zzgl_target target;
static u32 perf_frames, perf_gpu, perf_copy, perf_rpc, perf_total, perf_last;
static u32 perf_draw,perf_tris,perf_verts,perf_drops,perf_copied,perf_deform,perf_vm,perf_xformed;
static u32 last_grant;
static zzgl_target pending_target;
static int pending_valid;
void gpu_poll(void) { if(g_open && (port_option(OPTIONS)&OPT_PIPE)) zzgl_pump(); }
/* Same RGB565 -> 0x00RRGGBB expansion as ZZQuakeGL, performed on ARM,
   not the 68k. Both surfaces are mapped non-cacheable in A2. */
static u32 lut_hi[256],lut_lo[256];
static int lut_ready;
extern void Sys_Print(const char *);
/* -1: disabled, 0: untested, 1: qualified scratch copy. No DMA during A7 mode. */
static int dma_copy_state;
static int neon_copy_logged;
static unsigned swap16_word(unsigned v) { return ((v&0x00ff00ffu)<<8)|((v>>8)&0x00ff00ffu); }
static void dma_uncertain(void) __attribute__((noreturn));
static void dma_uncertain(void) {
    /* A7 host retains all P96 allocations if no PARK marker arrives. Do NOT
       call Sys_Error/zzq_park: the DMA could still reference a grant. */
    Sys_Print("[A10 COPY] DMA completion uncertain; POWER CYCLE, no POSTCLEAN\n");
    port_publish(FAILURE,1u);
    for (;;) __asm__ volatile("wfe" ::: "memory");
}
static int dma_copy_test(void) {
    volatile u32 *s=(volatile u32 *)rix_ptr(RIX_SCRATCH_ARM);
    volatile u32 *d=s+512u;
    for(unsigned i=0;i<512u;i++) { s[i]=i*0x9e3779b9u+0x12345678u; d[i]=~s[i]; }
    __asm__ volatile("dsb" ::: "memory");
    int rc=rix_dmacopy_checked(RIX_SCRATCH_ARM,RIX_SCRATCH_ARM+2048u,2048u,100000u);
    if(rc<0) dma_uncertain();
    if(rc) return 0;
    for(unsigned i=0;i<512u;i++) {
        u32 v=i*0x9e3779b9u+0x12345678u;
        if(s[i]!=v || d[i]!=swap16_word(v)) return 0;
    }
    return 1;
}
static void copy_p96(u32 src,u32 pitch,u32 dst) {
    u32 dp=port_option(P96_PITCH);
    u32 fmt=port_option(P96_FORMAT), scale=port_option(P96_SCALE);
    if(!p96_grant_ok(dst,dp,fmt,scale,Q3_W)) Sys_Error("P96 framebuffer outside safe range");
    u32 opts=port_option(OPTIONS);
    if((opts&OPT_DMACOPY) && !(opts&OPT_SCALAR) && dma_copy_state>=0) {
        /* Exact, contiguous full-buffer RGB565 BE: 640 x 480 (zzq3.bin) or, from 1.0 build 2,
           800 x 600 (zzq3_800.bin): the picture is the whole buffer of the blob (show offset 0).
           No scaling, no fence line, no direct scanout, no access outside the granted P96 span. */
        u32 bytes=Q3_W*Q3_H*2u;
        /* build 3: 320 x 240, a window at the bottom of the 640 x 481 buffer (pitch 1280), goes
           to a native 320 x 240 screen (pitch 640) as 240 rows of 640 bytes in one transfer */
        int window=Q3_W<RIXQ2_GEO_W;
        if(!window && (Q3_W!=RIXQ2_GEO_W || Q3_H!=RIXQ2_GEO_H)) window=-1;
        if(window<0 || scale!=1u || fmt!=OUT_RGB565_BE ||
           pitch!=RIXQ2_PITCH || dp!=Q3_W*2u || ((src|dst)&63u) ||
           (src!=g_color_bufs[0]+RIXQ2_SHOW_OFF && src!=g_color_bufs[1]+RIXQ2_SHOW_OFF)) {
            dma_copy_state=-1; Sys_Print("[A10 COPY] DMA grant not eligible; using CPU fallback\n");
        } else {
            if(!dma_copy_state) {
                dma_copy_state=dma_copy_test()?1:-1;
                Sys_Print(dma_copy_state==1?"[A10 COPY] PL330 scratch test OK\n":"[A10 COPY] PL330 unavailable or scratch mismatch; using CPU fallback\n");
            }
            if(dma_copy_state==1) {
                /* librixgpu takes at most RIX_FB_BYTES per transfer: 800 x 600 goes as two
                   halves of 300 lines (480000 bytes, 7500 bursts of 64 = 30 x 250 loops). */
                u32 parts=bytes>RIX_FB_BYTES?2u:1u, part=bytes/parts, done=0u;
                int rc=0;
                if(window) {
                    rc=rix_dmacopy2d_checked(src,pitch,dst,dp,Q3_W*2u,Q3_H,100000u);
                    if(rc<0) dma_uncertain();
                    if(!rc) return;
                    done=parts;   /* declined: CPU copy below */
                }
                while(done<parts) {
                    rc=rix_dmacopy_checked(src+done*part,dst+done*part,part,100000u);
                    if(rc) break;
                    done++;
                }
                if(rc<0) dma_uncertain();
                if(!rc) return; /* DMAWMB + DSB: safe to publish the token */
                if(done && !window) {
                    /* first half copied, second declined: finish this frame on the CPU */
                    Sys_Print("[A10 COPY] PL330 declined the second half; CPU for the rest\n");
                    src+=done*part; dst+=done*part;
                    zzq3_neon_blocks((unsigned *)dst,(const unsigned *)src,(bytes-done*part)/64u,1);
                    __asm__ volatile("dsb" ::: "memory");
                    dma_copy_state=-1;
                    return;
                }
                dma_copy_state=-1; Sys_Print("[A10 COPY] PL330 preflight declined; using CPU fallback\n");
            }
        }
    }
    if((opts&(OPT_NEONCOPY|OPT_DMACOPY)) && !(opts&OPT_SCALAR) && scale==1u && fmt!=OUT_ARGB32 &&
       !((src|dst|pitch|dp)&31u) && !(Q3_W&31u)) {
        if(!neon_copy_logged) { Sys_Print("[A10 COPY] NEON fused copy active\n"); neon_copy_logged=1; }
        if(pitch==Q3_W*2u && dp==pitch)
            zzq3_neon_blocks((u32 *)dst,(const u32 *)src,Q3_W*Q3_H/32u,fmt==OUT_RGB565_BE);
        else for(u32 y=0;y<Q3_H;y++)
            zzq3_neon_blocks((u32 *)(dst+y*dp),(const u32 *)(src+y*pitch),Q3_W/32u,fmt==OUT_RGB565_BE);
        __asm__ volatile("dsb" ::: "memory");
        return;
    }
    if((opts&(OPT_NEONCOPY|OPT_DMACOPY)) && !neon_copy_logged) { Sys_Print("[A10 COPY] incompatible grant; A7 fallback\n"); neon_copy_logged=1; }
    if(fmt==OUT_ARGB32 && !lut_ready) {
        for(u32 i=0;i<256;i++) {
            u32 r=i>>3, gh=i&7, gl=i>>5, b=i&31;
            lut_hi[i]=(((r<<3)|(r>>2))<<16)|(((gh<<5)|(gh>>1))<<8);
            lut_lo[i]=((gl<<2)<<8)|((b<<3)|(b>>2));
        }
        lut_ready=1;
    }
    /* Native 320x240 RGB565 is the validated A1c screen. Keep the
       scalar path for 32-bit, scaling and unaligned grants. */
    if(!(port_option(OPTIONS)&OPT_SCALAR) && scale==1u && fmt!=OUT_ARGB32
        && !((src|dst|pitch|dp)&31u)) {
        for(u32 y=0;y<Q3_H;y++)
            zzq3_burst_row((u32 *)(dst+y*dp),(const u32 *)(src+y*pitch),fmt==OUT_RGB565_BE,Q3_W/2u);
        __asm__ volatile("dsb" ::: "memory");
        return;
    }
    for(u32 y=0;y<Q3_H;y++) {
        const volatile u32 *s=(const volatile u32 *)(src+y*pitch);
        volatile u32 *d=(volatile u32 *)(dst+y*scale*dp);
        volatile u32 *d2=(volatile u32 *)(dst+(y*scale+1u)*dp);
        for(u32 x=0;x<Q3_W/2;x++) {
            u32 v=s[x];
            if(fmt==OUT_ARGB32) {
                u32 a=lut_hi[(v>>8)&255]|lut_lo[v&255];
                u32 b=lut_hi[v>>24]|lut_lo[(v>>16)&255];
                if(scale==1u) { d[x*2]=a; d[x*2+1]=b; }
                else {
                    d[x*4]=a; d[x*4+1]=a; d[x*4+2]=b; d[x*4+3]=b;
                    d2[x*4]=a; d2[x*4+1]=a; d2[x*4+2]=b; d2[x*4+3]=b;
                }
            } else {
                if(fmt==OUT_RGB565_BE) v=((v&0x00FF00FFu)<<8)|((v>>8)&0x00FF00FFu);
                if(scale==1u) d[x]=v;
                else {
                    u32 a=(v&0xffffu)*0x10001u, b=(v>>16)*0x10001u;
                    d[x*2]=a; d[x*2+1]=b; d2[x*2]=a; d2[x*2+1]=b;
                }
            }
        }
    }
    __asm__ volatile("dsb" ::: "memory");
}
void gpu_begin(void) {
    target.color = g_color_bufs[g_cur];
    if (++g_fence_seq >= 65535) g_fence_seq = 1;
    target.fence = g_fence_seq;
    zzgl_set_target(&target);
}
void gpu_present(void) {
    if (!zzgl_frame_open()) return;
    u32 t0=zzq_us_now();
    const zzgl_stats *st=zzgl_get_stats();
    perf_draw+=rix_ticks_to_us(st->end_ticks); perf_tris+=st->tris_in; perf_verts+=st->verts; perf_xformed+=st->verts_xformed;
    perf_deform+=q3_deform_us; q3_deform_us=0;
    perf_vm+=q3_vm_us; q3_vm_us=0;
    int rc = zzgl_swap();
    zzgl_target show=target;
    if(!rc && (port_option(OPTIONS)&OPT_PIPE)) {
        if(!pending_valid) {
            pending_target=target;pending_valid=1;
            perf_draw=perf_tris=perf_verts=perf_deform=perf_vm=perf_xformed=0;
            g_cur^=1;gpu_begin();return;
        }
        show=pending_target;
        rc=rix_frame_wait_pumped(show.color,show.fence,2000000);
        pending_target=target;
    } else if(!rc) rc=rix_frame_wait(show.color,show.fence,2000000,0,0);
    if (rc) { g_fence_failed=1; Sys_Error("RIX frame fence %d", rc); }
    u32 t1=zzq_us_now();
    u32 addr=show.color + RIXQ2_SHOW_OFF;
    if(port_option(PRESENT_MODE)==PRESENT_P96) {
        if(port_option(OPTIONS)&OPT_SINGLE) { copy_p96(addr,RIXQ2_PITCH,port_option(P96_ADDR)); perf_copied++; }
        else {
            u32 token=port_option(VIDEO_GRANT), slot=token&3u;
            if(token && token!=last_grant && slot<3u) {
                u32 dst=port_option(slot==0?P96_ADDR:slot==1?P96_BUF1:P96_BUF2);
                copy_p96(addr,RIXQ2_PITCH,dst);
                last_grant=token; port_publish(VIDEO_DONE,token); perf_copied++;
            } else perf_drops++;
        }
    }
    u32 t2=zzq_us_now();
    /* Report completed work after any synchronous capture/window RPC. */
    perf_frames++; perf_gpu+=t1-t0; perf_copy+=t2-t1;
    if(perf_last) perf_total+=t2-perf_last;
    perf_last=t2;
    port_frame_maybe(addr,RIXQ2_PITCH);
    perf_rpc+=zzq_us_now()-t2;
    port_perf(perf_frames,perf_gpu,perf_copy,perf_rpc,perf_total,perf_draw,perf_tris,perf_verts,perf_drops,perf_copied,perf_deform,perf_vm,perf_xformed);
    g_cur ^= 1;
    gpu_begin();
}

/* If the engine drew a partial frame after demo completion, fence it before
   returning to the firmware. No additional presentation or timing sample. */
int gpu_shutdown_safe(void) {
    if(g_initializing || g_fence_failed) return -1;
    if(!g_open) return 0;
    int rc=0;
    if(pending_valid) {
        rc=rix_frame_wait_pumped(pending_target.color,pending_target.fence,2000000);
        if(rc) return rc;
        pending_valid=0;
    }
    if(zzgl_frame_open()) {
        rc=zzgl_swap();
        if(!rc) rc=(port_option(OPTIONS)&OPT_PIPE)?rix_frame_wait_pumped(target.color,target.fence,2000000):rix_frame_wait(target.color,target.fence,2000000,0,0);
        if(rc) return rc;
    }
    __asm__ volatile("dsb" ::: "memory");
    return 0;
}
/* B2: end of run, as zz_rix_close() of ZZQuakeGL / ZZQuake2RIX: the GPU
   idle (gpu_shutdown_safe() has waited for the last fence), no copy of the
   PL330 in flight, then the release attributes of the private table back
   after an L1 clean + invalidate of the ranges.  Only on a drained exit. */
void gpu_close(void) {
    if(!g_open) return;
    rix_shutdown();
    (void)zzq2rix_mmu_restore();
    g_open=0;
}
