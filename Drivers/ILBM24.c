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
#include <dos/var.h>
#include "all_protos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp

#include "driver.h"
#include "request.h"
#include "image.h"
#include "ilbm.h"

char
    Version[] = "$VER: ILBM24 3.5 (8.4.95)";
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
    GetReq = 1;

/* Prototypes */
void
    CB( int, ReqGadget *, int, int, int ),
    ParseOpt( char *s ),
    InitPatts( void ),
    TermPatts( void );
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

char
    *OverStrs[] = { "1x", "2x", "4x", 0 };

ReqGadget
    GList[] = {
        {  40, 40, 320, 124, 0, "ILBM24 v3.0" },

        /* The file request button */
        {   4,  4,  40,  10, G_BUTTON|C_RELEASE, "File", CB },

        /* The string/integer gadgets */
/*2*/   {  60,  4, 240,  12, G_STRING|S_SELECTED, 0, 0, 0, 400, Buff0 },
/*3*/   {  80, 24,  60,  12, G_INTEGER, " Width:", },
/*4*/   {  80, 44,  60,  12, G_INTEGER, "Height:", },
/*5*/   { 213, 24,  60,  12, G_INTEGER, "X DPI:", },
/*6*/   { 213, 44,  60,  12, G_INTEGER, "Y DPI:", },

        /* The boolean gadgets */
/*7*/   { 213, 64,  64,  12, G_TOGGLE|S_SELECTED, "Patterns" },
/*8*/   { 213, 80,  64,  12, G_TOGGLE|S_SELECTED, "Filter" },

        /* The radio gadgets */
/*9*/   {   8, 64,  64,  12, G_LABEL, "Oversample:", },
/*10*/  { 100, 64,  64,  12, G_RADIO, 0, 0, 0, 3, OverStrs },

        /* The OK/Cancel gadgets */
/*11*/  {  30,108,  60,  12, G_BUTTON|M_OK,       "OK" },
/*12*/  { 213,108,  60,  12, G_BUTTON|M_CANCEL,   "Cancel" },
    };
long
    XMax = 640, YMax = 400,
    XSize = 640, YSize = 640,
    XDPI = 64, YDPI = 58,
    OverSample = 1,
    DoFilter = 1,
    DoPatts = 1;
FILE
    *OutFile;
void
    *WindowPtr;
unsigned char
    *RGB;
int
    DoingClipPath = 0;
void
    *ChanR, *ChanG, *ChanB, *Clip;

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
int
    FillR, FillG, FillB,
    LineR, LineG, LineB;
long
    DoEdge, DoFill;


void BM_ClipPath( Driver D, void *Poly, int NumVerts );
void BM_EndClip( Driver D );
void BM_Advance( Driver D, int LastX );
void BM_Line( Driver D, int X1, int Y1, int X2, int Y2 );
void BM_Polygon( Driver D, void *Poly, int NumVerts );
void BM_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join );
void BM_SetPolyType( Driver D, int Typ, int Val, int FCol );
void BM_DefRast( Driver, char *, int );
void BM_Raster( Driver, int, void * );
void CMYKtoRGB( int, int, int, int, int *, int *, int * );
void DrawPoly( short *, int, void (*)( int, int, int ) );
void DrawLine( int, int, int, int, int, int, int );
int WriteILBM( char * );
void Filter2( void ), Filter4( void ), Average2( void ), Average4( void );
void NumToDo( char *, int );
int RowDone( void );
void AllDone( void );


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
            255,                /* GradQuality */
            DC_RASTERS | DC_COLORS | DC_CLIPS | DC_FINAL,
            0, 0, 0, 0, /* LPad, RPad, TPad, BPad */
        };
    int
        r, g, b,
        c, m, y, k,
        i, OK;
    unsigned char
        *Row;

    if( !argc ) exit( 1 );

    GList[3].IVal = XMax; GList[4].IVal = YMax;
    GList[5].IVal = XDPI; GList[6].IVal = YDPI;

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
        s = MyGetenv( "PV/ILBM24ExportPath" );
        if( s ) {
            (void)strcpy( Buff0, s );
        }
        OK = GetRequest( GList, 13 );
        if( OK ) {
            (void)sprintf( EnvVar, "PV/ILBM24ExportPath=%s", Buff0 );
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

    if( GList[7].Flags & S_SELECTED )   DoPatts = 1;
    else                                DoPatts = 0;

    if( GList[8].Flags & S_SELECTED )   DoFilter = 1;
    else                                DoFilter = 0;

    OverSample = 1 << GList[10].IVal;

    XSize = XMax * OverSample;
    YSize = YMax * OverSample;
    if( DoFilter ) {
        XSize += OverSample+1; YSize += OverSample+1;
    }

    Driv.CurrXSize = XSize;
    Driv.CurrYSize = YSize;

    Driv.X_DPI = XDPI;
    Driv.Y_DPI = YDPI;
    Driv.NumHoriz = 1;
    Driv.NumVert = 1;
    Driv.RemXSize = 0;
    Driv.RemYSize = 0;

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

    /* Allocate raster */
    ChanR = CreateChannel( XSize, YSize );
    ChanG = CreateChannel( XSize, YSize );
    ChanB = CreateChannel( XSize, YSize );
    if( !ChanR || !ChanG || !ChanB ) {
        exit( 1 );
    }
    for( i = 0; i < YSize; i++ ) {
        Row = GetRow( ChanR, i );
        if( !Row )      continue;
        (void)memset( Row, 255, XSize );
        PutRow( ChanR, i );

        Row = GetRow( ChanG, i );
        if( !Row )      continue;
        (void)memset( Row, 255, XSize );
        PutRow( ChanG, i );

        Row = GetRow( ChanB, i );
        if( !Row )      continue;
        (void)memset( Row, 255, XSize );
        PutRow( ChanB, i );
    }

    if( DoPatts ) {
        Clip = CreateChannel( (XSize + 7) / 8, YSize );
        if( !Clip )     DoPatts = 0;
    }

    if( DoPatts ) {
        Driv.DeviceCaps |= DC_CLIPS;
    }
    else {
        Driv.DeviceCaps &= ~DC_CLIPS;
    }

    MyProcess = (void *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    (*Prop->DisplayAll)( &Driv );

    switch( OverSample ) {
    case 2 :
        if( DoFilter ) {
            Filter2();
        }
        else {
            Average2();
        }
        break;
    case 4 :
        if( DoFilter ) {
            Filter4();
        }
        else {
            Average4();
        }
        break;
    }

    (void)WriteILBM( Buff0 );

    MyProcess->pr_WindowPtr = OldWin;

    TermRequest();
}


void ParseOpt( char *s )
{
    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( Buff0, s + 5, 400 );
    }
    else if( strnicmp( s, "WIDTH=", 6 ) == 0 ) {
        GList[3].IVal = atoi( s + 6 );
    }
    else if( strnicmp( s, "HEIGHT=", 7 ) == 0 ) {
        GList[4].IVal = atoi( s + 7 );
    }
    else if( strnicmp( s, "XDPI=", 5 ) == 0 ) {
        GList[5].IVal = atoi( s + 5 );
    }
    else if( strnicmp( s, "YDPI=", 5 ) == 0 ) {
        GList[6].IVal = atoi( s + 5 );
    }
    else if( strnicmp( s, "OVERSAMPLE=", 11 ) == 0 ) {
        switch( atoi( s + 11 ) ) {
        case 1 :        GList[10].IVal = 0;     break;
        case 2 :        GList[10].IVal = 1;     break;
        default :       GList[10].IVal = 2;     break;
        }
    }
    else if( strnicmp( s, "FILTER=", 7 ) == 0 ) {
        if( stricmp( s + 7, TRUESTR ) == 0 )
            GList[8].Flags |= S_SELECTED;
        else
            GList[8].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "PATTS=", 6 ) == 0 ) {
        if( stricmp( s + 6, TRUESTR ) == 0 )
            GList[7].Flags |= S_SELECTED;
        else
            GList[7].Flags &= ~S_SELECTED;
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
}


void CB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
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


void ClipRend( int y, int x1, int x2 )
{
    unsigned char
        *Row;
    int
        i;

    /* Clip */
    if( (y < 0) || (y >= YSize) )       return;
    if( (x2 < 0) || (x1 >= XSize) )     return;
    if( x1 < 0 )        x1 = 0;
    if( x2 >= XSize )   x2 = XSize - 1;

    Row = GetRow( Clip, y );
    if( !Row )  return;
    for( i = x1; i <= x2; i++ ) {
        SETBIT(Row,i);
    }
    PutRow( Clip, y );
}


void BM_ClipPath( Driver D, void *Poly, int NumVerts )
{
    int
        i;
    unsigned char
        *Row;

    if( !DoPatts || DoingClipPath )     return;

    /* First, initialize clip to all 0's */
    for( i = 0; i < YSize; i++ ) {
        Row = GetRow( Clip, i );
        if( !Row )      return;
        (void)memset( Row, 0, (XSize + 7) / 8 );
        PutRow( Clip, i );
    }

    /* Now, render the polygon... */
    DrawPoly( Poly, NumVerts, ClipRend );

    DoingClipPath = 1;
}


void BM_EndClip( Driver D )
{
    if( !DoFill )                       return;
    DoingClipPath = 0;
}


void BM_Advance( Driver D, int LastX )
{
}


void BM_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    if( !DoEdge )       return;
    DrawLine( X1, Y1, X2, Y2, LineR, LineG, LineB );
}


void ScanClip( int y, int x1, int x2 )
{
    unsigned char
        *Row,
        *R, *G, *B;
    int
        i;

    /* Clip */
    if( (y < 0) || (y >= YSize) )       return;
    if( (x2 < 0) || (x1 >= XSize) )     return;
    if( x1 < 0 )        x1 = 0;
    if( x2 >= XSize )   x2 = XSize - 1;

    R = GetRow( ChanR, y );
    G = GetRow( ChanG, y );
    B = GetRow( ChanB, y );
    Row = GetRow( Clip, y );
    if( !R || !G || !B || !Row )        return;
    for( i = x1; i <= x2; i++ ) {
        if( !GETBIT(Row,i) )    continue;
        R[i] = FillR; G[i] = FillG; B[i] = FillB;
    }
    PutRow( ChanR, y );
    PutRow( ChanG, y );
    PutRow( ChanB, y );
}


void Scanline( int y, int x1, int x2 )
{
    unsigned char
        *R, *G, *B;
    int
        i;

    /* Clip */
    if( (y < 0) || (y >= YSize) )       return;
    if( (x2 < 0) || (x1 >= XSize) )     return;
    if( x1 < 0 )        x1 = 0;
    if( x2 >= XSize )   x2 = XSize - 1;

    R = GetRow( ChanR, y );
    G = GetRow( ChanG, y );
    B = GetRow( ChanB, y );
    if( !R || !G || !B )        return;
    for( i = x1; i <= x2; i++ ) {
        R[i] = FillR; G[i] = FillG; B[i] = FillB;
    }
    PutRow( ChanR, y );
    PutRow( ChanG, y );
    PutRow( ChanB, y );
}


void BM_Polygon( Driver D, void *Poly, int NumVerts )
{
    if( !DoFill )       return;
    if( DoPatts && DoingClipPath ) {
        DrawPoly( Poly, NumVerts, ScanClip );
    }
    else {
        DrawPoly( Poly, NumVerts, Scanline );
    }
}


void BM_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    LineR = RGB[3*Val  ];
    LineG = RGB[3*Val+1];
    LineB = RGB[3*Val+2];
    DoEdge = (Typ != 0);
}


void BM_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    int
        r, g, b,
        c, m, y, k;

    DoFill = 0;

    switch( Typ ) {
    case -1 :                   /* CMYK */
        DoFill = 1;
        c =  Val >> 24  & 0xFF;
        m = (Val >> 16) & 0xFF;
        y = (Val >>  8) & 0xFF;
        k =  Val        & 0xFF;
        CMYKtoRGB( c, m, y, k, &r, &g, &b );
        FillR = r;
        FillG = g;
        FillB = b;
        break;

    case 1 :                    /* Color */
        DoFill = 1;
        FillR = RGB[3*Val  ];
        FillG = RGB[3*Val+1];
        FillB = RGB[3*Val+2];
        break;
    }
}


void BM_DefRast( Driver D, char *FileName, int ID )
{
    Image
        *Curr, *New;
    void
        *Handle;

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

    New->Next = Images;
    Images = New;
}


void BM_Raster( Driver D, int ID, void *Place )
{
    Image
        *Curr;
    unsigned char
        *Mask,
        *DR, *DG, *DB,
        *R0, *R1, *R2;
    int
        i, j, x, y,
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

    aw = w = Curr->Width; ah = h = Curr->Height;

    /* Get position of raster */
    FPlace = Place;
    x1 = FPlace[0]; y1 = FPlace[1];
    x2 = FPlace[2]; y2 = FPlace[3];
    fw = x2 - x1; fh = y2 - y1;

    /* Crop and adjust... */
    if( fw < 0 )        { t = x1; x1 = x2; x2 = t; fw = -fw; }
    if( fh < 0 )        { t = y1; y1 = y2; y2 = t; fh = -fh; }
    fx = x1; fy = y1;
    if( (x1 >= XSize) || (y1 >= YSize) || (x2 < 0) || (y2 < 0) ) {
        return;
    }

    if( x1 < 0 )        x1 = 0;
    if( y1 < 0 )        y1 = 0;
    if( x2 >= XSize )   x2 = XSize - 1;
    if( y2 >= YSize )   y2 = YSize - 1;

    sx1 = 0.5 + ((x1 - fx) / (float)fw) * w;
    sy1 = 0.5 + ((y1 - fy) / (float)fh) * h;
    sx2 = 0.5 + ((x2 - fx) / (float)fw) * w;
    sy2 = 0.5 + ((y2 - fy) / (float)fh) * h;

    fw = x2 - x1 + 1; fh = y2 - y1 + 1;
    w = sx2 - sx1 + 1; h = sy2 - sy1 + 1;

    /* OK.  Now, we're going to scale the bitmap going from [sx1,sy1] to */
    /* [sx2,sy2] into the raster going from [x1,y1] to [x2,y2] */
    /* General TBD: We need better scaling than pixel replication... */

    switch( Curr->ImageType ) {
    case IMG_BILEVEL :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;

            DR = GetRow( ChanR, i );
            DG = GetRow( ChanG, i );
            DB = GetRow( ChanB, i );
            R0 = GetRow( Curr->Data0, y );
            if( !DR || !DG || !DB || !R0 )      return;
            if( DoPatts ) {
                Mask = GetRow( Clip, i );
                if( !Mask )                     return;
            }
            for( j = x1; j <= x2; j++ ) {
                if( DoPatts && DoingClipPath && !GETBIT(Mask,j) ) continue;
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                DR[j] = DG[j] = DB[j] = GETBIT(R0,x) ? 255 : 0;
            }
            PutRow( ChanR, i );
            PutRow( ChanG, i );
            PutRow( ChanB, i );
        }
        break;
    case IMG_MONO :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            DR = GetRow( ChanR, i );
            DG = GetRow( ChanG, i );
            DB = GetRow( ChanB, i );
            R0 = GetRow( Curr->Data0, y );
            if( !DR || !DG || !DB || !R0 )      return;
            if( DoPatts ) {
                Mask = GetRow( Clip, i );
                if( !Mask )                     return;
            }
            for( j = x1; j <= x2; j++ ) {
                if( DoPatts && DoingClipPath && !GETBIT(Mask,j) ) continue;
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                DR[j] = DG[j] = DB[j] = R0[x];
            }
            PutRow( ChanR, i );
            PutRow( ChanG, i );
            PutRow( ChanB, i );
        }
        break;
    case IMG_CMAP :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            DR = GetRow( ChanR, i );
            DG = GetRow( ChanG, i );
            DB = GetRow( ChanB, i );
            R0 = GetRow( Curr->Data0, y );
            if( !DR || !DG || !DB || !R0 )      return;
            if( DoPatts ) {
                Mask = GetRow( Clip, i );
                if( !Mask )                     return;
            }
            for( j = x1; j <= x2; j++ ) {
                if( DoPatts && DoingClipPath && !GETBIT(Mask,j) ) continue;
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                t = R0[x];
                r = Curr->ColorMap[3*t  ];
                g = Curr->ColorMap[3*t+1];
                b = Curr->ColorMap[3*t+2];
                DR[j] = r; DG[j] = g; DB[j] = b;
            }
            PutRow( ChanR, i );
            PutRow( ChanG, i );
            PutRow( ChanB, i );
        }
        break;
    case IMG_RGB :
        for( i = y1; i <= y2; i++ ) {
            y = sy1 + (h*(i - y1) + fh/2) / fh;
            if( (y < 0) || (y >= ah) )  continue;
            DR = GetRow( ChanR, i );
            DG = GetRow( ChanG, i );
            DB = GetRow( ChanB, i );
            R0 = GetRow( Curr->Data0, y );
            R1 = GetRow( Curr->Data1, y );
            R2 = GetRow( Curr->Data2, y );
            if( !DR || !DG || !DB || !R0 || !R1 || !R2 )        return;
            if( DoPatts ) {
                Mask = GetRow( Clip, i );
                if( !Mask )                     return;
            }
            for( j = x1; j <= x2; j++ ) {
                if( DoPatts && DoingClipPath && !GETBIT(Mask,j) ) continue;
                x = sx1 + (w*(j - x1) + fw/2) / fw;
                if( (x < 0) || (x >= aw) )      continue;
                r = R0[x]; g = R1[x]; b = R2[x];
                DR[j] = r; DG[j] = g; DB[j] = b;
            }
            PutRow( ChanR, i );
            PutRow( ChanG, i );
            PutRow( ChanB, i );
        }
        break;
    }
}


#define MINCOORD        -32768
#define MAXCOORD        32767
#define INDICATOR       -32768

/* Structure of an active polygon edge */
struct Edge {
    short
        y1, y2,                 /* Starting and ending scanline */
        midx,                   /* Midpoint of current seg */
        x,                      /* Current point */
        ax, ay,                 /* Initial error terms */
        d,                      /* Current error term */
        sx;                     /* Sign of edge */
    struct Edge
        *Next;                  /* Next edge in list */
};      /* 20 bytes */


static struct Edge
    *EdgeFree;

static struct Edge *MakeEdge( short x1, short y1, short x2, short y2 )
{
    struct Edge
        *Res;
    short
        t, dx, dy;

    if( EdgeFree ) {
        Res = EdgeFree;
        EdgeFree = EdgeFree->Next;
    }
    else {
        Res = malloc( sizeof(struct Edge) );
    }
    if( !Res )  return 0;

    if( y2 < y1 ) {
        /* Swap endpoints so line begins at top */
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    Res->midx = x1;

    Res->x = x1;        Res->y1 = y1;
    Res->y2 = y2;

    dx = x2 - x1;       dy = y2 - y1;
    if( dx < 0 ) {
        Res->ax = -dx * 2;
        Res->sx = -1;
    }
    else {
        Res->ax = dx * 2;
        Res->sx = 1;
    }
    Res->ay = dy * 2;

    if( Res->ax > Res->ay ) {
        Res->d = Res->ay - Res->ax / 2;
    }
    else {
        Res->d = Res->ax - Res->ay / 2;
    }

    return Res;

}


static int EdgeCmp( const void *a, const void *b )
{
    return (*(struct Edge **)a)->x - (*(struct Edge **)b)->x;
}



void DrawPoly( short *Poly, int NumPts, void (*Render)( int, int, int ) )
{
    static struct Edge
        **Sorted = 0;           /* Sorted list of edges */
    static short
        NumSorted = 0;          /* Size of the sorted list */
    struct Edge
        *Prev, *Curr, *Next,    /* Loop counters */
        *Active = 0,            /* List of active edges */
        *Below = 0;             /* List of edges below us */
    short
        *CurrPoly,              /* Current subpolygon */
        NumCurr,                /* Size of current subpolygon */
        NumActive = 0,          /* Number of active edges */
        MinRow = MAXCOORD,      /* Minimum Y of polygon */
        MaxRow = MINCOORD,      /* Maximum Y of polygon */
        x1, x2,
        y1, y2,
        i, j,                   /* Loop counters */
        Row,                    /* Current row */
        ax, ay, sx, x, d;       /* Current values for stepping */

    /* Initialize edge list */
    NumPts *= 2;
    for( i = 0; i < NumPts; i += NumCurr + 2 ) {
        /* Get the current subpolygon */
        CurrPoly = Poly + i;
        NumCurr = NumPts - i;
        for( j = 0; (j < NumCurr) && (CurrPoly[j] != INDICATOR); j += 2 ) {
            /* NOTHING */
        }
        if( j < NumCurr )       NumCurr = j;

        /* Add the edges */
        for( j = 0; j < NumCurr; j += 2 ) {
            x1 = CurrPoly[j];
            y1 = CurrPoly[j+1];
            x2 = CurrPoly[(j+2)%NumCurr];
            y2 = CurrPoly[(j+3)%NumCurr];

            if( y1 < MinRow )   MinRow = y1;
            if( y1 > MaxRow )   MaxRow = y1;

            if( y1 == y2 ) {
                /* Put horizontal span in... */
                if( x1 < x2 )   (*Render)( y1, x1, x2 );
                else            (*Render)( y1, x2, x1 );
            }
            else {
                /* Put last dot in... */
                if( y1 < y2 )   (*Render)( y2, x2, x2 );
                else            (*Render)( y1, x1, x1 );

                Curr = MakeEdge( x1, y1, x2, y2 );
                if( !Curr ) {
                    goto Error;
                }

                Curr->Next = Below;
                Below = Curr;
            }
        }
    }

    /* Draw polygon */
    for( Row = MinRow; Row <= MaxRow; Row++ ) {
        /* Find newly activated edges */
        for( Prev = 0, Curr = Below; Curr; Curr = Next ) {
            Next = Curr->Next;
            if( Curr->y1 <= Row ) {
                if( Prev )      Prev->Next = Next;
                else            Below = Next;
                Curr->Next = Active;
                Active = Curr;
                NumActive++;
            }
            else {
                Prev = Curr;
            }
        }

        /* Remove newly inactivated edges */
        for( Prev = 0, Curr = Active; Curr; Curr = Next ) {
            Next = Curr->Next;
            if( Curr->y2 <= Row ) {
                if( Prev )      Prev->Next = Next;
                else            Active = Next;
                Curr->Next = EdgeFree;
                EdgeFree = Curr;
                NumActive--;
            }
            else {
                Prev = Curr;
            }
        }

        if( NumActive > NumSorted ) {
            /* Increase the memory for the sorted list */
            if( NumSorted ) {
                NumSorted *= 2;
                Sorted = realloc( Sorted, NumSorted * sizeof(struct Edge *) );
            }
            else {
                NumSorted = NumActive;
                Sorted = malloc( NumSorted * sizeof(struct Edge *) );
            }
            if( !Sorted ) {
                goto Error;
            }
        }

        /* Sort the active list */
        for( i = 0, Curr = Active; Curr; Curr = Curr->Next, i++ ) {
            Sorted[i] = Curr;
        }
        qsort( Sorted, NumActive, sizeof(struct Edge *), EdgeCmp );

        /* Step all of the edges down */
        for( Curr = Active; Curr; Curr = Curr->Next ) {
            ax = Curr->ax;
            ay = Curr->ay;
            sx = Curr->sx;
            x = Curr->x;
            d = Curr->d;

            if( ax > ay ) {
                /* Skip until we increment in y */
                x1 = x;
                while( d < 0 ) {
                    x += sx; d += ay;
                }
                d -= ax;
        
                /* Skip one more time in x */
                x2 = x;
                x += sx; d += ay;
            }
            else {
                x1 = x2 = x;
                if( d >= 0 ) {
                    x += sx; d -= ay;
                }
                d += ax;
            }
            Curr->x = x; Curr->d = d;
            Curr->midx = (x1 + x2 + 1) / 2;
        }

        /* Render the scanlines */
        for( i = 0; i < NumActive; i += 2 ) {
            x1 = Sorted[i]->midx;
            x2 = Sorted[i+1]->midx;
            (*Render)( Row, x1, x2 );
        }
    }

    return;

Error :
    /* Error handling and cleanup */
    for( Curr = Active; Curr; Curr = Next ) {
        Next = Curr->Next;
        Curr->Next = EdgeFree;
        EdgeFree = Curr;
    }
    for( Curr = Below; Curr; Curr = Next ) {
        Next = Curr->Next;
        Curr->Next = EdgeFree;
        EdgeFree = Curr;
    }
}


void DrawLine( int x1, int y1, int x2, int y2, int CR, int CG, int CB )
{
    int
        dx, dy,                 /* Deltas */
        x, y,                   /* Current point */
        ax, ay,                 /* Initial error terms */
        d, t,                   /* Current error term */
        sx, sy;                 /* Sign of edge */
    unsigned char
        *R, *G, *B,
        *C;

    /* Crude clipping */
    if( y1 < 0 )        y1 = 0;
    if( y1 >= YSize )   y1 = YSize - 1;
    if( y2 < 0 )        y2 = 0;
    if( y2 >= YSize )   y2 = YSize - 1;

    if( y1 > y2 ) {
        /* Always draw in increasing Y (fixes rasterization werdies...) */
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    x = x1;     y = y1;

    dx = x2 - x1;
    if( dx < 0 )        { ax = -dx * 2; sx = -1; }
    else                { ax =  dx * 2; sx =  1; }

    dy = y2 - y1;
    ay =  dy * 2;

    R = GetRow( ChanR, y );
    G = GetRow( ChanG, y );
    B = GetRow( ChanB, y );
    if( !R || !G || !B )        return;

    if( DoPatts ) {
        C = GetRow( Clip, y );
        if( !C )                return;
    }

    if( (x1 == x2) && (y1 == y2) ) {
        if( (x >= 0) && (x < XSize) &&
                (!DoPatts || !DoingClipPath || GETBIT(C,x)) )
        {
            R[x] = CR; G[x] = CG; B[x] = CB;
        }
        PutRow( ChanR, y );
        PutRow( ChanG, y );
        PutRow( ChanB, y );
        return;
    }

    if( ax > ay ) {     /* x dominant */
        d = ay - ax / 2;
        while( 1 ) {
            /* Set the pixel */
            if( (x >= 0) && (x < XSize) &&
                (!DoPatts || !DoingClipPath || GETBIT(C,x)) )
            {
                R[x] = CR; G[x] = CG; B[x] = CB;
            }
            if( x == x2 )       return;
            if( d >= 0 ) {
                PutRow( ChanR, y );
                PutRow( ChanG, y );
                PutRow( ChanB, y );
                y++;
                d -= ax;
                if( (y < 0) || (y >= YSize) )   return;
                R = GetRow( ChanR, y );
                G = GetRow( ChanG, y );
                B = GetRow( ChanB, y );
                if( !R || !G || !B )    return;
                if( DoPatts ) {
                    C = GetRow( Clip, y );
                    if( !C )            return;
                }
            }
            x += sx;
            d += ay;
        }
    }
    else {              /* y dominant */
        d = ax - ay / 2;
        while( 1 ) {
            if( (x >= 0) && (x < XSize) &&
                (!DoPatts || !DoingClipPath || GETBIT(C,x)) )
            {
                R[x] = CR; G[x] = CG; B[x] = CB;
            }
            if( y == y2 )       return;
            if( d >= 0 ) {
                x += sx;
                d -= ay;
            }
            PutRow( ChanR, y );
            PutRow( ChanG, y );
            PutRow( ChanB, y );

            y++;
            d += ax;

            if( (y < 0) || (y >= YSize) )       return;

            R = GetRow( ChanR, y );
            G = GetRow( ChanG, y );
            B = GetRow( ChanB, y );
            if( !R || !G || !B )        return;
            if( DoPatts ) {
                C = GetRow( Clip, y );
                if( !C )                return;
            }
        }
    }
}


long RLEncode( unsigned char *src, unsigned char *dst, int rowSize );

int WriteILBM( char *Name )
{
    void
        *Out;
    unsigned char
        *Row = 0,
        *RLE = 0,
        *Curr;
    long
        Tag;
    DPI_Chunk
        DPI_Data;
    static BMHD_Chunk
        BMHD_data = {
            0, 0, 0, 0, 0, 0,   /* Width, Height, XPos, YPos, Depth, Mask */
            BM_RUNLENGTH, 0, 0, /* Compression, pad, transparency */
            0, 0,               /* XAspect, YAspect */
            0, 0,               /* PageWidth, PageHeight */
        };
    int
        Depth, i, n, bw;

    Out = OpenTagFile( Name, "w+" );
    if( !Out ) {
        return 0;
    }

    Tag = ILBM_ID;
    n = WriteTagData( Out, (char *)&Tag, 4 );
    if( n < 0 ) goto Error;

    /* Write the BMHD */
    BMHD_data.BM_Width = BMHD_data.BM_PageWidth = XMax;
    BMHD_data.BM_Height = BMHD_data.BM_PageHeight = YMax;

    if( XDPI && YDPI ) {
        BMHD_data.BM_XAspect = 10;
        BMHD_data.BM_YAspect = (10*XDPI)/YDPI;
    }
    else {
        BMHD_data.BM_XAspect = 10;
        BMHD_data.BM_YAspect = 11;
    }

    BMHD_data.BM_Depth = Depth = 24;

    n = EnterTag( Out, BMHD_ID );
    if( n < 0 ) goto Error;
    n = WriteTagData( Out, (char *)&BMHD_data, sizeof(BMHD_Chunk) );
    if( n < 0 ) goto Error;
    n = ExitTag( Out );
    if( n < 0 ) goto Error;

    /* Write the DPI chunk */
    if( XDPI && YDPI ) {
        n = EnterTag( Out, DPI_ID );
        if( n < 0 )     goto Error;
        DPI_Data.XDPI = XDPI;
        DPI_Data.YDPI = YDPI;
        n = WriteTagData( Out, (char *)&DPI_Data, sizeof(DPI_Chunk) );
        if( n < 0 )     goto Error;
        n = ExitTag( Out );
        if( n < 0 )     goto Error;
    }

    /* Write the BODY chunk */
    n = EnterTag( Out, BODY_ID );
    if( n < 0 ) goto Error;
    bw = 2*((XMax + 15)/16);
    Row = malloc( bw );
    RLE = malloc( bw + bw/2 );
    Row[bw-2] = Row[bw-1] = 0;

    if( !Row || !RLE )  goto Error;

    NumToDo( "Saving", YMax );

    for( i = 0; i < YMax; i++ ) {
        /* Write the RED data */
        if( !RowDone() )        goto Error;

        Curr = GetRow( ChanR, i );
        if( !Curr )     goto Error;
        IBits0( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits1( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits2( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits3( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits4( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits5( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits6( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits7( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;

        /* Write the GREEN data */
        Curr = GetRow( ChanG, i );
        if( !Curr )     goto Error;
        IBits0( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits1( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits2( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits3( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits4( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits5( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits6( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits7( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;

        /* Write the BLUE data */
        Curr = GetRow( ChanB, i );
        if( !Curr )     goto Error;
        IBits0( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits1( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits2( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits3( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits4( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits5( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits6( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
        IBits7( Curr, Row, XMax );
        n = RLEncode( Row, RLE, bw );
        n = WriteTagData( Out, (char *)RLE, n );
        if( n < 0 )     goto Error;
    }

    free( RLE );
    free( Row );
    RLE = Row = 0;
    n = ExitTag( Out );
    if( n < 0 ) goto Error;

    /* Clean up */
    n = ExitTag( Out );
    if( n < 0 ) goto Error;
    n = CloseTagFile( Out );
    if( n < 0 ) return 0;
    AllDone();
    return 1;

Error :
    AllDone();
    if( RLE )   free( RLE );
    if( Row )   free( Row );
    if( Out )   (void)CloseTagFile( Out );
    return 0;
}

/* RLEncode modified from packer.c */
#define DUMP    0
#define RUN     1

#define MinRun 3        
#define MaxRun 128
#define MaxDat 128

static long putSize;
static char buf[256];   /* [TBD] should be 128?  on stack?*/

#define GetByte()       (*source++)
#define PutByte(c)      { *dest++ = (c); ++putSize; }

static char *PutDump( char *dest, int nn )
{
    int i;

    PutByte(nn-1);
    for(i = 0;  i < nn;  i++)   PutByte(buf[i]);
    return(dest);
}

static char *PutRun( char *dest, int nn, int cc )
{
    PutByte(-(nn-1));
    PutByte(cc);
    return(dest);
}


#define OutDump(nn)   dest = PutDump(dest, nn)
#define OutRun(nn,cc) dest = PutRun(dest, nn, cc)

long RLEncode( unsigned char *src, unsigned char *dst, int rowSize )
{
    char *source, *dest;
    char c,lastc;
    int mode = DUMP;
    short nbuf;                 /* number of chars in buffer */
    short rstart = 0;           /* buffer index current run starts */

#if 0 // [
    memcpy( dst, src, rowSize );
    return rowSize;
#else // ] [
    source = (char *)src;
    putSize = 0;
    buf[0] = lastc = c = GetByte();  /* so have valid lastc */
    nbuf = 1;   rowSize--;      /* since one byte eaten.*/
    dest = (char *)dst;

    for( ;rowSize; rowSize-- ) {
        buf[nbuf++] = c = GetByte();
        switch (mode) {
        case DUMP : 
            /* If the buffer is full, write the length byte, then the data */
            if( nbuf>MaxDat ) {
                OutDump(nbuf-1);  
                buf[0] = c; 
                nbuf = 1;   rstart = 0; 
                break;
            }

            if( c == lastc ) {
                if (nbuf-rstart >= MinRun) {
                    if (rstart > 0) OutDump(rstart);
                    mode = RUN;
                }
                else if( rstart == 0 ) {
                    /* no dump in progress, so can't lose by making these */
                    /*  2 a run.*/
                    mode = RUN;
                }
            }
            else {
                rstart = nbuf-1;                /* first of run */ 
            }
            break;

        case RUN :
            if( (c != lastc) || (nbuf-rstart > MaxRun) ) {
                /* output run */
                OutRun(nbuf-1-rstart,lastc);
                buf[0] = c;
                nbuf = 1; rstart = 0;
                mode = DUMP;
            }
            break;
        }
        lastc = c;
    }

    switch (mode) {
    case DUMP : OutDump(nbuf);                  break;
    case RUN :  OutRun(nbuf-rstart,lastc);      break;
    }

    return putSize;
#endif // ]
}

void Filter2( void )
{
    static short
        Filter[5][5] = {
#if 0
            {  1,  6, 10,  6,  1 },     /*  24 */
            {  6, 20, 43, 20,  6 },     /*  95 */
            { 10, 43, 67, 43, 10 },     /* 173 */
            {  6, 20, 43, 20,  6 },     /*  95 */
            {  1,  6, 10,  6,  1 },     /*  24 */
#define TOT     411
#else
            {  5, 17, 25, 17,  5 },
            { 17, 60, 92, 60, 17 },
            { 25, 92,141, 92, 25 },
            { 17, 60, 92, 60, 17 },
            {  5, 17, 25, 17,  5 },
#define TOT     1005
#endif
        };
    unsigned char
        *Src[5],
        *Dst;
    int
        i, j, x, y, nx, ny, n, t;

    NumToDo( "Filtering", 3*YMax );

    for( i = y = 0; i < YMax; i++, y += 2 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 5; n++ ) {
            Src[n] = GetRow( ChanR, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanR, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 2 ) {
            t = 0;
            for( ny = 0; ny < 5; ny++ ) {
                for( nx = 0; nx < 5; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanR, i );
    }

    for( i = y = 0; i < YMax; i++, y += 2 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 5; n++ ) {
            Src[n] = GetRow( ChanG, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanG, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 2 ) {
            t = 0;
            for( ny = 0; ny < 5; ny++ ) {
                for( nx = 0; nx < 5; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanG, i );
    }

    for( i = y = 0; i < YMax; i++, y += 2 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 5; n++ ) {
            Src[n] = GetRow( ChanB, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanB, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 2 ) {
            t = 0;
            for( ny = 0; ny < 5; ny++ ) {
                for( nx = 0; nx < 5; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanB, i );
    }

    AllDone();

#undef  TOT
}

void Filter4( void )
{
    static short
        Filter[9][9] = {
#if 0
            {  0,  0,  0,  0,  0,  0,  0,  0,  0 },
            {  0,  1,  4,  8, 10,  8,  4,  1,  0 },
            {  0,  4, 12, 25, 29, 25, 12,  4,  0 },
            {  0,  8, 25, 49, 58, 49, 25,  8,  0 },
            {  0, 10, 29, 58, 67, 58, 29, 10,  0 },
            {  0,  8, 25, 49, 58, 49, 25,  8,  0 },
            {  0,  4, 12, 25, 29, 25, 12,  4,  0 },
            {  0,  1,  4,  8, 10,  8,  4,  1,  0 },
            {  0,  0,  0,  0,  0,  0,  0,  0,  0 },
#       define  TOT     999
#else
            {  0,  1,  3,  4,  5,  4,  3,  1,  0 },
            {  1,  3,  7, 11, 13, 11,  7,  3,  1 },
            {  3,  7, 15, 23, 27, 23, 15,  7,  3 },
            {  4, 11, 23, 36, 42, 36, 23, 11,  4 },
            {  5, 13, 27, 42, 49, 42, 27, 13,  5 },
            {  4, 11, 23, 36, 42, 36, 23, 11,  4 },
            {  3,  7, 15, 23, 27, 23, 15,  7,  3 },
            {  1,  3,  7, 11, 13, 11,  7,  3,  1 },
            {  0,  1,  3,  4,  5,  4,  3,  1,  0 },
#       define  TOT     1005
#endif
        };
    unsigned char
        *Src[9],
        *Dst;
    int
        i, j, x, y, nx, ny, n, t;

    NumToDo( "Filtering", 3*YMax );

    for( i = y = 0; i < YMax; i++, y += 4 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 9; n++ ) {
            Src[n] = GetRow( ChanR, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanR, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 4 ) {
            t = 0;
            for( ny = 0; ny < 9; ny++ ) {
                for( nx = 0; nx < 9; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanR, i );
    }

    for( i = y = 0; i < YMax; i++, y += 4 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 9; n++ ) {
            Src[n] = GetRow( ChanG, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanG, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 4 ) {
            t = 0;
            for( ny = 0; ny < 9; ny++ ) {
                for( nx = 0; nx < 9; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanG, i );
    }

    for( i = y = 0; i < YMax; i++, y += 4 ) {
        if( !RowDone() )        return;

        for( n = 0; n < 9; n++ ) {
            Src[n] = GetRow( ChanB, y+n );
            if( !Src[n] )       return;
        }
        Dst = GetRow( ChanB, i );
        if( !Dst )              return;

        for( j = x = 0; j < XMax; j++, x += 4 ) {
            t = 0;
            for( ny = 0; ny < 9; ny++ ) {
                for( nx = 0; nx < 9; nx++ ) {
                    n = Src[ny][x+nx];
                    n *= Filter[ny][nx];
                    t += n;
                }
            }
            n = (t + TOT/2) / TOT;
            if( n > 255 )       n = 255;
            Dst[j] = n;
        }
        PutRow( ChanB, i );
    }

    AllDone();

#undef  TOT
}

void Average2( void )
{
    int
        i, j,
        x, y,
        n;
    unsigned char
        *Src0,
        *Src1,
        *Dst;

    NumToDo( "Averaging", YMax );

    for( i = y = 0; i < YMax; i++, y += 2 ) {
        if( !RowDone() )        return;

        Src0 = GetRow( ChanR, y );
        Src1 = GetRow( ChanR, y+1 );
        Dst = GetRow( ChanR, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 2 ) {
            n = 2;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src1[x  ]; n += Src1[x+1];
            n /= 4;     if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanR, i );

        Src0 = GetRow( ChanG, y );
        Src1 = GetRow( ChanG, y+1 );
        Dst = GetRow( ChanG, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 2 ) {
            n = 2;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src1[x  ]; n += Src1[x+1];
            n /= 4;     if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanG, i );

        Src0 = GetRow( ChanB, y );
        Src1 = GetRow( ChanB, y+1 );
        Dst = GetRow( ChanB, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 2 ) {
            n = 2;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src1[x  ]; n += Src1[x+1];
            n /= 4;     if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanB, i );
    }

    AllDone();
}

void Average4( void )
{
    int
        i, j,
        x, y,
        n;
    unsigned char
        *Src0, *Src1,
        *Src2, *Src3,
        *Dst;

    NumToDo( "Averaging", YMax );

    for( i = y = 0; i < YMax; i++, y += 4 ) {
        if( !RowDone() )        return;

        Src0 = GetRow( ChanR, y );
        Src1 = GetRow( ChanR, y+1 );
        Src2 = GetRow( ChanR, y+2 );
        Src3 = GetRow( ChanR, y+3 );
        Dst = GetRow( ChanR, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 4 ) {
            n = 8;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src0[x+2]; n += Src0[x+3];

            n += Src1[x  ]; n += Src1[x+1];
            n += Src1[x+2]; n += Src1[x+3];

            n += Src2[x  ]; n += Src2[x+1];
            n += Src2[x+2]; n += Src2[x+3];

            n += Src3[x  ]; n += Src3[x+1];
            n += Src3[x+2]; n += Src3[x+3];

            n /= 16;    if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanR, i );

        Src0 = GetRow( ChanG, y );
        Src1 = GetRow( ChanG, y+1 );
        Src2 = GetRow( ChanG, y+2 );
        Src3 = GetRow( ChanG, y+3 );
        Dst = GetRow( ChanG, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 4 ) {
            n = 8;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src0[x+2]; n += Src0[x+3];

            n += Src1[x  ]; n += Src1[x+1];
            n += Src1[x+2]; n += Src1[x+3];

            n += Src2[x  ]; n += Src2[x+1];
            n += Src2[x+2]; n += Src2[x+3];

            n += Src3[x  ]; n += Src3[x+1];
            n += Src3[x+2]; n += Src3[x+3];

            n /= 16;    if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanG, i );

        Src0 = GetRow( ChanB, y );
        Src1 = GetRow( ChanB, y+1 );
        Src2 = GetRow( ChanB, y+2 );
        Src3 = GetRow( ChanB, y+3 );
        Dst = GetRow( ChanB, i );
        if( !Src0 || !Src1 || !Dst )    return;
        for( j = x = 0; j < XMax; j++, x += 4 ) {
            n = 8;
            n += Src0[x  ]; n += Src0[x+1];
            n += Src0[x+2]; n += Src0[x+3];

            n += Src1[x  ]; n += Src1[x+1];
            n += Src1[x+2]; n += Src1[x+3];

            n += Src2[x  ]; n += Src2[x+1];
            n += Src2[x+2]; n += Src2[x+3];

            n += Src3[x  ]; n += Src3[x+1];
            n += Src3[x+2]; n += Src3[x+3];

            n /= 16;    if( n > 255 )   n = 255;
            Dst[j] = n;
        }
        PutRow( ChanB, i );
    }

    AllDone();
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
static struct Screen
    *WBScreen;

void NumToDo( char *What, int Num )
{
    struct Screen
        *Scr;

    if( PctWin ) {
        SetWindowTitles( PctWin, What, (char *)0 );
    }
    else {
        if( MyIntScr ) {
            Scr = MyIntScr;
        }
        else {
            WBScreen = Scr = LockPubScreen( (char *)0 );
        }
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
    NumSoFar = -1;
    if( PctWin )        CloseWindow( PctWin );
    PctWin = 0;
    if( FirstGad )      FreeGadgets( FirstGad );
    FirstGad = LastGad = 0;
    if( VisualInfo )    FreeVisualInfo( VisualInfo );
    VisualInfo = 0;
    if( WBScreen )      UnlockPubScreen( NULL, WBScreen );
    WBScreen = 0;
}


/*** EOF ilbm24.c ***/
