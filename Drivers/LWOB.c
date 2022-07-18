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

#ifdef MAKE_ID
#       undef   MAKE_ID
#endif
#define MAKE_ID(a,b,c,d)        (((a)<<24)|((b)<<16)|((c)<<8)|(d))

#define ID_LWOB         MAKE_ID('L','W','O','B')
#define ID_PNTS         MAKE_ID('P','N','T','S')
#define ID_SRFS         MAKE_ID('S','R','F','S')
#define ID_POLS         MAKE_ID('P','O','L','S')
#define ID_SURF         MAKE_ID('S','U','R','F')
#define ID_COLR         MAKE_ID('C','O','L','R')
#define ID_DIFF         MAKE_ID('D','I','F','F')

#define CM_TO_INCH(X)   (X / 2.54)
#define PICA_TO_INCH(X) (X * 0.16608)

char
    Version[] = "$VER: LWOB 3.1 (13.2.96)";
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
unsigned char
    *RGB;

struct Vert {
    float
        x, y;
    struct Vert
        *Prev, *Next;
};

struct SubPoly {
    int
        NumVerts;               /* Number of vertices in UserVerts */
    struct Vert
        *FirstVert;             /* Upper-left corner vertex */
};

float
    PlotWidth, PlotHeight,
    SplineInc = 0.2;
int
    Debugging = 0,
    SplineDivs = 5;

/* Prototypes */
void
    CB( int, ReqGadget *, int, int, int ),
    ParseOpt( char *s ),
    InitPatts( void ),
    TermPatts( void );

ReqGadget
    GList[] = {
        { 103, 47, 312,  70, 0, "LWOB v3.02" },

        /* The file request button */
        {  12,  8,  40,  12, G_BUTTON|C_RELEASE, "File", CB },

        /* The string/integer gadgets */
/*2*/   {  60,  8, 240,  12, G_STRING|S_SELECTED|M_OK, 0, 0, 0, 400, Buff0 },
/*3*/   { 123, 28,  36,  12, G_INTEGER, "Spline Steps:", 0, 0, 5 },

        /* The OK/Cancel gadgets */
/*4*/   {  30, 48,  60,  12, G_BUTTON|M_OK,       "OK" },
/*5*/   { 222, 48,  60,  12, G_BUTTON|M_CANCEL,   "Cancel" },
    };

void
    *WindowPtr;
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

int
    FillIndex;
int
    DoFill;

#define BUFF_PTS        512

struct PointBuff {
    struct PointBuff
        *Next;
    int
        StartPoint,
        NumPoints;
    float
        Points[2*BUFF_PTS];
};

struct Poly {
    struct Poly
        *Next;
    int
        ColorIndex,
        NumPoints;
    short
        Points[1];
};

struct PointBuff
    *Points,
    *PointTail;
struct Poly
    *Polys;

void SaveLWOB( char * );
void LW_ClipPath( Driver D, void *Poly, int NumVerts );
void LW_EndClip( Driver D );
void LW_Advance( Driver D, int LastX );
void LW_Line( Driver D, int X1, int Y1, int X2, int Y2 );
void LW_Polygon( Driver D, void *Poly, int NumVerts );
void LW_Polyline( Driver D, void *Poly, int NumVerts, int Close );
void LW_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join );
void LW_SetPolyType( Driver D, int Typ, int Val, int FCol );
void LW_DefRast( Driver, char *, int );
void LW_Raster( Driver, int, void * );
void CMYKtoRGB( int, int, int, int, int *, int *, int * );
void DrawPoly( short *, int, void (*)( int, int, int ) );
void DrawLine( int, int, int, int, int, int, int );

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
            LW_Polygon,
            LW_Line,
            LW_Polyline,        /* PolyLine */
            0,                  /* DefFont */
            0,                  /* DrawChar */
            LW_DefRast,         /* DefRast */
            LW_Raster,          /* Raster */
            LW_SetLineType,
            LW_SetPolyType,
            LW_ClipPath,
            LW_EndClip,
            LW_Advance,
            0,                  /* NewPage */
            0,                  /* Abort */
            1, 1,               /* XY DPI */
            0, 0, 0, 0,         /* XY Pos, XYSize */
            0, 0, 1, 1,         /* RemXY, NumHV */
            0,                  /* NumPasses */
            255,                /* GradQuality */
            DC_SPLINES | DC_FLOATS | DC_WEIGHTS,
            0, 0, 0, 0, /* LPad, RPad, TPad, BPad */
        };
    int
        r, g, b,
        c, m, y, k,
        i, OK;

    if( !argc ) exit( 1 );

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
        s = MyGetenv( "PV/LWOBExportPath" );
        if( s ) {
            (void)strcpy( Buff0, s );
        }
        GList[3].IVal = SplineDivs;
        OK = GetRequest( GList, 6 );
        if( OK ) {
            (void)sprintf( EnvVar, "PV/LWOBExportPath=%s", Buff0 );
            MyPutenv( EnvVar );
        }
        SplineDivs = GList[3].IVal;
    }
    else {
        OK = 1;
    }

    if( !OK || !*Buff0 ) {
        TermRequest();
        return 0;
    }

    if( SplineDivs < 1 )        SplineDivs = 1;
    SplineInc = 1.0 / (double)SplineDivs;
    PlotWidth = Prop->PaperWidth;
    PlotHeight = Prop->PaperHeight;
    switch( Prop->PageUnits ) {
    case U_CM :
        PlotWidth = CM_TO_INCH(PlotWidth);
        PlotHeight = CM_TO_INCH(PlotHeight);
        break;
    case U_PICA :
        PlotWidth = PICA_TO_INCH(PlotWidth);
        PlotHeight = PICA_TO_INCH(PlotHeight);
        break;
    }

    Driv.CurrXSize = 128. * PlotWidth + 0.5;
    Driv.CurrYSize = 128. * PlotHeight + 0.5;

    Driv.X_DPI = 128.;
    Driv.Y_DPI = 128.;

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

    MyProcess = (void *)FindTask( 0 );
    OldWin = MyProcess->pr_WindowPtr;
    MyProcess->pr_WindowPtr = (APTR)WindowPtr;

    (*Prop->DisplayAll)( &Driv );

    SaveLWOB( Buff0 );
    MyProcess->pr_WindowPtr = OldWin;

    TermRequest();
}


void SaveLWOB( char *Name )
{
    char
        s[80];
    struct PointBuff
        *Point;
    struct Poly
        *Poly;
    int
        i, n;
    short
        shrt;
    float
        xyz[3];
    void
        *Handle;
    long
        Tag;
    FILE
        *DebugFile = 0;

    Handle = OpenTagFile( Buff0, "w+" );
    if( !Handle )       return;

    if( Debugging ) {
        (void)strcat( Buff0, ".txt" );
        DebugFile = fopen( Buff0, "w" );
    }

    Tag = ID_LWOB;
    n = WriteTagData( Handle, (char *)&Tag, 4 );
    if( n < 0 )         goto Error;

    /* PNTS chunk */
    n = EnterTag( Handle, ID_PNTS );
    if( n < 0 )         goto Error;
    for( Point = Points; Point; Point = Point->Next ) {
        for( i = 0; i < Point->NumPoints; i++ ) {
            xyz[0] = Point->Points[2*i  ] / 128.;
            xyz[1] = Point->Points[2*i+1] / 128.;
            xyz[2] = 0.0;
            if( DebugFile ) {
                fprintf( DebugFile, "%d: %g %g\n", i, xyz[0], xyz[1] );
            }
            /* Transform coordinate system to make everything OK */
            xyz[1] = PlotHeight - xyz[1];
            n = WriteTagData( Handle, (char *)xyz, 3*sizeof(float) );
            if( n < 0 ) goto Error;
        }
    }
    n = ExitTag( Handle );
    if( n < 0 ) goto Error;

    /* SRFS chunk */
    n = EnterTag( Handle, ID_SRFS );
    if( n < 0 ) goto Error;
    for( i = 0; i < Prop->NumColor; i++ ) {
        sprintf( s, "C_%05d", i );
        n = WriteTagData( Handle, s, strlen(s)+1 );
        if( n < 0 )     goto Error;
    }
    n = ExitTag( Handle );
    if( n < 0 ) goto Error;

    /* POLS chunk */
    n = EnterTag( Handle, ID_POLS );
    if( n < 0 ) goto Error;
    for( Poly = Polys; Poly; Poly = Poly->Next ) {
        shrt = Poly->NumPoints;
        n = WriteTagData( Handle, (char *)&shrt, sizeof(short) );
        if( n < 0 )     goto Error;

        n = WriteTagData( Handle, (char *)Poly->Points, shrt*sizeof(short) );
        if( n < 0 )     goto Error;

        shrt = Poly->ColorIndex + 1;
        n = WriteTagData( Handle, (char *)&shrt, sizeof(short) );
        if( n < 0 )     goto Error;
        if( DebugFile ) {
            fprintf( DebugFile, "Poly: %d points\n", Poly->NumPoints );
            for( i = 0; i < Poly->NumPoints; i++ ) {
                fprintf( DebugFile, "\t%5d", Poly->Points[i] );
                if( (i % 8) == 7 ) {
                    fprintf( DebugFile, "\n" );
                }
            }
            fprintf( DebugFile, "\n" );
        }
    }
    n = ExitTag( Handle );
    if( n < 0 ) goto Error;

    for( i = 0; i < Prop->NumColor; i++ ) {
        n = EnterTag( Handle, ID_SURF );
        if( n < 0 )     goto Error;

        sprintf( s, "C_%05d", i );
        n = WriteTagData( Handle, s, strlen(s)+1 );
        if( n < 0 )     goto Error;

        Tag = ID_COLR;
        n = WriteTagData( Handle, (char *)&Tag, sizeof(long) );
        if( n < 0 )     goto Error;

        shrt = 4;
        n = WriteTagData( Handle, (char *)&shrt, sizeof(short) );
        if( n < 0 )     goto Error;

        Tag  = RGB[3*i  ] << 24;
        Tag |= RGB[3*i+1] << 16;
        Tag |= RGB[3*i+2] <<  8;
        n = WriteTagData( Handle, (char *)&Tag, sizeof(long) );
        if( n < 0 )     goto Error;

        Tag = ID_DIFF;
        n = WriteTagData( Handle, (char *)&Tag, sizeof(long) );
        if( n < 0 )     goto Error;

        shrt = 2;
        n = WriteTagData( Handle, (char *)&shrt, sizeof(short) );
        if( n < 0 )     goto Error;

        shrt = 256;
        n = WriteTagData( Handle, (char *)&shrt, sizeof(short) );
        if( n < 0 )     goto Error;

        n = ExitTag( Handle );
        if( n < 0 )     goto Error;
    }

    n = ExitTag( Handle );
Error :
    (void)CloseTagFile( Handle );
    if( DebugFile )     fclose( DebugFile );
}


void ParseOpt( char *s )
{
    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( Buff0, s + 5, 400 );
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
    else if( strnicmp( s, "SPLINESTEPS=", 12 ) == 0 ) {
        SplineDivs = atoi( s + 12 );
    }
    else if( strnicmp( s, "DEBUG=", 6 ) == 0 ) {
        Debugging = atoi( s + 6 );
    }
}


void CB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    MyIntWin = GetGadWin( GList );
    if( GetFileName( DirName, Buff, "Save LWOB:" ) ) {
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



void LW_ClipPath( Driver D, void *Poly, int NumVerts )
{
    DoingClipPath = 1;
}


void LW_EndClip( Driver D )
{
    DoingClipPath = 0;
}


void LW_Advance( Driver D, int LastX )
{
}


void LW_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
}

int AddPoint( float X, float Y )
{
    int
        i;
    struct PointBuff
        *Curr;

    for( Curr = Points; Curr; Curr = Curr->Next ) {
        for( i = 0; i < Curr->NumPoints; i++ ) {
            if( (Curr->Points[2*i] == X) && (Curr->Points[2*i+1] == Y) ) {
                /* Aha! */
                return Curr->StartPoint + i;
            }
        }
    }

    /* Oops - gotta add a new point */
    if( !PointTail ) {
        /* Oops - gotta create the point buffer */
        PointTail = Points = malloc( sizeof(struct PointBuff) );
        if( !PointTail )        return -1;
        PointTail->Next = 0;
        PointTail->StartPoint = PointTail->NumPoints = 0;
    }


    if( PointTail->NumPoints < BUFF_PTS ) {
        /* Fits in current buffer */
        Curr = PointTail;
    }
    else {
        /* Oops - gotta create a new buffer */
        Curr = malloc( sizeof(struct PointBuff) );
        if( !Curr )             return -1;
        Curr->Next = 0;
        Curr->StartPoint = PointTail->StartPoint + BUFF_PTS;
        Curr->NumPoints = 0;
        PointTail->Next = Curr;
        PointTail = Curr;
    }

    i = Curr->NumPoints++;
    Curr->Points[2*i  ] = X;
    Curr->Points[2*i+1] = Y;
    return Curr->StartPoint + i;
}


void LW_Polygon( Driver D, void *Data, int NumPts )
{
}


void AddPoly( struct Vert *Start )
{
    int
        n;
    struct Vert
        *Curr;
    struct Poly
        *New;

    /* First, count the vertices */
    Curr = Start; n = 0;
    do {
        Curr = Curr->Next;
        n++;
    } while( Curr != Start );

    /* Now, initialize the buffer */
    New = malloc( sizeof(struct Poly) + n*sizeof(short) );
    if( !New )  return;
    New->NumPoints = n;
    New->ColorIndex = FillIndex;
    New->Next = Polys;
    Polys = New;

    Curr = Start; n = 0;
    do {
        New->Points[n] = AddPoint( Curr->x, Curr->y );
        Curr = Curr->Next;
        n++;
    } while( Curr != Start );
}


#define INDICATOR       0xFFFFFFFF
#define IND_SPLINE      0x00000001
#define IND_MOVETO      0x00000002

#define GET_IND(p,i)    (((long *)(p))[2*(i)] == INDICATOR)
#define GET_FLG(p,i)    (((long *)(p))[2*(i)+1])

void Bezier( float *Bez, float *x, float *y, float t )
{
    float
        t1,
        p00t, p01t, p11t,
        p0tt, p1tt;

    t1 = 1.0 - t;
    p00t = (t1*Bez[0]) + (t*Bez[2]);
    p01t = (t1*Bez[2]) + (t*Bez[4]);
    p11t = (t1*Bez[4]) + (t*Bez[6]);
    p0tt = (t1*p00t)   + (t*p01t);
    p1tt = (t1*p01t)   + (t*p11t);
    *x   = (t1*p0tt)   + (t*p1tt);

    p00t = (t1*Bez[1]) + (t*Bez[3]);
    p01t = (t1*Bez[3]) + (t*Bez[5]);
    p11t = (t1*Bez[5]) + (t*Bez[7]);
    p0tt = (t1*p00t)   + (t*p01t);
    p1tt = (t1*p01t)   + (t*p11t);
    *y   = (t1*p0tt)   + (t*p1tt);
}

#define TD_BAD  0
#define TD_CW   1
#define TD_CCW  2

int TurnDirection( struct Vert *v )
{
    float
        dx1, dy1, dx2, dy2, val;

    dx1 = v->Prev->x - v->x;
    dy1 = v->Prev->y - v->y;

    dx2 = v->Next->x - v->x;
    dy2 = v->Next->y - v->y;

    val = (dx1*dy2) - (dy1*dx2);

    if( val < -0.00001 )        return TD_CW;
    else if( val > 0.00001 )    return TD_CCW;
    else                        return TD_BAD;
}


void ReversePoly( struct Vert *Start )
{
    struct Vert
        *Curr, *Next;

    Curr = Start;
    do {
        Next = Curr->Next;
        Curr->Next = Curr->Prev;
        Curr->Prev = Next;
        Curr = Next;
    } while( Curr != Start );
}

int PointInPoly( struct Vert *Poly, struct Vert *Point, struct Vert *Result )
{
    struct Vert
        *Curr, *Next;
    float
        x, dx, dy, x0, y0, x1, y1, t;
    int
        NumFound;

    NumFound = 0;
    Curr = Poly;
    do {
        /* Get current line */
        Next = Curr->Next;
        x0 = Curr->x; y0 = Curr->y;
        x1 = Next->x; y1 = Next->y;
        if( y0 > y1 ) {
            t = x0; x0 = x1; x1 = t;
            t = y0; y0 = y1; y1 = t;
        }

        /* See if it's a possible intersection */
        if( (y0 < Point->y) && (Point->y <= y1) ) {
            /* Calculate intersection point */
            dx = x1 - x0; dy = y1 - y0;
            x = x0 + (Point->y - y0) * dx / dy;
            if( x < Point->x ) {
                /* Valid interesting intersection */
                if( !NumFound || (x > Result->x) ) {
                    /* Closest to the left intersection - save it */
                    Result->x = x;
                    Result->y = Point->y;
                    Result->Prev = Curr;
                    Result->Next = Next;
                }
                /* Increment count of found intersections */
                NumFound++;
            }
        }

        Curr = Next;
    } while( Curr != Poly );

    /* If we find an odd number, we're inside the polygon. */
    return NumFound & 1;
}


void LW_Polyline( Driver D, void *Data, int NumPts, int Close )

{
    static int
        MaxTess;
    static struct Vert
        *Tess;
    static int
        MaxSubs;
    static struct SubPoly
        *Subs;

    struct SubPoly
        Swap;
    float
        t, x, y,
        *Poly;
    long
        Ind;
    int
        Found,
        i, j, p0, n, NumTess, NumSubs;
    struct Vert
        *v, *v0;

    if( !DoFill || DoingClipPath || !Close )    return;

    /* Maintain block of vertices for tesselation.  The
     * 2/3 stuff is because we can have at most n/3 subpolys,
     * and each subpoly causes 2 new vertices to be generated.
     */
    n = SplineDivs * NumPts; n += (2*n + 1) / 3;
    if( n > MaxTess ) {
        Tess = realloc( Tess, n * sizeof(struct Vert) );
        if( !Tess )     exit( 1 );
        MaxTess = n;
    }

    /* Tesselate data and convert to subpolygon structure */
    Poly = Data; n = NumSubs = 0;
    for( i = p0 = 0; i < NumPts; i++ ) {
        if( GET_IND( Poly, i ) ) {
            Ind = GET_FLG( Poly, i );
            if( Ind & IND_MOVETO ) {

                /* Check for subpolygon table overflow */
                if( NumSubs >= MaxSubs ) {
                    /* Oops - gotta allocate more room */
                    if( !MaxSubs ) MaxSubs = 4;
                    MaxSubs *= 2;
                    Subs = realloc( Subs, MaxSubs * sizeof(struct SubPoly) );
                    if( !Subs ) exit( 1 );
                }

                /* Check for coincident first and last point */
                if( (Tess[p0].x==Tess[n-1].x) && (Tess[p0].y==Tess[n-1].y) ) {
                    /* Oops - coincident.  Delete it. */
                    n--;
                }

                /* Save off new subpoly */
                Subs[NumSubs].NumVerts = n - p0;
                Subs[NumSubs].FirstVert = Tess + p0;
                NumSubs++;


                /* Point at beginning of next subpoly */
                p0 = n;
                
            }
            if( Ind & IND_SPLINE ) {
                /* Tesselate the spline */
                for( t = 0, j = 0; j <= SplineDivs; j++, t += SplineInc ) {
                    Bezier( Poly + 2*i + 2, &x, &y, t );
                    if( (n==p0) || (x!=Tess[n-1].x) || (y!=Tess[n-1].y) ) {
                        /* It's not the same as the previous point */
                        Tess[n].x = x;
                        Tess[n].y = y;
                        n++;
                    }
                }
                /* Skip the four spline control points */
                i += 4;
            }
        }
        else {
            /* Not an indicator, just an edge.  Copy it. */
            x = Poly[2*i]; y = Poly[2*i+1];
            if( (n == p0) || (x != Tess[n-1].x) || (y != Tess[n-1].y) ) {
                /* It's not the same as the previous point */
                Tess[n].x = x;
                Tess[n].y = y;
                n++;
            }
        }
    }

    /* Check for subpolygon table overflow */
    if( NumSubs >= MaxSubs ) {
        /* Oops - gotta allocate more room */
        if( !MaxSubs ) MaxSubs = 4;
        MaxSubs *= 2;
        Subs = realloc( Subs, MaxSubs * sizeof(struct SubPoly) );
        if( !Subs )     exit( 1 );
    }

    /* Check for coincident first and last point */
    if( (Tess[p0].x == Tess[n-1].x) && (Tess[p0].y == Tess[n-1].y) ) {
        /* Oops - coincident.  Delete it. */
        n--;
    }

    /* Save off subpolygon */
    Subs[NumSubs].NumVerts = n - p0;
    Subs[NumSubs].FirstVert = Tess + p0;
    NumSubs++;

    /* Save off tess high water mark for later use */
    NumTess = n;

    /* Convert float array to circular vertex buffer */
    for( i = 0; i < NumSubs; i++ ) {
        n = Subs[i].NumVerts;
        v = Subs[i].FirstVert;
        for( j = 0; j < n; j++ ) {
            v[j].Prev = v + j - 1;
            v[j].Next = v + j + 1;
        }
        /* Fix up first/last vertex */
        v[0  ].Prev = v + n - 1;
        v[n-1].Next = v;
    }

    /* OK.  Now, further initialize subpolygon structure.  First,
     * find the upper left vertex - defines turn direction and will
     * be used for joining holes.
     */
    for( i = 0; i < NumSubs; i++ ) {
        n = Subs[i].NumVerts;
        v0 = Subs[i].FirstVert;
        for( j = 1; j < n; j++ ) {
            v = Subs[i].FirstVert + j;
            if( (v->y < v0->y) || ((v->y == v0->y) && (v->x < v0->x)) ) {
                v0 = v;
            }
        }
        Subs[i].FirstVert = v0;
    }

    /* First, sort the subpolygons in increasing yx order.  Simple
     * insertion sort O(N^2).
     */
    for( i = 0; i < NumSubs; i++ ) {
        for( j = i + 1; j < NumSubs; j++ ) {
            v0 = Subs[i].FirstVert;
            v  = Subs[j].FirstVert;
            if( (v->y < v0->y) || ((v->y == v0->y)&&(v->x < v0->x)) ) {
                Swap = Subs[i]; Subs[i] = Subs[j]; Subs[j] = Swap;
            }
        }
    }

    /* Now, join up the holes. */
    for( i = 0; i < NumSubs; i++ ) {
        /* See if we can find the enclosing parent polygon */
        Found = 0;
        for( j = 0; j < i; j++ ) {
            /* See if this sub has already been removed. */
            v = Subs[i].FirstVert;
            if( !v )    continue;

            /* Try to join hole to this sub. */
            Found = PointInPoly( Subs[j].FirstVert, v, &Tess[NumTess] );
            if( Found ) {
                /* Aha!  Tess[NumTess] has the new vertex we must
                 * create, as well as the previous and next vertices
                 * in the parent polygon.  First, see if we need
                 * to reverse the subpolygon.
                 */
                n = TurnDirection( v );
                if( n == TD_BAD ) {
                    /* Gag.  Just delete it and go on. */
                    Subs[i].FirstVert = 0;
                    break;
                }

                if( n != TD_CCW ) {
                    /* Reverse it. */
                    ReversePoly( v );
                }
                /* Now, we will create 3 new vertices: the
                 * one we got back from PointInPoly; a duplicate
                 * of that one; and a duplicate of the hole's
                 * FirstVert.
                 */
                Tess[NumTess+1] = Tess[NumTess];
                Tess[NumTess+2] = *v;

                /* Link things up appropriately */
                Tess[NumTess  ].Next = &Tess[NumTess+2];
                Tess[NumTess+2].Prev = &Tess[NumTess  ];

                v->Next              = &Tess[NumTess+1];
                Tess[NumTess+1].Prev = v;

                Tess[NumTess  ].Prev->Next = &Tess[NumTess  ];
                Tess[NumTess+1].Next->Prev = &Tess[NumTess+1];
                Tess[NumTess+2].Next->Prev = &Tess[NumTess+2];

                /* Increment the number of tess. verts */
                NumTess += 3;

                /* Mark the hole as joined. */
                Subs[i].FirstVert = 0;

                /* Break from inner for loop */
                break;
            }
        }
        if( !Found ) {
            /* This is a parent polygon. See if we should reverse it. */
            n = TurnDirection( Subs[i].FirstVert );
            if( n == TD_BAD ) {
                /* Gag.  Just delete it and go on. */
                Subs[i].FirstVert = 0;
            }
            else if( n != TD_CW ) {
                ReversePoly( Subs[i].FirstVert );
            }
        }
    }

    /* Finally, we add all of the polygons that still exist. */
    for( i = 0; i < NumSubs; i++ ) {
        if( !Subs[i].FirstVert )        continue;
        AddPoly( Subs[i].FirstVert );
    }
}


void LW_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
}


void LW_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    DoFill = 0;

    switch( Typ ) {
    case 1 :                    /* Color */
        DoFill = 1;
        FillIndex = Val;
        break;
    }
}


void LW_DefRast( Driver D, char *FileName, int ID )
{
}


void LW_Raster( Driver D, int ID, void *Place )
{
}



/*** EOF LWOB.c ***/
