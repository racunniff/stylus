typedef struct _strm *Stream;
struct _strm {
    int
	(*cget)( Stream ),
	(*uget)( Stream, int ),
	(*seek)( Stream, long ),
	(*cput)( Stream, int ),
	(*sput)( Stream, char *, int ),
	(*close)( Stream );
    long
	(*tell)( Stream );
    void
	*Buff,
	*BuffStart;
    long
	BuffPos,
	BuffLen;
    unsigned short
	EncryptKey;			/* For EEXEC */
    char
	Ungotten,			/* Did an unget? */
	Unget;				/* If so, what it is */
    unsigned char
	EncryptHex,			/* 0 = binary, 1 = hex */
	OpenFlag,			/* Still open? */
	PFBState,			/* State of PFB */
	NextPFB;			/* Next PFB character */
};

#define	SGET(s)		(*(s)->cget)( (s) )
#define	SUNGET(s,c)	(*(s)->uget)( (s), (c) )
#define	SSEEK(s,w)	(*(s)->seek)( (s), (w) )
#define	STELL(s)	(*(s)->tell)( (s) )
#define SPUTC(s,c)	(*(s)->cput)( (s), (c) )
#define SPUTS(s,c,i)	(*(s)->sput)( (s), (c), (i) )
#define SCLOSE(s)	(*(s)->close)( (s) )

int
    StrFILE( FILE *, long, Stream * ),
    StrPFB( FILE *, Stream * ),
    StrCrypt( Stream, Stream * ),
    StrChar( char *, long, Stream * );
void
    CloseStr( Stream );

/*** EOF streams.h ***/
