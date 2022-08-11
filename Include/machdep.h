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
/* Machine-dependant header */
#undef NULL
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>

#include "all_protos.h"

#include <libraries/dos.h>
#include <libraries/dosextens.h>

#include <cybergraphx/cybergraphics.h>
#include <proto/Picasso96.h>

#define FCHARS          256
#define MAXPATH         256

typedef struct {
    int
        X, Y, W, H;                     /* Window position/size */
    short
        *FillBits,                      /* The bitmaps for the color fills */
        *LineBits;                      /* The bitmaps for the bitmap fills */
    struct Window
        *MyWindow;                      /* From OpenWindow() */
    struct RastPort
        *MyScreen;                      /* MyWindow->RPort */
    struct PropInfo
        HorizInfo,                      /* Info block for horizontal slider */
        VertInfo;                       /* Info block for vertical slider */
    struct Image
        HorizImage,                     /* Image for horizontal slider */
        VertImage;                      /* Image for vertical slider */
    struct Gadget
        LeftGadget, RightGadget,        /* Left/right arrow gadgets */
        UpGadget, DownGadget,           /* Up/down arrow gadgets */
        HorizGadget,                    /* Horizontal slider */
        VertGadget;                     /* Vertical slider */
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
    *Images[],                          /* Icon images                  */
    *FillPats[];                        /* Fill pattern                 */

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

#define DP_SIZE 4       /* Size of a dither plane, in words */
#define DP_FACT -2      /* Power of two of above */
#define LP_SIZE 16      /* Size of a line pattern, in words */
#define LP_FACT 4       /* Power of two of above */

#include "preferences.h"

/*** EOF globals.h ***/
