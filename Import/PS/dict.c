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

int
    DictStackSize;
SegPtr
    DictStack[DICTSTACKSIZE];

int CreateDict( int Size, SegPtr *Res )
{
    int
        n;
    Var
        *Ptr;

    n = CreateArray( 2*Size + 1, Res );
    if( n < 0 ) return n;

    Ptr = VarPtr( *Res );
    Ptr[0].Type = TY_INT;
    Ptr[0].AccType = ACC_UNLIMITED | ACC_LITERAL;
    Ptr[0].Val.IntVal = 0;
    Ptr[0].NumElems = Size;
    return 0;
}


int CurrDictSize( SegPtr Dict )
{
    Var
        *Ptr;

    Ptr = VarPtr( Dict );
    return Ptr[0].Val.IntVal;
}


int MaxDictSize( SegPtr Dict )
{
    Var
        *Ptr;

    Ptr = VarPtr( Dict );
    return (int)Ptr[0].NumElems;
}


int FindElem( SegPtr Dict, Var Key, Var **Ret )
{
    int
        i, n, r;
    Var
        *Ptr;

    Ptr = VarPtr( Dict );
    if( !CAN_READ(Ptr[0].AccType) ) {
        return -E_INVALIDACCESS;
    }

    n = Ptr[0].Val.IntVal;
    for( i = 0; i < n; i++ ) {
#if 0
        r = CompareEq( Ptr + 2*i+1, &Key )
#else
    {
        float
            r1, r2;
        char
            *ch1, *ch2;
        int
            n1, n2;
        Var
            *v1, *v2;

        v1 = Ptr + 2*i+1;       v2 = &Key;
        if( (v1->Type == TY_NAME) && (v2->Type == TY_NAME) ) {
            r = v1->Val.NameVal == v2->Val.NameVal;
        }
        else if( IS_STRING(v1->Type) && IS_STRING(v2->Type) ) {
            if( v1->Type == TY_NAME ) {
                ch1 = v1->Val.NameVal;
                n1 = strlen( ch1 );
            }
            else {
                ch1 = StrPtr( v1->Val.ArrVal );
                n1 = v1->NumElems;
            }
            if( v2->Type == TY_NAME ) {
                ch2 = v2->Val.NameVal;
                n2 = strlen( ch2 );
            }
            else {
                ch2 = StrPtr( v2->Val.ArrVal );
                n2 = v2->NumElems;
            }
            r = CmpString((unsigned char *)ch1,n1,(unsigned char *)ch2,n2) == 0; 
        }
        else if( IS_NUMERIC(v1->Type) && IS_NUMERIC(v2->Type) ) {
            if( (v1->Type == TY_REAL) || (v2->Type == TY_REAL) ) {
                if( v1->Type == TY_REAL ) {
                    r1 = v1->Val.FloatVal;
                }
                else {
                    r1 = v1->Val.IntVal;
                }
                if( v2->Type == TY_REAL ) {
                    r2 = v2->Val.FloatVal;
                }
                else {
                    r2 = v2->Val.IntVal;
                }
                r = (r1 == r2);
            }
            else {
                r = (v1->Val.IntVal == v2->Val.IntVal);
            }
        }
        else {
            r = 0;
        }
    }
#endif
        if( r ) {
            *Ret = Ptr + 2*i + 2;
            return 0;
        }
    }
    *Ret = 0;
    return 0;
}


int SetItem( SegPtr Dict, Var Key, Var Val )
{
    Var
        *Ptr,
        *Found;
    int
        n, m;

    Ptr = VarPtr( Dict );

    if( !CAN_WRITE(Ptr[0].AccType) ) {
        return -E_INVALIDACCESS;
    }

    n = Damage( Dict );
    if( n < 0 ) return n;

    n = FindElem( Dict, Key, &Found );
    if( n < 0 ) return n;

    if( Found ) {
        if( IS_COMPOSITE(Found->Type) ) {
            n = DestroySeg( Found->Val.ArrVal );
            if( n < 0 ) return n;
        }
        if( IS_COMPOSITE(Key.Type) ) {
            n = DestroySeg( Key.Val.ArrVal );
            if( n < 0 ) return n;
        }
        *Found = Val;
        return 0;
    }

    n = Ptr[0].Val.IntVal;
    m = Ptr[0].NumElems;
    if( n >= m ) {
        return -E_DICTFULL;
    }
    Ptr[2*n+1] = Key;
    Ptr[2*n+2] = Val;
    Ptr[0].Val.IntVal = n + 1;
    return 0;
}


int SearchDicts( Var Key, Var *Ret )
{
    int
        i, n;
    Var
        *Res;

    for( i = DictStackSize - 1; i >= 0; i-- ) {
        n = FindElem( DictStack[i], Key, &Res );
        if( n < 0 )     return n;
        if( Res ) {
            *Ret = *Res;
            return i;
        }
    }
    return -E_UNDEFINED;
}


int PushDict( SegPtr Dict )
{
    if( DictStackSize >= DICTSTACKSIZE ) {
        return -E_DICTSTACKOVERFLOW;
    }
    DictStack[DictStackSize++] = Dict;
    return 0;
}


int PopDict( void )
{
    if( DictStackSize <= 2 ) {
        return -E_DICTSTACKUNDERFLOW;
    }
    DictStackSize--;
    return 0;
}

/*** EOF dict.c ***/
