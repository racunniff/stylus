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

/* TBD: Move this into machdep.h */
extern long
    SysVers;

static unsigned short __attribute__((chip))
    RectBuff[8][16];
static struct BitMap
    RectBM;
static struct RastPort
    RectRP;

void SaveRect( void *Win, int x1, int y1, int x2, int y2 )
{
    int
        w, h, i;
    struct RastPort
        *RP;

    /* Initialize the raster */
    w = x2 - x1 + 1;    if( w > 16 )    w = 16;
    h = y2 - y1 + 1;    if( h > 16 )    h = 16;
    InitBitMap( &RectBM, Depth, w, h );
    for( i = 0; i < Depth; i++ ) {
        RectBM.Planes[i] = (void *)RectBuff[i];
    }
    InitRastPort( &RectRP );
    RectRP.BitMap = &RectBM;

    /* Save it */
    RP = ((struct Window *)Win)->RPort;
    ClipBlit( RP, x1, y1, &RectRP, 0, 0, w, h, 0xC0 );
}

void RestoreRect( void *Win, int x1, int y1, int x2, int y2 )
{
    struct RastPort
        *RP;
    int
        w, h;

    /* Restore it */
    w = x2 - x1 + 1;    if( w > 16 )    w = 16;
    h = y2 - y1 + 1;    if( h > 16 )    h = 16;
    RP = ((struct Window *)Win)->RPort;
    ClipBlit( &RectRP, 0, 0, RP, x1, y1, w, h, 0xC0 );
}

void SaveColors( unsigned char *CMap, int StartColor, int NumColors )
{
    int
        i, r, g, b, n;
    unsigned long
        Color[3];

    if( UseWorkBench )  return;

    if( SysVers < 39 ) {
        for( i = 0; i < NumColors; i++ ) {
            n = GetRGB4( MyView->ColorMap, StartColor + i );
            r = (n & 0xF00) >> 8;
            g = (n & 0x0F0) >> 4;
            b =  n & 0x00F;
            *CMap++ = (r<<4) | r;
            *CMap++ = (g<<4) | g;
            *CMap++ = (b<<4) | b;
        }
    }
    else {
        for( i = 0; i < NumColors; i++ ) {
            GetRGB32( MyView->ColorMap, StartColor + i, 1, Color );
            r = Color[0] >> 24;
            g = Color[1] >> 24;
            b = Color[2] >> 24;
            *CMap++ = r & 0xFF;
            *CMap++ = g & 0xFF;
            *CMap++ = b & 0xFF;
        }
    }
}


void StoreColors( unsigned char *CMap, int StartColor, int NumColors )
{
    int
        i, r, g, b;

    if( UseWorkBench )  return;

    if( SysVers < 39 ) {
        for( i = 0; i < NumColors; i++ ) {
            r = *CMap++ >> 4;
            g = *CMap++ >> 4;
            b = *CMap++ >> 4;
            SetRGB4( MyView, StartColor + i, r, g, b );
        }
    }
    else {
        for( i = 0; i < NumColors; i++ ) {
            r = *CMap++;
            g = *CMap++;
            b = *CMap++;
            SetRGB32( MyView, StartColor + i,
                        r*0x01010101, g*0x01010101, b*0x01010101 );
        }
    }
}


void WinImage( void *Win, int x, int y,
                unsigned short *Bits, int w, int h, int d )
{
    struct Image
        Img;
    struct RastPort
        *RP;

    RP = ((struct Window *)Win)->RPort;
    Img.LeftEdge = Img.TopEdge = 0;
    Img.Width = w; Img.Height = h;
    Img.Depth = d; Img.ImageData = Bits;
    Img.PlanePick = (1<<d) - 1;
    Img.PlaneOnOff = 0;
    Img.NextImage = 0;
    RP->Mask = 255;
    DrawImage( RP, &Img, x, y );
    RP->Mask = 3;
}


void WinInvertRect( void *Win, int x1, int y1, int x2, int y2 )
{
    struct RastPort
        *rp;

    rp = ((struct Window *)Win)->RPort;
    rp->Mask = 3;
    SetAPen( rp, 3 );
    SetAfPt( rp, 0, 0 );
    SetDrMd( rp, COMPLEMENT );
    RectFill( rp, x1, y1, x2, y2 );
    SetDrMd( rp, JAM1 );
}


void WinBitmap( void *Win, int x, int y, unsigned short *bits,
                        int w, int h, int fg, int bg )
{
    struct RastPort
        *rp;
    struct Image
        Img;

    rp = ((struct Window *)Win)->RPort;
    Img.LeftEdge = Img.TopEdge = 0;
    Img.Width = w;
    Img.Height = h;
    Img.Depth = 1;
    Img.ImageData = bits;
    Img.PlanePick = 1;
    Img.PlaneOnOff = 0;
    Img.NextImage = 0;

    DrawImage( rp, &Img, x, y );
}


void FullMask( void *Win )
{
    struct RastPort
        *rp;

    rp = ((struct Window *)Win)->RPort;
    rp->Mask = 255;
}


void UIMask( void *Win )
{
    struct RastPort
        *rp;

    rp = ((struct Window *)Win)->RPort;
    rp->Mask = 3;
}


void WinLine( void *win, int x1, int y1, int x2, int y2 )
{
    struct RastPort
        *rp;

    rp = ((struct Window *)win)->RPort;
    Move( rp, x1, y1 ); Draw( rp, x2, y2 );
}


void DoZoom( float TMinX, float TMinY, float TMaxX, float TMaxY )
{
    float
        Temp;
    double
        XPot, XBody,
        YPot, YBody,
        Size, Delta;

    if( (fabsf(TMaxX - TMinX) < EPSILON) || (fabsf(TMaxY - TMinY) < EPSILON) ) {
        return;
    }

    /* Order the coordinates properly */
    if( TMaxX < TMinX ) {
        Temp = TMinX;
        TMinX = TMaxX;
        TMaxX = Temp;
    }
    if( TMaxY < TMinY ) {
        Temp = TMinY;
        TMinY = TMaxY;
        TMaxY = Temp;
    }

    if( Proj->P_XMIN < Proj->P_XMAX ) {
        /* Do a little clipping */
        if( TMinX < Proj->P_XMIN )      TMinX = Proj->P_XMIN;
        if( TMaxX > Proj->P_XMAX )      TMaxX = Proj->P_XMAX;

        /* Do it */
        Proj->PaperMinX = TMinX;
        Proj->PaperMaxX = TMaxX;

        Delta = TMaxX-TMinX; Size = Proj->P_XMAX-Proj->P_XMIN;
        XBody = 65535.0 * (Delta / Size);

        if( (Delta + 0.001) >= Size ) {
            XPot = 65535.0;
        }
        else {
            XPot = 65535.0 * ((TMinX - Proj->P_XMIN) / (Size - Delta));
        }
        if( XPot > 65535.0 )    XPot = 65535.0;
        if( XBody > 65535.0 )   XBody = 65535.0;
    }
    else {
        /* Do a little clipping */
        if( TMinX < Proj->P_XMAX )      TMinX = Proj->P_XMAX;
        if( TMaxX > Proj->P_XMIN )      TMaxX = Proj->P_XMIN;

        /* Do it */
        Proj->PaperMaxX = TMinX;
        Proj->PaperMinX = TMaxX;

        Delta = TMaxX-TMinX; Size = Proj->P_XMIN-Proj->P_XMAX;
        XBody = 65535.0 * (Delta / Size);

        if( (Delta + 0.001) >= Size ) {
            XPot = 65535.0;
        }
        else {
            XPot = 65535.0 * ((Proj->P_XMIN - TMaxX) / (Size - Delta));
        }
        if( XPot > 65535.0 )    XPot = 65535.0;
        if( XBody > 65535.0 )   XBody = 65535.0;
    }

    if( Proj->P_YMIN < Proj->P_YMAX ) {
        /* Do a little clipping */
        if( TMinY < Proj->P_YMIN )      TMinY = Proj->P_YMIN;
        if( TMaxY > Proj->P_YMAX )      TMaxY = Proj->P_YMAX;

        /* Do it */
        Proj->PaperMinY = TMinY;
        Proj->PaperMaxY = TMaxY;

        Delta = TMaxY-TMinY; Size = Proj->P_YMAX-Proj->P_YMIN;
        YBody = 65535.0 * (Delta / Size);

        if( (Delta + 0.001) >= Size ) {
            YPot = 65535.0;
        }
        else {
            YPot = 65535.0 * ((TMinY - Proj->P_YMIN) / (Size - Delta));
        }
        if( YPot > 65535.0 )    YPot = 65535.0;
        if( YBody > 65535.0 )   YBody = 65535.0;
    }
    else {
        /* Do a little clipping */
        if( TMinY < Proj->P_YMAX )      TMinY = Proj->P_YMAX;
        if( TMaxY > Proj->P_YMIN )      TMaxY = Proj->P_YMIN;

        /* Do it */
        Proj->PaperMaxY = TMinY;
        Proj->PaperMinY = TMaxY;

        Delta = TMaxY-TMinY; Size = Proj->P_YMIN-Proj->P_YMAX;
        YBody = 65535.0 * (Delta / Size);

        if( (Delta + 0.001) >= Size ) {
            YPot = 65535.0;
        }
        else {
            YPot = 65535.0 * ((Proj->P_YMIN - TMaxY) / (Size - Delta));
        }
        if( YPot > 65535.0 )    YPot = 65535.0;
        if( YBody > 65535.0 )   YBody = 65535.0;
    }

    ModifyProp( &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                Proj->MD.HorizInfo.Flags,
                (USHORT)XPot, Proj->MD.HorizInfo.VertPot,
                (USHORT)XBody, Proj->MD.HorizInfo.VertBody      );
    ModifyProp( &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                Proj->MD.VertInfo.Flags,
                Proj->MD.VertInfo.HorizPot, (USHORT)YPot,
                Proj->MD.VertInfo.HorizBody, (USHORT)YBody      );

    SaveEcho();
    vp_destroy( Proj->Paper );
    Proj->Paper = MakeVP( Proj, Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY );
    DisplayAll();
    DoCommand( REFRESH, 0, 0, 0 );
    RestoreEcho();
}


void FullZoom( void )
{
    Proj->PaperMinX = Proj->P_XMIN;
    Proj->PaperMinY = Proj->P_YMIN;
    Proj->PaperMaxX = Proj->P_XMAX;
    Proj->PaperMaxY = Proj->P_YMAX;
    SaveEcho();
    vp_destroy( Proj->Paper );
    Proj->Paper = MakeVP(       Proj,
                                        Proj->PaperMinX, Proj->PaperMinY,
                                        Proj->PaperMaxX, Proj->PaperMaxY );
    ModifyProp( &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                        Proj->MD.HorizInfo.Flags,
                        0x0000, 0x0000, 0xFFFF, 0xFFFF );
    ModifyProp( &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                        Proj->MD.VertInfo.Flags,
                        0x0000, 0x0000, 0xFFFF, 0xFFFF );
    DisplayAll();
    UnSelect( 0 );
    RestoreEcho();
}


void PattFill( void *Win, int Val )
{
    struct Window
        *MyWindow;

    MyWindow = Win;

    SetAfPt( MyWindow->RPort, Proj->MD.LineBits + LP_SIZE*Val, LP_FACT );
    SetAPen( MyWindow->RPort, FG_COLOR );
    SetBPen( MyWindow->RPort, BG_COLOR );
    SetDrMd( MyWindow->RPort, JAM2 );    BNDRYOFF( MyWindow->RPort );
}


void ColorFill( void *Win, int C, int M, int Y, int K )
{
    struct Window
        *MyWindow;
    static unsigned short __attribute__((chip))
        TempFill[8*DP_SIZE];
    unsigned char
        CMYK[4],
        t;

    MyWindow = Win;
    if( DoDither ) {
        MakeColor( C, M, Y, K, TempFill, 1, YMag == 2 );
        SetAfPt( MyWindow->RPort, TempFill, DP_FACT );
        SetAPen( MyWindow->RPort, 255 );  SetBPen( MyWindow->RPort, 0 );
        SetDrMd( MyWindow->RPort, JAM2 );  BNDRYOFF( MyWindow->RPort );
    }
    else {
        SetAfPt( MyWindow->RPort, FillPats[1], 3 );
        SetDrMd( MyWindow->RPort, JAM1 );
        CMYK[0] = C; CMYK[1] = M; CMYK[2] = Y; CMYK[3] = K;
        FindLineColors( &t, (unsigned char (*)[4])CMYK, 1 );
        SetAPen( MyWindow->RPort, t );
        BNDRYOFF( MyWindow->RPort );
    }
}


void UpdateColor( int Val )
{
    if( Val >= STATIC_RGB )     return;
    MakeColor(          Proj->ColorMap[Val][0],
                        Proj->ColorMap[Val][1],
                        Proj->ColorMap[Val][2],
                        Proj->ColorMap[Val][3],
                        (void *)(Proj->MD.FillBits + Depth*DP_SIZE*Val),
                        1, YMag - 1 );
}


void UpdatePat( Val )
int
    Val;
{
    MakeLine( Proj->LinePatts[Val], Proj->MD.LineBits + LP_SIZE*Val, 1 );
}


void ScreenTitle( char *Title )
{
    SetWindowTitles( Proj->MD.MyWindow, (char *)0, Title );
}


void ProjTitle( char *Title )
{
    SetWindowTitles( Proj->MD.MyWindow, Title, Copyright );
}


void ActivateProj( void )
{
    ActivateWindow( Proj->MD.MyWindow );
}


void WinRect( void *win, int x1, int y1, int x2,  int y2 )
{
    RectFill( ((struct Window *)win)->RPort, x1, y1, x2, y2 );
}


void ProjRect( int x1, int y1, int x2, int y2 )
{
    RectFill( Proj->MD.MyScreen, x1, y1, x2, y2 );
}


void ProjPixel( int X, int Y )
{
    WritePixel( Proj->MD.MyScreen, X, Y );
}


void WinFG( void *win )
{
    struct Window
        *MyWindow;

    MyWindow = win;
    SetAPen( MyWindow->RPort, FG_COLOR );
    SetDrMd( MyWindow->RPort, JAM1 );
    SetAfPt( MyWindow->RPort, FillPats[1], 3 );
}


void WinBG( void *win )
{
    struct Window
        *MyWindow;

    MyWindow = win;
    SetAPen( MyWindow->RPort, BG_COLOR );
    SetDrMd( MyWindow->RPort, JAM1 );
    SetAfPt( MyWindow->RPort, FillPats[1], 3 );
}


void WinN( void *win, int Pen )
{
    struct Window
        *MyWindow;

    MyWindow = win;
    SetAPen( MyWindow->RPort, Pen );
}


void Win0( void *win )
{
    struct Window
        *MyWindow;

    MyWindow = win;
    SetAPen( MyWindow->RPort, 0 );
    SetDrMd( MyWindow->RPort, JAM1 );
    SetAfPt( MyWindow->RPort, FillPats[1], 3 );
}


void FG_Fill( void )
{
    SetAfPt( Proj->MD.MyScreen, FillPats[1], 3 );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
    SetAPen( Proj->MD.MyScreen, FG_COLOR );
    BNDRYOFF( Proj->MD.MyScreen );
}


void BG_Fill( void )
{
    SetAfPt( Proj->MD.MyScreen, FillPats[1], 3 );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
    BNDRYOFF( Proj->MD.MyScreen );
    SetAPen( Proj->MD.MyScreen, BG_COLOR );
}


void Fill0( void )
{
    SetAfPt( Proj->MD.MyScreen, FillPats[1], 3 );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
    BNDRYOFF( Proj->MD.MyScreen );
    SetAPen( Proj->MD.MyScreen, 0 );
}


void WinFGLine( void *Win )
{
    SetAPen( ((struct Window *)Win)->RPort, FG_COLOR );
    SetDrMd( ((struct Window *)Win)->RPort, JAM1 );
}


void Foreground( void )
{
    SetAPen( Proj->MD.MyScreen, FG_COLOR );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
}


void Background( void )
{
    SetAPen( Proj->MD.MyScreen, BG_COLOR );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
}


void Color0( void )
{
    SetAPen( Proj->MD.MyScreen, 0 );
    SetDrMd( Proj->MD.MyScreen, JAM1 );
}


void InverseVid( void )
{
    SetAPen( Proj->MD.MyScreen, 1 );
    SetDrMd( Proj->MD.MyScreen, COMPLEMENT );
}


void WinLinePat( void *Win, long Pat )
{
    SetDrPt( ((struct Window *)Win)->RPort, Pat );
}


void SetLinePat( long Pat )
{
    SetDrPt( Proj->MD.MyScreen, Pat );
}


#define RULER_MIN       100

void ResizeWindow( void )
{
    if(         (Proj->MD.MyWindow->Width < RULER_MIN) ||
                (Proj->MD.MyWindow->Height < RULER_MIN)         ) {
        RulersOff( 0 );
    }

    Proj->DMaxX = Proj->MD.MyWindow->Width -
                        Proj->MD.MyWindow->BorderRight - 1;
    Proj->DMaxY = Proj->MD.MyWindow->Height -
                        Proj->MD.MyWindow->BorderBottom - 1;
}

void DrawDigit( int Which, float PX, float PY )
{
    static unsigned short __attribute__((chip))
        Tiny1Bits[5] = {0x2000, 0x2000, 0x2000, 0x2000, 0x2000 };
    static unsigned short __attribute__((chip))
        TinyNBits[5] = {0x8800, 0xC800, 0xA800, 0x9800, 0x8800 };
    static struct BitMap
        Tiny1, TinyN;
    static int
        BMInit = 0;
    int
        i;
    int16
        DX, DY;

    if( !BMInit ) {
        BMInit = 1;
        InitBitMap( &Tiny1, 4, 4, 5 );
        InitBitMap( &TinyN, 4, 5, 5 );
        for( i = 0; i < 4; i++ ) {
            Tiny1.Planes[i] = (PLANEPTR)Tiny1Bits;
            TinyN.Planes[i] = (PLANEPTR)TinyNBits;
        }
    }

    if(         Between( PX, Proj->PaperMinX, Proj->PaperMaxX) &&
                Between( PY, Proj->PaperMinY, Proj->PaperMaxY)          )
    {
        vp_vtog( Proj->Paper, PX, PY, &DX, &DY );
        if(     ((DX-2) >= Proj->DMinX) && ((DX+2) <= Proj->DMaxX) &&
                ((DY-2) >= Proj->DMinY) && ((DY+2) <= Proj->DMaxY)      )
        {
            switch( Which ) {
            case 0 :
                BltBitMapRastPort(      &Tiny1, 0, 0,
                                        Proj->MD.MyScreen, DX + 3, DY + 3,
                                        4, 5, 0x60 );
                break;
            case 1 :
                BltBitMapRastPort(      &TinyN, 0, 0,
                                        Proj->MD.MyScreen, DX + 3, DY + 3,
                                        5, 5, 0x60 );
                break;
            }
        }
    }
}


void DrawCross( float PX, float PY )
{
    int16
        DX, DY;

    if(         Between( PX, Proj->PaperMinX, Proj->PaperMaxX) &&
                Between( PY, Proj->PaperMinY, Proj->PaperMaxY)          )
    {
        vp_vtog( Proj->Paper, PX, PY, &DX, &DY );
        if(     ((DX-2) >= Proj->DMinX) && ((DX+2) <= Proj->DMaxX) &&
                ((DY-2) >= Proj->DMinY) && ((DY+2) <= Proj->DMaxY)      )
        {
            SetAPen( Proj->MD.MyScreen, 255 );
            SetDrMd( Proj->MD.MyScreen, COMPLEMENT );
            Move( Proj->MD.MyScreen, DX - 2, DY - 2 );
            Draw( Proj->MD.MyScreen, DX + 2, DY + 2 );
            Move( Proj->MD.MyScreen, DX + 2, DY - 2 );
            Draw( Proj->MD.MyScreen, DX - 2, DY + 2 );
            SetAPen( Proj->MD.MyScreen, BG_COLOR );
            SetDrMd( Proj->MD.MyScreen, JAM1 );
        }
    }
}


void DrawPoint( float PX, float PY )
{
    int16
        DX, DY;

    if(         Between( PX, Proj->PaperMinX, Proj->PaperMaxX) &&
                Between( PY, Proj->PaperMinY, Proj->PaperMaxY)          )
    {
        vp_vtog( Proj->Paper, PX, PY, &DX, &DY );
        if(     ((DX-2) >= Proj->DMinX) && ((DX+2) <= Proj->DMaxX) &&
                ((DY-2) >= Proj->DMinY) && ((DY+2) <= Proj->DMaxY)      )
        {
            RectFill( Proj->MD.MyScreen, DX - 2, DY - 2, DX + 2, DY + 2 );
        }
    }
}


void DoSlideMenu( int Which )
{
    int
        Changed;
    long
        Pot;
    float
        Size,
        Delta;

    if( !Proj ) return;

    if( CurrGadget == VM_INZOOM ) {
        DoCommand( CANCEL, 0, 0, VM_INZOOM );
    }

    Changed = 0;
    switch( Which ) {
        case SM_LEFT :
            Changed = 1;
            if(         (Proj->MD.HorizInfo.HorizPot & 0xFFFF)  >=
                        Proj->MD.HorizInfo.HorizBody )
            {
                ModifyProp(     &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.HorizInfo.Flags,
                                (Proj->MD.HorizInfo.HorizPot & 0xFFFF)
                                        - Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertPot,
                                Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertBody     );
            }
            else {
                ModifyProp(     &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.HorizInfo.Flags,
                                0x0000, Proj->MD.HorizInfo.VertPot,
                                Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertBody );
            }
            goto CalcHoriz;

        case SM_RIGHT :
            Changed = 1;
            if(         (Proj->MD.HorizInfo.HorizPot&0xFFFF) <=
                        (0xFFFFL - Proj->MD.HorizInfo.HorizBody) )
            {
                ModifyProp(     &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.HorizInfo.Flags,
                                (Proj->MD.HorizInfo.HorizPot & 0xFFFF)
                                        + Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertPot,
                                Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertBody     );
            }
            else {
                ModifyProp(     &Proj->MD.HorizGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.HorizInfo.Flags,
                                0xFFFF, Proj->MD.HorizInfo.VertPot,
                                Proj->MD.HorizInfo.HorizBody,
                                Proj->MD.HorizInfo.VertBody );
            }
            goto CalcHoriz;

        case SM_UP :
            Changed = 1;
            if(         (Proj->MD.VertInfo.VertPot & 0xFFFF) >=
                        Proj->MD.VertInfo.VertBody )
            {
                ModifyProp(     &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.VertInfo.Flags,
                                Proj->MD.VertInfo.HorizPot,
                                (Proj->MD.VertInfo.VertPot & 0xFFFF)
                                        - Proj->MD.VertInfo.VertBody,
                                Proj->MD.VertInfo.HorizBody,
                                Proj->MD.VertInfo.VertBody      );
            }
            else {
                ModifyProp(     &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.VertInfo.Flags,
                                Proj->MD.VertInfo.HorizPot, 0x0000,
                                Proj->MD.VertInfo.HorizBody,
                                Proj->MD.VertInfo.VertBody );
            }
            goto CalcVert;

        case SM_DOWN :
            Changed = 1;
            if(         (Proj->MD.VertInfo.VertPot&0xFFFF) <=
                        (0xFFFF - Proj->MD.VertInfo.VertBody) )
            {
                ModifyProp(     &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.VertInfo.Flags,
                                Proj->MD.VertInfo.HorizPot,
                                (Proj->MD.VertInfo.VertPot & 0xFFFF)
                                        + Proj->MD.VertInfo.VertBody,
                                Proj->MD.VertInfo.HorizBody,
                                Proj->MD.VertInfo.VertBody      );
            }
            else {
                ModifyProp(     &Proj->MD.VertGadget, Proj->MD.MyWindow, NULL,
                                Proj->MD.VertInfo.Flags,
                                Proj->MD.VertInfo.HorizPot, 0xFFFF,
                                Proj->MD.VertInfo.HorizBody,
                                Proj->MD.VertInfo.VertBody );
            }
            goto CalcVert;

        case SM_HORIZ :
            Changed = 1;
CalcHoriz :
            Pot = Proj->MD.HorizInfo.HorizPot & 0xFFFF;
            if( Proj->PaperMinX < Proj->PaperMaxX ) {
                Delta = Proj->PaperMaxX - Proj->PaperMinX;
                Size = Proj->P_XMAX - Proj->P_XMIN;
                Proj->PaperMinX = Proj->P_XMIN + (Pot*(Size-Delta)/65535.0);
                Proj->PaperMaxX = Proj->PaperMinX + Delta;
            }
            else {
                Delta = Proj->PaperMinX - Proj->PaperMaxX;
                Size = Proj->P_XMIN - Proj->P_XMAX;
                Proj->PaperMinX = Proj->P_XMIN - (Pot*(Size-Delta)/65535.0);
                Proj->PaperMaxX = Proj->PaperMinX - Delta;
            }
            break;

        case SM_VERT :
            Changed = 1;
CalcVert :
            Pot = Proj->MD.VertInfo.VertPot & 0xFFFF;
            if( Proj->PaperMinY < Proj->PaperMaxY ) {
                Delta = Proj->PaperMaxY - Proj->PaperMinY;
                Size = Proj->P_YMAX - Proj->P_YMIN;
                Proj->PaperMinY = Proj->P_YMIN + (Pot*(Size-Delta)/65535.0);
                Proj->PaperMaxY = Proj->PaperMinY + Delta;
            }
            else {
                Delta = Proj->PaperMinY - Proj->PaperMaxY;
                Size = Proj->P_YMIN - Proj->P_YMAX;
                Proj->PaperMinY = Proj->P_YMIN - (Pot*(Size-Delta)/65535.0);
                Proj->PaperMaxY = Proj->PaperMinY - Delta;
            }
            break;

    }

    if( Changed ) {
        SaveEcho();
        vp_destroy( Proj->Paper );
        Proj->Paper = MakeVP(   Proj,
                                Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY );
        DisplayAll();
        UnSelect( 0 );
        RestoreEcho();
        DoCommand( REFRESH, 0, 0, CurrGadget );
    }
}

#include "about.h"

void DrawAbout( int Event,
                ReqGadget *GList, int which,
                int x, int y )
{
    struct Window
        *Win;
    struct Image
        Img;
    static int
        AboutInit = 0;

    if (!AboutInit) {
        int size = (about_W * about_H + 15) / 16;
        unsigned short *bits = about_bits;
        while (size--) {
            *bits++ ^= 0xFFFF;
        }
        AboutInit = 1;
    }

    Win = GetGadWin( GList );
    Img.LeftEdge = Img.TopEdge = 0;
    Img.Width = about_W;
    Img.Height = about_H;
    Img.Depth = 1;
    Img.ImageData = about_bits;
    Img.PlanePick = 1;
    Img.PlaneOnOff = 0;
    Img.NextImage = 0;
    DrawImage( Win->RPort, &Img, 6, MyIntScr->BarHeight + YMag );

    ModifyGad( GList, 1 );
    ModifyGad( GList, 2 );
    ModifyGad( GList, 3 );
}

static unsigned short __attribute__((chip))
    TinyBits1[17][5] = {
        { 0x0000, 0x6000, 0x6000, 0x6000, 0x0000 },     /* 0 */
        { 0xD000, 0xD000, 0xD000, 0xD000, 0xD000 },     /* 1 */
        { 0x0000, 0xE000, 0x0000, 0x7000, 0x0000 },     /* 2 */
        { 0x0000, 0xE000, 0x0000, 0xE000, 0x0000 },     /* 3 */
        { 0x6000, 0x6000, 0x0000, 0xE000, 0xE000 },     /* 4 */
        { 0x0000, 0x7000, 0x0000, 0xE000, 0x0000 },     /* 5 */
        { 0x0000, 0x7000, 0x0000, 0x6000, 0x0000 },     /* 6 */
        { 0x0000, 0xE000, 0xE000, 0xE000, 0xE000 },     /* 7 */
        { 0x0000, 0x6000, 0x0000, 0x6000, 0x0000 },     /* 8 */
        { 0x0000, 0x6000, 0x0000, 0xE000, 0xE000 },     /* 9 */
        { 0x7000, 0x7000, 0x5000, 0x5000, 0xA800 },     /* W */
        { 0xF000, 0x0000, 0xF000, 0x0000, 0xF000 },     /* = */
        { 0x7000, 0xA800, 0xD800, 0xA800, 0x7000 },     /* X */
        { 0x7000, 0xA800, 0xD800, 0xD800, 0xD800 },     /* Y */
        { 0xF000, 0xB000, 0xF000, 0xB000, 0xF000 },     /* : */
        { 0xF000, 0xF000, 0xF000, 0xF000, 0xB000 },     /* . */
        { 0xF000, 0xF000, 0x0000, 0xF000, 0xF000 },     /* - */
    };
static unsigned short __attribute__((chip))
    TinyBits2[17][10];

static struct Image
    TinyFont1[17] = {
        { 0, 0, 4, 5, 1, TinyBits1[0], 1, 0, 0 },       /* 0 */
        { 0, 0, 4, 5, 1, TinyBits1[1], 1, 0, 0 },       /* 1 */
        { 0, 0, 4, 5, 1, TinyBits1[2], 1, 0, 0 },       /* 2 */
        { 0, 0, 4, 5, 1, TinyBits1[3], 1, 0, 0 },       /* 3 */
        { 0, 0, 4, 5, 1, TinyBits1[4], 1, 0, 0 },       /* 4 */
        { 0, 0, 4, 5, 1, TinyBits1[5], 1, 0, 0 },       /* 5 */
        { 0, 0, 4, 5, 1, TinyBits1[6], 1, 0, 0 },       /* 6 */
        { 0, 0, 4, 5, 1, TinyBits1[7], 1, 0, 0 },       /* 7 */
        { 0, 0, 4, 5, 1, TinyBits1[8], 1, 0, 0 },       /* 8 */
        { 0, 0, 4, 5, 1, TinyBits1[9], 1, 0, 0 },       /* 9 */
        { 0, 0, 5, 5, 1, TinyBits1[10], 1, 0, 0 },      /* W */
        { 0, 0, 4, 5, 1, TinyBits1[11], 1, 0, 0 },      /* = */
        { 0, 0, 5, 5, 1, TinyBits1[12], 1, 0, 0 },      /* X */
        { 0, 0, 5, 5, 1, TinyBits1[13], 1, 0, 0 },      /* Y */
        { 0, 0, 4, 5, 1, TinyBits1[14], 1, 0, 0 },      /* : */
        { 0, 0, 4, 5, 1, TinyBits1[15], 1, 0, 0 },      /* . */
        { 0, 0, 4, 5, 1, TinyBits1[16], 1, 0, 0 },      /* - */
    },
    TinyFont2[17] = {
        { 0, 0, 4, 10, 1, TinyBits2[0], 1, 0, 0 },      /* 0 */
        { 0, 0, 4, 10, 1, TinyBits2[1], 1, 0, 0 },      /* 1 */
        { 0, 0, 4, 10, 1, TinyBits2[2], 1, 0, 0 },      /* 2 */
        { 0, 0, 4, 10, 1, TinyBits2[3], 1, 0, 0 },      /* 3 */
        { 0, 0, 4, 10, 1, TinyBits2[4], 1, 0, 0 },      /* 4 */
        { 0, 0, 4, 10, 1, TinyBits2[5], 1, 0, 0 },      /* 5 */
        { 0, 0, 4, 10, 1, TinyBits2[6], 1, 0, 0 },      /* 6 */
        { 0, 0, 4, 10, 1, TinyBits2[7], 1, 0, 0 },      /* 7 */
        { 0, 0, 4, 10, 1, TinyBits2[8], 1, 0, 0 },      /* 8 */
        { 0, 0, 4, 10, 1, TinyBits2[9], 1, 0, 0 },      /* 9 */
        { 0, 0, 5, 10, 1, TinyBits2[10], 1, 0, 0 },     /* W */
        { 0, 0, 4, 10, 1, TinyBits2[11], 1, 0, 0 },     /* = */
        { 0, 0, 5, 10, 1, TinyBits2[12], 1, 0, 0 },     /* X */
        { 0, 0, 5, 10, 1, TinyBits2[13], 1, 0, 0 },     /* Y */
        { 0, 0, 4, 10, 1, TinyBits2[14], 1, 0, 0 },     /* : */
        { 0, 0, 4, 10, 1, TinyBits2[15], 1, 0, 0 },     /* . */
        { 0, 0, 4, 10, 1, TinyBits2[16], 1, 0, 0 },     /* - */
    };
static int
    TF2_Init = 0;

void TinyWinText( void *W, int X, int Y, char *Str )
{
    static char
        CharSet[] = "0123456789W=XY:.-";
    char
        *Ch, *strchr();
    int
        i, j;
    struct RastPort
        *RPort;

    if( !TF2_Init ) {
        TF2_Init = 1;
        for( i = 0; i < 17; i++ ) {
            for( j = 0; j < 5; j++ ) {
                if (TinyFont1[i].Width == 5) {
                    TinyFont1[i].ImageData[j] ^= 0xF800;
                }
                else {
                    TinyFont1[i].ImageData[j] ^= 0xF000;
                }
                TinyFont2[i].ImageData[2*j  ] = TinyFont1[i].ImageData[j];
                TinyFont2[i].ImageData[2*j+1] = TinyFont1[i].ImageData[j];
            }
        }
    }

    if( !W )    return;
    RPort = ((struct Window *)W)->RPort;

    Str[11] = 0;

    /* Strip trailing zeros from decimal text */
    Ch = strchr( Str, '.' );
    if( Ch ) {
        for( i = strlen(Ch) - 1; i > 0; i-- ) {
            if( Ch[i] != '0' )  break;
            Ch[i] = ' ';
        }
    }

    SetAfPt( RPort, FillPats[1], 3 );
    SetDrMd( RPort, JAM1 );
    BNDRYOFF( RPort );
    SetAPen( RPort, 0 );

    for( ; *Str; Str++ ) {
        Ch = strchr( CharSet, *Str );
        if( Ch ) {
            i = Ch - CharSet;
            if( YMag == 1 ) {
                WinBitmap( W, X, Y,
                            TinyFont1[i].ImageData,
                            TinyFont1[i].Width, TinyFont1[i].Height,
                            FG_COLOR, 0 );
            }
            else {
                WinBitmap( W, X, Y,
                            TinyFont2[i].ImageData,
                            TinyFont2[i].Width, TinyFont2[i].Height,
                            FG_COLOR, 0 );
            }
        }
        else {
            RectFill( RPort, X, Y, X+4, Y+YMag*5 );
        }
        X += 5;
    }
}


void TinyProjText( int X, int Y, char *Str )
{
    TinyWinText( (void *)Proj->MD.MyWindow, X, Y, Str );
}


/*** EOF machdep.c ***/
