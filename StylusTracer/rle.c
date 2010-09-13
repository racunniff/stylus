/* UCHAR	CHAR		MEANING */
/* 0:127	0:127		1 to 128 uncompressed bytes */
/* 128		-128		should never be generated */
/* 129:255	-127:-1		A run of 128 to 2 bytes */

#ifdef DECODING
int RLDecode( unsigned char *src, unsigned char *dst, int length )
{
    unsigned char
	*srcend,
	*dest;
    int
	n;

    srcend = src + length;
    dest = dst;
    while( src < srcend ) {
	if( *src < 128 ) {
	    n = 1 + *src++;
	    memcpy( dst, src, n );
	    src += n;
	    dst += n;
	}
	else {
	    n = 257 - *src++;
	    memset( dst, *src++, n );
	    dst += n;
	}
    }
    return dst - dest;
}
#endif

/* RLEncode modified from packer.c */
#define DUMP	0
#define RUN	1

#define MinRun 3	
#define MaxRun 128
#define MaxDat 128

static long putSize;
static char buf[256];	/* [TBD] should be 128?  on stack?*/

#define GetByte()	(*source++)
#define PutByte(c)	{ *dest++ = (c); ++putSize; }

static char *PutDump( char *dest, int nn )
{
    int i;

    PutByte(nn-1);
    for(i = 0;  i < nn;  i++)   PutByte(buf[i]);
    return(dest);
}

static char *PutRun( char *dest, int nn, int cc )
{
    PutByte(-(nn-1));
    PutByte(cc);
    return(dest);
}


#define OutDump(nn)   dest = PutDump(dest, nn)
#define OutRun(nn,cc) dest = PutRun(dest, nn, cc)

long RLEncode( unsigned char *src, unsigned char *dst, int rowSize )
{
    char *source, *dest;
    char c,lastc = '\0';
    int mode = DUMP;
    short nbuf = 0;		/* number of chars in buffer */
    short rstart = 0;		/* buffer index current run starts */

    source = (char *)src;
    dest = (char *)dst;
    putSize = 0;
    buf[0] = lastc = c = GetByte();  /* so have valid lastc */
    nbuf = 1;   rowSize--;	/* since one byte eaten.*/

    for( ;rowSize; rowSize-- ) {
	buf[nbuf++] = c = GetByte();
	switch (mode) {
	case DUMP : 
	    /* If the buffer is full, write the length byte, then the data */
	    if( nbuf>MaxDat ) {
		OutDump(nbuf-1);  
		buf[0] = c; 
		nbuf = 1;   rstart = 0; 
		break;
	    }

	    if( c == lastc ) {
		if (nbuf-rstart >= MinRun) {
		    if (rstart > 0) OutDump(rstart);
		    mode = RUN;
		}
		else if( rstart == 0 ) {
		    /* no dump in progress, so can't lose by making these */
		    /*  2 a run.*/
		    mode = RUN;
		}
	    }
	    else {
		rstart = nbuf-1;		/* first of run */ 
	    }
	    break;

	case RUN :
	    if( (c != lastc) || (nbuf-rstart > MaxRun) ) {
		/* output run */
		OutRun(nbuf-1-rstart,lastc);
		buf[0] = c;
		nbuf = 1; rstart = 0;
		mode = DUMP;
	    }
	    break;
	}
	lastc = c;
    }

    switch (mode) {
    case DUMP :	OutDump(nbuf);			break;
    case RUN :	OutRun(nbuf-rstart,lastc);	break;
    }

    return putSize;
}

/*** EOF rle.c ***/

