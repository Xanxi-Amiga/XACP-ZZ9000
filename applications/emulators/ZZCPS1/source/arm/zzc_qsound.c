/*
 * zzc_qsound.c - QSound chip (DSP16A running Capcom's sample player), high-level emulation for
 * ZZCPS-1 (A5).
 *
 * Model and register map are FB Alpha 2012's qs_c.cpp (FB Alpha: "QSound - emulator for the
 * QSound Chip"), the same high-level model MAME used before its DSP-level QSound:
 *   16 channels of 8-bit signed PCM in banks of 0x10000 samples (bank & 0x7F, a bank past the
 *   end of the sample ROM plays bank 0), positions in 16.12 fixed point;
 *   register a, data d (16 bits), written by the Z80 through 0xD000-0xD002:
 *     a < 0x80 : channel (a >> 3) & 15, register a & 7
 *                0 bank of the NEXT channel, 1 start, 2 pitch (0 = key off), 4 loop length,
 *                5 end, 6 volume (0 = key off, otherwise key on if off)
 *     0x80-0x8F: pan of channel a & 15, (d - 0x10) & 0x3F clamped to 0x20
 *     >= 0x90  : ignored
 *   pitch: the chip plays nPitch * 4 MHz / 166 / 0x1000 samples per second
 *   volume: (master * pan) >> 11, output >> 8
 * ZZCPS-1 differences (documented choices, docs/TECHNICAL_NOTES.md):
 *   - linear interpolation between two samples instead of FB Alpha's 4-point cubic table;
 *   - the key-on ramp from 0 to the first sample (FB Alpha "handle 1st sample") is skipped:
 *     playback starts on the first sample;
 *   - A5: the stereo pair was mixed to MONO; A7: left and right are kept (stereo AHI), the
 *     launcher's "mono" option mixes them again in zzc_sound.c, (left + right) / 2.
 * The chip is rendered at the output rate (22050 Hz) as FB Alpha does at its own rate.
 *
 * ASCII only.
 */
#include "zzc.h"

#define QS_CLOCK       4000000u
#define QS_DIVIDER     166u

typedef struct {
    int      key;            /* 1 while the channel plays */
    int      bank;           /* bank register (written through the previous channel) */
    const signed char *play; /* start of the bank being played */
    int      start, end, loop, pos, advance;   /* 16.12 */
    int      master, vol_l, vol_r;
    int      pitch;
} qs_chan_t;

static qs_chan_t g_ch[16];
static int       g_pan[33];
static const signed char *g_rom;
static zzc_u32   g_rom_len;
static zzc_u32   g_rate;
static zzc_u32   g_writes, g_keyons;

/* sqrt of i * 1024 for 0..32, fixed: PanningVolumes[i] = (256 / sqrt(32)) * sqrt(i) (FB Alpha) */
static int isqrt(zzc_u32 v)
{
    zzc_u32 r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return (int)r;
}

static void map_bank(qs_chan_t *c)
{
    zzc_u32 nb = ((zzc_u32)c->bank & 0x7Fu) << 16;
    if (nb + 0x10000u > g_rom_len)
        nb = 0;
    c->play = g_rom + nb;
}

static void calc_advance(qs_chan_t *c)
{
    if (g_rate)
        c->advance = (int)(((zzc_u64)(zzc_u32)c->pitch * QS_CLOCK) / QS_DIVIDER / g_rate);
}

void zzc_qs_init(const zzc_u8 *rom, zzc_u32 len, zzc_u32 rate)
{
    int i;
    g_rom = (const signed char *)rom;
    g_rom_len = len;
    g_rate = rate;
    /* 256 / sqrt(32) * sqrt(i) = sqrt(i * 2048) */
    for (i = 0; i < 33; i++)
        g_pan[i] = isqrt((zzc_u32)i * 2048u);
    for (i = 0; i < 16; i++) {
        qs_chan_t *c = &g_ch[i];
        c->key = 0; c->bank = 0; c->start = c->end = c->loop = c->pos = c->advance = 0;
        c->master = 0; c->vol_l = c->vol_r = 0; c->pitch = 0;
        c->play = g_rom;
    }
    g_writes = g_keyons = 0;
}

void zzc_qs_write(int a, int d)
{
    qs_chan_t *c;
    int r;

    g_writes++;
    if (a >= 0x90)
        return;
    if (a >= 0x80) {
        int pan = (d - 0x10) & 0x3F;
        if (pan > 0x20) pan = 0x20;
        c = &g_ch[a & 15];
        c->vol_l = g_pan[0x20 - pan];
        c->vol_r = g_pan[pan];
        return;
    }
    c = &g_ch[(a >> 3) & 15];
    r = a & 7;
    switch (r) {
    case 0:                                   /* bank: applies to the NEXT channel */
        c = &g_ch[((a >> 3) + 1) & 15];
        c->bank = d;
        map_bank(c);
        break;
    case 1: c->start = d << 12; break;
    case 2:
        c->pitch = d;
        calc_advance(c);
        if (d == 0) c->key = 0;
        break;
    case 4: c->loop = d << 12; break;
    case 5: c->end = d << 12; break;
    case 6:
        c->master = d;
        if (d == 0)
            c->key = 0;
        else if (!c->key) {
            c->key = 1;
            c->pos = c->start;
            g_keyons++;
        }
        break;
    default: break;
    }
}

/* Mix n samples and ADD them into accl[] / accr[] (32-bit, before the final >> 8). */
void zzc_qs_render(int *accl, int *accr, zzc_u32 n)
{
    int ch;
    for (ch = 0; ch < 16; ch++) {
        qs_chan_t *c = &g_ch[ch];
        int vl, vr, pos, end, adv;
        zzc_u32 i;
        const signed char *b;

        if (!c->key)
            continue;
        /* FB Alpha: VolL = (master * pan_l) >> 11, VolR = (master * pan_r) >> 11 */
        vl = (c->master * c->vol_l) >> 11;
        vr = (c->master * c->vol_r) >> 11;
        pos = c->pos; end = c->end; adv = c->advance; b = c->play;
        for (i = 0; i < n; i++) {
            int s0, s1, f, p;
            if (pos >= end) {
                if (c->loop) {
                    if (c->loop <= 0x1000) {       /* do not play, but leave the key on */
                        pos = end - 0x1000;
                        break;
                    }
                    pos -= c->loop;
                    if (pos >= end) { pos = end - 0x1000; break; }
                } else {
                    c->key = 0;                    /* stop */
                    break;
                }
            }
            p = (pos >> 12) & 0xFFFF;
            f = pos & 0xFFF;
            s0 = b[p];
            if (pos + 0x1000 < end)
                s1 = b[(p + 1) & 0xFFFF];
            else if (c->loop > 0x1000)
                s1 = b[((end - c->loop) >> 12) & 0xFFFF];
            else
                s1 = s0;
            /* FB Alpha scale: an 8-bit sample becomes s * 64 (cubic weights / 256) */
            {
                int s = ((s0 << 12) + (s1 - s0) * f) >> 6;
                accl[i] += s * vl;
                accr[i] += s * vr;
            }
            pos += adv;
        }
        c->pos = pos;
    }
}

zzc_u32 zzc_qs_stat(int i)
{
    if (i == 0) return g_writes;
    if (i == 1) return g_keyons;
    {   /* 2: channels playing */
        zzc_u32 n = 0; int k;
        for (k = 0; k < 16; k++) if (g_ch[k].key) n++;
        return n;
    }
}
