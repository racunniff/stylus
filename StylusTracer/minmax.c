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
        *       minmax.c - NxM implementation of the minimum and        *
        *       maximum smoothing filters.                              *
        *                                                               *
        *       Ross Cunniff, 5/29/92                                   *
        *                                                               *
        *       Copyright (c) 1992 by Stylus, Inc.                      *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAXROWS 15

int MinSmooth(  void *Src, void *Dst,
                int Width, int Height,
                int KWidth, int KHeight )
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
        ww, hh,         /* Size of central portion */
        res;            /* Resulting pixel */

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

    /* Convolve the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[i];

        /* Smooth the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 256;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0];
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y]  )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            res = 256;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 256;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y]+j-jmin   )
            {
                for( jj = j - jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }
    }

    /* Convolve the middle rows of the image */
    for( i = imin; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Convolve the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 256;
            for(        y = -imin, SrcRow = SrcRows[0];
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]   )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Convolve the middle columns of the image */
        for( j = jmin; j < ww; j++ ) {
            res = 256;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin    )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Convolve the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 256;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin    )
            {
                for( jj = j-jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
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

    /* Smooth the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Smooth the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 256;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0];
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y]  )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            res = 256;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0]+j-jmin;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 256;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0] + j - jmin;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = j-jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow < res ) res = *SrcRow;
                }
            }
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


int MaxSmooth(  void *Src, void *Dst,
                int Width, int Height,
                int KWidth, int KHeight )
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
        ww, hh,         /* Size of central portion */
        res;            /* Resulting pixel */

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

    /* Convolve the first rows of the image */
    for( i = 0; i < imin; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[i];

        /* Smooth the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0];
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y]  )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            res = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 0;
            for(        y = 0, ii = -i, SrcRow = SrcRows[0] + j - jmin;
                        ii < imax;
                        y++, ii++, SrcRow = SrcRows[y]+j-jmin   )
            {
                for( jj = j - jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }
    }

    /* Convolve the middle rows of the image */
    for( i = imin; i < hh; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Convolve the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 0;
            for(        y = -imin, SrcRow = SrcRows[0];
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]   )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Convolve the middle columns of the image */
        for( j = jmin; j < ww; j++ ) {
            res = 0;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin    )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Convolve the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 0;
            for(        y = -imin, SrcRow = SrcRows[0]+j-jmin;
                        y < imax;
                        y++, SrcRow = SrcRows[imin+y]+j-jmin    )
            {
                for( jj = j-jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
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

    /* Smooth the last rows of the image */
    for( /* NO INIT */; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = DstRows[imin];

        /* Smooth the first columns of the image */
        for( j = 0; j < jmin; j++ ) {
            res = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0];
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y]  )
            {
                for( jj = -j; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the middle columns of the image */
        for( /* NO INIT */; j < ww; j++ ) {
            res = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0]+j-jmin;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = -jmin; jj < jmax; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
            *DstRow++ = res;
        }

        /* Smooth the last columns of the image */
        for( /* NO INIT */; j < Width; j++ ) {
            res = 0;
            for(        y = 0, ii = i-imin, SrcRow = SrcRows[0] + j - jmin;
                        ii < Height;
                        y++, ii++, SrcRow = SrcRows[y] + j - jmin       )
            {
                for( jj = j-jmin; jj < Width; jj++, SrcRow++ ) {
                    if( *SrcRow > res ) res = *SrcRow;
                }
            }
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

/*** EOF minmax.c ***/

