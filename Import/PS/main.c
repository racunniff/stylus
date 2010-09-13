#include "globals.h"

extern int
    OpPStack( int Op );
int
    LastOp;

Stream
    InStream;

main( int argc, char **argv )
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
    if( e < 0 )	{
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
