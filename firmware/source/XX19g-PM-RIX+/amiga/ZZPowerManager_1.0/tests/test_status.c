/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "../src/gui_status.h"
int main(void){
    PMEngine e={0};
    PMSnapshot *s=&e.s;
    char b[128];
    s->tree=1;s->rix=5;s->div=2;s->status=PM_DONE;
    assert(!strcmp(gui_governor(s),"Fixed"));
    assert(!strcmp(gui_rix_state(s),"Sleeping"));
    assert(!strcmp(gui_health(&e),"OK"));
    s->gov=0x0602;s->block=GOV_CORE1;
    assert(!strcmp(gui_governor(s),"Automatic"));
    gui_activity(s,b,sizeof b);assert(!strcmp(b,"Full speed requested: Core1"));
    assert(!strcmp(gui_health(&e),"OK"));
    s->block=GOV_MP3|GOV_MIDI;gui_activity(s,b,sizeof b);assert(strstr(b,"MP3, MIDI"));
    s->block=0;gui_activity(s,b,sizeof b);assert(strstr(b,"Waiting"));
    s->gov|=4;s->div=6;gui_activity(s,b,sizeof b);assert(strstr(b,"low-power"));
    s->block=GOV_RIX; s->gov=0;gui_activity(s,b,sizeof b);assert(strstr(b,"fixed"));
    s->rix=0x21;assert(!strcmp(gui_rix_state(s),"Clock running"));
    s->sticky=0x83;assert(!strcmp(gui_core1(s),"PARK"));
    s->error=9;assert(strstr(gui_health(&e),"Warning"));
    s->error=0;s->rerr=3;assert(strstr(gui_health(&e),"Warning"));
    s->rerr=0;s->fault=1;assert(strstr(gui_health(&e),"Warning"));
    s->fault=0;e.locked=1;assert(strstr(gui_health(&e),"Locked"));
    e.locked=0;e.result=PMRES_RUNNING;assert(strstr(gui_health(&e),"Applying"));
    puts("PASS_GUI_STATUS (fixed/automatic, normal workload vs fault, RasterIX state, decoded holds)");
    return 0;
}
