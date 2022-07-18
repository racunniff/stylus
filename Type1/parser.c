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
#include "type1.h"

/* States */
#define S_GLOBAL        0
#define S_ENCODING      1
#define S_SUBRS         2
#define S_CHARS         3

static char **GetArray( int, int );

static char *ReadString( int n )
{
    int
        c;
    char
        *res, *s;

    s = res = nalloc( n );
    while( n > 0 ) {
        c = GetChar();
        n--;
        *s++ = c;
    }
    return res;
}


char *CopyString( char *s, int n )
{
    char
        *t, *res;

    t = res = nalloc( n+1 );
    for( ; n; n-- ) {
        *t++ = *s++;
    }
    *t = 0;
    return res;
}

static char **GetVal( int *What, int Really )
{
    int
        Tok;
    char
        **Res;

    *What = Tok = Lexer( 1 );
    switch( Tok ) {
    case TY_LBRACE :
        return GetArray( TY_RBRACE, Really );
    case TY_LBRACK :
        return GetArray( TY_RBRACK, Really );
    case TY_RBRACE :
    case TY_RBRACK :
    case EOF :
        return 0;
    case TY_STRING :
        if( !Really ) {
            nfree( Token );
            return 0;
        }
        Res = nalloc( 2*sizeof(char *) );
        Res[0] = Token;
        Res[1] = 0;
        return Res;
    default :
        if( !Really )   return 0;
        Res = nalloc( 2*sizeof(char *) );
        Res[0] = CopyString( Token, TokLen );
        Res[1] = 0;
        return Res;
    }
}


static char **GetArray( int EndTok, int Really )
{
    int
        Tok, i,n, m;
    char
        **t,
        **Res;

    if( Really ) {
        n = 0;
        m = 16;
        Res = nalloc( (m+1) * sizeof(char *) );
    }
    else {
        Res = 0;
    }

    do {
        t = GetVal( &Tok, Really );
        if( Really && t ) {
            /* Concatentate nested arrays... */
            for( i = 0; t[i]; i++ ) {
                if( n >= m ) {
                    m *= 2;
                    Res = nrealloc( Res, (m+1)*sizeof(char *) );
                }
                Res[n++] = t[i];
            }
            nfree( t );
        }
    } while( Tok != EndTok && Tok != EOF );

    if( Really )        Res[n] = 0;

    return Res;
}


int Parser( void )
{
    char
        *Str, **t;
    int
        i, n,
        Code,
        StrLen, SubrNum,
        State,
        FontMatFound = 0,
        Done,
        Tok;

    /* Global state */
    State = S_GLOBAL;
    Done = 0;
    while( !Done ) {
        Tok = Lexer( 0 );
        switch( Tok ) {
        case TY_LITERAL :
            if( TokClass == CL_OP ) {
                switch( TokVal ) {
                case N_Encoding :
                    /* Defining the encoding */
                    Tok = Lexer( 0 );
                    if( (Tok == TY_NAME) && (TokVal == N_StandardEncoding) ) {
                        /* Using the standard encoding */
                        /* Already established... */
                        StdEncoding = 1;
                        break;
                    }
                    if( Tok == TY_INT ) {
                        State = S_ENCODING;
                        StdEncoding = 0;
                    }
                    break;
                case N_Subrs :
                    State = S_SUBRS;
                    break;
                case N_CharStrings :
                    State = S_CHARS;
                    break;
                }
                break;
            }
            else if(    ((TokClass == CL_CODE) || (TokClass == CL_UNKNOWN)) &&
                         (State == S_CHARS) )
            {
                Code = TokVal;
                Tok = Lexer( 1 );
                if( Tok == TY_STRING ) {
                    /* Hexstring... */
                    Str = Token;
                    StrLen = TokLen;
                    Tok = Lexer( 0 );
                    if( (TokVal != N_def) && (TokVal != N_ND) ) {
                        nfree( Str );
                        PV_Error( "Bad charstring" );
                        break;
                    }
                }
                else if( Tok == TY_INT ) {
                    /* Inline... */
                    StrLen = atoi( Token );
                    Tok = Lexer( 0 );
                    if( TokVal != N_RD ) {
                        PV_Error( "Missing RD" );
                        break;
                    }
                    Str = ReadString( StrLen );
                    Tok = Lexer( 0 );
                    if( (TokVal != N_def) && (TokVal != N_ND)  ) {
                        PV_Error( "Bad charstring" );
                        break;
                    }
                }
                else {
                    PV_Error( "Bad charstring" );
                    break;
                }
                if( Code != N_notdef ) {
                    for( n = 0; n < 256; n++ ) {
                        if( Encoding[n] == Code ) {
                            if( CharStrings[n] ) {
                                nfree( CharStrings[n] );
                            }
                            CharStrings[n] = (unsigned char *)
                                        CopyString( Str, StrLen );
                            CharLengths[n] = StrLen;
                        }
                        if( PSEncoding[n] == Code ) {
                            if( PSCharStrings[n] ) {
                                nfree( PSCharStrings[n] );
                            }
                            PSCharStrings[n] = (unsigned char *)
                                        CopyString( Str, StrLen );
                            PSCharLengths[n] = StrLen;
                        }
                    }
                }
                nfree( Str );
                break;
            }
            if( State != S_GLOBAL )     break;
            if( TokClass != CL_ENT )    break;
            n = TokVal;
            t = GetVal( &Tok, 1 );
            Tok = Lexer( 0 );
            if( TokVal == N_access ) {
                Tok = Lexer( 0 );
                if( Tok != TY_NAME )    break;
                if( TokClass != CL_OP ) break;
            }
            if( TokVal != N_def ) {
                PV_Error( "Bad dict entry" );
                break;
            }
            if( t ) {
                switch( n ) {
                case N_FontMatrix :
                    if( FontMatFound )  break;
                    FontMatFound = 1;
                    for( n = 0; n < 6; n++ ) {
                        FontMatrix[n] = atof( t[n] );
                    }
                    break;
                case N_FontBBox :
                    for( n = 0; n < 4; n++ ) {
                        FontBBox[n] = atof( t[n] );
                    }
                    break;
                case N_lenIV :
                    lenIV = atoi(t[0]);
                    break;
                case N_PaintType :
                    PaintType = atoi(t[0]);
                    break;
                case N_FontType :
                    FontType = atoi(t[0]);
                    break;
                case N_FontName :
                    PSFontName = CopyString( t[0], strlen(t[0]) + 1 );
                    break;
                case N_Notice :
                    PSCopyright = CopyString( t[0], strlen(t[0]) + 1 );
                    break;
                }
                for( n = 0; t[n]; n++ ) {
                    nfree( t[n] );
                }
                nfree( t );
            }
            break;
        case TY_NAME :
            if( TokClass != CL_OP )     break;
            switch( TokVal ) {
            case N_eexec :
                InitCrypt();
                break;
            case N_definefont :
                return 0;
            case N_dup :
                switch( State ) {
                case S_ENCODING :
                    Tok = Lexer( 0 );
                    if( Tok != TY_INT ) break;
                    n = atoi( Token );
                    Tok = Lexer( 0 );
                    if( (Tok != TY_LITERAL) || (TokClass != CL_CODE) )  break;
                    if( (n >= 0) && (n <= 255) ) {
                        Encoding[n] = TokVal;
                    }
                    Tok = Lexer( 0 );
                    if( TokVal == N_access ) {
                        Tok = Lexer( 0 );
                    }
                    if( (TokVal != N_put) && (TokVal != N_NP) )
                    {
                        PV_Error( "Missing put" );
                        break;
                    }
                    break;
                case S_SUBRS :
                    Tok = Lexer( 0 );
                    if( Tok != TY_INT ) {
                        /* Not a subr def... */
                        UnLex( Tok );
                        break;
                    }
                    SubrNum = atoi( Token );
                    Tok = Lexer( 1 );
                    if( Tok == TY_STRING ) {
                        Str = Token;
                        StrLen = TokLen;
                        Tok = Lexer( 0 );
                        if( TokVal == N_access ) {
                            Tok = Lexer( 0 );
                        }
                        if( (TokVal != N_put) && (TokVal != N_NP) ) {
                            PV_Error( "Missing put" );
                            nfree( Str );
                            break;
                        }
                    }
                    else if( Tok == TY_INT ) {
                        StrLen = atoi( Token );
                        Tok = Lexer( 0 );
                        if( TokVal != N_RD ) {
                            PV_Error( "Missing RD" );
                            break;
                        }
                        Str = ReadString( StrLen );
                        Tok = Lexer( 0 );
                        if( TokVal == N_access ) {
                            Tok = Lexer( 0 );
                        }
                        if( (TokVal != N_put) && (TokVal != N_NP) ) {
                            PV_Error( "Missing NP" );
                            nfree( Str );
                            break;
                        }
                    }
                    else {
                        PV_Error( "Bad subr entry" );
                        break;
                    }
                    n = SubrNum + 1;
                    if( n >= NumSubrs ) {
                        if( NumSubrs ) {
                            Subrs = nrealloc( Subrs, n*sizeof(char *) );
                            SubrLengths = nrealloc(SubrLengths,n*sizeof(int));
                        }
                        else {
                            Subrs = nalloc( n*sizeof(char *) );
                            SubrLengths = nalloc( n*sizeof(int) );
                        }
                        for( i = NumSubrs; i < n; i++ ) {
                            Subrs[i] = 0;
                            SubrLengths[i] = 0;
                        }
                        NumSubrs = n;
                    }
                    Subrs[SubrNum] = (unsigned char *)Str;
                    SubrLengths[SubrNum] = StrLen;
                    break;
                }
                break;
            case N_def :
                State = S_GLOBAL;
                break;
            }
            break;
        case TY_LBRACE :
            /* Ignore everthying inside braces, etc. */
            (void)GetArray( TY_RBRACE, 0 );
            break;
        case TY_LBRACK :
            /* Ignore everthying inside braces, etc. */
            (void)GetArray( TY_RBRACK, 0 );
            break;
        case EOF :
            Done = 1;
            break;
        }
    }
}

/*** EOF parser.c ***/
