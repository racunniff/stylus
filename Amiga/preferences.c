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

/* TBD: In globals.h */
extern int
    MaxDepth;

void GetPrefStruct( PrefStruct *Prefs )
{
    Prefs->ScreenMode = ScreenMode;
    Prefs->Width = ScreenWidth;
    Prefs->Height = ScreenHeight;
    Prefs->Depth = ScreenPlanes;
    Prefs->Overscan = ScreenOScan;
    Prefs->AutoScroll = ScreenScroll;
    Prefs->Shades = ScreenShades;
    Prefs->Depth = Depth;
    Prefs->UseWB = UseWorkBench;
    Prefs->Dither = DoDither;
    Prefs->Toolbox = !!GadWindow;
    Prefs->Coords = !!CoordWindow;
    Prefs->Status = !!StatusWindow;
    Prefs->Mono = Monochrome;
    Prefs->UndoDepth = UndoStackDepth;
    Prefs->FreehandTol = Closeness;
    Prefs->BreakAngle = BreakAngle;
    Prefs->MagnetStr = Gravity;
    Prefs->CurveFlat = SplinePixels;
    Prefs->NumLines = NumInterp;
    Prefs->WYSIWYG = WYSIWYG;
    Prefs->ScaleLines = ScaleLineWeights;
    Prefs->SelectNew = DoSelectNew;
}


void ChangePrefs( void )
{
    PrefStruct
        Prefs;
    int
        x;

    GetPrefStruct( &Prefs );
    x = GetResolution( 0, &Prefs );
    if( x < 0 ) return;
    if( ChangePrefStruct( &Prefs ) ) {
        longjmp( reopen_buf, 1 );
    }
}


int ChangeEditPrefs( void )
{
    PrefStruct
        Prefs;

    GetPrefStruct( &Prefs );
    if( GetEditPrefs( &Prefs ) >= 0 ) {
        return ChangePrefStruct( &Prefs );
    }
    else {
        return 0;
    }
}


int ChangePrefStruct( PrefStruct *Prefs )
{
    int
        GadWasOpen, StatOpen, CoordOpen, i, OldYMag;
    Project
        *Curr;

    Closeness = Prefs->FreehandTol;
    BreakAngle = Prefs->BreakAngle;
    DoSelectNew = Prefs->SelectNew;
    if( Closeness < 0 ) Closeness = 0;
    Gravity = Prefs->MagnetStr;
    UndoStackDepth = Prefs->UndoDepth;
    KillUndos();
    SplinePixels = Prefs->CurveFlat;
    NumInterp = Prefs->NumLines;
    ScaleLineWeights = Prefs->ScaleLines;
    if(         (Prefs->UseWB == UseWorkBench)  &&
                (UseWorkBench ||
                        (Prefs->ScreenMode == ScreenMode) &&
                        (Prefs->Width == ScreenWidth) &&
                        (Prefs->Height == ScreenHeight) &&
                        (Prefs->Depth == Depth) &&
                        (Prefs->Overscan == ScreenOScan) &&
                        (Prefs->AutoScroll == ScreenScroll))    )
    {
        /* They didn't change any screen-changing modes */
        if( Prefs->WYSIWYG != WYSIWYG ) {
            if( WYSIWYG > WYSIWYG_FILL )   TermWYSIWYG();
            WYSIWYG = Prefs->WYSIWYG;
            if( WYSIWYG > WYSIWYG_FILL )   InitWYSIWYG();
        }
        if( !Prefs->Toolbox != !GadWindow ) {
            if( Proj )  ToggleTools();
        }
        if( !Prefs->Coords != !CoordWindow ) {
            if( Proj ) {
                if( CoordWindow )       CloseCoords();
                else                    OpenCoords();
            }
        }
        if( !Prefs->Status != !StatusWindow ) {
            if( Proj ) {
                if( StatusWindow )      CloseStatus();
                else                    OpenStatus( 0 );
            }
        }

        if( Prefs->Mono != Monochrome ) {
            Monochrome = Prefs->Mono;
            InitMapping();
            SetColors();
            if( Prefs->Dither == DoDither ) {
                /* Reset all colors */
                for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
                    if( DoDither ) {
                        if( Curr->MD.FillBits ) {
                            ReDither( Curr );
                        }
                    }
                    FindLineColors(     Curr->LineColors,
                                        Curr->ColorMap,
                                        Curr->NumColors );
                }
            }
        }

        if( Prefs->Dither != DoDither ) {
            /* They changed the dither flags */
            ProjTerm();         /* Free the dither stuff */
            if( DoDither ) {
                for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
                    if( Curr->MD.FillBits ) {
                        FreeMem( Curr->MD.FillBits,
                                Curr->MaxColors*DP_SIZE*Depth*sizeof(short) );
                        Curr->MD.FillBits = 0;
                    }
                }
            }
            DoDither = Prefs->Dither;
            InitColors( MyIntScr, !UseWorkBench );
            ProjInit();
            for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
                if( DoDither ) {
                    Curr->MD.FillBits =
                        (short *)AllocMem(
                                Curr->MaxColors*DP_SIZE*Depth*sizeof(short),
                                           MEMF_CHIP | MEMF_CLEAR );
                    if( Curr->MD.FillBits ) {
                        ReDither( Curr );
                    }
                }
                FindLineColors( Curr->LineColors,
                                Curr->ColorMap,
                                Curr->NumColors );
            }
        }

        UpdateStatus();
        return 0;
    }

    /* They changed the screen resolution! */
    if( !OKToClose() )  return 0;

    OldYMag = YMag;
    if( Proj ) {
        GadWasOpen = Prefs->Toolbox;
        CoordOpen = Prefs->Coords;
        StatOpen = Prefs->Status;
    }
    else {
        GadWasOpen = 1; CoordOpen = StatOpen = 0;
    }
    ClearQueue();
    CloseCoords();
    CloseStatus();
    for( Curr = ProjList; Curr; Curr = Curr->NextProject ){ 
        Curr->MD.X = Curr->MD.MyWindow->LeftEdge;
        Curr->MD.Y = Curr->MD.MyWindow->TopEdge;
        Curr->MD.W = Curr->MD.MyWindow->Width;
        Curr->MD.H = Curr->MD.MyWindow->Height;
        ClearMenuStrip( Curr->MD.MyWindow );
        if( GadWindow || (Curr->NextProject && Curr->NextProject->MD.MyWindow) )
            CloseWindowSafely( Curr->MD.MyWindow, 1 );
        else
            CloseWindowSafely( Curr->MD.MyWindow, 0 );
        Curr->MD.MyWindow = 0;
        if( DoDither && STATIC_RGB ) {
            FreeMem( Curr->MD.FillBits,
                        STATIC_RGB*DP_SIZE*Depth*sizeof(short) );
            Curr->MD.FillBits = 0;
        }
        vp_destroy( Curr->Paper );
    }
    CloseDisplay();

    WYSIWYG = Prefs->WYSIWYG;
    DoDither = Prefs->Dither;
    UseWorkBench = Prefs->UseWB;
    if( !UseWorkBench ) {
        ScreenMode = Prefs->ScreenMode;
        ScreenWidth = Prefs->Width;
        ScreenHeight = Prefs->Height;
        Depth = Prefs->Depth;
        ScreenOScan = Prefs->Overscan;
        ScreenScroll = Prefs->AutoScroll;
        NumColor = 1 << Depth;
        Monochrome = Prefs->Mono;
    }
    OpenDisplay( 1, GadWasOpen );
    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        if( OldYMag != YMag ) {
            Curr->MD.H = ((Curr->MD.H + Curr->MD.Y) / OldYMag) * YMag;
            Curr->MD.Y = 12 + ((Curr->MD.Y - 12) / OldYMag) * YMag;
            Curr->MD.H -= Curr->MD.Y;
        }
        if( Curr != Proj )      ReOpenProj( Curr );
    }
    if( CoordOpen )             OpenCoords();
    if( Proj ) {
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 1 );
        if( Proj->GridOn )      GadHighlight( GM_LOCK, 1 );
        if( Proj->GridDisp )    GadHighlight( GM_DISP, 1 );
        ReOpenProj( Proj );
    }
    if( StatOpen )              OpenStatus( 0 );
    for( i = 0; i < GadgetSP; i++ ) {
        GadHighlight( GadgetStack[i], 1 );
    }
    GadHighlight( CurrGadget, 1 );

    return 1;
}

#define DP_TYPE         2
#define DP_TLABEL       3
#define DP_DLABEL       4
#define DP_SELECT       5
#define DP_MONO         9
#define DP_DITHER       10
#define DP_PREVIEW      11
#define DP_TOOLBOX      12
#define DP_STATUS       13
#define DP_COORDS       14

#define DP_NUMGAD       17

static char
    ScreenName[80],
    DepthName[80];
static PrefStruct
    CurrPrefs;

static void ResCB(      int Event,
                        ReqGadget *GList, int i,
                        int x, int y    )
{
    void
        *Win;
    int
        X1, Y1,
        X2, Y2;

    if( Event == C_REDRAW ) {
        Win = GetGadWin( GList );
        X1 = GList[DP_DLABEL].ALeft;
        Y1 = GList[DP_DLABEL].ATop;
        X2 = X1 + GList[DP_DLABEL].AWidth - 1;
        Y2 = Y1 + GList[DP_DLABEL].AHeight - 1;
        X1 = GList[DP_TLABEL].ALeft;
        Y1 = GList[DP_TLABEL].ATop;
        BevelBox( Win, X1-2, Y1-1, X2+2, Y2+1, 1 );
        return;
    }

    switch( i ) {
    case DP_TYPE :
        if( GList[i].IVal ) {
            GList[DP_SELECT].Flags &= ~S_DISABLED;
            GList[DP_MONO].Flags &= ~S_DISABLED;
        }
        else {
            GList[DP_SELECT].Flags |= S_DISABLED;
            GList[DP_MONO].Flags |= S_DISABLED;
        }
        ModifyGad( GList, DP_SELECT );
        ModifyGad( GList, DP_MONO );
        break;
    case DP_SELECT :
        if( GetScreenMode( &CurrPrefs ) ) {
            (void)NameFromID( CurrPrefs.ScreenMode, ScreenName );
            (void)sprintf( DepthName, "%d by %d by %d colors",
                        CurrPrefs.Width, CurrPrefs.Height,
                        1<<CurrPrefs.Depth );
            ModifyGad( GList, DP_TLABEL );
            ModifyGad( GList, DP_DLABEL );
        }
        break;
    }
}


int GetResolution( int Libs, PrefStruct *Vals )
{
    int
        res;
    static char
        *ScrVals[] = { "Workbench", "Custom", 0 },
        *PrevVals[] = { "Wireframe", "Fills", "Patterns", "Gradients", 0 };
    static ReqGadget
        GList[] = {
            { 200, 20, 360,144, C_REDRAW, "Display Prefs", ResCB, SM_DISP },
            {   8,  4,  96, 12, G_LABEL, "Screen type:" },
            {  16, 20,  12, 12, G_RADIO|C_RELEASE, 0, ResCB, 0, 0, ScrVals },
            { 132, 12, 220, 12, G_LABEL, ScreenName },
            { 132, 20, 220, 12, G_LABEL, DepthName },
            { 210, 36,  64, 12, G_BUTTON|C_RELEASE, "Select", ResCB },
            {   8, 56,  64, 12, G_LABEL, "Display:" },
            { 108, 56,  64, 12, G_LABEL, "Preview:" },
            { 228, 56,  64, 12, G_LABEL, "Windows:" },
            {  16, 72,  64, 12, G_TOGGLE, "Mono" },
            {  16, 88,  64, 12, G_TOGGLE, "Dither" },
            { 116, 72,  64, 48, G_RADIO, 0, 0, 0, 0, PrevVals },
            { 236, 72,  64, 12, G_TOGGLE, "Toolbox" },
            { 236, 88,  64, 12, G_TOGGLE, "Status" },
            { 236,104,  64, 12, G_TOGGLE, "Coords" },
            {  16,128,  64, 12, G_BUTTON|M_OK, "OK" },
            { 236,128,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    CurrPrefs = *Vals;

    if( Vals->UseWB ) {
        GList[DP_MONO].Flags |= S_DISABLED;
        GList[DP_SELECT].Flags |= S_DISABLED;
        GList[DP_TYPE].IVal = 0;
    }
    else {
        GList[DP_MONO].Flags &= ~S_DISABLED;
        GList[DP_SELECT].Flags &= ~S_DISABLED;
        GList[DP_TYPE].IVal = 1;
    }
    (void)NameFromID( Vals->ScreenMode, ScreenName );
    (void)sprintf( DepthName, "%d by %d by %d Colors",
                Vals->Width, Vals->Height, 1<<Vals->Depth );

    if( Vals->Dither )  GList[DP_DITHER].Flags |= S_SELECTED;
    else                GList[DP_DITHER].Flags &= ~S_SELECTED;
    if( Vals->Mono )    GList[DP_MONO].Flags |= S_SELECTED;
    else                GList[DP_MONO].Flags &= ~S_SELECTED;
    if( Vals->Toolbox ) GList[DP_TOOLBOX].Flags |= S_SELECTED;
    else                GList[DP_TOOLBOX].Flags &= ~S_SELECTED;
    if( Vals->Coords )  GList[DP_COORDS].Flags |= S_SELECTED;
    else                GList[DP_COORDS].Flags &= ~S_SELECTED;
    if( Vals->Status )  GList[DP_STATUS].Flags |= S_SELECTED;
    else                GList[DP_STATUS].Flags &= ~S_SELECTED;
    GList[DP_PREVIEW].IVal = Vals->WYSIWYG;

    res = GetRequest( GList, DP_NUMGAD );

    if( res <= 0 )      return -1;

    *Vals = CurrPrefs;

    if( GList[DP_TYPE].IVal == 0 ) {
        Vals->UseWB = 1;
    }
    else {
        Vals->UseWB = 0;
        /* TBD: Extract depth and screen mode from somewhere... */
    }

    Vals->WYSIWYG = GList[DP_PREVIEW].IVal;
    Vals->Dither = (GList[DP_DITHER].Flags & S_SELECTED) != 0;
    Vals->Mono = (GList[DP_MONO].Flags & S_SELECTED) != 0;
    Vals->Toolbox = (GList[DP_TOOLBOX].Flags & S_SELECTED) != 0;
    Vals->Coords = (GList[DP_COORDS].Flags & S_SELECTED) != 0;
    Vals->Status = (GList[DP_STATUS].Flags & S_SELECTED) != 0;
    return 1;
}


#define FAST_GAD        1
#define SCALE_GAD       2
#define STAY_GAD        3
#define SELNEW_GAD      4
#define CLOSE_GAD       5
#define STEP_GAD        6
#define UNDO_GAD        7
#define FREEHAND_GAD    8
#define BREAK_GAD       9
#define MAGNET_GAD      10
#define NUM_EDIT        13

int GetEditPrefs( PrefStruct *Vals )
{
    static ReqGadget
        GList[] = {
            { 200, 40, 300,148, 0, "Edit Prefs", 0, SM_EDIT },
            {  41,  4,  88, 12, G_TOGGLE, "Fast Edit" },
            { 166,  4,  88, 12, G_TOGGLE, "Scale Lines" },
            {  41, 20,  88, 12, G_TOGGLE, "Tools Stay" },
            { 166, 20,  88, 12, G_TOGGLE, "Select New" },
            { 176, 36,  40, 12, G_INTEGER|S_SELECTED, "Spline Accuracy:" },
            { 176, 52,  40, 12, G_INTEGER,"Spline Steps:" }, 
            { 176, 68,  40, 12, G_INTEGER,"Undo depth:" }, 
            { 176, 84,  40, 12, G_INTEGER,"Curve Tolerance:" }, 
            { 176,100,  40, 12, G_INTEGER,"Break Angle:" }, 
            { 176,116,  40, 12, G_INTEGER,"Magnet Strength:" }, 
            {  45,132,  80, 12, G_BUTTON|M_OK, "OK" },
            { 170,132,  80, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    GList[UNDO_GAD].IVal = Vals->UndoDepth;
    GList[FREEHAND_GAD].IVal = Vals->FreehandTol;
    GList[BREAK_GAD].IVal = Vals->BreakAngle;
    GList[MAGNET_GAD].IVal = Vals->MagnetStr;
    GList[CLOSE_GAD].IVal = Vals->CurveFlat;
    GList[STEP_GAD].IVal = Vals->NumLines;

    if( StickyTools )   GList[STAY_GAD].Flags |= S_SELECTED;
    else                GList[STAY_GAD].Flags &= ~S_SELECTED;

    if( FastEdit )      GList[FAST_GAD].Flags |= S_SELECTED;
    else                GList[FAST_GAD].Flags &= ~S_SELECTED;

    if( Vals->ScaleLines )      GList[SCALE_GAD].Flags |= S_SELECTED;
    else                        GList[SCALE_GAD].Flags &= ~S_SELECTED;

    if( Vals->SelectNew )       GList[SELNEW_GAD].Flags |= S_SELECTED;
    else                        GList[SELNEW_GAD].Flags &= ~S_SELECTED;

    if( GetRequest( GList, NUM_EDIT ) <= 0 )    return -1;

    Vals->UndoDepth = GList[UNDO_GAD].IVal;
    Vals->FreehandTol = GList[FREEHAND_GAD].IVal;
    Vals->BreakAngle = GList[BREAK_GAD].IVal;
    Vals->MagnetStr = GList[MAGNET_GAD].IVal;
    Vals->CurveFlat = GList[CLOSE_GAD].IVal;
    Vals->NumLines = GList[STEP_GAD].IVal;
    Vals->ScaleLines = (GList[SCALE_GAD].Flags & S_SELECTED) != 0;
    Vals->SelectNew = (GList[SELNEW_GAD].Flags & S_SELECTED) != 0;
    FastEdit = (GList[FAST_GAD].Flags & S_SELECTED) != 0;
    StickyTools = (GList[STAY_GAD].Flags & S_SELECTED) != 0;

    return 0;
}


#define GAD_PAGETYPE    2
#define         GAD_STANDARD    0
#define         GAD_LEGAL       1
#define         GAD_CUSTOM      2
#define         GAD_A3          3
#define         GAD_A4          4
#define         GAD_A5          5
#define         GAD_B4          6
#define         GAD_B5          7
#define GAD_ORIENT      4
#define         GAD_PORTRAIT    0
#define         GAD_LANDSCAPE   1
#define GAD_UNITS       6
#define         GAD_INCH        0
#define         GAD_CM          1
#define         GAD_PICA        2
#define GAD_PAGE_X      7
#define GAD_PAGE_Y      8
#define GAD_GRID        9
#define NUM_PROJ        12

static int
    PageType, Portrait, Units;
static float
    Width, Height, GridSize;

static void SetupSizes( ReqGadget *GList, int (*Modify)( ReqGadget *, int ) )
{
   float
        W, H, t;

    if( PageType == PT_CUSTOM ) {
        W = Width;                      H = Height;
    }
    else {
        W = PageSizes[2*PageType];      H = PageSizes[2*PageType+1];
        if( !Portrait ) {
            t = W;      W = H;  H = t;
        }
        Width = W;      Height = H;
    }

    W = ExtUnits( Units, W );   H = ExtUnits( Units, H );

    sprintf( (char *)GList[GAD_PAGE_X].PVal, G_FORMAT, W );
    sprintf( (char *)GList[GAD_PAGE_Y].PVal, G_FORMAT, H );

    if( Modify ) {
        (*Modify)( GList, GAD_PAGE_X );
        (*Modify)( GList, GAD_PAGE_Y );
    }
}


static void SelUnits(   int Event,
                        ReqGadget *GList, int i,
                        int x, int y    )
{
    switch( GList[i].IVal ) {
    case GAD_INCH :     Units = U_INCH; break;
    case GAD_CM :       Units = U_CM;   break;
    case GAD_PICA :     Units = U_PICA; break;
    }

    SetupSizes( GList, ModifyGad );
}


static void SelPage(    int Event,
                        ReqGadget *GList, int i,
                        int x, int y    )
{
    float
        t;
    static char
        temp[20];

    switch( i ) {
    case GAD_PAGETYPE :
        switch( GList[i].IVal ) {
        case GAD_STANDARD :     PageType = PT_STANDARD; break;
        case GAD_LEGAL :        PageType = PT_LEGAL;    break;
        case GAD_B4 :           PageType = PT_B4;       break;
        case GAD_B5 :           PageType = PT_B5;       break;
        case GAD_A3 :           PageType = PT_A3;       break;
        case GAD_A4 :           PageType = PT_A4;       break;
        case GAD_A5 :           PageType = PT_A5;       break;
        case GAD_CUSTOM :       PageType = PT_CUSTOM;   break;
        }
        break;
    case GAD_ORIENT :
        switch( GList[i].IVal ) {
        case GAD_PORTRAIT :
            if( !Portrait && (PageType == PT_CUSTOM) ) {
                strcpy( temp, (char *)GList[GAD_PAGE_X].PVal );
                strcpy( (char *)GList[GAD_PAGE_X].PVal,
                        (char *)GList[GAD_PAGE_Y].PVal );
                strcpy( (char *)GList[GAD_PAGE_Y].PVal, temp );
                t = Width;      Width = Height; Height = t;
                ModifyGad( GList, GAD_PAGE_X );
                ModifyGad( GList, GAD_PAGE_Y );
            }
            Portrait = 1;
            break;
        case GAD_LANDSCAPE :
            if( Portrait && (PageType == PT_CUSTOM) ) {
                strcpy( temp, (char *)GList[GAD_PAGE_X].PVal );
                strcpy( (char *)GList[GAD_PAGE_X].PVal,
                        (char *)GList[GAD_PAGE_Y].PVal );
                strcpy( (char *)GList[GAD_PAGE_Y].PVal, temp );
                t = Width;      Width = Height; Height = t;
                ModifyGad( GList, GAD_PAGE_X );
                ModifyGad( GList, GAD_PAGE_Y );
            }
            Portrait = 0;
            break;
        }
        break;
    }
    SetupSizes( GList, ModifyGad );
}


static void SelString(  int Event,
                        ReqGadget *GList, int Which,
                        int x, int y    )
{
    int
        t;
    double
        w, h,
        atof();

    switch( Which ) {
    case GAD_PAGE_X :   case GAD_PAGE_Y :
        w = atof((char *)GList[GAD_PAGE_X].PVal);
        h = atof((char *)GList[GAD_PAGE_Y].PVal);

        Width = IntUnits( Units, w );
        Height = IntUnits( Units, h );

        t = (Width <= Height);
        if( t != Portrait ) {
            if( t ) {
                GList[GAD_ORIENT].IVal = GAD_PORTRAIT;
            }
            else {
                GList[GAD_ORIENT].IVal = GAD_LANDSCAPE;
            }
            ModifyGad( GList, GAD_ORIENT );
            Portrait = t;
        }

        PageType = PT_CUSTOM;
        GList[GAD_PAGETYPE].IVal = GAD_CUSTOM;
        ModifyGad( GList, GAD_PAGETYPE );
        break;
    case GAD_GRID :
        GridSize = atof( (char *)GList[GAD_GRID].PVal );
        break;
    }
}


int ProjectPrefs( void )
{
    static char
        *PageVals[] = {
            "Standard", "Legal", "Custom", "A3", "A4", "A5", "B4", "B5", 0
        },
        *OrientVals[] = {
            "Portrait", "Landscape", 0
        },
        *UnitVals[] = {
            "Inch", "CM", "Pica", 0
        },
        XSizeBuff[20] = "8.500000",
        YSizeBuff[20] = "11.00000",
        GridSizeBuff[20] = "1.000000";
    static ReqGadget
        GList[] = {
            { 200, 30, 300, 144, 0, "Page Setup", 0, FM_PAGE },
            {   4,  4, 128, 12, G_LABEL, "Page type:" },
            {   4, 17, 128, 64, G_LIST|C_RELEASE, 0,
                        SelPage, 0, 0, PageVals },
            { 172,  4, 128, 12, G_LABEL, "Orientation:" },
            { 172, 17,  64, 18, G_RADIO|C_RELEASE, 0,
                        SelPage, 0, 0, OrientVals },
            { 172, 44, 128, 12, G_LABEL, "Units:" },
            { 172, 57,  64, 27, G_RADIO|C_RELEASE, 0,
                        SelUnits, 0, 0, UnitVals },
            {  64, 96,  64, 12, G_STRING|C_RELEASE, "Width:",
                        SelString, 0, 20, XSizeBuff },
            { 228, 96,  64, 12, G_STRING|C_RELEASE, "Height:",
                        SelString, 0, 20, YSizeBuff },
            { 228,112,  64, 12, G_STRING|C_RELEASE, "Grid size:",
                        SelString, 0, 20, GridSizeBuff },
            {  30,128,  64, 12, G_BUTTON|M_OK, "OK" },
            { 184,128,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    double
        atof();
    float
        LM, RM, TM, BM,
        W, H;
    int
        i;

    PageType = Proj->PageType & PT_MASK;
    Portrait = (Proj->PageType & PT_PORTRAIT) != 0;
    Units = Proj->Units;

    if( PageType == PT_CUSTOM ) {
        W = Proj->P_XMAX - Proj->P_XMIN;
        H = Proj->P_YMAX - Proj->P_YMIN;
        if( W < 0 )     W = -W;
        if( H < 0 )     H = -H;
        Width = W;      Height = H;
        W = ExtUnits( Units, W );       H = ExtUnits( Units, H );
        sprintf( XSizeBuff, G_FORMAT, W );
        sprintf( YSizeBuff, G_FORMAT, H );
    }

    SetupSizes( GList, 0 );

    for( i = 0; i < NUM_PROJ; i++ )     GList[i].Flags &= ~S_SELECTED;

    switch( Proj->PageType & PT_MASK ) {
    case PT_STANDARD :  GList[GAD_PAGETYPE].IVal = GAD_STANDARD;        break;
    case PT_LEGAL :     GList[GAD_PAGETYPE].IVal = GAD_LEGAL;           break;
    case PT_CUSTOM :    GList[GAD_PAGETYPE].IVal = GAD_CUSTOM;          break;
    case PT_B4 :        GList[GAD_PAGETYPE].IVal = GAD_B4;              break;
    case PT_B5 :        GList[GAD_PAGETYPE].IVal = GAD_B5;              break;
    case PT_A3 :        GList[GAD_PAGETYPE].IVal = GAD_A3;              break;
    case PT_A4 :        GList[GAD_PAGETYPE].IVal = GAD_A4;              break;
    case PT_A5 :        GList[GAD_PAGETYPE].IVal = GAD_A5;              break;
    }

    if( Proj->PageType & PT_PORTRAIT ) {
        GList[GAD_ORIENT].IVal = GAD_PORTRAIT;
    }
    else {
        GList[GAD_ORIENT].IVal = GAD_LANDSCAPE;
    }

    switch( Proj->Units ) {
    case U_INCH :       GList[GAD_UNITS].IVal = GAD_INCH;       break;
    case U_CM :         GList[GAD_UNITS].IVal = GAD_CM;         break;
    case U_PICA :       GList[GAD_UNITS].IVal = GAD_PICA;       break;
    }

    GridSize = ExtUnits( Units, Proj->GridSize );
    sprintf( GridSizeBuff, G_FORMAT, GridSize );

    if( GetRequest( GList, NUM_PROJ ) <= 0 )    return -1;

    CheckPageSize( &Width, &Height );

    Proj->GridSize = IntUnits( Units, GridSize );

    Proj->PageType = PageType;
    if( Portrait )      Proj->PageType |= PT_PORTRAIT;
    Proj->Units = Units;

    W = Width;          H = Height;

    LM = Proj->PlotMinX - Proj->P_XMIN;
    RM = Proj->PlotMaxX - Proj->P_XMAX;
    TM = Proj->PlotMinY - Proj->P_YMIN;
    BM = Proj->PlotMaxY - Proj->P_YMAX;

    if( Proj->P_XMIN < Proj->P_XMAX )
        Proj->P_XMAX = Proj->P_XMIN + W;
    else
        Proj->P_XMIN = Proj->P_XMAX + W;

    if( Proj->P_YMIN < Proj->P_YMAX )
        Proj->P_YMAX = Proj->P_YMIN + H;
    else
        Proj->P_YMIN = Proj->P_YMAX + H;

    Proj->PaperMinX = Proj->P_XMIN;     Proj->PaperMaxX = Proj->P_XMAX;
    Proj->PaperMinY = Proj->P_YMIN;     Proj->PaperMaxY = Proj->P_YMAX;

    Proj->PlotMinX = Proj->P_XMIN + LM;
    Proj->PlotMinY = Proj->P_YMIN + RM;
    Proj->PlotMaxX = Proj->P_XMAX + TM;
    Proj->PlotMaxY = Proj->P_YMAX + BM;

    return 0;
}

/*** EOF preferences.c ***/
