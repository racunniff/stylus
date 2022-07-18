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

/*** Control flow operators ***/

/*ARGSUSED*/
int OpRepeat( int Op )
{
    Var
        Count,
        Proc;

    Proc = OpStack[--OpStackSize];
    Count = OpStack[--OpStackSize];
    if( (Proc.Type != TY_ARRAY) || (Count.Type != TY_INT) ) {
        return -E_TYPECHECK;
    }
    return ExecRepeat( Count, Proc );
}


/*ARGSUSED*/
int OpFor( int Op )
{
    Var
        Init,
        Incr,
        Limit,
        Proc;

    Proc = OpStack[--OpStackSize];
    Limit = OpStack[--OpStackSize];
    Incr = OpStack[--OpStackSize];
    Init = OpStack[--OpStackSize];
    if(         (Proc.Type != TY_ARRAY) ||
                !IS_NUMERIC(Init.Type) ||
                !IS_NUMERIC(Incr.Type) ||
                !IS_NUMERIC(Limit.Type)         )
    {
        return -E_TYPECHECK;
    }
    if(         (Init.Type == TY_REAL) ||
                (Incr.Type == TY_REAL) ||
                (Limit.Type == TY_REAL)         )
    {
        if( Init.Type == TY_INT )       Init.Val.FloatVal = Init.Val.IntVal;
        if( Incr.Type == TY_INT )       Incr.Val.FloatVal = Incr.Val.IntVal;
        if( Limit.Type == TY_INT )      Limit.Val.FloatVal = Limit.Val.IntVal;
        Init.Type = Incr.Type = Limit.Type = TY_REAL;
    }
    return ExecFor( Init, Incr, Limit, Proc );
}


/*ARGSUSED*/
int OpForAll( int Op )
{
    Var
        Proc,
        Val;

    Proc = OpStack[--OpStackSize];
    Val = OpStack[--OpStackSize];

    if( (Proc.Type != TY_ARRAY) || !IS_COMPOSITE(Val.Type) ) {
        return -E_TYPECHECK;
    }

    return ExecForAll( Val, Proc );
}


int OpIf( int Op )
{
    Var
        B, T, F;
    int
        e;

    if( Op == OP_IF ) {
        F.Type = TY_ARRAY;
    }
    else {
        F = OpStack[--OpStackSize];
    }

    T = OpStack[--OpStackSize];
    B = OpStack[--OpStackSize];

    if( (B.Type != TY_BOOL) || (T.Type != TY_ARRAY) || (F.Type != TY_ARRAY) ) {
        return -E_TYPECHECK;
    }

    if( B.Val.IntVal ) {
        return ExecProc( T );
    }
    else if( Op == OP_IFELSE ) {
        e = DestroySeg( T.Val.ArrVal );
        if( e < 0 )     return e;
        return ExecProc( F );
    }
    else {
        return DestroySeg( T.Val.ArrVal );
    }
}


/*ARGSUSED*/
int OpExec( int Op )
{
    Var
        Arg;

    Arg = OpStack[--OpStackSize];
    return ExecThing( Arg, 0 );
}


/*ARGSUSED*/
int OpEExec( int Op )
{
    Stream
        str;
    Var
        Obj,
        Arg;
    char
        *s, *t;
    int
        e;

    Arg = OpStack[--OpStackSize];

    switch( Arg.Type ) {
    case TY_FILE :
        str = Arg.Val.PtrVal;
        break;
    case TY_STRING :
        s = StrPtr( Arg.Val.ArrVal );
        t = MALLOC( Arg.NumElems );
        if( !t )        return -E_VMERROR;
        e = StrChar( t, Arg.NumElems, &str );
        if( e < 0 )     return e;
        break;
    default :
        return -E_TYPECHECK;
    }

    /* Push systemdict on the stack */
    e = PushDict( SystemDict );
    if( e < 0 ) return e;

    e = StrCrypt( str, &str );
    if( e < 0 ) return e;

    Obj.Type = TY_FILE;
    Obj.AccType = ACC_READONLY;
    Obj.NumElems = 0;
    Obj.Val.PtrVal = str;

    return ExecThing( Obj, 0 );
}

/*ARGSUSED*/
int OpStop( int Op )
{
    return ExecStop();
}


/*ARGSUSED*/
int OpStopped( int Op )
{
    Var
        Op1;

    Op1 = OpStack[--OpStackSize];
    return ExecStopped( Op1 );
}


/*ARGSUSED*/
int OpQuit( int Op )
{
    TermImport();
    /*NOTREACHED*/
    return 0;
}


/*ARGSUSED*/
int OpExit( int Op )
{
    return ExecExit();
}


/*ARGSUSED*/
int OpLoop( int Op )
{
    Var
        v;

    v = OpStack[--OpStackSize];
    if( v.Type != TY_ARRAY ) {
        return -E_TYPECHECK;
    }
    return ExecLoop( v );
}


/*** EOF opflow.c ***/
