/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PM_GOVERNOR_H
#define PM_GOVERNOR_H
#include "pm_diag.h"
extern int arm_app_pm_returned(void);
#define GOV_30S 10000000000ULL /* historical A2c shadow diagnostic only */
/* A3b: ceil(seconds * 1000000000 / 3), GT at DIV=2. */
#define GOV_OBSERVE_TICKS 3333333334ULL /* 10 s qualification */
#define GOV_LIVE_TICKS    1666666667ULL /* 5 s after all holds clear */
static uint32_t gov_base=2, gov_expected=PM_CLOCK_NORMAL;
static uint32_t gov_block, gov_core1, gov_down, gov_up, gov_rix_block;
static uint32_t gov_core1_poll, gov_seen_clear, gov_mark_seen;
static uint32_t gov_divider, gov_would, gov_fault, gov_measured, gov_observed;
static uint32_t gov_mode; /* 0 disabled, 1 observe, 2 live */
static uint64_t gov_since, old_since, prev_sample;
static uint32_t gov_have_since, old_valid, prev_valid;
static uint32_t pd[PD_COUNT], frozen[PD_COUNT];

static void gov_disarm(void) {
    gov_mode=0; gov_base=2; gov_would=0;
    gov_have_since=old_valid=prev_valid=0;
}
static int gov_time(uint64_t *v) {
    unsigned n;
    for(n=0;n<4;n++) {
        uint32_t a=pm_rd(PM_GT+4u), b=pm_rd(PM_GT), c=pm_rd(PM_GT+4u);
        if(a==c) { *v=((uint64_t)a<<32)|b; return 1; }
    }
    return 0;
}
static int gov_clock(uint32_t d) {
    uint32_t c=pm_rd(PM_CLOCK), target=(PM_CLOCK_NORMAL&~PM_DIVMASK)|(d<<8);
    if(!pm_tree_ok(c)) return 0;
    if(c!=target && (!pm_set_clock(target)||!pm_gt_advancing())) return 0;
    gov_expected=target; prev_valid=0; return 1;
}
static void gov_fail(uint32_t e) {
    uint32_t was_live=gov_mode==2;
    gov_fault=e; gov_disarm(); gov_observed=0;
    if(was_live && !gov_clock(2u)) gov_fault=PM_E_RESTORE;
    pd[PD_FAIL]=(e<<16)|gov_fault;
}
static PM_ENTRY void gov_note(void) {
    if(!gov_mode) return;
    gov_have_since=old_valid=gov_would=0;
    pd[PD_AGE]=pd[PD_OLD_AGE]=0;
    if(gov_mode==2 && gov_expected!=PM_CLOCK_NORMAL) {
        if(!gov_clock(2u)) { gov_fail(PM_E_CLOCK); return; }
        ++gov_up;
    }
}
#include "pm_c1watch.h"

/* Return a counter index for time-neutral transactions. The whitelist is
 * specific to the audited A2c dispatcher. Reads are already word-aligned,
 * writes have already had the low-lane correction. 0x5c can run codecs. */
static unsigned gov_background(uint32_t a, int wr, uint32_t v) {
    if(a==4u) return PD_IRQ; /* status, ACK, mask */
    if(!wr) {
        switch(a) {
        case 0x44: case 0x64: case 0x70: case 0x7c:
        case 0x80: case 0x84: case 0x88: case 0x8c:
        case 0xa8: case 0xac: case 0xcc: case 0xd8:
        case 0xf4: case 0xf8: return PD_POLL;
        default: return 0;
        }
    }
    if(a==0x5au) {
        /* gfx.h / dma_rtg.c. Leave unknown and ETH_USB_OFFSETS active. */
        if((v>=1u && v<=14u) || v==16u || v==17u) return PD_DMA;
        return 0;
    }
    if(!(a&1u) && (a==0 || (a>=6u && a<=0x0cu) ||
       (a>=0x10u && a<=0x42u) || a==0x48u || a==0x4au ||
       (a>=0x50u && a<=0x56u) || a==0x5eu)) return PD_RTG;
    return 0;
}
static PM_ENTRY void gov_bus(uint32_t a, int wr, uint32_t v) {
    uint32_t tag, k;
    if(!gov_mode || (a>=PM_ID && a<PD_SNAP) ||
       (!wr && a>=PD_SNAP && a<PD_LIMIT)) return;
    if(!wr && (a==0x4cu || a==0xc0u || a==0xe0u || a==0xe4u)) return;
    tag=((uint32_t)wr<<31)|(a<<16)|(v&65535u);
    k=gov_background(a,wr,v);
    if(k) {
        ++pd[k]; ++pd[PD_IGNORED]; pd[PD_BG_LAST]=tag;
        if(k==PD_DMA) { pd[PD_DMA_LAST]=v; pd[PD_DMA_MASK]|=1u<<v; }
        else if(k==PD_RTG) pd[PD_RTG_LAST]=tag;
        else if(k==PD_IRQ) pd[PD_IRQ_LAST]=tag;
        else pd[PD_POLL_LAST]=tag;
        old_valid=0; pd[PD_OLD_AGE]=0; /* A2c would rearm */
        return;
    }
    ++pd[PD_WAKE_REQ]; pd[PD_REQ_LAST]=tag;
    gov_note(); /* before dispatch and therefore before historical GO */
    if(wr && (a==0x64u || a==0x92u)) {
        uint32_t d=pm_div(pm_rd(PM_CLOCK));
        if(a==0x64u) { pd[PD_PRE_CMD_DIV]=d; pd[PD_CMD_LAST]=v; }
        else pd[PD_PRE_RUN_DIV]=d;
        if(d!=2u && gov_mode) gov_fail(PM_E_CLOCK);
    }
}

/* Every launch replaces the previous generation. Track while disabled too.
 * No PM-initiated stop, reset, SEV, cache operation or blob read. */
static PM_ENTRY void gov_launch(uint32_t entry) {
    pd[PD_PREV_ENTRY]=pd[PD_ENTRY]; pd[PD_ENTRY]=entry; ++pd[PD_RUNS];
    pd[PD_LAST_EDGE]=1; gov_core1=1; gov_seen_clear=gov_mark_seen=0;
    gov_core1_poll=0; c1_edge(C1_BUSY);
}
static PM_ENTRY void gov_closed(unsigned edge) {
    if(edge==2) ++pd[PD_STOPS];
    if(edge==3) ++pd[PD_RESETS];
    if(edge==4) ++pd[PD_C1_RETURNS];
    pd[PD_LAST_EDGE]=edge; gov_core1=0; c1_edge(C1_NONE);
}
static void gov_confirmed(uint32_t d) { gov_measured |= 1u<<d; }
static int gov_decode(uint16_t c, uint32_t *mode, uint32_t *base) {
    switch(c) {
    case PM_OBS333: *mode=1; *base=4; return 1;
    case PM_OBS222: *mode=1; *base=6; return 1;
    case PM_OBS166: *mode=1; *base=8; return 1;
    case PM_GOV333: *mode=2; *base=4; return 1;
    case PM_GOV222: *mode=2; *base=6; return 1;
    case PM_GOV166: *mode=2; *base=8; return 1;
    default: return 0;
    }
}
static PM_SECT int gov_select(uint16_t c) {
    uint32_t m,b,i;
    if(c==PM_C1_RELEASE) {
        /* Host assertion, valid for the open launch only. No clock change. */
        if(gov_core1) c1_flags|=C1_F_HOST;
        pm_finish(0); return 1;
    }
    if(!gov_decode(c,&m,&b)) return 0;
    if(pm_rd(PM_CLOCK)!=PM_CLOCK_NORMAL || !pm_tree_ok(PM_CLOCK_NORMAL) ||
       !pm_gt_advancing() || !pm_hw_ok()) { pm_finish(PM_E_BADTREE); return 1; }
    if(m==2 && (gov_mode!=1u || gov_base!=b || !(gov_measured&(1u<<b)) ||
       !(gov_measured&(1u<<2)) || !(gov_observed&(1u<<b)))) {
        pm_finish(PM_E_QUALIFY); return 1;
    }
    if(m==1) gov_observed &= ~(1u<<b);
    /* Counts up to LAST_HOLD describe this selection. CPU1 counters persist. */
    for(i=PD_STATE;i<=PD_LAST_HOLD;i++) pd[i]=0;
    gov_mode=m; gov_base=b; gov_expected=PM_CLOCK_NORMAL;
    gov_fault=gov_would=gov_have_since=old_valid=prev_valid=0;
    gov_up=gov_down=gov_divider=gov_rix_block=gov_block=0;
    c1_quiet=0; c1_break(gov_core1?C1_BUSY:C1_NONE); /* evidence restarts */
    pm_finish(0); return 1;
}
static PM_ENTRY void gov_reset_event(void) {
    if(gov_mode) {
        ++pd[PD_WARM];
        if(gov_mode==2 && !gov_clock(2u)) gov_fault=PM_E_RESTORE;
        gov_disarm();
    }
    gov_measured=gov_observed=0;
    /* Not a closure of Core1, and the host that asserted is gone. */
    c1_edge(gov_core1?C1_BUSY:C1_NONE);
}
static uint32_t gov_units(uint64_t t) {
    return (t>>52)?0xffffffffu:(uint32_t)(t>>20);
}
static PM_ENTRY void gov_tick(uint32_t services) {
    uint32_t s,c,b,err; uint64_t now;
    if(!gov_mode) return;
    ++pd[PD_LOOPS];
    if(gov_core1 && !(++gov_core1_poll & 511u)) {
        ++pd[PD_C1_POLLS];
        if(!arm_app_pm_returned()) {
            if(!gov_mark_seen) gov_seen_clear=1;
        } else if(!gov_mark_seen) {
            gov_mark_seen=1; ++pd[PD_C1_MARKS];
            /* A first sample already equal to the A2c constant cannot
             * distinguish a quick return from a stale publication. */
            if(gov_seen_clear) gov_closed(4);
            else { ++pd[PD_C1_AMBIG]; pd[PD_LAST_EDGE]=5; }
        }
        /* A launch without closure is not a permanent hold; observe Core1. */
        if(gov_core1) c1_sample();
    }
    gov_block=services|((gov_core1 && !c1_released())?GOV_CORE1:0u);
    if(gov_block) { pd[PD_HISTORY]|=gov_block; pd[PD_LAST_HOLD]=gov_block; }
    if(pm_status==PM_BUSY || pm_status==PM_CONFIRM) {
        ++pd[PD_PM_BUSY]; gov_note(); return;
    }
    if(gov_block) { gov_note(); return; }
    gov_block|=gov_rix_block;
    ++pd[PD_ELIGIBLE];
    if(++gov_divider<512u) return;
    gov_divider=0; ++pd[PD_SAMPLES];
    c=pm_rd(PM_CLOCK);
    if(c!=gov_expected || !pm_tree_ok(c)) { gov_fail(PM_E_BADTREE); return; }
    s=PM_R(0x1014u); err=PM_R(0x1018u); b=PM_R_STATE(s);
    if((s&PM_R_FAULT) || err ||
       !((b==5u && !(s&(PM_R_CE|PM_R_FIFO)) && (s&PM_R_QUIET)) || pm_quiet(s))) {
        gov_rix_block=GOV_RIX; gov_block|=GOV_RIX;
        ++pd[PD_RIX_BUSY]; pd[PD_RIX_LAST]=s; pd[PD_RIX_ERR]=err;
        pd[PD_HISTORY]|=GOV_RIX; pd[PD_LAST_HOLD]=GOV_RIX;
        gov_note(); return;
    }
    gov_rix_block=0; gov_block&=~GOV_RIX;
    if(gov_expected!=PM_CLOCK_NORMAL) return;
    if(!gov_time(&now)) { pd[PD_CLOCK_ERR]=1; gov_fail(PM_E_CLOCK); return; }
    pd[PD_GT_HI]=(uint32_t)(now>>32); pd[PD_GT_LO]=(uint32_t)now;
    if(prev_valid) {
        if(now<prev_sample || (now==prev_sample && !pm_gt_advancing())) {
            pd[PD_CLOCK_ERR]=now<prev_sample?2:3; gov_fail(PM_E_CLOCK); return;
        }
        b=gov_units(now-prev_sample);
        if(b>pd[PD_MAX_GAP]) pd[PD_MAX_GAP]=b;
    }
    prev_sample=now; prev_valid=1;
    if(!gov_have_since) { gov_have_since=1; gov_since=now; }
    if(!old_valid) { old_valid=1; old_since=now; }
    pd[PD_OLD_AGE]=gov_units(now-old_since);
    pd[PD_AGE]=gov_units(now-gov_since);
    if(pd[PD_OLD_AGE]>pd[PD_OLD_MAX]) pd[PD_OLD_MAX]=pd[PD_OLD_AGE];
    if(pd[PD_AGE]>pd[PD_MAX_AGE]) pd[PD_MAX_AGE]=pd[PD_AGE];
    if(now-old_since>=GOV_30S) pd[PD_WOULD]|=1u;
    if(now-gov_since<(gov_mode==1u?GOV_OBSERVE_TICKS:GOV_LIVE_TICKS)) return;
    pd[PD_WOULD]|=2u; gov_would=1;
    if(gov_mode==1) gov_observed|=1u<<gov_base;
    if(gov_mode==2) {
        if(!gov_clock(gov_base)) { gov_fail(PM_E_CLOCK); return; }
        ++gov_down; gov_have_since=old_valid=0;
    }
}
typedef char pc1_page_fits[((unsigned)PC1_COUNT<=(unsigned)PD_COUNT)?1:-1];
static PM_ENTRY uint32_t gov_diag_pair(uint32_t a) {
    uint32_t i;
    if(a==PD_SNAP && pm_diag_page) {
        /* A3 observer page, selected for the two halves of this pair. */
        --pm_diag_page;
        for(i=0;i<PD_COUNT;i++) frozen[i]=0;
        frozen[PC1_STATUS]=((c1_in_loop>65535u?65535u:c1_in_loop)<<16)|c1_status(gov_core1);
        frozen[PC1_LAST]=c1_last; frozen[PC1_PARK]=c1_pc;
        frozen[PC1_RUN]=c1_n; frozen[PC1_AGE]=gov_units(c1_age);
        frozen[PC1_SAMPLES]=c1_samples; frozen[PC1_WAKES]=c1_wakes;
        frozen[PC1_FAULT]=c1_fault;
        return (uint32_t)PC1_MAGIC<<16 | PC1_COUNT;
    }
    if(a==PD_SNAP) {
        ++pd[PD_SEQ]; pd[PD_STATE]=gov_mode|(gov_would<<2)|(gov_base<<8);
        pd[PD_BLOCK]=gov_block; pd[PD_C1_ACTIVE]=gov_core1;
        pd[PD_UPDOWN]=((gov_up&65535u)<<16)|(gov_down&65535u);
        for(i=0;i<PD_COUNT;i++) frozen[i]=pd[i];
        return (uint32_t)PD_MAGIC<<16 | PD_COUNT;
    }
    if(a<PD_DATA || a>=PD_LIMIT) return 0;
    return frozen[(a-PD_DATA)>>2];
}
static PM_ENTRY uint32_t gov_read_pair(uint32_t a) {
    switch(a) {
    case PM_GOV_ID: return ((uint32_t)PM_GOV_SIGNATURE<<16)|PM_GOV_VERSION;
    case PM_GOV_STATE: return ((PM_GOV_CAP_ECO_PLUS|gov_mode|(gov_would<<2)|(gov_base<<8))<<16)|(gov_block&0xffffu);
    case PM_GOV_DOWN: return ((gov_down&0xffffu)<<16)|(gov_up&0xffffu);
    case PM_GOV_FAULT: return ((gov_fault&0xffffu)<<16)|c1_status(gov_core1);
    case PM_GOV_MEASURED: return ((gov_measured&0xffffu)<<16)|(gov_observed&0xffffu);
    default: return 0;
    }
}
#endif
