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

#define EPSILON 1e-36

/*      The matrix is evaluated as follows.  The numbers in the
 *      matrix are:
 *
 *              [a b c d tx ty]
 *
 *      These are used to fill out a 3x3 square matrix as follows:
 *
 *              [a  b  0]
 *              [c  d  0]
 *              [tx ty 1]
 *
 *      To transform user coordinates X and Y into device coordinates
 *      U and V, the equations:
 *
 *      [1]     U = a*X + c*Y + tx
 *      [2]     V = b*X + d*Y + ty
 *
 *      are used.  To derive the inverse of the above transformation,
 *      the following steps can be performed.  First, solve [1] for X:
 *
 *      [3]     X = U/a - c*Y/a - tx/a
 *
 *      Substituting [3] into [2] yields:
 *
 *              V = b*U/a - b*c*Y/a - b*tx/a + d*y + ty
 *      [4]       = b*U/a + (a*d - b*c)*Y/a - b*tx/a + ty
 *
 *      Solving [4] for Y:
 *
 *              (a*d - b*c)*Y/a = V - b*U/a + b*tx/a - ty
 *              (a*d - b*c)*Y   = a*V - b*U + b*tx - a*ty
 *      [5]                 Y   = (a*V - b*U + b*tx - a*ty) / (a*d - b*c)
 *
 *      Substituting [5] into [3]:
 *
 *              X = (U - (a*c*V - b*c*U + b*c*tx - a*c*ty)/(a*d - b*c) - tx)/a
 *                = ((a*d*U - b*c*U -  a*c*V + b*c*U - b*c*tx + a*c*ty
 *                                 - a*d*tx + b*c*tx) / (a*d - b*c)) / a
 *                = ((a*d*U - a*c*V + a*c*ty - a*d*tx) / (a*d - b*c)) / a
 *      [6]       = (d*U - c*V + c*ty - d*tx) / (a*d - b*c)
 *
 *      Reiterating [5] and [6]:
 *
 *      [6]     X = (d*U - c*V + c*ty - d*tx) / (a*d - b*c)
 *      [5]     Y = (a*V - b*U + b*tx - a*ty) / (a*d - b*c)
 *
 *      Note that if (a*d - b*c) is 0, the inverse cannot be obtained.
 *
 *      To demonstrate inverting a transformation, assume we have identity,
 *      i.e. a=1, b=0, c=0, d=1, tx=0, ty=0, and assume we have U = 100
 *      and V = 200:
 *
 *              X = (1*100 - 0*200 + 0*0 - 1*0) / (1*1 - 0*0)
 *                = (  100 - 0     +   0 -   0) / (1   - 0)
 *                =    100                      /  1
 *                =    100
 *              Y = (1*200 - 0*100 + 0*0 - 1*0) / (1*1 - 0*0)
 *                = (  200 - 0     +   0 -   0) / (1   - 0)
 *                =    200                      /  1
 *                =    200
 *
 *      QED.
 */


static void Transform( float Matrix[], float TX, float TY, float *X, float *Y )
{
    *X = Matrix[0] * TX + Matrix[2] * TY + Matrix[4];
    *Y = Matrix[1] * TX + Matrix[3] * TY + Matrix[5];
}


static int Inverse( float Dest[], float Source[] )
{
    float
        a, b, c, d, tx, ty, det;

    a = Source[0];      b = Source[1];
    c = Source[2];      d = Source[3];
    tx= Source[4];      ty= Source[5];
    det = a*d - b*c;
    if( (-EPSILON < det) && (det < EPSILON) ) {
        /* Singularity */
        return 0;
    }
    Dest[0] = d/det;                    Dest[1] = -b/det;
    Dest[2] = -c/det;                   Dest[3] = a/det;
    Dest[4] = (c*ty - d*tx) / det;      Dest[5] = (b*tx - a*ty) / det;
    return 1;
}


/* Arbitrary transformation */
int XForm(      void *Src, int SrcW, int SrcH,
                void *Dst, int DstW, int DstH,
                float *Mat      )
{
    float
        Inv[6];
    int
        Res,
        i, j,
        ii, jj,
        sx1, sy1,
        sx2, sy2;
    float
        CX, CY,                 /* Current FP coords */
        TX, TY,                 /* Transformed FP coords */
        RX, RY,                 /* Radial FP coords */
        Dist,                   /* Current distance */
        Num, Denom,             /* Accumulators */
        Rad, Rad2;              /* Radius of filter */
    unsigned char
        *Source, *Dest;

    if( !Inverse( Inv, Mat ) )  return 0;

    /* Calculate radius of filter */
    Transform( Inv, 0.0, 0.0, &CX, &CY );
    Transform( Inv, 1.0, 1.0, &TX, &TY );
    TX -= CX;   TY -= CY;
    TX *= TX;   TY *= TY;
    if( TX > TY )       Rad2 = TX;
    else                Rad2 = TY;
    Rad = sqrtf(Rad2);

    if( !Rad )  return 0;

    for( i = 0, CY = 0; i < DstH; i++, CY += 1.0 ) {
        if( !RowDone() )        goto Error;
        Dest = GetRow( Dst, i );
        if( !Dest )     goto Error;

        for( j = 0, CX = 0; j < DstW; j++, CX += 1.0 ) {
            /* Transform back to source coords */
            Transform( Inv, CX+0.5, CY+0.5, &TX, &TY );

            /* Now, get all pixels within this radius */
            sx1 = TX - Rad;     sy1 = TY - Rad;
            sx2 = TX + Rad + 1; sy2 = TY + Rad + 1;

            /* Clip the pixels */
            if( (sx2 < 0) || (sy2 < 0) || (sx1 >= SrcW) || (sy1 >= SrcH) ) {
                /* These pixels CANNOT contribute */
                Dest[j] = 0;
                continue;
            }
            if( sx1 < 0 )       sx1 = 0;
            if( sy1 < 0 )       sy1 = 0;
            if( sx2 > SrcW )    sx2 = SrcW;
            if( sy2 > SrcH )    sy2 = SrcH;

            /* Now, accumulate the weighted average */
            Num = Denom = 0;
            for( ii = sy1; ii < sy2; ii++ ) {
                Source = GetRow( Src, ii );
                if( !Source )   goto Error;

                for( jj = sx1; jj < sx2; jj++ ) {
                    RX = TX - jj - 0.5; RY = TY - ii - 0.5;
                    Dist = RX*RX + RY*RY;
                    if( Dist < Rad2 ) {
                        /* This pixel lies within the filter */
                        /* Linear (conic) weighting */
                        Dist = (Rad - sqrtf(Dist)) / Rad;
                        Num += Dist * Source[jj];
                        Denom += Dist;
                    }
                }
            }

            /* Now, put the pixel back */
            if( Denom ) {
                Res = Num / Denom + 0.5;
                if( Res > 255 ) Res = 255;
                Dest[j] = Res;
            }
            else {
                Dest[j] = 0;
            }
        }
        PutRow( Dst, i );
    }
Error :
    return 1;
}

/*** EOF xform.c ***/
