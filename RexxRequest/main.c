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
#include "request.h"

char
    WhatString[] = "$VER: RexxRequest 3.0 (17.7.2022)",
    Copyright[] = "Copyright \251 1995-2022 by Ross Cunniff";

/* Global variables */
struct MsgPort
    AV_Port,
    ReplyPort;
struct Library
    *RexxSysBase;
char
    *ScreenName;
struct Library
    *GadToolsBase;
struct Screen
    *MyIntScr;
int
    Done;

char
    *__procname = "RexxRequest";

int main( void )
{
    long
        Flags,
        RxFlags;

    if( !InitRexx() )           nexit( 1 );
    if( !InitRequest() ) {
        TermRexx();
        nexit( 1 );
    }

    RxFlags = 1 << AV_Port.mp_SigBit;
    while( !Done ) {
        Flags = Wait( RxFlags | SIGBREAKF_CTRL_C );
        if( Flags & SIGBREAKF_CTRL_C ) {
            Done = 1;
        }
        if( Flags & RxFlags ) {
            CheckRexx();
        }
    }

    TermRequest();
    TermRexx();
    nexit( 0 );

    /* NOTREACHED */
    return 0;
}

/*** EOF main.c ***/
