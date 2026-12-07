/* SPDX-License-Identifier: GPL-2.0-or-later
 * Minimal AmigaOS declarations for a SYNTAX and TYPE check of host/main.c
 * on a PC (tests/test_b2_launcher.py).  Not an SDK: only what the launcher
 * uses, with the field names of the NDK.  The real build uses the NDK of
 * m68k-amigaos-gcc.  ASCII only. */
#ifndef ZZQ3_NDKSTUB_H
#define ZZQ3_NDKSTUB_H
#include <stddef.h>
typedef unsigned int ULONG; typedef int LONG; typedef unsigned short UWORD; typedef short WORD;
typedef unsigned char UBYTE; typedef signed char BYTE; typedef void *APTR; typedef char *STRPTR;
typedef short BOOL; typedef long BPTR; typedef ULONG RGBFTYPE; typedef ULONG Tag;
#define TRUE 1
#define FALSE 0
#ifndef NULL
#define NULL ((void*)0)
#endif
struct Node { struct Node *ln_Succ,*ln_Pred; UBYTE ln_Type; BYTE ln_Pri; char *ln_Name; };
struct MsgPort { struct Node mp_Node; UBYTE mp_Flags, mp_SigBit; void *mp_SigTask; };
struct Message { struct Node mn_Node; struct MsgPort *mn_ReplyPort; UWORD mn_Length; };
struct Device { int dummy; }; struct Unit { int dummy; }; struct Library { int dummy; };
struct IORequest { struct Message io_Message; struct Device *io_Device; struct Unit *io_Unit; UWORD io_Command; UBYTE io_Flags; BYTE io_Error; };
struct IOStdReq { struct Message io_Message; struct Device *io_Device; struct Unit *io_Unit; UWORD io_Command; UBYTE io_Flags; BYTE io_Error; ULONG io_Actual, io_Length; APTR io_Data; ULONG io_Offset; };
#define timeval zzq3_ndk_timeval   /* the C library of the PC has its own */
struct timeval { ULONG tv_secs, tv_micro; };
struct timerequest { struct IORequest tr_node; struct timeval tr_time; };
struct EClockVal { ULONG ev_hi, ev_lo; };
struct AHIRequest { struct IOStdReq ahir_Std; UWORD ahir_Version, ahir_Pad1; ULONG ahir_Private[2]; ULONG ahir_Type, ahir_Frequency; LONG ahir_Volume, ahir_Position; struct AHIRequest *ahir_Link; };
struct IOAudio { struct IORequest ioa_Request; WORD ioa_AllocKey; UBYTE *ioa_Data; ULONG ioa_Length; UWORD ioa_Period, ioa_Volume, ioa_Cycles; struct Message ioa_WriteMsg; };
struct Task { struct Node tc_Node; APTR tc_SPReg, tc_SPLower, tc_SPUpper; };
struct Process { struct Task pr_Task; };
struct StackSwapStruct { APTR stk_Lower; ULONG stk_Upper; APTR stk_Pointer; };
struct ConfigDev { APTR cd_BoardAddr; ULONG cd_BoardSize; };
struct BitMap { int dummy; };
struct RastPort { struct BitMap *BitMap; };
struct Screen { struct Screen *NextScreen; WORD Width, Height; struct RastPort RastPort; };
struct Window { struct MsgPort *UserPort; struct RastPort *RPort; BYTE BorderLeft, BorderTop; };
struct IntuiMessage { struct Message ExecMessage; ULONG Class; UWORD Code, Qualifier; WORD MouseX, MouseY; };
struct IntuitionBase { struct Screen *FirstScreen; };
struct InputEvent { UBYTE ie_Class; UWORD ie_Code, ie_Qualifier; };
extern struct IntuitionBase *IntuitionBase;
extern struct Device *TimerBase;
#define MEMF_PUBLIC 1UL
#define MEMF_CHIP 2UL
#define MEMF_CLEAR 0x10000UL
#define CACRF_ClearD 0x800UL
#define SIGBREAKF_CTRL_C 0x1000UL
#define CMD_WRITE 3
#define TR_ADDREQUEST 9
#define UNIT_MICROHZ 0
#define AHINAME "ahi.device"
#define AHI_DEFAULT_UNIT 0
#define AHIST_S16S 3UL
#define IECLASS_RAWKEY 1
#define IEQUALIFIER_CONTROL 8
#define IEQUALIFIER_LEFTBUTTON 0x4000
#define IEQUALIFIER_RBUTTON 0x2000
#define IEQUALIFIER_MIDBUTTON 0x1000
#define IDCMP_RAWKEY 0x400UL
#define IDCMP_CLOSEWINDOW 0x200UL
#define IDCMP_INACTIVEWINDOW 0x80000UL
#define IDCMP_ACTIVEWINDOW 0x40000UL
#define IDCMP_MOUSEMOVE 0x10UL
#define IDCMP_MOUSEBUTTONS 0x8UL
#define IDCMP_DELTAMOVE 0x100000UL
#define TAG_DONE 0UL
#define ACCESS_READ (-2L)
#define ERROR_OBJECT_NOT_FOUND 205L
#define INVALID_ID (~0UL)
#define CUSTOMSCREEN 0x000FUL
#define RECTFMT_RGB 0UL
#define BMF_CLEAR 1UL
#define BMF_DISPLAYABLE 2UL
enum { RGBFB_A8R8G8B8=6, RGBFB_R5G6B5=10, RGBFB_R5G6B5PC=4 };
enum { P96BMA_MEMORY=1, P96BMA_BYTESPERROW, P96BMA_RGBFORMAT };
enum { P96BIDTAG_NominalWidth=100, P96BIDTAG_NominalHeight, P96BIDTAG_Depth };
enum { SA_DisplayID=200, SA_Width, SA_Height, SA_Depth, SA_Quiet, SA_ShowTitle, SA_Type };
enum { WA_CustomScreen=300, WA_Left, WA_Top, WA_Width, WA_Height, WA_Borderless, WA_Backdrop, WA_Activate,
       WA_ReportMouse, WA_RMBTrap, WA_IDCMP, WA_Title, WA_InnerWidth, WA_InnerHeight, WA_DragBar, WA_CloseGadget, WA_DepthGadget };
enum { NP_Entry=400, NP_Name, NP_Priority, NP_StackSize, NP_CopyVars, NP_Input, NP_Output, NP_CloseInput, NP_CloseOutput, NP_WindowPtr };
APTR AllocMem(ULONG,ULONG); void FreeMem(APTR,ULONG);
struct MsgPort *CreateMsgPort(void); void DeleteMsgPort(struct MsgPort*);
APTR CreateIORequest(struct MsgPort*,ULONG); void DeleteIORequest(APTR);
BYTE OpenDevice(STRPTR,ULONG,struct IORequest*,ULONG); void CloseDevice(struct IORequest*);
void SendIO(struct IORequest*); BYTE DoIO(struct IORequest*); BYTE WaitIO(struct IORequest*); void AbortIO(struct IORequest*);
struct Message *GetMsg(struct MsgPort*); void ReplyMsg(struct Message*);
ULONG Wait(ULONG); void Signal(struct Task*,ULONG); ULONG SetSignal(ULONG,ULONG);
BYTE AllocSignal(LONG); void FreeSignal(LONG);
struct Task *FindTask(STRPTR); void Forbid(void); void Permit(void); void Disable(void); void Enable(void);
void StackSwap(struct StackSwapStruct*); void CacheClearU(void); void CacheClearE(APTR,ULONG,ULONG);
struct Library *OpenLibrary(const char*,ULONG); void CloseLibrary(struct Library*);
void Delay(LONG); BPTR Lock(const char*,LONG); void UnLock(BPTR); LONG IoErr(void);
struct Process *CreateNewProcTags(ULONG,...);
struct ConfigDev *FindConfigDev(struct ConfigDev*,LONG,LONG);
struct Screen *OpenScreenTags(APTR,ULONG,...); BOOL CloseScreen(struct Screen*); void ScreenToBack(struct Screen*);
struct Window *OpenWindowTags(APTR,ULONG,...); void CloseWindow(struct Window*);
struct EasyStruct { ULONG es_StructSize; ULONG es_Flags; UBYTE *es_Title; UBYTE *es_TextFormat; UBYTE *es_GadgetFormat; };
LONG EasyRequestArgs(struct Window *, struct EasyStruct *, ULONG *, APTR);
void SetPointer(struct Window*,UWORD*,LONG,LONG,LONG,LONG);
ULONG p96BestModeIDTags(ULONG,...); ULONG p96GetBitMapAttr(struct BitMap*,ULONG);
struct BitMap *p96AllocBitMap(ULONG,ULONG,ULONG,ULONG,struct BitMap*,RGBFTYPE); void p96FreeBitMap(struct BitMap*);
ULONG WritePixelArray(APTR,UWORD,UWORD,UWORD,struct RastPort*,UWORD,UWORD,UWORD,UWORD,UBYTE);
WORD MapRawKey(struct InputEvent*,STRPTR,LONG,APTR);
ULONG ReadEClock(struct EClockVal*);

/* B3: what host/zzq_mp3.c needs (file access by the music process, messages) */
#ifndef MODE_OLDFILE
#define MODE_OLDFILE 1005L
#define OFFSET_BEGINNING (-1L)
#define OFFSET_END 1L
#define OFFSET_CURRENT 0L
#endif
#ifndef NT_MESSAGE
#define NT_MESSAGE 5
#endif
#ifndef AHIST_M16S
#define AHIST_M16S 1UL
#endif
BPTR Open(STRPTR,LONG); LONG Close(BPTR); LONG Read(BPTR,APTR,LONG); LONG Seek(BPTR,LONG,LONG);
void PutMsg(struct MsgPort*,struct Message*); void CopyMem(APTR,APTR,ULONG);
struct IORequest *CheckIO(struct IORequest*);
#endif
