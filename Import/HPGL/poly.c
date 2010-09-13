#include <stdlib.h>
#include "hpgl.h"

static void ScalePoint( float *X, float *Y )
{
    if( ScaleMode ) {
	*X -= UX1; *X /= (UX2 - UX1);
	*X *= (P2X - P1X); *X += P1X;
	*Y -= UY1; *Y /= (UY2 - UY1);
	*Y *= (P2Y - P1Y); *Y += P1Y;
    }
}

static int ExtendLine( void )
{
    if( NumLine >= MaxLine ) {
	if( MaxLine ) {
	    MaxLine *= 2;
	    Line = realloc( Line, MaxLine*2*sizeof(float) );
	}
	else {
	    MaxLine = 64;
	    Line = malloc( MaxLine*2*sizeof(float) );
	}
	if( !Line )	return 0;
    }
    return 1;
}

int AddMoveto( void )
{
    if( !ExtendLine() )	return 0;
    if( !NumLine )	return 0;
    ((long *)Line)[2*NumLine  ] = IND;
    ((long *)Line)[2*NumLine+1] = MOVETO;
    NumLine++;
    return 1;
}

int AddPoint( float X, float Y )
{
    if( !ExtendLine() )	return 0;
    ScalePoint( &X, &Y );
    Line[2*NumLine  ] = X;
    Line[2*NumLine+1] = Y;
    NumLine++;
    return 1;
}

/*** EOF poly.c ***/
