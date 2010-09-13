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
    if( !ClipboardOpen )	return -1;
    ClipboardIO.io_Offset = 0;
    ClipboardIO.io_ClipID = 0;
    return 0;
}


int StartWrite( void )
{
    if( !ClipboardOpen )	return -1;
    ClipboardIO.io_Command = CMD_CLEAR;
    DoIO( (struct IORequest *)&ClipboardIO );
    ClipboardIO.io_Offset = 0;
    ClipboardIO.io_ClipID = 0;
    return 0;
}


void EndRead( void )
{
    if( !ClipboardOpen )	return;
    /* Force EOF to terminate read */
    ClipboardIO.io_Command = CMD_READ;
    ClipboardIO.io_Offset = 2147483646;
    ClipboardIO.io_Length = 1;
    ClipboardIO.io_Data = 0;
    DoIO( (struct IORequest *)&ClipboardIO );
}


void EndWrite( void )
{
    if( !ClipboardOpen )	return;
    ClipboardIO.io_Command = CMD_UPDATE;
    DoIO( (struct IORequest *)&ClipboardIO );
}


int ReadClip( char *Data, int Size, int N, void *Where )
{
    if( !ClipboardOpen )	return 0;

    ClipboardIO.io_Command = CMD_READ;
    ClipboardIO.io_Data = Data;
    ClipboardIO.io_Length = Size*N;
    DoIO( (struct IORequest *)&ClipboardIO );
    return N;
}


int WriteClip( char *Data, int Size, int N, void *Where )
{
    if( !ClipboardOpen )	return 0;

    ClipboardIO.io_Command = CMD_WRITE;
    ClipboardIO.io_Data = Data;
    ClipboardIO.io_Length = Size*N;
    DoIO( (struct IORequest *)&ClipboardIO );
    return N;
}

/*** EOF clipboard.c ***/
