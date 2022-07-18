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

extern int
    OpPStack( int Op );
int
    LastOp;

Stream
    InStream;

int main( int argc, char **argv )
{
    static char
        Buff[80];
    Var
        Tok;
    int
        e;
    FILE
        *Init;
    Stream
        Str;

    InitImport( argc, argv );

    e = Initialize();
    if( e < 0 ) {
        PV_Error( ErrNames[-e] );
        TermImport();
    }

    Tok.Type = TY_FILE;
    Tok.AccType = ACC_READONLY;
    Tok.NumElems = 0;

    /* Read from init file */
    Init = fopen( "PROGDIR:PSImport.ps", "r" );
    if( Init && (StrFILE( Init, 2147483647, &Str ) >= 0) ) {
        Tok.Val.PtrVal = (void *)Str;
        do {
            e = ExecTok( Tok );

            if( e < 0 ) {
                (void)sprintf( Buff, "Op %s: %s",
                        OpTable[LastOp].OpName, ErrNames[-e] );
                PV_Error( Buff );

                /* Continue with loop */
                e = 0;
            }
        } while( !e );
        CloseStr( Str );
    }

    /* Create stdin */
    LineNum = 1;
    Tok.Val.PtrVal = (void *)InStream;
    do {
        e = ExecTok( Tok );

        if( e < 0 ) {
            (void)sprintf( Buff, "Op %s: %s",
                        OpTable[LastOp].OpName, ErrNames[-e] );
            PV_Error( Buff );

            /* Continue with loop */
            e = 0;
        }
    } while( !e );

    TermImport();

    /* NOTREACHED */
    return 0;
}


/*** EOF main.c ***/
