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

        /***************************************************************\
        *                                                               *
        *       convolve.c - NxM and 3x3 implementations of digital     *
        *       convolutions.  The image is treated as if it was        *
        *       located inside a color 0 'sea'.                         *
        *                                                               *
        *       Ross Cunniff, 2/21/92                                   *
        *                                                               *
        *       Copyright (c) 1992 by Stylus, Inc.                      *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAXROWS 15

/* Forward declaration */
static int Convolve3x3( void *Src, void *Dst,
                        int Width, int Height,
                        int *Conv, int Offset, int Factor       );

int Convolve(   void *Src, void *Dst,
                int Width, int Height,
                int *Kernel,
                int KWidth, int KHeight,
                int Offset, int Factor )
{
    unsigned char
        *SrcRows[MAXROWS],
        *DstRows[MAXROWS],
        *SrcRow,
        *DstRow;
    int
        i, j,           /* Image indexes */
        ii, jj,         /* Kernel indexes */
        y,              /* Current row in SrcRows */
        imin, jmin,     /* Kernel bounds */
        imax, jmax,
        *Kern,          /* Current kernel pointer */
        ww, hh,         /* Size of central portion */
        res;            /* Resulting pixel */
    long
        sum;            /* Sum of products */

    if( (KWidth == 3) && (KHeight == 3) ) {
        return Convolve3x3( Src, Dst, Width, Height, Kernel, Offset, Factor );
    }

    for( i = 0; i < MAXROWS; i++ ) {
        DstRows[i] = 0;
    }

    /* See if channel has enough memory to support kernel */
    if( KHeight > MAXROWS )             goto Error;
    if( !RequestRows( Src, KHeight ) )  goto Error;

    /* Initialize working area */
    for( i = 0; i < KHeight; i++ ) {
        SrcRows[i] = GetRow( Src, i );
        if( !SrcRows[i] )               goto Error;
    }

    /* Initialize kernel bounds */
    imin = KHeight / 2;         imax = KHeight - imin;
    jmin = KWidth / 2;          jmax = KWidth - jmin;
    ww = Width - jmax + 1;      hh = Height - imax + 1;

    /* Get destination buffer */
    for( i = 0; i <= imin; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )               goto Error;
    }

    /* For now, zero-pad the image to the appropriate size (it's easy...) */

    /* Convolve the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[i];

        /* Convolve the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            sum = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0],
                                Kern = Kernel + (imin-i)*KWidth + jmin - j;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y], Kern += jmin - j )
            {
                for( jj = -j; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            sum = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin,
                                Kern = Kernel + (imin-i)*KWidth;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            sum = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin,
                                Kern = Kernel + (imin-i)*KWidth;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y]+j-jmin,
                                 Kern += j+jmax-Width )
            {
                for( jj = j - jmin; jj < Width; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }
    }

    /* Convolve the middle rows of the image */
    for( i = imin; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Convolve the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            sum = 0;
            for(        y = -imin, SrcRow = SrcRows[0], Kern = Kernel+jmin-j;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y], Kern += jmin - j )
            {
                for( jj = -j; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the middle columns of the image */
        for( j = jmin; j < ww; j++ ) {
            sum = 0;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin, Kern = Kernel;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin    )
            {
                for( jj = -jmin; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            sum = 0;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin, Kern = Kernel;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin,
                                        Kern += j + jmax - Width        )
            {
                for( jj = j-jmin; jj < Width; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Put the result into source */
        if( Dst )       SrcRow = GetRow( Dst, i - imin );
        else            SrcRow = SrcRows[0];
        DstRow = DstRows[0];
        for( j = 0; j < Width; j++ ) {
            *SrcRow++ = *DstRow++;
        }
        PutRow( Dst ? Dst : Src, i - imin );


        /* Increment the working area */
        DstRow = DstRows[0];
        for( j = 1; j <= imin; j++ ) {
            DstRows[j-1] = DstRows[j];
        }
        DstRows[imin] = DstRow;

        for( j = 1; j < KHeight; j++ ) {
            SrcRows[j-1] = SrcRows[j];
        }
        if( (i + imax) < Height ) {
            j--;
            SrcRows[j] = GetRow( Src, i + imax );
            if( !SrcRows[j] )   goto Error;
        }
    }

    /* Convolve the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Convolve the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            sum = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0],
                                        Kern = Kernel+jmin-j;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y], Kern += jmin - j )
            {
                for( jj = -j; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            sum = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0]+j-jmin,
                                Kern = Kernel;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Convolve the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            sum = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0] + j - jmin,
                                Kern = Kernel;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin,
                                Kern += j+jmax-Width )
            {
                for( jj = j-jmin; jj < Width; jj++ ) {
                    sum += *SrcRow++ * *Kern++;
                }
            }
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            *DstRow++ = res;
        }

        /* Put the result into source */
        if( Dst )       SrcRow = GetRow( Dst, i - imin );
        else            SrcRow = SrcRows[0];
        DstRow = DstRows[0];
        for( j = 0; j < Width; j++ ) {
            *SrcRow++ = *DstRow++;
        }
        PutRow( Dst ? Dst : Src, i - imin );

        DstRow = DstRows[0];
        for( j = 1; j <= imin; j++ ) {
            DstRows[j-1] = DstRows[j];
        }
        DstRows[imin] = DstRow;

        /* Increment the working area */
        for( j = 1; j < KHeight; j++ ) {
            SrcRows[j-1] = SrcRows[j];
        }
    }

    for( i = 0; i < imin; i++ ) {
        if( Dst )       SrcRow = GetRow( Dst, Height - imin + i );
        else            SrcRow = SrcRows[i];
        DstRow = DstRows[i];
        for( j = 0; j < Width; j++ ) {
            *SrcRow++ = *DstRow++;
        }
        PutRow( Dst ? Dst : Src, Height - imin + i );
    }

    /* Normal termination */
    for( i = 0; i <= imin; i++ ) {
        nfree( DstRows[i] );
    }
    ReleaseRows( Src );
    return 0;

Error :
    /* Error termination */
    for( i = 0; i <= imin; i++ ) {
        if( DstRows[i] )        nfree( DstRows[i] );
    }
    ReleaseRows( Src );
    return -1;
}


static int Convolve3x3( void *Src, void *Dst,
                        int Width, int Height,
                        int *Conv, int Offset, int Factor       )
{
    unsigned char
        *S0, *S1, *S2,
        *D0, *D1;
    int
        i, j,           /* Image indexes */
        res;            /* Resulting pixel */
    long
        sum;            /* Sum of products */

    /* See if channel has enough memory to support kernel */
    if( !RequestRows( Src, 3 ) )        goto Error;

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )    goto Error;

    S0 = GetRow( Src, 0 ); S1 = GetRow( Src, 1 ); S2 = GetRow( Src, 2 );

    if( !(S0 && S1 && S2) )             goto Error;

    Width--;    Height--;

    /* Convolve the first row */
        if( !RowDone() )        goto Error;

        /* Convolve the first column: */
        /*      XXX */
        /*      X45 */
        /*      X78 */
            sum = 0;
            sum += S0[0  ] * Conv[4];
            sum += S0[1  ] * Conv[5];
            sum += S1[0  ] * Conv[7];
            sum += S1[1  ] * Conv[8];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D0[0] = res;

        /* Convolve the middle columns: */
        /*      XXX */
        /*      345 */
        /*      678 */
        for( j = 1; j < Width; j++ ) {
            sum = 0;
            sum += S0[j-1] * Conv[3];
            sum += S0[j  ] * Conv[4];
            sum += S0[j+1] * Conv[5];
            sum += S1[j-1] * Conv[6];
            sum += S1[j  ] * Conv[7];
            sum += S1[j+1] * Conv[8];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D0[j] = res;
        }

        /* Convolve the last column: */
        /*      XXX */
        /*      34X */
        /*      67X */
            sum = 0;
            sum += S0[j-1] * Conv[3];
            sum += S0[j  ] * Conv[4];
            sum += S1[j-1] * Conv[6];
            sum += S1[j  ] * Conv[7];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D0[j] = res;

    /* Convolve the middle rows */
    for( i = 1; i < Height; i++ ) {
        if( !RowDone() )        goto Error;

        /* Convolve the first column: */
        /*      X12 */
        /*      X45 */
        /*      X78 */
            sum = 0;
            sum += S0[0  ] * Conv[1];
            sum += S0[1  ] * Conv[2];
            sum += S1[0  ] * Conv[4];
            sum += S1[1  ] * Conv[5];
            sum += S2[0  ] * Conv[7];
            sum += S2[1  ] * Conv[8];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[0] = res;

        /* Convolve the middle columns: */
        /*      012 */
        /*      345 */
        /*      678 */
        for( j = 1; j < Width; j++ ) {
            sum = 0;
            sum += S0[j-1] * Conv[0];
            sum += S0[j  ] * Conv[1];
            sum += S0[j+1] * Conv[2];
            sum += S1[j-1] * Conv[3];
            sum += S1[j  ] * Conv[4];
            sum += S1[j+1] * Conv[5];
            sum += S2[j-1] * Conv[6];
            sum += S2[j  ] * Conv[7];
            sum += S2[j+1] * Conv[8];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[j] = res;
        }

        /* Convolve the last column: */
        /*      01X */
        /*      34X */
        /*      67X */
            sum = 0;
            sum += S0[j-1] * Conv[0];
            sum += S0[j  ] * Conv[1];
            sum += S1[j-1] * Conv[3];
            sum += S1[j  ] * Conv[4];
            sum += S2[j-1] * Conv[6];
            sum += S2[j  ] * Conv[7];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[j] = res;

        /* Put the result back into src */
        if( Dst )       S0 = GetRow( Dst, i-1 );
        for( j = 0; j <= Width; j++ ) {
            S0[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );
        S0 = D0; D0 = D1; D1 = S0;

        /* Increment the working area */
        S0 = S1;
        S1 = S2;
        if( (i + 1) < Height ) {
            S2 = GetRow( Src, i+2 );
            if( !S2 )                   goto Error;
        }
    }

    /* Convolve the last row */
        if( !RowDone() )        goto Error;

        /* Convolve the first column: */
        /*      X12 */
        /*      X45 */
        /*      XXX */
            sum = 0;
            sum += S0[0  ] * Conv[1];
            sum += S0[1  ] * Conv[2];
            sum += S1[0  ] * Conv[4];
            sum += S1[1  ] * Conv[5];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[0] = res;

        /* Convolve the middle columns: */
        /*      012 */
        /*      345 */
        /*      XXX */
        for( j = 1; j < Width; j++ ) {
            sum = 0;
            sum += S0[j-1] * Conv[0];
            sum += S0[j  ] * Conv[1];
            sum += S0[j+1] * Conv[2];
            sum += S1[j-1] * Conv[3];
            sum += S1[j  ] * Conv[4];
            sum += S1[j+1] * Conv[5];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[j] = res;
        }

        /* Convolve the last column: */
        /*      01X */
        /*      34X */
        /*      XXX */
            sum = 0;
            sum += S0[j-1] * Conv[0];
            sum += S0[j  ] * Conv[1];
            sum += S1[j-1] * Conv[3];
            sum += S1[j  ] * Conv[4];
            res = Offset + sum / Factor;
            if( res < 0 )       res = 0;
            if( res > 255 )     res = 255;
            D1[j] = res;

        /* Put the last two rows back */
        if( Dst )       S0 = GetRow( Dst, i-1 );
        for( j = 0; j <= Width; j++ ) {
            S0[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );

        if( Dst )       S1 = GetRow( Dst, i );
        for( j = 0; j <= Width; j++ ) {
            S1[j] = D1[j];
        }
        PutRow( Dst ? Dst : Src, i );

    /* Normal termination */
    ReleaseRows( Src );
    nfree( D0 );
    nfree( D1 );
    return 0;

Error :
    /* Error termination */
    ReleaseRows( Src );
    if( D0 )    nfree( D0 );
    if( D1 )    nfree( D1 );
    return -1;
}

/*** EOF convolve.c ***/
