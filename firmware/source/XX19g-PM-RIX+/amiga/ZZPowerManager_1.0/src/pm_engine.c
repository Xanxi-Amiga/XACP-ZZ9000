/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Native 68k controller. All writes are to the private PM request/ACK
 * registers. No CORE1 reset, no ARM payload, no SLCR access, no RELEASE. */
#include "pm_engine.h"
#include <stdio.h>
#include <string.h>
#define R(a) (e->io.read(e->io.ctx,(a)))
#define W(a,v) (e->io.write(e->io.ctx,(a),(v)))
#define NOW() (e->io.now(e->io.ctx))
static void msg(PMEngine *e,const char *s){snprintf(e->message,sizeof e->message,"%s",s);}
uint32_t pm_hz(unsigned d){
    switch(d){case 2:return 666666667u;case 4:return 333333333u;case 6:return 222222222u;case 8:return 166666667u;case 12:return 111111111u;default:return 0;}
}
int pm_profile(const PMSnapshot *s){
    if((s->gov&3u)==2u){if((s->gov>>8)==4)return P_CALM;if((s->gov>>8)==6)return P_ECO;if((s->gov>>8)==8&&(s->gov&PM_GOV_CAP_ECO_PLUS))return P_ECOPLUS;}
    if((s->gov&3u)==0){if(s->div==2)return P_NORMAL;if(s->div==4)return P_FIXED333;if(s->div==6)return P_FIXED222;if(s->div==8)return P_IDLE;if(s->div==12)return P_DEEP;}
    return 0;
}
static uint16_t target_div(uint16_t c){
    switch(c){case PM_NORMAL:return 2;case PM_SUMMER:return 4;case PM_ECO:return 6;case PM_LOW:return 8;case PM_MIN:return 12;default:return 0;}
}
static uint16_t fixed(PMEngine *e){return e->base==4?PM_SUMMER:e->base==8?PM_LOW:PM_ECO;}
static uint16_t observe(PMEngine *e){return e->base==4?PM_OBS333:e->base==8?PM_OBS166:PM_OBS222;}
static uint16_t live(PMEngine *e){return e->base==4?PM_GOV333:e->base==8?PM_GOV166:PM_GOV222;}
static int healthy(PMEngine *e){return e->s.tree==1 && pm_hz(e->s.div) && e->s.rix!=0xffffu;}
void pm_init(PMEngine *e,PMIO io){memset(e,0,sizeof *e);e->io=io;msg(e,"Ready. Select an ARM profile.");}
int pm_read_status(PMEngine *e){
    PMSnapshot *s=&e->s;
    if(R(PM_ID)!=PM_SIGNATURE||R(PM_ABI)!=PM_VERSION||R(PM_GOV_ID)!=PM_GOV_SIGNATURE||R(PM_GOV_ID+2)!=PM_GOV_VERSION){
        e->locked=1;e->result=PMRES_LOCKED;msg(e,"PM ABI unavailable. No further writes.");return 0;
    }
    s->status=R(PM_STATUS);s->div=R(PM_DIV);s->tree=R(PM_TREE_OK);
    s->gov=R(PM_GOV_STATE);s->block=R(PM_GOV_BLOCK);s->fault=R(PM_GOV_FAULT);
    s->sticky=R(PM_GOV_STICKY);s->measured=R(PM_GOV_MEASURED);s->observed=R(PM_GOV_OBSERVED);
    s->policy=R(PM_POLICY);s->rix=R(PM_RIXSTATE);s->rerr=R(PM_RIXERR);
    s->token=R(PM_TOKEN);s->cmd=R(PM_COMMAND);s->error=R(PM_ERROR);s->temp=R(0xe0);
    return 1;
}
static void finish(PMEngine *e,int result,const char *why){
    e->tx=0;e->stage=S_NONE;e->result=result;msg(e,why);
    if(result==PMRES_LOCKED)e->locked=1;
}
static int send(PMEngine *e,int stage,uint16_t c,const char *why){
    if(e->locked||!pm_read_status(e)||!healthy(e)||e->s.status==PM_BUSY||e->s.status==PM_CONFIRM||!e->io.hz){
        finish(e,PMRES_LOCKED,"Tree/request unavailable. Inspect STATUS; no retry.");return 0;
    }
    e->old_token=e->s.token;e->own_token=(uint16_t)(e->old_token+1u);e->cmd=c;e->goal=target_div(c);
    e->ack=e->sampled=0;e->begun=NOW();e->tx=1;e->stage=stage;e->result=PMRES_RUNNING;
    msg(e,why);W(PM_COMMAND,c);return 1;
}
static int begin(PMEngine *e){
    if(e->locked||e->result==PMRES_RUNNING)return 0;
    if(!pm_read_status(e)||!healthy(e)||e->s.status==PM_BUSY||e->s.status==PM_CONFIRM||!e->io.hz){
        finish(e,PMRES_LOCKED,"PM unavailable or busy. No writes.");return 0;
    }
    e->cancel=e->calibrated=e->recovery_result=0;e->measured_hz=0;e->result=PMRES_RUNNING;return 1;
}
static void wait_observe(PMEngine *e){
    e->stage=S_WAIT;e->tx=0;e->own_token=e->s.token;e->wait_start=NOW();
    msg(e,"Waiting for a quiet idle window...");
}
int pm_start_profile(PMEngine *e,int p){
    if(p<P_NORMAL||p>P_ECOPLUS||!begin(e))return 0;
    if(p==P_ECOPLUS&&!(e->s.gov&PM_GOV_CAP_ECO_PLUS)){
        finish(e,PMRES_FAILED,"ECO+ needs XX19g-PM-RIX+. No writes made.");return 0;
    }
    e->profile=p;e->rix_target=0;e->base=p==P_CALM?4:p==P_ECOPLUS?8:6;
    if(pm_profile(&e->s)==p){
        finish(e,PMRES_OK,"Selected profile already active.");return 1;
    }
    if(p==P_NORMAL||p==P_IDLE||p==P_DEEP||p==P_FIXED333||p==P_FIXED222)
        return send(e,S_FIXED,p==P_NORMAL?PM_NORMAL:p==P_IDLE?PM_LOW:p==P_DEEP?PM_MIN:p==P_FIXED333?PM_SUMMER:PM_ECO,"Applying fixed ARM profile...");
    if((e->s.gov&3)==1&&(e->s.gov>>8)==e->base&&e->s.div==2&&!e->s.fault&&e->s.status==PM_DONE&&e->s.cmd==observe(e)){
        wait_observe(e);return 1;
    }
    return send(e,S_NORMAL,PM_NORMAL,"Returning to 666 MHz before qualification...");
}
int pm_start_rix(PMEngine *e,unsigned p){
    if(p<PM_POL_ON||p>PM_POL_PARK||!begin(e))return 0;
    e->profile=0;e->rix_target=(int)p;
    if(e->s.policy==p){finish(e,PMRES_OK,"RasterIX policy already selected.");return 1;}
    return send(e,S_RIX,p==PM_POL_ON?PM_ON:p==PM_POL_AUTO?PM_AUTO:PM_OFF,"Applying RasterIX policy...");
}
void pm_cancel(PMEngine *e){if(e->result==PMRES_RUNNING)e->cancel=1;}
static int sample(PMEngine *e,uint16_t *g,uint64_t *mid){
    uint64_t a=NOW(),b;
    *g=R(PM_GT_HI);b=NOW();
    if(!a||b<a||b-a>e->io.hz/10u)return 0;
    *mid=a+(b-a)/2;return 1;
}
static void recover(PMEngine *e,int result,const char *why){
    e->recovery_result=result;e->cancel=0;
    if(!send(e,S_RECOVER,PM_NORMAL,why))return;
}
/* Returns 0 (in progress), 1 (completed), -1 (known terminal failure),
 * -2 (uncertain owner/ack; no further writes), -3 (cancelled by reject).
 * A no-op fixed command completes without a confirmation/measurement;
 * calibration must therefore check the firmware measured bits itself. */
static int tx_poll(PMEngine *e){
    uint64_t n=NOW(),mid,dt,rate;uint16_t g;
    uint32_t want=pm_hz(e->goal);
    if(n<e->begun||n-e->begun>(uint64_t)e->io.hz*12){finish(e,PMRES_LOCKED,"No final acknowledgement. Inspect STATUS; do not retry.");return -2;}
    if(e->s.token==e->old_token)return 0;
    if(e->s.token!=e->own_token||e->s.cmd!=e->cmd){finish(e,PMRES_LOCKED,"Another PM request interrupted us. No more writes.");return -2;}
    if(e->s.status==PM_CONFIRM&&!e->ack){
        int ok=0,bad=0;
        if(e->cancel||!want||!healthy(e)||e->s.div!=e->goal)bad=1;
        else if(!e->sampled){
            if(sample(e,&e->g0,&e->t0)){e->sampled=1;msg(e,"Measuring clock against Amiga EClock...");}
            else bad=1;
            if(!bad)return 0;
        }else if(n>=e->t0 && n-e->t0<e->io.hz)return 0;
        else if(sample(e,&g,&mid)&&mid>e->t0){
            dt=mid-e->t0;
            if(dt>=e->io.hz/2u&&dt<=(uint64_t)e->io.hz*3u){
                rate=(uint64_t)(uint16_t)(g-e->g0)*131072ULL*e->io.hz/dt;
                if(rate<=0xffffffffULL){
                    e->measured_hz=(uint32_t)rate;
                    ok=rate>=want-want/20u&&rate<=want+want/20u&&R(PM_TREE_OK)==1&&R(PM_DIV)==e->goal;
                }
            }
        }
        /* Never ACK a different transaction, even if a cooperating lock was bypassed. */
        if(R(PM_TOKEN)!=e->own_token||R(PM_COMMAND)!=e->cmd||R(PM_STATUS)!=PM_CONFIRM){
            finish(e,PMRES_LOCKED,"Confirmation changed unexpectedly. No more writes.");return -2;
        }
        W(ok?PM_TOKEN:PM_REJECT,e->own_token);e->ack=1;
        if(!ok)msg(e,"Verification rejected; waiting for firmware rollback...");
        return 0;
    }
    if(e->s.status==PM_FAILED)return e->cancel?-3:-1;
    if(e->s.status==PM_DONE){
        if(!healthy(e)||(want&&e->s.div!=e->goal))return -1;
        return 1;
    }
    return 0;
}
void pm_step(PMEngine *e){
    int r;unsigned need;
    if(e->result!=PMRES_RUNNING||e->locked)return;
    if(!pm_read_status(e))return;
    if(e->tx){
        r=tx_poll(e);if(!r||r==-2)return;e->tx=0;
        if(e->stage==S_RECOVER){
            if(r==1&&e->s.div==2&&(e->s.gov&3)==0)finish(e,e->recovery_result,e->recovery_result==PMRES_CANCELED?"Canceled. NORMAL restored.":"Qualification failed. NORMAL restored.");
            else finish(e,PMRES_LOCKED,"NORMAL restoration failed. Inspect STATUS.");
            return;
        }
        if(e->stage==S_RIX){
            if(r==1&&e->s.policy==e->rix_target)finish(e,PMRES_OK,"RasterIX policy applied.");
            else finish(e,PMRES_FAILED,"RasterIX request refused. Inspect RIX error.");
            return;
        }
        if(e->cancel){recover(e,PMRES_CANCELED,"Canceling: restoring NORMAL...");return;}
        if(r!=1){recover(e,PMRES_FAILED,"Request failed: restoring NORMAL...");return;}
        switch(e->stage){
        case S_NORMAL:send(e,S_OBSERVE,observe(e),"Preparing quiet-state observation...");return;
        case S_OBSERVE:
            if((e->s.gov&3)!=1||(e->s.gov>>8)!=e->base||e->s.div!=2){recover(e,PMRES_FAILED,"Observation did not start; restoring NORMAL...");return;}
            wait_observe(e);return;
        case S_CALIBRATE:send(e,S_RETURN,PM_NORMAL,"Verifying 666 MHz and returning to NORMAL...");return;
        case S_RETURN:
            need=(1u<<2)|(1u<<e->base);
            if((e->s.measured&need)!=need){recover(e,PMRES_FAILED,"Clock measurements incomplete; restoring NORMAL...");return;}
            e->calibrated=1;send(e,S_OBSERVE,observe(e),"Clocks verified; observing the idle window...");return;
        case S_LIVE:
            if((e->s.gov&3)==2&&(e->s.gov>>8)==e->base)finish(e,PMRES_OK,"Automatic profile active.");
            else recover(e,PMRES_FAILED,"LIVE did not engage; restoring NORMAL...");
            return;
        case S_FIXED:
            if((e->s.gov&3)==0)finish(e,PMRES_OK,"Fixed profile active.");
            else recover(e,PMRES_FAILED,"Fixed profile not confirmed; restoring NORMAL...");
            return;
        default:finish(e,PMRES_LOCKED,"Unexpected controller stage.");return;
        }
    }
    if(e->stage!=S_WAIT){finish(e,PMRES_LOCKED,"Unexpected controller state.");return;}
    if(e->s.token!=e->own_token||e->s.status!=PM_DONE){finish(e,PMRES_LOCKED,"PM owner changed during observation. No further writes.");return;}
    if(e->cancel){recover(e,PMRES_CANCELED,"Canceling: restoring NORMAL...");return;}
    if(!healthy(e)||e->s.fault||e->s.div!=2||(e->s.gov&3)!=1||(e->s.gov>>8)!=e->base){
        recover(e,PMRES_FAILED,"Observation lost; restoring NORMAL...");return;
    }
    if(NOW()-e->wait_start>(uint64_t)e->io.hz*180){recover(e,PMRES_FAILED,"No quiet window in 180 s; restoring NORMAL...");return;}
    if(!(e->s.gov&4)||e->s.block||!(e->s.observed&(1u<<e->base)))return;
    need=(1u<<2)|(1u<<e->base);
    if((e->s.measured&need)==need){send(e,S_LIVE,live(e),"Enabling automatic profile...");return;}
    if(e->calibrated){recover(e,PMRES_FAILED,"Clock qualification was lost; restoring NORMAL...");return;}
    /* A full quiet observation first: never do automatic fixed-low
       calibration while a known Core1 or service hold remains active. */
    send(e,S_CALIBRATE,fixed(e),"Idle confirmed; measuring the requested base clock...");
}
