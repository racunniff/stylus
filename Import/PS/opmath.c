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

/*** Other math operations ***/

/*ARGSUSED*/
int OpCeil( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_REAL ) {
        Op1.Val.FloatVal = ceil( Op1.Val.FloatVal );
    }
    else if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpFloor( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_REAL ) {
        Op1.Val.FloatVal = floor( Op1.Val.FloatVal );
    }
    else if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpRound( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_REAL ) {
        Op1.Val.FloatVal = floor( 0.5 + Op1.Val.FloatVal );
    }
    else if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpTrunc( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_REAL ) {
        if( Op1.Val.FloatVal < 0.0 ) {
            Op1.Val.FloatVal = floor( Op1.Val.FloatVal );
        }
        else {
            Op1.Val.FloatVal = ceil( Op1.Val.FloatVal );
        }
    }
    else if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpSqrt( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }

    if( Op1.Type == TY_REAL ) {
        if( Op1.Val.FloatVal < 0 ) {
            return -E_RANGECHECK;
        }
        else {
            Op1.Val.FloatVal = sqrt( Op1.Val.FloatVal );
            RESULT( Op1 );
        }
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpAtan( int Op )
{
    Var
        Op1, Op2;

    Op1 = OpStack[ --OpStackSize ];
    Op2 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }
    if( Op2.Type == TY_INT ) {
        Op2.Val.FloatVal = Op2.Val.IntVal;
        Op2.Type = TY_REAL;
    }

    if( (Op1.Type == TY_REAL) && (Op2.Type == TY_REAL) ) {
        if( (Op1.Val.FloatVal == 0.0) && (Op2.Val.FloatVal == 0.0) ) {
            return -E_RANGECHECK;
        }
        else {
            Op1.Val.FloatVal =
                180 * atan2( Op2.Val.FloatVal, Op1.Val.FloatVal ) / PI;
            if( Op1.Val.FloatVal < 0 )  Op1.Val.FloatVal += 360.0;
            RESULT( Op1 );
        }
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpCos( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }

    if( Op1.Type == TY_REAL ) {
        Op1.Val.FloatVal = cos( PI*Op1.Val.FloatVal/180.0 );
        RESULT( Op1 );
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpSin( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }

    if( Op1.Type == TY_REAL ) {
        Op1.Val.FloatVal = sin( PI*Op1.Val.FloatVal/180.0 );
        RESULT( Op1 );
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpExp( int Op )
{
    Var
        Op1, Op2;

    Op1 = OpStack[ --OpStackSize ];     /* Exponent */
    Op2 = OpStack[ --OpStackSize ];     /* Base */
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }
    if( Op2.Type == TY_INT ) {
        Op2.Val.FloatVal = Op2.Val.IntVal;
        Op2.Type = TY_REAL;
    }

    if( (Op1.Type == TY_REAL) && (Op2.Type == TY_REAL) ) {
        if( Op2.Val.FloatVal < 0.0 ) {
            if( Op1.Val.FloatVal != floor( Op1.Val.FloatVal ) ) {
                return -E_RANGECHECK;
            }
        }
        Op1.Val.FloatVal = pow( Op2.Val.FloatVal, Op1.Val.FloatVal );
        RESULT( Op1 );
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpLn( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }

    if( Op1.Type == TY_REAL ) {
        if( Op1.Val.FloatVal < 0.0 ) {
            return -E_RANGECHECK;
        }
        else {
            Op1.Val.FloatVal = log( Op1.Val.FloatVal );
            RESULT( Op1 );
        }
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpLog( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        Op1.Val.FloatVal = Op1.Val.IntVal;
        Op1.Type = TY_REAL;
    }

    if( Op1.Type == TY_REAL ) {
        if( Op1.Val.FloatVal < 0.0 ) {
            return -E_RANGECHECK;
        }
        else {
            Op1.Val.FloatVal = log10( Op1.Val.FloatVal );
            RESULT( Op1 );
        }
    }
    else {
        return -E_TYPECHECK;
    }
}


#define RAND_FACT       59546842

static long
    RandSeed;

/*ARGSUSED*/
int OpRand( int Op )
{
    if( RandSeed & 1 ) {
        RandSeed = (1103527590 + (RandSeed/2) * RAND_FACT) & 0x7FFFFFFF;
    }
    else {
        RandSeed = (12345 + (RandSeed/2) * RAND_FACT) & 0x7FFFFFFF;
    }

    RESULT( IntVar( RandSeed ) );
}


/*ARGSUSED*/
int OpSRand( int Op )
{
    Var
        Op1;

    Op1 = OpStack[ --OpStackSize ];
    if( Op1.Type == TY_INT ) {
        RandSeed = Op1.Val.IntVal & 0x7FFFFFFF;
        return 0;
    }
    else {
        return -E_TYPECHECK;
    }
}


/*ARGSUSED*/
int OpRRand( int Op )
{
    RESULT( IntVar( RandSeed ) );
}


/*** EOF opmath.c ***/
