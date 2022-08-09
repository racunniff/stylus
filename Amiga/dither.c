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

#define DITH    4

typedef unsigned char
    DitherCell[DITH][DITH];
typedef uint32_t
    DitherCellTC[DITH][DITH];

static DitherCell
    Dither = {
        {  0,128, 32,160 },
        {192, 64,224, 96 },
        { 48,176, 16,144 },
        {240,112,208, 80 },
    };

#define DITHER2(n,i,j)          (Dither[i][j] < (n))
#define DITHER3(n,i,j)          ((2*(n)+Dither[i][j])/255)
#define DITHER4(n,i,j)          ((3*(n)+Dither[i][j])/255)
#define DITHER5(n,i,j)          ((4*(n)+Dither[i][j])/255)
#define DITHER6(n,i,j)          ((5*(n)+Dither[i][j])/255)
#define DITHER8(n,i,j)          ((7*(n)+Dither[i][j])/255)
#define DITHER16(n,i,j)         ((15*(n)+Dither[i][j])/255)
#define DITHER32(n,i,j)         ((31*(n)+Dither[i][j])/255)
#define DITHER64(n,i,j)         ((63*(n)+Dither[i][j])/255)
#define DITHER128(n,i,j)        ((127*(n)+Dither[i][j])/255)

static void CookBits(   unsigned char *Dither, int Depth,
                        unsigned short *Res, int X, int Y )
{
    unsigned char
        *Dith;
    unsigned short
        LX, LY, LD,
        Plane, Mask, Bit, BitSrc,
        i, j;

    LX = X;  LY = Y;  LD = Depth;

    switch( LX ) {
        case 16 :       BitSrc = 0x8000;        break;
        case 8 :        BitSrc = 0x8080;        break;
        case 4 :        BitSrc = 0x8888;        break;
    }

    for( Mask = 0x0001, Plane = 0; Plane < LD; Mask <<= 1, Plane++ ) {
        Dith = Dither;
        for( i = 0; i < LY; i++ ) {
            *Res = 0x0000;
            for( Bit = BitSrc, j = 0; j < LX; Bit >>= 1, j++ ) {
                if( *Dith & Mask ) {
                    *Res |= Bit;
                }
                Dith++;
            }
            Res++;
        }
    }
}

static void CookBitsTC( uint32_t *Dither, int Depth,
                        unsigned short *Res )
{
    uint32_t
        *Dith;
    unsigned short
        Bit, BitSrc;
    int
        Plane, Mask,
        i, j;

    BitSrc = 0x8888;

    for( Mask = 0x0001, Plane = 0; Plane < Depth; Mask <<= 1, Plane++ ) {
        Dith = Dither;
        for( i = 0; i < 4; i++ ) {
            *Res = 0x0000;
            for( Bit = BitSrc, j = 0; j < 4; Bit >>= 1, j++ ) {
                if( *Dith & Mask ) {
                    *Res |= Bit;
                }
                Dith++;
            }
            Res++;
        }
    }
}

static void FillDither( int r, int g, int b,
                        DitherCell Dith )
{
    short
        d,
        dr, dg, db,
        i, j;

    if( UseWorkBench || (Depth < 3) || Monochrome ) {
        if( UseWorkBench )      d = 1;
        else                    d = Depth;
        switch( d ) {
        case 8 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = r;
            }
            break;
        case 7 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER128(r,i,j);
            }
            break;
        case 6 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER64(r,i,j);
            }
            break;
        case 5 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER32(r,i,j);
            }
            break;
        case 4 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER16(r,i,j);
            }
            break;
        case 3 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER8(r,i,j);
            }
            break;
        case 2 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER4(r,i,j);
            }
            break;
        case 1 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                Dith[i][j] = DITHER2(r,i,j);
            }
            break;
        }
    }
    else {
        switch( Depth ) {
        case 8 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                dr = DITHER6(r,i,j);
                dg = DITHER6(g,i,j);
                db = DITHER6(b,i,j);
                Dith[i][j] = 36*dr + 6*dg + db;
            }
            break;
        case 7 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                dr = DITHER5(r,i,j);
                dg = DITHER5(g,i,j);
                db = DITHER5(b,i,j);
                Dith[i][j] = 25*dr + 5*dg + db;
            }
            break;
        case 6 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                dr = DITHER4(r,i,j);
                dg = DITHER4(g,i,j);
                db = DITHER4(b,i,j);
                Dith[i][j] = 16*dr + 4*dg + db;
            }
            break;
        case 5 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                dr = DITHER3(r,i,j);
                dg = DITHER3(g,i,j);
                db = DITHER3(b,i,j);
                Dith[i][j] = 9*dr + 3*dg + db;
            }
            break;
        case 4 :
#if 1
            if( (r == g) && (g == b) ) {
                for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                    dr = DITHER2(r,i,j);
                    dg = 2*DITHER2(g,i,j);
                    db = DITHER2(b,i,j);
                    Dith[i][j] = 6*dr + 2*dg + db;
                }
            }
            else {
                for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                    dr = DITHER2(r,i,j);
                    dg = DITHER3(g,i,j);
                    db = DITHER2(b,i,j);
                    Dith[i][j] = 6*dr + 2*dg + db;
                }
            }
            break;
#endif
        case 3 :
            for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
                dr = DITHER2(r,i,j);
                dg = DITHER2(g,i,j);
                db = DITHER2(b,i,j);
                Dith[i][j] = 4*dr + 2*dg + db;
            }
            break;
        }
    }
    for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
        Dith[i][j] = IndexMap[Dith[i][j]];
    }
}

static void FillDitherTC( int r, int g, int b,
                        DitherCellTC Dith )
{
    int
        i, j,
        dr, dg, db;

    switch( Depth ) {
    case 24 :
    case 32 :
        for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
            Dith[i][j] = (r << 16) | (g << 8) | b;
        }
        break;
    case 16 : // 565
        for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
            dr = DITHER32(r,i,j);
            dg = DITHER64(g,i,j);
            db = DITHER32(b,i,j);
            Dith[i][j] = (dr << 16) | (dg << 8) | db;
        }
        break;
    case 15 :
        for( i = 0; i < DITH; i++ ) for( j = 0; j < DITH; j++ ) {
            dr = DITHER32(r,i,j);
            dg = DITHER32(g,i,j);
            db = DITHER32(b,i,j);
            Dith[i][j] = (dr << 16) | (dg << 8) | db;
        }
        break;
    }
}

void MakeColor( int C, int M, int Y, int K,
                unsigned short *Bits,
                int hires, int lace )
{
    DitherCell
        Dither;
    DitherCellTC
        DitherTC;
    unsigned char
        Dest[8*8];
    int
        Red, Green, Blue,
        Row, Col;

    CMYKtoRGB( C, M, Y, K, &Red, &Green, &Blue );

    if( Depth > 8 ) {
        FillDitherTC( Red, Green, Blue, DitherTC );
        CookBitsTC( (uint32_t *) DitherTC, Depth, Bits );
    }
    else {
        if( (Depth < 3) || Monochrome ) {
            Red = Green = Blue = (77*Red + 150*Green + 28*Blue) / 255;
        }
        FillDither( Red, Green, Blue, Dither );
        if( lace ) {
            CookBits( (unsigned char *)Dither, Depth, Bits, 4, 4);
        }
        else {
            for( Row = 0; Row < 4; Row++ )  for( Col = 0; Col < 4; Col++ ) {
                Dest[8*Row+2*Col] = Dest[8*Row+2*Col+1] = Dither[Row][Col];
            }
            CookBits( (unsigned char *)Dest, Depth, Bits, 8, 4 );
        }
    }
}


#define MYABS(x)                ((x)<0?-(x):(x))

static void DrawLine(   unsigned char Pattern[16][16],
                        int x1, int y1, int x2, int y2 )
{
    int
        dx, dy,
        i, x, y,
        error, dy_dx_2, dy_2,
        inc;

    if( x1 < 0 )        x1 = 0;
    if( x1 > 15 )       x1 = 15;
    if( x2 < 0 )        x2 = 0;
    if( x2 > 15 )       x2 = 15;
    if( y1 < 0 )        y1 = 0;
    if( y1 > 15 )       y1 = 15;
    if( y2 < 0 )        y2 = 0;
    if( y2 > 15 )       y2 = 15;
    dx = x2 - x1;       dy = y2 - y1;

    if( MYABS(dx) > MYABS(dy) ) {
        if( x1 > x2 ) {
            i = x1; x1 = x2; x2 = i;
            i = y1; y1 = y2; y2 = i;
        }
        dx = x2 - x1;   dy = y2 - y1;

        if( dy < 0 )    inc = -1;
        else            inc = 1;
        dy = MYABS(dy);

        /* Variable assignments to eliminate multiplies inside the loop */
        dy_dx_2 = 2*(dy - dx);  dy_2 = 2 * dy;

        /* Bresenhem's Algorithm */
        error = 2 * dy - dx;
        x = x1; y = y1;
        dx++;           /* There are n+1 pixels in an n-long line       */

        /* Draw the line */
        for( i = 0; i < dx; i++ ) {
            Pattern[y][x] = 1;

            if( error > 0 ) {
                y += inc;       error += dy_dx_2;
            }
            else {
                error += dy_2;
            }
            x++;
        }
    }
    else {
        if( y1 > y2 ) {
            i = x1; x1 = x2; x2 = i;
            i = y1; y1 = y2; y2 = i;
        }
        dx = x2 - x1;   dy = y2 - y1;

        if( dx < 0 )    inc = -1;
        else            inc = 1;
        dx = MYABS(dx);

        /* Variable assignments to eliminate multiplies inside the loop */
        dy_dx_2 = 2*(dx - dy);  dy_2 = 2 * dx;

        /* Bresenhem's Algorithm */
        error = 2 * dx - dy;
        x = x1; y = y1;
        dy++;           /* There are n+1 pixels in an n-long line       */

        /* Draw the line */
        for( i = 0; i < dy; i++ ) {
            Pattern[y][x] = 1;

            if( error > 0 ) {
                x += inc;       error += dy_dx_2;
            }
            else {
                error += dy_2;
            }
            y++;
        }
    }
}


void MakeLine( ObjectList Patt, USHORT *Bits, int Top )
{
    static unsigned char
        Pattern[16][16];
    static float
        xl, xh, yl, yh;
    float
        *Poly;
    int
        Close,
        i, x0, y0, x1, y1, x2, y2,
        Row, Col;

    if( Top ) {
        for( Row = 0; Row < 16; Row++ ) for( Col = 0; Col < 16; Col++ )
            Pattern[Row][Col] = 0;
        xl = (Patt->OL_XMin);   yl = (Patt->OL_YMin);
        xh = (Patt->OL_XMax) - xl;      yh = (Patt->OL_YMax) - yl;
        if( fabs(xh) < 0.001 )  xh = 1.0;
        if( fabs(yh) < 0.001 )  yh = 1.0;
    }

    Close = 1;
    switch( Patt->OL_Header.OH_Kind ) {
    case O_O_BEZ :
        if( Patt->OL_Header.OH_EStyle == E_NONE )       break;
        Close = 0;
    case O_C_BEZ :
        Poly = Patt->OL_Data.O_Points;
        if( GET_IND( Poly, 0 ) ) {
            x0 = x1 = x2 = (((Poly[2]) - xl) / xh) * 15 + 0.5;
            y0 = y1 = y2 = (((Poly[3]) - yl) / yh) * 15 + 0.5;
        }
        else {
            x0 = x1 = x2 = (((Poly[0]) - xl) / xh) * 15 + 0.5;
            y0 = y1 = y2 = (((Poly[1]) - yl) / yh) * 15 + 0.5;
        }

        for( i = 1; i < Patt->OL_Header.OH_Size; i++ ) {
            if( GET_IND( Poly, i ) ) {
                if( GET_FLG( Poly, i ) & IND_MOVETO ) {
                    if( Close ) {
                        DrawLine( Pattern, x2, y2, x0, y0 );
                    }
                    x0 = x1 = Poly[2*i+2]; y0 = y1 = Poly[2*i+3];
                }
                continue;
            }
            x2 = (((Poly[2*i  ]) - xl) / xh) * 15 + 0.5;
            y2 = (((Poly[2*i+1]) - yl) / yh) * 15 + 0.5;
            DrawLine( Pattern, x1, y1, x2, y2 );
            x1 = x2;    y1 = y2;
        }
        break;

    case O_EXTERNAL :
        MakeLine( Patt->OL_Data.O_Extern->Object, Bits, 0 );
        break;

    case O_GROUP :
        for( Patt = Patt->OL_Data.O_Objs; Patt; Patt = Patt->OL_Next ) {
            MakeLine( Patt, Bits, 0 );
        }
        break;
    }

    if( Top )   CookBits( (unsigned char *)Pattern, 1, Bits, 16, 16 );
}


/*** EOF dither.c ***/
