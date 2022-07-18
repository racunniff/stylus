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

int DoGSave( void )
{
    if( NumGSave >= MAXGSAVES ) return -E_LIMITCHECK;
    NumGSave++;
    GSaveStack[NumGSave] = CurrState;
    CurrState.PathBot = CurrState.NumPath;
    CurrState.PathMod = 0;
    CurrState.Clipped = 0;
    return NumGSave;
}


int DoGRestore( void )
{
    int
        i;
    short
        PathMod;

    if( NumGSave < 0 )  return -E_LIMITCHECK;

    if( CurrState.Clipped )     PV_EndClip();

    PathMod = CurrState.PathMod;
    CurrState = GSaveStack[NumGSave];
    CurrState.PathMod = PathMod;

    NumGSave--;
    return 0;
}


int DoGRestoreAll( int Which )
{
    short
        PathMod;

    if( (Which < 0) || (Which > NumGSave) )     return -E_LIMITCHECK;

    PathMod = CurrState.PathMod;
    CurrState = GSaveStack[Which];
    CurrState.PathMod = PathMod;

    NumGSave = Which;                   /* IE don't pop it */
    return 0;
}


void DoInitGraphics( void )
{
    CurrState.CTM[0] = 10.0;    CurrState.ICTM[0] = 0.1;
    CurrState.CTM[1] = 0.0;     CurrState.ICTM[1] = 0.0;
    CurrState.CTM[2] = 0.0;     CurrState.ICTM[2] = 0.0;
    CurrState.CTM[3] = 10.0;    CurrState.ICTM[3] = 0.1;
    CurrState.CTM[4] = 0.0;     CurrState.ICTM[4] = 0.0;
    CurrState.CTM[5] = 0.0;     CurrState.ICTM[5] = 0.0;
    CurrState.CC = CurrState.CM = CurrState.CY = 0.0;
    CurrState.CK = 1.0;
    CurrState.LineWidth = 1.0;
    CurrState.ICTM_Valid = 1;
    CurrState.NumDash = 0;
    CurrState.LineJoin = 0;
}


#define max3(a,b,c)     ((a>b?a:b)>c?(a>b?a:b):c)
#define min3(a,b,c)     ((a<b?a:b)<c?(a<b?a:b):c)

void RGBtoCMYK( double R, double G, double B,
                float *C, float *M, float *Y, float *K )
{
    float
        c, m, y, k;

    c = 1.0 - R;
    m = 1.0 - G;
    y = 1.0 - B;
    k = min3(c,m,y);
    *C = c - k;
    *M = m - k;
    *Y = y - k;
    *K = k;
}



void CMYKtoRGB( double C, double M, double Y, double K,
                float *R, float *G, float *B )
{
    C += K; M += K; Y += K;
    if( C > 255 )       C = 255;
    if( M > 255 )       M = 255;
    if( Y > 255 )       Y = 255;

    *R = 255 - C;
    *G = 255 - M;
    *B = 255 - Y;
}


void HSLtoRGB( double h, double s, double l, float *r, float *g, float *b )
{
    float
        frac,
        lx, ly, lz;

    h = 6*h;
    frac = h - (int)h;
    lx = l * (1 - s);
    ly = l * (1 - s*frac);
    lz = l * (1 - s * (1 - frac));
    switch( (int)h ) {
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


void RGBtoHSL( double r, double g, double b, float *h, float *s, float *l )
{
    float
        x, tr, tg, tb;

    *h = 0.0;  *s = 1.0;  *l = max3(r,g,b);
    x = min3(r,g,b);
    if( *l != 0.0 ) {
        *s = (*l - x) / *l;
        if( *s != 0.0 ) {
            tr = (*l - r) / (*l - x);
            tg = (*l - g) / (*l - x);
            tb = (*l - b) / (*l - x);
            if( r == *l )
                *h = (g == x ? 5 + tb : 1 - tg);
            else if( g == *l )
                *h = (b == x ? 1 + tr : 3 - tb);
            else
                *h = (r == x ? 3 + tg : 5 - tr);
            *h /= 6.0;
        }
    }
}

/* Magic number for spline points */
#define ALPHA           0.5522847498308

static void
    CutSpline( float *, double, int );

int DoArc(      double cx, double cy,   /* Center point */
                double rad,             /* Size */
                double a1, double a2,   /* Starting angle, terminating angle */
                int rev         )       /* Reverse array? */
{
    static float
        res[20],
        quads[4][8] = { /* Spline form of quadrants of unit circle */
            {   1.0,    0.0,
                1.0,    ALPHA,
                ALPHA,  1.0,
                0.0,    1.0,    },
            {   0.0,    1.0,
                -ALPHA, 1.0,
                -1.0,   ALPHA,
                -1.0,   0.0,    },
            {   -1.0,   0.0,
                -1.0,   -ALPHA,
                -ALPHA, -1.0,
                0.0,    -1.0,   },
            {   0.0,    -1.0,
                ALPHA,  -1.0,
                1.0,    -ALPHA,
                1.0,    0.0,    },
        };
    float
        t,
        p1, p2;         /* Percentages of spline */
    int
        i,              /* Array counter */
        n,              /* Number of points in result */
        p,              /* Current point in output */
        q,              /* Quadrant counter */
        q1, q2;         /* Quadrants of the angles */

    if( rev )   { t = a1; a1 = a2; a2 = t; }

    /* Normalize the angles to 0-359.999... */
    while( a1 < 0. )    a1 += 360.;
    while( a2 < 0. )    a2 += 360.;
    while( a1 >= 360. ) a1 -= 360.;
    while( a2 >= 360. ) a2 -= 360.;

    /* Get the quadrants */
    q1 = 0.5 + (a1 - 45.) / 90.;        q2 = 0.5 + (a2 - 45.) / 90.;

    /* Normalize quadrants to 0-3 (above calculation sometimes yields -1...) */
    q1 = (q1 + 4) % 4;          q2 = (q2 + 4) % 4;

    /* Kludge to get around corner case at 0 */
    if( (q1 == 3) && (a1 < 180.) ) {
        a1 += 360.;
    }
    if( (q2 == 3) && (a2 < 180.) ) {
        a2 += 360.;
    }

    if( q1 == q2 ) {
        if( a1 == a2 ) {
            /* Arc is a full ellipse */
            for( q = 0; q < 4; q++ ) {
                for( i = 0; i < 8; i += 2 ) {
                    res[8*q+i  ] = cx + quads[q][i  ] * rad;
                    res[8*q+i+1] = cy + quads[q][i+1] * rad;
                }
            }
            n = 16;
            goto EndArc;
        }
        else if( a1 < a2 ) {
            /* Arc lies entirely within the quadrant */
            for( i = 0; i < 8; i += 2 ) {
                res[i  ] = cx + quads[q1][i  ] * rad;
                res[i+1] = cy + quads[q1][i+1] * rad;
            }

            /* Get a2 as delta angle, a1 as angle within quadrant */
            a2 = a2 - a1;       a1 = a1 - 90.*q1;

            /* Calculate percentages */
            p1 = a1 / 90.;      p2 = a2 / (90.-a1);

            /* Cut the spline according to percentages */
            CutSpline( res, p1, 1 );
            CutSpline( res, p2, 0 );
            n = 4;
            goto EndArc;
        }
    }

    /* Put first point in */
    n = 0;

    /* Fill in first quadrant */
    for( i = 0; i < 8; i += 2 ) {
        res[i  ] = cx + quads[q1][i  ] * rad;
        res[i+1] = cy + quads[q1][i+1] * rad;
    }

    /* Get a1 as angle within quadrant, p1 as percentage */
    a1 = a1 - 90.*q1;   p1 = a1 / 90.;

    /* Cut the spline */
    CutSpline( res, p1, 1 );

    /* Increment n */
    n += 4;

    /* Fill in solid portions */
    for( q = (q1 + 1) % 4; q != q2; q = (q + 1) % 4 ) {
        for( i = 0; i < 8; i += 2 ) {
            res[2*n+i  ] = cx + quads[q][i  ] * rad;
            res[2*n+i+1] = cy + quads[q][i+1] * rad;
        }

        /* Increment n */
        n += 4;
    }

    /* Fill in last quadrant */
    for( i = 0; i < 8; i += 2 ) {
        res[2*n+i  ] = cx + quads[q2][i  ] * rad;
        res[2*n+i+1] = cy + quads[q2][i+1] * rad;
    }

    /* Get a2 as angle within quadrant, p2 as percentage */
    a2 = a2 - 90.*q2;   p2 = a2 / 90.;

    /* Cut the spline */
    CutSpline( res + 2*n, p2, 0 );

    /* Increment n */
    n += 4;

EndArc :
    if( (CurrState.NumPath + 3*n/4 + 1) >= CurrState.MaxPath ) {
        return -E_LIMITCHECK;
    }
    p = CurrState.NumPath;
    if( p ) {
        CurrState.Indicators[p] = P_LINETO;
    }
    else {
        CurrState.Indicators[p] = P_MOVETO;
    }

    if( rev ) {
        CurrState.Path[2*p  ] = res[2*n-2];
        CurrState.Path[2*p+1] = res[2*n-1];
        Transform( CurrState.Path+2*p, CurrState.Path+2*p+1, CurrState.CTM );
        p++;

        for( i = n - 4; i >= 0; i -= 4 ) {
            CurrState.Path[2*p  ] = res[2*i+4];
            CurrState.Path[2*p+1] = res[2*i+5];
            CurrState.Path[2*p+2] = res[2*i+2];
            CurrState.Path[2*p+3] = res[2*i+3];
            CurrState.Path[2*p+4] = res[2*i  ];
            CurrState.Path[2*p+5] = res[2*i+1];
            Transform( CurrState.Path+2*p, CurrState.Path+2*p+1,
                                CurrState.CTM );
            Transform( CurrState.Path+2*p+2, CurrState.Path+2*p+3,
                                CurrState.CTM );
            Transform( CurrState.Path+2*p+4, CurrState.Path+2*p+5,
                                CurrState.CTM );
            CurrState.Indicators[p  ] = P_CURVETO;
            CurrState.Indicators[p+1] = P_CURVETO;
            CurrState.Indicators[p+2] = P_CURVETO;
            p += 3;
        }
    }
    else {
        CurrState.Path[2*p  ] = res[0];
        CurrState.Path[2*p+1] = res[1];
        Transform( CurrState.Path+2*p, CurrState.Path+2*p+1, CurrState.CTM );
        p++;

        for( i = 0; i < n; i += 4 ) {
            CurrState.Path[2*p  ] = res[2*i+2];
            CurrState.Path[2*p+1] = res[2*i+3];
            CurrState.Path[2*p+2] = res[2*i+4];
            CurrState.Path[2*p+3] = res[2*i+5];
            CurrState.Path[2*p+4] = res[2*i+6];
            CurrState.Path[2*p+5] = res[2*i+7];
            Transform( CurrState.Path+2*p, CurrState.Path+2*p+1,
                                CurrState.CTM );
            Transform( CurrState.Path+2*p+2, CurrState.Path+2*p+3,
                                CurrState.CTM );
            Transform( CurrState.Path+2*p+4, CurrState.Path+2*p+5,
                                CurrState.CTM );
            CurrState.Indicators[p  ] = P_CURVETO;
            CurrState.Indicators[p+1] = P_CURVETO;
            CurrState.Indicators[p+2] = P_CURVETO;
            p += 3;
        }
    }

    CurrState.NumPath = p;
    CurrState.X = CurrState.Path[2*p-2];
    CurrState.Y = CurrState.Path[2*p-1];
    return 0;
}


static void CutSpline( float *spl, double pct, int after )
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
    P1x = spl[0]*pct1 + spl[2]*pct;
    P1y = spl[1]*pct1 + spl[3]*pct;
    P2x = spl[2]*pct1 + spl[4]*pct;
    P2y = spl[3]*pct1 + spl[5]*pct;
    P3x = spl[4]*pct1 + spl[6]*pct;
    P3y = spl[5]*pct1 + spl[7]*pct;

    Q1x = P1x*pct1 + P2x*pct;
    Q1y = P1y*pct1 + P2y*pct;
    Q2x = P2x*pct1 + P3x*pct;
    Q2y = P2y*pct1 + P3y*pct;

    Rx = Q1x*pct1 + Q2x*pct;
    Ry = Q1y*pct1 + Q2y*pct;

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


/*** EOF graphics.c ***/
