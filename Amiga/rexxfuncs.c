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
#include <rexx/storage.h>
#include <rexx/rxslib.h>
#include <libraries/dos.h>

#include <ctype.h>

#include "globals.h"
#include "rexxfuncs.h"

/* TBD: Function prototypes somewhere else... */
extern void UnGroupOne( ObjectList, int );
extern void PvFreePort( struct MsgPort * );
extern void PvInitPort( struct MsgPort *, char * );

#define MAXARGS         32

static char
    PortName[] =        "ProVector",
    ReplyName[] =       "ProVector.Resp",
    DotX[] =            ".X",
    DotY[] =            ".Y",
    DotR[] =            ".R",
    DotG[] =            ".G",
    DotB[] =            ".B",
    DotC[] =            ".C",
    DotM[] =            ".M",
    DotK[] =            ".K",
    DotX1[] =           ".X1",
    DotY1[] =           ".Y1",
    DotX2[] =           ".X2",
    DotY2[] =           ".Y2",
    DotWidth[] =        ".Width",
    DotHeight[] =       ".Height",
    DotDepth[] =        ".Depth",
    DotDither[] =       ".Dither",
    DotMono[] =         ".Mono",
    DotUseWB[] =        ".UseWB",
    DotRulers[] =       ".Rulers",
    DotFastEdit[] =     ".FastEdit",
    DotToolsStay[] =    ".ToolsStay",
    DotUndoDepth[] =    ".UndoDepth",
    DotFreehandTol[] =  ".FreehandTol",
    DotSelectNew[] =    ".SelectNew",
    DotMagStr[] =       ".MagStr",
    DotPreview[] =      ".Preview",
    DotScaleLines[] =   ".ScaleLines",
    DotSplineAcc[] =    ".SplineAcc",
    DotSplineSteps[] =  ".SplineSteps",
    DotFillType[] =     ".FillType",
    DotEdgeType[] =     ".EdgeType",
    DotFillVal[] =      ".FillVal",
    DotEdgeVal[] =      ".EdgeVal",
    DotEdgeWidth[] =    ".EdgeWidth",
    DotLineJoin[] =     ".LineJoin",
    DotFont[] =         ".Font",
    DotPointSize[] =    ".PointSize",
    DotGradType[] =     ".GradType",
    DotGradInterp[] =   ".GradInterp",
    DotNumColors[] =    ".NumColors",
    DotGradColors[] =   ".GradColors",
    DotGradX[] =        ".GradX",
    DotGradY[] =        ".GradY",
    DotGradAngle[] =    ".GradAngle",
    *TRUESTR = "TRUE",
    *UB[3] = { "Inch", "CM", "Pica" },
    *PB[8] = { "Standard", "Legal", "B4", "B5", "Custom", "A3", "A4", "A5" },
    *TF[2] = { "FALSE", "TRUE" };

#define MAXHASH 512

/* ProVector semaphoring routines */
struct RexxSym {
    short
        ID;
    char
        NArgs, HasRes, NeedsProj, ModProj;
    unsigned short
        ByVal;
    char
        *Name;
    struct RexxSym
        *Next;
};


static char
    RexxPath[512];

struct RexxSym
    *RexxHash[MAXHASH],
    RexxFuncs[] = {

#ifdef DEMO_INPUT
    /* Input routines */
    { RF_WAIT,          1, 0, 0, 0, 0x0001, "Wait" },
    { RF_KEY,           -1,0, 0, 0, 0x0000, "Key" },
    { RF_MOUSE,         -1,0, 0, 0, 0xFFFF, "Mouse" },
    { RF_BTN,           -1,0, 0, 0, 0x0000, "Btn" },
#endif

    /* Locking routines */
    { RF_LOCK,          -1, 0, 0, 0, 0xFFFF, "Lock" },
    { RF_UNLOCK,        0, 0, 0, 0, 0x0000, "UnLock" },

    /* Object selection routines */
    { RF_OBJECT_AT,     2, 1, 1, 0, 0x0003, "ObjectAt" },
    { RF_SELECT_OBJ,    1, 0, 1, 0, 0x0001, "SelectObj" },
    { RF_SELECTED,      1, 1, 1, 0, 0x0001, "Selected" },
    { RF_UNSELECT,      1, 0, 1, 0, 0x0001, "UnSelect" },
    { RF_SELECT_LIST,   1, 1, 1, 0, 0x0000, "SelectList" },
    { RF_SEL_EXTENT,    1, 0, 1, 0, 0x0000, "SelExtent" },

    /* Object manipulation routines */
    { RF_DELETE,        1, 0, 1, 1, 0x0001, "Delete" },
    { RF_CLONE,         3, 1, 1, 1, 0x0007, "Clone" },

    { RF_SMOOTH_OBJ,    1, 0, 1, 1, 0x0001, "SmoothObj" },
    { RF_UNSMOOTH_OBJ,  1, 0, 1, 1, 0x0001, "UnsmoothObj" },
    { RF_MOVE,          3, 0, 1, 1, 0x0007, "Move" },
    { RF_CH_POINTS,     3, 0, 1, 1, 0x0003, "ChangePoints" },
    { RF_SIZE,          5, 0, 1, 1, 0x001F, "Size" },
    { RF_SKEW,          5, 0, 1, 1, 0x001F, "Skew" },
    { RF_MIRROR,        5, 0, 1, 1, 0x001F, "Mirror" },
    { RF_ROTATE,        4, 0, 1, 1, 0x000F, "Rotate" },
    { RF_CH_TYPE,       2, 0, 1, 1, 0x0003, "ChangeType" },
    { RF_CH_FILL_TYPE,  2, 0, 1, 1, 0x0003, "ChangeFillType" },
    { RF_CH_EDGE_TYPE,  2, 0, 1, 1, 0x0003, "ChangeEdgeType" },
    { RF_CH_FILL_VAL,   2, 0, 1, 1, 0x0003, "ChangeFillVal" },
    { RF_CH_EDGE_VAL,   2, 0, 1, 1, 0x0003, "ChangeEdgeVal" },
    { RF_CH_EDGE_WIDTH, 2, 0, 1, 1, 0x0003, "ChangeEdgeWidth" },
    { RF_CH_TEXT,       2, 0, 1, 1, 0x0003, "ChangeText" },
    { RF_CH_FONT,       2, 0, 1, 1, 0x0003, "ChangeFont" },
    { RF_CH_LINE_JOIN,  2, 0, 1, 1, 0x0003, "ChangeLineJoin" },

    { RF_BREAK_OBJ,     2, 0, 1, 1, 0x0003, "BreakObj" },
    { RF_JOIN_OBJS,     2, 1, 1, 1, 0x0003, "JoinObjs" },
    { RF_RE_LAYER,      2, 0, 1, 1, 0x0003, "ReLayer" },
    { RF_UNGROUP,       1, 0, 1, 1, 0x0001, "UnGroup" },
    { RF_GROUP,         2, 1, 1, 1, 0x0001, "Group" },
    { RF_FRONT,         1, 0, 1, 1, 0x0001, "Front" },
    { RF_BACK,          1, 0, 1, 1, 0x0001, "Back" },
    { RF_FORWARD,       1, 0, 1, 1, 0x0001, "Forward" },
    { RF_BACKWARD,      1, 0, 1, 1, 0x0001, "Backward" },

    { RF_ALIGN,         5, 0, 1, 1, 0x001F, "Align" },

    /* Object utility routines */
    { RF_OBJ_TYPE,      1, 1, 1, 0, 0x0001, "TypeOf" },
    { RF_FILL_TYPE,     1, 1, 1, 0, 0x0001, "FillType" },
    { RF_EDGE_TYPE,     1, 1, 1, 0, 0x0001, "EdgeType" },
    { RF_FILL_VAL,      1, 1, 1, 0, 0x0001, "FillVal" },
    { RF_EDGE_VAL,      1, 1, 1, 0, 0x0001, "EdgeVal" },
    { RF_EDGE_WIDTH,    1, 1, 1, 0, 0x0001, "EdgeWidth" },
    { RF_GET_POINTS,    2, 1, 1, 0, 0x0001, "GetPoints" },
    { RF_GET_TEXT,      1, 1, 1, 0, 0x0001, "GetText" },
    { RF_GET_FONT,      1, 1, 1, 0, 0x0001, "GetFont" },
    { RF_GROUP_OBJ,     1, 1, 1, 0, 0x0001, "GroupObj" },
    { RF_FIRST_OBJ,     1, 1, 1, 0, 0x0001, "FirstObj" },
    { RF_NEXT_OBJ,      1, 1, 1, 0, 0x0001, "NextObj" },
    { RF_OBJ_EXTENT,    2, 0, 1, 0, 0x0001, "ObjExtent" },
    { RF_LINE_JOIN,     1, 1, 1, 0, 0x0001, "LineJoin" },
    { RF_LAYER_OF,      1, 1, 1, 0, 0x0001, "LayerOf" },
    { RF_GET_ATTRS,     2, 0, 1, 0, 0x0001, "GetAttrs" },
    { RF_SET_ATTRS,     2, 0, 1, 1, 0x0001, "SetAttrs" },
    { RF_GET_CURR_ATTRS,1, 0, 1, 0, 0x0000, "GetCurrAttrs" },
    { RF_SET_CURR_ATTRS,1, 0, 1, 0, 0x0000, "SetCurrAttrs" },
    { RF_CVT_PATHS,     1, 1, 1, 1, 0x0001, "CvtToPath" },

    /* Object creation routines */
    { RF_POLYGON,       2, 1, 1, 1, 0x0001, "Polygon" },
    { RF_POLYLINE,      2, 1, 1, 1, 0x0001, "PolyLine" },
    { RF_TEXT,          6, 1, 1, 1, 0x003F, "Text" },
    { RF_ARC,           6, 1, 1, 1, 0x003F, "Arc" },
    { RF_REXX,          -1, 1, 1, 1, 0xFFFF, "Rexx" },
    { RF_BITMAP,        1, 1, 1, 1, 0x0001, "Bitmap" },
    { RF_TEXTPATH,      5, 1, 1, 1, 0x000F, "TextPath" },
    { RF_MASK,          2, 1, 1, 1, 0x0001, "Mask" },

    /* Project manipulation routines */
    { RF_NEW_PROJ,      0, 1, 0, 0, 0x0000, "NewProj" },
    { RF_OPEN,          1, 1, 0, 0, 0x0001, "Open" },
    { RF_CLOSE,         1, 1, 1, 0, 0x0001, "Close" },
    { RF_SAVE,          0, 0, 1, 0, 0x0000, "Save" },
    { RF_SAVE_AS,       1, 0, 1, 0, 0x0001, "SaveAs" },
    { RF_FULL_PLOT,     -1,0, 1, 0, 0xFFFF, "FullPlot" },
    { RF_PARTIAL_PLOT,  -1,0, 1, 0, 0xFFFF, "PartialPlot" },
    { RF_CURR_PROJ,     1, 1, 0, 0, 0x0001, "CurrProj" },
    { RF_GET_CURR_PROJ, 0, 1, 0, 0, 0x0000, "GetCurrProj" },
    { RF_FIRST_PROJ,    0, 1, 0, 0, 0x0000, "FirstProj" },
    { RF_NEXT_PROJ,     1, 1, 1, 0, 0x0001, "NextProj" },
    { RF_PROJ_NAME,     1, 1, 1, 0, 0x0001, "ProjName" },
    { RF_MOVE_PROJ,     3, 0, 1, 0, 0x0007, "MoveProj" },
    { RF_SIZE_PROJ,     3, 0, 1, 0, 0x0007, "SizeProj" },
    { RF_FRONT_PROJ,    1, 0, 1, 0, 0x0001, "FrontProj" },
    { RF_BACK_PROJ,     1, 0, 1, 0, 0x0001, "BackProj" },
    { RF_IMPORT,        -1,0, 1, 0, 0xFFFF, "Import" },
    { RF_IMPORT_DR2D,   1, 0, 1, 0, 0x0001, "ImportDR2D" },

    /* Layer functions */
    { RF_CURR_LAYER,    -1,1, 1, 1, 0x0001, "CurrentLayer" },
    { RF_NEW_LAYER,     1, 0, 1, 1, 0x0001, "CreateLayer" },
    { RF_DEL_LAYER,     1, 0, 1, 1, 0x0001, "DeleteLayer" },
    { RF_SHOW_LAYER,    2, 1, 1, 1, 0x0003, "ShowLayer" },
    { RF_EDIT_LAYER,    2, 1, 1, 1, 0x0003, "EditLayer" },
    { RF_MERGE_LAYER,   2, 0, 1, 1, 0x0003, "MergeLayer" },
    { RF_CHANGE_LAYER,  2, 0, 1, 1, 0x0003, "ChangeLayer" },
    { RF_GET_LAYERS,    1, 1, 1, 0, 0x0000, "GetLayers" },
    { RF_LAYER_STATUS,  1, 1, 1, 0, 0x0001, "LayerStatus" },
    { RF_LAYER_FRONT,   1, 1, 1, 1, 0x0001, "LayerToFront" },
    { RF_LAYER_BACK,    1, 1, 1, 1, 0x0001, "LayerToBack" },
    { RF_LAYER_FORE,    1, 1, 1, 1, 0x0001, "LayerForward" },
    { RF_LAYER_BACKWARD,1, 1, 1, 1, 0x0001, "LayerBackward" },

    /* Clipboard functions */
    { RF_CUT_OBJS,      2, 0, 1, 1, 0x0001, "CutObjects" },
    { RF_COPY_OBJS,     2, 0, 1, 1, 0x0001, "CopyObjects" },
    { RF_PASTE_OBJS,    0, 0, 1, 1, 0x0000, "PasteObjects" },

    /* Misc functions */
    { RF_GET_DATA,      5, 0, 1, 0, 0x001F, "GetUserData" },
    { RF_GET_INPUT,     1, 1, 1, 0, 0x0000, "GetInputPoints" },
    { RF_SET_GRID,      1, 0, 1, 0, 0x0001, "SetGridSize" },
    { RF_GET_GRID,      0, 1, 1, 0, 0x0000, "GetGridSize" },
    { RF_GRID_SNAP,     1, 0, 1, 0, 0x0001, "GridSnap" },
    { RF_GRID_DISP,     1, 0, 1, 0, 0x0001, "GridDisplay" },
    { RF_SET_SCREEN,    1, 0, 0, 0, 0x0000, "SetScreenFormat" },
    { RF_GET_SCREEN,    1, 0, 0, 0, 0x0000, "GetScreenFormat" },
    { RF_SET_COLOR,     2, 0, 0, 0, 0x0001, "SetScreenColor" },
    { RF_GET_COLOR,     2, 0, 0, 0, 0x0001, "GetScreenColor" },
    { RF_SET_PAGE,      1, 0, 1, 1, 0x0000, "SetPageSize" },
    { RF_GET_PAGE,      1, 0, 1, 0, 0x0000, "GetPageSize" },
    { RF_SET_CURVE,     1, 0, 0, 0, 0x0001, "SetCurveFit" },
    { RF_GET_CURVE,     0, 1, 0, 0, 0x0000, "GetCurveFit" },
    { RF_SET_MAG,       1, 0, 0, 0, 0x0001, "SetMagStrength" },
    { RF_GET_MAG,       0, 1, 0, 0, 0x0000, "GetMagStrength" },
    { RF_SET_COORDS,    1, 0, 1, 0, 0x0001, "SetCoords" },
    { RF_MOVE_COORDS,   2, 0, 1, 0, 0x0003, "MoveCoords" },
    { RF_MAGNETIZE,     2, 0, 1, 0, 0x0001, "Magnetize" },
    { RF_GETMAGNETS,    1, 1, 1, 0, 0x0000, "GetMagnets" },
    { RF_TOOLBOX,       1, 0, 0, 0, 0x0001, "Toolbox" },
    { RF_MOVE_TOOLS,    2, 0, 0, 0, 0x0003, "MoveTools" },
    { RF_WORKBENCH,     1, 0, 0, 0, 0x0001, "WorkBench" },
    { RF_STATUS,        1, 0, 1, 0, 0x0001, "Status" },
    { RF_MOVE_STAT,     2, 0, 1, 0, 0x0003, "MoveStatus" },
    { RF_SETVIEW,       1, 0, 1, 0, 0x0000, "SetView" },
    { RF_GETVIEW,       1, 0, 1, 0, 0x0000, "GetView" },

    { RF_GETCMYK,       2, 0, 1, 0, 0x0001, "GetCMYK" },
    { RF_GETCOLOR,      2, 0, 1, 0, 0x0001, "GetColor" },
    { RF_GETTRAP,       2, 0, 1, 0, 0x0001, "GetTrap" },
    { RF_GETCOLORNAME,  1, 1, 1, 0, 0x0001, "GetColorName" },
    { RF_GETFILL,       1, 1, 1, 0, 0x0001, "GetFill" },

    { RF_SETCOLOR,      2, 0, 1, 1, 0x0001, "SetColor" },
    { RF_SETTRAP,       2, 0, 1, 1, 0x0001, "SetTrap" },
    { RF_SETCOLORNAME,  2, 0, 1, 1, 0x0001, "SetColorName" },
    { RF_SETCMYK,       2, 0, 1, 1, 0x0001, "SetCMYK" },
    { RF_SETFILL,       2, 0, 1, 1, 0x0003, "SetFill" },

    { RF_DEFINE,        2, 1, 0, 0, 0x0003, "Define" },
    { RF_UNDEF,         1, 0, 0, 0, 0x0001, "UnDef" },
    { RF_SCREEN,        0, 1, 0, 0, 0x0000, "Screen" },
    { RF_GETSTR,        3, 1, 0, 0, 0x0007, "GetStr" },
    { RF_GETBOOL,       3, 0, 0, 0, 0x0007, "GetBool" },
    { RF_PUSH_UNDO,     0, 0, 1, 0, 0x0000, "PushUndo" },
    { RF_SAVE_UNDO,     1, 0, 1, 0, 0x0001, "SaveUndo" },
    { RF_BEGIN_MULT,    0, 0, 1, 0, 0x0000, "BeginMultipleUndo" },
    { RF_END_MULT,      0, 0, 1, 0, 0x0000, "EndMultipleUndo" },
    { RF_REPAIR,        0, 0, 1, 0, 0x0000, "Repair" },
    { RF_RX_DEFINE,     1, 0, 0, 0, 0x0001, "RxDefine" },
    { RF_DEFINE_KEY,    -1, 0, 0, 0, 0x0003, "DefineKey" },
    { RF_PROMPT,        1, 0, 0, 0, 0x0001, "Prompt" },
    { RF_END_PROMPT,    0, 0, 0, 0, 0x0000, "EndPrompt" },
    { RF_CHECK_OBJS,    1, 1, 0, 0, 0x0001, "CheckObjs" },
    { RF_GET_UNITS,     0, 1, 1, 0, 0x0000, "GetUnits" },
    { RF_SET_UNITS,     1, 0, 1, 1, 0x0001, "SetUnits" },
    { RF_GET_PORT,      0, 1, 1, 0, 0x0000, "GetPortrait" },
    { RF_SET_PORT,      1, 0, 1, 1, 0x0001, "SetPortrait" },
    { RF_GET_PTYPE,     0, 1, 1, 0, 0x0000, "GetPageType" },
    { RF_SET_PTYPE,     1, 0, 1, 1, 0x0001, "SetPageType" },
    { RF_GET_PDIMS,     1, 0, 1, 0, 0x0000, "GetPageDims" },
    { RF_SET_PDIMS,     1, 0, 1, 1, 0x0000, "SetPageDims" },
    { RF_GETGRAD,       2, 0, 1, 0, 0x0001, "GetGradient" },
    { RF_SETGRAD,       2, 0, 1, 1, 0x0001, "SetGradient" },
    { RF_DAMAGE_ALL,    0, 1, 0, 0, 0x0000, "DamageAll" },
    { RF_NUMCOLORS,     0, 1, 1, 0, 0x0000, "NumColors" },

#ifdef DEMO_INPUT
    { RF_RECORD,        -1, 0, 0, 0, 0x0001, "Record" },
#endif

};

#define NUMREXX         (sizeof(RexxFuncs)/sizeof(RexxFuncs[0]))

struct RexxLib
    *RexxSysBase;
static int
    CheckObjects,
    NeedReset,
    LockWait,
    NumReplys,
    RexxIsLocked;
struct MsgPort
    ReplyPort;
static struct RexxMsg
    *RxMsg;
static unsigned char
    IsString[MAXARGS];
static jmp_buf
    ProjLoc,
    ObjLoc,
    ErrLoc;
static long
    Res1;
static char
    Res2[256];

struct Pending {
    struct RexxMsg
        *Msg;
    struct Pending
        *Next;
};

static struct Pending
    *LocksPending,
    *PendingTail;

static unsigned long Hash( register char *s )
{
    register unsigned long
        Res, t;
    int
        c;

    Res = 0;
    for( /* NO INIT */; *s; s++ ) {
        c = *s;
        if( islower(c) )        c = toupper(c);
        Res = (Res << 4) + c;
        t = Res & 0xF0000000;
        if( t ) {
            Res ^= (t >> 24);
            Res ^= t;
        }
    }
    return Res % MAXHASH;
}


static int FindProg( char *ProgName, char *Buff )
{
    long
        FileLock;
    char
        *Space;
    int
        n;

    Space = strchr( ProgName, ' ' );
    if( Space ) {
        *Space = 0;
    }

    strcpy( Buff, ProgName );
    FileLock = Lock( Buff, ACCESS_READ );
    if( !FileLock ) {
        strcpy( Buff, RexxPath );
        n = strlen( Buff );
        if( n && (Buff[n-1] != '/') && (Buff[n-1] != ':') ) {
            strcat( Buff, "/" );
        }
        strcat( Buff, ProgName );
        FileLock = Lock( Buff, ACCESS_READ );
    }
    if( !FileLock ) {
        strcat( Buff, ".pvrx" );
        FileLock = Lock( Buff, ACCESS_READ );
    }

    if( Space ) {
        strcat( Buff, " " );
        strcat( Buff, Space+1 );
        *Space = ' ';
    }

    if( FileLock ) {
        UnLock( FileLock );
        return 1;
    }
    else {
        return 0;
    }
}


void InitRexx( void )
{
    static char
        StartupPath[256];
    struct MsgPort
        *RxPort;
    char
        *ErrMsg = "NULL";
    int
        i, hval;

    strcpy( RexxPath, SelectPath( "REXX" ) );

    /* Hash the symbol table */
    for( i = 0; i < (sizeof(RexxFuncs) / sizeof(struct RexxSym)); i++ ) {
        hval = Hash( RexxFuncs[i].Name );
        RexxFuncs[i].Next = RexxHash[hval];
        RexxHash[hval] = &RexxFuncs[i];
    }

    RexxSysBase = (struct RexxLib *)OpenLibrary( "rexxsyslib.library", 0L );
    if( !RexxSysBase ) {
        ErrMsg = "OpenLibrary";
        goto ErrOut;
    }

    RxPort = FindPort( PortName );
    if( RxPort ) {
        FatalError( "ProVector already running" );
        CloseLibrary( (struct Library *)RexxSysBase );
        RexxSysBase = 0;
        GlobTerm();
        DrawProcess->pr_WindowPtr = OldWindowPtr;
        nexit( 1 );
    }

    RxPort = FindPort( "REXX" );
    if( !RxPort ) {
        ErrMsg = "RxPort";
        goto ErrOut;
    }

    PvInitPort( &ReplyPort, ReplyName );
    AddPort( &ReplyPort );

    PvInitPort( &PV_Port, PortName );
    AddPort( &PV_Port );

    if( FindProg( StartupName, StartupPath ) ) {
        RexxIsLocked = 1;
    }
#if 0
    else if( !MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }
#endif

    return;

ErrOut :
    Error( "AREXX error %s", ErrMsg);

    if( RexxSysBase )   CloseLibrary( (struct Library *)RexxSysBase );
    RexxSysBase = 0;

#if 0
    if( !MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }
#endif
}


static int ObjInObj( ObjectList Obj, ObjectList Where )
{
    ObjectList
        Curr;

    if( Obj == Where )  return 1;

    switch( Where->OL_Header.OH_Kind ) {
    case O_MASK :
        for( Curr = Where->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            if( ObjInObj( Obj, Curr ) ) return 1;
        }
        return 0;

    case O_GROUP :
        for( Curr = Where->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            if( ObjInObj( Obj, Curr ) ) return 1;
        }
        return 0;

    case O_EXTERNAL :
        return ObjInObj( Obj, Where->OL_Data.O_Extern->Object );

    default :
        return 0;
    }
}


static ObjectList ObjFromID( char *Str, int InGroup )
{
    int
        i, ID;
    ObjectList
        Curr, Obj;

    ID = atoi( Str );
    if( !ID || (ID & 1) ) {
        /* Definitely bad */
        longjmp( ObjLoc, 1 );
    }

    Obj = (ObjectList)ID;
    if( !CheckObjects ) {
        return Obj;
    }

    /* Check objects in layers */
    for( i = 0; i < Proj->NumLayers; i++ ) {
        for( Curr = Proj->LayerList[i]; Curr; Curr = Curr->OL_Next ) {
            if( Curr == Obj )                           return Obj;
            if( InGroup && ObjInObj( Obj, Curr ) )      return Obj;
        }
    }

    /* Check objects in OO fill patterns */
    for( i = 0; i < NUM_PATT; i++ ) {
        Curr = Proj->LinePatts[i];
        if( Curr == Obj )                               return Obj;
        if( InGroup && ObjInObj( Obj, Curr ) )  return Obj;
    }

    longjmp( ObjLoc, 1 );
    return 0;
}


Project *ProjFromID( char *Str )
{
    Project
        *Curr, *Res;
    int
        ID;

    ID = atoi( Str );
    if( !ID || (ID & 1) )       longjmp( ProjLoc, 1 );

    Res = (Project *)ID;
    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        if( Curr == Res )       return Res;
    }
    longjmp( ProjLoc, 1 );
    return 0;
}


void CallRex( char *Str )
{
    static char
        MacroPath[512];
    struct MsgPort
        *RxPort;
    struct RexxMsg
        *RMsg;

    if( !RexxSysBase )                  return;
    if( !FindProg( Str, MacroPath ) ) {
        Error( "Can't find %s", Str );
        return;
    }
    if( RexxIsLocked )                  StartSnooze();

    RMsg = CreateRexxMsg( &ReplyPort, "pvrx", PortName );
    RMsg->rm_Action = RXCOMM | (1 << RXFB_NOIO);
    RMsg->rm_Args[0] = (STRPTR)CreateArgstring( MacroPath, strlen(MacroPath) );

    Forbid();
    RxPort = FindPort( "REXX" );
    if( RxPort ) {
        PutMsg( RxPort, (struct Message *)RMsg );
        NumReplys++;
    }
    Permit();
}

static void
    CheckRexxCall( int NumArgs, char **Args, int *Which );

void CheckRexx( void )
{
    struct RexxMsg
        *SaveMsg,
        *RMsg;
    int
        Which,
        NArgs;
    struct Pending
        *Pend;
    char
        *s, *t;
    char
        *Args[MAXARGS];

    /* Make this function reentrant */
    SaveMsg = RxMsg;

    if( !RexxSysBase )          return;

    for(        RMsg = (struct RexxMsg *)GetMsg( &ReplyPort );
                RMsg;
                RMsg = (struct RexxMsg *)GetMsg( &ReplyPort ) )
    {
        DeleteArgstring( RMsg->rm_Args[0] );
        DeleteRexxMsg( RMsg );
        NumReplys--;
    }

    for(        RMsg = (struct RexxMsg *)GetMsg( &PV_Port );
                RMsg;
                RMsg = (struct RexxMsg *)GetMsg( &PV_Port ) )
    {
        RxMsg = RMsg;

        for( NArgs = 0; NArgs < MAXARGS; NArgs++ ) {
            Args[NArgs] = 0;
        }

        NArgs = 0;
        s = RMsg->rm_Args[0];

        while( NArgs < MAXARGS ) {
            while( isspace( *s ) )      s++;

            if( *s == '\0' )            break;

            if( *s == '\"' ) {
                t = ++s;
                IsString[NArgs] = 1;
                while( (*s != '\0') && (*s != '\"') )   s++;
            }
            else {
                IsString[NArgs] = 0;
                t = s;
                while( (*s != '\0') && !isspace( *s ) )         s++;
            }
            Args[NArgs] = nalloc( s - t + 1 );
            strncpy( Args[NArgs], t, s - t );
            Args[NArgs][s - t] = 0;
            NArgs++;
            if( *s == '\"' )    s++;
        }

        CheckRexxCall( NArgs - 1, Args, &Which );
        RMsg->rm_Result1 = Res1;
        if(!Res1 && RexxFuncs[Which].HasRes && (RMsg->rm_Action&RXFF_RESULT)) {
            RMsg->rm_Result2 = (long)CreateArgstring( Res2, strlen(Res2) );
        }
        else {
            RMsg->rm_Result2 = 0;
        }
        if( !Res1 && RexxFuncs[Which].ModProj ) {
            Proj->Saved = 0;
        }
        if( LockWait ) {
            Pend = nalloc( sizeof( struct Pending ) );
            Pend->Msg = RMsg;
            Pend->Next = 0;
            if( PendingTail )   PendingTail->Next = Pend;
            else                LocksPending = Pend;
            PendingTail = Pend;
            LockWait = 0;
        }
        else {
            ReplyMsg( (struct Message *)RMsg );
        }

        for( NArgs--; NArgs >= 0; NArgs-- ) {
            nfree( Args[NArgs] );
        }

        if( NeedReset ) {
            NeedReset = 0;
            /* Make this function reentrant */
            RxMsg = SaveMsg;
            longjmp( reopen_buf, 1 );
        }
    }

    /* Make this function reentrant */
    RxMsg = SaveMsg;
}


static void UpperCase( char *Name )
{
    for( ; *Name; Name++ ) {
        *Name = toupper( *Name );
    }
}


static char *ValOf( char *Name )
{
    char
        *Res;

    if( (*Name == '-') || (*Name == '.') || isdigit(*Name) ) {
        return Name;
    }
    UpperCase( Name );
    if( GetRexxVar( RxMsg, Name, (STRPTR *) &Res ) != 0 ) {
        return Name;
    }
    if( !Res ) {
        return Name;
    }
    free( Name );
    Name = nalloc( strlen( Res ) + 1 );
    strcpy( Name, Res );
    return Name;
}

static char
    WholeName[80];

static char *GetRxVar( char *VarName, int SubScript, char *DotName, int Err )
{
    char
        *Res;

    if( SubScript < 0 ) {
        sprintf( WholeName, "%s%s", VarName, DotName );
    }
    else {
        sprintf( WholeName, "%s.%d%s", VarName, SubScript, DotName );
    }
    UpperCase( WholeName );
    if( GetRexxVar( RxMsg, WholeName, (STRPTR *) &Res ) != 0 ) {
        if( Err )       longjmp( ErrLoc, 1 );
        else            return 0;
    }
    if( !Res ) {
        if( Err )       longjmp( ErrLoc, 1 );
        else            return 0;
    }
    return Res;
}


static void SetRxVar( char *VarName, int SubScript, char *DotName, char *Value )
{
    if( SubScript < 0 ) {
        sprintf( WholeName, "%s%s", VarName, DotName );
    }
    else {
        sprintf( WholeName, "%s.%d%s", VarName, SubScript, DotName );
    }
    UpperCase( WholeName );
    if( SetRexxVar( RxMsg, (STRPTR) WholeName,
                (STRPTR) Value, strlen(Value) ) != 0 )
    {
        longjmp( ErrLoc, 1 );
    }
}

static SelectList SelFromArgs( char **Args )
{
    SelectList
        First, Sel;
    int
        i, n;

    First = Sel = (SelectList)0;
    n = atoi( Args[1] );
    for( i = 0; i < n; i++ ) {
        if( Sel ) {
            Sel->SL_Next = nalloc( sizeof(struct _sl) );
            Sel = Sel->SL_Next;
        }
        else {
            First = Sel = nalloc( sizeof(struct _sl) );
        }
        Sel->SL_Object = ObjFromID( GetRxVar( Args[2], i, "", 1 ), 0 );
        Sel->SL_Next = (SelectList)0;
    }
    return First;
}


static void RfLock( int NumArgs, char **Args )
{
    switch( NumArgs ) {
    case 0 :
        if( RexxIsLocked )      Res1 = RE_LOCKED;
        else                    RexxIsLocked = 1;
        break;
    case 1 :
        if( stricmp( Args[1], "WAIT" ) == 0 ) {
            if( RexxIsLocked )  LockWait = 1;
            RexxIsLocked = 1;
        }
        else {
            Res1 = RE_BAD_ARG;
        }
        break;
    default :
        Res1 = RE_ARG_COUNT;
        break;
    }
}


static void RfUnlock( int NumArgs, char **Args )
{
    struct Pending
        *Pend;

    if( LocksPending ) {
        Pend = LocksPending->Next;
        ReplyMsg( (struct Message *)LocksPending->Msg );
        nfree( LocksPending );
        LocksPending = Pend;
        if( !LocksPending ) {
            PendingTail = 0;
            RexxIsLocked = 0;
            EndSnooze();
        }
    }
    else if( !RexxIsLocked ) {
        Res1 = RE_UNLOCKED;
    }
    else {
        RexxIsLocked = 0;
        EndSnooze();
    }
    if( !MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }
}


static void RfObjectAt( int NumArgs, char **Args )
{
    float
        X, Y;
    ObjectList
        Obj;

    X = atof(Args[1]);  Y = atof(Args[2]);
    Obj = FindObject( X, Y );
    sprintf( Res2, "%d", Obj );
}


static void RfSelectObj( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    UnSelectOne( Obj );
    Select( Obj );
}


static void RfSelected( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    sprintf( Res2, "%d", !!IsSelected( Obj ) );
}


static void RfUnselect( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    if( IsSelected( Obj ) )     UnSelectOne( Obj );
    else                        Res1 = RE_NOT_SEL;
}


static void RfSelectList( int NumArgs, char **Args )
{
    int
        n;
    SelectList
        Sel;

    for( n = 0, Sel = Proj->Selected; Sel; n++, Sel = Sel->SL_Next ) {
        sprintf( Res2, "%d", (long)Sel->SL_Object );
        SetRxVar( Args[1], n, "", Res2 );
#ifdef DEMO_COPY
        if( n > 1 )     break;
#endif
    }
    sprintf( Res2, "%d", n );
}


static void RfSelExtent( int NumArgs, char **Args )
{
    float
        X, Y, X2, Y2;

    if( !Proj->Selected ) {
        Res1 = RE_NO_SELECT;
        return;
    }
    SelectExtent( &X, &Y, &X2, &Y2 );

    sprintf( Res2, "%g", X ); SetRxVar( Args[1], -1, DotX1, Res2 );
    sprintf( Res2, "%g", Y ); SetRxVar( Args[1], -1, DotY1, Res2 );
    sprintf( Res2, "%g", X2 ); SetRxVar( Args[1], -1, DotX2, Res2 );
    sprintf( Res2, "%g", Y2 ); SetRxVar( Args[1], -1, DotY2, Res2 );
}


static void RfDelete( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    if( IsSelected( Obj ) ) {
        UnSelectOne( Obj );
    }
    DeMagnetize( Obj );
    DeleteOne( Obj, 0 );
}


static void RfClone( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y;

    Obj = ObjFromID( Args[1], 1 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    CopyOne( Obj, X, Y, 0 );
    sprintf( Res2, "%d", Proj->LastList[Proj->CurrLayer] );
}


static void RfSmoothObj( int NumArgs, char **Args )
{
    SmoothOne( ObjFromID( Args[1], 0 ), 1 );
}


static void RfUnsmoothObj( int NumArgs, char **Args )
{
    UnsmoothOne( ObjFromID( Args[1], 0 ), 1 );
}


static void RfMove( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y;

    Obj = ObjFromID( Args[1], 0 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    MoveOne( Obj, X, Y, 1, 0 );
}


static void RfChPoints( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    int
        i, n;
    char
        *VarName, *XVal, *YVal;
    float
        X, Y,
        *Points1;

    Obj = ObjFromID( Args[1], 1 );
    n = atoi( Args[2] );
    VarName = Args[3];

    /* Filter out non-polygonal-type objects */
    switch( Obj->OL_Header.OH_Kind ) {
    case O_MASK :
    case O_C_BEZ :
    case O_O_BEZ :
    case O_TEXTPATH :
        break;
    default :
        Res1 = RE_NOT_POLY;
        return;
    }

    /* Now, put the points into PV form */
    Points1 = nalloc( 2*n*sizeof(float) );
    for( i = 0; i < n; i++ ) {
        XVal = GetRxVar( VarName, i, DotX, 1 );
        YVal = GetRxVar( VarName, i, DotY, 1 );

        if( stricmp( XVal, "INDICATOR" ) == 0 ) {
            SET_IND( Points1, i );
            SET_FLG( Points1, i, atoi(YVal) );
        }
        else {
            X = atof(XVal);     Y = atof(YVal);
            Points1[2*i] = X;           Points1[2*i+1] = Y;
        }
    }

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

    /* Put the data where it belongs */
    switch( Obj->OL_Header.OH_Kind ) {
    case O_MASK :
        nfree( Obj->OL_Data.O_Mask->Path );
        Obj->OL_Data.O_Mask->Path = Points1;
        Obj->OL_Header.OH_Size = n;
        break;

    case O_O_BEZ : case O_C_BEZ :
        nfree( Obj->OL_Data.O_Points );
        Obj->OL_Data.O_Points = Points1;
        Obj->OL_Header.OH_Size = n;
        break;

    case O_TEXTPATH :
        nfree( Obj->OL_Data.O_TextPath->T_Path );
        Obj->OL_Data.O_TextPath->T_Path = Points1;
        Obj->OL_Data.O_TextPath->T_NumPath = n;
        break;

        break;
    }

    /* Clean up */
    ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfSize( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y, X2, Y2;

    Obj = ObjFromID( Args[1], 0 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    X2 = atof(Args[4]); Y2 = atof(Args[5]);
    SizeOne( Obj, X, Y, X2, Y2, 1, 0 );
}


static void RfSkew( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y, X2, Y2;

    Obj = ObjFromID( Args[1], 0 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    X2 = atof(Args[4]); Y2 = atof(Args[5]);
    SkewOne( Obj, X, Y, X2, Y2, 1, 0 );
}


static void RfMirror( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y, X2, Y2;

    Obj = ObjFromID( Args[1], 0 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    X2 = atof(Args[4]); Y2 = atof(Args[5]);
    MirrorOne( Obj, X, Y, X2, Y2, 1, 0 );
}


static void RfRotate( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y, X2;

    Obj = ObjFromID( Args[1], 0 );
    X = atof(Args[2]);  Y = atof(Args[3]);
    X2 =atof(Args[4]);
    RotOne( Obj, X, Y, X2, isin( X2 ), icos( X2 ), 1, 0 );
}


static void RfChType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    switch( Obj->OL_Header.OH_Kind ) {
    case O_O_BEZ : case O_C_BEZ :
        if( stricmp( Args[2], "Polygon" ) == 0 ) {
            Obj->OL_Header.OH_Kind = O_C_BEZ;
        }
        else if( stricmp( Args[2], "Polyline" ) == 0 ) {
            Obj->OL_Header.OH_Kind = O_O_BEZ;
        }
        else {
            Res1 = RE_NOT_POLY;
            break;
        }
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        break;
    default :
        Res1 = RE_NOT_POLY;
        break;
    }
}


static void RfChFillType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_FStyle = atoi( Args[2] );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChEdgeType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_EStyle = atoi( Args[2] );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChFillVal( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_FColor = atoi( Args[2] );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChEdgeVal( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_EColor = atoi( Args[2] );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChEdgeWidth( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_Weight = atof(Args[2]);
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChText( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );

    switch( Obj->OL_Header.OH_Kind ) {
    case O_TEXT :
        nfree( Obj->OL_Data.O_Text->T_String );
        Obj->OL_Data.O_Text->T_String = nalloc( strlen( Args[2] ) + 1 );
        strcpy( Obj->OL_Data.O_Text->T_String, Args[2] );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        fnt_bounds(     Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds );
        break;
    case O_TEXTPATH :
        nfree( Obj->OL_Data.O_TextPath->T_String );
        Obj->OL_Data.O_TextPath->T_String = nalloc( strlen( Args[2] ) + 1 );
        strcpy( Obj->OL_Data.O_TextPath->T_String, Args[2] );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        break;
    default :
        Res1 = RE_NOT_TEXT;
        return;
    }


    ObjExtent( Obj,             &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChFont( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    ProjFont
        TFont;

    Obj = ObjFromID( Args[1], 1 );
    if(         (Obj->OL_Header.OH_Kind != O_TEXT) /* ||
                (Obj->OL_Header.OH_Kind != O_TEXTPATH) */ )
    {
        Res1 = RE_NOT_TEXT;
        return;
    }
    TFont = GetFontByName( Args[2] );
    if( !TFont ) { Res1 = RE_NO_FONT; return; }

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    Obj->OL_Data.O_Text->T_Font = TFont;
    fnt_bounds(         Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds );
    ObjExtent( Obj,             &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfChLineJoin( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    Obj->OL_Header.OH_EJoin = atoi(Args[2]);
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfBreakObj( int NumArgs, char **Args )
{
    BreakOne( ObjFromID( Args[1], 1 ) );
}


static void RfJoinObjs( int NumArgs, char **Args )
{
    SelectList
        Sel;

    Sel = SelFromArgs( Args );
    sprintf( Res2, "%d", JoinObjs( Sel, 0 ) );
}


static void RfReLayer( int NumArgs, char **Args )
{
    ReLayer( ObjFromID( Args[1], 1 ), Args[2] );
}


static void RfUngroup( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    if( IsSelected( Obj ) ) {
        UnSelectOne( Obj );
    }
    DeMagnetize( Obj );
    UnGroupOne( Obj, 0 );
}


static void RfGroup( int NumArgs, char **Args )
{
    SelectList
        Sel, First;

    First = SelFromArgs( Args );
    sprintf( Res2, "%d", MakeGroup( First ) );
    for( ; First; First = Sel ) {
        Sel = First->SL_Next;
        nfree( First );
    }
}


static void RfFront( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    ObjToTop( Obj );
    DisplayNew( Obj, 1 );
}


static void RfForward( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    ObjUp( Obj );
    DisplayNew( Obj, 1 );
}


static void RfBack( int NumArgs, char **Args )
{
    
    ObjToBot( ObjFromID( Args[1], 0 ) );
}


static void RfBackward( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 0 );
    ObjDown( Obj );
    DisplayNew( Obj, 1 );
}


static void RfAlign( int NumArgs, char **Args )
{
    SelectList
        First, Sel;
    int
        AlignFrom, DoHoriz, DoVert;

    First = SelFromArgs( Args );

    if( stricmp( Args[3], "UL" ) == 0 ) {
        AlignFrom = ALIGN_UL;
    }
    else if( stricmp( Args[3], "UR" ) == 0 ) {
        AlignFrom = ALIGN_UR;
    }
    else if( stricmp( Args[3], "LL" ) == 0 ) {
        AlignFrom = ALIGN_LL;
    }
    else if( stricmp( Args[3], "LR" ) == 0 ) {
        AlignFrom = ALIGN_LR;
    }
    else if( stricmp( Args[3], "CENT" ) == 0 ) {
        AlignFrom = ALIGN_CENTER;
    }
    else if( stricmp( Args[3], "POINTS" ) == 0 ) {
        AlignFrom = ALIGN_ALL;
    }
    else {
        Res1 = RE_BAD_ARG;
        goto Error;
    }

    if( stricmp( Args[5], "HORIZ" ) == 0 ) {
        DoHoriz = 1;    DoVert = 0;
    }
    else if( stricmp( Args[5], "VERT" ) == 0 ) {
        DoHoriz = 0;    DoVert = 1;
    }
    else if( stricmp( Args[5], "BOTH" ) == 0 ) {
        DoHoriz = 1;    DoVert = 1;
    }
    else {
        Res1 = RE_BAD_ARG;
        goto Error;
    }

    if( stricmp( Args[4], "RELATIVE" ) == 0 ) {
        if( AlignFrom == ALIGN_ALL ) {
            Res1 = RE_BAD_ARG;
        }
        else {
            RelAlign( First, DoHoriz, AlignFrom, 0 );
        }
    }
    else if( stricmp( Args[4], "GRID" ) == 0 ) {
        GridAlign( First, DoHoriz, DoVert, AlignFrom, 0 );
    }
    else {
        Res1 = RE_BAD_ARG;
    }

Error :
    for( ; First; First = Sel ) {
        Sel = First->SL_Next;
        nfree( First );
    }
}


static void RfObjType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    switch( Obj->OL_Header.OH_Kind ) {
    case O_TEXT :       strcpy( Res2, "Text" );         break;
    case O_TEXTPATH :   strcpy( Res2, "TextPath" );     break;
    case O_GROUP :      strcpy( Res2, "Group" );        break;
    case O_MASK :       strcpy( Res2, "Mask" );         break;
    case O_EXTERNAL :   strcpy( Res2, "External" );     break;
    case O_C_BEZ :      strcpy( Res2, "Polygon" );      break;
    case O_O_BEZ :      strcpy( Res2, "Polyline" );     break;
    case O_BITMAP :     strcpy( Res2, "Bitmap" );       break;
    default :           Res1 = RE_BAD_OBJ;              break;
    }
}


static void RfFillType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%d", Obj->OL_Header.OH_FStyle );
}


static void RfEdgeType( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%d", Obj->OL_Header.OH_EStyle );
}


static void RfFillVal( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%d", Obj->OL_Header.OH_FColor );
}


static void RfEdgeVal( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%d", Obj->OL_Header.OH_EColor );
}


static void RfEdgeWidth( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%g", Obj->OL_Header.OH_Weight );
}


static void RfLayerOf( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    strcpy( Res2, Proj->LayerNames[Obj->OL_Header.OH_Layer] );
}


static void RfGetAttrs( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        Y;

    Obj = ObjFromID( Args[1], 1 );

    sprintf( Res2, "%d", Obj->OL_Header.OH_FStyle );
    SetRxVar( Args[2], -1, DotFillType, Res2 );

    sprintf( Res2, "%d", Obj->OL_Header.OH_EStyle );
    SetRxVar( Args[2], -1, DotEdgeType, Res2 );

    sprintf( Res2, "%d", Obj->OL_Header.OH_FColor );
    SetRxVar( Args[2], -1, DotFillVal, Res2 );

    sprintf( Res2, "%d", Obj->OL_Header.OH_EColor );
    SetRxVar( Args[2], -1, DotEdgeVal, Res2 );

    sprintf( Res2, "%g", Obj->OL_Header.OH_Weight );
    SetRxVar( Args[2], -1, DotEdgeWidth, Res2 );

    sprintf( Res2, "%d", Obj->OL_Header.OH_EJoin );
    SetRxVar( Args[2], -1, DotLineJoin, Res2 );

    if( Obj->OL_Header.OH_Kind == O_TEXT ) {
        SetRxVar( Args[2], -1, DotFont, Obj->OL_Data.O_Text->T_Font->FontName );
        Y = ExtUnits( U_PICA, Obj->OL_Data.O_Text->T_YSize );
        sprintf( Res2, "%d", (int)(0.5 + 12.*Y) );
        SetRxVar( Args[2], -1, DotPointSize, Res2 );
    }
    else if( Obj->OL_Header.OH_Kind == O_TEXTPATH ) {
        SetRxVar( Args[2], -1, DotFont, Obj->OL_Data.O_TextPath->T_Font->FontName );
        Y = ExtUnits( U_PICA, Obj->OL_Data.O_TextPath->T_YSize );
        sprintf( Res2, "%d", (int)(0.5 + 12.*Y) );
        SetRxVar( Args[2], -1, DotPointSize, Res2 );
    }
}


static void RfSetAttrs( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        X, Y;
    ProjFont
        TFont;
    char
        *VarName;

    Obj = ObjFromID( Args[1], 1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

    VarName = GetRxVar( Args[2], -1, DotFillType, 0 );
    if( VarName )       Obj->OL_Header.OH_FStyle = atoi( VarName );

    VarName = GetRxVar( Args[2], -1, DotEdgeType, 0 );
    if( VarName )       Obj->OL_Header.OH_EStyle = atoi( VarName );

    VarName = GetRxVar( Args[2], -1, DotFillVal, 0 );
    if( VarName )       Obj->OL_Header.OH_FColor = atoi( VarName );

    VarName = GetRxVar( Args[2], -1, DotEdgeVal, 0 );
    if( VarName )       Obj->OL_Header.OH_EColor = atoi( VarName );

    VarName = GetRxVar( Args[2], -1, DotEdgeWidth, 0 );
    if( VarName )       Obj->OL_Header.OH_Weight = atof(VarName);

    VarName = GetRxVar( Args[2], -1, DotLineJoin, 0 );
    if( VarName )       Obj->OL_Header.OH_EJoin = atoi( VarName );

    switch( Obj->OL_Header.OH_Kind ) {
    case O_TEXT :
        VarName = GetRxVar( Args[2], -1, DotPointSize, 0 );
        if( VarName ) {
            Y = IntUnits( U_PICA, (float)(atoi(VarName)/12.0) );
            X = Y / 2;
            Obj->OL_Data.O_Text->T_XSize = X;
            Obj->OL_Data.O_Text->T_YSize = Y;
        }
        VarName = GetRxVar( Args[2], -1, DotFont, 0 );
        if( VarName ) {
            TFont = GetFontByName( VarName );
            if( !TFont ) {
                Res1 = RE_NO_FONT;
                break;
            }
            Obj->OL_Data.O_Text->T_Font = TFont;
            fnt_bounds(         Obj->OL_Data.O_Text->T_XPos,
                                Obj->OL_Data.O_Text->T_YPos,
                                Obj->OL_Data.O_Text->T_Rot,
                                Obj->OL_Data.O_Text->T_XSize,
                                Obj->OL_Data.O_Text->T_YSize,
                                Obj->OL_Data.O_Text->T_String,
                                Obj->OL_Data.O_Text->T_Font->FontData,
                                Obj->OL_Data.O_Text->T_Bounds );
        }
        break;

    case O_TEXTPATH :
        VarName = GetRxVar( Args[2], -1, DotPointSize, 0 );
        if( VarName ) {
            Y = IntUnits( U_PICA, (float)(atoi(VarName)/12.0) );
            X = Y / 2;
            Obj->OL_Data.O_TextPath->T_XSize = X;
            Obj->OL_Data.O_TextPath->T_YSize = Y;
        }
        VarName = GetRxVar( Args[2], -1, DotFont, 0 );
        if( VarName ) {
            TFont = GetFontByName( Args[2] );
            if( !TFont ) {
                Res1 = RE_NO_FONT;
                break;
            }
            Obj->OL_Data.O_TextPath->T_Font = TFont;
        }
        break;
    }

    ObjExtent( Obj,             &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static void RfGetCurrAttrs( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", ObjectModes.OH_FStyle );
    SetRxVar( Args[1], -1, DotFillType, Res2 );

    sprintf( Res2, "%d", ObjectModes.OH_EStyle );
    SetRxVar( Args[1], -1, DotEdgeType, Res2 );

    sprintf( Res2, "%d", ObjectModes.OH_FColor );
    SetRxVar( Args[1], -1, DotFillVal, Res2 );

    sprintf( Res2, "%d", ObjectModes.OH_EColor );
    SetRxVar( Args[1], -1, DotEdgeVal, Res2 );

    sprintf( Res2, "%g", ObjectModes.OH_Weight );
    SetRxVar( Args[1], -1, DotEdgeWidth, Res2 );

    sprintf( Res2, "%d", ObjectModes.OH_EJoin );
    SetRxVar( Args[1], -1, DotLineJoin, Res2 );

    SetRxVar( Args[1], -1, DotFont, CurrFont->FontName );

    sprintf( Res2, "%d", TextPointSize );
    SetRxVar( Args[1], -1, DotPointSize, Res2 );
}


static void RfSetCurrAttrs( int NumArgs, char **Args )
{
    char
        *VarName;
    ProjFont
        TFont;

    VarName = GetRxVar( Args[1], -1, DotFillType, 0 );
    if( VarName )       ObjectModes.OH_FStyle = atoi( VarName );

    VarName = GetRxVar( Args[1], -1, DotEdgeType, 0 );
    if( VarName )       ObjectModes.OH_EStyle = atoi( VarName );

    VarName = GetRxVar( Args[1], -1, DotFillVal, 0 );
    if( VarName )       ObjectModes.OH_FColor = atoi( VarName );

    VarName = GetRxVar( Args[1], -1, DotEdgeVal, 0 );
    if( VarName )       ObjectModes.OH_EColor = atoi( VarName );

    VarName = GetRxVar( Args[1], -1, DotEdgeWidth, 0 );
    if( VarName )       ObjectModes.OH_Weight = atof(VarName);

    VarName = GetRxVar( Args[1], -1, DotLineJoin, 0 );
    if( VarName )       ObjectModes.OH_EJoin = atoi( VarName );

    VarName = GetRxVar( Args[1], -1, DotFont, 0 );
    if( VarName ) {
        TFont = GetFontByName( VarName );
        if( !TFont ) {
            Res1 = RE_NO_FONT;
            return;
        }
        CurrFont = TFont;
    }

    VarName = GetRxVar( Args[1], -1, DotPointSize, 0 );
    if( VarName )       TextPointSize = atoi( VarName );
    UpdateStatus();
}


static void RfGetPoints( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    float
        *Points;
    int
        NumPoints,
        n;

    Obj = ObjFromID( Args[1], 1 );

    switch( Obj->OL_Header.OH_Kind ) {
    case O_TEXTPATH :
        NumPoints = Obj->OL_Data.O_TextPath->T_NumPath;
        Points = Obj->OL_Data.O_TextPath->T_Path;
        break;

    case O_MASK :
        NumPoints = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Mask->Path;
        break;

    case O_O_BEZ : case O_C_BEZ :
        NumPoints = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Points;
        break;

    default :
        Res1 = RE_NOT_POLY;
        break;
    }

    for( n = 0; n < NumPoints; n++ ) {
        if( GET_IND( Points, n ) ) {
            SetRxVar( Args[2], n, DotX, "INDICATOR" );
            sprintf( Res2, "%d", GET_FLG( Points, n ) );
            SetRxVar( Args[2], n, DotY, Res2 );
        }
        else {
            sprintf( Res2, "%g", Points[2*n] );
            SetRxVar( Args[2], n, DotX, Res2 );
            sprintf( Res2, "%g", Points[2*n+1] );
            SetRxVar( Args[2], n, DotY, Res2 );
        }
    }
    sprintf( Res2, "%d", NumPoints );
}


static void RfGetText( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    if( Obj->OL_Header.OH_Kind != O_TEXT ) { Res1 = RE_NOT_TEXT; return; }
    strcpy( Res2, Obj->OL_Data.O_Text->T_String );
}


static void RfGetFont( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    if( Obj->OL_Header.OH_Kind != O_TEXT ) { Res1 = RE_NOT_TEXT; return; }
    strcpy( Res2, Obj->OL_Data.O_Text->T_Font->FontName );
}


static void RfGroupObj( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    if( Obj->OL_Header.OH_Kind == O_GROUP ) {
        sprintf( Res2, "%d", Obj->OL_Data.O_Objs );
    }
    else if( Obj->OL_Header.OH_Kind == O_EXTERNAL ) {
        sprintf( Res2, "%d", Obj->OL_Data.O_Extern->Object );
    }
    else if( Obj->OL_Header.OH_Kind == O_MASK ) {
        sprintf( Res2, "%d", Obj->OL_Data.O_Mask->Contents );
    }
    else {
        Res1 = RE_NOT_GROUP;
    }
}


static void RfFirstObj( int NumArgs, char **Args )
{
    int
        n;

    n = FindLayerIndex( Args[1] );
    if( n < 0 ) { Res1 = RE_NO_LAYER;   return; }
    sprintf( Res2, "%d", Proj->LayerList[n] );
}


static void RfNextObj( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
#ifdef DEMO_COPY
    if( Obj->OL_Prev )  strcpy( Res2, "0" );
    else
#endif
    sprintf( Res2, "%d", Obj->OL_Next );
}


static void RfObjExtent( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    char
        *VarName;

    Obj = ObjFromID( Args[1], 1 );
    VarName = Args[2];
    sprintf( Res2, "%g", Obj->OL_XMin );
    SetRxVar( VarName, -1, DotX1, Res2 );
    sprintf( Res2, "%g", Obj->OL_YMin );
    SetRxVar( VarName, -1, DotY1, Res2 );
    sprintf( Res2, "%g", Obj->OL_XMax );
    SetRxVar( VarName, -1, DotX2, Res2 );
    sprintf( Res2, "%g", Obj->OL_YMax   );
    SetRxVar( VarName, -1, DotY2, Res2 );
}


static void RfLineJoin( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    sprintf( Res2, "%d", Obj->OL_Header.OH_EJoin );
}


static void RfPoly( int NumArgs, char **Args, int Closed )
{
    int
        i, n;
    char
        *VarName, *XVal, *YVal;
    ObjectList
        Obj;
    float
        *Points1;

    n = atoi(Args[1]);
    VarName = Args[2];
    Points1 = nalloc( 2*n*sizeof(float) );
    Obj = nalloc( sizeof(struct _ol) );

    for( i = 0; i < n; i++ ) {
        XVal = GetRxVar( VarName, i, DotX, 1 );
        YVal = GetRxVar( VarName, i, DotY, 1 );
        if( stricmp( XVal, "INDICATOR" ) == 0 ) {
            SET_IND( Points1, i );
            SET_FLG( Points1, i, atoi(YVal) );
        }
        else {
            Points1[2*i] = atof(XVal);
            Points1[2*i+1] = atof(YVal);
        }
    }

    Obj->OL_Header = ObjectModes;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;

    if( Closed ) {
        Obj->OL_Header.OH_Kind = O_C_BEZ;
    }
    else {
        Obj->OL_Header.OH_Kind = O_O_BEZ;
    }

    Obj->OL_Header.OH_Size = n;
    Obj->OL_Data.O_Points = Points1;

    /* Add it to the undo list */
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    /* Add it to the object list */
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    /* Display it */
    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfText( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    if( !CurrFont )     { Res1 = RE_NO_FONT; return; }
    Obj = nalloc( sizeof(struct _ol) );

    Obj->OL_Data.O_Text = nalloc( sizeof(ObjText) );
    Obj->OL_Data.O_Text->T_String = nalloc( strlen(Args[1]) + 1 );
    Obj->OL_Data.O_Text->T_Font = CurrFont;
    Obj->OL_Data.O_Text->T_XPos = atof(Args[2]);
    Obj->OL_Data.O_Text->T_YPos = atof(Args[3]);
    Obj->OL_Data.O_Text->T_XSize = atof(Args[4]);
    Obj->OL_Data.O_Text->T_YSize = atof(Args[5]);
    Obj->OL_Data.O_Text->T_Rot = atof(Args[6]);
    strcpy( Obj->OL_Data.O_Text->T_String, Args[1] );

    fnt_bounds(         Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds   );
    Obj->OL_Header = ObjectModes;
    Obj->OL_Header.OH_Kind = O_TEXT;
    Obj->OL_Header.OH_Size = strlen(Args[1]) + 1;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;

    /* Add it to the undo list */
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    /* Add it to the object list */
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    /* Display it */
    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfTextPath( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    int
        i, n;
    float
        *Points1;
    char
        *VarName, *XVal, *YVal;

    if( !CurrFont )     { Res1 = RE_NO_FONT; return; }

    Obj = nalloc( sizeof(struct _ol) );
    Obj->OL_Data.O_TextPath = nalloc( sizeof(ObjTextPath) );
    n = atoi( Args[4] );
    Points1 = nalloc(2*n*sizeof(float));

    Obj->OL_Data.O_TextPath->T_Font = CurrFont;
    Obj->OL_Data.O_TextPath->T_XSize = atof(Args[2]);
    Obj->OL_Data.O_TextPath->T_YSize = atof(Args[3]);
    Obj->OL_Data.O_TextPath->T_Path = Points1;
    Obj->OL_Data.O_TextPath->T_NumPath = n;
    Obj->OL_Data.O_TextPath->T_String = nalloc( strlen(Args[1]) + 1 );
    strcpy( Obj->OL_Data.O_TextPath->T_String, Args[1] );

    VarName = Args[5];
    for( i = 0; i < n; i++ ) {
        XVal = GetRxVar( VarName, i, DotX, 1 );
        YVal = GetRxVar( VarName, i, DotY, 1 );
        if( stricmp( XVal, "INDICATOR" ) == 0 ) {
            SET_IND( Points1, i );
            SET_FLG( Points1, i, atoi(YVal) );
        }
        else {
            Points1[2*i] = atof(XVal);
            Points1[2*i+1] = atof(YVal);
        }
    }

    Obj->OL_Header = ObjectModes;
    Obj->OL_Header.OH_Kind = O_TEXTPATH;
    Obj->OL_Header.OH_Size = strlen(Args[1]) + 1;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;

    /* Add it to the undo list */
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    /* Add it to the object list */
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    /* Display it */
    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfMask( int NumArgs, char **Args )
{
    SelectList
        Sel, First;

    /* New for 2.2 */
    First = SelFromArgs( Args );
    sprintf( Res2, "%d", MakeMask( First, 1 ) );
    for( ; First; First = Sel ) {
        Sel = First->SL_Next;
        nfree( First );
    }
}


static void RfArc( int NumArgs, char **Args )
{
    int
        i, n;
    ObjectList
        Obj;
    static float
        TPoints[52];
    float
        *Points1;

    n = vp_arc(         atof(Args[1]), atof(Args[2]),
                        atof(Args[3]), atof(Args[4]),
                        atof(Args[5]), atof(Args[6]),
                        TPoints, 1 );

    Points1 = nalloc( n * 2 * sizeof(float) );
    Obj = nalloc( sizeof(struct _ol) );

    for( i = 0; i < n; i++ ) {
        Points1[2*i] = TPoints[2*i];
        Points1[2*i+1] = TPoints[2*i+1];
    }
    Obj->OL_Header = ObjectModes;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;

    Obj->OL_Header.OH_Kind = O_C_BEZ;
    Obj->OL_Header.OH_Size = n;
    Obj->OL_Data.O_Points = Points1;

    /* Add it to the undo list */
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    /* Add it to the object list */
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    /* Display it */
    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfRexx( int NumArgs, char **Args )
{
    ObjExtern
        *Ext;
    ObjectList
        Obj;
    int
        i, n;

    Obj = ObjFromID( Args[1], 0 );
    if( Obj->OL_Header.OH_Kind == O_EXTERNAL ) {
        Res1 = RE_BAD_OBJ;
        return;
    }

    Obj = nalloc( sizeof(struct _ol) );
    Ext = nalloc( sizeof(ObjExtern) );
    Ext->Object = ObjFromID( Args[1] , 0 );
    UnSelectOne( Ext->Object );

    n = Ext->Object->OL_Header.OH_Layer;

    /* Remove the object from the object list */
    DeleteElem( (void *)Ext->Object,    (void *)&Proj->LayerList[n],
                                        (void *)&Proj->LastList[n] );
    AddUndoAction( U_UNDELETE, (void *)Ext->Object, (void *)0 );

    Ext->Object = CopyObject( Ext->Object, 0.0f, 0.0f );

    Ext->Object->OL_Prev = Ext->Object->OL_Next = 0;
    Ext->Object->OL_Header.OH_Layer = Proj->CurrLayer;
    Ext->CallBack = nalloc(strlen(Args[2]) + 1);
    strcpy( Ext->CallBack, Args[2] );

    Ext->Flags = 0;
    for( i = 3; i <= NumArgs; i++ ) {
        if( stricmp( Args[i],   "CLONE" ) == 0 )
            Ext->Flags |= EXT_CLONE;
        else if( stricmp( Args[i],      "MOVE" ) == 0 )
            Ext->Flags |= EXT_MOVE;
        else if( stricmp( Args[i],      "ROTATE" ) == 0 )
            Ext->Flags |= EXT_ROTATE;
        else if( stricmp( Args[i],      "SIZE" ) == 0 )
            Ext->Flags |= EXT_SIZE;
        else if( stricmp( Args[i],      "CHANGE" ) == 0 )
            Ext->Flags |= EXT_CHANGE;
        else if( stricmp( Args[i],      "DELETE" ) == 0 )
            Ext->Flags |= EXT_DELETE;
        else if( stricmp( Args[i],      "CUT" ) == 0 )
            Ext->Flags |= EXT_CUT;
        else if( stricmp( Args[i],      "COPY" ) == 0 )
            Ext->Flags |= EXT_COPY;
        else if( stricmp( Args[i],      "UNGROUP" ) == 0 )
            Ext->Flags |= EXT_UNGROUP;
        else if( stricmp( Args[i],      "SKEW" ) == 0 )
            Ext->Flags |= EXT_SKEW;
        else if( stricmp( Args[i],      "MIRROR" ) == 0 )
            Ext->Flags |= EXT_MIRROR;
        else if( stricmp( Args[i],      "OTHER" ) == 0 )
            Ext->Flags |= EXT_OTHER;
    }

    Obj->OL_Header = ObjectModes;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;
    Obj->OL_Header.OH_Kind = O_EXTERNAL;
    Obj->OL_Data.O_Extern = Ext;

    /* Add it to the undo list */
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    /* Add it to the object list */
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    /* Display it */
    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfNewProj( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", MakeNewProj( "", "", 0 ) );
}


static void RfOpen( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", MakeNewProj( Args[1], "", 0 ) );
}


static void RfClose( int NumArgs, char **Args )
{
    Proj = ProjFromID( Args[1] );
    Done = CloseProj();
}


#ifndef DEMO_COPY
static void RfSaveAs( int NumArgs, char **Args )
{
    SetWindowTitles( Proj->MD.MyWindow, Args[1], Copyright );
    *Proj->DirName = 0;
    strcpy( Proj->FileName, Args[1] );
    (void)strcpy( OutputName, Proj->DirName );
    if( *OutputName && (OutputName[strlen(OutputName) - 1] != ':') ) {
        (void)strcat( OutputName, "/" );
    }
    (void)strcat( OutputName, Proj->FileName );
    SaveFile( FM_SAVE );
}


static void RfSave( int NumArgs, char **Args )
{
    (void)strcpy( OutputName, Proj->DirName );
    if( *OutputName && (OutputName[strlen(OutputName) - 1] != ':') ) {
        (void)strcat( OutputName, "/" );
    }
    (void)strcat( OutputName, Proj->FileName );
    SaveFile( FM_SAVE );
}

static void RfImport( int NumArgs, char **Args )
{
    int
        i, n;

    /* New for 2.2 */
    *Res2 = 0;
    n = 0;
    for( i = 1; i <= NumArgs; i++ ) {
        n += strlen(Args[i]) + 1;
        if( n > 255 ) {
            Res1 = RE_BAD_ARG;
            return;
        }
        strcat( Res2, Args[i] );
        Res2[n-1] = ' ';
        Res2[n] = 0;
    }

    /* Delete trailing space */
    Res2[n-1] = 0;

    /* Do it */
    DoImport( Res2 );
}

static void RfPlot( int NumArgs, char **Args, int Full )
{
    int
        i, n;

    StartSnooze();
    *Res2 = 0;
    n = 0;
    for( i = 1; i <= NumArgs; i++ ) {
        n += strlen(Args[i]) + 1;
        if( n > 255 ) {
            Res1 = RE_BAD_ARG;
            return;
        }
        strcat( Res2, Args[i] );
        Res2[n-1] = ' ';
        Res2[n] = 0;
    }

    /* Delete trailing space */
    Res2[n-1] = 0;

    if( Full ) {
        DoPlot( Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX, Res2 );
    }
    else {
        DoPlot( Proj->PaperMinX, Proj->PaperMinY,
                        Proj->PaperMaxX, Proj->PaperMaxY, Res2 );
    }

    EndSnooze();
}
#endif


static void RfCvtPaths( int NumArgs, char **Args )
{
    ObjectList
        Obj;

    Obj = ObjFromID( Args[1], 1 );
    if( !Obj )  return;

    UnSelectOne( Obj );
    CvtToPaths( Obj );
    (void)sprintf( Res2, "%d", (int)Proj->LastList[Proj->CurrLayer] );
}


static void RfCurrProj( int NumArgs, char **Args )
{
    Proj = ProjFromID( Args[1] );
}


static void RfGetCurrProj( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", Proj );
}


static void RfFirstProj( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", ProjList );
}


static void RfNextProj( int NumArgs, char **Args )
{
    Project
        *TProj;

    TProj = ProjFromID( Args[1] );
    sprintf( Res2, "%d", TProj->NextProject );
}


static void RfProjName( int NumArgs, char **Args )
{
    Project
        *TProj;
    int
        n;

    TProj = ProjFromID( Args[1] );
    strcpy( Res2, TProj->DirName );
    n = strlen(Res2);
    if( (Res2[n-1] != ':') && (Res2[n-1] != '/') ) {
        strcat( Res2, "/" );
    }
    strcat( Res2, TProj->FileName );
}


static void RfMoveProj( int NumArgs, char **Args )
{
    Project
        *TProj;
    int
        Left, Top,
        Width, Height;

    TProj = ProjFromID( Args[1] );
    Left = atoi( Args[2] );
    Top = atoi( Args[3] );
    Width = TProj->MD.MyWindow->Width;
    Height = TProj->MD.MyWindow->Height;
    ChangeWindowBox( TProj->MD.MyWindow, Left, Top, Width, Height );
}


static void RfSizeProj( int NumArgs, char **Args )
{
    Project
        *TProj;
    int
        Left, Top,
        Width, Height;

    TProj = ProjFromID( Args[1] );
    Left = TProj->MD.MyWindow->LeftEdge;
    Top = TProj->MD.MyWindow->TopEdge;
    Width = atoi( Args[2] );
    Height = atoi( Args[3] );
    ChangeWindowBox( TProj->MD.MyWindow, Left, Top, Width, Height );
}


static void RfFrontProj( int NumArgs, char **Args )
{
    Project
        *TProj;

    TProj = ProjFromID( Args[1] );
    WindowToFront( TProj->MD.MyWindow );
}


static void RfBackProj( int NumArgs, char **Args )
{
    Project
        *TProj;

    TProj = ProjFromID( Args[1] );
    WindowToBack( TProj->MD.MyWindow );
}


static void RfCurrLayer( int NumArgs, char **Args )
{
    int
        n;

    if( NumArgs > 0 ) {
        n = FindLayerIndex( Args[1] );
        if( n < 0 )     { Res1 = RE_NO_LAYER;   return; }
        Proj->CurrLayer = n;
        Proj->LayerFlags[n] |= (LF_DISPLAYED|LF_ACTIVE);
    }
    (void)strcpy( Res2, Proj->LayerNames[Proj->CurrLayer] );
}


static void RfNewLayer( int NumArgs, char **Args )
{
    AddLayer( Args[1] );
    /* PushUndo(); */
}


static void RfDelLayer( int NumArgs, char **Args )
{
    DelLayer( Args[1], 1 );
    /* PushUndo(); */
    UnSelect( 1 );
}


static void RfShowLayer( int NumArgs, char **Args )
{
    int
        n;

    n = FindLayerIndex( Args[1] );
    if( n < 0 )         { Res1 = RE_NO_LAYER; return; }
    sprintf( Res2, "%d", (Proj->LayerFlags[n] & LF_DISPLAYED) ? 1 : 0 );
    if( atoi(Args[2]) ) Proj->LayerFlags[n] |= LF_DISPLAYED;
    else                Proj->LayerFlags[n] &= ~(LF_DISPLAYED|LF_ACTIVE);
    UnSelect( 1 );
    /* DisplayAll(); */
}


static void RfEditLayer( int NumArgs, char **Args )
{
    int
        n;

    n = FindLayerIndex( Args[1] );
    if( n < 0 )         { Res1 = RE_NO_LAYER; return; }
    sprintf( Res2, "%d", (Proj->LayerFlags[n] & LF_ACTIVE) ? 1 : 0 );
    if( atoi(Args[2]) ) Proj->LayerFlags[n] |= (LF_ACTIVE|LF_DISPLAYED);
    else                Proj->LayerFlags[n] &= ~LF_ACTIVE;
    UnSelect( 1 );
}


static void RfGetLayers( int NumArgs, char **Args )
{
    int
        i;

    for( i = 0; i < Proj->NumLayers; i++ ) {
        SetRxVar( Args[1], i, "", Proj->LayerNames[i] );
    }
    sprintf( Res2, "%d", Proj->NumLayers );
}

static void RfLayerStatus( int NumArgs, char **Args )
{
    int
        n;

    n = FindLayerIndex( Args[1] );
    if( n < 0 )         { Res1 = RE_NO_LAYER; return; }
    if( Proj->LayerFlags[n] & LF_DISPLAYED ) {
        if( Proj->LayerFlags[n] & LF_ACTIVE ) {
            (void)strcpy( Res2, "EDIT" );
        }
        else {
            (void)strcpy( Res2, "LOCK" );
        }
    }
    else {
        (void)strcpy( Res2, "HIDE" );
    }
}


static void RfLayerFront( int NumArgs, char **Args )
{
    LayerToTop( Args[1] );
}


static void RfLayerBack( int NumArgs, char **Args )
{
    LayerToBot( Args[1] );
}


static void RfLayerFore( int NumArgs, char **Args )
{
    /* TBD */
}


static void RfLayerBackward( int NumArgs, char **Args )
{
    /* TBD */
}



#ifndef DEMO_COPY
static void RfCutObjs( int NumArgs, char **Args )
{
    SelectList
        First, Sel;

    First = SelFromArgs( Args );
    DoCut( First, 0 );
    for( ; First; First = Sel ) {
        Sel = First->SL_Next;
        nfree( First );
    }
}

static void RfCopyObjs( int NumArgs, char **Args )
{
    SelectList
        First, Sel;

    First = SelFromArgs( Args );
    DoCopy( First, 0 );
    for( ; First; First = Sel ) {
        Sel = First->SL_Next;
        nfree( First );
    }
}
#endif


static void RfGetData( int NumArgs, char **Args )
{
    UserEcho = atoi( Args[1] );
    UserMin = atoi( Args[2] );
    UserMax = atoi( Args[3] );
    if( UserMacro )     nfree( UserMacro );
    if( CancelMacro )   nfree( CancelMacro );
    if( UserData )      nfree( UserData );
    NumUserData = 0;
    UserMacro = nalloc( strlen( Args[4] ) + 1 );
    strcpy( UserMacro, Args[4] );
    CancelMacro = nalloc( strlen( Args[5] ) + 1 );
    strcpy( CancelMacro, Args[5] );
    PushGadget();
    CurrGadget = OM_USERDATA;
}


static void RfGetInput( int NumArgs, char **Args )
{
    int
        i;

    if( !NumUserData )  { Res1 = RE_NO_DATA; return; }
    for( i = 0; i < NumUserData; i++ ) {
        if( GET_IND( UserData, i ) ) {
            SetRxVar( Args[1], i, DotX, "INDICATOR" );
            sprintf( Res2, "%d", GET_FLG( UserData, i ) );
            SetRxVar( Args[1], i, DotY, Res2 );
        }
        else {
            sprintf( Res2, "%g", UserData[2*i] );
            SetRxVar( Args[1], i, DotX, Res2 );
            sprintf( Res2, "%g", UserData[2*i+1] );
            SetRxVar( Args[1], i, DotY, Res2 );
        }
    }
    sprintf( Res2, "%d", NumUserData );
    nfree( UserData );
    UserData = 0;       NumUserData = 0;
}


static void RfSetGrid( int NumArgs, char **Args )
{
    float
        TFloat;

    TFloat = atof( Args[1] );
    if( TFloat < (1.0/1024.0) ) TFloat = (1.0/1024.0);
    Proj->GridSize = TFloat;
    if( Proj->GridDisp ) {
        DisplayAll();
        UnSelect( 0 );
    }
}


static void RfGetGrid( int NumArgs, char **Args )
{
    sprintf( Res2, "%g", Proj->GridSize );
}


static void RfGridSnap( int NumArgs, char **Args )
{
    Proj->GridOn = !!atoi( Args[1] );
}


static void RfGridDisp( int NumArgs, char **Args )
{
    Proj->GridDisp = !!atoi( Args[1] );
    if( Proj->GridDisp ) {
        DisplayGrid();
    }
    else {
        DisplayAll();
        UnSelect( 0 );
    }
}


static void RfSetScreen( int NumArgs, char **Args )
{
    PrefStruct
        Prefs;
    char
        *VarName;

    GetPrefStruct( &Prefs );
    VarName = GetRxVar( Args[1], -1, DotDepth, 0 );
    if( VarName )       Prefs.Depth = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotDither, 0 );
    if( VarName )       Prefs.Dither = stricmp( VarName, TRUESTR ) == 0;
    VarName = GetRxVar( Args[1], -1, DotMono, 0 );
    if( VarName )       Prefs.Mono = stricmp( VarName, TRUESTR ) == 0;
    VarName = GetRxVar( Args[1], -1, DotUseWB, 0 );
    if( VarName )       Prefs.UseWB = stricmp( VarName, TRUESTR ) == 0;
    VarName = GetRxVar( Args[1], -1, DotUndoDepth, 0 );
    if( VarName )       Prefs.UndoDepth = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotFreehandTol, 0 );
    if( VarName )       Prefs.FreehandTol = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotSelectNew, 0 );
    if( VarName )       Prefs.SelectNew = stricmp( VarName, TRUESTR ) == 0;
    VarName = GetRxVar( Args[1], -1, DotRulers, 0 );
    if( VarName ) {
        if( stricmp( VarName, TRUESTR ) == 0 )  RulersOn(1);
        else                                    RulersOff(1);
    }
    VarName = GetRxVar( Args[1], -1, DotFastEdit, 0 );
    if( VarName ) {
        FastEdit = stricmp( VarName, TRUESTR ) == 0;
    }
    VarName = GetRxVar( Args[1], -1, DotToolsStay, 0 );
    if( VarName ) {
        StickyTools = stricmp( VarName, TRUESTR ) == 0;
    }
    VarName = GetRxVar( Args[1], -1, DotMagStr, 0 );
    if( VarName )       Prefs.MagnetStr = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotPreview, 0 );
    if( VarName )       Prefs.WYSIWYG = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotScaleLines, 0 );
    if( VarName )       Prefs.ScaleLines = stricmp( VarName, TRUESTR ) == 0;
    VarName = GetRxVar( Args[1], -1, DotSplineAcc, 0 );
    if( VarName )       Prefs.CurveFlat = atoi( VarName );
    VarName = GetRxVar( Args[1], -1, DotSplineSteps, 0 );
    if( VarName )       Prefs.NumLines = atoi( VarName );
    if( ChangePrefStruct( &Prefs ) ) {
        NeedReset = 1;
    }
}


static void RfGetScreen( int NumArgs, char **Args )
{
    PrefStruct
        Prefs;

    GetPrefStruct( &Prefs );
    SetRxVar( Args[1], -1, DotRulers, TF[Proj->ShowRulers] );
    SetRxVar( Args[1], -1, DotFastEdit, TF[FastEdit] );
    SetRxVar( Args[1], -1, DotToolsStay, TF[StickyTools] );
    sprintf( Res2, "%d", Prefs.Depth );
    SetRxVar( Args[1], -1, DotDepth, Res2 );
    SetRxVar( Args[1], -1, DotDither, TF[Prefs.Dither] );
    SetRxVar( Args[1], -1, DotMono, TF[Prefs.Mono] );
    SetRxVar( Args[1], -1, DotUseWB, TF[Prefs.UseWB] );
    sprintf( Res2, "%d", Prefs.UndoDepth );
    SetRxVar( Args[1], -1, DotUndoDepth, Res2 );
    sprintf( Res2, "%d", Prefs.FreehandTol );
    SetRxVar( Args[1], -1, DotFreehandTol, Res2 );
    SetRxVar( Args[1], -1, DotSelectNew, TF[Prefs.SelectNew] );
    sprintf( Res2, "%d", Prefs.MagnetStr );
    SetRxVar( Args[1], -1, DotMagStr, Res2 );
    sprintf( Res2, "%d", Prefs.WYSIWYG );
    SetRxVar( Args[1], -1, DotPreview, Res2 );
    SetRxVar( Args[1], -1, DotScaleLines, TF[Prefs.ScaleLines] );
    sprintf( Res2, "%d", Prefs.CurveFlat );
    SetRxVar( Args[1], -1, DotSplineAcc, Res2 );
    sprintf( Res2, "%d", Prefs.NumLines );
    SetRxVar( Args[1], -1, DotSplineSteps, Res2 );
}


static void RfSetRGB( int NumArgs, char **Args )
{
    SetRGB4( &MyIntScr->ViewPort, atoi(Args[1]),
                        atoi(GetRxVar(Args[2],-1,DotR,1)),
                        atoi(GetRxVar(Args[2],-1,DotG,1)),
                        atoi(GetRxVar(Args[2],-1,DotB,1)) );
}


static void RfGetRGB( int NumArgs, char **Args )
{
    int
        n;

    n = GetRGB4( MyIntScr->ViewPort.ColorMap, atoi(Args[1]) );
    sprintf( Res2, "%d", (n>>8) & 0xF );
    SetRxVar( Args[2], -1, DotR, Res2 );
    sprintf( Res2, "%d", (n>>4) & 0xF );
    SetRxVar( Args[2], -1, DotG, Res2 );
    sprintf( Res2, "%d", n & 0xF );
    SetRxVar( Args[2], -1, DotB, Res2 );
    *Res2 = 0;
}


static void RfSetPage( int NumArgs, char **Args )
{
    float
        X, Y;
    char
        *x1, *y1,
        *x2, *y2;

    x1 = GetRxVar( Args[1], -1, DotX1, 1 );
    y1 = GetRxVar( Args[1], -1, DotY1, 1 );
    x2 = GetRxVar( Args[1], -1, DotX2, 1 );
    y2 = GetRxVar( Args[1], -1, DotY2, 1 );

    Proj->PlotMinX = Proj->PaperMinX = Proj->P_XMIN = atof(x1);
    Proj->PlotMinY = Proj->PaperMinY = Proj->P_YMIN = atof(y1);
    Proj->PlotMaxX = Proj->PaperMaxX = Proj->P_XMAX = atof(x2);
    Proj->PlotMaxY = Proj->PaperMaxY = Proj->P_YMAX = atof(y2);

    X = Proj->PaperMaxX - Proj->PaperMinX;
    Y = Proj->PaperMaxY - Proj->PaperMinY;
    if( X < 0 ) X = -X;
    if( Y < 0 ) Y = -Y;
    Proj->PageType = PT_CUSTOM;
    if( X < Y ) {
        Proj->PageType |= PT_PORTRAIT;
    }

    SaveEcho();
    vp_destroy( Proj->Paper );
    Proj->Paper = MakeVP(       Proj,
                                Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY );
    ModifyProp( &Proj->MD.HorizGadget, Proj->MD.MyWindow, 0L,
                        Proj->MD.HorizInfo.Flags,
                        0x0000, 0x0000, 0xFFFF, 0xFFFF );
    ModifyProp( &Proj->MD.VertGadget, Proj->MD.MyWindow, 0L,
                        Proj->MD.VertInfo.Flags,
                        0x0000, 0x0000, 0xFFFF, 0xFFFF );
    DisplayAll();
    UnSelect( 0 );
    RestoreEcho();
}


static void RfGetPage( int NumArgs, char **Args )
{
    sprintf( Res2, "%g", Proj->P_XMIN );
    SetRxVar( Args[1], -1, DotX1, Res2 );
    sprintf( Res2, "%g", Proj->P_YMIN );
    SetRxVar( Args[1], -1, DotY1, Res2 );
    sprintf( Res2, "%g", Proj->P_XMAX );
    SetRxVar( Args[1], -1, DotX2, Res2 );
    sprintf( Res2, "%g", Proj->P_YMAX );
    SetRxVar( Args[1], -1, DotY2, Res2 );
    *Res2 = 0;
}


static void RfSetCurve( int NumArgs, char **Args )
{
    Closeness = atoi( Args[1] );
    if( Closeness < 1 ) Closeness = 1;
}


static void RfGetCurve( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", Closeness );
}


static void RfSetMag( int NumArgs, char **Args )
{
    Gravity = atoi( Args[1] );
    if( Gravity < 1 )   Gravity = 1;
}


static void RfGetMag( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", Gravity );
}


static void RfSetCoords( int NumArgs, char **Args )
{
    int
        n;

    n = atoi(Args[1]);
    if( CoordWindow && !n )             CloseCoords();
    else if( !CoordWindow & n ) OpenCoords();
}


static void RfMoveCoords( int NumArgs, char **Args )
{
    int
        Left, Top,
        Width, Height;

    if( !CoordWindow )  return;
    Left = atoi( Args[1] );
    Top = atoi( Args[2] );
    Width = CoordWindow->Width;
    Height = CoordWindow->Height;
    ChangeWindowBox( CoordWindow, Left, Top, Width, Height );
}


static void RfMagnetize( int NumArgs, char **Args )
{
    SelectList
        First, Sel;

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 0 );

    /* Free old magnet list */
    for( Sel = Proj->Magnets; Sel; Sel = First ) {
        First = Sel->SL_Next;
        nfree( Sel );
    }

    /* Make new magnet list */
    Proj->Magnets = First = SelFromArgs( Args );
    for( ; First && First->SL_Next; First = First->SL_Next ) {
        /* NOTHING */
    }
    Proj->LastMagnet = First;

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );
}


static void RfGetMagnets( int NumArgs, char **Args )
{
    int
        n;
    SelectList
        Sel;

    for( n = 0, Sel = Proj->Magnets; Sel; n++, Sel = Sel->SL_Next ) {
        sprintf( Res2, "%d", (long)Sel->SL_Object );
        SetRxVar( Args[1], n, "", Res2 );
    }
    sprintf( Res2, "%d", n );
}


static void RfToolbox( int NumArgs, char **Args )
{
    int
        n;

    n = atoi( Args[1] );
    if( !GadWindow != !n )      ToggleTools();
}


static void RfMoveTools( int NumArgs, char **Args )
{
    int
        Left, Top,
        Width, Height;

    if( !GadWindow )    return;
    Left = atoi( Args[1] );
    Top = atoi( Args[2] );
    Width = GadWindow->Width;
    Height = GadWindow->Height;
    ChangeWindowBox( GadWindow, Left, Top, Width, Height );
}


static void RfWorkbench( int NumArgs, char **Args )
{
    /* Does nothing anymore... */
}


static void RfStatus( int NumArgs, char **Args )
{
    int
        n;

    n = !!atoi(Args[1]);
    if( StatusWindow && !n )            CloseStatus();
    else if( !StatusWindow && n )       OpenStatus( 0 );
}



static void RfMoveStat( int NumArgs, char **Args )
{
    if( !StatusWindow ) return;
    MoveWindow( StatusWindow, atoi(Args[1]), atoi(Args[2]) );
}


static void RfSetView( int NumArgs, char **Args )
{
    char
        *X1Val, *Y1Val, *X2Val, *Y2Val;
    float
        X, Y, X2, Y2;

    X1Val = GetRxVar(Args[1],-1,DotX1,1);
    Y1Val = GetRxVar(Args[1],-1,DotY1,1);
    X2Val = GetRxVar(Args[1],-1,DotX2,1);
    Y2Val = GetRxVar(Args[1],-1,DotY2,1);
    X = atof(X1Val);  Y = atof(Y1Val);
    X2 = atof(X2Val); Y2 = atof(Y2Val);
    DoZoom( X, Y, X2, Y2 );
}


static void RfGetView( int NumArgs, char **Args )
{
    sprintf( Res2, "%g", Proj->PaperMinX );
    SetRxVar( Args[1], -1, DotX1, Res2 );
    sprintf( Res2, "%g", Proj->PaperMinY );
    SetRxVar( Args[1], -1, DotY1, Res2 );
    sprintf( Res2, "%g", Proj->PaperMaxX );
    SetRxVar( Args[1], -1, DotX2, Res2 );
    sprintf( Res2, "%g", Proj->PaperMaxY );
    SetRxVar( Args[1], -1, DotY2, Res2 );
    *Res2 = 0;
}


static void RfSetColor( int NumArgs, char **Args )
{
    int
        i, n,
        r, g, b,
        c, m, y, k;

    n = atoi( Args[1] );
    r = atoi( GetRxVar(Args[2],-1,DotR,1) );
    g = atoi( GetRxVar(Args[2],-1,DotG,1) );
    b = atoi( GetRxVar(Args[2],-1,DotB,1) );

    RGBtoCMYK( r, g, b, &c, &m, &y, &k );
    if( n >= Proj->NumColors ) {
        if( n >= Proj->MaxColors ) {
            Proj->ColorMap = nrealloc( Proj->ColorMap, 4*(n+1) );
            Proj->ColorNames=nrealloc(Proj->ColorNames, (n+1)*sizeof(char*) );
            Proj->Trapping=nrealloc(Proj->Trapping, (n+1)*4*sizeof(TRAP_TYPE));
            for( i = Proj->MaxColors; i <= n; i++ ) {
                Proj->ColorNames[i] = 0;
            }
            Proj->MaxColors = n + 1;
        }
        for( i = Proj->NumColors; i <= n; i++ ) {
            Proj->ColorNames[i] = 0;
        }
        Proj->NumColors = n + 1;
    }
    Proj->ColorMap[n][0] = c;
    Proj->ColorMap[n][1] = m;
    Proj->ColorMap[n][2] = y;
    Proj->ColorMap[n][3] = k;
    Proj->Trapping[4*n  ] = 0;
    Proj->Trapping[4*n+1] = 0;
    Proj->Trapping[4*n+2] = 0;
    Proj->Trapping[4*n+3] = 0;

    if( n < STATIC_RGB ) {
        if( DoDither ) {
            MakeColor( c, m, y, k,
                        Proj->MD.FillBits + Depth*DP_SIZE*n,
                        1, YMag - 1 );
        }
        Proj->LineColors[n] = FindOneColor( c, m, y, k );
    }
}


static void RfGetColor( int NumArgs, char **Args )
{
    int
        n, r, g, b;

    n = atoi( Args[1] );
    CMYKtoRGB(  Proj->ColorMap[n][0], Proj->ColorMap[n][1],
                        Proj->ColorMap[n][2], Proj->ColorMap[n][3],
                        &r, &g, &b );
    sprintf( Res2, "%d", r );
    SetRxVar( Args[2], -1, DotR, Res2 );
    sprintf( Res2, "%d", g );
    SetRxVar( Args[2], -1, DotG, Res2 );
    sprintf( Res2, "%d", b );
    SetRxVar( Args[2], -1, DotB, Res2 );
}


static void RfSetCMYK( int NumArgs, char **Args )
{
    int
        i, n,
        c, m, y, k;

    n = atoi( Args[1] );
    c = atoi( GetRxVar(Args[2],-1,DotC,1) );
    m = atoi( GetRxVar(Args[2],-1,DotM,1) );
    y = atoi( GetRxVar(Args[2],-1,DotY,1) );
    k = atoi( GetRxVar(Args[2],-1,DotK,1) );

    if( n >= Proj->NumColors ) {
        if( n >= Proj->MaxColors ) {
            Proj->ColorMap = nrealloc( Proj->ColorMap, 4*(n+1) );
            Proj->ColorNames=nrealloc(Proj->ColorNames, (n+1)*sizeof(char*) );
            Proj->Trapping=nrealloc(Proj->Trapping, (n+1)*4*sizeof(TRAP_TYPE));
            for( i = Proj->MaxColors; i <= n; i++ ) {
                Proj->ColorNames[i] = 0;
            }
            Proj->MaxColors = n + 1;
        }
        for( i = Proj->NumColors; i <= n; i++ ) {
            Proj->ColorNames[i] = 0;
        }
        Proj->NumColors = n + 1;
    }
    Proj->ColorMap[n][0] = c;
    Proj->ColorMap[n][1] = m;
    Proj->ColorMap[n][2] = y;
    Proj->ColorMap[n][3] = k;
    Proj->Trapping[4*n+0] = 0;
    Proj->Trapping[4*n+1] = 0;
    Proj->Trapping[4*n+2] = 0;
    Proj->Trapping[4*n+3] = 0;

    if( n < STATIC_RGB ) {
        if( DoDither ) {
            MakeColor( c, m, y, k,
                        Proj->MD.FillBits + Depth*DP_SIZE*n,
                        1, YMag - 1 );
        }
        Proj->LineColors[n] = FindOneColor( c, m, y, k );
    }
}


static void RfGetCMYK( int NumArgs, char **Args )
{
    int
        n;

    n = atoi( Args[1] );
    sprintf( Res2, "%d", Proj->ColorMap[n][0] );
    SetRxVar( Args[2], -1, DotC, Res2 );
    sprintf( Res2, "%d", Proj->ColorMap[n][1] );
    SetRxVar( Args[2], -1, DotM, Res2 );
    sprintf( Res2, "%d", Proj->ColorMap[n][2] );
    SetRxVar( Args[2], -1, DotY, Res2 );
    sprintf( Res2, "%d", Proj->ColorMap[n][3] );
    SetRxVar( Args[2], -1, DotK, Res2 );
}


static void RfGetTrap( int NumArgs, char **Args )
{
    int
        n;

    n = atoi( Args[1] );
    sprintf( Res2, "%d", Proj->Trapping[4*n+0] );
    SetRxVar( Args[2], -1, DotC, Res2 );
    sprintf( Res2, "%d", Proj->Trapping[4*n+1] );
    SetRxVar( Args[2], -1, DotM, Res2 );
    sprintf( Res2, "%d", Proj->Trapping[4*n+2] );
    SetRxVar( Args[2], -1, DotY, Res2 );
    sprintf( Res2, "%d", Proj->Trapping[4*n+3] );
    SetRxVar( Args[2], -1, DotK, Res2 );
}


static void RfSetTrap( int NumArgs, char **Args )
{
    int
        n, c, m, y, k;

    n = atoi( Args[1] );

    c = atoi( GetRxVar( Args[2], -1, DotC, 1 ) );
    m = atoi( GetRxVar( Args[2], -1, DotM, 1 ) );
    y = atoi( GetRxVar( Args[2], -1, DotY, 1 ) );
    k = atoi( GetRxVar( Args[2], -1, DotK, 1 ) );

    Proj->Trapping[4*n  ] = c;
    Proj->Trapping[4*n+1] = m;
    Proj->Trapping[4*n+2] = y;
    Proj->Trapping[4*n+3] = k;
}


static void RfGetColorName( int NumArgs, char **Args )
{
    int
        n;

    n = atoi( Args[1] );

    if( Proj->ColorNames[n] ) {
        (void)strcpy( Res2, Proj->ColorNames[n] );
    }
    else {
        (void)sprintf( Res2, "#%d", n );
    }
}


static void RfSetColorName( int NumArgs, char **Args )
{
    int
        n;

    n = atoi( Args[1] );

    if( Proj->ColorNames[n] )   nfree( Proj->ColorNames[n] );
    Proj->ColorNames[n] = nalloc( strlen( Args[2] ) + 1 );
    (void)strcpy( Proj->ColorNames[n], Args[2] );
}



static void RfSetFill( int NumArgs, char **Args )
{
    int
        n;
    ObjectList
        Obj;

    n = atoi( Args[1] );
    Obj = ObjFromID( Args[2], 1 );
    if( Proj->LinePatts[n] )    FreeList(Proj->LinePatts[n]);
    Proj->LinePatts[n] = CopyObject( Obj, 0.0f, 0.0f );
    Proj->PattChanged[n] = 1;
    Obj->OL_Prev = Obj->OL_Next = 0;
    MakeLine( Proj->LinePatts[n], Proj->MD.LineBits + LP_SIZE*n, 1 );
}


static void RfGetFill( int NumArgs, char **Args )
{
    ObjectList
        Obj;
    int
        n;

    n = atoi( Args[1] );
    if( !Proj->LinePatts[n] ) {
        strcpy( Res2, "0" );
        return;
    }
    Obj = CopyObject( Proj->LinePatts[n], 0.0f, 0.0f );
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    /* Calculate its bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    DisplayNew( Obj, 1 );
    sprintf( Res2, "%d", Obj );
}


static void RfSetGrad( int NumArgs, char **Args )
{
    int
        i, j, n;
    GradFill
        *Grad;
    char
        *XVal, *YVal, *AVal;

    n = atoi( Args[1] );
    if( n >= Proj->NumGrads ) {
        if( Proj->NumGrads ) {
            Proj->Grads = nrealloc( Proj->Grads,(n+1)*sizeof(GradFill *));
        }
        else {
            Proj->Grads = nalloc( (n+1)*sizeof(GradFill *) );
        }
        for( i = Proj->NumGrads; i <= n; i++ ) {
            Proj->Grads[i] = 0;
        }
        Proj->NumGrads = n+1;
    }
    if( Proj->Grads[n] )        nfree( Proj->Grads[n] );
    i = atoi( GetRxVar( Args[2], -1, DotNumColors, 1 ) );
    Proj->Grads[n] = nalloc( sizeof(GradFill) + (i-1)*sizeof(short) );
    Grad = Proj->Grads[n];
    Grad->NumColors = i;
    Grad->GradType = atoi( GetRxVar( Args[2], -1, DotGradType, 1 ) );
    Grad->GradInterp = atoi( GetRxVar( Args[2], -1, DotGradInterp, 1 ) );
    XVal = GetRxVar( Args[2], -1, DotGradX, 1 );
    YVal = GetRxVar( Args[2], -1, DotGradY, 1 );
    AVal = GetRxVar( Args[2], -1, DotGradAngle, 1 );
    Grad->GradParms[0] = atof(XVal);
    Grad->GradParms[1] = atof(YVal);
    Grad->GradParms[2] = atof(AVal);
    for( j = 0; j < i; j++ ) {
        sprintf( Res2, "%s.%d", DotGradColors, j );
        Grad->GradColors[j] = atoi( GetRxVar( Args[2], -1, Res2, 1 ) );
    }
}


static void RfGetGrad( int NumArgs, char **Args )
{
    int
        j, n;
    GradFill
        *Grad;
    static char
        TSTR[80];

    n = atoi( Args[1] );
    if( n >= Proj->NumGrads )   return;
    if( !Proj->Grads[n] )       return;
    Grad = Proj->Grads[n];
    sprintf( Res2, "%d", Grad->GradType );
    SetRxVar( Args[2], -1, DotGradType, Res2 );
    sprintf( Res2, "%d", Grad->GradInterp );
    SetRxVar( Args[2], -1, DotGradInterp, Res2 );
    sprintf( Res2, "%d", Grad->NumColors );
    SetRxVar( Args[2], -1, DotNumColors, Res2 );
    sprintf( Res2, "%g", Grad->GradParms[0] );
    SetRxVar( Args[2], -1, DotGradX, Res2 );
    sprintf( Res2, "%g", Grad->GradParms[1] );
    SetRxVar( Args[2], -1, DotGradY, Res2 );
    sprintf( Res2, "%g", Grad->GradParms[2] );
    SetRxVar( Args[2], -1, DotGradAngle, Res2 );
    for( j = 0; j < Grad->NumColors; j++ ) {
        sprintf( TSTR, "%s.%d", DotGradColors, j );
        sprintf( Res2, "%d", Grad->GradColors[j] );
        SetRxVar( Args[2], -1, TSTR, Res2 );
    }
}


static void RfDefine( int NumArgs, char **Args )
{
    int
        n;
    char
        *Menu, *Command;

    if( NumUser > 62 ) {
        return;
    }
    Menu = nalloc( strlen( Args[1] ) + 1 );
    strcpy( Menu, Args[1] );
    Command = nalloc( strlen( Args[2] ) + 1 );
    strcpy( Command, Args[2] );

    if( MenuBar ) {
        ClearMenus();
        DeleteStrip( MenuBar );
    }

    n = AddItem( Menu, 0 );

    if( MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }
    if( n < 0 ) return;

    NumUser++;
    UserMenu[2*NumUser] = Menu;
    UserMenu[2*NumUser+1] = Command;
}


static void RfUndef( int NumArgs, char **Args )
{
    int
        i, n;

    if( MenuBar ) {
        ClearMenus();
        DeleteStrip( MenuBar );
    }

    n = DeleteItem( Args[1] );

    if( MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }

    if( n < 0 ) return;

    nfree( UserMenu[2*n] );
    nfree( UserMenu[2*n+1] );
    for( i = n + 1; i <= NumUser; i++ ) {
        UserMenu[2*i-2] = UserMenu[2*i];
        UserMenu[2*i-1] = UserMenu[2*i+1];
    }
    NumUser--;
}


static void RfScreen( int NumArgs, char **Args )
{
    if( UseWorkBench )  strcpy( Res2, "0" );
    else                sprintf( Res2, "%d", MyIntScr );
}


static void RfGetStr( int NumArgs, char **Args )
{
    *Res2 = 0;
    if( GetString( Args[1], Args[2], Args[3], Res2, 256 ) )
        Res1 = 0;
    else
        Res1 = RE_CANCEL;
}


static void RfGetBool( int NumArgs, char **Args )
{
    if( GetString( Args[1], Args[2], Args[3], (char *)0, 0 ) )
        Res1 = 0;
    else
        Res1 = RE_CANCEL;
}


static void RfSaveUndo( int NumArgs, char **Args )
{
    ObjectList
        Obj, New;

    Obj = ObjFromID( Args[1], 0 );
    New = CopyObject( Obj, 0.0f, 0.0f );
    AddUndoAction( U_REPLACE, (void *)Obj, (void *)New );
}


static void RfRxDefine( int NumArgs, char **Args )
{
    if( RxIcon )        nfree( RxIcon );
    RxIcon = nalloc( strlen( Args[1] ) + 1 );
    strcpy( RxIcon, Args[1] );
}


static void RfDefineKey( int NumArgs, char **Args )
{
    int
        i;
    char
        *s;

    s = 0;
    switch( NumArgs ) {
    case 2 :
        s = Args[2];
    case 1 :
        i = Args[1][0] & 31;
        if( !DefineRexxChar( i, s ) )
            Res1 = RE_BAD_CHAR;
        break;
    default :
        Res1 = RE_ARG_COUNT;
    }
}


static void RfCheckObjs( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", CheckObjects );
    CheckObjects = !!atoi( Args[1] );
}


static void RfGetUnits( int NumArgs, char **Args )
{
    strcpy( Res2, UB[ProjProto.Units] );
}


static void RfSetUnits( int NumArgs, char **Args )
{
    sprintf( Res2, "Units=%s", Args[1] );
    ParsePageString( Res2, &ProjProto );
}


static void RfGetPort( int NumArgs, char **Args )
{
    strcpy( Res2, TF[(ProjProto.PageType & PT_PORTRAIT) != 0] );
}


static void RfSetPort( int NumArgs, char **Args )
{
    sprintf( Res2, "Portrait=%s", Args[1] );
    ParsePageString( Res2, &ProjProto );
}


static void RfGetPType( int NumArgs, char **Args )
{
    strcpy( Res2, PB[ProjProto.PageType & PT_MASK] );
}


static void RfSetPType( int NumArgs, char **Args )
{
    sprintf( Res2, "PageType=%s", Args[1] );
    ParsePageString( Res2, &ProjProto );
}


static void RfGetPDims( int NumArgs, char **Args )
{
    float
        X, Y;

    X = Proj->P_XMAX - Proj->P_XMIN;
    if( X < 0 ) X = -X;
    Y = Proj->P_YMAX - Proj->P_YMIN;
    if( Y < 0 ) Y = -Y;
    sprintf( Res2, "%g", X );
    SetRxVar( Args[1], -1, DotWidth, Res2 );
    sprintf( Res2, "%g", Y );
    SetRxVar( Args[1], -1, DotHeight, Res2 );
}


static void RfSetPDims( int NumArgs, char **Args )
{
    float
        X, Y;
    char
        *sx, *sy;

    sx = GetRxVar( Args[1], -1, DotWidth, 1 );
    sy = GetRxVar( Args[1], -1, DotHeight, 1 );
    X = atof( sx );
    Y = atof( sy );

    if( Proj->P_XMIN < Proj->P_XMAX )
        Proj->PlotMaxX = Proj->P_XMAX = Proj->P_XMIN + X;
    else
        Proj->PlotMinX = Proj->P_XMIN = Proj->P_XMAX + X;

    if( Proj->P_YMIN < Proj->P_YMAX )
        Proj->PlotMaxY = Proj->P_YMAX = Proj->P_YMIN + Y;
    else
        Proj->PlotMinY = Proj->P_YMIN = Proj->P_YMAX + Y;

    Proj->PageType = PT_CUSTOM;
    if( Y > X ) Proj->PageType |= PT_PORTRAIT;

    FullZoom();
}


static void RfDamageAll( int NumArgs, char **Args )
{
    Damage( Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX );
}


static void RfNumColors( int NumArgs, char **Args )
{
    sprintf( Res2, "%d", Proj->NumColors );
}


static void CheckRexxCall( int NumArgs, char **Args, int *Which )
{
    int
        Cmd,
        i, j,
        hval;
    struct RexxSym
        *Curr;

    hval = Hash( Args[0] );
    for( Curr = RexxHash[hval]; Curr; Curr = Curr->Next ) {
        if( stricmp( Curr->Name, Args[0] ) == 0 )       break;
    }

    if( Curr ) {
        i = Curr - RexxFuncs;
    }
    else {
        i = NUMREXX;
    }

    *Which = i;

    if( i >= NUMREXX ) {
        Res1 = RE_NO_COMMAND;
        return;
    }

    if( (RexxFuncs[i].NArgs >= 0) && (NumArgs != RexxFuncs[i].NArgs) ) {
        Res1 = RE_ARG_COUNT;
        return;
    }

    if( !Proj && RexxFuncs[i].NeedsProj ) {
        Res1 = RE_NO_PROJECT;
        return;
    }

    for( j = 0; j < NumArgs; j++ ) {
        if( !IsString[j+1] && RexxFuncs[i].ByVal & (1 << j) ) {
            Args[j+1] = ValOf( Args[j+1] );
        }
    }

    if( setjmp( ErrLoc ) != 0 ) {
        Res1 = RE_NO_VAR;
        return;
    }

    if( setjmp( ObjLoc ) != 0 ) {
        Res1 = RE_BAD_OBJ;
        return;
    }

    if( setjmp( ProjLoc ) != 0 ) {
        Res1 = RE_BAD_PROJ;
        return;
    }

    Res1 = 0;
    *Res2 = 0;

    Cmd = RexxFuncs[i].ID;

    switch( Cmd ) {
    case RF_LOCK :      RfLock( NumArgs, Args );        break;
    case RF_UNLOCK :    RfUnlock( NumArgs, Args );      break;
    case RF_OBJECT_AT : RfObjectAt( NumArgs, Args );    break;
    case RF_SELECT_OBJ :RfSelectObj( NumArgs, Args );   break;
    case RF_SELECTED :  RfSelected( NumArgs, Args );    break;
    case RF_UNSELECT :  RfUnselect( NumArgs, Args );    break;
    case RF_SELECT_LIST : RfSelectList( NumArgs, Args ); break;
    case RF_SEL_EXTENT : RfSelExtent( NumArgs, Args );  break;
    case RF_DELETE :    RfDelete( NumArgs, Args );      break;
    case RF_CLONE :     RfClone( NumArgs, Args );       break;
    case RF_SMOOTH_OBJ : RfSmoothObj( NumArgs, Args );  break;
    case RF_UNSMOOTH_OBJ : RfUnsmoothObj( NumArgs, Args ); break;
    case RF_MOVE :      RfMove( NumArgs, Args );        break;
    case RF_CH_POINTS : RfChPoints( NumArgs, Args );    break;
    case RF_SIZE :      RfSize( NumArgs, Args );        break;
    case RF_SKEW :      RfSkew( NumArgs, Args );        break;
    case RF_MIRROR :    RfMirror( NumArgs, Args );      break;
    case RF_ROTATE :    RfRotate( NumArgs, Args );      break;
    case RF_CH_TYPE :   RfChType( NumArgs, Args );      break;
    case RF_CH_FILL_TYPE : RfChFillType( NumArgs, Args ); break;
    case RF_CH_EDGE_TYPE : RfChEdgeType( NumArgs, Args ); break;
    case RF_CH_FILL_VAL : RfChFillVal( NumArgs, Args ); break;
    case RF_CH_EDGE_VAL : RfChEdgeVal( NumArgs, Args ); break;
    case RF_CH_EDGE_WIDTH : RfChEdgeWidth( NumArgs, Args ); break;
    case RF_CH_TEXT :   RfChText( NumArgs, Args );      break;
    case RF_CH_FONT :   RfChFont( NumArgs, Args );      break;
    case RF_CH_LINE_JOIN : RfChLineJoin( NumArgs, Args ); break;
    case RF_BREAK_OBJ : RfBreakObj( NumArgs, Args );    break;
    case RF_JOIN_OBJS : RfJoinObjs( NumArgs, Args );    break;
    case RF_RE_LAYER :  RfReLayer( NumArgs, Args );     break;
    case RF_UNGROUP :   RfUngroup( NumArgs, Args );     break;
    case RF_GROUP :     RfGroup( NumArgs, Args );       break;
    case RF_FRONT :     RfFront( NumArgs, Args );       break;
    case RF_FORWARD :   RfForward( NumArgs, Args );     break;
    case RF_BACK :      RfBack( NumArgs, Args );        break;
    case RF_BACKWARD :  RfBackward( NumArgs, Args );    break;
    case RF_ALIGN :     RfAlign( NumArgs, Args );       break;
    case RF_OBJ_TYPE :  RfObjType( NumArgs, Args );     break;
    case RF_FILL_TYPE : RfFillType( NumArgs, Args );    break;
    case RF_EDGE_TYPE : RfEdgeType( NumArgs, Args );    break;
    case RF_FILL_VAL :  RfFillVal( NumArgs, Args );     break;
    case RF_EDGE_VAL :  RfEdgeVal( NumArgs, Args );     break;
    case RF_EDGE_WIDTH :RfEdgeWidth( NumArgs, Args );   break;
    case RF_LAYER_OF :  RfLayerOf( NumArgs, Args );     break;
    case RF_GET_ATTRS : RfGetAttrs( NumArgs, Args );    break;
    case RF_SET_ATTRS : RfSetAttrs( NumArgs, Args );    break;
    case RF_GET_CURR_ATTRS : RfGetCurrAttrs( NumArgs, Args ); break;
    case RF_SET_CURR_ATTRS : RfSetCurrAttrs( NumArgs, Args ); break;
    case RF_GET_POINTS : RfGetPoints( NumArgs, Args );  break;
    case RF_GET_TEXT :  RfGetText( NumArgs, Args );     break;
    case RF_GET_FONT :  RfGetFont( NumArgs, Args );     break;
    case RF_GROUP_OBJ : RfGroupObj( NumArgs, Args );    break;
    case RF_FIRST_OBJ : RfFirstObj( NumArgs, Args );    break;
    case RF_NEXT_OBJ :  RfNextObj( NumArgs, Args );     break;
    case RF_OBJ_EXTENT : RfObjExtent( NumArgs, Args );  break;
    case RF_LINE_JOIN : RfLineJoin( NumArgs, Args );    break;
    case RF_POLYGON :   RfPoly( NumArgs, Args, 1 );     break;
    case RF_POLYLINE :  RfPoly( NumArgs, Args, 0 );     break;
    case RF_TEXT :      RfText( NumArgs, Args );        break;
    case RF_TEXTPATH :  RfTextPath( NumArgs, Args );    break;
    case RF_MASK :      RfMask( NumArgs, Args );        break;
    case RF_BITMAP :    ReadBitmap( Args[1], 0, (ObjBitmap **)0 ); break;
    case RF_ARC :       RfArc( NumArgs, Args );         break;
    case RF_REXX :      RfRexx( NumArgs, Args );        break;
    case RF_NEW_PROJ :  RfNewProj( NumArgs, Args );     break;
    case RF_OPEN :      RfOpen( NumArgs, Args );        break;
    case RF_CLOSE :     RfClose( NumArgs, Args );       break;
#ifndef DEMO_COPY
    case RF_SAVE_AS :   RfSaveAs( NumArgs, Args );      break;
    case RF_SAVE :      RfSave( NumArgs, Args );        break;
    case RF_IMPORT :    RfImport( NumArgs, Args );      break;
    case RF_IMPORT_DR2D : ImportFile( Args[1] );        break;
    case RF_FULL_PLOT : RfPlot( NumArgs, Args, 1 );     break;
    case RF_PARTIAL_PLOT : RfPlot( NumArgs, Args, 0 );  break;
    case RF_CUT_OBJS :  RfCutObjs( NumArgs, Args );     break;
    case RF_COPY_OBJS : RfCopyObjs( NumArgs, Args );    break;
#endif
    case RF_CURR_PROJ : RfCurrProj( NumArgs, Args );    break;
    case RF_GET_CURR_PROJ : RfGetCurrProj( NumArgs, Args ); break;
    case RF_CVT_PATHS : RfCvtPaths( NumArgs, Args );    break;
    case RF_FIRST_PROJ : RfFirstProj( NumArgs, Args );  break;
    case RF_NEXT_PROJ : RfNextProj( NumArgs, Args );    break;
    case RF_PROJ_NAME : RfProjName( NumArgs, Args );    break;
    case RF_MOVE_PROJ : RfMoveProj( NumArgs, Args );    break;
    case RF_SIZE_PROJ : RfSizeProj( NumArgs, Args );    break;
    case RF_FRONT_PROJ : RfFrontProj( NumArgs, Args );  break;
    case RF_BACK_PROJ : RfBackProj( NumArgs, Args );    break;
    case RF_CURR_LAYER : RfCurrLayer( NumArgs, Args );  break;
    case RF_NEW_LAYER : RfNewLayer( NumArgs, Args );    break;
    case RF_DEL_LAYER : RfDelLayer( NumArgs, Args );    break;
    case RF_SHOW_LAYER : RfShowLayer( NumArgs, Args );  break;
    case RF_EDIT_LAYER : RfEditLayer( NumArgs, Args );  break;
    case RF_MERGE_LAYER : /* TBD */                     break;
    case RF_CHANGE_LAYER : RenameLayer( Args[1], Args[2] ); break;
    case RF_GET_LAYERS : RfGetLayers( NumArgs, Args );  break;
    case RF_LAYER_STATUS : RfLayerStatus( NumArgs, Args );break;
    case RF_LAYER_FRONT : RfLayerFront( NumArgs, Args );break;
    case RF_LAYER_BACK : RfLayerBack( NumArgs, Args );break;
    case RF_LAYER_FORE : RfLayerFore( NumArgs, Args );break;
    case RF_LAYER_BACKWARD : RfLayerBackward( NumArgs, Args );break;
    case RF_PASTE_OBJS : DoPaste();                     break;
    case RF_GET_DATA :  RfGetData( NumArgs, Args );     break;
    case RF_GET_INPUT : RfGetInput( NumArgs, Args );    break;
    case RF_SET_GRID :  RfSetGrid( NumArgs, Args );     break;
    case RF_GET_GRID :  RfGetGrid( NumArgs, Args );     break;
    case RF_GRID_SNAP : RfGridSnap( NumArgs, Args );    break;
    case RF_GRID_DISP : RfGridDisp( NumArgs, Args );    break;
    case RF_SET_SCREEN :RfSetScreen( NumArgs, Args );   break;
    case RF_GET_SCREEN :RfGetScreen( NumArgs, Args );   break;
    case RF_SET_COLOR : RfSetRGB( NumArgs, Args );      break;
    case RF_GET_COLOR : RfGetRGB( NumArgs, Args );      break;
    case RF_SET_PAGE :  RfSetPage( NumArgs, Args );     break;
    case RF_GET_PAGE :  RfGetPage( NumArgs, Args );     break;
    case RF_SET_CURVE : RfSetCurve( NumArgs, Args );    break;
    case RF_GET_CURVE : RfGetCurve( NumArgs, Args );    break;
    case RF_SET_MAG :   RfSetMag( NumArgs, Args );      break;
    case RF_GET_MAG :   RfGetMag( NumArgs, Args );      break;
    case RF_SET_COORDS : RfSetCoords( NumArgs, Args );  break;
    case RF_MOVE_COORDS : RfMoveCoords( NumArgs, Args ); break;
    case RF_MAGNETIZE : RfMagnetize( NumArgs, Args );   break;
    case RF_GETMAGNETS : RfGetMagnets( NumArgs, Args ); break;
    case RF_TOOLBOX :   RfToolbox( NumArgs, Args );     break;
    case RF_MOVE_TOOLS : RfMoveTools( NumArgs, Args );  break;
    case RF_WORKBENCH : RfWorkbench( NumArgs, Args );   break;
    case RF_STATUS :    RfStatus( NumArgs, Args );      break;
    case RF_MOVE_STAT : RfMoveStat( NumArgs, Args );    break;
    case RF_SETVIEW :   RfSetView( NumArgs, Args );     break;
    case RF_GETVIEW :   RfGetView( NumArgs, Args );     break;
    case RF_SETCOLOR :  RfSetColor( NumArgs, Args );    break;
    case RF_GETCOLOR :  RfGetColor( NumArgs, Args );    break;
    case RF_SETCMYK :   RfSetCMYK( NumArgs, Args );     break;
    case RF_GETCMYK :   RfGetCMYK( NumArgs, Args );     break;
    case RF_SETTRAP :   RfSetTrap( NumArgs, Args );     break;
    case RF_GETTRAP :   RfGetTrap( NumArgs, Args );     break;
    case RF_GETCOLORNAME : RfGetColorName( NumArgs, Args );     break;
    case RF_SETCOLORNAME : RfSetColorName( NumArgs, Args );     break;
    case RF_SETFILL :   RfSetFill( NumArgs, Args );     break;
    case RF_GETFILL :   RfGetFill( NumArgs, Args );     break;
    case RF_SETGRAD :   RfSetGrad( NumArgs, Args );     break;
    case RF_GETGRAD :   RfGetGrad( NumArgs, Args );     break;
    case RF_DEFINE :    RfDefine( NumArgs, Args );      break;
    case RF_UNDEF :     RfUndef( NumArgs, Args );       break;
    case RF_SCREEN :    RfScreen( NumArgs, Args );      break;
    case RF_GETSTR :    RfGetStr( NumArgs, Args );      break;
    case RF_GETBOOL :   RfGetBool( NumArgs, Args );     break;
    case RF_PUSH_UNDO : PushUndo();                     break;
    case RF_SAVE_UNDO : RfSaveUndo( NumArgs, Args );    break;
    case RF_BEGIN_MULT : StartMultiple();               break;
    case RF_END_MULT :  EndMultiple();                  break;
    case RF_REPAIR :    Repair();                       break;
    case RF_RX_DEFINE : RfRxDefine( NumArgs, Args );    break;
    case RF_DEFINE_KEY : RfDefineKey( NumArgs, Args );  break;
    case RF_PROMPT :    StartAction( Args[1] );         break;
    case RF_END_PROMPT : EndAction();                   break;
    case RF_CHECK_OBJS : RfCheckObjs( NumArgs, Args );  break;
    case RF_GET_UNITS : RfGetUnits( NumArgs, Args );    break;
    case RF_SET_UNITS : RfSetUnits( NumArgs, Args );    break;
    case RF_GET_PORT :  RfGetPort( NumArgs, Args );     break;
    case RF_SET_PORT :  RfSetPort( NumArgs, Args );     break;
    case RF_GET_PTYPE : RfGetPType( NumArgs, Args );    break;
    case RF_SET_PTYPE : RfSetPType( NumArgs, Args );    break;
    case RF_GET_PDIMS : RfGetPDims( NumArgs, Args );    break;
    case RF_SET_PDIMS : RfSetPDims( NumArgs, Args );    break;
    case RF_DAMAGE_ALL : RfDamageAll( NumArgs, Args );  break;
    case RF_NUMCOLORS : RfNumColors( NumArgs, Args );   break;
    default :                                           break;
#ifdef DEMO_INPUT
    case RF_WAIT :      case RF_KEY :   case RF_MOUSE : case RF_BTN :
        GenEvent( Args, NumArgs + 1 );
        break;
    case RF_RECORD :
        if( EventFile ) fclose( EventFile );
        EventFile = 0;
        if( NumArgs ) {
            EventFile = fopen( Args[1], "w" );
        }
        break;
#endif
    }
}


int RexxLocked( void )
{
    return RexxIsLocked;
}


void UnlockRexx( void )
{
    if( !MenuBar ) {
        MenuBar = CreateStrip();
        RestoreMenus();
    }
    RexxIsLocked = 0;
    EndSnooze();
}


void TermRexx( void )
{
    struct RexxMsg
        *RMsg;

    if( !RexxSysBase )          return;

    while( NumReplys ) {
        Wait( 1 << ReplyPort.mp_SigBit );
        for(    RMsg = (struct RexxMsg *)GetMsg( &ReplyPort );
                RMsg;
                RMsg = (struct RexxMsg *)GetMsg( &ReplyPort ) )
        {
            DeleteArgstring( RMsg->rm_Args[0] );
            DeleteRexxMsg( RMsg );
            NumReplys--;
        }
    }

    RemPort( &ReplyPort );
    PvFreePort( &ReplyPort );
    RemPort( &PV_Port );
    PvFreePort( &PV_Port );
    CloseLibrary( (struct Library *)RexxSysBase );
    RexxSysBase = 0;
}

// Emulation routines for AREXX
void PvInitPort( struct MsgPort *PortPtr, char *PortName )
{
    uint8_t
        Sig;

    Sig = AllocSignal(-1);

    PortPtr->mp_Node.ln_Name = PortName;
    PortPtr->mp_Node.ln_Pri = 0;
    PortPtr->mp_Node.ln_Type = NT_MSGPORT;
    PortPtr->mp_Flags = PA_SIGNAL;
    PortPtr->mp_SigBit = Sig;
    PortPtr->mp_SigTask = FindTask( (STRPTR)0 );
    NewList( &PortPtr->mp_MsgList );
}

void PvFreePort(struct MsgPort *PortPtr)
{
    PortPtr->mp_Node.ln_Type = 0xff;
    PortPtr->mp_MsgList.lh_Head = (struct Node *)-1;
    FreeSignal(PortPtr->mp_SigBit);
}

/*** EOF rexxfuncs.c ***/
