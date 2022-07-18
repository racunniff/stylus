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

#define MAX_POLY        128

static short
    Poly[2*MAX_POLY];
static int
    CursX0, CursY0,     /* Cursor parameter */
    CursType,           /* Cursor type */
    CursX, CursY,       /* Current cursor position */
    ActiveTool = -1,
    NumPoly = 0,
    ToolX1, ToolY1, ToolX2, ToolY2;

static void RastToScreen( int *x, int *y )
{
    *x -= PicX;
    if( XZoom < 0 )     *x /= -XZoom;
    else                *x *= XZoom;
    *x += DisplayLeft;
    *y -= PicY;
    if( YZoom < 0 )     *y /= -YZoom;
    else                *y *= YZoom;
    *y += DisplayTop;
    if( *x < DisplayLeft )      *x = DisplayLeft;
    if( *y < DisplayTop )       *y = DisplayTop;
    if( *x >= Win->Width )      *x = Win->Width - 1;
    if( *y >= Win->Height )     *y = Win->Height - 1;
}


static void ScreenToRast( int *x, int *y )
{
    *x -= DisplayLeft;
    if( XZoom < 0 )     *x *= -XZoom;
    else                *x /= XZoom;
    *x += PicX;
    *y -= DisplayTop;
    if( YZoom < 0 )     *y *= -YZoom;
    else                *y /= YZoom;
    *y += PicY;
    if( *x < 0 )                *x = 0;
    if( *y < 0 )                *y = 0;
    if( *x >= Img->Width )      *x = Img->Width - 1;
    if( *y >= Img->Height )     *y = Img->Height - 1;
}


/* Cursor stuff */
static void DrawCursor( void )
{
    int
        x1, y1,
        x2, y2;

    switch( CursType ) {
    case CURS_NONE :
        break;
    case CURS_CROSS :
        x1 = CursX;     y1 = CursY;
        RastToScreen( &x1, &y1 );
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        Move( Win->RPort, x1, DisplayTop );
        Draw( Win->RPort, x1, Win->Height - 1 );
        Move( Win->RPort, DisplayLeft, y1 );
        Draw( Win->RPort, Win->Width - 1, y1 );
        SetDrMd( Win->RPort, JAM1 );
        break;
    case CURS_RECT :
        x1 = CursX;     y1 = CursY;
        x2 = CursX0;    y2 = CursY0;
        RastToScreen( &x1, &y1 );
        RastToScreen( &x2, &y2 );
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        Move( Win->RPort, x1, y1 );
        Draw( Win->RPort, x2, y1 );
        Draw( Win->RPort, x2, y2 );
        Draw( Win->RPort, x1, y2 );
        Draw( Win->RPort, x1, y1 );
        SetDrMd( Win->RPort, JAM1 );
        break;
    case CURS_BOX :
        x1 = CursX - CursX0 / 2;
        y1 = CursY - CursY0 / 2;
        x2 = CursX + CursX0 / 2;
        y2 = CursY + CursY0 / 2;
        RastToScreen( &x1, &y1 );
        RastToScreen( &x2, &y2 );
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        Move( Win->RPort, x1, y1 );
        Draw( Win->RPort, x2, y1 );
        Draw( Win->RPort, x2, y2 );
        Draw( Win->RPort, x1, y2 );
        Draw( Win->RPort, x1, y1 );
        SetDrMd( Win->RPort, JAM1 );
        break;
    case CURS_PAINT :
        x1 = CursX - PaintSize / 2;
        y1 = CursY - PaintSize / 2;
        x2 = CursX + PaintSize / 2;
        y2 = CursY + PaintSize / 2;
        RastToScreen( &x1, &y1 );
        RastToScreen( &x2, &y2 );
        if( XZoom > 0 ) x2 += XZoom - 1;
        if( YZoom > 0 ) y2 += YZoom - 1;
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        RectFill( Win->RPort, x1, y1, x2, y2 );
        SetDrMd( Win->RPort, JAM1 );
        break;
    case CURS_LINE :
        x1 = CursX;     y1 = CursY;
        x2 = CursX0;    y2 = CursY0;
        RastToScreen( &x1, &y1 );
        RastToScreen( &x2, &y2 );
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        Move( Win->RPort, x1, y1 );
        Draw( Win->RPort, x2, y2 );
        SetDrMd( Win->RPort, JAM1 );
        break;
    }
}


int PaintCursor( int Type )
{
    int
        res;

    if( !Img )  return 0;

    /* Erase the old cursor */
    res = CursType;
    DrawCursor();

    /* Draw the new cursor */
    CursType = Type;
    DrawCursor();

    /* Return the old cursor */
    return res;
}

int PaintZoom( void )
{
    /* Initialize the width/height */
    if( XZoom < 0 ) {
        CursX0 = (Win->Width - DisplayLeft) * -XZoom / 2;
    }
    else {
        CursX0 = (Win->Width - DisplayLeft) / (2*XZoom);
    }
    if( YZoom < 0 ) {
        CursY0 = (Win->Height - DisplayTop) * -YZoom / 2;
    }
    else {
        CursY0 = (Win->Height - DisplayTop) / (2*YZoom);
    }

    if( (CursX0 >= Img->Width) && (CursY0 >= Img->Height) ) {
        /* Zoom in without prompting... */
        return 0;
    }

    /* Initialize the position */
    CursX = Win->Width / 2;
    CursY = Win->Height / 2;

    /* Set the cursor */
    CursType = CURS_BOX;
    DrawCursor();
    return 1;
}

/* Painting stuff */
static void DoRect( int x, int y )
{
    int
        t,
        tx1, ty1,
        tx2, ty2;

    if( (x != ToolX2) || (y != ToolY2) ) {
        SetAPen( Win->RPort, 255 );
        SetDrMd( Win->RPort, COMPLEMENT );
        if( (ToolX2 >= 0) && (ToolY2 >= 0) ) {
            /* Unhighlight the old rectangle */
            tx1 = ToolX1; ty1 = ToolY1;
            tx2 = ToolX2; ty2 = ToolY2;
            if( tx1 > tx2 ) { t = tx1; tx1 = tx2; tx2 = t; }
            if( ty1 > ty2 ) { t = ty1; ty1 = ty2; ty2 = t; }
            tx2++; ty2++;
            RastToScreen( &tx1, &ty1 );
            RastToScreen( &tx2, &ty2 );
            if( (tx1 < tx2) && (ty1 < ty2) ) {
                RectFill( Win->RPort, tx1, ty1, tx2-1, ty2-1 );
            }
        }

        if( (x >= 0) && (y >= 0) ) {
            ToolX2 = x; ToolY2 = y;
            /* Highlight the current rectangle */
            tx1 = ToolX1; ty1 = ToolY1;
            tx2 = ToolX2; ty2 = ToolY2;
            if( tx1 > tx2 ) { t = tx1; tx1 = tx2; tx2 = t; }
            if( ty1 > ty2 ) { t = ty1; ty1 = ty2; ty2 = t; }
            tx2++; ty2++;
            RastToScreen( &tx1, &ty1 );
            RastToScreen( &tx2, &ty2 );
            if( (tx1 < tx2) && (ty1 < ty2) ) {
                RectFill( Win->RPort, tx1, ty1, tx2-1, ty2-1 );
            }
        }
        SetDrMd( Win->RPort, JAM1 );
    }
}


static void DoPaint( int x, int y )
{
    unsigned char
        *Row;
    int
        i, j,
        tx1, ty1, tx2, ty2;

    ImageSaved = 0;

    if( (x != ToolX1) || (y != ToolY1) ) {
        ToolX1 = x; ToolY1 = y;
        tx1 = x - PaintSize / 2;
        ty1 = y - PaintSize / 2;
        tx2 = tx1 + PaintSize;
        ty2 = ty1 + PaintSize;
        if( tx1 < 0 )           tx1 = 0;
        if( ty1 < 0 )           ty1 = 0;
        if( tx2 > Img->Width )  tx2 = Img->Width;
        if( ty2 > Img->Height ) ty2 = Img->Height;

        /* Put the stuff in the image */
        for( i = ty1; i < ty2; i++ ) {
            Row = GetRow( Img->Data0, i );
            if( !Row )  break;
            if( Img->ImageType == IMG_BILEVEL ) {
                /* TBD: Speed this up... */
                if( PaintColor0 ) {
                    for( j = tx1; j < tx2; j++ ) {
                        SETBIT(Row,j);
                    }
                }
                else {
                    for( j = tx1; j < tx2; j++ ) {
                        CLRBIT(Row,j);
                    }
                }
            }
            else {
                for( j = tx1; j < tx2; j++ ) {
                    Row[j] = PaintColor0;
                }
            }
            PutRow( Img->Data0, i );
            if( Img->ImageType == IMG_RGB ) {
                Row = GetRow( Img->Data1, i );
                if( !Row )      break;
                for( j = tx1; j < tx2; j++ ) {
                    Row[j] = PaintColor1;
                }
                PutRow( Img->Data1, i );

                Row = GetRow( Img->Data2, i );
                if( !Row )      break;
                for( j = tx1; j < tx2; j++ ) {
                    Row[j] = PaintColor2;
                }
                PutRow( Img->Data2, i );
            }
        }

        /* Put the stuff on the screen */
        if( Img->ImageType == IMG_RGB ) {
            SetAfPt( Win->RPort, FillPats[0], -3 );
        }
        else {
            SetAfPt( Win->RPort, FillPats[PaintColor0], -3 );
        }

        SetAPen( Win->RPort, 255 );
        SetBPen( Win->RPort, 0 );
        SetDrMd( Win->RPort, JAM2 );

        RastToScreen( &tx1, &ty1 );
        RastToScreen( &tx2, &ty2 );
        if( (tx1 < tx2) && (ty1 < ty2) ) {
            RectFill( Win->RPort, tx1, ty1, tx2-1, ty2-1 );
        }
        SetAfPt( Win->RPort, 0, 0 );
    }
}

static void HilitePoly( void )
{
    int
        i, x, y, px, py;

    /* Erase the old polygon */
    SetAPen( Win->RPort, 255 );
    SetDrMd( Win->RPort, COMPLEMENT );
    px = Poly[0];       py = Poly[1];
    RastToScreen( &px, &py );
    for( i = 1; i < NumPoly; i++ ) {
        x = Poly[2*i]; y = Poly[2*i+1];
        RastToScreen( &x, &y );
        Move( Win->RPort, x, y );
        Draw( Win->RPort, px, py );
        px = x; py = y;
    }
    SetDrMd( Win->RPort, JAM1 );
}

void PaintRefresh( void )
{
    switch( PaintCmd ) {
    case PAINT_POLYGON :
        HilitePoly();
        break;
    }
}


void PaintClick( int x, int y )
{
    int
        dx, dy,
        i,
        x1, y1, x2, y2,
        w, h;

    ScreenToRast( &x, &y );
    switch( PaintCmd ) {
    case PAINT_RECT :
        ToolX1 = x;
        ToolY1 = y;
        ToolX2 = -1;
        ToolY2 = -1;
        ActiveTool = PaintCmd;
        DoRect( x, y );
        break;
    case PAINT_BRUSH :
        UndoEnabled = OpenUndo();
        if( UndoEnabled ) {
            if( XZoom < 0 )     w = DisplayWidth * -XZoom;
            else                w = DisplayWidth / XZoom;
            if( YZoom < 0 )     h = DisplayHeight * -YZoom;
            else                h = DisplayHeight / YZoom;
            w += PicX - 1; h += PicY - 1;
            if( w >= Img->Width )       w = Img->Width - 1;
            if( h >= Img->Height )      h = Img->Height - 1;
            SaveUndo( PicX, PicY, w - PicX + 1, h - PicY + 1 );
        }
        ToolX1 = -1;
        ToolY1 = -1;
        PaintCursor( CURS_NONE );
        ActiveTool = PaintCmd;
        DoPaint( x, y );
        break;
    case PAINT_FLOOD :
        DoArea( Img, x, y );
        break;
    case PAINT_BOUNDS :
        CursX0 = CursX = x;
        CursY0 = CursY = y;
        (void)PaintCursor( CURS_RECT );
        ActiveTool = PaintCmd;
        break;
    case PAINT_LINE :
        CursX0 = CursX = x;
        CursY0 = CursY = y;
        CursType = CURS_LINE;
        DrawCursor();
        ActiveTool = PaintCmd;
        break;
    case PAINT_POLYGON :
        if( NumPoly >= 3 ) {
            dx = Poly[0] - x;   dy = Poly[1] - y;
            if( dx < 0 )        dx = -dx;
            if( dy < 0 )        dy = -dy;
            if( (dx < 3) && (dy < 3) ) {
                /* All done! */
Done :
                /* Remove polygon hilite */
                PaintRefresh();

                /* Remove the cursor */
                DrawCursor();
                CursType = CURS_NONE;

                UndoEnabled = OpenUndo();
                if( UndoEnabled ) {
                    x1 = x2 = Poly[0];
                    y1 = y2 = Poly[1];
                    for( i = 1; i < NumPoly; i++ ) {
                        if( Poly[2*i  ] < x1 )  x1 = Poly[2*i  ];
                        if( Poly[2*i+1] < y1 )  y1 = Poly[2*i+1];
                        if( Poly[2*i  ] > x2 )  x2 = Poly[2*i  ];
                        if( Poly[2*i+1] > y2 )  y2 = Poly[2*i+1];
                    }
                    SaveUndo( x1, y1, x2 - x1 + 1, y2 - y1 + 1 );
                }
                /* Fill the polygon */
                DrawPoly( Poly, NumPoly );
                NumPoly = 0;
                return;
            }
        }
        Poly[2*NumPoly  ] = CursX0 = CursX = x;
        Poly[2*NumPoly+1] = CursY0 = CursY = y;
        NumPoly++;
        if( NumPoly >= MAX_POLY )       goto Done;

        CursType = CURS_LINE;
        DrawCursor();
        ActiveTool = PaintCmd;
        break;
    }
}


void PaintMove( int x, int y )
{
    ScreenToRast( &x, &y );
    if( (x != CursX) || (y != CursY) ) {
        /* Erase old cursor */
        DrawCursor();

        /* Draw new cursor */
        CursX = x;      CursY = y;
        DrawCursor();
    }

    switch( ActiveTool ) {
    case PAINT_RECT :   DoRect( x, y );         break;
    case PAINT_BRUSH :  DoPaint( x, y );        break;
    }
}


void PaintRelease( int x, int y )
{
    static long
        Rect[] = {CMD_RECT,0,0,0,0},
        Line[] = {CMD_LINE,0,0,0,0},
        Crop[] = {CMD_CROP,0,0,0,0};
    int
        t;

    ScreenToRast( &x, &y );

    switch( ActiveTool ) {
    case PAINT_RECT :
        DoRect( x, y );
        DoRect( -1, -1 );
        if( ToolY1 > ToolY2 )   { t = ToolY1; ToolY1 = ToolY2; ToolY2 = t; }
        if( ToolX1 > ToolX2 )   { t = ToolX1; ToolX1 = ToolX2; ToolX2 = t; }
        Rect[1] = ToolX1;       Rect[2] = ToolY1;
        Rect[3] = ToolX2;       Rect[4] = ToolY2;
        (void)Interp( 5, Rect );
        break;

    case PAINT_BRUSH :
        DoPaint( x, y );
        PaintCursor( CURS_PAINT );
        break;

    case PAINT_BOUNDS :
        /* Erase old cursor */
        DrawCursor();
        CursType = CURS_CROSS;

        /* Now, crop the picture */
        if( CursX0 < x ) {
            Crop[1] = CursX0;   Crop[3] = x - CursX0;
        }
        else {
            Crop[1] = x;        Crop[3] = CursX0 - x;
        }
        if( CursY0 < y ) {
            Crop[2] = CursY0;   Crop[4] = y - CursY0;
        }
        else {
            Crop[2] = y;        Crop[4] = CursY0 - y;
        }
        if( Crop[3] && Crop[4] ) {
            (void)Interp( 5, Crop );
            NeedRefresh = 1;
            AllDone();
        }
        else {
            DrawCursor();
        }
        break;

    case PAINT_LINE :
        /* Erase old cursor */
        DrawCursor();
        CursType = CURS_NONE;
        Line[1] = CursX0;       Line[2] = CursY0;
        Line[3] = x;            Line[4] = y;
        (void)Interp( 5, Line );
        break;
    }

    ActiveTool = -1;
}


void PaintCancel( int HardCancel )
{
    switch( ActiveTool ) {
    case PAINT_BOUNDS :
        if( HardCancel ) {
            DrawCursor();
            if( HardCancel < 0 ) {
                CursType = CURS_CROSS;
                DrawCursor();
            }
            else {
                CursType = CURS_NONE;
            }
            ActiveTool = -1;
        }
        return;
    case PAINT_RECT :
        DoRect( -1, -1 );
        break;
    }

    if( NumPoly ) {
        HilitePoly();
    }
    NumPoly = 0;

    if( (HardCancel > 0) || (PaintCmd != PAINT_BOUNDS) ) {
        DrawCursor();
        CursType = CURS_NONE;
        ActiveTool = -1;
    }
}


void ScreenScanline( int Y, int X1, int X2 )
{
    int
        tx1, ty1, tx2, ty2, w, h;

    if( XZoom < 0 ) {
        w = PicX + (Win->Width - DisplayLeft) * -XZoom;
    }
    else {
        w = PicX + (Win->Width - DisplayLeft) / XZoom;
    }
    if( YZoom < 0 ) {
        h = PicY + (Win->Height - DisplayTop) * -YZoom;
    }
    else {
        h = PicY + (Win->Height - DisplayTop) / YZoom;
    }
    if( (X2 < PicX) || (X1 >= w) )      return;
    if( (Y < PicY) || (Y >= h) )        return;

    if( X1 < PicX )     X1 = PicX;
    if( X2 >= w )       X2 = w - 1;

    tx1 = X1;   ty1 = Y;
    tx2 = X2+1; ty2 = Y+1;

    RastToScreen( &tx1, &ty1 );
    RastToScreen( &tx2, &ty2 );

    if( (tx1 >= tx2) || (ty1 >= ty2) )  return;

    if( Img->ImageType == IMG_RGB ) {
        SetAfPt( Win->RPort, FillPats[0], -3 );
    }
    else {
        SetAfPt( Win->RPort, FillPats[PaintColor0], -3 );
    }

    SetAPen( Win->RPort, 255 );
    SetBPen( Win->RPort, 0 );
    SetDrMd( Win->RPort, JAM2 );

    RectFill( Win->RPort, tx1, ty1, tx2-1, ty2-1 );
    SetAfPt( Win->RPort, 0, 0 );
}


#define G_PALETTE       1
#define G_CNAME         2
#define G_SWATCH        3
#define G_EDIT          6
#define G_NUM           7

static int
    IsMono,
    NumX, NumY,
    CellW, CellH,
    NumColor,
    CurrColor;

void CB( int Event, ReqGadget *GList, int Which, int x, int y )
{
    int
        i, w, h,
        r, c,
        x1, y1, x2, y2;
    struct Window
        *Win;

    Win = GetGadWin( GList );

    switch( Event ) {
    case C_REDRAW :
        /* We do this so that the colors look OK */
        RestorePalette();

        SetAPen( Win->RPort, 255 );
        SetBPen( Win->RPort, 0 );
        SetDrMd( Win->RPort, JAM2 );

        /* Fill the color swatches */
        x = GList[G_PALETTE].ALeft; y = GList[G_PALETTE].ATop;
        w = GList[G_PALETTE].AWidth; h = GList[G_PALETTE].AHeight;
        CellW = w / NumX; CellH = h / NumY;

        for( i = 0; i < NumColor; i++ ) {
            r = i / NumX; c = i % NumX;
            x1 = x + c*CellW;
            y1 = y + r*CellH;
            x2 = x + (c+1)*CellW - 1;
            y2 = y + (r+1)*CellH  - 1;
            SetAfPt( Win->RPort, FillPats[i], -3 );
            RectFill( Win->RPort, x1, y1, x2, y2 );
        }

        /* Fill the current color swatch */
        x1 = GList[G_SWATCH].ALeft;
        y1 = GList[G_SWATCH].ATop;
        x2 = x1 + GList[G_SWATCH].AWidth - 1;
        y2 = y1 + GList[G_SWATCH].AHeight - 1;
        SetAfPt( Win->RPort, FillPats[CurrColor], -3 );
        RectFill( Win->RPort, x1, y1, x2, y2 );

        SetAfPt( Win->RPort, 0, 0 );

        /* Set the label */
        if( IsMono ) {
            sprintf( GList[G_CNAME].Label, "Grey %d", CurrColor );
        }
        else {
            sprintf( GList[G_CNAME].Label, "Color %d", CurrColor );
        }
        ModifyGad( GList, G_CNAME );
        break;

    case C_RELEASE :
        switch( Which ) {
        case G_PALETTE :
            x -= GList[G_PALETTE].ALeft;
            y -= GList[G_PALETTE].ATop;
            r = y / CellH; c = x / CellW;
            i = NumX * r + c;
            if( i < NumColor ) {
                CurrColor = i;
                x1 = GList[G_SWATCH].ALeft;
                y1 = GList[G_SWATCH].ATop;
                x2 = x1 + GList[G_SWATCH].AWidth - 1;
                y2 = y1 + GList[G_SWATCH].AHeight - 1;
                SetAfPt( Win->RPort, FillPats[CurrColor], -3 );
                SetAPen( Win->RPort, 255 );
                SetBPen( Win->RPort, 0 );
                SetDrMd( Win->RPort, JAM2 );
                RectFill( Win->RPort, x1, y1, x2, y2 );
                SetAfPt( Win->RPort, 0, 0 );
                if( IsMono ) {
                    sprintf( GList[G_CNAME].Label, "Grey %d", CurrColor );
                }
                else {
                    sprintf( GList[G_CNAME].Label, "Color %d", CurrColor );
                }
                ModifyGad( GList, G_CNAME );
            }
            break;

        case G_EDIT :
            x = GList[G_PALETTE].ALeft;
            y = GList[G_PALETTE].ATop;
            x1 = Img->ColorMap[3*CurrColor  ];
            y1 = Img->ColorMap[3*CurrColor+1];
            x2 = Img->ColorMap[3*CurrColor+2];
            if( GetRGB( &x1, &y1, &x2 ) ) {
                /* Reset the screen */
                SetIndex( CurrColor, x1, y1, x2 );

                /* Redraw the swatch */
                x1 = GList[G_SWATCH].ALeft;
                y1 = GList[G_SWATCH].ATop;
                x2 = x1 + GList[G_SWATCH].AWidth - 1;
                y2 = y1 + GList[G_SWATCH].AHeight - 1;
                SetAfPt( Win->RPort, FillPats[CurrColor], -3 );
                SetAPen( Win->RPort, 255 );
                SetBPen( Win->RPort, 0 );
                SetDrMd( Win->RPort, JAM2 );
                RectFill( Win->RPort, x1, y1, x2, y2 );

                /* Redraw the palette */
                r = CurrColor / NumX; c = CurrColor % NumX;
                x1 = x + c*CellW;
                y1 = y + r*CellH;
                x2 = x + (c+1)*CellW - 1;
                y2 = y + (r+1)*CellH  - 1;
                SetAfPt( Win->RPort, FillPats[CurrColor], -3 );
                RectFill( Win->RPort, x1, y1, x2, y2 );

                SetAfPt( Win->RPort, 0, 0 );
            }
            break;
        }
        break;
    }
}

int GetPalette( void )
{
    static ReqGadget
        GList[] = {
            {  20,  20, 220,156, C_REDRAW, "Select Color", CB },
            {   4,   4, 128,128, G_WORK|C_RELEASE, 0, CB },
            { 140,   4,  72, 12, G_LABEL, "          " },
            { 140,  20,  72, 72, G_WORK },
            {  17, 136,  64, 12, G_BUTTON|M_OK, "OK" },
            { 115, 136,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
            { 140,  96,  72, 12, G_BUTTON|C_RELEASE, "Edit", CB }
        };
    int
        OK;

    /* TBD: Parameterize this... */
    HelpCmd = 35;
    CurrColor = PaintColor0;
    if( Img->ImageType == IMG_MONO ) {
        NumX = NumY = 16;
        NumColor = 256;
        IsMono = 1;
        OK = GetRequest( GList, G_NUM - 1 );
    }
    else {
        NumColor = Img->CmapSize;
        IsMono = 0;
        if( NumColor > 128 ) {
            NumX = 16; NumY = 16;
        }
        else if( NumColor > 64 ) {
            NumX =  8; NumY = 16;
        }
        else if( NumColor > 32 ) {
            NumX =  8; NumY =  8;
        }
        else if( NumColor > 16 ) {
            NumX =  4; NumY =  8;
        }
        else if( NumColor > 8 ) {
            NumX =  4; NumY =  4;
        }
        else if( NumColor > 4 ) {
            NumX =  2; NumY =  4;
        }
        else if( NumColor > 2 ) {
            NumX =  2; NumY =  2;
        }
        else if( NumColor > 1 ) {
            NumX =  1; NumY =  2;
        }
        else {
            NumX =  1; NumY =  1;
        }
        if( Img->ImageType == IMG_BILEVEL ) {
            OK = GetRequest( GList, G_NUM - 1 );
        }
        else {
            OK = GetRequest( GList, G_NUM );
        }
    }

    if( OK ) {
        PaintColor0 = CurrColor;
    }
    return OK;
}


void GetFlood( void )
{
    static ReqGadget
        GList[] = {
            {  20, 20,204, 48, 0, "Flood Delta" },
            {  64,  8,104, 12, G_HVAL_0|L_LEFT, "Diff:" },
            {   8, 28, 64, 12, G_BUTTON|M_OK, "OK" },
            { 132, 28, 64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    /* TBD: Parameterize this... */
    HelpCmd = 42;
    GList[1].IVal = PaintFloodDelta;
    GList[1].ISize = 100;

    if( GetRequest( GList, 4 ) ) {
        PaintFloodDelta = GList[1].IVal;
    }
}

/*** EOF paint.c ***/
