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

/* These values were chosen because the maximum intermediate value in */
/* the below calculations is MASK*MASK*255, which comes out to */
/* 4,276,101,375, which is less than the maximum 32-bit unsigned long, */
/* 4,294,967,295.  This value is immediately divided by 4096; HOWEVER, */
/* this means the maximum pixel area doable is 4096!  This is approximately */
/* 64 by 64.  If we chose a SHIFT of 10 and a mask of 1023, we can */
/* scale areas of up to 16384 pixels, which is approximately 128 by */
/* 128 pixels, without a whole lot of precision loss. */

#define SHIFT   12
#define MASK    4095

int Scale( void *Src, int SrcW, int SrcH, void *Dst, int DstW, int DstH )
{
    unsigned long
        PixW, PixH,             /* Dest pixel size, in src coords */
        PixX1, PixY1,           /* Upper left of current pixel */
        PixX2, PixY2,           /* Lower left of current pixel */
        LFrac, RFrac,           /* Fractional pixels at left/right sides */
        TFrac, BFrac,           /* Fractional pixels at top/bottom sides */
        Sum,                    /* Sum of the current pixel */
        Denom;                  /* Denominator of the current pixel */
    int
        i, j,                   /* Loop counters */
        res,                    /* The resulting pixel */
        si, sj,                 /* Current source counter */
        sx1, sy1,               /* Start for current source counter */
        sx2, sy2;               /* End for current source counter */
    unsigned char
        *Source, *Dest;

    /* Check to avoid overflows */
    if( (((SrcW/DstW)+1)*((SrcH/DstH)+1)) > (0xFFFFFFFFU/(MASK*255)) ) {
        printf( "Overflow!\n" );
        return 0;
    }

    if( !RequestRows( Src, 1 ) )        goto Error;
    if( !RequestRows( Dst, 1 ) )        goto Error;

    PixW = (SrcW<<SHIFT) / DstW;
    PixH = (SrcH<<SHIFT) / DstH;

    for(        i = 0, PixY1 = 0, PixY2 = PixH;
                i < DstH;
                i++, PixY1 = PixY2, PixY2 += PixH )
    {
        if( !RowDone() )        goto Error;
        Dest = GetRow( Dst, i );
        if( !Dest )             goto Error;

        TFrac = MASK - (PixY1 & MASK);
        BFrac = PixY2 & MASK;
        sy1 = PixY1 >> SHIFT;
        sy2 = 1+(PixY2>>SHIFT);
        if( sy1 < 0 )           sy1 = 0;
        if( sy1 >= SrcH )       continue;
        if( sy2 < 0 )           sy2 = 0;
        if( sy2 >= SrcH )       sy2 = SrcH-1;

        for(    j = 0, PixX1 = 0, PixX2 = PixW;
                j < DstW;
                j++, PixX1 = PixX2, PixX2 += PixW )
        {
            LFrac = MASK - (PixX1 & MASK);
            RFrac = PixX2 & MASK;
            sx1 = PixX1 >> SHIFT;
            sx2 = 1+(PixX2>>SHIFT);
            if( sx1 < 0 )       sx1 = 0;
            if( sx1 >= SrcW )   continue;
            if( sx2 < 0 )       sx2 = 0;
            if( sx2 >= SrcW )   sx2 = SrcW-1;
        
            Source = GetRow( Src, sy1 );
            if( !Source )       goto Error;
            Sum = (LFrac*TFrac*Source[sx1])>>SHIFT;
            Denom = (LFrac*TFrac)>>SHIFT;
            for( sj = sx1+1; sj < sx2; sj++ ) {
                Sum += TFrac*Source[sj];
                Denom += TFrac;
            }
            Sum += (RFrac*TFrac*Source[sj])>>SHIFT;
            Denom += (RFrac*TFrac)>>SHIFT;

            /* Do the middle rows */
            for( si = sy1+1; si < sy2; si++ ) {
                Source = GetRow( Src, si );
                if( !Source )   goto Error;
                Sum += LFrac*Source[sx1];
                Denom += LFrac;
                for( sj = sx1+1; sj < sx2; sj++ ) {
                    Sum += Source[sj]<<SHIFT;
                    Denom += MASK+1;
                }
                Sum += RFrac*Source[sj];
                Denom += RFrac;
            }

            /* Do the last row */
            if( (BFrac > 0) && (si < SrcH) ) {
                Source = GetRow( Src, si );
                if( !Source )   goto Error;
                Sum += (BFrac*LFrac*Source[sx1])>>SHIFT;
                Denom += (BFrac*LFrac)>>SHIFT;
                for( sj = sx1+1; sj < sx2; sj++ ) {
                    Sum += BFrac*Source[sj];
                    Denom += BFrac;
                }
                Sum += (BFrac*RFrac*Source[sj])>>SHIFT;
                Denom += (BFrac*RFrac)>>SHIFT;
            }

            /* Put the final pixel in */
            res = ((MASK/2) + Sum) / Denom;
            if( res > 255 )     res = 255;
            Dest[j] = res;
        }
        /* Put the whole row back */
        PutRow( Dst, i );
    }

    ReleaseRows( Src );
    ReleaseRows( Dst );
    return 1;

Error :
    ReleaseRows( Src );
    ReleaseRows( Dst );
    return 0;
}

/*** EOF scale.c ***/
