/*
 * limiter_test.c - native test of arm/zzc_limiter.c. Built and run by
 * tests/run_host_test.sh with the host compiler.
 *
 * Checks: (1) below the ceiling the samples go through unchanged, L - 1 samples later;
 * (2) whatever comes in, nothing above the ceiling comes out; (3) after a loud passage the limiter
 * goes back to an exact pass-through; (4) a steady tone 2.65 times too loud comes out as a clean
 * tone at the ceiling (figures printed next to those of a plain clip).
 * ASCII only.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../arm/zzc_limiter.h"

#define D (ZZC_LIM_LOOKAHEAD - 1)

static unsigned int g_seed = 12345u;
static int rnd(int amp)                       /* uniform in -amp..amp */
{
    g_seed = g_seed * 1664525u + 1013904223u;
    return (int)((g_seed >> 8) % (unsigned int)(2 * amp + 1)) - amp;
}

static int g_fail;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); g_fail++; } } while (0)

/* feed n samples from gen(), return the largest |output| */
typedef void (*gen_t)(long i, int *l, int *r);
static long run_bound(const char *name, gen_t gen, long n)
{
    long i, worst = 0;
    zzc_lim_reset();
    for (i = 0; i < n; i++) {
        int l, r;
        gen(i, &l, &r);
        zzc_lim_process(&l, &r);
        if (labs((long)l) > worst) worst = labs((long)l);
        if (labs((long)r) > worst) worst = labs((long)r);
    }
    printf("limiter: %-28s %8ld samples, largest output %5ld, scaled %7u, starts %5u, lowest gain %5.1f %%\n",
           name, n, worst, zzc_lim_stat(0), zzc_lim_stat(1), zzc_lim_stat(2) * 100.0 / 65536.0);
    CHECK(worst <= ZZC_LIM_CEILING, "%s: output %ld above the ceiling", name, worst);
    return worst;
}

static void gen_noise(long i, int *l, int *r)   { (void)i; *l = rnd(300000); *r = rnd(300000); }
static void gen_spikes(long i, int *l, int *r)  { *l = rnd(8000); *r = rnd(8000); if ((i % 997) == 0) *l = (i & 1) ? 500000 : -500000; if ((i % 1499) == 0) *r = rnd(400000); }
static void gen_step(long i, int *l, int *r)    { int v = ((i / 5000) & 1) ? 250000 : 0; *l = v; *r = -v; }
static void gen_altern(long i, int *l, int *r)  { *l = (i & 1) ? 200000 : -200000; *r = (i & 1) ? -32768 : 32768; }
static void gen_burst(long i, int *l, int *r)   { double a = ((i / 11025) & 1) ? 86954.0 : 20000.0; int v = (int)lrint(a * sin(2.0 * M_PI * 440.0 * (double)i / 22050.0)); *l = v; *r = v / 3; }
static void gen_onehot(long i, int *l, int *r)  { *l = rnd(1000); *r = (int)lrint(120000.0 * sin(2.0 * M_PI * 60.0 * (double)i / 22050.0)); }
static void gen_edge(long i, int *l, int *r)    { *l = (i % 3 == 0) ? 32768 : 32767; *r = (i % 5 == 0) ? -32768 : -32767; }

int main(void)
{
    long i;

    /* (1) pass-through: in-range noise comes out identical, D samples later */
    {
        static int hl[2000000], hr[2000000];
        long n = 2000000, bad = 0;
        zzc_lim_reset();
        for (i = 0; i < n; i++) {
            int l = rnd(32767), r = rnd(32767);
            hl[i] = l; hr[i] = r;
            zzc_lim_process(&l, &r);
            if (i < D) { if (l != 0 || r != 0) bad++; }
            else if (l != hl[i - D] || r != hr[i - D]) bad++;
        }
        printf("limiter: pass-through, %ld samples within +/-32767: %ld differences, scaled %u\n", n, bad, zzc_lim_stat(0));
        CHECK(bad == 0 && zzc_lim_stat(0) == 0u && zzc_lim_stat(1) == 0u, "pass-through is not exact");
    }

    /* (2) nothing above the ceiling, whatever the input */
    run_bound("noise +/-300000", gen_noise, 3000000);
    run_bound("spikes +/-500000", gen_spikes, 3000000);
    run_bound("steps 0 / 250000", gen_step, 1000000);
    run_bound("alternating +/-200000", gen_altern, 1000000);
    run_bound("440 Hz bursts at 86954", gen_burst, 2000000);
    run_bound("one channel hot, 60 Hz", gen_onehot, 2000000);
    run_bound("just over: 32768", gen_edge, 1000000);

    /* (3) back to an exact pass-through after a loud passage */
    {
        static int hl[60000], hr[60000];
        long n = 60000, first_exact = -1, bad_after = 0;
        zzc_lim_reset();
        for (i = 0; i < n; i++) {
            int l, r;
            if (i < 2000) { l = (int)lrint(89004.0 * sin(2.0 * M_PI * 300.0 * (double)i / 22050.0)); r = l; }
            else { l = rnd(30000); r = rnd(30000); }
            hl[i] = l; hr[i] = r;
            zzc_lim_process(&l, &r);
            if (i >= 2000 + D) {
                int same = (l == hl[i - D] && r == hr[i - D]);
                if (same && first_exact < 0) first_exact = i;
                if (first_exact >= 0 && i > first_exact + 16000 && !same) bad_after++;
            }
        }
        {   /* the last sample scaled, from the count of scaled samples: all of them are contiguous here */
            unsigned int scaled = zzc_lim_stat(0);
            printf("limiter: recovery after a 2000-sample passage at 89004: %u samples scaled in all (%.0f ms after the end), "
                   "exact again from then on: %s\n", scaled, ((double)scaled - 2000.0) * 1000.0 / 22050.0,
                   bad_after == 0 ? "yes" : "NO");
            CHECK(bad_after == 0 && scaled < 2000u + 16000u, "the limiter does not return to an exact pass-through");
        }
    }

    /* (4) a steady 1 kHz tone 2.65 times too loud: level and purity, limiter against a plain clip */
    {
        long n = 44100, k0 = 22050;
        double sxx = 0, sxy_l = 0, syy_l = 0, sxy_c = 0, syy_c = 0, peak_l = 0;
        static double ref[44100], outl[44100], outc[44100];
        zzc_lim_reset();
        for (i = 0; i < n; i++) {
            double x = 86954.0 * sin(2.0 * M_PI * 1000.0 * (double)i / 22050.0);
            int l = (int)lrint(x), r = l, c = l;
            zzc_lim_process(&l, &r);
            if (c > 32767) c = 32767;
            if (c < -32768) c = -32768;
            ref[i] = x; outc[i] = c; outl[i] = l;
        }
        for (i = k0; i < n; i++) {
            double x = ref[i - D], yl = outl[i], yc = outc[i - D];
            sxx += x * x; sxy_l += x * yl; syy_l += yl * yl; sxy_c += x * yc; syy_c += yc * yc;
            if (fabs(yl) > peak_l) peak_l = fabs(yl);
        }
        {
            double gl = sxy_l / sxx, gc = sxy_c / sxx;
            double dl = sqrt(fabs(syy_l - gl * gl * sxx) / syy_l), dc = sqrt(fabs(syy_c - gc * gc * sxx) / syy_c);
            printf("limiter: steady 1 kHz at 86954: limiter peak %.0f, part that is not the tone %.2f %%; plain clip %.2f %%\n",
                   peak_l, dl * 100.0, dc * 100.0);
            CHECK(peak_l <= 32767.0 && peak_l >= 0.97 * 32767.0, "steady tone: peak %.0f", peak_l);
            CHECK(dl < 0.01 && dc > 0.20, "steady tone: distortion %.4f (clip %.4f)", dl, dc);
        }
    }

    printf(g_fail ? "LIMITER TEST: FAIL (%d)\n" : "LIMITER TEST: PASS\n", g_fail);
    return g_fail ? 1 : 0;
}
