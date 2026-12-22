/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_CORE0_H
#define PM_CORE0_H
#include <stdint.h>
#include "pm_protocol.h"
#include "pm_c1proto.h"
/* Size optimization limited to PM functions; legacy main stays -O2. */
#pragma GCC push_options
#pragma GCC optimize ("Os")
#ifdef PM_HOST_TEST
#define PM_ENTRY __attribute__((noinline))
#define PM_SECT
#else
#define PM_ENTRY __attribute__((noinline,section(".pm_a2d")))
/* A3 helpers: wherever the compiler emits them, never in the low .text,
 * whose slack before the MMU table is 500 bytes. */
#define PM_SECT __attribute__((section(".pm_a2d")))
#endif
/* Included in main.c; sole owner is the existing Core0 Zorro service loop.
 * Never calls arm_app_run(), never uses XACP command/result registers.
 * Hardware access is restricted to the exact AUTO-PIPE bitstream pairing. */
#ifndef PM_HOST_TEST
#include "xil_io.h"
static uint32_t pm_rd(uint32_t a) { return Xil_In32(a); }
static void pm_wr(uint32_t a, uint32_t v) { Xil_Out32(a,v); }
static void pm_barrier(void) { __asm__ volatile("dsb sy\n\tisb" ::: "memory"); }
static uint32_t pm_irq_save(void) { uint32_t s; __asm__ volatile("mrs %0,cpsr\n\tcpsid if":"=r"(s)::"memory","cc"); return s; }
static void pm_irq_restore(uint32_t s) { __asm__ volatile("msr cpsr_c,%0"::"r"(s):"memory","cc"); }
/* A3: one guarded load for the Core1 observer. The legacy data-abort handler
 * of core2.c is an endless loop; a refused debug APB read must not hang the
 * card. The guard is registered on first use only, chains to the legacy
 * handler for every other abort, and is armed for a few instructions with
 * IRQ/FIQ masked. BSP stub (asm_vectors.S, DataAbortHandler): abort-mode SP
 * starts at __abort_stack, stmdb sp!,{r0-r3,r12,lr}, bl DataAbortInterrupt,
 * ldmia, subs pc,lr,#8. The saved LR is therefore the word below
 * __abort_stack. A precise abort returns to the faulting load: step over that
 * one ARM word. An imprecise external abort (DFSR FS=0b10110) interrupted an
 * instruction that has not run: resume it unchanged. */
#include "xil_exception.h"
extern char __abort_stack[];
extern void arm_exception_handler_id_data_abort(void *callback);
static volatile uint32_t pm_probe_armed, pm_probe_fault;
static uint32_t pm_guard_installed;
static PM_SECT void pm_abort_guard(void *data) {
    uint32_t dfsr;
    if(!pm_probe_armed) { arm_exception_handler_id_data_abort(data); return; }
    __asm__ volatile("mrc p15,0,%0,c5,c0,0":"=r"(dfsr));
    pm_probe_fault=0x80000000u|dfsr;
    if((dfsr&0x40fu)!=0x406u)
        *(volatile uint32_t *)((uintptr_t)__abort_stack-4u)+=4u;
}
static PM_SECT uint32_t pm_rd_guarded(uint32_t a, int *ok) {
    uint32_t v, s;
    if(!pm_guard_installed) {
        Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_DATA_ABORT_INT,
                                     (Xil_ExceptionHandler)pm_abort_guard,0);
        pm_guard_installed=1;
    }
    s=pm_irq_save();
    pm_probe_fault=0; pm_probe_armed=1; pm_barrier();
    v=pm_rd(a);
    pm_barrier();
    __asm__ volatile("nop\n\tnop\n\tnop\n\tnop");
    pm_barrier();
    pm_probe_armed=0; pm_barrier();
    pm_irq_restore(s);
    *ok=!pm_probe_fault; return v;
}
#endif
#define PM_SLCR 0xf8000000u
#define PM_CLOCK (PM_SLCR+0x120u)
#define PM_GT 0xf8f00200u
#define PM_BASE 0x83c80000u
#define PM_DIVMASK 0x3f00u
#define PM_CLOCK_NORMAL 0x1f000200u
#define PM_R(off) pm_rd(PM_BASE+(off))
#define PM_W(off,val) do { pm_barrier(); pm_wr(PM_BASE+(off),(val)); pm_barrier(); } while(0)
#define PM_R_STATE(s) ((s)&15u)
#define PM_R_CE 0x20u
#define PM_R_ARMED 0x40u
#define PM_R_QUIET 0x80u
#define PM_R_FAULT 0x100u
#define PM_R_FIFO 0x2000u
#define PM_R_LIVE 0x4000u
/* Actual packed status: state[3:0], sleeping[4], CE[5], armed[6],
 * axi_quiet[7], axi_fault[8], cmd_open[9], axi_open[10], ack[11],
 * idle[12], fifo_valid[13], live[14], probe_ack[15]. */
static uint16_t pm_status, pm_error, pm_cmd, pm_token;
static uint32_t pm_diag_page; /* A3: PD_SNAP reads left that freeze the observer page */
static uint8_t pm_phase, pm_reply;
static uint32_t pm_prior, pm_target, pm_begin, pm_deadline;
static uint32_t pm_div(uint32_t c) { return (c>>8)&63u; }
static int pm_valid_div(uint32_t d) { return d==2u||d==4u||d==6u||d==8u||d==12u; }
static uint32_t pm_cmd_div(uint16_t c) {
    switch(c) { case PM_NORMAL:return 2u;case PM_SUMMER:return 4u;case PM_ECO:return 6u;case PM_LOW:return 8u;case PM_MIN:return 12u;default:return 0u; }
}
static int pm_tree_ok(uint32_t c) {
    return (c&~PM_DIVMASK)==(PM_CLOCK_NORMAL&~PM_DIVMASK) && pm_valid_div(pm_div(c))
        && pm_rd(PM_SLCR+0x100u)==0x28008u && pm_rd(PM_SLCR+0x110u)==0xfa220u
        && (pm_rd(PM_SLCR+0x10cu)&1u) && (pm_rd(PM_SLCR+0x0cu)&1u)
        && (pm_rd(PM_SLCR+0x1c4u)&1u) /* FSBL uses 6:2:1, never change the ratio */
        && (pm_rd(PM_GT+8u)&0xff01u)==1u;
}
static int pm_hw_ok(void) {
    /* Only execute with the designated FPGA. In particular 0x1034 is not
     * implemented in the earlier DRYRUN/GATE RTL. No probe on boot. */
    return PM_R(0)==0x58414353u && PM_R(4)==0x00010000u && PM_R(8)==7u
        && (PM_R(0x1034u)&0xfffffffeu)==0x41555400u;
}
static int pm_set_clock(uint32_t target) {
    uint32_t saved=pm_irq_save();
    pm_barrier(); pm_wr(PM_SLCR+8u,0xdf0du); pm_barrier();
    if(!(pm_rd(PM_SLCR+0x0cu)&1u)) pm_wr(PM_CLOCK,target);
    pm_barrier(); pm_wr(PM_SLCR+4u,0x767bu); pm_barrier();
    pm_irq_restore(saved);
    return pm_rd(PM_CLOCK)==target && pm_tree_ok(target);
}
static void pm_finish(uint16_t e) {
    pm_error=e; pm_status=e?PM_FAILED:PM_DONE; pm_phase=0; pm_reply=0;
}
static void pm_timer(uint32_t div, uint32_t seconds) {
    /* All supported rates: <2^32 ticks for 5 seconds; unsigned wrap safe.
     * GT = ARM CPU clock / 2, prescaler zero as in ZZSummerMode 0.4. */
    pm_deadline=(666666667u/div)*seconds; pm_begin=pm_rd(PM_GT);
}
static int pm_gt_advancing(void) {
    uint32_t first=pm_rd(PM_GT); unsigned i;
    for(i=0;i<64u;i++) if(pm_rd(PM_GT)!=first) return 1;
    return 0;
}
static int pm_expired(void) { return (uint32_t)(pm_rd(PM_GT)-pm_begin)>=pm_deadline; }
static void pm_rollback(uint16_t error) {
    /* Never undo a successful return to 666 MHz solely for absent host ACK. */
    uint32_t restore=pm_target==PM_CLOCK_NORMAL?PM_CLOCK_NORMAL:pm_prior;
    if(!pm_set_clock(restore)) { if(restore!=PM_CLOCK_NORMAL) (void)pm_set_clock(PM_CLOCK_NORMAL); pm_finish(PM_E_RESTORE); }
    else pm_finish(error);
}
static void gov_disarm(void);
static PM_ENTRY void gov_note(void);
static int gov_decode(uint16_t c, uint32_t *mode, uint32_t *base);
static int gov_select(uint16_t c);
static void gov_confirmed(uint32_t d);
static PM_ENTRY void pm_submit(uint16_t c) {
    uint32_t m,b;
    if(c==PM_C1_PAGE) { pm_diag_page=2; return; } /* selector only, never a request */
    if(pm_status==PM_BUSY || pm_status==PM_CONFIRM) return; /* single outstanding request */
    if(!pm_cmd_div(c) && c!=PM_ON && c!=PM_AUTO && c!=PM_OFF && c!=PM_C1_RELEASE && !gov_decode(c,&m,&b)) return;
    if(pm_cmd_div(c)) gov_disarm();

    ++pm_token; pm_cmd=c; pm_error=0; pm_phase=0; pm_reply=0; pm_status=PM_BUSY;
}
static PM_ENTRY void pm_confirm(uint16_t token, int yes) {
    if(pm_status==PM_CONFIRM && token==pm_token && !pm_reply) pm_reply=yes?1u:2u;
}
static int pm_run(uint32_t s) { return PM_R_STATE(s)==1u && (s&PM_R_CE) && (s&PM_R_LIVE); }
static int pm_quiet(uint32_t s) {
    return pm_run(s) && (s&PM_R_QUIET) && !(s&(PM_R_FAULT|PM_R_FIFO))
        && (s&0x1000u) && PM_R(0x1008u)==0xfffu
        && !PM_R(0x101cu) && !PM_R(0x1020u) && !PM_R(0x1024u);
}
/* Called AFTER existing Zorro request ACK is fully completed.
 * No blocking delay, no wait-loop, no periodic peripheral reads when idle.
 * RIX controller keeps all of its hardware interlocks. */
static PM_ENTRY void pm_tick(void) {
    uint32_t c,d,s;
    if(pm_status==PM_CONFIRM) {
        if(pm_reply==2u || pm_expired()) { pm_rollback(PM_E_CONFIRM); return; }
        if(pm_reply==1u) {
            if(pm_rd(PM_CLOCK)!=pm_target || !pm_tree_ok(pm_target)) pm_rollback(PM_E_CLOCK);
            else { gov_confirmed(pm_div(pm_target)); pm_finish(0); }
        }
        return;
    }
    if(pm_status!=PM_BUSY) return;
    if(pm_phase==0u) {
        if(!pm_cmd_div(pm_cmd)) gov_note();
        if(gov_select(pm_cmd)) return;
        c=pm_rd(PM_CLOCK); d=pm_cmd_div(pm_cmd);
        if(!pm_tree_ok(c) || !pm_gt_advancing()) { pm_finish(PM_E_BADTREE); return; }
        if(d) {
            pm_prior=c; pm_target=(c&~PM_DIVMASK)|(d<<8);
            if(c==pm_target) { pm_finish(0); return; }
            if(!pm_set_clock(pm_target) || !pm_gt_advancing()) {
                /* Restore even a failed upward transition to the prior tree. */
                if(!pm_set_clock(pm_prior)) pm_finish(PM_E_RESTORE); else pm_finish(PM_E_CLOCK);
                return;
            }
            pm_timer(d,5u); pm_status=PM_CONFIRM; return;
        }
        if(!pm_hw_ok()) { pm_finish(PM_E_HW); return; }
        s=PM_R(0x1014u);
        if((s&PM_R_FAULT)||PM_R_STATE(s)>=8u) { pm_finish(PM_E_RIX); return; }
        if(pm_cmd==PM_AUTO && (PM_R(0x1034u)&1u)) { pm_finish(0); return; }
        /* ON is unconditionally accepted by the RTL. Cancel AUTO before
         * any state-dependent command, then wait for stable RUN. */
        PM_W(0x1010u,1u); pm_timer(pm_div(c),3u); pm_phase=1; return;
    }
    s=PM_R(0x1014u);
    if((s&PM_R_FAULT)||PM_R_STATE(s)>=8u) { pm_finish(PM_E_RIX); return; }
    if(pm_expired()) { PM_W(0x1010u,1u); pm_finish(PM_E_TIMEOUT); return; }
    if(pm_phase==1u) {
        if(!pm_run(s)) return;
        if(pm_cmd==PM_ON) {
            if(s&PM_R_ARMED) { PM_W(0x100cu,0x504d4449u); pm_phase=2; }
            else pm_finish(0);
        } else if(pm_cmd==PM_AUTO) { PM_W(0x1010u,3u); pm_phase=3; }
        else {
            if(!pm_quiet(s)) { pm_finish(PM_E_ACTIVE); return; }
            if(!(s&PM_R_ARMED)) PM_W(0x100cu,0x504d4152u);
            pm_phase=4;
        }
    } else if(pm_phase==2u) {
        if(pm_run(s) && !(s&PM_R_ARMED) && !(PM_R(0x1034u)&1u)) pm_finish(0);
    } else if(pm_phase==3u) {
        if(PM_R(0x1034u)&1u) pm_finish(0);
    } else if(pm_phase==4u) {
        if(!pm_run(s)) return;
        if(!pm_quiet(s) || !(s&PM_R_ARMED)) { PM_W(0x1010u,1u); pm_finish(PM_E_ACTIVE); return; }
        PM_W(0x1010u,2u); pm_phase=5;
    } else if(pm_phase==5u) {
        if(PM_R_STATE(s)==5u && !(s&PM_R_CE) && !PM_R(0x1018u)) pm_finish(0);
        else if(PM_R_STATE(s)==1u && PM_R(0x1018u)) { PM_W(0x1010u,1u); pm_finish(PM_E_RIX); }
    }
}
static PM_ENTRY uint32_t pm_read_pair(uint32_t a) {
    uint32_t c,s;
    switch(a) {
    case PM_ID: return ((uint32_t)PM_SIGNATURE<<16)|PM_VERSION;
    case PM_STATUS: return ((uint32_t)pm_status<<16)|pm_div(pm_rd(PM_CLOCK));
    case PM_RIXSTATE:
        if(!pm_hw_ok()) return 0xffff0000u|PM_E_HW;
        return ((PM_R(0x1014u)&0xffffu)<<16)|(PM_R(0x1018u)&0xffffu);
    case PM_POLICY:
        if(!pm_hw_ok()) return (uint32_t)PM_E_HW;
        s=PM_R(0x1014u); c=(PM_R(0x1034u)&1u)?PM_POL_AUTO:(PM_R_STATE(s)==5u?PM_POL_PARK:PM_POL_ON);
        return (c<<16)|pm_error;
    case PM_COMMAND: return ((uint32_t)pm_cmd<<16)|pm_token;
    case PM_SLEEP:
        if(!pm_hw_ok()) return 0;
        return ((PM_R(0x1028u)&0xffffu)<<16)|(PM_R(0x102cu)&0xffffu);
    case PM_GT_HI: c=pm_rd(PM_CLOCK); return (pm_rd(PM_GT)&0xffff0000u)|(uint32_t)pm_tree_ok(c);
    default: return 0;
    }
}
#include "pm_governor.h"
#undef PM_ENTRY
#pragma GCC pop_options
#endif
