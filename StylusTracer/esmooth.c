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

int EdgeSmooth( void *Source, void *Dest, int Width, int Height )
{
    /* These are the offsets for each of the 9 masks we will check for */
    /* mean and standard deviation */

    static int
        Offsets[9][19] = {
            { 9,                -1,-1,  0,-1,  1,-1,
                                -1, 0,  0, 0,  1, 0,
                                -1, 1,  0, 1,  1, 1             },

            { 7,                -1,-2,  0,-2,  1,-2,
                                -1,-1,  0,-1,  1,-1,
                                        0, 0                    },

            { 7,                               1,-2,  2,-2,
                                        0,-1,  1,-1,  2,-1,
                                        0, 0,  1, 0             },

            { 7,                               1,-1,  2,-1,
                                        0, 0,  1, 0,  2, 0,
                                               1, 1,  2, 1      },

            { 7,                        0, 0,  1, 0,
                                        0, 1,  1, 1,  2, 1,
                                               1, 2,  2, 2      },

            { 7,                        0, 0,
                                -1, 1,  0, 1,  1, 1,
                                -1, 2,  0, 2,  1, 2             },

            { 7,                -1, 0,  0, 0,
                         -2, 1, -1, 1,  0, 1,
                         -2, 2, -1, 2                           },

            { 7,         -2,-1, -1,-1,
                         -2, 0, -1, 0,  0, 0,
                         -2, 1, -1, 1                           },

            { 7,         -2,-2, -1,-2,
                         -2,-1, -1,-1,  0,-1,
                                -1, 0,  0, 0                    },
        };

    unsigned char
        *SrcRows[5],
        *DstRows[3],
        *SrcRow,
        *DstRow;
    int
        x, y,
        xx, yy,
        i, j,
        n, tot,
        y0,
        mean, var,
        minvar, minmean,
        vals[9];

    for( i = 0; i < 3; i++ ) {
        DstRows[i] = 0;
    }

    /* See if channel can handle this request */
    if( !RequestRows( Source, 5 ) )     goto Error;

    /* Initialize working area */
    for( i = 0; i < 3; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )       goto Error;
    }

    y0 = 0;
    for( i = 0; i < 5; i++ ) {
        SrcRows[i] = GetRow( Source, i );
        if( !SrcRows[i] )       goto Error;
    }

    for( y = 0; y < Height; y++ ) {
        if( !RowDone() )        goto Error;
        DstRow = (y < 2) ? DstRows[y] : DstRows[2];

        for( x = 0; x < Width; x++ ) {
            minvar = 2147483647;
            minmean = 0;
            for( i = 0; i < 9; i++ ) {
                n = Offsets[i][0];
                for( j = mean = tot = 0; j < n; j++ ) {
                    xx = x + Offsets[i][2*j+1];
                    yy = y + Offsets[i][2*j+2];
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

        if( y >= 2 ) {
            /* Put data back into Source */
            if( Dest )  SrcRow = GetRow( Dest, y - 2 );
            else        SrcRow = SrcRows[0];
            DstRow = DstRows[0];
            for( j = 0; j < Width; j++ ) {
                *SrcRow++ = *DstRow++;
            }
            PutRow( Dest ? Dest : Source, y - 2 );

            /* Increment the working area if we're far enough into it */
            DstRow = DstRows[0];
            DstRows[0] = DstRows[1];
            DstRows[1] = DstRows[2];
            DstRows[2] = DstRow;

            SrcRows[0] = SrcRows[1];
            SrcRows[1] = SrcRows[2];
            SrcRows[2] = SrcRows[3];
            SrcRows[3] = SrcRows[4];
            y0++;
            i = y + 3;
            if( i < Height ) {
                SrcRows[4] = GetRow( Source, i );
                if( !SrcRows[4] )       goto Error;
            }
        }
    }

    /* Put the last two rows back */
    for( i = 0; i < 2; i++ ) {
        if( Dest )      SrcRow = GetRow( Dest, Height - 2 + i );
        else            SrcRow = SrcRows[i];
        DstRow = DstRows[i];
        for( j = 0; j < Width; j++ ) {
            *SrcRow++ = *DstRow++;
        }
        PutRow( Dest ? Dest : Source, Height - 2 + i );
    }

    ReleaseRows( Source );
    for( i = 0; i < 3; i++ ) {
        nfree( DstRows[i] );
    }
    return 1;
Error :
    ReleaseRows( Source );
    for( i = 0; i < 3; i++ ) {
        if( DstRows[i] )        nfree( DstRows[i] );
    }
    return 0;
}
