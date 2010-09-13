#include <stdlib.h>
#include "globals.h"
#include "tiff.h"

int TIFF_SepFax( int Samp, struct TIFFdir *Tiff, Image *Img )
{
    Error( "Fax 1D not yet supported", "OK" );
    return 0;
}

int TIFF_ContFax( struct TIFFdir *Tiff, Image *Img )
{
    Error( "Fax 1D not yet supported", "OK" );
    return 0;
}

/*** EOF tiff_fax1d.c ***/
