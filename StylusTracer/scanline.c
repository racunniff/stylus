#include "globals.h"

void WriteScanLine(	unsigned char *Line, int Width,
			int XPos, int YPos	)
{
    switch( TempBM.Depth ) {
    case 8 :	IBits7( Line, TempBM.Planes[7], Width );
    case 7 :	IBits6( Line, TempBM.Planes[6], Width );
    case 6 :	IBits5( Line, TempBM.Planes[5], Width );
    case 5 :	IBits4( Line, TempBM.Planes[4], Width );
    case 4 :	IBits3( Line, TempBM.Planes[3], Width );
    case 3 :	IBits2( Line, TempBM.Planes[2], Width );
    case 2 :	IBits1( Line, TempBM.Planes[1], Width );
    case 1 :	IBits0( Line, TempBM.Planes[0], Width );
    }

    ClipBlit( &TempRP, 0, 0, Win->RPort, XPos, YPos, Width, 1, 0xC0 );
}


/*** EOF scanline.c ***/
