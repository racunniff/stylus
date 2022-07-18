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
#include <stdlib.h>
#include "hpgl.h"

static void ScalePoint( float *X, float *Y )
{
    if( ScaleMode ) {
        *X -= UX1; *X /= (UX2 - UX1);
        *X *= (P2X - P1X); *X += P1X;
        *Y -= UY1; *Y /= (UY2 - UY1);
        *Y *= (P2Y - P1Y); *Y += P1Y;
    }
}

static int ExtendLine( void )
{
    if( NumLine >= MaxLine ) {
        if( MaxLine ) {
            MaxLine *= 2;
            Line = realloc( Line, MaxLine*2*sizeof(float) );
        }
        else {
            MaxLine = 64;
            Line = malloc( MaxLine*2*sizeof(float) );
        }
        if( !Line )     return 0;
    }
    return 1;
}

int AddMoveto( void )
{
    if( !ExtendLine() ) return 0;
    if( !NumLine )      return 0;
    ((long *)Line)[2*NumLine  ] = IND;
    ((long *)Line)[2*NumLine+1] = MOVETO;
    NumLine++;
    return 1;
}

int AddPoint( float X, float Y )
{
    if( !ExtendLine() ) return 0;
    ScalePoint( &X, &Y );
    Line[2*NumLine  ] = X;
    Line[2*NumLine+1] = Y;
    NumLine++;
    return 1;
}

/*** EOF poly.c ***/
