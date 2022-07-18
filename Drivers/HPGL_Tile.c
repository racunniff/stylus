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
#include <intuition/intuition.h>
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
#include <ctype.h>
#include "driver.h"
#include "request.h"

#define TR(x,xo) (long)(((x)-(xo))*Mag)
#define XT(x,y) (Rot90?TR(y,YOffs):TR(x,XOffs))
#define YT(x,y) (Rot90?TR(x,XOffs):TR(YMax-(y),YOffs))

#define INTERP( A1, A2, U )     (A1 + ((A2 - A1) * U))
#define INDICATOR       0xFFFFFFFF
#define IND_SPLINE      0x00000001
#define IND_MOVETO      0x00000002

char
    Version[] = "$VER: HPGL_Tile 3.3 (21.1.95)";

char
    **ToolType;
struct DiskObject
    *DiskObj;
struct Library
    *IconBase;
void
    FileCB( int, ReqGadget *, int, int, int );
extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;

FILE
    *OutFile;
int
    PolyType, PolyColor, PolyGrey,
    EdgeType = -1,      EdgeVal = -1,
    LastX = -2147483648, LastY = -2147483648;
float
    XOffs, YOffs;
long
    WindowPtr;
Properties
    Prop;
char
    TRUESTR[] = "TRUE",
    InitString[256],
    FullName[320];
double
    Mag,
    Width = 11.0, Height = 8.0,
    XMax, YMax;
float
    CurveFlat = 256.0;          /* i.e. 16*16 */
int
    NumInterp = 5;
#ifdef STACK_CHECKING
extern unsigned long
    _base;                      /* LC dependent */
#endif
char
    AdvanceString[256] = "PU;\n";
int
    DoBox = 0,
    CurrPage = 1,
    FirstPage = 1,
    LastPage = 1,
    XTiles = 1,
    YTiles = 1,
    GetReq = 1,
    Center = 0,
    Advance = 0,
    Rot90 = 0,
    Pause = 0,
    NumPens = 7;
unsigned char
    *Hardware,
    DefaultHardware[7*3] = {
        0xFF, 0xFF, 0xFF,       0x00, 0x00, 0x00,
        0xFF, 0x00, 0x00,       0x00, 0xFF, 0x00,
        0x00, 0x00, 0xFF,       0xFF, 0x00, 0xFF,
        0xFF, 0xFF, 0x00
    },
    Closest[256];


#define GAD_DEST        1
#define GAD_PAR         2
#define GAD_SER         3
#define GAD_FILE        4
#define NUM_GADS        7


void ParseOpt( char *s );
void FindClosest( int which, unsigned char *CMap, int CMapSize );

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
    static char
        EnvVar[512];
    char
        *s;
    static ReqGadget
        GList[] = {
            {  40,  40, 200, 56, 0, "HP-GL Tile v3.0" },

            {   8,   8, 184,  12, G_STRING, 0, 0, 0, 401, FullName },

            {  16,  24,  40,  12, G_BUTTON|C_RELEASE, "Par:", FileCB },
            {  88,  24,  40,  12, G_BUTTON|C_RELEASE, "Ser:", FileCB },
            { 150,  24,  40,  12, G_BUTTON|C_RELEASE, "File", FileCB },

            {  24,  40,  64,  12, G_BUTTON|M_OK, "OK" },
            { 112,  40,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    long
        t,
        p1x, p1y,
        p2x, p2y;
    int
        i, OK;
    void
        GL_PolyLine( Driver D, void *Poly, int NumVerts, int Close ),
        GL_Line( Driver D, int X1, int Y1, int X2, int Y2 ),
        GL_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join ),
        GL_Advance( Driver D, int ),
        GL_Null( void );
    struct Process
        *MyProcess;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            (void (*)(Driver,void *,int))GL_Null,
            GL_Line,
            GL_PolyLine,
            0,                  /* DefFont */
            0,                  /* DrawChar */
            0,                  /* DefRast */
            0,                  /* Raster */
            GL_SetLineType,
            (void (*)(Driver,int,int,int))GL_Null,
            0,                  /* ClipToPath */
            0,                  /* EndClip */
            GL_Advance,
            0,                  /* NewPage */
            0,                  /* Abort */
            1016, 1016,         /* XY DPI */
            0, 0, 11176, 8636,  /* XY Pos, XYSize */
            0, 0, 1, 1,         /* RemXY, NumHV */
            0,                  /* NumPasses */
            0,                  /* GradQuality */
            DC_SPLINES | DC_FLOATS | DC_WEIGHTS,        /* Capabilities */
        };

    if( !argc ) exit( 1 );

    Hardware = DefaultHardware;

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
        ParseOpt( argv[0] );
    }

    if( !Prop || (Prop->Version != PV_VERSION) )        exit( 1 );

    MyIntScr = Prop->PV_Screen;
    if( GetReq ) {
        if( !InitRequest() )    exit( 1 );
        s = MyGetenv( "PV/HPGLExportPath" );
        if( s ) {
            (void)strcpy( FullName, s );
        }
        OK = GetRequest( GList, NUM_GADS );
        TermRequest();
        if( !OK )       return 0;
        (void)sprintf( EnvVar, "PV/HPGLExportPath=%s", FullName );
        MyPutenv( EnvVar );
    }

    /* Get the file name */
    MyProcess = (void *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    /* Open it */
    OutFile = fopen( FullName, "w" );
    if( !OutFile ) {
        MyProcess->pr_WindowPtr = OldWin;
        return 0;
    }

    for( i = 0; i < Prop->NumColor; i++ ) {
        FindClosest( i, Prop->ColorMap, NumPens );
    }

    if( Width > 320000.0 || Height > 320000.0 ) {
        return 0;
    }
    else if( Width > 32000.0 || Height > 32000.0 ) {
        Mag = 10000.0;
    }
    else if( Width > 3200.0 || Height > 3200.0 ) {
        Mag = 1000.0;
    }
    else if( Width > 320.0 || Height > 320.0 ) {
        Mag = 100.0;
    }
    else if( Width > 32.0 ||  Height > 32.0 ) {
        Mag = 10.0;
    }
    else {
        Mag = 1.0;
    }

    /* TBD: Should Rot90 do this? */
    if( Prop->Portrait ) {
        /* Portrait picture on an inherently landscape device */
        Rot90 = !Rot90;
    }

    if( Rot90 ) {
        Driv.NumHoriz = YTiles;
        Driv.NumVert = XTiles;
        Driv.CurrXSize = XMax = (Height / Mag) * 1016;
        Driv.CurrYSize = YMax = (Width / Mag) * 1016;
    }
    else {
        Driv.NumHoriz = XTiles;
        Driv.NumVert = YTiles;
        Driv.CurrXSize = XMax = (Width / Mag) * 1016;
        Driv.CurrYSize = YMax = (Height / Mag) * 1016;
    }

    if( Center ) {
        XOffs = Driv.CurrXSize / 2;
        YOffs = Driv.CurrYSize / 2;
    }

    if( *InitString ) {
        fputs( InitString, OutFile );
        putc( '\n', OutFile );
    }

    /* Set up P1 and P2 to clip */
    p1x = XT(0.0,0.0);          p1y = YT(0.0,0.0);
    p2x = XT(XMax,YMax);        p2y = YT(XMax,YMax);
    if( p1x > p2x ) { t = p1x; p1x = p2x; p2x = t; }
    if( p1y > p2y ) { t = p1y; p1y = p2y; p2y = t; }
    fprintf( OutFile, "IW%d,%d,%d,%d;\n", p1x, p1y, p2x, p2y );

    /* Display everything */
    (*Prop->DisplayAll)( &Driv );

    /* All done! */
    fclose( OutFile );
    MyProcess->pr_WindowPtr = OldWin;

    return 0;
}


void ParseOpt( char *s )
{
    int
        i, r, g, b;

    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( FullName, s + 5, 320 );
    }
    else if( strnicmp( s, "INIT=", 5 ) == 0 ) {
        strncpy( InitString, s + 5, 255 );
        InitString[255] = 0;
    }
    else if( strnicmp( s, "XTILES=", 7 ) == 0 ) {
        XTiles = atoi( s + 7 );
    }
    else if( strnicmp( s, "YTILES=", 7 ) == 0 ) {
        YTiles = atoi( s + 7 );
    }
    else if( strnicmp( s, "PAGECMD=", 8 ) == 0 ) {
        strncpy( AdvanceString, s + 8, 255 );
        AdvanceString[255] = 0;
    }
    else if( strnicmp( s, "NUMPENS=", 8 ) == 0 ) {
        i = atoi( s + 8 );
        if( i > 0 ) {
            NumPens = i + 1;
            if(  Hardware != DefaultHardware ) {
                free( Hardware );
            }
            Hardware = malloc( 3*NumPens );
            for( i = 0; (i < 21) && (i < 3*NumPens); i++ ) {
                Hardware[i] = DefaultHardware[i];
            }
            for( i = 7; i < NumPens; i++ ) {
                Hardware[3*i] = 0;
                Hardware[3*i+1] = 0;
                Hardware[3*i+2] = 0;
            }
        }
    }
    else if( strnicmp( s, "FIRSTPAGE=", 10 ) == 0 ) {
        FirstPage = atoi( s + 10 );
    }
    else if( strnicmp( s, "LASTPAGE=", 9 ) == 0 ) {
        LastPage = atoi( s + 9 );
    }
    else if( strnicmp( s, "SHOWBOX=", 8 ) == 0 ) {
        DoBox = (stricmp( s + 8, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "CENTER=", 7 ) == 0 ) {
        Center = (stricmp( s + 7, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "PAUSE=", 6 ) == 0 ) {
        Pause = (stricmp( s + 6, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "WIDTH=", 6 ) == 0 ) {
        Width = atof( s + 6 );
    }
    else if( strnicmp( s, "HEIGHT=", 7 ) == 0 ) {
        Height = atof( s + 7 );
    }
    else if( strnicmp( s, "ADVANCE=", 8 ) == 0 ) {
        Advance = (stricmp( s + 8, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "ROT90=", 6 ) == 0 ) {
        Rot90 = (stricmp( s + 6, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "PEN", 3 ) == 0 ) {
        i = 0;
        for( s = s + 3; isdigit( *s ); s++ ) {
            i = 10*i + (*s - '0');
        }
        if(             (*s == '=') && (i > 0) && (i < NumPens) &&
                        (sscanf( s + 1, "%d,%d,%d", &r, &g, &b ) == 3) )
        {
            Hardware[3*i  ] = r;
            Hardware[3*i+1] = g;
            Hardware[3*i+2] = b;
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
    else if( strnicmp( s, "SPLINESTEPS=", 12 ) == 0 ) {
        NumInterp = atoi( s + 12 );
    }
    else if( strnicmp( s, "SPLINEACC=", 10 ) == 0 ) {
        CurveFlat = atoi( s + 10 );
        CurveFlat *= CurveFlat;         /* i.e. squared */
    }
}


void FileCB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    static char
        *FullName,
        OutDir[320],
        OutName[81];

    switch( Which ) {
    case GAD_PAR :
        strcpy( GList[GAD_DEST].PVal, "Par:" );
        break;
    case GAD_SER :
        strcpy( GList[GAD_DEST].PVal, "Ser:" );
        break;
    case GAD_FILE :
        MyIntWin = GetGadWin( GList );
        if( GetFileName( OutDir, OutName, "Save HPGL:" ) ) {
            FullName = GList[GAD_DEST].PVal;
            strcpy( FullName, OutDir );
            if( *FullName && (FullName[strlen(FullName)-1] != ':') &&
                             (FullName[strlen(FullName)-1] != '/') )
            {
                strcat( FullName, "/" );
            }
            strcat( FullName, OutName );
        }
        else {
            return;
        }
        break;
    }
    ModifyGad( GList, GAD_DEST );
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

void FindClosest( int which, unsigned char *CMap, int CMapSize )
{
    int
        r, g, b,
        c, m, y, k,
        j, min, val,
        r1, g1, b1, x;

    min = 0x7FFFFFFF;
    c = CMap[4*which+0]; m = CMap[4*which+1]; y = CMap[4*which+2];
    k = CMap[4*which+3];
    CMYKtoRGB( c, m, y, k, &r, &g, &b );
    for( j = 0; j < CMapSize; j++ ) {
        r1 = ((int)Hardware[3*j+0]) - ((int)r);
        g1 = ((int)Hardware[3*j+1]) - ((int)g);
        b1 = ((int)Hardware[3*j+2]) - ((int)b);
        x = r1*r1 + g1*g1 + b1*b1;
        if( x < min ) {
            val = j;    min = x;
        }
    }
    Closest[which] = val;
}


void GL_Advance( Driver D, int LastX )
{
    static ReqGadget
        GList[] = {
            { 150, 75, 300, 52 },
            {   4,  4, 290, 12, G_LABEL, "HPGL paused" },
            { 118, 36,  64, 12, G_BUTTON|M_OK, "Continue" },
        };
    long
        t, p1x, p1y, p2x, p2y;

    if( (CurrPage >= FirstPage) && (CurrPage <= LastPage) ) {
        if( DoBox ) {
            /* Draw a box around the plotting area */
            p1x = XT(0.0,0.0);  p1y = YT(0.0,0.0);
            p2x = XT(XMax,YMax);        p2y = YT(XMax,YMax);
            if( p1x > p2x ) { t = p1x; p1x = p2x; p2x = t; }
            if( p1y > p2y ) { t = p1y; p1y = p2y; p2y = t; }
            /* Make sure box is *JUST* within clip window */
            p1x++; p1y++; p2x--; p2y--;
            fprintf( OutFile, "PU;PA %d,%d;PD;PA %d,%d,%d,%d,%d,%d,%d,%d;PU;\n",
                                p1x, p1y,
                                p1x, p2y, p2x, p2y, p2x, p1y, p1x, p1y );
        }
        if( Advance ) {
            fputs( AdvanceString, OutFile );
        }
        fflush( OutFile );
        if( Pause ) {
            if( !InitRequest() )        exit( 1 );
            (void)GetRequest( GList, 3 );
            TermRequest();
        }
    }
    CurrPage++;
}


void GL_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    long
        lx1, ly1, lx2, ly2;

    if( CurrPage < FirstPage || CurrPage > LastPage )   return;

    lx1 = XT(X1,Y1);    ly1 = YT(X1,Y1);
    lx2 = XT(X2,Y2);    ly2 = YT(X2,Y2);

    if( (lx1 == LastX) && (ly1 == LastY) ) {
        fprintf( OutFile, "PA %d, %d;\n", lx2, ly2 );
        LastX = lx2;    LastY = ly2;
    }
    else if( (lx2 == LastX) && (ly2 == LastY) ) {
        fprintf( OutFile, "PA %d, %d;\n", lx1, ly1 );
        LastX = lx1;    LastY = ly1;
    }
    else {
        fprintf( OutFile, "PU; PA %d, %d; PD; PA %d, %d;\n", lx1, ly1, lx2,ly2 );
        LastX = lx2;    LastY = ly2;
    }

    fflush( OutFile );
}


void GL_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    if( (EdgeType == Typ) && (EdgeVal == Closest[Val]) )        return;

    EdgeType = Typ;     EdgeVal = Closest[Val];

    if( !EdgeType || !EdgeVal )         return;

    switch( Typ ) {
    case 1 :    fputs( "LT;\n", OutFile );      break;
    case 2 :    fputs( "LT 3;\n", OutFile );    break;
    case 3 :    fputs( "LT 2;\n", OutFile );    break;
    case 4 :    fputs( "LT 5;\n", OutFile );    break;
    }
    fprintf( OutFile, "SP %d;\n", Closest[Val] );
}


int CloseEnough(        float p000x, float p000y,
                        float p001x, float p001y,
                        float p011x, float p011y,
                        float p111x, float p111y )
{
    float
        d1x, d1y, d2x, d2y, d3x, d3y,
        l1, l2, l3;

#ifdef STACK_CHECKING
    if( (((unsigned long)&d1x) - _base) < 2048 ) {
        return 1;
    }
#endif

    if( CurveFlat <= 0 )        return 1;

    d1x = p000x - p001x;        d1y = p000y - p001y;
    d2x = p001x - p011x;        d2y = p001y - p011y;
    d3x = p011x - p111x;        d3y = p011y - p111y;
    l1 = d1x*d1x + d1y*d1y;
    l2 = d2x*d2x + d2y*d2y;
    l3 = d3x*d3x + d3y*d3y;

    if( l1 < CurveFlat ) {
        if( l2 < CurveFlat )    return 1;
        if( l3 < CurveFlat )    return 1;
        return 0;
    }
    else if( l2 < CurveFlat ) {
        if( l3 < CurveFlat )    return 1;
        return 0;
    }
    return 0;
}


void PrintSpline(       float p000x, float p000y,
                        float p001x, float p001y,
                        float p011x, float p011y,
                        float p111x, float p111y )
{
    float
        p00tx, p00ty, p0t1x, p0t1y, pt11x, pt11y,
        p0ttx, p0tty, ptt1x, ptt1y, ptttx, pttty,
        t, t1, incr;
    long
        lx, ly;
    int
        i;

    if( CloseEnough( p000x, p000y, p001x, p001y, p011x, p011y, p111x, p111y ) ) {
        /* Don't recurse if the trap is close enough to a straight line */
        incr = 1.0 / NumInterp;
        for( t = 0, i = 0; i < NumInterp; i++, t += incr ) {
            t1 = 1.0 - t;
            p00tx = (t1*p000x) + (t*p001x);
            p00ty = (t1*p000y) + (t*p001y);
            p0t1x = (t1*p001x) + (t*p011x);
            p0t1y = (t1*p001y) + (t*p011y);
            pt11x = (t1*p011x) + (t*p111x);
            pt11y = (t1*p011y) + (t*p111y);
            p0ttx = (t1*p00tx) + (t*p0t1x);
            p0tty = (t1*p00ty) + (t*p0t1y);
            ptt1x = (t1*p0t1x) + (t*pt11x);
            ptt1y = (t1*p0t1y) + (t*pt11y);
            ptttx = (t1*p0ttx) + (t*ptt1x);
            pttty = (t1*p0tty) + (t*ptt1y);

            lx = XT(ptttx,pttty);       ly = YT(ptttx,pttty);
            if( (lx != LastX) || (ly != LastY) ) {
                fprintf( OutFile, "PA %d,%d\n", lx, ly );
                LastX = lx;     LastY = ly;
            }
        }

        lx = XT(p111x,p111y);   ly = YT(p111x,p111y);
        fprintf( OutFile, "PA %d,%d\n", lx, ly );
        LastX = lx;     LastY = ly;
    }
    else {
        p00tx = (p000x + p001x)/2;      p00ty = (p000y + p001y)/2;
        p0t1x = (p001x + p011x)/2;      p0t1y = (p001y + p011y)/2;
        pt11x = (p011x + p111x)/2;      pt11y = (p011y + p111y)/2;

        p0ttx = (p00tx + p0t1x)/2;      p0tty = (p00ty + p0t1y)/2;
        ptt1x = (p0t1x + pt11x)/2;      ptt1y = (p0t1y + pt11y)/2;
        ptttx = (p0ttx + ptt1x)/2;      pttty = (p0tty + ptt1y)/2;

        PrintSpline( p000x, p000y, p00tx, p00ty, p0ttx, p0tty, ptttx, pttty );
        PrintSpline( ptttx, pttty, ptt1x, ptt1y, pt11x, pt11y, p111x, p111y );
    }
}


void GL_PolyLine( Driver D, void *VPoints, int NumPoints, int Close )
{
    int
        i, p0;
    long
        p0x, p0y,
        lx, ly;
    float
        *Points;

    Points = VPoints;
    if( CurrPage < FirstPage || CurrPage > LastPage )   return;

    /* Print the initial point */
    if( ((long *)Points)[0] == INDICATOR ) {
        p0x = XT(Points[2],Points[3]);  p0y = YT(Points[2],Points[3]);
        p0 = 1;
    }
    else {
        p0x = XT(Points[0],Points[1]);  p0y = YT(Points[0],Points[1]);
        p0 = 0;
    }

    fprintf( OutFile, "PU; PA %d, %d; PD\n", p0x, p0y );
    LastX = p0x;        LastY = p0y;

    /* Print the polygon */
    for( i = 0; i < NumPoints; i++ ) {
        if( ((long *)Points)[2*i] == INDICATOR ) {
            if( ((long *)Points)[2*i+1] & IND_MOVETO ) {
                /* Do the moveto */
                if( Close ) {
                    fprintf( OutFile, "PA %d, %d\n", p0x, p0y );
                }
                p0 = i + 1;
                p0x = XT(Points[2*p0],Points[2*p0+1]);
                p0y = YT(Points[2*p0],Points[2*p0+1]);
                fprintf( OutFile, "PU; PA %d, %d; PD\n", p0x, p0y );
                LastX = p0x;    LastY = p0y;
            }
            if( ((long *)Points)[2*i+1] & IND_SPLINE ) {
                /* Lineto the first point */
                lx = XT(Points[2*i+2],Points[2*i+3]);
                ly = YT(Points[2*i+2],Points[2*i+3]);
                fprintf( OutFile, "PA %d, %d\n", lx, ly );
                LastX = lx;     LastY = ly;

                PrintSpline(    Points[2*i+2], Points[2*i+3],
                                Points[2*i+4], Points[2*i+5],
                                Points[2*i+6], Points[2*i+7],
                                Points[2*i+8], Points[2*i+9]    );
                i += 4;         /* Skip 4 points */
            }
        }
        else {
            lx = XT(Points[2*i],Points[2*i+1]);
            ly = YT(Points[2*i],Points[2*i+1]);
            fprintf( OutFile, "PA %d, %d\n", lx, ly );
            LastX = lx; LastY = ly;
        }
    }
    if( Close ) {
        fprintf( OutFile, "PA %d, %d\n", p0x, p0y );
        LastX = p0x;    LastY = p0y;
    }

    fflush( OutFile );
}



void GL_Null( void )
{
}

/*** EOF HPGL_Big.c ***/
