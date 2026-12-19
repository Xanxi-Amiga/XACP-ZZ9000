#ifndef ZZC_H
#define ZZC_H
/*
 * zzc.h - internal interfaces of the ZZSystem16 Core1 blob. ASCII only.
 *
 * The blob is three layers:
 *   1. platform  : zzc_entry.S, zzc_vectors.S, zzc_mmu.c, zzc_platform.c, zzc_main.c, zzc_video.c,
 *                  zzc_audio.c - the ZZCPS-2 1.0 Core1 infrastructure.
 *   2. machine   : zzc_burn.cpp (68000 bus on Cyclone), zzs_zet.cpp (Z80 on CZ80), zzs_burnlib.cpp
 *                  (the FB Alpha framework the driver uses), zzs_machine.cpp, zzs_sound.c, zzc_rom.c.
 *   3. fba/      : the System 16 and 18 drivers of FB Alpha 2012, unmodified (see fba/README.md).
 * Game specifics (driver name, ROM files, clocks, timing, DIPs) come from the catalog entry
 * selected at ROM_BEGIN (g_zzc_game, zzc_catalog.c).
 */
#include <stddef.h>
#include "zzc_shared.h"
#include "zzc_catalog.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char  zzc_u8;
typedef unsigned short zzc_u16;
typedef signed short   zzc_s16;
typedef unsigned int   zzc_u32;
typedef signed int     zzc_s32;
typedef unsigned long long zzc_u64;

#define ZZC_SH(i) (((volatile zzc_u32 *)ZZC_ARM_SHARED)[(i)])

/* --- platform ------------------------------------------------------------------------------ */
void    zzc_pmu_enable(void);                        /* zzc_mmu.c */
#define ZZC_PMU_NEV 6            /* instructions, branch misses, L1D refills, L1I refills, D stall, I stall */
void    zzc_pmu_events(zzc_u32 *v);                  /* reads the ZZC_PMU_NEV event counters */
zzc_u32 zzc_mmu_par(zzc_u32 addr);                   /* hardware translation of addr (PAR) */
zzc_u32 zzc_l2_enabled(void);
extern int g_zzc_l2_fix;
zzc_u32 zzc_actlr_one_way(int on);                   /* ACTLR bit 8, returns the new ACTLR */
void    zzc_snd_rate_control(void);                  /* once per frame, zzs_sound.c */
void    zzc_snd_push_silence(zzc_u32 n);             /* queue n silent samples (pause) */
zzc_u32 zzc_audio_ring_used(void);                   /* bytes queued in the PCM ring, zzc_audio.c */
int     zzc_audio_ahi_started(void);                 /* AHI has read the ring since PCM_ENABLE */
void    zzc_vlock_poll(void);                        /* zzc_main.c: watch the PAN acknowledges */
extern zzc_u32 g_zzc_frame_no;                       /* zzc_main.c: frames run since START */
zzc_u32 zzc_pmu_cycles(void);
void    mmu_init(void);
void    mmu_set_wbwa(zzc_u32 addr, zzc_u32 len);
zzc_u32 mmu_get_desc(zzc_u32 addr);
void    dcache_clean_range(void *addr, zzc_u32 len);
void    dcache_inval_range(void *addr, zzc_u32 len);
void    zz_install_vectors(void);
void    zzc_fatal(zzc_u32 error, zzc_u32 aux);       /* STATUS = ERROR, keeps serving commands */

#define ZZC_PMU_HZ            666666687u
#define ZZC_PMU_PER_US        666u

/* --- the selected game ---------------------------------------------------------------------- */
extern const zzc_game_t *g_zzc_game;   /* zzc_rom.c: catalog entry chosen by ROM_BEGIN */
extern zzc_u32 g_zzc_pace_period;      /* zzc_main.c: PMU cycles per emulated frame */
extern zzc_u32 g_zzc_tim_pixel_hz;     /* zzc_main.c: screen timing the machine runs at: the */
extern zzc_u32 g_zzc_tim_htotal;       /* catalog's, or the System 18 board's 57.23 Hz when */
extern zzc_u32 g_zzc_tim_vtotal;       /* ZZC_RUNF_S18_57HZ is set */
extern zzc_u32 g_zzc_s18_rate_x100;    /* zzc_main.c: System 18 frames per second x 100 (6000, 5723) */
void zzc_timing_select(void);          /* zzc_main.c: derive the frame period from g_zzc_game */

/* --- ROM store (zzc_rom.c) ------------------------------------------------------------------- */
void zzc_rom_begin(void);
int  zzc_rom_file_begin(zzc_u32 size, zzc_u32 hint);
int  zzc_rom_file_chunk(zzc_u32 offset, zzc_u32 length);
int  zzc_rom_file_end(void);
int  zzc_rom_commit(void);
int  zzc_rom_ready(void);
zzc_u32 zzc_crc32_update(zzc_u32 crc, const zzc_u8 *p, zzc_u32 n);

/* ROM store: every file of the set at its catalog "base" (zzc_rom.c) */
extern zzc_u8 *g_zzc_store;
void    zzc_diag_dump(zzc_u32 why); /* diagnostic dump into the staging window */

/* --- machine (zzs_machine.cpp) ------------------------------------------------------------- */
int  zzc_machine_init(void);        /* after a successful ROM commit; 0 = ok */
int  zzc_machine_reset(void);       /* board reset; 0 = ok */
void zzc_machine_frame(void);       /* one emulated frame, sound included */
void zzc_machine_draw(zzc_u16 *index_fb);   /* compose the board's picture into INDEX16 */
const zzc_u32 *zzc_machine_palette(void);   /* ZZC_PAL_ENTRIES entries, 0xFFRRGGBB */
void zzc_machine_publish(void);     /* board diagnostics into the shared slots */
zzc_u32 zzc_machine_take_obj_cycles(void);  /* PMU cycles spent on sprites since last call (0: not split) */
zzc_u32 zzc_machine_take_pal_cycles(void);
zzc_u32 zzc_machine_take_m68k_cycles_pmu(void);
#define ZZC_PAL_ENTRIES   0x2000u   /* INDEX16 values are masked with ZZC_PAL_ENTRIES - 1 */

/* --- sound output (zzs_sound.c) ---------------------------------------------------------------- */
void    zzc_snd_reset(void);                       /* START: empty queue, nominal rate */
zzc_u32 zzc_snd_frame_samples(void);               /* samples the next frame must produce */
void    zzc_snd_queue(const zzc_s16 *stereo, zzc_u32 n);   /* the frame's samples, L,R interleaved */
void    zzc_snd_publish(void);
extern zzc_u64 g_zzc_prof_z80;                     /* PMU cycles spent in the Z80 (zzs_zet.cpp) */
extern zzc_u64 g_zzc_prof_upd;                     /* PMU cycles spent in the UPD7759 output (zzs_upd7759.cpp) */
void zzc_audio_reset(void);
void zzc_audio_pump(void);

#define ZZC_FM_FIFO_SAMPLES 4096
extern zzc_s16 g_fm_fifo[ZZC_FM_FIFO_SAMPLES];     /* mono, or LEFT channel in stereo */
extern zzc_s16 g_fm_fifo_r[ZZC_FM_FIFO_SAMPLES];   /* RIGHT channel in stereo (same indices) */
zzc_u32 zzc_audio_channels(void);                  /* 1 or 2, set by zzc_audio_reset() */
extern zzc_u32 g_fm_wr, g_fm_rd;

/* --- video (zzc_video.c) --------------------------------------------------------------------- */
void zzc_video_reset(void);
void zzc_video_present(void);

#ifdef __cplusplus
}
#endif

#endif /* ZZC_H */
