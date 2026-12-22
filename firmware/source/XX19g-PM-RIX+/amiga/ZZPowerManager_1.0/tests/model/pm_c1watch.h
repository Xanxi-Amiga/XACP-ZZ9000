/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_C1WATCH_H
#define PM_C1WATCH_H
/* Core1 quiescence observer for the automatic profiles (A3).
 *
 * Lowering the common ARM divider neither stops nor resets CPU1, so the
 * governor does not need a proof that an application terminated. It needs
 * evidence that CPU1 cannot be doing useful work now, and it needs to notice
 * if that evidence stops holding.
 *
 * Evidence, read-only on both sides:
 *   - CPU1 DBGPCSR through the memory-mapped debug APB. On a Cortex-A9 the
 *     register holds the target of an executed branch, with no offset
 *     (Arm erratum 751471, category 3).
 *   - the instruction words at a stationary sample.
 *
 * PARK    every sample of the dwell is one address P, and the code at P is an
 *         audited historical terminal loop: WFE ; B P (exact A9 address)
 *         No instruction of such a loop reads memory or tests a flag. With
 *         IRQ/FIQ masked it is left only by a CPU1 reset, and Core0 issues
 *         those itself (ARM_RUN, OP_CORE1_RESET) after gov_bus() has already
 *         restored 666 MHz. Every WFE of the published XACP catalogue has
 *         exactly this form.
 * FWIDLE  every sample of the dwell lies in the firmware image and several of
 *         them inside core1_loop(), corroborated by the return-marker observation.
 *
 * Anything else keeps the Core1 hold: moving samples, a stationary loop that
 * can exit (a mailbox poll), Thumb state, 0xFFFFFFFF, an aborted read.
 *
 * Never writes a debug or PMU register, never touches the lock or control
 * registers, no SEV, no reset, no interrupt, no cache maintenance. Sampling
 * runs from the Core0 service loop only, so never while arm_app_run() holds
 * CPU1 in reset. */
#define C1_PCSR      0xf8892084u /* CPU1 debug 0xF8892000 + DBGPCSR 0x084 */
#define C1_DDR_LO    0x00100000u
#define C1_FW_HI     0x00200000u /* FRAMEBUFFER_ADDRESS: no payload below */
#define C1_DDR_HI    0x3ff00000u
#define C1_LOOP_SPAN 0x200u
#define C1_DWELL     1666666667ULL /* 5 s of Global Timer at DIV=2 */
#define C1_MIN_SAMPLES 256u
#define C1_MIN_LOOP  4u
/* Build flavour for a card whose zero-flash probe says NOT USABLE: define
 * PM_C1_OBSERVER_OFF and the debug APB is never read. Lifecycle edges and
 * PM_C1_RELEASE remain the only ways to lift the Core1 hold. */
#ifdef PM_C1_OBSERVER_OFF
#define C1_OBSERVE 0
#else
#define C1_OBSERVE 1
#endif
#ifndef PM_HOST_TEST
extern void core1_loop(void);
#define C1_LOOP_LO ((uint32_t)(uintptr_t)core1_loop)
static uint32_t c1_mem(uint32_t a) { return *(const volatile uint32_t *)(uintptr_t)a; }
#endif
static uint32_t c1_class, c1_flags, c1_quiet;
static uint32_t c1_raw, c1_pc, c1_n, c1_in_loop, c1_have_t0;
static uint32_t c1_last, c1_samples, c1_wakes, c1_fault;
static uint64_t c1_t0, c1_age;

/* A3a: accept only the two exact words audited in all 242 WFE sites.
 * No architectural PC adjustment on Cortex-A9. */
static PM_SECT int c1_terminal(uint32_t p) {
    if(p<C1_DDR_LO || p>C1_DDR_HI-8u || (p&3u)) return 0;
    return c1_mem(p)==0xe320f002u && c1_mem(p+4u)==0xeafffffdu;
}
static PM_SECT void c1_break(uint32_t cls) {
    if(c1_quiet) { c1_quiet=0; if(c1_wakes!=0xffffffffu) ++c1_wakes; }
    if(c1_class!=C1_DEAD) c1_class=cls;
    c1_n=c1_in_loop=c1_have_t0=0; c1_age=0;
}
/* A launch starts a new generation; a recognised closure ends observation.
 * Neither is a wake. The host assertion never outlives its launch. */
static PM_SECT void c1_edge(uint32_t cls) {
    c1_quiet=0; c1_flags&=~(C1_F_HOST|C1_F_OFF8); c1_raw=0xffffffffu;
    c1_break(cls);
}
static PM_ENTRY void c1_sample(void) {
    uint32_t v, pc; uint64_t now; int ok;
    if(c1_class==C1_DEAD) return;
    if(!C1_OBSERVE) { c1_break(C1_INVALID); return; }
    v=pm_rd_guarded(C1_PCSR,&ok);
    if(!ok) {
        c1_break(C1_BUSY); c1_class=C1_DEAD; c1_flags|=C1_F_FAULT;
        c1_fault=pm_probe_fault; return;
    }
    ++c1_samples; c1_last=v; pc=v&~3u;
    if(v==0xffffffffu) { c1_break(C1_INVALID); return; }
    if((v&3u) || pc<C1_DDR_LO || pc>=C1_DDR_HI) { c1_break(C1_BUSY); return; }
    if(!(c1_class==C1_PARK && v==c1_raw)) {
        uint32_t park=0;
        /* Payload code is read only for a sample that repeats: a stationary
         * core is the only one that can be parked. */
        if(v==c1_raw) {
            if(c1_terminal(pc)) park=pc;
        }
        c1_raw=v;
        if(park) {
            c1_break(C1_PARK); c1_pc=park;
            c1_flags&=~C1_F_OFF8;
        } else if(pc<C1_FW_HI) {
            if(c1_class!=C1_FWIDLE) { c1_break(C1_FWIDLE); c1_pc=pc; }
        } else { c1_break(C1_BUSY); return; }
    }
    if(c1_quiet) return; /* released: this sample only had to agree */
    /* The dwell is measured in the full-speed Global Timer domain only. */
    if(gov_expected!=PM_CLOCK_NORMAL || !gov_time(&now) || (c1_have_t0 && now<c1_t0)) {
        c1_n=c1_in_loop=c1_have_t0=0; c1_age=0; return;
    }
    if(!c1_have_t0) { c1_have_t0=1; c1_t0=now; c1_n=c1_in_loop=0; }
    ++c1_n; c1_age=now-c1_t0;
    if(c1_class==C1_FWIDLE && pc-C1_LOOP_LO<C1_LOOP_SPAN) ++c1_in_loop;
    if(c1_n<C1_MIN_SAMPLES || c1_age<C1_DWELL) return;
    if(c1_class==C1_PARK) {
        if(c1_terminal(c1_pc)) c1_quiet=1; else c1_break(C1_BUSY);
    } else if(gov_mark_seen && c1_in_loop>=C1_MIN_LOOP) c1_quiet=1;
}
static PM_SECT int c1_released(void) { return c1_quiet || (c1_flags&C1_F_HOST); }
static PM_SECT uint32_t c1_status(uint32_t open) {
    uint32_t w=c1_wakes>255u?255u:c1_wakes;
    if(!open) return 0;
    return (w<<8)|C1_F_OPEN|(c1_flags&(C1_F_HOST|C1_F_OFF8|C1_F_FAULT))|
           (c1_quiet?C1_F_QUIET:0u)|c1_class;
}
#endif
