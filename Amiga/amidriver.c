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

#define DV_INDICATOR    0x8000

static int
    NullFill = 0,
    GotClipPoints = 0,
    xmin, ymin, xmax, ymax;

#define CLIP_POINT( x, y )      {               \
        if( (x) < 0 )           x = 0;          \
        if( (x) >= MaxX )       x = MaxX - 1;   \
        if( (y) < 0 )           y = 0;          \
        if( (y) >= MaxY )       y = MaxY - 1;   \
}


static inline void SetPenRGB( struct ViewPort *vp, struct RastPort *rp,
                              int r, int g, int b )
{
    uint32_t
        tab[5];

    tab[0] = (1L << 16) | RGB_PEN;
    tab[1] = r*0x01010101;
    tab[2] = g*0x01010101;
    tab[3] = b*0x01010101;
    tab[4] = 0;

    LoadRGB32( vp, (ULONG *) tab );
    SetAPen( rp, RGB_PEN );
}

static inline void SetPenCMYK( struct ViewPort *vp, struct RastPort *rp,
                               int c, int m, int y, int k )
{
    int
        r, g, b;

    CMYKtoRGB( c, m, y, k, &r, &g, &b );
    SetPenRGB( vp, rp, r, g, b );
}

void AmiBounds( int x1, int y1, int x2, int y2 )
{
    if( GotClipPoints ) {
        if( x1 < xmin ) xmin = x1;
        if( y1 < ymin ) ymin = y1;
        if( x2 > xmax ) xmax = x2;
        if( y2 > ymax ) ymax = y2;
    }
    else {
        xmin = x1;
        ymin = y1;
        xmax = x2;
        ymax = y2;
        GotClipPoints = 1;
    }
}


void AmiNull( void )
{
}


static void ResetAreaBuff( int Size )
{
    unsigned short
        *NewAreaBuff;
    long
        NewSize;
    void
        *AllocMem(), FreeMem();

    if( Size < (2*NumAreaBuff)/3 )      return;
    NewSize = 2*Size;
    NewAreaBuff = AllocMem( ((5*NewSize)/2) * sizeof(int16), MEMF_PUBLIC );
    if( !NewAreaBuff )  return;

    FreeMem( AreaBuffer, ((5*NumAreaBuff)/2) * sizeof(int16) );
    AreaBuffer = NewAreaBuff;
    NumAreaBuff = NewSize;

    InitArea( &MyAreaInfo, AreaBuffer, NumAreaBuff );
}


void AmiClipPath( Driver D, void *Poly, int NumVerts )
{
    unsigned short
        *Points;
    int
        ni, i, x1, y1;
    struct RastPort
        *RP;
    MachDep
        *MD = &((Project *)D->DriverData)->MD;
    struct ViewPort
        *vp = &MD->MyWindow->WScreen->ViewPort;

    DoingClipPath = 1;

    /* Copy the data from the project window */
    RP = ((Project *)D->DriverData)->MD.MyScreen;
    ClipBlit( RP, 0, 0, &TempRP, 0, 0, MaxX, MaxY, 0xC0 );

    /* Set up patterns */
    if( Depth > 8 ) {
        ClipRP.Mask = 0xFF;
        SetPenRGB( vp, RP, 0, 0, 0 );
        SetRast( &ClipRP, RGB_PEN );
        if( !NumVerts ) {
            return;
        }
        SetAfPt( &ClipRP, FillPats[1], 3 );
        SetPenRGB( vp, RP, 255, 255, 255 );
    }
    else {
        ClipRP.Mask = 1;
        SetRast( &ClipRP, 0 );
        if( !NumVerts ) {
            ClipRP.Mask = 0xFF;
            return;
        }
        SetAfPt( &ClipRP, FillPats[1], 3 );
        SetAPen( &ClipRP, 1 );
    }

    SetDrMd( &ClipRP, JAM1 );

    /* Draw the polygon we're clipping to */
    ResetAreaBuff( NumVerts );
    Points = Poly;

    for( i = ni = 0; i < NumVerts; i++ ) {
        if( Points[2*i] == DV_INDICATOR )       ni++;
    }

    x1 = Points[0];     y1 = Points[1];
    AreaMove( &ClipRP, x1, y1 );
    for( i = 1; (i < NumVerts) && (i < ((2*NumAreaBuff)/3 - 2*ni)); i++ ) {
        if( Points[2*i] == DV_INDICATOR ) {
            AreaDraw( &ClipRP, x1, y1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            AreaMove( &ClipRP, x1, y1 );
        }
        else {
            AreaDraw( &ClipRP, Points[2*i], Points[2*i+1] );
        }
    }
    AreaDraw( &ClipRP, x1, y1 );
    AreaEnd( &ClipRP );
    ClipRP.Mask = 0xFF;
}


void AmiEndClip( Driver D )
{
    DoingClipPath = 0;
}


void AmiEndObject( Driver D )
{
    struct RastPort
        *RP;
    int
        xs, ys;

    if( !GotClipPoints ) {
        return;
    }
    GotClipPoints = 0;

    RP = ((Project *)D->DriverData)->MD.MyScreen;
    xs = xmax - xmin + 1;       ys = ymax - ymin + 1;

    /* First, black out areas in the tmp RP - 0x80 == SD */
    ClipBlit( &ClipRP, xmin, ymin, &TempRP, xmin, ymin, xs, ys, 0x80 );

    /* Second, black out areas in the dst RP - 0x20 == (~S)D */
    ClipBlit( &ClipRP, xmin, ymin, RP, xmin, ymin, xs, ys, 0x20 );

    /* Third, copy bits from tmp RP to dst RP - 0xE0 = S|D */
    ClipBlit( &TempRP, xmin, ymin, RP, xmin, ymin, xs, ys, 0xE0 );
}


void AmiLine( Driver D, int X1, int Y1, int X2, int Y2 )
{
    struct RastPort
        *RP;

    CLIP_POINT( X1, Y1 );
    CLIP_POINT( X2, Y2 );
    if( DoingClipPath ) {
        RP = &TempRP;
        if( GotClipPoints ) {
            if( X1 < xmin )     xmin = X1;
            if( X1 > xmax )     xmax = X1;
            if( Y1 < ymin )     ymin = Y1;
            if( Y1 > ymax )     ymax = Y1;
        }
        else {
            xmin = xmax = X1;
            ymin = ymax = Y1;
            GotClipPoints = 1;
        }
        if( X2 < xmin ) xmin = X2;
        if( X2 > xmax ) xmax = X2;
        if( Y2 < ymin ) ymin = Y2;
        if( Y2 > ymax ) ymax = Y2;
    }
    else
        RP = ((Project *)D->DriverData)->MD.MyScreen;

    Move( RP, X1, Y1 );
    Draw( RP, X2, Y2 );
}


void AmiRect( Driver D, int X1, int Y1, int X2, int Y2 )
{
    struct RastPort
        *RP;
    int
        t;

    if( X1 > X2 )       { t = X1; X1 = X2; X2 = t; }
    if( Y1 > Y2 )       { t = Y1; Y1 = Y2; Y2 = t; }

    if( DoingClipPath )         RP = &TempRP;
    else                        RP = ((Project *)D->DriverData)->MD.MyScreen;
    RectFill( RP, X1, Y1, X2, Y2 );
}


void AmiPolygon( Driver D, void *Poly, int NumVerts )
{
    unsigned short
        *Points;
    int
        ni, i, x1, y1, x, y;
    struct RastPort
        *RP;

    if( NullFill )      return;

    if( DoingClipPath )         RP = &TempRP;
    else                        RP = ((Project *)D->DriverData)->MD.MyScreen;

    ResetAreaBuff( NumVerts );
    Points = Poly;

    for( i = ni = 0; i < NumVerts; i++ ) {
        if( Points[2*i] == DV_INDICATOR )       ni++;
    }

    x1 = Points[0];     y1 = Points[1];
    CLIP_POINT( x1, y1 );
    AreaMove( RP, x1, y1 );

    if( DoingClipPath ) {
        if( GotClipPoints ) {
            if( x1 < xmin )     xmin = x1;
            if( x1 > xmax )     xmax = x1;
            if( y1 < ymin )     ymin = y1;
            if( y1 > ymax )     ymax = y1;
        }
        else {
            xmin = xmax = x1;
            ymin = ymax = y1;
            GotClipPoints = 1;
        }
    }

    for( i = 1; (i < NumVerts) && (i < ((2*NumAreaBuff)/3 - 2*ni)); i++ ) {
        if( Points[2*i] == DV_INDICATOR ) {
            AreaDraw( RP, x1, y1 );
            i++;
            x1 = Points[2*i];   y1 = Points[2*i+1];
            CLIP_POINT( x1, y1 );
            AreaMove( RP, x1, y1 );
            x = x1;     y = y1;
        }
        else {
            x = Points[2*i];    y  = Points[2*i+1];
            CLIP_POINT( x, y );
            AreaDraw( RP, x, y );
        }
        if( DoingClipPath ) {
            if( x < xmin )      xmin = x;
            if( x > xmax )      xmax = x;
            if( y < ymin )      ymin = y;
            if( y > ymax )      ymax = y;
        }
    }
    AreaDraw( RP, x1, y1 );
    AreaEnd( RP );
}


void AmiLineType( Driver D, int Typ, int Val, int Wgt, int Join )
{
    Project
        *P;
    struct RastPort
        *RP;
    MachDep
        *MD = &((Project *)D->DriverData)->MD;
    struct ViewPort
        *vp = &MD->MyWindow->WScreen->ViewPort;
    unsigned char
        t;

    if( Highlighting )  return;

    P = (Project *)D->DriverData;
    if( DoingClipPath )         RP = &TempRP;
    else                        RP = P->MD.MyScreen;

    if( Depth > 8 ) {
        int c = P->ColorMap[Val][0];
        int m = P->ColorMap[Val][1];
        int y = P->ColorMap[Val][2];
        int k = P->ColorMap[Val][3];
        SetPenCMYK( vp, RP, c, m, y, k );
    }
    else if( WYSIWYG == WYSIWYG_WIRE ) {
        SetAPen( RP, 1 );
    }
    else if( Val < STATIC_RGB ) {
        SetAPen( RP, P->LineColors[Val] );
    }
    else {
        FindLineColors( &t, P->ColorMap + Val, 1 );
        SetAPen( RP, t );
    }

    switch( Typ ) {
    case E_NONE  :      SetDrPt( RP, 0x0000 );  break;
    case E_SOLID :      SetDrPt( RP, 0xFFFF );  break;
    case E_DASH :       SetDrPt( RP, 0xF0F0 );  break;
    case E_DOT :        SetDrPt( RP, 0x8888 );  break;
    case E_FANCY :      SetDrPt( RP, 0xBEBE );  break;
    }
    SetDrMd( RP, JAM1 );
}


void AmiPolyType( Driver D, int Typ, int Val, int FCol )
{
    Project
        *P;
    struct RastPort
        *RP;
    MachDep
        *MD = &((Project *)D->DriverData)->MD;
    struct ViewPort
        *vp = &MD->MyWindow->WScreen->ViewPort;
    static unsigned short __attribute__((chip))
        Fill[8*DP_SIZE];
    int
        t, c, m, y, k;
    GradFill
        *Grad;

    P = (Project *)D->DriverData;
    if( DoingClipPath )         RP = &TempRP;
    else                        RP = P->MD.MyScreen;

    BNDRYOFF( RP );
    switch( Typ ) {
    case F_CMYK :
        NullFill = 0;
        c = (Val >> 24) & 0xFF;
        m = (Val >> 16) & 0xFF;
        y = (Val >>  8) & 0xFF;
        k = Val & 0xFF;
        if( Depth > 8 ) {
            SetPenCMYK( vp, RP, c, m, y, k );
        }
        else if( DoDither ) {
            MakeColor( c, m, y, k, Fill, 1, YMag == 2 );
            SetAfPt( RP, Fill, DP_FACT );
            SetAPen( RP, 255 );
            SetBPen( RP, 0 );
            SetDrMd( RP, JAM2 );
        }
        else {
            SetAfPt( RP, FillPats[1], 3 );
            t = FindOneColor( c, m, y, k );
            SetAPen( RP, t );
            SetDrMd( RP, JAM1 );
        }
        break;

    case F_NONE :
        NullFill = 1;
        break;

    case F_COLOR :                      /* Color */
        NullFill = 0;
        c = P->ColorMap[Val][0];
        m = P->ColorMap[Val][1];
        y = P->ColorMap[Val][2];
        k = P->ColorMap[Val][3];
        if( Depth > 8 ) {
            SetPenCMYK( vp, RP, c, m, y, k );
        }
        else if( DoDither ) {
            if( Val < STATIC_RGB ) {
                SetAfPt( RP, P->MD.FillBits + Depth*DP_SIZE*Val, DP_FACT );
            }
            else {
                MakeColor( c, m, y, k, Fill, 1, YMag == 2 );
                SetAfPt( RP, Fill, DP_FACT );
            }
            SetAPen( RP, 255 );
            SetBPen( RP, 0 );
            SetDrMd( RP, JAM2 );
        }
        else {
            SetAfPt( RP, FillPats[1], 3 );
            if( Val < STATIC_RGB ) {
                SetAPen( RP, P->LineColors[Val] );
            }
            else {
                t = FindOneColor( c, m, y, k );
                SetAPen( RP, t );
            }
            SetDrMd( RP, JAM1 );
        }
        break;

    case F_PATTERN :                    /* Line pattern */
        NullFill = 0;
        SetAfPt( RP, P->MD.LineBits + LP_SIZE*Val, LP_FACT );
        SetAPen( RP, FG_COLOR );
        SetDrMd( RP, JAM1 );
        break;

    case F_GRADIENT :
        if( Val >= Proj->NumGrads )     break;
        Grad = Proj->Grads[Val];
        if( !Grad )     break;
        if( !Grad->NumColors )  break;
        NullFill = 0;
        c = m = y = k = 0;
        for( t = 0; t < Grad->NumColors; t++ ) {
            Val = Grad->GradColors[t];
            c += Proj->ColorMap[Val][0];
            m += Proj->ColorMap[Val][1];
            y += Proj->ColorMap[Val][2];
            k += Proj->ColorMap[Val][3];
        }
        c /= t; m /= t; y /= t; k /= t;
        if( Depth > 8 ) {
            SetPenCMYK( vp, RP, c, m, y, k );
        }
        else if( DoDither ) {
            MakeColor( c, m, y, k, Fill, 1, YMag == 2 );
            SetAfPt( RP, Fill, DP_FACT );
            SetAPen( RP, 255 );
            SetBPen( RP, 0 );
            SetDrMd( RP, JAM2 );
        }
        else {
            SetAfPt( RP, FillPats[1], 3 );
            t = FindOneColor( c, m, y, k );
            SetAPen( RP, t );
            SetDrMd( RP, JAM1 );
        }
        break;
    }
}


/*** EOF amidriver.c ***/
