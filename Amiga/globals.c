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
#include "raster.h"

#include <setjmp.h>
#include <workbench/workbench.h>
#include <ctype.h>

#ifndef M_PI
#       define  M_PI    3.141592653589
#endif

/* TBD: Add to include/proto.h */
int SearchCmap( int );

#define CPI     2.54
#define RGB_TO_I(r,g,b) ((77*r + 150*g + 28*b) / 255)

long
    SysVers;
float
    CurveFlat;
int
    SplinePixels = 16,
    NumInterp = 5,
    CheckTextBounds = 1;
float
    vp_Dashes[5][4] = {
        { 0., 0., 0., 0. },             /* E_NONE */
        { 0., 0., 0., 0. },             /* E_SOLID */
        { 3., 1., 0., 0. },             /* E_DASH */
        { 1., 1., 0., 0. },             /* E_DOT */
        { 3., 1., 1., 1. },             /* E_FANCY */
    };
int
    vp_NumDashes[5] = { 0, 0, 2, 2, 4 };

float
    PageSizes[] = {
        8.5,      11.0,                 /* Standard */
        8.5,      14.0,                 /* Legal */
        25.6/CPI, 36.4/CPI,             /* B4 */
        18.2/CPI, 25.7/CPI,             /* B5 */
        0.,       0.,                   /* (Custom) */
        29.7/CPI, 42.0/CPI,             /* A3 */
        21.0/CPI, 29.7/CPI,             /* A4 */
        14.8/CPI, 21.0/CPI,             /* A5 */
    };
float
    *UserData,                          /* Data for GETUSERDATA         */
    RotAngle = 15.,                     /* Angle for rotation           */
    SizeFactor = 1.,                    /* Size for scaling             */
    SizePX, SizePY,                     /* Position for scaling         */
    RotPX, RotPY,                       /* Position for rotating        */
    Repeat = -2.0,                      /* Repeat count for [ etc       */
    Angle1 = 0.0f, Angle2 = 0.0f;       /* Angles for arcs              */
int
    SaveIcons = 1,                      /* Save icons with files?       */
    StickyTools = 0,                    /* Sticky move/copy/rot/scale   */
    WantRulers = 1,                     /* Want rulers on by default?   */
    ChangeDefs,                         /* Change project defaults on read? */
    WriteDefs,                          /* Write project defaults?      */
    WriteBBox = 1,                      /* Write bounding box info?     */
    PPRFsize,                           /* Size of PPRFstrings          */
    EFlags = 0x00,                      /* 0x02 = next, 0x01 = last     */
    EchoType = LOC_NONE,                /* Current echo type            */
    Highlighting = 0,                   /* Are we highlighting a line?  */
    FastEdit = 0,                       /* Fast editing/no WYSIWYG      */
    NumAnchPoly,                        /* Number of points in AnchPoly */
    PointAnchPoly,                      /* Which point we're moving     */
    NumUserData,                        /* Size of UserData             */
    UserEcho, UserMin, UserMax,         /* Data for GETUSERDATA         */
    TextPointSize = 36,                 /* Size of text, in points      */
    WYSIWYG = WYSIWYG_WIRE,             /* What you See is What you Get */
    ScaleLineWeights = 0,               /* What do you think?           */
    UndoStackDepth = 1,                 /* Depth of undo stack          */
    DoSquare,                           /* Proportional rects?          */
    DoCircle,                           /* Proportional ellipses?       */
    RotType = ROT_FREE|FROM_CENTER,     /* Type of rotation             */
    SizeType = SIZE_HORIZ|SIZE_VERT|FROM_CENTER, /* Type of resizing            */
    EllipseType = FROM_CENTER,          /* How to draw ellipses         */
    RegularType = FROM_CENTER,          /* How to draw regualar polygons*/
    NumSides = 4,                       /* # of sides in polygon        */
    Monochrome = 0,                     /* Are we monochrome?           */
    Snoozing = 0,                       /* Are we snoozing?             */
    Gravity = 10,                       /* How strong gravity is        */
    Closeness = 5,                      /* How close to fit curves      */
    BreakAngle = 60,                    /* Where to break               */
    DoSelectNew = 1,                    /* Select newly created objects? */
    NoCancel = 0,                       /* Don't allow cancel of redraw */
    DoDither = 1,                       /* Should we dither colors?     */
    UseWorkBench = 0,                   /* Should we use the WB scr?    */
    Depth = 3,                          /* The depth of the screen      */
    NumColor = 8,                       /* The number of colors         */
    YMag = 1,                           /* Y magnification              */
    XMag = 2,                           /* X magnification              */
    STATIC_RGB = 256,                   /* Weird holdover from old days */
    FG_COLOR = 0,                       /* The current foreground       */
    BG_COLOR = 1,                       /* The current background       */
    BACKFILL = 3,                       /* The current backfill         */
    RGB_PEN = 4,                        /* Pen number for RGB fills     */
    RtgMode = RTG_MODE_AGA,             /* What RTG mode are we using?  */
    DPISet = 0,                         /* Were the DPI set?            */
    Xtpi = 1400, Ytpi = 1400,           /* Ticks per inch               */
    Xppi, Yppi,                         /* Pixels per inch              */
    CurrGadget = DM_BEZIER,             /* The current gadget           */
    GadgetStack[4],                     /* The above, saved             */
    GadgetSP,                                   /* Pointer into above   */
    Done,                               /* Are we done yet?             */
    DoBezier = 0,                       /* Don't draw B's               */
    NumAreaBuff = 600,                  /* Number of vectors in area buff */
    NumUser = 0;                        /* Number of user menu entries  */
float
    CurrX, CurrY,                       /* Current echo position        */
    *AnchPoly,                          /* For spline editing           */
    AnchorX,                            /* Point at which to anchor     */
    AnchorY,                            /*      locator.                */
    AnchorX1,
    AnchorY1,
    AnchorX2,
    AnchorY2;
ObjectList
    PolyObj;                            /* Current object being edited  */
ProjFont
    FontsUsed,                          /* List of fonts in use         */
    CurrFont;                           /* Current font selected        */
long
    ScreenMode = HIRESLACE_KEY,
    ScreenWidth = 640,
    ScreenHeight = 400,
    ScreenPlanes = 4,
    ScreenOScan = 1,
    ScreenScroll = 1,
    ScreenShades;

#define MAX_PPRF        256

#define MAX_DRIVER      16              /* Maximum # of drivers... */

int
    NumToolTypes;
char
    *ToolTypeArr[MAX_PPRF+1];
char
    *ProgName,                          /* Name of the program, from argv[0] */
    *ImportDrivers[MAX_DRIVER+1],       /* List of import drivers */
    ImportPath[MAXPATH],                /* Where we found above... */
    *ExportDrivers[MAX_DRIVER+1],       /* List of export drivers */
    ExportPath[MAXPATH],                /* Where we found above... */
    *UserMacro,                         /* Macro to call when user done */
    *CancelMacro,                       /* Macro to call when user cancel */
    *RxIcon,                            /* Rexx macro to call with icon */
    *UserMenu[64],                      /* Rexx macro to call with menu */
    FontName[ FCHARS + 1 ],
    FontDir[ MAXPATH ] = "PV_Type:",
    ExtrnCmd[ MAXPATH + 80 ],
    PPRFstrings[MAX_PPRF],              /* Project preferences */
    DefaultFont[ FCHARS + 1 ] = "Simple_Stroke";
float
    InitLineWeight;

jmp_buf
    reopen_buf;


unsigned char
    CMap[256*3],
    InverseMap[256],
    IndexMap[256];


/* WYSIWYG stuff */
struct RastPort
    ClipRP,                             /* The RastPort we're clipping to */
    TempRP;                             /* The RastPort we're rendering in */
struct BitMap
    ClipBM, *ClipBmPtr,                 /* Bitmaps for the above */
    TempBM, *TempBmPtr;
int
    DoingClipPath = 0;                  /* Are we clipping to a path? */

APTR
    OldWindowPtr;                       /* The old pr_WindowPtr         */
struct Menu
    *MenuBar;                           /* The menu bar                 */
Font
    *MyFont;                            /* The currently opened font    */
struct TextFont
    *WindowFont;
char
    InputName[ 80 ],                    /* The input file name          */
    OutputName[ 80 ],                   /* The output file name         */
    StartupName[ 257 ] = "ProVector.pvrx";      /* The startup routine  */

ObjectHeader
    TextModes = {
        O_TEXT, E_NONE, J_NONE, F_COLOR, 0, 0,
    },
    ObjectModes = {                     /* The current drawing modes    */
        O_C_BEZ, E_NONE, J_MITER, F_COLOR, 0, 0,        /* Styles */
        0,                                              /* Size */
        0,                                              /* Layer */
        0,/*0.25*0.01384*/                      /* Weight (0.25 pt) */
    };

struct Library
    *PvTextFieldBase;                   /* The textfield.gadget base    */
struct Library
    *IFFParseBase,                      /* The iffparse.library base    */
    *IconBase,                          /* The icon.library base        */
    *CyberGfxBase,                      /* For CyberGraphics            */
    *P96Base;                           /* For Picasso96                */

struct GfxBase
    *GfxBase;                           /* The graphics library base    */
struct IntuitionBase
    *IntuitionBase;                     /* The intuition library base   */
WORD
    *FillPats[2];                       /* The area fill pattern        */
struct ViewPort
    *MyView;                            /* The drawing viewport         */
struct Screen
    *MyIntScr;                          /* The intuition screen         */
struct Window
    *ReqWindow,                         /* The requestor window         */
    *GadWindow,                         /* The gadget window            */
    *StatusWindow,                      /* The status window            */
    *CoordWindow;
WORD
    *AreaBuffer,                        /* The buffer for area fills    */
    *Render;                            /* The rendering area for same  */
struct TmpRas
    MyTmpRas;                           /* The TmpRas for the same      */
struct AreaInfo
    MyAreaInfo;                         /* The AreaInfo for the same    */
struct MsgPort
    PV_Port,                            /* The ARexx port for ProVector */
    *RexxPort,                          /* The standard REXX port       */
    *MyMsgPort;                         /* The Intuition message port   */
struct TextAttr
    ScrFont = { "topaz.font", 8, FS_NORMAL, FPF_DESIGNED | FPF_ROMFONT };
struct Process
    *DrawProcess;

short
    ScrPens[] = { -1 };


#define GAD_FLAGS       (GADGETDOWN|GADGETUP|RAWKEY|VANILLAKEY|\
                        MENUPICK|IDCMP_MENUHELP|MOUSEMOVE|CLOSEWINDOW)

struct NewWindow
    NewGadWin = {
        0, 12, 101, 131, 0, 1,          /* BARDEP */
        GAD_FLAGS,
        ACTIVATE | WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE |
                NOCAREREFRESH | REPORTMOUSE | WFLG_NEWLOOKMENUS,
        NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0,
        CUSTOMSCREEN
    };
static struct Image
    IconImage;
static int
    AskResolution = 1,                  /* Ask the user for resolution? */
    ImageSize;
int
    MaxX = 640,                         /* The maximum X coord          */
    MaxY = 200;                         /* The maximum Y coord          */
Project
    *Proj,
    *ProjList;

static int compar(const void *a, const void *b)
{
    return stricmp(*(const char **)a, *(const char **)b);
}

static void FindProgs( char *Dir, char **Found )
{
    APTR
        OldWinPtr;
    BPTR
        DirLock;
    struct FileInfoBlock
        Block;
    char
        *fname;
    int
        len, n;

    n = 0;
    Found[0] = 0;

    OldWinPtr = DrawProcess->pr_WindowPtr;
    DrawProcess->pr_WindowPtr = (APTR)-1;
    DirLock = Lock( Dir, ACCESS_READ );
    DrawProcess->pr_WindowPtr = OldWinPtr;

    if( !DirLock ) {
        return;
    }

    if( !Examine( DirLock, &Block ) ) {
        UnLock( DirLock );
        return;
    }

    do {
        if( Block.fib_DirEntryType >= 0 )               continue;
        if( Block.fib_Protection & FIBF_EXECUTE )       continue;
        fname = Block.fib_FileName;
        len = strlen( fname );
        if( (len < 5) || (stricmp( fname + len - 5, ".info" ) != 0) ) {
            Found[n] = nalloc( len + 1 );
            strcpy( Found[n], fname );
            n++;
        }
    } while( (n < MAX_DRIVER) && ExNext( DirLock, &Block ) );

    qsort( Found, n, sizeof(char *), compar );
    Found[n] = 0;

    UnLock( DirLock );
}

void geta4( void )
{
    // TBD: Used to do something, now does nothing
}

void FatalError( char *msg )
{
    static struct IntuiText
        Body = { 0, 1, JAM2, 12, 6, 0, 0, 0 },
        OK = { 0, 1, JAM2, 6, 3, 0, "OK", 0 };

#if 0
    IntuitionBase = (struct IntuitionBase *)
                OpenLibrary( "intuition.library", 29L );
#endif

    Body.IText = msg;
    AutoRequest( 0L, &Body, &OK, &OK, 0, 0, 250, 60 );

#if 0
    CloseLibrary( (struct Library *)IntuitionBase );
#endif

    return;
}


void GlobInit( int argc, char **argv )
{
    static PrefStruct
        Prefs = {
            HIRESLACE_KEY, 640, 400, 4, /* Mode, width, height, depth */
            OSCAN_TEXT, 4, 1,           /* Overscan, shades, autoscroll */
            1, 0, 0,                    /* Dither, Mono, UseWB */
            1, 1, 0,                    /* Toolbox, Status, Coords */
            5, 16, 5, 10,               /* Freehand, Flat, Steps, Magnet */
            1, 1,                       /* UndoDepth, WYSIWYG */
            1, 1,                       /* ScaleLines, SelectNew */
            60                          /* BreakAngle */
        };
    int
        OpenCoord,
        OpenGads,
        OpenStat,
        Counter;                        /* Loop counter                 */
    struct DiskObject
        *DiskObj;
    char
        **ToolType;

#if 0
    double
        t;
    int
        i;

    /* Set up acceleration tables */
    for( i = 0; i <= 1024; i++ ) {
        t = i / (double)1024;
        Accel[i] = 1.0 - sin(acos(t));
    }
    for( i = 0; i <= 1024; i++ ) {
        t = i / (double)1024;
        Decel[i] = sin(acos(1.0-t));
    }
    for( i = 0; i <= 1024; i++ ) {
        t = i / (double)1024;
        Sine[i] = (1.0 + sin(M_PI*(t-0.5)))/2;
    }
    for( i = 0; i <= 1024; i++ ) {
        t = i / (double)1024;
        ArcSine[i] = 0.5 + asin(2.0*t - 1.0)/M_PI;
    }
#endif

    OldWindowPtr = DrawProcess->pr_WindowPtr;

    OpenClip();

    IconBase = (struct Library *)OpenLibrary( "icon.library", 39L );
    SysVers = 39L;
    if( !IconBase ) {
        IconBase = (struct Library *)OpenLibrary( "icon.library", 37L );
        SysVers = 37L;
        if( !IconBase ) {
            FatalError( "No icon.library" );
            GlobTerm();
            DrawProcess->pr_WindowPtr = OldWindowPtr;
            nexit( 1 );
        }
    }

    if( !InitRequest() ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    DrawProcess = (struct Process *)FindTask( 0 );
    GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 37L );
    IntuitionBase = (struct IntuitionBase *)OpenLibrary( "intuition.library",
                                        37L );
    IFFParseBase = OpenLibrary( "iffparse.library", 37L );
    PvTextFieldBase = OpenLibrary( "gadgets/textfield.gadget", 0 );

    CyberGfxBase = OpenLibrary("cybergraphics.library", 0);
    P96Base = OpenLibrary("Picasso96API.library", 0);

    if( !GfxBase || !IntuitionBase || !IFFParseBase ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    /* Get import and export drivers */
    strcpy( ImportPath, SelectPath( "PV_Import" ) );
    FindProgs( ImportPath, ImportDrivers );

    strcpy( ExportPath, SelectPath( "PV_Drivers" ) );
    FindProgs( ExportPath, ExportDrivers );

    WindowFont = OpenFont( &ScrFont );
    if( !WindowFont ) {
        FatalError( "No font" );
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    ProgName = argv[0];
    DiskObj = GetDiskObject( ProgName );
    if( DiskObj ) {
        for(    ToolType = (char **) DiskObj->do_ToolTypes;
                ToolType && *ToolType;
                ToolType++ )
        {
            ParsePageString( *ToolType, &ProjProto );
            ParseArgString( *ToolType, &Prefs );
        }
        FreeDiskObject( DiskObj );
    }

    for( Counter = 1; Counter < argc; Counter++ ) {
        if( strchr( argv[Counter], '=' ) ) {
            ParsePageString( argv[Counter], &ProjProto );
            ParseArgString( argv[Counter], &Prefs );
        }
        else if( *InputName == 0 ) {
            /* This is the input filename */
            (void)strcpy( InputName, argv[ Counter ] );
            (void)strcpy( OutputName, argv[ Counter ] );
        }
    }

    strcpy( FontName, DefaultFont );

#ifdef DEMO_INPUT
    /* Initialize the input handler stuff */
    InitInput();
#endif

    /* Initialize ARexx */
    InitRexx();

    InitPage( &ProjProto );

    /* Get screen resolution */
    UseWorkBench = 1;
    if( AskResolution && (GetResolution( 1, &Prefs ) < 0) ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    ScreenMode = Prefs.ScreenMode;
    ScreenWidth = Prefs.Width;
    ScreenHeight = Prefs.Height;
    Depth = Prefs.Depth;
    ScreenOScan = Prefs.Overscan;
    ScreenScroll = Prefs.AutoScroll;
    UseWorkBench = Prefs.UseWB;
    OpenGads = Prefs.Toolbox;
    OpenStat = Prefs.Status;
    Monochrome = Prefs.Mono;
    DoDither = Prefs.Dither;
    NumColor = 1 << Depth;
    Closeness = Prefs.FreehandTol;
    BreakAngle = Prefs.BreakAngle;
    DoSelectNew = Prefs.SelectNew;
    UndoStackDepth = Prefs.UndoDepth;
    Gravity = Prefs.MagnetStr;
    OpenCoord = Prefs.Coords;
    WYSIWYG = Prefs.WYSIWYG;
    SplinePixels = Prefs.CurveFlat;
    NumInterp = Prefs.NumLines;
    ScaleLineWeights = Prefs.ScaleLines;

    FillPats[0] = (WORD *)AllocMem( 8 * sizeof( WORD ),
                                MEMF_CHIP | MEMF_PUBLIC | MEMF_CLEAR );
    if( !FillPats[0] ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }
    FillPats[1] = (WORD *)AllocMem( 8 * sizeof( WORD ),
                                MEMF_CHIP | MEMF_PUBLIC | MEMF_CLEAR );
    if( !FillPats[1] ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }
    for( Counter = 0; Counter < 8; Counter++ ) {
        FillPats[1][Counter] = -1;
    }

    AreaBuffer = (WORD *)AllocMem(      ((5*NumAreaBuff)/2) * sizeof(int16),
                                        MEMF_PUBLIC );
    if( !AreaBuffer ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    /* Create menus */
    CreateMenuStrip();
    if( !RexxLocked() ) {
        /* Didn't run the startup macro; fix the menus... */
        if( !MenuBar ) {
            MenuBar = CreateStrip();
            RestoreMenus();
        }
    }

    strcpy( FontDir, SelectPath( "PV_Type" ) );

    OpenDisplay( 0, OpenGads );

    /* Get font list */
    (void)ReadFontList();

    ProjList = Proj = CreateProject( "", InputName );
    strcpy( OutputName, InputName );

    if( !Proj ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }
    ActivateWindow( Proj->MD.MyWindow );

    /* Create the initial font */
    CurrFont = GetFontByName( DefaultFont );

    /* Read in the file, if necessary */
    (void)ReadFile();
    if( !Proj->NumLayers ) {
        if( !MakeDefault( Proj ) ) {
            Proj = 0;
            GlobTerm();
        }
    }

    if( OpenStat )      OpenStatus( 0 );
    if( OpenCoord )     OpenCoords();

    /* Execute the AREXX startup script */
    CallRex( StartupName );
}


void InitPage( Project *TProj )
{
    float
        W, H, t;
    int
        PageType;

    PageType = TProj->PageType & PT_MASK;
    if( PageType == PT_CUSTOM ) {
        W = IntUnits( TProj->Units, TProj->P_XMAX );
        H = IntUnits( TProj->Units, TProj->P_YMAX );
        CheckPageSize( &W, &H );
    }
    else {
        W = PageSizes[2*PageType];      H = PageSizes[2*PageType+1];
        if( (TProj->PageType & PT_PORTRAIT) == 0 ) {
            t = W;      W = H;  H = t;
        }
    }
    TProj->P_XMAX = TProj->PaperMaxX = W;
    TProj->P_YMAX = TProj->PaperMaxY = H;
}


static void AddToolType( char *ToolType )
{
    if( NumToolTypes >= MAX_PPRF ) {
        return;
    }

    ToolTypeArr[NumToolTypes] = nalloc( strlen( ToolType ) + 1 );
    (void)strcpy( ToolTypeArr[NumToolTypes], ToolType );
    NumToolTypes++;
}


void SaveSettings( void )
{
#ifndef DEMO_COPY
    static char
        *USTR[] = { "INCH", "CM", "PICA" },
        *TF[] = { "FALSE", "TRUE" },
        *PT[] = {"STANDARD", "LEGAL", "B4", "B5", "CUSTOM", "A3", "A4", "A5"},
        *OS[] = { "", "TEXT", "GRAPHICS", "EXTREME", "MAXIMUM" },
        CORNER[] = "CORNER", CENTER[] = "CENTER",
        CurrType[MAX_PPRF];
    PrefStruct
        Prefs;
    int
        i;
    char
        *s,
        **SaveTools;
    struct DiskObject
        *DiskObj;

    GetPrefStruct( &Prefs );

    /********* Page prefs ***********/

    (void)sprintf( CurrType, "UNITS=%s", USTR[ProjProto.Units] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "PORTRAIT=%s",
                TF[(ProjProto.PageType&PT_PORTRAIT)!=0] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "PAGETYPE=%s", PT[ProjProto.PageType&PT_MASK] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "GRIDSIZE=%g", ProjProto.GridSize );
    AddToolType( CurrType );

    if( (ProjProto.PageType & PT_MASK) == PT_CUSTOM ) {
        (void)sprintf( CurrType, "PAGEWIDTH=%g", ProjProto.P_XMAX );
        AddToolType( CurrType );

        (void)sprintf( CurrType, "PAGEHEIGHT=%g", ProjProto.P_YMAX );
        AddToolType( CurrType );
    }

    (void)sprintf( CurrType, "PLOTBOUNDS=%g,%g,%g,%g",
                        ProjProto.PlotMinX,
                        ProjProto.PlotMinY,
                        ProjProto.PlotMaxX,
                        ProjProto.PlotMaxY      );
    AddToolType( CurrType );

    /********* Disp prefs ***********/

    (void)sprintf( CurrType, "USEWB=%s", TF[Prefs.UseWB] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MONO=%s", TF[Prefs.Mono] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DITHER=%s", TF[Prefs.Dither] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TOOLBOX=%s",TF[Prefs.Toolbox] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "STATUS=%s", TF[Prefs.Status] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "COORDS=%s", TF[Prefs.Coords] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "WIDTH=%d", Prefs.Width );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "HEIGHT=%d", Prefs.Height );
    AddToolType( CurrType );

    (void)strcpy( CurrType, "SCREENMODE=" );
    if( NameFromID( Prefs.ScreenMode, CurrType+11 ) ) {
        AddToolType( CurrType );
    }

    (void)sprintf( CurrType, "DEPTH=%d", Prefs.Depth );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "OSCAN=%s", OS[Prefs.Overscan] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "AUTOSCROLL=%s", TF[Prefs.AutoScroll] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "ASKRES=%s", TF[AskResolution] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "PREVIEW=%d", Prefs.WYSIWYG );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "XTPI=%d", Xtpi );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "YTPI=%d", Ytpi );
    AddToolType( CurrType );

    /********* Edit prefs ***********/

    (void)sprintf( CurrType, "LINEWEIGHT=%g", InitLineWeight );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TOOLSSTAY=%s", TF[StickyTools] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MAGNETSTR=%d", Prefs.MagnetStr );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "FREEHANDTOL=%d", Prefs.FreehandTol );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "BREAKANGLE=%d", Prefs.BreakAngle );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "UNDODEPTH=%d", Prefs.UndoDepth );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "STARTUP=%s", StartupName );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "SCALELINES=%s", TF[Prefs.ScaleLines] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "SPLINEACC=%d", Prefs.CurveFlat );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "SPLINESTEPS=%d", Prefs.NumLines );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TYPEFACE=%s", DefaultFont );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "FASTEDIT=%s", TF[FastEdit] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "SELECTNEW=%s", TF[Prefs.SelectNew] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "CREATEICONS=%s", TF[SaveIcons] );
    AddToolType( CurrType );


    s = 0;
    switch( RegularType & FROM_MASK ) {
    case FROM_CORNER :  s = CORNER;     break;
    case FROM_CENTER :  s = CENTER;     break;
    }
    if( s ) {
        (void)sprintf( CurrType, "RECTFROM=%s", s );
        AddToolType( CurrType );
    }

    s = 0;
    switch( EllipseType & FROM_MASK ) {
    case FROM_CORNER :  s = CORNER;     break;
    case FROM_CENTER :  s = CENTER;     break;
    }
    if( s ) {
        (void)sprintf( CurrType, "ELLIPSEFROM=%s", s );
        AddToolType( CurrType );
    }

    s = 0;
    switch( SizeType & FROM_MASK ) {
    case FROM_CORNER :  s = CORNER;     break;
    case FROM_CENTER :  s = CENTER;     break;
    }
    if( s ) {
        (void)sprintf( CurrType, "SCALEFROM=%s", s );
        AddToolType( CurrType );
    }

    (void)sprintf( CurrType, "RULERS=%s", TF[WantRulers] );
    AddToolType( CurrType );

    ToolTypeArr[NumToolTypes] = 0;

    DiskObj = GetDiskObject( ProgName );
    if( DiskObj ) {
        SaveTools = (char **) DiskObj->do_ToolTypes;
        DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

        (void)PutDiskObject( ProgName, DiskObj );

        DiskObj->do_ToolTypes = (STRPTR *) SaveTools;
        FreeDiskObject( DiskObj );
    }
    else {
        DiskObj = GetDefDiskObject( WBTOOL );
        if( DiskObj ) {
            SaveTools = (char **) DiskObj->do_ToolTypes;
            DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

            (void)PutDiskObject( ProgName, DiskObj );

            /* TBD: AutoDocs are unclear on whether you should FreeDiskObj
             * these guys.  I'll be safe for now, and not do it.
             */
            DiskObj->do_ToolTypes = (STRPTR *) SaveTools;
        }
    }

    /* Free them all up! */
    for( i = 0; i < NumToolTypes; i++ ) {
        if( ToolTypeArr[i] ) {
            nfree( ToolTypeArr[i] );
            ToolTypeArr[i] = 0;
        }
    }
    NumToolTypes = 0;
#endif
}


void ParsePageString( char *Arg, Project *TProj )
{
    char
        *TRUESTR = "TRUE";
    int
        PageType;
    char
        *EQPos;
    float
        x1, y1, x2, y2;

    EQPos = strchr( Arg, '=' );
    if( !EQPos )        return;
    *EQPos = 0;

    if( stricmp( Arg, "UNITS" ) == 0 ) {
        if( stricmp( EQPos + 1, "INCH" ) == 0 )         TProj->Units = U_INCH;
        else if( stricmp( EQPos + 1, "CM" ) == 0 )      TProj->Units = U_CM;
        else if( stricmp( EQPos + 1, "PICA" ) == 0 )    TProj->Units = U_PICA;
    }
    else if( stricmp( Arg, "PORTRAIT" ) == 0 ) {
        if( stricmp( EQPos + 1, TRUESTR ) == 0 ) TProj->PageType |= PT_PORTRAIT;
        else                                    TProj->PageType &= ~PT_PORTRAIT;
    }
    else if( stricmp( Arg, "PAGETYPE" ) == 0 ) {
        PageType = PT_CUSTOM;
        if( stricmp( EQPos + 1, "STANDARD" ) == 0 )     PageType = PT_STANDARD;
        else if( stricmp( EQPos + 1, "LEGAL" ) == 0 )   PageType = PT_LEGAL;
        else if( stricmp( EQPos + 1, "B4" ) == 0 )      PageType = PT_B4;
        else if( stricmp( EQPos + 1, "B5" ) == 0 )      PageType = PT_B5;
        else if( stricmp( EQPos + 1, "CUSTOM" ) == 0 )  PageType = PT_CUSTOM;
        else if( stricmp( EQPos + 1, "A3" ) == 0 )      PageType = PT_A3;
        else if( stricmp( EQPos + 1, "A4" ) == 0 )      PageType = PT_A4;
        else if( stricmp( EQPos + 1, "A5" ) == 0 )      PageType = PT_A5;
        TProj->PageType &= ~PT_MASK;
        TProj->PageType |= PageType;
    }
    else if( stricmp( Arg, "GRIDSIZE" ) == 0 ) {
        TProj->GridSize = atof( EQPos + 1 );
    }
    else if( stricmp( Arg, "PAGEWIDTH" ) == 0 ) {
        TProj->P_XMAX = TProj->PaperMaxX = atof( EQPos + 1 );
        TProj->PageType &= ~PT_MASK;
        TProj->PageType |= PT_CUSTOM;
    }
    else if( stricmp( Arg, "PAGEHEIGHT" ) == 0 ) {
        TProj->P_YMAX = TProj->PaperMaxY = atof( EQPos + 1 );
        TProj->PageType &= ~PT_MASK;
        TProj->PageType |= PT_CUSTOM;
    }
    else if( stricmp( Arg, "PLOTBOUNDS" ) == 0 ) {
        sscanf( EQPos + 1, "%g,%g,%g,%g", &x1, &y1, &x2, &y2 );
        TProj->PlotMinX = x1;
        TProj->PlotMinY = y1;
        TProj->PlotMaxX = x2;
        TProj->PlotMaxY = y2;
    }
    *EQPos = '=';
    return;
}


void ParseArgString( char *Arg, PrefStruct *Prefs )
{
    char
        *TRUESTR = "TRUE",
        *CORNER = "CORNER",
        *CENTER = "CENTER",
        *EQPos;

    EQPos = strchr( Arg, '=' );
    if( !EQPos )        return;

    *EQPos = 0;

    if( stricmp( Arg, "DITHER" ) == 0 ) {
        Prefs->Dither = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "LINEWEIGHT" ) == 0 ) {
        InitLineWeight = atof( EQPos + 1 );
        ObjectModes.OH_Weight = InitLineWeight / 72.0;
    }
    else if( stricmp( Arg, "USEWB" ) == 0 ) {
        Prefs->UseWB = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "TOOLSSTAY" ) == 0 ) {
        StickyTools = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "TOOLBOX" ) == 0 ) {
        Prefs->Toolbox = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "STATUS" ) == 0 ) {
        Prefs->Status = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "COORDS" ) == 0 ) {
        Prefs->Coords = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "MONO" ) == 0 ) {
        Prefs->Mono = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "MAGNETSTR" ) == 0 ) {
        Prefs->MagnetStr = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "FREEHANDTOL" ) == 0 ) {
        Prefs->FreehandTol = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "BREAKANGLE" ) == 0 ) {
        Prefs->BreakAngle = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "UNDODEPTH" ) == 0 ) {
        Prefs->UndoDepth = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "SCREENMODE" ) == 0 ) {
        Prefs->ScreenMode = NameToID( EQPos + 1 );
        if( Prefs->ScreenMode == INVALID_ID ) {
            Prefs->ScreenMode = HIRESLACE_KEY;
        }
    }
    else if( stricmp( Arg, "WIDTH" ) == 0 ) {
        Prefs->Width = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "HEIGHT" ) == 0 ) {
        Prefs->Height = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "OSCAN" ) == 0 ) {
        if( stricmp( EQPos+1, "TEXT" ) == 0 ) {
            Prefs->Overscan = OSCAN_TEXT;
        }
        else if( stricmp( EQPos+1, "GRAPHICS" ) == 0 ) {
            Prefs->Overscan = OSCAN_STANDARD;
        }
        /* Somebody at Commodore had a cranial-rectal inversion */
        /* when they decided what to name these! */
        else if( stricmp( EQPos+1, "MAXIMUM" ) == 0 ) {
            Prefs->Overscan = OSCAN_VIDEO;
        }
        else if( stricmp( EQPos+1, "EXTREME" ) == 0 ) {
            Prefs->Overscan = OSCAN_MAX;
        }
    }
    else if( stricmp( Arg, "DEPTH" ) == 0 ) {
        Prefs->Depth = atoi( EQPos + 1 );
        if( Prefs->Depth < 1 )          Prefs->Depth = 1;
        if( Prefs->Depth > 8 )          Prefs->Depth = 8;
    }
    else if( stricmp( Arg, "AUTOSCROLL" ) == 0 ) {
        Prefs->AutoScroll = stricmp( EQPos+1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "ASKRES" ) == 0 ) {
        AskResolution = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "STARTUP" ) == 0 ) {
        strcpy( StartupName, EQPos + 1 );
    }
    else if( stricmp( Arg, "PREVIEW" ) == 0 ) {
        Prefs->WYSIWYG = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "SCALELINES" ) == 0 ) {
        Prefs->ScaleLines = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "XTPI" ) == 0 ) {
        /* X ticks per inch */
        Xtpi = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "YTPI" ) == 0 ) {
        /* Y ticks per inch */
        Ytpi = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "SPLINEACC" ) == 0 ) {
        Prefs->CurveFlat = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "SPLINESTEPS" ) == 0 ) {
        Prefs->NumLines = atoi( EQPos + 1 );
    }
    else if( stricmp( Arg, "TYPEFACE" ) == 0 ) {
        strcpy( DefaultFont, EQPos + 1 );
    }
    else if( stricmp( Arg, "FASTEDIT" ) == 0 ) {
        FastEdit = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "SELECTNEW" ) == 0 ) {
        Prefs->SelectNew = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "CREATEICONS" ) == 0 ) {
        SaveIcons = stricmp( EQPos + 1, TRUESTR ) == 0;
    }
    else if( stricmp( Arg, "RECTFROM" ) == 0 ) {
        if( stricmp( EQPos + 1, CORNER ) == 0 ) {
            RegularType &= ~FROM_MASK;
            RegularType |= FROM_CORNER;
        }
        else if( stricmp( EQPos + 1, CENTER ) == 0 ) {
            RegularType &= ~FROM_MASK;
            RegularType |= FROM_CENTER;
        }
    }
    else if( stricmp( Arg, "ELLIPSEFROM" ) == 0 ) {
        if( stricmp( EQPos + 1, CORNER ) == 0 ) {
            EllipseType &= ~FROM_MASK;
            EllipseType |= FROM_CORNER;
        }
        else if( stricmp( EQPos + 1, CENTER ) == 0 ) {
            EllipseType &= ~FROM_MASK;
            EllipseType |= FROM_CENTER;
        }
    }
    else if( stricmp( Arg, "SCALEFROM" ) == 0 ) {
        if( stricmp( EQPos + 1, CORNER ) == 0 ) {
            SizeType &= ~FROM_MASK;
            SizeType |= FROM_CORNER;
        }
        else if( stricmp( EQPos + 1, CENTER ) == 0 ) {
            SizeType &= ~FROM_MASK;
            SizeType |= FROM_CENTER;
        }
    }
    else if( stricmp( Arg, "RULERS" ) == 0 ) {
        WantRulers = stricmp( EQPos + 1, TRUESTR ) == 0;
    }

}


void CreateMenuStrip( void )
{
    int
        n;
    char
        *s;

    AddMenu( "Project" );
        AddItem( "New", 'N' );
        AddItem( "Open...", 'O' );
        AddDivider();
        AddItem( "Save", 'S' );
        AddItem( "Save As...", 0 );
        AddDivider();
        AddItem( "Page Setup...", 'P' );
        AddItem( "Define output area", 0 );
        AddDivider();
        AddItem( "Import", 0 );
            AddSubItem( "External...", 0 );
            AddSubItem( "DR2D...", 0 );
            AddSubItem( "ILBM...", 0 );
            for( n = 0; ImportDrivers[n]; n++ ) {
                s = nalloc( strlen( ImportDrivers[n] ) + 4 );
                strcpy( s, ImportDrivers[n] );
                strcat( s, "..." );
                AddSubItem( s, 0 );
            }
        AddItem( "Export", 0 );
            AddSubItem( "External...", 0 );
            for( n = 0; ExportDrivers[n]; n++ ) {
                s = nalloc( strlen( ExportDrivers[n] ) + 4 );
                strcpy( s, ExportDrivers[n] );
                strcat( s, "..." );
                AddSubItem( s, 0 );
            }
        AddDivider();
        AddItem( "Close", 0 );
        AddDivider();
        AddItem( "About...", 0 );
        AddDivider();
        AddItem( "Quit ProVector...", 'Q' );
#ifdef DEMO_COPY
        EnableItem( 0, 3, 0  );
        EnableItem( 0, 4, 0  );
        EnableItem( 0, 10, 0  );
#endif

    AddMenu( "Edit" );
        AddItem( "Cut", 'X' );
        AddItem( "Copy", 'C' );
        AddItem( "Paste", 'V' );
        AddItem( "Paste Inside", 'I' );
        AddDivider();
        AddItem( "Delete        DEL", 0 );
        AddDivider();
        AddItem( "Undo", 'U' );
        AddItem( "Redo", 'R' );
        AddItem( "Select All", 'A' );
#ifdef DEMO_COPY
        EnableItem( 1, 0, 0);
        EnableItem( 1, 1, 0);
#endif
    AddMenu( "Object" );
        AddItem( "Attributes...", 'F' );
        AddItem( "Obj to Fill", 0 );
        AddItem( "Fill to Obj", 0 );
        AddItem( "Typeface...", 'T' );
        AddItem( "Convert to Paths", 0 );
        AddDivider();
        AddItem( "Align...             a", 0 );
        AddItem( "Group                j", 0 );
        AddItem( "Ungroup              u", 0 );
        AddItem( "Relayer              l", 0 );
        AddDivider();
        AddItem( "Path", 0 );
            AddSubItem( "Make Open            o", 0 );
            AddSubItem( "Make Closed          x", 0 );
            AddSubItem( "Smooth", 0 );
            AddSubItem( "Unsmooth", 0 );
            AddSubItem( "Merge", 0 );
            AddSubItem( "Split", 0 );
            AddSubItem( "Fit Curve            f", 0 );
        AddItem( "Effect", 0 );
            AddSubItem( "Skew                 /", 0 );
            AddSubItem( "Mirror               |", 0 );
            AddSubItem( "Warp                 W", 0 );
            AddSubItem( "Perspective...       p", 0 );
            AddSubItem( "Blend...             #", 0 );
    AddMenu( "View" );
        AddItem( "100%", 0 );
        AddItem( "Zoom In", 0 );
        AddItem( "Zoom Out", 0 );
        AddItem( "Full Page", 'Z' );
        AddItem( "Full Width", 0 );
        AddItem( "Full Height", 0 );
        AddItem( "User Defined...", 0 );
        AddDivider();
        AddItem( "Grid...", 0 );
        AddItem( "Layers...", 'L' );
        AddItem( "Rulers...", 0 );
        AddDivider();
        AddItem( "Refresh", 0 );
    AddMenu( "Settings" );
        AddItem( "Create Icons?", 0 );
        AddDivider();
        AddItem( "Disp Prefs...", 'D' );
        AddItem( "Default Page...", 0 );
        AddItem( "Edit Prefs...", 'E' );
        AddItem( "Font Manager...", 0 );
        AddDivider();
        AddItem( "Save Settings", 0 );
        ItemIsCheck( 4, 0, 1 );
        CheckItem( 4, 0, SaveIcons );
#ifdef DEMO_COPY
        EnableItem( 4, 0, 0);
        EnableItem( 4, 7, 0);
#endif
    AddMenu( "Help" );
        AddItem( "Contents...       Help", 0 );
        AddItem( "Import...", 0 );
        AddItem( "Export...", 0 );
        AddItem( "Macros...", 0 );
    AddMenu( "User" );
        AddItem( "Rexxecute...", 0 );
}


void ClearMenus( void )
{
    Project
        *Curr;

    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        ClearMenuStrip( Curr->MD.MyWindow );
    }
    if( GadWindow )     ClearMenuStrip( GadWindow );
    if( StatusWindow )  ClearMenuStrip( StatusWindow );
    if( CoordWindow )   ClearMenuStrip( CoordWindow );
}

void RestoreMenus( void )
{
    Project
        *Curr;

    if( !MenuBar )      return;

    ChangeStrip( MenuBar );
    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        if( !Curr->MD.MyWindow )        continue;
        SetMenuStrip( Curr->MD.MyWindow, MenuBar );
    }
    if( GadWindow )     SetMenuStrip( GadWindow, MenuBar );
    if( StatusWindow )  SetMenuStrip( StatusWindow, MenuBar );
    if( CoordWindow )   SetMenuStrip( CoordWindow, MenuBar );
}


#include "icon1.h"
#include "icon2.h"

void OpenToolBox( int First )
{
    int
        w, h;
    unsigned short
        *bits;
    struct Image
        Img;

    if( YMag == 1 ) {
        w = icon1_W;    h = icon1_H;    bits = icon1_bits;
    }
    else {
        w = icon2_W;    h = icon2_H;    bits = icon2_bits;
    }

    NewGadWin.Width = w + MyIntScr->WBorLeft + MyIntScr->WBorRight;
    NewGadWin.Height = h + MyIntScr->BarHeight + MyIntScr->WBorBottom + 1;

    if( First ) {
        NewGadWin.IDCMPFlags = GAD_FLAGS;
    }
    else {
        NewGadWin.IDCMPFlags = 0;
    }

    if( UseWorkBench ) {
        NewGadWin.Screen = NULL;
        NewGadWin.Type = WBENCHSCREEN;
    }
    else {
        NewGadWin.Screen = MyIntScr;
        NewGadWin.Type = CUSTOMSCREEN;
    }

    NewGadWin.DetailPen = FG_COLOR;
    NewGadWin.BlockPen = BACKFILL;
    GadWindow = OpenWindowTags( &NewGadWin,
                                WA_MenuHelp, 1, TAG_END );
    if( !GadWindow ) {
        return;
    }

    GadWindow->RPort->Mask = 3;

    SetFont( GadWindow->RPort, WindowFont );
    ReqWindow = GadWindow;

    if( MenuBar ) {
        ChangeStrip( MenuBar );
        SetMenuStrip( GadWindow, MenuBar );
    }

    SetWindowTitles( GadWindow, (char *)0, Copyright );

    Img.LeftEdge = Img.TopEdge = 0;
    Img.Width = w;
    Img.Height = h;
    Img.Depth = 1;
    Img.ImageData = bits;
    Img.PlanePick = 1;
    Img.PlaneOnOff = 0;
    Img.NextImage = 0;
    DrawImage( GadWindow->RPort, &Img, GadWindow->BorderLeft, GadWindow->BorderTop );

    ResetGadStates();

    DrawProcess->pr_WindowPtr = (APTR)GadWindow;

    if( First ) {
        MyMsgPort = GadWindow->UserPort;
    }
    else {
        GadWindow->UserPort = MyMsgPort;
        ModifyIDCMP( GadWindow, GAD_FLAGS );
    }
    return;
}


void ToggleTools( void )
{
    int
        i;

    if( GadWindow ) {
        if( !Proj ) {
            if( !GetString("Really quit?", "Yes", "No", (char *)0, 0) ) {
                return;
            }
            Done = 1;
            return;
        }
        CloseToolBox( Proj->MD.MyWindow );
    }
    else {
        OpenToolBox( 0 );
        if( Proj ) {
            if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );
            if( Proj->GridOn )  GadHighlight( GM_LOCK, 1 );
            if( Proj->GridDisp )        GadHighlight( GM_DISP, 1 );
        }
        for( i = 0; i < GadgetSP; i++ ) {
            GadHighlight( GadgetStack[i], 1 );
        }
        GadHighlight( CurrGadget, 1 );
    }
}


void InitColors( struct Screen *Scr, int Remap )
{
    int
        i, j;
    ULONG
        color[3];

    if( SysVers < 39 ) {
        for( i = 0; i < NumColor; i++ ) {
            j = GetRGB4( Scr->ViewPort.ColorMap, i );
            CMap[3*i  ] = ((j & 0xF00) >> 8) | ((j & 0xF00) >> 4);
            CMap[3*i+1] = ((j & 0x0F0) >> 4) | (j & 0x0F0);
            CMap[3*i+2] = ((j & 0x00F) << 4) | (j & 0x00F);
        }
    }
    else {
        for( i = 0; i < NumColor; i++ ) {
            GetRGB32( Scr->ViewPort.ColorMap, i, 1, color );
            CMap[3*i  ] = color[0] >> 24;
            CMap[3*i+1] = color[1] >> 24;
            CMap[3*i+2] = color[2] >> 24;
        }
    }
}


void SetColors( void )
{
    int
        Counter, r, g, b;

    if( (!UseWorkBench) && (Depth <= 8) ) {
        if( SysVers < 39 ) {
            for( Counter = 0; Counter < NumColor; Counter++ ) {
                r = (((CMap[3*Counter  ]) >> 4) & 0x0F);
                g = (((CMap[3*Counter+1]) >> 4) & 0x0F);
                b = (((CMap[3*Counter+2]) >> 4) & 0x0F);
                if( r < 0 )     r = 0;
                if( g < 0 )     g = 0;
                if( b < 0 )     b = 0;
                SetRGB4( MyView, Counter, r, g, b );
            }
        }
        else {
            for( Counter = 0; Counter < NumColor; Counter++ ) {
                r = CMap[3*Counter  ];
                g = CMap[3*Counter+1];
                b = CMap[3*Counter+2];
                if( r < 0 )     r = 0;
                if( g < 0 )     g = 0;
                if( b < 0 )     b = 0;
                SetRGB32( MyView, Counter,
                                r*0x01010101, g*0x01010101, b*0x01010101 );
            }
        }
    }
}


int GetScreenMode( PrefStruct *Prefs )
{
    struct ScreenModeRequester
        *smr;
    int
        OK;
    DisplayInfoHandle
        Disp;
    struct DisplayInfo
        DispInfo;
    struct DimensionInfo
        DimInfo;

    smr = AllocAslRequestTags(  ASL_ScreenModeRequest,
                                ASLSM_InitialDisplayID, Prefs->ScreenMode,
                                ASLSM_InitialDisplayWidth, Prefs->Width,
                                ASLSM_InitialDisplayHeight, Prefs->Height,
                                ASLSM_InitialDisplayDepth, Prefs->Depth,
                                ASLSM_InitialOverscanType, Prefs->Overscan,
                                ASLSM_InitialAutoScroll, Prefs->AutoScroll,
                                ASLSM_MinWidth,         640,
                                ASLSM_MinHeight,        200,
                                ASLSM_DoDepth,          TRUE,
                                ASLSM_PropertyFlags,    0,
                                ASLSM_DoWidth,          TRUE,
                                ASLSM_DoHeight,         TRUE,
                                ASLSM_DoAutoScroll,     TRUE,
                                ASLSM_DoOverscanType,   TRUE,
                                ASLSM_PropertyMask,     DIPF_IS_DUALPF |
                                                        DIPF_IS_PF2PRI |
                                                        DIPF_IS_HAM |
                                                        DIPF_IS_EXTRAHALFBRITE,
                                UseWorkBench?TAG_DONE:ASLSM_Screen, MyIntScr,
                                TAG_DONE );

    OK = 0;
    if( smr ) {
        OK = AslRequest( smr, NULL );

        if( OK ) {
            /* Get extra info from the display database */
            Disp = FindDisplayInfo( smr->sm_DisplayID );
            if( !Disp ) {
                OK = 0; goto Error;
            }

            if( !GetDisplayInfoData( Disp, (UBYTE *)&DispInfo,
                sizeof(struct DisplayInfo), DTAG_DISP, NULL ) )
            {
                OK = 0; goto Error;
            }


            if( !GetDisplayInfoData( Disp, (UBYTE *)&DimInfo,
                sizeof(struct DimensionInfo), DTAG_DIMS, NULL ) )
            {
                OK = 0; goto Error;
            }

            /* The following should never be true... */
            if( DispInfo.NotAvailable ) {
                OK = 0; goto Error;
            }

            /* Copy info from the ScreenModeRequester */
            Prefs->ScreenMode = smr->sm_DisplayID;
            Prefs->Width = smr->sm_DisplayWidth;
            Prefs->Height = smr->sm_DisplayHeight;
            Prefs->Depth = smr->sm_DisplayDepth;
            Prefs->Overscan = smr->sm_OverscanType;
            Prefs->AutoScroll = smr->sm_AutoScroll;

            if( Prefs->Width < 640 ) {
                Prefs->AutoScroll = 1; Prefs->Width = 640;
            }
            if( Prefs->Height < 200 ) {
                Prefs->AutoScroll = 1; Prefs->Height = 200;
            }
            if( SysVers >= 39 ) {
                Prefs->Shades = 1<<DispInfo.BlueBits;
            }
            else {
                Prefs->Shades = 0;
                while(  (Prefs->Shades*Prefs->Shades*Prefs->Shades)
                        < DispInfo.PaletteRange )
                {
                    Prefs->Shades++;
                }
            }
        }
    }

Error :
    if( smr )   FreeAslRequest( smr );
    return OK;
}


int NameFromID( unsigned long ModeID, char *Result )
{
    struct NameInfo
        NameInf;
    struct DisplayInfo
        DispInf;
    struct DimensionInfo
        DimInf;
    struct MonitorInfo
        MonInf;
    static char
        Buff[256];
    char
        *HAMstr,
        *DPFstr,
        *LACEstr;
    int
        Len;
    DisplayInfoHandle
        DH;

    Result[0] = 0;

    DH = FindDisplayInfo( ModeID );
    if( !DH )   return 0;

    if( !GetDisplayInfoData( DH, (APTR)&DispInf, sizeof(DispInf),
                DTAG_DISP, INVALID_ID ) )
    {
        return 0;
    }

    if( DispInf.NotAvailable ) {
        return 0;
    }

    if( !GetDisplayInfoData( DH, (APTR)&DimInf, sizeof(DimInf),
                DTAG_DIMS, INVALID_ID ) )
    {
        return 0;
    }

    if( GetDisplayInfoData( DH, (APTR)&NameInf, sizeof(NameInf),
                DTAG_NAME, INVALID_ID ) )
    {
        /* This one has a name - return it! */
        (void)strncpy( Result, NameInf.Name, 32 );
        Result[31] = 0;
        Len = strlen( Result ) - 1;
        while( Result[Len] == ' ' ) {
            Result[Len] = 0;
            Len--;
        }
        return 1;
    }

    Buff[0] = 0;
    if( GetDisplayInfoData( DH, (APTR)&MonInf, sizeof(MonInf),
                DTAG_MNTR, INVALID_ID ) )
    {
        /* Monitor name... */
        if( MonInf.Mspc && MonInf.Mspc->ms_Node.xln_Name ) {
            (void)strncpy( Buff, MonInf.Mspc->ms_Node.xln_Name, 32 );
            Buff[31] = 0;
            Len = strlen( Buff );
            if( (Len > 8) && (strnicmp( Buff+Len-8, ".monitor", 8)==0) ) {
                Buff[Len-8] = 0;
                Len -= 8;
            }
            while( --Len >= 0 ) {
                if( islower( Buff[Len] ) ) {
                    Buff[Len] = toupper( Buff[Len] );
                }
            }
        }
    }


    HAMstr = "";
    DPFstr = "";
    LACEstr = "";

    if( DispInf.PropertyFlags & DIPF_IS_HAM ) {
        HAMstr = "HAM ";
    }
    else if( DispInf.PropertyFlags & DIPF_IS_EXTRAHALFBRITE ) {
        HAMstr = "EHB ";
    }

    if( DispInf.PropertyFlags & DIPF_IS_PF2PRI ) {
        DPFstr = "DPF2 ";
    }
    else if( DispInf.PropertyFlags & DIPF_IS_DUALPF ) {
        DPFstr = "DPF ";
    }

    if( DispInf.PropertyFlags & DIPF_IS_LACE ) {
        LACEstr = "Laced ";
    }

    sprintf( Result, "%s:%lu x %lu %s%s%s",
                Buff,
                DimInf.Nominal.MaxX - DimInf.Nominal.MinX + 1,
                DimInf.Nominal.MaxY - DimInf.Nominal.MinY + 1,
                HAMstr, DPFstr, LACEstr );

    Len = strlen(Result) - 1;
    while( Result[Len] == ' ' ) {
        Result[Len] = 0;
        Len--;
    }

    return 1;
}


#define MONITOR_PART(id)        ((id) & MONITOR_ID_MASK)

unsigned long NameToID( char *Name )
{
    unsigned long
        ModeID;
    static char
        NewName[256];

    ModeID = INVALID_ID;
    while( (ModeID = NextDisplayInfo( ModeID )) != INVALID_ID ) {
        if( !MONITOR_PART( ModeID ) )           continue;
        if( !NameFromID( ModeID, NewName ) )    continue;
        if( stricmp( Name, NewName ) == 0 )     return ModeID;
    }
    return INVALID_ID;
}


int InitMapping( void )
{
    unsigned char
        SaveMap[12];
    int
        ThreeD,
        Remap[4];
    short
        i, ui, j, m;

    ThreeD = 1;
    if( Depth > 8 ) {
        /* 15-, 16-, 24-, or 32-bit display */
        for( i = 0; i < 256; i++ ) {
            IndexMap[i] = i;
            InverseMap[i] = i;
        }

        /* Always ThreeD */
        FG_COLOR = 1;
        BG_COLOR = 2;
        BACKFILL = BG_COLOR;
        STATIC_RGB = 0;
        return 1;
    }
    
    STATIC_RGB = 256;

    if( !UseWorkBench && ((Depth < 3) || Monochrome) ) {
        Monochrome = 1;
        ui = 1 << Depth;
        switch( Depth ) {
        case 1 :
            ThreeD = 0;
            Remap[0] = 1; Remap[1] = 0; Remap[2] = 2; Remap[3] = 3;
            for( i = 0; i < 2; i++ ) {
                CMap[3*i  ] = 255*i;
                CMap[3*i+1] = 255*i;
                CMap[3*i+2] = 255*i;
            }
            break;
        case 2 :
            Remap[0] = 2; Remap[1] = 0; Remap[2] = 3; Remap[3] = 1;
            for( i = 0; i < 4; i++ ) {
                CMap[3*i  ] = 85*i;
                CMap[3*i+1] = 85*i;
                CMap[3*i+2] = 85*i;
            }
            break;
        case 3 :
            Remap[0] = 5; Remap[1] = 0; Remap[2] = 7; Remap[3] = 6;
            for( i = 0; i < 8; i++ ) {
                CMap[3*i  ] = 36*i;
                CMap[3*i+1] = 36*i;
                CMap[3*i+2] = 36*i;
            }
            break;
        case 4 :
            Remap[0] = 10; Remap[1] = 0; Remap[2] = 15; Remap[3] = 13;
            for( i = 0; i < 16; i++ ) {
                CMap[3*i  ] = 17*i;
                CMap[3*i+1] = 17*i;
                CMap[3*i+2] = 17*i;
            }
            break;
        case 5 :
            Remap[0] = 20; Remap[1] = 0; Remap[2] = 31; Remap[3] = 25;
            for( i = 0; i < 32; i++ ) {
                CMap[3*i  ] = 8*i;
                CMap[3*i+1] = 8*i;
                CMap[3*i+2] = 8*i;
            }
            break;
        case 6 :
            Remap[0] = 42; Remap[1] = 0; Remap[2] = 63; Remap[3] = 52;
            for( i = 0; i < 64; i++ ) {
                CMap[3*i  ] = 4*i;
                CMap[3*i+1] = 4*i;
                CMap[3*i+2] = 4*i;
            }
            break;
        case 7 :
            Remap[0] = 84; Remap[1] = 0; Remap[2] = 127; Remap[3] = 95;
            for( i = 0; i < 128; i++ ) {
                CMap[3*i  ] = 2*i;
                CMap[3*i+1] = 2*i;
                CMap[3*i+2] = 2*i;
            }
            break;
        case 8 :
            Remap[0] = 170; Remap[1] = 0; Remap[2] = 255; Remap[3] = 212;
            for( i = 0; i < 256; i++ ) {
                CMap[3*i  ] = i;
                CMap[3*i+1] = i;
                CMap[3*i+2] = i;
            }
            break;
        }
    }
    else if( !UseWorkBench ) {
        switch( Depth ) {
        case 3 :
            ThreeD = 1;
            Remap[0] = 3; Remap[1] = 0; Remap[2] = 7; Remap[3] = 1;
            for( i = 0; i < 8; i++ ) {
                CMap[3*i  ] = (i & 4) ? 255 : 0;
                CMap[3*i+1] = (i & 2) ? 255 : 0;
                CMap[3*i+2] = (i & 1) ? 255 : 0;
            }
            ui = 8;
            break;
        case 4 :
            /* No remapping... */
            for( i = 0; i < 12; i++ ) {
                CMap[3*i  ] = (i / 6) ? 255 : 0;
                CMap[3*i+1] = 127*((i % 6)/2);
                CMap[3*i+2] = (i & 1) ? 255 : 0;
            }
            ui = 12;
            break;
        case 5 :
            /* No remapping... */
            for( i = 0; i < 27; i++ ) {
                CMap[3*i  ] = 127*(i / 9);
                CMap[3*i+1] = 127*((i % 9) / 3);
                CMap[3*i+2] = 127*(i % 3);
            }
            ui = 27;
            break;
        case 6 :
            /* Gray = (2,2,2); Blue = (1,2,3) */
            Remap[0] = 42; Remap[1] = 0; Remap[2] = 63; Remap[3] = 27;
            for( i = 0; i < 64; i++ ) {
                CMap[3*i  ] = 85*(i / 16);
                CMap[3*i+1] = 85*((i % 16) / 4);
                CMap[3*i+2] = 85*(i % 4);
            }
            ui = 64;
            break;
        case 7 :
            /* Gray = (3,3,3); Blue = (2,2,4) */
            Remap[0] = 93; Remap[1] = 0; Remap[2] = 124; Remap[3] = 64;
            for( i = 0; i < 125; i++ ) {
                CMap[3*i  ] = 63*(i / 25);
                CMap[3*i+1] = 63*((i % 25) / 5);
                CMap[3*i+2] = 63*(i % 5);
            }
            ui = 125;
            break;
        case 8 :
            /* No remapping... */
            for( i = 0; i < 216; i++ ) {
                CMap[3*i  ] = 51*(i / 36);
                CMap[3*i+1] = 51*((i % 36) / 6);
                CMap[3*i+2] = 51*(i % 6);
            }
            ui = 216;
            break;
        }
    }

    /* Initialize the index map */
    for( i = 0; i < (1<<Depth); i++ ) {
        IndexMap[i] = i;
    }

    /* Initialize IndexMap */
    if( UseWorkBench ) {
        IndexMap[0] = SearchCmap( 0 );
        IndexMap[1] = SearchCmap( 255 );
        Monochrome = 1;
    }
    else if( ui <= ((1<<Depth)-4) ) {
        /* Simply shift all the colors up by four */
        for( i = ui + 3; i > 3; i-- ) {
            CMap[3*i  ] = CMap[3*i-12];
            CMap[3*i+1] = CMap[3*i-11];
            CMap[3*i+2] = CMap[3*i-10];
        }
        CMap[0] = CMap[1] = CMap[2] = 0xAA;
        CMap[3] = CMap[4] = CMap[5] = 0x00;
        CMap[6] = CMap[7] = CMap[8] = 0xFF;
        CMap[9] = 0x66; CMap[10] = 0x88; CMap[11] = 0xBB;
        for( i = 0; i < ui; i++ ) {
            IndexMap[i] += 4;
        }
        for( i = 0; i < 4; i++ ) {
            IndexMap[i+ui] = i;
        }
        ui += 4;
    }
    else {
        /* Set up the mapping */

        /* Save old color entries */
        for( i = 0; i < 4; i++ ) {
            SaveMap[3*i  ] = CMap[3*Remap[i]  ];
            SaveMap[3*i+1] = CMap[3*Remap[i]+1];
            SaveMap[3*i+2] = CMap[3*Remap[i]+2];
        }

        /* Squeeze them out of the color table */
        for( i = j = (1<<Depth)-1; j >= 0; j-- ) {
            for( m = 0; m < 4; m++ ) {
                if( Remap[m] == j ) {
                    break;
                }
            }
            if( m >= 4 ) {
                /* We want to keep this color */
                CMap[3*i  ] = CMap[3*j  ];
                CMap[3*i+1] = CMap[3*j+1];
                CMap[3*i+2] = CMap[3*j+2];
                IndexMap[j] = i;
                i--;
            }
            else {
                IndexMap[j] = m;
            }
        }

        /* Put them in the first 4 entries */
        for( i = 0; i < 4; i++ ) {
            CMap[3*i  ] = SaveMap[3*i  ];
            CMap[3*i+1] = SaveMap[3*i+1];
            CMap[3*i+2] = SaveMap[3*i+2];
        }
    }

    if( !UseWorkBench ) {
        /* Add extra colors to fix menus */
        j = 1<<Depth;

        for( i = ui; i < j; i++ ) {
            CMap[3*i  ] = CMap[3*(i-ui)  ];
            CMap[3*i+1] = CMap[3*(i-ui)+1];
            CMap[3*i+2] = CMap[3*(i-ui)+2];
        }

        for( i = 0; i < j; i++ ) {
            InverseMap[IndexMap[i]] = i;
        }

        /* Now, shuffle the rest of the colors for better highlighting */
        ui = ui / 2;
        for( i = 4, j = ui; i < ui; i++, j++ ) {
            m=InverseMap[i]; InverseMap[i]=InverseMap[j]; InverseMap[j]=m;
            m = CMap[3*i  ]; CMap[3*i  ] = CMap[3*j  ]; CMap[3*j  ] = m;
            m = CMap[3*i+1]; CMap[3*i+1] = CMap[3*j+1]; CMap[3*j+1] = m;
            m = CMap[3*i+2]; CMap[3*i+2] = CMap[3*j+2]; CMap[3*j+2] = m;
        }

        j = 1<<Depth;
        for( i = 0; i < j; i++ ) {
            IndexMap[InverseMap[i]] = i;
        }
    }


    if( ThreeD ) {
        FG_COLOR = 1;
        BG_COLOR = 2;
    }
    else {
        FG_COLOR = 1;
        BG_COLOR = 0;
    }
    BACKFILL = BG_COLOR;

    return ThreeD;
}


void OpenDisplay( int ReOpening, int OpenGads )
{
    struct Screen
        *WB;
    int
        ThreeD;
    static struct Screen
        ScrData;
    unsigned long
        ScrMode;
    struct DisplayInfo
        DispInfo;
    DisplayInfoHandle
        DH;

    WB = LockPubScreen( 0 );
    if( !WB ) {
        UseWorkBench = 0;
    }

    if( UseWorkBench ) {
        MaxX = WB->Width;
        MaxY = WB->Height;
        Depth = WB->BitMap.Depth;
        NumColor = 1 << Depth;
        MyIntScr = &ScrData;
        ScrMode = GetVPModeID( &WB->ViewPort );
        InitColors( WB, 0 );
        ScrData = *WB;
        MyIntScr= &ScrData;
    }
    ThreeD = InitMapping();

    RtgMode = RTG_MODE_AGA;

    if( !UseWorkBench ) {
        MyIntScr = OpenScreenTags(      NULL,
                                SA_DisplayID,   ScreenMode,
                                SA_Overscan,    ScreenOScan,
                                SA_Width,       ScreenWidth,
                                SA_Height,      ScreenHeight,
                                SA_AutoScroll,  ScreenScroll,
                                SA_Depth,       Depth,
                                SA_Title,       Copyright,
                                SA_Font,        &ScrFont,
                                SA_PubName,     "PROVECTOR",
                                ThreeD ? SA_Pens : TAG_END, ScrPens,
                                TAG_END );
        if( !MyIntScr ) {
            /* TBD: Handle this gracefully */
            GlobTerm();
            DrawProcess->pr_WindowPtr = OldWindowPtr;
            nexit( 1 );
        }

        ScrMode = ScreenMode;

        PubScreenStatus( MyIntScr, 0 );

        MaxX = MyIntScr->Width;
        MaxY = MyIntScr->Height;

        if( CyberGfxBase && IsCyberModeID( ScreenMode ) ) {
            RtgMode = RTG_MODE_CGFX;
        }
        if( P96Base &&  p96GetModeIDAttr( ScreenMode, P96IDA_ISP96 ) ) {
            RtgMode = RTG_MODE_P96;
        }
    }

    if( WB ) {
        UnlockPubScreen( 0, WB );
    }

    DH = FindDisplayInfo( ScrMode );
    if( DH && GetDisplayInfoData( DH, (APTR)&DispInfo, sizeof(DispInfo),
                DTAG_DISP, INVALID_ID ) &&
        DispInfo.Resolution.x &&
        DispInfo.Resolution.y   )
    {
        Xppi = (Xtpi + DispInfo.Resolution.x / 2) / DispInfo.Resolution.x;
        Yppi = (Ytpi + DispInfo.Resolution.y / 2) / DispInfo.Resolution.y;
    }
    else {
        Xppi = Yppi = 72;               /* Default.  Sigh. */
    }

    if( (MaxY < 400) || ((Xppi / Yppi) > 1) )   YMag = 1;
    else                                        YMag = 2;

    /* Open the help file and associate AmigaGuide with this screen */
    InitHelp();

    Render = (WORD *)AllocRaster( MaxX, MaxY );
    if( !Render ) {
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    MyView = &MyIntScr->ViewPort;

    if( ReOpening )     ResetGads();
    else                InitGadgets();

    if( OpenGads )      OpenToolBox( 1 );

    InitArea( &MyAreaInfo, AreaBuffer, NumAreaBuff );
    InitTmpRas( &MyTmpRas, (void *)Render, RASSIZE( MaxX, MaxY ) );

    if( WYSIWYG > WYSIWYG_FILL )   InitWYSIWYG();

    SetColors();

    ProjInit();
}


void InitWYSIWYG( void )
{
    int
        i;

    /* Set up bitplanes */
    if( (SysVers < 39) || (RtgMode == RTG_MODE_AGA) ) {
        InitBitMap( &ClipBM, Depth, MaxX, MaxY );
        ClipBM.Planes[0] = AllocRaster( MaxX, MaxY );
        if( !ClipBM.Planes[0] ) {
            WYSIWYG = WYSIWYG_FILL;
            return;
        }
        InitRastPort( &ClipRP );
        ClipRP.BitMap = &ClipBM;

        InitBitMap( &TempBM, Depth, MaxX, MaxY );
        for( i = 0; i < Depth; i++ ) {
            ClipBM.Planes[i] = ClipBM.Planes[0];
            TempBM.Planes[i] = AllocRaster(  MaxX, MaxY );
            if( !TempBM.Planes[i] ) {
                for( i--; i >= 0; i-- ) {
                    FreeRaster( TempBM.Planes[i], MaxX, MaxY );
                }
                FreeRaster( ClipBM.Planes[0], MaxX, MaxY );
                WYSIWYG = WYSIWYG_FILL;
                return;
            }
        }
        InitRastPort( &TempRP );
        TempRP.BitMap = &TempBM;
    }
    else {
        struct BitMap
            *ScrBM = MyIntScr->RastPort.BitMap;

        if( RtgMode == RTG_MODE_P96 ) {
            ClipBmPtr = p96AllocBitMap( MaxX, MaxY, Depth, BMF_DISPLAYABLE, ScrBM, 0 );
        }
        else {
            ClipBmPtr = AllocBitMap( MaxX, MaxY, Depth, BMF_DISPLAYABLE, ScrBM );
        }
        if( !ClipBmPtr ) {
            WYSIWYG = WYSIWYG_FILL;
            return;
        }

        if( RtgMode == RTG_MODE_P96 ) {
            TempBmPtr = p96AllocBitMap( MaxX, MaxY, Depth, BMF_DISPLAYABLE, ScrBM, 0 );
        }
        else {
            TempBmPtr = AllocBitMap( MaxX, MaxY, Depth, BMF_DISPLAYABLE, ScrBM );
        }
        if( !TempBmPtr ) {
            if( RtgMode == RTG_MODE_P96 ) {
                p96FreeBitMap( ClipBmPtr );
            }
            else {
                FreeBitMap( ClipBmPtr );
            }
            ClipBmPtr = NULL;
            WYSIWYG = WYSIWYG_FILL;
            return;
        }

        InitRastPort( &ClipRP );
        ClipRP.BitMap = ClipBmPtr;

        InitRastPort( &TempRP );
        TempRP.BitMap = TempBmPtr;
    }

    /* Set up TmpRas */
    ClipRP.AreaInfo = TempRP.AreaInfo = &MyAreaInfo;
    ClipRP.TmpRas = TempRP.TmpRas = &MyTmpRas;
}


void TermWYSIWYG( void )
{
    int
        i;

    if( SysVers < 39 ) {
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( TempBM.Planes[i], MaxX, MaxY );
        }
        FreeRaster( ClipBM.Planes[0], MaxX, MaxY );
    }
    else {
        if( RtgMode == RTG_MODE_P96 ) {
            if( TempBmPtr ) p96FreeBitMap( TempBmPtr );
            if( ClipBmPtr ) p96FreeBitMap( ClipBmPtr );
        }
        else {
            if( TempBmPtr ) FreeBitMap( TempBmPtr );
            if( ClipBmPtr ) FreeBitMap( ClipBmPtr );
        }
        TempBmPtr = ClipBmPtr = NULL;
    }
}


void GlobTerm( void )
{
    Project
        *P, *N;
    int
        i;

    CloseClip();
    CloseCoords();
    CloseStatus();
    for( P = ProjList; P; P = N ) {
        N = P->NextProject;
        DestroyProject( &P );
    }

    for( i = 0; i < RasterCacheSize; i++ ) {
        if( RasterCache[i].RefCount > 0 ) {
            FreeMem( RasterCache[i].Bits,
                RASSIZE( RasterCache[i].Width, RasterCache[i].Height ) );
            RasterCache[i].RefCount = 0;
        }
    }

#ifdef DEMO_INPUT
    TermInput();
#endif

    TermRexx();

    if( WindowFont )    CloseFont( WindowFont );
    if( MyFont )        fnt_close( MyFont );
    if( AreaBuffer )    FreeMem( AreaBuffer, ((5*NumAreaBuff)/2) * sizeof( int16 ) );
    if( FillPats[0] )   FreeMem( FillPats[0], 8 * sizeof( WORD ) );
    if( FillPats[1] )   FreeMem( FillPats[1], 8 * sizeof( WORD ) );
    CloseDisplay();
    if( MenuBar )       DeleteStrip( MenuBar );
    MenuBar = 0;
    if( CyberGfxBase ) CloseLibrary( CyberGfxBase );
    if( P96Base ) CloseLibrary( P96Base );
    if( PvTextFieldBase ) CloseLibrary( PvTextFieldBase );
    if( IFFParseBase )  CloseLibrary( IFFParseBase );
    if( GfxBase )       CloseLibrary( (struct Library *)GfxBase );
    if( IntuitionBase ) CloseLibrary( (struct Library *)IntuitionBase );
    TermRequest();
    if( IconBase )      CloseLibrary( IconBase );
}


void CloseToolBox( struct Window *Next )
{
    ClearQueue();
    if( GadWindow ) {
        ClearMenuStrip( GadWindow );
        CloseWindowSafely( GadWindow, Next != 0 );
    }
    GadWindow = NULL;
    ReqWindow = Next;
    if( !ReqWindow )    MyMsgPort = 0;
}


void CloseDisplay( void )
{
    ProjTerm();
    if( Render )        FreeRaster( (void *)Render, MaxX, MaxY );
    if( WYSIWYG > WYSIWYG_FILL )   TermWYSIWYG();
    Render = NULL;
    CloseToolBox( (struct Window *)0 );
    TermHelp();
    if( !UseWorkBench && MyIntScr ) {
        CloseScreen( MyIntScr );
    }
    MyMsgPort = NULL;
    ReqWindow = NULL;
    MyIntScr = NULL;
}


int OKToClose( void )
{
    int
        OK;

    if( UseWorkBench || !MyIntScr )     return 1;
    OK = PubScreenStatus( MyIntScr, PSNF_PRIVATE );
    if( !OK ) {
        Error( "Close all visitors first", (char *)0 );
        return 0;
    }
    return 1;
}


int SearchCmap( int Intens )
{
    int
        i, G, D, N;

    N = 0;
    G = RGB_TO_I(CMap[0],CMap[1],CMap[2]);
    D = Intens - G;
    if( D < 0 ) D = -D;

    for( i = 0; i < (1<<Depth); i++ ) {
        G = RGB_TO_I(CMap[3*i],CMap[3*i+1],CMap[3*i+2]);
        G -= Intens;
        if( G < 0 )     G = -G;
        if( G < D ) {
            D = G;
            N = i;
        }
    }
    return N;
}


int FindOneColor( int c, int m, int y, int k )
{
    int
        r, g, b,
        v;

    CMYKtoRGB( c, m, y, k, &r, &g, &b );

    if( UseWorkBench ) {
        g = (77*r + 150*g + 28*b) / 255;
        v = g >> 7;
    }
    else if( (Depth < 3) || Monochrome ) {
        g = (77*r + 150*g + 28*b) / 255;
        switch( Depth ) {
        case 8 :        v = g;          break;
        case 7 :        v = g >> 1;     break;
        case 6 :        v = g >> 2;     break;
        case 5 :        v = g >> 3;     break;
        case 4 :        v = g >> 4;     break;
        case 3 :        v = g >> 5;     break;
        case 2 :        v = g >> 6;     break;
        case 1 :        v = g >> 7;     break;
        }
    }
    else {
        switch( Depth ) {
        case 8 :
            v = 36*(r/43) + 6*(g/43) + (b/43);
            break;
        case 7 :
            v = 25*(r/52) + 5*(g/52) + (b/52);
            break;
        case 6 :
            v = 16*(r/64) + 4*(g/64) + (b/64);
            break;
        case 5 :
            v = 9*(r/86) + 3*(g/86) + (b/86);
            break;
        case 4 :
            if( (r == g) && (g == b) ) {
                v = 6*(r/128) + 4*(g/128) + (b/128);
            }
            else {
                v = 6*(r/128) + 2*(g/86) + (b/128);
            }
            break;
        case 3 :
            v = 4*(r/128) + 2*(g/128) + (b/128);
            break;
        }
    }
    return (int)IndexMap[v];
}


void FindLineColors(    unsigned char *LineColors,
                        unsigned char ColorMap[][4],
                        int NumColors   )
{
    int
        i, v,
        r, g, b;

    if( NumColors > STATIC_RGB ) {
        NumColors = STATIC_RGB;
    }

    if( UseWorkBench ) {
        for( i = 0; i < NumColors; i++ ) {
            CMYKtoRGB(  ColorMap[i][0], ColorMap[i][1],
                        ColorMap[i][2], ColorMap[i][3], &r, &g, &b );
            g = (77*r + 150*g + 28*b) / 255;
            v = g >> 7;
            LineColors[i] = IndexMap[v];
        }
    }
    else if( (Depth < 3) || Monochrome ) {
        for( i = 0; i < NumColors; i++ ) {
            CMYKtoRGB(  ColorMap[i][0], ColorMap[i][1],
                        ColorMap[i][2], ColorMap[i][3], &r, &g, &b );
            g = (77*r + 150*g + 28*b) / 255;
            switch( Depth ) {
            case 8 :    v = g;          break;
            case 7 :    v = g >> 1;     break;
            case 6 :    v = g >> 2;     break;
            case 5 :    v = g >> 3;     break;
            case 4 :    v = g >> 4;     break;
            case 3 :    v = g >> 5;     break;
            case 2 :    v = g >> 6;     break;
            case 1 :    v = g >> 7;     break;
            }
            LineColors[i] = IndexMap[v];
        }
    }
    else {
        for( i = 0; i < NumColors; i++ ) {
            CMYKtoRGB(  ColorMap[i][0], ColorMap[i][1],
                        ColorMap[i][2], ColorMap[i][3], &r, &g, &b );
            switch( Depth ) {
            case 8 :
                v = 36*(r/43) + 6*(g/43) + (b/43);
                break;
            case 7 :
                v = 25*(r/52) + 5*(g/52) + (b/52);
                break;
            case 6 :
                v = 16*(r/64) + 4*(g/64) + (b/64);
                break;
            case 5 :
                v = 9*(r/86) + 3*(g/86) + (b/86);
                break;
            case 4 :
                if( (r == g) && (g == b) ) {
                    v = 6*(r/128) + 4*(g/128) + (b/128);
                }
                else {
                    v = 6*(r/128) + 2*(g/86) + (b/128);
                }
                break;
            case 3 :
                v = 4*(r/128) + 2*(g/128) + (b/128);
                break;
            }
            LineColors[i] = IndexMap[v];
        }
    }
}


void CheckPageSize( float *Width, float *Height )
{
}


void WindowUnits( float *GWidth, float *GHeight )
{
    int
        xwid, ywid;

    xwid = Proj->DMaxX - Proj->DMinX + 1 - 4;
    ywid = Proj->DMaxY - Proj->DMinY + 1 - 2*YMag;

    *GWidth = xwid / (float)Xppi;
    *GHeight = ywid / (float)Yppi;
}



int MakeVP( Project *CProj, float CMinX, float CMinY, float CMaxX, float CMaxY )
{
    float
        GWidth, GHeight,                /* of gfd, in inches            */
        Width, Height,                  /* Of viewport, in 'inches'     */
        GRatio, Ratio,                  /* Ratios of above              */
        GX1, GX2,
        GY1, GY2;
    int
        xmin, ymin,
        xmax, ymax,
        xwid, ywid,
        vp;

    xmin = CProj->DMinX + 2;
    xwid = CProj->DMaxX - CProj->DMinX + 1 - 4;
    ymin = CProj->DMinY + YMag;
    ywid = CProj->DMaxY - CProj->DMinY + 1 - 2*YMag;

    GWidth = xwid / (float)Xppi;
    GHeight = ywid / (float)Yppi;

    Width = fabsf( CMaxX - CMinX );     Height= fabsf( CMaxY - CMinY );

    GRatio = ( GWidth)/(GHeight );
    Ratio = ( Width)/(Height );

    if( Ratio > GRatio ) {
        Ratio = ( GWidth)/(Width );
        Height = ( Height)*(Ratio );
        GY1 = (GHeight - Height) / 2;
        GY2 = GHeight - GY1;
        GX1 = 0.0f;     GX2 = GWidth;
    }
    else {
        Ratio = ( GHeight)/(Height );
        Width = ( Width)*(Ratio );
        GX1 = (GWidth - Width) / 2;
        GX2 = GWidth - GX1;
        GY1 = 0.0f;     GY2 = GHeight;
    }

    xmax = xmin + (int)rintf( GX2*Xppi ) - 1;   ymax = ymin + (int)rintf( GY2*Yppi ) - 1;
    xmin = xmin + (int)rintf( GX1*Xppi );       ymin = ymin + (int)rintf( GY1*Yppi );

    vp = vp_create( CProj->Drv, xmin, ymin, xmax, ymax );
    vp_scale( vp, CMinX, CMinY, CMaxX, CMaxY );

    return vp;
}


void Error( char *fmt, char *msg )
{
    static char
        ErrorMsg[80];

    sprintf( ErrorMsg, fmt, msg );
    (void)GetString( ErrorMsg, "OK", 0, (char *)0, 0 );
}


void LowMemory( void )
{
    static char
        AlertMsg[] = "\000\300\020Less than 16000 bytes available\000\001"
                     "\000\330\034SAVE ALL MODIFIED PROJECTS\000\001"
                     "\000\340\050Press mouse to continue\000";

    DisplayAlert( RECOVERY_ALERT, AlertMsg, 52 );
}


void OutOfMemory( void )
{
    UndoList
        Undo, UNext;
    Project
        *TProj, *Prev, *Next;
    struct BitMap
        *B;
    int
        i;
    static char
        AlertMsg[] = "\000\240\020Memory allocation failed, shutting down\000\001"
                     "\000\330\034SAVE ALL MODIFIED PROJECTS\000\001"
                     "\000\340\050Press mouse to continue\000";

    /* Cancel whatever did this to us */
    GadgetSP = 0;
    CurrGadget = GadgetStack[0];

    /* Close unnecessary windows */
    if( GadWindow )     CloseWindowSafely( GadWindow, 1 );
    if( StatusWindow )  CloseWindowSafely( StatusWindow, 1 );
    if( CoordWindow )   CloseWindowSafely( CoordWindow, 1 );
    GadWindow = StatusWindow = CoordWindow = 0;

    /* Kill WYSIWYG */
    if( WYSIWYG > WYSIWYG_FILL ) {
        TermWYSIWYG();
        WYSIWYG = WYSIWYG_FILL;
    }
    /* Go into wireframe? */

    /* Close saved projects */
    for( Prev = 0, TProj = ProjList; TProj; TProj = Next ) {
        Next = TProj->NextProject;
        if( TProj->Saved && ProjList->NextProject ) {
            DestroyProject( &TProj );
            if( Prev ) {
                Prev->NextProject = Next;
            }
            else {
                ProjList = Next;
            }
        }
        else {
            /* Kill the undo buffers */
            for( Undo = TProj->UndoStack; Undo; Undo = UNext ) {
                UNext = Undo->Next;
                FreeUndo( Undo );
            }
            if( TProj->RedoAction )     FreeUndo( TProj->RedoAction );
            TProj->UndoStack = TProj->RedoAction = 0;

            /* Kill the fill patterns */
            if( DoDither && TProj->MD.FillBits ) {
                FreeMem( TProj->MD.FillBits,
                        STATIC_RGB*DP_SIZE*Depth*sizeof(short) );
                TProj->MD.FillBits = 0;
            }
            Prev = TProj;
        }
    }

    Proj = ProjList;
    ReqWindow = Proj->MD.MyWindow;
    DrawProcess->pr_WindowPtr = (APTR)ReqWindow;

    /* Shut down the screen */
    DoDither = 0;
    if( !UseWorkBench && Depth > 1 ) {
        LockIBase( 0 );
        B = &MyIntScr->BitMap;
        B->Depth = 1;
        for( i = Depth - 1; i > 0; i-- ) {
            FreeMem( B->Planes[i], B->Rows * B->BytesPerRow );
        }
        UnlockIBase( 0 );
        RemakeDisplay();
        Depth = 1;
    }

    /* Show the alert */
    DisplayAlert( RECOVERY_ALERT, AlertMsg, 52 );
    /* Now, advance to GO */
    longjmp( reopen_buf, 1 );
}


static struct NewWindow
    NewWaitWindow = {
        50, 50, 220, 40, 0, 1,
        NULL,
        NOCAREREFRESH | WINDOWDRAG | WINDOWDEPTH,
        NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0,
        CUSTOMSCREEN
    };
static struct Window
    *WaitWindow;
static struct IntuiText
    WaitText = { 1, 0, JAM2, 0, 0, &ScrFont, NULL, NULL };

void StartAction( char *name )
{
    static char
        MsgText[80];

    EndAction();

    strncpy( MsgText, name, 79 );
    MsgText[79] = 0;
    WaitText.IText = MsgText;

    if( UseWorkBench ) {
        NewWaitWindow.Screen = NULL;
        NewWaitWindow.Type = WBENCHSCREEN;
    }
    else {
        NewWaitWindow.Screen = MyIntScr;
        NewWaitWindow.Type = CUSTOMSCREEN;
    }
    WaitWindow = OpenWindow( &NewWaitWindow );
    if( WaitWindow ) {
        SetFont( WaitWindow->RPort, WindowFont );
        PrintIText( WaitWindow->RPort, &WaitText, 12, 12 );
    }
}


void EndAction( void )
{
    if( WaitWindow )    CloseWindowSafely( WaitWindow, NULL );
    WaitWindow = 0;
}


void PushGadget( void )
{
    if( GadgetSP > 3 ) {
        Error( "GS overflow", (char *)0 );
        return;
    }
    GadgetStack[GadgetSP++] = CurrGadget;
}


void PopGadget( void )
{
    if( GadgetSP < 1 ) {
        Error( "GS underflow", (char *)0 );
        return;
    }
    CurrGadget = GadgetStack[--GadgetSP];
}


static unsigned short __attribute__((chip))
    SnoozePointer[] = {
#ifdef CLOUDS
        0x0000, 0x0000,                         /* Two words of nulls */
        0x0000, 0x07c0,
        0x0380, 0x3ff0,
        0x1fe0, 0x7ff8,
        0x30f0, 0x7ff8,
        0x1df0, 0x7ffc,
        0x3bf8, 0xfffc,
        0x70f8, 0xfffc,
        0x7ff8, 0xfffc,
        0x3f08, 0xfffe,
        0x1fdc, 0x7ffe,
        0x0fbc, 0x3ffe,
        0x1f08, 0x7ffe,
        0x07f0, 0x3ffc,
        0x03c0, 0x0ff8,
        0x0600, 0x1fe0,
        0x0f40, 0x1ff0,
        0x06e0, 0x1ff0,
        0x0040, 0x0ff0,
        0x0100, 0x07e0,
        0x0380, 0x07c0,
        0x0100, 0x07c0,
        0x0000, 0x0380,
#else
    0x0000, 0x0000,

    0x0400, 0x07C0,
    0x0000, 0x07C0,
    0x0100, 0x0380,
    0x0000, 0x07E0,
    0x07C0, 0x1FF8,
    0x1FF0, 0x3FEC,
    0x3FF8, 0x7FDE,
    0x3FF8, 0x7FBE,
    0x7FFC, 0xFF7F,
    0x7EFC, 0xFFFF,
    0x7FFC, 0xFFFF,
    0x3FF8, 0x7FFE,
    0x3FF8, 0x7FFE,
    0x1FF0, 0x3FFC,
    0x07C0, 0x1FF8,
    0x0000, 0x07E0,

    0x0000, 0x0000,             /* reserved, must be NULL */
#endif
    };


void StartSnooze( void )
{
    Project
        *Curr;
#ifdef CLOUDS
    int
        w = 22, h = 15, x = 0, y = 0;
#else
    int
        w = 16, h = 16, x = -6, y = 0;
#endif

    if( Snoozing )      return;

    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        SetPointer( Curr->MD.MyWindow, SnoozePointer, w, h, x, y );
    }
    if( GadWindow ) {
        SetPointer( GadWindow, SnoozePointer, w, h, x, y );
    }
    if( CoordWindow ) {
        SetPointer( CoordWindow, SnoozePointer, w, h, x, y );
    }
    if( StatusWindow ) {
        SetPointer( StatusWindow, SnoozePointer, w, h, x, y );
    }
    Snoozing = 1;
}


void EndSnooze( void )
{
    Project
        *Curr;

    if( !Snoozing )     return;

    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        ClearPointer( Curr->MD.MyWindow );
    }
    if( GadWindow ) {
        ClearPointer( GadWindow );
    }
    if( CoordWindow ) {
        ClearPointer( CoordWindow );
    }
    if( StatusWindow ) {
        ClearPointer( StatusWindow );
    }
    Snoozing = 0;
}


char *SelectPath( char *Path )
{
    APTR
        OldWinPtr;
    BPTR
        FileLock;
    static char
        ProgName[512],
        TempPath[512];
    static int
        AddSlash = 1,
        ProgInit = 0;

    if( !ProgInit ) {
        (void)NameFromLock( GetProgramDir(), ProgName, 512 );
        ProgInit = 1;
        if( !*ProgName || ProgName[strlen(ProgName)-1] == ':' ) AddSlash = 0;
    }

    OldWinPtr = DrawProcess->pr_WindowPtr;
    DrawProcess->pr_WindowPtr = (APTR)-1;

    /* Standard searth path is: progdir:path then pv:path then path: */
    strcpy( TempPath, ProgName );
    if( AddSlash )      strcat( TempPath, "/" );
    strcat( TempPath, Path );
    
    FileLock = Lock( TempPath, ACCESS_READ );
    if( !FileLock ) {
        strcpy( TempPath, "PV:" );
        strcat( TempPath, Path );
        FileLock = Lock( TempPath, ACCESS_READ );
        if( !FileLock ) {
            strcpy( TempPath, Path );
            strcat( TempPath, ":" );
        }
    }

    if( FileLock )      UnLock( FileLock );
    DrawProcess->pr_WindowPtr = OldWinPtr;
    return TempPath;
}


#ifdef DEMO_INPUT

#include <devices/input.h>

static short
    Qualifier;
static struct IOStdReq
    *InputReqBlk;
static struct MsgPort
    *InputPort;
static struct InputEvent
    *FakeEvent;
static int
    InputOK,
    InputFailed = 1;


void InitInput( void )
{
    InputOK = 0;

    InputPort = CreatePort( 0L, 0L );
    if( !InputPort )    return;

    FakeEvent = AllocMem( sizeof( struct InputEvent ), MEMF_PUBLIC );
    if( !FakeEvent )    return;

    InputReqBlk = (struct IOStdReq *)
                CreateExtIO( InputPort, sizeof(struct IOStdReq) );
    if( !InputReqBlk )  return;

    InputFailed = OpenDevice(   "input.device", 0L,
                                (struct IORequest *)InputReqBlk, 0L );
    if( InputFailed )   return;

    InputOK = 1;
}



static int ParseKey( char *Name )
{
    static struct {
        char *Name;
        short Val;
    }
        Codes[] = {
            "1d", 0x68,         "1u", 0xE8,     "2d", 0x69,     "2u", 0xE9,
            "esc", 0x45,        "f1", 0x50,     "f2", 0x51,     "f3", 0x52,
            "f4", 0x53,         "f5", 0x54,     "f6", 0x55,     "f7", 0x56,
            "f8", 0x57,         "f9", 0x58,     "f10", 0x59,    "`", 0x00,
            "1", 0x01,          "2", 0x02,      "3", 0x03,      "4", 0x04,
            "5", 0x05,          "6", 0x06,      "7", 0x07,      "8", 0x08,
            "9", 0x09,          "0", 0x0A,      "-", 0x0B,      "=", 0x0C,
            "\\", 0x0D,         "bs", 0x41,     "del", 0x46,    "help", 0x5F,
            "tab", 0x42,        "q", 0x10,      "w", 0x11,      "e", 0x12,
            "r", 0x13,          "t", 0x14,      "y", 0x15,      "u", 0x16,
            "i", 0x17,          "o", 0x18,      "p", 0x19,      "[", 0x1A,
            "]", 0x1B,          "ret", 0x44,    "a", 0x20,      "s", 0x21,
            "d", 0x22,          "f", 0x23,      "g", 0x24,      "h", 0x25,
            "j", 0x26,          "k", 0x27,      "l", 0x28,      ";", 0x29,
            ":", 0x2A,          "z", 0x31,      "x", 0x32,      "c", 0x33,
            "v", 0x34,          "b", 0x35,      "n", 0x36,      "m", 0x37,
            ",", 0x38,          ".", 0x39,      "/", 0x3A,      "space", 0x40,
            "left", 0x4F,       "right", 0x4E,  "up", 0x4C,     "down", 0x4D,
            0L, 0,
        },
        Shifts[] = {
            "ls", IEQUALIFIER_LSHIFT,
            "rs", IEQUALIFIER_RSHIFT,
            "c", IEQUALIFIER_CONTROL,
            "la", IEQUALIFIER_LALT,
            "ra", IEQUALIFIER_RALT,
            "lc", IEQUALIFIER_LCOMMAND,
            "rc", IEQUALIFIER_RCOMMAND,
            0L, 0, 0,
        };
    int
        i;
    char
        *s;

    Qualifier = 0;
    do {
        s = strchr( Name, '-' );
        if( s ) {
            *s++ = 0;
            for( i = 0; Shifts[i].Name; i++ ) {
                if( stricmp( Shifts[i].Name, Name ) == 0 ) {
                    Qualifier |= Shifts[i].Val;
                    break;
                }
            }
            Name = s;
        }
    } while( s );

    for( i = 0; Codes[i].Name; i++ ) {
        if( stricmp( Codes[i].Name, Name ) == 0 ) {
            return (int)Codes[i].Val;
        }
    }

    return 0;
}


void GenEvent( char **Args, int NumArgs )
{
    int
        i;

    if( !InputOK )      return;

    FakeEvent->ie_NextEvent = 0;
    FakeEvent->ie_X = 0;
    FakeEvent->ie_Y = 0;
    FakeEvent->ie_Code = 0;
    FakeEvent->ie_Qualifier = 0;

    if( stricmp( Args[0], "WAIT" ) == 0 ) {
        Delay( atoi( Args[1] ) );
    }
    else if( stricmp( Args[0], "KEY" ) == 0 ) {
        FakeEvent->ie_Class = IECLASS_RAWKEY;
        for( i = 1; i < NumArgs; i++ ) {
            FakeEvent->ie_Code = ParseKey( Args[i] );
            FakeEvent->ie_Qualifier = Qualifier;
            if( !FakeEvent->ie_Code )   continue;

            InputReqBlk->io_Data = (APTR)FakeEvent;
            InputReqBlk->io_Command = IND_WRITEEVENT;
            InputReqBlk->io_Flags = 0;
            InputReqBlk->io_Length = sizeof(struct InputEvent);
            DoIO( (struct IORequest *)InputReqBlk );
        }
    }
    else if( stricmp( Args[0], "MOUSE" ) == 0 ) {
        FakeEvent->ie_Class = IECLASS_POINTERPOS;
        for( i = 1; i < NumArgs; i += 2 ) {
            FakeEvent->ie_X = atoi( Args[i] );
            FakeEvent->ie_Y = atoi( Args[i+1] );
            InputReqBlk->io_Data = (APTR)FakeEvent;
            InputReqBlk->io_Command = IND_WRITEEVENT;
            InputReqBlk->io_Flags = 0;
            InputReqBlk->io_Length = sizeof(struct InputEvent);
            DoIO( (struct IORequest *)InputReqBlk );
        }
    }
    else if( stricmp( Args[0], "BTN" ) == 0 ) {
        FakeEvent->ie_Class = IECLASS_RAWMOUSE;
        for( i = 1; i < NumArgs; i++ ) {
            FakeEvent->ie_Code = ParseKey( Args[i] );
            FakeEvent->ie_Qualifier = Qualifier;
            if( !FakeEvent->ie_Code )   continue;
            InputReqBlk->io_Data = (APTR)FakeEvent;
            InputReqBlk->io_Command = IND_WRITEEVENT;
            InputReqBlk->io_Flags = 0;
            InputReqBlk->io_Length = sizeof(struct InputEvent);
            DoIO( (struct IORequest *)InputReqBlk );
        }
    }

}


void TermInput( void )
{
    if( !InputFailed )  CloseDevice( (struct IORequest *)InputReqBlk );
    if( InputReqBlk )   DeleteExtIO( (struct IORequest *)InputReqBlk );
    if( FakeEvent )     FreeMem( FakeEvent, sizeof(struct InputEvent) );
    if( InputPort )     DeletePort( InputPort );
}


FILE
    *EventFile;

static void RecordQual( Msg )
struct IntuiMessage
    *Msg;
{
    if( Msg->Qualifier & IEQUALIFIER_LSHIFT )
        fprintf( EventFile, "ls-" );
    if( Msg->Qualifier & IEQUALIFIER_RSHIFT )
        fprintf( EventFile, "rs-" );
    if( Msg->Qualifier & IEQUALIFIER_CONTROL )
        fprintf( EventFile, "c-" );
    if( Msg->Qualifier & IEQUALIFIER_LALT )
        fprintf( EventFile, "la-" );
    if( Msg->Qualifier & IEQUALIFIER_RALT )
        fprintf( EventFile, "ra-" );
    if( Msg->Qualifier & IEQUALIFIER_LCOMMAND )
        fprintf( EventFile, "lc-" );
    if( Msg->Qualifier & IEQUALIFIER_RCOMMAND )
        fprintf( EventFile, "rc-" );
}

#define HELPKEY         95              /* RAW keycode of Help key-down */
#define UARROW          76
#define DARROW          77
#define RARROW          78
#define LARROW          79
#define FUNC1           80
#define FUNC2           81
#define FUNC3           82

void RecordEvent( struct IntuiMessage *Msg )
{
    int
        n, X, Y;

    if( !Msg || !EventFile )    return;

    X = Msg->IDCMPWindow->LeftEdge + Msg->MouseX;
    Y = Msg->IDCMPWindow->TopEdge + Msg->MouseY;

    switch( Msg->Class ) {
    case RAWKEY :
        switch( Msg->Code ) {
        case HELPKEY :  q = 1;  strcpy( s, "help" );    break;
        case LARROW :   q = 1;  strcpy( s, "left" );    break;
        case RARROW :   q = 1;  strcpy( s, "right" );   break;
        case UARROW :   q = 1;  strcpy( s, "up" );      break;
        case DARROW :   q = 1;  strcpy( s, "down" );    break;
        case FUNC1 :    q = 1;  strcpy( s, "f1" );      break;
        case FUNC2 :    q = 1;  strcpy( s, "f2" );      break;
        case FUNC3 :    q = 1;  strcpy( s, "f3" );      break;
        }
        break;
    case VANILLAKEY :
        q = 1;
        switch( Msg->Code ) {
        case 27 :       strcpy( s, "esc" );     break;
        case '\t' :     strcpy( s, "tab" );     break;
        case '\n' :     strcpy( s, "ret" );     break;
        case ' ' :      strcpy( s, "space" );   break;
        case '' :        strcpy( s, "bs" );      break;
        case 127 :      strcpy( s, "del" );     break;
        }
        fprintf( EventFile, "'Btn " );
        RecordQual( Msg );
        fprintf( EventFile, "%s'\n", s );
        break;

    case MENUPICK :
        if( Msg->Code == MENUNULL ) {
            fprintf( EventFile, "'Btn 2d 2u'\n" );
        }
        else {
            fprintf( EventFile, "'Btn 2d'; 'Mouse %d 0'\n", X );
            fprintf( EventFile, "'Mouse %d %d'; 'Btn 2u'\n", X, Y );
        }
        break;

    case MOUSEBUTTONS :
        fprintf( EventFile, "'Mouse %d %d'\n", X, Y );
        if( Msg->Code == SELECTDOWN ) {
            fprintf( EventFile, "'Btn " );
            RecordQual( Msg );
            fprintf( EventFile, "1d'\n" );
        }
        else if( Msg->Code == SELECTUP ) {
            fprintf( EventFile, "'Btn " );
            RecordQual( Msg );
            fprintf( EventFile, "1u'\n" );
        }
        break;

    case CLOSEWINDOW :
    case GADGETDOWN :
        fprintf( EventFile, "'Mouse %d %d'\n", X, Y );
        fprintf( EventFile, "'Btn " );
        RecordQual( Msg );
        fprintf( EventFile, "1d'\n" );
        break;

    case GADGETUP :
        /* TBD: String gadgets */
        fprintf( EventFile, "'Mouse %d %d'\n", X, Y );
        fprintf( EventFile, "'Btn 1u'\n" );
        break;

    case MOUSEMOVE :
        fprintf( EventFile, "'Mouse %d %d'/*MM*/\n", X, Y );
        break;
    }
}

#endif /* DEMO_INPUT */

float
    Accel[] = {
        (0.0000000000), (0.0000004768), (0.0000019074), 
        (0.0000042915), (0.0000076294), (0.0000119210), 
        (0.0000171663), (0.0000233653), (0.0000305180), 
        (0.0000386246), (0.0000476849), (0.0000576990), 
        (0.0000686669), (0.0000805887), (0.0000934645), 
        (0.0001072941), (0.0001220778), (0.0001378154), 
        (0.0001545072), (0.0001721530), (0.0001907531), 
        (0.0002103073), (0.0002308158), (0.0002522787), 
        (0.0002746959), (0.0002980676), (0.0003223939), 
        (0.0003476747), (0.0003739102), (0.0004011005), 
        (0.0004292456), (0.0004583455), (0.0004884005), 
        (0.0005194106), (0.0005513758), (0.0005842962), 
        (0.0006181720), (0.0006530033), (0.0006887901), 
        (0.0007255325), (0.0007632307), (0.0008018848), 
        (0.0008414948), (0.0008820609), (0.0009235832), 
        (0.0009660619), (0.0010094970), (0.0010538886), 
        (0.0010992370), (0.0011455422), (0.0011928043), 
        (0.0012410235), (0.0012902000), (0.0013403338), 
        (0.0013914252), (0.0014434742), (0.0014964811), 
        (0.0015504459), (0.0016053688), (0.0016612500), 
        (0.0017180897), (0.0017758880), (0.0018346450), 
        (0.0018943610), (0.0019550361), (0.0020166705), 
        (0.0020792643), (0.0021428178), (0.0022073312), 
        (0.0022728045), (0.0023392381), (0.0024066321), 
        (0.0024749866), (0.0025443020), (0.0026145783), 
        (0.0026858158), (0.0027580147), (0.0028311753), 
        (0.0029052976), (0.0029803820), (0.0030564287), 
        (0.0031334378), (0.0032114096), (0.0032903444), 
        (0.0033702423), (0.0034511035), (0.0035329284), 
        (0.0036157172), (0.0036994700), (0.0037841872), 
        (0.0038698689), (0.0039565155), (0.0040441272), 
        (0.0041327042), (0.0042222468), (0.0043127553), 
        (0.0044042299), (0.0044966708), (0.0045900785), 
        (0.0046844530), (0.0047797948), (0.0048761040), 
        (0.0049733811), (0.0050716261), (0.0051708395), 
        (0.0052710215), (0.0053721724), (0.0054742926), 
        (0.0055773822), (0.0056814417), (0.0057864712), 
        (0.0058924712), (0.0059994420), (0.0061073837), 
        (0.0062162969), (0.0063261817), (0.0064370385), 
        (0.0065488677), (0.0066616695), (0.0067754443), 
        (0.0068901925), (0.0070059143), (0.0071226100), 
        (0.0072402802), (0.0073589250), (0.0074785449), 
        (0.0075991402), (0.0077207112), (0.0078432584), 
        (0.0079667820), (0.0080912824), (0.0082167600), 
        (0.0083432153), (0.0084706484), (0.0085990599), 
        (0.0087284501), (0.0088588194), (0.0089901682), 
        (0.0091224968), (0.0092558057), (0.0093900952), 
        (0.0095253658), (0.0096616179), (0.0097988518), 
        (0.0099370680), (0.0100762668), (0.0102164488), 
        (0.0103576142), (0.0104997636), (0.0106428974), 
        (0.0107870159), (0.0109321197), (0.0110782091), 
        (0.0112252845), (0.0113733465), (0.0115223955), 
        (0.0116724319), (0.0118234562), (0.0119754687), 
        (0.0121284701), (0.0122824607), (0.0124374409), 
        (0.0125934114), (0.0127503725), (0.0129083246), 
        (0.0130672684), (0.0132272042), (0.0133881326), 
        (0.0135500539), (0.0137129688), (0.0138768777), 
        (0.0140417812), (0.0142076796), (0.0143745735), 
        (0.0145424634), (0.0147113499), (0.0148812334), 
        (0.0150521144), (0.0152239935), (0.0153968712), 
        (0.0155707480), (0.0157456245), (0.0159215011), 
        (0.0160983785), (0.0162762571), (0.0164551375), 
        (0.0166350203), (0.0168159059), (0.0169977950), 
        (0.0171806882), (0.0173645858), (0.0175494886), 
        (0.0177353972), (0.0179223119), (0.0181102336), 
        (0.0182991626), (0.0184890997), (0.0186800453), 
        (0.0188720001), (0.0190649647), (0.0192589397), 
        (0.0194539256), (0.0196499231), (0.0198469328), 
        (0.0200449553), (0.0202439912), (0.0204440411), 
        (0.0206451056), (0.0208471854), (0.0210502811), 
        (0.0212543933), (0.0214595227), (0.0216656699), 
        (0.0218728355), (0.0220810202), (0.0222902247), 
        (0.0225004496), (0.0227116955), (0.0229239631), 
        (0.0231372532), (0.0233515663), (0.0235669031), 
        (0.0237832643), (0.0240006507), (0.0242190628), 
        (0.0244385013), (0.0246589670), (0.0248804606), 
        (0.0251029827), (0.0253265341), (0.0255511154), 
        (0.0257767274), (0.0260033709), (0.0262310464), 
        (0.0264597547), (0.0266894967), (0.0269202729), 
        (0.0271520842), (0.0273849312), (0.0276188148), 
        (0.0278537356), (0.0280896945), (0.0283266921), 
        (0.0285647292), (0.0288038067), (0.0290439252), 
        (0.0292850856), (0.0295272886), (0.0297705350), 
        (0.0300148255), (0.0302601611), (0.0305065424), 
        (0.0307539702), (0.0310024455), (0.0312519689), 
        (0.0315025413), (0.0317541634), (0.0320068362), 
        (0.0322605605), (0.0325153370), (0.0327711666), 
        (0.0330280501), (0.0332859884), (0.0335449823), 
        (0.0338050327), (0.0340661404), (0.0343283063), 
        (0.0345915312), (0.0348558160), (0.0351211616), 
        (0.0353875688), (0.0356550386), (0.0359235718), 
        (0.0361931693), (0.0364638320), (0.0367355608), 
        (0.0370083566), (0.0372822203), (0.0375571528), 
        (0.0378331550), (0.0381102279), (0.0383883724), 
        (0.0386675894), (0.0389478798), (0.0392292446), 
        (0.0395116848), (0.0397952012), (0.0400797949), 
        (0.0403654667), (0.0406522177), (0.0409400488), 
        (0.0412289610), (0.0415189553), (0.0418100326), 
        (0.0421021940), (0.0423954404), (0.0426897728), 
        (0.0429851923), (0.0432816998), (0.0435792963), 
        (0.0438779829), (0.0441777606), (0.0444786305), 
        (0.0447805934), (0.0450836506), (0.0453878030), 
        (0.0456930516), (0.0459993976), (0.0463068420), 
        (0.0466153858), (0.0469250301), (0.0472357760), 
        (0.0475476246), (0.0478605770), (0.0481746341), 
        (0.0484897972), (0.0488060674), (0.0491234456), 
        (0.0494419332), (0.0497615310), (0.0500822404), 
        (0.0504040624), (0.0507269981), (0.0510510487), 
        (0.0513762153), (0.0517024990), (0.0520299011), 
        (0.0523584227), (0.0526880649), (0.0530188290), 
        (0.0533507160), (0.0536837272), (0.0540178637), 
        (0.0543531268), (0.0546895177), (0.0550270375), 
        (0.0553656875), (0.0557054688), (0.0560463828), 
        (0.0563884306), (0.0567316135), (0.0570759326), 
        (0.0574213893), (0.0577679849), (0.0581157204), 
        (0.0584645973), (0.0588146168), (0.0591657802), 
        (0.0595180886), (0.0598715436), (0.0602261462), 
        (0.0605818979), (0.0609387999), (0.0612968536), 
        (0.0616560602), (0.0620164211), (0.0623779376), 
        (0.0627406111), (0.0631044429), (0.0634694343), 
        (0.0638355868), (0.0642029016), (0.0645713801), 
        (0.0649410238), (0.0653118339), (0.0656838120), 
        (0.0660569593), (0.0664312773), (0.0668067674), 
        (0.0671834310), (0.0675612695), (0.0679402844), 
        (0.0683204771), (0.0687018490), (0.0690844016), 
        (0.0694681364), (0.0698530547), (0.0702391581), 
        (0.0706264481), (0.0710149261), (0.0714045936), 
        (0.0717954522), (0.0721875033), (0.0725807484), 
        (0.0729751891), (0.0733708269), (0.0737676633), 
        (0.0741656999), (0.0745649381), (0.0749653797), 
        (0.0753670261), (0.0757698789), (0.0761739396), 
        (0.0765792099), (0.0769856914), (0.0773933857), 
        (0.0778022943), (0.0782124189), (0.0786237611), 
        (0.0790363226), (0.0794501049), (0.0798651098), 
        (0.0802813388), (0.0806987937), (0.0811174761), 
        (0.0815373877), (0.0819585301), (0.0823809052), 
        (0.0828045145), (0.0832293598), (0.0836554429), 
        (0.0840827653), (0.0845113289), (0.0849411355), 
        (0.0853721867), (0.0858044843), (0.0862380302), 
        (0.0866728260), (0.0871088736), (0.0875461747), 
        (0.0879847312), (0.0884245448), (0.0888656175), 
        (0.0893079509), (0.0897515471), (0.0901964077), 
        (0.0906425347), (0.0910899299), (0.0915385952), 
        (0.0919885325), (0.0924397437), (0.0928922306), 
        (0.0933459952), (0.0938010395), (0.0942573652), 
        (0.0947149745), (0.0951738691), (0.0956340511), 
        (0.0960955225), (0.0965582852), (0.0970223412), 
        (0.0974876925), (0.0979543410), (0.0984222889), 
        (0.0988915382), (0.0993620908), (0.0998339488), 
        (0.1003071143), (0.1007815894), (0.1012573760), 
        (0.1017344764), (0.1022128925), (0.1026926265), 
        (0.1031736806), (0.1036560568), (0.1041397572), 
        (0.1046247840), (0.1051111395), (0.1055988256), 
        (0.1060878447), (0.1065781989), (0.1070698904), 
        (0.1075629214), (0.1080572942), (0.1085530109), 
        (0.1090500738), (0.1095484852), (0.1100482474), 
        (0.1105493625), (0.1110518330), (0.1115556610), 
        (0.1120608489), (0.1125673991), (0.1130753139), 
        (0.1135845955), (0.1140952465), (0.1146072690), 
        (0.1151206656), (0.1156354386), (0.1161515904), 
        (0.1166691234), (0.1171880401), (0.1177083429), 
        (0.1182300343), (0.1187531167), (0.1192775926), 
        (0.1198034645), (0.1203307348), (0.1208594062), 
        (0.1213894812), (0.1219209622), (0.1224538519), 
        (0.1229881527), (0.1235238674), (0.1240609984), 
        (0.1245995484), (0.1251395201), (0.1256809159), 
        (0.1262237387), (0.1267679910), (0.1273136755), 
        (0.1278607950), (0.1284093521), (0.1289593495), 
        (0.1295107899), (0.1300636762), (0.1306180110), 
        (0.1311737972), (0.1317310375), (0.1322897347), 
        (0.1328498917), (0.1334115113), (0.1339745962), 
        (0.1345391495), (0.1351051738), (0.1356726723), 
        (0.1362416477), (0.1368121029), (0.1373840410), 
        (0.1379574648), (0.1385323774), (0.1391087816), 
        (0.1396866806), (0.1402660773), (0.1408469747), 
        (0.1414293759), (0.1420132840), (0.1425987020), 
        (0.1431856331), (0.1437740803), (0.1443640467), 
        (0.1449555356), (0.1455485501), (0.1461430933), 
        (0.1467391685), (0.1473367788), (0.1479359275), 
        (0.1485366179), (0.1491388532), (0.1497426367), 
        (0.1503479716), (0.1509548614), (0.1515633093), 
        (0.1521733187), (0.1527848930), (0.1533980356), 
        (0.1540127498), (0.1546290391), (0.1552469070), 
        (0.1558663569), (0.1564873923), (0.1571100167), 
        (0.1577342337), (0.1583600467), (0.1589874594), 
        (0.1596164752), (0.1602470979), (0.1608793311), 
        (0.1615131783), (0.1621486433), (0.1627857297), 
        (0.1634244413), (0.1640647817), (0.1647067547), 
        (0.1653503641), (0.1659956137), (0.1666425073), 
        (0.1672910486), (0.1679412417), (0.1685930902), 
        (0.1692465982), (0.1699017695), (0.1705586082), 
        (0.1712171181), (0.1718773032), (0.1725391676), 
        (0.1732027153), (0.1738679503), (0.1745348768), 
        (0.1752034987), (0.1758738204), (0.1765458458), 
        (0.1772195792), (0.1778950248), (0.1785721868), 
        (0.1792510694), (0.1799316770), (0.1806140137), 
        (0.1812980841), (0.1819838923), (0.1826714428), 
        (0.1833607399), (0.1840517882), (0.1847445920), 
        (0.1854391558), (0.1861354842), (0.1868335816), 
        (0.1875334526), (0.1882351019), (0.1889385340), 
        (0.1896437536), (0.1903507653), (0.1910595739), 
        (0.1917701840), (0.1924826004), (0.1931968280), 
        (0.1939128715), (0.1946307358), (0.1953504257), 
        (0.1960719461), (0.1967953020), (0.1975204984), 
        (0.1982475402), (0.1989764324), (0.1997071802), 
        (0.2004397886), (0.2011742627), (0.2019106077), 
        (0.2026488287), (0.2033889310), (0.2041309198), 
        (0.2048748005), (0.2056205782), (0.2063682584), 
        (0.2071178465), (0.2078693478), (0.2086227678), 
        (0.2093781121), (0.2101353860), (0.2108945953), 
        (0.2116557454), (0.2124188420), (0.2131838907), 
        (0.2139508973), (0.2147198675), (0.2154908071), 
        (0.2162637218), (0.2170386176), (0.2178155003), 
        (0.2185943759), (0.2193752502), (0.2201581294), 
        (0.2209430194), (0.2217299263), (0.2225188564), 
        (0.2233098156), (0.2241028103), (0.2248978467), 
        (0.2256949310), (0.2264940697), (0.2272952690), 
        (0.2280985354), (0.2289038754), (0.2297112954), 
        (0.2305208020), (0.2313324019), (0.2321461015), 
        (0.2329619077), (0.2337798272), (0.2345998666), 
        (0.2354220329), (0.2362463329), (0.2370727735), 
        (0.2379013618), (0.2387321046), (0.2395650091), 
        (0.2404000823), (0.2412373315), (0.2420767639), 
        (0.2429183866), (0.2437622071), (0.2446082327), 
        (0.2454564708), (0.2463069288), (0.2471596144), 
        (0.2480145350), (0.2488716983), (0.2497311120), 
        (0.2505927839), (0.2514567217), (0.2523229333), 
        (0.2531914266), (0.2540622095), (0.2549352902), 
        (0.2558106766), (0.2566883770), (0.2575683995), 
        (0.2584507524), (0.2593354441), (0.2602224829), 
        (0.2611118772), (0.2620036357), (0.2628977668), 
        (0.2637942793), (0.2646931818), (0.2655944831), 
        (0.2664981920), (0.2674043175), (0.2683128685), 
        (0.2692238542), (0.2701372835), (0.2710531657), 
        (0.2719715101), (0.2728923259), (0.2738156226), 
        (0.2747414096), (0.2756696966), (0.2766004931), 
        (0.2775338088), (0.2784696535), (0.2794080370), 
        (0.2803489694), (0.2812924605), (0.2822385205), 
        (0.2831871596), (0.2841383880), (0.2850922160), 
        (0.2860486541), (0.2870077127), (0.2879694025), 
        (0.2889337342), (0.2899007184), (0.2908703661), 
        (0.2918426882), (0.2928176957), (0.2937953997), 
        (0.2947758115), (0.2957589424), (0.2967448037), 
        (0.2977334070), (0.2987247639), (0.2997188860), 
        (0.3007157852), (0.3017154733), (0.3027179624), 
        (0.3037232645), (0.3047313918), (0.3057423567), 
        (0.3067561716), (0.3077728490), (0.3087924014), 
        (0.3098148417), (0.3108401828), (0.3118684375), 
        (0.3128996190), (0.3139337404), (0.3149708151), 
        (0.3160108565), (0.3170538782), (0.3180998938), 
        (0.3191489171), (0.3202009621), (0.3212560428), 
        (0.3223141734), (0.3233753682), (0.3244396416), 
        (0.3255070083), (0.3265774828), (0.3276510801), 
        (0.3287278152), (0.3298077031), (0.3308907591), 
        (0.3319769987), (0.3330664374), (0.3341590909), 
        (0.3352549751), (0.3363541059), (0.3374564995), 
        (0.3385621722), (0.3396711406), (0.3407834212), 
        (0.3418990308), (0.3430179864), (0.3441403051), 
        (0.3452660042), (0.3463951012), (0.3475276137), 
        (0.3486635596), (0.3498029567), (0.3509458234), 
        (0.3520921779), (0.3532420389), (0.3543954249), 
        (0.3555523551), (0.3567128484), (0.3578769243), 
        (0.3590446022), (0.3602159018), (0.3613908431), 
        (0.3625694462), (0.3637517315), (0.3649377196), 
        (0.3661274311), (0.3673208872), (0.3685181090), 
        (0.3697191180), (0.3709239360), (0.3721325847), 
        (0.3733450865), (0.3745614637), (0.3757817389), 
        (0.3770059351), (0.3782340754), (0.3794661833), 
        (0.3807022824), (0.3819423966), (0.3831865503), 
        (0.3844347678), (0.3856870740), (0.3869434939), 
        (0.3882040528), (0.3894687764), (0.3907376907), 
        (0.3920108218), (0.3932881964), (0.3945698412), 
        (0.3958557835), (0.3971460507), (0.3984406707), 
        (0.3997396716), (0.4010430820), (0.4023509306), 
        (0.4036632468), (0.4049800600), (0.4063014003), 
        (0.4076272977), (0.4089577831), (0.4102928876), 
        (0.4116326424), (0.4129770796), (0.4143262312), 
        (0.4156801301), (0.4170388092), (0.4184023020), 
        (0.4197706426), (0.4211438652), (0.4225220048), 
        (0.4239050965), (0.4252931762), (0.4266862800), 
        (0.4280844447), (0.4294877076), (0.4308961062), 
        (0.4323096789), (0.4337284643), (0.4351525018), 
        (0.4365818312), (0.4380164928), (0.4394565277), 
        (0.4409019772), (0.4423528836), (0.4438092896), 
        (0.4452712383), (0.4467387739), (0.4482119408), 
        (0.4496907843), (0.4511753503), (0.4526656854), 
        (0.4541618367), (0.4556638523), (0.4571717808), 
        (0.4586856716), (0.4602055750), (0.4617315418), 
        (0.4632636238), (0.4648018735), (0.4663463442), 
        (0.4678970901), (0.4694541661), (0.4710176283), 
        (0.4725875334), (0.4741639391), (0.4757469041), 
        (0.4773364879), (0.4789327511), (0.4805357553), 
        (0.4821455631), (0.4837622382), (0.4853858452), 
        (0.4870164501), (0.4886541196), (0.4902989220), 
        (0.4919509265), (0.4936102036), (0.4952768250), 
        (0.4969508637), (0.4986323940), (0.5003214916), 
        (0.5020182334), (0.5037226979), (0.5054349649), 
        (0.5071551157), (0.5088832331), (0.5106194016), 
        (0.5123637072), (0.5141162375), (0.5158770817), 
        (0.5176463310), (0.5194240783), (0.5212104180), 
        (0.5230054469), (0.5248092633), (0.5266219677), 
        (0.5284436626), (0.5302744526), (0.5321144445), 
        (0.5339637473), (0.5358224722), (0.5376907330), 
        (0.5395686455), (0.5414563286), (0.5433539033), 
        (0.5452614934), (0.5471792256), (0.5491072292), 
        (0.5510456366), (0.5529945831), (0.5549542071), 
        (0.5569246504), (0.5589060580), (0.5608985782), 
        (0.5629023631), (0.5649175683), (0.5669443531), 
        (0.5689828810), (0.5710333194), (0.5730958400), 
        (0.5751706185), (0.5772578357), (0.5793576765), 
        (0.5814703311), (0.5835959945), (0.5857348668), 
        (0.5878871538), (0.5900530668), (0.5922328229), 
        (0.5944266452), (0.5966347634), (0.5988574134), 
        (0.6010948383), (0.6033472879), (0.6056150198), 
        (0.6078982990), (0.6101973989), (0.6125126010), 
        (0.6148441957), (0.6171924825), (0.6195577705), 
        (0.6219403788), (0.6243406371), (0.6267588856), 
        (0.6291954766), (0.6316507739), (0.6341251542), 
        (0.6366190073), (0.6391327369), (0.6416667613), 
        (0.6442215142), (0.6467974453), (0.6493950214), 
        (0.6520147273), (0.6546570666), (0.6573225629), 
        (0.6600117607), (0.6627252271), (0.6654635525), 
        (0.6682273525), (0.6710172692), (0.6738339727), 
        (0.6766781631), (0.6795505723), (0.6824519661), 
        (0.6853831463), (0.6883449533), (0.6913382690), 
        (0.6943640189), (0.6974231761), (0.7005167644), 
        (0.7036458619), (0.7068116058), (0.7100151960), 
        (0.7132579013), (0.7165410638), (0.7198661062), 
        (0.7232345378), (0.7266479626), (0.7301080878), 
        (0.7336167331), (0.7371758419), (0.7407874927), 
        (0.7444539132), (0.7481774957), (0.7519608146), 
        (0.7558066463), (0.7597179925), (0.7636981064), 
        (0.7677505235), (0.7718790969), (0.7760880393), 
        (0.7803819712), (0.7847659795), (0.7892456850), 
        (0.7938273257), (0.7985178553), (0.8033250645), 
        (0.8082577288), (0.8133257931), (0.8185406020), 
        (0.8239151927), (0.8294646715), (0.8352067057), 
        (0.8411621769), (0.8473560650), (0.8538186728), 
        (0.8605873658), (0.8677091183), (0.8752443795), 
        (0.8832732038), (0.8919055148), (0.9012995282), 
        (0.9116980113), (0.9235095305), (0.9375305250), 
        (0.9558166171), (1.0000000000), 
    },
    Decel[] = {
        (0.0000000000), (0.0441833829), (0.0624694750), 
        (0.0764904695), (0.0883019887), (0.0987004718), 
        (0.1080944852), (0.1167267962), (0.1247556205), 
        (0.1322908817), (0.1394126342), (0.1461813272), 
        (0.1526439350), (0.1588378231), (0.1647932943), 
        (0.1705353285), (0.1760848073), (0.1814593980), 
        (0.1866742069), (0.1917422712), (0.1966749355), 
        (0.2014821447), (0.2061726743), (0.2107543150), 
        (0.2152340205), (0.2196180288), (0.2239119607), 
        (0.2281209031), (0.2322494765), (0.2363018936), 
        (0.2402820075), (0.2441933537), (0.2480391854), 
        (0.2518225043), (0.2555460868), (0.2592125073), 
        (0.2628241581), (0.2663832669), (0.2698919122), 
        (0.2733520374), (0.2767654622), (0.2801338938), 
        (0.2834589362), (0.2867420987), (0.2899848040), 
        (0.2931883942), (0.2963541381), (0.2994832356), 
        (0.3025768239), (0.3056359811), (0.3086617310), 
        (0.3116550467), (0.3146168537), (0.3175480339), 
        (0.3204494277), (0.3233218369), (0.3261660273), 
        (0.3289827308), (0.3317726475), (0.3345364475), 
        (0.3372747729), (0.3399882393), (0.3426774371), 
        (0.3453429334), (0.3479852727), (0.3506049786), 
        (0.3532025547), (0.3557784858), (0.3583332387), 
        (0.3608672631), (0.3633809927), (0.3658748458), 
        (0.3683492261), (0.3708045234), (0.3732411144), 
        (0.3756593629), (0.3780596212), (0.3804422295), 
        (0.3828075175), (0.3851558043), (0.3874873990), 
        (0.3898026011), (0.3921017010), (0.3943849802), 
        (0.3966527121), (0.3989051617), (0.4011425866), 
        (0.4033652366), (0.4055733548), (0.4077671771), 
        (0.4099469332), (0.4121128462), (0.4142651332), 
        (0.4164040055), (0.4185296689), (0.4206423235), 
        (0.4227421643), (0.4248293815), (0.4269041600), 
        (0.4289666806), (0.4310171190), (0.4330556469), 
        (0.4350824317), (0.4370976369), (0.4391014218), 
        (0.4410939420), (0.4430753496), (0.4450457929), 
        (0.4470054169), (0.4489543634), (0.4508927708), 
        (0.4528207744), (0.4547385066), (0.4566460967), 
        (0.4585436714), (0.4604313545), (0.4623092670), 
        (0.4641775278), (0.4660362527), (0.4678855555), 
        (0.4697255474), (0.4715563374), (0.4733780323), 
        (0.4751907367), (0.4769945531), (0.4787895820), 
        (0.4805759217), (0.4823536690), (0.4841229183), 
        (0.4858837625), (0.4876362928), (0.4893805984), 
        (0.4911167669), (0.4928448843), (0.4945650351), 
        (0.4962773021), (0.4979817666), (0.4996785084), 
        (0.5013676060), (0.5030491363), (0.5047231750), 
        (0.5063897964), (0.5080490735), (0.5097010780), 
        (0.5113458804), (0.5129835499), (0.5146141548), 
        (0.5162377618), (0.5178544369), (0.5194642447), 
        (0.5210672489), (0.5226635121), (0.5242530959), 
        (0.5258360609), (0.5274124666), (0.5289823717), 
        (0.5305458339), (0.5321029099), (0.5336536558), 
        (0.5351981265), (0.5367363762), (0.5382684582), 
        (0.5397944250), (0.5413143284), (0.5428282192), 
        (0.5443361477), (0.5458381633), (0.5473343146), 
        (0.5488246497), (0.5503092157), (0.5517880592), 
        (0.5532612261), (0.5547287617), (0.5561907104), 
        (0.5576471164), (0.5590980228), (0.5605434723), 
        (0.5619835072), (0.5634181688), (0.5648474982), 
        (0.5662715357), (0.5676903211), (0.5691038938), 
        (0.5705122924), (0.5719155553), (0.5733137200), 
        (0.5747068238), (0.5760949035), (0.5774779952), 
        (0.5788561348), (0.5802293574), (0.5815976980), 
        (0.5829611908), (0.5843198699), (0.5856737688), 
        (0.5870229204), (0.5883673576), (0.5897071124), 
        (0.5910422169), (0.5923727023), (0.5936985997), 
        (0.5950199400), (0.5963367532), (0.5976490694), 
        (0.5989569180), (0.6002603284), (0.6015593293), 
        (0.6028539493), (0.6041442165), (0.6054301588), 
        (0.6067118036), (0.6079891782), (0.6092623093), 
        (0.6105312236), (0.6117959472), (0.6130565061), 
        (0.6143129260), (0.6155652322), (0.6168134497), 
        (0.6180576034), (0.6192977176), (0.6205338167), 
        (0.6217659246), (0.6229940649), (0.6242182611), 
        (0.6254385363), (0.6266549135), (0.6278674153), 
        (0.6290760640), (0.6302808820), (0.6314818910), 
        (0.6326791128), (0.6338725689), (0.6350622804), 
        (0.6362482685), (0.6374305538), (0.6386091569), 
        (0.6397840982), (0.6409553978), (0.6421230757), 
        (0.6432871516), (0.6444476449), (0.6456045751), 
        (0.6467579611), (0.6479078221), (0.6490541766), 
        (0.6501970433), (0.6513364404), (0.6524723863), 
        (0.6536048988), (0.6547339958), (0.6558596949), 
        (0.6569820136), (0.6581009692), (0.6592165788), 
        (0.6603288594), (0.6614378278), (0.6625435005), 
        (0.6636458941), (0.6647450249), (0.6658409091), 
        (0.6669335626), (0.6680230013), (0.6691092409), 
        (0.6701922969), (0.6712721848), (0.6723489199), 
        (0.6734225172), (0.6744929917), (0.6755603584), 
        (0.6766246318), (0.6776858266), (0.6787439572), 
        (0.6797990379), (0.6808510829), (0.6819001062), 
        (0.6829461218), (0.6839891435), (0.6850291849), 
        (0.6860662596), (0.6871003810), (0.6881315625), 
        (0.6891598172), (0.6901851583), (0.6912075986), 
        (0.6922271510), (0.6932438284), (0.6942576433), 
        (0.6952686082), (0.6962767355), (0.6972820376), 
        (0.6982845267), (0.6992842148), (0.7002811140), 
        (0.7012752361), (0.7022665930), (0.7032551963), 
        (0.7042410576), (0.7052241885), (0.7062046003), 
        (0.7071823043), (0.7081573118), (0.7091296339), 
        (0.7100992816), (0.7110662658), (0.7120305975), 
        (0.7129922873), (0.7139513459), (0.7149077840), 
        (0.7158616120), (0.7168128404), (0.7177614795), 
        (0.7187075395), (0.7196510306), (0.7205919630), 
        (0.7215303465), (0.7224661912), (0.7233995069), 
        (0.7243303034), (0.7252585904), (0.7261843774), 
        (0.7271076741), (0.7280284899), (0.7289468343), 
        (0.7298627165), (0.7307761458), (0.7316871315), 
        (0.7325956825), (0.7335018080), (0.7344055169), 
        (0.7353068182), (0.7362057207), (0.7371022332), 
        (0.7379963643), (0.7388881228), (0.7397775171), 
        (0.7406645559), (0.7415492476), (0.7424316005), 
        (0.7433116230), (0.7441893234), (0.7450647098), 
        (0.7459377905), (0.7468085734), (0.7476770667), 
        (0.7485432783), (0.7494072161), (0.7502688880), 
        (0.7511283017), (0.7519854650), (0.7528403856), 
        (0.7536930712), (0.7545435292), (0.7553917673), 
        (0.7562377929), (0.7570816134), (0.7579232361), 
        (0.7587626685), (0.7595999177), (0.7604349909), 
        (0.7612678954), (0.7620986382), (0.7629272265), 
        (0.7637536671), (0.7645779671), (0.7654001334), 
        (0.7662201728), (0.7670380923), (0.7678538985), 
        (0.7686675981), (0.7694791980), (0.7702887046), 
        (0.7710961246), (0.7719014646), (0.7727047310), 
        (0.7735059303), (0.7743050690), (0.7751021533), 
        (0.7758971897), (0.7766901844), (0.7774811436), 
        (0.7782700737), (0.7790569806), (0.7798418706), 
        (0.7806247498), (0.7814056241), (0.7821844997), 
        (0.7829613824), (0.7837362782), (0.7845091929), 
        (0.7852801325), (0.7860491027), (0.7868161093), 
        (0.7875811580), (0.7883442546), (0.7891054047), 
        (0.7898646140), (0.7906218879), (0.7913772322), 
        (0.7921306522), (0.7928821535), (0.7936317416), 
        (0.7943794218), (0.7951251995), (0.7958690802), 
        (0.7966110690), (0.7973511713), (0.7980893923), 
        (0.7988257373), (0.7995602114), (0.8002928198), 
        (0.8010235676), (0.8017524598), (0.8024795016), 
        (0.8032046980), (0.8039280539), (0.8046495743), 
        (0.8053692642), (0.8060871285), (0.8068031720), 
        (0.8075173996), (0.8082298160), (0.8089404261), 
        (0.8096492347), (0.8103562464), (0.8110614660), 
        (0.8117648981), (0.8124665474), (0.8131664184), 
        (0.8138645158), (0.8145608442), (0.8152554080), 
        (0.8159482118), (0.8166392601), (0.8173285572), 
        (0.8180161077), (0.8187019159), (0.8193859863), 
        (0.8200683230), (0.8207489306), (0.8214278132), 
        (0.8221049752), (0.8227804208), (0.8234541542), 
        (0.8241261796), (0.8247965013), (0.8254651232), 
        (0.8261320497), (0.8267972847), (0.8274608324), 
        (0.8281226968), (0.8287828819), (0.8294413918), 
        (0.8300982305), (0.8307534018), (0.8314069098), 
        (0.8320587583), (0.8327089514), (0.8333574927), 
        (0.8340043863), (0.8346496359), (0.8352932453), 
        (0.8359352183), (0.8365755587), (0.8372142703), 
        (0.8378513567), (0.8384868217), (0.8391206689), 
        (0.8397529021), (0.8403835248), (0.8410125406), 
        (0.8416399533), (0.8422657663), (0.8428899833), 
        (0.8435126077), (0.8441336431), (0.8447530930), 
        (0.8453709609), (0.8459872502), (0.8466019644), 
        (0.8472151070), (0.8478266813), (0.8484366907), 
        (0.8490451386), (0.8496520284), (0.8502573633), 
        (0.8508611468), (0.8514633821), (0.8520640725), 
        (0.8526632212), (0.8532608315), (0.8538569067), 
        (0.8544514499), (0.8550444644), (0.8556359533), 
        (0.8562259197), (0.8568143669), (0.8574012980), 
        (0.8579867160), (0.8585706241), (0.8591530253), 
        (0.8597339227), (0.8603133194), (0.8608912184), 
        (0.8614676226), (0.8620425352), (0.8626159590), 
        (0.8631878971), (0.8637583523), (0.8643273277), 
        (0.8648948262), (0.8654608505), (0.8660254038), 
        (0.8665884887), (0.8671501083), (0.8677102653), 
        (0.8682689625), (0.8688262028), (0.8693819890), 
        (0.8699363238), (0.8704892101), (0.8710406505), 
        (0.8715906479), (0.8721392050), (0.8726863245), 
        (0.8732320090), (0.8737762613), (0.8743190841), 
        (0.8748604799), (0.8754004516), (0.8759390016), 
        (0.8764761326), (0.8770118473), (0.8775461481), 
        (0.8780790378), (0.8786105188), (0.8791405938), 
        (0.8796692652), (0.8801965355), (0.8807224074), 
        (0.8812468833), (0.8817699657), (0.8822916571), 
        (0.8828119599), (0.8833308766), (0.8838484096), 
        (0.8843645614), (0.8848793344), (0.8853927310), 
        (0.8859047535), (0.8864154045), (0.8869246861), 
        (0.8874326009), (0.8879391511), (0.8884443390), 
        (0.8889481670), (0.8894506375), (0.8899517526), 
        (0.8904515148), (0.8909499262), (0.8914469891), 
        (0.8919427058), (0.8924370786), (0.8929301096), 
        (0.8934218011), (0.8939121553), (0.8944011744), 
        (0.8948888605), (0.8953752160), (0.8958602428), 
        (0.8963439432), (0.8968263194), (0.8973073735), 
        (0.8977871075), (0.8982655236), (0.8987426240), 
        (0.8992184106), (0.8996928857), (0.9001660512), 
        (0.9006379092), (0.9011084618), (0.9015777111), 
        (0.9020456590), (0.9025123075), (0.9029776588), 
        (0.9034417148), (0.9039044775), (0.9043659489), 
        (0.9048261309), (0.9052850255), (0.9057426348), 
        (0.9061989605), (0.9066540048), (0.9071077694), 
        (0.9075602563), (0.9080114675), (0.9084614048), 
        (0.9089100701), (0.9093574653), (0.9098035923), 
        (0.9102484529), (0.9106920491), (0.9111343825), 
        (0.9115754552), (0.9120152688), (0.9124538253), 
        (0.9128911264), (0.9133271740), (0.9137619698), 
        (0.9141955157), (0.9146278133), (0.9150588645), 
        (0.9154886711), (0.9159172347), (0.9163445571), 
        (0.9167706402), (0.9171954855), (0.9176190948), 
        (0.9180414699), (0.9184626123), (0.9188825239), 
        (0.9193012063), (0.9197186612), (0.9201348902), 
        (0.9205498951), (0.9209636774), (0.9213762389), 
        (0.9217875811), (0.9221977057), (0.9226066143), 
        (0.9230143086), (0.9234207901), (0.9238260604), 
        (0.9242301211), (0.9246329739), (0.9250346203), 
        (0.9254350619), (0.9258343001), (0.9262323367), 
        (0.9266291731), (0.9270248109), (0.9274192516), 
        (0.9278124967), (0.9282045478), (0.9285954064), 
        (0.9289850739), (0.9293735519), (0.9297608419), 
        (0.9301469453), (0.9305318636), (0.9309155984), 
        (0.9312981510), (0.9316795229), (0.9320597156), 
        (0.9324387305), (0.9328165690), (0.9331932326), 
        (0.9335687227), (0.9339430407), (0.9343161880), 
        (0.9346881661), (0.9350589762), (0.9354286199), 
        (0.9357970984), (0.9361644132), (0.9365305657), 
        (0.9368955571), (0.9372593889), (0.9376220624), 
        (0.9379835789), (0.9383439398), (0.9387031464), 
        (0.9390612001), (0.9394181021), (0.9397738538), 
        (0.9401284564), (0.9404819114), (0.9408342198), 
        (0.9411853832), (0.9415354027), (0.9418842796), 
        (0.9422320151), (0.9425786107), (0.9429240674), 
        (0.9432683865), (0.9436115694), (0.9439536172), 
        (0.9442945312), (0.9446343125), (0.9449729625), 
        (0.9453104823), (0.9456468732), (0.9459821363), 
        (0.9463162728), (0.9466492840), (0.9469811710), 
        (0.9473119351), (0.9476415773), (0.9479700989), 
        (0.9482975010), (0.9486237847), (0.9489489513), 
        (0.9492730019), (0.9495959376), (0.9499177596), 
        (0.9502384690), (0.9505580668), (0.9508765544), 
        (0.9511939326), (0.9515102028), (0.9518253659), 
        (0.9521394230), (0.9524523754), (0.9527642240), 
        (0.9530749699), (0.9533846142), (0.9536931580), 
        (0.9540006024), (0.9543069484), (0.9546121970), 
        (0.9549163494), (0.9552194066), (0.9555213695), 
        (0.9558222394), (0.9561220171), (0.9564207037), 
        (0.9567183002), (0.9570148077), (0.9573102272), 
        (0.9576045596), (0.9578978060), (0.9581899674), 
        (0.9584810447), (0.9587710390), (0.9590599512), 
        (0.9593477823), (0.9596345333), (0.9599202051), 
        (0.9602047988), (0.9604883152), (0.9607707554), 
        (0.9610521202), (0.9613324106), (0.9616116276), 
        (0.9618897721), (0.9621668450), (0.9624428472), 
        (0.9627177797), (0.9629916434), (0.9632644392), 
        (0.9635361680), (0.9638068307), (0.9640764282), 
        (0.9643449614), (0.9646124312), (0.9648788384), 
        (0.9651441840), (0.9654084688), (0.9656716937), 
        (0.9659338596), (0.9661949673), (0.9664550177), 
        (0.9667140116), (0.9669719499), (0.9672288334), 
        (0.9674846630), (0.9677394395), (0.9679931638), 
        (0.9682458366), (0.9684974587), (0.9687480311), 
        (0.9689975545), (0.9692460298), (0.9694934576), 
        (0.9697398389), (0.9699851745), (0.9702294650), 
        (0.9704727114), (0.9707149144), (0.9709560748), 
        (0.9711961933), (0.9714352708), (0.9716733079), 
        (0.9719103055), (0.9721462644), (0.9723811852), 
        (0.9726150688), (0.9728479158), (0.9730797271), 
        (0.9733105033), (0.9735402453), (0.9737689536), 
        (0.9739966291), (0.9742232726), (0.9744488846), 
        (0.9746734659), (0.9748970173), (0.9751195394), 
        (0.9753410330), (0.9755614987), (0.9757809372), 
        (0.9759993493), (0.9762167357), (0.9764330969), 
        (0.9766484337), (0.9768627468), (0.9770760369), 
        (0.9772883045), (0.9774995504), (0.9777097753), 
        (0.9779189798), (0.9781271645), (0.9783343301), 
        (0.9785404773), (0.9787456067), (0.9789497189), 
        (0.9791528146), (0.9793548944), (0.9795559589), 
        (0.9797560088), (0.9799550447), (0.9801530672), 
        (0.9803500769), (0.9805460744), (0.9807410603), 
        (0.9809350353), (0.9811279999), (0.9813199547), 
        (0.9815109003), (0.9817008374), (0.9818897664), 
        (0.9820776881), (0.9822646028), (0.9824505114), 
        (0.9826354142), (0.9828193118), (0.9830022050), 
        (0.9831840941), (0.9833649797), (0.9835448625), 
        (0.9837237429), (0.9839016215), (0.9840784989), 
        (0.9842543755), (0.9844292520), (0.9846031288), 
        (0.9847760065), (0.9849478856), (0.9851187666), 
        (0.9852886501), (0.9854575366), (0.9856254265), 
        (0.9857923204), (0.9859582188), (0.9861231223), 
        (0.9862870312), (0.9864499461), (0.9866118674), 
        (0.9867727958), (0.9869327316), (0.9870916754), 
        (0.9872496275), (0.9874065886), (0.9875625591), 
        (0.9877175393), (0.9878715299), (0.9880245313), 
        (0.9881765438), (0.9883275681), (0.9884776045), 
        (0.9886266535), (0.9887747155), (0.9889217909), 
        (0.9890678803), (0.9892129841), (0.9893571026), 
        (0.9895002364), (0.9896423858), (0.9897835512), 
        (0.9899237332), (0.9900629320), (0.9902011482), 
        (0.9903383821), (0.9904746342), (0.9906099048), 
        (0.9907441943), (0.9908775032), (0.9910098318), 
        (0.9911411806), (0.9912715499), (0.9914009401), 
        (0.9915293516), (0.9916567847), (0.9917832400), 
        (0.9919087176), (0.9920332180), (0.9921567416), 
        (0.9922792888), (0.9924008598), (0.9925214551), 
        (0.9926410750), (0.9927597198), (0.9928773900), 
        (0.9929940857), (0.9931098075), (0.9932245557), 
        (0.9933383305), (0.9934511323), (0.9935629615), 
        (0.9936738183), (0.9937837031), (0.9938926163), 
        (0.9940005580), (0.9941075288), (0.9942135288), 
        (0.9943185583), (0.9944226178), (0.9945257074), 
        (0.9946278276), (0.9947289785), (0.9948291605), 
        (0.9949283739), (0.9950266189), (0.9951238960), 
        (0.9952202052), (0.9953155470), (0.9954099215), 
        (0.9955033292), (0.9955957701), (0.9956872447), 
        (0.9957777532), (0.9958672958), (0.9959558728), 
        (0.9960434845), (0.9961301311), (0.9962158128), 
        (0.9963005300), (0.9963842828), (0.9964670716), 
        (0.9965488965), (0.9966297577), (0.9967096556), 
        (0.9967885904), (0.9968665622), (0.9969435713), 
        (0.9970196180), (0.9970947024), (0.9971688247), 
        (0.9972419853), (0.9973141842), (0.9973854217), 
        (0.9974556980), (0.9975250134), (0.9975933679), 
        (0.9976607619), (0.9977271955), (0.9977926688), 
        (0.9978571822), (0.9979207357), (0.9979833295), 
        (0.9980449639), (0.9981056390), (0.9981653550), 
        (0.9982241120), (0.9982819103), (0.9983387500), 
        (0.9983946312), (0.9984495541), (0.9985035189), 
        (0.9985565258), (0.9986085748), (0.9986596662), 
        (0.9987098000), (0.9987589765), (0.9988071957), 
        (0.9988544578), (0.9989007630), (0.9989461114), 
        (0.9989905030), (0.9990339381), (0.9990764168), 
        (0.9991179391), (0.9991585052), (0.9991981152), 
        (0.9992367693), (0.9992744675), (0.9993112099), 
        (0.9993469967), (0.9993818280), (0.9994157038), 
        (0.9994486242), (0.9994805894), (0.9995115995), 
        (0.9995416545), (0.9995707544), (0.9995988995), 
        (0.9996260898), (0.9996523253), (0.9996776061), 
        (0.9997019324), (0.9997253041), (0.9997477213), 
        (0.9997691842), (0.9997896927), (0.9998092469), 
        (0.9998278470), (0.9998454928), (0.9998621846), 
        (0.9998779222), (0.9998927059), (0.9999065355), 
        (0.9999194113), (0.9999313331), (0.9999423010), 
        (0.9999523151), (0.9999613754), (0.9999694820), 
        (0.9999766347), (0.9999828337), (0.9999880790), 
        (0.9999923706), (0.9999957085), (0.9999980926), 
        (0.9999995232), (1.0000000000), 
    },
    Sine[] = {
        (0.0000000002), (0.0000024016), (0.0000095089), 
        (0.0000213221), (0.0000378411), (0.0000590657), 
        (0.0000849959), (0.0001156312), (0.0001509714), 
        (0.0001910162), (0.0002357652), (0.0002852180), 
        (0.0003393741), (0.0003982330), (0.0004617941), 
        (0.0005300570), (0.0006030208), (0.0006806850), 
        (0.0007630487), (0.0008501113), (0.0009418719), 
        (0.0010383296), (0.0011394835), (0.0012453327), 
        (0.0013558762), (0.0014711130), (0.0015910418), 
        (0.0017156618), (0.0018449715), (0.0019789699), 
        (0.0021176557), (0.0022610276), (0.0024090842), 
        (0.0025618241), (0.0027192459), (0.0028813481), 
        (0.0030481291), (0.0032195875), (0.0033957216), 
        (0.0035765298), (0.0037620103), (0.0039521613), 
        (0.0041469812), (0.0043464680), (0.0045506200), 
        (0.0047594351), (0.0049729114), (0.0051910469), 
        (0.0054138396), (0.0056412873), (0.0058733879), 
        (0.0061101392), (0.0063515390), (0.0065975851), 
        (0.0068482750), (0.0071036065), (0.0073635771), 
        (0.0076281845), (0.0078974260), (0.0081712992), 
        (0.0084498015), (0.0087329303), (0.0090206829), 
        (0.0093130565), (0.0096100486), (0.0099116562), 
        (0.0102178764), (0.0105287066), (0.0108441436), 
        (0.0111641846), (0.0114888264), (0.0118180662), 
        (0.0121519007), (0.0124903269), (0.0128333415), 
        (0.0131809413), (0.0135331230), (0.0138898834), 
        (0.0142512191), (0.0146171266), (0.0149876026), 
        (0.0153626434), (0.0157422457), (0.0161264059), 
        (0.0165151202), (0.0169083851), (0.0173061969), 
        (0.0177085518), (0.0181154460), (0.0185268757), 
        (0.0189428370), (0.0193633261), (0.0197883389), 
        (0.0202178715), (0.0206519197), (0.0210904796), 
        (0.0215335470), (0.0219811177), (0.0224331876), 
        (0.0228897523), (0.0233508075), (0.0238163490), 
        (0.0242863724), (0.0247608731), (0.0252398468), 
        (0.0257232889), (0.0262111950), (0.0267035603), 
        (0.0272003803), (0.0277016503), (0.0282073656), 
        (0.0287175214), (0.0292321129), (0.0297511352), 
        (0.0302745836), (0.0308024530), (0.0313347385), 
        (0.0318714351), (0.0324125377), (0.0329580412), 
        (0.0335079405), (0.0340622305), (0.0346209059), 
        (0.0351839614), (0.0357513918), (0.0363231916), 
        (0.0368993557), (0.0374798784), (0.0380647543), 
        (0.0386539780), (0.0392475439), (0.0398454464), 
        (0.0404476798), (0.0410542386), (0.0416651170), 
        (0.0422803092), (0.0428998095), (0.0435236120), 
        (0.0441517108), (0.0447841001), (0.0454207739), 
        (0.0460617262), (0.0467069510), (0.0473564422), 
        (0.0480101936), (0.0486681992), (0.0493304527), 
        (0.0499969479), (0.0506676786), (0.0513426383), 
        (0.0520218209), (0.0527052198), (0.0533928286), 
        (0.0540846409), (0.0547806502), (0.0554808499), 
        (0.0561852333), (0.0568937940), (0.0576065252), 
        (0.0583234202), (0.0590444723), (0.0597696746), 
        (0.0604990204), (0.0612325028), (0.0619701148), 
        (0.0627118496), (0.0634577002), (0.0642076594), 
        (0.0649617204), (0.0657198760), (0.0664821189), 
        (0.0672484422), (0.0680188385), (0.0687933007), 
        (0.0695718213), (0.0703543932), (0.0711410088), 
        (0.0719316609), (0.0727263420), (0.0735250446), 
        (0.0743277611), (0.0751344841), (0.0759452059), 
        (0.0767599189), (0.0775786155), (0.0784012879), 
        (0.0792279284), (0.0800585292), (0.0808930824), 
        (0.0817315804), (0.0825740150), (0.0834203785), 
        (0.0842706628), (0.0851248600), (0.0859829620), 
        (0.0868449607), (0.0877108480), (0.0885806158), 
        (0.0894542559), (0.0903317600), (0.0912131199), 
        (0.0920983273), (0.0929873739), (0.0938802513), 
        (0.0947769512), (0.0956774649), (0.0965817842), 
        (0.0974899004), (0.0984018050), (0.0993174895), 
        (0.1002369453), (0.1011601636), (0.1020871357), 
        (0.1030178531), (0.1039523068), (0.1048904881), 
        (0.1058323882), (0.1067779982), (0.1077273092), 
        (0.1086803123), (0.1096369985), (0.1105973588), 
        (0.1115613842), (0.1125290655), (0.1135003937), 
        (0.1144753597), (0.1154539542), (0.1164361680), 
        (0.1174219920), (0.1184114168), (0.1194044331), 
        (0.1204010315), (0.1214012028), (0.1224049374), 
        (0.1234122259), (0.1244230589), (0.1254374269), 
        (0.1264553202), (0.1274767293), (0.1285016446), 
        (0.1295300564), (0.1305619551), (0.1315973310), 
        (0.1326361743), (0.1336784752), (0.1347242239), 
        (0.1357734106), (0.1368260254), (0.1378820584), 
        (0.1389414996), (0.1400043392), (0.1410705670), 
        (0.1421401730), (0.1432131473), (0.1442894796), 
        (0.1453691599), (0.1464521779), (0.1475385236), 
        (0.1486281866), (0.1497211567), (0.1508174236), 
        (0.1519169771), (0.1530198067), (0.1541259021), 
        (0.1552352529), (0.1563478486), (0.1574636787), 
        (0.1585827328), (0.1597050003), (0.1608304707), 
        (0.1619591334), (0.1630909776), (0.1642259929), 
        (0.1653641685), (0.1665054937), (0.1676499577), 
        (0.1687975498), (0.1699482592), (0.1711020750), 
        (0.1722589864), (0.1734189825), (0.1745820524), 
        (0.1757481852), (0.1769173698), (0.1780895952), 
        (0.1792648505), (0.1804431245), (0.1816244062), 
        (0.1828086845), (0.1839959481), (0.1851861860), 
        (0.1863793869), (0.1875755397), (0.1887746329), 
        (0.1899766554), (0.1911815959), (0.1923894429), 
        (0.1936001852), (0.1948138113), (0.1960303099), 
        (0.1972496694), (0.1984718783), (0.1996969253), 
        (0.2009247987), (0.2021554871), (0.2033889787), 
        (0.2046252620), (0.2058643254), (0.2071061572), 
        (0.2083507458), (0.2095980793), (0.2108481461), 
        (0.2121009344), (0.2133564324), (0.2146146283), 
        (0.2158755102), (0.2171390663), (0.2184052847), 
        (0.2196741535), (0.2209456607), (0.2222197944), 
        (0.2234965425), (0.2247758931), (0.2260578341), 
        (0.2273423534), (0.2286294390), (0.2299190788), 
        (0.2312112605), (0.2325059721), (0.2338032013), 
        (0.2351029360), (0.2364051639), (0.2377098727), 
        (0.2390170502), (0.2403266841), (0.2416387621), 
        (0.2429532717), (0.2442702007), (0.2455895366), 
        (0.2469112670), (0.2482353794), (0.2495618615), 
        (0.2508907007), (0.2522218846), (0.2535554005), 
        (0.2548912359), (0.2562293784), (0.2575698151), 
        (0.2589125337), (0.2602575213), (0.2616047654), 
        (0.2629542533), (0.2643059723), (0.2656599096), 
        (0.2670160526), (0.2683743883), (0.2697349042), 
        (0.2710975873), (0.2724624248), (0.2738294039), 
        (0.2751985117), (0.2765697354), (0.2779430619), 
        (0.2793184785), (0.2806959722), (0.2820755299), 
        (0.2834571387), (0.2848407857), (0.2862264577), 
        (0.2876141417), (0.2890038248), (0.2903954937), 
        (0.2917891354), (0.2931847368), (0.2945822848), 
        (0.2959817661), (0.2973831677), (0.2987864763), 
        (0.3001916787), (0.3015987617), (0.3030077121), 
        (0.3044185165), (0.3058311618), (0.3072456346), 
        (0.3086619216), (0.3100800095), (0.3114998849), 
        (0.3129215344), (0.3143449448), (0.3157701025), 
        (0.3171969942), (0.3186256065), (0.3200559258), 
        (0.3214879388), (0.3229216319), (0.3243569917), 
        (0.3257940046), (0.3272326572), (0.3286729359), 
        (0.3301148271), (0.3315583172), (0.3330033927), 
        (0.3344500400), (0.3358982455), (0.3373479955), 
        (0.3387992763), (0.3402520744), (0.3417063761), 
        (0.3431621676), (0.3446194352), (0.3460781653), 
        (0.3475383441), (0.3489999579), (0.3504629929), 
        (0.3519274353), (0.3533932714), (0.3548604873), 
        (0.3563290693), (0.3577990036), (0.3592702762), 
        (0.3607428734), (0.3622167813), (0.3636919860), 
        (0.3651684736), (0.3666462302), (0.3681252420), 
        (0.3696054950), (0.3710869753), (0.3725696689), 
        (0.3740535618), (0.3755386402), (0.3770248900), 
        (0.3785122972), (0.3800008479), (0.3814905280), 
        (0.3829813236), (0.3844732205), (0.3859662047), 
        (0.3874602623), (0.3889553790), (0.3904515410), 
        (0.3919487339), (0.3934469439), (0.3949461567), 
        (0.3964463583), (0.3979475346), (0.3994496714), 
        (0.4009527545), (0.4024567699), (0.4039617034), 
        (0.4054675408), (0.4069742679), (0.4084818705), 
        (0.4099903346), (0.4114996458), (0.4130097900), 
        (0.4145207529), (0.4160325204), (0.4175450781), 
        (0.4190584120), (0.4205725076), (0.4220873509), 
        (0.4236029274), (0.4251192230), (0.4266362234), 
        (0.4281539142), (0.4296722813), (0.4311913103), 
        (0.4327109869), (0.4342312969), (0.4357522259), 
        (0.4372737596), (0.4387958836), (0.4403185837), 
        (0.4418418456), (0.4433656548), (0.4448899970), 
        (0.4464148580), (0.4479402233), (0.4494660786), 
        (0.4509924095), (0.4525192016), (0.4540464407), 
        (0.4555741123), (0.4571022020), (0.4586306954), 
        (0.4601595783), (0.4616888361), (0.4632184545), 
        (0.4647484191), (0.4662787154), (0.4678093292), 
        (0.4693402459), (0.4708714512), (0.4724029307), 
        (0.4739346699), (0.4754666544), (0.4769988699), 
        (0.4785313018), (0.4800639358), (0.4815967574), 
        (0.4831297523), (0.4846629059), (0.4861962039), 
        (0.4877296318), (0.4892631751), (0.4907968196), 
        (0.4923305506), (0.4938643539), (0.4953982149), 
        (0.4969321192), (0.4984660524), (0.5000000000), 
        (0.5015339476), (0.5030678808), (0.5046017851), 
        (0.5061356461), (0.5076694494), (0.5092031804), 
        (0.5107368249), (0.5122703682), (0.5138037961), 
        (0.5153370941), (0.5168702477), (0.5184032426), 
        (0.5199360642), (0.5214686982), (0.5230011301), 
        (0.5245333456), (0.5260653301), (0.5275970693), 
        (0.5291285488), (0.5306597541), (0.5321906708), 
        (0.5337212846), (0.5352515809), (0.5367815455), 
        (0.5383111639), (0.5398404217), (0.5413693046), 
        (0.5428977980), (0.5444258877), (0.5459535593), 
        (0.5474807984), (0.5490075905), (0.5505339214), 
        (0.5520597767), (0.5535851420), (0.5551100030), 
        (0.5566343452), (0.5581581544), (0.5596814163), 
        (0.5612041164), (0.5627262404), (0.5642477741), 
        (0.5657687031), (0.5672890131), (0.5688086897), 
        (0.5703277187), (0.5718460858), (0.5733637766), 
        (0.5748807770), (0.5763970726), (0.5779126491), 
        (0.5794274924), (0.5809415880), (0.5824549219), 
        (0.5839674796), (0.5854792471), (0.5869902100), 
        (0.5885003542), (0.5900096654), (0.5915181295), 
        (0.5930257321), (0.5945324592), (0.5960382966), 
        (0.5975432301), (0.5990472455), (0.6005503286), 
        (0.6020524654), (0.6035536417), (0.6050538433), 
        (0.6065530561), (0.6080512661), (0.6095484590), 
        (0.6110446210), (0.6125397377), (0.6140337953), 
        (0.6155267795), (0.6170186764), (0.6185094720), 
        (0.6199991521), (0.6214877028), (0.6229751100), 
        (0.6244613598), (0.6259464382), (0.6274303311), 
        (0.6289130247), (0.6303945050), (0.6318747580), 
        (0.6333537698), (0.6348315264), (0.6363080140), 
        (0.6377832187), (0.6392571266), (0.6407297238), 
        (0.6422009964), (0.6436709307), (0.6451395127), 
        (0.6466067286), (0.6480725647), (0.6495370071), 
        (0.6510000421), (0.6524616559), (0.6539218347), 
        (0.6553805648), (0.6568378324), (0.6582936239), 
        (0.6597479256), (0.6612007237), (0.6626520045), 
        (0.6641017545), (0.6655499600), (0.6669966073), 
        (0.6684416828), (0.6698851729), (0.6713270641), 
        (0.6727673428), (0.6742059954), (0.6756430083), 
        (0.6770783681), (0.6785120612), (0.6799440742), 
        (0.6813743935), (0.6828030058), (0.6842298975), 
        (0.6856550552), (0.6870784656), (0.6885001151), 
        (0.6899199905), (0.6913380784), (0.6927543654), 
        (0.6941688382), (0.6955814835), (0.6969922879), 
        (0.6984012383), (0.6998083213), (0.7012135237), 
        (0.7026168323), (0.7040182339), (0.7054177152), 
        (0.7068152632), (0.7082108646), (0.7096045063), 
        (0.7109961752), (0.7123858583), (0.7137735423), 
        (0.7151592143), (0.7165428613), (0.7179244701), 
        (0.7193040278), (0.7206815215), (0.7220569381), 
        (0.7234302646), (0.7248014883), (0.7261705961), 
        (0.7275375752), (0.7289024127), (0.7302650958), 
        (0.7316256117), (0.7329839474), (0.7343400904), 
        (0.7356940277), (0.7370457467), (0.7383952346), 
        (0.7397424787), (0.7410874663), (0.7424301849), 
        (0.7437706216), (0.7451087641), (0.7464445995), 
        (0.7477781154), (0.7491092993), (0.7504381385), 
        (0.7517646206), (0.7530887330), (0.7544104634), 
        (0.7557297993), (0.7570467283), (0.7583612379), 
        (0.7596733159), (0.7609829498), (0.7622901273), 
        (0.7635948361), (0.7648970640), (0.7661967987), 
        (0.7674940279), (0.7687887395), (0.7700809212), 
        (0.7713705610), (0.7726576466), (0.7739421659), 
        (0.7752241069), (0.7765034575), (0.7777802056), 
        (0.7790543393), (0.7803258465), (0.7815947153), 
        (0.7828609337), (0.7841244898), (0.7853853717), 
        (0.7866435676), (0.7878990656), (0.7891518539), 
        (0.7904019207), (0.7916492542), (0.7928938428), 
        (0.7941356746), (0.7953747380), (0.7966110213), 
        (0.7978445129), (0.7990752013), (0.8003030747), 
        (0.8015281217), (0.8027503306), (0.8039696901), 
        (0.8051861887), (0.8063998148), (0.8076105571), 
        (0.8088184041), (0.8100233446), (0.8112253671), 
        (0.8124244603), (0.8136206131), (0.8148138140), 
        (0.8160040519), (0.8171913155), (0.8183755938), 
        (0.8195568755), (0.8207351495), (0.8219104048), 
        (0.8230826302), (0.8242518148), (0.8254179476), 
        (0.8265810175), (0.8277410136), (0.8288979250), 
        (0.8300517408), (0.8312024502), (0.8323500423), 
        (0.8334945063), (0.8346358315), (0.8357740071), 
        (0.8369090224), (0.8380408666), (0.8391695293), 
        (0.8402949997), (0.8414172672), (0.8425363213), 
        (0.8436521514), (0.8447647471), (0.8458740979), 
        (0.8469801933), (0.8480830229), (0.8491825764), 
        (0.8502788433), (0.8513718134), (0.8524614764), 
        (0.8535478221), (0.8546308401), (0.8557105204), 
        (0.8567868527), (0.8578598270), (0.8589294330), 
        (0.8599956608), (0.8610585004), (0.8621179416), 
        (0.8631739746), (0.8642265894), (0.8652757761), 
        (0.8663215248), (0.8673638257), (0.8684026690), 
        (0.8694380449), (0.8704699436), (0.8714983554), 
        (0.8725232707), (0.8735446798), (0.8745625731), 
        (0.8755769411), (0.8765877741), (0.8775950626), 
        (0.8785987972), (0.8795989685), (0.8805955669), 
        (0.8815885832), (0.8825780080), (0.8835638320), 
        (0.8845460458), (0.8855246403), (0.8864996063), 
        (0.8874709345), (0.8884386158), (0.8894026412), 
        (0.8903630015), (0.8913196877), (0.8922726908), 
        (0.8932220018), (0.8941676118), (0.8951095119), 
        (0.8960476932), (0.8969821469), (0.8979128643), 
        (0.8988398364), (0.8997630547), (0.9006825105), 
        (0.9015981950), (0.9025100996), (0.9034182158), 
        (0.9043225351), (0.9052230488), (0.9061197487), 
        (0.9070126261), (0.9079016727), (0.9087868801), 
        (0.9096682400), (0.9105457441), (0.9114193842), 
        (0.9122891520), (0.9131550393), (0.9140170380), 
        (0.9148751400), (0.9157293372), (0.9165796215), 
        (0.9174259850), (0.9182684196), (0.9191069176), 
        (0.9199414708), (0.9207720716), (0.9215987121), 
        (0.9224213845), (0.9232400811), (0.9240547941), 
        (0.9248655159), (0.9256722389), (0.9264749554), 
        (0.9272736580), (0.9280683391), (0.9288589912), 
        (0.9296456068), (0.9304281787), (0.9312066993), 
        (0.9319811615), (0.9327515578), (0.9335178811), 
        (0.9342801240), (0.9350382796), (0.9357923406), 
        (0.9365422998), (0.9372881504), (0.9380298852), 
        (0.9387674972), (0.9395009796), (0.9402303254), 
        (0.9409555277), (0.9416765798), (0.9423934748), 
        (0.9431062060), (0.9438147667), (0.9445191501), 
        (0.9452193498), (0.9459153591), (0.9466071714), 
        (0.9472947802), (0.9479781791), (0.9486573617), 
        (0.9493323214), (0.9500030521), (0.9506695473), 
        (0.9513318008), (0.9519898064), (0.9526435578), 
        (0.9532930490), (0.9539382738), (0.9545792261), 
        (0.9552158999), (0.9558482892), (0.9564763880), 
        (0.9571001905), (0.9577196908), (0.9583348830), 
        (0.9589457614), (0.9595523202), (0.9601545536), 
        (0.9607524561), (0.9613460220), (0.9619352457), 
        (0.9625201216), (0.9631006443), (0.9636768084), 
        (0.9642486082), (0.9648160386), (0.9653790941), 
        (0.9659377695), (0.9664920595), (0.9670419588), 
        (0.9675874623), (0.9681285649), (0.9686652615), 
        (0.9691975470), (0.9697254164), (0.9702488648), 
        (0.9707678871), (0.9712824786), (0.9717926344), 
        (0.9722983497), (0.9727996197), (0.9732964397), 
        (0.9737888050), (0.9742767111), (0.9747601532), 
        (0.9752391269), (0.9757136276), (0.9761836510), 
        (0.9766491925), (0.9771102477), (0.9775668124), 
        (0.9780188823), (0.9784664530), (0.9789095204), 
        (0.9793480803), (0.9797821285), (0.9802116611), 
        (0.9806366739), (0.9810571630), (0.9814731243), 
        (0.9818845540), (0.9822914482), (0.9826938031), 
        (0.9830916149), (0.9834848798), (0.9838735941), 
        (0.9842577543), (0.9846373566), (0.9850123974), 
        (0.9853828734), (0.9857487809), (0.9861101166), 
        (0.9864668770), (0.9868190587), (0.9871666585), 
        (0.9875096731), (0.9878480993), (0.9881819338), 
        (0.9885111736), (0.9888358154), (0.9891558564), 
        (0.9894712934), (0.9897821236), (0.9900883438), 
        (0.9903899514), (0.9906869435), (0.9909793171), 
        (0.9912670697), (0.9915501985), (0.9918287008), 
        (0.9921025740), (0.9923718155), (0.9926364229), 
        (0.9928963935), (0.9931517250), (0.9934024149), 
        (0.9936484610), (0.9938898608), (0.9941266121), 
        (0.9943587127), (0.9945861604), (0.9948089531), 
        (0.9950270886), (0.9952405649), (0.9954493800), 
        (0.9956535320), (0.9958530188), (0.9960478387), 
        (0.9962379897), (0.9964234702), (0.9966042784), 
        (0.9967804125), (0.9969518709), (0.9971186519), 
        (0.9972807541), (0.9974381759), (0.9975909158), 
        (0.9977389724), (0.9978823443), (0.9980210301), 
        (0.9981550285), (0.9982843382), (0.9984089582), 
        (0.9985288870), (0.9986441238), (0.9987546673), 
        (0.9988605165), (0.9989616704), (0.9990581281), 
        (0.9991498887), (0.9992369513), (0.9993193150), 
        (0.9993969792), (0.9994699430), (0.9995382059), 
        (0.9996017670), (0.9996606259), (0.9997147820), 
        (0.9997642348), (0.9998089838), (0.9998490286), 
        (0.9998843688), (0.9999150041), (0.9999409343), 
        (0.9999621589), (0.9999786779), (0.9999904911), 
        (0.9999975984), (0.9999999998), 
    },
    ArcSine[] = {
        (-0.0000100270), (0.0198879794), (0.0281345889), 
        (0.0344655678), (0.0398054570), (0.0445123067), 
        (0.0487697162), (0.0526867338), (0.0563343994), 
        (0.0597620494), (0.0630055995), (0.0660921592), 
        (0.0690427863), (0.0718742246), (0.0746000475), 
        (0.0772314401), (0.0797777484), (0.0822468768), 
        (0.0846455813), (0.0869796903), (0.0892542734), 
        (0.0914737731), (0.0936421081), (0.0957627558), 
        (0.0978388190), (0.0998730799), (0.1018680447), 
        (0.1038259805), (0.1057489459), (0.1076388170), 
        (0.1094973092), (0.1113259958), (0.1131263241), 
        (0.1148996288), (0.1166471443), (0.1183700144), 
        (0.1200693019), (0.1217459959), (0.1234010190), 
        (0.1250352336), (0.1266494469), (0.1282444157), 
        (0.1298208511), (0.1313794219), (0.1329207582), 
        (0.1344454542), (0.1359540715), (0.1374471412), 
        (0.1389251660), (0.1403886229), (0.1418379642), 
        (0.1432736200), (0.1446959991), (0.1461054909), 
        (0.1475024663), (0.1488872792), (0.1502602673), 
        (0.1516217534), (0.1529720462), (0.1543114409), 
        (0.1556402205), (0.1569586559), (0.1582670071), 
        (0.1595655238), (0.1608544454), (0.1621340024), 
        (0.1634044161), (0.1646658996), (0.1659186579), 
        (0.1671628888), (0.1683987826), (0.1696265230), 
        (0.1708462871), (0.1720582461), (0.1732625650), 
        (0.1744594035), (0.1756489158), (0.1768312513), 
        (0.1780065543), (0.1791749644), (0.1803366172), 
        (0.1814916437), (0.1826401709), (0.1837823221), 
        (0.1849182167), (0.1860479707), (0.1871716966), 
        (0.1882895037), (0.1894014981), (0.1905077829), 
        (0.1916084584), (0.1927036218), (0.1937933681), 
        (0.1948777894), (0.1959569754), (0.1970310135), 
        (0.1980999886), (0.1991639836), (0.2002230792), 
        (0.2012773540), (0.2023268847), (0.2033717459), 
        (0.2044120106), (0.2054477499), (0.2064790331), 
        (0.2075059280), (0.2085285006), (0.2095468156), 
        (0.2105609358), (0.2115709230), (0.2125768373), 
        (0.2135787375), (0.2145766811), (0.2155707243), 
        (0.2165609220), (0.2175473280), (0.2185299949), 
        (0.2195089741), (0.2204843161), (0.2214560701), 
        (0.2224242844), (0.2233890062), (0.2243502818), 
        (0.2253081567), (0.2262626751), (0.2272138807), 
        (0.2281618161), (0.2291065231), (0.2300480427), 
        (0.2309864151), (0.2319216798), (0.2328538753), 
        (0.2337830398), (0.2347092103), (0.2356324233), 
        (0.2365527148), (0.2374701199), (0.2383846732), 
        (0.2392964085), (0.2402053592), (0.2411115579), 
        (0.2420150369), (0.2429158275), (0.2438139610), 
        (0.2447094676), (0.2456023774), (0.2464927198), 
        (0.2473805237), (0.2482658175), (0.2491486292), 
        (0.2500289864), (0.2509069159), (0.2517824446), 
        (0.2526555984), (0.2535264031), (0.2543948841), 
        (0.2552610663), (0.2561249741), (0.2569866318), 
        (0.2578460631), (0.2587032914), (0.2595583396), 
        (0.2604112306), (0.2612619865), (0.2621106294), 
        (0.2629571809), (0.2638016624), (0.2646440949), 
        (0.2654844990), (0.2663228953), (0.2671593036), 
        (0.2679937440), (0.2688262359), (0.2696567985), 
        (0.2704854508), (0.2713122115), (0.2721370991), 
        (0.2729601316), (0.2737813272), (0.2746007033), 
        (0.2754182774), (0.2762340669), (0.2770480885), 
        (0.2778603590), (0.2786708950), (0.2794797128), 
        (0.2802868283), (0.2810922575), (0.2818960160), 
        (0.2826981192), (0.2834985825), (0.2842974208), 
        (0.2850946490), (0.2858902818), (0.2866843336), 
        (0.2874768188), (0.2882677515), (0.2890571456), 
        (0.2898450149), (0.2906313729), (0.2914162333), 
        (0.2921996090), (0.2929815134), (0.2937619594), 
        (0.2945409597), (0.2953185270), (0.2960946738), 
        (0.2968694125), (0.2976427551), (0.2984147139), 
        (0.2991853007), (0.2999545272), (0.3007224053), 
        (0.3014889462), (0.3022541616), (0.3030180625), 
        (0.3037806601), (0.3045419654), (0.3053019894), 
        (0.3060607427), (0.3068182360), (0.3075744798), 
        (0.3083294846), (0.3090832606), (0.3098358181), 
        (0.3105871670), (0.3113373174), (0.3120862791), 
        (0.3128340619), (0.3135806755), (0.3143261293), 
        (0.3150704330), (0.3158135957), (0.3165556268), 
        (0.3172965355), (0.3180363308), (0.3187750217), 
        (0.3195126171), (0.3202491258), (0.3209845565), 
        (0.3217189179), (0.3224522184), (0.3231844666), 
        (0.3239156708), (0.3246458393), (0.3253749803), 
        (0.3261031021), (0.3268302125), (0.3275563196), 
        (0.3282814314), (0.3290055555), (0.3297286999), 
        (0.3304508721), (0.3311720798), (0.3318923306), 
        (0.3326116319), (0.3333299910), (0.3340474154), 
        (0.3347639123), (0.3354794889), (0.3361941524), 
        (0.3369079098), (0.3376207682), (0.3383327344), 
        (0.3390438155), (0.3397540181), (0.3404633491), 
        (0.3411718152), (0.3418794231), (0.3425861793), 
        (0.3432920904), (0.3439971628), (0.3447014030), 
        (0.3454048174), (0.3461074123), (0.3468091940), 
        (0.3475101686), (0.3482103423), (0.3489097213), 
        (0.3496083117), (0.3503061193), (0.3510031503), 
        (0.3516994105), (0.3523949058), (0.3530896419), 
        (0.3537836248), (0.3544768601), (0.3551693536), 
        (0.3558611108), (0.3565521373), (0.3572424388), 
        (0.3579320207), (0.3586208885), (0.3593090476), 
        (0.3599965035), (0.3606832614), (0.3613693267), 
        (0.3620547046), (0.3627394005), (0.3634234194), 
        (0.3641067665), (0.3647894469), (0.3654714658), 
        (0.3661528281), (0.3668335389), (0.3675136031), 
        (0.3681930257), (0.3688718115), (0.3695499655), 
        (0.3702274924), (0.3709043971), (0.3715806843), 
        (0.3722563588), (0.3729314252), (0.3736058882), 
        (0.3742797525), (0.3749530226), (0.3756257032), 
        (0.3762977987), (0.3769693137), (0.3776402527), 
        (0.3783106201), (0.3789804204), (0.3796496578), 
        (0.3803183369), (0.3809864620), (0.3816540373), 
        (0.3823210671), (0.3829875557), (0.3836535073), 
        (0.3843189262), (0.3849838165), (0.3856481823), 
        (0.3863120279), (0.3869753572), (0.3876381743), 
        (0.3883004834), (0.3889622885), (0.3896235934), 
        (0.3902844023), (0.3909447191), (0.3916045477), 
        (0.3922638920), (0.3929227559), (0.3935811433), 
        (0.3942390580), (0.3948965039), (0.3955534846), 
        (0.3962100042), (0.3968660661), (0.3975216743), 
        (0.3981768325), (0.3988315442), (0.3994858132), 
        (0.4001396432), (0.4007930378), (0.4014460006), 
        (0.4020985352), (0.4027506451), (0.4034023340), 
        (0.4040536054), (0.4047044628), (0.4053549097), 
        (0.4060049496), (0.4066545859), (0.4073038222), 
        (0.4079526618), (0.4086011081), (0.4092491647), 
        (0.4098968348), (0.4105441218), (0.4111910290), 
        (0.4118375599), (0.4124837177), (0.4131295057), 
        (0.4137749272), (0.4144199855), (0.4150646838), 
        (0.4157090255), (0.4163530136), (0.4169966514), 
        (0.4176399422), (0.4182828891), (0.4189254952), 
        (0.4195677638), (0.4202096979), (0.4208513008), 
        (0.4214925755), (0.4221335250), (0.4227741526), 
        (0.4234144613), (0.4240544541), (0.4246941341), 
        (0.4253335043), (0.4259725678), (0.4266113276), 
        (0.4272497866), (0.4278879479), (0.4285258144), 
        (0.4291633892), (0.4298006751), (0.4304376751), 
        (0.4310743921), (0.4317108291), (0.4323469889), 
        (0.4329828746), (0.4336184888), (0.4342538346), 
        (0.4348889148), (0.4355237323), (0.4361582898), 
        (0.4367925903), (0.4374266366), (0.4380604314), 
        (0.4386939777), (0.4393272781), (0.4399603356), 
        (0.4405931528), (0.4412257325), (0.4418580775), 
        (0.4424901906), (0.4431220745), (0.4437537319), 
        (0.4443851656), (0.4450163783), (0.4456473726), 
        (0.4462781514), (0.4469087172), (0.4475390728), 
        (0.4481692209), (0.4487991641), (0.4494289051), 
        (0.4500584466), (0.4506877911), (0.4513169414), 
        (0.4519459001), (0.4525746698), (0.4532032531), 
        (0.4538316527), (0.4544598711), (0.4550879110), 
        (0.4557157749), (0.4563434655), (0.4569709852), 
        (0.4575983368), (0.4582255227), (0.4588525456), 
        (0.4594794079), (0.4601061123), (0.4607326613), 
        (0.4613590574), (0.4619853031), (0.4626114011), 
        (0.4632373538), (0.4638631637), (0.4644888334), 
        (0.4651143653), (0.4657397620), (0.4663650260), 
        (0.4669901597), (0.4676151657), (0.4682400464), 
        (0.4688648044), (0.4694894420), (0.4701139618), 
        (0.4707383663), (0.4713626579), (0.4719868390), 
        (0.4726109122), (0.4732348799), (0.4738587445), 
        (0.4744825084), (0.4751061742), (0.4757297442), 
        (0.4763532210), (0.4769766068), (0.4775999043), 
        (0.4782231157), (0.4788462435), (0.4794692901), 
        (0.4800922580), (0.4807151496), (0.4813379672), 
        (0.4819607133), (0.4825833903), (0.4832060006), 
        (0.4838285465), (0.4844510306), (0.4850734552), 
        (0.4856958227), (0.4863181354), (0.4869403959), 
        (0.4875626064), (0.4881847693), (0.4888068871), 
        (0.4894289622), (0.4900509968), (0.4906729935), 
        (0.4912949545), (0.4919168823), (0.4925387792), 
        (0.4931606477), (0.4937824900), (0.4944043086), 
        (0.4950261059), (0.4956478842), (0.4962696458), 
        (0.4968913933), (0.4975131288), (0.4981348549), 
        (0.4987565739), (0.4993782881), (0.5000000000), 
        (0.5006217119), (0.5012434261), (0.5018651451), 
        (0.5024868712), (0.5031086067), (0.5037303542), 
        (0.5043521158), (0.5049738941), (0.5055956914), 
        (0.5062175100), (0.5068393523), (0.5074612208), 
        (0.5080831177), (0.5087050455), (0.5093270065), 
        (0.5099490032), (0.5105710378), (0.5111931129), 
        (0.5118152307), (0.5124373936), (0.5130596041), 
        (0.5136818646), (0.5143041773), (0.5149265448), 
        (0.5155489694), (0.5161714535), (0.5167939994), 
        (0.5174166097), (0.5180392867), (0.5186620328), 
        (0.5192848504), (0.5199077420), (0.5205307099), 
        (0.5211537565), (0.5217768843), (0.5224000957), 
        (0.5230233932), (0.5236467790), (0.5242702558), 
        (0.5248938258), (0.5255174916), (0.5261412555), 
        (0.5267651201), (0.5273890878), (0.5280131610), 
        (0.5286373421), (0.5292616337), (0.5298860382), 
        (0.5305105580), (0.5311351956), (0.5317599536), 
        (0.5323848343), (0.5330098403), (0.5336349740), 
        (0.5342602380), (0.5348856347), (0.5355111666), 
        (0.5361368363), (0.5367626462), (0.5373885989), 
        (0.5380146969), (0.5386409426), (0.5392673387), 
        (0.5398938877), (0.5405205921), (0.5411474544), 
        (0.5417744773), (0.5424016632), (0.5430290148), 
        (0.5436565345), (0.5442842251), (0.5449120890), 
        (0.5455401289), (0.5461683473), (0.5467967469), 
        (0.5474253302), (0.5480540999), (0.5486830586), 
        (0.5493122089), (0.5499415534), (0.5505710949), 
        (0.5512008359), (0.5518307791), (0.5524609272), 
        (0.5530912828), (0.5537218486), (0.5543526274), 
        (0.5549836217), (0.5556148344), (0.5562462681), 
        (0.5568779255), (0.5575098094), (0.5581419225), 
        (0.5587742675), (0.5594068472), (0.5600396644), 
        (0.5606727219), (0.5613060223), (0.5619395686), 
        (0.5625733634), (0.5632074097), (0.5638417102), 
        (0.5644762677), (0.5651110852), (0.5657461654), 
        (0.5663815112), (0.5670171254), (0.5676530111), 
        (0.5682891709), (0.5689256079), (0.5695623249), 
        (0.5701993249), (0.5708366108), (0.5714741856), 
        (0.5721120521), (0.5727502134), (0.5733886724), 
        (0.5740274322), (0.5746664957), (0.5753058659), 
        (0.5759455459), (0.5765855387), (0.5772258474), 
        (0.5778664750), (0.5785074245), (0.5791486992), 
        (0.5797903021), (0.5804322362), (0.5810745048), 
        (0.5817171109), (0.5823600578), (0.5830033486), 
        (0.5836469864), (0.5842909745), (0.5849353162), 
        (0.5855800145), (0.5862250728), (0.5868704943), 
        (0.5875162823), (0.5881624401), (0.5888089710), 
        (0.5894558782), (0.5901031652), (0.5907508353), 
        (0.5913988919), (0.5920473382), (0.5926961778), 
        (0.5933454141), (0.5939950504), (0.5946450903), 
        (0.5952955372), (0.5959463946), (0.5965976660), 
        (0.5972493549), (0.5979014648), (0.5985539994), 
        (0.5992069622), (0.5998603568), (0.6005141868), 
        (0.6011684558), (0.6018231675), (0.6024783257), 
        (0.6031339339), (0.6037899958), (0.6044465154), 
        (0.6051034961), (0.6057609420), (0.6064188567), 
        (0.6070772441), (0.6077361080), (0.6083954523), 
        (0.6090552809), (0.6097155977), (0.6103764066), 
        (0.6110377115), (0.6116995166), (0.6123618257), 
        (0.6130246428), (0.6136879721), (0.6143518177), 
        (0.6150161835), (0.6156810738), (0.6163464927), 
        (0.6170124443), (0.6176789329), (0.6183459627), 
        (0.6190135380), (0.6196816631), (0.6203503422), 
        (0.6210195796), (0.6216893799), (0.6223597473), 
        (0.6230306863), (0.6237022013), (0.6243742968), 
        (0.6250469774), (0.6257202475), (0.6263941118), 
        (0.6270685748), (0.6277436412), (0.6284193157), 
        (0.6290956029), (0.6297725076), (0.6304500345), 
        (0.6311281885), (0.6318069743), (0.6324863969), 
        (0.6331664611), (0.6338471719), (0.6345285342), 
        (0.6352105531), (0.6358932335), (0.6365765806), 
        (0.6372605995), (0.6379452954), (0.6386306733), 
        (0.6393167386), (0.6400034965), (0.6406909524), 
        (0.6413791115), (0.6420679793), (0.6427575612), 
        (0.6434478627), (0.6441388892), (0.6448306464), 
        (0.6455231399), (0.6462163752), (0.6469103581), 
        (0.6476050942), (0.6483005895), (0.6489968497), 
        (0.6496938807), (0.6503916883), (0.6510902787), 
        (0.6517896577), (0.6524898314), (0.6531908060), 
        (0.6538925877), (0.6545951826), (0.6552985970), 
        (0.6560028372), (0.6567079096), (0.6574138207), 
        (0.6581205769), (0.6588281848), (0.6595366509), 
        (0.6602459819), (0.6609561845), (0.6616672656), 
        (0.6623792318), (0.6630920902), (0.6638058476), 
        (0.6645205111), (0.6652360877), (0.6659525846), 
        (0.6666700090), (0.6673883681), (0.6681076694), 
        (0.6688279202), (0.6695491279), (0.6702713001), 
        (0.6709944445), (0.6717185686), (0.6724436804), 
        (0.6731697875), (0.6738968979), (0.6746250197), 
        (0.6753541607), (0.6760843292), (0.6768155334), 
        (0.6775477816), (0.6782810821), (0.6790154435), 
        (0.6797508742), (0.6804873829), (0.6812249783), 
        (0.6819636692), (0.6827034645), (0.6834443732), 
        (0.6841864043), (0.6849295670), (0.6856738707), 
        (0.6864193245), (0.6871659381), (0.6879137209), 
        (0.6886626826), (0.6894128330), (0.6901641819), 
        (0.6909167394), (0.6916705154), (0.6924255202), 
        (0.6931817640), (0.6939392573), (0.6946980106), 
        (0.6954580346), (0.6962193399), (0.6969819375), 
        (0.6977458384), (0.6985110538), (0.6992775947), 
        (0.7000454728), (0.7008146993), (0.7015852861), 
        (0.7023572449), (0.7031305875), (0.7039053262), 
        (0.7046814730), (0.7054590403), (0.7062380406), 
        (0.7070184866), (0.7078003910), (0.7085837667), 
        (0.7093686271), (0.7101549851), (0.7109428544), 
        (0.7117322485), (0.7125231812), (0.7133156664), 
        (0.7141097182), (0.7149053510), (0.7157025792), 
        (0.7165014175), (0.7173018808), (0.7181039840), 
        (0.7189077425), (0.7197131717), (0.7205202872), 
        (0.7213291050), (0.7221396410), (0.7229519115), 
        (0.7237659331), (0.7245817226), (0.7253992967), 
        (0.7262186728), (0.7270398684), (0.7278629009), 
        (0.7286877885), (0.7295145492), (0.7303432015), 
        (0.7311737641), (0.7320062560), (0.7328406964), 
        (0.7336771047), (0.7345155010), (0.7353559051), 
        (0.7361983376), (0.7370428191), (0.7378893706), 
        (0.7387380135), (0.7395887694), (0.7404416604), 
        (0.7412967086), (0.7421539369), (0.7430133682), 
        (0.7438750259), (0.7447389337), (0.7456051159), 
        (0.7464735969), (0.7473444016), (0.7482175554), 
        (0.7490930841), (0.7499710136), (0.7508513708), 
        (0.7517341825), (0.7526194763), (0.7535072802), 
        (0.7543976226), (0.7552905324), (0.7561860390), 
        (0.7570841725), (0.7579849631), (0.7588884421), 
        (0.7597946408), (0.7607035915), (0.7616153268), 
        (0.7625298801), (0.7634472852), (0.7643675767), 
        (0.7652907897), (0.7662169602), (0.7671461247), 
        (0.7680783202), (0.7690135849), (0.7699519573), 
        (0.7708934769), (0.7718381839), (0.7727861193), 
        (0.7737373249), (0.7746918433), (0.7756497182), 
        (0.7766109938), (0.7775757156), (0.7785439299), 
        (0.7795156839), (0.7804910259), (0.7814700051), 
        (0.7824526720), (0.7834390780), (0.7844292757), 
        (0.7854233189), (0.7864212625), (0.7874231627), 
        (0.7884290770), (0.7894390642), (0.7904531844), 
        (0.7914714994), (0.7924940720), (0.7935209669), 
        (0.7945522501), (0.7955879894), (0.7966282541), 
        (0.7976731153), (0.7987226460), (0.7997769208), 
        (0.8008360164), (0.8019000114), (0.8029689865), 
        (0.8040430246), (0.8051222106), (0.8062066319), 
        (0.8072963782), (0.8083915416), (0.8094922171), 
        (0.8105985019), (0.8117104963), (0.8128283034), 
        (0.8139520293), (0.8150817833), (0.8162176779), 
        (0.8173598291), (0.8185083563), (0.8196633828), 
        (0.8208250356), (0.8219934457), (0.8231687487), 
        (0.8243510842), (0.8255405965), (0.8267374350), 
        (0.8279417539), (0.8291537129), (0.8303734770), 
        (0.8316012174), (0.8328371112), (0.8340813421), 
        (0.8353341004), (0.8365955839), (0.8378659976), 
        (0.8391455546), (0.8404344762), (0.8417329929), 
        (0.8430413441), (0.8443597795), (0.8456885591), 
        (0.8470279538), (0.8483782466), (0.8497397327), 
        (0.8511127208), (0.8524975337), (0.8538945091), 
        (0.8553040009), (0.8567263800), (0.8581620358), 
        (0.8596113771), (0.8610748340), (0.8625528588), 
        (0.8640459285), (0.8655545458), (0.8670792418), 
        (0.8686205781), (0.8701791489), (0.8717555843), 
        (0.8733505531), (0.8749647664), (0.8765989810), 
        (0.8782540041), (0.8799306981), (0.8816299856), 
        (0.8833528557), (0.8851003712), (0.8868736759), 
        (0.8886740042), (0.8905026908), (0.8923611830), 
        (0.8942510541), (0.8961740195), (0.8981319553), 
        (0.9001269201), (0.9021611810), (0.9042372442), 
        (0.9063578919), (0.9085262269), (0.9107457266), 
        (0.9130203097), (0.9153544187), (0.9177531232), 
        (0.9202222516), (0.9227685599), (0.9253999525), 
        (0.9281257754), (0.9309572137), (0.9339078408), 
        (0.9369944005), (0.9402379506), (0.9436656006), 
        (0.9473132662), (0.9512302838), (0.9554876933), 
        (0.9601945430), (0.9655344322), (0.9718654111), 
        (0.9801120206), (1.0000100270), 
    };

/*** EOF globals.c ***/
