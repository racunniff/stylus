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
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <libraries/dosextens.h>
#include <workbench/workbench.h>
#include <dos/var.h>

#include "all_protos.h"

#undef NULL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp

#include "driver.h"
#include "request.h"
#include "image.h"

#define NVERTS          1500
#define NUM_VERTS       600
#define MAXDEPTH        8

char
    Version[] = "$VER: ILBM 3.8 (8.4.95)";

typedef unsigned char
    DitherCell[4][4];
int
    BUFF_XSIZE = 320,
    BUFF_YSIZE = 200;
unsigned char
    *RedLine,
    *GreenLine,
    *BlueLine;
char
    TRUESTR[] = "TRUE",
    Buff[256],
    Buff0[400],
    DirName[320];
extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;
int
    DoMono = 0,
    GetReq = 1;

/* Prototypes */
void
    CB( int, ReqGadget *, int, int, int ),
    ParseOpt( char *s ),
    InitPatts( void ),
    TermPatts( void ),
    MakeColor( int, int, int, unsigned short * ),
    CookBits( unsigned char *, int, unsigned short *, int, int ),
    FillDither( int, int, int, DitherCell );
int
    FindLineColor( int, int, int );
extern void
    IBits0( void *, void *, int ),
    IBits1( void *, void *, int ),
    IBits2( void *, void *, int ),
    IBits3( void *, void *, int ),
    IBits4( void *, void *, int ),
    IBits5( void *, void *, int ),
    IBits6( void *, void *, int ),
    IBits7( void *, void *, int ),
    Bits0( void *, void *, int ),
    Bits1( void *, void *, int ),
    Bits2( void *, void *, int ),
    Bits3( void *, void *, int ),
    Bits4( void *, void *, int ),
    Bits5( void *, void *, int ),
    Bits6( void *, void *, int ),
    Bits7( void *, void *, int );

ReqGadget
    GList[] = {
        {  40, 40, 320, 100, 0, "ILBM v3.0" },

        /* The file request button */
        {   4,  4,  40,  10, G_BUTTON|C_RELEASE, "File", CB },

        /* The string/integer gadgets */
/*2*/   {  60,  4, 240,  12, G_STRING|S_SELECTED, 0, 0, 0, 400, Buff0 },
/*3*/   {  30, 24,  60,  12, G_INTEGER, "X:", },
/*4*/   {  30, 44,  60,  12, G_INTEGER, "Y:", },
/*5*/   { 163, 24,  60,  12, G_INTEGER, "X DPI:", },
/*6*/   { 163, 44,  60,  12, G_INTEGER, "Y DPI:", },
/*7*/   { 163, 64,  60,  12, G_INTEGER, "Depth:", },

        /* The boolean gadgets */
/*8*/   { 242, 24,  60,  12, G_TOGGLE|S_SELECTED|C_RELEASE, "Hires", CB },
/*9*/   { 242, 44,  60,  12, G_TOGGLE|C_RELEASE,            "Lace",  CB },
/*10*/  { 242, 64,  60,  12, G_TOGGLE|S_SELECTED,           "Dither" },
/*11*/  {   4, 64,  64,  12, G_TOGGLE|S_SELECTED,           "Patterns" },
        /* The OK/Cancel gadgets */
/*12*/  {  66, 84,  60,  12, G_BUTTON|M_OK,       "OK" },
/*13*/  { 192, 84,  60,  12, G_BUTTON|M_CANCEL,   "Cancel" },
    };
long
    XMax = 640, YMax = 200, XDPI = 64, YDPI = 29, VModes = HIRES, Depth = 3,
    DoDither = 1, NumColor = 8, DoPatts = 1;
FILE
    *OutFile,
    *SaveHeader( char *, int, int, int, long );
void
    *WindowPtr;
unsigned short __attribute__((chip))
    FillPat[8] = {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF};
unsigned short
    *ActualRaster[8];
unsigned char
    Background,
    *RGB,
    ColorMap[256*3];
char
    *ChipMsg = "Out of CHIP RAM";
struct RastPort
    *MyScreen;
extern struct GfxBase
    *GfxBase;
struct TmpRas
    MyTmpRas;
struct AreaInfo
    MyAreaInfo;

/* WYSIWYG stuff */
struct RastPort
    ClipRP,
    TempRP;
struct BitMap
    ClipBM,
    TempBM,
    BM;
int
    DoingClipPath = 0;

Properties
    Prop;
char
    **ToolType;
struct DiskObject
    *DiskObj,
    *GetDiskObject();
struct Library
    *IconBase;

Image
    *Images;

void BM_ClipPath( Driver D, void *Poly, int NumVerts );
void BM_EndClip( Driver D );
void BM_Advance( Driver D, int LastX );
void BM_Line( Driver D, int X1, int Y1, int X2, int Y2 );
void BM_Polygon( Driver D, void *Poly, int NumVerts );
void BM_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join );
void BM_SetPolyType( Driver D, int Typ, int Val, int FCol );
void BM_DefRast( Driver, char *, int );
void BM_Raster( Driver, int, void * );
void InitColorMap( void );
void InitMonoMap( void );
void CMYKtoRGB( int, int, int, int, int *, int *, int * );

char *MyGetenv( char *Name )
{
    static char
        Result[512];
    int
        Len;

    Len = GetVar( Name, Result, 511, LV_VAR | GVF_GLOBAL_ONLY );
    if( Len < 0 )       return 0;

    Result[511] = 0;
    return Result;
}

void MyPutenv( char *Name )
{
    char
        *EQPos;

    EQPos = strchr( Name, '=' );
    if( !EQPos )        return;

    *EQPos = 0;
    (void)SetVar( Name, EQPos+1, strlen(EQPos+1), LV_VAR | GVF_GLOBAL_ONLY );
}


int main( int argc, char **argv )
{
    struct Process
        *MyProcess;
    static char
        EnvVar[512];
    char
        *s;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            BM_Polygon,
            BM_Line,
            0,                  /* PolyLine */
            0,                  /* DefFont */
            0,                  /* DrawChar */
            BM_DefRast,         /* DefRast */
            BM_Raster,          /* Raster */
            BM_SetLineType,
            BM_SetPolyType,
            BM_ClipPath,
            BM_EndClip,
            BM_Advance,
            0,                  /* NewPage */
            0,                  /* Abort */
            0, 0,               /* XY DPI */
            0, 0, 0, 0,         /* XY Pos, XYSize */
            0, 0, 1, 1,         /* RemXY, NumHV */
            0,                  /* NumPasses */
            16,                 /* GradQuality */
            DC_RASTERS | DC_COLORS | DC_CLIPS,  /* Capabilities */
            16, 16, 1, 1,       /* LPad, RPad, TPad, BPad */
        };
    struct RastPort
        RP;
    int
        r, g, b,
        c, m, y, k,
        i, OK;
    WORD
        *AreaBuffer;
    PLANEPTR
        Render;
    void
        *malloc();

    if( !argc ) exit( 1 );

    GList[3].IVal = XMax; GList[4].IVal = YMax;
    GList[5].IVal = XDPI; GList[6].IVal = YDPI;
    GList[7].IVal = Depth;

    /* Get .info file stuff */
    IconBase = (void *)OpenLibrary( "icon.library", 33L );
    if( IconBase ) {
        DiskObj = GetDiskObject( argv[0] );
        if( DiskObj ) {
            for(        ToolType = (char **) DiskObj->do_ToolTypes;
                        ToolType && *ToolType;
                        ToolType++ )
            {
                ParseOpt( *ToolType );
            }
            FreeDiskObject( DiskObj );
        }
        CloseLibrary( IconBase );
    }

    for( argc--, argv++; argc; argc--, argv++ ) {
        ParseOpt( argv[0] );
    }

    if( !Prop ) {
        exit( 1 );
    }

    if( Prop->Version != PV_VERSION ) {
        exit( 1 );
    }

    if( !InitRequest() )        exit( 1 );

    MyIntScr = Prop->PV_Screen;

    if( GetReq ) {
        s = MyGetenv( "PV/ILBMExportPath" );
        if( s ) {
            (void)strcpy( Buff0, s );
        }
        OK = GetRequest( GList, 14 );
        if( OK ) {
            (void)sprintf( EnvVar, "PV/ILBMExportPath=%s", Buff0 );
            MyPutenv( EnvVar );
        }
    }
    else {
        OK = 1;
    }

    if( !OK || !*Buff0 ) {
        TermRequest();
        return 0;
    }

    XMax = GList[3].IVal;       YMax = GList[4].IVal;
    XDPI = GList[5].IVal;       YDPI = GList[6].IVal;
    Depth = GList[7].IVal;
    if( Depth < 1 ) {
        Depth = 1;
    }
    else if( Depth > MAXDEPTH ) {
        Depth = MAXDEPTH;
    }

    if( GList[8].Flags & S_SELECTED )   VModes |= HIRES;
    else                                VModes &= ~HIRES;

    if( GList[9].Flags & S_SELECTED )   VModes |= LACE;
    else                                VModes &= ~LACE;

    if( GList[10].Flags & S_SELECTED )  DoDither = 1;
    else                                DoDither = 0;

    if( GList[11].Flags & S_SELECTED )  DoPatts = 1;
    else                                DoPatts = 0;

    if( BUFF_XSIZE > XMax )     BUFF_XSIZE = XMax;
    if( BUFF_YSIZE > YMax )     BUFF_YSIZE = YMax;

    Driv.CurrXSize = BUFF_XSIZE;
    Driv.CurrYSize = BUFF_YSIZE;

    NumColor = 1 << Depth;
    Driv.X_DPI = XDPI;
    Driv.Y_DPI = YDPI;
    Driv.NumHoriz = XMax / BUFF_XSIZE;
    Driv.NumVert = YMax / BUFF_YSIZE;
    Driv.RemXSize = XMax % BUFF_XSIZE;
    Driv.RemYSize = YMax % BUFF_YSIZE;

    /* Convert the CMYK colormap to RGB */
    RGB = malloc( 3*Prop->NumColor );
    if( !RGB ) {
        exit( 1 );
    }
    for( i = 0; i < Prop->NumColor; i++ ) {
        c = Prop->ColorMap[4*i  ];
        m = Prop->ColorMap[4*i+1];
        y = Prop->ColorMap[4*i+2];
        k = Prop->ColorMap[4*i+3];
        CMYKtoRGB( c, m, y, k, &r, &g, &b );
        RGB[3*i  ] = r;
        RGB[3*i+1] = g;
        RGB[3*i+2] = b;
    }

    if( Depth < 3 )     DoMono = 1;
    if( DoMono ) {
        InitMonoMap();
    }
    else {
        InitColorMap();
    }

    for( i = 0; i < Depth; i++ ) {
        ActualRaster[i] = malloc( ((15+XMax)/16)*2*BUFF_YSIZE );
        if( !ActualRaster[i] ) {
            TermRequest();
            return -1;
        }
    }

    InitBitMap( &BM, Depth, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    for( i = 0; i < Depth; i++ ) {
        BM.Planes[i] = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
        if( !BM.Planes[i] ) {
            for( i--; i >= 0; i-- ) {
                FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
            }
            TermRequest();
            return -1;
        }
    }

    InitRastPort( &RP );
    RP.BitMap = &BM;
    MyScreen = &RP;

    AreaBuffer = (WORD *)AllocMem(      NVERTS * sizeof(WORD),
                                        MEMF_CHIP | MEMF_PUBLIC );
    if( !AreaBuffer ) {
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
        }
        TermRequest();
        return -1;
    }

    Render = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
    if( !Render ) {
        FreeMem( AreaBuffer, NVERTS*sizeof(WORD) );
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
        }
        TermRequest();
        return -1;
    }

    InitArea( &MyAreaInfo, AreaBuffer, NUM_VERTS );
    MyScreen->AreaInfo = &MyAreaInfo;
    MyScreen->TmpRas = InitTmpRas( &MyTmpRas, Render,
                                        RASSIZE( BUFF_XSIZE+32, BUFF_YSIZE+2 ) );

    SetDrMd( MyScreen, JAM1 );
    SetRast( MyScreen, Background );            /* White background */

    if( DoPatts )       InitPatts();

    if( DoPatts ) {
        Driv.DeviceCaps |= DC_CLIPS;
    }
    else {
        Driv.DeviceCaps &= ~DC_CLIPS;
    }


    OutFile = SaveHeader( Buff0, Depth, XMax, YMax, VModes );
    if( !OutFile ) {
        MyProcess->pr_WindowPtr = OldWin;

        FreeRaster( Render, BUFF_XSIZE+32, BUFF_YSIZE+2 );
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
        }
        FreeMem( AreaBuffer, NVERTS*sizeof(WORD) );
        TermRequest();
        return -1;
    }


    (*Prop->DisplayAll)( &Driv );

    if( DoPatts )       TermPatts();

    MyProcess = (void *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    fclose( OutFile );

    MyProcess->pr_WindowPtr = OldWin;

    FreeRaster( Render, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    for( i = 0; i < Depth; i++ ) {
        FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
    }
    FreeMem( AreaBuffer, NVERTS*sizeof(WORD) );
    TermRequest();
}


void InitColorMap( void )
{
    int
        i, r, g, b;

    switch( Depth ) {
    case 3 :
        for( i = 0; i < 8; i++ ) {
            ColorMap[3*i  ] = (i & 4) ? 255 : 0;
            ColorMap[3*i+1] = (i & 2) ? 255 : 0;
            ColorMap[3*i+2] = (i & 1) ? 255 : 0;
        }
        Background = 7;
        break;
    case 4 :
        for( i = 0; i < 16; i++ ) {
            ColorMap[3*i  ] = (i & 8) ? 255 : 0;
            ColorMap[3*i+1] = 85*((i & 6) >> 1);
            ColorMap[3*i+2] = (i & 1) ? 255 : 0;
        }
        Background = 15;
        break;
    case 5 :
        for( i = 0; i < 27; i++ ) {
            r = i / 9;
            g = (i % 9) / 3;
            b = i % 3;
            ColorMap[3*i  ] = 127*r;
            ColorMap[3*i+1] = 127*g;
            ColorMap[3*i+2] = 127*b;
        }
        Background = 26;
        break;
    case 6 :
        for( i = 0; i < 64; i++ ) {
            r = i / 16;
            g = (i % 16) / 4;
            b = i % 4;
            ColorMap[3*i  ] = 85*r;
            ColorMap[3*i+1] = 85*g;
            ColorMap[3*i+2] = 85*b;
        }
        Background = 63;
        break;
    case 7 :
        for( i = 0; i < 125; i++ ) {
            r = i / 25;
            g = (i % 25) / 5;
            b = i % 5;
            ColorMap[3*i  ] = (255*r+2)/4;
            ColorMap[3*i+1] = (255*g+2)/4;
            ColorMap[3*i+2] = (255*b+2)/4;
        }
        Background = 124;
        break;
    case 8 :
        for( i = 0; i < 216; i++ ) {
            r = i / 36;
            g = (i % 36) / 6;
            b = i % 6;
            ColorMap[3*i  ] = (255*r+2)/5;
            ColorMap[3*i+1] = (255*g+2)/5;
            ColorMap[3*i+2] = (255*b+2)/5;
        }
        Background = 215;
        break;
    }
}


void InitMonoMap( void )
{
    int
        i, g, m;

    Background = m = (1<<Depth) - 1;
    for( i = 0; i <= m; i++ ) {
        g = (255*i + m/2) / m;
        ColorMap[3*i] = ColorMap[3*i+1] = ColorMap[3*i+2] = g;
    }
}


void ParseOpt( char *s )
{
    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( Buff0, s + 5, 400 );
    }
    else if( strnicmp( s, "MONO=", 5 ) == 0 ) {
        DoMono = stricmp( s + 5, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "X=", 2 ) == 0 ) {
        GList[3].IVal = atoi( s + 2 );
    }
    else if( strnicmp( s, "Y=", 2 ) == 0 ) {
        GList[4].IVal = atoi( s + 2 );
    }
    else if( strnicmp( s, "XDPI=", 5 ) == 0 ) {
        GList[5].IVal = atoi( s + 5 );
    }
    else if( strnicmp( s, "YDPI=", 5 ) == 0 ) {
        GList[6].IVal = atoi( s + 5 );
    }
    else if( strnicmp( s, "DEPTH=", 6 ) == 0 ) {
        GList[7].IVal = atoi( s + 6 );
    }
    else if( strnicmp( s, "HIRES=", 6 ) == 0 ) {
        if( stricmp( s + 6, TRUESTR ) == 0 )
            GList[8].Flags |= S_SELECTED;
        else
            GList[8].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "LACE=", 5 ) == 0 ) {
        if( stricmp( s + 5, TRUESTR ) == 0 )
            GList[9].Flags |= S_SELECTED;
        else
            GList[9].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "DITHER=", 7 ) == 0 ) {
        if( stricmp( s + 7, TRUESTR ) == 0 )
            GList[10].Flags |= S_SELECTED;
        else
            GList[10].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "PATTS=", 6 ) == 0 ) {
        if( stricmp( s + 6, TRUESTR ) == 0 )
            GList[11].Flags |= S_SELECTED;
        else
            GList[11].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "PROP=", 5 ) == 0 ) {
        Prop = (Properties)atoi( s + 5 );
    }
    else if( strnicmp( s, "WIN=", 4 ) == 0 ) {
        WindowPtr = (void *)atoi( s + 4 );
    }
    else if( strnicmp( s, "ASKUSER=", 8 ) == 0 ) {
        GetReq = stricmp( s + 8, TRUESTR ) == 0;
    }
    else if( strnicmp( s, "BUFF_W=", 7 ) == 0 ) {
        BUFF_XSIZE = atoi( s + 7 );
    }
    else if( strnicmp( s, "BUFF_H=", 7 ) == 0 ) {
        BUFF_YSIZE = atoi( s + 7 );
    }
}


void CB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    switch( Which ) {
    case 1 :    /* FILE */
        MyIntWin = GetGadWin( GList );
        if( GetFileName( DirName, Buff, "Save ILBM:" ) ) {
            strcpy( Buff0, DirName );
            if( *DirName && (DirName[ strlen( DirName ) - 1 ] != ':') &&
                            (DirName[ strlen( DirName ) - 1 ] != '/') )
            {
                strcat( Buff0, "/" );
            }
            strcat( Buff0, Buff );
            ModifyGad( GList, 2 );
        }
        break;

    case 8 :    /* HIRES */
        if( GList[8].Flags & S_SELECTED ) {
            GList[3].IVal *= 2;
            GList[5].IVal *= 2;
        }
        else {
            GList[3].IVal /= 2;
            GList[5].IVal /= 2;
        }
        ModifyGad( GList, 3 );
        ModifyGad( GList, 5 );
        break;
    case 9 :    /* LACE */
        if( GList[9].Flags & S_SELECTED ) {
            GList[4].IVal *= 2;
            GList[6].IVal *= 2;
        }
        else {
            GList[4].IVal /= 2;
            GList[6].IVal /= 2;
        }
        ModifyGad( GList, 4 );
        ModifyGad( GList, 6 );
        break;
    }
}


void CMYKtoRGB( int C, int M, int Y, int K, int *R, int *G, int *B )
{
    C += K; M += K; Y += K;
    if( C > 255 )       C = 255;
    if( M > 255 )       M = 255;
    if( Y > 255 )       Y = 255;

    *R = 255 - C;
    *G = 255 - M;
    *B = 255 - Y;
}

void InitPatts( void )
{
    int
        i;

    InitBitMap( &ClipBM, Depth, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    ClipBM.Planes[0] = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
    if( !ClipBM.Planes[0] ) {
        DoPatts = 0;
        return;
    }
    InitRastPort( &ClipRP );
    ClipRP.BitMap = &ClipBM;
    for( i = 1; i < Depth; i++ ) {
        ClipBM.Planes[i] = ClipBM.Planes[0];
    }

    InitBitMap( &TempBM, Depth, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    for( i = 0; i < Depth; i++ ) {
        TempBM.Planes[i] = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
        if( !TempBM.Planes[i] ) {
            for( i--; i >= 0; i-- ) {
                FreeRaster( TempBM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
            }
            FreeRaster( ClipBM.Planes[0], BUFF_XSIZE+32, BUFF_YSIZE+2 );
            DoPatts = 0;
            return;
        }
    }
    InitRastPort( &TempRP );
    TempRP.BitMap = &TempBM;

    /* Set up TmpRas */
    ClipRP.AreaInfo = TempRP.AreaInfo = &MyAreaInfo;
    ClipRP.TmpRas = TempRP.TmpRas = &MyTmpRas;
    return;
}


void TermPatts( void )
{
    int
        i;

    for( i = 0; i < Depth; i++ ) {
        FreeRaster( TempBM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
    }
    FreeRaster( ClipBM.Planes[0], BUFF_XSIZE+32, BUFF_YSIZE+2 );
}


FILE *SaveHeader( char *Name, int Depth, int XMax, int YMax, long VModes )
{
    FILE
        *OutFile;
    long
        TLong;
    short
        TShort,
        XMin, YMin,
        NumX, NumY;
    char
        TByte;

    /* Open the file */
    OutFile = fopen( Name, "w" );
    if( OutFile == (FILE *)0 ) {
        return 0;
    }

    /* Round to nearest word address */
    XMin = YMin = 0;
    XMax = (XMax + 15) & 0xFFF0;
    NumX = XMax;
    NumY = YMax;

    /* Write the header */
    fwrite( "FORM", 1, 4, OutFile );                    /* Global header */
    TLong = 60 + 3 * (1<<Depth) + (NumX >> 3) * NumY * Depth;
    fwrite( (char *)&TLong, 1, 4, OutFile );            /* Global size */
    fwrite( "ILBM", 1, 4, OutFile );                    /* ILBM header */
    fwrite( "BMHD", 1, 4, OutFile );                    /* BitMapHeaDer */
    TLong = 20;
    fwrite( (char *)&TLong, 1, 4, OutFile );            /* ChunkSize */
    fwrite( (char *)&NumX, 1, 2, OutFile );             /* Width */
    fwrite( (char *)&NumY, 1, 2, OutFile );             /* Height */
    fwrite( (char *)&XMin, 1, 2, OutFile );             /* XPos */
    fwrite( (char *)&YMin, 1, 2, OutFile );             /* YPos */
    TByte = Depth;
    fwrite( &TByte, 1, 1, OutFile );                    /* Depth */
    TByte = 0;
    fwrite( &TByte, 1, 1, OutFile );                    /* Mask */
    fwrite( &TByte, 1, 1, OutFile );                    /* Compression */
    fwrite( &TByte, 1, 1, OutFile );                    /* Pad */
    TShort = 0;
    fwrite( (char *)&TShort, 1, 2, OutFile );           /* TransColor */
    TByte = (VModes & HIRES) ? 20 : 10;
    fwrite( &TByte, 1, 1, OutFile );                    /* XAspect */
    TByte = (VModes & LACE) ? 22 : 11;
    fwrite( &TByte, 1, 1, OutFile );                    /* YAspect */
    TShort = NumX;
    fwrite( (char *)&TShort, 1, 2, OutFile );           /* PageWidth */
    TShort = NumY;
    fwrite( (char *)&TShort, 1, 2, OutFile );           /* PageHeight */

    fwrite( "CMAP", 1, 4, OutFile );            /* CMAP header */
    TLong = 3 * (1 << Depth);
    fwrite( (char *)&TLong, 1, 4, OutFile );    /* ChunkSize */
    fwrite( (char *)ColorMap, 1, TLong, OutFile );      /* Color map */

    fwrite( "CAMG", 1, 4, OutFile );                    /* CAMG header */
    TLong = 4;
    fwrite( (char *)&TLong, 1, 4, OutFile );            /* CAMG size */
    TLong = VModes;
    fwrite( (char *)&TLong, 1, 4, OutFile );            /* ViewModes */

    fwrite( "BODY", 1, 4, OutFile );                    /* Body header */
    NumX >>= 3;                                         /* Get byte width */
    TLong = NumX * NumY * Depth;
    fwrite( (char *)&TLong, 1, 4, OutFile );            /* Chunk size */

    return OutFile;
}


void SaveBitmap( FILE *OutFile, int NumX, int NumY, int Depth )
{
    long
        BytesPerRow;
    int
        i, j;

    NumX = (NumX + 15) & 0xFFF0;

    /* Write the data */
    BytesPerRow = NumX / 8;

    for( i = 0; i < NumY; i++ ) {
        for( j = 0; j < Depth; j++ ) {
            fwrite(     ((char *)ActualRaster[j]) + BytesPerRow*i,
                                1, BytesPerRow,
                                OutFile );
        }
    }
}


int FindLineColor( int r, int g, int b )
{
    if( (Depth < 3) || DoMono ) {
        g = RGB_TO_I(r,g,b);
        switch( Depth ) {
        case 1 :        return g >> 7;
        case 2 :        return g >> 6;
        case 3 :        return g >> 5;
        case 4 :        return g >> 4;
        case 5 :        return g >> 3;
        case 6 :        return g >> 2;
        case 7 :        return g >> 1;
        case 8 :        return g;
        }
    }
    else {
        switch( Depth ) {
        case 3 :
            r = (r > 127) ? 4 : 0;
            g = (g > 127) ? 2 : 0;
            b = (b > 127) ? 1 : 0;
            return r | g | b;
        case 4 :
            if( (r == g) && (g == b) ) {
                return (r > 127) ? 15 : 0;
            }
            else {
                r = (r > 127) ? 8 : 0;
                g = (g / 64) << 1;
                b = (b > 127) ? 1 : 0;
                return r | g | b;
            }
        case 5 :
            return 9*(r/86) + 3*(g/86) + (b/86);
        case 6 :
            return 16*(r/64) + 4*(g/64) + (b/64);
        case 7 :
            return 25*(r/52) + 5*(g/52) + (b/52);
        case 8 :
            return 36*(r/43) + 6*(g/43) + (b/43);
        }
    }
}


#define FN(n)   (n>7)?(n*17-1):(n*17)
static int
    Dither[4][4] = {
        { FN( 0), FN( 8), FN( 2), FN(10) },
        { FN(12), FN( 4), FN(14), FN( 6) },
        { FN( 3), FN(11), FN( 1), FN( 9) },
        { FN(15), FN( 7), FN(13), FN( 5) },
    };

#define DITHER2(n,i,j)          (Dither[(i)%4][(j)%4] < (n))
#define DITHER3(n,i,j)          ((2*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER4(n,i,j)          ((3*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER5(n,i,j)          ((4*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER6(n,i,j)          ((5*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER8(n,i,j)          ((7*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER16(n,i,j)         ((15*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER32(n,i,j)         ((31*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER64(n,i,j)         ((63*(n)+Dither[(i)%4][(j)%4])/255)
#define DITHER128(n,i,j)        ((127*(n)+Dither[(i)%4][(j)%4])/255)


void MakeColor( int Red, int Green, int Blue, unsigned short *Bits )
{
    unsigned char
        Dith[4][4];
    int
        Plane, Mask, Bit, BitSrc,
        i, j;

    FillDither( Red, Green, Blue, Dith );
    BitSrc = 0x8888;
    for( Mask = 0x0001, Plane = 0; Plane < Depth; Mask <<= 1, Plane++ ) {
        for( i = 0; i < 4; i++ ) {
            Bits[ Plane*4 + i ] = 0x0000;
            for( Bit = BitSrc, j = 0; j < 4; Bit >>= 1, j++ ) {
                if( Dith[i][j] & Mask ) {
                    Bits[ Plane*4 + i ] |= Bit;
                }
            }
        }
    }
}


void FillDither( int r, int g, int b, DitherCell Res )
{
    int
        i, j, dr, dg, db;

    if( (Depth < 3) || DoMono ) {
        g = RGB_TO_I(r,g,b);
        switch( Depth ) {
        case 1 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER2(g,i,j);
            }
            break;
        case 2 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER4(g,i,j);
            }
            break;
        case 3 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER8(g,i,j);
            }
            break;
        case 4 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER16(g,i,j);
            }
            break;
        case 5 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER32(g,i,j);
            }
            break;
        case 6 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER64(g,i,j);
            }
            break;
        case 7 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER128(g,i,j);
            }
            break;
        case 8 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = g;
            }
            break;
        }
    }
    else {
        switch( Depth ) {
        case 3 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                dr = DITHER2(r,i,j) ? 4 : 0;
                dg = DITHER2(g,i,j) ? 2 : 0;
                db = DITHER2(b,i,j) ? 1 : 0;
                Res[i][j] = dr | dg | db;
            }
            break;
        case 4 :
            if( (r == g) && (g == b) ) {
                for( i = 0; i < 4; i++ )        for( j = 0; j < 4; j++ ) {
                    Res[i][j] = DITHER2(r,i,j) ? 15 : 0;
                }
            }
            else {
                for( i = 0; i < 4; i++ )        for( j = 0; j < 4; j++ ) {
                    dr = DITHER2(r,i,j) ? 8 : 0;
                    dg = DITHER4(g,i,j) << 1;
                    db = DITHER2(b,i,j) ? 1 : 0;
                    Res[i][j] = dr | dg | db;
                }
            }
            break;
        case 5 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                dr = DITHER3(r,i,j);
                dg = DITHER3(g,i,j);
                db = DITHER3(b,i,j);
                Res[i][j] = 9*dr+ 3*dg + db;
            }
            break;
        case 6 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                dr = DITHER4(r,i,j);
                dg = DITHER4(g,i,j);
                db = DITHER4(b,i,j);
                Res[i][j] = 16*dr + 4*dg + db;
            }
            break;
        case 7 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                dr = DITHER5(r,i,j);
                dg = DITHER5(g,i,j);
                db = DITHER5(b,i,j);
                Res[i][j] = 25*dr + 5*dg + db;
            }
            break;
        case 8 :
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                dr = DITHER6(r,i,j);
                dg = DITHER6(g,i,j);
                db = DITHER6(b,i,j);
                Res[i][j] = 36*dr + 6*dg + db;
            }
            break;
        }
    }
}


void BM_ClipPath( Driver D, void *Poly, int NumVerts )
{
    short
        *Points;
    int
        i, x1, y1;
    struct RastPort
        *RP;

    DoingClipPath = 1;

    /* Copy the data from the RastPort */
    RP = MyScreen;
    ClipBlit( RP, 0, 0, &TempRP, 0, 0, BUFF_XSIZE+32, BUFF_YSIZE+2, 0xC0 );

    /* Set up patterns */
    ClipRP.Mask = 1;
    SetRast( &ClipRP, 0 );
    if( !NumVerts ) {
        ClipRP.Mask = 0xFF;
        return;
    }
    SetAfPt( &ClipRP, FillPat, 3 );
    SetAPen( &ClipRP, 1 );
    SetDrMd( &ClipRP, JAM1 );

    /* Draw the polygon we're clipping to */
    Points = Poly;
    x1 = Points[0];     y1 = Points[1];
    AreaMove( &ClipRP, x1+16, y1+1 );
    for( i = 1; i < NumVerts && i < NUM_VERTS; i++ ) {
        if( ((unsigned short *)Points)[2*i] == 0x8000 ) {
            AreaDraw( &ClipRP, x1+16, y1+1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            AreaMove( &ClipRP, x1+16, y1+1 );
        }
        else {
            AreaDraw( &ClipRP, Points[2*i]+16, Points[2*i+1]+1 );
        }
    }
    AreaDraw( &ClipRP, x1+16, y1+1 );
    AreaEnd( &ClipRP );

    ClipRP.Mask = 0xFF;
}


void BM_EndClip( Driver D )
{
    if( !DoingClipPath )        return;

    DoingClipPath = 0;

    ClipBlit( &ClipRP, 0, 0, &TempRP, 0,0, BUFF_XSIZE+32,BUFF_YSIZE+2,0x80 );
    ClipBlit( &ClipRP, 0, 0, MyScreen, 0,0, BUFF_XSIZE+32,BUFF_YSIZE+2,0x20 );
    ClipBlit( &TempRP, 0, 0, MyScreen, 0,0, BUFF_XSIZE+32,BUFF_YSIZE+2,0xE0 );
}


void BM_Advance( Driver D, int LastX )
{
    static int CurrX;
    int d, i, j, nx, ny, xs;
    unsigned short *src, *dst;

    nx = (D->CurrXSize+15)/16;          /* Number of words across */
    ny = D->CurrYSize;
    xs = (XMax + 15)/16;                /* Number of words across buffer */

    for( d = 0; d < Depth; d++ ) {
        src = (unsigned short *)MyScreen->BitMap->Planes[d];
        src += (BUFF_XSIZE+15+32)/16 + 1;       /* Start at (16,1) */
        dst = ActualRaster[d] + CurrX;
        for( j = 0; j < ny; j++ ) {
            for( i = 0; i < nx; i++ ) {
                dst[i] = src[i];
            }
            src += (BUFF_XSIZE+15+32)/16;
            dst += xs;
        }
    }

    if( LastX ) {
        CurrX = 0;
        SaveBitmap( OutFile, XMax, ny, Depth );
    }
    else {
        CurrX += nx;
    }
    SetDrMd( MyScreen, JAM1 );
    SetRast( MyScreen, Background );            /* White background */
}


long
    DoEdge, DoFill;

void BM_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    struct RastPort
        *RP;

    if( !DoEdge )       return;

    if( DoingClipPath ) RP = &TempRP;
    else                RP = MyScreen;

    Move( RP, X1+16, Y1+1 );
    Draw( RP, X2+16, Y2+1 );
}


void BM_Polygon( Driver D, void *Poly, int NumVerts )
{
    struct RastPort
        *RP;
    short
        *Points;
    int
        i, x1, y1;

    if( !DoFill )       return;

    if( DoingClipPath ) RP = &TempRP;
    else                RP = MyScreen;

    Points = Poly;
    x1 = Points[0];     y1 = Points[1];
    AreaMove( RP, x1+16, y1+1 );
    for( i = 1; i < NumVerts && i < NUM_VERTS; i++ ) {
        if( ((unsigned short *)Points)[2*i] == 0x8000 ) {
            AreaDraw( RP, x1+16, y1+1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            AreaMove( RP, x1+16, y1+1 );
        }
        else {
            AreaDraw( RP, Points[2*i]+16, Points[2*i+1]+1 );
        }
    }
    AreaDraw( RP, x1+16, y1+1 );
    AreaEnd( RP );
}


void BM_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    struct RastPort
        *RP;
    int
        r, g, b;

    if( DoingClipPath ) RP = &TempRP;
    else                RP = MyScreen;

    DoEdge = 0;
    r = RGB[3*Val  ];
    g = RGB[3*Val+1];
    b = RGB[3*Val+2];
    SetAPen( RP, FindLineColor( r, g, b ) );

    switch( Typ ) {
    case 0 :    SetDrPt( RP, 0x0000 );  DoEdge = 0;     break;
    case 1 :    SetDrPt( RP, 0xFFFF );  DoEdge = 1;     break;
    case 2 :    SetDrPt( RP, 0xF0F0 );  DoEdge = 1;     break;
    case 3 :    SetDrPt( RP, 0x8888 );  DoEdge = 1;     break;
    case 4 :    SetDrPt( RP, 0xBEBE );  DoEdge = 1;     break;
    }
    SetDrMd( RP, JAM1 );
}


void BM_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    int
        n, r, g, b,
        c, m, y, k;
    struct RastPort
        *RP;
    static unsigned short __attribute__((chip))
        Fill[32];

    if( DoingClipPath ) RP = &TempRP;
    else                RP = MyScreen;

    BNDRYOFF( RP );
    DoFill = 0;
    switch( Typ ) {
    case -1 :                   /* CMYK */
        DoFill = 1;
        c =  Val >> 24  & 0xFF;
        m = (Val >> 16) & 0xFF;
        y = (Val >>  8) & 0xFF;
        k =  Val        & 0xFF;
        CMYKtoRGB( c, m, y, k, &r, &g, &b );
        if( DoDither ) {
            MakeColor( r, g, b, Fill );
            SetAfPt( RP, Fill, -2 );
            SetAPen( RP, 255 );
            SetBPen( RP, 0 );
            SetDrMd( RP, JAM2 );
        }
        else {
            n = FindLineColor( r, g, b );
            SetAfPt( RP, FillPat, 3 );
            SetAPen( RP, n );
            SetDrMd( RP, JAM1 );
        }
        break;

    case 1 :                    /* Color */
        DoFill = 1;
        r = RGB[3*Val  ];
        g = RGB[3*Val+1];
        b = RGB[3*Val+2];
        if( DoDither ) {
            MakeColor( r, g, b, Fill );
            SetAfPt( RP, Fill, -2 );
            SetAPen( RP, 255 );
            SetBPen( RP, 0 );
            SetDrMd( RP, JAM2 );
        }
        else {
            n = FindLineColor( r, g, b );
            SetAfPt( RP, FillPat, 3 );
            SetAPen( RP, n );
            SetDrMd( RP, JAM1 );
        }
        break;
    }
}


void BM_DefRast( Driver D, char *FileName, int ID )
{
    Image
        *Curr, *New;
    void
        *Handle;
    unsigned char
        *Red, *Green, *Blue;
    int
        i, j,
        r, g, b;

    New = malloc( sizeof(Image) );
    if( !New ) {
        return;
    }

    for( Curr = Images; Curr; Curr = Curr->Next ) {
        if( stricmp( Curr->ImageName, FileName ) == 0 ) {
            *New = *Curr;
            New->ImageID = ID;
            New->Next = Images;
            Images = New;
            return;
        }
    }

    Handle = ILBMhandler.OpenImage( FileName, New );
    if( !Handle ) {
        free( New );
        return;
    }

    if( !ILBMhandler.ReadImage( Handle, New ) ) {
        free( New );
        return;
    }

    ILBMhandler.CloseImage( Handle );

    New->ImageName = malloc( strlen(FileName) + 1 );
    if( !New->ImageName ) {
        free( New );
        return;
    }
    strcpy( New->ImageName, FileName );
    New->ImageID = ID;

    switch( New->ImageType ) {
    case IMG_CMAP :
        if( !DoMono )   break;
        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            if( !Red )  break;
            for( j = 0; j < New->Width; j++ ) {
                b = Red[j];
                r = New->ColorMap[3*b  ];
                g = New->ColorMap[3*b+1];
                b = New->ColorMap[3*b+2];
                Red[j] = RGB_TO_I(r,g,b);
            }
            PutRow( New->Data0, i );
        }
        New->Data1 = New->Data2 = 0;
        New->ImageType = IMG_MONO;
        break;
    case IMG_RGB :
        if( !DoMono )   break;
        for( i = 0; i < New->Height; i++ ) {
            Red = GetRow( New->Data0, i );
            Green = GetRow( New->Data1, i );
            Blue = GetRow( New->Data2, i );
            if( !Red || !Green || !Blue )       break;
            for( j = 0; j < New->Width; j++ ) {
                r = Red[j];
                g = Green[j];
                b = Blue[j];
                Red[j] = RGB_TO_I(r,g,b);
            }
            PutRow( New->Data0, i );
        }
        DestroyChannel( New->Data1 );
        DestroyChannel( New->Data2 );
        New->Data1 = New->Data2 = 0;
        New->ImageType = IMG_MONO;
        break;
    default :
        New->Data1 = New->Data2 = 0;
        break;
    }

    New->Next = Images;
    Images = New;
}


int DithPix( int i, int j, int r, int g, int b )
{
    if( !DoDither ) {
        return FindLineColor( r, g, b );
    }

    if( (Depth < 3) || DoMono ) {
        g = RGB_TO_I(r,g,b);
        switch( Depth ) {
        case 1 :        return DITHER2(g,i,j);
        case 2 :        return DITHER4(g,i,j);
        case 3 :        return DITHER8(g,i,j);
        case 4 :        return DITHER16(g,i,j);
        case 5 :        return DITHER32(g,i,j);
        case 6 :        return DITHER64(g,i,j);
        case 7 :        return DITHER128(g,i,j);
        case 8 :        return g;
        }
    }
    else {
        switch( Depth ) {
        case 3 :
            r = DITHER2(r,i,j) ? 4 : 0;
            g = DITHER2(g,i,j) ? 2 : 0;
            b = DITHER2(b,i,j) ? 1 : 0;
            return r | g | b;
        case 4 :
            if( (r == g) && (g == b) ) {
                return DITHER2(r,i,j) ? 15 : 0;
            }
            else {
                r = DITHER2(r,i,j) ? 8 : 0;
                g = DITHER4(g,i,j) << 1;
                b = DITHER2(b,i,j) ? 1 : 0;
                return r | g | b;
            }
        case 5 :
            r = DITHER3(r,i,j);
            g = DITHER3(g,i,j);
            b = DITHER3(b,i,j);
            return 9*r + 3*g + b;
        case 6 :
            r = DITHER4(r,i,j);
            g = DITHER4(r,i,j);
            b = DITHER4(r,i,j);
            return 16*r + 4*g + b;
        case 7 :
            r = DITHER5(r,i,j);
            g = DITHER5(r,i,j);
            b = DITHER5(r,i,j);
            return 25*r + 5*g + b;
        case 8 :
            r = DITHER6(r,i,j);
            g = DITHER6(r,i,j);
            b = DITHER6(r,i,j);
            return 36*r + 6*g + b;
        }
    }
}

void BM_Raster( Driver D, int ID, void *Place )
{
    Image
        *Curr;
    unsigned char
        *Tmp,
        **Planes,
        *R0, *R1, *R2;
    int
        i, j, x, y, bw,
        x1, y1, x2, y2,
        sx1, sy1, sx2, sy2,
        w, h, fx, fy, fw, fh,
        r, g, b, t, aw, ah;
    short
        *FPlace;

    for( Curr = Images; Curr; Curr = Curr->Next ) {
        if( Curr->ImageID == ID )       break;
    }
    if( !Curr ) return;

    if( DoingClipPath ) Planes = TempBM.Planes;
    else                Planes = BM.Planes;

    aw = w = Curr->Width; ah = h = Curr->Height;

    /* Get position of raster */
    FPlace = Place;
    x1 = FPlace[0]+16; y1 = FPlace[1]+1;
    x2 = FPlace[2]+16; y2 = FPlace[3]+1;
    fw = x2 - x1; fh = y2 - y1;

    /* Crop and adjust... */
    if( fw < 0 )        { t = x1; x1 = x2; x2 = t; fw = -fw; }
    if( fh < 0 )        { t = y1; y1 = y2; y2 = t; fh = -fh; }
    fx = x1; fy = y1;
    if(         (x1 >= BUFF_XSIZE+32) || (y1 >= BUFF_YSIZE+2) ||
                (x2 < 0) || (y2 < 0)    )
    {
        return;
    }

    if( x1 < 0 )                x1 = 0;
    if( y1 < 0 )                y1 = 0;
    if( x2 >= (BUFF_XSIZE+32) ) x2 = BUFF_XSIZE+31;
    if( y2 >= (BUFF_YSIZE+2) )  y2 = BUFF_YSIZE+1;

    sx1 = 0.5 + ((x1 - fx) / (float)fw) * w;
    sy1 = 0.5 + ((y1 - fy) / (float)fh) * h;
    sx2 = 0.5 + ((x2 - fx) / (float)fw) * w;
    sy2 = 0.5 + ((y2 - fy) / (float)fh) * h;

    fw = x2 - x1 + 1; fh = y2 - y1 + 1;
    w = sx2 - sx1 + 1; h = sy2 - sy1 + 1;

    /* OK.  Now, we're going to scale the bitmap going from [sx1,sy1] to */
    /* [sx2,sy2] into the raster going from [x1,y1] to [x2,y2] */

    Tmp = malloc( BUFF_XSIZE+32 );
    if( !Tmp )  return;
    bw = (BUFF_XSIZE + 32 + 15) / 16;
    bw *= 2;
    
    switch( Curr->ImageType ) {
    case IMG_BILEVEL :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            R0 = GetRow( Curr->Data0, y );
            if( !R0 )   goto Error;
            Bits0( Planes[0] + i*bw, Tmp, BUFF_XSIZE+32 );
            switch( Depth ) {
            case 8 :    Bits7( Planes[7] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 7 :    Bits6( Planes[6] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 6 :    Bits5( Planes[5] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 5 :    Bits4( Planes[4] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 4 :    Bits3( Planes[3] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 3 :    Bits2( Planes[2] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 2 :    Bits1( Planes[1] + i*bw, Tmp, BUFF_XSIZE+32 );
            }
            for( j = x1; j <= x2; j++ ) {
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                Tmp[j] = GETBIT(R0,x) ? Background : 0;
            }
            switch( Depth ) {
            case 8 :    IBits7( Tmp, Planes[7] + i*bw, BUFF_XSIZE+32 );
            case 7 :    IBits6( Tmp, Planes[6] + i*bw, BUFF_XSIZE+32 );
            case 6 :    IBits5( Tmp, Planes[5] + i*bw, BUFF_XSIZE+32 );
            case 5 :    IBits4( Tmp, Planes[4] + i*bw, BUFF_XSIZE+32 );
            case 4 :    IBits3( Tmp, Planes[3] + i*bw, BUFF_XSIZE+32 );
            case 3 :    IBits2( Tmp, Planes[2] + i*bw, BUFF_XSIZE+32 );
            case 2 :    IBits1( Tmp, Planes[1] + i*bw, BUFF_XSIZE+32 );
            case 1 :    IBits0( Tmp, Planes[0] + i*bw, BUFF_XSIZE+32 );
            }
        }
        break;
    case IMG_MONO :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            R0 = GetRow( Curr->Data0, y );
            if( !R0 )   goto Error;
            Bits0( Planes[0] + i*bw, Tmp, BUFF_XSIZE+32 );
            switch( Depth ) {
            case 8 :    Bits7( Planes[7] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 7 :    Bits6( Planes[6] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 6 :    Bits5( Planes[5] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 5 :    Bits4( Planes[4] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 4 :    Bits3( Planes[3] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 3 :    Bits2( Planes[2] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 2 :    Bits1( Planes[1] + i*bw, Tmp, BUFF_XSIZE+32 );
            }
            for( j = x1; j <= x2; j++ ) {
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                Tmp[j] = DithPix( i, j, R0[x], R0[x], R0[x] );
            }
            switch( Depth ) {
            case 8 :    IBits7( Tmp, Planes[7] + i*bw, BUFF_XSIZE+32 );
            case 7 :    IBits6( Tmp, Planes[6] + i*bw, BUFF_XSIZE+32 );
            case 6 :    IBits5( Tmp, Planes[5] + i*bw, BUFF_XSIZE+32 );
            case 5 :    IBits4( Tmp, Planes[4] + i*bw, BUFF_XSIZE+32 );
            case 4 :    IBits3( Tmp, Planes[3] + i*bw, BUFF_XSIZE+32 );
            case 3 :    IBits2( Tmp, Planes[2] + i*bw, BUFF_XSIZE+32 );
            case 2 :    IBits1( Tmp, Planes[1] + i*bw, BUFF_XSIZE+32 );
            case 1 :    IBits0( Tmp, Planes[0] + i*bw, BUFF_XSIZE+32 );
            }
        }
        break;
    case IMG_CMAP :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            R0 = GetRow( Curr->Data0, y );
            if( !R0 )   goto Error;
            Bits0( Planes[0] + i*bw, Tmp, BUFF_XSIZE+32 );
            switch( Depth ) {
            case 8 :    Bits7( Planes[7] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 7 :    Bits6( Planes[6] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 6 :    Bits5( Planes[5] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 5 :    Bits4( Planes[4] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 4 :    Bits3( Planes[3] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 3 :    Bits2( Planes[2] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 2 :    Bits1( Planes[1] + i*bw, Tmp, BUFF_XSIZE+32 );
            }
            for( j = x1; j <= x2; j++ ) {
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                t = R0[x];
                r = Curr->ColorMap[3*t  ];
                g = Curr->ColorMap[3*t+1];
                b = Curr->ColorMap[3*t+2];
                Tmp[j] = DithPix( i, j, r, g, b );
            }
            switch( Depth ) {
            case 8 :    IBits7( Tmp, Planes[7] + i*bw, BUFF_XSIZE+32 );
            case 7 :    IBits6( Tmp, Planes[6] + i*bw, BUFF_XSIZE+32 );
            case 6 :    IBits5( Tmp, Planes[5] + i*bw, BUFF_XSIZE+32 );
            case 5 :    IBits4( Tmp, Planes[4] + i*bw, BUFF_XSIZE+32 );
            case 4 :    IBits3( Tmp, Planes[3] + i*bw, BUFF_XSIZE+32 );
            case 3 :    IBits2( Tmp, Planes[2] + i*bw, BUFF_XSIZE+32 );
            case 2 :    IBits1( Tmp, Planes[1] + i*bw, BUFF_XSIZE+32 );
            case 1 :    IBits0( Tmp, Planes[0] + i*bw, BUFF_XSIZE+32 );
            }
        }
        break;
    case IMG_RGB :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            R0 = GetRow( Curr->Data0, y );
            R1 = GetRow( Curr->Data1, y );
            R2 = GetRow( Curr->Data2, y );
            if( !R0 || !R1 || !R2 )     goto Error;
            Bits0( Planes[0] + i*bw, Tmp, BUFF_XSIZE+32 );
            switch( Depth ) {
            case 8 :    Bits7( Planes[7] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 7 :    Bits6( Planes[6] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 6 :    Bits5( Planes[5] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 5 :    Bits4( Planes[4] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 4 :    Bits3( Planes[3] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 3 :    Bits2( Planes[2] + i*bw, Tmp, BUFF_XSIZE+32 );
            case 2 :    Bits1( Planes[1] + i*bw, Tmp, BUFF_XSIZE+32 );
            }
            for( j = x1; j <= x2; j++ ) {
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                r = R0[x]; g = R1[x]; b = R2[x];
                Tmp[j] = DithPix( i, j, r, g, b );
            }
            switch( Depth ) {
            case 8 :    IBits7( Tmp, Planes[7] + i*bw, BUFF_XSIZE+32 );
            case 7 :    IBits6( Tmp, Planes[6] + i*bw, BUFF_XSIZE+32 );
            case 6 :    IBits5( Tmp, Planes[5] + i*bw, BUFF_XSIZE+32 );
            case 5 :    IBits4( Tmp, Planes[4] + i*bw, BUFF_XSIZE+32 );
            case 4 :    IBits3( Tmp, Planes[3] + i*bw, BUFF_XSIZE+32 );
            case 3 :    IBits2( Tmp, Planes[2] + i*bw, BUFF_XSIZE+32 );
            case 2 :    IBits1( Tmp, Planes[1] + i*bw, BUFF_XSIZE+32 );
            case 1 :    IBits0( Tmp, Planes[0] + i*bw, BUFF_XSIZE+32 );
            }
        }
        break;
    }
Error :
    free( Tmp );
}


/*** EOF ilbm.c ***/
