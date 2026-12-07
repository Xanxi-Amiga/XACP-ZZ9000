/* Native host-service harness; stub Exec/AHI only, not a 68k SDK build. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include "wire.h"
#include "client/keycodes.h"
typedef uint32_t ULONG; typedef int32_t LONG; typedef uint16_t UWORD; typedef int16_t WORD; typedef uint8_t UBYTE;
struct MsgPort {int dummy;}; struct Message {int dummy;}; struct IORequest {int dummy;};
struct AHIRequest {struct {struct Message io_Message; int io_Flags,io_Error,io_Command; void *io_Data; ULONG io_Length,io_Offset;} ahir_Std; int ahir_Version,ahir_Frequency,ahir_Type,ahir_Volume,ahir_Position; struct AHIRequest *ahir_Link;};
struct Library {int dummy;};
struct InputEvent {UWORD ie_Class,ie_Code,ie_Qualifier;};
#define MEMF_PUBLIC 1
#define MEMF_CLEAR 2
#define AHINAME "ahi.device"
#define AHI_DEFAULT_UNIT 0
#define AHIST_S16S 3
#define CMD_WRITE 3
#define IECLASS_RAWKEY 1
#define IEQUALIFIER_LEFTBUTTON 1
#define IEQUALIFIER_RBUTTON 2
#define IEQUALIFIER_MIDBUTTON 4
static volatile UBYTE *fb;
static UBYTE buffer[IO_BYTES+2];
static FILE *logfile;
static ULONG m[1024];
static ULONG read_field(unsigned k){return m[k];}
static void write_field(unsigned k,ULONG v){m[k]=v;}
static ULONG swap16(UWORD w){return (UWORD)((w>>8)|(w<<8));}
static void copy_to_card(volatile UWORD *dst,const UBYTE *src,ULONG len){while(len>=2){*dst++=((UWORD)src[0]<<8)|src[1];src+=2;len-=2;}if(len)*dst=(UWORD)*src<<8;}
static struct MsgPort *CreateMsgPort(void){return calloc(1,sizeof(struct MsgPort));}
static void DeleteMsgPort(struct MsgPort *p){free(p);}
static void *CreateIORequest(struct MsgPort *p,size_t n){(void)p;return calloc(1,n);}
static void DeleteIORequest(struct IORequest *q){free(q);}
static void *AllocMem(size_t n,int flags){(void)flags;return calloc(1,n);}
static void FreeMem(void *p,size_t n){(void)n;free(p);}
static int OpenDevice(const char*n,int unit,struct IORequest*q,int f){(void)n;(void)unit;(void)q;(void)f;return 0;}
static void CloseDevice(struct IORequest*q){(void)q;}
static void AbortIO(struct IORequest*q){(void)q;}
static void WaitIO(struct IORequest*q){(void)q;}
static struct Message *done_queue[2];static int qhead,qtail,send_count;
static struct Message *GetMsg(struct MsgPort*p){(void)p;return qhead<qtail?done_queue[qhead++]:NULL;}
static void SendIO(struct IORequest*q){(void)q;send_count++;}
static int MapRawKey(struct InputEvent*e,char*out,int n,void*k){
    (void)n;(void)k;
    switch(e->ie_Code) {case 0x11: *out=e->ie_Qualifier?'Z':'z';return 1;
    case 0x20:*out='q';return 1;case 0x21:*out='s';return 1;case 0x22:*out='d';return 1;
    case 0x10:*out='a';return 1;case 0x31:*out='w';return 1;case 0x30:*out='<';return 1;default:return 0;}
}
#include "../host/b1_services.h"
int main(void){
    logfile=tmpfile(); assert(logfile); fb=calloc(1,AUDIO_ADDR-ARM_BASE+AUDIO_RING_BYTES);assert(fb);
    assert(send_count==0 && !done_queue[0] && qhead==qtail); /* the AHI stubs are unused: audio lives in host/audio.h */
    input_event(INPUT_KEY,'a',1);assert(m[INPUT_WR]==1&&m[INPUT_BASE+1]=='a');
    for(unsigned i=1;i<INPUT_COUNT;i++)input_event(INPUT_MOUSE,1,-1);
    input_event(INPUT_KEY,'a',0);assert(input_overflows==1&&m[INPUT_RESET]==1&&m[INPUT_WR]==INPUT_COUNT);
    m[INPUT_RD]=INPUT_COUNT;input_event(INPUT_KEY,'b',1);assert(m[INPUT_WR]==INPUT_COUNT+1&&m[INPUT_BASE+1]=='b');
    /* Actual launcher raw_key against a simulated French keymap. */
    input_wr=0;m[INPUT_WR]=m[INPUT_RD]=0;input_clear();
    struct Library fake;KeymapBase=&fake;
    static const unsigned raw[]={0x11,0x20,0x21,0x22,0x10,0x31};
    const char *physical="wasdqz",*local="zqsdaw";
    for(unsigned j=0;j<6;j++) {
        unsigned at=INPUT_BASE+input_wr*3;
        assert(key_for(raw[j])==physical[j]);
        raw_key(raw[j],0);raw_key(raw[j]|128,0);
        assert(m[at]==INPUT_KEY&&m[at+1]==physical[j]&&m[at+2]==1);
        assert(m[at+3]==INPUT_CHAR&&m[at+4]==local[j]);
        assert(m[at+6]==INPUT_KEY&&m[at+7]==physical[j]&&m[at+8]==0);
    }
    unsigned at=INPUT_BASE+input_wr*3;
    raw_key(0x11,1);raw_key(0x91,0);assert(m[at+1]=='w'&&m[at+4]=='Z'&&m[at+7]=='w');
    at=INPUT_BASE+input_wr*3;raw_key(0x30,0);assert(m[at]==INPUT_CHAR&&m[at+1]=='<');
    at=INPUT_BASE+input_wr*3;raw_key(0x50,0);raw_key(0xd0,0);assert(m[at+1]==K_CONSOLE&&m[at+4]==K_CONSOLE);
    KeymapBase=NULL;at=INPUT_BASE+input_wr*3;raw_key(0x11,0);raw_key(0x91,0);assert(m[at+1]=='w'&&m[at+4]=='w');
    puts("B1d physical AZERTY game keys, local text, shift, key-up, console and US fallback OK");
    mkdir("baseq3",0700);config_enabled=1;assert(cfg_open(1,CFG_WRITE)==-1&&cfg_open(99,CFG_READ)==-1);
    int i=cfg_open(0,CFG_WRITE);assert(i>=0);
    UWORD stage[8];copy_to_card(stage,(const UBYTE*)"hello",5);assert(cfg_rpc(OP_FILE_WRITE,i,5,0,stage)==5);assert(!cfg_close(i,1));
    i=cfg_open(0,CFG_READ);assert(i>=0&&cfg_rpc(OP_FILE_SIZE,i,0,0,stage)==5);assert(cfg_rpc(OP_FILE_READ,i,5,0,stage)==5&&stage[0]==0x6865&&stage[1]==0x6c6c&&stage[2]==0x6f00);assert(!cfg_close(i,1));
    i=cfg_open(0,CFG_WRITE);assert(i>=0);assert(cfg_rpc(OP_FILE_WRITE,i,CFG_LIMIT+1,0,stage)==-1);assert(cfg_close(i,1)==-1);
    i=cfg_open(0,CFG_READ);assert(i>=0&&cfg_rpc(OP_FILE_SIZE,i,0,0,stage)==5);assert(!cfg_close(i,1));
    i=cfg_open(0,CFG_WRITE);assert(i>=0);copy_to_card(stage,(const UBYTE*)"abc",3);assert(cfg_rpc(OP_FILE_WRITE,i,3,0,stage)==3);assert(!cfg_close(i,1));
    FILE *old=fopen("baseq3/zzq3.cfg.bak","rb");assert(old);char data[8]={0};assert(fread(data,1,5,old)==5&&!strcmp(data,"hello"));fclose(old);
    free((void*)fb);fclose(logfile);puts("B1 actual host services: input overflow, config bounded commit/backup OK (audio: test_b2_hostaudio)");
}
