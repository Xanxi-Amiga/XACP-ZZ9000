/*
 * zzc_sound.c - sound boards of ZZCPS-2: the QSound board and, kept from ZZCPS-1, the CPS-1
 * one (Z80 + YM2151 + MSM6295) described below.
 *
 * Hardware (MAME cps1.cpp, sub_map / cps1_10MHz, "verified on pcb"):
 *   Z80 @ 3.579545 MHz
 *   YM2151 @ 3.579545 MHz, IRQ -> Z80 INT, both outputs to mono at 0.35
 *   MSM6295 @ 1 MHz, pin 7 high (7575.76 Hz), to mono at 0.30
 *   0000-7FFF ROM            8000-BFFF banked ROM (2 banks of 0x4000 at file offset 0x8000)
 *   D000-D7FF RAM            F000/F001 YM2151       F002 MSM6295
 *   F004 bank select (bit 0) F006 MSM6295 pin 7 (bit 0)
 *   F008 sound command latch F00A sound fade latch  (written by the 68000 at 800181 / 800189)
 *
 * Infrastructure kept from zzrastan_sound.c: CZ80 with PicoDrive's direct read/write maps and
 * fetch table, the Jarek YM2151 backend as single authority for timers/status/IRQ, the
 * level-sensitive IRQ line pushed to CZ80 the instant it changes, the FM FIFO with "always
 * generate, drop the oldest on overflow", the discard-while-PCM-is-off rule, 64-bit profiling.
 *
 * Differences from the ZZRastan sound board:
 *   - no PC060HA: the CPS-1 latches are plain bytes with no handshake and no NMI;
 *   - MSM6295 instead of MSM5205;
 *   - scheduling: instead of ten fixed Z80 slices per frame, zzc_snd_sync(target) runs the Z80
 *     up to an ABSOLUTE clock, stopping at every YM2151 timer overflow so that the timer IRQ
 *     reaches the Z80 on the right cycle. It is called after each 68000 slice and, as in
 *     FB Alpha (PsndSyncZ80), just before every sound latch write.
 *
 * ASCII only.
 */
#include "zzc.h"
#include "zzc_limiter.h"
#include "zzc_msm6295.h"
#include "cz80.h"

/* YM2151 backend (zzc_ym_jarek.c) */
extern void zzr_jarek_reset(void);
extern void zzr_jarek_write_addr(unsigned char v);
extern void zzr_jarek_write_data(unsigned char v);
extern void zzr_jarek_generate(short *dst, unsigned int count);
extern int  zzr_jarek_advance(unsigned int clocks);
extern unsigned char zzr_jarek_status(void);
extern unsigned int zzr_jarek_stat(unsigned int i);
extern unsigned int zzr_jarek_clocks_to_next(void);

/* QSound board (zzc_qsound.c, zzc_kabuki.c; Z80 shared RAM allocated by cps_mem.cpp) */
extern void zzc_qs_init(const zzc_u8 *rom, zzc_u32 len, zzc_u32 rate);
extern void zzc_qs_write(int a, int d);
extern void zzc_qs_render(int *accl, int *accr, zzc_u32 n);
extern zzc_u32 zzc_qs_stat(int i);
extern zzc_u8 *CpsZRamC0, *CpsZRamF0;
#define ZZC_QS_DATA_OFF   0x80000u       /* decoded data view of 0x0000-0x7FFF (zzc_cps_load.cpp) */
#define ZZC_QS_OP_OFF     0x88000u       /* decoded opcode view */
#define ZZC_QS_IRQ_HZ     250u           /* MAME qsound: 8 MHz / 32000, "measured 250Hz" */

/* sound latches, owned by the 68000 side (zzc_cps_run.cpp, written by cps1/cps_rw.cpp) */
extern unsigned char PsndCode, PsndFade;

/* PicoDrive's CZ80 build resolves memory through global page tables instead of the callbacks.
   Each entry is (ptr >> 1); MAP_FLAG marks a handler. 1 KiB pages. */
#define ZZC_Z80_MEM_SHIFT 10
#define ZZC_Z80_PAGES     (0x10000 >> ZZC_Z80_MEM_SHIFT)
#define ZZC_MAP_FLAG      ((uptr)1 << (sizeof(uptr) * 8 - 1))
uptr z80_read_map [ZZC_Z80_PAGES];
uptr z80_write_map[ZZC_Z80_PAGES];

#define ZZC_OUT_RATE      ZZC_PCM_RATE
#define ZZC_BLOCK         64u            /* samples generated per call at most */
#define ZZC_MAX_CHUNK     4096u          /* Z80 cycles per step at most (~25 samples) */

static cz80_struc g_z80;
static zzc_u8  g_z80_ram[0x800];         /* D000-D7FF */
static const zzc_u8 *g_z80_rom;
static zzc_u32 g_bank;                   /* 0 or 1 */
static int     g_snd_ready;
static zzc_u64 g_z80_clock;              /* absolute Z80 clock reached */
static zzc_u32 g_out_acc;                /* fractional sample accumulator */

static int     g_qs;                     /* 1 = QSound board */
static zzc_u64 g_qs_next_irq;            /* absolute Z80 clock of the next 250 Hz interrupt */
static zzc_u32 g_qs_irq_period;
static zzc_u8  g_qs_cmd_hi, g_qs_cmd_lo;
static zzc_u32 g_qs_irqs;
static zzc_u8  g_ym_reg;
static int     g_ym_irq;
static int     g_oki_pin7;

zzc_s16 g_fm_fifo[ZZC_FM_FIFO_SAMPLES];
zzc_s16 g_fm_fifo_r[ZZC_FM_FIFO_SAMPLES];   /* right channel when stereo */
zzc_u32 g_fm_wr, g_fm_rd;
static int g_pcm_was_on;

/* statistics */
static zzc_u32 g_ym_writes, g_ym_irqs, g_ym_keyon, g_bank_changes, g_latch_reads, g_z80_resets;
static zzc_u32 g_clip;                   /* output samples clipped at +/-32767 */
/* Level of the QSound mix.
   The QSound model is FB Alpha 2012's high-level one: it plays the 16 voices and ignores the rest
   of the chip. Compared with the model written from the chip's own program (FBNeo qs_c.cpp, the
   same one as MAME's qsoundhle.cpp), same registers and same samples in both: in the chip's normal
   mode a voice comes out at 0.44 to 0.50 of this level, and the chip saturates the sum of the
   voices at a raw peak of 46341 (centred voices) to 65536 (voices on one side) in these units.
   The mix is kept at full level, and the few games that go past 16 bits (Super Puzzle Fighter II
   Turbo reaches about 3 times full scale) are handled by the look-ahead limiter (zzc_limiter.c),
   which turns down only those passages. A game that stays within 16 bits goes through untouched,
   1.4 ms later. The report gives the raw peak, the samples the limiter scaled, its lowest gain
   and the samples clipped (0 expected). */
#define ZZC_QSOUND_LEVEL_PCT 100u
static int     g_gain_q8 = 256;
static zzc_u32 g_level_pct = 100u;
static zzc_u32 g_peak_raw;               /* peak of the mix before the level and the clip */
static zzc_u32 g_samples, g_peak, g_aq_drop_old, g_aq_highwater, g_aq_discarded;
zzc_u32 g_zzc_snd_pmu_nested;            /* running PMU total, read by zzc_cps_run.cpp */
static zzc_u64 g_prof_z80, g_prof_ym, g_prof_oki, g_prof_total;

/* ------------------------------------------------------------------------------------------ */
/* Called by the Jarek IRQ handler - the core is the single authority for the YM IRQ line.
   The Z80's IM1 handler acknowledges the timer in the middle of Cz80_Exec(); the line must
   follow at once or EI would re-enter the handler on a stale level. */
void zzr_z80_set_irq(int level)
{
    if (level != g_ym_irq) {
        g_ym_irq = level;
        Cz80_Set_IRQ(&g_z80, 0, level ? 1 : 0);
        if (level) g_ym_irqs++;
    }
}

static UINT8 z80_in_port(UINT16 port)  { (void)port; return 0xFFu; }   /* open bus */
static void  z80_out_port(UINT16 port, UINT8 v) { (void)port; (void)v; }

static void bank_map(void)
{
    /* MAME: configure_entries(0, 2, base + 0x10000, 0x4000) with the second half of the file
       loaded at 0x10000, i.e. bank n = file offset 0x8000 + n * 0x4000. */
    const zzc_u8 *bank = g_z80_rom + 0x8000u + g_bank * 0x4000u;
    zzc_u32 i;
    Cz80_Set_Fetch(&g_z80, 0x8000, 0xBFFF, (FPTR)bank);
    for (i = (0x8000u >> ZZC_Z80_MEM_SHIFT); i < (0xC000u >> ZZC_Z80_MEM_SHIFT); i++)
        z80_read_map[i] = ((uptr)(bank - 0x8000u) >> 1);
}

static UINT8 z80_read(UINT32 a)
{
    a &= 0xFFFFu;
    switch (a) {
    case 0xF000u: return 0xFFu;                  /* YM2151 data port reads back nothing */
    case 0xF001u: return zzr_jarek_status();
    case 0xF002u: return zzc_oki_read();
    case 0xF008u: g_latch_reads++; return PsndCode;
    case 0xF00Au: return PsndFade;
    default: break;
    }
    return 0u;
}

static void z80_write(UINT32 a, UINT8 d)
{
    a &= 0xFFFFu;
    switch (a) {
    case 0xF000u:
        g_ym_reg = d;
        zzr_jarek_write_addr(d);
        break;
    case 0xF001u:
        g_ym_writes++;
        if (g_ym_reg == 0x08u && (d & 0x78u) != 0u) g_ym_keyon++;
        zzr_jarek_write_data(d);                 /* may raise or clear the IRQ line at once */
        break;
    case 0xF002u:
        zzc_oki_write(d);
        break;
    case 0xF004u:
        {
            zzc_u32 nb = (zzc_u32)(d & 1u);
            if (nb != g_bank) {
                g_bank = nb;
                g_bank_changes++;
                bank_map();
            }
        }
        break;
    case 0xF006u:
        g_oki_pin7 = (d & 1u) ? 1 : 0;
        zzc_oki_set_pin7(g_oki_pin7);
        break;
    default:
        break;                                   /* ROM and unmapped space ignore writes */
    }
}

static void z80_hard_reset(void)
{
    Cz80_Reset(&g_z80);
    Cz80_Set_Reg(&g_z80, CZ80_SP, 0xFFFF);       /* as PicoDrive and ZZRastan do */
    g_ym_irq = 0;
    Cz80_Set_IRQ(&g_z80, 0, 0);
}

/* ------------------------------------------------------------------------------------------ */
/* QSound board, FB Alpha 2012 qs_z.cpp / MAME qsound_sub_map:
 *   0000-7FFF Kabuki ROM: opcodes and data decoded apart (CZ80_ENCRYPTED_ROM)
 *   8000-BFFF bank (0xD003 & 0x0F) = ROM file offset 0x8000 + bank * 0x4000, not encrypted;
 *             a bank past the end of the file maps bank 0
 *   C000-CFFF shared RAM 1 (68000 0xF18000-0xF19FFF, odd bytes)
 *   D000/D001 QSound data high / low, D002 QSound register (write), D007 QSound ready (0x80)
 *   F000-FFFF shared RAM 2 (68000 0xF1E000-0xF1FFFF) */
static void qs_bank_map(void)
{
    zzc_u32 off = 0x8000u + (g_bank << 14), i;
    const zzc_u8 *bank;
    if (off + 0x4000u > g_zzc_game->z80_size)
        off = 0x8000u;
    bank = g_z80_rom + off;
    Cz80_Set_Fetch(&g_z80, 0x8000, 0xBFFF, (FPTR)bank);
    for (i = (0x8000u >> ZZC_Z80_MEM_SHIFT); i < (0xC000u >> ZZC_Z80_MEM_SHIFT); i++)
        z80_read_map[i] = ((uptr)(bank - 0x8000u) >> 1);
}

static UINT8 qs_read(UINT32 a)
{
    a &= 0xFFFFu;
    if (a == 0xD007u) return 0x80u;              /* ready all the time (FB Alpha, MAME HLE) */
    return 0u;
}

static void qs_write(UINT32 a, UINT8 d)
{
    a &= 0xFFFFu;
    switch (a) {
    case 0xD000u: g_qs_cmd_hi = d; break;
    case 0xD001u: g_qs_cmd_lo = d; break;
    case 0xD002u: zzc_qs_write((int)d, ((int)g_qs_cmd_hi << 8) | g_qs_cmd_lo); g_ym_writes++; break;
    case 0xD003u:
        {
            zzc_u32 nb = (zzc_u32)(d & 0x0Fu);
            if (nb != g_bank) { g_bank = nb; g_bank_changes++; qs_bank_map(); }
        }
        break;
    default: break;                              /* ROM and unmapped space ignore writes */
    }
}

static int qs_init(void)
{
    zzc_u32 i;
    const zzc_u8 *data = g_z80_rom + ZZC_QS_DATA_OFF, *ops = g_z80_rom + ZZC_QS_OP_OFF;

    if (!CpsZRamC0 || !CpsZRamF0)
        return 1;
    g_qs = 1;
    g_qs_cmd_hi = g_qs_cmd_lo = 0;
    g_qs_irqs = 0;
    g_qs_irq_period = g_zzc_game->z80_hz / ZZC_QS_IRQ_HZ;
    g_qs_next_irq = g_qs_irq_period;

    for (i = 0; i < ZZC_Z80_PAGES; i++) {
        zzc_u32 page = i << ZZC_Z80_MEM_SHIFT;
        if (page < 0x8000u)
            z80_read_map[i] = ((uptr)data >> 1);
        else if (page < 0xC000u)
            z80_read_map[i] = ((uptr)(g_z80_rom) >> 1);          /* set by qs_bank_map() */
        else if (page < 0xD000u)
            z80_read_map[i] = (((uptr)CpsZRamC0 - 0xC000u) >> 1);
        else if (page >= 0xF000u)
            z80_read_map[i] = (((uptr)CpsZRamF0 - 0xF000u) >> 1);
        else
            z80_read_map[i] = ((uptr)qs_read >> 1) | ZZC_MAP_FLAG;

        if (page >= 0xC000u && page < 0xD000u)
            z80_write_map[i] = (((uptr)CpsZRamC0 - 0xC000u) >> 1);
        else if (page >= 0xF000u)
            z80_write_map[i] = (((uptr)CpsZRamF0 - 0xF000u) >> 1);
        else
            z80_write_map[i] = ((uptr)qs_write >> 1) | ZZC_MAP_FLAG;
    }

    zzc_qs_init(g_zzc_qs, g_zzc_game->qs_size, ZZC_OUT_RATE);

    Cz80_Init(&g_z80);
    Cz80_Set_ReadB(&g_z80, qs_read);
    Cz80_Set_WriteB(&g_z80, qs_write);
    Cz80_Set_INPort(&g_z80, z80_in_port);
    Cz80_Set_OUTPort(&g_z80, z80_out_port);
    /* Fetch tables: data view first, then the opcode view over it (Cz80_Set_Fetch clears the
       opcode offset of its pages). The bank and the two RAMs run unencrypted code. */
    Cz80_Set_Fetch(&g_z80, 0x0000, 0x7FFF, (FPTR)data);
    Cz80_Set_Encrypt_Range(&g_z80, 0x0000, 0x7FFF, (UINT32)(uptr)ops);
    qs_bank_map();
    Cz80_Set_Fetch(&g_z80, 0xC000, 0xCFFF, (FPTR)CpsZRamC0);
    Cz80_Set_Fetch(&g_z80, 0xF000, 0xFFFF, (FPTR)CpsZRamF0);

    z80_hard_reset();
    g_snd_ready = 1;
    return 0;
}

int zzc_snd_init(void)
{
    zzc_u32 i;

    g_snd_ready = 0;
    g_z80_rom = g_zzc_z80;
    for (i = 0; i < sizeof(g_z80_ram); i++) g_z80_ram[i] = 0;
    g_bank = 0;
    g_z80_clock = 0;
    g_out_acc = 0;
    g_ym_reg = 0;
    g_ym_irq = 0;
    g_oki_pin7 = g_zzc_game->oki_pin7;
    g_fm_wr = g_fm_rd = 0;
    g_pcm_was_on = 0;
    g_ym_writes = g_ym_irqs = g_ym_keyon = g_bank_changes = g_latch_reads = g_z80_resets = 0;
    g_samples = g_peak = g_aq_drop_old = g_aq_highwater = g_aq_discarded = 0;
    g_clip = 0;
    g_peak_raw = 0;
    zzc_lim_reset();
    g_level_pct = (g_zzc_game->sound == ZZC_SND_QSOUND) ? ZZC_QSOUND_LEVEL_PCT : 100u;
    g_gain_q8 = (int)((g_level_pct * 256u + 50u) / 100u);
    g_prof_z80 = g_prof_ym = g_prof_oki = g_prof_total = 0;
    g_qs = 0;
    if (g_zzc_game->sound == ZZC_SND_QSOUND)
        return qs_init();

    /* DIRECT maps for plain memory, handlers only where they are needed. CZ80 decodes a
       non-flagged entry as (value << 1) + address, so we store (base - page_base) >> 1. */
    for (i = 0; i < ZZC_Z80_PAGES; i++) {
        zzc_u32 page = i << ZZC_Z80_MEM_SHIFT;
        if (page < 0x8000u)
            z80_read_map[i] = ((uptr)(g_z80_rom) >> 1);
        else if (page < 0xC000u)
            z80_read_map[i] = ((uptr)(g_z80_rom + 0x8000u + g_bank * 0x4000u - 0x8000u) >> 1);
        else if (page >= 0xD000u && page < 0xD800u)
            z80_read_map[i] = (((uptr)g_z80_ram - 0xD000u) >> 1);
        else
            z80_read_map[i] = ((uptr)z80_read >> 1) | ZZC_MAP_FLAG;

        if (page >= 0xD000u && page < 0xD800u)
            z80_write_map[i] = (((uptr)g_z80_ram - 0xD000u) >> 1);
        else
            z80_write_map[i] = ((uptr)z80_write >> 1) | ZZC_MAP_FLAG;
    }

    zzr_jarek_reset();
    zzc_oki_init(g_zzc_oki, g_zzc_game->oki_size, g_zzc_game->oki_hz, g_oki_pin7, ZZC_OUT_RATE);

    Cz80_Init(&g_z80);
    Cz80_Set_ReadB(&g_z80, z80_read);
    Cz80_Set_WriteB(&g_z80, z80_write);
    /* the CPS-1 sound board decodes no Z80 I/O port (MAME: no io map; FB Alpha: ZetInit's
       default handlers). Cz80_Init() leaves IN_Port / OUT_Port NULL, so an IN or OUT opcode
       would call address 0. Found by the host test running every catalog entry on random Z80
       code; a verified ROM never executes one, but the blob must not depend on it. */
    Cz80_Set_INPort(&g_z80, z80_in_port);
    Cz80_Set_OUTPort(&g_z80, z80_out_port);

    /* CZ80 has a SECOND table for OPCODE FETCH, separate from z80_read_map. Cz80_Init() fills
       it with 0xFF = RST 38h; every executable area must be set explicitly.
       The areas FB Alpha maps "in case it tries to fetch" elsewhere keep CZ80's RST 38h. */
    Cz80_Set_Fetch(&g_z80, 0x0000, 0x7FFF, (FPTR)g_z80_rom);
    bank_map();
    Cz80_Set_Fetch(&g_z80, 0xD000, 0xD7FF, (FPTR)g_z80_ram);

    z80_hard_reset();
    g_snd_ready = 1;
    return 0;
}

void zzc_snd_reset_z80(void)
{
    if (!g_snd_ready) return;
    z80_hard_reset();
    g_z80_resets++;
}

/* Generate the audio that belongs to 'clocks' of emulated chip time. Generation is
   UNCONDITIONAL (phases, envelopes and ADPCM positions must advance with emulated time); what
   happens to the samples depends on whether the PCM output is up. */
/* Production rate control. The game is paced by the CPU clock, AHI plays at the rate of its
   own hardware: the two differ by a fraction of a percent (typically some 35 samples per
   second). Instead of throwing queued samples away, the number of
   samples produced per emulated second follows the queue level, within +/- 1.5 %: pitch is
   unchanged (the chips are still rendered at 22050 Hz), only the chip time drifts by that
   fraction against the game. Called once per frame, after the frame's samples are queued. */
/* one AHI buffer (512) in the ring + one frame of production (370, made in a burst during
   the emulation) + margin = 1024 samples, 46 ms. */
#define ZZC_SND_CUSHION 512u                 /* samples kept in the FIFO */
#define ZZC_SND_TARGET  1024u
#define ZZC_SND_TRIM_ABOVE (ZZC_SND_TARGET + 1024u)   /* beyond this, cut the excess at once */
#define ZZC_SND_RATE_SPAN 330                /* +/- 1.5 % of 22050 */
static zzc_u32 g_out_rate = ZZC_OUT_RATE;
static int     g_backlog_f = (int)ZZC_SND_TARGET;
static zzc_u32 g_rate_min = ZZC_OUT_RATE, g_rate_max = ZZC_OUT_RATE;
static zzc_u32 g_backlog_min = 0xFFFFFFFFu, g_backlog_max, g_maxbl_frame, g_first_drop, g_trims, g_prestart;

void zzc_snd_push_silence(zzc_u32 n)
{
    zzc_u32 used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    if (!g_pcm_was_on || used >= ZZC_SND_TARGET) return;       /* keep the queue at its level */
    if (n > ZZC_SND_TARGET - used) n = ZZC_SND_TARGET - used;
    while (n--) { g_fm_fifo[g_fm_wr] = 0; g_fm_fifo_r[g_fm_wr] = 0; g_fm_wr = (g_fm_wr + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u); }
    zzc_audio_pump();
}

void zzc_snd_rate_control(void)
{
    zzc_u32 backlog;
    int adj;

    if (!g_pcm_was_on) { g_out_rate = ZZC_OUT_RATE; return; }
    backlog = ((g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u)) + zzc_audio_ring_used() / (2u * zzc_audio_channels());
    g_backlog_f += ((int)backlog - g_backlog_f) / 8;         /* smooth the 512-sample AHI steps */
    if (zzc_audio_ahi_started() && g_backlog_f > (int)ZZC_SND_TRIM_ABOVE) {
        /* an abnormal excess (the 68k could not play for a while): cut it in one go instead of
           playing ~200 ms late for ten seconds; one audible jump, counted */
        zzc_u32 fifo = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
        zzc_u32 cut = (zzc_u32)g_backlog_f - ZZC_SND_TARGET;
        if (cut > fifo) cut = fifo;
        g_fm_rd = (g_fm_rd + cut) & (ZZC_FM_FIFO_SAMPLES - 1u);
        g_backlog_f -= (int)cut;
        g_trims++;
    }
    adj = ((int)ZZC_SND_TARGET - g_backlog_f) / 4;
    if (adj > ZZC_SND_RATE_SPAN) adj = ZZC_SND_RATE_SPAN;
    if (adj < -ZZC_SND_RATE_SPAN) adj = -ZZC_SND_RATE_SPAN;
    g_out_rate = (zzc_u32)((int)ZZC_OUT_RATE + adj);
    if (g_out_rate < g_rate_min) g_rate_min = g_out_rate;
    if (g_out_rate > g_rate_max) g_rate_max = g_out_rate;
    if (backlog < g_backlog_min) g_backlog_min = backlog;
    if (backlog > g_backlog_max) { g_backlog_max = backlog; g_maxbl_frame = g_zzc_frame_no; }
}

static void generate_for(zzc_u32 clocks)
{
    zzc_u32 n, acc;

    /* clocks <= ZZC_MAX_CHUNK + one instruction, so clocks * g_out_rate fits 32 bits with room */
    acc = g_out_acc + clocks * g_out_rate;
    n = acc / (zzc_u32)g_zzc_game->z80_hz;            /* Z80 and YM2151 share the crystal */
    g_out_acc = acc - n * (zzc_u32)g_zzc_game->z80_hz;

    while (n != 0u) {
        zzc_s16 ym[ZZC_BLOCK], yr[ZZC_BLOCK];    /* yr = right channel (stereo only) */
        int     oki[ZZC_BLOCK], okr[ZZC_BLOCK];
        zzc_u32 k = (n > ZZC_BLOCK) ? ZZC_BLOCK : n, i, used, free_sp, t0, t1;

        if (g_qs) {                              /* QSound, FB Alpha scale (sum >> 8) */
            int stereo = (zzc_audio_channels() == 2u);
            t0 = zzc_pmu_cycles();
            for (i = 0; i < k; i++) { oki[i] = 0; okr[i] = 0; }
            zzc_qs_render(oki, okr, k);
            g_prof_ym += (zzc_u64)(zzc_pmu_cycles() - t0);
            for (i = 0; i < k; i++) {
                int l = oki[i] >> 8, r = okr[i] >> 8;
                if (!stereo) { l = (l + r) >> 1; r = l; }   /* mono: (left + right) / 2 */
                { zzc_u32 a = (zzc_u32)(l < 0 ? -l : l); if (a > g_peak_raw) g_peak_raw = a; }
                { zzc_u32 a = (zzc_u32)(r < 0 ? -r : r); if (a > g_peak_raw) g_peak_raw = a; }
                if (g_gain_q8 != 256) {                     /* the QSound level */
                    l = (l * g_gain_q8) >> 8;
                    r = (r * g_gain_q8) >> 8;
                }
                zzc_lim_process(&l, &r);                    /* peaks over 16 bits turned down */
                if (l > 32767) { l = 32767; g_clip++; }
                if (l < -32768) { l = -32768; g_clip++; }
                if (r > 32767) { r = 32767; g_clip++; }
                if (r < -32768) { r = -32768; g_clip++; }
                ym[i] = (zzc_s16)l;
                yr[i] = (zzc_s16)r;
                { zzc_u32 a = (zzc_u32)(l < 0 ? -l : l); if (a > g_peak) g_peak = a; }
                { zzc_u32 a = (zzc_u32)(r < 0 ? -r : r); if (a > g_peak) g_peak = a; }
            }
            goto queue;
        }
        t0 = zzc_pmu_cycles();
        zzr_jarek_generate(ym, k);               /* (L + R) / 2 at the output rate */
        t1 = zzc_pmu_cycles();
        g_prof_ym += (zzc_u64)(t1 - t0);
        zzc_oki_render(oki, k);
        g_prof_oki += (zzc_u64)(zzc_pmu_cycles() - t1);

        /* MAME routes: YM2151 0.35 per output into mono, MSM6295 0.30.
             YM  : 0.35 * (L + R)       = 0.70 * ym[i]
             OKI : 0.30 * mix / 65536 full scale, mix = signal12 * vol32 -> 0.30 * mix / 2 */
        for (i = 0; i < k; i++) {
            int v = ((int)ym[i] * 70) / 100 + (oki[i] * 15) / 100;
            { zzc_u32 a = (zzc_u32)(v < 0 ? -v : v); if (a > g_peak_raw) g_peak_raw = a; }
            if (g_gain_q8 != 256) v = (v * g_gain_q8) >> 8;
            if (v > 32767) { v = 32767; g_clip++; }
            if (v < -32768) { v = -32768; g_clip++; }
            ym[i] = (zzc_s16)v;
            yr[i] = (zzc_s16)v;
            { zzc_u32 a = (zzc_u32)(v < 0 ? -v : v); if (a > g_peak) g_peak = a; }
        }
queue:
        g_samples += k;
        n -= k;

        if (!ZZC_SH(ZZC_SH_PCM_ENABLE)) {
            g_aq_discarded += k;                 /* advance the chips, keep no backlog */
            g_pcm_was_on = 0;
            continue;
        }
        if (!g_pcm_was_on) {                     /* PCM 0 -> 1: start a clean window */
            zzc_u32 z;
            g_pcm_was_on = 1;
            /* Start with the cushion already queued (silence) so that the first AHI pulls
               find a full buffer; the rate control then holds that level. */
            for (z = 0; z < ZZC_SND_CUSHION; z++) { g_fm_fifo[z] = 0; g_fm_fifo_r[z] = 0; }
            g_fm_rd = 0;
            g_fm_wr = ZZC_SND_CUSHION;
            g_backlog_f = (int)ZZC_SND_TARGET;
            g_out_rate = ZZC_OUT_RATE;
            ZZC_SH(ZZC_SH_PCM_WRITE) = ZZC_SH(ZZC_SH_PCM_READ);
        }
        used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
        if (!zzc_audio_ahi_started() && used + k > ZZC_SND_CUSHION) {
            /* AHI not playing yet: keep only the cushion, so that playback starts in step */
            zzc_u32 drop = used + k - ZZC_SND_CUSHION;
            if (drop > used) drop = used;
            g_fm_rd = (g_fm_rd + drop) & (ZZC_FM_FIFO_SAMPLES - 1u);
            g_prestart += drop;
            used -= drop;
        }
        free_sp = (ZZC_FM_FIFO_SAMPLES - 1u) - used;
        if (free_sp < k) {                       /* overflow: drop the OLDEST queued audio */
            if (!g_first_drop) g_first_drop = g_zzc_frame_no ? g_zzc_frame_no : 1u;
            zzc_u32 drop = k - free_sp;
            g_fm_rd = (g_fm_rd + drop) & (ZZC_FM_FIFO_SAMPLES - 1u);
            g_aq_drop_old += drop;
        }
        for (i = 0; i < k; i++) {
            g_fm_fifo[g_fm_wr] = ym[i];
            g_fm_fifo_r[g_fm_wr] = yr[i];
            g_fm_wr = (g_fm_wr + 1u) & (ZZC_FM_FIFO_SAMPLES - 1u);
        }
        used = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
        if (used > g_aq_highwater) g_aq_highwater = used;
    }
}

void zzc_snd_sync(zzc_u64 target)
{
    zzc_u32 t_in;

    if (!g_snd_ready) return;
    if (target <= g_z80_clock) return;
    t_in = zzc_pmu_cycles();

    while (g_z80_clock < target) {
        zzc_u64 left = target - g_z80_clock;
        zzc_u32 chunk = (left > ZZC_MAX_CHUNK) ? ZZC_MAX_CHUNK : (zzc_u32)left;
        zzc_u32 to_timer = g_qs ? 0u : zzr_jarek_clocks_to_next();
        zzc_u32 t0;
        INT32   ran;

        if (g_qs) {                              /* 250 Hz interrupt, held until taken */
            if (g_z80_clock >= g_qs_next_irq) {
                Cz80_Set_IRQ(&g_z80, 0, HOLD_LINE);
                g_qs_irqs++;
                g_qs_next_irq += g_qs_irq_period;
            }
            to_timer = (zzc_u32)(g_qs_next_irq - g_z80_clock);
        }
        if (to_timer != 0u && chunk > to_timer)
            chunk = to_timer;                    /* stop exactly where the timer overflows */

        t0 = zzc_pmu_cycles();
        ran = Cz80_Exec(&g_z80, (INT32)chunk);   /* may overshoot by one instruction */
        g_prof_z80 += (zzc_u64)(zzc_pmu_cycles() - t0);
        if (ran <= 0) ran = (INT32)chunk;

        g_z80_clock += (zzc_u64)(zzc_u32)ran;
        if (!g_qs)
            zzr_jarek_advance((zzc_u32)ran);     /* fires timers, drives the IRQ line */
        generate_for((zzc_u32)ran);
    }

    {
        zzc_u32 d = zzc_pmu_cycles() - t_in;
        g_zzc_snd_pmu_nested += d;
        g_prof_total += (zzc_u64)d;
    }
}

void zzc_snd_write_latch(int which, zzc_u8 value)
{
    if (which == 0) PsndCode = value; else PsndFade = value;
}

void zzc_snd_publish(void)
{
    zzc_u32 f = ZZC_SH(ZZC_SH_PROF_FRAMES);
    if (!g_snd_ready) return;
    if (f == 0u) f = 1u;

    ZZC_SH(ZZC_SH_Z80_PC) = Cz80_Get_Reg(&g_z80, CZ80_PC);
    ZZC_SH(ZZC_SH_Z80_CYCLES) = (zzc_u32)(g_z80_clock & 0xFFFFFFFFu);
    if (g_qs) {     /* QSound board - the YM / OKI slots carry the QSound counters */
        ZZC_SH(ZZC_SH_YM_WRITES) = zzc_qs_stat(0);     /* QSound register writes */
        ZZC_SH(ZZC_SH_YM_IRQS) = g_qs_irqs;            /* 250 Hz interrupts raised */
        ZZC_SH(ZZC_SH_YM_TA_FIRES) = 0;
        ZZC_SH(ZZC_SH_YM_TB_FIRES) = 0;
        ZZC_SH(ZZC_SH_YM_KEYON) = zzc_qs_stat(1);      /* QSound key-ons */
        ZZC_SH(ZZC_SH_OKI_WRITES) = 0;
        ZZC_SH(ZZC_SH_OKI_STARTS) = 0;
        ZZC_SH(ZZC_SH_OKI_STATUS) = zzc_qs_stat(2);    /* QSound channels playing */
        ZZC_SH(ZZC_SH_OKI_PIN7) = 0;
        goto common;
    }
    ZZC_SH(ZZC_SH_YM_WRITES) = g_ym_writes;
    ZZC_SH(ZZC_SH_YM_IRQS) = g_ym_irqs;
    ZZC_SH(ZZC_SH_YM_TA_FIRES) = zzr_jarek_stat(2);
    ZZC_SH(ZZC_SH_YM_TB_FIRES) = zzr_jarek_stat(3);
    ZZC_SH(ZZC_SH_YM_KEYON) = g_ym_keyon;
    ZZC_SH(ZZC_SH_OKI_WRITES) = g_oki_writes;
    ZZC_SH(ZZC_SH_OKI_STARTS) = g_oki_starts;
    ZZC_SH(ZZC_SH_OKI_STATUS) = zzc_oki_read();
    ZZC_SH(ZZC_SH_OKI_PIN7) = (zzc_u32)g_oki_pin7;
common:
    ZZC_SH(ZZC_SH_Z80_BANK) = g_bank;
    ZZC_SH(ZZC_SH_Z80_BANK_CHANGES) = g_bank_changes;
    ZZC_SH(ZZC_SH_Z80_LATCH_READS) = g_latch_reads;
    ZZC_SH(ZZC_SH_Z80_RESETS) = g_z80_resets;
    ZZC_SH(ZZC_SH_SND_SAMPLES) = g_samples;
    ZZC_SH(ZZC_SH_SND_PEAK) = g_peak;
    ZZC_SH(ZZC_SH_SND_CLIPPED) = g_clip;
    ZZC_SH(ZZC_SH_SND_PEAK_RAW) = g_peak_raw;
    ZZC_SH(ZZC_SH_SND_LEVEL) = g_level_pct;
    ZZC_SH(ZZC_SH_SND_LIM_SCALED) = zzc_lim_stat(0);
    ZZC_SH(ZZC_SH_SND_LIM_STARTS) = zzc_lim_stat(1);
    ZZC_SH(ZZC_SH_SND_LIM_MIN) = zzc_lim_stat(2);
    ZZC_SH(ZZC_SH_AQ_DROP_OLD) = g_aq_drop_old;
    ZZC_SH(ZZC_SH_AQ_HIGHWATER) = g_aq_highwater;
    ZZC_SH(ZZC_SH_AQ_FIFO_USED) = (g_fm_wr - g_fm_rd) & (ZZC_FM_FIFO_SAMPLES - 1u);
    ZZC_SH(ZZC_SH_AQ_DISCARDED) = g_aq_discarded;
    ZZC_SH(ZZC_SH_SND_RATE_HZ) = g_out_rate;
    ZZC_SH(ZZC_SH_SND_RATE_MIN) = g_rate_min;
    ZZC_SH(ZZC_SH_SND_RATE_MAX) = g_rate_max;
    ZZC_SH(ZZC_SH_SND_BACKLOG) = (zzc_u32)g_backlog_f;
    ZZC_SH(ZZC_SH_SND_BACKLOG_MIN) = (g_backlog_min == 0xFFFFFFFFu) ? 0u : g_backlog_min;
    ZZC_SH(ZZC_SH_SND_BACKLOG_MAX) = g_backlog_max;
    ZZC_SH(ZZC_SH_SND_MAXBL_FRAME) = g_maxbl_frame;
    ZZC_SH(ZZC_SH_AQ_FIRST_DROP) = g_first_drop;
    ZZC_SH(ZZC_SH_AQ_TRIMS) = g_trims;
    ZZC_SH(ZZC_SH_AQ_PRESTART) = g_prestart;
    /* 64-bit sums -> microseconds per frame, so the 32-bit slots cannot overflow */
    ZZC_SH(ZZC_SH_PROF_Z80_US)   = (zzc_u32)(g_prof_z80   / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_PROF_YM_US)    = (zzc_u32)(g_prof_ym    / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_PROF_OKI_US)   = (zzc_u32)(g_prof_oki   / ZZC_PMU_PER_US / f);
    ZZC_SH(ZZC_SH_PROF_SOUND_US) = (zzc_u32)(g_prof_total / ZZC_PMU_PER_US / f);
}
