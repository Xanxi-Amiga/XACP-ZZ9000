/*
 * zzc_limiter.h - look-ahead peak limiter of the sound output. See zzc_limiter.c.
 * Plain C types only: the file is also built natively by tests/limiter_test.c.
 * ASCII only.
 */
#ifndef ZZC_LIMITER_H
#define ZZC_LIMITER_H

#ifdef __cplusplus
extern "C" {
#endif

#define ZZC_LIM_LOOKAHEAD  32        /* samples the sound is delayed by, minus one */
#define ZZC_LIM_ONE        65536u    /* gain 1.0 */
#define ZZC_LIM_CEILING    32767     /* the output never goes past this value */

void         zzc_lim_reset(void);
/* One stereo sample in (any size), one out: the sample of ZZC_LIM_LOOKAHEAD - 1 calls earlier,
   unchanged while nothing is over the ceiling, scaled down otherwise. */
void         zzc_lim_process(int *l, int *r);
/* 0: output samples scaled down, 1: times the limiter started, 2: lowest gain used (65536 = 1.0) */
unsigned int zzc_lim_stat(int i);

#ifdef __cplusplus
}
#endif

#endif
