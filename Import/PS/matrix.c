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


void Transform( float *X, float *Y, float Matrix[] )
{
    float
        TX, TY;

    TX = Matrix[0] * *X + Matrix[2] * *Y + Matrix[4];
    TY = Matrix[1] * *X + Matrix[3] * *Y + Matrix[5];
    *X = TX;    *Y = TY;
}


int Inverse( float Dest[], float Source[] )
{
    float
        a, b, c, d, tx, ty, det;

    a = Source[0];      b = Source[1];
    c = Source[2];      d = Source[3];
    tx= Source[4];      ty= Source[5];
    det = a*d - b*c;
    if( (-EPSILON < det) && (det < EPSILON) ) {
        /* Singularity */
        return -E_UNDEFINEDRESULT;
    }
#if 0
    Dest[0] = d/det;                    Dest[1] = -c/det;
    Dest[2] = -b/det;                   Dest[3] = a/det;
#else
    Dest[0] = d/det;                    Dest[1] = -b/det;
    Dest[2] = -c/det;                   Dest[3] = a/det;
#endif
    Dest[4] = (c*ty - d*tx) / det;      Dest[5] = (b*tx - a*ty) / det;
    return 0;
}

/* Multiply two matrices: R = M1 x M2
 *
 *      [a b 0] [A B 0]   [a*A+b*C   a*B+b*D   0]
 *      [c d 0] [C D 0] = [c*A+d*C   c*B+d*D   0]
 *      [x y 1] [X Y 1]   [x*A+y*C+X x*B+y*D+Y 1]
 *
 */

void MatMult( float R[], float M1[], float M2[] )
{
    float
        a, b, c, d, x, y,
        A, B, C, D, X, Y;

    a = M1[0]; b = M1[1]; c = M1[2]; d = M1[3]; x = M1[4]; y = M1[5];
    A = M2[0]; B = M2[1]; C = M2[2]; D = M2[3]; X = M2[4]; Y = M2[5];
    R[0] = a*A + b*C;     R[1] = a*B + b*D;
    R[2] = c*A + d*C;     R[3] = c*B + d*D;
    R[4] = x*A + y*C + X; R[5] = x*B + y*D + Y;
}

/*** EOF matrix.c ***/
