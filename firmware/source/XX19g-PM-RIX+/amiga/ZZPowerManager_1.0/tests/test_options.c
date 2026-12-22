/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "../src/gui_options.h"
int main(void){
    GuiOptions o;GuiTemperature t={0};
    char *args[]={"ZZPowerManagerGUI","HIDE","CX_POPKEY","ctrl alt f9"};
    gui_options_init(&o,1);assert(o.hidden&&gui_equal(o.popkey,"shift lcommand p"));
    gui_popup(&o,"yes");assert(!o.hidden);
    gui_popup(&o,"NO");assert(o.hidden);
    gui_popup(&o,"invalid");assert(o.hidden);
    gui_popkey(&o,"NONE");assert(!o.popkey[0]);
    gui_options_init(&o,0);assert(!o.hidden);
    gui_args(&o,4,args);assert(o.hidden&&gui_equal(o.popkey,"ctrl alt f9"));
    assert(gui_temp_due(&t,100,100));gui_temp_sample(&t,651,100);
    assert(!gui_temp_due(&t,599,100));assert(gui_temp_due(&t,600,100));
    gui_temp_sample(&t,649,600);assert(t.min==649&&t.max==651);
    gui_temp_sample(&t,0,1100);assert(t.min==649&&t.max==651&&t.value==0);
    gui_temp_sample(&t,665,1600);assert(t.min==649&&t.max==665);
    assert(ARM_W>=11*8+8 && ARM_X(4)+ARM_W<=550-10);
    puts("PASS_GUI_OPTIONS (WB defaults, popup, CLI options, hotkey, 5-second temperature, extrema)");
    return 0;
}
