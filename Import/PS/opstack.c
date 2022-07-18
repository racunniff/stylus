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


/*** Stack operations ***/

int OpStackOp( int Op )
{
    Var
        v;
    int
        i, j, n;

    switch( Op ) {
    case OP_POP :
        v = OpStack[--OpStackSize];
        if( IS_COMPOSITE(v.Type) ) {
            return DestroySeg( v.Val.ArrVal );
        }
        return 0;

    case OP_EXCH :
        v = OpStack[OpStackSize-1];
        OpStack[OpStackSize-1] = OpStack[OpStackSize-2];
        OpStack[OpStackSize-2] = v;
        return 0;

    case OP_DUP :
        v = OpStack[OpStackSize-1];
        if( IS_COMPOSITE(v.Type) ) {
            n = AddRef( v.Val.ArrVal );
            if( n < 0 ) return n;
        }
        return Push( v );

    case OP_CLEAR :
        for( i = 0; i < OpStackSize; i++ ) {
            if( IS_COMPOSITE(OpStack[i].Type) ) {
                n = DestroySeg( OpStack[i].Val.ArrVal );
                if( n < 0 )     return n;
            }
        }
        OpStackSize = 0;
        return 0;

    case OP_COUNT :
        return Push( IntVar( OpStackSize ) );

    case OP_CLEARTOMARK :
    case OP_COUNTTOMARK :
        for( i = OpStackSize - 1; i >= 0; i-- ) {
            if( OpStack[i].Type == TY_MARK ) {
                break;
            }
        }
        if( i < 0 ) {
            return -E_UNMATCHEDMARK;
        }
        if( Op == OP_COUNTTOMARK ) {
            return Push( IntVar( OpStackSize - i - 1 ) );
        }
        else {
            for( j = i; j < OpStackSize; j++ ) {
                if( IS_COMPOSITE( OpStack[j].Type ) ) {
                    n = DestroySeg( OpStack[j].Val.ArrVal );
                    if( n < 0 ) return n;
                }
            }
            OpStackSize = i;
        }
        return 0;
    }
    return 0;
}


/*ARGSUSED*/
int OpCopy( int Op )
{
    Var
        *Ptr1, *Ptr2,
        Op1, Op2, Res;
    char
        *Str1, *Str2;
    int
        i, n, e;

    Op1 = OpStack[--OpStackSize];
    switch( Op1.Type ) {
    case TY_INT :
        if( Op1.Val.IntVal < 0 ) {
            return -E_RANGECHECK;
        }
        if( (OpStackSize + Op1.Val.IntVal) >= OPSTACKSIZE ) {
            return -E_STACKOVERFLOW;
        }
        if( (OpStackSize - Op1.Val.IntVal) < 0 ) {
            return -E_STACKUNDERFLOW;
        }

        n = OpStackSize;
        for( i = OpStackSize - Op1.Val.IntVal; i < n; i++ ) {
            if( IS_COMPOSITE( OpStack[i].Type ) ) {
                e = AddRef( OpStack[i].Val.ArrVal );
                if( e < 0 )     return e;
            }
            OpStack[OpStackSize++] = OpStack[i];
        }
        break;

    case TY_DICT :
        /* Idea: Put this in dict.c so we can use a hashing algorithm */
        if( OpStackSize <= 0 ) {
            return -E_STACKUNDERFLOW;
        }
        Op2 = OpStack[--OpStackSize];
        if( Op2.Type != TY_DICT ) {
            return -E_TYPECHECK;
        }
        n = CurrDictSize( Op2.Val.ArrVal );
        if(     (CurrDictSize( Op1.Val.ArrVal ) != 0) ||
                (MaxDictSize( Op1.Val.ArrVal ) < n)     )
        {
            return -E_RANGECHECK;
        }
        Ptr1 = VarPtr( Op1.Val.ArrVal );
        Ptr2 = VarPtr( Op2.Val.ArrVal );
        if( !CAN_WRITE(Ptr1[0].AccType) || !CAN_READ(Ptr2[0].AccType) ) {
            return -E_INVALIDACCESS;
        }
        e = Damage( Op1.Val.ArrVal );
        if( e < 0 )     return e;

        Ptr1[0].AccType = Ptr2[0].AccType;
        Ptr1[0].Val.IntVal = Ptr2[0].Val.IntVal;
        Ptr1++; Ptr2++;

        for( i = 0; i < n; i++ ) {
            if( IS_COMPOSITE(Ptr1->Type) ) {
                e = DestroySeg( Ptr1->Val.ArrVal );
                if( e < 0 )     return e;
            }
            if( IS_COMPOSITE(Ptr2->Type) ) {
                e = AddRef( Ptr2->Val.ArrVal );
                if( e < 0 )     return e;
            }
            *Ptr1++ = *Ptr2++;  /* Key */
            if( IS_COMPOSITE(Ptr1->Type) ) {
                e = DestroySeg( Ptr1->Val.ArrVal );
                if( e < 0 )     return e;
            }
            if( IS_COMPOSITE(Ptr2->Type) ) {
                e = AddRef( Ptr2->Val.ArrVal );
                if( e < 0 )     return e;
            }
            *Ptr1++ = *Ptr2++;  /* Value */
        }

        OpStack[OpStackSize++] = Op1;
        return DestroySeg( Op2.Val.ArrVal );

    case TY_ARRAY :
        if( OpStackSize <= 0 ) {
            return -E_STACKUNDERFLOW;
        }
        Op2 = OpStack[--OpStackSize];
        if( Op2.Type != TY_ARRAY ) {
            return -E_TYPECHECK;
        }
        if( Op1.NumElems < Op2.NumElems ) {
            return -E_RANGECHECK;
        }
        if( !CAN_WRITE(Op1.AccType) || !CAN_READ(Op2.AccType) ) {
            return -E_INVALIDACCESS;
        }

        Ptr1 = VarPtr( Op1.Val.ArrVal );
        Ptr2 = VarPtr( Op2.Val.ArrVal );
        e = Damage( Op1.Val.ArrVal );
        if( e < 0 )     return e;

        for( i = 0; i < (int)Op2.NumElems; i++ ) {
            if( IS_COMPOSITE( Ptr1[i].Type ) ) {
                e = DestroySeg( Ptr1[i].Val.ArrVal );
                if( e < 0 )     return e;
            }
            if( IS_COMPOSITE( Ptr2[i].Type ) ) {
                e = AddRef( Ptr2[i].Val.ArrVal );
                if( e < 0 )     return e;
            }
            Ptr1[i] = Ptr2[i];
        }
        Res = Op1;
        Res.NumElems = Op2.NumElems;
        e = ArraySection( Op1.Val.ArrVal, 0, &Res.Val.ArrVal );
        if( e < 0 )     return e;
        OpStack[OpStackSize++] = Res;
        return DestroySeg( Op2.Val.ArrVal );

    case TY_STRING :
        if( OpStackSize <= 0 ) {
            return -E_STACKUNDERFLOW;
        }
        Op2 = OpStack[--OpStackSize];
        if( Op2.Type != TY_STRING ) {
            return -E_TYPECHECK;
        }
        if( Op1.NumElems < Op2.NumElems ) {
            return -E_RANGECHECK;
        }

        Str1 = StrPtr( Op1.Val.ArrVal );
        Str2 = StrPtr( Op2.Val.ArrVal );
        e = Damage( Op1.Val.ArrVal );
        if( e < 0 )     return e;

        for( i = 0; i < (int)Op2.NumElems; i++ ) {
            Str1[i] = Str2[i];
        }
        Res = Op1;
        Res.NumElems = Op2.NumElems;
        e = ArraySection( Op1.Val.ArrVal, 0, &Res.Val.ArrVal );
        if( e < 0 )     return e;
        OpStack[OpStackSize++] = Res;
        return DestroySeg( Op2.Val.ArrVal );

    default :
        return -E_TYPECHECK;
    }

    return 0;
}


/*ARGSUSED*/
int OpIndex( int Op )
{
    Var
        Op1, Op2;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }

    if( (Op1.Val.IntVal < 0) || (Op1.Val.IntVal >= OpStackSize) ) {
        return -E_RANGECHECK;
    }

    Op2 = OpStack[OpStackSize - Op1.Val.IntVal - 1];
    if( IS_COMPOSITE( Op2.Type ) ) {
        Op = AddRef( Op2.Val.ArrVal );
        if( Op < 0 )    return Op;
    }
    RESULT( Op2 );
}


/*ARGSUSED*/
int OpRoll( int Op )
{
    Var
        Op1, Op2;
    int
        i, j, k, n;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];
    if( (Op1.Type != TY_INT) || (Op2.Type != TY_INT) ) {
        return -E_TYPECHECK;
    }

    if( (Op2.Val.IntVal < 0) || (Op2.Val.IntVal > OpStackSize) ) {
        return -E_RANGECHECK;
    }

    j = Op1.Val.IntVal;
    n = Op2.Val.IntVal;

    /* If nothing to roll, don't do anything */
    if( n == 0 )        return 0;

    if( j < 0 ) {
        j = -j;
        for( k = 0; k < j; k++ ) {
            Op1 = OpStack[ OpStackSize - n ];
            for( i = 1; i < n; i++ ) {
                OpStack[OpStackSize-n+i-1] = OpStack[OpStackSize-n+i];
            }
            OpStack[ OpStackSize - 1 ] = Op1;
        }
    }
    else {
        for( k = 0; k < j; k++ ) {
            Op1 = OpStack[ OpStackSize - 1 ];
            for( i = 1; i < n; i++ ) {
                OpStack[OpStackSize-i] = OpStack[OpStackSize-i-1];
            }
            OpStack[ OpStackSize - n  ] = Op1;
        }
    }
    return 0;
}

/*** EOF opstack.c ***/
