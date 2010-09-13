#include "globals.h"

void CopyString( unsigned char *s1, unsigned char *s2, int n )
{
    for( ; n; n-- ) {
	*s1++ = *s2++;
    }
}


int CmpString( unsigned char *s1, int n1, unsigned char *s2, int n2 )
{
    for( ; n1 && n2 && (*s1 == *s2); s1++, s2++, n1--, n2-- ) {
	/* NOTHING */
    }
    if( n1 || n2 ) {
	if( *s1 > *s2 ) {
	    return 1;
	}
	else if( *s1 < *s2 ) {
	    return -1;
	}
	else {
	    return 0;
	}
    }
    else {
	return 0;
    }
}
