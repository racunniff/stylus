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

static short
    Half6x3[6][6] = {   /* 0 through 18 */
        {  9,  7,  8, 10, 12, 11 },
        {  6,  1,  2, 13, 18, 17 },
        {  5,  4,  3, 14, 15, 16 },
        {  10, 12, 11, 9,  7,  8 },
        {  13, 18, 17, 6,  1,  2 },
        {  14, 15, 16, 5,  4,  3 }
    },
    Half8x4[8][8] = {   /* 0 through 32 */
        { 14, 12, 13, 16, 19, 21, 20, 17 },
        {  5,  4,  3, 10, 28, 29, 30, 23 },
        {  6,  1,  2, 11, 27, 32, 31, 22 },
        {  9,  7,  8, 15, 24, 26, 25, 18 },
        { 19, 21, 20, 17, 14, 12, 13, 16 },
        { 28, 29, 30, 23,  5,  4,  3, 10 },
        { 27, 32, 31, 22,  6,  1,  2, 11 },
        { 24, 26, 25, 18,  9,  7,  8, 15 }
    },
    Half16x8[16][16] = {        /* 0 through 128 */
        { 64, 59, 51, 41, 42, 52, 60, 61, 65, 70, 78, 88, 87, 77, 69, 68 },
        { 58, 34, 28, 19, 20, 29, 35, 53, 71, 95,101,110,109,100, 94, 76 },
        { 50, 27, 14, 12, 13, 16, 30, 45, 79,102,115,117,116,113, 99, 84 },
        { 40, 18,  5,  4,  3, 10, 21, 43, 89,111,124,125,126,119,108, 86 },
        { 39, 17,  6,  1,  2, 11, 22, 44, 90,112,123,128,127,118,107, 85 },
        { 49, 26,  9,  7,  8, 15, 31, 46, 80,103,120,122,121,114, 98, 83 },
        { 57, 33, 25, 24, 23, 32, 36, 54, 72, 96,104,105,106, 97, 93, 75 },
        { 63, 56, 48, 38, 37, 47, 55, 62, 66, 73, 81, 91, 92, 82, 74, 67 },
        { 65, 70, 78, 88, 87, 77, 69, 68, 64, 59, 51, 41, 42, 52, 60, 61 },
        { 71, 95,101,110,109,100, 94, 76, 58, 34, 28, 19, 20, 29, 35, 53 },
        { 79,102,115,117,116,113, 99, 84, 50, 27, 14, 12, 13, 16, 30, 45 },
        { 89,111,124,125,126,119,108, 86, 40, 18,  5,  4,  3, 10, 21, 43 },
        { 90,112,123,128,127,118,107, 85, 39, 17,  6,  1,  2, 11, 22, 44 },
        { 80,103,120,122,121,114, 98, 83, 49, 26,  9,  7,  8, 15, 31, 46 },
        { 72, 96,104,105,106, 97, 93, 75, 57, 33, 25, 24, 23, 32, 36, 54 },
        { 66, 73, 81, 91, 92, 82, 74, 67, 63, 56, 48, 38, 37, 47, 55, 62 }
    };

#define HALF19(n,i,j)   (Half6x3[(i)%6][(j)%6] <= ((18*(n)+127)/255))
#define HALF33(n,i,j)   (Half8x4[(i)%8][(j)%8] <= ((32*(n)+127)/255))
#define HALF129(n,i,j)  (Half16x8[(i)%16][(j)%16] <= ((128*(n)+127)/255))

int HalfFS( void *Chan, int w, int h );
int Half19( void *Chan, int w, int h );
int Half33( void *Chan, int w, int h );
int Half129( void *Chan, int w, int h );

int DoHalftone( int Cmd, Image *Img )
{
    Img->ColorMap = nalloc( 6 );
    if( !Img->ColorMap ) {
        return 0;
    }

    NumToDo( "Halftoning", IMG_MONO, Img, Img->Height );

    switch( Cmd ) {
    case CMD_HALFFS :
        if( HalfFS( Img->Data0, Img->Width, Img->Height ) < 0 ) {
            nfree( Img->ColorMap );
            return -1;
        }
        break;
    case CMD_HALF19 :
        if( Half19( Img->Data0, Img->Width, Img->Height ) < 0 ) {
            nfree( Img->ColorMap );
            return -1;
        }
        break;
    case CMD_HALF33 :
        if( Half33( Img->Data0, Img->Width, Img->Height ) < 0 ) {
            nfree( Img->ColorMap );
            return -1;
        }
        break;
    case CMD_HALF129 :
        if( Half129( Img->Data0, Img->Width, Img->Height ) < 0 ) {
            nfree( Img->ColorMap );
            return -1;
        }
        break;
    default :
        Error( "Bad command", "OK" );
        return 0;
    }

    Img->ImageType = IMG_CMAP;
    Img->CmapSize = 2;
    Img->ColorMap[0] = Img->ColorMap[1] = Img->ColorMap[2] = 0;
    Img->ColorMap[3] = Img->ColorMap[4] = Img->ColorMap[5] = 255;
    UpdateImage( Img );

    return 1;
}

int HalfFS( void *Chan, int w, int h )
{
    unsigned char
        *Curr, *Next;
    int
        n, i, j,
                  pc2,
        pn0, pn1, pn2;

    if( !RequestRows( Chan, 2 ) )       goto Error;
    Curr = GetRow( Chan, 0 );
    if( !Curr )                         goto Error;

    for( i = 0; i < h; Curr = Next, i++ ) {
        if( !RowDone() )                goto Error;

        if( i < (h-1) ) {
            Next = GetRow( Chan, i+1 );
            if( !Next )                 goto Error;
        }

        for( j = 0; j < w; j++ ) {
            /* Get current pixel and error factors */
            n = Curr[j] > 127;
            pc2 = ((int)Curr[j]) - (n?255:0);
            pn0 = pn2 = (3*pc2)/16;
            pn1 = (5*pc2)/16;
            pc2 -= pn0 + pn1 + pn2;

            /* Set current pixel */
            Curr[j] = n;

            /* Increment neighbor pixels */
            if( j < (w-1) ) {
                pc2 += (int)Curr[j+1];
                if( pc2 < 0 )   pc2 = 0;
                if( pc2 > 255 ) pc2 = 255;
                Curr[j+1] = pc2;
            }

            if( i < (h-1) ) {
                if( j > 0 ) {
                    pn0 += (int)Next[j-1];
                    if( pn0 < 0 )       pn0 = 0;
                    if( pn0 > 255 )     pn0 = 255;
                    Next[j-1] = pn0;
                }

                pn1 += (int)Next[j  ];
                if( pn1 < 0 )   pn1 = 0;
                if( pn1 > 255 ) pn1 = 255;
                Next[j  ] = pn1;

                pn2 += (int)Next[j+1];
                if( pn2 < 0 )   pn2 = 0;
                if( pn2 > 255 ) pn2 = 255;
                Next[j+1] = pn2;
            }
        }
        PutRow( Chan, i );
    }

    ReleaseRows( Chan );
    return 0;

Error :
    ReleaseRows( Chan );
    return -1;
}


int Half19( void *Chan, int w, int h )
{
    int
        n, i, j;
    unsigned char
        *p;

    if( !RequestRows( Chan, 1 ) )       goto Error;

    for( i = 0; i < h; i++ ) {
        if( !RowDone() )                goto Error;
        p = GetRow( Chan, i );
        if( !p )                        goto Error;
        for( j = 0; j < w; j++ ) {
            n = p[j];
            p[j] = HALF19(n,i,j);
        }
        PutRow( Chan, i );
    }
    ReleaseRows( Chan );
    return 0;

Error :
    ReleaseRows( Chan );
    return -1;
}


int Half33( void *Chan, int w, int h )
{
    int
        n, i, j;
    unsigned char
        *p;

    if( !RequestRows( Chan, 1 ) )       goto Error;

    for( i = 0; i < h; i++ ) {
        if( !RowDone() )                goto Error;
        p = GetRow( Chan, i );
        if( !p )                        goto Error;
        for( j = 0; j < w; j++ ) {
            n = p[j];
            p[j] = HALF33(n,i,j);
        }
        PutRow( Chan, i );
    }
    ReleaseRows( Chan );
    return 0;

Error :
    ReleaseRows( Chan );
    return -1;
}


int Half129( void *Chan, int w, int h )
{
    int
        n, i, j;
    unsigned char
        *p;

    if( !RequestRows( Chan, 1 ) )       goto Error;

    for( i = 0; i < h; i++ ) {
        if( !RowDone() )                goto Error;
        p = GetRow( Chan, i );
        if( !p )                        goto Error;
        for( j = 0; j < w; j++ ) {
            n = p[j];
            p[j] = HALF129(n,i,j);
        }
        PutRow( Chan, i );
    }
    ReleaseRows( Chan );
    return 0;

Error :
    ReleaseRows( Chan );
    return -1;
}

/*** EOF halftone.c ***/
