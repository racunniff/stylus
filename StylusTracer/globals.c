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
#include "globals.h"

long
    CurrBrowse = CMD_SHOWCOLOR;
int
    argc;
char
    **argv;
float
    LineFit = 2.0,
    CurveFit = 2.0,
    BreakAngle = 60,
    MinObjSize = 1.5;
int
    ImageSaved,
    HelpCmd = 0,
    Quitting = 0,
    ServerMode = 0,
    Connect8 = 1,
    Preview = 0,
    Smoothing = 2,
    TraceObjs = 1,
    TraceLines = 1,
    TraceHoles = 1,
    NumUser;
char
    *UserMenu[64];
long
    CmdLength,
    CmdRes;
static char
    *OK = "OK",
    ErrBuf[256];

Image
    ImageList[MAX_IMAGE] = { { 0, 0, 0, 0, 0, IMG_UNDEF } },
    UndoImage,
    *Img = ImageList;
int
    UndoEnabled,
    UndoLeft, UndoTop,
    UndoWidth, UndoHeight;

struct RastPort
    TempRP;
struct BitMap
    TempBM;
struct Window
    *Win;
struct Screen
    *Scr;
struct Menu
    *MenuBar;
struct IntuitionBase
    *IntuitionBase;
struct GfxBase
    *GfxBase;
struct Library
    *RexxSysBase;
struct Library
    *CyberGfxBase;
struct Library
    *P96Base;
struct MsgPort
    ReplyPort,
    AV_Port;
int
    NeedRefresh,
    SysVers;

unsigned char
    DefaultPalette[] = {
        0xAA, 0xAA, 0xAA,
        0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF,
        0x66, 0x88, 0xBB,
    },
    *CurrRast;

char
    StartupName[256] = "StylusTracer.strx",
    StartupPath[512];

unsigned long
    ScreenMode = INVALID_ID;
int
    ScreenWidth = 320, ScreenHeight = 200,
    ScreenShades,
    ScreenOScan = OSCAN_TEXT,
    DoAutoScroll = 0,
    DoDither = 1,
    GrayDepth = 5,
    HamMode = 0,
    CgfxMode = 0,
    P96Mode = 0,
    XMag = 1, YMag = 1,
    DisplayLeft, DisplayTop,
    DisplayWidth, DisplayHeight;
struct Screen
    *MyIntScr = 0;
struct Window
    *MyIntWin = 0;

unsigned short __attribute__((chip))
    FillPats[256][64];

int
    PicX, PicY,
    XZoom = 1, YZoom = 1,
    PaintFloodType = 0,
    PaintFloodDelta = 0,
    PaintCmd = PAINT_BRUSH,
    PaintSize = 1,
    PaintColor0 = 0,
    PaintColor1 = 0,
    PaintColor2 = 0;

struct OutMod
    PrimMod,
    SecMod;

/*** EOF globals.c ***/
