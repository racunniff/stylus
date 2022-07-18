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

/*** Boolean, comparison, and bitwise operators ***/

int OpEquals( int Op )
{
    Var
        Res,
        Op1, Op2;
    float
        F1, F2;
    char
        *S1, *S2;
    int
        N1, N2,
        Val;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
        if( (Op1.Type == TY_INT) && (Op2.Type == TY_INT) ) {
            Val = Op1.Val.IntVal == Op2.Val.IntVal;
        }
        else {
            F1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
            F2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
            Val = F1 == F2;
        }
    }
    else if( IS_STRING(Op1.Type) && IS_STRING(Op2.Type) ) {
        if(     ((Op1.Type == TY_STRING) && !CAN_READ(Op1.AccType))     ||
                ((Op2.Type == TY_STRING) && !CAN_READ(Op2.AccType))     )
        {
            return -E_INVALIDACCESS;
        }
        S1 = (Op1.Type == TY_NAME) ? Op1.Val.NameVal : StrPtr(Op1.Val.ArrVal);
        S2 = (Op2.Type == TY_NAME) ? Op2.Val.NameVal : StrPtr(Op2.Val.ArrVal);
        N1 = (Op1.Type == TY_NAME) ? strlen(S1) : Op1.NumElems;
        N2 = (Op2.Type == TY_NAME) ? strlen(S2) : Op2.NumElems;
        Val = CmpString((unsigned char *)S1, N1, (unsigned char *)S2, N2) == 0;
    }
    else if( Op1.Type == Op2.Type ) {
        Val = Op1.Val.PtrVal == Op2.Val.PtrVal;
    }
    else {
        /* Allow comparisons between types; never compare equals, tho */
        Val = 0;
    }
    if( Op == OP_NE )   Val = !Val;
    Res.Type = TY_BOOL;
    Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
    Res.NumElems = 0;
    Res.Val.IntVal = Val;
    if( IS_COMPOSITE(Op1.Type) ) {
        Val = DestroySeg( Op1.Val.ArrVal );
        if( Val < 0 )   return Val;
    }
    if( IS_COMPOSITE(Op2.Type) ) {
        Val = DestroySeg( Op2.Val.ArrVal );
        if( Val < 0 )   return Val;
    }
    RESULT( Res );
}


int OpCompare( int Op )
{
    Var
        Res,
        Op1, Op2;
    float
        F1, F2;
    char
        *S1, *S2;
    int
        e, N1, N2,
        Val;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
        if( (Op1.Type == TY_INT) && (Op2.Type == TY_INT) ) {
            Val = Op1.Val.IntVal - Op2.Val.IntVal;
        }
        else {
            F1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
            F2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
            if( F1 < F2 ) {
                Val = -1;
            }
            else if( F1 == F2 ) {
                Val = 0;
            }
            else {
                Val = 1;
            }
        }
    }
    else if( (Op1.Type == TY_STRING) && (Op2.Type == TY_STRING) ) {
        if( !CAN_READ(Op1.AccType) || !CAN_READ(Op2.AccType) ) {
            return -E_INVALIDACCESS;
        }
        S1 = (Op1.Type == TY_NAME) ? Op1.Val.NameVal : StrPtr(Op1.Val.ArrVal);
        S2 = (Op2.Type == TY_NAME) ? Op2.Val.NameVal : StrPtr(Op2.Val.ArrVal);
        N1 = (Op1.Type == TY_NAME) ? strlen(S1) : Op1.NumElems;
        N2 = (Op2.Type == TY_NAME) ? strlen(S2) : Op2.NumElems;
        Val = CmpString( (unsigned char *)S1, N1, (unsigned char *)S2, N2 );
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
        e = DestroySeg( Op2.Val.ArrVal );
        if( e < 0 )     return e;
    }
    else {
        return -E_TYPECHECK;
    }

    switch( Op ) {
    case OP_LT :        Val = Val < 0;  break;
    case OP_LE :        Val = Val <= 0; break;
    case OP_GE :        Val = Val >= 0; break;
    case OP_GT :        Val = Val > 0;  break;
    }

    Res.Type = TY_BOOL;
    Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
    Res.NumElems= 0;
    Res.Val.IntVal = Val;
    RESULT( Res );
}


int OpBits( int Op )
{
    Var
        Op1, Op2;

    Op1 = OpStack[ --OpStackSize ];
    Op2 = OpStack[ --OpStackSize ];

    if(         ((Op1.Type == TY_BOOL) && (Op2.Type == TY_BOOL)) ||
                ((Op1.Type == TY_INT) && (Op2.Type == TY_INT)) )
    {
        switch( Op ) {
        case OP_AND :   Op2.Val.IntVal &= Op1.Val.IntVal;       break;
        case OP_OR :    Op2.Val.IntVal |= Op1.Val.IntVal;       break;
        case OP_XOR :   Op2.Val.IntVal ^= Op1.Val.IntVal;       break;
        }
        RESULT( Op2 );
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpNot( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_BOOL ) {
        Op1.Val.IntVal = !Op1.Val.IntVal;
    }
    else if( Op1.Type == TY_INT ) {
        Op1.Val.IntVal = ~Op1.Val.IntVal;
    }
    else {
        return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpShift( int Op )
{
    Var
        Op1, Op2;
    unsigned long
        LongVal;

    Op1 = OpStack[ --OpStackSize ];
    Op2 = OpStack[ --OpStackSize ];

    if( (Op1.Type != TY_INT) || (Op2.Type != TY_INT) ) {
        return -E_TYPECHECK;
    }

    if( Op1.Val.IntVal < 0 ) {
        LongVal = Op2.Val.IntVal;
        Op2.Val.IntVal = LongVal >> -Op1.Val.IntVal;
    }
    else {
        Op2.Val.IntVal <<= Op1.Val.IntVal;
    }
    RESULT( Op2 );
}


/*** EOF opbool.c ***/
