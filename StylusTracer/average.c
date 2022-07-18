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
        *       average.c - NxM and 3x3 implementations of the          *
        *       mean averageing convolution.                            *
        *                                                               *
        *       Ross Cunniff, 2/21/92                                   *
        *                                                               *
        *       Copyright (c) 1992 by Stylus, Inc.                      *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAXROWS 15

/* Forward declaration */
static int Average3x3( void *Src, void *Dst, int Width, int Height );

int Average(    void *Src, void *Dst,
                int Width, int Height,
                int KWidth, int KHeight )
{
    unsigned char
        *SrcRows[MAXROWS],      /* Current buffered rows */
        *DstRows[MAXROWS],      /* Current buffered destination */
        **SrcP,                 /* Pointer into SrcRows */
        *SrcRow,                /* Current src row */
        *DstRow;                /* Current dest row */
    int
        i, j,           /* Image indexes */
        ii, jj,         /* Kernel indexes */
        imin, jmin      /* Size to upper-left of kernel center */,
        imax, jmax,     /* Size to lower-right of kernel center */
        KSize,          /* Size of the kernel */
        ww, hh,         /* Size of central portion */
        res;            /* Resulting pixel */
    long
        sum;            /* Sum of products */

    if( (KWidth == 3) && (KHeight == 3) ) {
        return Average3x3( Src, Dst, Width, Height );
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

    KSize = KWidth * KHeight;

    /* Get destination buffer */
    for( i = 0; i <= imin; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )               goto Error;
    }

    /* Average the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )                goto Error;
        DstRow = DstRows[i];

        /* Average the first column of the image */
            sum = 0;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    sum += SrcRow[jj];
                }
            }
            res = sum / ((imax+i) * jmax);
            *DstRow++ = res;

        /* Average the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / ((imax+i) * (jmax+j));
            *DstRow++ = res;
        }

        /* Average the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / ((imax+i) * KWidth);
            *DstRow++ = res;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
        }

        /* Average the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = sum / ((imax+i) * (Width+jmin-j));
            *DstRow++ = res;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
        }
    }

    /* Average the middle rows of the image */
    for( /* NO INIT */; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Average the first column of the image */
            sum = 0;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    sum += SrcRow[jj];
                }
            }
            res = sum / (KHeight * jmax);
            *DstRow++ = res;

        /* Average the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / (KHeight * (jmax+j));
            *DstRow++ = res;
        }

        /* Average the middle columns of the image */
        for( j = jmin; j < ww; j++ ) {
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / KSize;
            *DstRow++ = res;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
        }

        /* Average the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = sum / (KHeight * (Width+jmin-j));
            *DstRow++ = res;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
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
        j--;
        if( (i+imax) < Height ) {
            SrcRows[j] = GetRow( Src, i + imax );
            if( !SrcRows[j] )   goto Error;
        }
    }


    /* Average the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Average the first column of the image */
            sum = 0;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    sum += SrcRow[jj];
                }
            }
            res = sum / ((Height+imin-i) * jmax);
            *DstRow++ = res;

        /* Average the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / ((Height+imin-i) * (jmax+j));
            *DstRow++ = res;
        }

        /* Average the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                sum += SrcRow[j+jmax-1];
            }
            res = sum / ((Height+imin-i) * KWidth);
            *DstRow++ = res;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
        }

        /* Average the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = sum / ((Height+imin-i)*(Width+jmin-i));
            *DstRow++ = res;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                sum -= SrcRow[j-jmin];
            }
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


static int Average3x3( void *Src, void *Dst, int Width, int Height )
{
    unsigned char
        *S0, *S1, *S2,
        *RP,
        *D0, *D1;
    int
        i, j,           /* Image indexes */
        sum,            /* Sum of products */
        res;            /* Resulting pixel */

    D0 = D1 = 0;
    /* See if channel has enough memory to support kernel */
    if( !RequestRows( Src, 3 ) )        goto Error;

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )    goto Error;

    S0 = GetRow( Src, 0 ); S1 = GetRow( Src, 1 ); S2 = GetRow( Src, 2 );

    if( !(S0 && S1 && S2) )             goto Error;

    Width -= 1; Height -= 1;

    /* Convolve the first row */
        if( !RowDone() )        goto Error;

        /* Convolve the first column: */
        /*      XXX */
        /*      X45 */
        /*      X78 */
            sum = 0;
            sum += S0[0  ]; sum += S0[1  ];
            sum += S1[0  ]; sum += S1[1  ];
            res = sum / 4;
            D0[0] = res;

        /* Convolve the middle columns: */
        /*      XXX */
        /*      345 */
        /*      678 */
        for( j = 1; j < Width; j++ ) {
            sum += S0[j+1];
            sum += S1[j+1];
            res = sum / 6;
            D0[j] = res;
            sum -= S0[j-1];
            sum -= S1[j-1];
        }

        /* Convolve the last column: */
        /*      XXX */
        /*      34X */
        /*      67X */
            res = sum / 4;
            D0[j] = res;


    /* Convolve the middle rows */
    for( i = 1; i < Height; i++ ) {
        if( !RowDone() )        goto Error;

        /* Convolve the first column: */
        /*      X12 */
        /*      X45 */
        /*      X78 */
            sum = 0;
            sum += S0[0  ]; sum += S0[1  ];
            sum += S1[0  ]; sum += S1[1  ];
            sum += S2[0  ]; sum += S2[1  ];
            res = sum / 6;
            D1[0] = res;

        /* Convolve the middle columns: */
        /*      012 */
        /*      345 */
        /*      678 */
        for( j = 1; j < Width; j++ ) {
            sum += S0[j+1];
            sum += S1[j+1];
            sum += S2[j+1];
            res = sum / 9;
            D1[j] = res;
            sum -= S0[j-1];
            sum -= S1[j-1];
            sum -= S2[j-1];
        }

        /* Convolve the last column: */
        /*      01X */
        /*      34X */
        /*      67X */
            res = sum / 6;
            D1[j] = res;

        /* Put the result back into src */
        if( Dst )       RP = GetRow( Dst, i - 1 );
        else            RP = S0;
        for( j = 0; j <= Width; j++ ) {
            RP[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );
        S0 = D0; D0 = D1; D1 = S0;

        /* Increment the working area */
        S0 = S1;
        S1 = S2;
        if( (i+1) < (Height) ) {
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
            sum += S0[0  ]; sum += S0[1  ];
            sum += S1[0  ]; sum += S1[1  ];
            res = sum / 4;
            D1[0] = res;

        /* Convolve the middle columns: */
        /*      012 */
        /*      345 */
        /*      XXX */
        for( j = 1; j < Width; j++ ) {
            sum += S0[j+1];
            sum += S1[j+1];
            res = sum / 6;
            D1[j] = res;
            sum -= S0[j-1];
            sum -= S1[j-1];
        }

        /* Convolve the last column: */
        /*      01X */
        /*      34X */
        /*      XXX */
            res = sum / 4;
            D1[j] = res;

        /* Put the last two rows back */
        if( Dst )       RP = GetRow( Dst, i-1 );
        else            RP = S0;
        for( j = 0; j <= Width; j++ ) {
            RP[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );

        if( Dst )       RP = GetRow( Dst, i );
        else            RP = S0;
        for( j = 0; j <= Width; j++ ) {
            RP[j] = D1[j];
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

/*** EOF average.c ***/
