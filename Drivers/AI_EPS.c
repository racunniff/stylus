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
#include <time.h>
#include "driver.h"
#include "request.h"

char
    Version[] = "$VER: AI_EPS 3.6 (21.10.95)",
    TRUESTR[] = "TRUE";
int
    EdgeSize[] = { 0, 0, 2, 2, 4 },
    EdgeArray[][4] = { {0}, {0}, {3,1}, {1,1}, {3,1,1,1} },
    DoPatts;

#define INDICATOR       0xFFFFFFFF
#define IND_SPLINE      0x0001
#define IND_MOVETO      0x0002

#define TITLE_INDEX     2
#define DATE_INDEX      3
#define BOUNDS_INDEX    4

char
    *Prologue[] = {
        "%!PS-Adobe-2.0 EPSF-1.2\n",
        "%%Creator: Adobe Illustrator 88(TM) 1.0b2-\n",
        "%%%%Title: (%s)\n",
        "%%%%CreationDate: %s", /* No EOL; ctime() does it for us. */
        "%%%%BoundingBox:%d %d %d %d\n",
        "%%DocumentProcSets: StylusProcs 0 0\n",
        "%%RealCreator: ProVector\n",
        "%%EndComments\n",
        "%%BeginProcSet: StylusProcs\n",
        "userdict /StylusProcs 50 dict dup begin put\n",

        /* Utilities */
        "/bd {bind def} bind def\n",
        "/xd {exch def} bd\n",
        "/ld {load def} bd\n",

        /* Initialization procs */
        "/initialize {StylusProcs begin} bd\n",
        "/terminate /end ld\n",

        /* Set up for setcmykcolor, since it's not defined... */
        "/setcmykcolor where\n",
        "{pop}\n",
        "{\n",
        " /as {\n",
        "  add dup 1.0 gt { pop 1.0 } if\n",
        "  neg 1.0 add\n",
        " } bd\n",
        " /setcmykcolor {\n",
        "  /kk xd /yy xd /mm xd /cc xd\n",
        "  cc kk as mm kk as yy kk as setrgbcolor\n",
        " }bd\n",
        "}ifelse\n",

        /* Path painting operators */
        "/f {_c _m _y _k setcmykcolor closepath fill} bd\n"
        "/s {_C _M _Y _K setcmykcolor closepath stroke} bd\n"
        "/S {_C _M _Y _K setcmykcolor stroke} bd\n"
        "/B {gsave f grestore s} bd\n"
        "/b {closepath gsave f grestore s} bd\n"
        "/n /newpath ld\n",

        /* Grouping/clipping operators */
        "/q /gsave ld\n",
        "/Q /grestore ld\n",
        "/W /clip ld\n",

        /* Path creation operators */
        "/h /closepath ld\n",
        "/m /moveto ld\n",
        "/L /lineto ld\n",
        "/C /curveto ld\n",

        /* Attribute operators */
        "/w /setlinewidth ld\n",
        "/d /setdash ld\n",
        "/j /setlinejoin ld\n",
        "/J /setlinecap ld\n",
        "/k {/_k xd /_y xd /_m xd /_c xd} bd\n",        /* For fills */
        "/K {/_K xd /_Y xd /_M xd /_C xd} bd\n",        /* For strokes */
        "/g {1.0 exch sub /_k xd 0 /_c xd 0 /_m xd 0 /_y xd} bd\n"
        "/G {1.0 exch sub /_K xd 0 /_C xd 0 /_M xd 0 /_Y xd} bd\n"

        /* Clean up the prolog */
        "end\n",
        "%%EndProcSet\n",
        "%%EndProlog\n",
        "%%BeginSetup\n",
        "StylusProcs /initialize get exec\n",
        "%%EndSetup\n",
        "0 J\n",
        "%%Note:\n",
        (char *)0
    },
    *Epilogue[] = {
        "%%PageTrailer\n",
        "%%Trailer\n",
        "StylusProcs /terminate get exec\n",
        "%%EOF\n",
        (char *)0
    };

#define DPI     1500
FILE
    *OutFile;
float
    PlotWidth, PlotHeight,
    Width = 8.5, Height = 11.0,
    YFact;
int
    ProloguePut,
    EPSF,
    EdgeType,   EdgeColor,
    EdgeWeight, EdgeJoin, EdgeCap,
    FillType,   FillColor;
unsigned char
    *CMap;
Properties
    Prop;
long
    WindowPtr;
char
    **ToolType;
struct DiskObject
    *DiskObj;
struct Library
    *IconBase;

char
    PlotBuff[80],
    FullName[401];
int
    GetReq = 1;
extern struct Screen
    *MyIntScr;
extern struct Window
    *MyIntWin;

#define CM_TO_INCH(X)   (X / 2.54)
#define PICA_TO_INCH(X) (X * 0.16608)

#define GAD_DEST        2
#define GAD_FILE        3
#define GAD_PATTS       4
#define GAD_GRADQUAL    5

#define NUM_GADS        8


void
    FileCB( int, ReqGadget *, int, int, int ),
    ParseOpt( char * ),
    PutPrologue( void ),
    PS_Polygon( Driver, void *, int ),
    PS_PolyLine( Driver, void *, int, int ),
    PS_Line( Driver, int, int, int, int ),
    PS_SetLineType( Driver, int, int, int, int ),
    PS_SetPolyType( Driver, int, int, int ),
    PS_ClipToPath( Driver, void *, int ),
    PS_EndClip( Driver ),
    PS_Null( void );

ReqGadget
    GList[] = {
        {  40,  40, 360,  84, 0, "AI EPS v3.0" },

        {   4,  40, 352,  12, G_LABEL, PlotBuff },

        {  80,   8, 272,  12, G_STRING, 0, 0, 0, 401, FullName },

        {   8,   8,  64,  12, G_BUTTON|C_RELEASE, "File...", FileCB },
        {   8,  24,  88,  12, G_TOGGLE|S_SELECTED, "Patterns" },
        { 288,  24,  64,  12, G_INTEGER, "Grad Qual", 0, 0, 5 },

        {  88,  66,  64,  12, G_BUTTON|M_OK, "OK" },
        { 216,  66,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
    };


#define YT(y)           (YFact-(y))
#define SC(n)           (72.0 * n / (float)DPI)
#define XY(x,y)         SC(x), SC(YT(y))
#define XYI(x,y)        (int)SC(x), (int)SC(YT(y))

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
    int
        tac;
    char
        **tav;
    int
        i, OK;
    struct Process
        *MyProcess;
    APTR
        OldWin;
    static struct _drv
        Driv = {
            PS_Polygon,
            PS_Line,
            PS_PolyLine,
            0,                  /* DefFont */
            0,                  /* DrawChar */
            0,                  /* DefRast */
            0,                  /* Raster */
            PS_SetLineType,
            PS_SetPolyType,
            PS_ClipToPath,
            PS_EndClip,
            (void (*)( Driver, int ))PS_Null,   /* NewTile */
            0,                                  /* NewPage */
            0,                                  /* Abort */
            72, 72, 0, 0,       /* [XY]DPI, Curr[XY]Pos */
            0, 0,               /* Curr[XY]Size */
            0, 0, 1, 1,         /* Rem[XY]Size, Num[HV] */
            0,                  /* NumPasses */
            16,                 /* GradQuality */
            DC_SPLINES | DC_FLOATS | DC_WEIGHTS | DC_COLORS |
                DC_CLIPS | DC_NESTCLIP | DC_FINAL
        };

    if( !argc ) {
        exit( 1 );
    }

    for( tac = argc-1, tav = argv+1; tac; tac--, tav++ ) {
        ParseOpt( *tav );
    }

    if( !Prop ) exit( 1 );
    if( Prop->Version != PV_VERSION ) {
        exit( 1 );
    }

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
    Width = PlotWidth;
    Height = PlotHeight;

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

    /* We need to do it twice here.  Sigh.  */
    for( tac = argc-1, tav = argv+1; tac; tac--, tav++ ) {
        ParseOpt( *tav );
    }

    sprintf( PlotBuff, "Page: %g by %g", PlotWidth, PlotHeight );

    MyIntScr = Prop->PV_Screen;

    if( GetReq ) {
        if( !InitRequest() ) {
            exit( 1 );
        }
        s = MyGetenv( "PV/AIExportPath" );
        if( s ) {
            (void)strcpy( FullName, s );
        }
        OK = GetRequest( GList, NUM_GADS );
        TermRequest();
        if( OK <= 0 ) {
            return 1;
        }
        if( OK ) {
            (void)sprintf( EnvVar, "PV/AIExportPath=%s", FullName );
            MyPutenv( EnvVar );
        }
    }

    if( GList[GAD_PATTS].Flags & S_SELECTED )   DoPatts = 1;
    else                                        DoPatts = 0;

    if( DoPatts )       Driv.DeviceCaps |= (DC_CLIPS | DC_NESTCLIP);
    else                Driv.DeviceCaps &= ~(DC_CLIPS | DC_NESTCLIP);

    Driv.GradQuality = (255*GList[GAD_GRADQUAL].IVal + 50) / 100;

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

    CMap = Prop->ColorMap;

    EPSF = 1;

    Driv.CurrXSize = DPI*Width; Driv.CurrYSize = DPI*Height;
    YFact = DPI*Height;

    /* Display everything */
    (*Prop->DisplayAll)( &Driv );

    /* All done! */
    for( i = 0; Epilogue[i]; i++ ) {
        fputs( Epilogue[i], OutFile );
    }
    fclose( OutFile );
    MyProcess->pr_WindowPtr = OldWin;
}


void ParseOpt( char *s )
{
    double
        atof();

    if( strnicmp( s, "FILE=", 5 ) == 0 ) {
        strncpy( FullName, s + 5, 400 );
    }
    else if( strnicmp( s, "PATTS=", 6 ) == 0 ) {
        if( stricmp( s + 6, TRUESTR ) == 0 )
            GList[GAD_PATTS].Flags |= S_SELECTED;
        else
            GList[GAD_PATTS].Flags &= ~S_SELECTED;
    }
    else if( strnicmp( s, "GRADQUAL=", 9 ) == 0 ) {
        GList[GAD_GRADQUAL].IVal = atoi( s + 9 );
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

    MyIntWin = GetGadWin( GList );
    if( GetFileName( OutDir, OutName, "Save AI EPS:" ) ) {
        FullName = GList[GAD_DEST].PVal;
        strcpy( FullName, OutDir );
        if( *FullName && (FullName[strlen(FullName)-1] != ':') &&
                             (FullName[strlen(FullName)-1] != '/') )
        {
            strcat( FullName, "/" );
        }
        strcat( FullName, OutName );
        ModifyGad( GList, GAD_DEST );
    }
}


void CopyXY( int X, int Y, int *RX, int *RY )
{
    *RX = X;    *RY = Y;
}


void PutPrologue( void )
{
    long
        tm;
    int
        i, t,
        MX, MY,
        LX, LY,
        UX, UY;

    ProloguePut = 1;

    MX = 0.5 + 72*Width;
    MY = 0.5 + 72*Height;

    for( i = 0; Prologue[i]; i++ ) {
        switch( i ) {
        case BOUNDS_INDEX :
            CopyXY( XYI(Prop->O_XMIN, Prop->O_YMIN), &LX, &LY );
            CopyXY( XYI(Prop->O_XMAX, Prop->O_YMAX), &UX, &UY );
            if( UX < LX )       { t = UX; UX = LX; LX = t; }
            if( UY < LY )       { t = UY; UY = LY; LY = t; }
            UX++;       UY++;
            if( LX < 0 )        LX = 0;
            if( LX > MX )       LX = MX;
            if( LY < 0 )        LY = 0;
            if( LY > MY )       LY = MY;
            fprintf( OutFile, Prologue[i], LX, LY, UX, UY );
            break;
        case TITLE_INDEX :
            if( Prop->DocName && *Prop->DocName ) {
                fprintf( OutFile, Prologue[i], Prop->DocName );
            }
            break;
        case DATE_INDEX :
            time( &tm );
            fprintf( OutFile, Prologue[i], ctime(&tm) );
            break;
        default :
            fputs( Prologue[i], OutFile );
            break;
        }
    }

    fflush( OutFile );
}


void PS_Polygon( Driver D, void *Poly, int NumVerts )
{
}


void PrintEdge( void )
{
    float
        tw, ew;
    int
        i,
        c, m, y, k;

    if( EdgeType ) {
        ew = SC(EdgeWeight);
        if( EdgeType == 1 ) {
            fprintf( OutFile, "[] 0 d\n" );
        }
        else {
            tw = ew;
            if( tw < 1.5 )      tw = 1.5;
            fprintf( OutFile, "[ " );
            for( i = 0; i < EdgeSize[EdgeType]; i++ ) {
                fprintf( OutFile, "%g ", EdgeArray[EdgeType][i]*tw );
            }
            fprintf( OutFile, "] 0 d\n" );
        }
        c = CMap[4*EdgeColor];
        m = CMap[4*EdgeColor+1];
        y = CMap[4*EdgeColor+2];
        k = CMap[4*EdgeColor+3];
        if( c || m || y ) {
            fprintf( OutFile, "%g %g %g %g K\n",
                        c/255.0, m/255.0, y/255.0, k/255.0 );
        }
        else {
            fprintf( OutFile, "%g G\n", (255-k)/255.0 );
        }
        fprintf( OutFile, "%g w\n", ew );
        fprintf( OutFile, "%d J %d j\n", EdgeCap, EdgeJoin );
    }
}


void PrintPoints( float *Points, int NumVerts, int Close, int QuitEarly )
{
    int
        i, NextMove;
    float
        PX, PY,
        X0, Y0;

    NextMove = 1;

    if( ((long *)Points)[0] == INDICATOR ) {
        PX = Points[2]; PY = Points[3];
    }
    else {
        PX = Points[0]; PY = Points[1];
    }
    X0 = PX; Y0 = PY;

    for( i = 0; i < NumVerts; i++ ) {
        if( ((long *)Points)[2*i] == INDICATOR ) {
            if( ((long *)Points)[2*i+1] & IND_MOVETO ) {
                if( QuitEarly ) {
                    /* This is for clipping... */
                    if( (X0 != PX) || (Y0 != PY) ) {
                        fprintf( OutFile, "%g %g L\n", XY(X0, Y0) );
                    }
                    return;
                }

                /* Render the object... */
                if( Close ) {
                    if( (X0 != PX) || (Y0 != PY) ) {
                        fprintf( OutFile, "%g %g L\n", XY(X0, Y0) );
                    }
                    if( EdgeType ) {
                        if( FillType )  fputs( "b\n", OutFile );
                        else            fputs( "s\n", OutFile );
                    }
                    else if( FillType ) {
                        fputs( "f\n", OutFile );
                    }
                }
                else {
                    fputs( "S\n", OutFile );
                }

                /* Set the fill to white... */
                fputs( "1 g\n", OutFile );
                NextMove = 1;

                /* Save the first point... */
                X0 = PX = Points[2*i+2];
                Y0 = PY = Points[2*i+3];
            }

            if( ((long *)Points)[2*i+1] & IND_SPLINE ) {
                if(  NextMove ) {
                    fprintf( OutFile, "%g %g m\n",
                                XY(Points[2*i+2], Points[2*i+3]) );
                    NextMove = 0;
                }
                else {
                    if( (PX != Points[2*i+2]) || (PY != Points[2*i+3]) ) {
                        fprintf( OutFile, "%g %g L\n",
                                XY(Points[2*i+2], Points[2*i+3]) );
                    }
                }
                fprintf( OutFile, "%g %g ", XY(Points[2*i+4], Points[2*i+5]) );
                fprintf( OutFile, "%g %g ", XY(Points[2*i+6], Points[2*i+7]) );
                fprintf( OutFile, "%g %g C\n", XY(Points[2*i+8], Points[2*i+9]) );
                PX = Points[2*i+8]; PY = Points[2*i+9];
                i += 4;
            }
        }
        else if( NextMove ) {
            fprintf( OutFile, "%g %g m\n",
                        XY(Points[2*i], Points[2*i+1]) );
            PX = Points[2*i]; PY = Points[2*i+1];
            NextMove = 0;
        }
        else {
            fprintf( OutFile, "%g %g L\n", XY(Points[2*i], Points[2*i+1]) );
            PX = Points[2*i]; PY = Points[2*i+1];
        }
    }

    if( QuitEarly ) {
        if( (X0 != PX) || (Y0 != PY) ) {
            fprintf( OutFile, "%g %g L\n", XY(X0, Y0) );
        }
        return;
    }

    /* Render the object... */
    if( Close ) {
        if( (X0 != PX) || (Y0 != PY) ) {
            fprintf( OutFile, "%g %g L\n", XY(X0, Y0) );
        }
        if( EdgeType ) {
            if( FillType )      fputs( "b\n", OutFile );
            else                fputs( "s\n", OutFile );
        }
        else if( FillType ) {
            fputs( "f\n", OutFile );
        }
    }
    else if( EdgeType ) {
        fputs( "S\n", OutFile );
    }
}


void PS_PolyLine( Driver D, void *Poly, int NumVerts, int Close )
{
    int
        c, m, y, k;

    if( !ProloguePut )  PutPrologue();
    if( !Close && !EdgeType )   return;

    PrintEdge();
    if( Close ) {
        if( FillType == 1 ) {   /* Color fill */
            c = CMap[4*FillColor];
            m = CMap[4*FillColor+1];
            y = CMap[4*FillColor+2];
            k = CMap[4*FillColor+3];
        }
        else if( FillType == -1 ) {
            c =  FillColor >> 24  & 0xFF;
            m = (FillColor >> 16) & 0xFF;
            y = (FillColor >> 8)  & 0xFF;
            k =  FillColor        & 0xFF;
        }

        if( FillType != 0 ) {
            if( c || m || y ) {
                fprintf( OutFile, "%g %g %g %g k\n",
                        c / 255.0, m / 255.0, y / 255.0, k / 255.0 );
            }
            else {
                fprintf( OutFile, "%g g\n", (255-k)/255.0 );
            }
        }
    }

    if( FillType || EdgeType ) {
        PrintPoints( (float *)Poly, NumVerts, Close, 0 );
    }

    fflush( OutFile );
}


void PS_ClipToPath( Driver D, void *Poly, int NumVerts )
{
    if( !ProloguePut )  PutPrologue();

    fprintf( OutFile, "q\n" );
    PrintPoints( (float *)Poly, NumVerts, 1, 1 );
    fprintf( OutFile, "h\nW\nn\n" );

    fflush( OutFile );
}


void PS_EndClip( Driver D )
{
    fprintf( OutFile, "Q\n" );
    fflush( OutFile );
}


void PS_Line( Driver D, int X1, int Y1, int X2, int Y2 )
{
    if( !ProloguePut )  PutPrologue();

    PrintEdge();
    fprintf( OutFile, "%g %g m\n%g %g L\nS\n", XY(X1,Y1), XY(X2,Y2) );
    fflush( OutFile );
}


void PS_SetLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    EdgeType = Typ;     EdgeColor = Val;
    EdgeWeight = Wgt;
    switch( Join & 3 ) {
    case 1 :    EdgeJoin = 0;   break;
    case 2 :    EdgeJoin = 2;   break;
    case 3 :    EdgeJoin = 1;   break;
    default :   EdgeJoin = 0;   break;
    }
    switch( Join & 0x0C ) {
    case 0x00 : EdgeCap = 0;    break;
    case 0x04 : EdgeCap = 2;    break;
    case 0x08 : EdgeCap = 1;    break;
    }
}


void PS_SetPolyType( Driver D, int Typ, int Val, int FCol )
{
    if( Typ == -1 ) {
        FillType = -1;
    }
    else {
        FillType = Typ == 1;
    }
    FillColor = Val;
}


void PS_Null()
{
}


/*** EOF AI_EPS.c ***/
