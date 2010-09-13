#include "globals.h"

/*** Arithmetic operations ***/

/*ARGSUSED*/
int OpMul( int Op )
{
    Var
	Op1, Op2, Res;
    long
	LOp1, LOp2;
    float
	FOp1, FOp2;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( (Op1.Type == TY_INT) && (Op2.Type == TY_INT) ) {
	/* Check for arithmetic overflow */
	LOp2 = Op2.Val.IntVal;
	if( LOp2 ) {
	    LOp1 = Op1.Val.IntVal;
	    if( LOp1 < 0 )	LOp1 = -LOp1;
	    if( LOp2 < 0 )	LOp2 = -LOp2;
	    if( (2147483647 / LOp2) < LOp1 ) {
		goto DoFloats;
	    }
	}
	Res = Op1;
	Res.Val.IntVal *= Op2.Val.IntVal;
    }
    else if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
DoFloats :
	FOp1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
	FOp2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
	Res = FloatVar( FOp1 * FOp2 );
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT(Res);
}


/*ARGSUSED*/
int OpIDiv( int Op )
{
    Var
	Op1, Op2, Res;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( (Op1.Type != TY_INT) || (Op2.Type != TY_INT) ) {
	return -E_TYPECHECK;
    }
    else if( !Op2.Val.IntVal ) {
	return -E_RANGECHECK;
    }
    else {
	Res = Op1;
	Res.Val.IntVal /= Op2.Val.IntVal;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpMod( int Op )
{
    Var
	Op1, Op2, Res;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( (Op1.Type != TY_INT) || (Op2.Type != TY_INT) ) {
	return -E_TYPECHECK;
    }
    else {
	Res = Op1;
	Res.Val.IntVal %= Op2.Val.IntVal;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpDiv( int Op )
{
    Var
	Op1, Op2, Res;
    float
	FOp1, FOp2;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
	FOp1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
	FOp2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
	if( !FOp2 )	return -E_RANGECHECK;
	Res = FloatVar( FOp1 / FOp2 );
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpAdd( int Op )
{
    Var
	Op1, Op2, Res;
    float
	FOp1, FOp2;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( (Op1.Type == TY_INT) && (Op2.Type == TY_INT) ) {
	/* Check for arithmetic overflow */
	if( Op1.Val.IntVal < 0 ) {
	    if( Op2.Val.IntVal < 0 ) {
		if( (-2147483648 - Op2.Val.IntVal) > Op1.Val.IntVal ) {
		    goto DoFloats;
		}
	    }
	}
	else if( Op2.Val.IntVal > 0 ) {
	    if( (2147483647 - Op2.Val.IntVal) < Op1.Val.IntVal ) {
		goto DoFloats;
	    }
	}
	Res = Op1;
	Res.Val.IntVal += Op2.Val.IntVal;
    }
    else if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
DoFloats :
	FOp1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
	FOp2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
	Res = FloatVar( FOp1 + FOp2 );
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpSub( int Op )
{
    Var
	Op1, Op2, Res;
    float
	FOp1, FOp2;

    Op2 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    if( (Op1.Type == TY_INT) && (Op2.Type == TY_INT) ) {
	/* Check for arithmetic overflow */
	if( Op1.Val.IntVal < 0 ) {
	    if( Op2.Val.IntVal > 0 ) {
		if( (-2147483648 + Op2.Val.IntVal) > Op1.Val.IntVal ) {
		    goto DoFloats;
		}
	    }
	}
	else if( Op2.Val.IntVal < 0 ) {
	    if( (2147483647 + Op2.Val.IntVal) < Op1.Val.IntVal ) {
		goto DoFloats;
	    }
	}
	Res = Op1;
	Res.Val.IntVal -= Op2.Val.IntVal;
    }
    else if( IS_NUMERIC(Op1.Type) && IS_NUMERIC(Op2.Type) ) {
DoFloats :
	FOp1 = (Op1.Type == TY_INT) ? Op1.Val.IntVal : Op1.Val.FloatVal;
	FOp2 = (Op2.Type == TY_INT) ? Op2.Val.IntVal : Op2.Val.FloatVal;
	Res = FloatVar( FOp1 - FOp2 );
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpAbs( int Op )
{
    Var
	Op1;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type == TY_INT ) {
	if( Op1.Val.IntVal == -2147483648 ) {
	    Op1.Type = TY_REAL;
	    Op1.Val.FloatVal = 2147483648.0;
	}
	else if( Op1.Val.IntVal < 0 ) {
	    Op1.Val.IntVal = -Op1.Val.IntVal;
	}
    }
    else if( Op1.Type == TY_REAL ) {
	if( Op1.Val.FloatVal < 0 ) {
	    Op1.Val.FloatVal = -Op1.Val.FloatVal;
	}
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT( Op1 );
}


/*ARGSUSED*/
int OpNeg( int Op )
{
    Var
	Op1;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type == TY_INT ) {
	if( Op1.Val.IntVal == -2147483648 ) {
	    Op1.Type = TY_REAL;
	    Op1.Val.FloatVal = 2147483648.0;
	}
	else {
	    Op1.Val.IntVal = -Op1.Val.IntVal;
	}
    }
    else if( Op1.Type == TY_REAL ) {
	Op1.Val.FloatVal = -Op1.Val.FloatVal;
    }
    else {
	return -E_TYPECHECK;
    }
    RESULT( Op1 );
}

/*** EOF oparith.c ***/
