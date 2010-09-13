#include "request.h"

char
    WhatString[] = "$VER: RexxRequest 1.5 (10.9.96)",
    Copyright[] = "Copyright \251 1995-1996 by Stylus, Inc.";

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

    if( !InitRexx() )		nexit( 1 );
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
