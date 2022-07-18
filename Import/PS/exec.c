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

#define EXECSTACKSIZE   250
#define MAXRECURSE      10

#define EXEC_PROC       0       /* proc */
#define EXEC_FOR        1       /* curr incr limit proc */
#define EXEC_REPEAT     2       /* curr proc  */
#define EXEC_LOOP       3       /* proc */
#define EXEC_FORALL     4       /* curr var proc */
#define EXEC_STOPPED    5       /* proc/file/string */

Var
    ExecStack[EXECSTACKSIZE];
unsigned char
    ExecType[EXECSTACKSIZE];
short
    ExecTop = -1,
    ExecCount[EXECSTACKSIZE];
extern int
    LastOp;

/* This is here to get convenient access to the Exec stack */
int OpCurrentFile( int Op )
{
    int
        i;
    Var
        Res;

    for( i = ExecTop; i >= 0; i-- ) {
        if( ExecStack[i].Type == TY_FILE ) {
            Res = ExecStack[i];
            break;
        }
    }

    if( i < 0 ) {
        Res.Type = TY_FILE;
        Res.AccType = ACC_NONE;
        Res.NumElems = 0;
        Res.Val.PtrVal = 0;
    }

    return Push( Res );
}


int ExecNext( void )
{
    Var
        *a,
        *Ptr,
        Curr, Incr, Limit,
        v;
    Stream
        Strm;
    int
        e, i, Decrement;
    long
        Pos;
    char
        *Str;

    if( ExecTop < 0 ) {
        return 0;
    }

    switch( ExecStack[ExecTop].Type ) {
    case TY_STRING :
        if( ExecStack[ExecTop].AccType & ACC_LITERAL ) {
            e = ExecThing( ExecStack[ExecTop], 1 );
            if( e < 0 ) return e;
            ExecTop--;
            return 1;
        }

        Str = StrPtr( ExecStack[ExecTop].Val.ArrVal );

        e = StrChar( Str, ExecStack[ExecTop].NumElems, &Strm );
        if( e < 0 )     return e;

        e = GetToken( Strm, 1, &v );
        Pos = STELL(Strm);
        CloseStr( Strm );

        if( e < 0 )     return e;

        if( !e ) {
            ExecTop--;
            return 1;
        }
        e = ExecThing( v, 1 );
        if( e < 0 )     return e;

        /* Increment the stream */
        v = ExecStack[ExecTop];
        v.NumElems -= Pos;

        e = StringSection( v.Val.ArrVal, Pos, &ExecStack[ExecTop].Val.ArrVal );
        if( e < 0 )     return e;

        e = DestroySeg( v.Val.ArrVal );
        if( e < 0 )     return e;
        break;

    case TY_FILE :
        if( ExecStack[ExecTop].AccType & ACC_LITERAL ) {
            e = ExecThing( ExecStack[ExecTop], 1 );
            if( e < 0 ) return e;
            ExecTop--;
            return 1;
        }

        Strm = (Stream)ExecStack[ExecTop].Val.PtrVal;
        e = GetToken( Strm, 0, &v );
        if( e < 0 )     return e;
        if( !e ) {
            CloseStr( Strm );
            ExecTop--;
            return 1;
        }
        e = ExecThing( v, 1 );
        if( e < 0 )     return e;
        break;

    case TY_ARRAY :
        if( ExecStack[ExecTop].AccType & ACC_LITERAL ) {
            e = ExecThing( ExecStack[ExecTop], 1 );
            if( e < 0 ) return e;
            ExecTop--;
            return 1;
        }

        if( !ExecStack[ExecTop].NumElems ) {
            /* Reached the end of this array */
            switch( ExecType[ExecTop] ) {
            case EXEC_PROC :    Decrement = 1;  break;
            case EXEC_REPEAT :  Decrement = 2;  break;
            case EXEC_FORALL :  Decrement = 2;  break;
            case EXEC_LOOP :    Decrement = 0;  break;
            case EXEC_FOR :     Decrement = 4;  break;
            }
            if( Decrement ) {
                e = DestroySeg( ExecStack[ExecTop].Val.ArrVal );
                if( e < 0 )     return e;
                ExecTop -= Decrement;
                return 1;
            }
        }

        a = VarPtr( ExecStack[ExecTop].Val.ArrVal );
        v = a[ExecCount[ExecTop]];
        Decrement = 0;

        if( ExecCount[ExecTop] == 0 ) {
            /* At beginning of array */
            switch( ExecType[ExecTop] ) {
            case EXEC_REPEAT :
                if( ExecStack[ExecTop-1].Val.IntVal <= 0 ) {
                    /* Pop the count and the proc */
                    Decrement = 2;
                }
                else {
                    ExecStack[ExecTop-1].Val.IntVal--;
                }
                break;

            case EXEC_FOR :
                Curr = ExecStack[ExecTop-3];
                Incr = ExecStack[ExecTop-2];
                Limit = ExecStack[ExecTop-1];
                if( Curr.Type == TY_INT ) {
                    if( Incr.Val.IntVal < 0 ) {
                        if( Curr.Val.IntVal < Limit.Val.IntVal ) {
                            Decrement = 4;
                        }
                    }
                    else {
                        if( Curr.Val.IntVal > Limit.Val.IntVal ) {
                            Decrement = 4;
                        }
                    }
                    if( !Decrement ) {
                        e = Push( Curr );
                        if( e < 0 )     return e;
                        ExecStack[ExecTop-3].Val.IntVal += Incr.Val.IntVal;
                    }
                }
                else {
                    if( Incr.Val.FloatVal < 0 ) {
                        if( Curr.Val.FloatVal < Limit.Val.FloatVal ) {
                            Decrement = 4;
                        }
                    }
                    else {
                        if( Curr.Val.FloatVal > Limit.Val.FloatVal ) {
                            Decrement = 4;
                        }
                    }
                    if( !Decrement ) {
                        e = Push( Curr );
                        if( e < 0 )     return e;
                        ExecStack[ExecTop-3].Val.FloatVal += Incr.Val.FloatVal;
                    }
                }
                break;

            case EXEC_FORALL :
                i = ExecCount[ExecTop-1]++;
                switch( ExecStack[ExecTop-1].Type ) {
                case TY_DICT :
                    Ptr = VarPtr( ExecStack[ExecTop-1].Val.ArrVal );
                    if( i >= Ptr[0].Val.IntVal ) {
                        Decrement = 2;
                    }
                    else {
                        if( IS_COMPOSITE( Ptr[2*i+1].Type ) ) {
                            e = AddRef( Ptr[2*i+1].Val.ArrVal );
                            if( e < 0 ) return e;
                        }
                        if( IS_COMPOSITE( Ptr[2*i+2].Type ) ) {
                            e = AddRef( Ptr[2*i+2].Val.ArrVal );
                            if( e < 0 ) return e;
                        }
                        e = Push( Ptr[2*i+1] );
                        if( e < 0 )     return e;
                        e = Push( Ptr[2*i+2] );
                        if( e < 0 )     return e;
                    }
                    break;
                case TY_STRING :
                    if( i >= (int)ExecStack[ExecTop-1].NumElems ) {
                        Decrement = 2;
                    }
                    else {
                        Str = StrPtr( ExecStack[ExecTop-1].Val.ArrVal );
                        e = Push( IntVar( Str[i] ) );
                        if( e < 0 )     return e;
                    }
                    break;
                case TY_ARRAY :
                    if( i >= (int)ExecStack[ExecTop-1].NumElems ) {
                        Decrement = 2;
                    }
                    else {
                        Ptr = VarPtr( ExecStack[ExecTop-1].Val.ArrVal );
                        if( IS_COMPOSITE( Ptr[i].Type ) ) {
                            e = AddRef( Ptr[i].Val.ArrVal );
                            if( e < 0 ) return e;
                        }
                        e = Push( Ptr[i] );
                        if( e < 0 )     return e;
                    }
                    break;
                }
                break;
            }
        }

        ExecCount[ExecTop]++;

        if( ExecCount[ExecTop] >= (int)ExecStack[ExecTop].NumElems ) {
            /* Reached the end of this array */
            switch( ExecType[ExecTop] ) {
            case EXEC_PROC :
                /* Pop the exec stack */
                e = DestroySeg( ExecStack[ExecTop].Val.ArrVal );
                if( e < 0 )     return e;
                ExecTop--;
                break;

            case EXEC_REPEAT :
            case EXEC_FORALL :
            case EXEC_LOOP :
            case EXEC_FOR :
                /* Go back to the top of the loop */
                ExecCount[ExecTop] = 0;
                break;
            }
        }

        /* Pop any loops needed */
        if( Decrement ) {
            if( ExecType[ExecTop] == EXEC_FORALL ) {
                e = DestroySeg( ExecStack[ExecTop-1].Val.ArrVal );
                if( e < 0 )     return e;
            }
            e = DestroySeg( ExecStack[ExecTop].Val.ArrVal );
            if( e < 0 ) return e;
            ExecTop -= Decrement;
            return 1;
        }

        if( IS_COMPOSITE(v.Type) ) {
            e = AddRef( v.Val.ArrVal );
            if( e < 0 ) return e;
        }
        e = ExecThing( v, 1 );
        if( e < 0 )     return e;
        break;

    case TY_NULL :
        /* Here's where we will handle the STOPPED semantics */
        if( ExecType[ExecTop] == EXEC_STOPPED ) {
            ExecTop--;
            e = Push( BoolVar(0) );
            if( e < 0 ) return e;
            break;
        }
        /* FALLTHROUGH */

    default :
        e = ExecThing( ExecStack[ExecTop], 1 );
        if( e < 0 )     return e;
        ExecTop--;
        return 1;
    }

    return 1;
}


int ExecFor( Var init, Var limit, Var incr, Var proc )
{
    if( ExecTop >= (EXECSTACKSIZE-3) ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = init;
    ExecType[ExecTop] = EXEC_FOR;
    ExecCount[ExecTop] = 0;

    ExecTop++;
    ExecStack[ExecTop] = limit;
    ExecType[ExecTop] = EXEC_FOR;
    ExecCount[ExecTop] = 0;

    ExecTop++;
    ExecStack[ExecTop] = incr;
    ExecType[ExecTop] = EXEC_FOR;
    ExecCount[ExecTop] = 0;

    ExecTop++;
    ExecStack[ExecTop] = proc;
    ExecType[ExecTop] = EXEC_FOR;
    ExecCount[ExecTop] = 0;
    return 0;
}


int ExecTok( Var Tok )
{
    int
        e, i, n;
    static int
        Recurse;

    if( Recurse >= MAXRECURSE ) {
        return -E_LIMITCHECK;
    }
    Recurse++;

    n = ExecTop;
    e = ExecStopped( Tok );
    if( e < 0 ) {
        Recurse--;
        return e;
    }

    do {
        e = ExecNext();
        if( e < 0 ) {
            /* Pop the execution stack */
            for( i = ExecTop; i > n; i-- ) {
                if( IS_COMPOSITE( ExecStack[i].Type ) ) {
                    (void)DestroySeg( ExecStack[i].Val.ArrVal );
                }
            }
            ExecTop = n;
            Recurse--;
            return e;
        }
    } while( ExecTop > n );

    /* Pop the boolean result */
    if( OpStackSize )   OpStackSize--;

    Recurse--;
    return e;
}


int ExecForAll( Var Val, Var Proc )
{
    if( ExecTop >= (EXECSTACKSIZE-1) ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = Val;
    ExecType[ExecTop] = EXEC_FORALL;
    ExecCount[ExecTop] = 0;                     /* Current count */

    ExecTop++;
    ExecStack[ExecTop] = Proc;
    ExecType[ExecTop] = EXEC_FORALL;
    ExecCount[ExecTop] = 0;
    return 0;
}


int ExecRepeat( Var count, Var proc )
{
    if( ExecTop >= (EXECSTACKSIZE-1) ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = count;
    ExecType[ExecTop] = EXEC_REPEAT;
    ExecCount[ExecTop] = 0;

    ExecTop++;
    ExecStack[ExecTop] = proc;
    ExecType[ExecTop] = EXEC_REPEAT;
    ExecCount[ExecTop] = 0;
    return 0;
}


int ExecExit( void )
{
    int
        e, i, j;
    Var
        v;

    for( i = ExecTop; i >= 0; i-- ) {
        switch( ExecType[i] )  {
        case EXEC_PROC :
            if( ExecStack[i].Type == TY_FILE ) {
                return -E_INVALIDEXIT;
            }
            break;

        case EXEC_STOPPED :
            return -E_INVALIDEXIT;

        case EXEC_FOR :
        case EXEC_REPEAT :
        case EXEC_LOOP :
        case EXEC_FORALL :
            for( j = i; j <= ExecTop; j++ ) {
                v = ExecStack[j];
                if( IS_COMPOSITE(v.Type) ) {
                    e = DestroySeg( v.Val.ArrVal );
                    if( e < 0 ) return e;
                }
            }
            ExecTop = i - 1;
            return 0;
        }
    }
    return -E_INVALIDEXIT;
}


int ExecLoop( Var proc )
{
    if( ExecTop >= EXECSTACKSIZE ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = proc;
    ExecType[ExecTop] = EXEC_LOOP;
    ExecCount[ExecTop] = 0;
    return 0;
}


int ExecProc( Var v )
{
    if( ExecTop >= EXECSTACKSIZE ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = v;
    ExecType[ExecTop] = EXEC_PROC;
    ExecCount[ExecTop] = 0;
    return 0;
}


int ExecStopped( Var v )
{
    if( (ExecTop + 1) >= EXECSTACKSIZE ) {
        return -E_EXECSTACKOVERFLOW;
    }

    ExecTop++;
    ExecStack[ExecTop] = NullVar;
    ExecType[ExecTop] = EXEC_STOPPED;
    ExecCount[ExecTop] = 0;
    ExecTop++;
    ExecStack[ExecTop] = v;
    ExecType[ExecTop] = EXEC_PROC;
    ExecCount[ExecTop] = 0;

    return 0;
}


int ExecStop( void )
{
    int
        i, e;

    for( i = ExecTop; i >= 0; i-- ) {
        if( ExecType[i] == EXEC_STOPPED ) {
            break;
        }
    }

    if( i < 0 ) {
        PV_Error( "Fatal stop encountered" );
        return 0;
    }

    for( i = ExecTop; i >= 0; i-- ) {
        if( IS_COMPOSITE(ExecStack[i].Type) ) {
            e = DestroySeg( ExecStack[i].Val.ArrVal );
            if( e < 0 ) break;
        }
    }
    ExecTop = i - 1;

    e = Push( BoolVar(1) );
    return e;
}


int Push( Var Tok )
{
    if( OpStackSize >= OPSTACKSIZE ) {
        return -E_STACKOVERFLOW;
    }
    OpStack[OpStackSize++] = Tok;
    return 0;
}


int ExecThing( Var Tok, int FromToken )
{
    int
        n;
    static char
        s[80];

    if( Debugging < 0 ) {
        PrintEQEQ( Tok );
        putchar( '\n' );
    }

    if( (Tok.Type == TY_NAME) && !(Tok.AccType & ACC_LITERAL) ) {
        n = SearchDicts( Tok, &Tok );
        if( n < 0 ) {
            sprintf( s, "Undefined: %s", Tok.Val.NameVal );
            PV_Error( s );
            return 0;
        }

        if( IS_COMPOSITE( Tok.Type ) ) {
            n = AddRef( Tok.Val.ArrVal );
            if( n < 0 ) return n;
        }

        FromToken = 0;
    }

    if( Tok.AccType & ACC_LITERAL ) {
        return Push( Tok );
    }

    switch( Tok.Type ) {
    case TY_OP :
        LastOp = n = Tok.Val.IntVal;
        if( OpStackSize < OpTable[n].NumArgs ) {
            return -E_STACKUNDERFLOW;
        }
        return (*OpTable[n].OpRout)( n );

    case TY_STRING :
    case TY_FILE :
        return ExecProc( Tok );

    case TY_ARRAY :
        if( FromToken ) {
            return Push( Tok );
        }
        else {
            return ExecProc( Tok );
        }

    case TY_NULL :
        return 0;

    default :
        return Push( Tok );
    }
}


int OpCountexecstack (int Op)
{
    if( (OpStackSize + 1) >= OPSTACKSIZE )
        return -E_STACKOVERFLOW;

    RESULT( IntVar(ExecTop+1) );
}


int OpExecstack (int Op)
{
    Var
        Op1, *Ptr, Res;
    int
        e, x;


    Op1 = OpStack[--OpStackSize];

    if (Op1.Type != TY_ARRAY)
        return -E_TYPECHECK;

    if( !CAN_WRITE (Op1.AccType) )
        return -E_INVALIDACCESS;

    if( Op1.NumElems <= ExecTop )
        return -E_RANGECHECK;

    e = Damage( Op1.Val.ArrVal );
    if (e < 0)  return e;

    Ptr = VarPtr( Op1.Val.ArrVal );

    for( x = 0; x <= ExecTop; x++ ) {
        if( IS_COMPOSITE(Ptr[x].Type) ) {
            e = DestroySeg( Ptr[x].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[x] = ExecStack[x];
        if( IS_COMPOSITE(Ptr[x].Type) ) {
            e = AddRef( Ptr[x].Val.ArrVal );
            if( e < 0 ) return e;
        }
    }

    Res.Type = TY_ARRAY;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = ExecTop + 1;
    Res.Val.ArrVal = Op1.Val.ArrVal;

    RESULT(Res);
}

/*** EOF exec.c ***/
