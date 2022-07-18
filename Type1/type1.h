/*
 * Copyright (c) 2022 Ross Cunniff
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#include <ctype.h>

#include "globals.h"
#include "names.h"
#include "charstr.h"

/* Types */
#define TY_NAME         0
#define TY_LITERAL      1
#define TY_STRING       2
#define TY_INT          3
#define TY_REAL         4
#define TY_ARRAY        5
#define TY_LBRACE       6
#define TY_RBRACE       7
#define TY_LBRACK       8
#define TY_RBRACK       9

/* Name classes */
#define CL_UNKNOWN      0       /* Don't know what it is */
#define CL_CODE         1       /* Character code */
#define CL_OP           2       /* Interesting operator */
#define CL_ENT          3       /* Dictionary entry */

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
    InitEncode[],               /* Initial encoding vector */
    Encoding[],                 /* ANSI/ISO encoding vector */
    PSEncoding[];               /* PostScript encoding vector */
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
    StdEncoding,        /* Are we using standard encoding? */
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
