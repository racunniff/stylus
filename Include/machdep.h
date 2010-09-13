/* Machine-dependant header */
#undef NULL
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>

#include <include3:clib/all_protos.h>

#include <libraries/dos.h>
#include <libraries/dosextens.h>

#define	FCHARS		256
#define MAXPATH		256

typedef struct {
    int
	X, Y, W, H;			/* Window position/size */
    short
	*FillBits,			/* The bitmaps for the color fills */
	*LineBits;			/* The bitmaps for the bitmap fills */
    struct Window
	*MyWindow;			/* From OpenWindow() */
    struct RastPort
	*MyScreen;			/* MyWindow->RPort */
    struct PropInfo
	HorizInfo,			/* Info block for horizontal slider */
	VertInfo;			/* Info block for vertical slider */
    struct Image
	HorizImage,			/* Image for horizontal slider */
	VertImage;			/* Image for vertical slider */
    struct Gadget
	LeftGadget, RightGadget,	/* Left/right arrow gadgets */
	UpGadget, DownGadget,		/* Up/down arrow gadgets */
	HorizGadget,			/* Horizontal slider */
	VertGadget;			/* Vertical slider */
} MachDep;


extern struct MsgPort
    PV_Port,
    *RexxPort,
    *MyMsgPort;
extern struct Process
    *DrawProcess;
extern APTR
    OldWindowPtr;
extern struct TextAttr
    ScrFont;
extern struct TextFont
    *WindowFont;

extern struct IntuitionBase
    *IntuitionBase;
extern struct GfxBase
    *GfxBase;
extern struct ViewPort
    *MyView;
extern struct Screen
    *MyIntScr;
extern struct Window
    *ReqWindow,
    *GadWindow,
    *StatusWindow,
    *CoordWindow;
extern struct NewWindow
    NewWin,
    NewGadWin;

extern WORD
    *Images[],				/* Icon images			*/
    *FillPats[];			/* Fill pattern			*/

extern struct Menu
    *MenuBar;

extern WORD
    *AreaBuffer,
    *Render;
extern struct TmpRas
    MyTmpRas;
extern struct AreaInfo
    MyAreaInfo;
extern int
    Highlighting;

extern struct MsgPort
    ReplyPort;
extern float
    CurrX, CurrY;
extern int
    EFlags,
    EchoType;
extern FILE
    *EventFile;
extern int
    FlushMoves;
extern char
    *ImportDrivers[],
    ImportPath[],
    *ExportDrivers[],
    ExportPath[];

#define	DP_SIZE	4	/* Size of a dither plane, in words */
#define	DP_FACT	-2	/* Power of two of above */
#define	LP_SIZE	16	/* Size of a line pattern, in words */
#define	LP_FACT	4	/* Power of two of above */

#include "preferences.h"

/*** EOF globals.h ***/
