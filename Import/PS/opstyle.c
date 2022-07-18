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

/*** Style and misc graphics operators ***/

/*ARGSUSED*/
int OpGSave( int Op )
{
    return DoGSave();
}


/*ARGSUSED*/
int OpGRestore( int Op )
{
    return DoGRestore();
}


/*ARGSUSED*/
int OpInitGraphics( int Op )
{
    DoInitGraphics();
    return 0;
}


int OpSetStyle( int Op )
{
    Var
        *Ptr, Arg1, Arg2, Arg3, Arg4;
    float
        R, G, B;
    int
        i;

    Arg1 = OpStack[--OpStackSize];
    if( OpTable[Op].NumArgs > 1 )       Arg2 = OpStack[--OpStackSize];
    if( OpTable[Op].NumArgs > 2 )       Arg3 = OpStack[--OpStackSize];
    if( OpTable[Op].NumArgs > 3 )       Arg4 = OpStack[--OpStackSize];

    /* Check args */
    switch( Op ) {
    case OP_SETLINEWIDTH :
    case OP_SETGRAY :
        if( !IS_NUMERIC(Arg1.Type) )    return -E_TYPECHECK;
        if( Arg1.Type == TY_INT )       Arg1.Val.FloatVal = Arg1.Val.IntVal;
        break;
    case OP_SETLINEJOIN :
        if( (Arg1.Type != TY_INT) )     return -E_TYPECHECK;
        break;
    case OP_SETDASH :
        if( !IS_NUMERIC(Arg1.Type) || (Arg2.Type != TY_ARRAY) )
            return -E_TYPECHECK;
        if( Arg2.NumElems > MAXDASH )   return -E_LIMITCHECK;
        break;
    case OP_SETHSBCOLOR :
    case OP_SETRGBCOLOR :
        if( !IS_NUMERIC(Arg1.Type) )    return -E_TYPECHECK;
        if( !IS_NUMERIC(Arg2.Type) )    return -E_TYPECHECK;
        if( !IS_NUMERIC(Arg3.Type) )    return -E_TYPECHECK;
        if( Arg1.Type == TY_INT )       Arg1.Val.FloatVal = Arg1.Val.IntVal;
        if( Arg2.Type == TY_INT )       Arg2.Val.FloatVal = Arg2.Val.IntVal;
        if( Arg3.Type == TY_INT )       Arg3.Val.FloatVal = Arg3.Val.IntVal;
        break;
    case OP_SETCMYKCOLOR :
        if( !IS_NUMERIC(Arg1.Type) )    return -E_TYPECHECK;
        if( !IS_NUMERIC(Arg2.Type) )    return -E_TYPECHECK;
        if( !IS_NUMERIC(Arg3.Type) )    return -E_TYPECHECK;
        if( !IS_NUMERIC(Arg4.Type) )    return -E_TYPECHECK;
        if( Arg1.Type == TY_INT )       Arg1.Val.FloatVal = Arg1.Val.IntVal;
        if( Arg2.Type == TY_INT )       Arg2.Val.FloatVal = Arg2.Val.IntVal;
        if( Arg3.Type == TY_INT )       Arg3.Val.FloatVal = Arg3.Val.IntVal;
        if( Arg4.Type == TY_INT )       Arg4.Val.FloatVal = Arg4.Val.IntVal;
        break;
    }

    /* Perform actions */
    switch( Op ) {
    case OP_SETLINEWIDTH :
        CurrState.LineWidth = Arg1.Val.FloatVal;
        break;
    case OP_SETGRAY :
        CurrState.CC = CurrState.CM = CurrState.CY = 0.0;
        CurrState.CK = 1.0 - Arg1.Val.FloatVal;
        break;
    case OP_SETLINEJOIN :
        if( (Arg1.Type != TY_INT) )     return -E_TYPECHECK;
        CurrState.LineJoin = (short)Arg1.Val.IntVal;
        break;
    case OP_SETDASH :
        Ptr = VarPtr( Arg2.Val.ArrVal );

        CurrState.NumDash = Arg2.NumElems;
        for( i = 0; i < (int)Arg2.NumElems; i++ ) {
            if( Ptr[i].Type == TY_INT ) {
                CurrState.Dash[i] = Ptr[i].Val.IntVal;
            }
            else if( Ptr[i].Type == TY_REAL ) {
                CurrState.Dash[i] = Ptr[i].Val.FloatVal;
            }
            else {
                return -E_TYPECHECK;
            }
        }
        break;
    case OP_SETHSBCOLOR :
        HSLtoRGB(       (double)Arg3.Val.FloatVal,
                        (double)Arg2.Val.FloatVal,
                        (double)Arg1.Val.FloatVal,
                        &R, &G, &B );
        RGBtoCMYK( R, G, B,
                        &CurrState.CC, &CurrState.CM,
                        &CurrState.CY, &CurrState.CK );
        break;
    case OP_SETRGBCOLOR :
        RGBtoCMYK( Arg3.Val.FloatVal, Arg2.Val.FloatVal, Arg1.Val.FloatVal,
                        &CurrState.CC, &CurrState.CM,
                        &CurrState.CY, &CurrState.CK );
        break;
    case OP_SETCMYKCOLOR :
        CurrState.CC = Arg4.Val.FloatVal;
        CurrState.CM = Arg3.Val.FloatVal;
        CurrState.CY = Arg2.Val.FloatVal;
        CurrState.CK = Arg1.Val.FloatVal;
        break;
    }

    return 0;
}


int OpGetStyle( int Op )
{
    float
        R, G, B,
        H, S, L;
    Var
        *Ptr, Res;
    int
        i, e;

    switch( Op ) {
    case OP_CURRENTLINEWIDTH :
        return Push( FloatVar( CurrState.LineWidth ) );

    case OP_CURRENTGRAY :
        CMYKtoRGB( CurrState.CC, CurrState.CM, CurrState.CY, CurrState.CK,
                        &R, &G, &B );
        return Push( FloatVar( 0.30*R+0.59*G+0.11*B ) );

    case OP_CURRENTLINEJOIN :
        return Push( IntVar( CurrState.LineJoin ) );

    case OP_CURRENTDASH :
        Res.Type = TY_ARRAY;    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
        Res.NumElems = CurrState.NumDash;
        e = CreateArray( Res.NumElems, &Res.Val.ArrVal );
        if( e < 0 )     return e;

        Ptr = VarPtr( Res.Val.ArrVal );
        for( i = 0; i < (int)Res.NumElems; i++ ) {
            Ptr[i] = FloatVar( CurrState.Dash[i] );
        }
        e = Push( Res );
        if( e < 0 )     return e;
        return Push( FloatVar( 0.0 ) );

    case OP_CURRENTRGBCOLOR :
        CMYKtoRGB( CurrState.CC, CurrState.CM, CurrState.CY, CurrState.CK,
                        &R, &G, &B );
        e = Push( FloatVar( R ) );      if( e < 0 )     return e;
        e = Push( FloatVar( G ) );      if( e < 0 )     return e;
        return Push( FloatVar( B ) );

    case OP_CURRENTHSBCOLOR :
        CMYKtoRGB( CurrState.CC, CurrState.CM, CurrState.CY, CurrState.CK,
                        &R, &G, &B );
        RGBtoHSL( R, G, B, &H, &S, &L );
        e = Push( FloatVar( H ) );      if( e < 0 )     return e;
        e = Push( FloatVar( S ) );      if( e < 0 )     return e;
        return Push( FloatVar( L ) );

    case OP_CURRENTCMYKCOLOR :
        e = Push( FloatVar(CurrState.CC) );     if( e < 0 )     return e;
        e = Push( FloatVar(CurrState.CM) );     if( e < 0 )     return e;
        e = Push( FloatVar(CurrState.CY) );     if( e < 0 )     return e;
        return Push( FloatVar(CurrState.CK) );
    }
    return 0;
}


/*** EOF opstyle.c ***/
