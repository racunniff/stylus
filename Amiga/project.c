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

/* TBD: Move to a header file... */
extern char
    *StdColorNames[];

/* Copied from amiga/rulers.c */
#define RULER_WIDTH     30
#define RULER_HEIGHT    (12*YMag)

struct _drv
    AmiDriver = {
        AmiPolygon,
        AmiLine,
        0,              /* PolyLine */
        0,              /* DefFont */
        0,              /* DrawChar */
        0,              /* DefRast */
        0,              /* Raster */
        AmiLineType,
        AmiPolyType,
        AmiClipPath,
        AmiEndClip,
        0,              /* NewTile */
        0,              /* NewPage */
        0,              /* Abort */
        32, 29,                                 /* XDPI, YDPI */
        0, 0, 640, 400,                         /* Curr[XY]Pos, Curr[XY]Size */
        0, 0, 1, 1,                             /* Rem[XY]Size, Num[HV] */
        0,                                      /* NumPasses */
        16,                                     /* GradQuality */
        DC_COLORS | DC_CLIPS | DC_INTERACTIVE,  /* Capabilities */
        0, 0, 0, 0,                             /* LRTBpad */
        0,                                      /* DriverData */
        AmiRect,
        AmiBitmap,
        AmiEndObject,
    };

static struct Image
    Arrows[2];
static short
    VertLeft[] = { 0, 1, 0, 8 },
    VertRight[] = { 15, 1, 15, 8 },
    HorizTop[] = { 1, 0, 16, 0 },
    HorizBot[] = { 1,10, 16,10 },
    ArrowLeft[] = { 2,2, 3,2, 5,0, 0,2, 5,4, 3,2 },
    ArrowRight[] = { 3,2, 2,2, 0,0, 5,2, 0,4, 2,2 },
    ArrowTop[] = { 4,2, 9,4, 5,0, 4,0, 0,4, 5,2, 6,2, 3,2, 4,1, 5,1, 6,1 },
    ArrowBot[] = { 4,2, 9,0, 5,4, 4,4, 0,0, 5,2, 6,2, 3,2, 4,3, 5,3, 6,3 };
static struct Border
    VertBord[2] = {
        {0,0,2,0,JAM1,2,VertLeft,VertBord+1},
        {0,0,1,0,JAM1,2,VertRight,0}
    },
    HorizBord[2] = {
        {0,0,2,0,JAM1,2,HorizTop,HorizBord+1},
        {0,0,1,0,JAM1,2,HorizBot,0}
    },
    LeftBord = {5,2,1,0,JAM1,6,ArrowLeft,VertBord},
    RightBord = {5,2,1,0,JAM1,6,ArrowRight,VertBord},
    TopBord = {4,3,1,0,JAM1,11,ArrowTop,HorizBord},
    BotBord = {4,3,1,0,JAM1,11,ArrowBot,HorizBord};

Project
    ProjProto = {
        -1, 1,                          /* Paper, Saved                 */
        PT_STANDARD|PT_PORTRAIT, U_INCH,/* PageType, Units              */
        0, 0, 0, 0,                     /* DMinX, DMinY, DMaxX, DMaxY   */
        0, 0,                           /* GridOn, GridDisp             */
        0, 4, 4,                        /* ShowRulers, MajorDivs, MinorDivs */
        16, PROJ_MAX_COLORS,            /* NumColors, MaxColors         */
        0, 0,                           /* CurrLayer, NumLayers         */
        0,                              /* MaxLayers                    */
        0, 0,                           /* LayerNames, LayerFlags       */
        "", "",                         /* FileName, DirName            */
        0, 0,                           /* ColorMap, LineColors         */
        {0}, {0},                       /* PattChanged, LinePatts       */
        0., 0., 11., 8.5,               /* Paper absolute bounds*/
        0., 0., 11., 8.5,               /* Plot absolute bounds*/
        FLOAT_INF, FLOAT_INF, 1.,       /* RulerX, RulerY, LabelDist*/
        1.0,                            /* GridSize                     */
        0., 0., 11., 8.5,               /* Paper bounds         */
        NULL,                           /* Output driver                */
        {   0, 0, 0, 0,                 /* X, Y, W, H                   */
            NULL, NULL,                 /* FillBits, LineBits           */
            NULL, NULL,                 /* MyWindow, MyScreen           */
            {   AUTOKNOB | PROPBORDERLESS | PROPNEWLOOK | FREEHORIZ,
                0x0000, 0x0000,         /* HorizInfo    */
                0xFFFF, 0xFFFF },
            {   AUTOKNOB | PROPBORDERLESS | PROPNEWLOOK | FREEVERT,
                0x0000, 0x0000,         /* VertInfo     */
                0xFFFF, 0xFFFF },
            {0,0,12,6,1,NULL,0x0001,0x0000,NULL},       /* HorizImage   */
            {0,0,12,6,1,NULL,0x0001,0x0000,NULL},       /* VertImage    */
            {   NULL,                   /* LeftGadget */
                -49, -9, 16, 10,
                GRELBOTTOM|GRELRIGHT,
                RELVERIFY|BOTTOMBORDER,
                BOOLGADGET,
                (APTR)&LeftBord,
                NULL, NULL,
                0x00000000, NULL,
                SM_LEFT, NULL   },
            {   NULL,                   /* RightGadget */
                -33, -9, 16, 10,
                GRELBOTTOM|GRELRIGHT,
                RELVERIFY|BOTTOMBORDER,
                BOOLGADGET,
                (APTR)&RightBord,
                NULL, NULL,
                0x00000000, NULL,
                SM_RIGHT, NULL  },
            {   NULL,                   /* UpGadget */
                -17, -31, 18, 11,
                GRELBOTTOM|GRELRIGHT,
                RELVERIFY|RIGHTBORDER,
                BOOLGADGET,
                (APTR)&TopBord,
                NULL, NULL,
                0x00000000, NULL,
                SM_UP, NULL     },
            {   NULL,                   /* DownGadget */
                -17, -20, 18, 11,
                GRELBOTTOM|GRELRIGHT,
                RELVERIFY|RIGHTBORDER,
                BOOLGADGET,
                (APTR)&BotBord,
                NULL, NULL,
                0x00000000, NULL,
                SM_DOWN, NULL   },
            {   NULL,                   /* HorizGadget */
                4, -7, -56, 6,
                GADGIMAGE|GRELBOTTOM|GRELWIDTH|GADGHNONE,
                RELVERIFY|BOTTOMBORDER,
                PROPGADGET,
                (APTR)(Arrows+0),
                NULL, NULL,
                0x00000000,
                NULL,
                SM_HORIZ, NULL  },
            {   NULL,                   /* VertGadget */
                -13, 12, 10, -45,
                GADGIMAGE|GRELRIGHT|GRELHEIGHT|GADGHNONE,
                RELVERIFY|RIGHTBORDER,
                PROPGADGET,
                (APTR)(Arrows+1),
                NULL, NULL,
                0x00000000,
                NULL,
                SM_VERT, NULL   }
        }       /* End MD */
    };

#define MIN_W   100
#define MIN_H   50

#define PROJ_FLAGS (MOUSEBUTTONS|MOUSEMOVE|MENUPICK|IDCMP_MENUHELP|\
                GADGETDOWN|GADGETUP|RAWKEY|VANILLAKEY|NEWSIZE|\
                CLOSEWINDOW|ACTIVEWINDOW)

struct NewWindow
    NewWin = {                          /* NewWindow for intuition      */
        70, 12, 537, 188,               /* Left, Top, Width, Height     */
        0, 1,                           /* DetailPen, BlockPen          */
        NULL,
        WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE | WINDOWSIZING |
                NOCAREREFRESH | REPORTMOUSE |
                SMART_REFRESH | ACTIVATE | WFLG_NEWLOOKMENUS,
        /*LeftGadget*/NULL,             /* FirstGadget                  */
        NULL, NULL, NULL, NULL,         /* Chk, Title, Scr, Bitmap      */
        MIN_W, MIN_H, 0xFFFF, 0xFFFF,   /* MinW, MinH, MaxW, MaxH       */
        CUSTOMSCREEN                    /* Type                         */
    };


char *BaseName( char *Path )
{
    char
        *s;

    s = strrchr( Path, '/' );
    if( s )     return s+1;
    s = strrchr( Path, ':' );
    if( s )     return s+1;
    return Path;
}

void ProjInit( void )
{
    /* Nothing to do :-) */
}


void ProjTerm( void )
{
    /* Nothing to do :-) */
}


Project *CreateProject( char *DirName, char *FileName )
{
    char
        *Base;
    ObjectList
        Obj;
    Project
        *Res;
    void
        *nalloc();
    int
        i, n, Counter;
    GradFill
        *Grad;

    Res = nalloc( sizeof( Project ) );

    *Res = ProjProto;

    /* Make the linked list of gadgets */
    Res->MD.LeftGadget.NextGadget       = &Res->MD.RightGadget;
    Res->MD.RightGadget.NextGadget      = &Res->MD.UpGadget;
    Res->MD.UpGadget.NextGadget         = &Res->MD.DownGadget;
    Res->MD.DownGadget.NextGadget       = &Res->MD.HorizGadget;
    Res->MD.HorizGadget.NextGadget      = &Res->MD.VertGadget;

    /* Set up the prop gadgets */
    Res->MD.HorizGadget.SpecialInfo = (APTR)&Res->MD.HorizInfo;
    Res->MD.HorizGadget.GadgetRender = (APTR)&Res->MD.HorizImage;
    Res->MD.VertGadget.SpecialInfo = (APTR)&Res->MD.VertInfo;
    Res->MD.VertGadget.GadgetRender = (APTR)&Res->MD.VertImage;
    Res->MD.VertGadget.TopEdge = 2 + MyIntScr->BarHeight;

    /* Allocate the initial colormap */
    Res->ColorMap = nalloc( PROJ_MAX_COLORS*4 );
    Res->LineColors = nalloc( PROJ_MAX_COLORS );
    Res->ColorNames = nalloc( PROJ_MAX_COLORS * sizeof(char *) );
    Res->Trapping = nalloc( PROJ_MAX_COLORS * 4 * sizeof(TRAP_TYPE) );

    if( DoDither && STATIC_RGB ) {
        Res->MD.FillBits = (short *)
                AllocMem(       STATIC_RGB*DP_SIZE*Depth*sizeof(short),
                                MEMF_CHIP | MEMF_CLEAR );
        if( !Res->MD.FillBits ) {
            DestroyProject( &Res );
            return (Project *)0;
        }
    }

    for( i = 0; i < Res->NumColors; i++ ) {
        Res->ColorNames[i] = nalloc( strlen( StdColorNames[i] ) + 1 );
        strcpy( Res->ColorNames[i], StdColorNames[i] );
        Res->ColorMap[i][0] = StdColorMap[i][0];
        Res->ColorMap[i][1] = StdColorMap[i][1];
        Res->ColorMap[i][2] = StdColorMap[i][2];
        Res->ColorMap[i][3] = StdColorMap[i][3];
        Res->Trapping[4*i  ] = 0;
        Res->Trapping[4*i+1] = 0;
        Res->Trapping[4*i+2] = 0;
        Res->Trapping[4*i+3] = 0;
        if( DoDither && (i < STATIC_RGB) ) {
            MakeColor(  Res->ColorMap[i][0],
                        Res->ColorMap[i][1],
                        Res->ColorMap[i][2],
                        Res->ColorMap[i][3],
                        Res->MD.FillBits + Depth*DP_SIZE*i,
                        1, YMag - 1 );
        }
    }

    for( ; i < Res->MaxColors; i++ ) {
        Res->ColorNames[i] = 0;
    }

    Res->MD.LineBits = (short *)AllocMem( NUM_PATT * LP_SIZE * sizeof(short),
                                        MEMF_CHIP | MEMF_CLEAR );
    if( !Res->MD.LineBits ) {
        DestroyProject( &Res );
        return (Project *)0;
    }

    for( Counter = 0; Counter < NUM_PATT; Counter++ ) {
        if( StdLinePatts[Counter] ) {
            Obj = (ObjectList)nalloc( sizeof( struct _ol ) );
            Obj->OL_Header.OH_Kind = O_GROUP;
            Obj->OL_Header.OH_Size = 2;
            Obj->OL_Prev = Obj->OL_Next = 0;
            Obj->OL_XMin = Obj->OL_YMin = 0.;
            Obj->OL_XMax = Obj->OL_YMax = 1.;
            Obj->OL_Data.O_Objs = CopyObject(StdLinePatts[NUM_PATT],0.f,0.f);
            Res->LinePatts[Counter] = Obj;
            Obj = Obj->OL_Data.O_Objs;
            Obj->OL_Header.OH_EStyle = E_NONE;
            Obj->OL_Prev = 0;
            Obj->OL_Next = CopyObject(StdLinePatts[Counter], 0.f, 0.f );
            Obj->OL_Next->OL_Prev = Obj;
            Obj->OL_Next->OL_Next = 0;

            MakeLine( Res->LinePatts[Counter],
                                Res->MD.LineBits + LP_SIZE*Counter, 1 );
        }
    }

    FindLineColors( Res->LineColors, Res->ColorMap, STATIC_RGB );

    /* Create 4 gradients */
    Res->NumGrads = 4;
    Res->Grads = nalloc( 4*sizeof(GradFill *) );
    for( i = 0; i < 4; i++ ) {
        Grad = nalloc( sizeof(GradFill) + sizeof(short) );
        Grad->GradParms[0] = 0.3333333;
        Grad->GradParms[1] = 0.3333333;
        Grad->GradParms[2] = 135.;
        Grad->GradType = i;
        Grad->GradInterp = I_LINEAR;
        Grad->NumColors = 2;
        Grad->Pad0 = 0;
        Grad->GradColors[0] = 0;
        Grad->GradColors[1] = 1;
        Res->Grads[i] = Grad;
    }

    /* Open the project window */
    if( UseWorkBench ) {
        NewWin.Screen = NULL;
        NewWin.Type = WBENCHSCREEN;
    }
    else {
        NewWin.Screen = MyIntScr;
        NewWin.Type = CUSTOMSCREEN;
    }
    NewWin.LeftEdge = 70;
    NewWin.TopEdge = 12;                /* BARDEP */
    NewWin.Width = MaxX - 70;
    NewWin.Height = MaxY - 12;
    NewWin.FirstGadget = &Res->MD.LeftGadget;

    if( !MyMsgPort ) {
        NewWin.IDCMPFlags = PROJ_FLAGS;
    }
    else {
        NewWin.IDCMPFlags = 0;
    }

    NewWin.DetailPen = FG_COLOR;
    if( Depth == 1 || (!Monochrome && (Depth == 3)) ) {
        NewWin.BlockPen = BG_COLOR;
    }
    else {
        NewWin.BlockPen = BACKFILL;
    }
    Res->MD.MyWindow = OpenWindowTags( &NewWin, WA_MenuHelp, 1 );
    if( !Res->MD.MyWindow ) {
        DestroyProject( &Res );
        return (Project *)0;
    }
    SetFont( Res->MD.MyWindow->RPort, WindowFont );

    if( MenuBar ) {
        ChangeStrip( MenuBar );
        SetMenuStrip( Res->MD.MyWindow, MenuBar );
    }

    /* Set up the rastport for area fills */
    Res->MD.MyScreen = Res->MD.MyWindow->RPort;
    Res->MD.MyScreen->AreaInfo = &MyAreaInfo;
    Res->MD.MyScreen->TmpRas = &MyTmpRas;

    /* Stick in the driver */
    Res->Drv = (Driver)nalloc( sizeof(struct _drv) );
    if( !Res->Drv ) {
        DestroyProject( &Res );
        return (Project *)0;
    }

    *(Res->Drv) = AmiDriver;
    Res->Drv->DriverData = Res;
    
    /* Receive events */
    if( MyMsgPort ) {
        Res->MD.MyWindow->UserPort = MyMsgPort;
        ModifyIDCMP( Res->MD.MyWindow, PROJ_FLAGS );
    }
    else {
        MyMsgPort = Res->MD.MyWindow->UserPort;
        ReqWindow = Res->MD.MyWindow;
        DrawProcess->pr_WindowPtr = (APTR)Res->MD.MyWindow;
    }

    /* Get in canonical form */
    strcpy( Res->DirName, DirName );
    n = strlen( DirName );
    if( n && (DirName[n-1] != ':') && (DirName[n-1] != '/') ) {
        Res->DirName[n++] = '/';
        Res->DirName[n] = 0;
    }
    strcat( Res->DirName, FileName );

    n = strlen( Res->DirName );
    if( n ) {
        Base = BaseName( Res->DirName );
        strcpy( Res->FileName, Base );
        if( (Base == Res->DirName) || (Base[-1] == ':') ) {
            Base[0] = 0;
        }
        else {
            Base[-1] = 0;
        }
        SetWindowTitles( Res->MD.MyWindow, Res->FileName, Copyright );
    }
    else {
        SetWindowTitles( Res->MD.MyWindow, "Untitled", Copyright );
    }

    /* DEP ON RULERS??? */
    Res->DMinX = Res->MD.MyWindow->BorderLeft;
    Res->DMinY = Res->MD.MyWindow->BorderTop;
    Res->DMaxX = Res->MD.MyWindow->Width -
                        Res->MD.MyWindow->BorderRight - 1;
    Res->DMaxY = Res->MD.MyWindow->Height -
                        Res->MD.MyWindow->BorderBottom - 1;

    if( WantRulers ) {
        Res->DMinX += RULER_WIDTH;
        Res->DMinY += RULER_HEIGHT;
        Res->RulerX = Res->RulerY = FLOAT_INF;
        Res->ShowRulers = 1;
    }

    Res->PlotMinX = Res->P_XMIN; Res->PlotMinY = Res->P_YMIN;
    Res->PlotMaxX = Res->P_XMAX; Res->PlotMaxY = Res->P_YMAX;
    Res->PaperMinX = Res->P_XMIN; Res->PaperMinY = Res->P_YMIN;
    Res->PaperMaxX = Res->P_XMAX; Res->PaperMaxY = Res->P_YMAX;
    Res->Paper = MakeVP(        Res,
                                Res->PaperMinX, Res->PaperMinY,
                                Res->PaperMaxX, Res->PaperMaxY );
    if( Res->Paper < 0 ) {
        DestroyProject( &Res );
        return (Project *)0;
    }

    return Res;
}


int MakeDefault( Project *Res )
{
    Res->NumLayers = Res->MaxLayers = 1;

    Res->LayerNames = nalloc( sizeof(char *) );
    if( !Res->LayerNames ) {
        DestroyProject( &Res );
        return 0;
    }
    Res->LayerNames[0] = nalloc( 16 );
    if( !Res->LayerNames[0] ) {
        DestroyProject( &Res );
        return 0;
    }
    strcpy( Res->LayerNames[0], "Default" );
    Res->LayerFlags = nalloc( sizeof(unsigned char) );
    if( !Res->LayerFlags ) {
        DestroyProject( &Res );
        return 0;
    }
    Res->LayerList = nalloc( sizeof(ObjectList) );
    if( !Res->LayerList ) {
        DestroyProject( &Res );
        return 0;
    }
    Res->LastList = nalloc( sizeof(ObjectList) );
    if( !Res->LastList ) {
        DestroyProject( &Res );
        return 0;
    }
    *Res->LayerFlags = LF_DISPLAYED | LF_ACTIVE;
    *Res->LayerList = *Res->LastList = 0;
    Res->CurrLayer = 0;
    return 1;
}


void ReDither( Project *Res )
{
    int
        i, n;

    n = Res->NumColors;
    if( n >= STATIC_RGB )       n = STATIC_RGB;

    for( i = 0; i < n; i++ ) {
        MakeColor(      Res->ColorMap[i][0],
                        Res->ColorMap[i][1],
                        Res->ColorMap[i][2],
                        Res->ColorMap[i][3],
                        Res->MD.FillBits + Depth*DP_SIZE*i,
                        1, YMag - 1);
    }
}


void ReOpenProj( Project *Res )
{
    Project
        *OldProj;
    int
        Counter, OldRuler;

    if( DoDither && STATIC_RGB ) {
        Res->MD.FillBits = (short *)
                AllocMem(       STATIC_RGB*DP_SIZE*Depth*sizeof(short),
                                MEMF_CHIP | MEMF_CLEAR );
        if( !Res->MD.FillBits ) {
            /* TBD: Handle this gracefully */
            Error( "RO: 1", (char *)0 );
            return;
        }
        ReDither( Res );
    }

    for( Counter = 0; Counter < NUM_PATT; Counter++ ) {
        if( Res->LinePatts[Counter] ) {
            MakeLine( Res->LinePatts[Counter],
                        Res->MD.LineBits + LP_SIZE*Counter, 1 );
        }
    }
    FindLineColors( Res->LineColors, Res->ColorMap, STATIC_RGB );

    /* Open the project window */
    if( UseWorkBench ) {
        NewWin.Screen = NULL;
        NewWin.Type = WBENCHSCREEN;
    }
    else {
        NewWin.Screen = MyIntScr;
        NewWin.Type = CUSTOMSCREEN;
    }
    NewWin.LeftEdge = Res->MD.X;
    NewWin.TopEdge = Res->MD.Y;
    NewWin.Width = Res->MD.W;
    NewWin.Height = Res->MD.H;

    /* Clip to screen coords */
    if( NewWin.Width < MIN_W )  NewWin.Width = MIN_W;
    if( NewWin.Height < MIN_H ) NewWin.Height = MIN_H;
    if( NewWin.Width > MaxX )   NewWin.Width = MaxX;
    if( NewWin.Height > MaxY )  NewWin.Height = MaxY;
    if( NewWin.LeftEdge > (MaxX - NewWin.Width) ) {
        NewWin.LeftEdge = MaxX - NewWin.Width;
    }
    if( NewWin.TopEdge > (MaxY - NewWin.Height) ) {
        NewWin.TopEdge = MaxY - NewWin.Height;
    }

    NewWin.FirstGadget = &Res->MD.LeftGadget;

    if( !MyMsgPort ) {
        NewWin.IDCMPFlags = PROJ_FLAGS;
    }
    else {
        NewWin.IDCMPFlags = 0;
    } 

    NewWin.DetailPen = FG_COLOR;
    if( Depth == 1 || (!Monochrome && (Depth == 3)) ) {
        NewWin.BlockPen = BG_COLOR;
    }
    else {
        NewWin.BlockPen = BACKFILL;
    }
    Res->MD.VertGadget.TopEdge = 2 + MyIntScr->BarHeight;
    Res->MD.MyWindow = OpenWindowTags( &NewWin, WA_MenuHelp, 1 );
    if( !Res->MD.MyWindow ) {
        /* TBD: Handle this gracefully */
        Error( "RO: 3", (char *)0 );
        return;
    }
    SetFont( Res->MD.MyWindow->RPort, WindowFont );

    if( MenuBar ) {
        ChangeStrip( MenuBar );
        SetMenuStrip( Res->MD.MyWindow, MenuBar );
    }

    /* Set up the rastport for area fills */
    Res->MD.MyScreen = Res->MD.MyWindow->RPort;
    Res->MD.MyScreen->AreaInfo = &MyAreaInfo;
    Res->MD.MyScreen->TmpRas = &MyTmpRas;

    /* Stick in the driver */
    Res->Drv->DriverData = Res;
    
    /* Receive events */
    if( MyMsgPort ) {
        Res->MD.MyWindow->UserPort = MyMsgPort;
        ModifyIDCMP( Res->MD.MyWindow, PROJ_FLAGS );
    }
    else {
        MyMsgPort = Res->MD.MyWindow->UserPort;
        ReqWindow = Res->MD.MyWindow;
        DrawProcess->pr_WindowPtr = (APTR)Res->MD.MyWindow;
    }

    /* Make it all pretty */
    if( Res->FileName && *Res->FileName ) {
        SetWindowTitles( Res->MD.MyWindow, Res->FileName, Copyright );
    }
    else {
        SetWindowTitles( Res->MD.MyWindow, "Untitled", Copyright );
    }

    Res->DMinX = Res->MD.MyWindow->BorderLeft;
    Res->DMinY = Res->MD.MyWindow->BorderTop;
    Res->DMaxX = Res->MD.MyWindow->Width -
                        Res->MD.MyWindow->BorderRight - 1;
    Res->DMaxY = Res->MD.MyWindow->Height -
                        Res->MD.MyWindow->BorderBottom - 1;

    OldRuler = Res->ShowRulers; Res->ShowRulers = 0;
    if( OldRuler ) {
        OldProj = Proj;
        Proj = Res;
        RulersOn( 0 );
        Proj = OldProj;
    }

    Res->Paper = MakeVP(        Res,
                                Res->PaperMinX, Res->PaperMinY,
                                Res->PaperMaxX, Res->PaperMaxY );
    if( Res->Paper < 0 ) {
        /* TBD: Handle this gracefully */
        Error( "RO: 4", (char *)0 );
        return;
    }

    OldProj = Proj;
    Proj = Res;
    DisplayAll();
    UnSelect( 0 );
    Proj = OldProj;
}


void DestroyProject( Project **Which )
{
    UndoList
        Undo, UNext;
    void
        nfree();
    Project
        *Res;
    ProjFont
        Curr, Next;
    int
        i;

    if( !*Which )       return;

    Res = *Which;

    for( i = 0; i < Res->NumLayers; i++ ) {
        if( Res->LayerList[i] )         FreeList( Res->LayerList[i] );
    }
    for( i = 0; i < NUM_PATT; i++ ) {
        if( Res->LinePatts[i] ) {
            FreeList( Res->LinePatts[i] );
        }
    }
    for( i = 0; i < Res->NumGrads; i++ ) {
        if( Res->Grads[i] )     nfree( Res->Grads[i] );
    }
    if( Res->NumGrads ) nfree( Res->Grads );

    /* Kill the undo buffers */
    for( Undo = Res->UndoStack; Undo; Undo = UNext ) {
        UNext = Undo->Next;
        FreeUndo( Undo );
    }
    if( Res->RedoAction )       FreeUndo( Res->RedoAction );
    Res->UndoStack = Res->RedoAction = 0;

    if( Res->LayerNames ) {
        for( i = 0; i < Res->NumLayers; i++ ) {
            if( Res->LayerNames[i] )    nfree( Res->LayerNames[i] );
        }
        nfree( Res->LayerNames );
    }
    if( Res->LayerFlags )
        nfree( Res->LayerFlags );
    if( Res->LayerList )
        nfree( Res->LayerList );
    if( Res->LastList )
        nfree( Res->LastList );
    if( Res->Paper >= 0 )
        vp_destroy( Res->Paper );
    if( Res->Drv )
        nfree( Res->Drv );
    if( Res->MD.FillBits )
        FreeMem( Res->MD.FillBits,  STATIC_RGB*DP_SIZE*Depth*sizeof(short) );
    if( Res->MD.LineBits )
        FreeMem( Res->MD.LineBits,  NUM_PATT * LP_SIZE * sizeof(short) );
    if( Res->MD.MyWindow ) {
        ClearMenuStrip( Res->MD.MyWindow );
        if( Snoozing )  ClearPointer( Res->MD.MyWindow );
        ClearQueue();
        if(     GadWindow || StatusWindow ||
                (Res->NextProject && Res->NextProject->MD.MyWindow) ||
                (Res != ProjList && ProjList->MD.MyWindow)      )
            CloseWindowSafely( Res->MD.MyWindow, 1 );
        else
            CloseWindowSafely( Res->MD.MyWindow, 0 );
    }

    if( Res->Trapping )         nfree( Res->Trapping );
    if( Res->LineColors )       nfree( Res->LineColors );
    if( Res->ColorMap )         nfree( Res->ColorMap );
    if( Res->ColorNames ) {
        for( i = 0; i < Res->NumColors; i++ ) {
            if( Res->ColorNames[i] )    nfree( Res->ColorNames[i] );
        }
        nfree( Res->ColorNames );
    }
    nfree( Res );

    *Which = (Project *)0;
}


int CloseProj( void )
{
    Project
        *NewProj;
    int
        RetValue;

    if( !Proj ) return 0;

    RetValue = 0;
    while( GadgetSP > 0 ) {
        DoCommand( CANCEL, 0, 0, CurrGadget );
    }

    if( !GadWindow ) {
        if( !ProjList->NextProject ) {
            if( !OKToClose() ) {
                return 0;
            }
            if( !GetString("Really quit?","Yes","No",(char *)0,0) ) {
                return 0;
            }
            RetValue = 1;
        }
        else {
            if( Proj->MD.MyWindow == ReqWindow ) {
                if( Proj->NextProject ) {
                    ReqWindow = Proj->NextProject->MD.MyWindow;
                }
                else {
                    ReqWindow = ProjList->MD.MyWindow;
                }
                DrawProcess->pr_WindowPtr = (APTR)ReqWindow;
            }
        }
    }

    if( !Proj->Saved ) {
        if( !GetString( "Current changes will be lost!",
                        "OK", "Cancel",(char *)0, 0 ) )
        {
            return 0;
        }
    }

    if( RetValue )      return 1;

    if( ProjList == Proj ) {
        ProjList = Proj->NextProject;
    }
    else {
        for(    NewProj = ProjList;
                NewProj->NextProject != Proj;
                NewProj = NewProj->NextProject )
            /* NOTHING */;
        NewProj->NextProject = Proj->NextProject;
    }

    StartSnooze();
    UnSelect( -1 );

    if( Proj->GridOn != (ProjList?ProjList->GridOn:0) )
        GadHighlight( GM_LOCK, ProjList ? ProjList->GridOn : 0 );
    if( Proj->GridDisp != (ProjList?ProjList->GridDisp:0) )
        GadHighlight( GM_DISP, ProjList ? ProjList->GridDisp : 0 );
    if( !(Proj->Magnets) != !(ProjList?ProjList->Magnets:0) )
        GadHighlight( VM_GRAVITY, ProjList ? (ProjList->Magnets != 0) : 0 );
    MakeMagnet();
    FreeAll();
#if 0
    if( !ProjList ) {
        CloseStatus();
        CloseCoords();
    }
#endif
    DestroyProject( &Proj );
    EndSnooze();

    Proj = ProjList;
    if( Proj )                  UpdateStatus();
    return RetValue;
}


#include "info1.h"
#include "info2.h"

static struct Image
    IconImage1 = {
        0, 0, icon_normal_W, icon_normal_H, icon_normal_D,
        icon_normal_bits,
        0x0003, 0x0000
    },
    IconImage2 = {
        0, 0, icon_hilite_W, icon_hilite_H, icon_hilite_D,
        icon_hilite_bits,
        0x0003, 0x0000
    };
static char
    *ToolTypes[1] = {0};
static struct DiskObject
    ProjIcon = {
        WB_DISKMAGIC, WB_DISKVERSION,           /* do_Magic, do_Version */
        {                                       /* do_Gadget */
            0,                                  /* NextGadget */
            0,0, icon_normal_W,icon_normal_H+1, /* Left, top, width, height */
            GFLG_GADGIMAGE | GFLG_GADGHIMAGE,   /* Flags */
            GACT_IMMEDIATE | GACT_RELVERIFY,    /* Activation */
            GTYP_BOOLGADGET,                    /* GadgetType */
            (APTR)&IconImage1,                  /* GadgetRender */
            (APTR)&IconImage2,                  /* SelectRender */
            0,                                  /* Gadget text */
            0,                                  /* MutualExclude */
            0,                                  /* SpecialInfo */
            0,                                  /* GadgetID */
            0,                                  /* UserData */
        },
        WBPROJECT,                              /* do_Type */
#ifdef FFP
                "PV:ProVector.FFP",             /* do_DefaultTool */
#else
                "PV:ProVector",                 /* do_DefaultTool */
#endif
        (STRPTR *) ToolTypes,                   /* do_ToolTypes */
        NO_ICON_POSITION, NO_ICON_POSITION,     /* do_CurrentX, do_CurrentY */
        0,                                      /* do_DrawerData */
        0,                                      /* do_ToolWindow */
        20000                                   /* do_StackSize */
    };

void SaveIcon( char *FileName )
{
    (void)PutDiskObject( FileName, &ProjIcon );
}

/*** EOF project.c ***/
