/*
 * zzc_main.c - ZZNeoGeo Core1 main loop (the one of ZZCPS3 1.0, ZZCPS-2 1.0 and ZZSystem16 1.0).
 *
 * Boot order (zero BSS, MMU, shared defaults, vectors, PMU), the command mailbox (cmd_seq /
 * ack_seq, no WFE while polling), the heartbeat, the PMU-clocked pacer locked on the display
 * with catch-up bounded to one frame, pause, the 64-bit profiling sums, and the terminal state
 * STATUS = STOPPED followed by WFE for ever. The frame period is the one of the selected game
 * (catalog pixel clock and totals); a failure leaves the mailbox alive so that the launcher can
 * read the diagnostics and send STOP.
 *
 * ASCII only.
 */
#include "zzc.h"

#define ZZC_BUILD_ID 0x4E000003u

extern char _bss_start, _bss_end;
extern char _zzc_stack_bottom, _zzc_stack_top;
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

static int     g_running;
static int     g_machine_inited;
static zzc_u32 g_last_cmd_seq;

static zzc_u32 g_next_deadline, g_run_t0;
static zzc_u32 g_skip_run, g_skip_run_max, g_skipped;      /* pictures skipped (picture_is_late) */
static zzc_u32 g_pace_waits, g_pace_catchup, g_pace_hard, g_pace_max_late;
static zzc_u64 g_pf_work, g_pf_pace;
static zzc_u32 g_pf_frames, g_pf_work_max;

#define STACK_FILL 0xA5A5A5A5u

/* ------------------------------------------------------------------------------------------ */
static void zero_bss(void)
{
    zzc_u32 *p = (zzc_u32 *)(void *)&_bss_start;
    zzc_u32 *e = (zzc_u32 *)(void *)&_bss_end;
    while (p < e)
        *p++ = 0u;
}

static void run_init_array(void)
{
    void (**f)(void);
    for (f = __init_array_start; f != __init_array_end; f++)
        if (*f) (*f)();
}

/* Paint the unused part of the private stack so that its high-water mark can be measured. */
static void stack_paint(void)
{
    zzc_u32 *p = (zzc_u32 *)(void *)&_zzc_stack_bottom;
    zzc_u32 *e;
    zzc_u32 sp;
    __asm__ volatile("mov %0, sp" : "=r"(sp));
    e = (zzc_u32 *)((sp - 1024u) & ~3u);
    while (p < e)
        *p++ = STACK_FILL;
}

static void stack_measure(void)
{
    const zzc_u32 *p = (const zzc_u32 *)(const void *)&_zzc_stack_bottom;
    const zzc_u32 *e = (const zzc_u32 *)(const void *)&_zzc_stack_top;
    zzc_u32 n = 0;
    while (p < e && *p == STACK_FILL) { p++; n += 4u; }
    ZZC_SH(ZZC_SH_STACK_FREE_MIN) = n;
}

static void shared_defaults(void)
{
    zzc_u32 i;
    for (i = 0; i < ZZC_SH_SLOT_COUNT; i++)
        ZZC_SH(i) = 0u;

    ZZC_SH(ZZC_SH_MAGIC) = ZZC_MAGIC;
    ZZC_SH(ZZC_SH_VERSION) = ZZC_VERSION;
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_BOOTING;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_BOOT;
    ZZC_SH(ZZC_SH_BUILD_ID) = ZZC_BUILD_ID;
    ZZC_SH(ZZC_SH_DIP_A) = g_zzc_game->dip_default[0];
    ZZC_SH(ZZC_SH_DIP_B) = g_zzc_game->dip_default[1];
    ZZC_SH(ZZC_SH_DIP_C) = g_zzc_game->dip_default[2];
    ZZC_SH(ZZC_SH_CATALOG_REV) = (zzc_u32)ZZC_CATALOG_REV;
    ZZC_SH(ZZC_SH_CATALOG_COUNT) = (zzc_u32)zzc_catalog_count;
    ZZC_SH(ZZC_SH_PCM_CHANNELS) = 1u;          /* set at START: 2, or 1 with ZZC_RUNF_MONO */
    ZZC_SH(ZZC_SH_PCM_FORMAT) = 1u;            /* signed 16-bit little-endian */
    ZZC_SH(ZZC_SH_ROT_REQUEST) = ZZC_ROT_REQ_NATIVE;
    zzc_timing_select();
    ZZC_SH(ZZC_SH_STACK_TOP) = (zzc_u32)(unsigned long)&_zzc_stack_top;
}

/* Frame period of the selected game: PMU clock x (htotal x vtotal) / pixel clock. Neo Geo
   (24 MHz / 4, 384 x 264, 59.1856 Hz): 11 264 000 cycles. */
zzc_u32 g_zzc_pace_period = 11264000u;
zzc_u32 g_zzc_tim_pixel_hz = 6000000u, g_zzc_tim_htotal = 384u, g_zzc_tim_vtotal = 264u;

void zzc_timing_select(void)
{
    const zzc_game_t *g = g_zzc_game;
    zzc_u64 px;
    g_zzc_tim_pixel_hz = g->pixel_hz;
    g_zzc_tim_htotal = g->htotal;
    g_zzc_tim_vtotal = g->vtotal;
    px = (zzc_u64)g_zzc_tim_htotal * (zzc_u64)g_zzc_tim_vtotal;
    g_zzc_pace_period = (zzc_u32)(((zzc_u64)ZZC_PMU_HZ * px + (zzc_u64)g_zzc_tim_pixel_hz / 2u) /
                                  (zzc_u64)g_zzc_tim_pixel_hz);
    ZZC_SH(ZZC_SH_PACE_PERIOD) = g_zzc_pace_period;
    ZZC_SH(ZZC_SH_RATE_ACTIVE) = (zzc_u32)(((zzc_u64)g_zzc_tim_pixel_hz * 100u + px / 2u) / px);
}

void zzc_fatal(zzc_u32 error, zzc_u32 aux)
{
    zzc_diag_dump(error);                    /* registers, jump history, code -> staging */
    g_running = 0;
    ZZC_SH(ZZC_SH_ERROR_AUX) = aux;
    ZZC_SH(ZZC_SH_ERROR) = error;
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_ERROR;
    __asm__ volatile("dsb" ::: "memory");
}

/* INIT: prove that the private window is real, writable, distinct RAM before anything is
   stored there (an MMU or address mistake shows up here, with a clear error, instead of as a
   corrupted ROM later). */
static int ram_probe(zzc_u32 addr, zzc_u32 pattern)
{
    volatile zzc_u32 *p = (volatile zzc_u32 *)addr;
    zzc_u32 old = *p, got;
    *p = pattern;
    __asm__ volatile("dsb" ::: "memory");
    got = *p;
    *p = old;
    return got == pattern;
}

/* The arena regions as the MMU really maps them (ATS1CPR): inner attributes 5 = WB/WA. The
   guard after the arena must fault. Published for the exit report. */
static void publish_arena_par(void)
{
    ZZC_SH(ZZC_SH_PAR_BSS)       = zzc_mmu_par(ZZC_ARM_BSS);
    ZZC_SH(ZZC_SH_PAR_HEAP)      = zzc_mmu_par(ZZC_ARM_SBRK);
    ZZC_SH(ZZC_SH_PAR_ENGINE)    = zzc_mmu_par(ZZC_ARM_ARENA);
    ZZC_SH(ZZC_SH_PAR_STORE)     = zzc_mmu_par(ZZC_ARM_ROMSTORE);
    ZZC_SH(ZZC_SH_PAR_STORE_END) = zzc_mmu_par(ZZC_ARM_ROMSTORE_END - 4u);
    ZZC_SH(ZZC_SH_PAR_INCOMING)  = zzc_mmu_par(ZZC_ARM_INCOMING);
    ZZC_SH(ZZC_SH_PAR_GUARD)     = zzc_mmu_par(ZZC_ARM_ARENA_LIMIT);
}

static void cmd_init(void)
{
    static const zzc_u32 probes[10] = {
        ZZC_ARM_ROMSTORE, ZZC_ARM_ROMSTORE_END - 4u, ZZC_ARM_SBRK, ZZC_ARM_SBRK_END - 4u,
        ZZC_ARM_ARENA, ZZC_ARM_ARENA_END - 4u, ZZC_ARM_INCOMING, ZZC_ARM_INCOMING_END - 4u,
        ZZC_ARM_STAGE, ZZC_ARM_BSS_END - 4u
    };
    zzc_u32 i;
    for (i = 0; i < 10u; i++) {
        if (!ram_probe(probes[i], 0x5AA55AA5u ^ (i * 0x01010101u)) ||
            !ram_probe(probes[i], 0xA55AA55Au ^ (i * 0x01010101u))) {
            zzc_fatal(ZZC_ERR_MEMMAP, probes[i]);
            return;
        }
    }
    publish_arena_par();
    ZZC_SH(ZZC_SH_ERROR) = ZZC_ERR_NONE;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_INIT_OK;
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
}

/* Pacer locked on the display.
 *
 * The launcher's screen mode runs at the rate of the board, but Core1's frame grid and the vblank
 * keep an arbitrary phase. When a vblank falls inside the window where
 * frames finish (2.7 to 12 ms after the frame start, depending on the scene), two frames can be
 * ready within one vblank interval: the second waits a whole refresh, no buffer is free for the
 * next one, and that next frame is emulated but never drawn.
 * The launcher writes FLIP_SEQ as soon as it sees the firmware's PAN acknowledge (1 ms tick).
 * Core1 time-stamps that change and slews its frame grid by at most 100 us per frame, so that
 * the acknowledge is seen 1.5 ms after the frame start: the vblank then sits in the first
 * millisecond of the frame, where no frame is ever finished. The emulation keeps its rate on
 * average; only the phase moves. */
#define ZZC_VL_TARGET   (ZZC_PMU_PER_US * 1500u)
#define ZZC_VL_MAX_STEP (ZZC_PMU_PER_US * 100u)
zzc_u32 g_zzc_frame_no;
static zzc_u32 g_frame_start, g_vl_seq, g_vl_t, g_vl_samples, g_vl_locked;
static int g_vl_have, g_vl_err_f;
static zzc_s32 g_vl_adj_total;

void zzc_vlock_poll(void)
{
    zzc_u32 s = ZZC_SH(ZZC_SH_FLIP_SEQ);
    if (s != g_vl_seq) {
        g_vl_seq = s;
        g_vl_t = zzc_pmu_cycles();
        g_vl_have = 1;
    }
}

static void vlock_frame_end(void)
{
    zzc_s32 e, adj;
    if (!g_vl_have) return;
    g_vl_have = 0;
    /* an ack seen while waiting at the end of the previous frame gives a negative value
       here (frequent when the work is short): fold it into the frame. */
    e = (zzc_s32)(g_vl_t - g_frame_start);
    if (e < -(zzc_s32)(2u * g_zzc_pace_period) || e > (zzc_s32)(2u * g_zzc_pace_period)) return;
    while (e < 0) e += (zzc_s32)g_zzc_pace_period;
    while (e >= (zzc_s32)g_zzc_pace_period) e -= (zzc_s32)g_zzc_pace_period;
    ZZC_SH(ZZC_SH_VL_PHASE_US) = (zzc_u32)e / ZZC_PMU_PER_US;
    e -= (zzc_s32)ZZC_VL_TARGET;
    if (e > (zzc_s32)(g_zzc_pace_period / 2u)) e -= (zzc_s32)g_zzc_pace_period;
    if (e < -(zzc_s32)(g_zzc_pace_period / 2u)) e += (zzc_s32)g_zzc_pace_period;
    g_vl_err_f += (e - g_vl_err_f) / 8;
    g_vl_samples++;
    if (g_vl_err_f < (zzc_s32)(ZZC_PMU_PER_US * 500u) && g_vl_err_f > -(zzc_s32)(ZZC_PMU_PER_US * 500u)) g_vl_locked++;
    ZZC_SH(ZZC_SH_VL_ERR_US) = (zzc_u32)(g_vl_err_f / (zzc_s32)ZZC_PMU_PER_US);
    ZZC_SH(ZZC_SH_VL_SAMPLES) = g_vl_samples;
    ZZC_SH(ZZC_SH_VL_LOCKED) = g_vl_locked;
    if (ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_VLOCK) { ZZC_SH(ZZC_SH_VL_ENABLED) = 0; return; }
    ZZC_SH(ZZC_SH_VL_ENABLED) = 1;
    /* ack later than wanted -> start the next frames later (and the reverse) */
    adj = g_vl_err_f / 4;
    if (adj > (zzc_s32)ZZC_VL_MAX_STEP) adj = (zzc_s32)ZZC_VL_MAX_STEP;
    if (adj < -(zzc_s32)ZZC_VL_MAX_STEP) adj = -(zzc_s32)ZZC_VL_MAX_STEP;
    g_next_deadline += (zzc_u32)adj;
    g_vl_adj_total += adj / (zzc_s32)ZZC_PMU_PER_US;
    ZZC_SH(ZZC_SH_VL_ADJ_US) = (zzc_u32)g_vl_adj_total;
}

static void pace_init(void)
{
    g_run_t0 = zzc_pmu_cycles();
    g_next_deadline = g_run_t0 + g_zzc_pace_period;
    g_frame_start = g_run_t0;
    g_vl_seq = ZZC_SH(ZZC_SH_FLIP_SEQ);
    g_vl_have = 0; g_vl_err_f = 0; g_vl_samples = 0; g_vl_locked = 0; g_vl_adj_total = 0;
    g_zzc_frame_no = 0;
    g_pace_waits = g_pace_catchup = g_pace_hard = g_pace_max_late = 0;
}

/* Pacer: absolute deadline, wrap-safe, catch-up bounded to ONE frame.
   A light frame waits less and absorbs the previous overrun; only a lateness of a whole frame
   or more triggers a hard resync. It can never run faster than the arcade refresh. */
#define ZZC_PUMP_EVERY_CYCLES (ZZC_PMU_PER_US * 500u)      /* every 0.5 ms */

static void pace_frame(void)
{
    zzc_u32 now;
    zzc_s32 delta;

    vlock_frame_end();                   /* may move this frame's deadline by up to 100 us */
    now = zzc_pmu_cycles();
    delta = (zzc_s32)(g_next_deadline - now);

    if (delta > 0) {
        zzc_u32 next_pump = now;
        g_pace_waits++;
        do {
            now = zzc_pmu_cycles();
            if ((zzc_s32)(now - next_pump) >= 0) {        /* keep the PCM ring fed while waiting */
                zzc_audio_pump();
                next_pump = now + ZZC_PUMP_EVERY_CYCLES;
            }
        } while ((zzc_s32)(g_next_deadline - now) > 0);
    } else {
        zzc_u32 late = now - g_next_deadline;
        if (late > g_pace_max_late) g_pace_max_late = late;
        if (late >= g_zzc_pace_period) {
            g_next_deadline = now;               /* too far behind: resynchronise */
            g_pace_hard++;
        } else {
            g_pace_catchup++;                    /* small overrun: absorbed next frame */
        }
    }
    g_frame_start = g_next_deadline;     /* nominal start of the next frame */
    g_next_deadline += g_zzc_pace_period;

    ZZC_SH(ZZC_SH_PACE_WAITS) = g_pace_waits;
    ZZC_SH(ZZC_SH_PACE_CATCHUP) = g_pace_catchup;
    ZZC_SH(ZZC_SH_PACE_HARD) = g_pace_hard;
    ZZC_SH(ZZC_SH_PACE_MAX_LATE_US) = g_pace_max_late / ZZC_PMU_PER_US;
    ZZC_SH(ZZC_SH_TOTAL_RUN_CYC) = zzc_pmu_cycles() - g_run_t0;
}

static void cmd_start(void)
{
    if (!zzc_rom_ready()) {
        zzc_fatal(ZZC_ERR_NOT_READY, 0);
        return;
    }
    if (!g_machine_inited) {
        if (zzc_machine_init() != 0) {
            zzc_fatal(ZZC_ERR_ENGINE_INIT, ZZC_SH(ZZC_SH_ARENA_USED));
            return;
        }
        g_machine_inited = 1;
    }
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_ENGINE_OK;
    zzc_video_reset();
    zzc_audio_reset();
    if (zzc_machine_reset() != 0) {
        zzc_machine_publish();
        zzc_fatal(ZZC_ERR_CPU_RESET, ZZC_SH(ZZC_SH_CPU_PC));
        return;
    }
    /* The sound chip runs from the first frame: enabling it from the 68k across the Zorro bus
       would race with the game's first sounds. PCM output stays gated by PCM_ENABLE until AHI
       is up. */
    ZZC_SH(ZZC_SH_SND_ENABLE) = 1;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_CPU_RESET_OK;
    ZZC_SH(ZZC_SH_FRAME) = 0;
    ZZC_SH(ZZC_SH_PAUSED_FRAMES) = 0;
    g_pf_work = g_pf_pace = 0;
    g_skip_run = g_skip_run_max = g_skipped = 0;
    g_pf_frames = 0;
    g_pf_work_max = 0;
    ZZC_SH(ZZC_SH_PROF_FRAMES) = 0;
    zzc_machine_publish();
    pace_init();
    g_running = 1;
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_RUNNING;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_RUNNING;
}

/* settings memory: the launcher's bytes are in the staging window */
static void cmd_nv_put(void)
{
    static zzc_u8 buf[ZZC_NV_MAX];
    zzc_u32 n = ZZC_SH(ZZC_SH_NV_LEN), i;
    const volatile zzc_u8 *st = (const volatile zzc_u8 *)ZZC_ARM_STAGE;

    ZZC_SH(ZZC_SH_NV_STATE) = 2u;
    if (n == 0u || n > ZZC_NV_MAX) return;
    for (i = 0; i < n; i++) buf[i] = st[i];
    if ((zzc_crc32_update(0xFFFFFFFFu, buf, n) ^ 0xFFFFFFFFu) != ZZC_SH(ZZC_SH_NV_CRC)) return;
    if (zzc_machine_nv_put(buf, n) == 0) ZZC_SH(ZZC_SH_NV_STATE) = 0u;   /* 1 once the board has taken them */
}

static void cmd_nv_get(void)
{
    static zzc_u8 buf[ZZC_NV_MAX];
    zzc_u32 n = g_machine_inited ? zzc_machine_nv_get(buf, ZZC_NV_MAX) : 0u, i;
    volatile zzc_u8 *st = (volatile zzc_u8 *)ZZC_ARM_STAGE;

    for (i = 0; i < n; i++) st[i] = buf[i];
    __asm__ volatile("dsb" ::: "memory");
    ZZC_SH(ZZC_SH_NV_CRC) = n ? (zzc_crc32_update(0xFFFFFFFFu, buf, n) ^ 0xFFFFFFFFu) : 0u;
    ZZC_SH(ZZC_SH_NV_LEN) = n;
}

static void process_command(zzc_u32 cmd)
{
    switch (cmd) {
    case ZZC_CMD_INIT:
        cmd_init();
        break;
    case ZZC_CMD_ROM_BEGIN:
        g_running = 0;
        g_machine_inited = 0;
        zzc_rom_begin();
        break;
    case ZZC_CMD_FILE_BEGIN:
        (void)zzc_rom_file_begin(ZZC_SH(ZZC_SH_ROM_LENGTH), ZZC_SH(ZZC_SH_ROM_HINT));
        break;
    case ZZC_CMD_FILE_CHUNK:
        (void)zzc_rom_file_chunk(ZZC_SH(ZZC_SH_ROM_OFFSET), ZZC_SH(ZZC_SH_ROM_LENGTH));
        break;
    case ZZC_CMD_FILE_END:
        (void)zzc_rom_file_end();
        break;
    case ZZC_CMD_ROM_COMMIT:
        (void)zzc_rom_commit();
        break;
    case ZZC_CMD_START:
        cmd_start();
        break;
    case ZZC_CMD_SELFTEST:
        __asm__ volatile("udf #0");          /* proves the exception vectors report correctly */
        break;
    case ZZC_CMD_NV_PUT:
        cmd_nv_put();
        break;
    case ZZC_CMD_NV_GET:
        cmd_nv_get();
        break;
    case ZZC_CMD_STOP:
        g_running = 0;
        stack_measure();
        ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_STOPPING;
        break;
    default:
        break;
    }
}

static zzc_u64 g_pf_ev[ZZC_PMU_NEV];     /* PMU event totals over the work time */
static zzc_u32 g_pf_late;

/* The game and its sound always run; the picture is skipped when drawing it would end this
   frame more than a quarter of a frame after its deadline (deadlines are absolute, so a run of
   slightly long frames adds up to one skipped picture now and then). Never more than
   ZZC_SKIP_MAX pictures in a row: beyond that the pacer slows the game down instead.
   The Neo Geo driver draws inside its frame: the choice is made BEFORE the frame, from the cost of
   the last frame that drew a picture and of the last presentation. */
#define ZZC_SKIP_MAX 3u
static zzc_u32 g_drawn_frame_cost;       /* PMU cycles of the last frame that drew its picture */

static int picture_is_late(void)
{
    zzc_s32 over;
    if (ZZC_SH(ZZC_SH_RUN_FLAGS) & (ZZC_RUNF_NO_PACE | ZZC_RUNF_NO_SKIP)) return 0;
    if (g_skip_run >= ZZC_SKIP_MAX) return 0;
    over = (zzc_s32)(zzc_pmu_cycles() + g_drawn_frame_cost + zzc_video_last_cost() - g_next_deadline);
    return over > (zzc_s32)(g_zzc_pace_period / 4u);
}

static void run_one_frame(void)
{
    zzc_u32 fw0, fw1, work, f, e0[ZZC_PMU_NEV], e1[ZZC_PMU_NEV], k;

    zzc_u16 *target = 0;
    zzc_u32 width, t0;

    zzc_pmu_events(e0);
    fw0 = zzc_pmu_cycles();
    g_zzc_frame_no++;
    if (picture_is_late()) {
        g_skipped++;
        if (++g_skip_run > g_skip_run_max) g_skip_run_max = g_skip_run;
    } else {
        target = zzc_video_target();     /* 0 when the 68k has no buffer for us yet */
        if (target) g_skip_run = 0;
    }
    t0 = zzc_pmu_cycles();
    width = zzc_machine_frame(target);
    if (target) g_drawn_frame_cost = zzc_pmu_cycles() - t0;
    zzc_snd_rate_control();              /* after the frame's samples are queued */
    ZZC_SH(ZZC_SH_FRAME)++;
    if (target) zzc_video_present(width);
    zzc_audio_pump();
    fw1 = zzc_pmu_cycles();
    zzc_pmu_events(e1);
    work = fw1 - fw0;
    for (k = 0; k < ZZC_PMU_NEV; k++) g_pf_ev[k] += (zzc_u64)(e1[k] - e0[k]);
    if (work > g_zzc_pace_period) g_pf_late++;

    g_pf_frames++;
    f = g_pf_frames;
    g_pf_work += (zzc_u64)work;
    if (work > g_pf_work_max) g_pf_work_max = work;

    if (ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_ERROR) {
        g_running = 0;
    } else if (!(ZZC_SH(ZZC_SH_RUN_FLAGS) & ZZC_RUNF_NO_PACE)) {
        zzc_u32 pc0 = zzc_pmu_cycles();
        pace_frame();
        g_pf_pace += (zzc_u64)(zzc_pmu_cycles() - pc0);
    }

    ZZC_SH(ZZC_SH_PROF_FRAMES) = f;
    ZZC_SH(ZZC_SH_PROF_WORK_US)      = (zzc_u32)(g_pf_work / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_PROF_PACE_US)      = (zzc_u32)(g_pf_pace / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_PROF_WORK_MAX_US)  = g_pf_work_max / ZZC_PMU_PER_US;
    ZZC_SH(ZZC_SH_PROF_WORK_LAST_US) = work / ZZC_PMU_PER_US;
    ZZC_SH(ZZC_SH_WORK_LATE)   = g_pf_late;
    ZZC_SH(ZZC_SH_SKIPPED)     = g_skipped;
    ZZC_SH(ZZC_SH_SKIP_RUN_MAX) = g_skip_run_max;
    ZZC_SH(ZZC_SH_IPC_X100)    = g_pf_work ? (zzc_u32)((g_pf_ev[0] * 100u) / g_pf_work) : 0u;
    ZZC_SH(ZZC_SH_INSTR_K)     = (zzc_u32)(g_pf_ev[0] / f / 1000u);
    ZZC_SH(ZZC_SH_BR_MISS)     = (zzc_u32)(g_pf_ev[1] / f);
    ZZC_SH(ZZC_SH_L1D_REFILL)  = (zzc_u32)(g_pf_ev[2] / f);
    ZZC_SH(ZZC_SH_L1I_REFILL)  = (zzc_u32)(g_pf_ev[3] / f);
    ZZC_SH(ZZC_SH_DSTALL_US)   = (zzc_u32)(g_pf_ev[4] / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_ISTALL_US)   = (zzc_u32)(g_pf_ev[5] / ZZC_PMU_PER_US / f);
    zzc_snd_publish();
    zzc_machine_publish();
}

/* Entered from zzc_entry.S on the private stack, caches and MMU still off. */
void zzc_core1_main(void)
{
    zzc_u32 seq;

    zero_bss();
    mmu_init();
    stack_paint();
    shared_defaults();
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_MMU_OK;
    zz_install_vectors();
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_VECTORS_OK;
    zzc_pmu_enable();
    run_init_array();                        /* C++ static constructors, if any */

    g_running = 0;
    g_machine_inited = 0;
    g_last_cmd_seq = ZZC_SH(ZZC_SH_CMD_SEQ);
    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_READY;
    ZZC_SH(ZZC_SH_DIAG) = ZZC_DIAG_READY;
    __asm__ volatile("dsb" ::: "memory");

    for (;;) {
        ZZC_SH(ZZC_SH_HEARTBEAT)++;
        seq = ZZC_SH(ZZC_SH_CMD_SEQ);
        if (seq != g_last_cmd_seq) {
            g_last_cmd_seq = seq;
            process_command(ZZC_SH(ZZC_SH_COMMAND));
            ZZC_SH(ZZC_SH_ACK_SEQ) = seq;
            __asm__ volatile("dsb" ::: "memory");
        }

        if (ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_STOPPING)
            break;

        if (g_running && ZZC_SH(ZZC_SH_STATUS) == ZZC_ST_RUNNING) {
            /* PAUSE: freeze the whole machine - 68000, Z80, YM2610 and the renderer -
               but keep pacing so we neither spin nor drift. The display holds the last
               completed frame and AHI pads silence. Nothing is reset. */
            if (ZZC_SH(ZZC_SH_PAUSE)) {
                ZZC_SH(ZZC_SH_PAUSED_FRAMES)++;
                zzc_snd_push_silence(373u);          /* one frame of silence (22050 / 59.19): no AHI underrun */
                pace_frame();
                continue;
            }
            run_one_frame();
        }
    }

    ZZC_SH(ZZC_SH_STATUS) = ZZC_ST_STOPPED;
    __asm__ volatile("dsb" ::: "memory");
    for (;;) {
        __asm__ volatile("wfe");
    }
}
