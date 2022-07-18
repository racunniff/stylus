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

/* Placeholder to determine whether a curve is really a line... */
#define IND_WASLINE     0x80000000


/* Fuzziness for equality comparison: 2/1024 */
#define FUZZ    0.001953125

static void SplitBez( float *Bez, float t1, float t2, float *Res )
{
    float
        t_1, t_2,
        x1, y1, x2, y2,
        p00t, p01t, p11t,
        p0tt, p1tt;

    if( GET_FLG(Bez,0) & IND_WASLINE ) {
        /* Split the line... */
        /* This is more accurate (and faster) than going through */
        /* all of the DeBoor calcs, below */
        t_1 = 1.0 - t1;
        t_2 = 1.0 - t2;
        x1 = Bez[2]; y1 = Bez[3];
        x2 = Bez[8]; y2 = Bez[9];
        SET_IND(Res,0); SET_FLG(Res,0,IND_SPLINE|IND_WASLINE);
        Res[2] = (t_1*x1 + t1*x2);
        Res[3] = (t_1*y1 + t1*y2);
        Res[8] = (t_2*x1 + t2*x2);
        Res[9] = (t_2*y1 + t2*y2);
        Res[4] = (2*Res[2] +   Res[8]) / 3;
        Res[5] = (2*Res[3] +   Res[9]) / 3;
        Res[6] = (  Res[2] + 2*Res[8]) / 3;
        Res[7] = (  Res[3] + 2*Res[9]) / 3;
        return;
    }

    SET_IND(Res,0);     SET_FLG(Res,0,IND_SPLINE);
    Bez += 2;   Res += 2;

    /* First, split off the section after t2 */
    if( t2 >= 1.0 ) {
        Res[0] = Bez[0]; Res[1] = Bez[1];
        Res[2] = Bez[2]; Res[3] = Bez[3];
        Res[4] = Bez[4]; Res[5] = Bez[5];
        Res[6] = Bez[6]; Res[7] = Bez[7];
        t2 = 1.0;
    }
    else {
        t_1 = 1.0 - t2;

        p00t = t_1*Bez[0] + t2*Bez[2];
        p01t = t_1*Bez[2] + t2*Bez[4];
        p11t = t_1*Bez[4] + t2*Bez[6];
        p0tt = t_1*p00t   + t2*p01t;
        p1tt = t_1*p01t   + t2*p11t;
        Res[0] = Bez[0];
        Res[2] = p00t;
        Res[4] = p0tt;
        Res[6] = t_1*p0tt + t2*p1tt;

        p00t = t_1*Bez[1] + t2*Bez[3];
        p01t = t_1*Bez[3] + t2*Bez[5];
        p11t = t_1*Bez[5] + t2*Bez[7];
        p0tt = t_1*p00t   + t2*p01t;
        p1tt = t_1*p01t   + t2*p11t;
        Res[1] = Bez[1];
        Res[3] = p00t;
        Res[5] = p0tt;
        Res[7] = t_1*p0tt + t2*p1tt;
    }

    /* Now, split off the section before t1 */
    if( t1 > 0.0 ) {
        t1 = t1 / t2;
        t_1 = 1.0 - t1;

        p00t = t_1*Res[0] + t1*Res[2];
        p01t = t_1*Res[2] + t1*Res[4];
        p11t = t_1*Res[4] + t1*Res[6];
        p0tt = t_1*p00t   + t1*p01t;
        p1tt = t_1*p01t   + t1*p11t;
        Res[0] = t_1*p0tt + t1*p1tt;
        Res[2] = p1tt;
        Res[4] = p11t;

        p00t = t_1*Res[1] + t1*Res[3];
        p01t = t_1*Res[3] + t1*Res[5];
        p11t = t_1*Res[5] + t1*Res[7];
        p0tt = t_1*p00t   + t1*p01t;
        p1tt = t_1*p01t   + t1*p11t;
        Res[1] = t_1*p0tt + t1*p1tt;
        Res[3] = p1tt;
        Res[5] = p11t;
    }
}

/* Convert a subpolygon to entirely Bezier segments */
static int ConvertSub( float *Poly, int Num, int Closed, float *Res )
{
    int
        i, n,
        Next;
    float
        x1, y1, x2, y2;

    for( i = n = 0; i < Num; i++ ) {
        if( GET_IND(Poly,i) ) {
            if( (GET_FLG(Poly,i) & IND_SPLINE) ) {
                Res[2*n  ] = Poly[2*i  ];       Res[2*n+1] = Poly[2*i+1];
                Res[2*n+2] = Poly[2*i+2];       Res[2*n+3] = Poly[2*i+3];
                Res[2*n+4] = Poly[2*i+4];       Res[2*n+5] = Poly[2*i+5];
                Res[2*n+6] = Poly[2*i+6];       Res[2*n+7] = Poly[2*i+7];
                Res[2*n+8] = Poly[2*i+8];       Res[2*n+9] = Poly[2*i+9];
                n += 5; i += 3;
            }
        }
        else if( Closed || (i < (Num-1)) ) {
            Next = (i + 1) % Num;
            if( GET_IND(Poly,Next) )    Next = (i + 2) % Num;
            x1 = Poly[2*i  ];           y1 = Poly[2*i+1];
            x2 = Poly[2*Next  ];        y2 = Poly[2*Next+1];
            if( (x1 != x2) || (y1 != y2) ) {
                SET_IND( Res, n );
                SET_FLG( Res, n, IND_SPLINE|IND_WASLINE );
                Res[2*n+2] = x1;                Res[2*n+3] = y1;
                Res[2*n+4] = (2*x1 +   x2) / 3; Res[2*n+5] = (2*y1 +   y2) / 3;
                Res[2*n+6] = (  x1 + 2*x2) / 3; Res[2*n+7] = (  y1 + 2*y2) / 3;
                Res[2*n+8] = x2;                Res[2*n+9] = y2;
                n += 5;
            }
        }
    }

    return n;
}


/* Find the length of the next segment in the subpolygon */
static float CurveLength( float *Bez )
{
    float
        dx, dy,
        Res;
    float
        x, y,
        px, py,
        t;

    if( GET_FLG(Bez,0) & IND_WASLINE ) {
        /* This was originally a line; do the easy calculation */
        dx = Bez[2] - Bez[8];
        dy = Bez[3] - Bez[9];
        return sqrtf( dx*dx + dy*dy );
    }

    Res = 0.0;
    px = Bez[2];        py = Bez[3];
    for( t = 0.0625; t < 1.0; t += 0.0625 ) {
        _vp_deboor( Bez+2, t, &x, &y );
        dx = px - x;    dy = py - y;
        Res += sqrtf( dx*dx + dy*dy );
        px = x; py = y;
    }
    x = Bez[8];         y = Bez[9];
    dx = px - x;        dy = py - y;
    Res += sqrtf( dx*dx + dy*dy );
    return Res;
}

/* Find the end of the next subpolygon */
int NextSub( float *Src, int NumSrc, int Start )
{
    int
        i;

    for( i = Start+1; i < NumSrc; i++ ) {
        if( GET_IND(Src,i) && (GET_FLG(Src,i) & IND_MOVETO) ) {
            return i;
        }
    }
    return NumSrc;
}


static float
    *Res1, *Res2;
static int
    LastWasSpline,
    NumRes, MaxRes;


static void AddCurve( int NeedMove, float *Bez1, float *Bez2 )
{
    int
        i;

    while( (NumRes+5) >= MaxRes ) {
        if( MaxRes ) {
            MaxRes *= 2;
            Res1 = nrealloc( Res1, MaxRes*2*sizeof(float) );
            Res2 = nrealloc( Res2, MaxRes*2*sizeof(float) );
        }
        else {
            MaxRes = 16;
            Res1 = nalloc( MaxRes*2*sizeof(float) );
            Res2 = nalloc( MaxRes*2*sizeof(float) );
        }
    }
    if( (GET_FLG(Bez1,0) & IND_WASLINE) && (GET_FLG(Bez2,0) & IND_WASLINE) ) {
        /* Line-to-line!  Recover original data */
        if( NeedMove ) {
            SET_IND(Res1,NumRes);       SET_FLG(Res1,NumRes,IND_MOVETO);
            SET_IND(Res2,NumRes);       SET_FLG(Res2,NumRes,IND_MOVETO);
            NumRes++;
            Res1[2*NumRes  ] = Bez1[2]; Res1[2*NumRes+1] = Bez1[3];
            Res2[2*NumRes  ] = Bez2[2]; Res2[2*NumRes+1] = Bez2[3];
            NumRes++;
        }
        else if( !NumRes ) {
            Res1[2*NumRes  ] = Bez1[2]; Res1[2*NumRes+1] = Bez1[3];
            Res2[2*NumRes  ] = Bez2[2]; Res2[2*NumRes+1] = Bez2[3];
            NumRes++;
        }
        Res1[2*NumRes  ] = Bez1[8];     Res1[2*NumRes+1] = Bez1[9];
        Res2[2*NumRes  ] = Bez2[8];     Res2[2*NumRes+1] = Bez2[9];
        NumRes++;
        LastWasSpline = 0;
    }
    else {
        if(     !LastWasSpline && NumRes && !NeedMove &&
                (Res1[2*NumRes-2] == Bez1[2]) &&
                (Res1[2*NumRes-1] == Bez1[3]) &&
                (Res2[2*NumRes-2] == Bez2[2]) &&
                (Res2[2*NumRes-1] == Bez2[3]) )
        {
            /* Delete last point if coincident */
            NumRes--;
        }
        SET_IND(Res1,NumRes);   SET_FLG(Res1,NumRes,IND_SPLINE);
        SET_IND(Res2,NumRes);   SET_FLG(Res2,NumRes,IND_SPLINE);
        for( i = 2; i < 10; i++ ) {
            Res1[2*NumRes+i] = Bez1[i];
            Res2[2*NumRes+i] = Bez2[i];
        }
        if( NeedMove ) {
            ADD_FLG( Res1, NumRes, IND_MOVETO );
            ADD_FLG( Res2, NumRes, IND_MOVETO );
        }
        NumRes += 5;
        LastWasSpline = 1;
    }
}


void InitBlend( float *Poly1, int NumPoly1,
                float *Poly2, int NumPoly2,
                int Closed, int RealLength )
{
    int
        n1, n2,                         /* Next vertex for counting */
        i1, i2,                         /* Current vertex */
        pi1, pi2,                       /* Previous vertex */
        Start1, Start2,                 /* Start of current subpolygon */
        Next1, Next2,                   /* Next subpolygon */
        NeedMove,                       /* Need a moveto? */
        NumSub1, NumSub2;               /* Size of current subpoly */
    float
        *Sub1, *Sub2,                   /* Current subpoly */
        xmin1, ymin1, xmax1, ymax1,     /* Bounds of first object */
        xmin2, ymin2, xmax2, ymax2,     /* Bounds of second object */
        cx1, cy1, cx2, cy2,             /* Centers of the objects */
        Bez[10];                        /* Temp bez holder */
    float
        p1, p2,                         /* Previous parameter */
        t1, t2,                         /* Current parameter */
        cdt, pdt, dt,                   /* Current delta t, prev delta t */
        TotLength,                      /* Total length of a subpoly */
        *Length1, *Length2;             /* Subpolygon lengths */

    NumRes = 0;
    LastWasSpline = 0;

    /* Find bounding box of polygons and number of segments */
    xmin1 = ymin1 = FLOAT_INF;
    xmax1 = ymax1 = -FLOAT_INF;
    for( i1 = n1 = 0; i1 < NumPoly1; i1++ ) {
        if( GET_IND(Poly1,i1) ) {
            if( GET_FLG( Poly1, i1 ) & IND_SPLINE ) {
                n1 -= 15;       /* Spline is only two segments... */
            }
            continue;
        }
        if( Poly1[2*i1  ] < xmin1 )     xmin1 = Poly1[2*i1  ];
        if( Poly1[2*i1  ] > xmax1 )     xmax1 = Poly1[2*i1  ];
        if( Poly1[2*i1+1] < ymin1 )     ymin1 = Poly1[2*i1+1];
        if( Poly1[2*i1+1] > ymax1 )     ymax1 = Poly1[2*i1+1];
        n1 += 5;
    }
    xmin2 = ymin2 = FLOAT_INF;
    xmax2 = ymax2 = -FLOAT_INF;
    for( i2 = n2 = 0; i2 < NumPoly2; i2++ ) {
        if( GET_IND(Poly2,i2) ) {
            if( GET_FLG( Poly2, i2 ) & IND_SPLINE ) {
                n2 -= 15;       /* Spline is only one segment... */
            }
            continue;
        }
        if( Poly2[2*i2  ] < xmin2 )     xmin2 = Poly2[2*i2  ];
        if( Poly2[2*i2  ] > xmax2 )     xmax2 = Poly2[2*i2  ];
        if( Poly2[2*i2+1] < ymin2 )     ymin2 = Poly2[2*i2+1];
        if( Poly2[2*i2+1] > ymax2 )     ymax2 = Poly2[2*i2+1];
        n2 += 5;
    }
    cx1 = (xmin1 + xmax1) / 2;  cy1 = (ymin1 + ymax1) / 2;
    cx2 = (xmin2 + xmax2) / 2;  cy2 = (ymin2 + ymax2) / 2;

    /* Allocate the temporary polygons */
    Sub1 = nalloc( (n1+20) * 2 * sizeof(float) );
    Sub2 = nalloc( (n2+20) * 2 * sizeof(float) );
    if( !Sub1 || !Sub2 )        return;

    /* Step through the subpolygons */
    Start1 = 0;
    Start2 = 0;
    Next1 = NextSub( Poly1, NumPoly1, Start1 );
    Next2 = NextSub( Poly2, NumPoly2, Start2 );

    while( (Start1 < NumPoly1) && (Start2 < NumPoly2) ) {
        if( NumRes )    NeedMove = 1;
        else            NeedMove = 0;

        /* Get two subpolygons */
        NumSub1 = ConvertSub( Poly1+2*Start1, Next1 - Start1, Closed, Sub1 );
        NumSub2 = ConvertSub( Poly2+2*Start2, Next2 - Start2, Closed, Sub2 );
        Length1 = nalloc( (1+NumSub1/5)*sizeof(float) );
        Length2 = nalloc( (1+NumSub2/5)*sizeof(float) );

        /* Calculate lengths of current subpolygons */
        if( RealLength ) {
            /* Use real length */
            TotLength = 0.0;
            for( i1 = 0; i1 < NumSub1; i1 += 5 ) {
                Length1[i1/5] = TotLength;
                TotLength += CurveLength( Sub1+2*i1 );
            }
            for( i1 = 0; i1 < NumSub1; i1 += 5 ) {
                Length1[i1/5] /= TotLength;
            }

            TotLength = 0.0;
            for( i2 = 0; i2 < NumSub2; i2 += 5 ) {
                Length2[i2/5] = TotLength;
                TotLength += CurveLength( Sub2+2*i2 );
            }
            for( i2 = 0; i2 < NumSub2; i2 += 5 ) {
                Length2[i2/5] /= TotLength;
            }
        }
        else {
            /* Use parametric length */
            for( i1 = 0; i1 < NumSub1; i1 += 5 ) {
                Length1[i1/5] = i1 / (float)NumSub1;
            }

            for( i2 = 0; i2 < NumSub2; i2 += 5 ) {
                Length2[i2/5] = i2 / (float)NumSub2;
            }
        }
        Length1[NumSub1/5] = Length2[NumSub2/5] = 1.0;

        /* Now, step along two subpolygons, adding points as appropriate */
        pi1 = pi2 = 0;
        p1 = p2 = 0.0;
        i1 = i2 = 5;
        t1 = Length1[1];        t2 = Length2[1];

        while( (i1 <= NumSub1) || (i2 <= NumSub2) ) {
            if( t1 < (t2 - FUZZ) ) {
                /* Increment along Sub1 until satisfied... */
                while( t1 < t2 ) {
                    p1 = t1; i1 += 5;
                    t1 = Length1[i1/5];
                }

                /* Find closest match */
                if( (t1 - t2) > (t2 - p1) ) {
                    i1 -= 5;
                    t1 = Length1[i1/5];
                }

                /* Add segs from pi1 to i1, interp. between pi2 and i2 */
                p1 = Length1[pi1/5];
                dt = t1 - p1;
                pdt = 0.0;
                for( pi1 += 5; pi1 <= i1; pi1 += 5 ) {
                    cdt = (Length1[pi1/5] - p1) / dt;
                    SplitBez( Sub2+2*(i2-5), pdt, cdt, Bez );
                    AddCurve( NeedMove, Sub1+2*(pi1-5), Bez );
                    NeedMove = 0;
                    pdt = cdt;
                }
            }
            else if( t2 < (t1 - FUZZ) ) {
                /* Increment along Sub2 until satisfied... */
                while( t2 < t1 ) {
                    p2 = t2; i2 += 5;
                    t2 = Length2[i2/5];
                }

                /* Find closest match */
                if( (t2 - t1) > (t1 - p2) ) {
                    i2 -= 5;
                    t2 = Length2[i2/5];
                }

                /* Add segs from pi2 to i2, interp. between pi1 and i1 */
                p2 = Length2[pi2/5];
                dt = t2 - p2;
                pdt = 0.0;
                for( pi2 += 5; pi2 <= i2; pi2 += 5 ) {
                    cdt = (Length2[pi2/5] - p2) / dt;
                    SplitBez( Sub1+2*(i1-5), pdt, cdt, Bez );
                    AddCurve( NeedMove, Bez, Sub2+2*(pi2-5) );
                    NeedMove = 0;
                    pdt = cdt;
                }
            }
            else {
                /* We've reached an almost equal point */
                AddCurve( NeedMove, Sub1+2*(i1-5), Sub2+2*(i2-5) );
                NeedMove = 0;
            }

            /* Increment to next segments */
            pi1 = i1;   pi2 = i2;
            if( i1 < NumSub1 ) {
                i1 += 5;        t1 = Length1[i1/5];
            }
            else {
                i1 = NumSub1+5; t1 = 1.0;
            }
            if( i2 < NumSub2 ) {
                i2 += 5;        t2 = Length2[i2/5];
            }
            else {
                i2 = NumSub2+5; t2 = 1.0;
            }
        }

        /* Increment to next subpolygons... */
        if( !LastWasSpline && Closed ) {
            /* Delete last point, because it will be coincident with first. */
            NumRes--;
        }
        Start1 = Next1;
        Start2 = Next2;
        Next1 = NextSub( Poly1, NumPoly1, Start1 );
        Next2 = NextSub( Poly2, NumPoly2, Start2 );
        nfree( Length1 );
        nfree( Length2 );
    }

    /* Add extra polygons */
    if( Start1 < NumPoly1 ) {
        if( (NumRes+NumPoly1-Start1) >= MaxRes ) {
            MaxRes = NumRes + NumPoly1 - Start1;
            Res1 = nrealloc( Res1, MaxRes*2*sizeof(float) );
            Res2 = nrealloc( Res2, MaxRes*2*sizeof(float) );
        }
        for( i1 = Start1; i1 < NumPoly1; i1++ ) {
            Res1[2*i1  ] = Poly1[2*i1  ];
            Res1[2*i1+1] = Poly1[2*i1+1];
            if( GET_IND(Poly1,i1) ) {
                Res2[2*i1  ] = Poly1[2*i1  ];
                Res2[2*i1+1] = Poly1[2*i1+1];
            }
            else {
                Res2[2*i1  ] = cx2;
                Res2[2*i1+1] = cy2;
            }
        }
        NumRes += NumPoly1 - Start1;
    }
    else if( Start2 < NumPoly2 ) {
        if( (NumRes+NumPoly2-Start2) >= MaxRes ) {
            MaxRes = NumRes + NumPoly2 - Start2;
            Res1 = nrealloc( Res1, MaxRes*2*sizeof(float) );
            Res2 = nrealloc( Res2, MaxRes*2*sizeof(float) );
        }
        for( i2 = Start2; i2 < NumPoly2; i2++ ) {
            Res2[2*i2  ] = Poly2[2*i2  ];
            Res2[2*i2+1] = Poly2[2*i2+1];
            if( GET_IND(Poly2,i2) ) {
                Res1[2*i2  ] = Poly2[2*i2  ];
                Res1[2*i2+1] = Poly2[2*i2+1];
            }
            else {
                Res1[2*i2  ] = cx1;
                Res1[2*i2+1] = cy1;
            }
        }
        NumRes += NumPoly2 - Start2;
    }
    /* All done! */
    nfree( Sub1 );
    nfree( Sub2 );
}


int BlendStep( float Pct, float **Res )
{
    int
        i;
    float
        *t, Pct1;

    *Res = t = nalloc( NumRes*2*sizeof(float) );
    Pct1 = 1.0 - Pct;
    for( i = 0; i < NumRes; i++ ) {
        if( GET_IND(Res1,i) ) {
            t[2*i  ] = Res1[2*i  ];
            t[2*i+1] = Res1[2*i+1];
        }
        else {
            t[2*i  ] = (Pct1)*(Res1[2*i  ]) + (Pct)*(Res2[2*i  ]);
            t[2*i+1] = (Pct1)*(Res1[2*i+1]) + (Pct)*(Res2[2*i+1]);
        }
    }
    return NumRes;
}

/*** EOF blend.c ***/
