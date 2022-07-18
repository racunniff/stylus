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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <setjmp.h>
#include <math.h>

#include "trace.h"
#include "image.h"
#include "command.h"
#include "system.h"
#include "request.h"
#include "interface.h"

#define stricmp strcasecmp
#define strnicmp strncasecmp

/* Defines for kickstart versions */
#define VERSION_2_0     36L
#define VERSION_3_0     39L


/* Structure for centerline tracing */
struct PolyHole {
    float
        *Poly;
    struct PolyHole
        *Prev, *Next;
    unsigned short
        NumPoly;
    unsigned char
        Color,
        IsHole;
};

extern InputHandler
    GIFhandler,
    ILBMhandler,
    TIFFhandler;

extern int
    ServerMode,
    Quitting,
    argc;
extern char
    **argv;

extern float
    LineFit,
    CurveFit,
    BreakAngle,
    MinObjSize;
extern int
    Connect8,
    Preview,
    Smoothing,  /* 0 = none, 1 = lines only, 2 = curves */
    TraceLines,
    TraceObjs,
    TraceHoles,
    NumUser;

extern char
    *UserMenu[];
extern long
    CmdLength,          /* 0 = integer, > 0 = string */
    CmdRes;

#define MAX_IMAGE       1               /* Number of images allowed */

extern Image
    ImageList[],
    UndoImage,
    *Img;
extern int
    UndoEnabled,
    UndoLeft, UndoTop,
    UndoWidth, UndoHeight;

extern long
    CurrBrowse;

extern int
    ImageSaved,
    NeedRefresh,
    SysVers;

extern unsigned char
    IsThin[];
extern unsigned char
    DefaultPalette[],
    *CurrRast;

extern char
    StartupName[],
    StartupPath[];

extern char
    Copyright[];

/* Painting parameters */
#define PAINT_BRUSH     0
#define PAINT_FLOOD     1
#define PAINT_RECT      2
#define PAINT_LINE      3
#define PAINT_BOUNDS    4
#define PAINT_POLYGON   5

/* Paint cursor types */
#define CURS_NONE       0       /* No cursor */
#define CURS_CROSS      1       /* Screen-size crosshairs */
#define CURS_RECT       2       /* Rectangle from first point */
#define CURS_BOX        3       /* Box around cursor */
#define CURS_LINE       4       /* Line from first point */
#define CURS_PAINT      5       /* Rectangle around cursor */

extern unsigned short __attribute__((chip))
    FillPats[256][64];

extern int
    HelpCmd,                    /* What to get help on... */
    PicX, PicY,                 /* Current position */
    XZoom, YZoom,               /* Zoom values */
    PaintFloodType,             /* Bounded = 0, Region = 1 */
    PaintFloodDelta,            /* Used with PaintFloodType = 1 */
    PaintCmd,                   /* Current paint command */
    PaintSize,                  /* Size of the current brush */
    PaintColor0,                /* Color for channel 0 */
    PaintColor1,                /* Color for channel 1 */
    PaintColor2;                /* Color for channel 2 */

struct OutMod {
/* Output routines */
    int
        (*Begin)( int, int, float ),
        (*Write)( float *, int ),
        (*End)( void ),
        (*Init)( Image *, char * ),
        (*Term)( void );
};

extern struct OutMod
    PrimMod,
    SecMod,
    DR2Dmod,
    AImod,
    PrevMod;

/* Put this at the end because it refers to structures defined in here */
#include "proto.h"

/*** EOF globals.h ***/
