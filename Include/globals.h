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
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#include <setjmp.h>
#include <math.h>

#ifndef PVMATH_H_INCLUDED
#       include "pvmath.h"
#endif

#include "machdep.h"

#include "viewport.h"

#ifndef INDICATOR
#       define INDICATOR        0xFFFFFFFFL
#endif

#include "font.h"

#include "screen.h"
#include "object.h"
#include "request.h"
#include "command.h"
#include "driver.h"
#include "vp_list.h"

/* Locator echo types */
#define LOC_NONE        0               /* No echo */
#define LOC_LINE        1               /* Line from X1,Y1 to curr */
#define LOC_BOX         2               /* Box from X1,Y1 to curr */
#define LOC_2LINE       3               /* Line from X1,Y1 to curr to X2,Y2 */
#define LOC_ROT         4               /* Rotating objects [box] */
#define LOC_SIZE        5               /* Non-proportional sizing */
#define LOC_HSIZE       6               /* Horizontal sizing */
#define LOC_VSIZE       7               /* Vertical sizing */
#define LOC_PSIZE       8               /* Proportional sizing */
#define LOC_MOVE        9               /* Moving box */
#define LOC_ANCH        10              /* Moving an anchor between 2 splines */
#define LOC_POINT       11              /* Moving a point on a polygon */
#define LOC_CHAR        12              /* Text character (moving box) */
#define LOC_BEZ12       13              /* Moving points #1 and #2 */
#define LOC_BEZ2        14              /* Moving point #3 */
#define LOC_POLY        15              /* Scaled polygon */
#define LOC_PPOLY       16              /* Proportional polygon */
#define LOC_CURVE       17              /* Move anchor + control points */
#define LOC_SKEW        18              /* Skewed object [box] */
#define LOC_MIRROR      19              /* Mirrored object [box] */

/* Resize flags */
#define SIZE_HORIZ      0x0001          /* Size in the horizontal direction */
#define SIZE_VERT       0x0002          /* Size in the vertical direction */
#define SIZE_PROP       0x0004          /* Size proporitionally */
#define SIZE_NUM        0x0008          /* Size numerically */

/* Rotate types */
#define ROT_FREE        0x0001          /* Freehand rotation */
#define ROT_INCR        0x0002          /* Incremental rotation (by an angle) */
#define ROT_FIXED       0x0003          /* Fixed rotation (by an angle) */
#define ROT_MASK        0x0003          /* Mask to get at above */

/* Flags for both */
#define FROM_MASK       0x0300          /* Mask for FROM flags */
#define FROM_CORNER     0x0000          /* Scale/rotate from UL corner */
#define FROM_CENTER     0x0100          /* Scale/rotate from object center */
#define FROM_POINT      0x0200          /* Scale/rotate from given point */
#define FROM_SELECT     0x0300          /* Scale/rotate from selected point */
#define CLONE_OBJ       0x0400          /* Clone the object before scale/rotate */

/* Alignment flags passed back and forth */
#define ALIGN_UL        1
#define ALIGN_UR        2
#define ALIGN_LL        3
#define ALIGN_LR        4
#define ALIGN_CENTER    5
#define ALIGN_ALL       6

/* Page types */
#define PT_STANDARD     0
#define PT_LEGAL        1
#define PT_B4           2
#define PT_B5           3
#define PT_CUSTOM       4
#define PT_A3           5
#define PT_A4           6
#define PT_A5           7
#define PT_MASK         0x7F
#define PT_PORTRAIT     0x80

/* Unit types */
#define U_INCH          0
#define U_CM            1
#define U_PICA          2


#define G_FORMAT        "%-8.6g"

/* Event types */
#define MOUSE_CLICK     1
#define MOUSE_MOVE      2
#define MENU_PICK       3
#define GADGET_PICK     4
#define DOUBLE_CLICK    5
#define DOUBLE_GADGET   6
#define RESIZE          7
#define SHIFT_CLICK     8
#define MOUSE_RELEASE   9
#define ALT_CLICK       10
#define SHIFT_MOVE      11
#define ALT_MOVE        12
#define CANCEL          13
#define REFRESH         14
#define ACCEPT          15
#define BACKSPACE       16
#define SHIFT_RELEASE   17
#define ALT_RELEASE     18

/* WYSIWYG modes */
#define WYSIWYG_WIRE    0
#define WYSIWYG_FILL    1
#define WYSIWYG_PATT    2
#define WYSIWYG_GRAD    3

/* Number of layers */
#define NUM_LAYR        256

/* Number of colors */
#define NUM_RGB         Proj->NumColors
#define PROJ_MAX_COLORS 256             /* Temp until we really fix it... */

/* RTG modes */
#define RTG_MODE_AGA    0
#define RTG_MODE_P96    1
#define RTG_MODE_CGFX   2

/* Number of O-O fill patterns */
#define NUM_PATT        32

/* Layer flags */
#define LF_ACTIVE       0x01            /* Layer is active for editing */
#define LF_DISPLAYED    0x02            /* Layer is displayed */

#define SOBJECT(P,S)    ((P)->LayerList[(S)->SL_Object->OL_Header.OH_Layer])
#define SLAST(P,S)      ((P)->LastList[(S)->SL_Object->OL_Header.OH_Layer])

struct PointSel {
    ObjectList
        Obj;                            /* Object in which point is selected */
    int
        Point;                          /* Point selected */
    struct PointSel
        *Next;                          /* Next point selected */
};


/* Type we use for trapping */
typedef unsigned short
    TRAP_TYPE;
#define TRAP_MUL        1000            /* 0 to 65.535 point trapping */

/* Structure of a project */
typedef struct _proj {
    int
        Paper,                          /* The drawing area             */
        Saved,                          /* Is the project saved?        */
        PageType,                       /* PT_*, above                  */
        Units,                          /* U_*, above                   */
        DMinX,                          /* Drawing area minimum X       */
        DMinY,                          /* Drawing area minimum Y       */
        DMaxX,                          /* Drawing area maximum X       */
        DMaxY,                          /* Drawing area maximum Y       */
        GridOn,                         /* Is the grid on?              */
        GridDisp,                       /* Is the grid displayed?       */
        ShowRulers,                     /* Show rulers?                 */
        MajorDivs,                      /* # of major ruler divisions   */
        MinorDivs,                      /* # of minor ruler divisions   */
        NumColors,                      /* Number of colors in project  */
        MaxColors,                      /* Number of colors allocated   */
        CurrLayer,                      /* Current layer for editing    */
        NumLayers,                      /* Number of layers in project  */
        MaxLayers;                      /* Number of layers allocated   */
    char
        **LayerNames;                   /* 16-char names of layers      */
    unsigned char
        *LayerFlags;                    /* Combination of LF_*,above    */
    char
        FileName[ FCHARS + 1 ],         /* Name of the project          */
        DirName[ MAXPATH ];             /* Directory where found        */
    unsigned char
        (*ColorMap)[4],                 /* The (software) color map */
        *LineColors;                    /* The closest hardware colors */
    unsigned char
        PattChanged[NUM_PATT];          /* Have the OO fill patts changed? */
    ObjectList
        LinePatts[NUM_PATT];            /* The actual OO fill patterns */
    float
        P_XMIN, P_YMIN,                 /* Paper absolute bounds        */
        P_XMAX, P_YMAX,
        PlotMinX, PlotMinY,             /* Plot bounds                  */
        PlotMaxX, PlotMaxY,
        RulerX, RulerY,                 /* Current tracking pos. on ruler */
        LabelDist,                      /* Distance between ruler labs  */
        GridSize,                       /* The size of the grid         */
        PaperMinX,                      /* The minimum X value of Paper */
        PaperMinY,                      /* The minimum Y value of Paper */
        PaperMaxX,                      /* The maximum X value of Paper */
        PaperMaxY;                      /* The maximum Y value of Paper */
    Driver
        Drv;                            /* The screen driver            */
    MachDep
        MD;                             /* Machine-dependant variables  */
    ObjectList
        *LayerList,                     /* Objects in the project       */
        *LastList;                      /* Tail of the object lists     */
    SelectList
        Magnets,                        /* The magnetized object        */
        LastMagnet,                     /* Tail of the magnet list      */
        Selected,                       /* Selected objects             */
        LastSelect;                     /* Tail of the select list      */
    UndoList
        UndoStack,                      /* Stack of things to undo      */
        CurrUndo,                       /* Pointer into stack           */
        RedoAction;                     /* Thing to redo                */
    struct _proj
        *NextProject;                   /* The next project in the list */
    struct PointSel
        *Points;                        /* Selected points              */
    GradFill
        **Grads;                        /* The gradient fills           */
    int
        NumGrads;                       /* How many gradients           */
    char
        **ColorNames;                   /* The list of color names      */
    TRAP_TYPE
        *Trapping;                      /* Trapping amounts, per color  */
} Project;

#include "proto.h"

/* Macros to access the acceleration tables */
#define ACCEL(t)        Accel[(int)((t)*1024.+.5)]
#define DECEL(t)        Decel[(int)((t)*1024.+.5)]
#define SINE(t)         Sine[(int)((t)*1024.+.5)]
#define ARCSINE(t)      ArcSine[(int)((t)*1024.+.5)]

/* Program global variables */
extern ObjectList
    PolyObj;                            /* The polygon being edited     */
extern Project
    *Proj,                              /* The current project          */
    *ProjList;                          /* The list of projects         */
extern float
    CurveFlat,                          /* Current flatness, in vp coords */
    vp_Dashes[][4],                     /* List of dash patterns        */
    *UserData,                          /* User data for GETUSERDATA    */
    PageSizes[],                        /* ... CM                       */
    AnchorX, AnchorY,                   /* Point at which to anchor loc.*/
    AnchorX1, AnchorY1,
    AnchorX2, AnchorY2,
    *AnchPoly,                          /* Polygon for LOC_BEZ, etc.    */
    RotAngle,                           /* Angle for rotation           */
    SizeFactor,                         /* Size for scaling             */
    SizePX, SizePY,                     /* Position for scaling         */
    RotPX, RotPY,                       /* Position for rotating        */
    Angle1, Angle2,                     /* Angles for arcs              */
    Accel[], Decel[], Sine[], ArcSine[],/* Acceleration tables */
    Repeat;                             /* Repeat factor for '[' etc    */
extern int
    SaveIcons,                          /* Save icons with file?        */
    AmigaGuideBit,                      /* Amiga guide msg port bit     */
    StickyTools,                        /* Editing tools sticky?        */
    WantRulers,                         /* Want rulers on new projs?    */
    SplinePixels,                       /* Pixel closeness              */
    NumInterp,                          /* Number of intermediate chords */
    CheckTextBounds,                    /* Check text boundaries?       */
    vp_NumDashes[],                     /* List of dash pattern lengths */
    WriteDefs,                          /* Write project defaults?      */
    WriteBBox,                          /* Write bounding box info?     */
    PPRFsize,                           /* Size of the PPRF buffer      */
    ChangeDefs,                         /* Change project defaults on read? */
    FastEdit,                           /* Quick editting, no WYSIWYG   */
    NumAnchPoly,                        /* Number of points in AnchPoly */
    PointAnchPoly,                      /* Which point we're moving     */
    NumUserData,                        /* More data for GETUSERDATA    */
    UserEcho, UserMin, UserMax,         /* Data for GETUSERDATA         */
    TextPointSize,                      /* Size of text, in points      */
    WYSIWYG,                            /* Are we in this mode?         */
    ScaleLineWeights,                   /* Scale line weights?          */
    UndoStackDepth,                     /* Depth of undo stack          */
    DoSquare,                           /* Proportional rects?          */
    DoCircle,                           /* Proportional ellipses?       */
    RotType,                            /* Type of rotation             */
    SizeType,                           /* Type of resizing             */
    EllipseType,                        /* FROM_CENTER or FROM_CORNER   */
    RegularType,                        /* FROM_CENTER or FROM_CORNER   */
    NumSides,                           /* Number of sides of regular poly */
    Monochrome,                         /* Are we gray-scale?           */
    Snoozing,                           /* Are we snoozing?             */
    Gravity,                            /* Gravity factor               */
    Closeness,                          /* How close to fit curves      */
    BreakAngle,                         /* Don't smooth across this angle */
    DoSelectNew,                        /* Select newly created objects? */
    NoCancel,                           /* Don't allow cancel of redraw */
    DoDither,                           /* Dither colors?               */
    UseWorkBench,                       /* Use the workbench?           */
    Depth,                              /* The depth of the screen      */
    NumColor,                           /* The number of colors         */
    STATIC_RGB,                         /* Weird holdover from old days */
    FG_COLOR,                           /* The current foreground       */
    BG_COLOR,                           /* The current background       */
    BACKFILL,                           /* Backfill color               */
    RGB_PEN,                            /* Pen number for RGB color pens */
    RtgMode,                            /* What RTG mode are we using?  */
    CurrGadget,                         /* The current gadget being used */
    GadgetStack[],                      /* The above, saved             */
    GadgetSP,                                   /* Pointer into above   */
    Done,                               /* Are we done?                 */
    DoBezier,                           /* Are we drawing a bezier seg? */
    YMag,                               /* Y magnification              */
    XMag,                               /* X magnification (1 or 2)     */
    MaxX,                               /* Width of screen              */
    MaxY,                               /* Height of screen             */
    NumAreaBuff,                        /* Number of vectors in area buff */
    NumUser;                            /* Number of user menu entries  */
extern char
    PPRFstrings[],                      /* Array of PPRF strings        */
    *UserMacro,                         /* Rexx macro to call when done */
    *CancelMacro,                       /* Rexx macro to call when cancelled */
    *RxIcon,                            /* Rexx macro to call with icon */
    *UserMenu[],                        /* Rexx macro to call with menu */
    ExtrnCmd[],                         /* Rexx macro being built for xtrn */
    Copyright[],
    FontName[],
    FontDir[];
extern ObjectHeader
    TextModes,                          /* Current text modes           */
    ObjectModes;                        /* Current drawing modes        */
extern ProjFont
    FontsUsed,
    CurrFont;

/* Screen mode stuff */
extern long
    ScreenMode,
    ScreenWidth,
    ScreenHeight,
    ScreenPlanes,
    ScreenOScan,
    ScreenScroll,
    ScreenShades;

extern unsigned char
    IndexMap[],                         /* Remap colors quickly */
    CMap[];                             /* The (hardware) color map */

/* Stuff for WYSIWYG */
extern int
    DoingClipPath;
extern struct RastPort 
    ClipRP,
    TempRP;

/* The standard stuff (from default.c) */
extern ObjectList
    StdLinePatts[];                     /* The OO fill patterns         */
extern unsigned char
    StdFillPats[][10],                  /* The bitmap fill patterns     */
    StdColorMap[][4];                   /* The color map                */

extern char
    StartupName[],                      /* Which file to startup        */
    DefaultFont[],                      /* Default font name            */
    InputName[],                        /* The input file name          */
    OutputName[],                       /* The output file name         */
    ClipName[];                         /* The name of the clipboard    */

extern jmp_buf
    reopen_buf;
extern Project
    ProjProto;
extern int
    SplinePixels,
    NumInterp;


/*** EOF globals.h ***/
