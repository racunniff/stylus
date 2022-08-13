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

#ifndef M_PI
#       define  M_PI    3.141592653589
#endif

#include "joins.h"
#include "caps.h"
#include "dashes.h"

/* Number of gadgets in requester */
#define NUM_GAD         27

/* Number of dashes/joins/caps */
#define NUM_DASH        5
#define NUM_JOIN        4
#define NUM_CAP         3

/* Symbolic defines for gadgets: */
#define FILL_LIST       1
#define FILL_SLIDE      2
#define SWATCH          3
#define LINE_LIST       4
#define LINE_SLIDE      5
#define DASH_LIST       6
#define FILL_TYPE       7
#define JOIN_LIST       8
#define CAP_LIST        9
#define WEIGHT_VAL      10
#define WEIGHT_SLIDE    11
#define EDIT_CMD        12
#define ADD_CMD         13
#define COPY_CMD        14
#define EXCH_CMD        15
#define SPRD_CMD        16
#define UNDO_CMD        17

#define FILL_LABEL      20

extern ReqGadget
    ReqList[];
static struct ColorList
    FillCL,
    LineCL,
    GradCL,
    PattCL;
static ObjectHeader
    *Styles,
    SaveStyles;
static void
    DoEdit( int ),
    CL_Line( struct ColorList *, int ),
    CL_ShiftLine( struct ColorList *, int ),
    CL_DoubleLine( struct ColorList *, int ),
    CL_Fill( struct ColorList *, int ),
    CL_ShiftFill( struct ColorList *, int ),
    CL_DoubleFill( struct ColorList *, int ),
    SumGrad( int );
static TRAP_TYPE
    *Trapping;
static char
    **ColorNames;
static unsigned char
    (*Colors)[4],
    (*GradColors)[4];
static int
    CurrCmd,
    NumColors,
    MaxColors,
    NumGrads,
    Modified;
static unsigned short
    *FillPtrs[NUM_PATT];
void
    *ReqWin;
static int
    EditColor( int ),
    EditGradient( int );
static GradFill
    **GradList;


void TruncSpace( char *s )
{
    char
        *t;

    t = strchr( s, ' ' );
    if( t )     *t = 0;
}


int GetStyles( ObjectHeader *Vals )
{
    double
        w;
    int
        i, n, OK;

    Styles = Vals;
    SaveStyles = *Styles;
    CurrCmd = 0;

    ReqList[FILL_TYPE].IVal = Styles->OH_FStyle;

    /* Initialize line weight */
    w = 12.0 * ( ExtUnits( U_PICA, Styles->OH_Weight ) );
    sprintf( (char *)ReqList[WEIGHT_VAL].PVal, G_FORMAT, w );
    TruncSpace( ReqList[WEIGHT_VAL].PVal );

    if( w >= 72.0 ) {
        ReqList[WEIGHT_SLIDE].IVal = 72;
    }
    else {
        ReqList[WEIGHT_SLIDE].IVal = (int)(w + 0.5);
    }

    /* Copy off color map for modification... */
    NumColors = Proj->NumColors;
    MaxColors = Proj->MaxColors;
    Colors = nalloc( MaxColors * 4 );
    (void)memcpy( Colors, Proj->ColorMap, NumColors * 4 );
    ColorNames = nalloc( MaxColors * sizeof(char *) );
    Trapping = nalloc( MaxColors * 4 * sizeof(TRAP_TYPE) );

    for( i = 0; i < NumColors; i++ ) {
        if( Proj->ColorNames[i] ) {
            ColorNames[i] = nalloc( strlen( Proj->ColorNames[i] ) + 1 );
            (void)strcpy( ColorNames[i], Proj->ColorNames[i] );
        }
        else {
            ColorNames[i] = 0;
        }
        Trapping[4*i  ] = Proj->Trapping[4*i  ];
        Trapping[4*i+1] = Proj->Trapping[4*i+1];
        Trapping[4*i+2] = Proj->Trapping[4*i+2];
        Trapping[4*i+3] = Proj->Trapping[4*i+3];
    }
    for( ; i < MaxColors; i++ ) {
        ColorNames[i] = 0;
    }

    /* Initialize pattern list */
    for( i = 0; i < NUM_PATT; i++ ) {
        FillPtrs[i] = Proj->MD.LineBits + LP_SIZE*i;
    }

    /* Copy off gradient list for modificaction... */
    NumGrads = Proj->NumGrads;
    GradColors = nalloc( 4*NumGrads );
    GradList = nalloc( NumGrads * sizeof(GradFill *) );
    for( i = 0; i < NumGrads; i++ ) {
        if( !Proj->Grads[i] ) {
            GradList[i] = 0;
        }
        else {
            n = Proj->Grads[i]->NumColors;
            n = sizeof(GradFill) + (n-1)*sizeof(short);
            GradList[i] = nalloc( n );
            memcpy( GradList[i], Proj->Grads[i], n );
        }
        SumGrad( i );
    }

    /* Initialize color list structures */
    FillCL.Colors = Colors;
    FillCL.ColorNames = ColorNames;
    FillCL.NumColors = Proj->NumColors;
    FillCL.CurrColor = FillCL.TopColor = Styles->OH_FColor;
    FillCL.GList = ReqList;
    FillCL.Start = FILL_LIST;
    FillCL.Selected = CL_Fill;
    FillCL.Shifted = CL_ShiftFill;
    FillCL.Double = CL_DoubleFill;
    FillCL.IsCMYK = 1;

    PattCL.Colors = FillPtrs;
    PattCL.ColorNames = 0;
    PattCL.NumColors = NUM_PATT;
    PattCL.CurrColor = PattCL.TopColor = Styles->OH_FColor;
    PattCL.GList = ReqList;
    PattCL.Start = FILL_LIST;
    PattCL.Selected = CL_Fill;
    PattCL.IsCMYK = 0;

    GradCL.Colors = GradColors;
    GradCL.ColorNames = 0;
    GradCL.NumColors = NumGrads;
    GradCL.CurrColor = GradCL.TopColor = Styles->OH_FColor;
    GradCL.GList = ReqList;
    GradCL.Start = FILL_LIST;
    GradCL.Selected = CL_Fill;
    GradCL.IsCMYK = 1;

    LineCL.Colors = Colors;
    LineCL.ColorNames = ColorNames;
    LineCL.NumColors = Proj->NumColors;
    LineCL.CurrColor = LineCL.TopColor = Styles->OH_EColor;
    LineCL.GList = ReqList;
    LineCL.Start = LINE_LIST;
    LineCL.Selected = CL_Line;
    LineCL.Shifted = CL_ShiftLine;
    LineCL.Double = CL_DoubleLine;
    LineCL.IsCMYK = 1;

    Modified = 0;

    OK = GetRequest( ReqList, NUM_GAD );
    ActivateProj();

    nfree( GradColors );

    if( OK > 0 ) {
        w = atof( (char *)ReqList[WEIGHT_VAL].PVal );
        Styles->OH_Weight = IntUnits( U_PICA, w / 12.0 );
        if( Modified ) {
            /* Free old project gradients */
            for( i = 0; i < Proj->NumGrads; i++ ) {
                if( Proj->Grads[i] )    nfree( Proj->Grads[i] );
            }
            nfree( Proj->Grads );
            Proj->Grads = GradList;
            Proj->NumGrads = NumGrads;

            /* Free old project color names/colors */
            nfree( Proj->ColorMap );
            for( i = 0; i < Proj->NumColors; i++ ) {
                if( Proj->ColorNames[i] )       nfree( Proj->ColorNames[i] );
            }
            nfree( Proj->ColorNames );
            nfree( Proj->Trapping );

            /* Put new values in color map */
            Proj->Trapping = Trapping;
            Proj->ColorMap = Colors;
            Proj->ColorNames = ColorNames;
            Proj->NumColors = NumColors;
            Proj->MaxColors = MaxColors;

            /* Save required dithers... */
            if( DoDither ) {
                for( i = 0; (i < NumColors) && (i < STATIC_RGB); i++ ) {
                    UpdateColor( i );
                }
            }
            FindLineColors( Proj->LineColors, Proj->ColorMap, STATIC_RGB );

            /* Return OK, indicating CMap modifications */
            return -1;
        }
        else {
            /* Free new gradients */
            for( i = 0; i < NumGrads; i++ ) {
                if( GradList[i] )       nfree( GradList[i] );
            }
            nfree( GradList );

            /* Free new color names/colors */
            nfree( Colors );
            for( i = 0; i < NumColors; i++ ) {
                if( ColorNames[i] )     nfree( ColorNames[i] );
            }
            nfree( ColorNames );
            nfree( Trapping );

            /* Return OK, but without CMap modifications */
            return 1;
        }
    }
    else {
        /* Free new gradients */
        for( i = 0; i < NumGrads; i++ ) {
            if( GradList[i] )   nfree( GradList[i] );
        }
        nfree( GradList );

        /* Free new color names/colors */
        nfree( Colors );
        for( i = 0; i < NumColors; i++ ) {
            if( ColorNames[i] ) nfree( ColorNames[i] );
        }
        nfree( ColorNames );
        nfree( Trapping );

        return 0;
    }
}


static void DrawSwatch( void )
{
    int
        x1, y1, x2, y2,
        fv, lv;

    x1 = ReqList[SWATCH].ALeft;
    y1 = ReqList[SWATCH].ATop;
    x2 = x1 + ReqList[SWATCH].AWidth - 1;
    y2 = y1 + ReqList[SWATCH].AHeight - 1;
    fv = Styles->OH_FColor;
    lv = Styles->OH_EColor;
    BevelBox( ReqWin, x1, y1, x2, y2, 1 );

    FullMask( ReqWin );

    ColorFill( ReqWin,  Colors[lv][0], Colors[lv][1],
                        Colors[lv][2], Colors[lv][3] );
    WinRect( ReqWin, x1+2, y1+1, x2-2, y2-1 );

    switch( Styles->OH_FStyle ) {
    case F_NONE :
        Win0( ReqWin );
        break;
    case F_COLOR :
        ColorFill( ReqWin,
                Colors[fv][0], Colors[fv][1],
                Colors[fv][2], Colors[fv][3] );
        break;
    case F_PATTERN :
        PattFill( ReqWin, fv );
        break;
    case F_GRADIENT :
        ColorFill( ReqWin,
                GradColors[fv][0], GradColors[fv][1],
                GradColors[fv][2], GradColors[fv][3] );
        break;
    }
    WinRect( ReqWin, x1 + 8, y1 + 8, x2 - 8, y2 - 8 );

    UIMask( ReqWin );
    WinFG( ReqWin );
}


static void CL_Fill( struct ColorList *CL, int CurrColor )
{
    int
        i, n, m, t, Update,
        n0, n1, Steps, Steps2,
        cc, mm, yy, kk,
        c0, m0, y0, k0,
        c1, m1, y1, k1;
    char
        *st;
    TRAP_TYPE
        tt;

    n = Styles->OH_FColor;
    Update = 0;
    switch( CurrCmd ) {
    case COPY_CMD :
        if( n == CurrColor )    break;
        if( ColorNames[CurrColor] ) {
            nfree( ColorNames[CurrColor] );
        }
        ColorNames[CurrColor] = 0;
        if( ColorNames[n] ) {
            ColorNames[CurrColor] = nalloc( strlen(ColorNames[n]) + 1 );
            (void)strcpy( ColorNames[CurrColor], ColorNames[n] );
        }
        Colors[CurrColor][0] = Colors[n][0];
        Colors[CurrColor][1] = Colors[n][1];
        Colors[CurrColor][2] = Colors[n][2];
        Colors[CurrColor][3] = Colors[n][3];
        Trapping[4*CurrColor  ] = Trapping[4*n  ];
        Trapping[4*CurrColor+1] = Trapping[4*n+1];
        Trapping[4*CurrColor+2] = Trapping[4*n+2];
        Trapping[4*CurrColor+3] = Trapping[4*n+3];
        Modified = Update = 1;
        break;
    case EXCH_CMD :
        if( n == CurrColor )    break;

        st = ColorNames[CurrColor];
        ColorNames[CurrColor] = ColorNames[n];
        ColorNames[n] = st;

        for( i = 0; i < 4; i++ ) {
            t = Colors[CurrColor][i];
            Colors[CurrColor][i] = Colors[n][i];
            Colors[n][i] = t;
            tt = Trapping[4*n+i];
            Trapping[4*n+i] = Trapping[4*CurrColor+i];
            Trapping[4*CurrColor+i] = tt;
        }
        Modified = Update = 1;
        break;
    case SPRD_CMD :
        if( n == CurrColor )    break;
        n0 = n; n1 = CurrColor;
        if( n0 > n1 )   { t = n0; n0 = n1; n1 = t; }
        if( n0 == (n1-1) )      break;
        Steps = n1 - n0; Steps2 = Steps / 2;
        c0 = Colors[n0][0]; c1 = Colors[n1][0];
        m0 = Colors[n0][1]; m1 = Colors[n1][1];
        y0 = Colors[n0][2]; y1 = Colors[n1][2];
        k0 = Colors[n0][3]; k1 = Colors[n1][3];

        for( i = n0 + 1, n = 1, m = Steps-1; i < n1; i++, n++, m-- ) {
            if( ColorNames[i] ) nfree( ColorNames[i] );
            ColorNames[i] = 0;
            cc = (m*c0 + n*c1 + Steps2) / Steps;
            mm = (m*m0 + n*m1 + Steps2) / Steps;
            yy = (m*y0 + n*y1 + Steps2) / Steps;
            kk = (m*k0 + n*k1 + Steps2) / Steps;
            Colors[i][0] = cc;
            Colors[i][1] = mm;
            Colors[i][2] = yy;
            Colors[i][3] = kk;
            Trapping[4*i  ] = 0;
            Trapping[4*i+1] = 0;
            Trapping[4*i+2] = 0;
            Trapping[4*i+3] = 0;
        }
        Update = Modified = 1;
        break;
    }

    if( Update ) {
        InitColorList( &FillCL );
        DrawColorList( &FillCL );
        ModifyGad( ReqList, FILL_SLIDE );

        InitColorList( &LineCL );
        DrawColorList( &LineCL );
        ModifyGad( ReqList, LINE_SLIDE );

        DrawSwatch();
    }

    if( CurrCmd ) {
        ReqList[FILL_LABEL].Label = "Fill:";
        ModifyGad( ReqList, FILL_LABEL );
    }

    CurrCmd = 0;
    Styles->OH_FColor = CurrColor;
    DrawSwatch();
}


static void CL_Line( struct ColorList *CL, int CurrColor )
{
    if( CurrCmd )       return;
    Styles->OH_EColor = CurrColor;
    DrawSwatch();
}


static void CL_DoubleFill( struct ColorList *CL, int CurrColor )
{
    if( CurrCmd )       return;
    QuitRequest( ReqList, 1 );
}


static void CL_DoubleLine( struct ColorList *CL, int CurrColor )
{
    if( CurrCmd )       return;
    QuitRequest( ReqList, 1 );
}


static void CL_ShiftFill( struct ColorList *CL, int CurrColor )
{
    if( CurrCmd )       return;
    Styles->OH_FColor = CurrColor;
    DrawSwatch();
    DoEdit( 0 );
}


static void CL_ShiftLine( struct ColorList *CL, int CurrColor )
{
    if( CurrCmd )       return;

    Styles->OH_EColor = CurrColor;
    DrawSwatch();
    DoEdit( 1 );
}


static void HighBox( int Gad, int Count, int Which, int State )
{
    int
        x1, y1, x2, y2,
        w, h;

    x1 = ReqList[Gad].ALeft;
    y1 = ReqList[Gad].ATop;
    w = ReqList[Gad].AWidth;
    h = ReqList[Gad].AHeight / Count;
    y1 += Which * h;
    x2 = x1 + w - 1;    y2 = y1 + h - 1;

    WinInvertRect( ReqWin, x1+2, y1+1, x2-2, y2-1 );
    BevelBox( ReqWin, x1, y1, x2, y2, State );
}


static void DrawFills( void )
{
    int
        x1, y1, x2, y2;

    switch( Styles->OH_FStyle ) {
    case F_NONE :
        x1 = ReqList[FILL_LIST].ALeft;
        y1 = ReqList[FILL_LIST].ATop;
        x2 = x1 + ReqList[FILL_LIST].AWidth - 1;
        y2 = y1 + ReqList[FILL_LIST].AHeight - 1;
        Win0( ReqWin );
        FullMask( ReqWin );
        WinRect( ReqWin, x1, y1, x2, y2 );
        UIMask( ReqWin );
        BevelBox( ReqWin, x1, y1, x2, y2, 1 );
        WinFG( ReqWin );
        WinLine( ReqWin, x1+2, y1+1, x2-2, y2-1 );
        WinLine( ReqWin, x2-2, y1+1, x1+2, y2-1 );
        ReqList[EDIT_CMD].Flags |= S_DISABLED;
        ReqList[ADD_CMD].Flags |= S_DISABLED;
        ReqList[COPY_CMD].Flags |= S_DISABLED;
        ReqList[EXCH_CMD].Flags |= S_DISABLED;
        ReqList[SPRD_CMD].Flags |= S_DISABLED;
        ReqList[FILL_SLIDE].Flags |= S_DISABLED;
        break;
    case F_COLOR :
        InitColorList( &FillCL );
        DrawColorList( &FillCL );
        ReqList[EDIT_CMD].Flags &= ~S_DISABLED;
        ReqList[ADD_CMD].Flags &= ~S_DISABLED;
        ReqList[COPY_CMD].Flags &= ~S_DISABLED;
        ReqList[EXCH_CMD].Flags &= ~S_DISABLED;
        ReqList[SPRD_CMD].Flags &= ~S_DISABLED;
        ReqList[FILL_SLIDE].Flags &= ~S_DISABLED;
        break;
    case F_PATTERN :
        InitColorList( &PattCL );
        DrawColorList( &PattCL );
        ReqList[EDIT_CMD].Flags |= S_DISABLED;
        ReqList[ADD_CMD].Flags |= S_DISABLED;
        ReqList[COPY_CMD].Flags |= S_DISABLED;
        ReqList[EXCH_CMD].Flags |= S_DISABLED;
        ReqList[SPRD_CMD].Flags |= S_DISABLED;
        ReqList[FILL_SLIDE].Flags &= ~S_DISABLED;
        break;
    case F_GRADIENT :
        InitColorList( &GradCL );
        DrawColorList( &GradCL );
        ReqList[EDIT_CMD].Flags &= ~S_DISABLED;
        ReqList[ADD_CMD].Flags &= ~S_DISABLED;
        ReqList[COPY_CMD].Flags |= S_DISABLED;
        ReqList[EXCH_CMD].Flags |= S_DISABLED;
        ReqList[SPRD_CMD].Flags |= S_DISABLED;
        ReqList[FILL_SLIDE].Flags &= ~S_DISABLED;
        break;
    }

    ModifyGad( ReqList, EDIT_CMD );
    ModifyGad( ReqList, ADD_CMD );
    ModifyGad( ReqList, COPY_CMD );
    ModifyGad( ReqList, EXCH_CMD );
    ModifyGad( ReqList, SPRD_CMD );
    ModifyGad( ReqList, FILL_SLIDE );
}


static void DrawScreen( int Event, ReqGadget *ReqList, int which,
                                int x, int y )
{
    int
        i, w, h;

    ReqWin = GetGadWin( ReqList );

    DrawFills();

    InitColorList( &LineCL );
    ModifyGad( ReqList, LINE_SLIDE );
    DrawColorList( &LineCL );

    x = ReqList[JOIN_LIST].ALeft;
    y = ReqList[JOIN_LIST].ATop;
    w = ReqList[JOIN_LIST].AWidth;
    h = ReqList[JOIN_LIST].AHeight / NUM_JOIN;
    WinBitmap( ReqWin, x, y, JoinBM_bits, JoinBM_W, JoinBM_H, 0, 1 );
    for( i = 0; i < NUM_JOIN; i++ ) {
        BevelBox( ReqWin, x, y, x+w-1, y+h-1, 0 );
        y += h;
    }

    x = ReqList[CAP_LIST].ALeft;
    y = ReqList[CAP_LIST].ATop;
    w = ReqList[CAP_LIST].AWidth;
    h = ReqList[CAP_LIST].AHeight / NUM_CAP;
    WinBitmap( ReqWin, x, y, CapBM_bits, CapBM_W, CapBM_H, 0, 1 );
    for( i = 0; i < NUM_CAP; i++ ) {
        BevelBox( ReqWin, x, y, x+w-1, y+h-1, 0 );
        y += h;
    }

    x = ReqList[DASH_LIST].ALeft;
    y = ReqList[DASH_LIST].ATop;
    w = ReqList[DASH_LIST].AWidth;
    h = ReqList[DASH_LIST].AHeight / NUM_DASH;
    WinBitmap( ReqWin, x, y, DashBM_bits, DashBM_W, DashBM_H, 0, 1 );
    for( i = 0; i < NUM_DASH; i++ ) {
        BevelBox( ReqWin, x, y, x+w-1, y+h-1, 0 );
        y += h;
    }

    HighBox( DASH_LIST, NUM_DASH, Styles->OH_EStyle, 1 );
    HighBox( JOIN_LIST, NUM_JOIN, Styles->OH_EJoin & J_MASK, 1 );
    HighBox( CAP_LIST,  NUM_CAP,  (Styles->OH_EJoin & C_MASK) >> 2, 1 );

    DrawSwatch();
}


static void FillSelect( int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    switch( Styles->OH_FStyle ) {
    case F_NONE :
        break;
    case F_COLOR :
        ColorListCB( &FillCL, Event, which, mx, my );
        break;
    case F_PATTERN :
        ColorListCB( &PattCL, Event, which, mx, my );
        break;
    case F_GRADIENT :
        ColorListCB( &GradCL, Event, which, mx, my );
        break;
    }
}


static void LineSelect( int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    ColorListCB( &LineCL, Event, which, mx, my );
}


static void DashSelect( int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    int
        n, h, p;

    if( CurrCmd )       return;
    h = ReqList[DASH_LIST].AHeight / NUM_DASH;
    n = (my - ReqList[DASH_LIST].ATop) / h;
    p = Styles->OH_EStyle;
    if( (n >= 0) && (n < NUM_DASH) && (n != Styles->OH_EStyle) ) {
        HighBox( DASH_LIST, NUM_DASH, Styles->OH_EStyle, 0 );
        HighBox( DASH_LIST, NUM_DASH, n, 1 );
        Styles->OH_EStyle = n;
    }
    if( (Event & S_DOUBLE) && (p == Styles->OH_EStyle) ) {
        QuitRequest( ReqList, 1 );
    }
}


static void TypeSelect( int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    int
        n, p;

    if( CurrCmd ) {
        ReqList[FILL_TYPE].IVal = F_COLOR;
        ModifyGad( ReqList, FILL_TYPE );
        return;
    }

    n = ReqList[FILL_TYPE].IVal;
    p = Styles->OH_FStyle;

    if( n != p ) {
        Styles->OH_FStyle = n;
        GradCL.CurrColor = FillCL.CurrColor = PattCL.CurrColor = 0;
        Styles->OH_FColor = 0;
        DrawFills();
    }
    DrawSwatch();
    if( (Event & S_DOUBLE) && (p == Styles->OH_FStyle) ) {
        QuitRequest( ReqList, 1 );
    }
}


static void JoinSelect( int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    int
        n, h, p;

    if( CurrCmd )       return;
    h = ReqList[JOIN_LIST].AHeight / NUM_JOIN;
    n = (my - ReqList[JOIN_LIST].ATop) / h;
    p = Styles->OH_EJoin;

    if( (n >= 0) && (n < NUM_JOIN) && (n != (Styles->OH_EJoin & J_MASK)) ) {
        HighBox( JOIN_LIST, NUM_JOIN, (Styles->OH_EJoin & J_MASK), 0 );
        HighBox( JOIN_LIST, NUM_JOIN, n, 1 );
        Styles->OH_EJoin &= ~J_MASK;
        Styles->OH_EJoin |= n;
    }

    if( (Event & S_DOUBLE) && (Styles->OH_EJoin == p) ) {
        QuitRequest( ReqList, 1 );
    }
}


static void CapSelect(  int Event, ReqGadget *ReqList, int which,
                                int mx, int my )
{
    int
        n, h, p;

    if( CurrCmd )       return;
    h = ReqList[CAP_LIST].AHeight / NUM_CAP;
    n = (my - ReqList[CAP_LIST].ATop) / h;
    p = Styles->OH_EJoin;

    if( (n >= 0) && (n < NUM_CAP) && (n!=((Styles->OH_EJoin & C_MASK)>>2)) ) {
        HighBox( CAP_LIST, NUM_CAP, (Styles->OH_EJoin & C_MASK)>>2, 0 );
        HighBox( CAP_LIST, NUM_CAP, n, 1 );
        Styles->OH_EJoin &= ~C_MASK;
        Styles->OH_EJoin |= n << 2;
    }
    if( (Event & S_DOUBLE) && (Styles->OH_EJoin == p) ) {
        QuitRequest( ReqList, 1 );
    }
}


static void DoUndo(     int Event, ReqGadget *ReqList, int which,
                        int x, int y    )
{
    int
        i, n;
    float
        w;

    if( CurrCmd ) {
        return;
    }

    for( i = 0; i < NumColors; i++ ) {
        if( ColorNames[i] )     nfree( ColorNames[i] );
        ColorNames[i] = 0;
    }

    NumColors = Proj->NumColors;
    for( i = 0; i < NumColors; i++ ) {
        Colors[i][0] = Proj->ColorMap[i][0];
        Colors[i][1] = Proj->ColorMap[i][1];
        Colors[i][2] = Proj->ColorMap[i][2];
        Colors[i][3] = Proj->ColorMap[i][3];
        if( Proj->ColorNames[i] ) {
            ColorNames[i] = nalloc( strlen( Proj->ColorNames[i] ) + 1 );
            strcpy( ColorNames[i], Proj->ColorNames[i] );
        }
        Trapping[4*i  ] = Proj->Trapping[4*i  ];
        Trapping[4*i+1] = Proj->Trapping[4*i+1];
        Trapping[4*i+2] = Proj->Trapping[4*i+2];
        Trapping[4*i+3] = Proj->Trapping[4*i+3];
    }

    /* Free new gradients */
    for( i = 0; i < NumGrads; i++ ) {
        if( GradList[i] )       nfree( GradList[i] );
        GradList[i] = 0;
    }

    /* Copy off gradient list (again...) */
    NumGrads = Proj->NumGrads;
    for( i = 0; i < NumGrads; i++ ) {
        if( !Proj->Grads[i] ) {
            GradList[i] = 0;
        }
        else {
            n = Proj->Grads[i]->NumColors;
            n = sizeof(GradFill) + (n-1)*sizeof(short);
            GradList[i] = nalloc( n );
            memcpy( GradList[i], Proj->Grads[i], n );
        }
        SumGrad( i );
    }

    /* Restore original styles */
    *Styles = SaveStyles;
    ReqList[FILL_TYPE].IVal = Styles->OH_FStyle;
    ModifyGad( ReqList, FILL_TYPE );

    /* Initialize line weight */
    w = 12.0 * ( ExtUnits( U_PICA, Styles->OH_Weight ) );
    sprintf( (char *)ReqList[WEIGHT_VAL].PVal, G_FORMAT, w );
    TruncSpace( ReqList[WEIGHT_VAL].PVal );
    ModifyGad( ReqList, WEIGHT_VAL );

    if( w >= 72.0 ) {
        ReqList[WEIGHT_SLIDE].IVal = 72;
    }
    else {
        ReqList[WEIGHT_SLIDE].IVal = (int)(w + 0.5);
    }
    ModifyGad( ReqList, WEIGHT_SLIDE );

    /* At this point, we've not changed anything... */
    Modified = 0;

    /* Redraw the screen */
    FillCL.NumColors = LineCL.NumColors = NumColors;
    GradCL.NumColors = NumGrads;

    DrawScreen( C_REDRAW, ReqList, 0, 0, 0 );
}


static void MoveWeight( int Event, ReqGadget *ReqList, int which,
                        int x, int y    )
{
    unsigned short
        u;
    float
        t;

    u = ReqList[WEIGHT_SLIDE].IVal;
    t = (float)u;
    sprintf( ReqList[WEIGHT_VAL].PVal, G_FORMAT, t );
    TruncSpace( ReqList[WEIGHT_VAL].PVal );

    ModifyGad( ReqList, WEIGHT_VAL );
}


static void ChangeWeight(       int Event, ReqGadget *ReqList, int which,
                                int x, int y    )
{
    float
        t;
    double
        atof();

    t = atof( ReqList[WEIGHT_VAL].PVal );
    if( t >= 72.0 )
        ReqList[WEIGHT_SLIDE].IVal = 72;
    else
        ReqList[WEIGHT_SLIDE].IVal = (int)(t + 0.5);
    ModifyGad( ReqList, WEIGHT_SLIDE );
}

static void SumGrad( int i )
{
    int
        TC, TM, TY, TK,
        n, j;

    if( !GradList[i] ) {
        GradColors[i][0] = GradColors[i][1] =
        GradColors[i][2] = GradColors[i][3] = 0;
        return;
    }

    TC = TM = TY = TK = 0;
    for( j = 0; j < GradList[i]->NumColors; j++ ) {
        n = GradList[i]->GradColors[j];
        TC += Colors[n][0];
        TM += Colors[n][1];
        TY += Colors[n][2];
        TK += Colors[n][3];
    }
    n = GradList[i]->NumColors;
    GradColors[i][0] = TC / n;
    GradColors[i][1] = TM / n;
    GradColors[i][2] = TY / n;
    GradColors[i][3] = TK / n;
}


static void DoEdit( int IsLine )
{
    if( IsLine ) {
        if( EditColor( Styles->OH_EColor ) ) {
            Modified = 1;
            DrawColorList( &FillCL );
            DrawColorList( &LineCL );
            DrawSwatch();
        }
    }
    else {
        switch( Styles->OH_FStyle ) {
        case F_COLOR :
            if( EditColor( Styles->OH_FColor ) ) {
                Modified = 1;
                DrawColorList( &FillCL );
                DrawColorList( &LineCL );
                DrawSwatch();
            }
        break;
        case F_GRADIENT :
            if( EditGradient( Styles->OH_FColor ) ) {
                Modified = 1;
                SumGrad( Styles->OH_FColor );
                DrawColorList( &GradCL );
                DrawColorList( &LineCL );
                DrawSwatch();
            }
            break;
        }
    }
}


static void DoButton(   int Event, ReqGadget *ReqList, int which,
                                int x, int y    )
{
    int
        n;

    /* Ignore a button command if we're waiting for another color... */
    if( CurrCmd )       return;

    switch( which ) {
    case EDIT_CMD :
        DoEdit( 0 );
        break;
    case ADD_CMD :
        if( Styles->OH_FStyle == F_COLOR ) {
            if( NumColors >= MaxColors ) {
                MaxColors = 3*MaxColors / 2;
                ColorNames = nrealloc( ColorNames, MaxColors*sizeof(char *) );
                Colors = nrealloc( Colors, MaxColors * 4 );
                for( n = NumColors; n < MaxColors; n++ ) {
                    ColorNames[n] = 0;
                }
                Trapping = nrealloc( Trapping, MaxColors*4*sizeof(TRAP_TYPE) );
            }
            if( EditColor( NumColors ) ) {
                Modified = 1;
                Styles->OH_FColor = NumColors;
                FillCL.NumColors = NumColors + 1;
                FillCL.CurrColor = FillCL.TopColor = NumColors;
                FillCL.Colors = Colors;
                FillCL.ColorNames = ColorNames;
                InitColorList( &FillCL );
                DrawColorList( &FillCL );
                ModifyGad( ReqList, FILL_SLIDE );

                LineCL.NumColors = NumColors + 1;
                LineCL.Colors = Colors;
                LineCL.ColorNames = ColorNames;
                InitColorList( &LineCL );
                DrawColorList( &LineCL );
                ModifyGad( ReqList, LINE_SLIDE );

                NumColors++;
                DrawSwatch();
            }
        }
        else {
            GradList = nrealloc( GradList, (NumGrads+1)*sizeof(GradFill *) );
            GradColors = nrealloc( GradColors, (NumGrads+1)*4 );
            n = sizeof(GradFill) + sizeof(short);
            GradList[NumGrads] = nalloc( n );
            GradList[NumGrads]->GradParms[0] = 0.5;
            GradList[NumGrads]->GradParms[1] = 0.5;
            GradList[NumGrads]->GradParms[2] = 0.0;
            GradList[NumGrads]->GradType = 0;
            GradList[NumGrads]->GradInterp = 0;
            GradList[NumGrads]->NumColors = 2;
            GradList[NumGrads]->Pad0 = 0;
            GradList[NumGrads]->GradColors[0] = 0;
            GradList[NumGrads]->GradColors[1] = 1;
            if( EditGradient( NumGrads ) ) {
                Modified = 1;
                Styles->OH_FColor = NumGrads;
                SumGrad( NumGrads );
                GradCL.NumColors = NumGrads + 1;
                GradCL.CurrColor = GradCL.TopColor = NumGrads;
                GradCL.Colors = GradColors;
                InitColorList( &GradCL );
                DrawColorList( &GradCL );
                DrawColorList( &LineCL );
                ModifyGad( ReqList, FILL_SLIDE );
                NumGrads++;
                DrawSwatch();
            }
            else {
                nfree( GradList[NumGrads] );
                GradList[NumGrads] = 0;
            }
        }
        break;

    case COPY_CMD :
        if( Styles->OH_FStyle != F_COLOR )      break;
        CurrCmd = COPY_CMD;
        ReqList[FILL_LABEL].Label = "Copy to:";
        ModifyGad( ReqList, FILL_LABEL );
        break;

    case SPRD_CMD :
        if( Styles->OH_FStyle != F_COLOR )      break;
        CurrCmd = SPRD_CMD;
        ReqList[FILL_LABEL].Label = "Spread to:";
        ModifyGad( ReqList, FILL_LABEL );
        break;

    case EXCH_CMD :
        if( Styles->OH_FStyle != F_COLOR )      break;
        CurrCmd = EXCH_CMD;
        ReqList[FILL_LABEL].Label = "Exch with:";
        ModifyGad( ReqList, FILL_LABEL );
        break;
    }
}


#define WRKFLG  (G_WORK | C_SELECT | C_MOVE | C_RELEASE | S_DOUBLE)
#define SCRFLG  (G_VSCROLL | C_SELECT | C_MOVE | C_RELEASE)
#define EVENTS  (C_SELECT | C_MOVE | C_RELEASE)

static char
    *FillTypes[] = { "None", "Solid", "Pattern", "Gradient", 0 };
ReqGadget
    ReqList[NUM_GAD] = {
        { 110,   0, 421, 185, C_REDRAW,"Fill+Line Styles",DrawScreen,EM_ATTR },
/*1*/   {   6,  14,  96,  72, WRKFLG, 0, FillSelect },
/*2*/   { 105,  14,  16,  72, SCRFLG, 0, FillSelect },
/*3*/   { 129,  27,  53,  43, G_WORK },
/*4*/   { 190,  14,  96,  72, WRKFLG, 0, LineSelect },
/*5*/   { 289,  14,  16,  72, SCRFLG, 0, LineSelect },
/*6*/   { 331,  14,  64,  72, WRKFLG, 0, DashSelect },
/*7*/   {  30,  90,  96,  40, G_RADIO|C_RELEASE,0,TypeSelect,0,0,FillTypes },
/*8*/   { 190, 104,  54,  72, WRKFLG, 0, JoinSelect },
/*9*/   { 252, 104,  54,  54, WRKFLG, 0, CapSelect },
/*10*/  { 331, 104,  76,  12,G_STRING|C_RELEASE,0,ChangeWeight,0,8,"0.0     "},
/*11*/  { 332, 121,  72,  12, G_HSLIDE|C_RELEASE,0,MoveWeight,0,2,(void *)74 },
/*12*/  {   6, 137,  72,  12, G_BUTTON|C_RELEASE, "Edit", DoButton },
/*13*/  {  86, 137,  72,  12, G_BUTTON|C_RELEASE, "Add", DoButton },
/*14*/  {   6, 153,  72,  12, G_BUTTON|C_RELEASE, "Copy", DoButton },
/*15*/  {   6, 169,  72,  12, G_BUTTON|C_RELEASE, "Exch", DoButton },
/*16*/  {  86, 169,  72,  12, G_BUTTON|C_RELEASE, "Spread", DoButton },
/*17*/  {  86, 153,  72,  12, G_BUTTON|C_RELEASE, "Revert", DoUndo },
/*18*/  { 252, 169,  72,  12, G_BUTTON|M_OK, "OK" },
/*19*/  { 332, 169,  72,  12, G_BUTTON|M_CANCEL, "Cancel" },

        {   6,   2,  96,  10, G_LABEL, "Fill:" },
        { 190,   2,  96,  10, G_LABEL, "Line:" },
        { 331,   2,  96,  10, G_LABEL, "Dashes:" },
        { 190,  92,  96,  10, G_LABEL, "Joins:" },
        { 252,  92,  96,  10, G_LABEL, "Caps:" },
        { 332,  92,  96,  10, G_LABEL, "Weight:" },
    };

        /***************************************************************\
        *                                                               *
        *       Color wheel routines                                    *
        *                                                               *
        \***************************************************************/

#include "colorwheel.h"
#include "monowheel.h"

extern ReqGadget
    ReqColor[];
static char
    NameBuff[80],
    CMYKBuff[4][10],
    *RGBVals[] = { "CMYK", "RGB", 0 };
static void
    *ColWin;
static int
    CurrH, CurrS, CurrL,
    NoSave,
    WhichColor,
    RGBMode = 0;
int
    CursorState = 0;
static TRAP_TYPE
    CurrTrap[4];
static unsigned char
    CurrCMYK[4],
    WheelColors[10*3] = {
        0xAA, 0xAA, 0xAA,       0x00, 0x00, 0x00,
        0xFF, 0xFF, 0xFF,       0x66, 0x88, 0xBB,
        0xFF, 0x00, 0x00,       0xFF, 0xFF, 0x00,
        0x00, 0xFF, 0x00,       0x00, 0xFF, 0xFF,
        0x00, 0x00, 0xFF,       0xFF, 0x00, 0xFF,
    },
    ColorSave[10*3];

#define EC_SIZE         22
#define EC_WHEEL        1
#define EC_LUM          2
#define EC_NAME         3
#define EC_SWATCH       4
#define EC_TYPE         5
#define EC_CSLIDE       6
#define EC_MSLIDE       7
#define EC_YSLIDE       8
#define EC_KSLIDE       9
#define EC_CSTR         10
#define EC_MSTR         11
#define EC_YSTR         12
#define EC_KSTR         13

static int EditColor( int Which )
{
    int
        OK;

    WhichColor = Which;

    CurrCMYK[0] = Colors[WhichColor][0];
    CurrCMYK[1] = Colors[WhichColor][1];
    CurrCMYK[2] = Colors[WhichColor][2];
    CurrCMYK[3] = Colors[WhichColor][3];

    CurrTrap[0] = Trapping[4*WhichColor  ];
    CurrTrap[1] = Trapping[4*WhichColor+1];
    CurrTrap[2] = Trapping[4*WhichColor+2];
    CurrTrap[3] = Trapping[4*WhichColor+3];

    if( ColorNames[WhichColor] ) {
        (void)strcpy( NameBuff, ColorNames[WhichColor] );
    }
    else {
        *NameBuff = 0;
    }

    NoSave = UseWorkBench || (Depth < 2);

    if( !NoSave ) {
        if( Depth > 3 ) {
            SaveColors( ColorSave, 0, 10 );
            StoreColors( WheelColors, 0, 10 );
        }
        else {
            SaveColors( ColorSave, 3, 1 );
        }
    }

    OK = GetRequest( ReqColor, EC_SIZE );

    if( !NoSave ) {
        if( Depth > 3 ) {
            StoreColors( ColorSave, 0, 10 );
        }
        else {
            StoreColors( ColorSave, 3, 1 );
        }
    }

    if( OK ) {
        Colors[Which][0] = CurrCMYK[0];
        Colors[Which][1] = CurrCMYK[1];
        Colors[Which][2] = CurrCMYK[2];
        Colors[Which][3] = CurrCMYK[3];
        Trapping[4*Which  ] = CurrTrap[0];
        Trapping[4*Which+1] = CurrTrap[1];
        Trapping[4*Which+2] = CurrTrap[2];
        Trapping[4*Which+3] = CurrTrap[3];
        if( *NameBuff ) {
            if( ColorNames[Which] ) {
                nfree( ColorNames[Which] );
            }
            ColorNames[Which] = nalloc( strlen( NameBuff ) + 1 );
            (void)strcpy( ColorNames[Which], NameBuff );
        }
        else {
            if( ColorNames[Which] ) {
                nfree( ColorNames[Which] );
                ColorNames[Which] = 0;
            }
        }
        return 1;
    }
    else {
        return 0;
    }
}


static void DrawHS( int State )
{
    float
        a, r;
    int
        x, y,
        x1, y1, x2, y2;

    a = M_PI * (90 - CurrH) / 180.0;
    r = 40.0 * CurrS / 255.0;
    x = ReqColor[EC_WHEEL].ALeft + ReqColor[EC_WHEEL].AWidth / 2;
    y = ReqColor[EC_WHEEL].ATop + ReqColor[EC_WHEEL].AHeight / 2;
    x += cos( a ) * r + 0.5;
    y -= sin( a ) * r + 0.5;
    x1 = x - 3; y1 = y - 3;
    x2 = x + 3; y2 = y + 3;

    FullMask( ColWin );

    if( CursorState ) {
        RestoreRect( ColWin, x1, y1, x2, y2 );
    }

    CursorState = State;

    if( CursorState ) {
        SaveRect( ColWin, x1, y1, x2, y2 );
        WinFG( ColWin );
        WinRect( ColWin, x1, y1, x2, y2 );
        WinBG( ColWin );
        WinRect( ColWin, x1+1, y1+1, x2-1, y2-1 );
    }

    UIMask( ColWin );
}


void DrawCurr( void )
{
    int
        x1, y1, x2, y2,
        r, g, b;
    unsigned char
        rgb[3];

    x1 = ReqColor[EC_SWATCH].ALeft;
    y1 = ReqColor[EC_SWATCH].ATop;
    x2 = x1 + ReqColor[EC_SWATCH].AWidth - 1;
    y2 = y1 + ReqColor[EC_SWATCH].AHeight - 1;
    BevelBox( ColWin, x1, y1, x2, y2, 1 );

    if( NoSave ) {
        FullMask( ColWin );

        ColorFill( ColWin,      CurrCMYK[0], CurrCMYK[1],
                                CurrCMYK[2], CurrCMYK[3] );
        WinRect( ColWin, x1+2, y1+1, x2-2, y2-1 );
        UIMask( ColWin );
    }
    else {
        WinN( ColWin, 3 );
        WinRect( ColWin, x1+2, y1+1, x2-2, y2-1 );
        CMYKtoRGB( CurrCMYK[0], CurrCMYK[1], CurrCMYK[2], CurrCMYK[3],
                        &r, &g, &b );
        rgb[0] = r; rgb[1] = g; rgb[2] = b;
        StoreColors( rgb, 3, 1 );
    }
    WinFG( ColWin );

    CMYKtoRGB( CurrCMYK[0], CurrCMYK[1], CurrCMYK[2], CurrCMYK[3],
                        &r, &g, &b );
    DrawHS( 0 );
    RGBtoHSL( r, g, b, &CurrH, &CurrS, &CurrL );
    DrawHS( 1 );
    ReqColor[EC_LUM].IVal = 255 - CurrL;
    ModifyGad( ReqColor, EC_LUM );
}


static void CMYKfromHSL( int UpdateAll )
{
    int
        x1, y1, x2, y2,
        CurrR, CurrG, CurrB,
        CurrC, CurrM, CurrY, CurrK;
    unsigned char
        rgb[3];

    HSLtoRGB( CurrH, CurrS, CurrL, &CurrR, &CurrG, &CurrB );
    RGBtoCMYK( CurrR, CurrG, CurrB, &CurrC, &CurrM, &CurrY, &CurrK );
    CurrCMYK[0] = CurrC;
    CurrCMYK[1] = CurrM;
    CurrCMYK[2] = CurrY;
    CurrCMYK[3] = CurrK;

    x1 = ReqColor[EC_SWATCH].ALeft;
    y1 = ReqColor[EC_SWATCH].ATop;
    x2 = x1 + ReqColor[EC_SWATCH].AWidth - 1;
    y2 = y1 + ReqColor[EC_SWATCH].AHeight - 1;

    if( NoSave ) {
        FullMask( ColWin );

        ColorFill( ColWin,      CurrCMYK[0], CurrCMYK[1],
                                CurrCMYK[2], CurrCMYK[3] );
        WinRect( ColWin, x1+2, y1+1, x2-2, y2-1 );
        UIMask( ColWin );
    }
    else {
        WinN( ColWin, 3 );
        WinRect( ColWin, x1+2, y1+1, x2-2, y2-1 );
        rgb[0] = CurrR; rgb[1] = CurrG; rgb[2] = CurrB;
        StoreColors( rgb, 3, 1 );
    }

    if( RGBMode ) {
        ReqColor[EC_CSLIDE].IVal = CurrR;
        ReqColor[EC_MSLIDE].IVal = CurrG;
        ReqColor[EC_YSLIDE].IVal = CurrB;
        ModifyGad( ReqColor, EC_CSLIDE );
        ModifyGad( ReqColor, EC_MSLIDE );
        ModifyGad( ReqColor, EC_YSLIDE );
        if( UpdateAll ) {
            sprintf( CMYKBuff[0], "%-5.1f", 100.0 * CurrR / 255.0 );
            sprintf( CMYKBuff[1], "%-5.1f", 100.0 * CurrG / 255.0 );
            sprintf( CMYKBuff[2], "%-5.1f", 100.0 * CurrB / 255.0 );
            TruncSpace( CMYKBuff[0] );
            TruncSpace( CMYKBuff[1] );
            TruncSpace( CMYKBuff[2] );
            ModifyGad( ReqColor, EC_CSTR );
            ModifyGad( ReqColor, EC_MSTR );
            ModifyGad( ReqColor, EC_YSTR );
        }
    }
    else {
        ReqColor[EC_CSLIDE].IVal = CurrC;
        ReqColor[EC_MSLIDE].IVal = CurrM;
        ReqColor[EC_YSLIDE].IVal = CurrY;
        ReqColor[EC_KSLIDE].IVal = CurrK;
        ModifyGad( ReqColor, EC_CSLIDE );
        ModifyGad( ReqColor, EC_MSLIDE );
        ModifyGad( ReqColor, EC_YSLIDE );
        ModifyGad( ReqColor, EC_KSLIDE );
        if( UpdateAll ) {
            sprintf( CMYKBuff[0], "%-5.1f", 100.0 * CurrC / 255.0 );
            sprintf( CMYKBuff[1], "%-5.1f", 100.0 * CurrM / 255.0 );
            sprintf( CMYKBuff[2], "%-5.1f", 100.0 * CurrY / 255.0 );
            sprintf( CMYKBuff[3], "%-5.1f", 100.0 * CurrK / 255.0 );
            TruncSpace( CMYKBuff[0] );
            TruncSpace( CMYKBuff[1] );
            TruncSpace( CMYKBuff[2] );
            TruncSpace( CMYKBuff[3] );
            ModifyGad( ReqColor, EC_CSTR );
            ModifyGad( ReqColor, EC_MSTR );
            ModifyGad( ReqColor, EC_YSTR );
            ModifyGad( ReqColor, EC_KSTR );
        }
    }
}


static void HS_CB( int Event, ReqGadget *GList, int Which, int x, int y )
{
    /* Get x,y into appropriate ranges */
    x -= GList[EC_WHEEL].ALeft;
    y -= GList[EC_WHEEL].ATop;
    x = x - GList[EC_WHEEL].AWidth / 2;
    y = GList[EC_WHEEL].AHeight / 2 - y;

    DrawHS( 0 );
    if( x || y ) {
        CurrH = 90.0 - 180.0 * atan2( (float)y, (float)x ) / M_PI + 0.5;
        while( CurrH < 0 )      CurrH += 360;
        while( CurrH >= 360 )   CurrH -= 360;
        CurrS = 255.0 * sqrtf( (float)(x*x + y*y) ) / 40.0 + 0.5;
        if( CurrS > 255 )       CurrS = 255;
    }
    else {
        CurrH = CurrS = 0;
    }
    DrawHS( 1 );
    CMYKfromHSL( (Event & F_CALLBACK) == C_RELEASE );
}

static void L_CB( int Event, ReqGadget *GList, int Which, int x, int y )
{
    CurrL = 255 - GList[EC_LUM].IVal;
    CMYKfromHSL( (Event & F_CALLBACK) == C_RELEASE );
}


static void ColorToReq( void )
{
    int
        R, G, B;
    float
        C, M, Y, K;

    if( RGBMode ) {
        CMYKtoRGB( CurrCMYK[0], CurrCMYK[1], CurrCMYK[2], CurrCMYK[3],
                        &R, &G, &B );
        C = ReqColor[EC_CSLIDE].IVal = R;
        M = ReqColor[EC_MSLIDE].IVal = G;
        Y = ReqColor[EC_YSLIDE].IVal = B;
        sprintf( CMYKBuff[0], "%-5.1f", 100.0 * C / 255.0 );
        sprintf( CMYKBuff[1], "%-5.1f", 100.0 * M / 255.0 );
        sprintf( CMYKBuff[2], "%-5.1f", 100.0 * Y / 255.0 );
        TruncSpace( CMYKBuff[0] );
        TruncSpace( CMYKBuff[1] );
        TruncSpace( CMYKBuff[2] );
        ReqColor[EC_KSLIDE].Flags |= S_DISABLED;
        ReqColor[EC_KSTR].Flags |= S_DISABLED;
    }
    else {
        C = ReqColor[EC_CSLIDE].IVal = CurrCMYK[0];
        M = ReqColor[EC_MSLIDE].IVal = CurrCMYK[1];
        Y = ReqColor[EC_YSLIDE].IVal = CurrCMYK[2];
        K = ReqColor[EC_KSLIDE].IVal = CurrCMYK[3];
        sprintf( CMYKBuff[0], "%-5.1f", 100.0 * C / 255.0 );
        sprintf( CMYKBuff[1], "%-5.1f", 100.0 * M / 255.0 );
        sprintf( CMYKBuff[2], "%-5.1f", 100.0 * Y / 255.0 );
        sprintf( CMYKBuff[3], "%-5.1f", 100.0 * K / 255.0 );
        TruncSpace( CMYKBuff[0] );
        TruncSpace( CMYKBuff[1] );
        TruncSpace( CMYKBuff[2] );
        TruncSpace( CMYKBuff[3] );
        ReqColor[EC_KSLIDE].Flags &= ~S_DISABLED;
        ReqColor[EC_KSTR].Flags &= ~S_DISABLED;
    }

    ModifyGad( ReqColor, EC_CSLIDE );
    ModifyGad( ReqColor, EC_MSLIDE );
    ModifyGad( ReqColor, EC_YSLIDE );
    ModifyGad( ReqColor, EC_KSLIDE );
    ModifyGad( ReqColor, EC_CSTR );
    ModifyGad( ReqColor, EC_MSTR );
    ModifyGad( ReqColor, EC_YSTR );
    ModifyGad( ReqColor, EC_KSTR );

    DrawCurr();
}


static void DrawWheel( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    ColWin = GetGadWin( ReqColor );

    if( Depth > 3 ) {
        /* Use color wheel */
        WinImage( ColWin, GL[EC_WHEEL].ALeft+3, GL[EC_WHEEL].ATop+3,
                ColorWheel_bits, ColorWheel_W, ColorWheel_H, ColorWheel_D );
    }
    else {
        /* Use monochrome wheel */
        WinImage( ColWin, GL[EC_WHEEL].ALeft+3, GL[EC_WHEEL].ATop+3,
                MonoWheel_bits, MonoWheel_W, MonoWheel_H, MonoWheel_D );
    }

    CursorState = 0;
    DrawHS( 1 );

    ColorToReq();
}


static void ClickRGB( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    RGBMode = ReqColor[Which].IVal;
    ColorToReq();
}


static void ClickCMYK( int Event, ReqGadget *GL, int Which, int MX, int MY )
{
    int
        R, G, B,
        C, M, Y, K;

    if( RGBMode ) {
        R = GL[EC_CSLIDE].IVal;
        G = GL[EC_MSLIDE].IVal;
        B = GL[EC_YSLIDE].IVal;
        RGBtoCMYK( R, G, B, &C, &M, &Y, &K );
        CurrCMYK[0] = C;
        CurrCMYK[1] = M;
        CurrCMYK[2] = Y;
        CurrCMYK[3] = K;
        C = R; M = G; Y = B;
    }
    else {
        CurrCMYK[0] = C = GL[EC_CSLIDE].IVal;
        CurrCMYK[1] = M = GL[EC_MSLIDE].IVal;
        CurrCMYK[2] = Y = GL[EC_YSLIDE].IVal;
        CurrCMYK[3] = K = GL[EC_KSLIDE].IVal;
    }

    switch( Which ) {
    case EC_CSLIDE :
        sprintf( CMYKBuff[0], "%-5.1f", 100.0 * C / 255.0 );
        TruncSpace( CMYKBuff[0] );
        ModifyGad( GL, EC_CSTR );
        break;
    case EC_MSLIDE :
        sprintf( CMYKBuff[1], "%-5.1f", 100.0 * M / 255.0 );
        TruncSpace( CMYKBuff[1] );
        ModifyGad( GL, EC_MSTR );
        break;
    case EC_YSLIDE :
        sprintf( CMYKBuff[2], "%-5.1f", 100.0 * Y / 255.0 );
        TruncSpace( CMYKBuff[2] );
        ModifyGad( GL, EC_YSTR );
        break;
    case EC_KSLIDE :
        sprintf( CMYKBuff[3], "%-5.1f", 100.0 * K / 255.0 );
        TruncSpace( CMYKBuff[3] );
        ModifyGad( GL, EC_KSTR );
        break;
    }

    DrawCurr();
}


static void TypeCMYK( int Event, ReqGadget *GL, int Which, int MX, int MY )
{
    int
        R, G, B,
        C, M, Y, K;
    float
        Pct;

    Pct = atof( (char *)GL[Which].PVal );
    if( Pct < 0.0 )     Pct = 0.0;
    if( Pct > 100.0 )   Pct = 100.0;
    sprintf( (char *)GL[Which].PVal, "%-5.1f", Pct );
    ModifyGad( GL, Which );

    C = 255.0 * Pct / 100.0 + 0.5;
    if( C < 0 )         C = 0;
    if( C > 255 )       C = 255;

    switch( Which ) {
    case EC_CSTR :
        GL[EC_CSLIDE].IVal = C;
        ModifyGad( GL, EC_CSLIDE );
        break;
    case EC_MSTR :
        GL[EC_MSLIDE].IVal = C;
        ModifyGad( GL, EC_MSLIDE );
        break;
    case EC_YSTR :
        GL[EC_YSLIDE].IVal = C;
        ModifyGad( GL, EC_YSLIDE );
        break;
    case EC_KSTR :
        GL[EC_KSLIDE].IVal = C;
        ModifyGad( GL, EC_KSLIDE );
        break;
    }

    if( RGBMode ) {
        R = GL[EC_CSLIDE].IVal;
        G = GL[EC_MSLIDE].IVal;
        B = GL[EC_YSLIDE].IVal;
        RGBtoCMYK( R, G, B, &C, &M, &Y, &K );
        CurrCMYK[0] = C;
        CurrCMYK[1] = M;
        CurrCMYK[2] = Y;
        CurrCMYK[3] = K;
    }
    else {
        CurrCMYK[0] = GL[EC_CSLIDE].IVal;
        CurrCMYK[1] = GL[EC_MSLIDE].IVal;
        CurrCMYK[2] = GL[EC_YSLIDE].IVal;
        CurrCMYK[3] = GL[EC_KSLIDE].IVal;
    }

    DrawCurr();
}


static void ColRevert( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    if( ColorNames[WhichColor] ) {
        (void)strcpy( NameBuff, ColorNames[WhichColor] );
    }
    else {
        *NameBuff = 0;
    }
    ModifyGad( ReqColor, EC_NAME );

    CurrCMYK[0] = Colors[WhichColor][0];
    CurrCMYK[1] = Colors[WhichColor][1];
    CurrCMYK[2] = Colors[WhichColor][2];
    CurrCMYK[3] = Colors[WhichColor][3];

    ColorToReq();
}

static void EditTrap( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    static char
        Buffs[4][20];
    static ReqGadget
        GList[] = {
            { 240, 20,  168, 88, 0, "Edit Trapping", 0, EM_ATTR },
            {  44,  8,   72, 12, G_STRING, "C", 0, 0, 20, Buffs[0] },
            {  44, 24,   72, 12, G_STRING, "M", 0, 0, 20, Buffs[1] },
            {  44, 40,   72, 12, G_STRING, "Y", 0, 0, 20, Buffs[2] },
            {  44, 56,   72, 12, G_STRING, "K", 0, 0, 20, Buffs[3] },
            { 122,  8,   24, 12, G_LABEL, "Pts" },
            { 122, 24,   24, 12, G_LABEL, "Pts" },
            { 122, 40,   24, 12, G_LABEL, "Pts" },
            { 122, 56,   24, 12, G_LABEL, "Pts" },
            {   8, 72,   72, 12, G_BUTTON|M_OK, "OK" },
            {  88, 72,   72, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    sprintf( Buffs[0], "%g", CurrTrap[0]/(double)TRAP_MUL );
    sprintf( Buffs[1], "%g", CurrTrap[1]/(double)TRAP_MUL );
    sprintf( Buffs[2], "%g", CurrTrap[2]/(double)TRAP_MUL );
    sprintf( Buffs[3], "%g", CurrTrap[3]/(double)TRAP_MUL );
    if( GetRequest( GList, 11 ) > 0 ) {
        CurrTrap[0] = atof(Buffs[0]) * TRAP_MUL;
        CurrTrap[1] = atof(Buffs[1]) * TRAP_MUL;
        CurrTrap[2] = atof(Buffs[2]) * TRAP_MUL;
        CurrTrap[3] = atof(Buffs[3]) * TRAP_MUL;
    }
}


ReqGadget
    ReqColor[EC_SIZE] = {
        { 200,   0, 281, 176, C_REDRAW, "Edit Color",DrawWheel,EM_ATTR},
/*1*/   {  14,   2,  87,  87, WRKFLG, 0, HS_CB },
/*2*/   { 104,   4,  16,  80, G_VSLIDE|EVENTS,0,L_CB,0,15,(void*)270 },
/*3*/   { 134,   4, 138,  14, G_STRING, 0, 0, 0, 80, NameBuff },
/*4*/   { 135,  29,  56,  45, G_WORK },
/*5*/   { 217,  59,  48,  12, G_RADIO|C_RELEASE, 0, ClickRGB, 0, 0, RGBVals },
/*6*/   {  18,  93, 180,  12, G_HSLIDE|EVENTS,0,ClickCMYK,0,15,(void *)270 },
/*7*/   {  18, 109, 180,  12, G_HSLIDE|EVENTS,0,ClickCMYK,0,15,(void *)270 },
/*8*/   {  18, 125, 180,  12, G_HSLIDE|EVENTS,0,ClickCMYK,0,15,(void *)270 },
/*9*/   {  18, 141, 180,  12, G_HSLIDE|EVENTS,0,ClickCMYK,0,15,(void *)270 },
/*10*/  { 206,  92,  56,  14, G_STRING|C_RELEASE,0,TypeCMYK,0,8,CMYKBuff[0] },
/*11*/  { 206, 108,  56,  14, G_STRING|C_RELEASE,0,TypeCMYK,0,8,CMYKBuff[1] },
/*12*/  { 206, 124,  56,  14, G_STRING|C_RELEASE,0,TypeCMYK,0,8,CMYKBuff[2] },
/*13*/  { 206, 140,  56,  14, G_STRING|C_RELEASE,0,TypeCMYK,0,8,CMYKBuff[3] },
/*14*/  {  18, 159,  72,  12, G_BUTTON|M_OK, "OK" },
/*15*/  { 111, 159,  72,  12, G_BUTTON|C_RELEASE, "Revert", ColRevert },
/*16*/  { 199, 159,  72,  12, G_BUTTON|M_CANCEL, "Cancel" },
        { 268,  93,   8,   8, G_LABEL, "%" },
        { 268, 109,   8,   8, G_LABEL, "%" },
        { 268, 125,   8,   8, G_LABEL, "%" },
        { 268, 141,   8,   8, G_LABEL, "%" },
        { 199,  29,  72,  12, G_BUTTON|C_RELEASE, "Trapping", EditTrap },
    };

        /***************************************************************\
        *                                                               *
        *       Gradient edit routines                                  *
        *                                                               *
        \***************************************************************/

#define EG_SIZE         28

#define EG_CLIST        1
#define EG_CSLIDE       2
#define EG_SWATCH       3
#define EG_XPCT         4
#define EG_YPCT         5
#define EG_APCT         6
#define EG_COL0         7
#define EG_COL1         8
#define EG_COL2         9
#define EG_COL3         10
#define EG_COL4         11
#define EG_COL5         12
#define EG_SCROLL       13
#define EG_TYPE         14
#define EG_TRANS        15
#define EG_COPY         16
#define EG_ADD          17
#define EG_EXCH         18
#define EG_DELETE       19

static char
    GPBuff[3][10];
static void
    *GradWin;
static struct ColorList
    EGradCL;
extern ReqGadget
    ReqGrad[];
static GradFill
    *SrcGrad,
    *Subject;
static int
    GradAct,            /* What action are we contemplating? */
    GradMod,            /* Colors modified? */
    LeftCol,            /* Leftmost color in list */
    RightCol,           /* Rightmost color in list */
    CurrCol;            /* Current color in list */
static struct _drv
    Drv;                /* Driver to use (copied from project) */
static int
    GradVP;             /* Viewport in gradient window */

static void DrawColors( void );
static void GradSwatch( void );

static void GradClipPath( Driver D, void *Poly, int NumVerts )
{
    /* NOTHING... */
}


static void GradDouble( struct ColorList *CL, int Which )
{
}


static void GradShift( struct ColorList *CL, int Which )
{
    if( EditColor( Which ) ) {
        Modified = GradMod = 1;
        DrawColorList( &EGradCL );
        GradSwatch();
    }
}


static void CL_Grad( struct ColorList *CL, int CC )
{
    int
        nc;

    if( GradAct == EG_ADD ) {
        nc = Subject->NumColors;
        if( nc >= SrcGrad->NumColors ) {
            /* Only *increase* the size... */
            Subject = nrealloc( Subject, sizeof(GradFill) + nc*sizeof(short) );
        }
        Subject->GradColors[nc] = EGradCL.CurrColor;
        Subject->NumColors++;
        if( RightCol < 5 ) {
            RightCol = Subject->NumColors - 1;
        }
        CurrCol = Subject->NumColors - 1;
        LeftCol = Subject->NumColors - 6;
        if( LeftCol < 0 )       LeftCol = 0;
        ReqGrad[EG_SCROLL].IVal = LeftCol;
        ReqGrad[EG_SCROLL].PVal = (void *)(intptr_t) Subject->NumColors;
        ModifyGad( ReqGrad, EG_SCROLL );
        DrawColors();
        GradSwatch();
        GradAct = 0;
    }
    else if( !GradAct ) {
        Subject->GradColors[CurrCol] = CC;
        DrawColors();
        GradSwatch();
    }
}



static int EditGradient( int Which )
{
    int
        OK,
        nc, sz;
    void
        *OldScreen;
    int
        OldWYSIWYG;

    /* Copy subject of interest... */
    GradMod = 0;
    SrcGrad = GradList[Which];
    if( SrcGrad ) {
        nc = SrcGrad->NumColors;
        sz = sizeof(GradFill) + (nc-1)*sizeof(short);
    }
    else {
        sz = sizeof(GradFill) + sizeof(short);
    }
    Subject = nalloc( sz );
    if( SrcGrad ) {
        memcpy( Subject, SrcGrad, sz );
    }
    else {
        Subject->GradParms[0] = 0.5;
        Subject->GradParms[1] = 0.5;
        Subject->GradParms[2] = 0.0;
        Subject->GradType = G_CONIC;
        Subject->GradInterp = I_LINEAR;
        Subject->NumColors = 2;
        Subject->GradColors[0] = Subject->GradColors[1] = 0;
    }

    OldScreen = Proj->MD.MyScreen;
    OldWYSIWYG = WYSIWYG;
    WYSIWYG = WYSIWYG_GRAD;        /* Display gradients... */

    Drv = *Proj->Drv;
    Drv.DeviceCaps |= DC_CLIPS;
    Drv.DeviceCaps &= ~DC_INTERACTIVE;
    Drv.ClipToPath = GradClipPath;
    GradVP = -1;

    OK = GetRequest( ReqGrad, EG_SIZE );

    WYSIWYG = OldWYSIWYG;
    Proj->MD.MyScreen = OldScreen;

    if( GradVP >= 0 ) {
        vp_destroy( GradVP );
    }

    if( OK ) {
        if( GradList[Which] )   nfree( GradList[Which] );
        GradList[Which] = Subject;
        return 1;
    }
    else {
        nfree( Subject );
        return GradMod;
    }
}


static void DrawColors( void )
{
    int
        i, nc, n,
        x1, y1, x2, y2;

    nc = Subject->NumColors;

    for( i = EG_COL0; i <= EG_COL5; i++ ) {
        x1 = ReqGrad[i].ALeft;
        y1 = ReqGrad[i].ATop;
        x2 = x1 + ReqGrad[i].AWidth - 1;
        y2 = y1 + ReqGrad[i].AHeight - 1;
        n = LeftCol + i - EG_COL0;
        BevelBox( GradWin, x1, y1, x2, y2, n == CurrCol );
        FullMask( GradWin );
        if( n < nc ) {
            n = Subject->GradColors[n];
            ColorFill( GradWin, Colors[n][0], Colors[n][1],
                                Colors[n][2], Colors[n][3] );
            WinRect( GradWin, x1+2, y1+1, x2-2, y2-1 );
            WinFG( GradWin );
        }
        else {
            Win0( GradWin );
            WinRect( GradWin, x1+2, y1+1, x2-2, y2-1 );
            WinFG( GradWin );
            WinLine( GradWin, x1+2, y1+1, x2-2, y2-1 );
            WinLine( GradWin, x2-2, y1+1, x1+2, y2-1 );
        }
        UIMask( GradWin );
    }
}


static void GradSwatch( void )
{
    unsigned char
        (*SaveColors)[4];
    static float
        Points[8] = {
            0., 0.,     0., 1.,
            1., 1.,     1., 0.,
        };

    FullMask( GradWin );
    SaveColors = Proj->ColorMap;
    Proj->ColorMap = Colors;
    (void)DoGrad( &Drv, GradVP, 0, Subject, Points, 4, 16 );
    Proj->ColorMap = SaveColors;
    UIMask( GradWin );
    WinFG( GradWin );
}


static void GradToReq( void )
{
    /* Set up parameters... */
    sprintf( GPBuff[0], G_FORMAT, 100.0*(Subject->GradParms[0]) );
    sprintf( GPBuff[1], G_FORMAT, 100.0*(Subject->GradParms[1]) );
    sprintf( GPBuff[2], G_FORMAT, (Subject->GradParms[2]) );
    TruncSpace( GPBuff[0] );
    TruncSpace( GPBuff[1] );
    TruncSpace( GPBuff[2] );

    /* Set up transitions, etc... */
    ReqGrad[EG_TYPE].IVal = Subject->GradType;
    ReqGrad[EG_TRANS].IVal = Subject->GradInterp;

    /* Set up color list */
    EGradCL.Colors = Colors;
    EGradCL.ColorNames = ColorNames;
    EGradCL.NumColors = NumColors;
    EGradCL.CurrColor = EGradCL.TopColor = Subject->GradColors[0];
    EGradCL.GList = ReqGrad;
    EGradCL.Start = EG_CLIST;
    EGradCL.Selected = CL_Grad;
    EGradCL.Double = GradDouble;
    EGradCL.Shifted = GradShift;
    EGradCL.IsCMYK = 1;

    GradAct = 0;

    InitColorList( &EGradCL );
    DrawColorList( &EGradCL );
    ModifyGad( ReqGrad, EG_CSLIDE );

    LeftCol = CurrCol = 0;
    if( Subject->NumColors >= 6 ) {
        RightCol = 5;
    }
    else {
        RightCol = Subject->NumColors - 1;
    }
    DrawColors();

    ReqGrad[EG_SCROLL].IVal = 0;
    ReqGrad[EG_SCROLL].ISize = 6;
    ReqGrad[EG_SCROLL].PVal = (void *) (intptr_t) Subject->NumColors;

    ModifyGad( ReqGrad, EG_TYPE );
    ModifyGad( ReqGrad, EG_TRANS );
    ModifyGad( ReqGrad, EG_XPCT );
    ModifyGad( ReqGrad, EG_YPCT );
    ModifyGad( ReqGrad, EG_APCT );
    ModifyGad( ReqGrad, EG_SCROLL );
}


static void DrawGrad( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    int
        X1, Y1, X2, Y2;
    float
        PX1, PY1, PX2, PY2;

    GradWin = GetGadWin( ReqGrad );
/* TBD: Machdep */
Proj->MD.MyScreen= ((struct Window *)GradWin)->RPort;
Proj->MD.MyScreen->AreaInfo = &MyAreaInfo;
Proj->MD.MyScreen->TmpRas = &MyTmpRas;

    X1 = GL[EG_SWATCH].ALeft;
    Y1 = GL[EG_SWATCH].ATop;
    X2 = X1 + GL[EG_SWATCH].AWidth - 1;
    Y2 = Y1 + GL[EG_SWATCH].AHeight - 1;

    BevelBox( GradWin, X1, Y1, X2, Y2, 1 );

    if( GradVP < 0 ) {
        GradVP = vp_create( &Drv, X1+2, Y1+1, X2-2, Y2-1 );
        if( Proj->P_XMIN < Proj->P_XMAX ) {
            PX1 = 0.;   PX2 = 1.;
        }
        else {
            PX1 = 1.;   PX2 = 0.;
        }
        if( Proj->P_YMIN < Proj->P_YMAX ) {
            PY1 = 0.;   PY2 = 1.;
        }
        else {
            PY1 = 1.;   PY2 = 0.;
        }
        vp_scale( GradVP, PX1, PY1, PX2, PY2 );
    }
    GradToReq();
    GradSwatch();
}


static void GradSelect( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    ColorListCB( &EGradCL, Event, Which, X, Y );
}


static void SwatchSelect( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    float
        TX, TY,
        PX, PY, ang;

    PX = (X - GL[Which].ALeft) / (float)GL[Which].AWidth;
    PY = (Y - GL[Which].ATop) / (float)GL[Which].AHeight;
    if( Proj->P_XMIN > Proj->P_XMAX )   PX = 1.0 - PX;
    if( Proj->P_YMIN > Proj->P_YMAX )   PY = 1.0 - PY;

    if( Event & (S_LEFT|S_RIGHT) ) {
        TX = (Subject->GradParms[0]);
        TY = (Subject->GradParms[1]);
        ang = atan2( TY - PY, PX - TX  ) * 180.0 / M_PI;
        if( ang < 0 )   ang = 360.0 + ang;
        sprintf( GPBuff[2], G_FORMAT, ang );
        TruncSpace( GPBuff[2] );
        ModifyGad( GL, EG_APCT );
        Subject->GradParms[2] = (ang);
    }
    else {
        sprintf( GPBuff[0], G_FORMAT, 100.0*PX );
        sprintf( GPBuff[1], G_FORMAT, 100.0*PY );
        TruncSpace( GPBuff[0] );
        TruncSpace( GPBuff[1] );
        ModifyGad( GL, EG_XPCT );
        ModifyGad( GL, EG_YPCT );
        Subject->GradParms[0] = (PX);
        Subject->GradParms[1] = (PY);
    }


    if( (Event & F_CALLBACK) == C_RELEASE ) {
        GradSwatch();
    }
}


static void EntrySelect( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    int
        x1, y1, x2, y2,
        OldCol,
        n, m;

    if( Which == EG_SCROLL ) {
        LeftCol = GL[Which].IVal;
        RightCol = LeftCol + 5;
        if( RightCol >= Subject->NumColors ) {
            RightCol = Subject->NumColors - 1;
        }
        DrawColors();
    }
    else {
        if( GradAct == EG_ADD ) {
            return;
        }
        n = LeftCol + Which - EG_COL0;
        if( (n != CurrCol) && (n <= RightCol) ) {
            if( (CurrCol >= LeftCol) && (CurrCol <= RightCol) ) {
                m = EG_COL0 + CurrCol - LeftCol;
                x1 = GL[m].ALeft;
                y1 = GL[m].ATop;
                x2 = x1 + GL[m].AWidth - 1;
                y2 = y1 + GL[m].AHeight - 1;
                BevelBox( GradWin, x1, y1, x2, y2, 0 );
            }
            OldCol = CurrCol;
            CurrCol = n;
            m = EG_COL0 + CurrCol - LeftCol;
            x1 = GL[m].ALeft;
            y1 = GL[m].ATop;
            x2 = x1 + GL[m].AWidth - 1;
            y2 = y1 + GL[m].AHeight - 1;
            BevelBox( GradWin, x1, y1, x2, y2, 1 );
            EGradCL.CurrColor = EGradCL.TopColor = Subject->GradColors[n];

            InitColorList( &EGradCL );
            DrawColorList( &EGradCL );
            ModifyGad( GL, EG_CSLIDE );

            switch( GradAct ) {
            case EG_COPY :
                Subject->GradColors[CurrCol] = Subject->GradColors[OldCol];
                DrawColors();
                GradSwatch();
                break;
            case EG_EXCH :
                n = Subject->GradColors[CurrCol];
                Subject->GradColors[CurrCol] = Subject->GradColors[OldCol];
                Subject->GradColors[OldCol] = n;
                DrawColors();
                GradSwatch();
                break;
            }
            GradAct = 0;
        }
    }
}

static void GradTyped( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    Subject->GradParms[0] = (atof(GPBuff[0])/100.0);
    Subject->GradParms[1] = (atof(GPBuff[1])/100.0);
    Subject->GradParms[2] = (atof(GPBuff[2]));
    GradSwatch();
}


static void GTypeSelect( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    Subject->GradType = ReqGrad[EG_TYPE].IVal;
    GradSwatch();
}

static void TransSelect( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    Subject->GradInterp = ReqGrad[EG_TRANS].IVal;
    GradSwatch();
}

static void GradCmd( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    int
        i;

    if( GradAct )       return;
    switch( Which ) {
    case EG_COPY :
    case EG_EXCH :
        GradAct = Which;
        break;
    case EG_ADD :
        GradAct = Which;
        break;
    case EG_DELETE :
        if( Subject->NumColors < 3 )    break;
        Subject->NumColors--;
        for( i = CurrCol; i < Subject->NumColors; i++ ) {
            Subject->GradColors[i] = Subject->GradColors[i+1];
        }
        if( CurrCol >= Subject->NumColors ) {
            CurrCol = Subject->NumColors - 1;
            EGradCL.CurrColor = EGradCL.TopColor = CurrCol;
            InitColorList( &EGradCL );
            DrawColorList( &EGradCL );
            ModifyGad( ReqGrad, EG_CSLIDE );
        }
        if( Subject->NumColors <= RightCol ) {
            RightCol = Subject->NumColors - 1;
        }
        ReqGrad[EG_SCROLL].PVal = (void *) (intptr_t) Subject->NumColors;
        ModifyGad( ReqGrad, EG_SCROLL );
        DrawColors();
        GradSwatch();
        break;
    }
}

static void GradRevert( int Event, ReqGadget *GL, int Which, int X, int Y )
{
    int
        nc;

    nc = SrcGrad->NumColors;
    nc = sizeof(GradFill) + (nc-1)*sizeof(short);
    memcpy( Subject, SrcGrad, nc );
    GradToReq();
    GradSwatch();
}


static char
    *GradTypes[] = { "Conic", "Linear", "Radial", "Shape", 0 },
    *TransTypes[] = { "Constant","Faster","Slower","Fast/Slow","Slow/Fast",0 };
ReqGadget
    ReqGrad[EG_SIZE] = {
        { 200,   0, 281, 176, C_REDRAW, "Edit Gradient",DrawGrad,EM_ATTR},
/*1*/   {   7,   5,  96,  72, WRKFLG, 0, GradSelect },
/*2*/   { 104,   5,  16,  72, SCRFLG, 0, GradSelect },
/*3*/   { 132,   5,  68,  66, WRKFLG, 0, SwatchSelect },
/*4*/   { 218,   4,  48,  14, G_STRING|C_RELEASE,"X",GradTyped,0,8,GPBuff[0] },
/*5*/   { 218,  31,  48,  14, G_STRING|C_RELEASE,"Y",GradTyped,0,8,GPBuff[1] },
/*6*/   { 218,  57,  48,  14, G_STRING|C_RELEASE,"A",GradTyped,0,8,GPBuff[2] },
/*7*/   {   7,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*8*/   {  27,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*9*/   {  47,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*10*/  {  67,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*11*/  {  87,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*12*/  { 107,  84,  18,  16, WRKFLG, 0, EntrySelect },
/*13*/  {   7, 104, 118,  12, G_HSCROLL|EVENTS, 0, EntrySelect },
/*14*/  { 170,  91, 102,  12, G_CYCLE|C_RELEASE,0,GTypeSelect,0,0,GradTypes },
/*15*/  { 170, 123, 102,  12, G_CYCLE|C_RELEASE,0,TransSelect,0,0,TransTypes },
/*16*/  {   7, 123,  72,  12, G_BUTTON|C_RELEASE,"Copy",GradCmd },
/*17*/  {  87, 123,  72,  12, G_BUTTON|C_RELEASE,"Add",GradCmd },
/*18*/  {   7, 139,  72,  12, G_BUTTON|C_RELEASE,"Exch",GradCmd },
/*19*/  {  87, 139,  72,  12, G_BUTTON|C_RELEASE,"Delete",GradCmd },
/*20*/  {  18, 159,  72,  12, G_BUTTON|M_OK, "OK" },
/*21*/  { 111, 159,  72,  12, G_BUTTON|C_RELEASE, "Revert", GradRevert },
/*22*/  { 199, 159,  72,  12, G_BUTTON|M_CANCEL, "Cancel" },

        { 272,   5,   8,   8, G_LABEL, "%" },
        { 272,  32,   8,   8, G_LABEL, "%" },
        { 272,  58,   8,   8, G_LABEL, "\xB0" },
        { 170,  81, 102,  10, G_LABEL, "Type" },
        { 170, 113, 102,  10, G_LABEL, "Transition" },
    };

/*** EOF fillreq.c ***/
