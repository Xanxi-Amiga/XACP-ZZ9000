/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SCENARIOS_H
#define SCENARIOS_H
static void bus(unsigned a,int wr,unsigned v) {
#ifdef A2D
    gov_bus(a,wr,v);
#else
    (void)v; gov_zorro(a,wr);
#endif
}
static void spin_ticks(unsigned loops,unsigned mask) {
    for(unsigned i=0;i<loops;i++)gov_tick(mask);
}
static void obs(void) {
    reset();confirm_clock(PM_ECO);confirm_clock(PM_NORMAL);request(PM_OBS222);
    assert(gov_mode==1 && gov_measured==0x44);rstate=0x58d5;
}
static void quiet_or_traffic(unsigned a,int w,unsigned v,int idle) {
    obs();unsigned writes=clock_writes;spin_ticks(512,0);
    for(unsigned i=0;i<48;i++){
        advance_ticks(333333333);bus(a,w,v);spin_ticks(512,0);
    }
    assert(!gov_fault&&!gov_sticky&&!gov_block&&gov_measured==0x44&&clock_writes==writes);
    assert(!!gov_would==idle && gov_observed==(idle?64u:0u));
    printf("48s %c%04X data=%04X block=%04X sticky=%04X measured=%04X observed=%04X would_idle=%u fault=%u",
           w?'W':'R',a,v,gov_block,gov_sticky,gov_measured,gov_observed,gov_would,gov_fault);
#ifdef A2D
    printf(" ignored=%u wake_req=%u shadow=%u",pd[PD_IGNORED],pd[PD_WAKE_REQ],pd[PD_WOULD]);
#endif
    puts("");
}
static void schedules(void) {
    obs(); gt=0xffffffffu; spin_ticks(511,0); assert(!gov_have_since);
    spin_ticks(1,0); assert(gov_have_since && (gov_since>>32)==1);
    /* The mock increments LO on each read. Hit the exact tick before expiry. */
    advance_ticks((TEST_OBS_TICKS-2));spin_ticks(512,0);assert(!gov_would);
    spin_ticks(512,0);assert(gov_would);
    obs();spin_ticks(512,0);advance_ticks(20000000000ULL);
    spin_ticks(511,0);assert(!gov_would);spin_ticks(1,0);assert(gov_would);
    obs();spin_ticks(512,0);advance_ticks((TEST_OBS_TICKS-2));
    bus(0x64,1,0x120);spin_ticks(512,0);assert(!gov_would);
    advance_ticks((TEST_OBS_TICKS-2));spin_ticks(512,0);assert(!gov_would);
    spin_ticks(512,0);assert(gov_would);
    obs();for(unsigned i=0;i<80;i++){
        advance_ticks(333333333);spin_ticks(1,GOV_MIDI);spin_ticks(512,0);
    }
    assert(!gov_fault&&!gov_block&&!gov_sticky&&!gov_observed&&!gov_would);
#ifdef A2D
    assert(pd[PD_HISTORY]==GOV_MIDI);
#endif
    obs();spin_ticks(512,0);gt_stopped=1;spin_ticks(8192,0);
#ifdef A2D
    assert(gov_fault==PM_E_CLOCK && pd[PD_CLOCK_ERR]==3 && !gov_mode);
#else
    assert(!gov_fault && !gov_would && !gov_observed);
#endif
    obs();spin_ticks(512,0);wobble=1;spin_ticks(512,0);
    assert(gov_fault==PM_E_CLOCK && !gov_mode);
    obs();advance_ticks(5000);spin_ticks(512,0);gt=1;spin_ticks(512,0);
#ifdef A2D
    assert(gov_fault==PM_E_CLOCK && pd[PD_CLOCK_ERR]==2);
#else
    assert(!gov_fault&&!gov_would);
#endif
    obs();gtctl=0x101; spin_ticks(512,0);assert(gov_fault==PM_E_BADTREE);
    obs();rerr=3;spin_ticks(512,0);assert(gov_block&GOV_RIX);
    rerr=0;spin_ticks(512,0);assert(!gov_block&&!gov_would);
#ifdef A2D
    assert(pd[PD_HISTORY]==GOV_RIX && pd[PD_RIX_ERR]==3);
#endif
    obs();rstate=0x56a1;diag=0xfef;spin_ticks(512,0);assert(gov_block&GOV_RIX);
    diag=0xfff;rstate=0x58d5;spin_ticks(512,0);assert(!gov_block);
    assert((gov_read_pair(PM_GOV_MEASURED)>>16)==0x44);
    puts("PASS cadence, exact 64-bit boundary, wrap, busy pulses, GT stall/rollback/tearing, RIX diagnostics");
}
#ifdef A2D
static void live_low(void){
    obs();quiet_window();request(PM_GOV222);quiet_window();assert(pm_div(clockctrl)==6&&gov_mode==2);
}
static void launch(unsigned addr) {
    bus(0x90,1,addr>>16);bus(0x92,1,addr&65535);
    if(gov_mode)assert(pm_div(clockctrl)==2);
    if(addr)gov_launch(addr);else gov_closed(2);
}
static void lifecycle(void) {
    live_low();launch(0x04900000u);spin_ticks(512,0);
    assert(gov_core1 && gov_seen_clear && pd[PD_PRE_RUN_DIV]==2);
    launch(0x04900000u);assert(!gov_seen_clear && pd[PD_RUNS]==2 &&
        pd[PD_PREV_ENTRY]==0x04900000u && pd[PD_ENTRY]==0x04900000u);
    for(unsigned i=0;i<100;i++){advance_ticks(10000000000ULL);spin_ticks(512,0);}
    assert(gov_core1 && gov_block==GOV_CORE1 && !gov_would && pm_div(clockctrl)==2);
    gov_reset_event();assert(gov_core1 && !gov_mode && !gov_measured && !gov_observed);
    request(PM_OBS222);spin_ticks(512,0);assert(gov_core1);
    launch(0);quiet_window();assert(!gov_core1&&gov_would&&pd[PD_STOPS]==1);
    launch(0x04900000u);mock_returned=1;spin_ticks(512,0);quiet_window();
    assert(gov_core1&&pd[PD_C1_AMBIG]==1&&pd[PD_LAST_EDGE]==5);
    mock_returned=0;spin_ticks(512,0);mock_returned=1;spin_ticks(512,0);assert(gov_core1);
    bus(0x64,1,0x303);gov_closed(3);assert(!gov_core1 && pd[PD_RESETS]==1);
    mock_returned=0;launch(0x04900000u);spin_ticks(512,0);mock_returned=1;spin_ticks(512,0);
    assert(!gov_core1 && pd[PD_C1_RETURNS]==1 && pd[PD_LAST_EDGE]==4);
    quiet_window();assert(gov_would);
    /* A warm reset or PM re-selection is not a close. */
    reset();launch(0x04900000u);assert(gov_core1);request(PM_OBS333);quiet_window();assert(gov_core1);
    /* Same finite evidence on two possible executions => both must remain high. */
    for(unsigned resume=0;resume<=1;resume++){
        live_low();launch(0x04900000u);advance_ticks(999999999999ULL);spin_ticks(1024,0);
        if(resume) { /* unseen external event, no Zorro */ assert(pm_div(clockctrl)==2); }
        assert(gov_core1&&pm_div(clockctrl)==2);
    }
    puts("PASS two RUNs, unknown WFE, unmediated resume, first positive, cooperative edge, stop/reset, warm reset");
}
static void services(void){
    unsigned holds[]={GOV_MP3,GOV_MIDI,GOV_IMAGE,GOV_GPUJOB,GOV_AUDIO,GOV_STORAGE,GOV_OTHER};
    for(unsigned i=0;i<sizeof(holds)/sizeof(holds[0]);i++){
        live_low();spin_ticks(1,holds[i]);advance_ticks(50000000000ULL);spin_ticks(520,holds[i]);
        assert(pm_div(clockctrl)==2 && gov_block==holds[i] && pd[PD_HISTORY]==holds[i]);
        quiet_window();assert(pm_div(clockctrl)==6);
    }
    unsigned active[]={0x02,0x0e,0x44,0x46,0x58,0x5c,0x60,0x64,0x68,0x70,0x76,
        0x7e,0x80,0x82,0x90,0x92,0x94,0xa4,0xb2,0xca,0xd0,0xde,0xf4,0xeff,0xffe};
    for(unsigned i=0;i<sizeof(active)/sizeof(active[0]);i++){
        live_low();bus(active[i],1,0x120);assert(pm_div(clockctrl)==2&&gov_up==1);
        if(active[i]==0x64)assert(pd[PD_PRE_CMD_DIV]==2&&pd[PD_CMD_LAST]==0x120);
    }
    for(unsigned i=0;i<=0xffff;i++)
        assert(!!gov_background(0x5a,1,i)==((i>=1&&i<=14)||i==16||i==17));
    live_low();bus(0x5a,1,11);bus(4,1,0x28);bus(4,0,0);bus(0x80,0,0);bus(0xf4,0,0);
    assert(pm_div(clockctrl)==6 && pd[PD_DMA_LAST]==11);
    assert(pd[PD_DMA_MASK]==(1u<<11) && pd[PD_IRQ_LAST]==0x40000u && pd[PD_POLL_LAST]==0xf40000u);
    bus(0x24,1,1);assert(pd[PD_RTG_LAST]==0x80240001u);
    bus(0xb0,0,0);assert(pm_div(clockctrl)==2);
    obs();ratio=0;spin_ticks(512,0);assert(!gov_mode && gov_fault==PM_E_BADTREE);
    live_low();bus(0x5a,1,15);assert(pm_div(clockctrl)==2);
    live_low();clock_fail=1;bus(0x92,1,0);assert(!gov_mode && gov_fault==PM_E_CLOCK && pm_div(clockctrl)==2);
    live_low();clock_fail=2;bus(0x92,1,0);assert(!gov_mode && gov_fault==PM_E_RESTORE && pm_div(clockctrl)==6 && pd[PD_PRE_RUN_DIV]==6);
    obs();quiet_window();request(PM_OBS222);request(PM_GOV222);assert(pm_error==PM_E_QUALIFY);
    obs();quiet_window();request(PM_GOV333);assert(pm_error==PM_E_QUALIFY);
    puts("PASS all holds, IRQ/status, 25 wake addresses, 65536 DMA codes, pre-dispatch, double failure, qualification");
}
static void snapshot_test(void){
    obs();spin_ticks(512,0);bus(0x5a,1,11);
    assert(gov_diag_pair(PD_SNAP)==((uint32_t)PD_MAGIC<<16|PD_COUNT));
    for(unsigned i=0;i<PD_COUNT;i++)assert(gov_diag_pair(PD_DATA+4*i)==pd[i]);
    bus(0x64,1,0x220);assert(gov_diag_pair(PD_DATA+PD_WAKE_REQ*4)==0);
    gov_diag_pair(PD_SNAP);assert(gov_diag_pair(PD_DATA+PD_WAKE_REQ*4)==1);
    assert(pd[PD_SEQ]==2 && pd[PD_REQ_LAST]==0x80640220u);
    assert(gov_diag_pair(PD_LIMIT)==0 && gov_diag_pair(PD_SNAP-4)==0);
    live_low();for(unsigned a=PM_ID;a<PD_LIMIT;a+=4){bus(a,0,0);spin_ticks(1,0);}
    assert(pm_div(clockctrl)==6 && !gov_up && !pd[PD_WAKE_REQ]);
    puts("PASS PM snapshot, stable pairs, observer traffic neutral");
}
#endif
static void scenarios(void){
    quiet_or_traffic(0x4c,0,0,1);
    quiet_or_traffic(0x64,1,0x120,0);
#ifdef A2D
    const int filtered=1;
#else
    const int filtered=0;
#endif
    quiet_or_traffic(0x5a,1,11,filtered);quiet_or_traffic(0x04,0,0,filtered);
    quiet_or_traffic(0x04,1,0x28,filtered);quiet_or_traffic(0x64,0,0,filtered);
    quiet_or_traffic(0x70,0,0,filtered);quiet_or_traffic(0x80,0,0,filtered);
    quiet_or_traffic(0x5c,1,1,0);schedules();
#ifdef A2D
    lifecycle();services();snapshot_test();
#endif
}
#endif
