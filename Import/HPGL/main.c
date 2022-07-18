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
#include "hpgl.h"

/*ARGSUSED*/
void main( int argc, char **argv )
{
    int
        i;

    for( i = 0; i < 256; i++ ) {
        PenWeights[i] = 1.0;
    }

    InitImport( argc, argv );

    do {
        CurrCommand = ParseCommand();
        if( CurrCommand > 0 ) {
            if( Commands[CurrCommand].Interp ) {
                if( !(*Commands[CurrCommand].Interp)() ) {
                    CurrCommand = -1;
                }
            }
        }
    } while( CurrCommand >= 0 );

    if( NumLine && !PolyMode ) {
        (void)EmitPoly( Line, NumLine, 0 );
    }

    TermImport();
}

/*** EOF main.c ***/
