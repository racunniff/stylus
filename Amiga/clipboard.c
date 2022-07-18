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

#include <exec/ports.h>
#include <exec/io.h>
#include <devices/clipboard.h>

static struct IOClipReq
    ClipboardIO;
static int
    ClipboardOpen;


void OpenClip( void )
{
    ClipboardOpen = !OpenDevice( "clipboard.device", 0,
                        (struct IORequest *)&ClipboardIO, 0 );
}


void CloseClip( void )
{
    if( ClipboardOpen ) {
        CloseDevice( (struct IORequest *)&ClipboardIO );
        ClipboardOpen = 0;
    }
}


int StartRead( void )
{
    if( !ClipboardOpen )        return -1;
    ClipboardIO.io_Offset = 0;
    ClipboardIO.io_ClipID = 0;
    return 0;
}


int StartWrite( void )
{
    if( !ClipboardOpen )        return -1;
    ClipboardIO.io_Command = CMD_CLEAR;
    DoIO( (struct IORequest *)&ClipboardIO );
    ClipboardIO.io_Offset = 0;
    ClipboardIO.io_ClipID = 0;
    return 0;
}


void EndRead( void )
{
    if( !ClipboardOpen )        return;
    /* Force EOF to terminate read */
    ClipboardIO.io_Command = CMD_READ;
    ClipboardIO.io_Offset = 2147483646;
    ClipboardIO.io_Length = 1;
    ClipboardIO.io_Data = 0;
    DoIO( (struct IORequest *)&ClipboardIO );
}


void EndWrite( void )
{
    if( !ClipboardOpen )        return;
    ClipboardIO.io_Command = CMD_UPDATE;
    DoIO( (struct IORequest *)&ClipboardIO );
}


int ReadClip( char *Data, int Size, int N, void *Where )
{
    if( !ClipboardOpen )        return 0;

    ClipboardIO.io_Command = CMD_READ;
    ClipboardIO.io_Data = Data;
    ClipboardIO.io_Length = Size*N;
    DoIO( (struct IORequest *)&ClipboardIO );
    return N;
}


int WriteClip( char *Data, int Size, int N, void *Where )
{
    if( !ClipboardOpen )        return 0;

    ClipboardIO.io_Command = CMD_WRITE;
    ClipboardIO.io_Data = Data;
    ClipboardIO.io_Length = Size*N;
    DoIO( (struct IORequest *)&ClipboardIO );
    return N;
}

/*** EOF clipboard.c ***/
