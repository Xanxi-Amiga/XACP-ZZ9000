/*
 * zzs_sound.c - ZZSystem16 sound output: the samples of the driver's frame -> FIFO -> PCM ring.
 *
 * The FB Alpha System 16 driver produces the board's sound itself, inside its frame function:
 * the YM2151 and the UPD7759 are rendered into pBurnSoundOut (16-bit stereo, L,R) in step with the
 * Z80 (zzs_machine.cpp). This file decides how many samples each frame produces, mixes them to
 * mono (the System 16 board is mono) and queues them for the PCM ring (zzc_audio.c).
 *
 * Rate control and queue rules are those of ZZCPS-2 1.0 (zzc_sound.c there):
 *   - the frame produces out_rate / frame rate samples, with a fractional accumulator;
 *   - out_rate follows the queued backlog by +/- 1.5 % around 22050 Hz, so that the emulated
 *     frame rate (paced on the display) and AHI's rate never drift apart;
 *   - nothing is queued while PCM_ENABLE is 0; the first window starts with a cushion of
 *     silence; an overflow drops the oldest samples; an abnormal backlog is cut at once.
 *
 * ASCII only.
 */
#include "zzc.h"

#define ZZC_OUT_RATE ZZC_PCM_RATE

zzc_s16 g_fm_fifo[ZZC_FM_FIFO_SAMPLES];
zzc_s16 g_fm_fifo_r[ZZC_FM_FIFO_SAMPLES];
zzc_u32 g_fm_wr, g_fm_rd;
zzc_u64 g_zzc_prof_z80;
zzc_u64 g_zzc_prof_upd;

static int     g_pcm_was_on;
static zzc_u64 g_len_acc;                /* fractional samples of the frame grid */
static zzc_u32 g_clip, g_peak, g_peak_raw, g_samples;
static zzc_u32 g_aq_drop_old, g_aq_highwater, g_aq_discarded;

/* one AHI buffer (512) in the ring + one frame of production (about 370 samples, made in a
   burst) + margin = 1024 samples, 46 ms. */
#define ZZC_SND_CUSHION 512u
#define ZZC_SND_TARGET  1024u
#define ZZC_SND_TRIM_ABOVE (ZZC_SND_TARGET + 1024u)   /* beyond this, cut the excess at once */
#define ZZC_SND_RATE_SPAN 330                /* +/- 1.5 % of 22050 */
static zzc_u32 g_out_rate = ZZC_OUT_RATE;
static int     g_backlog_f = (int)ZZC_SND_TARGET;
static zzc_u32 g_rate_min = ZZC_OUT_RATE, g_rate_max = ZZC_OUT_RATE;
static zzc_u32 g_backlog_min = 0xFFFFFFFFu, g_backlog_max, g_maxbl_frame, g_first_drop, g_trims, g_prestart;

void zzc_snd_reset(void)
{
    g_pcm_was_on = 0;
    g_len_acc = 0;
    g_fm_wr = g_fm_rd = 0;
    g_clip = g_peak = g_peak_raw = g_samples = 0;
    g_aq_drop_old = g_aq_highwater = g_aq_discarded = 0;
    g_out_rate = ZZC_OUT_RATE;
    g_backlog_f = (int)ZZC_SND_TARGET;
    g_rate_min = g_rate_max = ZZC_OUT_RATE;
    g_backlog_min = 0xFFFFFFFFu;
    g_backlog_max = g_maxbl_frame = g_first_drop = g_trims = g_prestart = 0;
    g_zzc_prof_z80 = 0;
    g_zzc_prof_upd = 0;
}

/* frame period = htotal * vtotal / pixel clock: n = out_rate * htotal * vtotal / pixel_hz
   (the timing the machine runs at: zzc_timing_select) */
zzc_u32 zzc_snd_frame_samples(void)
{
    zzc_u64 n;
    g_len_acc += (zzc_u64)g_out_rate * (zzc_u64)g_zzc_tim_htotal * (zzc_u64)g_zzc_tim_vtotal;
    n = g_len_acc / (zzc_u64)g_zzc_tim_pixel_hz;
    g_len_acc -= n * (zzc_u64)g_zzc_tim_pixel_hz;
    return (zzc_u32)n;
}

void zzc_snd_queue(const zzc_s16 *stereo, zzc_u32 n)
{
    zzc_u32 i, used, free_sp;

    g_samples += n;
    if (!ZZC_SH(ZZC_SH_PCM_ENABLE)) {
        g_aq_discarded += n;                 /* the chips ran, nothing is kept */
        g_pcm_was_on = 0;
        return;
    }
    if (!g_pcm_was_on) {                     /* PCM 0 -> 1: start a clean window */
        zzc_u32 z;
        g_pcm_was_on = 1;
        for (z = 0; z < ZZC_SND_CUSHION; z++) { g_fm_fifo[z] = 0; g_fm_fifo_r[z] = 0; }
        g_fm_rd = 0;
        g_fm_wr = ZZC_SND_CUSHION;
        g_backlog_f = (int)ZZC_SND_TARGET;
        g_out_rate = ZZC_OUT_RATE;
        ZZC_SH(ZZC_SH_PCM_WRITE) = ZZC_SH(ZZC_SH_PCM_READ);
    }
    used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    if (!zzc_audio_ahi_started() && used + n > ZZC_SND_CUSHION) {
        /* AHI not playing yet: keep only the cushion, so that playback starts in step */
        zzc_u32 drop = used + n - ZZC_SND_CUSHION;
        if (drop > used) drop = used;
        g_fm_rd = (g_fm_rd + drop) & (ZZC_FM_FIFO_SAMPLES - 1u);
        g_prestart += drop;
        used -= drop;
    }
    free_sp = (ZZC_FM_FIFO_SAMPLES - 1u) - used;
    if (free_sp < n) {                       /* overflow: drop the OLDEST queued audio */
        zzc_u32 drop = n - free_sp;
        if (!g_first_drop) g_first_drop = g_zzc_frame_no ? g_zzc_frame_no : 1u;
        g_fm_rd = (g_fm_rd + drop) & (ZZC_FM_FIFO_SAMPLES - 1u);
        g_aq_drop_old += drop;
    }
    for (i = 0; i < n; i++) {
        int v = ((int)stereo[2u * i] + (int)stereo[2u * i + 1u]) >> 1;   /* mono: (L + R) / 2 */
        zzc_u32 a = (zzc_u32)(v < 0 ? -v : v);
        if (a > g_peak_raw) g_peak_raw = a;
        if (v > 32767) { v = 32767; g_clip++; }
        if (v < -32768) { v = -32768; g_clip++; }
        if (a > g_peak) g_peak = a;
        g_fm_fifo[g_fm_wr] = (zzc_s16)v;
        g_fm_fifo_r[g_fm_wr] = (zzc_s16)v;
        g_fm_wr = (g_fm_wr + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u);
    }
    used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    if (used > g_aq_highwater) g_aq_highwater = used;
}

void zzc_snd_push_silence(zzc_u32 n)
{
    zzc_u32 used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    if (!g_pcm_was_on || used >= ZZC_SND_TARGET) return;       /* keep the queue at its level */
    if (n > ZZC_SND_TARGET - used) n = ZZC_SND_TARGET - used;
    while (n--) { g_fm_fifo[g_fm_wr] = 0; g_fm_fifo_r[g_fm_wr] = 0; g_fm_wr = (g_fm_wr + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u); }
    zzc_audio_pump();
}

void zzc_snd_rate_control(void)
{
    zzc_u32 backlog;
    int adj;

    if (!g_pcm_was_on) { g_out_rate = ZZC_OUT_RATE; return; }
    backlog = ((g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u)) + zzc_audio_ring_used() / (2u * zzc_audio_channels());
    g_backlog_f += ((int)backlog - g_backlog_f) / 8;         /* smooth the 512-sample AHI steps */
    if (zzc_audio_ahi_started() && g_backlog_f > (int)ZZC_SND_TRIM_ABOVE) {
        /* an abnormal excess (the 68k could not play for a while): cut it in one go instead of
           playing ~200 ms late for ten seconds; one audible jump, counted */
        zzc_u32 fifo = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
        zzc_u32 cut = (zzc_u32)g_backlog_f - ZZC_SND_TARGET;
        if (cut > fifo) cut = fifo;
        g_fm_rd = (g_fm_rd + cut) & (ZZC_FM_FIFO_SAMPLES - 1u);
        g_backlog_f -= (int)cut;
        g_trims++;
    }
    adj = ((int)ZZC_SND_TARGET - g_backlog_f) / 4;
    if (adj > ZZC_SND_RATE_SPAN) adj = ZZC_SND_RATE_SPAN;
    if (adj < -ZZC_SND_RATE_SPAN) adj = -ZZC_SND_RATE_SPAN;
    g_out_rate = (zzc_u32)((int)ZZC_OUT_RATE + adj);
    if (g_out_rate < g_rate_min) g_rate_min = g_out_rate;
    if (g_out_rate > g_rate_max) g_rate_max = g_out_rate;
    if (backlog < g_backlog_min) g_backlog_min = backlog;
    if (backlog > g_backlog_max) { g_backlog_max = backlog; g_maxbl_frame = g_zzc_frame_no; }
}

void zzc_snd_publish(void)
{
    zzc_u32 f = ZZC_SH(ZZC_SH_PROF_FRAMES);
    if (f == 0u) f = 1u;
    ZZC_SH(ZZC_SH_SND_SAMPLES) = g_samples;
    ZZC_SH(ZZC_SH_SND_PEAK) = g_peak;
    ZZC_SH(ZZC_SH_SND_CLIPPED) = g_clip;
    ZZC_SH(ZZC_SH_SND_PEAK_RAW) = g_peak_raw;
    ZZC_SH(ZZC_SH_SND_LEVEL) = 100u;
    ZZC_SH(ZZC_SH_AQ_DROP_OLD) = g_aq_drop_old;
    ZZC_SH(ZZC_SH_AQ_HIGHWATER) = g_aq_highwater;
    ZZC_SH(ZZC_SH_AQ_FIFO_USED) = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    ZZC_SH(ZZC_SH_AQ_DISCARDED) = g_aq_discarded;
    ZZC_SH(ZZC_SH_SND_RATE_HZ) = g_out_rate;
    ZZC_SH(ZZC_SH_SND_RATE_MIN) = g_rate_min;
    ZZC_SH(ZZC_SH_SND_RATE_MAX) = g_rate_max;
    ZZC_SH(ZZC_SH_SND_BACKLOG) = (zzc_u32)g_backlog_f;
    ZZC_SH(ZZC_SH_SND_BACKLOG_MIN) = (g_backlog_min == 0xFFFFFFFFu) ? 0u : g_backlog_min;
    ZZC_SH(ZZC_SH_SND_BACKLOG_MAX) = g_backlog_max;
    ZZC_SH(ZZC_SH_SND_MAXBL_FRAME) = g_maxbl_frame;
    ZZC_SH(ZZC_SH_AQ_FIRST_DROP) = g_first_drop;
    ZZC_SH(ZZC_SH_AQ_TRIMS) = g_trims;
    ZZC_SH(ZZC_SH_AQ_PRESTART) = g_prestart;
    ZZC_SH(ZZC_SH_PROF_Z80_US) = (zzc_u32)(g_zzc_prof_z80 / ZZC_PMU_PER_US / f);
}
