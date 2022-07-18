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

static int FitOneLine( float *Points, int N, int *MaxDist )
{
    int
        Res,
        i;
    double
        L0, L1, L2,
        X1, Y1, X2, Y2,
        Tol, Dist, TMax;

    if( N < 3 ) {
        return 1;
    }

    X1 = Points[0];     Y1 = Points[1];
    X2 = Points[2*N-2]; Y2 = Points[2*N-1];

    if( (X1 == X2) && (Y1 == Y2) ) {
        /* Check distance to first point */
        Res = 1;        TMax = -1e38;
        Tol = LineFit * LineFit;
        for( i = 0; i < N; i++ ) {
            X2 = Points[2*i  ] - X1;
            Y2 = Points[2*i+1] - Y1;
            Dist = X2*X2 + Y2*Y2;
            if( Dist > Tol ) {
                Res = 0;
            }
            if( Dist > TMax ) {
                TMax = Dist;
                *MaxDist = i;
            }
        }
        return Res;
    }

    /* Equation of line */
    L0 = Y2 - Y1;
    L1 = X1 - X2;
    L2 = X2*Y1 - X1*Y2;

    /* Tolerance of line fit */
    Tol = LineFit * sqrtf( L0*L0 + L1*L1 );

    /* Check each point */
    /* TBD: Need to check to see whether point is past endpoints */
    Res = 1;    TMax = -1e38;
    for( i = 0; i < N; i++ ) {
        Dist = L0 * Points[2*i] + L1 * Points[2*i+1] + L2;
        if( Dist < 0 )  Dist = -Dist;
        if( Dist > Tol ) {
            Res = 0;
        }
        if( Dist > TMax ) {
            TMax = Dist;
            *MaxDist = i;
        }
    }
    return Res;
}

int FitLines( float *Points, int N, float **Dest )
{
    float
        *Res;
    int
        i, NRes, MaxRes,
        Start, End, MaxDist;

    /* Get lines to pass through pixel centers */
    for( i = 0; i < N; i++ ) {
        Points[2*i] += 0.5;
        Points[2*i+1] += 0.5;
    }

    MaxRes = 10;
    Res = nalloc( MaxRes * 2 * sizeof(float) );
    if( !Res )  return -1;
#if 0
    if( (Points[0] == Points[2*N-2]) && (Points[1] == Points[2*N-1]) ) {
        Res[0] = Points[2*N-4];
        Res[1] = Points[2*N-3];
        Res[2] = Points[0];
        Res[3] = Points[1];
        NRes = 2;
        N--;
    }
    else {
#endif
        Res[0] = Points[0];
        Res[1] = Points[1];
        NRes = 1;
#if 0
    }
#endif

    Start = 0;  End = N;
    while( Start < (N-1) ) {
        while( !FitOneLine( Points + 2*Start, End - Start, &MaxDist ) ) {
            End = Start + MaxDist + 1;
        }
        if( NRes >= MaxRes ) {
            MaxRes = (3*MaxRes) / 2;
            Res = nrealloc( Res, MaxRes*2*sizeof(float) );
            if( !Res )  return -1;
        }

        Res[2*NRes  ] = Points[2*End-2];
        Res[2*NRes+1] = Points[2*End-1];
        NRes++;

        Start = End - 1;
        End = N;
    }

    *Dest = Res;
    return NRes;
}


/*** EOF linefit.c ***/
