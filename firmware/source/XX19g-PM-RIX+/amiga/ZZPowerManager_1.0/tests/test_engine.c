/* SPDX-License-Identifier: GPL-3.0-or-later */
#define A2D 1
#define A3 1
#define main original_firmware_tests
#include "model/test_pm.c"
#undef main
#include "../src/pm_engine.h"
static uint64_t host_ticks;
static unsigned writes,acks,rejects,host_services;
static int bad_clock,bad_abi,no_pump,old_firmware;
static uint16_t host_read(void *ctx,uint16_t addr){
    uint32_t v;(void)ctx;
    if(addr==0xe0)return 650;
    if(addr==PM_ID&&bad_abi)return 0;
    if(addr==PM_GT_HI&&bad_clock)return 3;
    gov_bus(addr,0,0);
    v=addr>=PM_GOV_ID&&addr<=PM_GOV_OBSERVED?gov_read_pair(addr&~3u):pm_read_pair(addr&~3u);
    if(addr==PM_GOV_STATE&&old_firmware)v&=~((uint32_t)PM_GOV_CAP_ECO_PLUS<<16);
    return (uint16_t)(addr&2u?v:v>>16);
}
static void host_write(void *ctx,uint16_t addr,uint16_t value){
    (void)ctx;writes++;gov_bus(addr,1,value);
    if(addr==PM_COMMAND){assert(value!=PM_C1_RELEASE);pm_submit(value);}
    else if(addr==PM_TOKEN){acks++;pm_confirm(value,1);}
    else if(addr==PM_REJECT){rejects++;pm_confirm(value,0);}
    else assert(0);
}
static uint64_t host_time(void *ctx){(void)ctx;return host_ticks;}
static PMEngine e;
static void setup(void){
    PMIO io={NULL,host_read,host_write,host_time,1000000};
    reset();host_ticks=1000000;writes=acks=rejects=host_services=0;bad_clock=bad_abi=no_pump=old_firmware=0;
    pm_init(&e,io);
}
static void tick(void){
    host_ticks+=250000;
    advance_ticks((666666667ULL/pm_div(clockctrl))/4);
    if(!no_pump){pm_tick();sample_gov(host_services);}
    pm_step(&e);
}
static void finish_job(int expected){
    unsigned i;
    for(i=0;i<1000&&e.result==PMRES_RUNNING;i++)tick();
    if(e.result!=expected)fprintf(stderr,"expected %d, got %d: %s stage %d div %u token %u status %u error %u gov %u\n",expected,e.result,e.message,e.stage,pm_div(clockctrl),pm_token,pm_status,pm_error,gov_mode);
    assert(e.result==expected);
}
int main(void){
    unsigned i;
    original_firmware_tests();
    setup();assert(pm_start_profile(&e,P_ECO));finish_job(PMRES_OK);
    assert(gov_mode==2&&gov_base==6&&(gov_measured&0x44)==0x44&&acks==2&&rejects==0);
    quiet_window();assert(pm_div(clockctrl)==6);gov_bus(0x64,1,0);assert(pm_div(clockctrl)==2);
    /* The model may hold Core1 after launch, use its confirmed closure. */
    gov_core1_poll=511;sample_gov(0);mock_returned=1;gov_core1_poll=511;sample_gov(0);mock_returned=0;
    assert(pm_start_profile(&e,P_CALM));finish_job(PMRES_OK);assert(gov_mode==2&&gov_base==4&&(gov_measured&0x14)==0x14);
    quiet_window();assert(pm_div(clockctrl)==4);
    assert(pm_start_rix(&e,PM_POL_AUTO));finish_job(PMRES_OK);assert(gov_mode==2&&auto_policy);
    assert(pm_start_profile(&e,P_IDLE));finish_job(PMRES_OK);sample_gov(GOV_MP3);gov_bus(0x64,1,0);assert(gov_mode==0&&pm_div(clockctrl)==8);
    assert(pm_start_profile(&e,P_DEEP));finish_job(PMRES_OK);assert(pm_div(clockctrl)==12&&gov_mode==0);
    assert(pm_start_profile(&e,P_NORMAL));finish_job(PMRES_OK);assert(pm_div(clockctrl)==2&&gov_mode==0);
    assert(pm_start_profile(&e,P_FIXED333));finish_job(PMRES_OK);
    assert(pm_div(clockctrl)==4&&gov_mode==0&&pm_profile(&e.s)==P_FIXED333);
    sample_gov(GOV_MP3);gov_bus(0x64,1,0);assert(pm_div(clockctrl)==4);
    assert(pm_start_profile(&e,P_FIXED222));finish_job(PMRES_OK);
    assert(pm_div(clockctrl)==6&&gov_mode==0&&pm_profile(&e.s)==P_FIXED222);
    sample_gov(GOV_MP3);gov_bus(0x64,1,0);assert(pm_div(clockctrl)==6);
    assert(pm_start_profile(&e,P_NORMAL));finish_job(PMRES_OK);assert(gov_mode==0&&pm_div(clockctrl)==2);
    setup();assert(pm_start_profile(&e,P_ECOPLUS));finish_job(PMRES_OK);
    assert(gov_mode==2&&gov_base==8&&acks==2&&rejects==0&&(gov_measured&0x104)==0x104);
    assert(pm_read_status(&e)&&pm_profile(&e.s)==P_ECOPLUS);
    quiet_window();assert(pm_div(clockctrl)==8);gov_bus(0x64,1,0);assert(pm_div(clockctrl)==2);
    quiet_window();assert(pm_div(clockctrl)==8);
    assert(pm_start_profile(&e,P_IDLE));finish_job(PMRES_OK);
    assert(pm_read_status(&e)&&pm_profile(&e.s)==P_IDLE&&gov_mode==0&&pm_div(clockctrl)==8);
    sample_gov(GOV_MP3);gov_bus(0x64,1,0);assert(pm_div(clockctrl)==8);
    assert(pm_start_profile(&e,P_ECOPLUS));finish_job(PMRES_OK);quiet_window();assert(pm_div(clockctrl)==8&&gov_mode==2);
    setup();old_firmware=1;assert(!pm_start_profile(&e,P_ECOPLUS)&&!writes&&!e.locked);
    assert(pm_start_profile(&e,P_ECO));finish_job(PMRES_OK);quiet_window();assert(pm_div(clockctrl)==6);
    setup();host_services=GOV_MP3;assert(pm_start_profile(&e,P_ECOPLUS));for(i=0;i<160;i++)tick();
    assert(e.result==PMRES_RUNNING&&e.stage==S_WAIT&&clock_writes==0);host_services=0;finish_job(PMRES_OK);
    puts("PASS_GUI_ECO_PLUS (qualification at 166, immediate wake, fixed 166 separate, old firmware refuses without writes, MP3 hold)");
    puts("PASS_GUI_FIXED333_222 (fixed even when Core1 or MP3 requests arrive)");
    puts("PASS_GUI_PROFILES (ECO, CALM, wake, RIX independently, fixed 166/111, NORMAL)");
    setup();host_services=GOV_MP3;assert(pm_start_profile(&e,P_CALM));for(i=0;i<160;i++)tick();
    assert(e.result==PMRES_RUNNING&&e.stage==S_WAIT&&clock_writes==0);host_services=0;finish_job(PMRES_OK);
    puts("PASS_GUI_WAIT (no calibration while MP3 hold present)");
    setup();assert(pm_start_profile(&e,P_ECO));for(i=0;i<20;i++)tick();pm_cancel(&e);finish_job(PMRES_CANCELED);
    assert(gov_mode==0&&pm_div(clockctrl)==2);
    setup();assert(pm_start_profile(&e,P_IDLE));tick();assert(pm_status==PM_CONFIRM);pm_cancel(&e);finish_job(PMRES_CANCELED);assert(rejects==1&&pm_div(clockctrl)==2);
    puts("PASS_GUI_CANCEL (observation and provisional fixed clock)");
    setup();bad_clock=1;assert(pm_start_profile(&e,P_ECO));finish_job(PMRES_FAILED);assert(rejects==1&&gov_mode==0&&pm_div(clockctrl)==2);
    setup();bad_abi=1;assert(!pm_start_profile(&e,P_ECO));assert(e.locked&&writes==0);
    setup();assert(pm_start_profile(&e,P_ECO));++pm_token;pm_cmd=PM_LOW;finish_job(PMRES_LOCKED);assert(writes==1);
    setup();no_pump=1;assert(pm_start_profile(&e,P_ECO));finish_job(PMRES_LOCKED);assert(writes==1);
    puts("PASS_GUI_FAILSAFE (bad EClock, wrong ABI, foreign token, timeout)");
    setup();request(PM_OBS222);quiet_window();request(PM_GOV222);assert(pm_status==PM_FAILED);assert(pm_start_profile(&e,P_ECO));finish_job(PMRES_OK);
    puts("PASS_GUI_RETRY_QUALIFY (old CLI left OBSERVE with error 9)");
    return 0;
}
