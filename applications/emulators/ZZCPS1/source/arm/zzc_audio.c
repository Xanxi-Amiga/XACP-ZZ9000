/*
 * zzc_audio.c - ZZCPS-1 PCM ring transport (Core1 -> AHI on the 68k).
 *
 * This is the ZZRastan 1.0 transport (zzrastan_audio.c, "LAT1" state) with the test tone and
 * the native-rate decimator removed: the YM2151 backend and the MSM6295 already produce at the
 * ring rate, so the pump is a 1:1 copy from the FIFO filled on emulated time (zzc_sound.c).
 *
 * Ring layout: bytes, S16 little-endian mono, at ARM 0x05700000 (Non-Cacheable, no cache ops).
 * stereo for the QSound boards (unless the launcher asks ZZC_RUNF_MONO): frames of two S16
 * (left, right); ZZC_SH_PCM_CHANNELS tells the launcher. The cushions keep the same DURATION,
 * so their byte sizes double.
 * pcm_write (ARM) chases pcm_read (68k). The ring is NEVER used as a backlog: it is levelled to
 * a small cushion (ZZRastan measurements: an unbounded ring carried 420 ms of latency).
 *     TARGET 1024 bytes = 512 samples = 23.2 ms      MAX 1536 bytes = 34.8 ms
 *
 * ASCII only.
 */
#include "zzc.h"

#define ZZC_RING_TARGET_BYTES 1024u
#define ZZC_RING_MAX_BYTES    1536u
#define ZZC_PCM_MAX_CHUNK     1024u

static int     g_audio_ready;
static zzc_u32 g_ch = 1;                 /* 1 = mono, 2 = stereo */

zzc_u32 zzc_audio_channels(void) { return g_ch; }
static zzc_u64 g_ring_post_sum;
static zzc_u32 g_ring_post_n;

void zzc_audio_reset(void)
{
    ZZC_SH(ZZC_SH_PCM_BASE) = ZZC_ARM_PCM;
    ZZC_SH(ZZC_SH_PCM_SIZE) = ZZC_PCM_SIZE;
    ZZC_SH(ZZC_SH_PCM_WRITE) = 0;
    ZZC_SH(ZZC_SH_PCM_READ) = 0;
    ZZC_SH(ZZC_SH_PCM_RATE) = ZZC_PCM_RATE;
    ZZC_SH(ZZC_SH_PCM_UNDERRUNS) = 0;
    ZZC_SH(ZZC_SH_PCM_ENABLE) = 0;       /* the launcher sets 1 once AHI is up */
    g_ch = (g_zzc_game->sound == ZZC_SND_QSOUND && !(ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_MONO)) ? 2u : 1u;
    ZZC_SH(ZZC_SH_PCM_CHANNELS) = g_ch;
    ZZC_SH(ZZC_SH_PCM_FORMAT) = 1u;      /* S16 LE */
    g_ring_post_sum = 0;
    g_ring_post_n = 0;
    g_audio_ready = 1;
}

static zzc_u32 g_ring_used;      /* bytes queued in the ring at the last pump */
static int     g_ahi_started;    /* AHI moved PCM_READ since PCM was enabled */
static zzc_u32 g_rd_at_enable = 0xFFFFFFFFu;

int zzc_audio_ahi_started(void) { return g_ahi_started; }
static zzc_u32 g_pump_calls;

zzc_u32 zzc_audio_ring_used(void) { return g_ring_used; }

/* FIFO -> ring. Called all through the frame: after every 68000 slice, during the picture
   conversion and from the pacer wait loop (about 2000 times a second), so that the ring is
   topped up within a millisecond of every AHI pull whatever the frame is doing. */
void zzc_audio_pump(void)
{
    volatile zzc_u8 *ring = (volatile zzc_u8 *)ZZC_ARM_PCM;
    zzc_u32 wr, rd, used, space, produce, fifo_bytes, i;

    if (!g_audio_ready) return;
    zzc_vlock_poll();                    /* cheap NC read, called ~2000 times a second */
    if (!ZZC_SH(ZZC_SH_PCM_ENABLE)) { g_ring_used = 0; g_ahi_started = 0; g_rd_at_enable = 0xFFFFFFFFu; return; }
    g_pump_calls++;

    wr = ZZC_SH(ZZC_SH_PCM_WRITE);       /* ARM's own value: one atomic store, no tear */
    /* pcm_read is written by the 68k in two 16-bit halves -> read until stable */
    {
        zzc_u32 a = ZZC_SH(ZZC_SH_PCM_READ), c; int tries = 4;
        while (tries--) { c = ZZC_SH(ZZC_SH_PCM_READ); if (c == a) break; a = c; }
        rd = a;
    }
    if (rd >= ZZC_PCM_SIZE || (rd & (2u * g_ch - 1u)) != 0u) return;   /* torn or foreign value */
    if (!g_ahi_started) {
        if (g_rd_at_enable == 0xFFFFFFFFu) g_rd_at_enable = rd;
        else if (rd != g_rd_at_enable) {
            g_ahi_started = 1;
            ZZC_SH(ZZC_SH_AHI_START_FRAME) = g_zzc_frame_no;
        }
    }
    if (wr >= ZZC_PCM_SIZE) wr = 0;

    used = (wr >= rd) ? (wr - rd) : (ZZC_PCM_SIZE - rd + wr);
    space = ZZC_PCM_SIZE - used - 2u;    /* 2-byte guard: wr never meets rd on a full ring */
    g_ring_used = used;

    if (used >= ZZC_RING_TARGET_BYTES * g_ch) return;        /* enough queued: add nothing */
    fifo_bytes = ((g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u)) * 2u * g_ch;
    produce = ZZC_RING_TARGET_BYTES * g_ch - used;
    if (produce > fifo_bytes) produce = fifo_bytes;
    if (used + produce > ZZC_RING_MAX_BYTES * g_ch) produce = ZZC_RING_MAX_BYTES * g_ch - used;
    if (produce > space) produce = space;
    if (produce > ZZC_PCM_MAX_CHUNK * g_ch) produce = ZZC_PCM_MAX_CHUNK * g_ch;
    produce &= ~(2u * g_ch - 1u);                /* whole frames (the ring size is a multiple of 4) */
    if (produce == 0u) return;

    if (g_ch == 1u) {
        for (i = 0; i < produce; i += 2u) {
            zzc_s16 v = g_fm_fifo[g_fm_rd];
            g_fm_rd = (g_fm_rd + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u);
            ring[wr]      = (zzc_u8)(v & 0xFF);
            ring[wr + 1u] = (zzc_u8)((v >> 8) & 0xFF);
            wr += 2u;
            if (wr >= ZZC_PCM_SIZE) wr = 0;
        }
    } else {
        for (i = 0; i < produce; i += 4u) {      /* L, R */
            zzc_s16 l = g_fm_fifo[g_fm_rd], r = g_fm_fifo_r[g_fm_rd];
            g_fm_rd = (g_fm_rd + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u);
            ring[wr]      = (zzc_u8)(l & 0xFF);
            ring[wr + 1u] = (zzc_u8)((l >> 8) & 0xFF);
            ring[wr + 2u] = (zzc_u8)(r & 0xFF);
            ring[wr + 3u] = (zzc_u8)((r >> 8) & 0xFF);
            wr += 4u;
            if (wr >= ZZC_PCM_SIZE) wr = 0;
        }
    }
    __asm__ volatile("dsb" ::: "memory");
    ZZC_SH(ZZC_SH_PCM_WRITE) = wr;

    {
        zzc_u32 post = (wr >= rd) ? (wr - rd) : (ZZC_PCM_SIZE - rd + wr);
        g_ring_used = post;
        ZZC_SH(ZZC_SH_PUMP_CALLS) = g_pump_calls;
        g_ring_post_sum += post;
        g_ring_post_n++;
        ZZC_SH(ZZC_SH_RING_POST_AVG) = (zzc_u32)(g_ring_post_sum / g_ring_post_n);
    }
}
