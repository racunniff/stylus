#include <exec/types.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/displayinfo.h>
/*#include <clib/all_protos.h>*/
#include <rexx/storage.h>
#include <rexx/rxslib.h>
#include <libraries/dos.h>
/*#include <ios1.h>*/

extern struct Window
    *Win;
extern struct Screen
    *Scr;
extern struct Menu
    *MenuBar;
extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;
extern struct IntuitionBase
    *IntuitionBase;
extern struct GfxBase
    *GfxBase;
extern struct MsgPort
    AV_Port,
    ReplyPort;
extern struct Library
    *RexxSysBase;
extern struct MsgPort
    AV_Port,
    ReplyPort;
extern struct RastPort
    TempRP;
extern struct BitMap
    TempBM;

#ifdef AMIGA
#	include <exec/memory.h>
#	define	ALLOC(Size)	AllocMem( Size, MEMF_PUBLIC )
#	define	FREE(Buf,Size)	FreeMem( Buf, Size )
#else
#	define	ALLOC(Size)	malloc( Size )
#	define	FREE(Buf,Size)	free( Buf )
#endif

extern unsigned long
    ScreenMode;				/* User-selected Screen modeID */

extern int
    ScreenWidth, ScreenHeight,		/* User-selected screen size */
    ScreenShades,			/* Color resolution of screen */
    ScreenOScan,			/* Overscan prefs of screen */
    DoAutoScroll,			/* Almost always true :-) */
    DoDither,				/* True if dithering */
    GrayDepth,				/* Desired screen depth */
    HamMode,				/* True if HAM screen */
    XMag, YMag,				/* Icon scaling factors */
    DisplayLeft, DisplayTop,		/* Start of image display */
    DisplayWidth, DisplayHeight;	/* Size of image display */

/* Icon sizes */
#define	ICON_W	12
#define	ICON_H	12

/*** EOF system.h ***/
