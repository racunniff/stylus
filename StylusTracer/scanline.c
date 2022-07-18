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

void WriteScanLine(     unsigned char *Line, int Width,
                        int XPos, int YPos      )
{
    switch( TempBM.Depth ) {
    case 8 :    IBits7( Line, TempBM.Planes[7], Width );
    case 7 :    IBits6( Line, TempBM.Planes[6], Width );
    case 6 :    IBits5( Line, TempBM.Planes[5], Width );
    case 5 :    IBits4( Line, TempBM.Planes[4], Width );
    case 4 :    IBits3( Line, TempBM.Planes[3], Width );
    case 3 :    IBits2( Line, TempBM.Planes[2], Width );
    case 2 :    IBits1( Line, TempBM.Planes[1], Width );
    case 1 :    IBits0( Line, TempBM.Planes[0], Width );
    }

    ClipBlit( &TempRP, 0, 0, Win->RPort, XPos, YPos, Width, 1, 0xC0 );
}


/*** EOF scanline.c ***/
