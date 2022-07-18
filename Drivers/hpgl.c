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

char
    Version[] = "$VER: HPGL 3.3 (21.1.95)";

char
    **ToolType;
struct DiskObject
    *DiskObj;
struct Library
    *IconBase;

FILE
    *OutFile;
double
    *PolyClip;
int
    NumPolyClip,
    PolyType, PolyColor, PolyGrey,
    EdgeType = -1,      EdgeVal = -1,
    YTrans,
    XOffs, YOffs,
    LastX = -2147483648,        LastY = -2147483648;
long
    WindowPtr;
Properties
    Prop;
char
    TRUESTR[] = "TRUE",
    FullName[320];
void
    FileCB( int, ReqGadget *, int, int, int );
double
    Mag,
    Width = 11.0, Height = 8.0;
char
    InitString[256];
int
    GetReq = 1,
    Center = 0,
    Advance,
    Rot90,
    MaxPoints = 0,
    HPGL2 = 0,
    DoFills = 0,
    DoMono = 0,
    NumPens = 7;
unsigned char
    *Hardware,
    DefaultHardware[7*3] = {
        0xFF, 0xFF, 0xFF,       0x00, 0x00, 0x00,
        0xFF, 0x00, 0x00,       0x00, 0xFF, 0x00,
        0x00, 0x00, 0xFF,       0xFF, 0x00, 0xFF,
        0xFF, 0xFF, 0x00
    },
    HWGrey[9] =  { 100,  90,  68,  45,  28,  16,   7,   1,   0 },
    HWScale[9] = {  28,  57,  85, 113, 142, 170, 198, 227, 255 },
    Grey[256],
    Closest[256];

extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;

void FindClosest( int which, unsigned char *CMap, int CMapSize );
void FindGrey( int which, unsigned char *CMap, int CMapSize );
void ParseOpt( char *s );

#define GAD_DEST        1
#define GAD_PAR         2
#define GAD_SER         3
#define GAD_FILE        4
#define NUM_GADS        7


/*#define       YT(y)   (YTrans-(y))*/
/*#define       XY(x,y) (x),YT(y)*/
#define XY(x,y) (long)(((y)-YOffs)*Mag),(long)(((x)-XOffs)*Mag)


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
            {  40,  40, 200, 56, 0, "HP-GL v3.0" },

            {   8,   8, 184,  12, G_STRING, 0, 0, 0, 401, FullName },

            {  16,  24,  40,  12, G_BUTTON|C_RELEASE, "Par:", FileCB },
            {  88,  24,  40,  12, G_BUTTON|C_RELEASE, "Ser:", FileCB },
            { 150,  24,  40,  12, G_BUTTON|C_RELEASE, "File", FileCB },

            {  24,  40,  64,  12, G_BUTTON|M_OK, "OK" },
            { 112,  40,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    int
        i, OK;
    void
        GL_Poly( Driver D, void *Poly, int NumVerts ),
        GL_Line( Driver D, int X1, int Y1, int X2, int Y2 ),
        GL_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join ),
        GL_Null( void ),
        GL_ClipToPath( Driver D, void *Poly, int NumVerts ),
        GL_EndClip( Driver D ),
        GL_SetPolyType( Driver D, int Typ, int Val, int FCol );
    struct Process
        *MyProcess;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            GL_Poly,
            GL_Line,
            0,                  /* PolyLine */
            0,                  /* DefFont */
            0,                  /* DrawChar */
            0,                  /* DefRast */
            0,                  /* Raster */
            GL_SetLineType,
            GL_SetPolyType,
            GL_ClipToPath,
            GL_EndClip,
            (void (*)( Driver, int ))GL_Null,   /* NewTile */
            0,                  /* NewPage */
            0,                  /* Abort */
            1016, 1016,         /* XY DPI */
            0, 0, 11176, 8636,  /* XY Pos, XYSize */
            0, 0, 1, 1,         /* RemXY, NumHV */
            0,                  /* NumPasses */
            0,                  /* GradQuality */
            0,                  /* Capabilities */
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
        if( !OK )       return 1;
        (void)sprintf( EnvVar, "PV/HPGLExportPath=%s", FullName );
        MyPutenv( EnvVar );
    }

    /* Get the file name */
    MyProcess = (struct Process *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    /* Open it */
    OutFile = fopen( FullName, "w" );
    if( !OutFile ) {
        MyProcess->pr_WindowPtr = OldWin;
        return 1;
    }

    for( i = 0; i < Prop->NumColor; i++ ) {
        FindClosest( i, Prop->ColorMap, NumPens );
        FindGrey( i, Prop->ColorMap, 9 );
    }

    if( *InitString ) {
        fputs( InitString, OutFile );
        putc( '\n', OutFile );
    }

    if( Prop->Portrait ) {
        if( Rot90 ) {
            fputs( "RO90IPIW\n", OutFile );
        }
        else {
            fputs( "RO0IPIW\n", OutFile );
        }
    }
    else {
        if( Rot90 ) {
            fputs( "RO0IPIW\n", OutFile );
        }
        else {
            fputs( "RO90IPIW\n", OutFile );
        }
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

    Driv.CurrXSize = (Height / Mag) * 1016;
    Driv.CurrYSize = (Width / Mag) * 1016;

    YTrans = Driv.CurrYSize;
    if( Center ) {
        XOffs = Driv.CurrXSize / 2;
        YOffs = Driv.CurrYSize / 2;
    }

    if( DoFills ) {
        Driv.ClipToPath = GL_ClipToPath;
        Driv.EndClip = GL_EndClip;
        Driv.DeviceCaps |= DC_CLIPS;
    }

    if( HPGL2 ) {
        Driv.DeviceCaps |= DC_COLORS;
        fputs( "TR0\n", OutFile );
    }

    /* Display everything */
    (*Prop->DisplayAll)( &Driv );

    /* All done! */

    if( Advance ) {
        fputs( "RO0IPIW\n", OutFile );  /* ??? */
    }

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
    else if( strnicmp( s, "HPGL2=", 6 ) == 0 ) {
        HPGL2 = (stricmp( s + 6, TRUESTR ) == 0);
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
    else if( strnicmp( s, "CENTER=", 7 ) == 0 ) {
        Center = (stricmp( s + 7, TRUESTR ) == 0);
    }
    else if( strnicmp( s, "MONO=", 5 ) == 0 ) {
        DoMono = (stricmp( s + 5, TRUESTR ) == 0);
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
    else if( strnicmp( s, "PATTS=", 6 ) == 0 ) {
        DoFills = (stricmp( s + 6, TRUESTR ) == 0);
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
    else if( strnicmp( s, "MAXPOINTS=", 10 ) == 0 ) {
        MaxPoints = atoi( s + 10 );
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
        c, m, y, k,
        r, g, b,
        j, min, val,
        r1, g1, b1, x;

    min = 0x7FFFFFFF;
    c = CMap[4*which+0];  m = CMap[4*which+1];  y = CMap[4*which+2];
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

void FindGrey( int which, unsigned char *CMap, int CMapSize )
{
    int
        i, r, g, b, gr,
        c, m, y, k;

    c = CMap[4*which+0]; m = CMap[4*which+1]; y = CMap[4*which+2];
    k = CMap[4*which+3];
    CMYKtoRGB( c, m, y, k, &r, &g, &b );

    gr = (77*r + 150*g + 28*b) / 255;

    for( i = 0; (gr >= HWScale[i]) && (i < CMapSize); i++ ) {
        /* NOTHING */
    }
    if( i >= CMapSize ) i = CMapSize - 1;
    Grey[which] = HWGrey[i];
}


void Act_GL_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    if( (X1 == LastX) && (Y1 == LastY) ) {
        fprintf( OutFile, "PA %d, %d;\n", XY(X2,Y2) );
        LastX = X2;     LastY = Y2;
    }
    else if( (X2 == LastX) && (Y2 == LastY) ) {
        fprintf( OutFile, "PA %d, %d;\n", XY(X1,Y1) );
        LastX = X1;     LastY = Y1;
    }
    else {
        fprintf( OutFile, "PU; PA %d, %d; PD; PA %d, %d;\n", XY(X1,Y1), XY(X2,Y2) );
        LastX = X2;     LastY = Y2;
    }

    fflush( OutFile );
}


void StartClip( double x1, double y1, double x2, double y2 );
void EndClip( Driver D );
void ClipLine( double *Poly, int Num );

void GL_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    int
        i, p0;

    if( NumPolyClip ) {
        StartClip( (double)X1, (double)Y1, (double)X2, (double)Y2 );
        for( i = p0 = 0; i < NumPolyClip; i++ ) {
            if( ((long *)PolyClip)[4*i] == 0xFFFFFFFF ) {
                ClipLine( PolyClip+2*p0, i-p0 );
                p0 = ++i;
            }
        }
        ClipLine( PolyClip+2*p0, i-p0 );
        EndClip( D );
    }
    else {
        Act_GL_Line( D, X1, Y1, X2, Y2 );
    }
}


void GL_Poly( Driver D, void *VPoints, int n )
{
    int
        i, p0;
    short
        *Points;

    Points = VPoints;
    if(         (PolyType != 1) ||
                NumPolyClip || !(HPGL2 || MaxPoints) )
    {
        return;
    }

    if( HPGL2 && DoMono ) {
        fprintf( OutFile, "FT 10,%d\n", PolyGrey );
    }
    else {
        fprintf( OutFile, "FT 1;SP %d\n", PolyColor );
    }

    fprintf( OutFile, "PU; PA %d, %d; PD; PM0\n", XY(Points[0],Points[1]) );
    for( i = p0 = 0; i < n; i++ ) {
        if( MaxPoints && (i >= MaxPoints ) )    break;
        if( ((unsigned short *)Points)[2*i] == 0x8000 ) {
            fprintf( OutFile, "PA %d, %d; PM1\n", XY(Points[2*p0],Points[2*p0+1]) );
            p0 = i + 1;
            fprintf( OutFile, "PU; PA %d, %d; PD\n", XY(Points[2*p0],Points[2*p0+1]) );
        }
        else if( i != p0 ) {
            fprintf( OutFile, "PA %d, %d\n", XY(Points[2*i],Points[2*i+1]) );
        }
    }
    fprintf( OutFile, "PA %d, %d; PM2; FP\n", XY(Points[2*p0],Points[2*p0+1]) );
    fflush( OutFile );
}


void GL_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    PolyType = Typ;
    PolyColor = Closest[Val];
    PolyGrey = Grey[Val];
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


void GL_Null( void )
{
}


void GL_ClipToPath( Driver D, void *VPoly, int NumVerts )
{
    int
        i, n;
    short
        *Poly;

    Poly = VPoly;
    PolyClip = malloc( NumVerts * 2 * sizeof( double ) );
    if( !PolyClip )     return;

    for( i = n = 0; i < NumVerts; i++ ) {
        if( ((unsigned short *)Poly)[2*i] == 0x8000 ) {
            ((long *)PolyClip)[4*n] = 0xFFFFFFFF;
            ((long *)PolyClip)[4*n+1] = 0xFFFFFFFF;
            PolyClip[2*n+1] = 0;
            n++;
        }
        else if(        (i == 0) ||
                        (Poly[2*i] != Poly[2*i-2]) ||
                        (Poly[2*i+1] != Poly[2*i-1]) )
        {
            PolyClip[2*n] = Poly[2*i];
            PolyClip[2*n+1] = Poly[2*i+1];
            n++;
        }
    }
    NumPolyClip = n;
}


void GL_EndClip( Driver D )
{
    if( NumPolyClip )   free( PolyClip );
    PolyClip = 0;
    NumPolyClip = 0;
}


void MakeLine( double Line[], double v1, double v2, double p1, double p2 )
{
    Line[0] = p2 - v2;
    Line[1] = v1 - p1;
    Line[2] = p1*v2 - p2*v1;
}


int PointOnLine( double X, double Y, double Line[] )
{
    double
        t;

    t = X*Line[0] + Y*Line[1] + Line[2];
    if( t < -0.01 ) {
        return -1;
    }
    else if( t < 0.01 ) {
        return 0;
    }
    else {
        return 1;
    }
}


void Intersect( double Res[], double Line1[], double Line2[] )
{
    Res[0] = Line2[2]*Line1[1] - Line2[1]*Line1[2];
    Res[1] = Line1[2]*Line2[0] - Line1[0]*Line2[2];
    Res[2] = Line2[1]*Line1[0] - Line2[0]*Line1[1];
}


void InsertSeg( double X, double Y, double *L, int *M )
{
    register int
        i, j, n, ok;

    ok = 0; n = 2*(*M);
    for( i = 0; i < n; i += 2 ) {
        if(     (X < L[i]) ||
                ((X == L[i]) && (Y <= L[i + 1])) )
        {
            for( j = n; j > i; j -= 2 ) {
                L[j] = L[j - 2];
                L[j+1] = L[j - 1];
            }
            L[i] = X;
            L[i + 1] = Y;
            (*M)++;
            ok = 1;
            break;
        }
    }
    if( !ok ) {
        L[n] = X;
        L[n + 1 ] = Y;
        (*M)++;
    }
}


double
    px1, py1, px2, py2,
    Line[3],
    FinalArray[1200];
int
    NumPoints;


void StartClip( double x1, double y1, double x2, double y2 )
{
    double
        X, Y;

    NumPoints = 0;
    px1 = x1;   py1 = y1;       px2 = x2;       py2 = y2;
    MakeLine( Line, px1, py1, px2, py2 );
    if( px1 == px2 ) {
        if( py2 < py1 ) {
            X = px1; px1 = px2; px2 = X;
            Y = py1; py1 = py2; py2 = Y;
        }
    }
    else if( px2 < px1 ) {
        X = px1; px1 = px2; px2 = X;
        Y = py1; py1 = py2; py2 = Y;
    }
}



void ClipLine( double *Poly, int Num )
{
    double
        CurrSeg[3],
        Point[3],
        X0, Y0,
        X1, Y1,
        X2, Y2,
        X3, Y3,
        X, Y;
   int
        P0, P1, P2, P3,
        i;

    X0 = Poly[2*Num - 2]; Y0 = Poly[2*Num - 1];
    X1 = Poly[0]; Y1 = Poly[1];
    X2 = Poly[2]; Y2 = Poly[3];
    P0 = PointOnLine( X0, Y0, Line );
    P1 = PointOnLine( X1, Y1, Line );
    P2 = PointOnLine( X2, Y2, Line );
    for( i = 0; i < Num; i++ ) {
        X3 = Poly[(2*i+4)%(2*Num)];
        Y3 = Poly[(2*i+5)%(2*Num)];
        P3 = PointOnLine( X3, Y3, Line );

        if( P1 == 0 ) {
            if( P2 == 0 ) {
                /* OOPS! The line is the same as the current segment */
                if( (P3 != 0) && (P0 != P3) ) {
                    InsertSeg( X2, Y2, FinalArray, &NumPoints );
                }
            }
            else if( (P0 != 0) && (P0 != P2) ) {
                /* Hit an inside corner of the polygon */
                InsertSeg( X1, Y1, FinalArray, &NumPoints );
            }
            goto EndLoop;
        }
        else if( P2 == 0 ) {
            /* We'll check this point again the next iteration */
            goto EndLoop;
        }

        MakeLine( CurrSeg, X1, Y1, X2, Y2 );
        Intersect( Point, Line, CurrSeg );
        if( Point[2] != 0.0 ) {
            X = Point[0] / Point[2];
            Y = Point[1] / Point[2];
            if( (((X1 <= X) && (X <= X2)) || ((X2 <= X) && (X <= X1))) &&
                (((Y1 <= Y) && (Y <= Y2)) || ((Y2 <= Y) && (Y <= Y1))) )
            {
                /* The line segment is intersected */
                InsertSeg( X, Y, FinalArray, &NumPoints );
            }
            else {
            }
        }
EndLoop:
        X0 = X1; Y0 = Y1;
        X1 = X2; Y1 = Y2;
        X2 = X3; Y2 = Y3;
        P0 = P1;
        P1 = P2;
        P2 = P3;
    }
}



void EndClip( Driver D )
{
    double
        *F,
        cx1, cy1,
        cx2, cy2;
    int
        DrawLine,
        i;

    if( px1 == px2 ) {
        for( F = FinalArray, i = 0; i < NumPoints; i += 2 ) {
            cx1 = *F++;         cy1 = *F++;
            cx2 = *F++;         cy2 = *F++;
            if( cy1 < py1 ) {
                if( cy2 > py2 ) {
                    /* The line is longer on both ends */
                    cx1 = px1;  cy1 = py1;
                    cx2 = px2;  cy2 = py2;
                    DrawLine = 1;
                }
                else if( cy2 < py1 ) {
                    /* The line is not shown; delete it */
                    DrawLine = 0;
                }
                else {
                    /* The lower half is clipped off */
                    cx1 = px1;  cy1 = py1;
                    DrawLine = 1;
                }
            }
            else if( cy1 < py2 ) {
                if( cy2 < py2 ) {
                    /* Do nothing */
                    DrawLine = 1;
                }
                else {
                    /* The upper half is clipped off */
                    cx2 = px2;  cy2 = py2;
                    DrawLine = 1;
                }
            }
            else {
                /* The line is not shown; delete it */
                DrawLine = 0;
            }

            if( DrawLine ) {
                Act_GL_Line( D, (int)cx1, (int)cy1, (int)cx2, (int)cy2 );
            }
        }               /* end for */
    }
    else { /* px1 != px2 */
        for( F = FinalArray, i = 0; i < NumPoints; i += 2 ) {
            cx1 = *F++;         cy1 = *F++;
            cx2 = *F++;         cy2 = *F++;
            if( cx1 < px1 ) {
                if( cx2 > px2 ) {
                    /* The line is longer on both ends */
                    cx1 = px1;  cy1 = py1;
                    cx2 = px2;  cy2 = py2;
                    DrawLine = 1;
                }
                else if( cx2 < px1 ) {
                    /* The line is not shown; delete it */
                    DrawLine = 0;
                }
                else {
                    /* The lower half is clipped off */
                    cx1 = px1;  cy1 = py1;
                    DrawLine = 1;
                }
            }
            else if( cx1 < px2 ) {
                if( cx2 < px2 ) {
                    /* Do nothing */
                    DrawLine = 1;
                }
                else {
                    /* The upper half is clipped off */
                    cx2 = px2;  cy2 = py2;
                    DrawLine = 1;
                }
            }
            else {
                /* The line is not shown; delete it */
                DrawLine = 0;
            }

            if( DrawLine ) {
                Act_GL_Line( D, (int)cx1, (int)cy1, (int)cx2, (int)cy2 );
            }
        }               /* end for */
    }                   /* end else */
}

/*** EOF hpgl.c ***/
