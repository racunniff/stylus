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

/*** Matrix operators ***/

/*ARGSUSED*/
int OpMatrix( int Op )
{
    Var
        *Ptr,
        Res;
    int
        i;

    Res.Type = TY_ARRAY;        Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = 6;
    i = CreateArray( 6, &Res.Val.ArrVal );
    if( i < 0 ) return i;

    Ptr = VarPtr( Res.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        Ptr[i].Type = TY_REAL;  Ptr[i].AccType = ACC_LITERAL | ACC_UNLIMITED;
        Ptr[i].NumElems = 0;    Ptr[i].Val.FloatVal = 0.0;
    }
    Ptr[0].Val.FloatVal = Ptr[3].Val.FloatVal = 1.0;

    return Push( Res );
}


/*ARGSUSED*/
int OpInitMatrix( int Op )
{
    CurrState.CTM[0] = CurrState.ICTM[0] = 1.0;
    CurrState.CTM[1] = CurrState.ICTM[1] = 0.0;
    CurrState.CTM[2] = CurrState.ICTM[2] = 0.0;
    CurrState.CTM[3] = CurrState.ICTM[3] = 1.0;
    CurrState.CTM[4] = CurrState.ICTM[4] = 0.0;
    CurrState.CTM[5] = CurrState.ICTM[5] = 0.0;
    CurrState.ICTM_Valid = 1;
    return 0;
}


/*ARGSUSED*/
int OpDefaultMatrix( int Op )
{
    int
        i, e;
    Var
        Mat,
        *Ptr;

    Mat = OpStack[--OpStackSize];
    if( Mat.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( Mat.NumElems < 6 )              return -E_RANGECHECK;
    if( !CAN_WRITE(Mat.AccType) )       return -E_INVALIDACCESS;

    e = Damage( Mat.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Mat.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( IS_COMPOSITE(Ptr[i].Type) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
    }

    Ptr[0] = FloatVar(1.0);
    Ptr[1] = FloatVar(0.0);
    Ptr[2] = FloatVar(0.0);
    Ptr[3] = FloatVar(1.0);
    Ptr[4] = FloatVar(0.0);
    Ptr[5] = FloatVar(0.0);

    RESULT( Mat );
}


/*ARGSUSED*/
int OpInvertMatrix( int Op )
{
    int
        i, e;
    Var
        Mat, Res,
        *Ptr;
    float
        M[6], IM[6];

    Res = OpStack[--OpStackSize];
    if( Res.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( Res.NumElems < 6 )              return -E_RANGECHECK;
    if( !CAN_WRITE(Res.AccType) )       return -E_INVALIDACCESS;

    Mat = OpStack[--OpStackSize];
    if( Mat.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( Mat.NumElems < 6 )              return -E_RANGECHECK;
    if( !CAN_READ(Mat.AccType) )        return -E_INVALIDACCESS;

    Ptr = VarPtr( Mat.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT ) {
            M[i] = Ptr[i].Val.IntVal;
        }
        else if( Ptr[i].Type == TY_REAL ) {
            M[i] = Ptr[i].Val.FloatVal;
        }
        else {
            return -E_TYPECHECK;
        }
    }

    e = Inverse( IM, M );
    if( e < 0 ) return e;

    e = Damage( Res.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Res.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( IS_COMPOSITE(Ptr[i].Type) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[i] = FloatVar( IM[i] );
    }

    RESULT( Res );
}


/*ARGSUSED*/
int OpCurrentMat( int Op )
{
    Var
        *Ptr, Mat;
    int
        i, e;

    Mat = OpStack[--OpStackSize];
    if( Mat.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( !CAN_WRITE(Mat.AccType) )       return -E_INVALIDACCESS;
    if( Mat.NumElems < 6 )              return -E_RANGECHECK;

    e = Damage( Mat.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Mat.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( IS_COMPOSITE(Ptr[i].Type) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[i] = FloatVar( CurrState.CTM[i] );
    }

    RESULT(Mat);
}


/*ARGSUSED*/
int OpSetMatrix( int Op )
{
    Var
        *Ptr,
        Mat;
    int
        i;

    Mat = OpStack[--OpStackSize];
    if( Mat.Type != TY_ARRAY )  return -E_TYPECHECK;
    if( Mat.NumElems < 6 )      return -E_RANGECHECK;
    if( !CAN_READ(Mat.AccType) )        return -E_INVALIDACCESS;

    Ptr = VarPtr( Mat.Val.ArrVal );

    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT ) {
            CurrState.CTM[i] = Ptr[i].Val.IntVal;
        }
        else if( Ptr[i].Type == TY_REAL ) {
            CurrState.CTM[i] = Ptr[i].Val.FloatVal;
        }
        else {
            return -E_TYPECHECK;
        }
    }

    CurrState.ICTM_Valid = Inverse( CurrState.ICTM, CurrState.CTM ) >= 0;
    return DestroySeg( Mat.Val.ArrVal );
}


int OpTranslate( int Op )
{
    Var
        VX, VY, Mat, *Ptr;
    int
        i, e, MatFound;
    static float
        TM[6];

    VY = OpStack[--OpStackSize];
    if( VY.Type == TY_ARRAY ) {
        Mat = VY;
        if( Mat.NumElems < 6 )          return -E_RANGECHECK;
        if( !CAN_WRITE(Mat.AccType) )   return -E_INVALIDACCESS;
        if( OpStackSize < 2 )           return -E_STACKUNDERFLOW;
        VY = OpStack[--OpStackSize];
        if( Op != OP_ROTATE ) {
            VX = OpStack[--OpStackSize];
        }
        Ptr = VarPtr( Mat.Val.ArrVal );
        MatFound = 1;
    }
    else {
        if( Op!= OP_ROTATE ) {
            VX = OpStack[--OpStackSize];
        }
        MatFound = 0;
    }

    switch( Op ) {
    case OP_TRANSLATE :
        if( VX.Type == TY_INT )         TM[4] = VX.Val.IntVal;
        else if( VX.Type == TY_REAL )   TM[4] = VX.Val.FloatVal;
        else                            return -E_TYPECHECK;
        if( VY.Type == TY_INT )         TM[5] = VY.Val.IntVal;
        else if( VY.Type == TY_REAL )   TM[5] = VY.Val.FloatVal;
        else                            return -E_TYPECHECK;
        TM[0] = TM[3] = 1.0;
        TM[1] = TM[2] = 0.0;
        break;
    case OP_SCALE :
        if( VX.Type == TY_INT )         TM[0] = VX.Val.IntVal;
        else if( VX.Type == TY_REAL )   TM[0] = VX.Val.FloatVal;
        else                            return -E_TYPECHECK;
        if( VY.Type == TY_INT )         TM[3] = VY.Val.IntVal;
        else if( VY.Type == TY_REAL )   TM[3] = VY.Val.FloatVal;
        else                            return -E_TYPECHECK;
        TM[1] = TM[2] = TM[4] = TM[5] = 0.0;
        break;
    case OP_ROTATE :
        if( VY.Type == TY_INT )         VY.Val.FloatVal = VY.Val.IntVal;
        else if( VY.Type != TY_REAL )   return -E_TYPECHECK;
        VY.Val.FloatVal *= PI;
        VY.Val.FloatVal /= 180.0;
        VX.Val.FloatVal = cos( VY.Val.FloatVal );
        VY.Val.FloatVal = sin( VY.Val.FloatVal );
        TM[0] =  VX.Val.FloatVal;
        TM[1] =  VY.Val.FloatVal;
        TM[2] = -VY.Val.FloatVal;
        TM[3] =  VX.Val.FloatVal;
        TM[4] = TM[5] = 0.0;
        break;
    }

    if( MatFound ) {
        e = Damage( Mat.Val.ArrVal );
        if( e < 0 )     return e;

        for( i = 0; i < 6; i++ ) {
            if( IS_COMPOSITE(Ptr[i].Type) ) {
                e = DestroySeg( Ptr[i].Val.ArrVal );
                if( e < 0 )     return e;
            }
            Ptr[i] = FloatVar( TM[i] );
        }
        RESULT( Mat );
    }
    else {
        MatMult( CurrState.CTM, TM, CurrState.CTM );
        CurrState.ICTM_Valid = Inverse( CurrState.ICTM, CurrState.CTM ) >= 0;
        return 0;
    }
}


/*ARGSUSED*/
int OpConcat( int Op )
{
    Var
        *Ptr, Mat;
    static float
        M[6];
    int
        i;

    Mat = OpStack[--OpStackSize];
    if( Mat.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( !CAN_READ(Mat.AccType) )        return -E_INVALIDACCESS;
    if( Mat.NumElems < 6 )              return -E_RANGECHECK;

    Ptr = VarPtr( Mat.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT )
            M[i] = Ptr[i].Val.IntVal;
        else if( Ptr[i].Type == TY_REAL )
            M[i] = Ptr[i].Val.FloatVal;
        else
            return -E_TYPECHECK;
    }

    MatMult( CurrState.CTM, M, CurrState.CTM );
    CurrState.ICTM_Valid = Inverse( CurrState.ICTM, CurrState.CTM ) >= 0;
    return 0;
}


/*ARGSUSED*/
int OpConcatMat( int Op )
{
    Var
        *Ptr, Mat1, Mat2, Mat3;
    static float
        M1[6], M2[6];
    int
        i, e;

    Mat3 = OpStack[--OpStackSize];
    Mat2 = OpStack[--OpStackSize];
    Mat1 = OpStack[--OpStackSize];
    if( Mat1.Type != TY_ARRAY )         return -E_TYPECHECK;
    if( !CAN_READ(Mat1.AccType) )       return -E_INVALIDACCESS;
    if( Mat1.NumElems < 6 )             return -E_RANGECHECK;

    if( Mat2.Type != TY_ARRAY )         return -E_TYPECHECK;
    if( !CAN_READ(Mat2.AccType) )       return -E_INVALIDACCESS;
    if( Mat2.NumElems < 6 )             return -E_RANGECHECK;

    if( Mat3.Type != TY_ARRAY )         return -E_TYPECHECK;
    if( !CAN_WRITE(Mat3.AccType) )      return -E_INVALIDACCESS;
    if( Mat3.NumElems < 6 )             return -E_RANGECHECK;

    Ptr = VarPtr( Mat1.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT )
            M1[i] = Ptr[i].Val.IntVal;
        else if( Ptr[i].Type == TY_REAL )
            M1[i] = Ptr[i].Val.FloatVal;
        else
            return -E_TYPECHECK;
    }

    Ptr = VarPtr( Mat2.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT )
            M2[i] = Ptr[i].Val.IntVal;
        else if( Ptr[i].Type == TY_REAL )
            M2[i] = Ptr[i].Val.FloatVal;
        else
            return -E_TYPECHECK;
    }

    MatMult( M2, M1, M2 );

    e = Damage( Mat3.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Mat3.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( IS_COMPOSITE(Ptr[i].Type) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[i] = FloatVar( M2[i] );
    }

    RESULT(Mat3);
}


int OpXForm( int Op )
{
    int
        i, e;
    Var
        VX, VY, Mat, *Ptr;
    float
        RX, RY, ZX, ZY, *M;
    static float
        UM[6], IUM[6];

    Mat = OpStack[--OpStackSize];
    if( Mat.Type == TY_ARRAY ) {
        if( OpStackSize < 2 )   return -E_STACKUNDERFLOW;
        VY = OpStack[--OpStackSize];
        VX = OpStack[--OpStackSize];

        if( Mat.NumElems < 6 )  return -E_TYPECHECK;
        Ptr = VarPtr( Mat.Val.ArrVal );
        for( i = 0; i < 6; i++ ) {
            if( !IS_NUMERIC(Ptr[i].Type) )      return -E_TYPECHECK;
            if( Ptr[i].Type == TY_INT )         UM[i] = Ptr[i].Val.IntVal;
            else                                UM[i] = Ptr[i].Val.FloatVal;
        }

        e = DestroySeg( Mat.Val.ArrVal );
        if( e < 0 )     return e;

        M = UM;
    }
    else {
        VY = Mat;
        VX = OpStack[--OpStackSize];
        M = CurrState.CTM;
    }

    if( !IS_NUMERIC(VX.Type) || !IS_NUMERIC(VY.Type) )  return -E_TYPECHECK;

    if( VX.Type == TY_INT )     RX = VX.Val.IntVal;
    else                        RX = VX.Val.FloatVal;
    if( VY.Type == TY_INT )     RY = VY.Val.IntVal;
    else                        RY = VY.Val.FloatVal;

    switch( Op ) {
    case OP_TRANSFORM :
        Transform( &RX, &RY, M );
        break;
    case OP_ITRANSFORM :
        i = Inverse( IUM, M );
        if( i < 0 )     return i;
        Transform( &RX, &RY, IUM );
        break;
    case OP_DTRANSFORM :
        ZX = ZY = 0.0;
        Transform( &RX, &RY, M );
        Transform( &ZX, &ZY, M );
        RX -= ZX;       RY -= ZY;
        break;
    case OP_IDTRANSFORM :
        i = Inverse( IUM, M );
        if( i < 0 )     return i;
        ZX = ZY = 0.0;
        Transform( &RX, &RY, IUM );
        Transform( &ZX, &ZY, IUM );
        RX -= ZX;       RY -= ZY;
        break;
    }

    VX.Type = VY.Type = TY_REAL;
    VX.Val.FloatVal = RX;       VY.Val.FloatVal = RY;

    OpStack[OpStackSize++] = VX;
    RESULT(VY);
}



int OpIdmatrix( int Op )
{
    Var *Ptr, Mat;
    int i, e;


    Mat = OpStack[--OpStackSize];

    if( Mat.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( !CAN_WRITE(Mat.AccType) )       return -E_INVALIDACCESS;
    if( Mat.NumElems < 6 )              return -E_RANGECHECK;

    e = Damage( Mat.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Mat.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( IS_COMPOSITE(Ptr[i].Type) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[i] = FloatVar( 0.0 );
    }
    Ptr[0].Val.FloatVal = Ptr[3].Val.FloatVal = 1.0;

    RESULT(Mat);
}



/*** EOF opmatrix.c ***/
