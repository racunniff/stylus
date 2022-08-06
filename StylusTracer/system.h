/*
 * Copyright (c) 2022 Ross Cunniff
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#include <exec/types.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/displayinfo.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/Picasso96.h>
#include "all_protos.h"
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
extern struct Library
    *P96Base;
extern struct Library
    *CyberGfxBase;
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
#       include <exec/memory.h>
#       define  ALLOC(Size)     AllocMem( Size, MEMF_PUBLIC )
#       define  FREE(Buf,Size)  FreeMem( Buf, Size )
#else
#       define  ALLOC(Size)     malloc( Size )
#       define  FREE(Buf,Size)  free( Buf )
#endif

extern unsigned long
    ScreenMode;                         /* User-selected Screen modeID */

extern int
    ScreenWidth, ScreenHeight,          /* User-selected screen size */
    ScreenShades,                       /* Color resolution of screen */
    ScreenOScan,                        /* Overscan prefs of screen */
    DoAutoScroll,                       /* Almost always true :-) */
    DoDither,                           /* True if dithering */
    GrayDepth,                          /* Desired screen depth */
    HamMode,                            /* True if HAM screen */
    RtgMode,                            /* True if running on an RTG screen */
    XMag, YMag,                         /* Icon scaling factors */
    DisplayLeft, DisplayTop,            /* Start of image display */
    DisplayWidth, DisplayHeight;        /* Size of image display */

/* Possible RTG modes */
#define RTG_MODE_AGA    0               /* Default AGA mode */
#define RTG_MODE_P96    1               /* Picasso96 */
#define RTG_MODE_CGFX   2               /* CyberGraphics */

/* Icon sizes */
#define ICON_W  12
#define ICON_H  12

/*** EOF system.h ***/
