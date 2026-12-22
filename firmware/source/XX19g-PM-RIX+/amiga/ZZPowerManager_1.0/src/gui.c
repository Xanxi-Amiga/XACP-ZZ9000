/* SPDX-License-Identifier: GPL-3.0-or-later */
/* ZZPowerManager 1.0 for XACP XX19g-PM-RIX+.
 * Native AmigaOS 3.x Commodity + GadTools, no Core1 tools or ARM code. */
#include <exec/types.h>
#include <exec/ports.h>
#include <exec/libraries.h>
#include <exec/io.h>
#include <devices/timer.h>
#include <libraries/configvars.h>
#include <libraries/expansionbase.h>
#include <libraries/commodities.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <libraries/gadtools.h>
#include <utility/tagitem.h>
#include <dos/dos.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/icon.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/expansion.h>
#include <proto/timer.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/gadtools.h>
#include <proto/commodities.h>
#include <stdio.h>
#include <string.h>
#include "pm_engine.h"
#include "gui_options.h"
#include "gui_status.h"

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *GadToolsBase,*CxBase,*IconBase;
struct ExpansionBase *ExpansionBase;
struct Device *TimerBase;
LONG __stack=65536;
/* libnix: do not open a console on Workbench launch. */
char __stdiowin[]="";
static const char version[] __attribute__((used))="$VER: ZZPowerManagerGUI 1.0 (22.12.2026)";
#define W 550
#define H 300
#define HOTKEY_EVENT 0x5a5a01L
#define GUI_LOCK "XACP.PowerManagerGUI.Owner"
#define PM_LOCK "XACP.PowerManager.Owner"
#define PREF "ZZPowerManagerGUI.prefs"
#define ENV_PREF "ENV:" PREF
#define ARC_PREF "ENVARC:" PREF
enum {G_NORMAL=1,G_CALM,G_ECO,G_IDLE,G_DEEP,G_FIXED333,G_FIXED222,G_ECOPLUS,G_RIXON,G_RIXAUTO,G_RIXOFF,G_CANCEL,G_SAVE,G_CLEAR,G_HIDE,G_QUIT,G_DIAG,G_N=17};
typedef char profile_id_check[((int)G_FIXED222==(int)P_FIXED222&&(int)G_FIXED333==(int)P_FIXED333&&(int)G_ECOPLUS==(int)P_ECOPLUS)?1:-1];
static const char *labels[G_N]={"PERFORMANCE","BALANCED","ECO","Fixed 166","DEEP ECO","Fixed 333","Fixed 222","ECO+","RIX ON","RIX AUTO","RIX OFF","Cancel","Save startup","Clear startup","Hide","Quit","Diagnostics"};
static const char *profiles[]={"Unselected","PERFORMANCE","BALANCED","ECO","Fixed 166","DEEP ECO","Fixed 333","Fixed 222","ECO+"};
static const char *rixnames[]={"Unknown","ON","AUTO","OFF"};
static const char *arm_freq[]={"666 MHz","333/666 MHz","222/666 MHz","166/666 MHz","111 MHz"};
static const unsigned arm_buttons[]={G_NORMAL,G_CALM,G_ECO,G_ECOPLUS,G_DEEP};
static PMEngine engine;
static GuiOptions options;
static GuiTemperature temperature;
static int hotkey_ok,diagnostics;
static volatile UBYTE *board;
static ULONG ehz;
static struct MsgPort *timerport,*brokerport,*guilock,*pmlock;
static struct timerequest *timerio;
static int timeropen,pending,gui_owned,pm_owned,disabled,dying,done,initialized,auto_profile,auto_rix,timer_failed,disable_pending;
static int saved_profile,saved_rix;
static CxObj *broker;
static struct Screen *screen;
static struct DrawInfo *di;
static struct Window *win;
static struct Gadget *glist,*gad[G_N],*tail;
static struct TextFont *font;
static struct TextAttr ta={(STRPTR)"topaz.font",8,FS_NORMAL,FPF_ROMFONT};
static APTR vi;
static WORD left,top;
static char note[96];
static int last_ui_busy=-1,last_ui_lock=-1,last_ui_disabled=-1;
static int active(void){return engine.result==PMRES_RUNNING;}
static uint64_t hwtime(void *ctx);
static uint16_t hwread(void *ctx,uint16_t o){
    (void)ctx;
    if(o==0xe0){
        uint64_t now=hwtime(NULL);
        if(gui_temp_due(&temperature,now,ehz))
            gui_temp_sample(&temperature,*(volatile UWORD *)(board+o),now);
        return temperature.value;
    }
    return *(volatile UWORD *)(board+o);
}
static void hwwrite(void *ctx,uint16_t o,uint16_t v){(void)ctx;*(volatile UWORD *)(board+o)=v;}
static uint64_t hwtime(void *ctx){
    struct EClockVal e;(void)ctx;
    if(ReadEClock(&e)!=ehz)return 0;
    return ((uint64_t)e.ev_hi<<32)|e.ev_lo;
}
/* Workbench supplies WBStartup in argv when argc=0 (libnix).
   Read only the icon belonging to this tool, and restore CurrentDir. */
static void read_launch_options(int argc,char **argv){
    gui_options_init(&options,argc==0);
    if(argc==0&&argv){
        struct WBStartup *wb=(struct WBStartup *)argv;
        if(wb->sm_NumArgs>0&&wb->sm_ArgList){
            struct WBArg *arg=wb->sm_ArgList;
            IconBase=OpenLibrary("icon.library",37);
            if(IconBase){
                if(arg->wa_Lock&&arg->wa_Name&&*arg->wa_Name){
                    BPTR old=CurrentDir(arg->wa_Lock);
                    struct DiskObject *obj=GetDiskObject(arg->wa_Name);
                    if(obj){
                        if(obj->do_ToolTypes){
                            gui_popup(&options,FindToolType(obj->do_ToolTypes,(STRPTR)"CX_POPUP"));
                            gui_popkey(&options,FindToolType(obj->do_ToolTypes,(STRPTR)"CX_POPKEY"));
                        }
                        FreeDiskObject(obj);
                    }
                    CurrentDir(old);
                }
                CloseLibrary(IconBase);IconBase=NULL;
            }
        }
    }else if(argc>0&&argv)gui_args(&options,argc,argv);
}
static void notice(const char *s){snprintf(note,sizeof note,"%s",s);}
static void errorbox(const char *s){
    if(IntuitionBase){struct EasyStruct e={sizeof(struct EasyStruct),0,(STRPTR)"ZZPowerManager 1.0",(STRPTR)s,(STRPTR)"OK"};EasyRequestArgs(NULL,&e,NULL,NULL);}
}
static int lock_gui(void){
    if(!guilock)return 0;
    Forbid();
    if(!FindPort(GUI_LOCK)){guilock->mp_Node.ln_Name=(STRPTR)GUI_LOCK;AddPort(guilock);gui_owned=1;}
    Permit();return gui_owned;
}
static int lock_pm(void){
    if(pm_owned)return 1;
    Forbid();
    if(!FindPort(PM_LOCK)&&!FindPort("XACP.SummerMode.Owner")&&!FindPort("Sixies.ARM.Debug.Owner")){
        pmlock->mp_Node.ln_Name=(STRPTR)PM_LOCK;AddPort(pmlock);pm_owned=1;
    }
    Permit();return pm_owned;
}
static void unlock_pm(void){if(pm_owned){Forbid();RemPort(pmlock);Permit();pm_owned=0;}}
static void stop_timer(void){
    if(pending){if(!CheckIO((struct IORequest *)timerio))AbortIO((struct IORequest *)timerio);WaitIO((struct IORequest *)timerio);pending=0;}
}
static void start_timer(void){
    if(!timeropen||timer_failed||pending||done||(!win&&!active()))return;
    timerio->tr_node.io_Command=TR_ADDREQUEST;
    timerio->tr_time.tv_secs=active()&&engine.tx?0:1;
    timerio->tr_time.tv_micro=active()&&engine.tx?100000:0;
    SendIO((struct IORequest *)timerio);pending=1;
}
static int init_timer(void){
    struct EClockVal e;
    timerport=CreateMsgPort();if(!timerport)return 0;
    timerio=(struct timerequest *)CreateIORequest(timerport,sizeof *timerio);if(!timerio)return 0;
    if(OpenDevice(TIMERNAME,UNIT_MICROHZ,(struct IORequest *)timerio,0))return 0;
    timeropen=1;TimerBase=timerio->tr_node.io_Device;ehz=ReadEClock(&e);
    return ehz>=100000&&ehz<=2000000;
}
static int init_board(void){
    struct ConfigDev *cd;
    ExpansionBase=(struct ExpansionBase *)OpenLibrary("expansion.library",37);if(!ExpansionBase)return 0;
    cd=FindConfigDev(NULL,0x6d6e,4);if(!cd)cd=FindConfigDev(NULL,0x6d6e,0x0a);
    if(!cd||!cd->cd_BoardAddr||cd->cd_BoardSize<0x04610180UL)return 0;
    board=(volatile UBYTE *)cd->cd_BoardAddr;return 1;
}
static void line(WORD x,WORD y,const char *s){
    ULONG n=(ULONG)strlen(s);if(n>(ULONG)((W-x-8)/8))n=(ULONG)((W-x-8)/8);
    Move(win->RPort,left+x,top+y);Text(win->RPort,(STRPTR)s,n);
}
static void draw(void){
    struct RastPort *rp;PMSnapshot *s=&engine.s;char b[128];unsigned long hz=pm_hz(s->div);
    int p=pm_profile(s);unsigned i;
    if(!win)return;
    rp=win->RPort;SetFont(rp,font);SetDrMd(rp,JAM2);SetAPen(rp,di->dri_Pens[BACKGROUNDPEN]);
    /* Clear only text regions, not the GadTools buttons. */
    RectFill(rp,left+7,top+3,left+414,top+34);
    RectFill(rp,left+7,top+35,left+W-8,top+46);
    RectFill(rp,left+7,top+72,left+W-8,top+86);
    RectFill(rp,left+7,top+112,left+W-8,top+133);
    RectFill(rp,left+7,top+161,left+W-8,top+271);
    SetAPen(rp,di->dri_Pens[TEXTPEN]);SetBPen(rp,di->dri_Pens[BACKGROUNDPEN]);
    if(hz)snprintf(b,sizeof b,"ARM: %lu.%03lu MHz    Profile: %s",hz/1000000UL,hz%1000000UL/1000UL,profiles[p]);else snprintf(b,sizeof b,"ARM: unavailable");
    if(active()&&engine.profile>=P_NORMAL&&engine.profile<=P_ECOPLUS)
        snprintf(b,sizeof b,"ARM: %lu.%03lu MHz    Requested: %s",hz/1000000UL,hz%1000000UL/1000UL,profiles[engine.profile]);
    line(10,13,b);
    snprintf(b,sizeof b,"Governor: %s%s",gui_governor(s),disabled?" (GUI disabled)":"");
    line(10,26,b);
    line(10,42,"ARM profiles");
    for(i=0;i<5;i++){
        WORD n=(WORD)TextLength(rp,(STRPTR)arm_freq[i],strlen(arm_freq[i]));
        line(ARM_X(i)+(ARM_W-n)/2,ARM_FREQ_Y,arm_freq[i]);
    }
    snprintf(b,sizeof b,"RasterIX: %s - %s",s->policy<4?rixnames[s->policy]:"Unknown",gui_rix_state(s));
    line(10,128,b);
    snprintf(b,sizeof b,"%sPower management: %s",diagnostics?"Diagnostics - ":"",gui_health(&engine));
    line(10,171,b);
    if(diagnostics){
        snprintf(b,sizeof b,"Block %04x  Fault %u  Measured %04x  OBS %04x",(unsigned)s->block,(unsigned)s->fault,(unsigned)s->measured,(unsigned)s->observed);
        line(10,184,b);
    }else{
        gui_activity(s,b,sizeof b);
        line(10,184,b);
    }
    if(s->temp&&s->temp<=1250)snprintf(b,sizeof b,"Zynq: %u.%u C   Min %u.%u   Max %u.%u",
        (unsigned)(s->temp/10),(unsigned)(s->temp%10),(unsigned)(temperature.min/10),(unsigned)(temperature.min%10),
        (unsigned)(temperature.max/10),(unsigned)(temperature.max%10));
    else snprintf(b,sizeof b,"Zynq XADC: unavailable");
    line(10,197,b);
    if(saved_profile)snprintf(b,sizeof b,"Startup saved: %s + RIX %s",profiles[saved_profile],rixnames[saved_rix]);
    else snprintf(b,sizeof b,"Startup saved: none");
    line(10,210,b);
    line(10,224,note[0]?note:engine.message);
    if(active()){
        if(engine.stage==S_WAIT){
            uint64_t now=hwtime(NULL),elapsed=now>=engine.wait_start?now-engine.wait_start:0;
            snprintf(b,sizeof b,"Waiting for idle: %lu s elapsed. Keep XACP apps closed.",(unsigned long)(elapsed/ehz));
            line(10,237,b);
        }else line(10,237,"Applying profile. Keep XACP apps closed.");
    }else if(engine.locked)line(10,237,"Writes locked. Inspect Diagnostics before retrying.");
    else if(diagnostics){
        if(engine.measured_hz){
            unsigned long mhz=engine.measured_hz;
            snprintf(b,sizeof b,"Last EClock measurement: %lu.%03lu MHz",mhz/1000000UL,mhz%1000000UL/1000UL);line(10,237,b);
        }else line(10,237,"Diagnostic values from firmware registers.");
    }
    if(diagnostics){
        snprintf(b,sizeof b,"Core1: %s  Would idle=%u  PM error=%u",
            gui_core1(s),(unsigned)((s->gov>>2)&1),(unsigned)s->error);line(10,250,b);
        snprintf(b,sizeof b,"RIX state=%u  Clock=%s  RIX error=%u  Sticky=%04x",
            (unsigned)(s->rix&15),(s->rix&0x20)?"ON":"OFF",(unsigned)s->rerr,(unsigned)s->sticky);line(10,263,b);
    }else{
        if(hotkey_ok&&gui_equal(options.popkey,DEFAULT_POPKEY))line(10,250,"Show: Exchange or Shift + Left Amiga + P");
        else{snprintf(b,sizeof b,"Show: Exchange%s%s",hotkey_ok?" or ":"",hotkey_ok?options.popkey:"");line(10,250,b);}
        line(10,263,"Hide: stay resident   Quit: exit commodity");
    }
}
static void set_disabled(unsigned i,int value){
    struct TagItem t[]={{GA_Disabled,(ULONG)value},{TAG_DONE,0}};
    GT_SetGadgetAttrsA(gad[i-1],win,NULL,t);
}
static void controls(void){
    int i,busy=active(),locked=engine.locked;
    if(!win)return;
    if(busy==last_ui_busy&&locked==last_ui_lock&&disabled==last_ui_disabled)return;
    last_ui_busy=busy;last_ui_lock=locked;last_ui_disabled=disabled;
    for(i=G_NORMAL;i<=G_RIXOFF;i++)set_disabled((unsigned)i,busy||locked||disabled||(i==G_ECOPLUS&&!(engine.s.gov&PM_GOV_CAP_ECO_PLUS)));
    set_disabled(G_CANCEL,!busy);set_disabled(G_SAVE,busy||locked||disabled);
    set_disabled(G_CLEAR,busy);
}
static int button(unsigned id,WORD x,WORD y,WORD w){
    struct NewGadget ng;struct TagItem tags[]={{TAG_DONE,0}};
    memset(&ng,0,sizeof ng);ng.ng_LeftEdge=left+x;ng.ng_TopEdge=top+y;ng.ng_Width=w;ng.ng_Height=19;
    ng.ng_GadgetText=(STRPTR)labels[id-1];ng.ng_TextAttr=&ta;ng.ng_GadgetID=id;ng.ng_Flags=PLACETEXT_IN;ng.ng_VisualInfo=vi;
    tail=CreateGadgetA(BUTTON_KIND,tail,&ng,tags);gad[id-1]=tail;return tail!=NULL;
}
static void hide(void){
    if(win){CloseWindow(win);win=NULL;}
    if(glist){FreeGadgets(glist);glist=NULL;}
    if(font){CloseFont(font);font=NULL;}
    if(vi){FreeVisualInfo(vi);vi=NULL;}
    if(di){FreeScreenDrawInfo(screen,di);di=NULL;}
    if(screen){UnlockPubScreen(NULL,screen);screen=NULL;}
    last_ui_busy=last_ui_lock=last_ui_disabled=-1;
    if(!active())stop_timer();
}
static int show(void){
    unsigned i;
    if(win){WindowToFront(win);ActivateWindow(win);return 1;}
    screen=LockPubScreen(NULL);if(!screen)goto fail;
    left=screen->WBorLeft;top=screen->WBorTop+screen->Font->ta_YSize+1;
    if(screen->Width<W+left+screen->WBorRight||screen->Height<H+top+screen->WBorBottom)goto fail;
    di=GetScreenDrawInfo(screen);{struct TagItem tags[]={{TAG_DONE,0}};vi=GetVisualInfoA(screen,tags);}
    font=OpenFont(&ta);if(!di||!vi||!font)goto fail;
    tail=CreateContext(&glist);if(!tail)goto fail;
    if(!button(G_DIAG,422,7,118))goto fail;
    for(i=0;i<5;i++)if(!button(arm_buttons[i],ARM_X(i),ARM_Y,ARM_W))goto fail;
    if(!button(G_FIXED333,ARM_X(1),90,ARM_W)||!button(G_FIXED222,ARM_X(2),90,ARM_W)||!button(G_IDLE,ARM_X(3),90,ARM_W))goto fail;
    if(!button(G_RIXON,10,138,170)||!button(G_RIXAUTO,190,138,170)||!button(G_RIXOFF,370,138,170))goto fail;
    if(!button(G_CANCEL,10,276,90)||!button(G_SAVE,108,276,132)||!button(G_CLEAR,248,276,132)||!button(G_HIDE,388,276,72)||!button(G_QUIT,468,276,72))goto fail;
    {
        struct TagItem tags[]={{WA_PubScreen,(ULONG)screen},{WA_InnerWidth,W},{WA_InnerHeight,H},
            {WA_Left,(screen->Width-W-left-screen->WBorRight)/2},{WA_Top,(screen->Height-H-top-screen->WBorBottom)/2},
            {WA_Title,(ULONG)"ZZPowerManager 1.0 - XX19g"},{WA_Gadgets,(ULONG)glist},
            {WA_CloseGadget,TRUE},{WA_DepthGadget,TRUE},{WA_DragBar,TRUE},{WA_Activate,TRUE},{WA_SimpleRefresh,TRUE},
            {WA_IDCMP,IDCMP_CLOSEWINDOW|IDCMP_GADGETUP|IDCMP_REFRESHWINDOW},{TAG_DONE,0}};
        win=OpenWindowTagList(NULL,tags);
    }
    if(!win)goto fail;
    left=win->BorderLeft;top=win->BorderTop;
    if(initialized&&!active()&&!engine.locked)pm_read_status(&engine);
    GT_RefreshWindow(win,NULL);controls();draw();start_timer();return 1;
fail:
    hide();errorbox("Cannot open window (510x300 plus borders required).");return 0;
}
static int read_pref_file(const char *path,int *p,int *r){
    BPTR f=Open((STRPTR)path,MODE_OLDFILE);char b[64];LONG n;
    if(!f)return 0;
    n=Read(f,b,sizeof(b)-1);Close(f);if(n<=0||n>=(LONG)sizeof b)return 0;
    b[n]=0;
    return sscanf(b,"ZZPMGUI3 %d %d",p,r)==2&&*p>=P_NORMAL&&*p<=P_ECOPLUS&&*r>=PM_POL_ON&&*r<=PM_POL_PARK;
}
static void read_prefs(void){
    int p,r;
    if(read_pref_file(ENV_PREF,&p,&r)||read_pref_file(ARC_PREF,&p,&r)){saved_profile=p;saved_rix=r;}
}
static int write_pref(const char *path,const char *b){
    BPTR f=Open((STRPTR)path,MODE_NEWFILE);LONG n;
    if(!f)return 0;
    n=Write(f,(APTR)b,(LONG)strlen(b));Close(f);return n==(LONG)strlen(b);
}
static void save_prefs(void){
    char b[64];int p=pm_profile(&engine.s);unsigned r=engine.s.policy;
    if(!p||r<PM_POL_ON||r>PM_POL_PARK){notice("Select a completed profile before saving startup.");return;}
    snprintf(b,sizeof b,"ZZPMGUI3 %d %u\n",p,r);
    if(write_pref(ARC_PREF,b)&&write_pref(ENV_PREF,b)){
        saved_profile=p;saved_rix=(int)r;notice("Startup profiles saved in ENVARC: and ENV:.");
    }else notice("Could not save both startup preference files.");
}
static int delete_pref(const char *p){if(DeleteFile((STRPTR)p))return 1;return IoErr()==ERROR_OBJECT_NOT_FOUND;}
static void clear_prefs(void){
    int a=delete_pref(ARC_PREF),b=delete_pref(ENV_PREF);
    if(a&&b){saved_profile=saved_rix=0;notice("Startup preferences cleared.");}
    else notice("Could not clear both startup preference files.");
}
static void settle_owner(void){
    if(active())return;
    unlock_pm();
    if(disable_pending&&!dying){
        disable_pending=0;
        if(!engine.locked&&lock_pm()){pm_start_profile(&engine,P_NORMAL);if(!active())unlock_pm();}
        else notice("Disabled. Cannot restore NORMAL while PM is busy/locked.");
    }else if(auto_profile&&engine.result==PMRES_OK&&!disabled&&!dying){
        int p=auto_profile;auto_profile=auto_rix=0;
        if(lock_pm()){note[0]=0;pm_start_profile(&engine,p);if(!active())unlock_pm();}
        else notice("PM busy; startup profile not applied.");
    }else{auto_profile=auto_rix=0;}
    if(dying&&!active())done=1;
}
static void request_profile(int p){
    if(active()||disabled||engine.locked)return;
    if(!lock_pm()){notice("Another ARM/PM utility owns the card. Try later.");return;}
    note[0]=0;pm_start_profile(&engine,p);settle_owner();stop_timer();start_timer();
}
static void request_rix(unsigned p){
    if(active()||disabled||engine.locked)return;
    if(!lock_pm()){notice("Another ARM/PM utility owns the card. Try later.");return;}
    note[0]=0;pm_start_rix(&engine,p);settle_owner();stop_timer();start_timer();
}
static void quit(void){
    auto_profile=auto_rix=0;dying=1;
    if(active()){notice("Closing after safe cancellation...");pm_cancel(&engine);start_timer();}
    else done=1;
}
static void disable(void){
    disabled=1;auto_profile=auto_rix=0;note[0]=0;
    disable_pending=1;
    if(active())pm_cancel(&engine);else settle_owner();
    stop_timer();start_timer();
}
static int install_hotkey(void){
    CxObj *filter,*sender,*translate;
    if(!options.popkey[0])return 0;
    filter=CxFilter((STRPTR)options.popkey);
    if(!filter)return 0;
    if(CxObjError(filter)){DeleteCxObjAll(filter);return 0;}
    sender=CxSender(brokerport,HOTKEY_EVENT);
    if(!sender){DeleteCxObjAll(filter);return 0;}
    translate=CxTranslate(NULL);
    if(!translate){DeleteCxObjAll(sender);DeleteCxObjAll(filter);return 0;}
    AttachCxObj(filter,sender);AttachCxObj(filter,translate);
    if(CxObjError(filter)||CxObjError(sender)||CxObjError(translate)){
        DeleteCxObjAll(filter);return 0;
    }
    AttachCxObj(broker,filter);
    return 1;
}
static int init_broker(void){
    struct NewBroker nb;LONG err=0;
    brokerport=CreateMsgPort();if(!brokerport)return 0;
    memset(&nb,0,sizeof nb);nb.nb_Version=NB_VERSION;
    nb.nb_Name=(STRPTR)"ZZPowerManager";nb.nb_Title=(STRPTR)"ZZ9000 power manager";
    nb.nb_Descr=(STRPTR)"XX19g ARM and RasterIX profiles";
    nb.nb_Unique=NBU_UNIQUE|NBU_NOTIFY;nb.nb_Flags=COF_SHOW_HIDE;nb.nb_Port=brokerport;nb.nb_Pri=0;
    broker=CxBroker(&nb,&err);if(!broker)return 0;
    hotkey_ok=install_hotkey();
    ActivateCxObj(broker,1);return 1;
}
static void broker_messages(void){
    CxMsg *m;
    while((m=(CxMsg *)GetMsg(brokerport))){
        ULONG type=CxMsgType(m);LONG id=CxMsgID(m);
        ReplyMsg((struct Message *)m);
        if(type==CXM_IEVENT&&id==HOTKEY_EVENT){if(!dying&&!disabled)show();continue;}
        if(type!=CXM_COMMAND)continue;
        switch(id){
        case CXCMD_APPEAR:if(!dying)show();break;
        case CXCMD_DISAPPEAR:hide();break;
        case CXCMD_DISABLE:disable();ActivateCxObj(broker,0);break;
        case CXCMD_ENABLE:disabled=0;ActivateCxObj(broker,1);notice("Commodity enabled. Select a profile.");break;
        case CXCMD_KILL:quit();break;
        default:break;
        }
    }
}
static void window_messages(void){
    struct IntuiMessage *m;
    while(win&&!done&&(m=GT_GetIMsg(win->UserPort))){
        ULONG cls=m->Class;unsigned id=cls==IDCMP_GADGETUP?((struct Gadget *)m->IAddress)->GadgetID:0;
        GT_ReplyIMsg(m);
        if(cls==IDCMP_CLOSEWINDOW||id==G_HIDE){hide();return;}
        if(cls==IDCMP_REFRESHWINDOW){GT_BeginRefresh(win);draw();GT_EndRefresh(win,TRUE);continue;}
        if(id==G_QUIT){quit();continue;}
        if(dying)continue;
        if(id==G_DIAG){diagnostics=!diagnostics;draw();continue;}
        if(id==G_CANCEL&&active()){auto_profile=auto_rix=0;note[0]=0;pm_cancel(&engine);}
        else if(id>=G_NORMAL&&id<=G_ECOPLUS)request_profile((int)id);
        else if(id>=G_RIXON&&id<=G_RIXOFF)request_rix(id-G_RIXON+PM_POL_ON);
        else if(id==G_SAVE&&!active()&&!engine.locked&&!disabled){if(pm_read_status(&engine))save_prefs();}
        else if(id==G_CLEAR&&!active())clear_prefs();
    }
}
int main(int argc,char **argv){
    int rc=20;
    read_launch_options(argc,argv);
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",37);
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",37);
    GadToolsBase=OpenLibrary("gadtools.library",37);CxBase=OpenLibrary("commodities.library",37);
    if(!IntuitionBase||!GfxBase||!GadToolsBase||!CxBase)goto end;
    guilock=CreateMsgPort();pmlock=CreateMsgPort();
    if(!guilock||!pmlock||!lock_gui()){errorbox("PowerManager GUI already running or cannot obtain lock.");goto end;}
    if(!init_board()||!init_timer()){errorbox("ZZ9000 Zorro III or EClock not available.");goto end;}
    {PMIO io={NULL,hwread,hwwrite,hwtime,ehz};pm_init(&engine,io);}
    if(!pm_read_status(&engine)){errorbox("Power management ABI unavailable. No writes made.");goto end;}
    initialized=1;read_prefs();
    if(!init_broker()){errorbox("Could not create Commodity broker.");goto end;}
    if(!options.hidden&&!show())goto end;
    if(saved_profile==P_ECOPLUS&&!(engine.s.gov&PM_GOV_CAP_ECO_PLUS)){
        notice("Saved ECO+ requires XX19g-PM-RIX+. No startup policies applied.");
    }else if(saved_profile){
        auto_profile=saved_profile;auto_rix=saved_rix;
        request_rix((unsigned)saved_rix);
        if(!active()&&auto_profile){auto_profile=auto_rix=0;}
    }else notice("Select a profile. No startup policy has been saved.");
    controls();draw();start_timer();
    while(!done){
        ULONG mask=SIGBREAKF_CTRL_C|(1UL<<brokerport->mp_SigBit);
        if(win)mask|=1UL<<win->UserPort->mp_SigBit;
        if(pending)mask|=1UL<<timerport->mp_SigBit;
        if(Wait(mask)&SIGBREAKF_CTRL_C)quit();
        if(done)break;
        broker_messages();if(done)break;window_messages();if(done)break;
        if(pending&&CheckIO((struct IORequest *)timerio)){
            LONG err=WaitIO((struct IORequest *)timerio);pending=0;
            if(err){
                /* A provisional request is rolled back by firmware timeout.
                   No blind writes without a functioning timer. */
                timer_failed=1;engine.locked=1;engine.result=PMRES_LOCKED;engine.tx=0;
                notice("Timer error; no further writes. Inspect STATUS.");
                settle_owner();if(!win&&!dying)show();
            }else{
                if(active()){pm_step(&engine);settle_owner();}
                else if(win&&!engine.locked)pm_read_status(&engine);
            }
        }
        controls();draw();start_timer();
    }
    rc=0;
end:
    stop_timer();unlock_pm();hide();
    if(broker){ActivateCxObj(broker,0);DeleteCxObjAll(broker);}
    if(brokerport){struct Message *m;while((m=GetMsg(brokerport)))ReplyMsg(m);DeleteMsgPort(brokerport);}
    if(timeropen)CloseDevice((struct IORequest *)timerio);
    if(timerio)DeleteIORequest((struct IORequest *)timerio);
    if(timerport)DeleteMsgPort(timerport);
    if(ExpansionBase)CloseLibrary((struct Library *)ExpansionBase);
    if(pm_owned)unlock_pm();
    if(pmlock)DeleteMsgPort(pmlock);
    if(gui_owned){Forbid();RemPort(guilock);Permit();}
    if(guilock)DeleteMsgPort(guilock);
    if(CxBase)CloseLibrary(CxBase);
    if(GadToolsBase)CloseLibrary(GadToolsBase);
    if(GfxBase)CloseLibrary((struct Library *)GfxBase);
    if(IntuitionBase)CloseLibrary((struct Library *)IntuitionBase);
    return rc;
}
