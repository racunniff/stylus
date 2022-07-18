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
#include <stdio.h>

#define DR      16
#define DC      16

#define MR      (DR-1)
#define MC      (DC-1)

#define DM      2

int
    Dither[DR][DC] = {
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

void GetCorrection( unsigned char *Corr, int Edge, int Corner, int Max )
{
    int
        i, j, g, Cov,
        Cell[DR][DC];
    unsigned char
        ICorr[256];

    /* For each possible grey... */
    for( g = 0; g < 256; g++ ) {
        /* Zero out the cell */
        for( i = 0; i < DR; i++ ) {
            for( j = 0; j < DC; j++ ) {
                Cell[i][j] = 0;
            }
        }
        /* Calculate the dither */
        for( i = 0; i < DR; i++ ) {
            for( j = 0; j < DC; j++ ) {
                /* See if this pixel is on */
                if( (DM*Dither[i][j]) > g )     continue;

                /* Spot on - this one's full */
                Cell[i][j] = Max;

                /* Increment the four edge values */
                Cell[ i       ][(j+1 )&MC] += Edge;
                Cell[(i+1 )&MR][ j       ] += Edge;
                Cell[ i       ][(j+MC)&MC] += Edge;
                Cell[(i+MR)&MR][ j       ] += Edge;

                /* Increment the four corner values */
                Cell[(i+1 )&MR][(j+1 )&MC] += Corner;
                Cell[(i+1 )&MR][(j+15)&MC] += Corner;
                Cell[(i+MR)&MR][(j+1 )&MC] += Corner;
                Cell[(i+MR)&MR][(j+15)&MC] += Corner;
            }
        }

        /* Calculate the actual ink coverage */
        Cov = 0;
        for( i = 0; i < DR; i++ ) {
            for( j = 0; j < DC; j++ ) {
                if( Cell[i][j] > Max )  Cell[i][j] = Max;
                Cov += Cell[i][j];
            }
        }

        /* Set the actual coverage in the range 0-255 */
        Cov = (Cov*255 + (Max*DR*DC/2)) / (Max*DR*DC);
        if( Cov > 255 ) Cov = 255;
        ICorr[g] = Cov;
    }

    /* Invert the correlation table */
    for( g = 0; g < 256; g++ ) {
        Corr[g] = 255;
        for( i = 0; i < 256; i++ ) {
            if( ICorr[i] >= g ) {
                Corr[g] = i;
                break;
            }
        }
    }
}


main()
{
    unsigned char
        Corr[256];
    int
        i;

    GetCorrection( Corr, 143, 0, 999 );
    for( i = 0; i < 256; i++ ) {
        printf( "%3d,", Corr[i] );
        if( (i&7) == 7 )        putchar( '\n' );
    }
}
