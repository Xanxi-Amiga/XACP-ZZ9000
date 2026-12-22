/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ZZPM_ENGINE_H
#define ZZPM_ENGINE_H
#include <stdint.h>
#include "pm_protocol.h"
typedef struct {
    void *ctx;
    uint16_t (*read)(void *,uint16_t);
    void (*write)(void *,uint16_t,uint16_t);
    uint64_t (*now)(void *); /* monotonically increasing EClock ticks */
    uint32_t hz;
} PMIO;
enum { P_NORMAL=1,P_CALM,P_ECO,P_IDLE,P_DEEP,P_FIXED333,P_FIXED222,P_ECOPLUS };
enum { S_NONE=0,S_NORMAL,S_OBSERVE,S_WAIT,S_CALIBRATE,S_RETURN,S_LIVE,S_FIXED,S_RIX,S_RECOVER };
enum { PMRES_IDLE=0,PMRES_RUNNING,PMRES_OK,PMRES_FAILED,PMRES_CANCELED,PMRES_LOCKED };
typedef struct {
    uint16_t status,div,tree,gov,block,fault,sticky,measured,observed,
             policy,rix,rerr,token,cmd,error,temp;
} PMSnapshot;
typedef struct {
    PMIO io;
    PMSnapshot s;
    uint16_t cmd,old_token,own_token,goal,g0;
    uint64_t begun,t0,wait_start;
    uint32_t measured_hz;
    int tx,ack,sampled,stage,result,profile,rix_target,base,calibrated,
        cancel,locked,recovery_result;
    char message[96];
} PMEngine;
uint32_t pm_hz(unsigned d);
int pm_profile(const PMSnapshot *s);
void pm_init(PMEngine *e,PMIO io);
int pm_read_status(PMEngine *e);
int pm_start_profile(PMEngine *e,int profile);
int pm_start_rix(PMEngine *e,unsigned policy);
void pm_cancel(PMEngine *e);
void pm_step(PMEngine *e);
#endif
