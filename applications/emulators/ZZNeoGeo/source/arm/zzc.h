#ifndef ZZC_H
#define ZZC_H
/*
 * zzc.h - internal interfaces of the ZZNeoGeo Core1 blob. ASCII only.
 *
 * The blob is four layers:
 *   1. platform  : zzc_entry.S, zzc_vectors.S, zzc_mmu.c, zzc_platform.c, zzc_main.c, zzc_video.c,
 *                  zzc_audio.c - the Core1 infrastructure of ZZCPS3 1.0, ZZCPS-2 1.0 and
 *                  ZZSystem16 1.0.
 *   2. machine   : zzn_burn.cpp (the FBNeo framework the driver uses), zzn_machine.cpp,
 *                  zzn_sound.c, zzc_rom.c.
 *   3. CPUs      : the Cyclone 68000 and the CZ80 behind FBNeo's interfaces (zzn_sek.cpp,
 *                  zzn_zet.cpp, port/), third_party/.
 *   4. fbneo/    : the Neo Geo driver of FBNeo, its YM2610 and timers, unmodified (see
 *                  fbneo/README.md); zzn_neo_palette.cpp and neo_sprite_func.h are written by
 *                  tools/neo_gen.py.
 * Game specifics (driver name, ROM files, timing, BIOS) come from the catalog entry selected at
 * ROM_BEGIN (g_zzc_game, zzc_catalog.c).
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
void    zzc_snd_rate_control(void);                  /* once per frame, zzn_sound.c */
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
extern zzc_u32 g_zzc_tim_pixel_hz;     /* zzc_main.c: screen timing the machine runs at (the */
extern zzc_u32 g_zzc_tim_htotal;       /* catalog's) */
extern zzc_u32 g_zzc_tim_vtotal;
void zzc_timing_select(void);          /* zzc_main.c: derive the frame period from g_zzc_game */

/* --- ROM store (zzc_rom.c) ------------------------------------------------------------------- */
void zzc_rom_begin(void);
int  zzc_rom_file_begin(zzc_u32 size, zzc_u32 hint);
int  zzc_rom_file_chunk(zzc_u32 offset, zzc_u32 length);
int  zzc_rom_file_end(void);
int  zzc_rom_commit(void);
int  zzc_rom_ready(void);
int  zzc_rom_entry_ok(zzc_u32 i);   /* entry i of the game's ROM list was received */
zzc_u32 zzc_crc32_update(zzc_u32 crc, const zzc_u8 *p, zzc_u32 n);

/* ROM store: every file of the set at its catalog "base" (zzc_rom.c) */
extern zzc_u8 *g_zzc_store;
void    zzc_diag_dump(zzc_u32 why); /* diagnostic dump into the staging window */

/* --- machine (zzn_machine.cpp) ------------------------------------------------------------- */
int  zzc_machine_init(void);        /* after a successful ROM commit; 0 = ok */
int  zzc_machine_reset(void);       /* board reset; 0 = ok */
/* one emulated frame, sound included. With fb != 0 the driver also draws the picture of this
   frame into fb (16-bit colours RRRRRGGGGGGBBBBB, lines contiguous): the Neo Geo driver draws it
   inside its frame, at the start of the vertical blank, as the hardware shows it. Returns the
   width drawn (304 or 320), 0 if no picture was drawn. */
zzc_u32 zzc_machine_frame(zzc_u16 *fb);
void zzc_machine_publish(void);     /* board diagnostics into the shared slots */
/* backup memory of the board: "put" keeps the bytes for the next board start (0 = taken),
   "get" copies the current ones (returns their number, 0 = none or more than max) */
int  zzc_machine_nv_put(const zzc_u8 *src, zzc_u32 len);
zzc_u32 zzc_machine_nv_get(zzc_u8 *dst, zzc_u32 max);
zzc_u32 zzc_video_last_cost(void);  /* PMU cycles of the last picture shown (draw, convert, clean) */

/* --- sound output (zzn_sound.c) ---------------------------------------------------------------- */
void    zzc_snd_reset(void);                       /* START: empty queue, nominal rate */
zzc_u32 zzc_snd_frame_samples(void);               /* samples the next frame must produce */
void    zzc_snd_queue(const zzc_s16 *stereo, zzc_u32 n);   /* the frame's samples, L,R interleaved */
void    zzc_snd_publish(void);
void zzc_audio_reset(void);
void zzc_audio_pump(void);

#define ZZC_FM_FIFO_SAMPLES 4096
extern zzc_s16 g_fm_fifo[ZZC_FM_FIFO_SAMPLES];     /* mono, or LEFT channel in stereo */
extern zzc_s16 g_fm_fifo_r[ZZC_FM_FIFO_SAMPLES];   /* RIGHT channel in stereo (same indices) */
zzc_u32 zzc_audio_channels(void);                  /* 1 or 2, set by zzc_audio_reset() */
extern zzc_u32 g_fm_wr, g_fm_rd;

/* --- video (zzc_video.c) --------------------------------------------------------------------- */
void zzc_video_reset(void);
/* the picture buffer to draw the next frame into, or 0 when no picture can be shown now (no
   buffer authorised by the 68k, video off) */
zzc_u16 *zzc_video_target(void);
/* show the picture the last frame drew (width 304 or 320) */
void zzc_video_present(zzc_u32 width);

#ifdef __cplusplus
}
#endif

#endif /* ZZC_H */
