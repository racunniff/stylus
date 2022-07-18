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

/* A variety of mapping operators */
static unsigned char
    Map[256];

#define MAPBODY { \
    unsigned char \
        *Row, *DR; \
    int \
        i, j; \
    if( !RequestRows( Src, 1 ) )        return 0; \
    for( i = 0; i < Height; i++ ) { \
        Row = GetRow( Src, i ); \
        if( Dst )       DR = GetRow( Dst, i ); \
        else            DR = Row; \
        if( !Row )                      goto Error; \
        if( !RowDone() ) goto Error; \
        for( j = 0; j < Width; j++ ) { \
            DR[j] = Map[Row[j]]; \
        } \
        PutRow( Dst ? Dst : Src, i ); \
    } \
    ReleaseRows( Src ); \
    return 1; \
Error : \
    ReleaseRows( Src ); \
    return 0; \
}

int Contrast( void *Src, void *Dst, int Width, int Height, int Amount )
{
    int
        i, j, top, v, range;
    unsigned char
        IMap[256];

    if( Amount < 0 ) {
        /* Contrast reducing - map the range (-Amount:256+Amount) */
        Amount = -Amount;

        /* First compute the inverse map */
        for( i = 0; i < Amount; i++ ) {
            IMap[i] = 0;
        }
        top = 256 - Amount;
        range = 256 - 2*Amount;
        for( i = Amount; i < top; i++ ) {
            v = 255 * (i - Amount) / (range);
            if( v < 0 )         v = 0;
            if( v > 255 )       v = 255;
            IMap[i] = v;
        }
        for( i = top; i < 256; i++ ) {
            IMap[i] = 255;
        }

        /* Now, invert it */
        for( i = 0; i < 256; i++ ) {
            for( j = 0; j < 255 && (IMap[j] < i); j++ ) {
                /* NO BODY */
            }
            Map[i] = j;
        }
    }
    else {
        /* Contrast expanding - map the range (Amount:256-Amount) */
        for( i = 0; i < Amount; i++ ) {
            Map[i] = 0;
        }
        top = 256 - Amount;
        range = 256 - 2*Amount;
        for( i = Amount; i < top; i++ ) {
            v = 255 * (i - Amount) / (range);
            if( v < 0 )         v = 0;
            if( v > 255 )       v = 255;
            Map[i] = v;
        }
        for( i = top; i < 256; i++ ) {
            Map[i] = 255;
        }
    }

    MAPBODY;
}


int Brightness( void *Src, void *Dst, int Width, int Height, int Amount )
{
    int
        i, v;

    for( i = 0; i < 256; i++ ) {
        v = i + Amount;
        if( v < 0 )     v = 0;
        if( v > 255 )   v = 255;
        Map[i] = v;
    }

    MAPBODY;
}


int Gamma( void *Src, void *Dst, int Width, int Height, char *Amount )
{
    int
        i, v;
    double
        atof(),
        val, gam;

    if( Amount <= 0 )   return 0;

    gam = 1.0 / atof( Amount );

    /* Now fill the table */
    for( i = 0; i < 256; i++ ) {
        val = i / 255.0;
        val = pow( val, gam );
        v = 255 * val + 0.5;
        if( v < 0 )     v = 0;
        if( v > 255 )   v = 255;
        Map[i] = v;
    }

    MAPBODY;
}


/*** EOF map.c ***/
