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

int GradSmooth( void *Source, void *Dest, int Width, int Height )
{
    /* These are the offsets for each of the 9 masks we will check for */
    /* mean and standard deviation */

    static int
        Offsets[4][6] = {
            { -1,-1, 0,0,  1,1 },
            {  0,-1, 0,0,  0,1 },
            {  1,-1, 0,0, -1,1 },
            {  1, 0, 0,0, -1,0 }
        };

    unsigned char
        *SrcRows[3],
        *D0, *D1,
        *SrcRow,
        *DstRow;
    int
        x, y,
        xx, yy,
        i, j,
        y0,
        n, tot,
        mean, var,
        minvar, minmean,
        vals[4];

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )                    goto Error;

    /* See if channel can handle this request */
    if( !RequestRows( Source, 3 ) )     goto Error;

    /* Initialize working area */
    y0 = 0;
    for( i = 0; i < 3; i++ ) {
        SrcRows[i] = GetRow( Source, i );
        if( !SrcRows[i] )       goto Error;
    }

    for( y = 0; y < Height; y++ ) {
        if( !RowDone() )        goto Error;
        DstRow = y ? D1 : D0;

        for( x = 0; x < Width; x++ ) {
            minvar = 2147483647;
            minmean = 0;
            for( i = 0; i < 4; i++ ) {
                for( j = mean = tot = 0; j < 6; j += 2 ) {
                    xx = x + Offsets[i][j  ];
                    yy = y + Offsets[i][j+1];
                    if( xx < 0 || yy < 0 || xx >= Width || yy >= Height ) {
                        continue;
                    }
                    vals[tot] = SrcRows[yy-y0][xx];
                    mean += vals[tot++];
                }
                if( tot > 1 ) {
                    /* Compute the variance */
                    /* NOTE: The variance will have a factor of tot */
                    /* squared in it */
                    for( j = var = 0; j < tot; j++ ) {
                        n = tot * vals[j] - mean;
                        var += n * n;
                    }
                    var = (1024 * var) / (tot * tot);
                    if( var < minvar ) {
                        minvar = var;
                        minmean = (mean + (tot/2)) / tot;
                    }
                }
            }

            /* Set the pixel */
            if( minmean < 0 )   minmean = 0;
            if( minmean > 255 ) minmean = 255;
            DstRow[x] = minmean;
        }

        if( y ) {
            /* Put the data where it goes */
            if( Dest )  SrcRow = GetRow( Dest, y - 1 );
            else        SrcRow = SrcRows[0];
            DstRow = D0;
            for( j = 0; j < Width; j++ ) {
                SrcRow[j] = DstRow[j];
            }
            PutRow( Dest ? Dest : Source, y - 1 );
            SrcRow = D0; D0 = D1; D1 = SrcRow;

            /* Increment the working area if we're far enough into it */
            SrcRows[0] = SrcRows[1];
            SrcRows[1] = SrcRows[2];
            y0++;
            i = y + 2;
            if( i < Height ) {
                SrcRows[2] = GetRow( Source, i );
                if( !SrcRows[2] )       goto Error;
            }
        }
    }

    /* Put the last row back */
    if( Dest )  SrcRow = GetRow( Dest, Height - 1 );
    else        SrcRow = SrcRows[0];
    DstRow = D0;
    for( j = 0; j < Width; j++ ) {
        SrcRow[j] = DstRow[j];
    }
    PutRow( Dest ? Dest : Source, Height - 1 );

    ReleaseRows( Source );
    nfree( D0 );
    nfree( D1 );
    return 1;
Error :
    ReleaseRows( Source );
    if( D0 )    nfree( D0 );
    if( D1 )    nfree( D1 );
    return 0;
}
