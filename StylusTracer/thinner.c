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

int Thinner( void *Source, void *Dest, int Width, int Height, int BG )
{
    unsigned char
        *SrcRows[4],
        *DstRows[3],
        *SrcRow,
        *DstRow;
    int
        Changed,                /* Did the picture change? */
        Pix,                    /* Current pixel */
        x, y,                   /* Current column, row */
        i, j, y0,               /* Loop counters, base of memory */
        NZ, Z0, Z00, Z02;       /* Neighborhood statistics */
    unsigned char
        N[8],                   /* Neighborhood of current point */
        N0[8],                  /* Neighborhood above current point */
        N2[8];                  /* Neighborhood to the left of current point */

    Changed = 0;

    for( i = 0; i < 3; i++ ) {
        DstRows[i] = 0;
    }

    /* See if channel can handle this request */
    if( !RequestRows( Source, 4 ) )     goto Error;

    /* Initialize working area */
    y0 = 0;
    for( i = 0; i < 4; i++ ) {
        SrcRows[i] = GetRow( Source, i );
        if( !SrcRows[i] )       goto Error;
    }

    for( i = 0; i < 3; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )       goto Error;
    }

    for( y = 0; y < Height; y++ ) {
        if( !RowDone() )        goto Error;
        DstRow = (y < 2) ? DstRows[y] : DstRows[2];

        for( x = 0; x < Width; x++ ) {
            /* Skip background pixels */
            Pix = SrcRows[y-y0][x];
            DstRow[x] = Pix;
            if( Pix == BG )     continue;

            /* Zero out neighbor arrays */
            for( i = 0; i < 8; i++ )    N[i] = N0[i] = N2[i] = BG;

            /* Collect neighbor information */
            if( y >= 2 ) {
                if( x >= 1 )                  N0[1]=     SrcRows[y-2-y0][x-1];
                                              N0[0]=     SrcRows[y-2-y0][x  ];
                if( x < (Width-1) )           N0[7]=     SrcRows[y-2-y0][x+1];
            }

            if( y >= 1 ) {
                if( x >= 2 )            N2[1]=           SrcRows[y-1-y0][x-2];
                if( x >= 1 )            N2[0]=N0[2]=N[1]=SrcRows[y-1-y0][x-1];
                                        N2[7]=      N[0]=SrcRows[y-1-y0][x  ];
                if( x < (Width-1) )           N0[6]=N[7]=SrcRows[y-1-y0][x+1];
            }

            if( x >= 2 )                N2[2]=           SrcRows[y  -y0][x-2];
            if( x >= 1 )                      N0[3]=N[2]=SrcRows[y  -y0][x-1];
                                        N2[6]=N0[4]=     SrcRows[y  -y0][x  ];
            if( x < (Width-1) )               N0[5]=N[6]=SrcRows[y  -y0][x+1];

            if( y < (Height-1) ) {
                if( x >= 2 )            N2[3]=           SrcRows[y+1-y0][x-2];
                if( x >= 1 )            N2[4]=      N[3]=SrcRows[y+1-y0][x-1];
                                        N2[5]=      N[4]=SrcRows[y+1-y0][x  ];
                if( x < (Width-1) )                 N[5]=SrcRows[y+1-y0][x+1];
            }

            /* Get into canonical form */
            for( i = 0; i < 8; i++ ) {
                N[i] = N[i] == Pix;
                N0[i] = N0[i] == Pix;
                N2[i] = N2[i] == Pix;
            }

            /* Extract neighbor statistics */
            NZ = Z0 = Z00 = Z02 = 0;
            for( i = 0; i < 8; i++ ) {
                if( !N[i] ) {
                    NZ++;
                    if( N[(i+1)%8] )    Z0++;
                }
                if( !N0[i] && N0[(i+1)%8] )     Z00++;
                if( !N2[i] && N2[(i+1)%8] )     Z02++;
            }

            /* See if we thin the pixel */
            if( (NZ < 2) || (NZ > 6) )                  continue;
            if( Z0 != 1 )                               continue;
            if( N[0] && N[2] && N[6] && (Z00 == 1) )    continue;
            if( N[0] && N[2] && N[4] && (Z02 == 1) )    continue;

            /* Thin it! */
            Changed = 1;
            DstRow[x] = BG;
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
            y0++;
            i = y + 2;
            if( i < Height ) {
                SrcRows[3] = GetRow( Source, i );
                if( !SrcRows[3] )       goto Error;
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

    /* Normal termination */
    ReleaseRows( Source );
    for( i = 0; i < 3; i++ ) {
        nfree( DstRows[i] );
    }
    return Changed;

Error :
    ReleaseRows( Source );
    for( i = 0; i < 3; i++ ) {
        if( DstRows[i] )        nfree( DstRows[i] );
    }
    return 0;
}
