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
#include <intuition/preferences.h>
#include <graphics/gfxmacros.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <libraries/dosextens.h>
#include <devices/printer.h>
#include <devices/prtbase.h>
#include <devices/prtgfx.h>
#include <workbench/workbench.h>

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

char
    Version[] = "$VER: Preferences 3.6 (8.4.95)";

int
    Background,
    BUFF_XSIZE = 320,
    BUFF_YSIZE = 200;

#define CLIP_POINT( X, Y )      { \
        if( (X) < 0 )                           X = 0;                  \
        if( (X) > (BUFF_XSIZE + 31) )           X = BUFF_XSIZE + 31;    \
        if( (Y) < 0 )                           Y = 0;                  \
        if( (Y) > (BUFF_YSIZE + 1) )            Y = BUFF_YSIZE + 1;     \
}

long
    GetReq = 1,
    XMax, YMax, XDPI, YDPI,
    Depth, NumColor, DoDither = 1, Landscape = 0, DoPatts = 1, Advance = 1;
unsigned short __attribute__((chip))
    FillPat[8] = {0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xFFFF};
unsigned short
    *ActualRaster[8];
unsigned char
    *RGB;

struct RastPort
    *MyScreen,
    *PrintRast;
unsigned short
    PrintColors[256];
struct ColorMap
    PrintCMap = { 0, 0, 0, (APTR)PrintColors };
short
    *PatBits;
extern struct IntuitionBase
    *IntuitionBase;
extern struct GfxBase
    *GfxBase;
extern struct Screen
    *MyIntScr;
struct Library
    *IconBase;
Image
    *Images;
char
    TRUESTR[] = "TRUE",
    **ToolType;
struct DiskObject
    *DiskObj;
struct Preferences
    *Pref;
struct IODRPReq
    PReq;
struct PrinterData
    *PD;
struct PrinterExtendedData
    *PED;
struct MsgPort
    *PrintPort;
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
    TempBM;
int
    Clustered = 0,
    DoingClipPath = 0;

char
    Buff[3][12];
Properties
    Prop;
long
    WindowPtr;
static char
    *BWVals[] = { "B & W", "Grey", "Color", "True", 0 };
ReqGadget
    GList[] = {
        {  40,  40, 380, 100, 0, "Preferences v3.0" },

        { 168,  40,  48,  12, G_LABEL, "Inches" },
        { 168,  56,  48,  12, G_LABEL, "Inches" },

        {  88,   8,  64,  12, G_INTEGER, "Density" },
        {  88,  40,  64,  12, G_STRING|S_DISABLED,  "Width:",
                                0, 0, 10, Buff[1] },
        {  88,  56,  64,  12, G_STRING,  "Height:", 0, 0, 10, Buff[2] },

        {  88,  24,  72,  12, G_CYCLE, "Shade:", 0, 0, 0, BWVals },

        { 184,   8,  64,  12, G_TOGGLE|S_SELECTED, "Dither" },
        { 280,   8,  64,  12, G_TOGGLE|S_SELECTED, "Patterns" },
        { 280,  24,  64,  12, G_TOGGLE|S_SELECTED, "Advance" },

        {  88,  80,  64,  12, G_BUTTON|M_OK, "OK" },
        { 216,  80,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
    };

#define GAD_DENSITY     3
#define GAD_WIDTH       4
#define GAD_HEIGHT      5
#define GAD_SHADE       6
#       define GAD_BW           0
#       define GAD_GREY         1
#       define GAD_COLOR        2
#       define GAD_HICOLOR      3
#define GAD_DITHER      7
#define GAD_PATTS       8
#define GAD_ADVANCE     9
#define NUM_GADS        12

typedef unsigned char
    DitherCell[4][4];

struct BitMap
    BM,
    PBM;
int
    FindLineColor( int, int, int );
void
    Bits0( void *, void *, int ),
    Bits1( void *, void *, int ),
    Bits2( void *, void *, int ),
    Bits3( void *, void *, int ),
    Bits4( void *, void *, int ),
    Bits5( void *, void *, int ),
    Bits6( void *, void *, int ),
    Bits7( void *, void *, int ),
    IBits0( void *, void *, int ),
    IBits1( void *, void *, int ),
    IBits2( void *, void *, int ),
    IBits3( void *, void *, int ),
    IBits4( void *, void *, int ),
    IBits5( void *, void *, int ),
    IBits6( void *, void *, int ),
    IBits7( void *, void *, int ),
    ParseOpt( char * ),
    InitPatts( void ),
    InitColorMap( void ),
    TermPatts( void ),
    MakeColor( int, int, int, unsigned short * ),
    FillDither( int, int, int, DitherCell ),
    ResetDensity( void ),
    BM_DefRast( Driver, char *, int ),
    BM_Raster( Driver, int, void * ),
    BM_ClipPath( Driver, void *, int ),
    BM_EndClip( Driver ),
    BM_Advance( Driver, int ),
    BM_Line( Driver, int, int, int, int ),
    BM_Polygon( Driver, void *, int ),
    BM_SetLineType( Driver, int, int, int, int ),
    BM_SetPolyType( Driver, int, int, int );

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


int main( int argc, char **argv )
{
    struct Process
        *MyProcess;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            BM_Polygon,
            BM_Line,
            0,                  /* PolyLine */
            0,                  /* DefFont */
            0,                  /* DrawChar */
            BM_DefRast,
            BM_Raster,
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
        RP,
        PRP;
    double
        atof(),
        PaperHeight;
    int
        r, g, b,
        c, m, y, k,
        OK, i, OldDensity;
    WORD
        *AreaBuffer;
    PLANEPTR
        Render;
    void
        *malloc();

    if( !argc ) exit( 1 );

    /* Open the printer device */
    if( OpenDevice( "printer.device", 0, (void *)&PReq, 0 ) != 0 ) {
        exit( 1 );
    }

    /* Get pointer to printer data */
    PD = (struct PrinterData *)PReq.io_Device;

    /* Get pointer to printer extended data */
    PED = &PD->pd_SegmentData->ps_PED;

    /* Get pointer to pref struct */
    Pref = &PD->pd_Preferences;

    /* Transform to ProVector notation */
    switch( PED->ped_ColorClass ) {
    case PCC_BW : case PCC_WB :
        GList[GAD_SHADE].IVal = GAD_BW;
        BWVals[GAD_COLOR] = 0;
        break;
    default :
        break;
    }

    GList[0].Label = PED->ped_PrinterName;
    XMax = PED->ped_MaxXDots;
    YMax = PED->ped_MaxYDots;
    XDPI = PED->ped_XDotsInch;
    YDPI = PED->ped_YDotsInch;

    if( YMax == 0 ) {
        YMax = 10 * YDPI;
    }
    else {
        GList[GAD_HEIGHT].Flags |= S_DISABLED;
    }

    GList[GAD_DENSITY].IVal = Pref->PrintDensity;

    sprintf( GList[GAD_WIDTH].PVal, "%-8.3g", XMax / (float)XDPI );
    sprintf( GList[GAD_HEIGHT].PVal, "%-8.3g", YMax / (float)YDPI );

    /* Get .info file stuff */
    IconBase = (struct Library *)OpenLibrary( "icon.library", 33L );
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
        ParseOpt( *argv );
    }

    if( !Prop || (Prop->Version != PV_VERSION) )        exit( 1 );

    if( !InitRequest() )        exit( 1 );

    MyIntScr = Prop->PV_Screen;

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

    if( GetReq ) {
        OK = GetRequest( GList, NUM_GADS );
        if( !OK ) {
            CloseDevice( (void *)&PReq );
            return 0;
        }
    }


    Landscape = !Prop->Portrait;

    PrintPort = CreatePort( "PV.print", 0 );

    switch( GList[GAD_SHADE].IVal ) {
    case GAD_BW :       Depth = 1;      break;
    case GAD_GREY :     Depth = 4;      break;
    case GAD_COLOR :    Depth = 3;      break;
    case GAD_HICOLOR :  Depth = 8;      break;
    }
    if( GList[GAD_DITHER].Flags & S_SELECTED )          DoDither = 1;
    else                                                DoDither = 0;
    if( GList[GAD_ADVANCE].Flags & S_SELECTED )         Advance = 1;
    else                                                Advance = 0;
    if( GList[GAD_PATTS].Flags & S_SELECTED )           DoPatts = 1;
    else                                                DoPatts = 0;

    NumColor = 1 << Depth;

    OldDensity = Pref->PrintDensity;
    Pref->PrintDensity = GList[GAD_DENSITY].IVal;
    if( Pref->PrintDensity < 1 )        Pref->PrintDensity = 1;
    if( Pref->PrintDensity > 7 )        Pref->PrintDensity = 7;

    InitBitMap( &PBM, Depth, BUFF_XSIZE, BUFF_YSIZE );
    InitRastPort( &PRP );
    PRP.BitMap = &PBM;
    PrintRast = &PRP;
    PrintCMap.Count = NumColor;

    if( OldDensity != Pref->PrintDensity ) {
        ResetDensity();

        /* Repeat all of this because we reset the density... */
        XMax = PED->ped_MaxXDots;
        XDPI = PED->ped_XDotsInch;
        YDPI = PED->ped_YDotsInch;
    }

    YMax = PED->ped_MaxYDots;

    if( YMax == 0 ) {
        PaperHeight = atof( GList[GAD_HEIGHT].PVal );
        YMax = (int)(0.5 + PaperHeight * YDPI);
    }

    if( !XMax ) {
        CloseDevice( (void *)&PReq );
        return 0;
    }
    if( !YMax ) {
        CloseDevice( (void *)&PReq );
        return 0;
    }
    if( !XDPI ) {
        CloseDevice( (void *)&PReq );
        return 0;
    }
    if( !YDPI ) {
        CloseDevice( (void *)&PReq );
        return 0;
    }

    if( BUFF_XSIZE > XMax )     BUFF_XSIZE = XMax;
    if( BUFF_YSIZE > YMax )     BUFF_YSIZE = YMax;

    Driv.CurrXSize = BUFF_XSIZE;
    Driv.CurrYSize = BUFF_YSIZE;

    InitBitMap( &PBM, Depth, XMax, BUFF_YSIZE );
    InitBitMap( &BM, Depth, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    InitRastPort( &RP );
    InitRastPort( &PRP );
    PRP.BitMap = &PBM;

    /* Reset the pref stuff we want... */
    Pref->PrintImage = IMAGE_POSITIVE;
    Pref->PrintAspect = ASPECT_HORIZ;
    switch( Depth ) {
    case 1 :
        Pref->PrintShade = SHADE_BW;
        break;
    case 4 :
        Pref->PrintShade = SHADE_GREYSCALE;
        break;
    case 3 : case 8 :
        Pref->PrintShade = SHADE_COLOR;
        break;
    }

    Pref->PrintThreshold = 5;
    Pref->PrintFlags &= ~(PIXEL_DIMENSIONS|BOUNDED_DIMENSIONS|
                                ABSOLUTE_DIMENSIONS|MULTIPLY_DIMENSIONS|
                                ANTI_ALIAS|GREY_SCALE2);
    Pref->PrintFlags |= (IGNORE_DIMENSIONS|INTEGER_SCALING);

    switch( Depth ) {
    case 1 :    case 3 :
        Pref->PrintFlags &= ~(HALFTONE_DITHERING|FLOYD_DITHERING);
        Pref->PrintFlags |= ORDERED_DITHERING;
        break;
    case 4 :    case 8 :
        break;
    }

    if( Landscape ) {
        /* HACK! KLUDGE! We need to fix landscape bitmaps! */
        Driv.DeviceCaps &= ~DC_RASTERS;
        Driv.DeviceCaps |= DC_LANDSCAPE;
        Driv.X_DPI = YDPI;
        Driv.Y_DPI = XDPI;
        Driv.NumHoriz = YMax / BUFF_YSIZE;
        Driv.NumVert = XMax / BUFF_XSIZE;
        Driv.CurrXSize = BUFF_YSIZE;
        Driv.CurrYSize = BUFF_XSIZE;
        Driv.RemXSize = YMax % BUFF_YSIZE;
        Driv.RemYSize = XMax % BUFF_XSIZE;
        Driv.LPad = Driv.RPad = 1;
        Driv.TPad = Driv.BPad = 16;
    }
    else {
        Driv.DeviceCaps &= ~DC_LANDSCAPE;
        Driv.X_DPI = XDPI;
        Driv.Y_DPI = YDPI;
        Driv.NumHoriz = XMax / BUFF_XSIZE;
        Driv.NumVert = YMax / BUFF_YSIZE;
        Driv.CurrXSize = BUFF_XSIZE;
        Driv.CurrYSize = BUFF_YSIZE;
        Driv.RemXSize = XMax % BUFF_XSIZE;
        Driv.RemYSize = YMax % BUFF_YSIZE;
        Driv.LPad = Driv.RPad = 16;
        Driv.TPad = Driv.BPad = 1;
    }

    PatBits = (short *)AllocMem( 16 * 16 * sizeof(short),
                                MEMF_CHIP | MEMF_CLEAR );
    if( !PatBits ) {
        CloseDevice( (void *)&PReq );
        TermRequest();
        return -1;
    }
            
    for( i = 0; i < Depth; i++ ) {
        ActualRaster[i] = malloc( ((15+XMax)/16)*2*BUFF_YSIZE );
        if( !ActualRaster[i] ) {
            FreeMem( PatBits, 16 * 16 * sizeof(short) );
            CloseDevice( (void *)&PReq );
            TermRequest();
            return -1;
        }
        PBM.Planes[i] = (void *)ActualRaster[i];
    }

    for( i = 0; i < Depth; i++ ) {
        BM.Planes[i] = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
        if( !BM.Planes[i] ) {
            for( i--; i >= 0; i-- ) {
                FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
            }
            FreeMem( PatBits, 16 * 16 * sizeof(short) );
            CloseDevice( (void *)&PReq );
            TermRequest();
            return -1;
        }
    }

    RP.BitMap = &BM;
    MyScreen = &RP;

    AreaBuffer = (WORD *)AllocMem(      NVERTS * sizeof(WORD),
                                        MEMF_CHIP | MEMF_PUBLIC );
    if( !AreaBuffer ) {
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
        }
        FreeMem( PatBits, 16 * 16 * sizeof(short) );
        CloseDevice( (void *)&PReq );
        TermRequest();
        return -1;
    }

    Render = AllocRaster( BUFF_XSIZE+32, BUFF_YSIZE+2 );
    if( !Render ) {
        FreeMem( AreaBuffer, NVERTS*sizeof(WORD) );
        for( i = 0; i < Depth; i++ ) {
            FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
        }
        FreeMem( PatBits, 16 * 16 * sizeof(short) );
        CloseDevice( (void *)&PReq );
        TermRequest();
        return -1;
    }

    InitArea( &MyAreaInfo, AreaBuffer, NUM_VERTS );
    MyScreen->AreaInfo = &MyAreaInfo;
    MyScreen->TmpRas = InitTmpRas( &MyTmpRas, Render,
                                        RASSIZE(BUFF_XSIZE+32, BUFF_YSIZE+2) );
    if( DoPatts ) {
        InitPatts();
        if( !DoPatts ) {
            Error( "No mem for patterns", "OK" );
        }
    }

    if( DoPatts ) {
        Driv.DeviceCaps |= DC_CLIPS;
    }
    else {
        Driv.DeviceCaps &= ~DC_CLIPS;
    }

    InitColorMap();

    SetDrMd( MyScreen, JAM1 );
    SetRast( MyScreen, Background );            /* White background */

    (*Prop->DisplayAll)( &Driv );

    if( Advance )       (*PD->pd_PWrite)( "\014", 1 );

    DeletePort( PrintPort );

    MyProcess = (void *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    MyProcess->pr_WindowPtr = OldWin;

    FreeRaster( Render, BUFF_XSIZE+32, BUFF_YSIZE+2 );
    if( DoPatts )       TermPatts();
    for( i = 0; i < Depth; i++ ) {
        FreeRaster( BM.Planes[i], BUFF_XSIZE+32, BUFF_YSIZE+2 );
    }
    FreeMem( AreaBuffer, NVERTS*sizeof(WORD) );
    FreeMem( PatBits, 16 * 16 * sizeof(short) );

    CloseDevice( (void *)&PReq );
    TermRequest();
    return 0;
}


void ParseOpt( char *s )
{
    if( strnicmp( s, "DENSITY=", 8 ) == 0 ) {
        strncpy( Buff[0], s + 8, 12 );
        GList[GAD_DENSITY].IVal = atoi( Buff[0] );
    }
    else if( strnicmp( s, "DITHER=", 7 ) == 0 ) {
        if( stricmp( s + 7, TRUESTR ) == 0 )
            GList[GAD_DITHER].Flags |= S_SELECTED;
        else
            GList[GAD_DITHER].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "PATTS=", 6 ) == 0 ) {
        if( stricmp( s + 6, TRUESTR ) == 0 )
            GList[GAD_PATTS].Flags |= S_SELECTED;
        else
            GList[GAD_PATTS].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "ADVANCE=", 8 ) == 0 ) {
        if( stricmp( s + 8, TRUESTR ) == 0 )
            GList[GAD_ADVANCE].Flags |= S_SELECTED;
        else
            GList[GAD_ADVANCE].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "CLUSTER=", 8 ) == 0 ) {
        if( stricmp( s + 8, TRUESTR ) == 0 ) {
            Clustered = 1;
        }
    }
    else if( strnicmp( s, "COLOR=", 6 ) == 0 ) {
        if( !(GList[GAD_COLOR].Flags & S_DISABLED) ) {
            if( stricmp( s + 6, TRUESTR ) == 0 ) {
                GList[GAD_SHADE].IVal = GAD_BW;
            }
            else {
                GList[GAD_SHADE].IVal = GAD_COLOR;
            }
        }
    }
    else if( strnicmp( s, "WIDTH=", 6 ) == 0 ) {
        if( !(GList[GAD_WIDTH].Flags & S_DISABLED) ) {
            strncpy( Buff[1], s + 6, 12 );
        }
    }
    else if( strnicmp( s, "HEIGHT=", 7 ) == 0 ) {
        if( !(GList[GAD_HEIGHT].Flags & S_DISABLED) ) {
            strncpy( Buff[2], s + 7, 12 );
        }
    }
    else if( strnicmp( s, "PROP=", 5 ) == 0 ) {
        Prop = (Properties)atoi( s + 5 );
    }
    else if( strnicmp( s, "WIN=", 4 ) == 0 ) {
        WindowPtr = atoi( s + 4 );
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


void InitColorMap( void )
{
    int
        i, r, g, b;

    switch( Depth ) {
    case 1 :
        /* 1-bit b+w */
        PrintColors[0] = 0x000;
        PrintColors[1] = 0xFFF;
        Background = 1;
        break;
    case 4 :
        /* 4-bit b+w */
        for( i = 0; i < 16; i++ ) {
            PrintColors[i] = (i<<8) | (i<<4) | i;
        }
        Background = 15;
        break;
    case 3 :
        /* locolor */
        for( i = 0; i < 8; i++ ) {
            r = (i & 4) ? 0xF00 : 0;
            g = (i & 2) ? 0x0F0 : 0;
            b = (i & 1) ? 0x00F : 0;
            PrintColors[i] = r | g | b;
        }
        Background = 7;
        break;
    case 8 :
        /* hicolor */
        for( i = 0; i < 216; i++ ) {
            r = i / 36;
            g = (i % 36) / 6;
            b = i % 6;
            r = 3*r; g = 3*g; b = 3*b;
            PrintColors[i] = (r<<8) | (g<<4) | b;
        }
        Background = 215;
        break;
    }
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


int FindLineColor( int r, int g, int b )
{
    switch( Depth ) {
    case 1 :
        g = RGB_TO_I(r,g,b);
        return g >> 7;
        break;

    case 4 :
        /* Monochrome 4-bit... */
        g = RGB_TO_I(r,g,b);
        return g >> 4;
        break;

    case 3 :
        /* 3-bit color */
        r = (r > 127 ) ? 4 : 0;
        g = (g > 127 ) ? 2 : 0;
        b = (b > 127 ) ? 1 : 0;
        return r | g | b;
        break;

    case 8 :
        /* 8-bit color */
        return 36*(r/43) + 6*(g/43) + (b/43);
    }
}

#define FN(n)   (n>7)?(n*17-1):(n*17)
static int
    BaseDither[4][4] = {
        { FN( 0), FN( 8), FN( 2), FN(10) },
        { FN(12), FN( 4), FN(14), FN( 6) },
        { FN( 3), FN(11), FN( 1), FN( 9) },
        { FN(15), FN( 7), FN(13), FN( 5) }
    },
    ClustDith[4][4] = {
        { FN( 6), FN(10), FN(13), FN(15) },
        { FN( 3), FN( 7), FN(11), FN(14) },
        { FN( 1), FN( 4), FN( 8), FN(12) },
        { FN( 0), FN( 2), FN( 5), FN( 9) },
    };

#define DITHER2(D,n,i,j)        (D[(i)%4][(j)%4] < (n))
#define DITHER6(D,n,i,j)        ((5*(n)+D[(i)%4][(j)%4])/255)
#define DITHER16(D,n,i,j)       ((15*(n)+D[(i)%4][(j)%4])/255)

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

    switch( Depth ) {
    case 1 :
        /* 1-bit black and white */
        g = RGB_TO_I(r,g,b);
        if( Clustered ) {
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER2(ClustDith,g,i,j);
            }
        }
        else {
            for( i = 0; i < 4; i++ )    for( j = 0; j < 4; j++ ) {
                Res[i][j] = DITHER2(BaseDither,g,i,j);
            }
        }
        break;
    case 4 :
        /* 4-bit black-and-white */
        g = RGB_TO_I(r,g,b);
        for( i = 0; i < 4; i++ )        for( j = 0; j < 4; j++ ) {
            Res[i][j] = DITHER16(BaseDither,g,i,j);
        }
        break;

    case 3 :
        /* 3-bit color */
        for( i = 0; i < 4; i++ )        for( j = 0; j < 4; j++ ) {
            dr = DITHER2(BaseDither,r,i,j) ? 4 : 0;
            dg = DITHER2(BaseDither,g,i,j) ? 2 : 0;
            db = DITHER2(BaseDither,b,i,j) ? 1 : 0;
            Res[i][j] = dr | dg | db;
        }
        break;
    case 8 :
        /* 8-bit color */
        for( i = 0; i < 4; i++ )        for( j = 0; j < 4; j++ ) {
            dr = DITHER6(BaseDither,r,i,j);
            dg = DITHER6(BaseDither,g,i,j);
            db = DITHER6(BaseDither,b,i,j);
            Res[i][j] = 36*dr + 6*dg + db;
        }
    }
}


void ResetDensity( void )
{
    /* Dump the rastport */
    PReq.io_Message.mn_ReplyPort = PrintPort;
    PReq.io_Command = PRD_DUMPRPORT;
    PReq.io_Flags = 0;
    PReq.io_RastPort = PrintRast;
    PReq.io_ColorMap = &PrintCMap;
    PReq.io_Modes = 0;
    PReq.io_SrcX = PReq.io_SrcY = 0;
    PReq.io_SrcWidth = PReq.io_DestCols = BUFF_XSIZE;
    PReq.io_SrcHeight = PReq.io_DestRows = BUFF_YSIZE;
    PReq.io_Special = SPECIAL_NOFORMFEED | SPECIAL_TRUSTME | SPECIAL_NOPRINT;
    DoIO( (void *)&PReq );
}


void BM_ClipPath( Driver D, void *Poly, int NumVerts )
{
    short
        *Points;
    int
        i, x, y, x1, y1;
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
    if( Landscape ) {
        y1 = y1 + 16;   x1 = D->CurrXSize - x1;
        CLIP_POINT( y1, x1 );
        AreaMove( &ClipRP, y1, x1 );
    }
    else {
        x1 = x1 + 16;   y1 = y1 + 1;
        CLIP_POINT( x1, y1 );
        AreaMove( &ClipRP, x1, y1 );
    }

    for( i = 1; i < NumVerts && i < NUM_VERTS; i++ ) {
        if( ((unsigned short *)Points)[2*i] == 0x8000 ) {
            if( Landscape )
                AreaDraw( &ClipRP, y1, x1 );
            else
                AreaDraw( &ClipRP, x1, y1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            if( Landscape ) {
                y1 = y1 + 16;   x1 = D->CurrXSize - x1;
                CLIP_POINT( y1, x1 );
                AreaMove( &ClipRP, y1, x1 );
            }
            else {
                x1 = x1 + 16;   y1 = y1 + 1;
                CLIP_POINT( x1, y1 );
                AreaMove( &ClipRP, x1, y1 );
            }
        }
        else {
            if( Landscape ) {
                x = Points[2*i+1]+16;   y = D->CurrXSize - Points[2*i];
                CLIP_POINT( x, y );
                AreaDraw( &ClipRP, x, y );
            }
            else {
                x = Points[2*i]+16;     y = Points[2*i+1]+1;
                CLIP_POINT( x, y );
                AreaDraw( &ClipRP, x, y );
            }
        }
    }
    if( Landscape ) {
        AreaDraw( &ClipRP, y1, x1 );
    }
    else {
        AreaDraw( &ClipRP, x1, y1 );
    }
    AreaEnd( &ClipRP );
    ClipRP.Mask = 0xFF;
}


void BM_EndClip( Driver D )
{
    if( !DoingClipPath )        return;

    DoingClipPath = 0;

    ClipBlit( &ClipRP, 0, 0, &TempRP, 0, 0, BUFF_XSIZE+32, BUFF_YSIZE+2, 0x80 );
    ClipBlit( &ClipRP, 0, 0, MyScreen, 0, 0, BUFF_XSIZE+32, BUFF_YSIZE+2, 0x20 );
    ClipBlit( &TempRP, 0, 0, MyScreen, 0, 0, BUFF_XSIZE+32, BUFF_YSIZE+2, 0xE0 );
}


void BM_Advance( Driver D, int LastX )
{
    static int CurrX;
    int d, i, j, nx, ny, xs;
    unsigned short *src, *dst;

    if( Landscape ) {
        nx = (D->CurrYSize+15)/16;      /* Number of words across */
        ny = D->CurrXSize;
    }
    else {
        nx = (D->CurrXSize+15)/16;      /* Number of words across */
        ny = D->CurrYSize;
    }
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
        /* Dump the rastport */
        PReq.io_Message.mn_ReplyPort = PrintPort;
        PReq.io_Command = PRD_DUMPRPORT;
        PReq.io_Flags = 0;
        PReq.io_RastPort = PrintRast;
        PReq.io_ColorMap = &PrintCMap;
        PReq.io_Modes = 0;
        PReq.io_SrcX = PReq.io_SrcY = 0;
        PReq.io_SrcWidth = PReq.io_DestCols = XMax;
        PReq.io_SrcHeight = PReq.io_DestRows = ny;
        PReq.io_Special = SPECIAL_NOFORMFEED | SPECIAL_TRUSTME;
        DoIO( (void *)&PReq );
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

    if( DoingClipPath ) {
        RP = &TempRP;
    }
    else {
        RP = MyScreen;
    }

    if( Landscape ) {
        Y1 = Y1 + 16;   X1 = D->CurrXSize - X1;
        Y2 = Y2 + 16;   X2 = D->CurrXSize - X2;
        CLIP_POINT( Y1, X2 );
        CLIP_POINT( Y2, X2 );
        Move( RP, Y1, X1 );
        Draw( RP, Y2, X2 );
    }
    else {
        X1 = X1 + 16;   Y1 = Y1 + 1;
        X2 = X2 + 16;   Y2 = Y2 + 1;
        CLIP_POINT( X1, Y1 );
        CLIP_POINT( X2, Y2 );
        Move( RP, X1, Y1 );
        Draw( RP, X2, Y2 );
    }
}


void BM_Polygon( Driver D, void *Poly, int NumVerts )
{
    struct RastPort
        *RP;
    short
        *Points;
    int
        i, x1, y1, x, y;

    if( !DoFill )       return;

    if( DoingClipPath )         RP = &TempRP;
    else                        RP = MyScreen;

    Points = Poly;
    x1 = Points[0];     y1 = Points[1];
    if( Landscape ) {
        y1 = y1 + 16;   x1 = D->CurrXSize - x1;
        CLIP_POINT( y1, x1 );
        AreaMove( RP, y1, x1 );
    }
    else {
        x1 = x1 + 16;   y1 = y1 + 1;
        CLIP_POINT( x1, y1 );
        AreaMove( RP, x1, y1 );
    }

    for( i = 1; i < NumVerts && i < NUM_VERTS; i++ ) {
        if( ((unsigned short *)Points)[2*i] == 0x8000 ) {
            if( Landscape )
                AreaDraw( RP, y1, x1 );
            else
                AreaDraw( RP, x1, y1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            if( Landscape ) {
                y1 = y1 + 16;   x1 = D->CurrXSize - x1;
                CLIP_POINT( y1, x1 );
                AreaMove( RP, y1, x1 );
            }
            else {
                x1 = x1 + 16;   y1 = y1 + 1;
                CLIP_POINT( x1, y1 );
                AreaMove( RP, x1, y1 );
            }
        }
        else {
            if( Landscape ) {
                x = Points[2*i+1]+16;   y = D->CurrXSize - Points[2*i];
                CLIP_POINT( x, y );
                AreaDraw( RP, x, y );
            }
            else {
                x = Points[2*i]+16;     y = Points[2*i+1]+1;
                CLIP_POINT( x, y );
                AreaDraw( RP, x, y );
            }
        }
    }
    if( Landscape ) {
        AreaDraw( RP, y1, x1 );
    }
    else {
        AreaDraw( RP, x1, y1 );
    }
    AreaEnd( RP );
}


void BM_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    struct RastPort
        *RP;
    int
        n;

    if( DoingClipPath )         RP = &TempRP;
    else                        RP = MyScreen;

    DoEdge = 0;
    n = FindLineColor( RGB[3*Val], RGB[3*Val+1], RGB[3*Val+2] );
    SetAPen( RP, n );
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
    struct RastPort
        *RP;
    int
        c, m, y, k,
        r, g, b, n;
    static unsigned short __attribute__((chip))
        Fill[32];

    if( DoingClipPath )         RP = &TempRP;
    else                        RP = MyScreen;

    BNDRYOFF( RP );
    DoFill = 0;
    switch( Typ ) {
    case -1 :                   /* CMYK */
        DoFill = 1;
        DoFill = 1;
        c =  Val >> 24  & 0xFF;
        m = (Val >> 16) & 0xFF;
        y = (Val >>  8) & 0xFF;
        k =  Val        & 0xFF;
        CMYKtoRGB( c, m, y, k, &r, &g, &b );
        MakeColor( r, g, b, Fill );
        SetAfPt( RP, Fill, -2 );
        SetAPen( RP, 255 );
        SetBPen( RP, 0 );
        SetDrMd( RP, JAM2 );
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
        if( (Depth == 3) || (Depth == 8) )      break;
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
        if( (Depth == 3) || (Depth == 8) )      break;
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

    switch( Depth ) {
    case 1 :
        g = RGB_TO_I(r,g,b);
        if( Clustered ) {
            return DITHER2(ClustDith,g,i,j);
        }
        else {
            return DITHER2(BaseDither,g,i,j);
        }

    case 4 :
        g = RGB_TO_I(r,g,b);
        return DITHER16(BaseDither,g,i,j);

    case 3 :
        r = DITHER2(BaseDither,r,i,j) ? 4 : 0;
        g = DITHER2(BaseDither,g,i,j) ? 2 : 0;
        b = DITHER2(BaseDither,b,i,j) ? 1 : 0;
        return r | g | b;

    case 8 :
        r = DITHER6(BaseDither,r,i,j);
        g = DITHER6(BaseDither,r,i,j);
        b = DITHER6(BaseDither,r,i,j);
        return 36*r + 6*g + b;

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
