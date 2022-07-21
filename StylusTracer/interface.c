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
#include <libraries/amigaguide.h>
#include <clib/amigaguide_protos.h>

#define PATHLEN 512
#define HELPKEY 95

extern struct WBStartup
    *_WBenchMsg;
struct Library
    *AmigaGuideBase,
    *IconBase;
static AMIGAGUIDECONTEXT
    AG;
static struct NewAmigaGuide
    NAG;
static int
    DoSave, AskUser=1,
    AmigaGuideBit;
static char
    NameBuff[PATHLEN],
    HelpPath[PATHLEN];

static struct {
    char *Node;
    int Command;
}   Lookup[] = {
        { "Main",       0 },

        /* Project menu */
        { "Open",       PROJ_LOAD },
        { "Save",       PROJ_SAVE },
        { "SaveAs",     PROJ_SAVE_AS },
        { "AutoTrace",  PROJ_TRACE },
        { "Close",      PROJ_CLOSE },
        { "About",      PROJ_ABOUT },
        { "Quit",       PROJ_QUIT },

        /* Process/Smooth menu */
        { "Undo",       PROC_UNDO },
        { "Average",    PROC_SM_AVG },
        { "Median",     PROC_SM_MED },
        { "Blur",       PROC_SM_BLUR },
        { "Gradient",   PROC_SM_GRAD },
        { "Region",     PROC_SM_REG },
        { "Minimum",    PROC_SM_MIN },
        { "Maximum",    PROC_SM_MAX },

        /* Process/Misc menu */
        { "Posterize",  PROC_MF_GROW },
        { "Sharpen",    PROC_MF_SHARP },
        { "Remove_Iso", PROC_MF_PIX },
        { "Edge_Detect", PROC_MF_EDGE },
        { "Thin",       PROC_MF_THIN },
        { "Scale",      PROC_MF_SCALE },

        /* Process/Remap menu */
        { "Invert",     PROC_PT_INV },
        { "Strip_Bits", PROC_PT_STRIP },
        { "Brightness", PROC_PT_BRT },
        { "Contrast",   PROC_PT_CONT },
        { "Gamma",      PROC_PT_GAM },

        /* Process/Convert menu */
        { "BW",         PROC_CVT_BILEVEL },
        { "Grey",       PROC_CVT_GRAY },
        { "Indexed",    PROC_CVT_INDEX },
        { "Full_Color", PROC_CVT_RGB },

        /* Misc menu */
        { "Active",     MISC_ACTIVE },
        { "Background", MISC_BG },
        { "Screen_Mode", MISC_SCREENMODES },
        { "Display",    MISC_DISPLAYPREFS },
        { "SaveSettings",MISC_SAVESETTINGS },

        /* Toolbox */
        { "ZoomIn",     ICON_HELP + I_ZOOM_IN },
        { "ZoomOut",    ICON_HELP + I_ZOOM_OUT },
        { "Palette",    ICON_HELP + I_PALETTE },
        { "EyeDropper", ICON_HELP + I_EYEDROPPER },
        { "Crop",       ICON_HELP + I_BOUNDS } ,
        { "Polygon",    ICON_HELP + I_POLYGON },
        { "Flood",      ICON_HELP + I_FLOOD },
        { "Rectangle",  ICON_HELP + I_RECT },
        { "Line",       ICON_HELP + I_LINE },
        { "Paint",      ICON_HELP + I_BRUSH },
        { "Brushes",    ICON_HELP + I_BRUSH1 },
        { "Brushes",    ICON_HELP + I_BRUSH3 },
        { "Brushes",    ICON_HELP + I_BRUSH5 },
        { "Brushes",    ICON_HELP + I_BRUSH7 },
        0
    };
static char
    *Context[sizeof(Lookup)/sizeof(Lookup[0])];
static int
    ContextInit;

char *SelectPath( char *Path )
{
    struct Process
        *Proc;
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

    Proc = (struct Process *)FindTask( 0 );

    OldWinPtr = Proc->pr_WindowPtr;
    Proc->pr_WindowPtr = (APTR)-1;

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
    Proc->pr_WindowPtr = OldWinPtr;
    return TempPath;
}

static void InitHelp( void )
{
    int
        i;

    if( !ContextInit ) {
        for( i = 0; Lookup[i].Node; i++ ) {
            Context[i] = Lookup[i].Node;
        }
        Context[i] = 0;
        ContextInit = 1;
    }

    AmigaGuideBase = OpenLibrary( "amigaguide.library", 33L );
    if( !AmigaGuideBase )       return;

    (void)strcpy( HelpPath, SelectPath( "PV_Help" ) );
    i = strlen( HelpPath );
    if( i && (HelpPath[i-1] != ':') && (HelpPath[i-1] != '/') ) {
        (void)strcat( HelpPath, "/" );
    }
    (void)strcat( HelpPath, "StylusTracer.guide" );

    NAG.nag_BaseName = "StylusTracer";
    NAG.nag_Name = HelpPath;
    NAG.nag_ClientPort = "ST_HELP";
    NAG.nag_Context = (STRPTR *) Context;
    NAG.nag_Screen = MyIntScr;

    AG = OpenAmigaGuideAsync( &NAG, 0 );
    if( !AG ) {
        CloseLibrary( AmigaGuideBase );
        AmigaGuideBase = 0;
        return;
    }

    AmigaGuideBit = AmigaGuideSignal( AG );
    SetAmigaGuideContext( AG, 0L, 0 );
}


/* Why the #($*&% do we need this function? */
static void HelpMsg( void )
{
    struct AmigaGuideMsg
        *AGM;

    if( !AmigaGuideBase )               return;

    while( AGM = GetAmigaGuideMsg( AG ) ) {
        ReplyAmigaGuideMsg( AGM );
    }
}

static void TermHelp( void )
{
    if( AG )                    CloseAmigaGuide( AG );
    AG = 0;
    if( AmigaGuideBase )        CloseLibrary( AmigaGuideBase );
    AmigaGuideBase = 0;
}


#define MAX_TOOL        128
static int
    NumToolTypes;
static char
    *ToolTypeArr[MAX_TOOL+1];

static void AddToolType( char *ToolType )
{
    if( NumToolTypes >= MAX_TOOL ) {
        return;
    }

    ToolTypeArr[NumToolTypes] = nalloc( strlen( ToolType ) + 1 );
    (void)strcpy( ToolTypeArr[NumToolTypes], ToolType );
    NumToolTypes++;
}

static void SaveSettings( void )
{
#ifndef DEMO_COPY
    int
        i;
    char
        **SaveTools;
    struct DiskObject
        *DiskObj;
    static char
        CurrType[MAX_TOOL],
        *TF[] = { "FALSE", "TRUE" },
        *OS[] = { "", "TEXT", "GRAPHICS", "MAXIMUM", "EXTREME" },
        *SM[] = { "None", "Lines", "Curves" };

    (void)strcpy( CurrType, "SCREENMODE=" );
    if( NameFromID( ScreenMode, CurrType+11 ) ) {
        AddToolType( CurrType );
    }

    (void)sprintf( CurrType, "WIDTH=%d", ScreenWidth );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "HEIGHT=%d", ScreenHeight );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "OSCAN=%s", OS[ScreenOScan] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MONO=%s", TF[CurrBrowse==CMD_SHOWGREY] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DITHER=%s", TF[DoDither] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "STARTUP=%s", StartupName );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "UNDO=%s", TF[UndoEnabled] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "DEPTH=%d", GrayDepth );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "AUTOSCROLL=%s", TF[!!DoAutoScroll] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "ASKUSER=%s", TF[AskUser] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "LineFit=%g", LineFit );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "CurveFit=%g", CurveFit );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "BreakAngle=%g", BreakAngle );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "MinSize=%g", MinObjSize );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TraceObjs=%s", TF[TraceObjs] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TraceLines=%s", TF[TraceLines] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "TraceHoles=%s", TF[TraceHoles] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "Smoothing=%s", SM[Smoothing] );
    AddToolType( CurrType );

    (void)sprintf( CurrType, "Preview=%s", TF[Preview] );
    AddToolType( CurrType );

    if( PrimMod.Begin == AImod.Begin ) {
        AddToolType( "Output=EPS" );
    }
    else {
        AddToolType( "Output=DR2D" );
    }

    DiskObj = GetDiskObject( argv[0] );
    if( DiskObj ) {
        SaveTools = (char **) DiskObj->do_ToolTypes;
        DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

        (void)PutDiskObject( argv[0], DiskObj );

        DiskObj->do_ToolTypes = (STRPTR *) SaveTools;
        FreeDiskObject( DiskObj );
    }
    else {
        DiskObj = GetDefDiskObject( WBTOOL );
        if( DiskObj ) {
            SaveTools = (char **) DiskObj->do_ToolTypes;
            DiskObj->do_ToolTypes = (STRPTR *) ToolTypeArr;

            (void)PutDiskObject( argv[0], DiskObj );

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

static int ParseOption( char *s )
{
    static char
        TRUESTR[] = "TRUE";

    if( strnicmp( s, "SCREENMODE=", 11 ) == 0 ) {
        ScreenMode = NameToID( 11 + s );
    }
    else if( strnicmp( s, "WIDTH=", 6 ) == 0 ) {
        ScreenWidth = atoi( 6 + s );
    }
    else if( strnicmp( s, "HEIGHT=", 7 ) == 0 ) {
        ScreenHeight = atoi( 7 + s );
    }
    else if( strnicmp( s, "OSCAN=", 6 ) == 0 ) {
        if( stricmp( s + 6, "TEXT" ) == 0 ) {
            ScreenOScan = OSCAN_TEXT;
        }
        else if( stricmp( s + 6, "GRAPHICS" ) == 0 ) {
            ScreenOScan = OSCAN_STANDARD;
        }
        else if( stricmp( s + 6, "MAXIMUM" ) == 0 ) {
            ScreenOScan = OSCAN_MAX;
        }
        else if( stricmp( s + 6, "EXTREME" ) == 0 ) {
            ScreenOScan = OSCAN_VIDEO;
        }
    }
    else if( strnicmp( s, "MONO=", 5 ) == 0 ) {
        if( stricmp( s+5, TRUESTR ) == 0 ) {
            CurrBrowse = CMD_SHOWGREY;
        }
        else {
            CurrBrowse = CMD_SHOWCOLOR;
        }
    }
    else if( strnicmp( s, "DITHER=", 7 ) == 0 ) {
        DoDither = stricmp( s+7, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "STARTUP=", 8 ) == 0 ) {
        (void)strcpy( StartupName, s+8 );
    }
    else if( strnicmp( s, "UNDO=", 5 ) == 0 ) {
        UndoEnabled = stricmp( s+5, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "DEPTH=", 6 ) == 0 ) {
        GrayDepth = atoi( 6 + s );
    }
    else if( strnicmp( s, "AUTOSCROLL=", 11 ) == 0 ) {
        DoAutoScroll = stricmp( 8 + s, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "ASKUSER=", 8 ) == 0 ) {
        AskUser = stricmp( 8 + s, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "NOGUI", 5 ) == 0 ) {
        ServerMode = 1;
    }
    else {
        return 0;
    }
    return 1;
}


void ParseTraceOpt( char *s )
{
    static char
        TrueStr[] = "True";

    if( strnicmp( s, "LineFit=", 8 ) == 0 ) {
        LineFit = atof( s+8 );
    }
    else if( strnicmp( s, "CurveFit=", 9 ) == 0 ) {
        CurveFit = atof( s+9 );
    }
    else if( strnicmp( s, "BreakAngle=", 11 ) == 0 ) {
        BreakAngle = atof( s+11 );
    }
    else if( strnicmp( s, "MinSize=", 8 ) == 0 ) {
        MinObjSize = atof( s+8 );
    }
    else if( strnicmp( s, "TraceObjs=", 10 ) == 0 ) {
        TraceObjs = stricmp( s+10, TrueStr ) == 0;
    }
    else if( strnicmp( s, "TraceLines=", 11 ) == 0 ) {
        TraceLines = stricmp( s+11, TrueStr ) == 0;
    }
    else if( strnicmp( s, "TraceHoles=", 11 ) == 0 ) {
        TraceHoles = stricmp( s+11, TrueStr ) == 0;
    }
    else if( strnicmp( s, "Smoothing=", 10 ) == 0 ) {
        if( stricmp( s+10, "None" ) == 0 ) {
            Smoothing = 0;
        }
        else if( stricmp( s+10, "Lines" ) == 0 ) {
            Smoothing = 1;
        }
        else if( stricmp( s+10, "Curves" ) == 0 ) {
            Smoothing = 2;
        }
    }
    else if( strnicmp( s, "Preview=", 8 ) == 0 ) {
        Preview = stricmp( s+8, TrueStr ) == 0;
    }
    else if( strnicmp( s, "Output=", 7 ) == 0 ) {
#ifndef DEMO_COPY
        if( stricmp( s+7, "EPS" ) == 0 ) {
            PrimMod = SecMod = AImod;
        }
        else if( stricmp( s+7, "DR2D" ) == 0 ) {
            PrimMod = SecMod = DR2Dmod;
        }
#endif
    }
}


int InitInterface( void )
{
    long
        Cmd[2];
    int
        e;
    struct DiskObject
        *DiskObj;
    char
        **ToolType;

    if( !argc ) {
        argv[0] = _WBenchMsg->sm_ArgList[0].wa_Name;
    }
    IconBase = (void *)OpenLibrary( "icon.library", 36L );
    if( IconBase ) {
        /* Get the .info file... */
        DiskObj = GetDiskObject( argv[0] );
        if( DiskObj ) {

            for(        ToolType = (char **) DiskObj->do_ToolTypes;
                        ToolType && *ToolType;
                        ToolType++      )
            {
                if( !ParseOption( *ToolType ) ) {
                    ParseTraceOpt( *ToolType );
                }
            }
            FreeDiskObject( DiskObj );
        }
    }

    if( ServerMode )    return 1;

    /* Get screen resolution */
    if( (AskUser || (ScreenMode == INVALID_ID)) && GetResolution() <= 0 ) {
        return 0;
    }
    if( !FixScreen() ) {
        return 0;
    }

    /* Set up menus... */
    MenuBar = CreateStrip( "Project" );
    e  = AddItem( MenuBar, 0, "Open...", 'O' );
    e |= AddItem( MenuBar, 0, "Save...", 'S' );
    e |= AddItem( MenuBar, 0, "Save As...", 0 );
    e |= AddItem( MenuBar, 0, "AutoTrace...", 'A' );
    e |= AddItem( MenuBar, 0, "Close", 'C' );
    e |= AddItem( MenuBar, 0, "About...", 0 );
    e |= AddItem( MenuBar, 0, "Quit", 'Q' );

    e |= AddMenu( MenuBar, "Process" );
    e |= AddItem( MenuBar, 1, "Undo", 'U' );
    e |= AddItem( MenuBar, 1, "Smooth           \273", 0 );
    e |= AddSubItem( MenuBar, 1, 1, "Average...", 'A' );
    e |= AddSubItem( MenuBar, 1, 1, "Median...", 'M' );
    e |= AddSubItem( MenuBar, 1, 1, "Blur...", 0 );
    e |= AddSubItem( MenuBar, 1, 1, "Gradient...", 0 );
    e |= AddSubItem( MenuBar, 1, 1, "Region...", 0 );
    e |= AddSubItem( MenuBar, 1, 1, "Minimum...", 0 );
    e |= AddSubItem( MenuBar, 1, 1, "Maximum...", 0 );
    e |= AddItem( MenuBar, 1, "Misc             \273", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Posterize...", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Remove Isolated", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Sharpen...", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Edge Detect", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Thin...", 0 );
    e |= AddSubItem( MenuBar, 1, 2, "Scale...", 0 );
    e |= AddItem( MenuBar, 1, "Remap            \273", 0 );
    e |= AddSubItem( MenuBar, 1, 3, "Invert", 0 );
    e |= AddSubItem( MenuBar, 1, 3, "Strip Bits...", 0 );
    e |= AddSubItem( MenuBar, 1, 3, "Brightness...", 0 );
    e |= AddSubItem( MenuBar, 1, 3, "Contrast...", 0 );
    e |= AddSubItem( MenuBar, 1, 3, "Gamma...", 0 );
    e |= AddItem( MenuBar, 1, "Convert          \273", 0 );
    e |= AddSubItem( MenuBar, 1, 4, "Black+White...", 'B' );
    e |= AddSubItem( MenuBar, 1, 4, "Greyscale...", 'G' );
    e |= AddSubItem( MenuBar, 1, 4, "Indexed...", 'I' );
    e |= AddSubItem( MenuBar, 1, 4, "Full Color...", 'F' );

    e |= AddMenu( MenuBar, "Misc" );
    e |= AddItem( MenuBar, 2, "Help...", 'H' );
    e |= AddItem( MenuBar, 2, "Active...", 0 );
    e |= AddItem( MenuBar, 2, "Background...", '0' );
    e |= AddItem( MenuBar, 2, "Screen Mode...", 0 );
    e |= AddItem( MenuBar, 2, "Preferences...", 'P' );
    e |= AddItem( MenuBar, 2, "Save Settings", 0 );

    e |= AddMenu( MenuBar, "User" );
    e |= AddItem( MenuBar, 3, "Rexxecute...", 'R' );

    if( e < 0 ) return 0;

    /* Open display... */
    if( !OpenDisplay() ) {
        return 0;
    }

    /* Set up help... */
    InitHelp();

    /* Set menu enable... */
    EnableMenus( IMG_UNDEF );

    /* Load initial bitmap... */
    if( argc > 1 ) {
        (void)strncpy( NameBuff, argv[1], PATHLEN-1 );
        NameBuff[PATHLEN-1] = 0;
        Cmd[0] = CMD_LOAD;
        Cmd[1] = (long)NameBuff;
        (void)Interp( 2, Cmd );
        AllDone();
        NeedRefresh = 1;
    }
    return 1;
}


void ClearMenus( void )
{
    if( !Win )  return;
    ClearMenuStrip( Win );
}


void RestoreMenus( void )
{
    if( !Win )  return;
    SetMenuStrip( Win, MenuBar );
}


void EnableMenus( int ImageType )
{
    static unsigned char
        EnableBilevel[] = {
            1,
#ifdef DEMO_COPY
                1, 0, 0, 1, 1, 1, 1,
#else
                1, 1, 1, 1, 1, 1, 1,
#endif
            1,
                1,
                0,
                    0, 0, 0, 0, 0, 0, 0,
                1,
                    0, 1, 0, 0, 1, 0,
                1,
                    1, 0, 0, 0, 0,
                1,
                    0, 1, 1, 1,
            1,
                1,
                0,
                1,
                1,
                1,
        },
        EnableCmap[] = {
            1,
#ifdef DEMO_COPY
                1, 0, 0, 1, 1, 1, 1,
#else
                1, 1, 1, 1, 1, 1, 1,
#endif
            1,
                1,
                0,
                    0, 0, 0, 0, 0, 0, 0,
                1,
                    0, 1, 0, 0, 1, 0,
                1,
                    1, 0, 0, 0, 0,
                1,
                    1, 1, 1, 1,
            1,
                1,
                0,
                1,
                1,
                1,
        },
        EnableMono[] = {
            1,
#ifdef DEMO_COPY
                1, 0, 0, 1, 1, 1, 1,
#else
                1, 1, 1, 1, 1, 1, 1,
#endif
            1,
                1,
                1,
                    1, 1, 1, 1, 1, 1, 1,
                1,
                    1, 1, 1, 1, 1, 1,
                1,
                    1, 1, 1, 1, 1,
                1,
                    1, 0, 1, 1,
            1,
                1,
                0,
                1,
                1,
                1,
        },
        EnableRGB[] = {
            1,
#ifdef DEMO_COPY
                1, 0, 0, 0, 1, 1, 1,
#else
                1, 1, 1, 0, 1, 1, 1,
#endif
            1,
                1,
                1,
                    1, 1, 1, 1, 1, 1, 1,
                1,
                    1, 1, 1, 1, 1, 1,
                1,
                    1, 1, 1, 1, 1,
                1,
                    1, 1, 1, 0,
            1,
                1,
                1,
                1,
                1,
                1,
        },
        EnableNone[] = {
            1,
                1, 0, 0, 0, 0, 1, 1,
            0,
                0,
                0,
                    0, 0, 0, 0, 0, 0, 0,
                0,
                    0, 0, 0, 0, 0, 0,
                0,
                    0, 0, 0, 0, 0,
                0,
                    0, 0, 0, 0,
            1,
                1,
                0,
                0,
                1,
                1,
        };
    unsigned char
        *E;

    if( !Win )  return;

    ClearMenuStrip( Win );

    switch( ImageType ) {
    case IMG_BILEVEL :
        E = EnableBilevel;
        break;
    case IMG_CMAP :
        E = EnableCmap;
        break;
    case IMG_MONO :
        E = EnableMono;
        break;
    case IMG_RGB :
        E = EnableRGB;
        break;
    case IMG_UNDEF :
        E = EnableNone;
        break;
    }

    EnableMenu( MenuBar, 0,       *E++ );       /* Project */
    EnableItem( MenuBar, 0, 0,    *E++ );       /* Project/Load */
    EnableItem( MenuBar, 0, 1,    *E++ );       /* Project/Save */
    EnableItem( MenuBar, 0, 2,    *E++ );       /* Project/Save As */
    EnableItem( MenuBar, 0, 3,    *E++ );       /* Project/Trace */
    EnableItem( MenuBar, 0, 4,    *E++ );       /* Project/Close */
    EnableItem( MenuBar, 0, 5,    *E++ );       /* Project/About */
    EnableItem( MenuBar, 0, 6,    *E++ );       /* Project/Quit */

    EnableMenu( MenuBar, 1,       *E++ );       /* Process */
    EnableItem( MenuBar, 1, 0,    *E++ );       /* Process/Undo */
    EnableItem( MenuBar, 1, 1,    *E++ );       /* Process/Smooth */
     EnableSub( MenuBar, 1, 1, 0, *E++ );       /* Process/Smooth/Average */
     EnableSub( MenuBar, 1, 1, 1, *E++ );       /* Process/Smooth/Median */
     EnableSub( MenuBar, 1, 1, 2, *E++ );       /* Process/Smooth/Blur */
     EnableSub( MenuBar, 1, 1, 3, *E++ );       /* Process/Smooth/Gradient */
     EnableSub( MenuBar, 1, 1, 4, *E++ );       /* Process/Smooth/Region */
     EnableSub( MenuBar, 1, 1, 5, *E++ );       /* Process/Smooth/Minimum */
     EnableSub( MenuBar, 1, 1, 6, *E++ );       /* Process/Smooth/Maximum */
    EnableItem( MenuBar, 1, 2,    *E++ );       /* Process/Misc */
     EnableSub( MenuBar, 1, 2, 0, *E++ );       /* Process/Misc/Posterize */
     EnableSub( MenuBar, 1, 2, 1, *E++ );       /* Process/Misc/Remove isolated */
     EnableSub( MenuBar, 1, 2, 2, *E++ );       /* Process/Misc/Sharpen */
     EnableSub( MenuBar, 1, 2, 3, *E++ );       /* Process/Misc/Edge detect */
     EnableSub( MenuBar, 1, 2, 4, *E++ );       /* Process/Misc/Thin */
     EnableSub( MenuBar, 1, 2, 5, *E++ );       /* Process/Misc/Scale */
    EnableItem( MenuBar, 1, 3,    *E++ );       /* Process/Point */
     EnableSub( MenuBar, 1, 3, 0, *E++ );       /* Process/Point/Invert */
     EnableSub( MenuBar, 1, 3, 1, *E++ );       /* Process/Point/Strip bits */
     EnableSub( MenuBar, 1, 3, 2, *E++ );       /* Process/Point/Brightness */
     EnableSub( MenuBar, 1, 3, 3, *E++ );       /* Process/Point/Contrast */
     EnableSub( MenuBar, 1, 3, 4, *E++ );       /* Process/Point/Gamma */
    EnableItem( MenuBar, 1, 4,    *E++ );       /* Process/Convert */
     EnableSub( MenuBar, 1, 4, 0, *E++ );       /* Process/Convert/Bilevel */
     EnableSub( MenuBar, 1, 4, 1, *E++ );       /* Process/Convert/Grayscale */
     EnableSub( MenuBar, 1, 4, 2, *E++ );       /* Process/Convert/Indexed */
     EnableSub( MenuBar, 1, 4, 3, *E++ );       /* Process/Convert/Full */

    EnableMenu( MenuBar, 2,       *E++ );       /* Misc */
    EnableItem( MenuBar, 2, 0,    *E++ );       /* Misc/Help */
    EnableItem( MenuBar, 2, 1,    *E++ );       /* Misc/Active */
    EnableItem( MenuBar, 2, 2,    *E++ );       /* Misc/Background */
    EnableItem( MenuBar, 2, 3,    *E++ );       /* Misc/Display */
    EnableItem( MenuBar, 2, 4,    *E );         /* Misc/View proj  */

    SetMenuStrip( Win, MenuBar );
}


static int
    SaveCount;
static unsigned char
    CMap[8][3];

void SavePalette( void )
{
    int
        m, i, c;
    uint32_t
        r, g, b;

    if( !Scr )  return;

    if( SaveCount++ )   return;

    if( SysVers < VERSION_3_0 ) {
        for( i = 0; i < 4; i++ ) {
            c = ((short *)Scr->ViewPort.ColorMap->ColorTable)[i];
            CMap[i][0] = (c & 0xF00) >> 8;
            CMap[i][1] = (c & 0x0F0) >> 4;
            CMap[i][2] =  c & 0x00F;
        }
        if( Scr->BitMap.Depth > 2 ) {
            if( Scr->ViewPort.Modes & HAM ) {
                m = 16;
            }
            else {
                m = 1 << Scr->BitMap.Depth;
            }
            for( i = 0; i < 4; i++ ) {
                c = ((short *)Scr->ViewPort.ColorMap->ColorTable)[m-i-1];
                CMap[i+4][0] = (c & 0xF00) >> 8;
                CMap[i+4][1] = (c & 0x0F0) >> 4;
                CMap[i+4][2] =  c & 0x00F;
            }
            for( i = 0; i < 4; i++ ) {
                r = DefaultPalette[3*i  ] >> 4;
                g = DefaultPalette[3*i+1] >> 4;
                b = DefaultPalette[3*i+2] >> 4;
                SetRGB4( &Scr->ViewPort, i+m-4, r, g, b );
            }
        }
        for( i = 0; i < 4; i++ ) {
            r = DefaultPalette[3*i  ] >> 4;
            g = DefaultPalette[3*i+1] >> 4;
            b = DefaultPalette[3*i+2] >> 4;
            SetRGB4( &Scr->ViewPort, i, r, g, b );
        }
    }
    else {
        ULONG rgb[3];
        for( i = 0; i < 4; i++ ) {
            GetRGB32(Scr->ViewPort.ColorMap, i, 1, rgb);
            CMap[i][0] = (rgb[0] >> 24) & 0xFF;
            CMap[i][1] = (rgb[1] >> 24) & 0xFF;
            CMap[i][2] = (rgb[2] >> 24) & 0xFF;
        }
        if( Scr->BitMap.Depth > 2 ) {
            if( Scr->ViewPort.Modes & HAM ) {
                m = 16;
            }
            else {
                m = 1 << Scr->BitMap.Depth;
            }
            for( i = 0; i < 4; i++ ) {
                GetRGB32(Scr->ViewPort.ColorMap, m-i-1, 1, rgb);
                CMap[i+4][0] = (rgb[0] >> 24) & 0xFF;
                CMap[i+4][1] = (rgb[1] >> 24) & 0xFF;
                CMap[i+4][2] = (rgb[2] >> 24) & 0xFF;
            }
            for( i = 0; i < 4; i++ ) {
                r = DefaultPalette[3*i  ] * 0x01010101UL;
                g = DefaultPalette[3*i+1] * 0x01010101UL;
                b = DefaultPalette[3*i+2] * 0x01010101UL;
                SetRGB32( &Scr->ViewPort, i+m-4, r, g, b );
            }
        }
        for( i = 0; i < 4; i++ ) {
            r = DefaultPalette[3*i  ] * 0x01010101UL;
            g = DefaultPalette[3*i+1] * 0x01010101UL;
            b = DefaultPalette[3*i+2] * 0x01010101UL;
            SetRGB32( &Scr->ViewPort, i, r, g, b );
        }
    }
}


void RestorePalette( void )
{
    int
        i, m;
    uint32_t
        r, g, b;

    if( !Scr )  return;

    if( !SaveCount )    return;
    if( --SaveCount )   return;

    if( SysVers < VERSION_3_0 ) {
        for( i = 0; i < 4; i++ ) {
            SetRGB4( &Scr->ViewPort, i, CMap[i][0], CMap[i][1], CMap[i][2] );
        }
        if( Scr->BitMap.Depth > 2 ) {
            if( Scr->ViewPort.Modes & HAM ) {
                m = 16;
            }
            else {
                m = 1 << Scr->BitMap.Depth;
            }
            for( i = 0; i < 4; i++ ) {
                SetRGB4( &Scr->ViewPort, m-i-1,
                            CMap[i+4][0], CMap[i+4][1], CMap[i+4][2] );
            }
        }
    }
    else {
        for( i = 0; i < 4; i++ ) {
            r = CMap[i][0] * 0x01010101L;
            g = CMap[i][1] * 0x01010101L;
            b = CMap[i][2] * 0x01010101L;
            SetRGB32( &Scr->ViewPort, i, r, g, b );
        }
        if( Scr->BitMap.Depth > 2 ) {
            if( Scr->ViewPort.Modes & HAM ) {
                m = 16;
            }
            else {
                m = 1 << Scr->BitMap.Depth;
            }
            for( i = 0; i < 4; i++ ) {
                r = CMap[i+4][0] * 0x01010101L;
                g = CMap[i+4][1] * 0x01010101L;
                b = CMap[i+4][2] * 0x01010101L;
                SetRGB32( &Scr->ViewPort, m-i-1, r, g, b );
            }
        }
    }
}



void RexxLoop( void )
{
    extern int
        Quitting;
    long
        RMask,          /* Arexx message port mask */
        Res;

    while( !Quitting ) {
        RMask = (1<<AV_Port.mp_SigBit) | (1<<ReplyPort.mp_SigBit);
        Res = Wait( RMask );
        if( Res & RMask ) {
            CheckRexx();
        }
    }
}


void DoHelp( int Cmd )
{
    if( !AmigaGuideBase || !AG )        return;
    SetAmigaGuideContext( AG, (long)Cmd, 0 );
    SendAmigaGuideContext( AG, 0 );
}


void EventLoop( void )
{
    struct MenuItem
        *Menu, *ItemAddress();
    struct IntuiMessage
        *Msg;
    static long
        MenuPicks[128];
    int
        PrevCursor,
        i, n, NumMenu,
        Done;
    long
        RMask,          /* Arexx message port mask */
        IMask,          /* Intuition message port mask */
        Res,
        CurrMenu;

    Done = 0;
    while( !Done ) {
        if( RexxSysBase ) {
            RMask = (1<<AV_Port.mp_SigBit) | (1<<ReplyPort.mp_SigBit);
        }
        else {
            RMask = 0;
        }
        IMask = 1<<Win->UserPort->mp_SigBit;
        Res = Wait( RMask | IMask | AmigaGuideBit );
        if( Res & RMask ) {
            CheckRexx();
        }
        if( Res & AmigaGuideBit ) {
            HelpMsg();
        }
        if( !(Res & IMask ) )   continue;

        while( Msg = (struct IntuiMessage *)GetMsg( Win->UserPort ) ) {
TopOfLoop :
            switch( Msg->Class ) {
            case MENUHELP :
                for( i = 0; Lookup[i].Node; i++ ) {
                    if( Lookup[i].Command == Msg->Code ) {
                        DoHelp( i );
                        break;
                    }
                }
                break;

            case MENUPICK :
                RestorePalette();
                PaintCancel( 1 );

                /* Collect all of the menu picks */
                NumMenu = 0;
                CurrMenu = Msg->Code;
                while( CurrMenu != MENUNULL ) {
                    MenuPicks[NumMenu++] = CurrMenu;
                    Menu = ItemAddress( MenuBar, CurrMenu );
                    CurrMenu = Menu->NextSelect;
                }
                ReplyMsg( (void *)Msg );
                Msg = 0;

                /* Execute them */
                for( i = 0; i < NumMenu; i++ ) {
                    CurrMenu = MenuPicks[i];
                    if( HandleMenu( CurrMenu ) ) {
                        Done = 1;
                    }
                }
                if( PaintCmd == PAINT_BRUSH )   PaintCursor( CURS_PAINT );
                break;

            case MENUVERIFY :
                SavePalette();
                PaintCancel( 1 );
                if( PaintCmd == PAINT_BRUSH )   PaintCursor( CURS_PAINT );
                break;

            case RAWKEY :
                if( Msg->Code == HELPKEY ) {
                    n = IconHelp(  Msg->MouseX, Msg->MouseY );
                    for( i = 0; Lookup[i].Node; i++ ) {
                        if( Lookup[i].Command == n ) {
                            DoHelp( i );
                            break;
                        }
                    }
                    break;
                }
                PaintCancel( 0 );
                if( HandleKey( Msg ) ) {
                    NeedRefresh = 1;
                }
                if( PaintCmd == PAINT_BRUSH )   PaintCursor( CURS_PAINT );
                break;

            case MOUSEBUTTONS :
            case MOUSEMOVE :
                if( CheckIcons( Msg ) ) {
                    NeedRefresh = 1;
                }
                break;

            default :
                PaintCancel( 1 );
                if( PaintCmd == PAINT_BRUSH )   PaintCursor( CURS_PAINT );
                break;
            }

            if( Msg )   ReplyMsg( (void *)Msg );

            if( NeedRefresh && !Done ) {
                NeedRefresh = 0;
                PrevCursor = PaintCursor( CURS_NONE );
                Msg = Refresh();
                PaintRefresh();
                (void)PaintCursor( PrevCursor );
                if( PaintCmd == PAINT_BRUSH )   PaintCursor( CURS_PAINT );
                if( Msg )       goto TopOfLoop;
            }
        }
    }
}


int TermInterface( void )
{
    TermHelp();
    if( !CloseDisplay() )       return 0;
    if( MenuBar ) {
        DeleteStrip( MenuBar );
        MenuBar = 0;
    }
    if( IconBase ) CloseLibrary( (void *)IconBase );
    IconBase = 0;
    return 1;
}


static int DispParm( long *av, char *s )
{
    if( GetResolution() <= 0 )  return 0;
    if( !FixScreen() )          return 0;
    av[0] = CurrBrowse;
    return 1;
}


static int FileParm( long *av, char *s )
{
    static char
        File[256],
        Dir[256];
    char
        *strrchr(),
        *Base,
        *Path;
    int
        n;

    /* Split the path up into Dir and File components */
    Path = (char *)av[1];
    Base = strrchr( Path, '/' );
    if( !Base ) {
        Base = strrchr( Path, ':' );
    }
    if( Base ) {
        strncpy( File, Base + 1, 255 );
        File[255] = 0;
        n = Base - Path;
        if(     (*Base == ':') ||       /* foo:file */
                (Base == Path) ||       /* /file */
                (Base[-1] == '/') ||    /* foo//file */
                (Base[-1] == ':') )     /* foo:/file */
        {
            /* Copy one more character to get the parent */
            n++;
        }
        if( n > 255 )   n = 255;
        strncpy( Dir, Path, n );
        Dir[n] = 0;
    }
    else {
        strncpy( File, Path, 255 );
        File[255] = 0;
        Dir[0] = 0;
    }

    if( !GetFileName( Dir, File, s, DoSave ) )  return 0;
    strcpy( Path, Dir );
    n = strlen( Path );
    if( n && (Path[n-1] != '/') && (Path[n-1] != ':') ) {
        strcat( Path, "/" );
    }
    strcat( Path, File );
    av[1] = (long)Path;

    return 1;
}

static int NullParm( long *av, char *s )
{
    return 1;
}

static int ImageParm( long *av, char *s )
{
    /* TBD */
    return 0;
}

static int FiltParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 68 },
            { 128,  4,  64, 12, G_HVAL_1, "Width:", 0, 3, 15 },
            { 128, 20,  64, 12, G_HVAL_1, "Height:", 0, 3, 15 },
            { 128, 36,  64, 12, G_HVAL_1, "Repeat:", 0, 3, 15 },
            {  32, 52,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 52,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[3].IVal = av[1];
    GList[1].IVal = av[2];
    GList[2].IVal = av[3];

    if( !GetRequest( GList, 6 ) )       return 0;

    av[1] = GList[3].IVal;
    av[2] = GList[1].IVal;
    av[3] = GList[2].IVal;
    return 1;
}

static int BlurParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_STRING|S_SELECTED, "Radius:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].PVal = (char *)av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = (long)GList[1].PVal;
    return 1;
}

static int RepParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "Repeat:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}

static int SharpParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "Factor:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}

static int EdgeParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "Thresh:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}

static int StripParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "# of Bits:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}


#if 0
static int CustParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            { 10, 10, 240, 132 },
            {  4,  4,  40, 12, G_INTEGER },
            { 52,  4,  40, 12, G_INTEGER },
            {100,  4,  40, 12, G_INTEGER },
            {148,  4,  40, 12, G_INTEGER },
            {196,  4,  40, 12, G_INTEGER },
            {  4, 20,  40, 12, G_INTEGER },
            { 52, 20,  40, 12, G_INTEGER },
            {100, 20,  40, 12, G_INTEGER },
            {148, 20,  40, 12, G_INTEGER },
            {196, 20,  40, 12, G_INTEGER },
            {  4, 36,  40, 12, G_INTEGER },
            { 52, 36,  40, 12, G_INTEGER },
            {100, 36,  40, 12, G_INTEGER },
            {148, 36,  40, 12, G_INTEGER },
            {196, 36,  40, 12, G_INTEGER },
            {  4, 52,  40, 12, G_INTEGER },
            { 52, 52,  40, 12, G_INTEGER },
            {100, 52,  40, 12, G_INTEGER },
            {148, 52,  40, 12, G_INTEGER },
            {196, 52,  40, 12, G_INTEGER },
            {  4, 68,  40, 12, G_INTEGER },
            { 52, 68,  40, 12, G_INTEGER },
            {100, 68,  40, 12, G_INTEGER },
            {148, 68,  40, 12, G_INTEGER },
            {196, 68,  40, 12, G_INTEGER },
            {128, 84,  40, 12, G_INTEGER, "Divisor:" },
            {128,100,  40, 12, G_INTEGER, "Offset:" },
            { 32,116,  64, 12, G_BUTTON|M_OK, "OK" },
            {160,116,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    int
        ok,
        i, j,
        ww, hh,
        w, h;

    GList[0].Label = s;
    GList[26].IVal = av[4];
    GList[27].IVal = av[3];
    w = av[1]; h = av[2];
    ww = (5 - w);       hh = (5 - h);
    ww = ww - ww/2;     hh = hh - hh/2;
    for( i = 0; i < h; i++ ) {
        for( j = 0; j < w; j++ ) {
            GList[(hh+i)*5+ww+j+1].IVal = av[w*i+j+5];
        }
    }

    if( !GetRequest( GList, 30 ) ) {
        return 0;
    }

    /* Check to see if its less than a 5x5 */
    ok = 1;
    for( i = 0; i < 5; i++ ) {
        if( GList[i+1].IVal )   { ok = 0; break; }
    }
    if( ok ) {
        /* Could be a Nx4... */
        for( i = 0; i < 5; i++ ) {
            if( GList[i+21].IVal )      { ok = 0; break; }
        }
        if( ok ) {
            /* Could be a Nx3... */
            for( i = 0; i < 5; i++ ) {
                if( GList[i+6].IVal )   { ok = 0; break; }
            }
            if( ok ) {
                /* Could be a Nx2... */
                for( i = 0; i < 5; i++ ) {
                    if( GList[i+16].IVal )      { ok = 0; break; }
                }
                if( ok ) {
                    /* An Nx1! */
                    h = 1;
                }
                else {
                    h = 2;
                }
            }
            else {
                h = 3;
            }
        }
        else {
            /* Must be a Nx4 */
            h = 4;
        }
    }
    else {
        /* Must be a Nx5 */
        h = 5;
    }

    ok = 1;
    for( i = 0; i < 25; i += 5 ) {
        if( GList[i+1].IVal )   { ok = 0; break; }
    }
    if( ok ) {
        /* Could be a 4xN... */
        for( i = 0; i < 25; i += 5 ) {
            if( GList[i+5].IVal )       { ok = 0; break; }
        }
        if( ok ) {
            /* Could be a 3xN... */
            for( i = 0; i < 25; i += 5 ) {
                if( GList[i+2].IVal )   { ok = 0; break; }
            }
            if( ok ) {
                /* Could be a 2xN... */
                for( i = 0; i < 25; i += 5 ) {
                    if( GList[i+4].IVal )       { ok = 0; break; }
                }
                if( ok ) {
                    /* A 1xN! */
                    w = 1;
                }
                else {
                    w = 2;
                }
            }
            else {
                w = 3;
            }
        }
        else {
            /* Must be a 4xN */
            w = 4;
        }
    }
    else {
        /* Must be a 5xN */
        w = 5;
    }

    /* Copy the info into the array */
    av[1] = w; av[2] = h;
    av[4] = GList[26].IVal;
    if( av[4] == 0 )    av[4] = 1;
    av[3] = GList[27].IVal;
    ww = (5 - w);       hh = (5 - h);
    ww = ww - ww/2;     hh = hh - hh/2;
    for( i = 0; i < h; i++ ) {
        for( j = 0; j < w; j++ ) {
            av[w*i+j+5] = GList[(hh+i)*5+ww+j+1].IVal;
        }
    }

    return 1;
}
#endif


static int RegParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "Difference:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}


static int MagParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 52 },
            { 124,  4,  48, 12, G_INTEGER|S_SELECTED, "X Scale:" },
            { 124, 20,  48, 12, G_INTEGER, "Y Scale:" },
            {  32, 36,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 36,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];
    GList[2].IVal = av[2];

    if( !GetRequest( GList, 5 ) )       return 0;

    av[1] = GList[1].IVal;
    av[2] = GList[2].IVal;
    if( (av[1] < 1) || (av[2] < 1) )    return 0;
    return 1;
}


static int
    OrigW, OrigH;

static void ScaleCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    float
        Pct;
    char
        *s, *Buff;

    switch( Which ) {
    case 1 :    /* Width */
        if( GList[1].IVal < 1 ) {
            GList[1].IVal = OrigW;
            strcpy( (char *)GList[3].PVal, "100" );
            ModifyGad( GList, 1 );
            ModifyGad( GList, 3 );
        }
        else {
            Pct = 100.0 * ((float)GList[1].IVal)/(float)OrigW;
            Buff = GList[3].PVal;
            sprintf( Buff, "%-8.2f", Pct );
            s = strchr( Buff, ' ' );
            if( s ) *s = 0;
            ModifyGad( GList, 3 );
            
        }
        break;
    case 2 :    /* Height */
        if( GList[2].IVal < 1 ) {
            GList[2].IVal = OrigH;
            strcpy( (char *)GList[4].PVal, "100" );
            ModifyGad( GList, 2 );
            ModifyGad( GList, 4 );
        }
        else {
            Pct = 100.0 * ((float)GList[2].IVal)/(float)OrigH;
            Buff = GList[4].PVal;
            sprintf( Buff, "%-8.2f", Pct );
            s = strchr( Buff, ' ' );
            if( s ) *s = 0;
            ModifyGad( GList, 4 );
            
        }
        break;
    case 3 :    /* W % */
        Buff = GList[3].PVal;
        Pct = atof( Buff ) / 100.0;
        if( Pct < 0.005 ) {
            GList[1].IVal = OrigW;
            strcpy( (char *)GList[3].PVal, "100" );
            ModifyGad( GList, 1 );
            ModifyGad( GList, 3 );
        }
        else {
            GList[1].IVal = Pct * OrigW + 0.5;
            ModifyGad( GList, 1 );
            
        }
        break;
    case 4 :    /* H % */
        Buff = GList[4].PVal;
        Pct = atof( Buff ) / 100.0;
        if( Pct < 0.005 ) {
            GList[2].IVal = OrigH;
            strcpy( (char *)GList[4].PVal, "100" );
            ModifyGad( GList, 2 );
            ModifyGad( GList, 4 );
        }
        else {
            GList[2].IVal = Pct * OrigH + 0.5;
            ModifyGad( GList, 2 );
            
        }
        break;
    }
}


static int ScaleParm( long *av, char *s )
{
    int
        w, h;
    static char
        XBuff[12], YBuff[12];
    ReqGadget
        GList[] = {
            {  50, 50, 260, 52 },
            {  72,  4,  48, 12, G_INTEGER|C_RELEASE, "Width:", ScaleCB },
            {  72, 20,  48, 12, G_INTEGER|C_RELEASE, "Height:", ScaleCB },
            { 160,  4,  72, 12, G_STRING|C_RELEASE|L_RIGHT, "%",ScaleCB,
                                0,10, XBuff },
            { 160, 20,  72, 12, G_STRING|C_RELEASE|L_RIGHT, "%",ScaleCB,
                                0,10, YBuff },
            {  32, 36,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 36,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = OrigW = Img->Width;
    GList[2].IVal = OrigH = Img->Height;
    strcpy( XBuff, "100" );
    strcpy( YBuff, "100" );

    if( !GetRequest( GList, 7 ) )       return 0;

    w = GList[1].IVal;
    h = GList[2].IVal;
    if( !(Img->Width % w) && !(Img->Height%h) ) {
        av[0] = CMD_SHRINK;
        av[1] = Img->Width / w;
        av[2] = Img->Height / h;
    }
    else {
        av[0] = CMD_SCALE;
        av[1] = w;
        av[2] = h;
    }
    return 1;
}

static int AmtParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "Amount:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}

static int GamParm( long *av, char *s )
{
    static char
        IBuff[16];
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  56, 12, G_STRING|S_SELECTED, "Amount:", 0, 0,
                                        15, IBuff },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    strcpy( IBuff, (char *)av[1] );

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = (long)IBuff;
    return 1;
}

static int IndexParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 128,  4,  48, 12, G_INTEGER|S_SELECTED, "# of colors:" },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    GList[1].IVal = av[1];

    if( !GetRequest( GList, 4 ) )       return 0;

    av[1] = GList[1].IVal;
    return 1;
}

static int MonoParm( long *av, char *s )
{
    int
        i;
    static char
        *Cycle[] = {
            "Less than",
            "Less or equal",
            "Equal to",
            "Greater or equal",
            "Greater than",
            "Not equal to",
            0
        };
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            { 180,  4,  48, 12, G_INTEGER|S_SELECTED },
            {   4,  4, 160, 12, G_CYCLE, 0, 0, 3, 0, Cycle },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;
    s = (char *)av[2];
    i = atoi(s);
    GList[1].IVal = i;

    if( !GetRequest( GList, 5 ) )       return 0;

    sprintf( s, "%d", GList[1].IVal );

    switch( GList[2].IVal ) {
    case 0 :    s = "<";        break;
    case 1 :    s = "<=";       break;
    case 2 :    s = "=";        break;
    case 3 :    s = ">=";       break;
    case 4 :    s = ">";        break;
    case 5 :    s = "<>";       break;
    }
    av[1] = (long)s;

    return 1;
}

static char
    TraceBuff[PATHLEN];
static long
    Outline[] = {CMD_OUTLINE,(long)TraceBuff};

static void FileCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    DoSave = 1;
    if( FileParm( Outline, "Destination:" ) ) {
        ModifyGad( GList, 2 );
    }
}


static void ButtonCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    float
        Val,
        Inc;
    char
        *t, *Ptr;
    int
        Gad;

    switch( Which ) {
    case 12 : Inc = -0.5; Gad =  8; break;
    case 13 : Inc =  0.5; Gad =  8; break;
    case 14 : Inc = -0.5; Gad =  9; break;
    case 15 : Inc =  0.5; Gad =  9; break;
    case 16 : Inc =   -5; Gad = 10; break;
    case 17 : Inc =    5; Gad = 10; break;
    case 18 : Inc = -0.5; Gad = 11; break;
    case 19 : Inc =  0.5; Gad = 11; break;
    }

    Ptr = (char *)GList[Gad].PVal;
    Val = atof(Ptr) + Inc;
    if( Val < 0.0 )     Val = 0.0;

    sprintf( Ptr, "%-7.5g", Val );
    t = strchr( Ptr, ' ' );     if( t ) *t = 0;

    ModifyGad( GList, Gad );
}


static void ToggleCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
#if 0
    if( GList[3].Flags & S_SELECTED ) {
        if( GList[5].Flags & S_SELECTED ) {
            /* Objects and lines implies holes (for now; TBD) */
            GList[4].Flags |= S_SELECTED;
            ModifyGad( GList, 4 );
        }
    }
    else {
#else
    if( !(GList[3].Flags & S_SELECTED) ) {
#endif
        /* Not objects implies not holes */
        GList[4].Flags &= ~S_SELECTED;
        ModifyGad( GList, 4 );

        if( !(GList[5].Flags & S_SELECTED) ) {
            if( Which == 3 ) {
                /* Just toggled off objects; turn on lines */
                GList[5].Flags |= S_SELECTED;
                ModifyGad( GList, 5 );
            }
            else if( Which == 5 ) {
                /* Just toggled off lines; turn on objects */
                GList[3].Flags |= S_SELECTED;
                ModifyGad( GList, 3 );
            }
        }
    }
}


static int TraceParm( long *av, char *s )
{
    static char
        *SmoothVals[] = { "None", "Lines", "Curves", 0 },
        *OutVals[] = { "IFF-DR2D", "AI EPS", 0 },
        OptBuff[80], TrueStr[] = "True", FalseStr[] = "False",
        ABuff[9] = "2.0", BBuff[9] = "2.0", CBuff[9] = "60",
        EBuff[9] = "1.0";
    static long
        TraceOpts[] = {
            CMD_TRACEOPTS,
            (long)OptBuff,
        };
    ReqGadget
        GList[] = {
            {   4,  4, 310,172, 0, "AutoTrace" },
            {  12,  5,  44, 12, G_BUTTON|C_RELEASE, "File", FileCB },
            {  64,  5, 240, 12, G_STRING|S_SELECTED, 0, 0, 0,
                        PATHLEN, TraceBuff },

            {   8, 33,  16, 12, G_TOGGLE|C_RELEASE, "Objects", ToggleCB },
            {   8, 45,  16, 12, G_TOGGLE|C_RELEASE, "Holes", ToggleCB },
            {   8, 57,  16, 12, G_TOGGLE|C_RELEASE, "Lines", ToggleCB },

            { 120, 33,  12, 36, G_RADIO, 0,  0, 0, 3, SmoothVals },
            { 212, 33,  12, 36, G_RADIO, 0,  0, 0, 2, OutVals },

            { 116, 85,  60, 12, G_STRING, "Line fit:", 0, 0, 8, ABuff },
            { 116,101,  60, 12, G_STRING, "Curve fit:", 0, 0, 8, BBuff },
            { 116,117,  60, 12, G_STRING, "Break angle:", 0, 0, 8, CBuff },
            { 116,133,  60, 12, G_STRING, "Min size:", 0, 0, 8, EBuff },

            { 184, 85,  24, 12, G_BUTTON|C_RELEASE, "-", ButtonCB },
            { 212, 85,  24, 12, G_BUTTON|C_RELEASE, "+", ButtonCB },
            { 184,101,  24, 12, G_BUTTON|C_RELEASE, "-", ButtonCB },
            { 212,101,  24, 12, G_BUTTON|C_RELEASE, "+", ButtonCB },
            { 184,117,  24, 12, G_BUTTON|C_RELEASE, "-", ButtonCB },
            { 212,117,  24, 12, G_BUTTON|C_RELEASE, "+", ButtonCB },
            { 184,133,  24, 12, G_BUTTON|C_RELEASE, "-", ButtonCB },
            { 212,133,  24, 12, G_BUTTON|C_RELEASE, "+", ButtonCB },

            { 212, 64,  16, 12, G_TOGGLE|S_SELECTED, "Preview" },

            {  56,157,  64, 12, G_BUTTON|M_OK, "OK" },
            { 208,157,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },

            {   8, 21,  64, 12, G_LABEL, "Trace:" },
            { 120, 21,  64, 12, G_LABEL, "Smoothing:" },
            { 212, 21,  64, 12, G_LABEL, "Output:" },
        };
    char
        *t;

    sprintf( ABuff, "%-7.5g", LineFit );
    sprintf( BBuff, "%-7.5g", CurveFit );
    sprintf( CBuff, "%-7.5g", BreakAngle );
    sprintf( EBuff, "%-7.5g", MinObjSize );
    t = strchr( ABuff, ' ' ); if( t ) *t = 0;
    t = strchr( BBuff, ' ' ); if( t ) *t = 0;
    t = strchr( CBuff, ' ' ); if( t ) *t = 0;
    t = strchr( EBuff, ' ' ); if( t ) *t = 0;

    if( TraceObjs )     GList[3].Flags |= S_SELECTED;
    else                GList[3].Flags &= ~S_SELECTED;

    if( TraceHoles )    GList[4].Flags |= S_SELECTED;
    else                GList[4].Flags &= ~S_SELECTED;

    if( TraceLines )    GList[5].Flags |= S_SELECTED;
    else                GList[5].Flags &= ~S_SELECTED;

    GList[6].IVal = Smoothing;

    if( !GetRequest( GList, 26 ) )      return 0;

    s = (GList[3].Flags & S_SELECTED) ? TrueStr : FalseStr;
    sprintf( OptBuff, "TraceObjs=%s", s );
    (void)Interp( 2, TraceOpts );

    s = (GList[4].Flags & S_SELECTED) ? TrueStr : FalseStr;
    sprintf( OptBuff, "TraceHoles=%s", s );
    (void)Interp( 2, TraceOpts );

    s = (GList[5].Flags & S_SELECTED) ? TrueStr : FalseStr;
    sprintf( OptBuff, "TraceLines=%s", s );
    (void)Interp( 2, TraceOpts );

    sprintf( OptBuff, "Smoothing=%s", SmoothVals[GList[6].IVal] );
    (void)Interp( 2, TraceOpts );

    if( GList[7].IVal ) s = "EPS";
    else                s = "DR2D";
    sprintf( OptBuff, "Output=%s", s );
    (void)Interp( 2, TraceOpts );

    sprintf( OptBuff, "LineFit=%s", (char *)GList[8].PVal );
    (void)Interp( 2, TraceOpts );

    sprintf( OptBuff, "CurveFit=%s", (char *)GList[9].PVal );
    (void)Interp( 2, TraceOpts );

    sprintf( OptBuff, "BreakAngle=%s", (char *)GList[10].PVal );
    (void)Interp( 2, TraceOpts );

    sprintf( OptBuff, "MinSize=%s", (char *)GList[11].PVal );
    (void)Interp( 2, TraceOpts );

    s = (GList[20].Flags & S_SELECTED) ? TrueStr : FalseStr;
    sprintf( OptBuff, "Preview=%s", s );
    (void)Interp( 2, TraceOpts );

    if( *TraceBuff ) {
        (void)Interp( 2, Outline );
        AllDone();
    }

    return 0;
}


static int EnableParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 68 },
            {  96,  4,  64, 12, G_TOGGLE|S_SELECTED, "Red" },
            {  96, 20,  64, 12, G_TOGGLE|S_SELECTED, "Green" },
            {  96, 36,  64, 12, G_TOGGLE|S_SELECTED, "Blue" },
            {  32, 52,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 52,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    av[1] = Img->Enable0;
    av[2] = Img->Enable1;
    av[3] = Img->Enable2;

    if( av[1] ) GList[1].Flags |= S_SELECTED;
    else        GList[1].Flags &= ~S_SELECTED;
    if( av[2] ) GList[2].Flags |= S_SELECTED;
    else        GList[2].Flags &= ~S_SELECTED;
    if( av[3] ) GList[3].Flags |= S_SELECTED;
    else        GList[3].Flags &= ~S_SELECTED;

    if( !GetRequest( GList, 6 ) )       return 0;

    av[1] = (GList[1].Flags & S_SELECTED) != 0;
    av[2] = (GList[2].Flags & S_SELECTED) != 0;
    av[3] = (GList[3].Flags & S_SELECTED) != 0;
    return 1;
}

static int BGParm( long *av, char *s )
{
    static char
        *Cycle[] = {
            "Current",
            "Darkest",
            "Brightest",
            "Most",
            "None",
            0
        },
        SBuff[80];
    ReqGadget
        GList[] = {
            {  50, 50, 260, 36 },
            {  80,  4, 112, 12, G_CYCLE, 0, 0, 0, 0, Cycle },
            {  32, 20,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 20,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[0].Label = s;

    s = (char *)av[1];
    if( stricmp( s, "darkest" ) == 0 ) {
        GList[1].IVal = 1;
    }
    else if( stricmp( s, "brightest" ) == 0 ) {
        GList[1].IVal = 2;
    }
    else if( stricmp( s, "most" ) == 0 ) {
        GList[1].IVal = 3;
    }
    else if( stricmp( s, "none" ) == 0 ) {
        GList[1].IVal = 4;
    }
    else {
        GList[1].IVal = 0;
    }

    if( !GetRequest( GList, 4 ) )       return 0;

    if( GList[1].IVal == 0 ) {
        if( Img->ImageType == IMG_RGB ) {
            sprintf( SBuff, "%d,%d,%d",PaintColor0,PaintColor1,PaintColor2);
        }
        else {
            sprintf( SBuff, "%d", PaintColor0 );
        }
        av[1] = (long)SBuff;
    }
    else {
        av[1] = (long)Cycle[GList[1].IVal];
    }
    return 1;
}

static int PrefsParm( long *av, char *s )
{
    ReqGadget
        GList[] = {
            {  50, 66, 260, 68, 0, "Preferences" },
            {  90,  4, 112, 12, G_TOGGLE|S_SELECTED, "Color" },
            {  90, 20,  48, 12, G_TOGGLE|S_SELECTED, "Dither" },
            {  90, 36,  48, 12, G_TOGGLE, "Undo" },
            {  32, 52,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 52,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    if( HamMode ) {
        GList[1].Flags |= M_DISABLED;
        GList[1].Flags |= S_SELECTED;
    }
    else if(    (GrayDepth <= 2) &&
                (!Img->CmapSize || (Img->CmapSize > (1<<GrayDepth))) )
    {
        CurrBrowse = CMD_SHOWGREY;
        GList[1].Flags |= M_DISABLED;
        GList[1].Flags &= ~S_SELECTED;
    }
    else if( CurrBrowse == CMD_SHOWCOLOR ) {
        GList[1].Flags &= ~M_DISABLED;
        GList[1].Flags |= S_SELECTED;
    }
    else {
        GList[1].Flags &= ~M_DISABLED;
        GList[1].Flags &= ~S_SELECTED;
    }

    if( DoDither ) {
        GList[2].Flags |= S_SELECTED;
    }
    else {
        GList[2].Flags &= ~S_SELECTED;
    }

    if( UndoEnabled ) {
        GList[3].Flags |= S_SELECTED;
    }
    else {
        GList[3].Flags &= ~S_SELECTED;
    }

    if( !GetRequest( GList, 6 ) )       return 0;

    if( GList[1].Flags & S_SELECTED ) {
        av[0] = CurrBrowse = CMD_SHOWCOLOR;
    }
    else {
        av[0] = CurrBrowse = CMD_SHOWGREY;
    }

    if( GList[2].Flags & S_SELECTED ) {
        DoDither = 1;
    }
    else {
        DoDither = 0;
    }

    if( GList[3].Flags & S_SELECTED ) {
        if( !UndoEnabled ) {
            UndoEnabled = 1;
            UndoEnabled = OpenUndo();
        }
    }
    else {
        if( UndoEnabled ) {
            CloseUndo();
            UndoEnabled = 0;
        }
    }

    return 1;
}

#include "about.h"

void DrawAbout( int Event,
                ReqGadget *GList, int which,
                int x, int y )
{
    struct Window
        *Win;
    struct Image
        Img;

    Img.LeftEdge = Img.TopEdge = 0;
    Img.Width = about_W;
    Img.Height = about_H;
    Img.Depth = 1;
    Img.ImageData = about_bits;
    Img.PlanePick = 1;
    Img.PlaneOnOff = 0;
    Img.NextImage = 0;

    Win = GetGadWin( GList );
    DrawImage( Win->RPort, &Img, 6, MyIntScr->BarHeight + 2 );
    ModifyGad( GList, 1 );
    ModifyGad( GList, 2 );
    ModifyGad( GList, 3 );
}

void ShowAbout( void )
{
    unsigned long
        chip_avail,
        fast_avail;
    static char
        ChipStr[30],
        FastStr[30],
        TotStr[30];

    static ReqGadget
        GList[] = {
            { 40,  0, 218,184, C_REDRAW, "About StylusTracer\256", DrawAbout },
            { 70,124,  80, 12, G_LABEL, ChipStr },
            { 70,134,  80, 12, G_LABEL, FastStr },
            { 70,144,  80, 12, G_LABEL, TotStr },
        };

    chip_avail = AvailMem( MEMF_CHIP );
    fast_avail = AvailMem( MEMF_FAST );
    sprintf( ChipStr, "%10ld", chip_avail );
    sprintf( FastStr, "%10ld", fast_avail );
    sprintf( TotStr,  "%10ld", chip_avail+fast_avail );

    (void)GetRequest( GList, 4 );
}


int HandleMenu( long Cmd )
{
    static int
        RexxInit = 0;
    static char
        BlurBuff[16] = "1.5",
        RexxBuff[PATHLEN];
    static long
        Load[] = {CMD_LOAD, (long)NameBuff},
        Save[] = {CMD_SAVE, (long)NameBuff},
        Close[] = {CMD_CLOSE},
        Undo[] = {CMD_UNDO},
        Quit[] = {CMD_QUIT},
        AvgSmooth[] = {CMD_AVGSMOOTH, 1, 3, 3},
        MedSmooth[] = {CMD_MEDSMOOTH, 1, 3, 3},
        BlurSmooth[] = {CMD_BLUR, (long)BlurBuff },
        GradSmooth[] = {CMD_GRADSMOOTH, 1},
        RegSmooth[] = {CMD_REGSMOOTH, 1},
        MinSmooth[] = {CMD_MINSMOOTH, 1, 3, 3},
        MaxSmooth[] = {CMD_MAXSMOOTH, 1, 3, 3},
        Sharpen[] = {CMD_SHARPEN, 1},
        Edges[] = {CMD_EDGES,32},
        Thin[] = {CMD_THIN, 1},
        RemoveIsolated[] = {CMD_REMOVEISOLATED},
        Strip[] = {CMD_STRIP,1},
        RegGrow[] = {CMD_REGGROW,15},
        Scale[] = {CMD_SCALE,640,400},
        Invert[] = {CMD_INVERT},
        Brightness[] = {CMD_BRIGHTNESS,32},
        Contrast[] = {CMD_CONTRAST,32},
        Gamma[] = {CMD_GAMMA,(long)"2.2"},
        CvtBilevel[] = {CMD_CVTBILEVEL,(long)">=",(long)"127\0    "},
        CvtGrey[] = {CMD_CVTGREY},
        CvtIndexed[] = {CMD_CVTINDEXED,256},
        CvtTrue[] = {CMD_CVTTRUE},
        Enable[] = {CMD_ENABLE,1,1,1},
        Background[] = {CMD_BACKGROUND,(long)"brightest"},
        Display[] = {CMD_SHOWCOLOR},
        Prefs[] = {CMD_SHOWCOLOR},
        Rexxecute[] = {0,(long)RexxBuff};
#define ARGS(av,f,s)    Args=av,NumArgs=sizeof(av)/sizeof(long),OK=f(av,s)
    int
        n, OK, Res,
        NumArgs;
    long
        *Args;

    if( !RexxInit ) {
        (void)strcpy( RexxBuff, SelectPath( "REXX" ) );
        n = strlen( RexxBuff );
        if( n && (RexxBuff[n-1] != ':') && (RexxBuff[n-1] != '/') ) {
            (void)strcat( RexxBuff, "/" );
        }
        RexxInit = 1;
    }

    HelpCmd = 0;
    for( Res = 0; Lookup[Res].Node; Res++ ) {
        if( Cmd == Lookup[Res].Command ) {
            HelpCmd = Res;
            break;
        }
    }

    Res = OK = 0;
    switch( Cmd ) {
    case PROJ_LOAD :
        DoSave = 0;
        ARGS(Load,FileParm,"Load image:");
        break;
    case PROJ_SAVE :
        if( *NameBuff ) {
            ARGS(Save,NullParm,0);
            break;
        }
        /* FALLTHROUGH */
    case PROJ_SAVE_AS :
        DoSave = 1;
        ARGS(Save,FileParm,"Save image:");
        break;
    case PROJ_TRACE :
        ARGS(0,TraceParm,0);
        break;
    case PROJ_CLOSE :
        ARGS(Close,NullParm,0);
        break;
    case PROJ_ABOUT :
        ShowAbout();
        break;
    case PROJ_QUIT :
        ARGS(Quit,NullParm,0);
        break;

    case PROC_UNDO :
        ARGS(Undo,NullParm,0);
        break;
    case PROC_SM_AVG :
        ARGS(AvgSmooth,FiltParm,"Average smooth");
        break;
    case PROC_SM_MED :
        ARGS(MedSmooth,FiltParm,"Median smooth");
        break;
    case PROC_SM_BLUR :
        ARGS(BlurSmooth,BlurParm,"Blur");
        break;
    case PROC_SM_GRAD :
        ARGS(GradSmooth,RepParm,"Gradient smooth");
        break;
    case PROC_SM_REG :
        ARGS(RegSmooth,RepParm,"Region smooth");
        break;
    case PROC_SM_MIN :
        ARGS(MinSmooth,FiltParm,"Minimum smooth");
        break;
    case PROC_SM_MAX :
        ARGS(MaxSmooth,FiltParm,"Maximum smooth");
        break;
    case PROC_MF_GROW :
        ARGS(RegGrow,RegParm,"Posterize");
        break;
    case PROC_MF_PIX :
        ARGS(RemoveIsolated,NullParm,"Remove isolated pixels");
        break;
    case PROC_MF_SHARP :
        ARGS(Sharpen,SharpParm,"Sharpen");
        break;
    case PROC_MF_EDGE :
        ARGS(Edges,EdgeParm,"Edge detect");
        break;
    case PROC_MF_THIN :
        ARGS(Thin,RepParm,"Thin");
        break;
    case PROC_MF_SCALE :
        ARGS(Scale,ScaleParm,"Scale image");
        break;
    case PROC_PT_INV :
        ARGS(Invert,NullParm,"Invert");
        break;
    case PROC_PT_STRIP :
        ARGS(Strip,StripParm,"Strip bits");
        break;
    case PROC_PT_BRT :
        ARGS(Brightness,AmtParm,"Brightness control");
        break;
    case PROC_PT_CONT :
        ARGS(Contrast,AmtParm,"Contrast control");
        break;
    case PROC_PT_GAM :
        ARGS(Gamma,GamParm,"Gamma correct");
        break;
    case PROC_CVT_BILEVEL :
        ARGS(CvtBilevel,MonoParm,"Convert to black+white");
        break;
    case PROC_CVT_GRAY :
        ARGS(CvtGrey,NullParm,"Convert to gray");
        break;
    case PROC_CVT_INDEX :
        ARGS(CvtIndexed,IndexParm,"Convert to indexed");
        break;
    case PROC_CVT_RGB :
        ARGS(CvtTrue,NullParm,"Convert to full color");
        break;

    case MISC_HELP :
        DoHelp( 0 );
        return 0;

    case MISC_ACTIVE :
        ARGS(Enable,EnableParm,"Enable channels");
        break;
    case MISC_BG :
        ARGS(Background,BGParm,"Select background");
        break;
    case MISC_SCREENMODES :
        ARGS(Display,DispParm,0);
        NeedRefresh = 1;
        break;
    case MISC_DISPLAYPREFS :
        ARGS(Prefs,PrefsParm,0);
        NeedRefresh = 1;
        break;
    case MISC_SAVESETTINGS :
        SaveSettings();
        return 0;
    default :
        if( MENUNUM(Cmd) != 3 ) break;
        /* User menu processing */
        Cmd = ITEMNUM(Cmd);
        if( Cmd && (Cmd <= NumUser) ) {
            CallRexx( UserMenu[2*Cmd+1] );
        }
        else if( !Cmd ) {
            /* Rexxecute */
            DoSave = 0;
            OK = FileParm( Rexxecute, "Rexxecute:" );
            if( !OK )   return 0;
            CallRexx( RexxBuff );
        }
        return 0;
    }

    if( !OK )   return 0;

    (void)Interp( NumArgs, Args );

    NeedRefresh = 1;
    AllDone();

    return Quitting;
}


static struct Gadget
    *FirstGad, *LastGad;
static APTR
    VisualInfo;
static struct TextAttr
    MyFont = { "topaz.font", 8, 0, 0 };
static struct NewGadget
    NewGad = {
        24, 40, 64, 12,
        "CANCEL",
        &MyFont,
        0,
        PLACETEXT_IN,
        0,
        0,
    };

static struct NewWindow
    NewWin = {
        100, 100, 160, 64,
        0, 1,
        GADGETUP,
        NOCAREREFRESH|WINDOWDRAG,
        0, 0, 0, 0, 0, ~0, ~0, 0xFFFF, 0xFFFF, CUSTOMSCREEN,
    };


static struct Window
    *PctWin;
static char
    MsgBuff[256];
static struct IntuiText
    MsgTxt = {1, 0, JAM2, 0, 0, 0, MsgBuff, 0 };
static long
    Aborted = 0,
    NumSoFar,
    NumTot;
extern int
    ServerMode;

void NumToDo( char *What, int Type, Image *Img, int Num )
{
    if( ServerMode )    return;

    SavePalette();
    if( PctWin ) {
        SetWindowTitles( PctWin, What, (char *)0 );
    }
    else {
        if( !Scr )      return;
        VisualInfo = GetVisualInfo( Scr, TAG_END );
        if( !VisualInfo )       return;
        NewGad.ng_VisualInfo = VisualInfo;
        LastGad = CreateContext( &FirstGad );
        LastGad = CreateGadget( BUTTON_KIND, LastGad, &NewGad, TAG_END );
        NewWin.FirstGadget = FirstGad;
        if( !FirstGad ) return;
        NewWin.Title = What;
        NewWin.Screen = Scr;
        PctWin = OpenWindow( &NewWin );
        if( !PctWin )   return;
    }
    NumSoFar = -1;
    if( IS_TRUE(Type) ) {
        Num *= (Img->Enable0+Img->Enable1+Img->Enable2);
    }
    Aborted = 0;
    NumTot = Num;
}


int RowDone( void )
{
    long
        Class,
        p1, p2;
    struct IntuiMessage
        *Msg;

    if( ServerMode )    return 1;
    if( !PctWin )       return 0;

    while( Msg = GT_GetIMsg( PctWin->UserPort ) ) {
        Class = Msg->Class;
        GT_ReplyIMsg( Msg );
        if( Class == GADGETUP ) {
            Aborted = 1;
        }
    }

    if( Aborted ) { AllDone(); return 0; }

    p1 = (100 * NumSoFar) / NumTot;
    NumSoFar++;
    p2 = (100 * NumSoFar) / NumTot;

    if( p1 != p2 ) {
        sprintf( MsgBuff, "%3d percent done", p2 );
        PrintIText( PctWin->RPort, &MsgTxt,
                        PctWin->BorderLeft+2,PctWin->BorderTop+8 );
    }
    return 1;
}


void AllDone( void )
{
    if( ServerMode )    return;
    NumSoFar = -1;
    RestorePalette();
    if( PctWin )        CloseWindow( PctWin );
    PctWin = 0;
    if( FirstGad )      FreeGadgets( FirstGad );
    FirstGad = LastGad = 0;
    if( VisualInfo )    FreeVisualInfo( VisualInfo );
    VisualInfo = 0;
}


void UpdateImage( Image *Img )
{
    if( ServerMode )    return;

    /* Always do this for UpdateImage() */
    TermBrowse();

    if( !Win ) {
        return;
    }
    if( !Img ) {
        EnableMenus( IMG_UNDEF );
    }
    else {
        EnableMenus( Img->ImageType );
    }
    (void)InitBrowse( Img, CurrBrowse );
    NeedRefresh = 1;
}

/*** EOF interface.c ***/

