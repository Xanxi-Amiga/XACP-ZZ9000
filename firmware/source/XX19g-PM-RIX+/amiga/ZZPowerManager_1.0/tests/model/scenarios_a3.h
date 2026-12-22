/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SCENARIOS_A3_H
#define SCENARIOS_A3_H
/* Host model of the A3 Core1 observer. The DBGPCSR stream and the DDR words
 * are scripted; nothing here establishes what the real debug APB returns. */
#define WFE 0xe320f002u
#define WFI 0xe320f003u
#define NOPH 0xe320f000u
#define B_M4 0xeafffffdu  /* b .-4 */
#define B_M8 0xeafffffcu  /* b .-8 */
#define B_SELF 0xeafffffeu /* b .  */
#define QGL_PARK 0x049043c0u /* zzqgl.bin +0x43C0 at base 0x04900000 */
static void word(uint32_t a,uint32_t w){
    for(unsigned i=0;i<c1_nwords;i++)if(c1_words[i].a==a){c1_words[i].w=w;return;}
    assert(c1_nwords<sizeof(c1_words)/sizeof(c1_words[0]));
    c1_words[c1_nwords].a=a;c1_words[c1_nwords++].w=w;
}
static void park_code(uint32_t p){word(p,WFE);word(p+4,B_M4);}
static void stream1(uint32_t a){pcsr_seq[0]=a;pcsr_len=1;pcsr_pos=0;}
static void stream(const uint32_t *v,unsigned n){
    assert(n<=8);for(unsigned i=0;i<n;i++)pcsr_seq[i]=v[i];pcsr_len=n;pcsr_pos=0;
}
/* n observer samples, dt Global Timer ticks apart. Each call is one pass of
 * the Core0 loop that hits both the Core1 poll and the governor sample. */
static void c1_run(unsigned n,uint64_t dt,uint32_t services){
    for(unsigned i=0;i<n;i++){
        advance_ticks(dt);gov_core1_poll=511;gov_divider=511;gov_tick(services);
    }
}
#define TICKS_PER_S 333333333ULL
static uint32_t st(void){return gov_read_pair(PM_GOV_FAULT)&0xffffu;}
static int c1_page(void){
    /* as a 68k reader does it: selector, then the two halves of the SNAP pair */
    const uint32_t id=(uint32_t)PC1_MAGIC<<16|PC1_COUNT;
    pm_submit(PM_C1_PAGE);
    return gov_diag_pair(PD_SNAP)==id && gov_diag_pair(PD_SNAP)==id;
}
static void busy_session(void){
    static const uint32_t moving[]={0x04912340u,0x04923450u,0x04934560u,QGL_PARK,0x0494a000u};
    live_low();launch(0x04900000u);stream(moving,5);
}
static void decoder(void){
    reset();
    park_code(0x04000000u);assert(c1_terminal(0x04000000u));
    word(0x04000100u,WFI);word(0x04000104u,B_M4);assert(!c1_terminal(0x04000100u));
    word(0x04000200u,B_SELF);assert(!c1_terminal(0x04000200u));
    word(0x04000300u,NOPH);word(0x04000304u,WFE);word(0x04000308u,B_M8);assert(!c1_terminal(0x04000300u));
    /* the branch must close on the sampled address itself */
    word(0x04000400u,WFE);word(0x04000404u,B_M8);assert(!c1_terminal(0x04000400u));
    word(0x04000500u,WFE);word(0x04000504u,0xea000010u);assert(!c1_terminal(0x04000500u));
    /* conditional branch, BL, a load, or a test: the loop can leave or has effects */
    word(0x04000600u,WFE);word(0x04000604u,0x0afffffdu);assert(!c1_terminal(0x04000600u));
    word(0x04000700u,0xebfffffeu);assert(!c1_terminal(0x04000700u));
    word(0x04000800u,WFE);word(0x04000804u,0xe5932000u);word(0x04000808u,B_M8);assert(!c1_terminal(0x04000800u));
    /* more than three hints before the branch is not looked at */
    reset();for(unsigned i=0;i<4;i++)word(0x04000900u+4*i,NOPH);
    word(0x04000910u,0xeafffffau);assert(!c1_terminal(0x04000900u));
    assert(!c1_terminal(0x04000a00u)); /* unknown memory */
    puts("PASS A3a exact terminal-loop decoder (WFE + B self only; rejects WFI, NOP, other targets)");
}
static void park_release(void){
    /* A ZZQuakeGL-like session in ECO: play, park in WFE, never closed. */
    busy_session();c1_run(400,TICKS_PER_S/10,0);
    assert(gov_core1 && gov_block==GOV_CORE1 && pm_div(clockctrl)==2 && (st()&C1_CLASS)==C1_BUSY);
    assert(st()&C1_F_OPEN);assert(!(st()&C1_F_QUIET));
    park_code(QGL_PARK);stream1(QGL_PARK);
    /* the first sample only repeats nothing yet: no payload word is read for it */
    unsigned mem=c1_mem_reads;c1_run(1,TICKS_PER_S/50,0);
    assert(c1_mem_reads==mem && (st()&C1_CLASS)==C1_BUSY);
    /* 255 more over 5.1 s: time is there, samples are one short */
    c1_run(255,TICKS_PER_S/50,0);
    assert((st()&C1_CLASS)==C1_PARK && !c1_quiet && gov_block==GOV_CORE1);
    c1_run(1,TICKS_PER_S/50,0);
    assert(c1_quiet && c1_pc==QGL_PARK && (st()&(C1_CLASS|C1_F_QUIET|C1_F_OPEN))==(C1_PARK|C1_F_QUIET|C1_F_OPEN));
    /* the hold is masked, the session is still open, the 5 s LIVE window starts now */
    c1_run(1,TICKS_PER_S/50,0);
    assert(gov_core1 && !gov_block && pm_div(clockctrl)==2 && !gov_would);
    c1_run(49,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==2);
    c1_run(2,TICKS_PER_S/10,0);
    assert(pm_div(clockctrl)==6 && gov_down==2 && gov_core1 && c1_quiet && !c1_wakes);
    /* low and parked for an hour: stays low, keeps looking */
    unsigned before=pcsr_reads;c1_run(3600,TICKS_PER_S/3,0);
    assert(pm_div(clockctrl)==6 && pcsr_reads==before+3600 && c1_quiet);
    /* relaunch: 666 MHz before the historical GO, evidence discarded */
    launch(0x04900000u);
    assert(pm_div(clockctrl)==2 && pd[PD_PRE_RUN_DIV]==2 && !c1_quiet && (st()&C1_CLASS)==C1_BUSY);
    c1_run(4,TICKS_PER_S,0);assert(gov_block==GOV_CORE1);
    puts("PASS A3 park: busy held, WFE park released after 256 samples and 5 s, ECO reached, relaunch boosted first");
}
static void must_hold(void){
    /* Resident service polling a shared mailbox (ZZMiniGL, ZZSpeech): alive. */
    static const uint32_t poll[]={0x04651200u,0x04651240u,0x04651200u,0x04651260u};
    live_low();launch(0x04650000u);stream(poll,4);c1_run(6000,TICKS_PER_S/10,0);
    assert(gov_block==GOV_CORE1 && pm_div(clockctrl)==2 && !c1_quiet && (st()&C1_CLASS)==C1_BUSY);
    /* One stationary address whose loop tests a flag: waiting, not parked. */
    live_low();launch(0x04500000u);word(0x04501000u,0xe5932000u);word(0x04501004u,0xe3520000u);
    word(0x04501008u,0x0afffffcu);stream1(0x04501000u);c1_run(6000,TICKS_PER_S/10,0);
    assert(gov_block==GOV_CORE1 && pm_div(clockctrl)==2 && !c1_quiet);
    /* wfe inside a conditional wait: wfe ; ldr ; cmp ; beq */
    live_low();launch(0x04500000u);word(0x04502000u,WFE);word(0x04502004u,0xe5932000u);
    stream1(0x04502000u);c1_run(6000,TICKS_PER_S/10,0);assert(gov_block==GOV_CORE1 && !c1_quiet);
    /* Thumb state, an address outside DDR, the peripheral space */
    live_low();launch(0x04500000u);park_code(0x04503000u);
    stream1(0x04503001u);c1_run(600,TICKS_PER_S/10,0);assert(!c1_quiet && (st()&C1_CLASS)==C1_BUSY);
    stream1(0xf8f00200u);c1_run(600,TICKS_PER_S/10,0);assert(!c1_quiet && !c1_mem_reads);
    stream1(0x00000100u);c1_run(600,TICKS_PER_S/10,0);assert(!c1_quiet && !c1_mem_reads && (st()&C1_CLASS)==C1_BUSY);
    puts("PASS A3 hold: mailbox poll, flag-testing loop, conditional WFE wait, Thumb, non-DDR samples");
}
static void wake(void){
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);c1_run(300,TICKS_PER_S/50,0);
    c1_run(310,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==6 && c1_quiet);
    unsigned up=gov_up;
    /* A contradicting sample while low: one pass restores 666 MHz. */
    stream1(0x04912340u);c1_run(1,TICKS_PER_S/1000,0);
    assert(!c1_quiet && c1_wakes==1 && pm_div(clockctrl)==2 && gov_up==up+1 && gov_block==GOV_CORE1);
    assert((st()>>8)==1);
    /* back to the park: the whole dwell is owed again */
    stream1(QGL_PARK);c1_run(256,TICKS_PER_S/50,0);assert(!c1_quiet);
    c1_run(2,TICKS_PER_S/50,0);assert(c1_quiet);
    /* two park addresses in a row: the second one restarts the dwell */
    busy_session();park_code(QGL_PARK);park_code(0x049062b4u);
    stream1(QGL_PARK);c1_run(200,TICKS_PER_S/20,0);assert(!c1_quiet);
    stream1(0x049062b4u);c1_run(200,TICKS_PER_S/20,0);assert(!c1_quiet && c1_pc==0x049062b4u);
    c1_run(60,TICKS_PER_S/20,0);assert(c1_quiet && !c1_wakes);
    /* the code under a candidate park changes before the dwell completes */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);c1_run(200,TICKS_PER_S/20,0);
    word(QGL_PARK+4,0x0afffffdu);c1_run(200,TICKS_PER_S/20,0);
    assert(!c1_quiet && gov_block==GOV_CORE1);
    puts("PASS A3 watch: contradiction restores 666 MHz in one pass, dwell owed again, moved park, rewritten code");
}
static void dwell_bounds(void){
    /* many samples, little time */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);
    c1_run(4990,TICKS_PER_S/1000,0);assert(!c1_quiet);
    c1_run(20,TICKS_PER_S/1000,0);assert(c1_quiet);
    /* much time, few samples */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);
    c1_run(256,TICKS_PER_S,0);assert(!c1_quiet);c1_run(1,TICKS_PER_S,0);assert(c1_quiet);
    /* a service keeps 666 MHz although Core1 is parked */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);
    c1_run(2000,TICKS_PER_S/10,GOV_MP3);
    assert(c1_quiet && gov_block==GOV_MP3 && pm_div(clockctrl)==2);
    c1_run(310,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==6);
    /* RasterIX still awake keeps 666 MHz too */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);rstate|=PM_R_FIFO;
    c1_run(2000,TICKS_PER_S/10,0);assert(c1_quiet && pm_div(clockctrl)==2 && (gov_block&GOV_RIX));
    puts("PASS A3 dwell needs samples and time, MP3 and RasterIX holds stay independent of the park");
}
static void fw_idle(void){
    /* dispatcher idle: usleep/XTime targets with returns into core1_loop */
    static const uint32_t idle[]={0x0010c090u,0x0010c0a0u,0x0010c094u,0x0010c0a0u,
                                  0x0010c094u,C1_LOOP_LO+0x40u,0x0010c090u,0x0010c0a0u};
    /* the A2d ambiguous case: marker already set at the first look */
    live_low();launch(0x04200000u);mock_returned=1;stream(idle,8);
    c1_run(1,TICKS_PER_S/50,0);assert(gov_core1 && pd[PD_C1_AMBIG]==1);
    c1_run(300,TICKS_PER_S/50,0);
    assert(c1_quiet && (st()&C1_CLASS)==C1_FWIDLE && !gov_block && gov_core1);
    c1_run(310,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==6);mock_returned=0;
    /* firmware code but never core1_loop: a payload blocked in fn_putchar */
    static const uint32_t blocked[]={0x0010c090u,0x0010c0a0u,0x0011f000u};
    live_low();launch(0x04200000u);stream(blocked,3);c1_run(6000,TICKS_PER_S/10,0);
    assert(!c1_quiet && gov_block==GOV_CORE1 && (st()&C1_CLASS)==C1_FWIDLE);
    /* one payload sample in the stream breaks the run */
    static const uint32_t mixed[]={0x0010c090u,C1_LOOP_LO+0x40u,0x0010c0a0u,0x04201234u};
    live_low();launch(0x04200000u);stream(mixed,4);c1_run(6000,TICKS_PER_S/10,0);assert(!c1_quiet);
    /* Core1 stuck in a firmware exception handler: while(1){} */
    live_low();launch(0x04200000u);word(0x00125e00u,B_SELF);stream1(0x00125e00u);
    c1_run(300,TICKS_PER_S/50,0);assert(!c1_quiet && gov_block==GOV_CORE1);
    /* A firmware-looking stream without any return marker is not a closure. */
    live_low();launch(0x04200000u);stream(idle,8);c1_run(6000,TICKS_PER_S/10,0);
    assert(!c1_quiet && gov_block==GOV_CORE1 && (st()&C1_CLASS)==C1_FWIDLE);
    puts("PASS A3a firmware idle: marker corroboration required; unrelated firmware and dead handler held");
}
static void no_evidence(void){
    /* DBGPCSR unavailable: exactly the A2d behaviour, then the host assertion */
    live_low();launch(0x04900000u);c1_run(6000,TICKS_PER_S/10,0);
    assert(gov_block==GOV_CORE1 && pm_div(clockctrl)==2 && (st()&C1_CLASS)==C1_INVALID && !c1_mem_reads);
    request(PM_C1_RELEASE);assert(pm_status==PM_DONE && (st()&C1_F_HOST));
    c1_run(310,TICKS_PER_S/10,0);assert(!gov_block && pm_div(clockctrl)==6 && gov_core1);
    /* evidence arriving while the clock is low is not timed in the slow GT domain */
    park_code(QGL_PARK);stream1(QGL_PARK);c1_run(600,TICKS_PER_S/10,0);
    assert((st()&C1_CLASS)==C1_PARK && !c1_quiet && !c1_have_t0 && !c1_age && pm_div(clockctrl)==6);
    bus(0x64,1,0x120);assert(pm_div(clockctrl)==2);
    /* With manual host assertion, LIVE may lower before a new C1 dwell
     * qualifies. Keep a real service hold while testing the independent
     * observer evidence at full speed. */
    c1_run(300,TICKS_PER_S/50,GOV_MP3);assert(c1_quiet);
    pcsr_len=0;
    launch(0x04900000u);assert(pm_div(clockctrl)==2 && !(c1_flags&C1_F_HOST));
    c1_run(4,TICKS_PER_S,0);assert(gov_block==GOV_CORE1);
    /* nothing to release without an open launch */
    live_low();request(PM_C1_RELEASE);assert(pm_status==PM_DONE && !c1_flags && st()==0);
    quiet_window();assert(pm_div(clockctrl)==6);
    /* a warm Amiga reset drops the assertion and the evidence */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);c1_run(300,TICKS_PER_S/50,0);assert(c1_quiet);
    request(PM_C1_RELEASE);gov_reset_event();
    assert(!c1_quiet && !(c1_flags&C1_F_HOST) && gov_core1 && !gov_mode && clockctrl==PM_CLOCK_NORMAL);
    /* the guarded read aborts: one attempt, observer off, hold kept, card alive */
    live_low();launch(0x04900000u);pcsr_abort=1;c1_run(600,TICKS_PER_S/10,0);
    assert(pcsr_reads==1 && (st()&(C1_CLASS|C1_F_FAULT))==(C1_DEAD|C1_F_FAULT) && gov_block==GOV_CORE1);
    pcsr_abort=0;park_code(QGL_PARK);stream1(QGL_PARK);c1_run(600,TICKS_PER_S/10,0);
    assert(pcsr_reads==1 && !c1_quiet && pm_div(clockctrl)==2);
    assert(c1_page() && gov_diag_pair(PD_DATA+4*PC1_FAULT)==0x80000008u);
    request(PM_C1_RELEASE);c1_run(310,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==6);
    launch(0x04900000u);c1_run(600,TICKS_PER_S/10,0);assert(pcsr_reads==1 && (st()&C1_CLASS)==C1_DEAD);
    puts("PASS A3 no evidence: 0xFFFFFFFF = A2d hold, host assertion scoped to one launch, warm reset, aborted read");
}
static void formats_and_window(void){
    /* A9 uses exact branch target: address +8 can be active code. */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK+8u);c1_run(300,TICKS_PER_S/50,0);
    assert(!c1_quiet && gov_block==GOV_CORE1 && !(st()&C1_F_OFF8));
    /* observe mode: qualifies the base, writes no clock */
    obs();launch(0x04900000u);park_code(QGL_PARK);stream1(QGL_PARK);
    unsigned writes=clock_writes;c1_run(300,TICKS_PER_S/50,0);c1_run(310,TICKS_PER_S/10,0);
    assert(gov_would && (gov_observed&64u) && clock_writes==writes && clockctrl==PM_CLOCK_NORMAL);
    /* a new selection owes the dwell again */
    request(PM_OBS222);assert(!c1_quiet && gov_core1);c1_run(255,TICKS_PER_S/50,0);assert(!c1_quiet);
    c1_run(2,TICKS_PER_S/50,0);assert(c1_quiet);
    /* observer page of the diagnostic window: one snapshot, then the governor page again */
    uint16_t token=pm_token,status=pm_status;
    assert(gov_diag_pair(PD_SNAP)==((uint32_t)PD_MAGIC<<16|PD_COUNT) && gov_diag_pair(PD_DATA+4*PD_GT_LO) && gov_diag_pair(PD_DATA+4*PD_UPDOWN+0)==pd[PD_UPDOWN]);
    assert(gov_diag_pair(PD_DATA+4*PD_ENTRY)==0x04900000u);
    assert(c1_page() && pm_token==token && pm_status==status && !pm_diag_page);
    assert(!gov_diag_pair(PD_DATA+4*PD_GT_LO) && !gov_diag_pair(PD_DATA+4*PD_ENTRY));
    assert((gov_diag_pair(PD_DATA+4*PC1_STATUS)&0xffffu)==(C1_PARK|C1_F_QUIET|C1_F_OPEN));
    assert(gov_diag_pair(PD_DATA+4*PC1_LAST)==QGL_PARK && gov_diag_pair(PD_DATA+4*PC1_PARK)==QGL_PARK);
    assert(gov_diag_pair(PD_DATA+4*PC1_RUN)>=256 && gov_diag_pair(PD_DATA+4*PC1_AGE)>=1589);
    assert(gov_diag_pair(PD_DATA+4*PC1_COUNT)==0 && gov_diag_pair(PD_DATA+4*(PD_COUNT-1))==0);
    uint32_t frozen_samples=gov_diag_pair(PD_DATA+4*PC1_SAMPLES);c1_run(5,TICKS_PER_S,0);
    assert(gov_diag_pair(PD_DATA+4*PC1_SAMPLES)==frozen_samples);
    assert(gov_diag_pair(PD_SNAP)==((uint32_t)PD_MAGIC<<16|PD_COUNT));
    for(unsigned i=0;i<PD_COUNT;i++)assert(gov_diag_pair(PD_DATA+4*i)==pd[i]);
    /* selecting and reading the page while low changes nothing; a busy PM request is not disturbed */
    live_low();bus(PM_COMMAND,1,PM_C1_PAGE);pm_submit(PM_C1_PAGE);
    for(unsigned a=PD_SNAP;a<PD_LIMIT;a+=4){bus(a,0,0);gov_diag_pair(a);spin_ticks(1,0);}
    assert(pm_div(clockctrl)==6 && !gov_up && !pd[PD_WAKE_REQ] && pm_cmd!=PM_C1_PAGE);
    reset();pm_submit(PM_SUMMER);pm_tick();assert(pm_status==PM_CONFIRM);token=pm_token;
    pm_submit(PM_C1_PAGE);assert(pm_status==PM_CONFIRM && pm_token==token && pm_diag_page);
    pm_confirm(token,1);pm_tick();assert(pm_status==PM_DONE);
    /* a reader that stops after the selector cannot poison later captures for long */
    assert(gov_diag_pair(PD_SNAP)>>16==PC1_MAGIC && gov_diag_pair(PD_SNAP)>>16==PC1_MAGIC && gov_diag_pair(PD_SNAP)>>16==PD_MAGIC);
    /* no session: the legacy STATUS line still reads sticky=0000 */
    obs();quiet_window();assert(st()==0 && gov_would);
    /* governor disabled: the debug APB is never touched */
    reset();gov_launch(0x04900000u);for(unsigned i=0;i<5000;i++)gov_tick(0);assert(!pcsr_reads);
    puts("PASS A3a formats: +8 samples rejected, observe mode, reselection, C1 window, neutral reads, no access while disabled");
}
#ifdef PM_GOV_CAP_ECO_PLUS
static void ecoplus(void){
    static const unsigned masks[]={GOV_MP3,GOV_MIDI,GOV_IMAGE,GOV_GPUJOB,GOV_AUDIO,GOV_STORAGE,GOV_OTHER};
    for(unsigned i=0;i<sizeof(masks)/sizeof(masks[0]);++i){
        reset();qualify(PM_LOW,PM_OBS166);request(PM_GOV166);quiet_window();assert(pm_div(clockctrl)==8);
        bus(0x5a,1,11);bus(0x24,1,1);bus(4,0,0);sample_gov(0);
        assert(pm_div(clockctrl)==8&&!gov_up); /* RTG and IRQ unchanged */
        sample_gov(masks[i]);assert(pm_div(clockctrl)==2&&gov_up==1);
        advance_ticks(TEST_LIVE_TICKS*2);sample_gov(masks[i]);assert(pm_div(clockctrl)==2);
        quiet_window();assert(pm_div(clockctrl)==8);
        rstate|=PM_R_FIFO;sample_gov(0);assert(pm_div(clockctrl)==2&&(gov_block&GOV_RIX));
        rstate&=~PM_R_FIFO;quiet_window();assert(pm_div(clockctrl)==8);
        bus(0x92,1,1);assert(pm_div(clockctrl)==2&&pd[PD_PRE_RUN_DIV]==2);
    }
    reset();qualify(PM_LOW,PM_OBS166);request(PM_GOV166);
    sample_gov(0);advance_ticks(TEST_LIVE_TICKS);clock_fail=1;sample_gov(0);
    assert(gov_fault==PM_E_CLOCK&&!gov_mode&&clockctrl==PM_CLOCK_NORMAL);
#ifndef PM_C1_OBSERVER_OFF
    reset();qualify(PM_LOW,PM_OBS166);request(PM_GOV166);quiet_window();
    launch(0x04900000u);park_code(QGL_PARK);stream1(QGL_PARK);
    c1_run(255,TICKS_PER_S/50,0);assert(!c1_quiet&&pm_div(clockctrl)==2);
    c1_run(3,TICKS_PER_S/50,0);assert(c1_quiet&&pm_div(clockctrl)==2);
    c1_run(49,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==2);
    c1_run(2,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==8);
    stream1(0x04912340u);c1_run(1,TICKS_PER_S/1000,0);
    assert(pm_div(clockctrl)==2&&!c1_quiet&&gov_block==GOV_CORE1);
#endif
    puts("PASS ECO+ capability, independent holds, RTG neutrality, Core1 guard, rollback, wake");
}
#endif
#ifdef PM_C1_OBSERVER_OFF
static void scenarios_a3(void){
#ifdef PM_GOV_CAP_ECO_PLUS
    ecoplus();
#endif
    /* flavour without observer: a parked payload is never looked at */
    busy_session();park_code(QGL_PARK);stream1(QGL_PARK);c1_run(6000,TICKS_PER_S/10,0);
    assert(!pcsr_reads && !c1_mem_reads && (st()&C1_CLASS)==C1_INVALID && gov_block==GOV_CORE1 && pm_div(clockctrl)==2);
    request(PM_C1_RELEASE);c1_run(310,TICKS_PER_S/10,0);assert(pm_div(clockctrl)==6 && !pcsr_reads);
    launch(0x04900000u);assert(pm_div(clockctrl)==2);c1_run(8,TICKS_PER_S,0);assert(gov_block==GOV_CORE1);
    launch(0);quiet_window();assert(pm_div(clockctrl)==6 && st()==0);
    puts("PASS A3 without observer: debug APB never read, A2d hold, host release and recognised closures still work");
    decoder(); /* the decoder itself does not depend on the flavour */
    (void)park_release;(void)must_hold;(void)wake;(void)dwell_bounds;(void)fw_idle;(void)no_evidence;(void)formats_and_window;
}
#else
static void scenarios_a3(void){
#ifdef PM_GOV_CAP_ECO_PLUS
    ecoplus();
#endif
    decoder();park_release();must_hold();wake();dwell_bounds();fw_idle();no_evidence();formats_and_window();
}
#endif
#endif
