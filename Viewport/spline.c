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

/* TBD: Protos... */
void geta4( void );

#define INTERP( A1, A2, U )     (A1 + (A2 - A1) * U)
#define INDEX( M, I, J )        ((M)[5*(I)+(J)])
#define ALPHA                   0.5522847498308         /* Magic */

typedef struct {
    float       x, y;
} XYPoint;

static void ind_free( void **ptr )
{
    if( *ptr )  nfree( *ptr );
    *ptr = 0;
}

//#define       DO_STACK_CHECK

#ifdef DO_STACK_CHECK
extern unsigned long
    __base;                     /* LC dependent */
#endif
static int
    Overflow;

static int CloseEnough( XYPoint *p000, XYPoint *p001,
                        XYPoint *p011, XYPoint *p111, float CurveFlat )
{
#ifdef TRIANGLE_METHOD
    float
        delta1, delta2;

#ifdef DO_STACK_CHECK
    if( (((unsigned long)&delta1) - __base) < 2048 ) {
        Overflow = 1;
        return 1;
    }
#endif

    delta1 =    ((p001->x)*(p011->y) - (p001->y)*(p011->x)) -
                ((p000->x)*(p011->y) - (p000->y)*(p011->x)) +
                ((p000->x)*(p001->y) - (p000->y)*(p001->x));
    if( delta1 < 0 )    delta1 = -delta1;

    delta2 =    ((p111->x)*(p011->y) - (p111->y)*(p011->x)) -
                ((p000->x)*(p011->y) - (p000->y)*(p011->x)) +
                ((p000->x)*(p111->y) - (p000->y)*(p111->x));
    if( delta2 < 0 )    delta2 = -delta2;

    return (delta1 + delta2) < CurveFlat;
#else
    float
        d1x, d1y, d2x, d2y, d3x, d3y,
        l1, l2, l3;

#ifdef STACK_CHECK
    if( (((unsigned long)&d1x) - __base) < 2048 ) {
        Overflow = 1;
        return 1;
    }
#endif

    if( !SplinePixels ) return 1;

    d1x = p000->x - p001->x;    d1y = p000->y - p001->y;
    d2x = p001->x - p011->x;    d2y = p001->y - p011->y;
    d3x = p011->x - p111->x;    d3y = p011->y - p111->y;
    l1 = (d1x)*(d1x) + (d1y)*(d1y);
    l2 = (d2x)*(d2x) + (d2y)*(d2y);
    l3 = (d3x)*(d3x) + (d3y)*(d3y);

    if( l1 < CurveFlat ) {
        if( l2 < CurveFlat )    return 1;
        if( l3 < CurveFlat )    return 1;
        return 0;
    }
    else if( l2 < CurveFlat ) {
        if( l3 < CurveFlat )    return 1;
        return 0;
    }
    return 0;
#endif
}


static int RecurseBez(  XYPoint *p000, XYPoint *p001,
                        XYPoint *p011, XYPoint *p111,
                        float *PPoints, float CurveFlat )
{
    XYPoint
        p00t, p0t1, pt11,
        p0tt, ptt1, pttt;
    float
        t, t1, incr;
    int
        n1, n2, n, i;

    if( CloseEnough( p000, p001, p011, p111, CurveFlat ) ) {
        /* Don't recurse if the trap is close enough to a straight line */
        n = 0;
        incr = ( 1.0 / NumInterp );
        for( t = 0, i = 0; i < NumInterp; i++, t += incr ) {
            t1 = 1. - t;
            p00t.x = (t1)*(p000->x) + (t)*(p001->x);
            p00t.y = (t1)*(p000->y) + (t)*(p001->y);
            p0t1.x = (t1)*(p001->x) + (t)*(p011->x);
            p0t1.y = (t1)*(p001->y) + (t)*(p011->y);
            pt11.x = (t1)*(p011->x) + (t)*(p111->x);
            pt11.y = (t1)*(p011->y) + (t)*(p111->y);
            p0tt.x = (t1)*(p00t.x) + (t)*(p0t1.x);
            p0tt.y = (t1)*(p00t.y) + (t)*(p0t1.y);
            ptt1.x = (t1)*(p0t1.x) + (t)*(pt11.x);
            ptt1.y = (t1)*(p0t1.y) + (t)*(pt11.y);
            pttt.x = (t1)*(p0tt.x) + (t)*(ptt1.x);
            pttt.y = (t1)*(p0tt.y) + (t)*(ptt1.y);
            if( (pttt.x != PPoints[-2]) || (pttt.y != PPoints[-1]) ) {
                *PPoints++ = pttt.x;    *PPoints++ = pttt.y;
                n++;
            }
        }
        *PPoints++ = p111->x;   *PPoints = p111->y;
        n++;
    }
    else {
        p00t.x = (p000->x + p001->x)/2; p00t.y = (p000->y + p001->y)/2;
        p0t1.x = (p001->x + p011->x)/2; p0t1.y = (p001->y + p011->y)/2;
        pt11.x = (p011->x + p111->x)/2; pt11.y = (p011->y + p111->y)/2;

        p0tt.x = (p00t.x + p0t1.x)/2;   p0tt.y = (p00t.y + p0t1.y)/2;
        ptt1.x = (p0t1.x + pt11.x)/2;   ptt1.y = (p0t1.y + pt11.y)/2;
        pttt.x = (p0tt.x + ptt1.x)/2;   pttt.y = (p0tt.y + ptt1.y)/2;

        n1 = RecurseBez( p000, &p00t, &p0tt, &pttt, PPoints, CurveFlat );
        n2 = RecurseBez( &pttt, &ptt1, &pt11, p111, PPoints + 2*n1, CurveFlat );
        n = n1 + n2;
    }

    return n;
}


void _vp_deboor( float *Bez, float t, float *x, float *y )
{
    float
        t1,
        p00t, p01t, p11t,
        p0tt, p1tt;

    t1 = 1. - t;
    p00t = (t1)*(Bez[0]) + (t)*(Bez[2]);
    p01t = (t1)*(Bez[2]) + (t)*(Bez[4]);
    p11t = (t1)*(Bez[4]) + (t)*(Bez[6]);
    p0tt = (t1)*(p00t)   + (t)*(p01t);
    p1tt = (t1)*(p01t)   + (t)*(p11t);
    *x   = (t1)*(p0tt)   + (t)*(p1tt);

    p00t = (t1)*(Bez[1]) + (t)*(Bez[3]);
    p01t = (t1)*(Bez[3]) + (t)*(Bez[5]);
    p11t = (t1)*(Bez[5]) + (t)*(Bez[7]);
    p0tt = (t1)*(p00t)   + (t)*(p01t);
    p1tt = (t1)*(p01t)   + (t)*(p11t);
    *y   = (t1)*(p0tt)   + (t)*(p1tt);
}


static int Bezier( float *BPoints, float *PPoints, float CurveFlat )
{
    XYPoint
        p000, p001, p011, p111;

    p000.x = BPoints[0];        p000.y = BPoints[1];
    p001.x = BPoints[2];        p001.y = BPoints[3];
    p011.x = BPoints[4];        p011.y = BPoints[5];
    p111.x = BPoints[6];        p111.y = BPoints[7];

    *PPoints++ = BPoints[0];    *PPoints++ = BPoints[1];
    return 1 + RecurseBez( &p000, &p001, &p011, &p111, PPoints, CurveFlat );
}


static int RecurseFit(  XYPoint *p000, XYPoint *p001,
                        XYPoint *p011, XYPoint *p111, float CurveFlat )
{
    XYPoint
        p00t, p0t1, pt11,
        p0tt, ptt1, pttt;
    int
        n1, n2, n;

    if( CloseEnough( p000, p001, p011, p111, CurveFlat ) ) {
        /* Don't recurse if the trap is close enough to a straight line */
        n = NumInterp + 1;
    }
    else {
        p00t.x = (p000->x + p001->x)/2; p00t.y = (p000->y + p001->y)/2;
        p0t1.x = (p001->x + p011->x)/2; p0t1.y = (p001->y + p011->y)/2;
        pt11.x = (p011->x + p111->x)/2; pt11.y = (p011->y + p111->y)/2;

        p0tt.x = (p00t.x + p0t1.x)/2;   p0tt.y = (p00t.y + p0t1.y)/2;
        ptt1.x = (p0t1.x + pt11.x)/2;   ptt1.y = (p0t1.y + pt11.y)/2;
        pttt.x = (p0tt.x + ptt1.x)/2;   pttt.y = (p0tt.y + ptt1.y)/2;

        n1 = RecurseFit( p000, &p00t, &p0tt, &pttt, CurveFlat );
        n2 = RecurseFit( &pttt, &ptt1, &pt11, p111, CurveFlat );
        n = n1 + n2;
    }

    return n;
}


static int FindFit( float *DeBoor, float CurveFlat )
{
    int
        n;
    XYPoint
        p000, p001, p011, p111;

    p000.x = DeBoor[0]; p000.y = DeBoor[1];
    p001.x = DeBoor[2]; p001.y = DeBoor[3];
    p011.x = DeBoor[4]; p011.y = DeBoor[5];
    p111.x = DeBoor[6]; p111.y = DeBoor[7];

    n = RecurseFit( &p000, &p001, &p011, &p111, CurveFlat );
    return n;
}


static void FindCurveFlat( int vp, float *CurveFlat )
{
    float
        X, Y1, Y2;

    if( !SplinePixels ) return;

    vp_gtov( vp, 0, 0, &X, &Y1 ); vp_gtov( vp, 0, SplinePixels, &X, &Y2 );
    Y2 -= Y1;
    *CurveFlat = (Y2)*(Y2);
}


static void Forward( float *Mat, int Num, float *XVec, float *YVec )
{
    int
        I;
    float
        Ratio;

    for( I = 0; I < Num - 2; I++ ) {
        /* Fill up the band and the last column */
        Ratio = INDEX( Mat, I+1, 1 ) / INDEX( Mat, I, 2 );
        INDEX( Mat, I+1, 1 ) = 0.;
        INDEX( Mat, I+1, 2 ) =          INDEX( Mat, I+1, 2 )
                                -       Ratio*INDEX( Mat, I, 3 );
        INDEX( Mat, I+1, 4 ) =          INDEX( Mat, I+1, 4 )
                                -       Ratio*INDEX( Mat, I, 4 );
        XVec[ I+1 ] = XVec[ I+1 ] - ( Ratio)*(XVec[ I ] );
        YVec[ I+1 ] = YVec[ I+1 ] - ( Ratio)*(YVec[ I ] );

        /* Fix the last row */
        Ratio = INDEX( Mat, I, 0 ) / INDEX( Mat, I, 2 );
        INDEX( Mat, I, 0 ) = 0.;
        INDEX( Mat, I+1, 0 ) =          INDEX( Mat, I+1, 0 )
                                -       Ratio*INDEX( Mat, I, 3 );
        INDEX( Mat, Num-1, 0 ) =        INDEX( Mat, Num-1, 0 )
                                -       Ratio*INDEX( Mat, I, 4 );
        XVec[ Num - 1 ] = XVec[ Num-1 ] - ( Ratio)*(XVec[ I ] );
        YVec[ Num - 1 ] = YVec[ Num-1 ] - ( Ratio)*(YVec[ I ] );
    }

    /* Fix the last number in the last column */
    Ratio = INDEX( Mat, Num-2, 0 ) / INDEX( Mat, Num-2, 2 );
    INDEX( Mat, Num-2, 0 ) = 0.;
    INDEX( Mat, Num-1, 0 ) =            INDEX( Mat, Num-1, 0 )
                                -       Ratio*INDEX( Mat, Num-2, 4 );
    XVec[ Num - 1 ] = XVec[ Num-1 ] - ( Ratio)*(XVec[ Num-2 ] );
    YVec[ Num - 1 ] = YVec[ Num-1 ] - ( Ratio)*(YVec[ Num-2 ] );
}


static void Backward(   float *Mat, int Num,
                        float *XVec, float *YVec,
                        float *XRes, float *YRes )
{
    float
        Sum;
    int
        I;

    XRes[ Num - 1 ] = XVec[ Num - 1 ] / INDEX( Mat, Num-1, 0 );
    YRes[ Num - 1 ] = YVec[ Num - 1 ] / INDEX( Mat, Num-1, 0 );

    for( I = Num - 2; I >= 0; I-- ) {
        Sum  = XRes[Num - 1] * INDEX( Mat, I, 4 );
        Sum += XRes[I + 1] * INDEX( Mat, I, 3 );
        XRes[ I ] = (XVec[ I ] - Sum) / INDEX(Mat, I, 2);

        Sum  = YRes[Num - 1] * INDEX( Mat, I, 4 );
        Sum += YRes[I + 1] * INDEX( Mat, I, 3 );
        YRes[ I ] = (YVec[ I ] - Sum) / INDEX(Mat, I, 2);
    }
}


static int CalcOpen( float *Joints, int Count, float *BPoints )
{
    int
        I, N;
    float
        *XVec, *YVec,
        *XRes, *YRes,
        *Mat;

    XVec = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    YVec = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    XRes = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    YRes = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    Mat = (float *)nalloc( (unsigned)((Count+5) * 5 * sizeof( float )) );
    if(         (XRes == (float *)0) || (YRes == (float *)0)    ||
                (XVec == (float *)0) || (YRes == (float *)0)    ||
                (Mat == (float *)0) )
    {
        ind_free( (void **)&XVec );     ind_free( (void **)&YVec );
        ind_free( (void **)&XRes );     ind_free( (void **)&YRes );
        ind_free( (void **)&Mat );

        return -1;
    }

    for( I = 0; I < Count; I++ ) {
        XVec[ I ] = ( 6.)*(Joints[ 2 * I ] );
        YVec[ I ] = ( 6.)*(Joints[ 2 * I + 1 ] );
    }

    for( I = 1; I < Count - 1; I++ ) {
        INDEX( Mat, I, 1 ) = 1.;
        INDEX( Mat, I, 2 ) = 4.;
        INDEX( Mat, I, 3 ) = 1.;
    }
    INDEX( Mat,0,1 ) = 0.;
    INDEX( Mat,0,2 ) = 6.;
    INDEX( Mat,0,3 ) = 0.;
    INDEX( Mat, Count-2, 3 ) = 0.;

    for( I = 0; I < Count - 2; I++ ) {
        INDEX( Mat, I, 4 ) = 0.;
    }
    INDEX( Mat, Count-2, 4 ) = 1.;

    for( I = 0; I < Count - 1; I++ ) {
        INDEX( Mat, I, 0 ) = 0.;
    }
    INDEX( Mat, Count-1, 0 ) = 6.;

    Forward( Mat, Count, XVec, YVec );
    Backward( Mat, Count, XVec, YVec, XRes, YRes );

    for( I = N = 0; I < Count - 1; I++, N += 10 ) {
        SET_IND( BPoints, N/2 );
        SET_FLG( BPoints, N/2, IND_SPLINE );
        BPoints[ N+2 ] = Joints[ I*2 ];
        BPoints[ N+3 ] = Joints[ I*2 + 1 ];
        BPoints[ N+4 ] = INTERP( XRes[ I ], XRes[ (I+1)%Count ], 0.3333 );
        BPoints[ N+5 ] = INTERP( YRes[ I ], YRes[ (I+1)%Count ], 0.3333 );
        BPoints[ N+6 ] = INTERP( XRes[ I ], XRes[ (I+1)%Count ], 0.6667 );
        BPoints[ N+7 ] = INTERP( YRes[ I ], YRes[ (I+1)%Count ], 0.6667 );
        BPoints[ N+8 ] = Joints[ I*2 + 2 ];
        BPoints[ N+9 ] = Joints[ I*2 + 3 ];
    }

    ind_free( (void **)&XVec ); ind_free( (void **)&YVec );
    ind_free( (void **)&XRes ); ind_free( (void **)&YRes );
    ind_free( (void **)&Mat );

    return (Count - 1) * 3;
}


static int CalcClosed( float *Joints, int Count, float *BPoints )
{
    int
        I, N;
    float
        *XVec, *YVec,
        *XRes, *YRes,
        *Mat;

    XVec = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    YVec = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    XRes = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    YRes = (float *)nalloc( (unsigned)((Count+5) * sizeof( float )) );
    Mat = (float *)nalloc( (unsigned)((Count+5) * 5 * sizeof( float )) );
    if(         (XRes == (float *)0) || (YRes == (float *)0)    ||
                (XVec == (float *)0) || (YRes == (float *)0)    ||
                (Mat == (float *)0) )
    {
        ind_free( (void **)&XVec );     ind_free( (void **)&YVec );
        ind_free( (void **)&XRes );     ind_free( (void **)&YRes );
        ind_free( (void **)&Mat );

        return -1;
    }

    for( I = 0; I < Count; I++ ) {
        XVec[ I ] = ( 6.)*(Joints[ 2 * I ] );
        YVec[ I ] = ( 6.)*(Joints[ 2 * I + 1 ] );
    }

    for( I = 0; I < Count - 1; I++ ) {
        INDEX( Mat, I, 1 ) = 1.;
        INDEX( Mat, I, 2 ) = 4.;
        INDEX( Mat, I, 3 ) = 1.;
    }
    INDEX( Mat, 0, 1 ) = 0.;
    INDEX( Mat, Count-2, 3 ) = 0.;

    INDEX( Mat, 0, 4 ) = 1.;
    INDEX( Mat, Count-2, 4 ) = 1.;
    for( I = 1; I < Count - 2; I++ ) {
        INDEX( Mat, I, 4 ) = 0.;
    }

    INDEX( Mat, 0, 0 ) = 1.;
    for( I = 1; I < Count - 2; I++ ) {
        INDEX( Mat, I, 0 ) = 0.;
    }
    INDEX( Mat, Count-2, 0 ) = 1.;
    INDEX( Mat, Count-1, 0 ) = 4.;

    Forward( Mat, Count, XVec, YVec );
    Backward( Mat, Count, XVec, YVec, XRes, YRes );

    for( I = N = 0; I < Count; I++, N += 10 ) {
        SET_IND( BPoints, N/2 );
        SET_FLG( BPoints, N/2, IND_SPLINE );
        BPoints[ N+2 ] = Joints[ I*2 ];
        BPoints[ N+3 ] = Joints[ I*2 + 1 ];
        BPoints[ N+4 ] = INTERP( XRes[ I ], XRes[ (I+1)%Count ], 0.3333 );
        BPoints[ N+5 ] = INTERP( YRes[ I ], YRes[ (I+1)%Count ], 0.3333 );
        BPoints[ N+6 ] = INTERP( XRes[ I ], XRes[ (I+1)%Count ], 0.6667 );
        BPoints[ N+7 ] = INTERP( YRes[ I ], YRes[ (I+1)%Count ], 0.6667 );
        BPoints[ N+8 ] = Joints[ (I*2 + 2) % (Count * 2) ];
        BPoints[ N+9 ] = Joints[ (I*2 + 3) % (Count * 2) ];
    }

    ind_free( (void **)&XVec ); ind_free( (void **)&YVec );
    ind_free( (void **)&XRes ); ind_free( (void **)&YRes );
    ind_free( (void **)&Mat );

    return Count * 3;
}


float *vp_interpolate( float *Joints, int Count, int close )
{
    float
        *BPoints;
    int
        NumB;

    BPoints = (float *)nalloc((unsigned)( 12 * Count * sizeof( float )) );
    if( BPoints == (float *)0 ) return (float *)0;

    if( close )         NumB = CalcClosed( Joints, Count, BPoints );
    else                NumB = CalcOpen( Joints, Count, BPoints );

    if( NumB < 0 ) {
        ind_free( (void **)&BPoints );
        return (float *)0;
    }

    return BPoints;
}


void vp_spline( int vp, float *Joints, int Count )
{
    float
        *PPoints;
    int
        Fit, I, N;

    if( _vp_bad( vp ) ) {
        return;
    }

    Fit = 0;
    Count *= 2;
    FindCurveFlat( vp, &CurveFlat );
    for( I = 0; I < Count; ) {
        if( GET_IND( Joints, I/2 ) ) {
            Fit += FindFit( Joints + I + 2, CurveFlat );
            I += 10;
        }
        else {
            Fit += 1;
            I += 2;
        }
    }
    Fit = Fit * 3;

    PPoints = (float *)nalloc((unsigned)((Fit + 40) * sizeof(float)) );
    if( !PPoints ) {
        return;
    }

    Overflow = 0;
    for( I = 0, N = 0; I < Count; ) {
        if( GET_IND( Joints, I/2 ) ) {
            N += Bezier( Joints + I + 2, PPoints + N*2, CurveFlat );
            I += 10;
        }
        else {
            PPoints[ N*2 ] = Joints[ I ];
            PPoints[ N*2 + 1 ] = Joints[ I + 1 ];
            N += 1;     I += 2;
        }
    }
    if( Overflow ) {
        Error( "Spline rendering stack overflow", (char *)0 );
    }

    vp_poly( vp, PPoints, N, 1 );

    nfree( PPoints );
}


int _vp_flatten( int vp, float *Joints, int Count, int close, float **Res )
{
    float
        *PPoints;
    int
        Flag,
        Fit, I, N, P0;

    Fit = 0;
    Count *= 2;
    FindCurveFlat( vp, &CurveFlat );
    for( I = 0; I < Count; ) {
        if( GET_IND( Joints, I/2 ) ) {
            Flag = GET_FLG( Joints, I/2 );
            if( Flag & IND_SPLINE ) {
                Fit += FindFit( Joints+ I + 2, CurveFlat );
                I += 8;
            }
            if( Flag & IND_MOVETO ) {
                Fit += 1;
            }
            I += 2;
        }
        else {
            Fit += 1;
            I += 2;
        }
    }
    Fit = Fit * 3;

    PPoints = (float *)nalloc((unsigned)((Fit + 40) * sizeof(float)) );
    if( !PPoints ) {
        return -1;
    }

    Overflow = 0;
    for( I = P0 = 0, N = 0; I < Count; ) {
        if( GET_IND( Joints, I/2 ) ) {
            Flag = GET_FLG( Joints, I/2 );
            if( Flag & IND_MOVETO ) {
                if( close ) {
                    if(         (PPoints[2*P0] == PPoints[2*N-2]) &&
                                (PPoints[2*P0+1] == PPoints[2*N-1])     )
                    {
                        /* First and last points the same; truncate it */
                        N--;
                    }
                }
                else {
                    PPoints[ 2*N ] = Joints[ I-2 ];
                    PPoints[ 2*N + 1 ] = Joints[ I-1 ];
                    N++;
                }
                SET_IND( PPoints, N );
                SET_FLG( PPoints, N, IND_MOVETO );
                N += 1;
                P0 = N;
            }
            if( Flag & IND_SPLINE ) {
                if(     (N > 0) &&
                        (Joints[I+2] == PPoints[N*2-2]) &&
                        (Joints[I+3] == PPoints[N*2-1]) )
                {
                    N--;
                }
                N += Bezier( Joints + I + 2, PPoints + N*2, CurveFlat );
                I += 8;
            }
            I += 2;
        }
        else {
            PPoints[ N*2 ] = Joints[ I ];
            PPoints[ N*2 + 1 ] = Joints[ I + 1 ];
            N += 1;     I += 2;
        }
    }

    if( Overflow ) {
        Error( "Spline rendering stack overflow", (char *)0 );
    }

    if( close ){
        if(             (PPoints[2*P0] == PPoints[2*N-2]) &&
                        (PPoints[2*P0+1] == PPoints[2*N-1])     )
        {
            /* First and last points the same; truncate it */
            N--;
        }
    }
    else {
        if(     (PPoints[2*N-2] != Joints[Count-2]) ||
                (PPoints[2*N-1] != Joints[Count-1]) ) {
            PPoints[ 2*N ] = Joints[ Count - 2 ];
            PPoints[ 2*N + 1 ] = Joints[ Count - 1 ];
            N++;
        }
    }

    *Res = PPoints;
    return N;
}


int _vp_usercoords( int vp, float *Joints, int Count, int16 **Res )
{
    int
        I;

    if( _VP_List[vp].vp_gdev->DeviceCaps & DC_FLOATS ) {
        /* Do it in IEEE single precision floating point */
        float
            pt, temp;
        float
            rx, ry;
        long
            *Dest;

        Dest = (long *)nalloc( Count * 2 * sizeof(long) );
        if( !Dest )             return -1;

        for( I = 0; I < Count; I++ ) {
            if( GET_IND( Joints, I ) ) {
                Dest[2*I] = 0xFFFFFFFF;
                Dest[2*I+1] = GET_FLG( Joints, I );
            }
            else {
                pt = Joints[2*I] + _VP_List[vp].vp_xoff;
                temp = (pt - _VP_List[vp].vp_x1) / _VP_List[vp].vp_xdiff;
                rx = _VP_List[vp].dev_x1 + ( _VP_List[vp].dev_xdiff * temp );

                pt = Joints[2*I+1] + _VP_List[vp].vp_yoff;
                temp = (pt - _VP_List[vp].vp_y1) / _VP_List[vp].vp_ydiff;
                ry = _VP_List[vp].dev_y1 + ( _VP_List[vp].dev_ydiff * temp );
                FLOATtoIEEE( rx, Dest+2*I );
                FLOATtoIEEE( ry, Dest+2*I+1 );
            }
        }
        *Res = (int16 *)Dest;
    }
    else {
        /* Do it in integer device coordinates */
        int16
            *Dest;

        Dest = (int16 *)nalloc( Count * 2 * sizeof(int16) );
        if( !Dest )             return -1;

        for( I = 0; I < Count; I++ ) {
            if( GET_IND( Joints, I ) ) {
                Dest[2*I] = -32768;
                Dest[2*I+1] = GET_FLG( Joints, I );
            }
            else {
                vp_vtog( vp,    Joints[2*I], Joints[2*I+1],
                                Dest+2*I, Dest+2*I+1 );
            }
        }
        *Res = Dest;
    }
    return I;
}


void _vp_render(        int vp, float *Joints, int Count, int close,
                        int EdgeType, int EdgeVal, int EdgeJoin, float EdgeWidth,
                        int FillType, int FillVal )
{
    Driver
        D;
    float
        *PPoints;
    int16
        *Dest;
    int
        I, N, P0;
    int16
        x1, y1, x2, y2, g_EdgeWidth;

    if( _vp_bad( vp ) ) {
        return;
    }

    D = _VP_List[vp].vp_gdev;

    vp_vtog( vp, EdgeWidth, 0., &x1, &y1 );
    vp_vtog( vp, 0., 0., &x2, &y2 );
    g_EdgeWidth = x1 - x2;
    if( g_EdgeWidth < 0 )       g_EdgeWidth = -g_EdgeWidth;

    if( D->DeviceCaps & DC_SPLINES ) {
        Dest = (int16 *)Joints;
        (*D->SetPolyType)( D, FillType, FillVal, EdgeVal );
        geta4();
        (*D->SetLineType)( D, EdgeType, EdgeVal, g_EdgeWidth, EdgeJoin );
        geta4();

        if( close ) {
            (*D->Polygon)( D, Dest, Count );
            geta4();
        }

        (*D->SetLineType)( D, EdgeType, EdgeVal, g_EdgeWidth, EdgeJoin );
        geta4();
        (*D->Polyline)( D, Dest, Count, close );
        geta4();

        /* Is this correct? Looks like it used to be a memory leak... */
        nfree( Dest );
        return;
    }

    N = _vp_flatten( vp, Joints, Count, close, &PPoints );

    if( close ) {
        (*D->SetPolyType)( D, FillType, FillVal, EdgeVal );
        geta4();
        vp_poly( vp, PPoints, N, 1 );
    }

    if( !EdgeType ) {
        nfree( (char *)PPoints );
        return;
    }

    if( g_EdgeWidth < 2 ) {
        (*D->SetLineType)( D, EdgeType, EdgeVal, 0, 0 );
        geta4();
        vp_poly( vp, PPoints, N, 0 );
        if( close ) {
            vp_close( vp, PPoints, N );
        }
    }
    else {
        (*D->SetPolyType)( D, 1, EdgeVal, 0 );
        geta4();
        for( P0 = I = 0; I < N; I++ ) {
            if( GET_IND( PPoints, I ) ) {
                _vp_fatline( vp, PPoints+2*P0, I - P0, close,
                                EdgeType, EdgeVal, EdgeJoin, EdgeWidth );
                P0 = ++I;
            }
        }
        _vp_fatline( vp, PPoints+2*P0, I - P0, close,
                                EdgeType, EdgeVal, EdgeJoin, EdgeWidth );
    }

    nfree( PPoints );
}


void vp_bez(    int vp, float *Joints, int Count, int close,
                int EdgeType, int EdgeVal, int EdgeJoin, float EdgeWidth,
                int FillType, int FillVal )
{
    int16
        *Dest;

    if( _vp_bad( vp ) ) {
        return;
    }

    if( _VP_List[vp].vp_gdev->DeviceCaps & DC_SPLINES ) {
        _vp_usercoords( vp, Joints, Count, &Dest );
        _vp_render( vp, (float *)Dest, Count, close,
                EdgeType, EdgeVal, EdgeJoin, EdgeWidth, FillType, FillVal );
    }
    else {
        _vp_render( vp, Joints, Count, close,
                EdgeType, EdgeVal, EdgeJoin, EdgeWidth, FillType, FillVal );
    }
}


void _vp_fatline(       int vp, float *PPoints, int N, int close,
                        int EdgeType, int EdgeVal, int EdgeJoin,
                        float EdgeWidth )
{
    float
        Ang, Rad,
        CosA, SinA,
        Poly[40],
        Ends[4];

    if( !close ) {
        /* Fix up caps (upper 3 bits) */
        Ends[0] = PPoints[0];
        Ends[1] = PPoints[1];
        Ends[2] = PPoints[2*N-2];
        Ends[3] = PPoints[2*N-1];

        switch( EdgeJoin & 0x0C ) {
        case 0x00 :     /* Butt */
            break;
        case 0x04 :     /* Square */
            /* Find rotation angle... */
            Ang = i_atan2(      PPoints[3] - PPoints[1],
                                PPoints[2] - PPoints[0] );
            Ang += 45.;

            Rad = ( EdgeWidth/2)*(PV_SQRT_2 );

            CosA = icos( Ang ) * Rad;
            SinA = isin( Ang ) * Rad;

            Poly[0] = Ends[0] + CosA;
            Poly[1] = Ends[1] + SinA;
            Poly[2] = Ends[0] - SinA;
            Poly[3] = Ends[1] + CosA;
            Poly[4] = Ends[0] - CosA;
            Poly[5] = Ends[1] - SinA;
            Poly[6] = Ends[0] + SinA;
            Poly[7] = Ends[1] - CosA;
            vp_poly( vp, Poly, 4, 1 );

            /* Find rotation angle... */
            Ang = i_atan2(      PPoints[2*N-1] - PPoints[2*N-3],
                                PPoints[2*N-2] - PPoints[2*N-4] );
            Ang += 45.;

            CosA = icos( Ang ) * Rad;
            SinA = isin( Ang ) * Rad;

            Poly[0] = Ends[2] + CosA;
            Poly[1] = Ends[3] + SinA;
            Poly[2] = Ends[2] - SinA;
            Poly[3] = Ends[3] + CosA;
            Poly[4] = Ends[2] - CosA;
            Poly[5] = Ends[3] - SinA;
            Poly[6] = Ends[2] + SinA;
            Poly[7] = Ends[3] - CosA;
            vp_poly( vp, Poly, 4, 1 );
            break;
        case 0x08 :     /* Round */
            vp_arc( Ends[0], Ends[1],
                        EdgeWidth/2, EdgeWidth/2, 0., 0., Poly, 1 );
            vp_spline( vp, Poly, 20 );
            vp_arc( Ends[2], Ends[3],
                        EdgeWidth/2, EdgeWidth/2, 0., 0., Poly, 1 );
            vp_spline( vp, Poly, 20 );
            break;
        }
    }

    /* Lower 3 bits are join... */
    switch( EdgeJoin & 0x03 ) {
    case 0 :
        vp_none(        vp, EdgeWidth, PPoints, N, close,
                        vp_Dashes[EdgeType], vp_NumDashes[EdgeType] );
        break;
    case 1 :
        vp_miter(       vp, EdgeWidth, PPoints, N, close,
                        vp_Dashes[EdgeType], vp_NumDashes[EdgeType] );
        break;
    case 2 :
        vp_bevel(       vp, EdgeWidth, PPoints, N, close,
                        vp_Dashes[EdgeType], vp_NumDashes[EdgeType] );
        break;
    case 3 :
        vp_round(       vp, EdgeWidth, PPoints, N, close,
                        vp_Dashes[EdgeType], vp_NumDashes[EdgeType] );
        break;
    }
}


/*** EOF spline.c ***/
