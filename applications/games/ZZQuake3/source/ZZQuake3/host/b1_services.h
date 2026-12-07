/* SPDX-License-Identifier: GPL-2.0-or-later
 * B1 host services: input queue and fixed-name configuration files.
 * B2: the audio output lives in host/audio.h (separate process).
 * Included after main.c's byte-order and mailbox helpers.
 */
static ULONG input_wr,input_reset,input_overflows;
static UWORD held[128];
static unsigned mouse_held;
struct Library *KeymapBase;
static UWORD *blank_pointer;
static int sound_choice=-1,fast_rpc_choice=-1,config_choice=-1;
static int fast_rpc,config_enabled;
static void input_clear(void) {
    memset(held,0,sizeof held); mouse_held=0;
    input_reset=(input_reset+1u)&0xffffu; write_field(INPUT_RESET,input_reset);
}
static void input_event(unsigned type,LONG a,LONG b) {
    unsigned rd=read_field(INPUT_RD)&0xffffu;
    if(((input_wr-rd)&0xffffu)>=INPUT_COUNT) { input_overflows++; input_clear(); return; }
    unsigned at=INPUT_BASE+(input_wr&(INPUT_COUNT-1u))*3u;
    write_field(at,type); write_field(at+1,(ULONG)a); write_field(at+2,(ULONG)b);
    input_wr=(input_wr+1u)&0xffffu; write_field(INPUT_WR,input_wr);
}
static void mouse_buttons(UWORD qual) {
    unsigned now=!!(qual&IEQUALIFIER_LEFTBUTTON) | (!!(qual&IEQUALIFIER_RBUTTON)<<1) | (!!(qual&IEQUALIFIER_MIDBUTTON)<<2);
    for(unsigned i=0;i<3;i++) if((now^mouse_held)&(1u<<i)) input_event(INPUT_KEY,K_MOUSE1+i,!!(now&(1u<<i)));
    mouse_held=now;
}
static int map_char(UWORD code,UWORD qual) {
    struct InputEvent e; char out[8];
    if(!KeymapBase) return 0;
    memset(&e,0,sizeof e); e.ie_Class=IECLASS_RAWKEY; e.ie_Code=code; e.ie_Qualifier=qual;
    int n=MapRawKey(&e,out,sizeof out,NULL);
    return n==1?(unsigned char)out[0]:0;
}
static int key_for(UWORD raw) {
    switch(raw) {
    case 0x40:return K_SPACE; case 0x41:return K_BACKSPACE; case 0x42:return K_TAB;
    case 0x43:return K_KP_ENTER; case 0x44:return K_ENTER; case 0x45:return K_ESCAPE;
    case 0x46:return K_DEL; case 0x4c:return K_UPARROW; case 0x4d:return K_DOWNARROW;
    case 0x4e:return K_RIGHTARROW; case 0x4f:return K_LEFTARROW;
    case 0x60:case 0x61:return K_SHIFT; case 0x62:return K_CAPSLOCK;
    case 0x63:return K_CTRL; case 0x64:case 0x65:return K_ALT;
    case 0x66:case 0x67:return K_COMMAND;
    case 0x50:return K_CONSOLE; /* F1, as in A10 */
    case 0x00:return K_CONSOLE; /* B3d: the key left of 1, the console key of Quake III; opens and closes */
    case 0x51:case 0x52:case 0x53:case 0x54:case 0x55:case 0x56:case 0x57:case 0x58:return K_F2+(raw-0x51);
    case 0x59:return K_F10;
    case 0x0f:return K_KP_INS; case 0x1d:return K_KP_END; case 0x1e:return K_KP_DOWNARROW; case 0x1f:return K_KP_PGDN;
    case 0x2d:return K_KP_LEFTARROW; case 0x2e:return K_KP_5; case 0x2f:return K_KP_RIGHTARROW;
    case 0x3d:return K_KP_HOME; case 0x3e:return K_KP_UPARROW; case 0x3f:return K_KP_PGUP;
    case 0x3c:return K_KP_DEL; case 0x4a:return K_KP_MINUS; case 0x5c:return K_KP_SLASH; case 0x5d:return K_KP_STAR; case 0x5e:return K_KP_PLUS;
    }
    /* Game bindings are physical US positions on every Amiga keymap.
       MapRawKey is used only for the separate printable character event. */
    if(raw<=0x0c) return "`1234567890-= "[raw];
    if(raw>=0x10&&raw<=0x1b) return "qwertyuiop[]"[raw-0x10];
    if(raw>=0x20&&raw<=0x2b) return "asdfghjkl;'\\"[raw-0x20];
    if(raw>=0x31&&raw<=0x3a) return "zxcvbnm,./"[raw-0x31];
    return 0;
}
static void raw_key(UWORD code,UWORD qual) {
    unsigned raw=code&127u;
    if(code&128u) {
        unsigned k=held[raw]; held[raw]=0;
        if(k) { for(unsigned j=0;j<128;j++) if(held[j]==k) return; input_event(INPUT_KEY,k,0); }
    } else {
        unsigned k=key_for(raw);
        if(k) { held[raw]=k; input_event(INPUT_KEY,k,1); }
        int c=map_char(raw,qual);
        if(!KeymapBase && k>=32 && k<127) c=k;
        if(k!=K_CONSOLE && c>=32 && c<127) input_event(INPUT_CHAR,c,0);
    }
}
/* B1 configuration files: fixed names, no traversal or arbitrary host files.
   Writes are staged and committed on close; previous config retained as .bak. */
static const char *const cfg_names[CFG_COUNT]={"baseq3/zzq3.cfg","baseq3/autoexec.cfg","baseq3/zzq3.qkey","baseq3/zzq3.history"};
static struct { FILE *file; unsigned cfg,mode; int failed; } cfg_files[8];
static void cfg_path(char *out,unsigned id,const char *suffix) { sprintf(out,"%s%s",cfg_names[id],suffix); }
static int cfg_open(unsigned id,unsigned how) {
    if(!config_enabled || id>=CFG_COUNT || how>CFG_APPEND || (id==1&&how!=CFG_READ)) return -1;
    unsigned i; for(i=0;i<8;i++) if(!cfg_files[i].file) break;
    if(i==8) return -1;
    for(unsigned j=0;j<8;j++) if(cfg_files[j].file && cfg_files[j].cfg==id && (how || cfg_files[j].mode)) return -1;
    char path[80]; cfg_path(path,id,how?".tmp":"");
    FILE *f=fopen(path,how?"wb+":"rb"); if(!f) return -1;
    if(how==CFG_APPEND) {
        FILE *old=fopen(cfg_names[id],"rb");
        if(old) {
            ULONG total=0; size_t n; int ok=1;
            while((n=fread(buffer,1,IO_BYTES,old))) {
                if(n>CFG_LIMIT-total || fwrite(buffer,1,n,f)!=n) { ok=0; break; } total+=n;
            }
            if(ferror(old)) ok=0; fclose(old);
            if(!ok) { fclose(f); remove(path); return -1; }
        }
    }
    cfg_files[i].file=f; cfg_files[i].cfg=id; cfg_files[i].mode=how; cfg_files[i].failed=0; return i;
}
static int cfg_close(unsigned i,int commit) {
    if(i>=8 || !cfg_files[i].file) return -1;
    unsigned id=cfg_files[i].cfg,how=cfg_files[i].mode;
    int ok=!cfg_files[i].failed;
    if(fclose(cfg_files[i].file)) ok=0;
    cfg_files[i].file=NULL;
    if(!how) return ok?0:-1;
    char tmp[80],bak[80]; cfg_path(tmp,id,".tmp"); cfg_path(bak,id,".bak");
    if(!ok||!commit) { remove(tmp); return -1; }
    FILE *old=fopen(cfg_names[id],"rb"); int had_old=old!=NULL;
    if(old) { fclose(old); remove(bak); if(rename(cfg_names[id],bak)) { remove(tmp); return -1; } }
    if(rename(tmp,cfg_names[id])) { if(had_old) rename(bak,cfg_names[id]); return -1; }
    return 0;
}
static LONG cfg_rpc(ULONG op,ULONG a,ULONG b,ULONG n,volatile UWORD *stage) {
    if(op==OP_FILE_OPEN) return cfg_open(a,b);
    if(a>=8 || !cfg_files[a].file) return -1;
    FILE *f=cfg_files[a].file; long pos=ftell(f); if(pos<0) return -1;
    switch(op) {
    case OP_FILE_CLOSE:return cfg_close(a,1);
    case OP_FILE_READ: {
        if(cfg_files[a].mode || b>IO_BYTES || pos>CFG_LIMIT) return -1;
        if(b>CFG_LIMIT-pos) b=CFG_LIMIT-pos;
        size_t got=fread(buffer,1,b,f); if(ferror(f)) return -1;
        copy_to_card(stage,buffer,got); return got;
    }
    case OP_FILE_WRITE: {
        if(!cfg_files[a].mode || b>IO_BYTES || pos>CFG_LIMIT || b>CFG_LIMIT-pos) { cfg_files[a].failed=1; return -1; }
        for(ULONG i=0;i<b;i+=2) { UWORD w=stage[i/2]; buffer[i]=w>>8; buffer[i+1]=w; }
        if(fwrite(buffer,1,b,f)!=b) { cfg_files[a].failed=1; return -1; } return b;
    }
    case OP_FILE_SEEK: {
        if(n!=SEEK_SET&&n!=SEEK_CUR&&n!=SEEK_END) return -1;
        if(fseek(f,(LONG)b,n)) return -1;
        long at=ftell(f); if(at<0||at>CFG_LIMIT) { fseek(f,pos,SEEK_SET); return -1; } return at;
    }
    case OP_FILE_SIZE: {
        if(fseek(f,0,SEEK_END)) return -1;
        long size=ftell(f); if(fseek(f,pos,SEEK_SET)||size<0||size>CFG_LIMIT) return -1; return size;
    }
    } return -1;
}
