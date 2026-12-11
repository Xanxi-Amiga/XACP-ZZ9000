#ifndef ZZC_SHARED_H
#define ZZC_SHARED_H

/*
 * zzc_shared.h - ZZCPS-2 shared contract between the Amiga launcher and the Core1 blob
 * (the ZZCPS-1 1.0 contract with the CPS-2 additions marked ZZCPS-2).
 *
 * ONE header for BOTH sides. The shared block is an array of 32-bit slots; every field is
 * addressed by its slot INDEX, never by a struct member, so the 68k launcher and the ARM blob
 * cannot disagree about an offset.
 *
 *   ARM : ZZC_SH(i)            -> volatile u32 lvalue (little-endian, Normal Non-Cacheable)
 *   68k : rd32(shared, i * 4)  -> byte-swapped 16-bit halves, as in ZZRastan
 *
 * Derived from the ZZStrider 1.0 contract (itself from ZZRastan 1.0). Slots 2, 8, 26, 27 and 28
 * are the ARM exception-vector ABI and MUST keep these indices (zzc_vectors.S hard-codes them).
 * Since ZZCPS-1: the game is chosen at run time from the catalog (zzc_catalog.h), ROM files
 * are recognised by their content, the private memory moved to the XACP v1.7/v1.8 Core1 arena,
 * and the input, sound and EEPROM interfaces are sized for the whole catalog.
 *
 * ASCII only. Valid C89 and C++.
 */

#define ZZC_MAGIC            0x5A435032UL   /* 'ZCP2' - ZZCPS-2 (ZZCPS-1 is 'ZCPS'): neither launcher
                                               accepts the other's blob */
#define ZZC_VERSION          0x00C20000UL

/* ------------------------------------------------------------------------------------------
 * Memory plan - firmware XX19d-RIX, XACP v1.8.   See docs/MEMORY_MAP.md for the audit.
 *
 *   fb  = board + 0x00010000 (Amiga side)        ARM physical = 0x00200000 + fb-relative offset
 *
 * Zorro-visible (the 68k may write these through the fb window) - unchanged from ZZStrider 1.0:
 *   ARM 0x04500000..0x046F0000  blob            fb+0x04300000   Core1: WB/WA
 *   ARM 0x04700000..0x04700FE0  shared slots    fb+0x04500000   Core1: Non-Cacheable
 *   ARM 0x04B00000..0x04B10000  ROM chunk stage fb+0x04900000   Core1: Non-Cacheable
 *   ARM 0x05700000..0x05780000  PCM ring        fb+0x05500000   Core1: Non-Cacheable
 * ARM-private: the Core1 application arena of XACP v1.7, kept by v1.8 (sdk/xacp_memory_map_v1_7.h
 * XACP_ARM_LARGE_CORE1_BASE..END, 248 MiB). Not reachable from Zorro; the 4 MiB guard at
 * 0x3F800000 and the hardware reserve at 0x3FC00000 are left UNMAPPED (any access faults).
 *   ARM 0x30000000..0x31000000  BSS + private stack                         WB/WA
 *   ARM 0x31000000..0x32000000  newlib heap (sbrk)                          WB/WA
 *   ARM 0x32000000..0x33000000  CPS-1 work memory (BurnMalloc arena)        WB/WA
 *   ARM 0x33000000..0x33800000  incoming ROM file (identified when complete) WB/WA
 *   ARM 0x34000000..0x37200000  decoded ROM store                           WB/WA
 *        +0x00000000 tiles 32 MiB
 *        +0x02000000 68000 program 4 MiB
 *        +0x02400000 Z80 1 MiB (the files, then the data and opcode views)
 *        +0x02500000 MSM6295 samples 1 MiB (CPS-1 sound board)
 *        +0x02600000 QSound samples 8 MiB
 *        +0x02E00000 68000 program decrypted (opcodes) 4 MiB
 *   ARM 0x37200000..0x3F800000  not used
 * ------------------------------------------------------------------------------------------ */
#define ZZC_ARM_FB_PHYS      0x00200000UL

#define ZZC_ARM_BLOB         0x04500000UL
#define ZZC_ARM_BLOB_END     0x046F0000UL
#define ZZC_ARM_SHARED       0x04700000UL
#define ZZC_ARM_STAGE        0x04B00000UL
#define ZZC_ARM_PCM          0x05700000UL

#define ZZC_FB_BLOB          0x04300000UL
#define ZZC_FB_SHARED        0x04500000UL
#define ZZC_FB_STAGE         0x04900000UL
#define ZZC_FB_PCM           0x05500000UL

#define ZZC_BLOB_MAX         0x001F0000UL   /* blob must end below the shared section */
#define ZZC_SHARED_LIMIT     0x00000FE0UL   /* firmware forensic marker lives at 0x04700FE0 */
#define ZZC_STAGE_CHUNK      0x00010000UL   /* 64 KiB per ROM chunk */
#define ZZC_PCM_SIZE         0x00080000UL   /* 512 KiB ring */
#define ZZC_PCM_RATE         22050UL

#define ZZC_ARM_ARENA_BASE   0x30000000UL   /* XACP_ARM_LARGE_CORE1_BASE */
#define ZZC_ARM_ARENA_LIMIT  0x3F800000UL   /* XACP_ARM_LARGE_CORE1_END = guard base */
#define ZZC_ARM_BSS          0x30000000UL
#define ZZC_ARM_BSS_END      0x31000000UL
#define ZZC_ARM_SBRK         0x31000000UL
#define ZZC_ARM_SBRK_END     0x32000000UL
#define ZZC_ARM_ARENA        0x32000000UL   /* BurnMalloc */
#define ZZC_ARM_ARENA_END    0x33000000UL
#define ZZC_ARM_INCOMING     0x33000000UL
#define ZZC_ARM_INCOMING_END 0x33800000UL
#define ZZC_ARM_ROMSTORE     0x34000000UL
#define ZZC_ARM_ROMSTORE_END 0x37200000UL   /* tiles 32 MiB (MvC, SFA3, X-Men...) */
#define ZZC_STORE_GFX        (ZZC_ARM_ROMSTORE + 0x00000000UL)
#define ZZC_STORE_GFX_MAX    0x02000000UL   /* 32 MiB */
#define ZZC_STORE_PRG        (ZZC_ARM_ROMSTORE + 0x02000000UL)
#define ZZC_STORE_PRG_MAX    0x00400000UL
#define ZZC_STORE_Z80        (ZZC_ARM_ROMSTORE + 0x02400000UL)
#define ZZC_STORE_Z80_MAX    0x00100000UL
#define ZZC_STORE_Z80_FILES  0x00080000UL   /* the files (up to 0x40000), views from 0x80000 */
#define ZZC_STORE_OKI        (ZZC_ARM_ROMSTORE + 0x02500000UL)
#define ZZC_STORE_OKI_MAX    0x00100000UL
#define ZZC_STORE_QS         (ZZC_ARM_ROMSTORE + 0x02600000UL)
#define ZZC_STORE_QS_MAX     0x00800000UL
#define ZZC_STORE_CODE       (ZZC_ARM_ROMSTORE + 0x02E00000UL)   /* ZZCPS-2: 68000 opcodes, decrypted */
#define ZZC_STORE_CODE_MAX   0x00400000UL
#define ZZC_STAR_SIZE        0x00002000UL   /* 2 star fields x 0x1000 bytes, after the tiles */
#define ZZC_ROM_FILE_MAX     (ZZC_ARM_INCOMING_END - ZZC_ARM_INCOMING)   /* 8 MiB (largest CPS-1 file: 2 MiB) */

#define ZZC_REG_ARM_RUN_HI   0x0090
#define ZZC_REG_ARM_RUN_LO   0x0092

/* Native CPS-1 picture and the Picasso96 screen the launcher opens for it. */
#define ZZC_SRC_W            384
#define ZZC_SRC_H            224
#define ZZC_SCREEN_W         640
#define ZZC_SCREEN_H         480

/* ------------------------------------------------------------------------------------------
 * Slot indices
 * ------------------------------------------------------------------------------------------ */
/* control block */
#define ZZC_SH_MAGIC             0
#define ZZC_SH_VERSION           1
#define ZZC_SH_STATUS            2    /* vector ABI */
#define ZZC_SH_COMMAND           3
#define ZZC_SH_CMD_SEQ           4
#define ZZC_SH_ACK_SEQ           5
#define ZZC_SH_HEARTBEAT         6
#define ZZC_SH_FRAME             7    /* emulated frames since START */
#define ZZC_SH_ERROR             8    /* vector ABI */
#define ZZC_SH_DIAG              9
#define ZZC_SH_ROM_HINT          10   /* 68k -> ARM, FILE_BEGIN: catalog ROM index the 68k expects
                                         (from the file name), or 0xFFFFFFFF: a hint, never trusted */
#define ZZC_SH_ROM_OFFSET        11   /* 68k -> ARM, FILE_CHUNK: offset of the chunk in the file */
#define ZZC_SH_ROM_LENGTH        12   /* 68k -> ARM, FILE_CHUNK: chunk length (even, <= 64 KiB);
                                         FILE_BEGIN: size of the whole file */
#define ZZC_SH_ROM_MATCHES       13   /* ARM -> 68k, FILE_END: catalog entries this file filled */
#define ZZC_SH_ROM_CRC           14   /* ARM -> 68k: CRC32 of the file received (FILE_END) */
#define ZZC_SH_RESET_SSP         15
#define ZZC_SH_RESET_PC          16
/* Inputs: one word per player (P1, P2 here, P3 and P4 in slots 260/261), active HIGH, the same
   bits for every game; Core1 routes them to the ports of the game (catalog "ports"). The 68k
   writes a word only when it changes. */
#define ZZC_SH_INPUT_P1          17
#define ZZC_SH_INPUT_P2          18
#define ZZC_SH_INPUT_SYS         19   /* SERVICE, TEST */
#define ZZC_IN_RIGHT   0x0001UL
#define ZZC_IN_LEFT    0x0002UL
#define ZZC_IN_DOWN    0x0004UL
#define ZZC_IN_UP      0x0008UL
#define ZZC_IN_B1      0x0010UL
#define ZZC_IN_B2      0x0020UL
#define ZZC_IN_B3      0x0040UL
#define ZZC_IN_B4      0x0080UL
#define ZZC_IN_B5      0x0100UL
#define ZZC_IN_B6      0x0200UL
#define ZZC_IN_COIN    0x1000UL
#define ZZC_IN_START   0x2000UL
#define ZZC_IN_DIRS    0x000FUL
#define ZZC_SYS_SERVICE 0x0001UL
#define ZZC_SYS_TEST    0x0002UL     /* reserved */
#define ZZC_SH_DIP_A             20   /* RAW port value as the 68000 reads it (active low) */
#define ZZC_SH_DIP_B             21
#define ZZC_SH_DIP_C             22
#define ZZC_SH_RUN_FLAGS         23   /* 68k -> ARM, see ZZC_RUNF_* */
#define ZZC_SH_ERROR_AUX         24
#define ZZC_SH_ROM_SET           25
#define ZZC_SH_FAULT_PC          26   /* vector ABI */
#define ZZC_SH_FAULT_FAR         27   /* vector ABI */
#define ZZC_SH_FAULT_FSR         28   /* vector ABI */
#define ZZC_SH_PAUSE             29   /* 68k -> ARM */
#define ZZC_SH_TRAINER           30   /* reserved for 1.0 */
#define ZZC_SH_BUILD_ID          31

/* Picasso96 handoff - same semantics as ZZRastan P2A (asynchronous triple buffering) */
#define ZZC_SH_P96_ENABLE        32
#define ZZC_SH_P96_BASE          33   /* ARM address of the buffer Core1 may draw into */
#define ZZC_SH_P96_PITCH         34   /* bytes per row */
#define ZZC_SH_P96_W             35   /* screen width in pixels */
#define ZZC_SH_P96_H             36   /* screen height in pixels */
#define ZZC_SH_FRAME_READY       37   /* ARM -> 68k */
#define ZZC_SH_FLIP_SEQ          38   /* 68k -> ARM: frame actually acked/displayed */
#define ZZC_SH_RENDER_SEQ        39   /* 68k -> ARM: "you may render this one" */
#define ZZC_SH_RENDER_DONE       40   /* ARM -> 68k */
#define ZZC_SH_RENDERED          41   /* frames really rendered by Core1 */

/* PCM ring - ZZRastan transport, S16 mono little-endian */
#define ZZC_SH_PCM_ENABLE        42
#define ZZC_SH_PCM_BASE          43
#define ZZC_SH_PCM_SIZE          44
#define ZZC_SH_PCM_WRITE         45
#define ZZC_SH_PCM_READ          46
#define ZZC_SH_PCM_RATE          47
#define ZZC_SH_PCM_UNDERRUNS     48
#define ZZC_SH_SND_ENABLE        49

/* 68000 state (diagnostics) */
#define ZZC_SH_M68K_PC           50
#define ZZC_SH_M68K_SP           51
#define ZZC_SH_M68K_SR           52
#define ZZC_SH_M68K_CYCLES       53   /* low 32 bits of the running total */
#define ZZC_SH_SAME_PC_FRAMES    54
#define ZZC_SH_IRQ2_COUNT        55
#define ZZC_SH_ILLEGAL_COUNT     56
#define ZZC_SH_BAD_READS         57   /* reads that reached no device */
#define ZZC_SH_BAD_WRITES        58
#define ZZC_SH_LAST_BAD_ADDR     59
#define ZZC_SH_EXEC_BAD_COUNT    60   /* jumps into unmapped memory (fatal) */
#define ZZC_SH_LAST_EXEC_ADDR    61
#define ZZC_SH_RESET_INSTR       62   /* 68000 RESET opcodes executed */
#define ZZC_SH_CPU_STATE         63
#define ZZC_SH_EXEC_RAM_COUNT    64   /* jumps into RAM (legal, informational) */
#define ZZC_SH_IRQ2_ACKS         65

/* CPS-A / CPS-B registers as latched at the last vblank */
#define ZZC_SH_CPSA_OBJ          66
#define ZZC_SH_CPSA_SCR1         67
#define ZZC_SH_CPSA_SCR2         68
#define ZZC_SH_CPSA_SCR3         69
#define ZZC_SH_CPSA_OTHER        70
#define ZZC_SH_CPSA_PAL          71
#define ZZC_SH_CPSA_SCR1_XY      72   /* (x << 16) | y */
#define ZZC_SH_CPSA_SCR2_XY      73
#define ZZC_SH_CPSA_SCR3_XY      74
#define ZZC_SH_CPSA_STAR1_XY     75
#define ZZC_SH_CPSA_STAR2_XY     76
#define ZZC_SH_CPSA_VIDEOCTRL    77   /* (rowscroll start << 16) | video control */
#define ZZC_SH_CPSB_LAYERCTRL    78
#define ZZC_SH_CPSB_PRIO01       79   /* (mask1 << 16) | mask0 */
#define ZZC_SH_CPSB_PRIO23       80
#define ZZC_SH_CPSB_PALCTRL      81
#define ZZC_SH_CPS_REG_WRITES    82
#define ZZC_SH_PAL_UPDATES       83
#define ZZC_SH_PAL_NONBLACK      84
#define ZZC_SH_SNDCMD_WRITES     85
#define ZZC_SH_SNDCMD_LAST       86
#define ZZC_SH_SNDFADE_WRITES    87
#define ZZC_SH_PORT_READS        88
#define ZZC_SH_OBJ_COUNT         89   /* sprites latched at the last vblank */
#define ZZC_SH_STARS_DRAWN       90
#define ZZC_SH_LAYER_ORDER       91   /* Draw[0..3] packed, 4 bits each, 0xF = not drawn */
#define ZZC_SH_DRAW_MASK         92

/* ROM transfer */
#define ZZC_SH_ROM_BYTES         93
#define ZZC_SH_ROM_CHUNKS        94
#define ZZC_SH_ROM_FILES_OK      95   /* number of catalog ROM entries filled */
#define ZZC_SH_ROM_BAD_FILE      96   /* last file that matched nothing: its size */
#define ZZC_SH_ROM_BAD_CRC       97   /* ... and its CRC32 */
#define ZZC_SH_ROM_PRG_CRC       98   /* CRC32 of the assembled 68000 image */
#define ZZC_SH_ROM_GFX_CRC       99   /* CRC32 of the decoded tile store */

/* sound board */
#define ZZC_SH_Z80_PC            100
#define ZZC_SH_Z80_CYCLES        101
#define ZZC_SH_YM_WRITES         102
#define ZZC_SH_YM_IRQS           103
#define ZZC_SH_YM_TA_FIRES       104
#define ZZC_SH_YM_TB_FIRES       105
#define ZZC_SH_YM_KEYON          106
#define ZZC_SH_OKI_WRITES        107
#define ZZC_SH_OKI_STARTS        108
#define ZZC_SH_OKI_STATUS        109
#define ZZC_SH_Z80_BANK          110
#define ZZC_SH_Z80_BANK_CHANGES  111
#define ZZC_SH_SND_SAMPLES       112
#define ZZC_SH_SND_PEAK          113
#define ZZC_SH_AQ_DROP_OLD       114
#define ZZC_SH_AQ_HIGHWATER      115
#define ZZC_SH_AQ_FIFO_USED      116
#define ZZC_SH_RING_POST_AVG     117
#define ZZC_SH_AQ_DISCARDED      118
#define ZZC_SH_Z80_LATCH_READS   119
#define ZZC_SH_Z80_RESETS        120
#define ZZC_SH_OKI_PIN7          121

/* performance - every *_US slot is a MEASURED average in microseconds per frame */
#define ZZC_SH_PROF_FRAMES       122
#define ZZC_SH_PROF_WORK_US      123  /* everything before pacing */
#define ZZC_SH_PROF_PACE_US      124  /* time spent waiting in the pacer = margin */
#define ZZC_SH_PROF_CYCLONE_US   125
#define ZZC_SH_PROF_Z80_US       126
#define ZZC_SH_PROF_YM_US        127
#define ZZC_SH_PROF_OKI_US       128
#define ZZC_SH_PROF_SOUND_US     129  /* whole sound path incl. FIFO and ring pump */
#define ZZC_SH_PROF_VIDEO_US     130  /* per RENDERED frame */
#define ZZC_SH_PROF_PAL_US       131  /* palette rebuilds, per frame */
#define ZZC_SH_PROF_LAYERS_US    132  /* scroll layers + stars, per rendered frame */
#define ZZC_SH_PROF_SPRITES_US   133
#define ZZC_SH_PROF_CONVERT_US   134
#define ZZC_SH_PROF_CLEAN_US     135
#define ZZC_SH_PROF_WORK_MAX_US  136
#define ZZC_SH_PROF_VIDEO_MAX_US 137
#define ZZC_SH_PROF_WORK_LAST_US 138
#define ZZC_SH_PACE_WAITS        139
#define ZZC_SH_PACE_CATCHUP      140
#define ZZC_SH_PACE_HARD         141
#define ZZC_SH_PACE_MAX_LATE_US  142
#define ZZC_SH_PACE_PERIOD       143  /* NOMINAL constant, PMU cycles per frame - not a measure */
#define ZZC_SH_TOTAL_RUN_CYC     144
#define ZZC_SH_VP_CALLS          145
#define ZZC_SH_VP_GATE_PASS      146
#define ZZC_SH_VP_GATE_BLOCK     147  /* emulated frames NOT rendered: no buffer authorised */
#define ZZC_SH_VP_BLOCK_CONS_MAX 148
#define ZZC_SH_MMU_BSS_DESC      149
#define ZZC_SH_MMU_ROM_DESC      150
#define ZZC_SH_MMU_P96_DESC      151
#define ZZC_SH_MMU_STAGE_DESC    152
#define ZZC_SH_PAUSED_FRAMES     153
#define ZZC_SH_STACK_TOP         154
#define ZZC_SH_ARENA_USED        155
#define ZZC_SH_STACK_FREE_MIN    156  /* untouched bytes left at the bottom of the private stack */

/* PC trace: PC at the end of each of the first 32 emulated frames */
#define ZZC_SH_PCTRACE_COUNT     157
#define ZZC_SH_PCTRACE0          158
#define ZZC_PCTRACE_MAX          32

/* --- conversion histogram, PMU event counters, sound rate control (ARM -> 68k) --- */
#define ZZC_SH_CONV_H0          190   /* conversions shorter than 3 ms */
#define ZZC_SH_CONV_H1          191   /*  3 ..  5 ms */
#define ZZC_SH_CONV_H2          192   /*  5 ..  8 ms */
#define ZZC_SH_CONV_H3          193   /*  8 .. 12 ms */
#define ZZC_SH_CONV_H4          194   /* 12 .. 16 ms */
#define ZZC_SH_CONV_H5          195   /* 16 ms and more */
#define ZZC_SH_WORK_LATE        196   /* frames whose work exceeded one frame period */
#define ZZC_SH_IPC_X100         197   /* instructions per cycle x 100, over the work time */
#define ZZC_SH_INSTR_K          198   /* instructions per frame, thousands */
#define ZZC_SH_L1D_REFILL       199   /* L1 data cache refills per frame */
#define ZZC_SH_BR_MISS          200   /* mispredicted branches per frame */
#define ZZC_SH_L1I_REFILL       201   /* L1 instruction cache refills per frame */
#define ZZC_SH_DSTALL_US        202   /* data-side stall time per frame, us */
#define ZZC_SH_ISTALL_US        203   /* instruction-side stall time per frame, us */
#define ZZC_SH_CONV_L1D         204   /* L1 data refills per conversion */
#define ZZC_SH_CONV_DSTALL_US   205   /* data-side stall time per conversion, us */
#define ZZC_SH_CONV_MAX_US      206   /* longest conversion, us */
#define ZZC_SH_CONV_METHOD      207   /* 0 plain, 1 one-way allocation, 2 one-way + prefetch */
#define ZZC_SH_VP_BLOCK_RUN     208   /* frames not rendered after the first rendered one */
#define ZZC_SH_SND_RATE_HZ      209   /* current production rate */
#define ZZC_SH_SND_RATE_MIN     210
#define ZZC_SH_SND_RATE_MAX     211
#define ZZC_SH_SND_BACKLOG      212   /* queued samples (FIFO + ring), filtered */
#define ZZC_SH_SND_BACKLOG_MIN  213
#define ZZC_SH_SND_BACKLOG_MAX  214
#define ZZC_SH_PUMP_CALLS       215   /* calls of the FIFO -> ring pump */
#define ZZC_SH_ACTLR            216   /* ACTLR as read during a conversion */
/* --- per Picasso96 buffer (k = 0..2, in the order Core1 first saw them) --- */
#define ZZC_SH_BUF_BASE(k)      (217 + 5 * (k))   /* ARM address of the buffer */
#define ZZC_SH_BUF_COUNT(k)     (218 + 5 * (k))   /* conversions into it */
#define ZZC_SH_BUF_AVG_US(k)    (219 + 5 * (k))
#define ZZC_SH_BUF_MAX_US(k)    (220 + 5 * (k))
#define ZZC_SH_BUF_PAR(k)       (221 + 5 * (k))   /* PAR of the hardware translation (ATS1CPR) */
#define ZZC_SH_L2_ENABLED       232   /* PL310 control register bit 0 */
#define ZZC_SH_L2_FIX           233   /* 1 = descriptors cleaned to DDR through the PL310 */
#define ZZC_SH_BUF_BAD(k)       (234 + (k))   /* conversions where that buffer was NOT WB/WA */
/* --- frame pacing locked on the display, sound latency --- */
#define ZZC_SH_VL_ENABLED       237   /* 1 = the pacer follows the PAN acknowledges */
#define ZZC_SH_VL_PHASE_US      238   /* last observed ack time after frame start, us */
#define ZZC_SH_VL_ERR_US        239   /* filtered phase error, us (signed) */
#define ZZC_SH_VL_SAMPLES       240   /* acks observed */
#define ZZC_SH_VL_ADJ_US        241   /* total correction applied to the pacer, us (signed) */
#define ZZC_SH_VL_LOCKED        242   /* frames with |error| < 500 us */
#define ZZC_SH_SND_MAXBL_FRAME  243   /* frame at which the sound backlog peaked */
#define ZZC_SH_AQ_FIRST_DROP    244   /* frame of the first FIFO overflow (0 = never) */
#define ZZC_SH_AQ_TRIMS         245   /* excess backlog trimmed at once */
#define ZZC_SH_AQ_PRESTART      246   /* samples not queued before AHI's first read */
#define ZZC_SH_AHI_START_FRAME  247   /* frame at which AHI read the ring for the first time */
/* --- game selection, ROM files, inputs, EEPROM --- */
#define ZZC_SH_GAME_ID          248   /* 68k -> ARM: catalog id of the game, before ROM_BEGIN */
#define ZZC_SH_GAME_FP          249   /* 68k -> ARM: the launcher's fingerprint of that entry */
#define ZZC_SH_CATALOG_REV      250   /* ARM -> 68k: ZZC_CATALOG_REV of the blob */
#define ZZC_SH_CATALOG_COUNT    251   /* ARM -> 68k: games in the blob's catalog */
#define ZZC_SH_GAME_ROMS        252   /* ARM -> 68k: ROM entries of the selected game */
#define ZZC_SH_ROM_UNMATCHED    253   /* ARM -> 68k: files received that matched no entry */
#define ZZC_SH_ROM_FILES_RX     254   /* ARM -> 68k: files received */
#define ZZC_SH_ROM_CRC_TIME_US  255   /* ARM -> 68k: Core1 time spent on CRC + decoding, us */
#define ZZC_SH_ROM_OK(w)        (256 + (w))   /* ARM -> 68k: bitmap of filled entries, 4 words */
#define ZZC_SH_INPUT_P3         260
#define ZZC_SH_INPUT_P4         261
#define ZZC_SH_INPUT_ROT(p)     (262 + (p))   /* reserved: rotary position per player, 4 words */
#define ZZC_SH_PCM_CHANNELS     266   /* ARM -> 68k: 1 = mono, 2 = interleaved stereo L,R (QSound games) */
#define ZZC_SH_PCM_FORMAT       267   /* ARM -> 68k: 1 = signed 16-bit little-endian */
#define ZZC_SH_EEPROM_SIZE      268   /* ARM -> 68k: EEPROM bytes of the game, 0 = none (reserved) */
#define ZZC_SH_EEPROM_STATE     269   /* reserved: 1 = image dirty, to be saved by the launcher */
#define ZZC_SH_ROT_REQUEST      270   /* 68k -> ARM: display rotation, ZZC_ROT_REQ_* */
#define ZZC_SH_ROT_ACTIVE       271   /* ARM -> 68k: rotation applied, degrees clockwise */
#define ZZC_SH_INPUT_ROT_DEG    272   /* ARM -> 68k: rotation applied to the joystick directions */
#define ZZC_SH_M68K_HZ          273   /* ARM -> 68k: physical 68000 clock of the game */
#define ZZC_SH_M68K_CYC_FRAME   274   /* ARM -> 68k: 68000 cycles really given per frame */
#define ZZC_SH_PAR_BSS          275   /* ARM -> 68k: ATS1CPR PAR of the arena regions */
#define ZZC_SH_PAR_HEAP         276
#define ZZC_SH_PAR_ENGINE       277
#define ZZC_SH_PAR_STORE        278
#define ZZC_SH_PAR_STORE_END    279
#define ZZC_SH_PAR_INCOMING     280
#define ZZC_SH_PAR_GUARD        281   /* must FAULT (bit 0 set): the guard is unmapped */
#define ZZC_SH_GAME_FP_BLOB     282   /* ARM -> 68k: the blob's fingerprint of the selected entry */
#define ZZC_SH_EEPROM_READS     283   /* ARM -> 68k: reads of the EEPROM data-out line by the 68000 */
#define ZZC_SH_EEPROM_CLOCKS    284   /* rising clock edges seen by the EEPROM */
#define ZZC_SH_EEPROM_CMDS      285   /* read / write / erase commands decoded */
#define ZZC_SH_EEPROM_CELLS     286   /* cells written */
#define ZZC_SH_SND_CLIPPED      287   /* ARM -> 68k: output samples clipped at +/-32767 */
/* ZZCPS-2 */
#define ZZC_SH_CPS2_KEY0        288   /* ARM -> 68k: master key, high word (decoded from the .key file) */
#define ZZC_SH_CPS2_KEY1        289   /*             master key, low word */
#define ZZC_SH_CPS2_UPPER       290   /*             end of the encrypted range (bytes) */
#define ZZC_SH_CPS2_DECRYPT_US  291   /*             time spent decrypting, microseconds */
#define ZZC_SH_CPS2_OPCODE      292   /*             decrypted opcode word at the reset PC */
#define ZZC_SH_RASTER_IRQS      293   /*             raster interrupts (IRQ 4) raised since START */
#define ZZC_SH_RASTER_SLICES    294   /*             raster slices drawn in the last picture */
#define ZZC_SH_OBJ_BANK         295   /*             object RAM bank shown (0x8040E0 bit 0) */
#define ZZC_SH_SND_PEAK_RAW     296   /* ARM -> 68k: peak of the mix BEFORE the level and the limiter */
#define ZZC_SH_SND_LEVEL        297   /*             output level of the mix, percent (zzc_sound.c) */
#define ZZC_SH_OBJWIN_BYTES     298   /*             bytes written through 0x700000-0x701FFF into the object
                                         bank being displayed */
/* limiter of the sound output (zzc_limiter.c) */
#define ZZC_SH_SND_LIM_SCALED   299   /* ARM -> 68k: output samples the limiter scaled down */
#define ZZC_SH_SND_LIM_STARTS   300   /*             times the limiter started */
#define ZZC_SH_SND_LIM_MIN      301   /*             lowest gain it used, 65536 = 1.0 */
#define ZZC_SH_SLOT_COUNT       302   /* 302 slots = 1208 bytes, below the 0xFE0 limit */

#define ZZC_ROT_REQ_NATIVE      0xFFFFFFFFUL   /* follow the catalog (normal play) */
/* any other value: force that rotation (0, 90 or 270) - a measurement / test switch */

/* ------------------------------------------------------------------------------------------ */
#define ZZC_ST_BOOTING   0
#define ZZC_ST_READY     1
#define ZZC_ST_RUNNING   2
#define ZZC_ST_STOPPING  3
#define ZZC_ST_ERROR     0xEE
#define ZZC_ST_STOPPED   0xFF

#define ZZC_CMD_NONE        0
#define ZZC_CMD_INIT        1
#define ZZC_CMD_ROM_BEGIN   2    /* select GAME_ID, reset the store */
#define ZZC_CMD_FILE_CHUNK  3    /* {OFFSET, LENGTH} of the file being received */
#define ZZC_CMD_ROM_COMMIT  4
#define ZZC_CMD_START       5
#define ZZC_CMD_STOP        6
#define ZZC_CMD_SELFTEST    7
#define ZZC_CMD_FILE_BEGIN  8    /* {LENGTH = file size, HINT}: a new file follows */
#define ZZC_CMD_FILE_END    9    /* file complete: Core1 identifies it by size + CRC32 */

#define ZZC_ERR_NONE            0
#define ZZC_ERR_BAD_MAGIC       1
#define ZZC_ERR_ROM_STATE       2    /* file command outside BEGIN..COMMIT, or out of sequence */
#define ZZC_ERR_ROM_BOUNDS      3    /* bad file size, offset, length or parity */
#define ZZC_ERR_ROM_ORDER       4    /* chunk is not the next one expected */
#define ZZC_ERR_ROM_CRC         5    /* not raised: a file that matches nothing is reported by
                                        FILE_END with ROM_MATCHES = 0 */
#define ZZC_ERR_ROM_INCOMPLETE  6    /* COMMIT with entries missing */
#define ZZC_ERR_BAD_VECTOR      7
#define ZZC_ERR_MEMMAP          8
#define ZZC_ERR_ENGINE_INIT     9
#define ZZC_ERR_CPU_RESET       10
#define ZZC_ERR_EXEC_UNMAPPED   11
#define ZZC_ERR_DATA_ABORT      12   /* vector ABI */
#define ZZC_ERR_PREFETCH_ABORT  13   /* vector ABI */
#define ZZC_ERR_UNDEF_INSTR     14   /* vector ABI */
#define ZZC_ERR_NOT_READY       15   /* START before a successful COMMIT */
#define ZZC_ERR_P96_GEOMETRY    16
#define ZZC_ERR_GAME_UNKNOWN    17   /* GAME_ID not in the blob's catalog */
#define ZZC_ERR_GAME_FP         18   /* launcher and blob catalogs differ for that game */
#define ZZC_ERR_ROM_DECODE      19   /* a role of the catalog that this blob cannot decode yet */
#define ZZC_ERR_GAME_UNSUPPORTED 20  /* board, sound or ports not implemented by this blob */

#define ZZC_DIAG_BOOT           0xA000
#define ZZC_DIAG_MMU_OK         0xA010
#define ZZC_DIAG_VECTORS_OK     0xA020
#define ZZC_DIAG_READY          0xA030
#define ZZC_DIAG_INIT_OK        0xA100
#define ZZC_DIAG_ROM_BEGIN      0xA200
#define ZZC_DIAG_ROM_COMMIT_OK  0xA210
#define ZZC_DIAG_ENGINE_OK      0xA220
#define ZZC_DIAG_CPU_RESET_OK   0xA300
#define ZZC_DIAG_RUNNING        0xA310

/* RUN_FLAGS: bisect switches for hardware bring-up. All 0 = full emulation. */
#define ZZC_RUNF_NO_SOUND   0x0001   /* do not run the Z80 / YM2151 / MSM6295 */
#define ZZC_RUNF_NO_VIDEO   0x0002   /* run the game but never render */
#define ZZC_RUNF_NO_PACE    0x0004   /* free-run (benchmark only) */
#define ZZC_RUNF_CONV_PLAIN 0x0010   /* plain conversion, no one-way allocation (comparison only) */
#define ZZC_RUNF_CONV_NOPLD 0x0020   /* one-way allocation without software prefetch (comparison only) */
#define ZZC_RUNF_NO_L2FIX   0x0040   /* remap: descriptors cleaned to L2 only (comparison only) */
#define ZZC_RUNF_NO_VLOCK   0x0080   /* free pacer, not locked on the display (comparison only) */
#define ZZC_RUNF_MONO       0x0100   /* mono PCM even for a stereo (QSound) board */

#endif /* ZZC_SHARED_H */
