#ifndef ZZC_SHARED_H
#define ZZC_SHARED_H

/*
 * zzc_shared.h - ZZNeoGeo shared contract between the Amiga launcher and the Core1 blob.
 *
 * ONE header for BOTH sides. The shared block is an array of 32-bit slots; every field is
 * addressed by its slot INDEX, never by a struct member, so the 68k launcher and the ARM blob
 * cannot disagree about an offset.
 *
 *   ARM : ZZC_SH(i)            -> volatile u32 lvalue (little-endian, Normal Non-Cacheable)
 *   68k : rd32(shared, i * 4)  -> byte-swapped 16-bit halves
 *
 * The contract of ZZCPS3 1.0, ZZSystem16 1.0 and ZZCPS-2 1.0 (same transport, commands, pacing
 * and sound ring), with the board slots given to the Neo Geo. Slots 2, 8, 26, 27 and 28 are the ARM
 * exception-vector ABI and MUST keep these indices (zzc_vectors.S hard-codes them).
 *
 * ASCII only. Valid C89 and C++.
 */

#define ZZC_MAGIC            0x5A4E454FUL   /* 'ZNEO' - ZZNeoGeo (ZZCPS3 is 'ZCP3', ZZCPS-2 'ZCP2',
                                               ZZSystem16 'ZS16'): no launcher accepts another
                                               program's blob */
#define ZZC_VERSION          0x004E0100UL

/* ------------------------------------------------------------------------------------------
 * Memory plan - firmware XX19d-RIX, XACP v1.8.   See docs/MEMORY_MAP.md.
 *
 *   fb  = board + 0x00010000 (Amiga side)        ARM physical = 0x00200000 + fb-relative offset
 *
 * Zorro-visible (the 68k may write these through the fb window):
 *   ARM 0x04500000..0x046F0000  blob            fb+0x04300000   Core1: WB/WA
 *   ARM 0x04700000..0x04700FE0  shared slots    fb+0x04500000   Core1: Non-Cacheable
 *   ARM 0x04B00000..0x04B10000  ROM chunk stage fb+0x04900000   Core1: Non-Cacheable
 *   ARM 0x05700000..0x05780000  PCM ring        fb+0x05500000   Core1: Non-Cacheable
 * ARM-private: the Core1 application arena of XACP v1.7, kept by v1.8 (sdk/xacp_memory_map_v1_7.h
 * XACP_ARM_LARGE_CORE1_BASE..END, 248 MiB). Not reachable from Zorro; the 4 MiB guard at
 * 0x3F800000 and the hardware reserve at 0x3FC00000 are left UNMAPPED (any access faults).
 *   ARM 0x30000000..0x31000000  BSS + private stack                          WB/WA
 *   ARM 0x31000000..0x32000000  newlib heap (sbrk)                           WB/WA
 *   ARM 0x32000000..0x32800000  incoming ROM file (identified when complete) WB/WA
 *   ARM 0x32800000..0x38800000  ROM store: every file of the set as received WB/WA
 *                               (The King of Fighters 2003: 90.9 MiB)
 *   ARM 0x38800000..0x3F800000  Neo Geo driver memory (BurnMalloc arena)     WB/WA
 *                               (The King of Fighters 2003: 92 MiB kept, 108
 *                               MiB at the peak of its decryption)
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
#define ZZC_ARM_INCOMING     0x32000000UL
#define ZZC_ARM_INCOMING_END 0x32800000UL
#define ZZC_ARM_ROMSTORE     0x32800000UL
#define ZZC_ARM_ROMSTORE_END 0x38800000UL   /* 96 MiB */
#define ZZC_ARM_ARENA        0x38800000UL   /* BurnMalloc */
#define ZZC_ARM_ARENA_END    0x3F800000UL   /* 112 MiB, up to the guard */
#define ZZC_ROM_FILE_MAX     (ZZC_ARM_INCOMING_END - ZZC_ARM_INCOMING)   /* 8 MiB (the largest Neo Geo file) */

#define ZZC_REG_ARM_RUN_HI   0x0090
#define ZZC_REG_ARM_RUN_LO   0x0092

/* Neo Geo picture and the Picasso96 screen the launcher opens for it: 320 x 224, or the 304
   middle pixels (FBNeo's default for most games, as the MVS monitors show them). */
#define ZZC_SRC_W            320
#define ZZC_SRC_W_MAX        320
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
#define ZZC_SH_RESET_PC          16   /* ARM -> 68k: 68000 PC after the board reset */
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
#define ZZC_IN_SELECT  0x4000UL     /* SELECT of the AES pad (unused by the MVS games) */
#define ZZC_SYS_SERVICE 0x0001UL
#define ZZC_SYS_TEST    0x0002UL     /* the test button of the MVS board (settings menu) */
#define ZZC_SH_DIP_A             20   /* the System switch: bits 0..5 the 68000 BIOS (index in FBNeo's
                                         BIOS list), bit 7 memory card writable */
#define ZZC_SH_DIP_B             21   /* DIP 1 of the MVS board (settings mode, coin chutes, free play) */
#define ZZC_SH_DIP_C             22   /* DIP 2 */
#define ZZC_SH_RUN_FLAGS         23   /* 68k -> ARM, see ZZC_RUNF_* */
#define ZZC_SH_ERROR_AUX         24
#define ZZC_SH_ROM_SET           25
#define ZZC_SH_FAULT_PC          26   /* vector ABI */
#define ZZC_SH_FAULT_FAR         27   /* vector ABI */
#define ZZC_SH_FAULT_FSR         28   /* vector ABI */
#define ZZC_SH_PAUSE             29   /* 68k -> ARM */
#define ZZC_SH_TRAINER           30   /* reserved for 1.0 */
#define ZZC_SH_BUILD_ID          31

/* Picasso96 handoff (asynchronous triple buffering) */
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

/* PCM ring, S16 mono little-endian */
#define ZZC_SH_PCM_ENABLE        42
#define ZZC_SH_PCM_BASE          43
#define ZZC_SH_PCM_SIZE          44
#define ZZC_SH_PCM_WRITE         45
#define ZZC_SH_PCM_READ          46
#define ZZC_SH_PCM_RATE          47
#define ZZC_SH_PCM_UNDERRUNS     48
#define ZZC_SH_SND_ENABLE        49

/* 68000 state (diagnostics), as the driver leaves it after the last frame */
#define ZZC_SH_CPU_PC            50   /* 68000 PC */
#define ZZC_SH_CPU_CYCLES        53   /* 68000 cycles of the last frame (SekTotalCycles) */
#define ZZC_SH_SAME_PC_FRAMES    54   /* consecutive frames ending on the same PC */

/* Neo Geo board, measured on Core1 (PMU) */
#define ZZC_SH_NG_T_FRAME        66   /* us per frame: the driver's frame (68000, Z80, YM2610, and the
                                         picture when one is drawn) */
#define ZZC_SH_NG_T_FRAME_MAX    67   /* the longest, us */
#define ZZC_SH_NG_T_DRAWN        68   /* us per frame for the frames drawn (the picture is drawn inside
                                         the driver's frame, at the start of the vertical blank) */
#define ZZC_SH_NG_T_BLANK        69   /* us per frame for the frames not drawn */
#define ZZC_SH_NG_T_68K          70   /* us per frame in the 68000 (its handlers included, the Z80 time
                                         spent inside them excluded) */
#define ZZC_SH_NG_FRAME_KINSTR   71   /* ARM instructions per frame in the driver's frame, thousands */
#define ZZC_SH_NG_T_Z80          72   /* us per frame in the Z80 (the YM2610 updates it asks for included) */
#define ZZC_SH_NG_WIDTH          73   /* picture width the driver draws (304 or 320) */
#define ZZC_SH_NG_SYSTEM         74   /* System switch given to the driver (BIOS) */
#define ZZC_SH_NG_RENDERS        75   /* pictures drawn since START */
#define ZZC_SH_NG_MESSAGES       76   /* messages the driver printed (bprintf) since INIT */
#define ZZC_SH_NG_T_DRAWN_MAX    77   /* the longest drawn frame, us */
#define ZZC_SH_NG_ARENA_PEAK     78   /* driver memory at its peak (during the decryption), bytes */
#define ZZC_SH_RATE_ACTIVE       90   /* ARM -> 68k: frame rate the machine runs at, 1/100 Hz */

/* ROM transfer */
#define ZZC_SH_ROM_STORE_CRC     98   /* CRC32 of the whole ROM store after ROM_COMMIT */
#define ZZC_SH_ROM_BYTES         93
#define ZZC_SH_ROM_CHUNKS        94
#define ZZC_SH_ROM_FILES_OK      95   /* number of catalog ROM entries filled */
#define ZZC_SH_ROM_BAD_FILE      96   /* last file that matched nothing: its size */
#define ZZC_SH_ROM_BAD_CRC       97   /* ... and its CRC32 */

/* sound */
#define ZZC_SH_SND_SAMPLES       112
#define ZZC_SH_SND_PEAK          113
#define ZZC_SH_AQ_DROP_OLD       114
#define ZZC_SH_AQ_HIGHWATER      115
#define ZZC_SH_AQ_FIFO_USED      116
#define ZZC_SH_RING_POST_AVG     117
#define ZZC_SH_AQ_DISCARDED      118

/* performance - every *_US slot is a MEASURED average in microseconds per frame */
#define ZZC_SH_PROF_FRAMES       122
#define ZZC_SH_PROF_WORK_US      123  /* everything before pacing */
#define ZZC_SH_PROF_PACE_US      124  /* time spent waiting in the pacer = margin */
#define ZZC_SH_PROF_SOUND_US     129  /* whole sound path incl. FIFO and ring pump */
#define ZZC_SH_PROF_VIDEO_US     130  /* per RENDERED frame */
#define ZZC_SH_PROF_LAYERS_US    132  /* the driver's picture, per rendered frame */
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

/* PC trace: 68000 PC at the end of each of the first 32 emulated frames */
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
/* --- game selection, ROM files, inputs --- */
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
#define ZZC_SH_PCM_CHANNELS     266   /* ARM -> 68k: 1 = mono, 2 = interleaved stereo L,R */
#define ZZC_SH_PCM_FORMAT       267   /* ARM -> 68k: 1 = signed 16-bit little-endian */
#define ZZC_SH_ROT_REQUEST      270   /* 68k -> ARM: display rotation, ZZC_ROT_REQ_* */
#define ZZC_SH_ROT_ACTIVE       271   /* ARM -> 68k: rotation applied, degrees clockwise */
#define ZZC_SH_INPUT_ROT_DEG    272   /* ARM -> 68k: rotation applied to the joystick directions */
#define ZZC_SH_CPU_HZ           273   /* ARM -> 68k: 68000 clock of the game */
#define ZZC_SH_CPU_CYC_FRAME    274   /* ARM -> 68k: 68000 cycles the driver gives per frame */
#define ZZC_SH_PAR_BSS          275   /* ARM -> 68k: ATS1CPR PAR of the arena regions */
#define ZZC_SH_PAR_HEAP         276
#define ZZC_SH_PAR_ENGINE       277
#define ZZC_SH_PAR_STORE        278
#define ZZC_SH_PAR_STORE_END    279
#define ZZC_SH_PAR_INCOMING     280
#define ZZC_SH_PAR_GUARD        281   /* must FAULT (bit 0 set): the guard is unmapped */
#define ZZC_SH_GAME_FP_BLOB     282   /* ARM -> 68k: the blob's fingerprint of the selected entry */
#define ZZC_SH_SND_CLIPPED      287   /* ARM -> 68k: output samples clipped at +/-32767 */
#define ZZC_SH_SND_PEAK_RAW     296   /* ARM -> 68k: peak of the mix BEFORE the level and the limiter */
#define ZZC_SH_SND_LEVEL        297   /*             output level of the mix, percent */
#define ZZC_SH_SKIPPED          302   /* ARM -> 68k: frames run without their picture (Core1 was late) */
#define ZZC_SH_SKIP_RUN_MAX     303   /*             longest run of such frames */
/* backup memory of the MVS board (the 64 KiB battery-backed RAM the BIOS keeps the settings, the
   book-keeping and the high scores of the games in): NV_PUT / NV_GET, data in the staging window */
#define ZZC_SH_NV_LEN           304   /* bytes: 68k -> ARM with NV_PUT, ARM -> 68k after NV_GET (0 = none) */
#define ZZC_SH_NV_CRC           305   /* CRC32 of these bytes, same direction */
#define ZZC_SH_NV_STATE         306   /* ARM -> 68k: 0 = board started with an empty memory, 1 = with the
                                         bytes of NV_PUT, 2 = NV_PUT refused (length or CRC) */
/* the clock of the board (uPD4990A): the Amiga's date and time, given before START */
#define ZZC_SH_DATE             307   /* 68k -> ARM: year << 16 | month (1..12) << 8 | day (1..31) */
#define ZZC_SH_TIME             308   /* 68k -> ARM: weekday (0 = Sunday) << 24 | hours << 16 |
                                         minutes << 8 | seconds */
#define ZZC_SH_DATE_SET         309   /* 68k -> ARM: 1 = DATE and TIME are valid */
#define ZZC_SH_SLOT_COUNT       310   /* 310 slots = 1240 bytes, below the 0xFE0 limit */
#define ZZC_NV_MAX              0x10000u /* largest backup memory taken (the MVS: 64 KiB, the size of
                                            the staging window) */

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
#define ZZC_CMD_NV_PUT      10   /* after ROM_COMMIT, before START: {NV_LEN, NV_CRC}, bytes in the stage */
#define ZZC_CMD_NV_GET      11   /* any time after START: the bytes into the stage, {NV_LEN, NV_CRC} */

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
#define ZZC_ERR_ENGINE_INIT     9    /* the driver's Init failed (AUX 0x10000 | ROM number not loaded) */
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
#define ZZC_ERR_GAME_UNSUPPORTED 20  /* board or feature not implemented by this blob */
#define ZZC_ERR_DRIVER          21   /* the catalog names a driver the blob does not have */
#define ZZC_ERR_ROM_LOAD        22   /* the driver asked for a ROM the catalog does not give */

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

/* RUN_FLAGS: written before ROM_BEGIN. Bisect switches for hardware bring-up (all 0 = full
   emulation). */
#define ZZC_RUNF_NO_SOUND   0x0001   /* do not run the sound chip */
#define ZZC_RUNF_NO_VIDEO   0x0002   /* run the game but never render */
#define ZZC_RUNF_NO_PACE    0x0004   /* free-run (benchmark only) */
#define ZZC_RUNF_NO_SKIP    0x0008   /* always draw the picture, even when Core1 is late (comparison only) */
#define ZZC_RUNF_CONV_PLAIN 0x0010   /* plain conversion, no one-way allocation (comparison only) */
#define ZZC_RUNF_CONV_NOPLD 0x0020   /* one-way allocation without software prefetch (comparison only) */
#define ZZC_RUNF_NO_L2FIX   0x0040   /* remap: descriptors cleaned to L2 only (comparison only) */
#define ZZC_RUNF_NO_VLOCK   0x0080   /* free pacer, not locked on the display (comparison only) */
#define ZZC_RUNF_MONO       0x0100   /* send the sound as one channel, (L + R) / 2 */

#endif /* ZZC_SHARED_H */
