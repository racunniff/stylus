#include <ctype.h>

#include "globals.h"
#include "type1/names.h"
#include "type1/charstr.h"

/* Types */
#define	TY_NAME		0
#define	TY_LITERAL	1
#define	TY_STRING	2
#define	TY_INT		3
#define	TY_REAL		4
#define	TY_ARRAY	5
#define	TY_LBRACE	6
#define	TY_RBRACE	7
#define	TY_LBRACK	8
#define	TY_RBRACK	9

/* Name classes */
#define	CL_UNKNOWN	0	/* Don't know what it is */
#define	CL_CODE		1	/* Character code */
#define	CL_OP		2	/* Interesting operator */
#define	CL_ENT		3	/* Dictionary entry */

/* Lexical variables */
extern char
    *Token;
extern int
    TokVal,
    TokLen,
    TokClass;

/* Type 1 variables */
extern int
    Type1Debug,
    lenIV,
    PaintType,
    FontType;
extern short
    InitEncode[],		/* Initial encoding vector */
    Encoding[],			/* ANSI/ISO encoding vector */
    PSEncoding[];		/* PostScript encoding vector */
extern float
    FontMatrix[],
    FontBBox[];
extern char
    *PSCopyright,
    *PSFontName;
extern unsigned char
    *CharStrings[],
    *PSCharStrings[],
    **Subrs;
extern int
    StdEncoding,	/* Are we using standard encoding? */
    NumSubrs,
    *SubrLengths,
    CharLengths[],
    PSCharLengths[];

/* charstr.c */
int DecodeCharStr( Font *WhichFont, unsigned char *, int );

/* type1io.c */
void InitIO( FILE * );
int InitCrypt( void );
void TermCrypt( void );
int GetChar( void );
void UngetChar( int );
int Decrypt( int, unsigned short * );

/* lexer.c */
void UnLex( int );
int Lexer( int );
void InitLex( void );
void TermLex( void );

/* xlate.c */
void PV_Error( char * );
void PV_EndFont( Font *, int );
void PV_BeginFont( Font *, char * );
void PV_BeginChar( Font *, int );
void PV_CharSize( Font *, double, double );
void PV_CharMoveTo( double, double );
void PV_CharLineTo( double, double );
void PV_CharCurveTo( double, double, double, double, double, double );
void PV_EndChar( Font * );

/* parser.c */
char *CopyString( char *, int );
int Parser( void );

/*** EOF type1.h */
