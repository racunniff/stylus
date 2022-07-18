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

#define MIN_ANGLE 11.
#define MAX_ANGLE 349.
#define RIGHT_ANGLE     90.


static void DrawJoin( int vp,
                        float x1, float y1,
                        float x2, float y2,
                        float x3, float y3,
                        float x4, float y4,
                        float *LPat, int NPat, int PatPos, float RemPat );
static void DrawLine(   int vp,
                        float x1, float y1,
                        float x2, float y2,
                        float x3, float y3,
                        float x4, float y4,
                        float lx1, float ly1,
                        float lx2, float ly2,
                        float dx, float dy,
                        float *lp, int np, int *pp, float *rp, float w );

static void CircleJoin( int vp,
                        float x, float y, float r,
                        float *lp, int np, int pp, float rp );

static int Intersect( float *L1, float *L2, float *rx, float *ry );

static void MakeFatLine(        float x1, float y1, float x2, float y2,
                                float width, float *res, float *dx, float *dy );

void vp_miter(  int vp,
                float Width, float *Poly, int NPoints, int Close,
                float *LPat, int NPat )
{
    float
        res1[8], res2[8], res3[8],
        RemPat = LPat[0],
        Angle1, Angle2, Angle3, Angle4,
        AngleA, AngleB,
        dx1, dy1, dx2, dy2,
        dx3, dy3,
        rx1, ry1, rx2, ry2,
        rx3, ry3, rx4, ry4;
    int
        i, j, limit, PatPos = 0,
        int1, int2, int3, int4;

    NPoints *= 2;

    if( Close )         limit = NPoints;
    else                limit = NPoints - 6;

    MakeFatLine( Poly[0], Poly[1], Poly[2], Poly[3], Width, res1, &dx1, &dy1 );
    MakeFatLine( Poly[2], Poly[3], Poly[4%NPoints], Poly[5%NPoints], Width,
                        res2, &dx2, &dy2 );
    Angle1 = i_atan2(   Poly[1] - Poly[3], Poly[0] - Poly[2] );
    Angle2 = i_atan2(   Poly[5%NPoints] - Poly[3],
                        Poly[4%NPoints] - Poly[2] );
    AngleA = fabsf( Angle2 - Angle1 );

    if( (AngleA >= MIN_ANGLE) && (AngleA <= MAX_ANGLE) ) {
        int1 = Intersect( res1,         res2,           &rx1, &ry1 );
        int2 = Intersect( res1 + 4,     res2 + 4,       &rx2, &ry2 );
    }

    if( !Close ) {
        if( (AngleA >= MIN_ANGLE) && (AngleA <= MAX_ANGLE) ) {
            if( !int1 || !int2 ) {
                /* The next line was co-linear */
                DrawLine( vp,   res1[0],res1[1], res1[2],res1[3],
                                res1[4],res1[5], res1[6],res1[7],
                                Poly[0], Poly[1], Poly[2], Poly[3],
                                dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
            }
            else {
                /* The next line was NOT co-linear */
                DrawLine(vp,res1[0],res1[1], rx1,ry1, rx2,ry2, res1[6],res1[7],
                                Poly[0], Poly[1], Poly[2], Poly[3],
                                dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
            }
        }
        else {
            DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                        res1[4],res1[5], res1[6],res1[7],
                        Poly[0], Poly[1], Poly[2], Poly[3],
                        dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
            if( NPoints > 4 ) {
                DrawJoin(vp,res1[2],res1[3], res2[6],res2[7],
                        res1[4],res1[5], res2[0],res2[1],
                        LPat, NPat, PatPos, RemPat );
            }
        }
    }

    for( i = 0; i < limit; i += 2 ) {
        MakeFatLine(    Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                        Poly[(i+6)%NPoints], Poly[(i+7)%NPoints],
                        Width, res3, &dx3, &dy3 );
        Angle3 = i_atan2( Poly[(i+3)%NPoints] - Poly[(i+5)%NPoints],
                        Poly[(i+2)%NPoints] - Poly[(i+4)%NPoints] );
        Angle4 = i_atan2(       Poly[(i+7)%NPoints] - Poly[(i+5)%NPoints],
                        Poly[(i+6)%NPoints] - Poly[(i+4)%NPoints] );

        AngleB = fabsf( Angle4 - Angle3 );

        if( (AngleB >= MIN_ANGLE) && (AngleB <= MAX_ANGLE) ) {
            int3 = Intersect( res2,     res3,           &rx3, &ry3 );
            int4 = Intersect( res2 + 4, res3 + 4,       &rx4, &ry4 );
        }

        if( (AngleA >= MIN_ANGLE) && (AngleA <= MAX_ANGLE) ) {
            if( (AngleB >= MIN_ANGLE) && (AngleB <= MAX_ANGLE) ) {
                if( !int1 || !int2 ) {
                    if( !int3 || !int4 ) {
                        /* The previous and next lines were co-linear */
                        DrawLine(vp,    res2[0],res2[1], res2[2],res2[3],
                                        res2[4],res2[5], res2[6],res2[7],
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                    }
                    else {
                        /* The previous line was co-linear */
                        DrawLine(vp,    res2[0],res2[1], rx3,ry3,
                                        rx4,ry4, res2[6],res2[7],
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                    }
                }
                else if( !int3 || !int4 ) {
                    /* The next line was co-linear */
                    DrawLine(vp,rx1,ry1, res2[2],res2[3],
                                res2[4],res2[5], rx2,ry2,
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                }
                else {
                    /* Neither line was co-linear */
                    DrawLine(vp,rx1,ry1, rx3,ry3, rx4,ry4, rx2,ry2,
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                }
            }
            else {
                if( !int1 || !int2 ) {
                    /* The previous line was co-linear */
                    DrawLine(vp,res2[0],res2[1], res2[2],res2[3],
                                res2[4],res2[5], res2[6],res2[7],
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                }
                else {
                    /* The previous line was NOT co-linear */
                    DrawLine(vp,rx1,ry1,res2[2],res2[3],res2[4],res2[5],rx2,ry2,
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                    DrawJoin(vp, res2[2],res2[3], res3[6],res3[7],
                                res2[4],res2[5], res3[0],res3[1],
                                LPat, NPat, PatPos, RemPat );
                }
            }
        }
        else {
            if( (AngleB >= MIN_ANGLE) && (AngleB <= MAX_ANGLE) ) {
                if( !int3 || !int4 ) {
                    /* The next line was co-linear */
                    DrawLine(vp,res2[0],res2[1], res2[2],res2[3],
                                res2[4],res2[5], res2[6],res2[7],
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                }
                else {
                    /* The next line was NOT co-linear */
                    DrawLine(vp,res2[0],res2[1],rx3,ry3,rx4,ry4,res2[6],res2[7],
                                Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                                Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                }
            }
            else {
                /* The next line was NOT co-linear */
                DrawLine(vp,res2[0],res2[1], res2[2],res2[3],
                          res2[4],res2[5], res2[6],res2[7],
                          Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                          Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                          dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
                DrawJoin(vp,res2[2],res2[3], res3[6],res3[7],
                          res2[4],res2[5], res3[0],res3[1],
                          LPat, NPat, PatPos, RemPat );
            }
        }

        /* Copy incremental results */
        for( j = 0; j < 8; j++ ) {
            res1[j] = res2[j];
            res2[j] = res3[j];
        }
        AngleA = AngleB;
        rx1 = rx3;      ry1 = ry3;
        rx2 = rx4;      ry2 = ry4;
        int1 = int3;
        int2 = int4;
        dx1 = dx2;      dy1 = dy2;
        dx2 = dx3;      dy2 = dy3;
    }

    if( !Close && (NPoints > 4) ) {
        if( (AngleA >= MIN_ANGLE) && (AngleA <= MAX_ANGLE) ) {
            if( !int1 || !int2 ) {
                /* The next line was co-linear */
                DrawLine(vp,    res2[0],res2[1], res2[2],res2[3],
                                res2[4],res2[5], res2[6],res2[7],
                                Poly[NPoints-4], Poly[NPoints-3],
                                Poly[NPoints-2], Poly[NPoints-1],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
            }
            else {
                /* The next line was NOT co-linear */
                DrawLine(vp,rx1,ry1, res2[2],res2[3], res2[4],res2[5], rx2,ry2,
                                Poly[NPoints-4], Poly[NPoints-3],
                                Poly[NPoints-2], Poly[NPoints-1],
                                dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
            }
        }
        else {
            DrawLine(vp,res2[0],res2[1], res2[2],res2[3],
                        res2[4],res2[5], res2[6],res2[7],
                        Poly[NPoints-4], Poly[NPoints-3],
                        Poly[NPoints-2], Poly[NPoints-1],
                        dx2, dy2, LPat, NPat, &PatPos, &RemPat, Width );
        }
    }
}


void vp_bevel(  int vp,
                float Width, float *Poly, int NPoints, int Close,
                float *LPat, int NPat )
{
    float
        res1[8], res2[8],
        RemPat = LPat[0],
        dx1, dy1, dx2, dy2;
    int
        i, j, PatPos = 0, limit;

    NPoints *= 2;

    if( Close )         limit = NPoints;
    else                limit = NPoints - 4;

    MakeFatLine(        Poly[0], Poly[1], Poly[2], Poly[3],
                Width, res1, &dx1, &dy1 );
    for( i = 0; i < limit; i += 2 ) {
        MakeFatLine(    Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                        Poly[(i+4)%NPoints], Poly[(i+5)%NPoints],
                        Width, res2, &dx2, &dy2 );
        DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                  res1[4],res1[5], res1[6],res1[7],
                  Poly[i], Poly[i+1], Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                  dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
        DrawJoin(vp,res1[2],res1[3], res2[6],res2[7],
                  res1[4],res1[5], res2[0],res2[1],
                  LPat, NPat, PatPos, RemPat );

        for( j = 0; j < 8; j++ ) {
            res1[j] = res2[j];
        }
        dx1 = dx2;      dy1 = dy2;
    }

    if( !Close ) {
        DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                  res1[4],res1[5], res1[6],res1[7],
                  Poly[i], Poly[i+1], Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                  dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
    }
}


void vp_round(  int vp,
                float Width, float *Poly, int NPoints, int Close,
                float *LPat, int NPat )
{
    float
        res1[8],
        RemPat = LPat[0],
        dx1, dy1;
    int
        i, PatPos = 0, limit;

    NPoints *= 2;

    if( Close )         limit = NPoints;
    else                limit = NPoints - 4;

    for( i = 0; i < limit; i += 2 ) {
        MakeFatLine(    Poly[i], Poly[i+1],
                        Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                        Width, res1, &dx1, &dy1 );
        DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                  res1[4],res1[5], res1[6],res1[7],
                  Poly[i], Poly[i+1], Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                  dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
        CircleJoin(vp,Poly[(i+2)%NPoints], Poly[(i+3)%NPoints], Width/2,
                LPat, NPat, PatPos, RemPat );
    }

    if( !Close ) {
        MakeFatLine(    Poly[NPoints-4], Poly[NPoints-3],
                        Poly[NPoints-2], Poly[NPoints-1],
                        Width, res1, &dx1, &dy1 );
        DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                  res1[4],res1[5], res1[6],res1[7],
                  Poly[NPoints-4], Poly[NPoints-3],
                  Poly[NPoints-2], Poly[NPoints-1],
                  dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
    }
}


void vp_none(   int vp,
                float Width, float *Poly, int NPoints, int Close,
                float *LPat, int NPat )
{
    float
        res1[8],
        RemPat = LPat[0],
        dx1, dy1;
    int
        i, PatPos = 0, limit;

    NPoints *= 2;

    if( Close )         limit = NPoints;
    else                limit = NPoints - 2;

    for( i = 0; i < limit; i += 2 ) {
        MakeFatLine(    Poly[i], Poly[i+1],
                        Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                        Width, res1, &dx1, &dy1 );
        DrawLine(vp,res1[0],res1[1], res1[2],res1[3],
                  res1[4],res1[5], res1[6],res1[7],
                  Poly[i], Poly[i+1], Poly[(i+2)%NPoints], Poly[(i+3)%NPoints],
                  dx1, dy1, LPat, NPat, &PatPos, &RemPat, Width );
    }
}


static void DrawJoin( int vp,
                        float x1, float y1,
                        float x2, float y2,
                        float x3, float y3,
                        float x4, float y4,
                        float *LPat, int NPat, int PatPos, float RemPat)
{
    float
        Poly[8];

    if( PatPos % 2 )    return;

    Poly[0] = x1;       Poly[1] = y1;   Poly[2] = x2;   Poly[3] = y2;
    Poly[4] = x3;       Poly[5] = y3;   Poly[6] = x4;   Poly[7] = y4;
    vp_poly( vp, Poly, 4, 1 );
}


static void DrawLine(   int vp,
                        float x1, float y1,
                        float x2, float y2,
                        float x3, float y3,
                        float x4, float y4,
                        float lx1, float ly1,
                        float lx2, float ly2,
                        float dx, float dy,
                        float *lp, int np, int *pp, float *rp, float w )
{
    float
        Poly[8],
        tx1, ty1, tx2, ty2, tx3, ty3, tx4, ty4,
        length, prop, lenx, leny;
    double
        d1, d2;

    if( !np ) {
        Poly[0] = x1;   Poly[1] = y1;   Poly[2] = x2;   Poly[3] = y2;
        Poly[4] = x3;   Poly[5] = y3;   Poly[6] = x4;   Poly[7] = y4;
        vp_poly( vp, Poly, 4, 1 );
        return;
    }

    lenx = lx2 - lx1;   leny = ly2 - ly1;
    d1 = (lenx);        d2 = (leny);
    length = sqrtf( d1*d1 + d2*d2) / w;
    tx1=x1; ty1=y1; tx4=x4; ty4=y4;

    while( length > 0 ) {
        if( *rp > length ) {
            *rp -= length;
            if( !(*pp % 2) ) {
                Poly[0] = tx1;  Poly[1] = ty1;  Poly[2] = x2;   Poly[3] = y2;
                Poly[4] = x3;   Poly[5] = y3;   Poly[6] = tx4;  Poly[7] = ty4;
                vp_poly( vp, Poly, 4, 1 );
            }
            length = 0;
        }
        else {
            prop = (*rp)/(length);
            lx1 += (lenx)*(prop);       ly1 += (leny)*(prop);
            tx2 = lx1 + dx;     ty2 = ly1 + dy;
            tx3 = lx1 - dx;     ty3 = ly1 - dy;
            if( !(*pp % 2) ) {
                Poly[0] = tx1;  Poly[1] = ty1;  Poly[2] = tx2;  Poly[3] = ty2;
                Poly[4] = tx3;  Poly[5] = ty3;  Poly[6] = tx4;  Poly[7] = ty4;
                vp_poly( vp, Poly, 4, 1 );
            }
            (*pp)++;
            if( *pp >= np )     *pp = 0;
            lenx -= (lenx)*(prop);      leny -= (leny)*(prop);
            length -= *rp;
            *rp = lp[*pp];
            tx1 = tx2; ty1 = ty2;
            tx4 = tx3; ty4 = ty3;
        }
    }
}


static void CircleJoin( int vp,
                        float x, float y, float r,
                        float *lp, int np, int pp, float rp )
{
    float
        Poly[40];

    if( np && (pp % 2) && (lp[pp] != rp) )      return;

    (void)vp_arc( x, y, r, r, 0., 0., Poly, 1 );
    vp_spline( vp, Poly, 20 );
}


static int Intersect( float *L1, float *L2, float *rx, float *ry )
{
    int
        i;
    double
        L1D[4], L2D[4],
        a1, b1, c1,
        a2, b2, c2,
        cr;

    for( i = 0; i < 4; i++ ) {
        L1D[i] = (L1[i]);
        L2D[i] = (L2[i]);
    }

    a1 = L1D[3] - L1D[1]; b1 = L1D[0] - L1D[2];
    c1 = L1D[2]*L1D[1] - L1D[3]*L1D[0];

    a2 = L2D[3] - L2D[1]; b2 = L2D[0] - L2D[2];
    c2 = L2D[2]*L2D[1] - L2D[3]*L2D[0];

    cr = a2*b1 - b2*a1;
    if( cr == 0 ) {
        return 0;
    }
    *rx = ((b2*c1 - c2*b1) / cr);
    *ry = ((c2*a1 - a2*c1) / cr);
    return 1;
}


static void MakeFatLine(        float x1, float y1, float x2, float y2,
                                float width, float *res, float *dx, float *dy )
{
    float
        angle,
        sin1, cos1, sin2, cos2;

    angle = i_atan2( y2 - y1, x2 - x1 );
    width /= 2;

    *dy = sin1 = width*isin( angle + RIGHT_ANGLE );
    sin2 = width*isin( angle - RIGHT_ANGLE );
    *dx = cos1 = width*icos( angle + RIGHT_ANGLE );
    cos2 = width*icos( angle - RIGHT_ANGLE );

    res[0] = x1 + cos1;         res[1] = y1 + sin1;
    res[2] = x2 + cos1;         res[3] = y2 + sin1;
    res[4] = x2 + cos2;         res[5] = y2 + sin2;
    res[6] = x1 + cos2;         res[7] = y1 + sin2;
}
