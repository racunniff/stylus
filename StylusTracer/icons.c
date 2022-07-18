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

#define K_SHIFT         (IEQUALIFIER_LSHIFT|IEQUALIFIER_RSHIFT)

#define NUM_IMG         13
#define NUM_ICON        14

#define NIL             -1
#define MAG_GLASS       0
#define MAG_OUT         1
#define DROPPER         2
#define FLOOD           3
#define BRUSH           4
#define BOX             5
#define BOUNDS          6
#define LINE            7
#define BRUSH1          8
#define BRUSH3          9
#define BRUSH5          10
#define BRUSH7          11
#define POLYGON         12

/* TBD: Some way of ghosting inactive icons... */

/* States */
#define ICON_CLEAR      0
#define ICON_PUSHED     1
#define ICON_ACTIVE     2

struct Image
    IconImages[NUM_IMG];
int
    IconState[NUM_ICON],
    DoingDropper = 0,
    DoingZoom = 0,
    ActiveState,
    ActiveIcon = -1,
    IconPos[NUM_ICON][4] = {
        {MAG_GLASS,1,   2,4},
        {MAG_OUT,1,     15,4},

        {NIL,1,         2,17},
        {DROPPER,1,     15,17},
        {BOUNDS,1,      2,30},

        {POLYGON,1,     15,30},
        {FLOOD,1,       2,43},
        {BOX,1,         15,43},
        {LINE,1,        2,56},
        {BRUSH,1,       15,56},

        {BRUSH1,1,      2,69},
        {BRUSH3,1,      15,69},
        {BRUSH5,1,      2,82},
        {BRUSH7,1,      15,82},
    };
unsigned char
    Icons[NUM_IMG][ICON_H][ICON_W] = {
        { { 0,0,0,0,0,0,0,0,0,0,0 },    /* Magnifying glass */
          { 0,0,0,0,0,1,1,1,0,0,0 },
          { 0,0,0,0,1,0,0,0,1,0,0 },
          { 0,0,0,1,0,0,1,0,0,1,0 },
          { 0,0,0,1,0,1,1,1,0,1,0 },
          { 0,0,0,1,0,0,1,0,0,1,0 },
          { 0,0,0,0,1,0,0,0,1,0,0 },
          { 0,0,0,1,0,1,1,1,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,0,0 },
          { 0,1,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0 },    /* Magnifying glass */
          { 0,0,0,0,0,1,1,1,0,0,0 },
          { 0,0,0,0,1,0,0,0,1,0,0 },
          { 0,0,0,1,0,0,0,0,0,1,0 },
          { 0,0,0,1,0,1,1,1,0,1,0 },
          { 0,0,0,1,0,0,0,0,0,1,0 },
          { 0,0,0,0,1,0,0,0,1,0,0 },
          { 0,0,0,1,0,1,1,1,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,0,0 },
          { 0,1,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Dropper */
          { 0,0,0,0,0,0,0,1,1,1,0,0 },
          { 0,0,0,0,0,0,1,1,1,1,1,0 },
          { 0,0,0,0,0,0,1,1,1,1,1,0 },
          { 0,0,0,0,0,1,1,1,1,1,1,0 },
          { 0,0,0,0,1,0,1,1,1,1,0,0 },
          { 0,0,0,1,0,0,0,1,0,0,0,0 },
          { 0,0,1,3,0,0,1,0,0,0,0,0 },
          { 0,0,1,3,3,1,0,0,0,0,0,0 },
          { 0,1,3,1,1,0,0,0,0,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0 },                        /* Flood */
          { 0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,0,1,0,1,0,0,0,0 },
          { 0,0,0,1,0,0,0,1,0,0,0 },
          { 0,0,1,0,0,0,0,0,1,0,0 },
          { 0,0,0,1,0,0,0,1,0,0,0 },
          { 0,0,0,0,1,0,1,0,0,0,0 },
          { 0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 }, },
        { { 0 },                        /* Brush */
          { 0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,1,0 },
          { 0,0,0,0,0,0,0,0,1,0,0 },
          { 0,0,0,0,1,1,1,1,0,0,0 },
          { 0,0,0,1,0,1,1,1,0,0,0 },
          { 0,1,1,0,1,0,1,1,0,0,0 },
          { 0,1,1,1,0,1,0,1,0,0,0 },
          { 0,1,1,1,1,0,1,0,0,0,0 },
          { 0,1,1,1,1,1,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 }, },
        { { 0 },                        /* Box */
          { 0 },
          { 0,0,1,1,1,1,1,1,1,1,0,0 },
          { 0,0,1,1,0,1,0,1,0,1,0,0 },
          { 0,0,1,0,1,0,1,0,1,1,0,0 },
          { 0,0,1,1,0,1,0,1,0,1,0,0 },
          { 0,0,1,0,1,0,1,0,1,1,0,0 },
          { 0,0,1,1,0,1,0,1,0,1,0,0 },
          { 0,0,1,0,1,0,1,0,1,1,0,0 },
          { 0,0,1,1,1,1,1,1,1,1,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Bounds */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,1,1,0,1,1,0,1,1,0,0 },
          { 0,0,1,0,0,0,0,0,0,1,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,1,0,0 },
          { 0,0,1,0,0,0,0,0,0,1,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,1,0,0 },
          { 0,0,1,1,0,1,1,0,1,1,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Line */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,1,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,1,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,1,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,1,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,1,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,1,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,1,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Brush 1 */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,1,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Brush 3 */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,1,1,1,0,0,0,0,0 },
          { 0,0,0,0,1,1,1,0,0,0,0,0 },
          { 0,0,0,0,1,1,1,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Brush 5 */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0,0 },
          { 0,0,0,1,1,1,1,1,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0,0 },  /* Brush 7 */
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,1,1,1,1,1,1,1,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { { 0,0,0,0,0,0,0,0,0,0,0 },    /* Polygon tool */
          { 0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,0,1,1,0,0,0,0,0 },
          { 0,0,0,1,3,1,0,0,0,0,0 },
          { 0,0,1,3,3,1,0,0,0,0,0 },
          { 0,1,1,1,1,1,1,1,1,1,0 },
          { 0,0,0,0,0,1,3,3,1,0,0 },
          { 0,0,0,0,0,1,3,1,0,0,0 },
          { 0,0,0,0,0,1,1,0,0,0,0 },
          { 0,0,0,0,0,1,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 },
          { 0,0,0,0,0,0,0,0,0,0,0 } },
    };

static void CookBits( unsigned char *Src, unsigned short *Res, int W, int H )
{
    unsigned char
        *Curr;
    unsigned short
        Plane, Mask, Bit,
        i, j;

    for( Mask = 0x0001, Plane = 0; Plane < 2; Mask <<= 1, Plane++ ) {
        Curr = Src;
        for( i = 0; i < H; i++ ) {
            *Res = 0x0000;
            for( Bit = 0x8000, j = 0; j < W; Bit >>= 1, j++ ) {
                if( !Bit ) {
                    Bit = 0x8000;
                    *++Res = 0;
                }
                if( *Curr & Mask ) {
                    *Res |= Bit;
                }
                Curr++;
            }
            Res++;
        }
    }
}


static void ToggleIcon( int Icon )
{
    int
        w, h,
        x1, y1, x2, y2;

    w = ICON_W * XMag;  /* Width of an icon on screen */
    h = ICON_H * YMag;  /* Height of an icon on screen */

    x1 = XMag * IconPos[Icon][2];
    y1 = DisplayTop + YMag * IconPos[Icon][3];
    x2 = x1 + w - 1;
    y2 = y1 + h - 1;
    IconState[Icon] = !IconState[Icon];

    if( IconState[Icon] ) {
        SetAPen( Win->RPort, 1 );
        Move( Win->RPort, x1, y2 );
        Draw( Win->RPort, x1, y1 );
        Draw( Win->RPort, x2, y1 );
        SetAPen( Win->RPort, 2 );
        Move( Win->RPort, x1+1, y2 );
        Draw( Win->RPort, x2, y2 );
        Draw( Win->RPort, x2, y1+1 );
    }
    else {
        SetAPen( Win->RPort, 2 );
        Move( Win->RPort, x1, y2 );
        Draw( Win->RPort, x1, y1 );
        Draw( Win->RPort, x2, y1 );
        SetAPen( Win->RPort, 1 );
        Move( Win->RPort, x1+1, y2 );
        Draw( Win->RPort, x2, y2 );
        Draw( Win->RPort, x2, y1+1 );
    }

    /* Highlight the box */
    Win->RPort->Mask = 3;
    SetDrMd( Win->RPort, COMPLEMENT );
    SetAPen( Win->RPort, 3 );
    RectFill( Win->RPort, x1+1, y1+1, x2-1, y2-1 );
    SetDrMd( Win->RPort, JAM1 );
    Win->RPort->Mask = 255;
}


void SetPaintSize( int NewSize )
{
    switch( PaintSize ) {
    case 1 :    ToggleIcon( I_BRUSH1 ); break;
    case 3 :    ToggleIcon( I_BRUSH3 ); break;
    case 5 :    ToggleIcon( I_BRUSH5 ); break;
    case 7 :    ToggleIcon( I_BRUSH7 ); break;
    }
    if( PaintCmd == PAINT_BRUSH )       PaintCursor( CURS_NONE );
    PaintSize = NewSize;
    if( PaintCmd == PAINT_BRUSH )       PaintCursor( CURS_PAINT );
}


void DrawIcons( void )
{
    int
        i, j, n,
        ii, jj,
        w, h,
        x1, y1, x2, y2;
    UWORD
        *Rast;
    unsigned char
        *Temp;

    w = ICON_W * XMag;  /* Width of an icon on screen */
    h = ICON_H * YMag;  /* Height of an icon on screen */

    /* TBD: Better error handling */
    Temp = nalloc( w*h );
    if( !Temp ) return;

    /* Initialize icon images */
    for( n = 0; n < NUM_IMG; n++ ) {
        /* Set up fields */
        IconImages[n].Width = w;
        IconImages[n].Height = h;
        IconImages[n].Depth = 2;
        IconImages[n].PlanePick = 3;
        IconImages[n].ImageData = Rast = (UWORD *)AllocRaster( w, 2*h );
        if( !Rast ) {
            for( n--; n >= 0; n-- ) {
                FreeRaster( (PLANEPTR)IconImages[n].ImageData, w, 2*h );
            }
            nfree( Temp );
            return;
        }

        /* Now, blow up the image */
        for( i = 0; i < ICON_H; i++ ) {
            for( j = 0; j < ICON_W; j++ ) {
                for( ii = 0; ii < YMag; ii++ ) {
                    for( jj = 0; jj < XMag; jj++ ) {
                        Temp[w*(YMag*i+ii)+XMag*j+jj] = Icons[n][i][j];
                    }
                }
            }
        }
        CookBits( Temp, Rast, w, h );
    }
    nfree( Temp );

    /* Now, draw the icons */
    for( n = 0; n < NUM_ICON; n++ ) {
        IconState[n] = 0;
        x1 = XMag * IconPos[n][2];
        y1 = DisplayTop + YMag * IconPos[n][3];
        x2 = x1 + w - 1;
        y2 = y1 + h - 1;
        i = IconPos[n][0];
        if( i != NIL ) {
            DrawImage( Win->RPort, IconImages+i, x1, y1 );
        }
        if( IconPos[n][1] ) {
            /* Draw the bevel box */
            SetAPen( Win->RPort, 2 );
            Move( Win->RPort, x1, y2 );
            Draw( Win->RPort, x1, y1 );
            Draw( Win->RPort, x2, y1 );
            SetAPen( Win->RPort, 1 );
            Move( Win->RPort, x1+1, y2 );
            Draw( Win->RPort, x2, y2 );
            Draw( Win->RPort, x2, y1+1 );
        }
    }


    /* Now, free the icons */
    for( n = 0; n < NUM_IMG; n++ ) {
        FreeRaster( (PLANEPTR)IconImages[n].ImageData, w, 2*h );
    }

    DoingDropper = 0;
    DoingZoom = 0;

    /* Now, update the current paint icon */
    switch( PaintCmd ) {
    case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
    case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
    case PAINT_RECT :   ToggleIcon( I_RECT );   break;
    case PAINT_LINE :   ToggleIcon( I_LINE );   break;
    case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
    case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
    }

    /* Now, update the current size icon */
    SetPaintSize( PaintSize );

    /* Now, update the current fill color */
    UpdateFill();
}

static int IconHit( int X, int Y )
{
    int
        i, w, h,
        x1, y1, x2, y2;

    w = ICON_W * XMag;  /* Width of an icon on screen */
    h = ICON_H * YMag;  /* Height of an icon on screen */

    for( i = 0; i < NUM_ICON; i++ ) {
        if( !IconPos[i][1] )    continue;
        x1 = XMag * IconPos[i][2];
        y1 = DisplayTop + YMag * IconPos[i][3];
        x2 = x1 + w - 1;
        y2 = y1 + h - 1;
        if( (X >= x1) && (X <= x2) && (Y >= y1) && (Y <= y2) ) {
            /* Found it! */
            return i;
        }
    }
    return -1;
}


void UpdateFill( void )
{
    int
        x1, y1, x2, y2;

    if( !Img || Img->ImageType == IMG_UNDEF ) {
        SetAPen( Win->RPort, 0 );
        SetDrMd( Win->RPort, JAM1 );
    }
    else {
        switch( Img->ImageType ) {
        case IMG_RGB :
            SetAfPt( Win->RPort, FillPats[0], -3 );
            break;
        case IMG_MONO :
        case IMG_BILEVEL :
        case IMG_CMAP :
            SetAfPt( Win->RPort, FillPats[PaintColor0], -3 );
            break;
        }
        SetAPen( Win->RPort, 255 );
        SetBPen( Win->RPort, 0 );
        SetDrMd( Win->RPort, JAM2 );
    }
    x1 = XMag * IconPos[I_PALETTE][2];
    y1 = DisplayTop + YMag * IconPos[I_PALETTE][3];
    x2 = x1 + ICON_W*XMag - 1;
    y2 = y1 + ICON_H*YMag - 1;
    RectFill( Win->RPort, x1 + 2, y1 + 2, x2 - 2, y2 - 2 );
    SetAfPt( Win->RPort, 0, 0 );
}

static void DoCrop( void )
{
    ReqGadget
        GList[] = {
            {  50, 50, 260, 52, 0, "Crop" },
            {  82,  4,  48, 12, G_INTEGER|S_SELECTED, "Left:" },
            {  82, 20,  48, 12, G_INTEGER, "Top:" },
            { 194,  4,  48, 12, G_INTEGER, "Width:" },
            { 194, 20,  48, 12, G_INTEGER, "Height:" },
            {  32, 36,  64, 12, G_BUTTON|M_OK, "OK" },
            { 160, 36,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    static long
        av[5] = { CMD_CROP, 0, 0, 0, 0 };

    av[1] = 0; av[2] = 0; av[3] = Img->Width; av[4] = Img->Height;
    GList[1].IVal = av[1];
    GList[2].IVal = av[2];
    GList[3].IVal = av[3];
    GList[4].IVal = av[4];

    if( !GetRequest( GList, 7 ) )       return;

    av[1] = GList[1].IVal;
    av[2] = GList[2].IVal;
    av[3] = GList[3].IVal;
    av[4] = GList[4].IVal;
    if( (av[3] < 1) || (av[4] < 1) )    return;

    (void)Interp( 5, av );
    NeedRefresh = 1;
    AllDone();
}


static int HandleIcon( int Icon, int Shifted )
{
    switch( Icon ) {
    case I_ZOOM_IN :
        PaintCancel( 0 );
        if( Img && (Img->ImageType!=IMG_UNDEF) && (XZoom <8) && (YZoom < 8) ) {
            DoingZoom = PaintZoom();
            if( !DoingZoom ) {
                ToggleIcon( Icon );
                return ZoomIn( 0, 0 );
            }
        }
        else {
            ToggleIcon( Icon );
        }
        return 0;
    case I_ZOOM_OUT :
        PaintCancel( 0 );
        ToggleIcon( Icon );
        return ZoomOut();
    case I_PALETTE :
        PaintCancel( 1 );
        ToggleIcon( Icon );
        if( Img ) {
            switch( Img->ImageType ) {
            case IMG_RGB :
                if( GetRGB( &PaintColor0, &PaintColor1, &PaintColor2 ) ) {
                    GetRGBFill( PaintColor0, PaintColor1, PaintColor2,
                                        FillPats[0] );
                    UpdateFill();
                }
                break;
            case IMG_UNDEF :
                break;
            case IMG_MONO :
            case IMG_BILEVEL :
            case IMG_CMAP :
                if( GetPalette() ) {
                    UpdateFill();
                }
                break;
            }
        }
        break;
    case I_EYEDROPPER :
        PaintCancel( 1 );
        if( Img && Img->ImageType != IMG_UNDEF ) {
            DoingDropper = 1;
        }
        else {
            ToggleIcon( Icon );
        }
        break;
    case I_FLOOD :
        PaintCancel( 1 );
        if( PaintCmd == PAINT_FLOOD ) {
            ToggleIcon( I_FLOOD );
            if( Shifted ) {
                GetFlood();
            }
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_FLOOD;
        }
        break;
    case I_RECT :
        PaintCancel( 1 );
        if( PaintCmd == PAINT_RECT ) {
            ToggleIcon( I_RECT );
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_RECT;
        }
        break;
    case I_LINE :
        PaintCancel( 1 );
        if( PaintCmd == PAINT_LINE ) {
            ToggleIcon( I_LINE );
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_LINE;
        }
        break;
    case I_BRUSH :
        PaintCancel( 1 );
        PaintCursor( CURS_PAINT );
        if( PaintCmd == PAINT_BRUSH ) {
            ToggleIcon( I_BRUSH );
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_BRUSH;
        }
        break;
    case I_BOUNDS :
        PaintCancel( 1 );
        if( Shifted ) {
            ToggleIcon( I_BOUNDS );
            DoCrop();
            break;
        }
        if( PaintCmd == PAINT_BOUNDS ) {
            ToggleIcon( I_BOUNDS );
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_BOUNDS;
        }
        if( Img ) {
            (void)PaintCursor( CURS_CROSS );
        }
        break;
    case I_POLYGON :
        PaintCancel( 1 );
        if( PaintCmd == PAINT_POLYGON ) {
            ToggleIcon( I_POLYGON );
        }
        else {
            switch( PaintCmd ) {
            case PAINT_BRUSH :  ToggleIcon( I_BRUSH );  break;
            case PAINT_FLOOD :  ToggleIcon( I_FLOOD );  break;
            case PAINT_RECT :   ToggleIcon( I_RECT );   break;
            case PAINT_LINE :   ToggleIcon( I_LINE );   break;
            case PAINT_BOUNDS : ToggleIcon( I_BOUNDS ); break;
            case PAINT_POLYGON : ToggleIcon( I_POLYGON ); break;
            }
            PaintCmd = PAINT_POLYGON;
        }
        break;
    case I_BRUSH1 :     SetPaintSize( 1 );      break;
    case I_BRUSH3 :     SetPaintSize( 3 );      break;
    case I_BRUSH5 :     SetPaintSize( 5 );      break;
    case I_BRUSH7 :     SetPaintSize( 7 );      break;
    }

    if( PaintCmd == PAINT_BRUSH )       PaintCursor( CURS_PAINT );
    return 0;
}


static void CheckDropper( int x, int y )
{
    unsigned char
        *Row;

    if( (x >= DisplayLeft) && (y >= DisplayTop) ) {
        x -= DisplayLeft;
        if( XZoom < 0 ) x *= -XZoom;
        else            x /= XZoom;
        x += PicX;

        y -= DisplayTop;
        if( YZoom < 0 ) y *= -YZoom;
        else            y /= YZoom;
        y += PicY;

        if( (x < 0) || (y < 0) || (x >= Img->Width) || (y >= Img->Height) ) {
            return;
        }
        switch( Img->ImageType ) {
        case IMG_RGB :
            Row = GetRow( Img->Data0, y );
            PaintColor0 = Row[x];
            Row = GetRow( Img->Data1, y );
            PaintColor1 = Row[x];
            Row = GetRow( Img->Data2, y );
            PaintColor2 = Row[x];
            GetRGBFill( PaintColor0, PaintColor1, PaintColor2, FillPats[0] );
            break;
        case IMG_MONO :
        case IMG_CMAP :
            Row = GetRow( Img->Data0, y );
            PaintColor0 = Row[x];
            break;
        case IMG_BILEVEL :
            Row = GetRow( Img->Data0, y );
            PaintColor0 = GETBIT(Row,x);
            break;
        }
        UpdateFill();
    }
}


int CheckIcons( struct IntuiMessage *Msg )
{
    int
        Res,
        w, h, x, y,
        x1, y1, x2, y2;

    w = ICON_W * XMag;  /* Width of an icon on screen */
    h = ICON_H * YMag;  /* Height of an icon on screen */
    x = Msg->MouseX; y = Msg->MouseY;
    if( ActiveIcon >= 0 ) {
        x1 = XMag * IconPos[ActiveIcon][2];
        y1 = DisplayTop + YMag * IconPos[ActiveIcon][3];
        x2 = x1 + w - 1;
        y2 = y1 + h - 1;
    }

    Res = 0;
    switch( Msg->Class ) {
    case MOUSEBUTTONS :
        switch( Msg->Code ) {
        case SELECTDOWN :
            if( DoingDropper ) {
                CheckDropper( x, y );
                ToggleIcon( I_EYEDROPPER );
                DoingDropper = 0;
                break;
            }
            else if( DoingZoom ) {
                (void)PaintCursor( CURS_NONE );
                ToggleIcon( I_ZOOM_IN );
                DoingZoom = 0;
                Res = ZoomIn( x, y );
                break;
            }
            else if( x >= DisplayLeft ) {
                if( Img && (Img->ImageType != IMG_UNDEF) ) {
                    PaintClick( x, y );
                }
            }
            else {
                ActiveIcon = IconHit( x, y );
                if( ActiveIcon < 0 )    break;
                ActiveState = 1;
                ToggleIcon( ActiveIcon );
            }
            break;
        case SELECTUP :
            if( ActiveIcon < 0 ) {
                if( Img && (Img->ImageType != IMG_UNDEF) ) {
                    PaintRelease( x, y );
                }
                break;
            }
            if( (x >= x1) && (x <= x2) && (y >= y1) && (y <= y2) ) {
                if( !ActiveState )      ToggleIcon( ActiveIcon );
                ActiveState = 1;
            }
            else {
                if( ActiveState )       ToggleIcon( ActiveIcon );
                ActiveState = 0;
            }
            if( ActiveState ) {
                if( Msg->Qualifier & K_SHIFT ) {
                    Res = HandleIcon( ActiveIcon, 1 );
                }
                else {
                    Res = HandleIcon( ActiveIcon, 0 );
                }
            }
            ActiveIcon = -1;
            break;
        }
        break;
    case MOUSEMOVE :
        if( ActiveIcon < 0 ) {
            if( Img && (Img->ImageType != IMG_UNDEF) ) {
                PaintMove( x, y );
            }
            break;
        }
        if( (x >= x1) && (x <= x2) && (y >= y1) && (y <= y2) ) {
            if( !ActiveState )  ToggleIcon( ActiveIcon );
            ActiveState = 1;
        }
        else {
            if( ActiveState )   ToggleIcon( ActiveIcon );
            ActiveState = 0;
        }
        break;
    }
    return Res;
}


int IconHelp( int x, int y )
{
    int
        n;

    n = IconHit( x, y );
    if( n < 0 ) return 0;
    return n + ICON_HELP;
}

/*** EOF icons.c ***/
