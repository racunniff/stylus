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

#ifndef MAXFLOAT
#       define  MAXFLOAT        3.4e38
#endif

/* A delta for slope comparisons */
#define DELTA   0.001

/* Smooth the digitized contours into something more amenable to curve
 * fitting.
 *
 * Algorithm inspired by "Smoothing Digitized Contours", John D. Hobby,
 * Theoretical Foundations of Computer Graphics and CAD, pp. 777-793
 */

/* Compute the direction from a line to a point */
static int Dir( float x0, float y0, float x1, float y1, float x, float y )
{
    float
        a, b, c, d;

    a = y1 - y0;
    b = x0 - x1;
    c = x1*y0 - y1*x0;
    d = x*a + y*b + c;
    if( d < 0 )         return -1;
    else if( d )        return 1;
    else                return 0;
}


/* Compute the intersection of two line segments; return 0 if */
/* lines don't intersect */
static int Intersect(   float ax0, float ay0, float ax1, float ay1,
                        float bx0, float by0, float bx1, float by1,
                        float *rx, float *ry )
{
    float
        a1, b1, c1,
        a2, b2, c2,
        cr;

    a1 = ay1 - ay0;     b1 = ax0 - ax1;
    c1 = ax1*ay0 - ay1*ax0;
    a2 = by1 - by0;     b2 = bx0 - bx1;
    c2 = bx1*by0 - by1*bx0;

    cr = a2*b1 - b2*a1;
    if( cr == 0 )       return 0;
    *rx = (b2*c1 - c2*b1) / cr;
    *ry = (c2*a1 - a2*c1) / cr;
    return 1;
}

/* Smooth one portion of a path.  [PX,PY] is the coordinate of the */
/* previous point BEFORE smoothing; on output, it is set to */
/* the last point BEFORE smoothing.  Returns the maximum index it
/* touches. */
static int SmoothOne(   float *Poly, int PSize,
                        int Start, int End,
                        float *PX, float *PY    )
{
    int
        Lim,
        i, Good;
    float
        X0, Y0, X1, Y1,
        X2, Y2, X3, Y3,
        RX, RY;

    /* Adjust the first point */
    X0 = *PX;           Y0 = *PY;
    X1 = Poly[(Start+2)%PSize]; Y1 = Poly[(Start+3)%PSize];
    X0 = (X0 + X1) / 2;
    Y0 = (Y0 + Y1) / 2;
    X1 = (X1 + Poly[(Start+4)%PSize]) / 2;
    Y1 = (Y1 + Poly[(Start+5)%PSize]) / 2;
    Lim = Start;
    Good = 0;
    for( i = 0; (i < 2) && !Good; i++ ) {
        X2 = Poly[(Lim+PSize-2)%PSize];
        Y2 = Poly[(Lim+PSize-1)%PSize];
        X3 = Poly[Lim];           Y3 = Poly[Lim+1];
        Good = Intersect( X0, Y0, X1, Y1, X2, Y2, X3, Y3, &RX, &RY );
        if( Good ) {
            if( X2 < X3 )       Good = (X2 <= RX) && (RX <= X3);
            else if( X2 > X3 )  Good = (X2 >= RX) && (RX >= X3);
            else if( Y2 < Y3 )  Good = (Y2 <= RY) && (RY <= Y3);
            else                Good = (Y2 >= RY) && (RY >= Y3);
        }
        if( !Good ) {
            Lim = (Lim+PSize-2)%PSize;
        }
    }
    for( i = Lim; i != Start; i = (i + 2)%PSize ) {
        Poly[i] = RX; Poly[i+1] = RY;
    }
    Poly[i] = RX;       Poly[i+1] = RY;

    /* Adjust the middle points */
    for( i = (Start+2)%PSize; i != End; i = (i + 2)%PSize ) {
        Poly[i  ] += Poly[(i+2)%PSize]; Poly[i  ] /= 2.0;
        Poly[i+1] += Poly[(i+3)%PSize]; Poly[i+1] /= 2.0;
    }

    /* Adjust the last point */
    X0 = Poly[(End+PSize-4)%PSize];
    Y0 = Poly[(End+PSize-3)%PSize];
    X1 = Poly[(End+PSize-2)%PSize];
    Y1 = Poly[(End+PSize-1)%PSize];
    Lim = End;
    Good = 0;
    for( i = 0; (i < 2) && !Good; i++ ) {
        X2 = Poly[Lim];         Y2 = Poly[Lim+1];
        X3 = Poly[(Lim+2)%PSize];       Y3 = Poly[(Lim+3)%PSize];
        Good = Intersect( X0, Y0, X1, Y1, X2, Y2, X3, Y3, &RX, &RY );
        if( Good ) {
            if( X2 < X3 )       Good = (X2 <= RX) && (RX <= X3);
            else if( X2 > X3 )  Good = (X2 >= RX) && (RX >= X3);
            else if( Y2 < Y3 )  Good = (Y2 <= RY) && (RY <= Y3);
            else                Good = (Y2 >= RY) && (RY >= Y3);
        }
        if( !Good ) {
            Lim = (Lim+2)%PSize;
        }
    }

    /* Save next coords */
    *PX = Poly[Lim];    *PY = Poly[Lim+1];

    for( i = End; i != Lim; i = (i + 2)%PSize ) {
        Poly[i] = RX; Poly[i+1] = RY;
    }
    Poly[i] = RX;       Poly[i+1] = RY;

    return Lim;
}


/* Fix up a 'square-wave' pattern, making it a triangular pattern */
/* instead. */
static void FixOne( float *Poly, int PSize, int Start, int End )
{
    int
        i;

    /* Fix the first point */
    Poly[Start+2] += Poly[Start];
    Poly[Start+3] += Poly[Start+1];
    Poly[Start+2] /= 2;
    Poly[Start+3] /= 2;
    Start += 4;

    /* Fix the last point */
    Poly[End-2] += Poly[End];
    Poly[End-1] += Poly[End+1];
    Poly[End-2] /= 2;
    Poly[End-1] /= 2;
    End -= 4;

    /* Fix the points inbetween */
    for( i = Start; i < End; i += 4 ) {
        Poly[i  ] += Poly[i+2];
        Poly[i+1] += Poly[i+3];
        Poly[i] /= 2;
        Poly[i+1] /= 2;
        Poly[i+2] = Poly[i];
        Poly[i+3] = Poly[i+1];
    }
}


/* Smooth a digitized contour, returning the number of points in the */
/* new contour. */
int PolySmooth( float *Poly, int NumPoints, int Closed )
{
    int
        BreakAfter, BreakBefore,
        i, j, n,
        first, last,
#if 0
        d1, d2,
#endif
        p0, p00, p1, p2, p3;
    float
        MaxLen,
        PX, PY,
        L0, L1,
        DX0, DY0,
        DX1, DY1;

    n = 2*NumPoints;
    if( Closed ) {
        while( n && ((Poly[0] == Poly[n-2]) && (Poly[1] == Poly[n-1])) ) {
            /* Canonical form, no repeated point at end */
            n -= 2;
        }
    }

    /* TBD: Paramaterize this separately? */
    MaxLen = LineFit * LineFit;
    if( MaxLen < 1.0 )  MaxLen = 1.0;

    PX = Poly[0];       PY = Poly[1];
    first = 0;
    last = n;

    for( i = p0 = first; i < last; i += 2 ) {
        BreakAfter = BreakBefore = 0;
        j = (i+n-2)%n;
        /* TBD: Cross 0... */
        while( (Poly[j] == Poly[i]) && (Poly[j+1] == Poly[i+1]) ) {
            j = (j+n-2)%n;
        }
        /* TBD: Cross n... */
        DX0 = Poly[i] - Poly[j];
        DY0 = Poly[i+1] - Poly[j+1];
        DX1 = Poly[(i+2)%n] - Poly[i];
        DY1 = Poly[(i+3)%n] - Poly[i+1];
        L0 = DX0*DX0 + DY0*DY0;
        L1 = DX1*DX1 + DY1*DY1;
        if( DX1 == 0.0 ) {
            /* Vertical segment */
            if( Poly[j] < Poly[i] ) {
                /* See if this is an extreme segment */
                if( Poly[(i+4)%n] < Poly[(i+2)%n] )     BreakAfter = 1;
            }
            else {
                /* See if this is an extreme segment */
                if( Poly[(i+4)%n] > Poly[(i+2)%n] )     BreakAfter = 1;
            }
        }
        else if( DY1 == 0.0 ) {
            /* Horizontal segment */
            if( Poly[(j+1)%n] < Poly[i+1] ) {
                /* See if this is an extreme segment */
                if( Poly[(i+5)%n] < Poly[(i+3)%n] )     BreakAfter = 1;
            }
            else {
                /* See if this is an extreme segment */
                if( Poly[(i+5)%n] > Poly[(i+3)%n] )     BreakAfter = 1;
            }
        }
#if 0
        else {
            /* Sigh.  Non-horizontal non-vertical segment */
            d1 = Dir( Poly[i], Poly[i+1], Poly[(i+2)%n], Poly[(i+3)%n],
                        Poly[j%n], Poly[(j+1)%n] );
            d2 = Dir( Poly[i], Poly[i+1], Poly[(i+2)%n], Poly[(i+3)%n],
                        Poly[(i+4)%n], Poly[(i+5)%n] );
            if( d1 && d2 && (d1 != d2) )        BreakAfter = 1;
        }
#endif
        if( (L0 > MaxLen) && (L1 > MaxLen) ) {
            /* Two long segments next to each other */
            BreakBefore = 1;
        }
        if( BreakAfter || BreakBefore ) {
            if( (i - p0) > 2 ) {
                j = SmoothOne( Poly, n, p0, i, &PX, &PY );
            }
            else {
                j = 0;
            }

            if( BreakAfter )    p0 = i + 2;
            else                p0 = i;

            if( j < p0 ) {
                PX = Poly[ p0   %n];
                PY = Poly[(p0+1)%n];
            }
        }
    }

    /* Smooth last segment, if needed */
    if( (n - p0) > 4 ) {
        (void)SmoothOne( Poly, n, p0, n-2, &PX, &PY );
    }

    /* Post-process to remove 'square waves' */
    for( i = 0; i < n; i += 2 ) {
        /* Skip coincident points */
        for(    p0 = i + 2;
                (p0 < n) && (Poly[p0] == Poly[i]) && (Poly[p0+1] == Poly[i+1]);
                p0 += 2 )
        {
            /* NOTHING */
        }

        /* Check to see if enough points left for a square wave */
        if( p0 >= (n-6) )       break;

        /* Check to see if it's a diagonal line */
        if( (Poly[p0] != Poly[i]) && (Poly[p0+1] != Poly[i+1]) ) continue;

        p00 = p0;

        if( Poly[i] == Poly[p0] ) {
            /* Vertical edge */
            for( /* NO INIT */; p0 < (n-6); p0 += 8 ) {
                p1 = p0 + 2; p2 = p1 + 2; p3 = p2 + 2;
                if( Poly[p1+1] != Poly[p0+1] )  break;
                if( Poly[p2] != Poly[p1] )      break;
                if( Poly[p3+1] != Poly[p2+1] )  break;
                DX0 = Poly[p1] - Poly[p0];
                DX1 = Poly[p2] - Poly[p3];
                if( DX0 != DX1 )                break;
                if( DX0 > 1 )                   break;
                if( DX0 < -1 )                  break;
            }
            if( p0 >= n )       p0 = n - 2;
            if( p0 > p00 ) {
                FixOne( Poly, n, i, p0 );
                i = p0;
            }
        }
        else {
            /* Horizontal edge */
            for( /* NO INIT */; p0 < (n-6); p0 += 8 ) {
                p1 = p0 + 2; p2 = p1 + 2; p3 = p2 + 2;
                if( Poly[p1] != Poly[p0] )      break;
                if( Poly[p2+1] != Poly[p1+1] )  break;
                if( Poly[p3] != Poly[p2] )      break;
                DY0 = Poly[p1+1] - Poly[p0+1];
                DY1 = Poly[p2+1] - Poly[p3+1];
                if( DY0 != DY1 )                break;
                if( DY0 > 1 )                   break;
                if( DY0 < -1 )                  break;
            }
            if( p0 >= n )       p0 = n - 2;
            if( p0 > p00 ) {
                FixOne( Poly, n, i, p0 );
                i = p0;
            }
        }
    }

    /* Remove coincident and collinear points */
    for( i = p0 = 2; i < n; i += 2 ) {
        /* Skip coincident points */
        while((i < n)&&(Poly[i] == Poly[p0-2])&&(Poly[i+1] == Poly[p0-1])) {
            i += 2;
        }
        if( i >= n )    break;

        /* Skip collinear points */
        DX0 = Poly[i  ] - Poly[p0-2];
        DY0 = Poly[i+1] - Poly[p0-1];
        DY0 = DY1 = (DX0 == 0) ? MAXFLOAT : DY0 / DX0;
        while( (i < n) && fabs(DY0-DY1) < DELTA ) {
            i += 2;
            if( i >= n )        break;
            DX1 = Poly[i  ] - Poly[p0-2];
            DY1 = Poly[i+1] - Poly[p0-1];
            DY1 = (DX1 == 0) ? MAXFLOAT : DY1 / DX1;
        }
        i -= 2;

        if( i != p0 ) {
            Poly[p0  ] = Poly[i  ];
            Poly[p0+1] = Poly[i+1];
        }
        p0 += 2;
    }

    if( (Poly[0] == Poly[p0-2]) && (Poly[1] == Poly[p0-1]) ) {
        p0 -= 2;
    }
    return p0 / 2;
}


/*** EOF polysmooth.c ***/
