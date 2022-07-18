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

/*** Dictionary operators ***/

/*ARGSUSED*/
int OpBegin( int Op )
{
    Var
        Op1;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type != TY_DICT )   return -E_TYPECHECK;

    return PushDict( Op1.Val.ArrVal );
}


/*ARGSUSED*/
int OpEnd( int Op )
{
    return PopDict();
}


/*ARGSUSED*/
int OpDef( int Op )
{
    Var
        Key, Val;

    CheckCancel();
    Val = OpStack[--OpStackSize];
    Key = OpStack[--OpStackSize];
    return SetItem( DictStack[DictStackSize-1], Key, Val );
}


/*ARGSUSED*/
int OpLoad( int Op )
{
    Var
        Op1, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    e = SearchDicts( Op1, &Res );
    if( e < 0 ) return e;

    if( IS_COMPOSITE(Res.Type) ) {
        e = AddRef( Res.Val.ArrVal );
        if( e < 0 )     return e;
    }

    if( IS_COMPOSITE(Op1.Type) ) {
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
    }

    RESULT(Res);
}


/*ARGSUSED*/
int OpKnown( int Op )
{
    Var
        Op1, Op2, *Val, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];
    if( Op2.Type != TY_DICT )   return -E_TYPECHECK;

    e = FindElem( Op2.Val.ArrVal, Op1, &Val );
    if( e < 0 ) return e;
    Res.Val.IntVal = (Val) ? 1 : 0;

    e = DestroySeg( Op2.Val.ArrVal );
    if( e < 0 ) return e;

    if( IS_COMPOSITE(Op1.Type) ) {
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
    }

    Res.Type = TY_BOOL; Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
    Res.NumElems = 0;

    RESULT(Res);
}


/*ARGSUSED*/
int OpWhere( int Op )
{
    Var
        Op1, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    e = SearchDicts( Op1, &Res );
    if( (e < 0) && (e != -E_UNDEFINED) )        return e;

    if( IS_COMPOSITE(Op1.Type) ) {
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
    }

    Res.Type = TY_BOOL; Res.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Res.NumElems = 0;

    if( e < 0 ) {
        Res.Val.IntVal = 0;
    }
    else {
        Op1.Type = TY_DICT;     Op1.AccType = ACC_UNLIMITED | ACC_LITERAL;
        Op1.NumElems = 0;       Op1.Val.ArrVal = DictStack[e];

        e = AddRef( Op1.Val.ArrVal );
        if( e < 0 )     return e;

        OpStack[++OpStackSize] = Op1;

        Res.Val.IntVal = 1;
    }

    return Push( Res );
}


/*ARGSUSED*/
int OpCurrentDict( int Op )
{
    static Var
        Res = { TY_DICT, ACC_UNLIMITED | ACC_LITERAL, 0 };
    int
        e;

    Res.Val.ArrVal = DictStack[DictStackSize - 1];
    e = AddRef( Res.Val.ArrVal );
    if( e < 0 ) return e;

    return Push( Res );
}

int OpMark( int Op )
{
    int
        i, n;
    Var
        *Ptr,
        Res;

    switch( Op ) {
    case OP_MARK :
        Res.Type = TY_MARK;
        Res.AccType = ACC_UNLIMITED;
        Res.NumElems = 0;
        Res.Val.IntVal = 0;
        RESULT( Res );

    case OP_ENDMARK :
        for( i = OpStackSize - 1; i >= 0; i-- ) {
            if( OpStack[i].Type == TY_MARK ) {
                break;
            }
        }
        if( i < 0 ) {
            return -E_UNMATCHEDMARK;
        }

        /* Get number of elements */
        n = OpStackSize - i - 1;

        /* Copy into an array */
        Res.Type = TY_ARRAY;
        Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
        Res.NumElems = n;
        n = CreateArray( n, &Res.Val.ArrVal );
        if( n < 0 )     return n;

        Ptr = VarPtr( Res.Val.ArrVal );
        for( n = 0, i++; i < OpStackSize; n++, i++ ) {
            Ptr[n] = OpStack[i];
        }

        /* Pop n elements plus mark off stack */
        OpStackSize -= (n + 1);

        RESULT( Res );
    }

    return 0;
}





int OpMaxlength (int Op)
{
    Var
        Op1;
    int
        e, Res;


    /* Pops the dict off the operand stack */

    Op1 = OpStack[--OpStackSize];


    /* Checks to see if it is REALLY a dictionary... :-) */

    if( Op1.Type != TY_DICT )
        return -E_TYPECHECK;

    if( !CAN_READ(Op1.AccType) )
        return -E_INVALIDACCESS;

    /* Finds the max length of that dictionary */
    Res = MaxDictSize( Op1.Val.ArrVal );

    e = DestroySeg ( Op1.Val.ArrVal );
    if( e < 0 ) return e;

    RESULT( IntVar( Res ) );
}



int OpStore (int Op)
{
    Var
        Key, Val, Dummy;
    int
        e;

    /* Pops the value and key off the stack */
    Val = OpStack[--OpStackSize];
    Key = OpStack[--OpStackSize];

    /* First, search the dictionaries to see if the key exists */
    e = SearchDicts( Key, &Dummy );
    if( (e < 0) && (e != -E_UNDEFINED) )
        return e;


    /* If the key hasn't been defined, just put it in curr dict */
    if( e == -E_UNDEFINED )
        e = DictStackSize - 1;

    /* Put new value in that dict */
    return SetItem( DictStack[e], Key, Val );
}



int OpCountdictstack (int Op)
{
    if( (OpStackSize + 1) >= OPSTACKSIZE )
        return -E_STACKOVERFLOW;

    RESULT( IntVar( DictStackSize ) );
}



int OpDictstack (int Op)
{
    Var
        Op1, *Ptr, Res;
    int
        e, x;

    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_ARRAY )
        return -E_TYPECHECK;

    if( !CAN_WRITE(Op1.AccType) )
        return -E_INVALIDACCESS;

    if( Op1.NumElems < DictStackSize )
        return -E_RANGECHECK;

    e = Damage( Op1.Val.ArrVal );
    if (e < 0)  return e;

    Ptr = VarPtr( Op1.Val.ArrVal );

    for( x = 0; x < DictStackSize; x++ ) {
        if( IS_COMPOSITE(Ptr[x].Type) ) {
            e = DestroySeg (Ptr[x].Val.ArrVal);
            if (e < 0)  return e;
        }

        Ptr[x].Type = TY_DICT;
        Ptr[x].AccType = ACC_UNLIMITED | ACC_LITERAL;
        Ptr[x].NumElems = 0;
        Ptr[x].Val.ArrVal = DictStack[x];
        e = AddRef( Ptr[x].Val.ArrVal );
        if (e < 0)      return e;
    }

    Res.Type = TY_ARRAY;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = DictStackSize;
    Res.Val.ArrVal = Op1.Val.ArrVal;

    RESULT (Res);
}


/*** EOF opdict.c ***/
