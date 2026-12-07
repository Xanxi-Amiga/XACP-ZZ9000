/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ZZQ3_WIRE_H
#define ZZQ3_WIRE_H
#define ARM_BASE 0x00200000u
#define ARM_ENTRY 0x04900000u
#define ARM_MAIL 0x04B00000u
#define ARM_IO 0x06E00000u
#define IO_BYTES 65536u
#define NUM_PAK 9
#define NUM_FILES (NUM_PAK+1)
#define FOUR_SLOT NUM_PAK /* optional loose four.dm_68, not a PK3 */

/* B2 mailbox layout.  Little-endian 32-bit words at ARM_MAIL.
 *
 * Rule of the layout: one WRITER per 32-byte line (8 words).  The 68k reaches
 * this memory through Core0, which serves Zorro accesses through its own data
 * cache and writes whole dirty lines back; Core1 writes the same memory
 * through a non-cacheable mapping.  A line written by both sides can lose the
 * Core1 word when Core0 writes its older copy of the line back.  So:
 *   words   0..7    Core1   RPC request
 *   words   8..15   68k     RPC answer
 *   words  16..23   68k     run-time control (16-bit values only)
 *   words  32..63   68k     configuration, written before Core1 starts
 *   words  64..119  Core1   status, exit markers, fault record, statistics
 *   words 128..319  68k     input events
 *   words 512..767  Core1   error text
 * Run-time values that cross the bridge while both sides run are kept within
 * 16 bits: the 68k reads and writes a word as two 16-bit bus cycles.
 * REQ/ACK are toggles (only the low bit changes). */
enum {
    /* Core1 -> 68k, RPC request */
    REQ=0, OP, ARG0, ARG1, ARG2,
    /* 68k -> Core1, RPC answer */
    ACK=8, RESULT,
    /* 68k -> Core1, run time */
    STOP=16, CAPTURE_PENDING, INPUT_WR, INPUT_RESET, VIDEO_GRANT, AUDIO_RD, AUDIO_ERRORS,
    /* 68k -> Core1, before start */
    PAK_SIZE=32, /* NUM_FILES words: 32..41 */
    PRESENT_MODE=42, P96_ADDR, P96_PITCH, OPTIONS, P96_FORMAT, P96_SCALE,
    VID_WIDTH, P96_BUF1, P96_BUF2, AUDIO_ENABLE, CONFIG_ENABLE, GAME_JIT,
    BOTS_ENABLE, B1A_ABI, POST_MODE, OPTIONS2, MUSIC_MODE,
    /* Core1 -> 68k, status */
    BOOT=64, ENTRY_SEEN, CORE_PHASE, FAILURE, EXIT_SAFE, EXIT_DRAIN_RC, PARKED, RETURNED,
    POST_ENTERED=72, POST_DONE, POST_ALLOC, RESTORE, INPUT_RD, VIDEO_DONE, AUDIO_WR, AUDIO_READY,
    ERROR_LEN=80, ERROR_KIND, AUDIO_LATE, MUSIC_BYTES, MUSIC_TRACKS, MUSIC_MISSES, EXIT_STAGE, MAP_STRICT,
    FAULT_MARK=88, FAULT_PC, FAULT_FAR, FAULT_FSR, FAULT_SPSR, FAULT_LR, FAULT_SP, FAULT_R0,
    /* Core1 -> 68k, statistics under the PERF_SEQ generation */
    PERF_SEQ=96, PERF_FRAMES, PERF_GPU_US, PERF_COPY_US, PERF_RPC_US, PERF_FRAME_US,
    PERF_DRAW_US, PERF_TRIS, PERF_VERTS, PERF_DROPS, PERF_COPIED, PERF_DEFORM_US, PERF_VM_US, PERF_XFORMED, PERF_GEO_HITS, PERF_GEO_MISSES,
    FAULT_R1=112, FAULT_R2, FAULT_R3, FAULT_R12, FAULT_STK0, FAULT_STK1, FAULT_STK2, FAULT_STK3,
    /* 68k -> Core1, input events */
    INPUT_BASE=128,
    /* Core1 -> 68k, error text */
    ERROR_TEXT=512
};
enum { OP_READ=1, OP_PRINT, OP_FRAME, OP_BENCH_RESULT, OP_AUDIO_RESET,
       OP_FILE_OPEN, OP_FILE_CLOSE, OP_FILE_READ, OP_FILE_WRITE, OP_FILE_SEEK, OP_FILE_SIZE,
       /* B3: background music played by the 68k side (MP3 decoded by Core0, as in the ZZQuake launchers).
          OP_MUSIC_PLAY   ARG0 = bytes in the staging buffer: "intro\0loop\0"; result 1 = the host plays it
          OP_MUSIC_STOP   no argument
          OP_MUSIC_VOLUME ARG0 = 0..256 */
       OP_MUSIC_PLAY, OP_MUSIC_STOP, OP_MUSIC_VOLUME };
#define MUSIC_NAME_MAX 64u            /* one track name with its NUL (MAX_QPATH) */
#define MUSIC_MODE_ENGINE 0u          /* the engine mixes the WAV tracks of the paks (B2b) */
#define MUSIC_MODE_MP3 1u             /* host MP3 only: no MP3 file, no music */
#define MUSIC_MODE_MP3_OR_WAV 2u      /* host MP3 when the file exists, else the WAV track */
#define MUSIC_MODE_OFF 3u             /* MUSIC=NONE: no music, no request to the launcher */
#define B1A_ABI_MAGIC 0x42330001u /* B3 matching host/blob */
#define EXIT_SAFE_MAGIC 0x53414645u
#define ERROR_TEXT_BYTES 1024u
#define ERROR_SYS_FATAL 0x100u
#define PHASE_INIT 1u
#define PHASE_RUNNING 2u
#define PHASE_EXIT 3u
#define INPUT_COUNT 64u
#define INPUT_KEY 1u
#define INPUT_CHAR 2u
#define INPUT_MOUSE 3u
/* ARM exception record (core/vectors.S) */
#define FAULT_UNDEF 0xBADB00DDu
#define FAULT_PABT  0xBADB00AFu
#define FAULT_DABT  0xBADD0DABu
#define FAULT_NESTED 0xBAD2BAD2u

/* PCM transport: a ring of whole blocks in the PCM window reserved by
   ZZQuake/ZZQuakeGL (ARM 0x04B80000).  Samples are stereo signed 16-bit,
   stored BIG-endian so that the 68k copies a block without any conversion.
   AUDIO_WR (Core1) and AUDIO_RD (68k) count blocks modulo 65536. */
#define AUDIO_RATE 22050u
#define AUDIO_BLOCK 512u
#define AUDIO_SLOTS 16u
#define AUDIO_ADDR 0x04B80000u /* ZZQuakeGL reserved PCM window */
#define AUDIO_BYTES (AUDIO_BLOCK*4u)
#define AUDIO_RING_BYTES (AUDIO_SLOTS*AUDIO_BYTES)
#define AUDIO_TARGET 6u /* blocks kept ahead of the 68k read position (139 ms) */
#define CFG_LIMIT (256u*1024u)
#define CFG_COUNT 4u
#define CFG_READ 0u
#define CFG_WRITE 1u
#define CFG_APPEND 2u
#define B1_MAIL_LAST (ERROR_TEXT+ERROR_TEXT_BYTES/4u-1u)
typedef char b2_paks_fit[(PAK_SIZE+NUM_FILES<=PRESENT_MODE)?1:-1];
typedef char b2_cfg_fits[(OPTIONS2<BOOT)?1:-1];
typedef char b2_stat_fits[(MAP_STRICT<FAULT_MARK && FAULT_R0<PERF_SEQ && PERF_GEO_MISSES<FAULT_R1 && FAULT_STK3<INPUT_BASE)?1:-1];
typedef char b1a_input_fits[(INPUT_BASE+INPUT_COUNT*3u<=ERROR_TEXT)?1:-1];
/* Mailbox remains inside the established 4 KiB Q1/Q2 shared window. */
typedef char b1_mail_fits[(B1_MAIL_LAST*4u+4u<=0x1000u)?1:-1];
typedef char b1_pcm_fits[(AUDIO_ADDR+AUDIO_RING_BYTES<=0x04C00000u)?1:-1];
/* core/zzquake_entry.S and core/vectors.S use these word indexes as numbers */
typedef char b2_asm_idx[(ENTRY_SEEN==65 && PARKED==70 && RETURNED==71 && RESTORE==75 && FAILURE==67
                         && FAULT_MARK==88 && FAULT_R1==112 && EXIT_STAGE==86)?1:-1];

#define RETURN_MAGIC 0xC0DEBAD1u
#define BOOT_MAGIC 0x51333541u
#define PRESENT_WINDOW 0u
#define PRESENT_P96 1u
#define PRESENT_NONE 2u
#define OPT_DEFER 1u
#define OPT_SYNC 2u
#define OPT_SCALAR 4u
#define OPT_SINGLE 8u
#define OPT_NOSNAP 16u
#define OPT_INDEXED 32u
#define OPT_PROFILE 64u
#define OPT_FIRETRACE 128u
#define OPT_TIMEDEMO 256u
#define OPT_DEMO 512u
#define OPT_BULK 1024u
#define OPT_RING32 2048u
#define OPT_PIPE 4096u
#define OPT_NORMAL 8192u      /* NORMAL profile (named DREAMCAST up to B3d) */
#define OPT_FAST 16384u
#define OPT_OLDSTATS 32768u
#define OPT_CULL 65536u
#define OPT_BOXFIT 131072u
#define OPT_NOBURST 262144u
#define OPT_NOSTAGECACHE 524288u
#define OPT_OLDVM 1048576u
#define OPT_VMPROFILE 2097152u
#define OPT_NOGEOMFAST 4194304u
#define OPT_LOD2 8388608u
#define OPT_NEONCOPY 16777216u
#define OPT_DMACOPY 33554432u
#define OPT_JIT 67108864u
#define OPT_DESCCACHE 134217728u
#define OPT_PLANEFAST 268435456u
/* OPTIONS2: B2 switches (diagnostic fall-backs) */
#define OPT2_LEGACYMAP 1u   /* B1d translation table: every section mapped */
#define OPT2_NOMUSICCACHE 2u /* stream the music through RPC as B1d did */
#define OPT2_ZONE48 4u       /* 48 MiB main zone as B1d (default since B2a: the 24 MiB the command line asks for) */
#define OPT2_SHOWFPS 8u      /* 1.0: +set cg_drawfps 1 */
#define OPT2_NOSHOWFPS 16u   /* 1.0: +set cg_drawfps 0 (neither: the saved value) */
#define OPT2_MAXFPS_SHIFT 8u /* 1.0: bits 8..15 = MAXFPS=n (10..125); 0 = com_maxfps 85, the engine default */
#define ENTRY_MAGIC 0x5133454Eu
#define PARK_MAGIC 0x5133504Bu
#define POST_MAGIC_IN 0xC1EAB001u
#define POST_MAGIC_OUT 0xC1EAB002u
extern unsigned q3_width;
#define Q3_W q3_width
#define Q3_H (q3_width*3u/4u)
/* B3e: 800 x 600 is drawn by its own blob (zzq3_800.bin, core/gpu.c built with ZZQ3_GEO800) */
static inline int q3_width_ok(unsigned w) { return w==320u || w==640u || w==800u; }
#define P96_LOW 0x00200000u
#define P96_HIGH 0x04500000u
/* Formats are protocol values, not Picasso96 enum values. */
#define OUT_ARGB32 1u
#define OUT_RGB565_BE 2u
#define OUT_RGB565_LE 3u
static inline unsigned p96_bpp(unsigned fmt) {
    return fmt==OUT_ARGB32 ? 4u : (fmt==OUT_RGB565_BE || fmt==OUT_RGB565_LE ? 2u : 0u);
}
static inline int p96_grant_ok(unsigned addr,unsigned pitch,unsigned fmt,unsigned scale,unsigned w) {
    unsigned bpp=p96_bpp(fmt);
    return q3_width_ok(w) && bpp && (scale==1u || scale==2u) && addr>=P96_LOW && addr<P96_HIGH && !(addr&3u)
        && pitch>=w*scale*bpp && pitch<=4096u && !(pitch&3u)
        && (w*3u/4u)*scale*pitch<=P96_HIGH-addr;
}
#endif
