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
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#ifndef PI
#       define  PI  3.141592653589
#endif

#include "errors.h"
#include "opcodes.h"
#include "streams.h"
#include "vars.h"
#include "graphics.h"

/*** From main.c ***/
extern Stream
    InStream;

/*** From init.c ***/
#define MAXFONTS        32
#define MAXGSAVES       31
#define MAXSYSTEMDICT   300
#define MAXUSERDICT     200

extern SegPtr
    ErrorDict,          /* Error dictionary */
    StatusDict,
    DollarError,        /* $error */
    OStack,             /* Copy of the operand stack */
    EStack,             /* Copy of the execution stack */
    DStack,             /* Copy of the dictionary stack */
    FontDict,           /* Dictionary of font names */
    DefaultFont,        /* Used when findfont can't find anything */
    SystemDict,
    UserDict,
    StandardEncoding;   /* The standard encoding */
extern Var
    ErrorDictVar,
    DollarErrorVar,
    OStackVar,
    EStackVar,
    DStackVar,
    SystemDictVar,
    UserDictVar;
extern int
    LineNum,            /* Current line number */
    Debugging,          /* Are we debugging? */
    NoStop,             /* Ignore stop commands? */
    NumGSave;
extern GState
    CurrState,
    GSaveStack[];
extern float
    AllPaths[];
extern char
    *PSEncoding[],
    AllIndicators[];
int
    Initialize( void ),
    GetBB( Stream str );

/*** From fonts.c ***/
int
    MakeFont( char *Name );

/*** From dict.c ***/
#define DICTSTACKSIZE   20
extern SegPtr
    DictStack[];
extern int
    DictStackSize;
int
    CreateDict( int Size, SegPtr *Res ),
    FindElem( SegPtr Dict, Var Key, Var **Res ),
    SearchDicts( Var Key, Var *Res ),
    SetItem( SegPtr Dict, Var Key, Var Val ),
    PushDict( SegPtr Dict ),
    PopDict( void ),
    DictAccess( SegPtr Dict ),
    CurrDictSize( SegPtr Dict ),
    MaxDictSize( SegPtr Dict );

/*** From import.c ***/
void
    InitImport( int argc, char **argv ),
    CheckCancel( void ),
    Swab( unsigned char * ),
    TermImport( void ),
    PV_Page( void ),
    PV_String( char *, int, char *, float * ),
    PV_Error( char * ),
    PV_Stroke( void ),
    PV_Clip( void ),
    PV_EndClip( void ),
    PV_Fill( void ),
    PV_NotType1( void ),
    PV_BeginChar( int ),
    PV_CharSize( double, double );
int
    PV_BeginFont( char *, int, float *, float * ),
    PV_Copyright( char *, int ),
    PV_CharMoveTo( double, double ),
    PV_CharLineTo( double, double ),
    PV_CharCurveTo( double, double, double, double, double, double ),
    PV_EndChar( void ),
    PV_EndFont( int );


/*** From util.c ***/
void
    CopyString( unsigned char *s1, unsigned char *s2, int n );
int
    CmpString( unsigned char *s1, int n1, unsigned char *s2, int n2 );


/*** From exec.c ***/
int
    Push( Var Tok ),
    ExecThing( Var Tok, int FromToken ),
    ExecNext( void ),
    ExecTok( Var v ),
    ExecRepeat( Var count, Var proc ),
    ExecProc( Var v ),
    ExecStop( void ),
    ExecStopped( Var v ),
    ExecLoop( Var v ),
    ExecExit( void ),
    ExecFor( Var init, Var incr, Var limit, Var proc ),
    ExecForAll( Var Val, Var Proc ),
    ExecLoop( Var proc );

/*** From vars.c ***/
#define OPSTACKSIZE     500

#define RESULT(Res)     {OpStack[OpStackSize++]=(Res);return 0;}

extern int
    OpStackSize;
extern Var
    NullVar,
    MarkVar,
    EndMarkVar,
    OpStack[];

/* Returns error conditions */
int
    CreateArray( int NumElems, SegPtr *Res ),
    ArraySection( SegPtr Arr, int Start, SegPtr *Res ),
    GrowSegment( SegPtr Arr ),
    DestroySeg( SegPtr Arr ),
    AddRef( SegPtr Arr ),
    SegSize( SegPtr S ),
    CreateString( int NumElems, SegPtr *Res ),
    StringSection( SegPtr Str, int Start, SegPtr *Res ),
    Damage( SegPtr Arr ),
    DoSave( Var *Res ),
    DoRestore( Var Which ),
    PrintName( Var Val, char **Res ),
    TokenVar( int TokType, void *TokVal, Var *Res );
char
    *StrPtr( SegPtr Str );
Var
    *VarPtr( SegPtr Arr ),
    IntVar( int Val ),
    BoolVar( int Val ),
    FloatVar( double Val );

/*** From lexer.c ***/
#define TOKLEN          128             /* Maximum length of a token */
#define INIT_SIZE       16              /* Initial array/string size */
#define MAX_NEST        32              /* Maximum nesting of {} pairs */

/* Returns -N for error #N, 0 for EOF, 1 for success */
int
    GetToken( Stream str, int fromch, Var *Res ),
    TypeOf( char *str, int len );

/*** From opmisc.c ***/
void
    PrintEQ( Var ),
    PrintEQEQ( Var );

/*** From dict.c ***/
int
    CreateDict( int Size, SegPtr *Res ),
    FindElem( SegPtr Dict, Var Key, Var **Res ),
    SetItem( SegPtr Dict, Var Key, Var Val );

/*** From names.c ***/
int
    AddName( char *Name, char **Res ),  /* Also looks up a name */
    StaticName( char *Name, char **Res ); /* Also looks up a name */

/*** From graphics.c ***/
int
    DoArc( double cx, double cy, double rad, double a1, double a2, int rev ),
    DoGSave( void ),
    DoGRestore( void ),
    DoGRestoreAll( int Which );
void
    CMYKtoRGB( double c, double m, double y, double k,
                                float *r, float *g, float *b ),
    RGBtoCMYK( double r, double g, double b,
                                float *c, float *m, float *y, float *k ),
    RGBtoHSL( double r, double g, double b, float *h, float *s, float *l ),
    HSLtoRGB( double h, double s, double l, float *r, float *g, float *b ),
    DoInitGraphics( void );

/*** From matrix.c ***/
void
    Transform( float *X, float *Y, float Matrix[] ),
    MatMult( float R[], float M1[], float M2[] );
int
    Inverse( float Dest[], float Source[] );

#define STRLEN(s)       strlen((char *)(s))
#define STRCPY(a,b)     (void)strcpy((char *)(a),(char *)(b))
#define MALLOC(n)       malloc((unsigned)(n))
#define FREE(p)         free((void *)(p))
#define REALLOC(p,n)    realloc((void *)(p),(unsigned)(n))
#define SPRINTF         (void)sprintf
#define PUTCHAR         (void)putchar

/*** EOF globals.h ***/
