/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ZZPM_GUI_OPTIONS_H
#define ZZPM_GUI_OPTIONS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define DEFAULT_POPKEY "shift lcommand p"
#define POPKEY_MAX 80
#define TEMP_SECONDS 5u
#define ARM_X(i) (10+107*(i))
#define ARM_W 101
#define ARM_Y 50
#define ARM_FREQ_Y 82
typedef struct {int hidden;char popkey[POPKEY_MAX];} GuiOptions;
typedef struct {uint64_t last;uint16_t value,min,max;int sampled,valid;} GuiTemperature;
static int gui_equal(const char *a,const char *b){
    unsigned char x,y;
    if(!a||!b)return 0;
    do{
        x=(unsigned char)*a++;y=(unsigned char)*b++;
        if(x>='a'&&x<='z')x-='a'-'A';
        if(y>='a'&&y<='z')y-='a'-'A';
        if(x!=y)return 0;
    }while(x);
    return 1;
}
static void gui_options_init(GuiOptions *o,int workbench){
    o->hidden=workbench;strcpy(o->popkey,DEFAULT_POPKEY);
}
static void gui_popup(GuiOptions *o,const char *v){
    if(gui_equal(v,"NO"))o->hidden=1;
    else if(gui_equal(v,"YES"))o->hidden=0;
}
static void gui_popkey(GuiOptions *o,const char *v){
    if(!v)return;
    if(gui_equal(v,"NONE")||gui_equal(v,"OFF"))o->popkey[0]=0;
    else if(*v&&strlen(v)<sizeof o->popkey)strcpy(o->popkey,v);
}
static void gui_args(GuiOptions *o,int argc,char **argv){
    int i;
    for(i=1;i<argc;i++){
        if(gui_equal(argv[i],"HIDE")||gui_equal(argv[i],"QUIET"))o->hidden=1;
        else if(gui_equal(argv[i],"SHOW"))o->hidden=0;
        else if(gui_equal(argv[i],"CX_POPUP")&&i+1<argc)gui_popup(o,argv[++i]);
        else if(gui_equal(argv[i],"CX_POPKEY")&&i+1<argc)gui_popkey(o,argv[++i]);
    }
}
static int gui_temp_due(const GuiTemperature *t,uint64_t now,uint32_t hz){
    return !t->sampled||(now&&now>=t->last&&now-t->last>=(uint64_t)hz*TEMP_SECONDS);
}
static void gui_temp_sample(GuiTemperature *t,uint16_t raw,uint64_t now){
    t->sampled=1;t->last=now;t->value=raw;
    if(raw&&raw<=1250u){
        if(!t->valid||raw<t->min)t->min=raw;
        if(!t->valid||raw>t->max)t->max=raw;
        t->valid=1;
    }
}
#endif
