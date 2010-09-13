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
