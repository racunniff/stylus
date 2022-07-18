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
#include "globals.h"

static unsigned char
    *Token,
    TokBuff[TOKLEN+1],          /* All tokens except strings are limited */
    *CurrTok;
static unsigned short
    TokLen;
static SegPtr
    TokStr;

static int
    GetGeneric( Stream str, int fromch, Var *Res ),
    GetHex( Stream str, Var *Res ),
    GetString( Stream str, int fromch, Var *Res ),
    SkipWhite( Stream str );


/* Per operator token requirements, if the source being scanned */
/* is a string, escape substitution is not done. */

int GetToken( Stream str, int fromch, Var *Res )
{
    int
        e, ch, ArrTop, Size, ArrPtr;
    int
        SizeStack[MAX_NEST],
        ArrPtrStack[MAX_NEST];
    Var
        *Ptr,
        Curr;
    SegPtr
        ArrStack[MAX_NEST];

    ArrTop = -1;
    ArrPtr = 0;
    Size = 0;
    do {
        ch = SkipWhite( str );
        switch( ch ) {
        case '/' :                      /* Simple string /foo */
            e = GetGeneric( str, 0, &Curr );
            if( e < 0 ) return e;
            break;
        case '<' :                      /* Hex string <2b7f> */
            ch = SGET( str );
            SUNGET( str, ch );
            if( ch == '<' ) {
                /* Oops - it's not really a hexstring */
                e = GetGeneric( str, ch, &Curr );
            }
            else {
                e = GetHex( str, &Curr );
            }
            if( e < 0 ) return e;
            break;
        case '(' :                      /* Char string (string foo) */
            e = GetString( str, fromch, &Curr );
            if( e < 0 ) return e;
            break;
        case '{' :                      /* Begin executable object */
            if( ArrTop == (MAX_NEST - 1) ) {
                return -E_LIMITCHECK;
            }
            ArrTop++;
            SizeStack[ArrTop] = Size;
            ArrPtrStack[ArrTop] = ArrPtr;
            e = CreateArray( INIT_SIZE, &ArrStack[ArrTop] );
            if( e < 0 ) return e;
            Ptr = VarPtr( ArrStack[ArrTop] );
            Size = INIT_SIZE;
            ArrPtr = 0;
            Curr = NullVar;
            break;
        case '}' :                      /* End executable object */
            if( ArrTop < 0 ) {
                return -E_SYNTAXERROR;
            }
            e = TokenVar( TY_ARRAY, (void *)&ArrStack[ArrTop], &Curr );
            if( e < 0 ) return e;
            Curr.NumElems = ArrPtr;
            Curr.AccType = ACC_UNLIMITED;
            ArrPtr = ArrPtrStack[ArrTop];
            Size = SizeStack[ArrTop];
            ArrTop--;
            if( ArrTop >= 0 ) {
                Ptr = VarPtr( ArrStack[ArrTop] );
            }
            break;
        case '[' :                      /* Begin array */
            Curr = MarkVar;
            break;
        case ']' :                      /* End array */
            Curr = EndMarkVar;
            break;
        case '\004' :                   /* ^D, EOF char */
        case EOF :
            return 0;
        default :
            e = GetGeneric( str, ch, &Curr );
            if( e < 0 ) return e;
            break;
        }
        if( (ArrTop >= 0) && (Curr.Type != TY_NULL) ) {
            if( ArrPtr == Size ) {
                Size = GrowSegment( ArrStack[ArrTop] );
                if( Size < 0 )  return Size;
                Ptr = VarPtr( ArrStack[ArrTop] );
                Size = SegSize( ArrStack[ArrTop] ) / sizeof(Var);
                if( Size < 0 )  return Size;
            }
            Ptr[ArrPtr++] = Curr;
        }
    } while( ArrTop >= 0 );

    *Res = Curr;

    return 1;
}


static int SkipWhite( Stream str )
{
    int
        OK, n, ch;
    static char
        BB[] = "%BoundingBox";

    do {
        ch = SGET( str );
        if( ch == '%' ) {
            OK = 1;     n = 0;
            do {
                ch = SGET( str );
                if( OK ) {
                    if( !BB[n] ) {
                        SUNGET( str, ch );
                        ch = GetBB( str );
                        OK = 0;
                    }
                    else if( ch != BB[n] ) {
                        OK = 0;
                    }
                    else {
                        n++;
                    }
                }
            } while( (ch != EOF) && (ch != '\n') && (ch != '\r') );
        }
    } while( (ch != EOF) && (!ch || isspace( ch )) );
    return ch;
}


static int GetHex( Stream str, Var *Res )
{
    int
        i, val, ch, n;

    n = CreateString( INIT_SIZE, &TokStr );
    if( n < 0 ) return n;

    CurrTok = Token = (unsigned char *)StrPtr( TokStr );

    n = INIT_SIZE;
    TokLen = 0;

    /* Read the characters */
    val = i = 0;
    do {
        ch = SGET( str );
        if( isxdigit( ch ) ) {
            if( isdigit( ch ) ) val = 16*val + ch - '0';
            else                val = 16*val + tolower(ch) - 'a' + 10;
            if( i % 2 ) {
                *CurrTok++ = val;
                TokLen++;
                if( n == (int)TokLen ) {
                    /* Grow the string */
                    n = GrowSegment( TokStr );
                    if( n < 0 ) return n;
                    n = SegSize( TokStr );
                    if( n < 0 ) return n;
                    Token = (unsigned char *)StrPtr( TokStr );
                    CurrTok = Token + TokLen;
                }
                val = 0;
            }
            i++;
        }
    } while( isxdigit(ch) || !ch || isspace(ch) );

    if( i % 2 ) {
        *CurrTok++ = 16*val;
        TokLen++;
    }

    if( ch != '>' ) {
        SUNGET( str, ch );
        return -E_SYNTAXERROR;
    }

    n = TokenVar( TY_STRING, (void *)&TokStr, Res );
    if( n < 0 ) return n;
    Res->NumElems = TokLen;

    return 0;
}


static int GetString( Stream str, int fromch, Var *Res )
{
    int
        n, ignore, val, ch, parlev;

    /* Copy the characters */
    parlev = 1;
    n = CreateString( INIT_SIZE, &TokStr );
    if( n < 0 ) return n;

    CurrTok = Token = (unsigned char *)StrPtr( TokStr );
    n = INIT_SIZE;
    TokLen = 0;
    do {
        ch = SGET( str );
        ignore = 0;
        switch( ch ) {
        case '(' :      parlev++;       break;
        case ')' :      parlev--;       break;
        case '\\' :
            if( fromch )        break;
            ch = SGET( str );
            switch( ch ) {
            case '\r' : case '\n' :     ignore = 1;     break;
            case 'n' :  ch = '\n';      break;
            case 'r' :  ch = '\r';      break;
            case 't' :  ch = '\t';      break;
            case 'b' :  ch = '\b';      break;
            case 'f' :  ch = '\f';      break;
            default :
                if( isdigit( ch ) ) {
                    if( ch > '7' ) {
                        return -E_SYNTAXERROR;
                    }
                    val = ch - '0';

                    ch = SGET( str );
                    if( isdigit( ch ) ) {
                        if( ch > '7' ) {
                            return -E_SYNTAXERROR;
                        }
                        val = 8*val + ch - '0';

                        ch = SGET( str );
                        if( isdigit( ch ) ) {
                            if( ch > '7' ) {
                                return -E_SYNTAXERROR;
                            }
                            val = 8*val + ch - '0';
                        }
                        else {
                            SUNGET( str, ch );
                        }
                    }
                    else {
                        SUNGET( str, ch );
                    }
                    ch = val;
                }
                break;
            }
            break;
        }

        if( (ch != EOF) && !ignore && (parlev > 0) ) {
            *CurrTok++ = ch;
            TokLen++;
            if( n == (int)TokLen ) {
                n = GrowSegment( TokStr );
                if( n < 0 )     return n;
                n = SegSize( TokStr );
                if( n < 0 )     return n;
                Token = (unsigned char *)StrPtr( TokStr );
                CurrTok = Token + TokLen;
            }
        }
    } while( (ch != EOF) && (parlev > 0) );

    n = TokenVar( TY_STRING, (void *)&TokStr, Res );
    if( n < 0 ) return n;
    Res->NumElems = TokLen;
    return 0;
}


static int GetGeneric( Stream str, int inpch, Var *Res )
{
    int
        DoLookup, e, ch, Type, Done;

    DoLookup = 0;
    if( inpch ) {
        ch = inpch;
    }
    else {
        ch = SGET( str );
        Done = 0;
        while( !Done ) {
            switch( ch ) {
            case '/' :
                if( DoLookup ) {
                    return -E_SYNTAXERROR;
                }
                DoLookup = 1;
                ch = SGET( str );
                break;
            case '%' :
            case '<' :  case '>' :
            case '{' :  case '}' :
            case '[' :  case ']' :
            case '(' :  case ')' :
            case '\004' :       case EOF :
                return -E_SYNTAXERROR;

            default :
                if( !ch || isspace( ch ) ) {
                    return -E_SYNTAXERROR;
                }
                Done = 1;
            }
        }
    }

    CurrTok = Token = TokBuff;
    Done = 0;
    do {
        switch( ch ) {
        case '/' :      case '%' :
        case '<' :      case '>' :
        case '{' :      case '}' :
        case '[' :      case ']' :
        case '(' :      case ')' :
        case '\004' :   case EOF :
            SUNGET( str, ch );
            Done = 1;
            break;
        default :
            if( !ch || isspace( ch ) ) {
                Done = 1;
            }
            else {
                if( (CurrTok - Token) >= TOKLEN ) {
                    return -E_LIMITCHECK;
                }
                else {
                    *CurrTok++ = ch;
                }
            }
            break;
        }
        if( !Done ) {
            ch = SGET( str );
        }
    } while( !Done );

    *CurrTok = 0;

    if( !inpch ) {
        /* TokenVar always returns a literal */
        e = TokenVar( TY_NAME, (void *)Token, Res );
        if( e < 0 )     return e;

        if( DoLookup ) {
            return SearchDicts( *Res, Res );
        }
        else {
            return 0;
        }
    }

    Type = TypeOf( Token, strlen(Token) );

    e = TokenVar( Type, (void *)Token, Res );
    if( e < 0 ) return e;

    if( Type == TY_NAME ) {
        Res->AccType &= ~ACC_LITERAL;
    }
    return 0;
}


int TypeOf( char *str, int len )
{
    int
        ch, State, Type;

    /* Identify the token using a finite state machine.
     * The states are as follows:
     *          State 1 - initial state, haven't seen anything
     *          State 2 - Seen {+,-}[0-9]*
     *          State 3 - Seen {+,-,}[0-9]*.[0-9]*
     *          State 4 - Seen {+,-,}[0-9]*.[0-9]*e
     *          State 41- Seen {+,-,}[0-9]*.[0-9]*e{+,-}
     *          State 5 - Seen {+,-,}[0-9]*.[0-9]*e{+,-,}[0-9]*
     *          State 6 - Seen [0-9]*
     *          State 7 - Seen [0-9]*#
     *          State 8 - Seen [0-9]*#[0-9a-z]*
     *          State -1 - STOP state
     * States 2 and 6 accept and return T_INT
     * States 3 and 4 accept and return T_FLOAT
     * State 8 accepts and returns T_HEX
     * Unrecognized inputs are assumed to be identifiers.
     */

    State = 1;
    Type = TY_NAME;

    while( State >= 0 ) {
        if( len <= 0 ) {
            ch = 0;
        }
        else {
            ch = *str++;
            len--;
        }

        switch( State ) {
        case 1 :
            if( (ch == '+') || (ch == '-') )    State = 2;
            else if( ch == '.' )                State = 3;
            else if( isdigit( ch ) )            State = 6;
            else                                State = -1;
            break;
        case 2 :
            if( isdigit( ch ) )                 State = 2;
            else if( ch == '.' )                State = 3;
            else if((ch == 'e') || (ch == 'E')) State = 4;
            else if( !ch )                      { Type = TY_INT; State = -1; }
            else                                State = -1;
            break;
        case 3 :
            if( isdigit( ch ) )                 State = 3;
            else if((ch == 'e') || (ch == 'E')) State = 4;
            else if( !ch )                      { Type = TY_REAL; State = -1; }
            else                                State = -1;
            break;
        case 4 :
            if( isdigit( ch ) )                 State = 5;
            else if((ch == '+') || (ch == '-')) State = 41;
            else                                State = -1;
            break;
        case 41 :
            if( isdigit( ch ) )                 State = 5;
            else                                State = -1;
            break;
        case 5 :
            if( isdigit( ch ) )                 State = 5;
            else if( !ch )                      { Type = TY_REAL; State = -1; }
            else                                State = -1;
            break;
        case 6 :
            if( isdigit( ch ) )                 State = 6;
            else if( ch == '.' )                State = 3;
            else if((ch == 'e') || (ch == 'E')) State = 4;
            else if( ch == '#' )                State = 7;
            else if( !ch )                      { Type = TY_INT; State = -1; }
            else                                State = -1;
            break;
        case 7 :
            if( isalnum(ch) )                   State = 8;
            else                                State = -1;
            break;
        case 8 :
            if( isalnum(ch) )                   State = 8;
            else if( !ch )                      { Type = TY_HEX; State = -1; }
            else                                State = -1;
            break;
        }
    }

    return Type;
}


/*** EOF lexer.c ***/
