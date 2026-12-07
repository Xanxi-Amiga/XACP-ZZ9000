/* minimal stand-in for the NDK 3.2 headers: syntax/type check only */
#ifndef NDKSTUB_H
#define NDKSTUB_H
typedef unsigned long ULONG; typedef long LONG; typedef unsigned short UWORD; typedef short WORD;
typedef unsigned char UBYTE; typedef signed char BYTE; typedef void *APTR; typedef char *STRPTR;
typedef const char *CONST_STRPTR; typedef long BPTR; typedef short BOOL; typedef ULONG Tag;
#define TRUE 1
#define FALSE 0
#define CONST const
struct TagItem { Tag ti_Tag; ULONG ti_Data; };
#define TAG_DONE 0UL
#define TAG_IGNORE 1UL
#define TAG_USER 0x80000000UL
struct Node { struct Node *ln_Succ, *ln_Pred; UBYTE ln_Type; BYTE ln_Pri; char *ln_Name; };
struct Library { struct Node lib_Node; UWORD lib_Version; };
struct Task { struct Node tc_Node; };
struct MsgPort { struct Node mp_Node; };
struct Message { struct Node mn_Node; };
struct Process { struct Task pr_Task; APTR pr_WindowPtr; };
#define MEMF_ANY 0UL
#define MEMF_CLEAR (1UL<<16)
struct FileInfoBlock { LONG fib_DiskKey; LONG fib_DirEntryType; char fib_FileName[108]; LONG fib_Protection; LONG fib_EntryType; LONG fib_Size; };
#define ACCESS_READ -2
#define MODE_OLDFILE 1005
#define MODE_NEWFILE 1006
#define OFFSET_BEGINNING -1
#define OFFSET_END 1
#define DOS_FIB 2
#define SYS_Dummy (TAG_USER + 32)
#define SYS_Input (SYS_Dummy + 1)
#define SYS_Output (SYS_Dummy + 2)
#define SYS_Asynch (SYS_Dummy + 3)
struct TextAttr { STRPTR ta_Name; UWORD ta_YSize; UBYTE ta_Style; UBYTE ta_Flags; };
struct TextFont { struct Message tf_Message; UWORD tf_YSize; };
struct RastPort { struct TextFont *Font; };
struct Gadget { struct Gadget *NextGadget; WORD LeftEdge, TopEdge, Width, Height; UWORD Flags; UWORD Activation; UWORD GadgetType; APTR GadgetRender; APTR SelectRender; APTR GadgetText; LONG MutualExclude; APTR SpecialInfo; UWORD GadgetID; APTR UserData; };
struct Requester { int dummy; };
struct Screen { struct Screen *NextScreen; BYTE WBorTop; struct TextAttr *Font; };
struct Window { struct Window *NextWindow; WORD LeftEdge; BYTE BorderLeft, BorderTop; struct RastPort *RPort; struct MsgPort *UserPort; struct Screen *WScreen; };
struct NewWindow { int dummy; };
struct IntuiMessage { struct Message ExecMessage; ULONG Class; UWORD Code; UWORD Qualifier; APTR IAddress; };
struct EasyStruct { ULONG es_StructSize; ULONG es_Flags; CONST_STRPTR es_Title; CONST_STRPTR es_TextFormat; CONST_STRPTR es_GadgetFormat; };
#define IDCMP_CLOSEWINDOW 0x200UL
#define IDCMP_REFRESHWINDOW 0x4UL
#define IDCMP_ACTIVEWINDOW 0x40000UL
#define IDCMP_GADGETUP 0x40UL
#define IDCMP_GADGETDOWN 0x20UL
#define IDCMP_MOUSEMOVE 0x10UL
#define IDCMP_INTUITICKS 0x400000UL
#define IDCMP_MOUSEBUTTONS 0x8UL
#define WFLG_DRAGBAR 0x2UL
#define WFLG_DEPTHGADGET 0x4UL
#define WFLG_CLOSEGADGET 0x8UL
#define WFLG_ACTIVATE 0x1000UL
#define WA_Dummy (TAG_USER + 99)
#define WA_Left (WA_Dummy + 1)
#define WA_Top (WA_Dummy + 2)
#define WA_IDCMP (WA_Dummy + 7)
#define WA_Flags (WA_Dummy + 8)
#define WA_Gadgets (WA_Dummy + 9)
#define WA_Title (WA_Dummy + 11)
#define WA_InnerWidth (WA_Dummy + 19)
#define WA_InnerHeight (WA_Dummy + 20)
#define WA_PubScreen (WA_Dummy + 22)
#define WA_BusyPointer (WA_Dummy + 0x35)
#define WA_AutoAdjust (WA_Dummy + 0x2D)
#define GA_Dummy (TAG_USER + 0x30000)
#define GA_Disabled (GA_Dummy + 14)
#define GT_TagBase (TAG_USER + 0x80000)
#define GTCB_Checked (GT_TagBase + 4)
#define GTCY_Labels (GT_TagBase + 14)
#define GTCY_Active (GT_TagBase + 15)
#define GTST_String (GT_TagBase + 45)
#define GTST_MaxChars (GT_TagBase + 46)
#define GTIN_Number (GT_TagBase + 47)
#define GTIN_MaxChars (GT_TagBase + 48)
#define BUTTON_KIND 1
#define CHECKBOX_KIND 2
#define INTEGER_KIND 3
#define STRING_KIND 12
#define CYCLE_KIND 7
#define PLACETEXT_LEFT 0x1
#define BUTTONIDCMP (IDCMP_GADGETUP)
#define CHECKBOXIDCMP (IDCMP_GADGETUP)
#define INTEGERIDCMP (IDCMP_GADGETUP)
#define STRINGIDCMP (IDCMP_GADGETUP)
#define CYCLEIDCMP (IDCMP_GADGETUP)
struct NewGadget { WORD ng_LeftEdge, ng_TopEdge; WORD ng_Width, ng_Height; CONST_STRPTR ng_GadgetText; struct TextAttr *ng_TextAttr; UWORD ng_GadgetID; ULONG ng_Flags; APTR ng_VisualInfo; APTR ng_UserData; };
struct FileRequester { APTR fr_Reserved0[4]; STRPTR fr_File; STRPTR fr_Drawer; };
#define ASL_FileRequest 0
#define ASL_TB (TAG_USER + 0x80000)
#define ASLFR_Window (ASL_TB + 2)
#define ASLFR_TitleText (ASL_TB + 1)
#define ASLFR_InitialFile (ASL_TB + 8)
#define ASLFR_InitialDrawer (ASL_TB + 9)
#define ASLFR_InitialPattern (ASL_TB + 10)
#define ASLFR_DoPatterns (ASL_TB + 50)
#define ASLFR_RejectIcons (ASL_TB + 60)
#define ASLFR_SleepWindow (ASL_TB + 43)
struct WBArg { BPTR wa_Lock; STRPTR wa_Name; };
struct WBStartup { struct Message sm_Message; struct MsgPort *sm_Process; BPTR sm_Segment; LONG sm_NumArgs; char *sm_ToolWindow; struct WBArg *sm_ArgList; };
struct DiskObject { UWORD do_Magic; UWORD do_Version; STRPTR *do_ToolTypes; LONG do_StackSize; };
struct StringInfo { UBYTE *Buffer; UBYTE *UndoBuffer; WORD BufferPos; WORD MaxChars; LONG LongInt; };
/* exec */
struct Task *FindTask(CONST_STRPTR); struct Library *OpenLibrary(CONST_STRPTR, ULONG); void CloseLibrary(struct Library *);
APTR AllocVec(ULONG, ULONG); void FreeVec(APTR); struct Message *WaitPort(struct MsgPort *);
/* dos */
BPTR Lock(CONST_STRPTR, LONG); void UnLock(BPTR); LONG Examine(BPTR, struct FileInfoBlock *);
APTR AllocDosObject(ULONG, const struct TagItem *); void FreeDosObject(ULONG, APTR);
LONG NameFromLock(BPTR, STRPTR, LONG); BPTR Open(CONST_STRPTR, LONG); LONG Close(BPTR);
LONG Seek(BPTR, LONG, LONG); LONG Read(BPTR, APTR, LONG); LONG FPrintf(BPTR, CONST_STRPTR, ...);
LONG SystemTags(CONST_STRPTR, ULONG, ...); BOOL GetProgramName(STRPTR, LONG);
STRPTR FilePart(CONST_STRPTR); LONG DeleteFile(CONST_STRPTR); STRPTR PathPart(CONST_STRPTR); BOOL AddPart(STRPTR, CONST_STRPTR, ULONG);
/* intuition */
struct Screen *LockPubScreen(CONST_STRPTR); void UnlockPubScreen(CONST_STRPTR, struct Screen *);
struct Window *OpenWindowTags(const struct NewWindow *, ULONG, ...); void CloseWindow(struct Window *);
void DisplayBeep(struct Screen *); LONG EasyRequest(struct Window *, const struct EasyStruct *, ULONG *, ...);
void SetWindowPointer(struct Window *, ULONG, ...);
/* gadtools */
struct Gadget *CreateContext(struct Gadget **); struct Gadget *CreateGadget(ULONG, struct Gadget *, const struct NewGadget *, ULONG, ...);
void FreeGadgets(struct Gadget *); APTR GetVisualInfo(struct Screen *, ULONG, ...); void FreeVisualInfo(APTR);
void GT_SetGadgetAttrs(struct Gadget *, struct Window *, struct Requester *, ULONG, ...);
LONG GT_GetGadgetAttrs(struct Gadget *, struct Window *, struct Requester *, ULONG, ...);
struct IntuiMessage *GT_GetIMsg(struct MsgPort *); void GT_ReplyIMsg(struct IntuiMessage *);
void GT_RefreshWindow(struct Window *, struct Requester *); void GT_BeginRefresh(struct Window *); void GT_EndRefresh(struct Window *, LONG);
/* graphics */
struct TextFont *OpenFont(struct TextAttr *); void CloseFont(struct TextFont *); LONG SetFont(struct RastPort *, struct TextFont *);
void SetAPen(struct RastPort *, ULONG); void RectFill(struct RastPort *, LONG, LONG, LONG, LONG);
void Move(struct RastPort *, LONG, LONG); LONG Text(struct RastPort *, CONST_STRPTR, ULONG);
/* asl */
APTR AllocAslRequestTags(ULONG, ULONG, ...); BOOL AslRequestTags(APTR, ULONG, ...); void FreeAslRequest(APTR);
/* icon */
struct DiskObject *GetDiskObject(CONST_STRPTR); BOOL PutDiskObject(CONST_STRPTR, const struct DiskObject *);
void FreeDiskObject(struct DiskObject *); struct DiskObject *GetDefDiskObject(LONG);
#define WBTOOL 3
STRPTR FindToolType(CONST_STRPTR *, CONST_STRPTR);
/* pulled in by the real proto/icon.h (datatypes/datatypes.h): names a
   program must not reuse */
#define MAKE_ID(a,b,c,d) ((ULONG)(a)<<24|(ULONG)(b)<<16|(ULONG)(c)<<8|(ULONG)(d))
#define GID_SYSTEM MAKE_ID('s','y','s','t')
#define GID_TEXT MAKE_ID('t','e','x','t')
#define GID_DOCUMENT MAKE_ID('d','o','c','u')
#define GID_SOUND MAKE_ID('s','o','u','n')
#define GID_INSTRUMENT MAKE_ID('i','n','s','t')
#define GID_MUSIC MAKE_ID('m','u','s','i')
#define GID_PICTURE MAKE_ID('p','i','c','t')
#define GID_ANIMATION MAKE_ID('a','n','i','m')
#define GID_MOVIE MAKE_ID('m','o','v','i')
#define CMD_INVALID 0
#define CMD_RESET 1
#define CMD_READ 2
#define CMD_WRITE 3
#endif
