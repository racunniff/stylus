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
#include <math.h>
#include "pvmath.h"
#include "viewport.h"

/* Magic number for spline points */
#define ALPHA           0.5522847498308

static void
    CutSpline( float *, float, int );

int vp_arc(     float cx, float cy,     /* Center point */
                float dx, float dy,     /* Length of axes */
                float a1, float a2,     /* Starting angle, terminating angle */
                float *res,             /* Result array */
                int fill        )       /* Should it be closed/filled? */
{
    static float
        quads[4][8] = { /* Spline form of quadrants of unit circle */
            {   1.0,    0.0,
                1.0,    (-ALPHA),
                (ALPHA),        -1.0,
                0.0,    -1.0,   },
            {   0.0,    -1.0,
                (-ALPHA),       -1.0,
                -1.0,   (-ALPHA),
                -1.0,   0.0,    },
            {   -1.0,   0.0,
                -1.0,   (ALPHA),
                (-ALPHA),       1.0,
                0.0,    1.0,    },
            {   0.0,    1.0,
                (ALPHA),        1.0,
                1.0,    (ALPHA),
                1.0,    0.0,    },
        };
    float
        p1, p2;         /* Percentages of spline */
    int
        i,              /* Array counter */
        n,              /* Number of points in result */
        q,              /* Quadrant counter */
        q1, q2;         /* Quadrants of the angles */

    /* Normalize the angles to 0-359.999... */
    while( a1 < 0 )             a1 += 360.;
    while( a2 < 0 )             a2 += 360.;
    while( a1 >= 360. ) a1 -= 360.;
    while( a2 >= 360. ) a2 -= 360.;

    /* Get the quadrants */
    q1 = (int)rintf( (a1 - 45.) / 90 ); q2 = (int)rintf( (a2 - 45.) / 90 );

    /* Normalize quadrants to 0-3 (above calculation sometimes yields -1...) */
    q1 = (q1 + 4) % 4;          q2 = (q2 + 4) % 4;

    /* Kludge to get around corner case at 0 */
    if( (q1 == 3) && (a1 < 180) ) {
        a1 += 360.;
    }
    if( (q2 == 3) && (a2 < 180) ) {
        a2 += 360.;
    }

    if( q1 == q2 ) {
        if( a1 == a2 ) {
            /* Arc is a full ellipse */
            for( q = 0; q < 4; q++ ) {
                SET_IND( res, 5*q );
                SET_FLG( res, 5*q, IND_SPLINE );
                for( i = 0; i < 8; i += 2 ) {
                    res[10*q+i+2] = cx + (quads[q][i])*(dx);
                    res[10*q+i+3] = cy + (quads[q][i+1])*(dy);
                }
            }
            return 20;
        }
        else if( a1 < a2 ) {
            /* Arc lies entirely within the quadrant */
            if( fill ) {
                n = 1;  res[0] = cx;    res[1] = cy;
            }
            else {
                n = 0;
            }
            SET_IND( res, n );
            SET_FLG( res, n, IND_SPLINE );
            for( i = 0; i < 8; i += 2 ) {
                res[2*n+i+2] = cx + (quads[q1][i])*(dx);
                res[2*n+i+3] = cy + (quads[q1][i+1])*(dy);
            }

            /* Get a2 as delta angle, a1 as angle within quadrant */
            a2 = a2 - a1;       a1 = a1 - 90.*q1;

            /* Calculate percentages */
            p1 = a1 / 90;       p2 = a2 / (90.-a1);

            /* Cut the spline according to percentages */
            CutSpline( res + 2*n+2, p1, 1 );
            CutSpline( res + 2*n+2, p2, 0 );
            n += 5;
            return n;
        }
    }

    /* Put first point in */
    if( fill ) {
        n = 1;  res[0] = cx;    res[1] = cy;
    }
    else {
        n = 0;
    }

    /* Fill in first quadrant */
    SET_IND( res, n );
    SET_FLG( res, n, IND_SPLINE );

    for( i = 0; i < 8; i += 2 ) {
        res[2*n+2+i] = cx + (quads[q1][i])*(dx);
        res[2*n+3+i] = cy + (quads[q1][i+1])*(dy);
    }

    /* Get a1 as angle within quadrant, p1 as percentage */
    a1 = a1 - 90.*q;    p1 = a1 / 90;

    /* Cut the spline */
    CutSpline( res + 2*n + 2, p1, 1 );

    /* Increment n */
    n += 5;

    /* Fill in solid portions */
    for( q = (q1 + 1) % 4; q != q2; q = (q + 1) % 4 ) {
        SET_IND( res, n );
        SET_FLG( res, n, IND_SPLINE );

        for( i = 0; i < 8; i += 2 ) {
            res[2*n+2+i] = cx + (quads[q][i])*(dx);
            res[2*n+3+i] = cy + (quads[q][i+1])*(dy);
        }

        /* Increment n */
        n += 5;
    }

    /* Fill in last quadrant */
    SET_IND( res, n );
    SET_FLG( res, n, IND_SPLINE );

    for( i = 0; i < 8; i += 2 ) {
        res[2*n+2+i] = cx + (quads[q2][i])*(dx);
        res[2*n+3+i] = cy + (quads[q2][i+1])*(dy);
    }

    /* Get a2 as angle within quadrant, p2 as percentage */
    a2 = a2 - 90.*q2;   p2 = a2 / 90;

    /* Cut the spline */
    CutSpline( res + 2*n + 2, p2, 0 );

    /* Increment n */
    n += 5;

    return n;
}

static void CutSpline( float *spl, float pct, int after )
{
    float
        pct1,
        P1x, P1y,
        P2x, P2y,
        P3x, P3y,
        Q1x, Q1y,
        Q2x, Q2y,
        Rx, Ry;

    pct1 = 1. - pct;
    P1x = (spl[0])*(pct1) + (spl[2])*(pct);
    P1y = (spl[1])*(pct1) + (spl[3])*(pct);
    P2x = (spl[2])*(pct1) + (spl[4])*(pct);
    P2y = (spl[3])*(pct1) + (spl[5])*(pct);
    P3x = (spl[4])*(pct1) + (spl[6])*(pct);
    P3y = (spl[5])*(pct1) + (spl[7])*(pct);

    Q1x = (P1x)*(pct1) + (P2x)*(pct);
    Q1y = (P1y)*(pct1) + (P2y)*(pct);
    Q2x = (P2x)*(pct1) + (P3x)*(pct);
    Q2y = (P2y)*(pct1) + (P3y)*(pct);

    Rx = (Q1x)*(pct1) + (Q2x)*(pct);
    Ry = (Q1y)*(pct1) + (Q2y)*(pct);

    if( after ) {
        spl[0] = Rx;    spl[1] = Ry;
        spl[2] = Q2x;   spl[3] = Q2y;
        spl[4] = P3x;   spl[5] = P3y;
    }
    else {
        spl[2] = P1x;   spl[3] = P1y;
        spl[4] = Q1x;   spl[5] = Q1y;
        spl[6] = Rx;    spl[7] = Ry;
    }
}


/*** EOF arc.c ***/
