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
        *       median.c - NxM and 3x3 implementations of the           *
        *       median averaging convolution.                           *
        *                                                               *
        *       Ross Cunniff, 2/21/92                                   *
        *                                                               *
        *       Copyright (c) 1992 by Stylus, Inc.                      *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAXROWS 15

/* Macros to make writing all of this inline code crud easier */
#define ZEROHIST        memset( Hist, 0, 256*sizeof(int) )

#define GETMED(total)   { \
    ltmedian = 0; \
    for( median = 0; (median < 255) && (ltmedian <= total); median++ ) { \
        ltmedian += Hist[median]; \
    } \
    if( ltmedian > total )      ltmedian -= Hist[median]; \
}

#define ADDPIX  if( curr < median )     ltmedian++; Hist[curr]++

#define DELPIX  if( curr < median )     ltmedian--; Hist[curr]--

#define MOVEMED(total)  { \
    if( ltmedian > total ) { \
        do { \
            ltmedian -= Hist[--median]; \
        } while( (median > 0) && (ltmedian > total) ); \
    } \
    else { \
        while( (median < 255) && ((ltmedian + Hist[median]) <= total) ) { \
            ltmedian += Hist[median++]; \
        } \
    } \
}

static int
    Hist[256];

/* Forward declarations */
static int Median1xN( void *Src, void *Dst, int KHeight, int Width, int Height );
static int Median3x3( void *Src, void *Dst, int Width, int Height );

int Median(     void *Src, void *Dst,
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
        KSize,          /* Size of kernel, div 2 */
        ww, hh,         /* Size of central portion */
        median,         /* Current median */
        curr,           /* Current pixel value */
        total,          /* Total number of pixels, div 2 */
        ltmedian;       /* Number of pixels less than median */

    if( KWidth == 1 ) {
        return Median1xN( Src, Dst, KHeight, Width, Height );
    }
    else if( (KWidth == 3) && (KHeight == 3) ) {
        return Median3x3( Src, Dst, Width, Height );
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
    KSize = (KWidth*KHeight)/2;

    /* Get destination buffer */
    for( i = 0; i <= imin; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )       goto Error;
    }

    /* Find the median of the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[i];

        /* Find the median of the first column of the image */
            ZEROHIST;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    Hist[SrcRow[jj]]++;
                }
            }

            total = ((imax+i) * jmax) / 2;
            GETMED(total);
            *DstRow++ = median;

        /* Find the median of the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            /* Increment the histogram */
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            total = ((imax+i) * (jmax+j)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
        }

        /* Find the median of the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            total = ((imax+i) * KWidth) / 2;
            MOVEMED(total);
            *DstRow++ = median;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
            }
        }

        /* Find the median of the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            total = ((imax+i) * (Width+jmin-j)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
            }
        }
    }

    /* Find the median of the middle rows of the image */
    for( /* NO INIT */; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Find the median of the first column of the image */
            ZEROHIST;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    Hist[SrcRow[jj]]++;
                }
            }
            /* Find the median */
            total = (KHeight * jmax) / 2;
            GETMED(total);
            *DstRow++ = median;

        /* Find the median of the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            total = (KHeight * (jmax+j)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
        }

        /* Find the median of the middle columns of the image */
        for( j = jmin; j < ww; j++ ) {
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            MOVEMED(KSize);
            *DstRow++ = median;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
            }
        }

        /* Find the median of the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            total = (KHeight * (Width+jmin-j)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
            }
        }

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
        if( (i + imax) < Height ) {
            SrcRows[j] = GetRow( Src, i + imax );
            if( !SrcRows[j] )   goto Error;
        }
    }

    /* Find the median of the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Find the median of the first column of the image */
            ZEROHIST;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                for( jj = 0; jj < jmax; jj++ ) {
                    Hist[SrcRow[jj]]++;
                }
            }
            total = ((Height+imin-i) * jmax) / 2;
            GETMED(total);
            *DstRow++ = median;

        /* Find the median of the next columns of the image */
        for( j = 1; j < jmin; j++ ) {
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            total = ((Height+imin-i) * (jmax+j)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
        }

        /* Find the median of the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j+jmax-1];
                ADDPIX;
            }
            total = ((Height+imin-i) * KWidth) / 2;
            MOVEMED(total);
            *DstRow++ = median;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
            }
        }

        /* Find the median of the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            total = ((Height+imin-i)*(Width+jmin-i)) / 2;
            MOVEMED(total);
            *DstRow++ = median;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                curr = SrcRow[j-jmin];
                DELPIX;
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


static int Median1xN( void *Src, void *Dst, int KHeight, int Width, int Height )
{
    unsigned char
        *SrcRows[MAXROWS],      /* Current buffered rows */
        *DstRows[MAXROWS],      /* Current buffered destination */
        **SrcP,                 /* Pointer into SrcRows */
        *SrcRow,                /* Current src row */
        *DstRow;                /* Current dest row */
    int
        i, j,           /* Image indexes */
        ii,             /* Kernel index */
        imin,           /* Size to upper-left of kernel center */
        imax,           /* Size to lower-right of kernel center */
        hh,             /* Size of central portion */
        median,         /* Current median */
        total,          /* Total number of pixels, div 2 */
        ltmedian;       /* Number of pixels less than median */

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

    hh = Height - imax + 1;

    /* Get destination buffer */
    for( i = 0; i <= imin; i++ ) {
        DstRows[i] = nalloc( Width );
        if( !DstRows[i] )       goto Error;
    }

    /* Find the median of the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[i];

        /* Find the median of the columns of the image */
        for( j = 0; j < Width; j++ ) {
            ZEROHIST;
            for(        ii = -i, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                Hist[SrcRow[j]]++;
            }

            total = (imax+i) / 2;
            GETMED(total);
            *DstRow++ = median;
        }
    }

    /* Find the median of the middle rows of the image */
    for( /* NO INIT */; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Find the median of the columns of the image */
        for( j = 0; j < Width; j++ ) {
            ZEROHIST;
            for(        ii = -imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < imax;
                        ii++, SrcRow = *SrcP++  )
            {
                Hist[SrcRow[j]]++;
            }
            /* Find the median */
            total = KHeight / 2;
            GETMED(total);
            *DstRow++ = median;
        }

        /* Put the result back */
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
        if( (i + imax) < Height ) {
            SrcRows[j] = GetRow( Src, i + imax );
            if( !SrcRows[j] )   goto Error;
        }
    }

    /* Find the median of the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Find the median of the columns of the image */
        for( j = 0; j < Width; j++ ) {
            ZEROHIST;
            for(        ii = i-imin, SrcP = SrcRows, SrcRow = *SrcP++;
                        ii < Height;
                        ii++, SrcRow = *SrcP++  )
            {
                Hist[SrcRow[j]]++;
            }
            total = (Height+imin-i) / 2;
            GETMED(total);
            *DstRow++ = median;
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


static int Median3x3( void *Src, void *Dst, int Width, int Height )
{
    unsigned char
        *S0, *S1, *S2,
        *D0, *D1, *RP;
    int
        i, j,           /* Image indexes */
        curr,           /* Current pixel */
        median,         /* Current median */
        ltmedian;       /* # of pixels less than median */

    D0 = D1 = 0;
    /* See if channel has enough memory to support kernel */
    if( !RequestRows( Src, 3 ) )        goto Error;

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )    goto Error;

    S0 = GetRow( Src, 0 ); S1 = GetRow( Src, 1 ); S2 = GetRow( Src, 2 );

    if( !(S0 && S1 && S2) )             goto Error;

    Width--;    Height--;

    /* Find the median of the first row */
        if( !RowDone() )        goto Error;

        /* Find the median of the first column */
            ZEROHIST;
            Hist[S0[0  ]]++;    Hist[S0[1  ]]++;
            Hist[S1[0  ]]++;    Hist[S1[1  ]]++;
            GETMED(2);
            D0[0] = median;

        /* Find the median of the middle columns */
        for( j = 1; j < Width; j++ ) {
            curr = S0[j+1];     ADDPIX;
            curr = S1[j+1];     ADDPIX;
            MOVEMED(3);
            D0[j] = median;
            curr = S0[j-1];     DELPIX;
            curr = S1[j-1];     DELPIX;
        }

        /* Find the median of the last column */
            MOVEMED(2);
            D0[j] = median;

    /* Find the median of the middle rows */
    for( i = 1; i < Height; i++ ) {
        if( !RowDone() )        goto Error;

        /* Find the median of the first column: */
            ZEROHIST;
            Hist[S0[0  ]]++;    Hist[S0[1  ]]++;
            Hist[S1[0  ]]++;    Hist[S1[1  ]]++;
            Hist[S2[0  ]]++;    Hist[S2[1  ]]++;
            GETMED(3);
            D1[0] = median;

        /* Find the median of the middle columns */
        for( j = 1; j < Width; j++ ) {
            curr = S0[j+1];     ADDPIX;
            curr = S1[j+1];     ADDPIX;
            curr = S2[j+1];     ADDPIX;
            MOVEMED(4);
            D1[j] = median;
            curr = S0[j-1];     DELPIX;
            curr = S1[j-1];     DELPIX;
            curr = S2[j-1];     DELPIX;
        }

        /* Find the median of the last column: */
            MOVEMED(3);
            D1[j] = median;

        /* Put the result back into src */
        if( Dst )       RP = GetRow( Dst, i-1 );
        else            RP = S0;
        for( j = 0; j <= Width; j++ ) {
            RP[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );
        S0 = D0; D0 = D1; D1 = S0;

        /* Increment the working area */
        S0 = S1;
        S1 = S2;
        if( (i+1) < Height ) {
            S2 = GetRow( Src, i+2 );
            if( !S2 )                   goto Error;
        }
    }

    /* Find the median of the last row */
        if( !RowDone() )        goto Error;

        /* Find the median of the first column: */
            ZEROHIST;
            Hist[S0[0  ]]++;    Hist[S0[1  ]]++;
            Hist[S1[0  ]]++;    Hist[S1[1  ]]++;
            GETMED(2);
            D1[0] = median;

        /* Find the median of the middle columns: */
        for( j = 1; j < Width; j++ ) {
            curr = S0[j+1];     ADDPIX;
            curr = S1[j+1];     ADDPIX;
            MOVEMED(3);
            D1[j] = median;
            curr = S0[j-1];     DELPIX;
            curr = S1[j-1];     DELPIX;
        }

        /* Find the median of the last column: */
            MOVEMED(2);
            D1[j] = median;

        /* Put the last two rows back */
        if( Dst )       RP = GetRow( Dst, i-1 );
        else            RP = S0;
        for( j = 0; j <= Width; j++ ) {
            RP[j] = D0[j];
        }
        PutRow( Dst ? Dst : Src, i-1 );

        if( Dst )       RP = GetRow( Dst, i );
        else            RP = S1;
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

/*** EOF median.c ***/
