/*
 * zzc_limiter.c - look-ahead peak limiter of the sound output.
 *
 * Why. The QSound mix of some games goes far past 16 bits (Super Puzzle Fighter II Turbo: about
 * 3 times full scale). Lowering the level of every game to make room would make all of them
 * quiet; instead the level stays at 100 % and the peaks alone are turned down, for the time they
 * last.
 *
 * What it does. The sound is delayed by ZZC_LIM_LOOKAHEAD - 1 samples (1.4 ms at 22050 Hz). For
 * every incoming sample the gain it needs is computed (1.0, or ceiling / peak when it is over the
 * ceiling). That gain is released slowly (each sample covers 1/2048 of the way back to 1.0, about
 * 93 ms), its minimum is taken over the last L samples and the minimum is averaged over L samples.
 * The delayed sample is multiplied by that average.
 * Release time, compared on steady tones 2.65 times over the ceiling (part of the output that is
 * not the tone; a plain clip gives 28 %): 46 ms -> 2.0 % at 100 Hz and 4.4 % at 60 Hz; 93 ms ->
 * 1.2 % and 2.7 %; 186 ms -> 0.65 % and 1.5 %; 0.3 % or less from 200 Hz up in all three. 93 ms
 * keeps the music from staying low for long after a loud effect.
 *
 * Why the output cannot pass the ceiling. With r[n] the released gain, m[n] = min r[n-L+1..n] and
 * s[n] = mean m[n-L+1..n], the sample played at time n is x[n-L+1]. Every m[k] in the mean has
 * r[n-L+1] in its window, so s[n] <= r[n-L+1] <= ceiling / |x[n-L+1]|. Both channels share the
 * gain, computed from the larger of the two.
 *
 * Nothing over the ceiling for 2 L samples: the gain is exactly 1.0 and the samples go through
 * untouched (same values, 1.4 ms later): a game that never passes 16 bits is not altered.
 *
 * Plain C types only (also built natively by tests/limiter_test.c). ASCII only.
 */
#include "zzc_limiter.h"

#define L        ZZC_LIM_LOOKAHEAD
#define ONE      ZZC_LIM_ONE
#define REL_SH   11                  /* release: 1/2048 of the remaining way per sample */

static int          g_dl[L], g_dr[L];    /* the sound, last L samples */
static unsigned int g_r[L];              /* released gain of the last L samples */
static unsigned int g_m[L];              /* window minimum of the last L samples */
static unsigned int g_pos;
static unsigned int g_rel;               /* released gain of the previous sample */
static unsigned int g_sum;               /* sum of g_m[] */
static unsigned int g_tail;              /* samples to go before every stored gain is 1.0 again */
static unsigned int g_stat_scaled, g_stat_starts, g_stat_min;

void zzc_lim_reset(void)
{
    unsigned int i;
    for (i = 0; i < L; i++) {
        g_dl[i] = g_dr[i] = 0;
        g_r[i] = g_m[i] = ONE;
    }
    g_pos = 0;
    g_rel = ONE;
    g_sum = L * ONE;
    g_tail = 0;
    g_stat_scaled = g_stat_starts = 0;
    g_stat_min = ONE;
}

void zzc_lim_process(int *l, int *r)
{
    int          xl = *l, xr = *r;
    unsigned int al = (unsigned int)(xl < 0 ? -xl : xl);
    unsigned int ar = (unsigned int)(xr < 0 ? -xr : xr);
    unsigned int pk = al > ar ? al : ar;
    unsigned int p = g_pos, q = (p + 1u) % L;
    unsigned int req, rel, gr, m, s, i;
    int          yl, yr;

    g_dl[p] = xl;
    g_dr[p] = xr;
    yl = g_dl[q];                        /* x[n - L + 1] */
    yr = g_dr[q];
    g_pos = q;

    if (pk <= (unsigned int)ZZC_LIM_CEILING && g_tail == 0u) {
        *l = yl;                         /* idle: every stored gain is 1.0 */
        *r = yr;
        return;
    }

    if (g_tail == 0u)
        g_stat_starts++;

    /* gain this sample needs; 32767 * 65536 fits in 32 bits */
    req = (pk > (unsigned int)ZZC_LIM_CEILING) ? ((unsigned int)ZZC_LIM_CEILING * ONE) / pk : ONE;
    rel = g_rel + ((ONE - g_rel) >> REL_SH) + 1u;
    if (rel > ONE) rel = ONE;
    gr = req < rel ? req : rel;
    g_rel = gr;
    g_r[p] = gr;

    m = g_r[0];
    for (i = 1; i < L; i++)
        if (g_r[i] < m) m = g_r[i];
    g_sum += m;
    g_sum -= g_m[p];
    g_m[p] = m;
    s = g_sum / L;

    if (gr < ONE)
        g_tail = 2u * L + 2u;            /* g_r[] is all 1.0 after L samples, g_m[] after 2 L */
    else
        g_tail--;

    if (s < ONE) {
        yl = (int)(((long long)yl * (long long)s) >> 16);
        yr = (int)(((long long)yr * (long long)s) >> 16);
        g_stat_scaled++;
        if (s < g_stat_min) g_stat_min = s;
    }
    *l = yl;
    *r = yr;
}

unsigned int zzc_lim_stat(int i)
{
    if (i == 0) return g_stat_scaled;
    if (i == 1) return g_stat_starts;
    return g_stat_min;
}
