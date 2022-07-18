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
#include "dr2d.h"


static int Intersect( int a1, int b1, int a2, int b2, int c )
{
    register int
        a, b;

    if( a1 > a2 ) {
        /* Swap coordinates */
        a = a1; a1 = a2; a2 = a;
        b = b1; b1 = b2; b2 = b;
    }

    if( a1 == c ) {
        return b1;
    }

    if( a2 == c ) {
        return b2;
    }

    while( 1 ) {
        a = (a1 + a2) / 2;   /*  find average for a */
        b = (b1 + b2) / 2;   /*  find average for b */

        if( a == c ) {
             return b;
        }
        if( a > c ) {
            a2 = a;
            b2 = b;
        } 
        else {
            a1 = a;
            b1 = b;
        }
    }
}


        /***************************************************************\
        *                                                               *
        *       DoClip( x1, y1, x2, y2, rx1, ry1, rx2, ry2 ) -          *
        *               Clips the line from [x1,y1]-[x2,y2].  Returns   *
        *               0 if the line is not visible at all, 1          *
        *               otherwise.  The resulting line is returned      *
        *               in [*rx1,*ry1]-[*rx2,*ry2]                      *
        *                                                               *
        \***************************************************************/

/* Code sets for Intersect */
#define LEFT    0x0008
#define RIGHT   0x0004
#define BOTTOM  0x0002
#define TOP     0x0001

static int MkCode( int x, int y )
{
    int
        result;

    result = 0;

    if( x < DisplayLeft )       result = LEFT;
    else if( x >= Win->Width )  result = RIGHT;

    if( y < DisplayTop )        result |= BOTTOM;
    else if( y >= Win->Height ) result |= TOP;

    return result;
}


static int DoClip(      int x1, int y1,
                        int x2, int y2,
                        int *rx1, int *ry1,
                        int *rx2, int *ry2 )
{
    int
        c, c1, c2,
        x, y;

    c1 = MkCode( x1, y1 );      c2 = MkCode( x2, y2 );

    while( (c1 != 0) || (c2 != 0) ) {
        if( (c1 & c2) != 0 ) {
            return 0;
        }

        c = c1;
        if( c == 0 )    c = c2;

        if( c & LEFT ) {
            y = Intersect( x1, y1, x2, y2, DisplayLeft );
            x = DisplayLeft;
        }
        else if( c & RIGHT ) {
            y = Intersect( x1, y1, x2, y2, Win->Width-1 );
            x = Win->Width-1;
        }
        else if( c & BOTTOM ) {
            x = Intersect( y1, x1, y2, x2, DisplayTop );
            y = DisplayTop;
        }
        else if( c & TOP ) {
            x = Intersect( y1, x1, y2, x2, Win->Height-1 );
            y = Win->Height-1;
        }

        if( c == c1 ) {
            x1 = x; y1 = y;
            c1 = MkCode( x, y );
        }
        else {
            x2 = x; y2 = y;
            c2 = MkCode( x, y );
        }
    }

    *rx1 = x1; *ry1 = y1;
    *rx2 = x2; *ry2 = y2;

    return 1;
}


static int IsClosed;

static int PrevBegin( int Color, int Closed, float Width )
{
    IsClosed = Closed;
    return SecMod.Begin( Color, Closed, Width );
}

static void RastToScreen( float fx, float fy, int *x, int *y )
{
    fx -= PicX;
    if( XZoom < 0 )     fx /= -XZoom;
    else                fx *= XZoom;
    fx += DisplayLeft;
    *x = fx + 0.5;

    fy -= (PicY+1);
    if( YZoom < 0 )     fy /= -YZoom;
    else                fy *= YZoom;
    fy += DisplayTop;
    *y = fy + 0.5;
}

static void DrawLine( float x1, float y1, float x2, float y2 )
{
    int
        ix1, iy1, ix2, iy2;

    if( (x1 == x2) && (y1 == y2) )      return;
    RastToScreen( x1, y1, &ix1, &iy1 );
    RastToScreen( x2, y2, &ix2, &iy2 );
    if( DoClip( ix1, iy1, ix2, iy2, &ix1, &iy1, &ix2, &iy2 ) ) {
        Move( Win->RPort, ix1, iy1 );
        Draw( Win->RPort, ix2, iy2 );
    }
}

static void DeBoor( float *Bez, float t, float *x, float *y )
{
    float
        t1,
        p00t, p01t, p11t,
        p0tt, p1tt;

    t1 = 1.0 - t;
    p00t = t1*Bez[0] + t*Bez[2];
    p01t = t1*Bez[2] + t*Bez[4];
    p11t = t1*Bez[4] + t*Bez[6];
    p0tt = t1*p00t   + t*p01t;
    p1tt = t1*p01t   + t*p11t;
    *x   = t1*p0tt   + t*p1tt;

    p00t = t1*Bez[1] + t*Bez[3];
    p01t = t1*Bez[3] + t*Bez[5];
    p11t = t1*Bez[5] + t*Bez[7];
    p0tt = t1*p00t   + t*p01t;
    p1tt = t1*p01t   + t*p11t;
    *y   = t1*p0tt   + t*p1tt;
}


static void DrawBez( float *Bez )
{
    float
        px, py,
        x, y,
        t;

    px = Bez[0];        py = Bez[1];
    for( t = 0.05; t < 1.0; t += 0.05 ) {
        DeBoor( Bez, t, &x, &y );
        DrawLine( px, py, x, y );
        px = x; py = y;
    }
    DrawLine( px, py, Bez[6], Bez[7] );
}


static void DrawPoint( float x, float y )
{
    int
        ix, iy;

    RastToScreen( x, y, &ix, &iy );
    if( (ix < (DisplayLeft+1)) || (iy < (DisplayTop+1)) ||
        (ix >= (Win->Width-1)) || (iy >= (Win->Height-1)) )
    {
        return;
    }
    SetAPen( Win->RPort, 2 );
    RectFill( Win->RPort, ix-1, iy-1, ix+1, iy+1 );
    SetAPen( Win->RPort, 1 );
}


static int PrevWrite( float *Poly, int Size )
{
    int
        i;
    float
        x0, y0,
        px, py;

    if( ((long *)Poly)[0] == DR2D_IND ) {
        px = x0 = Poly[2]; py = y0 = Poly[3];
    }
    else {
        px = x0 = Poly[0]; py = y0 = Poly[1];
    }

    for( i = 0; i < Size; i++ ) {
        if( ((long *)Poly)[2*i] == DR2D_IND ) {
            DrawPoint( Poly[2*i+2], Poly[2*i+3] );
            DrawPoint( Poly[2*i+8], Poly[2*i+9] );

            DrawLine( px, py, Poly[2*i+2], Poly[2*i+3] );

            DrawBez( Poly+2*i+2 );
            px = Poly[2*i+8]; py = Poly[2*i+9];
            i += 4;
        }
        else {
            DrawPoint( px, py );
            DrawPoint( Poly[2*i], Poly[2*i+1] );

            DrawLine( px, py, Poly[2*i], Poly[2*i+1] );
            px = Poly[2*i]; py = Poly[2*i+1];
        }
    }

    if( IsClosed ) {
        DrawLine( px, py, x0, y0 );
    }

    return SecMod.Write( Poly, Size );
}

static int PrevEnd( void )
{
    return SecMod.End();
}

static int PrevInit( Image *Img, char *Name )
{
    SetAPen( Win->RPort, 0 );
    RectFill( Win->RPort, DisplayLeft, DisplayTop,
                        Win->Width-1, Win->Height-1 );
    SetAPen( Win->RPort, 1 );
    return SecMod.Init( Img, Name );
}

static int PrevTerm( void )
{
    return SecMod.Term();
}

struct OutMod
    PrevMod = {
        PrevBegin,
        PrevWrite,
        PrevEnd,
        PrevInit,
        PrevTerm,
    };

