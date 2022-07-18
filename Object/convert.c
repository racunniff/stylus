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
/* Kludge kludge kludge kludge */
#define CLIB_MATHFFP_PROTOS_H
#define CLIB_MATHTRANS_PROTOS_H

long SPFieee( long );
long SPTieee( long );

#include "globals.h"

static union {
    float       f;
    long        l;
} cvt;


void IEEEtoFLOAT( long src, float *dst )
{
    *dst = *(float *)&src;
}

void FLOATtoIEEE( float src, long *dst )
{
    cvt.f = src;
    *dst = cvt.l;
}

float ExtUnits( int U, float Num )
{
    switch( U ) {
    case U_INCH :       return Num;
    case U_CM :         return Num * 2.54;
    case U_PICA :       return Num / (12*0.01384);
    }
}


float IntUnits( int U, float Num )
{
    switch( U ) {
    case U_INCH :       return Num;
    case U_CM :         return Num * (1 / 2.54);
    case U_PICA :       return Num * (12*0.01384);
    }
}



#define max3(a,b,c)     ((a>b?a:b)>c?(a>b?a:b):c)
#define min3(a,b,c)     ((a<b?a:b)<c?(a<b?a:b):c)


void RGBtoCMYK( int R, int G, int B, int *C, int *M, int *Y, int *K )
{
    int
        c, m, y, k;

    c = 255 - R;
    m = 255 - G;
    y = 255 - B;
    k = min3(c,m,y);
    *C = c - k;
    *M = m - k;
    *Y = y - k;
    *K = k;
}


void CMYKtoRGB( int C, int M, int Y, int K, int *R, int *G, int *B )
{
    C += K; M += K; Y += K;
    if( C > 255 )       C = 255;
    if( M > 255 )       M = 255;
    if( Y > 255 )       Y = 255;

    *R = 255 - C;
    *G = 255 - M;
    *B = 255 - Y;
}


void RGBtoHSL( int r, int g, int b, int *h, int *s, int *l )
{
    int
        x, dx, dx2, tr, tg, tb;

    *h = 0;  *s = 255;  *l = max3(r,g,b);
    x = min3(r,g,b);
    if( *l != 0 ) {
        dx = *l - x;
        dx2 = dx / 2;
        *s = (255*dx+127) / *l;
        if( *s > 255 )  *s = 255;
        if( dx != 0 ) {
            tr = (60*(*l - r)+dx2) / dx;
            tg = (60*(*l - g)+dx2) / dx;
            tb = (60*(*l - b)+dx2) / dx;
            if( r == *l )
                *h = (g == x ? 300 + tb : 60 - tg);
            else if( g == *l )
                *h = (b == x ? 60 + tr : 180 - tb);
            else
                *h = (r == x ? 180 + tg : 300 - tr);
        }
    }
}


void HSLtoRGB( int h, int s, int l, int *r, int *g, int *b )
{
    int
        whole,
        frac,
        lx, ly, lz;

    whole = h / 60;                     /* Whole from 0 to 6 */
    frac = h - 60*whole;                /* Frac from 0 to 59 */

    lx = (l*(255 - s)+127)/255;
    ly = (l*(255 - (s*frac+30)/60)+127)/255;
    lz = (l*(255 - (s*(60-frac)+30)/60)+127)/255;

    switch( whole ) {
    case 0 : case 6 :
        *r = l;  *g = lz; *b = lx; break;
    case 1 :
        *r = ly; *g = l;  *b = lx; break;
    case 2 :
        *r = lx; *g = l;  *b = lz; break;
    case 3 :
        *r = lx; *g = ly; *b = l;  break;
    case 4 :
        *r = lz; *g = lx; *b = l;  break;
    case 5 :
        *r = l;  *g = lx; *b = ly; break;
    }
}

/*** EOF convert.c ***/
