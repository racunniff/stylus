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
#include <dos/var.h>

#include "all_protos.h"
#include <stdlib.h>
#include <string.h>
#include "hpgl.h"
#include "import.h"
#include "request.h"

char
    Version[] = "$VER: HPGLImport 3.3 (28.2.95)";
static int
    SwapX, SwapY;
extern struct Window
    *MyIntWin;
extern struct Screen
    *MyIntScr;
static struct ImportMessage
    *TmpMsg,
    ImpMsg;
static struct MsgPort
    *InPort,
    *OutPort;
static struct IMP_DATAstruct
    Imp;
static struct IMP_ATTRstruct
    Attrs;

static void ChangePoint( float *X, float *Y )
{
    float
        RX, RY;

    switch( Rotate ) {
    case 0 :
        RX = *X;        RY = *Y;
        break;
    case 90 :
        RX = PaperWidth - *Y;
        RY = *X;
        break;
    case 180 :
        RX = PaperWidth - *X;
        RY = PaperHeight - *Y;
        break;
    case 270 :
        RX = *Y;
        RY = PaperHeight - *X;
        break;
    }

    if( SwapX ) {
        RX = PaperWidth - RX;
    }
    if( SwapY ) {
        RY = PaperHeight - RY;
    }

    *X = RX / 1016.0;   *Y = RY / 1016.0;
}


static void TransformLine( void )
{
    int
        n;

    n = LineType;

    if( n < 0 ) n = -n;
    switch( n ) {
    case 0 :    Attrs.EdgePattern = ET_NONE;            break;
    case 1 :    Attrs.EdgePattern = ET_DOT;             break;
    case 2 :    Attrs.EdgePattern = ET_DASH;            break;
    case 3 :    Attrs.EdgePattern = ET_DASH;            break;
    case 4 :    Attrs.EdgePattern = ET_DASHDOT;         break;
    case 5 :    Attrs.EdgePattern = ET_DASHDOT;         break;
    case 6 :    Attrs.EdgePattern = ET_DASHDOT;         break;
    case 7 :    Attrs.EdgePattern = ET_DASHDOT;         break;
    case 8 :    Attrs.EdgePattern = ET_DASHDOT;         break;
    default :   Attrs.EdgePattern = ET_SOLID;           break;
    }

    switch( LineJoin ) {
    case 1 :    Attrs.JoinType = JT_MITER;              break;
    case 2 :    Attrs.JoinType = JT_MITER;              break;
    case 3 :    Attrs.JoinType = JT_BEVEL;              break;
    case 4 :    Attrs.JoinType = JT_ROUND;              break;
    case 5 :    Attrs.JoinType = JT_BEVEL;              break;
    case 6 :    Attrs.JoinType = JT_NONE;               break;
    default :   Attrs.JoinType = JT_MITER;              break;
    }

    Attrs.EdgeThick = PenWeights[CurrPen] / 1016.0;
    Attrs.EdgeValue = PenMap[CurrPen];
}


static void TransformFill( void )
{
    int
        n;

    switch( FillType ) {
    case 1 :    case 2 :
        Attrs.FillType = FT_COLOR;
        Attrs.FillValue = PenMap[CurrPen];
        break;
    case 3:
        Attrs.FillType = FT_OBJECTS;
        /* Parallel lines */
        n = (FillAngle / 45.0) + 0.5;
        switch( n ) {
        case 0 :        case 4 :        case 8 :
            /* Horizontal */
            Attrs.FillValue = 2;
            break;
        case 1 :        case 5 :
            /* 45 degrees up-right */
            Attrs.FillValue = 5;
            break;
        case 2 :        case 6 :
            /* Vertical */
            Attrs.FillValue = 1;
            break;
        case 3 :        case 7 :
            /* 45 degrees up-left */
            Attrs.FillValue = 4;
            break;
        }
        break;
    case 4 :
        Attrs.FillType = FT_OBJECTS;
        /* Cross-hatching */
        n = (FillAngle / 45.0) + 0.5;
        switch( n ) {
        case 0 :        case 4 :        case 8 :
        case 2 :        case 6 :
            /* 0-degree grid */
            Attrs.FillValue = 3;
            break;
        case 1 :        case 5 :
        case 3 :        case 7 :
            /* 45-degree grid */
            Attrs.FillValue = 6;
            break;
        }
        break;
    case 10 :
        /* Shading */
        Attrs.FillType = FT_COLOR;
        n = 8.0 * FillSpace / 100.0 + 0.5;
        if( n ) {
            Attrs.FillValue = PenMap[7 + n];
        }
        else {
            Attrs.FillValue = PenMap[0];
        }
        break;
    case 21 :
        /* More cross-hatching */
        Attrs.FillType = FT_OBJECTS;
        switch( (int)FillSpace ) {
        case 1 :
            /* Horizontal */
            Attrs.FillValue = 2;
            break;
        case 2 :
            /* Vertical */
            Attrs.FillValue = 1;
            break;
        case 3 :
            /* 45 up-right */
            Attrs.FillValue = 5;
            break;
        case 4 :
            /* 45 up-left */
            Attrs.FillValue = 4;
            break;
        case 5 :
            /* 0-degree grid */
            Attrs.FillValue = 3;
            break;
        case 6 :
            /* 45-degree grid */
            Attrs.FillValue = 6;
            break;
        }
        break;
    }
}


static void DoMsg( long ID, void *Data )
{
    InPort = FindPort( "PV_Import" );
    if( InPort ) {
        ImpMsg.MessageID = ID;
        ImpMsg.MessageData = Data;
        PutMsg( InPort, (struct Message *)&ImpMsg );
        Wait( 1 << OutPort->mp_SigBit );
        do {
            TmpMsg = (struct ImportMessage *)GetMsg( OutPort );
        } while( !TmpMsg );
    }
    else {
        /* No input port; PV must have aborted.  Clean up and quit */
        if( OutPort ) {
            DeletePort( OutPort );
        }
        exit( 1 );
    }
}


int EmitPoly( float *Points, int Size, int Closed )
{
    struct IMP_POLYstruct
        Poly;
    int
        i;

    /* Remove trailing indicators */
    while( Size && (((long *)Points)[2*Size-2] == IND) ) {
        Size--;
    }

    if( Closed ) {
        if( Size < 3 )  return 1;
    }
    else {
        if( Size < 2 )  return 1;
    }

    for( i = 0; i < Size; i++ ) {
        if( ((long *)Points)[2*i] != IND ) {
            ChangePoint( Points+2*i, Points+2*i+1 );
        }
    }
    Poly.NumPoints = Size;
    Poly.PolyPoints = Points;
    if( Closed ) {
        TransformFill();
        Attrs.EdgePattern = ET_NONE;
        DoMsg( IMP_ATTR, (void *)&Attrs );
        DoMsg( IMP_CPLY, (void *)&Poly );
    }
    else {
        TransformLine();
        DoMsg( IMP_ATTR, (void *)&Attrs );
        DoMsg( IMP_OPLY, (void *)&Poly );
    }
    return 1;
}


int EmitLabel( char *Label )
{
    struct IMP_STXTstruct
        Text;

    /* TBD: Text attributes */
    Text.WhichFont = 0;
    Text.CharW = TextWidth / 1016.0;
    Text.CharH = TextHeight / 1016.0;
    Text.BaseX = CurrX;
    Text.BaseY = CurrY;
    ChangePoint( &Text.BaseX, &Text.BaseY );
    switch( Rotate ) {
    case 0 :
        Text.Rotation = atan2( SinText, CosText );
        break;
    case 90 :
        Text.Rotation = atan2( SinText, CosText ) + M_PI / 2;
        break;
    case 180 :
        Text.Rotation = atan2( SinText, CosText ) + M_PI;
        break;
    case 270 :
        Text.Rotation = atan2( SinText, CosText ) - M_PI / 2;
        break;
    }
    Text.NumChars = strlen(Label) + 1;
    DoMsg( IMP_STXT, (void *)&Text );
    return 1;
}

static void
    FileCB();

static char
    OutDir[320],
    OutName[81],
    FullName[401],
    EnvVar[512];

static ReqGadget
    GList[] = {
        {  40,  40, 408, 40, 0, "HPGLImport 3.0 ©1995 Stylus, Inc." },

        {  56,   8, 340, 12, G_STRING|S_SELECTED|M_OK, 0, 0, 4, 401, FullName },

        {   8,   8,  40, 12, G_BUTTON|C_RELEASE, "File", FileCB },

        { 100,  24,  80, 12, G_BUTTON|M_OK, "OK" },
        { 228,  24,  80, 12, G_BUTTON|M_CANCEL, "Cancel" },
    };

static void FileCB(     int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    char
        *s;
    int
        n;
    static char
        OutDir[320],
        OutName[81];

    s = strrchr( FullName, '/' );
    if( !s )    s = strrchr( FullName, ':' );
    if( s ) {
        n = s - FullName + 1;
        if( n > 319 )   n = 319;
        strncpy( OutDir, FullName, n );
        OutDir[n] = 0;
        strncpy( OutName, s+1, 80 );
        OutName[80] = 0;
    }
    else {
        OutDir[0] = 0;
        strncpy( OutName, FullName, 80 );
        FullName[80] = 0;
    }

    MyIntWin = GetGadWin( GList );

    if( GetFileName( OutDir, OutName, "Import HPGL:" ) ) {
        strcpy( FullName, OutDir );
        if( *FullName && (FullName[strlen(FullName)-1] != ':') &&
                             (FullName[strlen(FullName)-1] != '/') )
        {
            strcat( FullName, "/" );
        }
        strcat( FullName, OutName );

        ModifyGad( GList, 1 );
    }
}


void TermImport( void )
{
    TermRequest();
    DoMsg( IMP_QUIT, (void *)0 );
    if( OutPort ) {
        DeletePort( OutPort );
    }
    exit( 0 );
}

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


void InitImport( int argc, char **argv )
{
    char
        *var;

    InPort = FindPort( "PV_Import" );
    if( InPort ) {
        ImpMsg.ExecMessage.mn_Node.ln_Type = NT_MESSAGE;

        OutPort = CreatePort( "HPGLImport", 0 );
        if( !OutPort ) {
            ImpMsg.MessageID = IMP_QUIT;
            PutMsg( InPort, (struct Message *)&ImpMsg );
            exit( 1 );
        }

        ImpMsg.ExecMessage.mn_ReplyPort = OutPort;
        DoMsg( IMP_DATA, &Imp );
        PaperWidth = Imp.PaperMaxX - Imp.PaperMinX;
        if( PaperWidth < 0 ) {
            PaperWidth = -PaperWidth;
            SwapX = 1;
        }
        PaperHeight = Imp.PaperMaxY - Imp.PaperMinY;
        if( PaperHeight < 0 ) {
            PaperHeight = -PaperHeight;
        }
        else {
            SwapY = 1;
        }
        PaperWidth *= 1016.0;   PaperHeight *= 1016.0;
        PaperX2 = P2X = PaperWidth;     PaperY2 = P2Y = PaperHeight;

        if( !Imp.ReqScreen ) {
            MyIntWin = Imp.ReqWindow;
            MyIntScr = MyIntWin->WScreen;
        }
    }

    if( !InitRequest() ) {
        DoMsg( IMP_QUIT, (void *)0 );
        exit( 1 );
    }

    var = MyGetenv( "PV/HPGLImportPath" );
    if( var ) {
        strcpy( FullName, var );
    }

    if( !GetRequest( GList, 5 ) ) {
        TermImport();
    }

    sprintf( EnvVar, "PV/HPGLImportPath=%s", FullName );
    MyPutenv( EnvVar );

    InFile = fopen( FullName, "r" );
    if( !InFile ) {
        TermImport();
    }

    PenMap[0 ] = AddColor( 255, 255, 255 );     /* White */
    PenMap[1 ] = AddColor(   0,   0,   0 );     /* Black */
    PenMap[2 ] = AddColor( 255,   0,   0 );     /* Red */
    PenMap[3 ] = AddColor(   0, 255,   0 );     /* Green */
    PenMap[4 ] = AddColor(   0,   0, 255 );     /* Blue */
    PenMap[5 ] = AddColor( 255,   0, 255 );     /* Magenta */
    PenMap[6 ] = AddColor(   0, 255, 255 );     /* Cyan */
    PenMap[7 ] = AddColor( 255, 255,   0 );     /* Yellow */

    PenMap[8 ] = AddColor( 223, 223, 223 );     /* 12% grey */
    PenMap[9 ] = AddColor( 191, 191, 191 );     /* 25% grey */
    PenMap[10] = AddColor( 159, 159, 159 );     /* 37% grey */
    PenMap[11] = AddColor( 127, 127, 127 );     /* 50% grey */
    PenMap[12] = AddColor(  95,  95,  95 );     /* 62% grey */
    PenMap[13] = AddColor(  63,  63,  63 );     /* 75% grey */
    PenMap[14] = AddColor(  31,  31,  31 );     /* 87% grey */
    PenMap[15] = AddColor(   0,   0,   0 );     /* 100% grey */
}


int AddColor( int r, int g, int b )
{
    struct IMP_COLRstruct
        Color;

    Color.Red = r; Color.Green = g; Color.Blue = b;
    DoMsg( IMP_COLR, &Color );
    return (int)Color.Index;
}

/*** EOF xlate.c ***/
