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
#include <string.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#include <stdlib.h>

#define PV_2_1_BUG

int
    Debugging = 0;

#undef IEEE
#include "import.h"
#include "ofnt.h"
#include "request.h"

#include <exec/types.h>
#include <libraries/dos.h>
#include <libraries/dosextens.h>
#include <intuition/intuition.h>
#include <workbench/workbench.h>
#include <dos/var.h>

#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/exec_protos.h>
#include <clib/icon_protos.h>
#include <clib/misc_protos.h>
#include <clib/wb_protos.h>

long SPTieee( long ), SPFieee( long );

char
    **ToolType;
struct DiskObject
    *DiskObj;
struct Library
    *IconBase;

#define ET_NONE         0
#define ET_SOLID        1

/* Stuff for request.c to use */
int
    UseWorkBench;
extern struct Window
    *MyIntWin;
extern struct Screen
    *MyIntScr;
static float
    PageWidth, PageHeight,
    EPS_X1, EPS_X2,
    EPS_Y1, EPS_Y2;
static int
    SwapX = 0, SwapY = 0,
    IgnoreClip = 1,
    DoStop = 1,
    BB_Found = 0,
    NeedFill = 0,
    AskUser = 1,
    ChangeColors = 1,
    DoCenter = 1;
static struct IMP_ATTRstruct
    StrokeAttr = { FT_NONE, JT_MITER, ET_SOLID },
    FillAttr = { FT_COLOR, JT_MITER, ET_NONE },
    ClipAttr = {FT_NONE, JT_NONE, ET_NONE };
static float
    DevMat[6] = {1.0/720.0,0.0, 0.0,-1.0/720.0, 0.0,11.0},
    InvDevMat[6];
static float
    *TPoints;
static struct IMP_POLYstruct
    StrokeData,
    FillData;
static struct IMP_DATAstruct
    Imp;
static struct ImportMessage
    *TmpMsg,
    ImpMsg;
static struct MsgPort
    *InPort,
    *OutPort;
static int
    FirstClip = 1;
static char
    OutDir[320],
    OutName[81],
    FullName[401],
    EnvVar[512],
    TRUESTR[] = "TRUE",
    FALSESTR[] = "FALSE",
    ReadErr[] = "Read error\n";
static long
    Length;
struct FontLookup {
    char
        *Name;
    long
        ID;
    struct FontLookup
        *Next;
};

struct FontLookup
    *FontTab;

static void
    FileCB();

static ReqGadget
    GList[] = {
        {  40,  40, 408, 72, 0, "PSImport 3.0 ©1992-1995 Stylus, Inc." },

        {  56,   8, 340, 12, G_STRING|S_SELECTED|M_OK, 0, 0, 4, 401, FullName },

        {   8,   8,  40, 12, G_BUTTON|C_RELEASE, "File", FileCB },

        { 100,  24,  80, 12, G_TOGGLE|S_SELECTED, "New Colors" },
        { 228,  24,  80, 12, G_TOGGLE, "Center" },
        /* { 100,  40,  80, 12, G_TOGGLE, "Type 1" }, */
        { 228,  40,  80, 12, G_TOGGLE, "No Patts" },

        { 100,  56,  80, 12, G_BUTTON|M_OK, "OK" },
        { 228,  56,  80, 12, G_BUTTON|M_CANCEL, "Cancel" },
    };

#define TIFF_HDR        0xC5D0D3C6L

void IEEEtoFLOAT( long *array, int size )
{
    int
        i;

    size *= 2;
    for( i = 0; i < size; i += 2 ) {
        if( array[i] != INDICATOR ) {
            array[i] = SPFieee( array[i] );
            array[i+1] = SPFieee( array[i+1] );
        }
    }
}


void FLOATtoIEEE( long *array, int size )
{
    int
        i;

    size *= 2;
    for( i = 0; i < size; i += 2 ) {
        if( array[i] != INDICATOR ) {
            array[i] = SPTieee( array[i] );
            array[i+1] = SPTieee( array[i+1] );
        }
    }
}


void Swab( unsigned char *l )
{
    unsigned char
        t;

    t = l[0]; l[0] = l[3]; l[3] = t;
    t = l[1]; l[1] = l[2]; l[2] = t;
}


static void CheckTiff( void )
{
    int
        IsTiff = 0,
        ch;
    long
        Start;

    ch = getchar();
    if( ch == 0xC5 ) {
        ch = getchar();
        if( ch == 0xD0 ) {
            ch = getchar();
            if( ch == 0xD3 ) {
                ch = getchar();
                if( ch == 0xC6 ) {
                    IsTiff = 1;
                }
            }
        }
    }

    if( IsTiff ) {
        /* Get the start and length words */
        if( fread( (char *)&Start, sizeof(long), 1, stdin ) != 1 ) {
            PV_Error( ReadErr );
            TermImport();
        }
        if( fread( (char *)&Length, sizeof(long), 1, stdin ) != 1 ) {
            PV_Error( ReadErr );
            TermImport();
        }

        /* Get it into a normal format (icky 8086 byte order) */
        Swab( (unsigned char *)&Start );
        Swab( (unsigned char *)&Length );

        /* Seek into the file */
        (void)fseek( stdin, Start, 0 );
    }
    else {
        (void)fseek( stdin, 0L, 0 );
        Length = 2147483647;
    }
}


void CheckCancel( void )
{
    if( Debugging )     return;

    InPort = FindPort( "PV_Import" );
    if( !InPort ) {
        if( OutPort ) {
            DeletePort( OutPort );
            exit( 1 );
        }
    }
}


static void DoMsg( long ID, void *Data )
{
    if( Debugging )     return;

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


static void ParseOpt( char *Opt )
{
    if( strnicmp( Opt, "FILE=", 5 ) == 0 ) {
        strcpy( FullName, Opt + 5 );
    }
    else if( strnicmp( Opt, "DEBUG=", 6 ) == 0 ) {
        Debugging = stricmp( Opt + 6, TRUESTR ) == 0;
    }
    else if( strnicmp( Opt, "OPDEBUG=", 8 ) == 0 ) {
        Debugging = -(stricmp( Opt + 8, TRUESTR ) == 0);
    }
    else if( strnicmp( Opt, "ASKUSER=", 8 ) == 0 ) {
        AskUser = stricmp( Opt + 8, TRUESTR ) == 0;
    }
    else if( strnicmp( Opt, "CENTER=", 7 ) == 0 ) {
        DoCenter = stricmp( Opt + 7, TRUESTR ) == 0;
    }
    else if( strnicmp( Opt, "NEWCOLORS=", 10 ) == 0 ) {
        ChangeColors = stricmp( Opt + 10, TRUESTR ) == 0;
    }
    else if( strnicmp( Opt, "NOPATTS=", 8 ) == 0 ) {
        IgnoreClip = stricmp( Opt + 8, TRUESTR ) == 0;
    }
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
    int
        i, e;
    int
        OK;

    TPoints = malloc(((5*2*MAXPATH)/3+10)*sizeof(float));
    if( !TPoints )      exit( 1 );

    if( !InitRequest() ) {
        TermImport();
    }

    InPort = FindPort( "PV_Import" );
    if( InPort ) {
        ImpMsg.ExecMessage.mn_Node.ln_Type = NT_MESSAGE;

        OutPort = CreatePort( "PSImport", 0 );
        if( !OutPort ) {
            ImpMsg.MessageID = IMP_QUIT;
            PutMsg( InPort, (struct Message *)&ImpMsg );
            exit( 1 );
        }

        ImpMsg.ExecMessage.mn_ReplyPort = OutPort;
        DoMsg( IMP_DATA, &Imp );
#ifdef FFP
        IEEEtoFLOAT( (long *)&Imp.PaperMinX, 2 );
#endif
        StrokeAttr.WhichLayer = FillAttr.WhichLayer = Imp.CurrLayer;
    }
    else {
        Debugging = 1;
    }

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
    var = MyGetenv( "PV/PSImportPath" );
    if( var ) {
        strcpy( FullName, var );
    }

    for( i = 1; i < argc; i++ ) {
        ParseOpt( argv[i] );
    }

    if( AskUser ) {
#ifdef PV_2_1_BUG
        if( Imp.ReqScreen || Debugging ) {
#else
        if( !Imp.ReqScreen || Debugging ) {
#endif
            UseWorkBench = 1;
        }
        else {
            UseWorkBench = 0;
            MyIntWin = Imp.ReqWindow;
            MyIntScr = MyIntWin->WScreen;
        }

        if( ChangeColors )      GList[3].Flags |= S_SELECTED;
        else                    GList[3].Flags &= ~S_SELECTED;

        if( DoCenter )          GList[4].Flags |= S_SELECTED;
        else                    GList[4].Flags &= ~S_SELECTED;

        if( IgnoreClip )        GList[5].Flags |= S_SELECTED;
        else                    GList[5].Flags &= ~S_SELECTED;

        OK = GetRequest( GList, 8 );

        if( !OK ) {
            TermImport();
        }

        if( GList[3].Flags & S_SELECTED )       ChangeColors = 1;
        else                                    ChangeColors = 0;

        if( GList[4].Flags & S_SELECTED )       DoCenter = 1;
        else                                    DoCenter = 0;

        if( GList[5].Flags & S_SELECTED )       IgnoreClip = 1;
        else                                    IgnoreClip = 0;
    }

#ifdef FFP
    /* Seems to be a bug in the Lattice C compiler */
    if( DevMat[3] > 0 ) DevMat[3] = -DevMat[3];
#endif

    if( Imp.PaperMinX > Imp.PaperMaxX ) {
        /* Swapped X coords - swap the DevMat */
        SwapX = 1;
        DevMat[0] = -DevMat[0];
        DevMat[4] = Imp.PaperMinX - Imp.PaperMaxX;
    }

    if( Imp.PaperMinY > Imp.PaperMaxY ) {
        /* Swapped Y coords - unswap the DevMat */
        SwapY = 1;
        DevMat[3] = 1.0 / 720.0;
        DevMat[5] = 0;
    }
    else {
        DevMat[5] = Imp.PaperMaxY - Imp.PaperMinY;
    }

    /* Save current settings (TBD: What about AskUser?) */
    sprintf( EnvVar, "PV/PSImportPath=%s", FullName );
    MyPutenv( EnvVar );

    if( !Debugging && !freopen( "nil:", "w", stdout ) ) {
        PV_Error( "Bad stdout" );
        TermImport();
    }
    if( !Debugging && !freopen( "nil:", "w", stderr ) ) {
        PV_Error( "Bad stderr" );
        TermImport();
    }
    if( *FullName && !freopen( FullName, "r", stdin ) ) {
        PV_Error( "Bad open" );
        TermImport();
    }
    else if( !Debugging && !*FullName ) {
        PV_Error( "No filename" );
        TermImport();
    }

    PageWidth = Imp.PaperMaxX - Imp.PaperMinX;
    PageHeight = Imp.PaperMaxY - Imp.PaperMinY;
    if( PageWidth < 0 )         PageWidth = -PageWidth;
    if( PageHeight < 0 )        PageHeight = -PageHeight;

    CheckTiff();

    e = StrFILE( stdin, Length, &InStream );

    if( e < 0 ) {
        PV_Error( ErrNames[-e] );
        TermImport();
    }
}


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

    if( GetFileName( OutDir, OutName, "Import PS:" ) ) {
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

static int ClosestColor( void )
{
    struct IMP_CMYKstruct
        Color;
    int
        res,
        c, m, y, k,
        i;
    long
        min, val,
        dc, dm, dy, dk;

    c = CurrState.CC * 255;
    m = CurrState.CM * 255;
    y = CurrState.CY * 255;
    k = CurrState.CK * 255;

    if( ChangeColors ) {
        Color.CMYK[0] = c;
        Color.CMYK[1] = m;
        Color.CMYK[2] = y;
        Color.CMYK[3] = k;
        DoMsg( IMP_CMYK, &Color );
        return (int)Color.Index;
    }
    else {
        min = 2147483647;
        res = -1;
        for( i = 0; i < Imp.NumColor; i++ ) {
            dc = Imp.ColorMap[4*i  ];
            dm = Imp.ColorMap[4*i+1];
            dy = Imp.ColorMap[4*i+2];
            dk = Imp.ColorMap[4*i+3];

            dc -= c; dm -= m; dy -= y; dk -= k;
            val = dc*dc + dm*dm + dy*dy + dk*dk;
            if( val < min ) {
                min = val;
                res = i;
            }
        }
        return res;
    }
}


static int PathToPV( struct IMP_POLYstruct *Data )
{
    int
        i, n, closed,
        lastind;

    n = closed = lastind = 0;
    for( i = 0; i < CurrState.NumPath; i++ ) {
        switch( CurrState.Indicators[i] ) {
        case P_MOVETO :
            if( i == (CurrState.NumPath - 1) )  break;

            if( n > 0 ) {
                ((long *)TPoints)[2*n] = IMP_IND;
                ((long *)TPoints)[2*n+1] = IMP_MOVETO;
                lastind = n;
                n++;
            }
            /* FALLTHROUGH */
        case P_LINETO :
            TPoints[2*n] = CurrState.Path[2*i];
            TPoints[2*n+1] = CurrState.Path[2*i+1];
            Transform( TPoints+2*n, TPoints+2*n+1, DevMat );
            n++;
            break;

        case P_CURVETO :
            if( n < 3 ) {
                TPoints[2*n  ] = TPoints[2*n-2];
                TPoints[2*n+1] = TPoints[2*n-1];
                ((long *)TPoints)[2*n-2] = IMP_IND;
                ((long *)TPoints)[2*n-1] = IMP_SPLINE;
                lastind = n;
                n++;
            }
            else if( (n - lastind) < 3 ) {
                ((long *)TPoints)[2*lastind+1] |= IMP_SPLINE;
            }
            else {
                ((long *)TPoints)[2*n] = IMP_IND;
                ((long *)TPoints)[2*n+1] = IMP_SPLINE;
                TPoints[2*n+2] = TPoints[2*n-2];
                TPoints[2*n+3] = TPoints[2*n-1];
                lastind = n;
                n += 2;
            }
            TPoints[2*n  ] = CurrState.Path[2*i  ];
            TPoints[2*n+1] = CurrState.Path[2*i+1];
            TPoints[2*n+2] = CurrState.Path[2*i+2];
            TPoints[2*n+3] = CurrState.Path[2*i+3];
            TPoints[2*n+4] = CurrState.Path[2*i+4];
            TPoints[2*n+5] = CurrState.Path[2*i+5];
            Transform( TPoints+2*n  , TPoints+2*n+1, DevMat );
            Transform( TPoints+2*n+2, TPoints+2*n+3, DevMat );
            Transform( TPoints+2*n+4, TPoints+2*n+5, DevMat );
            n += 3;
            i += 2;
            break;

        case P_CLOSEPATH :
            closed = 1;
            break;
        }
    }

    /* Should never happen... */
    if( n > MAXPATH ) {
        PV_Error( "Too many final path elems" );
    }

#ifdef DEBUG_PRINT
    if( Debugging ) {
        (void)printf( closed ? "closed:\n" : "open:\n" );
        for( i = 0; i < n; i++ ) {
            if( ((long *)TPoints)[2*i] == IMP_IND ) {
                (void)printf( " IND %d\n", ((long *)TPoints)[2*i+1] );
            }
            else {
                (void)printf( " %g %g\n", TPoints[2*i], TPoints[2*i+1] );
            }
        }
    }
#endif

    Data->NumPoints = n;
    Data->PolyPoints = TPoints;
    return closed;
}


static void DoLastFill( void )
{
#ifdef DEBUG_PRINT
    if( Debugging ) {
        (void)printf( "Do last fill\n" );
        return;
    }
#endif

    if( FillData.NumPoints < 3 )        return;

    DoMsg( IMP_ATTR, &FillAttr );
#ifdef FFP
    FLOATtoIEEE( (long *)FillData.PolyPoints, FillData.NumPoints );
#endif
    DoMsg( IMP_CPLY, &FillData );
}


void TermImport( void )
{
    if( NeedFill ) {
        DoLastFill();
        NeedFill = 0;
    }

    PV_EndClip();

    DoMsg( IMP_QUIT, (void *)0 );
    if( OutPort ) {
        DeletePort( OutPort );
    }

    TermRequest();
    exit( 0 );
}


void PV_Stroke( void )
{
    float
        Points[2],
        ZX, ZY,
        TX, TY;
    long
        ID;

    FirstClip = 0;

    if( IgnoreClip && CurrState.Clipped )       return;

    if( NeedFill ) {
        if( CurrState.PathMod ) {
            /* Actually do the fill */
            DoLastFill();
            NeedFill = 0;
        }
#ifdef DEBUG_PRINT
        else if( Debugging ) {
            /* Combine the fill with the stroke */
            (void)printf( "Fill+" );
        }
#endif
    }

    if( CurrState.NumPath < 2 ) return;

#ifdef DEBUG_PRINT
    if( Debugging )     (void)printf( "Stroke: " );
#endif

    if( NeedFill || PathToPV( &StrokeData ) )   ID = IMP_CPLY;
    else                                        ID = IMP_OPLY;

    if( Debugging )     return;

    if( NeedFill ) {
        StrokeAttr.FillType = FT_COLOR;
        StrokeAttr.FillValue = FillAttr.FillValue;
        StrokeData = FillData;
        NeedFill = 0;
    }
    else {
        StrokeAttr.FillType = FT_NONE;
    }

    StrokeAttr.EdgeValue = ClosestColor();
    StrokeAttr.JoinType = CurrState.LineJoin + 1;

    /* Transform line weight */
    ZX = ZY = 0;
    TX = TY = CurrState.LineWidth;
    Transform( &ZX, &ZY, CurrState.CTM );
    Transform( &ZX, &ZY, DevMat );
    Transform( &TX, &TY, CurrState.CTM );
    Transform( &TX, &TY, DevMat );
    ZX -= TX;   ZY -= TY;
    if( ZX < 0 )        ZX = -ZX;
    if( ZY < 0 )        ZY = -ZY;
    if( ZX > ZY )       ZY = ZX;
    Points[0] = Points[1] = ZY;
#ifdef FFP
    FLOATtoIEEE( (long *)Points, 1 );
#endif
    StrokeAttr.EdgeThick = Points[0];

    DoMsg( IMP_ATTR, &StrokeAttr );
#ifdef FFP
    FLOATtoIEEE( (long *)StrokeData.PolyPoints, StrokeData.NumPoints );
#endif
    DoMsg( ID, &StrokeData );
}


void PV_Clip( void )
{
    int
        i, OK;
    float
        x1, y1, x2, y2, temp;

    /* Below is very similar to PV_Stroke. */
    if( NeedFill ) {
        /* Actually do the fill - supercedes the clip (???) */
        DoLastFill();
        NeedFill = 0;
        FirstClip = 0;
    }

    if( FirstClip ) {
        /* Check to see whether we're doing the initial rectangular clip... */
        OK = 1;
        if( (CurrState.NumPath == 4) || (CurrState.NumPath == 5) ) {
            for( i = 1; i < 4; i++ ) {
                if( CurrState.Indicators[i] != P_LINETO ) {
                    OK = 0;
                }
            }

            if( CurrState.NumPath == 5 ) {
                if(     (CurrState.Indicators[4] != P_LINETO) &&
                        (CurrState.Indicators[4] != P_CLOSEPATH) )
                {
                    OK = 0;
                }
                else if(        (CurrState.Path[0] != CurrState.Path[8]) ||
                                (CurrState.Path[1] != CurrState.Path[9])        )
                {
                    /* Path not closed */
                    OK = 0;
                }
            }

            if( CurrState.Path[0] == CurrState.Path[2] ) {
                /* First line vertical, second line horizonal */
                if(     (CurrState.Path[3] != CurrState.Path[5]) ||
                        (CurrState.Path[4] != CurrState.Path[6]) ||
                        (CurrState.Path[7] != CurrState.Path[1])        )
                {
                    OK = 0;
                }
            }
            else if( CurrState.Path[1] == CurrState.Path[3] ) {
                /* First line horizontal, second line vertical */
                if(     (CurrState.Path[2] != CurrState.Path[4]) ||
                        (CurrState.Path[5] != CurrState.Path[7]) ||
                        (CurrState.Path[6] != CurrState.Path[8])        )
                {
                    OK = 0;
                }
            }
            else {
                OK = 0;
            }
        }
        else {
            OK = 0;
        }

        if( BB_Found ) {
            x1 = EPS_X1; y1 = EPS_Y1;
            x2 = EPS_X2; y2 = EPS_Y2;
            if( x1 > x2 ) { temp = x1; x1 = x2; x2 = temp; }
            if( y1 > y2 ) { temp = y1; y1 = y2; y2 = temp; }
            for( i = 0; (i < 4) && OK; i++ ) {
                if(     (CurrState.Path[2*i  ] > x1) &&
                        (CurrState.Path[2*i  ] < x2)    )
                {
                    OK = 0;
                }
                if(     (CurrState.Path[2*i+1] > y1) &&
                        (CurrState.Path[2*i+1] < y2)    )
                {
                    OK = 0;
                }
            }
        }

        FirstClip = 0;
        if( OK )        return;
    }


#ifdef DEBUG_PRINT
    if( Debugging )     (void)printf( "Clip: " );
#endif

    (void)PathToPV( &StrokeData );

    if( Debugging )     return;

#ifdef FFP
    FLOATtoIEEE( (long *)StrokeData.PolyPoints, StrokeData.NumPoints );
#endif

    if( !IgnoreClip ) {
        DoMsg( IMP_BMSK, &StrokeData );
    }
    CurrState.Clipped++;
}


void PV_EndClip( void )
{
    if( !IgnoreClip ) {
        if( NeedFill ) {
            DoLastFill();
            NeedFill = 0;
        }
        while( CurrState.Clipped-- ) {
            ClipAttr.WhichLayer = Imp.CurrLayer;
            DoMsg( IMP_ATTR, &ClipAttr );
            DoMsg( IMP_EMSK, (void *)0 );
        }
    }
}


void PV_Fill( void )
{
    FirstClip = 0;

    if( IgnoreClip && CurrState.Clipped )       return;

    if( NeedFill ) {
        /* Do the deferred fill */
        DoLastFill();
        NeedFill = 0;
    }

    if( CurrState.NumPath < 3 ) return;

#ifdef DEBUG_PRINT
    if( Debugging )     (void)printf( "Defer Fill: " );
#endif

    (void)PathToPV( &FillData );

    NeedFill = 1;

    if( Debugging )     return;

    FillAttr.FillValue = ClosestColor();
}


void PV_String( char *Str, int StrLen, char *FontName, float *FontMat )
{
    static struct IMP_ATTRstruct
        ATTR = { FT_COLOR, JT_BEVEL, ET_SOLID };
    struct IMP_STXTstruct
        STXT;
    int
        i;
    char
        *s;
    long
        Font;
    struct FontLookup
        *Curr;
    float
        X0 = 0.0, Y0 = 0.0,
        X1 = 0.5, Y1 = 0.0,
        X2 = 0.0, Y2 = 1.0,
        Width, Height, Angle,
        Mat[6];

    FirstClip = 0;

    if( IgnoreClip && CurrState.Clipped )       return;

    if( NeedFill ) {
        /* Do the deferred fill */
        DoLastFill();
        NeedFill = 0;
    }

    MatMult( Mat, CurrState.CTM, FontMat );
    Transform( &X0, &Y0, Mat );
    Transform( &X0, &Y0, DevMat );
    Transform( &X1, &Y1, Mat );
    Transform( &X1, &Y1, DevMat );
    Transform( &X2, &Y2, Mat );
    Transform( &X2, &Y2, DevMat );

    X1 -= X0;   Y1 -= Y0;
    X2 -= X0;   Y2 -= Y0;
    /* Get parameters */
    Width = sqrt( X1*X1 + Y1*Y1 );
    Height = sqrt( X2*X2 + Y2*Y2 );
    Angle = 180.0 * atan2( Y1, X1 ) / PI;

    X0 = CurrState.X;
    Y0 = CurrState.Y;
    Transform( &X0, &Y0, DevMat );

    if( Debugging ) {
        for( i = 0; i < StrLen; i++ ) {
            putchar( Str[i] );
        }
        printf( ": %g,%g; size: %g,%g; angle: %g\n", X0, Y0, Width, Height, Angle );
    }
    else {
        for( Curr = FontTab; Curr; Curr = Curr->Next ) {
            if( strcmp( Curr->Name, FontName ) == 0 )   break;
        }
        if( Curr ) {
            Font = Curr->ID;
        }
        else {
            DoMsg( IMP_FONS, (void *)FontName );
            Font = (long)ImpMsg.MessageData;
            if( !Font ) return;
            Curr = malloc( sizeof(struct FontLookup) );
            if( !Curr ) return;
            Curr->Name = FontName;
            Curr->ID = Font;
            Curr->Next = FontTab;
            FontTab = Curr;
        }

        s = malloc( StrLen + 1 );
        if( !s )        return;

        strncpy( s, Str, StrLen );
        s[StrLen] = 0;


        STXT.WhichFont = Font;
#ifdef FFP
        *(long *)&STXT.CharW = SPTieee( *(long *)&Width );
        *(long *)&STXT.CharH = SPTieee( *(long *)&Height );
        *(long *)&STXT.BaseX = SPTieee( *(long *)&X0 );
        *(long *)&STXT.BaseY = SPTieee( *(long *)&Y0 );
        *(long *)&STXT.Rotation = SPTieee( *(long *)&Angle );
#else
        STXT.CharW = Width;
        STXT.CharH = Height;
        STXT.BaseX = X0;
        STXT.BaseY = Y0;
        STXT.Rotation = Angle;
#endif
        STXT.NumChars = StrLen + 1;
        STXT.TextChars = s;

        ATTR.EdgeValue = ATTR.FillValue = ClosestColor();
        ATTR.WhichLayer = StrokeAttr.WhichLayer;

        DoMsg( IMP_ATTR, &ATTR );
        DoMsg( IMP_STXT, &STXT );
        free( s );

        /* Get the current point */
#ifdef FFP
        *(long *)&X0 = SPFieee( *(long *)&STXT.BaseX );
        *(long *)&Y0 = SPFieee( *(long *)&STXT.BaseY );
#else
        X0 = STXT.BaseX;
        Y0 = STXT.BaseY;
#endif
        Transform( &X0, &Y0, InvDevMat );
        CurrState.X = X0;
        CurrState.Y = Y0;
    }
}


void PV_Page( void )
{
#if 0
    static int
        PageNum = 1;
    struct IMP_LAYRstruct
        Layer = { 0, "", 3, 0 };

    if( PageNum >= 256 ) {
        PV_Error( "Too many pages" );
        return;
    }

    /* Page 1 goes into Default layer... */
    PageNum++;
    sprintf( Layer.LayerName, "Page#%d", PageNum );
    DoMsg( IMP_LAYR, &Layer );
    StrokeAttr.WhichLayer = FillAttr.WhichLayer = Layer.LayerIndex;
#endif
}


void PV_Error( char *s )
{
    static char
        LineBuff[80];

    static ReqGadget
        GList[] = {
            { 150, 75, 400, 52, 0, "PS Error" },
            {  20, 36,  64, 12, G_BUTTON|M_CANCEL, "Quit" },
            { 316, 36,  64, 12, G_BUTTON|M_OK, "Continue" },
            {   4,  4, 390, 12, G_LABEL, LineBuff },
            {   4, 14, 390, 12, G_LABEL, 0 },
        };

    (void)sprintf( LineBuff, "Line %d", LineNum );
    GList[4].Label = s;
    if( !GetRequest( GList, 5 ) && DoStop ) {
        TermImport();
    }
}


static float GetBBFloat( Stream str )
{
    static char
        Buff[256];
    int
        ch;
    char
        *s;

    /* Skip whitespace */
    do {
        ch = SGET( str );
    } while( (ch == ' ') || (ch == '\t') );

    s = Buff;
    /* Skip the sign */
    if( ch == '-' ) {
        *s++ = '-';
        ch = SGET( str );
    }

    /* Get the number */
    while( isdigit( ch ) ) {
        *s++ = ch;
        ch = SGET( str );
    }
    if( ch == '.' ) {
        *s++ = ch;
        ch = SGET( str );
        while( isdigit( ch ) ) {
            *s++ = ch;
            ch = SGET( str );
        }
    }

    SUNGET( str, ch );
    *s = 0;

    return atof( Buff );
}


int GetBB( Stream str )
{
    int
        ch;
    float
        x1, y1, x2, y2, t;

    ch = SGET(str);
    if( (ch != ':') || BB_Found || !DoCenter )  return ch;

    x1 = GetBBFloat( str );     y1 = GetBBFloat( str );
    x2 = GetBBFloat( str );     y2 = GetBBFloat( str );

    if( x2 < x1 ) { t = x1; x1 = x2; x2 = t; }
    if( y2 < y1 ) { t = y1; y1 = y2; y2 = t; }

    BB_Found = 1;
    EPS_X1 = x1 / 72.0; EPS_Y1 = y1 / 72.0;
    EPS_X2 = x2 / 72.0; EPS_Y2 = y2 / 72.0;

    if(         ((EPS_X2 - EPS_X1) > PageWidth) ||
                ((EPS_Y2 - EPS_Y1) > PageHeight) )
    {
        /* TBD: Warn about page size */
    }

    if( SwapX ) {
        DevMat[4] -= (PageWidth - (EPS_X2 - EPS_X1)) / 2 - EPS_X1;
    }
    else {
        DevMat[4] += (PageWidth - (EPS_X2 - EPS_X1)) / 2 - EPS_X1;
    }
    if( SwapY ) {
        DevMat[5] += (PageHeight - (EPS_Y2 - EPS_Y1)) / 2 - EPS_Y1;
    }
    else {
        DevMat[5] -= (PageHeight - (EPS_Y2 - EPS_Y1)) / 2 - EPS_Y1;
    }

    Inverse( InvDevMat, DevMat );

    return SGET(str);
}

/*** EOF import.c ***/
