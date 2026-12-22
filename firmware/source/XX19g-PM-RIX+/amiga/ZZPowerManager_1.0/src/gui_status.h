/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Read-only presentation helpers. Never infer a Core1 release from the UI. */
#ifndef ZZPM_GUI_STATUS_H
#define ZZPM_GUI_STATUS_H
#include "pm_engine.h"
#include <stdio.h>
#include <string.h>

static const char *gui_governor(const PMSnapshot *s){
    switch(s->gov&3u){
    case 0:return "Fixed";
    case 1:return "Preparing";
    case 2:return "Automatic";
    default:return "Unknown";
    }
}
static const char *gui_rix_state(const PMSnapshot *s){
    if(s->rix==0xffffu)return "Unavailable";
    if((s->rix&15u)==5u&&!(s->rix&0x20u))return "Sleeping";
    if(s->rix&0x20u)return "Clock running";
    return "Clock stopped";
}
static const char *gui_health(const PMEngine *e){
    const PMSnapshot *s=&e->s;
    if(e->locked)return "Locked - see Diagnostics";
    if(s->fault||s->error||s->rerr||s->tree!=1||s->rix==0xffffu||
       s->status==PM_FAILED||(s->gov&3u)==3u)
        return "Warning - see Diagnostics";
    if(e->result==PMRES_RUNNING||s->status==PM_BUSY||s->status==PM_CONFIRM)return "Applying settings";
    return "OK";
}
static const char *gui_core1(const PMSnapshot *s){
    if(!(s->sticky&0x80u))return "No session";
    switch(s->sticky&7u){
    case 3:return "PARK";
    case 2:return "FWIDLE";
    case 4:return "INVALID";
    case 5:return "DEAD";
    default:return "BUSY";
    }
}
static void gui_activity(const PMSnapshot *s,char *b,size_t n){
    /* Block bits are valid for an enabled governor only. Waiting for
       an idle window is normal operation, not a PM error. */
    static const struct {uint16_t bit;const char *name;} holds[]={
        {GOV_CORE1,"Core1"},{GOV_MP3,"MP3"},{GOV_MIDI,"MIDI"},
        {GOV_IMAGE,"image"},{GOV_GPUJOB,"GPU"},{GOV_AUDIO,"audio"},
        {GOV_NETWORK,"network"},{GOV_STORAGE,"storage"},{GOV_RIX,"RasterIX"},
        {GOV_OTHER,"other"}
    };
    unsigned i,count=0,mode=s->gov&3u;
    uint16_t remaining=s->block;
    if(mode==0){snprintf(b,n,"ARM frequency is fixed");return;}
    if(mode==3){snprintf(b,n,"ARM activity: unavailable");return;}
    if(remaining){
        snprintf(b,n,"Full speed requested: ");
        for(i=0;i<sizeof holds/sizeof holds[0];i++){
            if(remaining&holds[i].bit){
                size_t used=strlen(b);
                if(used<n)snprintf(b+used,n-used,"%s%s",count?", ":"",holds[i].name);
                count++;remaining&=(uint16_t)~holds[i].bit;
            }
        }
        if(remaining){
            size_t used=strlen(b);
            if(used<n)snprintf(b+used,n-used,"%sunknown",count?", ":"");
        }
    }else if(mode==2&&s->div==(s->gov>>8))snprintf(b,n,"ARM at low-power frequency");
    else if(s->gov&4u)snprintf(b,n,"Idle confirmed");
    else snprintf(b,n,"Waiting for idle confirmation");
}
#endif
