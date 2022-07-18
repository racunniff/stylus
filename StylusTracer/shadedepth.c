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

int DepthFromShade( void *Src, int W, int H, int Iter, float Ps, float Qs )
{
    int
        i, j, I, Res;
    float
        p, q, pq, PQs, fZ, dfZ, Eij, t,
        Wn=0.0001*0.0001, Y, K,
        *Zn, *Zn1, *Si, *Si1;
    unsigned char
        *Row;

    /* assume the initial estimate zero at time n-1 */
    Res = -1;
    Zn = nalloc( W*H*sizeof(float) );
    Zn1 = nalloc( W*H*sizeof(float) );
    Si = nalloc( W*H*sizeof(float) );
    Si1 = nalloc( W*H*sizeof(float) );
    if( !Zn || !Zn1 || !Si || !Si1 )    goto Error;

    for( i = 0; i < H; i++ ) {
        for( j = 0; j < W; j++ ) {
            Zn1[i*W+j] = 0.0;
            Si1[i*W+j] = 0.01;
        }
    }

    for( I = 1; I <= Iter; I++ ) {
        for( i = 0; i < H; i++ ) {
            if( !RowDone() )            goto Error;
            Row = GetRow( Src, i );
            if( !Row )                  goto Error;

            for( j = 0; j < W; j++ ) {
                /* calculate -f(Zij) & df(Zij) */
                if( (j - 1) < 0 || (i - 1) < 0 ) {
                    /* take care boundary */
                    p = q = 0.0;
                }
                else {
                    p = Zn1[i*W+j] - Zn1[i*W+j-1];
                    q = Zn1[i*W+j] - Zn1[(i-1)*W+j];
                }
                pq = 1.0 + p*p + q*q;
                PQs = 1.0 + Ps*Ps + Qs*Qs;
                Eij = Row[j] / 255.0;
                t = (1+p*Ps+q*Qs) / (sqrtf(pq)*sqrtf(PQs));
                if( t < 0.0 )   t = 0.0;
                fZ = -1.0*(Eij - t);
                dfZ = -1.0*((Ps+Qs)/(sqrtf(pq)*sqrtf(PQs))-(p+q)*(1.0+p*Ps+q*Qs)/
                                (sqrtf(pq*pq*pq)*sqrtf(PQs))) ;
                Y = fZ + dfZ*Zn1[i*W+j];
                K = Si1[i*W+j]*dfZ/(Wn+dfZ*Si1[i*W+j]*dfZ);
                Si[i*W+j] = (1.0 - K*dfZ)*Si1[i*W+j]; 
                Zn[i*W+j] = Zn1[i*W+j] + K*(Y-dfZ*Zn1[i*W+j]);
            }
        }

        for( i = 0; i < H; i++ ) {
            for( j = 0; j < W; j++ ) {
                Zn1[i*W+j] = Zn[i*W+j];
                Si1[i*W+j] = Si[i*W+j];
            }
        }
    }

    /* Map to intensities from 0-255 */
    p = q = Zn[0];
    for( i = 0; i < H; i++ ) {
        for( j = 0; j < W; j++ ) {
            Y = Zn[i*W+j];
            if( Y < p ) p = Y;
            if( Y > q ) q = Y;
        }
    }

    q -= p;
    if( q <= 0 )        goto Error;

    for( i = 0; i < H; i++ ) {
        if( !RowDone() )        goto Error;
        Row = GetRow( Src, i );
        if( !Row )      goto Error;
        for( j = 0; j < W; j++ ) {
            Y = 255.0 * (Zn[i*W+j] - p) / q;
            I = Y;
            if( I < 0 )         I = 0;
            if( I > 255 )       I = 255;
            Row[j] = I;
        }
        PutRow( Src, i );
    }
    Res = 0;

Error :
    if( Si1 )   nfree( Si1 );
    if( Si )    nfree( Si );
    if( Zn1 )   nfree( Zn1 );
    if( Zn )    nfree( Zn );
    return Res;
}
