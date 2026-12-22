/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int wobble;
#ifdef A2D
static uint32_t ratio;
#endif
static uint32_t clockctrl,lock,gt,gtctl,auto_policy,rstate,diag,rerr,sleeps,wakes;
static uint32_t pll,pll_cfg,pll_status,clock_writes;
static int gt_stopped,clock_fail;
static uint32_t gt_high;
static uint32_t pm_rd(uint32_t a){
    switch(a){
#ifdef A2D
    case 0xf80001c4:return ratio;
#endif
    case 0xf8000120:return clockctrl;case 0xf800000c:return lock;case 0xf8000100:return pll;case 0xf8000110:return pll_cfg;case 0xf800010c:return pll_status;case 0xf8f00208:return gtctl;
    case 0xf8f00204:if(wobble)++gt_high;return gt_high;case 0xf8f00200:if(!gt_stopped && ++gt==0) ++gt_high;return gt;case 0x83c80000:return 0x58414353;case 0x83c80004:return 0x10000;case 0x83c80008:return 7;
    case 0x83c81034:return 0x41555400|auto_policy;case 0x83c81014:return rstate;case 0x83c81018:return rerr;case 0x83c81008:return diag;
    case 0x83c81028:return sleeps;case 0x83c8102c:return wakes;case 0x83c8101c:case 0x83c81020:case 0x83c81024:return 0;default:assert(0);return 0;}
}
static void pm_wr(uint32_t a,uint32_t v){
    switch(a){case 0xf8000008:assert(v==0xdf0d);lock=0;break;case 0xf8000004:assert(v==0x767b);lock=1;break;
    case 0xf8000120:assert(!lock);clock_writes++;if(!clock_fail)clockctrl=v;else clock_fail--;break;
    case 0x83c81010:
      if(v==1){auto_policy=0;if((rstate&15)==5){wakes++;rstate=(rstate&0x40)|0x56a1;}}
      else if(v==3){assert((rstate&15)==1);auto_policy=1;rstate|=0x40;}
      else if(v==2){assert((rstate&15)==1&&(rstate&0x40));auto_policy=0;rstate=0x58d5;sleeps++;}
      else {assert(0);}break;
    case 0x83c8100c:assert((rstate&15)==1);if(v==0x504d4152)rstate|=0x40;else if(v==0x504d4449)rstate&=~0x40u;else {assert(0);}break;
    default:assert(0);}
}
static void pm_barrier(void){}static uint32_t pm_irq_save(void){return 0;}static void pm_irq_restore(uint32_t s){(void)s;}
#define PM_HOST_TEST 1
static int mock_returned;
#ifdef A3
/* Core1 observer mocks: a scripted DBGPCSR stream, a sparse view of DDR and
 * an injectable abort. Default stream = 0xFFFFFFFF (sampling not permitted),
 * which must reproduce the A2d behaviour exactly. */
#define C1_LOOP_LO 0x00125a40u
static uint32_t pm_probe_fault;
static uint32_t pcsr_seq[8],pcsr_len,pcsr_pos,pcsr_reads;
static int pcsr_abort;
static uint32_t pm_rd_guarded(uint32_t a,int *ok){
    assert(a==0xf8892084u);++pcsr_reads;
    if(pcsr_abort){pm_probe_fault=0x80000008u;*ok=0;return 0xdeadbeefu;}
    pm_probe_fault=0;*ok=1;
    return pcsr_len?pcsr_seq[pcsr_pos++%pcsr_len]:0xffffffffu;
}
static struct {uint32_t a,w;} c1_words[24];
static unsigned c1_nwords,c1_mem_reads;
static uint32_t c1_mem(uint32_t a){
    assert(!(a&3u) && a>=0x00100000u && a<0x3ff00010u);++c1_mem_reads;
    for(unsigned i=0;i<c1_nwords;i++)if(c1_words[i].a==a)return c1_words[i].w;
    return 0xe1a00000u; /* mov r0,r0: neither a hint nor a branch */
}
#endif
#include "pm_core0.h"
int arm_app_pm_returned(void) { return mock_returned; }
#ifdef A2D
static void gov_zorro(unsigned a,int w){gov_bus(a,w,0);}
static uint32_t gov_dirty; /* compatibility with original fixture */
#endif
#ifdef A3
static uint32_t gov_sticky; /* retired in A3; the original fixture still names it */
#endif
static void reset(void){
    wobble=0;
#ifdef A2D
    ratio=1;memset(pd,0,sizeof(pd)); memset(frozen,0,sizeof(frozen)); gov_mark_seen=gov_seen_clear=0;
#endif
#ifdef A3
    pcsr_len=pcsr_pos=pcsr_reads=0;pcsr_abort=0;pm_probe_fault=0;c1_nwords=c1_mem_reads=0;
    c1_class=c1_flags=c1_quiet=c1_pc=c1_n=c1_in_loop=c1_have_t0=0;c1_raw=0xffffffffu;
    c1_last=c1_samples=c1_wakes=c1_fault=0;c1_t0=c1_age=0;pm_diag_page=0;
#endif
    clockctrl=PM_CLOCK_NORMAL;lock=1;gt=0;gtctl=1;pll=0x28008;pll_cfg=0xfa220;pll_status=1;clock_writes=0;gt_stopped=clock_fail=0;auto_policy=0;rstate=0x56a1;diag=0xfff;rerr=sleeps=wakes=0;pm_status=pm_error=pm_cmd=pm_token=pm_phase=pm_reply=0;gt_high=0;gov_disarm();mock_returned=0;gov_core1_poll=0;gov_rix_block=gov_block=gov_sticky=gov_core1=gov_down=gov_up=gov_divider=gov_dirty=gov_fault=gov_measured=gov_observed=0;gov_expected=PM_CLOCK_NORMAL;}
static void run_until_terminal(void){unsigned i;for(i=0;i<10&&pm_status==PM_BUSY;i++)pm_tick();}
static void request(uint16_t c){pm_submit(c);run_until_terminal();}
static void advance_ticks(uint64_t ticks) {
    uint64_t n=((uint64_t)gt_high<<32)|gt;
    n+=ticks; gt_high=(uint32_t)(n>>32);gt=(uint32_t)n;
}
static void sample_gov(uint32_t services) {gov_divider=511;gov_tick(services);}
/* Independent requirements, not defined in terms of firmware constants.
 * Historical A2c/A2d must still pass their 30-second boundaries. */
#ifdef A3
#define TEST_OBS_TICKS 3333333334ULL
#define TEST_LIVE_TICKS 1666666667ULL
#else
#define TEST_OBS_TICKS 10000000000ULL
#define TEST_LIVE_TICKS 10000000000ULL
#endif
static void quiet_window(void) {sample_gov(0);advance_ticks(gov_mode==1?TEST_OBS_TICKS:TEST_LIVE_TICKS);sample_gov(0);}
static void confirm_clock(uint16_t c) {request(c);assert(pm_status==PM_CONFIRM);pm_confirm(pm_token,1);pm_tick();assert(pm_status==PM_DONE);}
static void qualify(uint16_t fixed,uint16_t obs) {confirm_clock(fixed);confirm_clock(PM_NORMAL);request(obs);assert(pm_status==PM_DONE);quiet_window();assert(gov_would&&clockctrl==PM_CLOCK_NORMAL);}
static void test_governor(void) {
    unsigned k;
#ifdef PM_GOV_CAP_ECO_PLUS
    const uint16_t fixed[]={PM_SUMMER,PM_ECO,PM_LOW}, obs[]={PM_OBS333,PM_OBS222,PM_OBS166}, live[]={PM_GOV333,PM_GOV222,PM_GOV166};const uint32_t divs[]={4,6,8};
#else
    const uint16_t fixed[]={PM_SUMMER,PM_ECO}, obs[]={PM_OBS333,PM_OBS222}, live[]={PM_GOV333,PM_GOV222};const uint32_t divs[]={4,6};
#endif
    reset(); request(PM_GOV222);assert(pm_status==PM_FAILED&&pm_error==PM_E_QUALIFY&&gov_mode==0&&clock_writes==0);
    for(k=0;k<sizeof(divs)/sizeof(divs[0]);k++) {
        reset();qualify(fixed[k],obs[k]);assert(gov_mode==1&&(gov_observed&(1u<<divs[k])));
        request(live[k]);assert(pm_status==PM_DONE&&gov_mode==2);sample_gov(0);advance_ticks(TEST_LIVE_TICKS-100000ULL);sample_gov(0);assert(clockctrl==PM_CLOCK_NORMAL);
        advance_ticks(1000000ULL);sample_gov(0);assert(pm_div(clockctrl)==divs[k]&&gov_down==1);
        gov_zorro(PM_STATUS,0);assert(pm_div(clockctrl)==divs[k]);gov_zorro(0xe0,0);assert(pm_div(clockctrl)==divs[k]);
        gov_zorro(0x64,1);assert(clockctrl==PM_CLOCK_NORMAL&&gov_up==1);gov_core1=1;sample_gov(0);advance_ticks(20000000000ULL);sample_gov(0);assert(clockctrl==PM_CLOCK_NORMAL&&(gov_block&GOV_CORE1));
#ifdef A2D
        gov_core1_poll=511;sample_gov(0); /* first observe the cleared line */
#endif
        mock_returned=1;gov_core1_poll=511;sample_gov(0);assert(!gov_core1);mock_returned=0;quiet_window();assert(pm_div(clockctrl)==divs[k]);gov_zorro(0x92,1);assert(clockctrl==PM_CLOCK_NORMAL);
        sample_gov(GOV_MIDI);advance_ticks(20000000000ULL);sample_gov(GOV_MIDI);assert(clockctrl==PM_CLOCK_NORMAL);
        quiet_window();assert(pm_div(clockctrl)==divs[k]);request(PM_AUTO);assert(pm_status==PM_DONE&&clockctrl==PM_CLOCK_NORMAL&&auto_policy);
        confirm_clock(PM_LOW);assert(pm_div(clockctrl)==8&&gov_mode==0);
        gov_zorro(0x64,1);gov_zorro(0x92,1);sample_gov(GOV_MP3|GOV_CORE1|GOV_AUDIO|GOV_RIX);assert(pm_div(clockctrl)==8);
        confirm_clock(PM_MIN);assert(pm_div(clockctrl)==12&&gov_mode==0);gov_zorro(0x64,1);sample_gov(GOV_MP3|GOV_CORE1|GOV_RIX);assert(pm_div(clockctrl)==12);
    }
    /* Independent exact LIVE boundary; late activity invalidates all prior idle evidence. */
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);
    sample_gov(0);advance_ticks(TEST_LIVE_TICKS-2);sample_gov(0);
    assert(clockctrl==PM_CLOCK_NORMAL && !gov_would && !gov_down);
    gov_zorro(0x64,1);sample_gov(0);
    advance_ticks(TEST_LIVE_TICKS-2);sample_gov(0);
    assert(clockctrl==PM_CLOCK_NORMAL && !gov_would && !gov_down);
    sample_gov(0);assert(pm_div(clockctrl)==6 && gov_would && gov_down==1);
    gov_zorro(0x64,1);assert(clockctrl==PM_CLOCK_NORMAL && !gov_would && gov_up==1);
    puts("PASS exact LIVE window, late activity restarts dwell, immediate pre-dispatch boost");
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);sample_gov(0);advance_ticks(TEST_LIVE_TICKS);clock_fail=1;sample_gov(0);assert(gov_fault==PM_E_CLOCK&&gov_mode==0&&clockctrl==PM_CLOCK_NORMAL);
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);quiet_window();assert(pm_div(clockctrl)==6);gov_reset_event();assert(clockctrl==PM_CLOCK_NORMAL&&gov_mode==0&&gov_measured==0&&gov_observed==0);
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);gov_zorro(0xca,1);sample_gov(GOV_STORAGE);advance_ticks(20000000000ULL);sample_gov(GOV_STORAGE);assert(clockctrl==PM_CLOCK_NORMAL&&(gov_block&GOV_STORAGE));quiet_window();assert(pm_div(clockctrl)==6&&!gov_sticky);gov_zorro(0xc2,1);quiet_window();assert(pm_div(clockctrl)==6);gov_zorro(0xde,1);quiet_window();assert(pm_div(clockctrl)==6);
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);rstate|=PM_R_FIFO;quiet_window();assert(clockctrl==PM_CLOCK_NORMAL&&(gov_block&GOV_RIX));
    reset();request(PM_OBS222);quiet_window();assert(gov_would&&clock_writes==0);gov_reset_event();assert(clock_writes==0);
#ifdef PM_GOV_CAP_ECO_PLUS
    reset();assert((gov_read_pair(PM_GOV_STATE)>>16)&PM_GOV_CAP_ECO_PLUS);
    request(PM_GOV166);assert(pm_status==PM_FAILED&&pm_error==PM_E_QUALIFY&&!gov_mode&&clock_writes==0);
    qualify(PM_ECO,PM_OBS222);request(PM_GOV166);assert(pm_error==PM_E_QUALIFY&&gov_mode==1);
    reset();request(PM_OBS166);quiet_window();request(PM_GOV166);assert(pm_error==PM_E_QUALIFY&&gov_mode==1&&clock_writes==0);
    reset();qualify(PM_LOW,PM_OBS166);assert(gov_observed==0x100u&&gov_measured==0x104u);
    request(PM_GOV166);quiet_window();assert(pm_div(clockctrl)==8&&gov_mode==2&&gov_base==8);
    assert(((gov_read_pair(PM_GOV_STATE)>>16)&0xff07u)==0x0806u);
    gov_reset_event();assert(clockctrl==PM_CLOCK_NORMAL&&!gov_mode&&!gov_measured&&!gov_observed);
#else
    reset(); { uint32_t m,b; assert(!gov_decode(0xa122u,&m,&b)); assert(!gov_decode(0xa132u,&m,&b)); }
    { uint16_t token=pm_token;request(0xa122u);request(0xa132u);assert(pm_token==token&&gov_mode==0&&clock_writes==0); }
#endif
    reset();qualify(PM_ECO,PM_OBS222);request(PM_GOV222);quiet_window();assert(pm_div(clockctrl)==6);
    gov_zorro(0x70,1);assert(pm_div(clockctrl)==2);quiet_window();assert(pm_div(clockctrl)==6); /* actual AX audio register activity still notes traffic */
    gov_zorro(0x80,1);assert(pm_div(clockctrl)==2);quiet_window();assert(pm_div(clockctrl)==6); /* actual Ethernet request; no sticky network hold */
    sample_gov(GOV_AUDIO);assert(pm_div(clockctrl)==2);quiet_window();assert(pm_div(clockctrl)==6); /* transient init only */
    puts("PASS_GOVERNOR_MODEL (all supported auto profiles, 166/111 fixed under load, capability/qualification, transient AX/network traffic, qualification, 64-bit dwell, holds, RIX, reset, fault)");
}
#include "scenarios.h"
#ifdef A3
#include "scenarios_a3.h"
#endif
int main(void){
    const uint16_t cmds[]={PM_SUMMER,PM_ECO,PM_LOW,PM_MIN,PM_NORMAL};const uint32_t divs[]={4,6,8,12,2};unsigned i;uint16_t t;
    reset();assert(PM_ID==0x0f00u && PM_ABI==0x0f02u && PM_TREE_OK==0x0f1au);assert(pm_read_pair(PM_ID)==0x5a500101);
    for(i=0;i<5;i++){request(cmds[i]);assert(pm_status==PM_CONFIRM&&pm_div(clockctrl)==divs[i]);t=pm_token;pm_submit(PM_OFF);assert(pm_token==t&&pm_cmd==cmds[i]);pm_confirm((uint16_t)(t+1),1);pm_tick();assert(pm_status==PM_CONFIRM);pm_confirm(t,1);pm_tick();assert(pm_status==PM_DONE&&pm_div(clockctrl)==divs[i]);}
    reset();request(PM_SUMMER);assert(pm_status==PM_CONFIRM);pm_confirm(pm_token,0);pm_tick();assert(pm_status==PM_FAILED&&pm_error==PM_E_CONFIRM&&clockctrl==PM_CLOCK_NORMAL);
    reset();request(PM_MIN);gt=pm_begin+pm_deadline;pm_tick();assert(pm_status==PM_FAILED&&clockctrl==PM_CLOCK_NORMAL);
    reset();clockctrl=(PM_CLOCK_NORMAL&~PM_DIVMASK)|(4<<8);request(PM_NORMAL);gt=pm_begin+pm_deadline;pm_tick();assert(pm_status==PM_FAILED&&clockctrl==PM_CLOCK_NORMAL);
    reset();clock_fail=1;request(PM_SUMMER);assert(pm_status==PM_FAILED&&pm_error==PM_E_CLOCK&&clockctrl==PM_CLOCK_NORMAL);
    reset();pll=0;request(PM_SUMMER);assert(pm_status==PM_FAILED&&clock_writes==0);
    reset();gt_stopped=1;request(PM_SUMMER);assert(pm_status==PM_FAILED&&clock_writes==0);
    reset();request(PM_AUTO);assert(pm_status==PM_DONE&&auto_policy&&(rstate&0x40));assert((pm_read_pair(PM_POLICY)>>16)==PM_POL_AUTO);
    request(PM_ON);assert(pm_status==PM_DONE&&!auto_policy&&!(rstate&0x40));
    request(PM_OFF);assert(pm_status==PM_DONE&&(rstate&15)==5&&sleeps==1);assert((pm_read_pair(PM_POLICY)>>16)==PM_POL_PARK);
    request(PM_AUTO);assert(pm_status==PM_DONE&&auto_policy&&wakes==1);
    request(PM_ON);assert(pm_status==PM_DONE);rstate|=0x2000;request(PM_OFF);assert(pm_status==PM_FAILED&&pm_error==PM_E_ACTIVE);
    reset();pm_submit(PM_OFF);pm_tick();pm_tick();assert(pm_phase==4);rstate|=0x2000;pm_tick();assert(pm_status==PM_FAILED&&pm_error==PM_E_ACTIVE);
    puts("PASS_PM_CORE0_HOST_MODEL (clock, rollback, command isolation, RIX policy)");test_governor();scenarios();
#ifdef A3
    scenarios_a3();
#endif
    return 0;
}
