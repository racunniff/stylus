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

/*#define       D_SQUARED*/

extern jmp_buf
    ErrorLoc;

static float
    *Res,
    MIN_SIZE,
    MIN_2,
    FUZZ;
static int
    NumRes,
    ResAlloc;

/* Forward declarations */
static void
    InitialGuess(       float, float,
                        float, float,
                        float, float,
                        float, float,
                        float *, float *,
                        float *, float *        );
static int
    Correct(    float *, float *, int, int,
                float, float,
                float, float, int * );

static float
    Mypot( float, float, float, float );
static void
    FitBez( float *, int );
static int
    CheckLine( float *, int, float );

static void AddInd( void )
{
    float
        *Temp;

    if( NumRes >= ResAlloc ) {
        if( ResAlloc ) {
            ResAlloc *= 2;
            Temp = nalloc( ResAlloc * 2 * sizeof(float) );
            if( Temp ) {
                memcpy( Temp, Res, 2*NumRes*sizeof(float) );
                nfree( Res );
            }
            Res = Temp;
        }
        else {
            ResAlloc = 16;
            Res = nalloc( ResAlloc * 2 * sizeof(FLOAT) );
        }
    }

    if( Res ) {
        ((long *)Res)[2*NumRes] = DR2D_IND;
        ((long *)Res)[2*NumRes+1] = DR2D_SPLINE;
        NumRes++;
    }
    else {
        Error( "AddInd: no mem", "OK" );
        longjmp( ErrorLoc, 1 );
    }
}


static void AddOnePt( float X, float Y )
{
    float
        *Temp;

    if( NumRes >= ResAlloc ) {
        if( ResAlloc ) {
            ResAlloc *= 2;
            Temp = nalloc( ResAlloc * 2 * sizeof(float) );
            if( Temp ) {
                memcpy( Temp, Res, 2*NumRes*sizeof(float) );
                nfree( Res );
            }
            Res = Temp;
        }
        else {
            ResAlloc = 16;
            Res = nalloc( ResAlloc * 2 * sizeof(FLOAT) );
        }
    }

    if( Res ) {
        if( !NumRes || (Res[2*NumRes-2] != X) || (Res[2*NumRes-1] != Y) ) {
            Res[2*NumRes] = X;
            Res[2*NumRes+1] = Y;
            NumRes++;
        }
    }
    else {
        Error( "AddOnePt: no mem", "OK" );
        longjmp( ErrorLoc, 1 );
    }
}


int FitCurve( float *Poly, float **DPoints, int N, int Closed )
{
    float
        Break, Ang, PrevAng, CurrAng;
    int
        i, p0;

    MIN_SIZE = CurveFit;
    MIN_2 = (CurveFit)*(CurveFit);
    FUZZ = CurveFit / 2;
    if( FUZZ == 0. ) {
        return -1;
    }

    NumRes = ResAlloc = 0;
    Res = 0;
    CurrAng = atan2( Poly[3]-Poly[1], Poly[2]-Poly[0] );
    Break = BreakAngle;
    for( i = 2, p0 = 0; i < N; i++ ) {
        PrevAng = CurrAng;
        CurrAng = atan2( Poly[2*i+1]-Poly[2*i-1], Poly[2*i]-Poly[2*i-2] );
        Ang = CurrAng - PrevAng;
        if( Ang > 180. ) {
            Ang = 360. - Ang;
        }
        else if( Ang < -180. ) {
            Ang = 360. + Ang;
        }
        if( Ang < 0 )   Ang = -Ang;
        if( Ang >= Break ) {
            if( ((i - p0) > 2) && !CheckLine( Poly + 2*p0, i-p0, LineFit ) ) {
                /* Try to fit beziers to it */
                FitBez( Poly + 2*p0, i-p0 );
            }
            else {
                /* Just add a point */
                if( !NumRes ) {
                    AddOnePt( Poly[0], Poly[1] );
                }
                AddOnePt( Poly[2*i-2], Poly[2*i-1] );
            }
            p0 = i - 1;
        }
    }

    if( ((N - p0) > 2) && !CheckLine( Poly + 2*p0, N-p0, LineFit ) ) {
        FitBez( Poly + 2*p0, N-p0 );
    }
    else {
        if( !NumRes ) {
            AddOnePt( Poly[0], Poly[1] );
        }
        AddOnePt( Poly[2*N-2], Poly[2*N-1] );
    }
    *DPoints = Res;
    return NumRes;
}


static void GetParam(   float *Poly, int start, int end,
                        float *Where, float t,
                        float *tx, float *ty )
{
    int
        i;
    float
        x0, y0, x1, y1,
        d, x;

    d = Where[end] - Where[start];
    t = (t)*(d);
    for( i = start; i <= end; i++ ) {
        x = Where[i] - Where[start];
        if( x >= t )    break;
    }
    if( i == start ) {
        *tx = Poly[2*start];
        *ty = Poly[2*start+1];
    }
    else if( i > end ) {
        *tx = Poly[2*end];
        *ty = Poly[2*end+1];
    }
    else if( x <= t ) {
        *tx = Poly[2*i];
        *ty = Poly[2*i+1];
    }
    else {
        x0 = Poly[2*i-2];
        y0 = Poly[2*i-1];
        x1 = Poly[2*i  ];
        y1 = Poly[2*i+1];
        x = Where[i-1] - Where[start];
        d = Where[i] - Where[start];
        x = (t-x)/(d-x);
        *tx = (x0)*(1.-x) + (x1)*(x);
        *ty = (y0)*(1.-x) + (y1)*(x);
    }
}


static void FitBez( float *Poly, int N )
{
    float
        c2x, c2y, c3x, c3y,
        d2x, d2y, d3x, d3y,
        clen,
        *Where;
    int
        p0, p100,
        i, maxpt;

    Where = nalloc( N * sizeof(float) );
    if( !Where ) {
        Error( "FitBez: no mem", "OK" );
        longjmp( ErrorLoc, 1 );
    }

    for( i = 0, clen = 0; i < (N-1); i++ ) {
        Where[i] = clen;
        clen += Mypot(  Poly[2*i],      Poly[2*i+1],
                        Poly[2*i+2],    Poly[2*i+3] );
    }
    Where[N-1] = clen;

    p0 = 0;             p100 = N - 1;

    while( p0 < (N - 1) ) {
        /* See if there are too few points to contemplate... */
        switch( p100 - p0 ) {
        case 1 :
            AddOnePt( Poly[2*p0], Poly[2*p0+1] );
            /* FALLTHROUGH */
        case 0 :
            p0 = p100;  p100 = N - 1;
            continue;

        default :
            GetParam( Poly, p0, p100, Where, 0.3333, &d2x, &d2y );
            GetParam( Poly, p0, p100, Where, 0.6667, &d3x, &d3y );

            InitialGuess(       Poly[2*p0],     Poly[2*p0+1],
                                d2x, d2y, d3x, d3y,
                                Poly[2*p100],   Poly[2*p100+1],
                                &c2x, &c2y, &c3x, &c3y );
            break;
        }

        if( Correct( Poly, Where, p0, p100, c2x, c2y, c3x, c3y, &maxpt ) ) {
            /* This guess is close enough */
            AddInd();
            AddOnePt( Poly[2*p0], Poly[2*p0+1] );
            AddOnePt( c2x, c2y );
            AddOnePt( c3x, c3y );
            AddOnePt( Poly[2*p100], Poly[2*p100+1] );
            p0 = p100;  p100 = N - 1;
        }
        else {
            /* Not good enough; subdivide and try again */
            p100 = maxpt;
        }
    }

    AddOnePt( Poly[2*N-2], Poly[2*N-1] );
    nfree( Where );
}


static void InitialGuess(       float p1x, float p1y,
                                float p2x, float p2y,
                                float p3x, float p3y,
                                float p4x, float p4y,
                                float *c2x, float *c2y,
                                float *c3x, float *c3y )
{
    float
        x1x, x1y, x2x, x2y;

    if( (p2x == p3x) && (p2y == p3y) ) {
        /* Calculate a quadratic */
        x1x = 2 * p2x - (p1x + p4x) / 2;
        x1y = 2 * p2y - (p1y + p4y) / 2;

        /* Convert it to a cubic */
        *c2x = (2*x1x + p1x) / 3;
        *c2y = (2*x1y + p1y) / 3;
        *c3x = (2*x1x + p4x) / 3;
        *c3y = (2*x1y + p4y) / 3;
    }
    else {
        /* Assume we are at 1/3 and 2/3 */
        x1x = 27*p3x - p1x - 8*p4x;             x1y = 27*p3y - p1y - 8*p4y;
        x2x = 27*p2x - 8*p1x - p4x;             x2y = 27*p2y - 8*p1y - p4y;

        *c2x = x2x / 9 - x1x / 18;              *c2y = x2y / 9 - x1y / 18;
        *c3x = x1x / 9 - x2x / 18;              *c3y = x1y / 9 - x2y / 18;
    }
}


static int Correct(     float *Poly, float *Lengths,
                        int p0, int p3,
                        float c2x, float c2y,
                        float c3x, float c3y,
                        int *maxpt )
{
    int
        i, max;
    float
        t0, t1, len, t,
        p00t_x, p00t_y, p0t1_x, p0t1_y,
        pt11_x, pt11_y, p0tt_x, p0tt_y,
        ptt1_x, ptt1_y,
        x, y,
        c1x, c1y, c4x, c4y,
        dist, maxdist;

    c1x = Poly[2*p0]; c1y = Poly[2*p0+1];
    c4x = Poly[2*p3]; c4y = Poly[2*p3+1];
    t0 = Lengths[p0]; len = Lengths[p3] - t0;
    max = 0; maxdist = 0.;
    for( i = p0+1; i < p3; i++ ) {
        t = (Lengths[i]-t0)/(len);
        t1 = 1. - t;

        p00t_x = (t1)*(c1x) + (t)*(c2x);
        p00t_y = (t1)*(c1y) + (t)*(c2y);
        p0t1_x = (t1)*(c2x) + (t)*(c3x);
        p0t1_y = (t1)*(c2y) + (t)*(c3y);
        pt11_x = (t1)*(c3x) + (t)*(c4x);
        pt11_y = (t1)*(c3y) + (t)*(c4y);

        p0tt_x = (t1)*(p00t_x) + (t)*(p0t1_x);
        p0tt_y = (t1)*(p00t_y) + (t)*(p0t1_y);
        ptt1_x = (t1)*(p0t1_x) + (t)*(pt11_x);
        ptt1_y = (t1)*(p0t1_y) + (t)*(pt11_y);

        x = (t1)*(p0tt_x) + (t)*(ptt1_x);
        y = (t1)*(p0tt_y) + (t)*(ptt1_y);

        dist = Mypot( x, y, Poly[2*i], Poly[2*i+1] );

        if( dist > maxdist ) {
            maxdist = dist;
            max = i;
        }
    }

    *maxpt = max;

#ifdef D_SQUARED
    if( maxdist > MIN_2 )       return 0;
        maxdist = 2*MIN_2;
#else
    if( maxdist > MIN_SIZE )    return 0;
        maxdist = (1.42)*(MIN_SIZE);
#endif

    /* Check centers */
    for( i = p0; i < p3; i++ ) {
        t = (Lengths[i]-t0)/(len);
        t += (Lengths[i+1]-t0)/(len);
        t /= 2;
        t1 = 1. - t;
        p00t_x = (t1)*(c1x) + (t)*(c2x);
        p00t_y = (t1)*(c1y) + (t)*(c2y);
        p0t1_x = (t1)*(c2x) + (t)*(c3x);
        p0t1_y = (t1)*(c2y) + (t)*(c3y);
        pt11_x = (t1)*(c3x) + (t)*(c4x);
        pt11_y = (t1)*(c3y) + (t)*(c4y);

        p0tt_x = (t1)*(p00t_x) + (t)*(p0t1_x);
        p0tt_y = (t1)*(p00t_y) + (t)*(p0t1_y);
        ptt1_x = (t1)*(p0t1_x) + (t)*(pt11_x);
        ptt1_y = (t1)*(p0t1_y) + (t)*(pt11_y);

        x = (t1)*(p0tt_x) + (t)*(ptt1_x);
        y = (t1)*(p0tt_y) + (t)*(ptt1_y);

        dist = Mypot( x, y,     (Poly[2*i  ]+Poly[2*i+2])/2,
                                (Poly[2*i+1]+Poly[2*i+3])/2 );
        if( dist > maxdist )    return 0;
    }
    return 1;
}


static float Mypot( float x1, float y1, float x2, float y2 )
{
    x2 -= x1;   y2 -= y1;

#ifdef D_SQUARED
    return (x2)*(x2) + (y2)*(y2);
#else
    return (sqrtf( x2*x2 + y2*y2 ));
#endif
}


static int CheckLine( float *Points, int N, float Closeness )
{
    int
        i;
    double
        L0, L1, L2,
        X1, Y1, X2, Y2,
        Tol, Dist;

    if( N < 3 ) {
        return 1;
    }

    X1 = (Points[0]);   Y1 = (Points[1]);
    X2 = (Points[2*N-2]);       Y2 = (Points[2*N-1]);
    if( (X1 == X2) && (Y1 == Y2) )      return 0;

    /* Equation of line */
    L0 = Y2 - Y1;
    L1 = X1 - X2;
    L2 = X2*Y1 - X1*Y2;

    /* Tolerance of line fit */
    Tol = (Closeness) * sqrtf( L0*L0 + L1*L1 );

    /* Check each point */
    /* TBD: Need to check to see whether point is past endpoints */
    for( i = 0; i < N; i++ ) {
        Dist = L0 * (Points[2*i]) + L1 * (Points[2*i+1]) + L2;
        if( Dist < 0 )  Dist = -Dist;
        if( Dist > Tol ) {
            return 0;
        }
    }
    return 1;
}


/*** EOF curvefit.c ***/


