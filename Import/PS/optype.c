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

#define Chr(x)          ((x < 10) ? ((char)x+'0') : ((char)(x-10)+'A'))

/*** Type, attribute, and conversion operators ***/

/* Protos */
static int GetFloat (char *str, int len, float *fvalue);
static int GetInt( char *str, int len, long *lvalue );
static int StrToHex( char *str, long *lvalue );
static int HexToStr( long orig_value, long base, char *str, int len );

/*ARGSUSED*/
int OpType( int Op )
{
    static char
        *ArrayType,
        *BooleanType,
        *DictType,
        *FileType,
        *FontType,
        *IntegerType,
        *MarkType,
        *NameType,
        *NullType,
        *OperatorType,
        *RealType,
        *SaveType,
        *StringType;
    static int
        Init;
    int
        e;
    static Var
        Res = { TY_NAME, ACC_UNLIMITED, 0 };    /* Note: executable */
    Var
        TypeVar;

    if( !Init ) {
        e = StaticName( "arraytype",    &ArrayType );
        if( e < 0 )     return e;
        e = StaticName( "booleantype",  &BooleanType );
        if( e < 0 )     return e;
        e = StaticName( "dicttype",     &DictType );
        if( e < 0 )     return e;
        e = StaticName( "filetype",     &FileType );
        if( e < 0 )     return e;
        e = StaticName( "fonttype",     &FontType );
        if( e < 0 )     return e;
        e = StaticName( "integertype",  &IntegerType );
        if( e < 0 )     return e;
        e = StaticName( "marktype",     &MarkType );
        if( e < 0 )     return e;
        e = StaticName( "nametype",     &NameType );
        if( e < 0 )     return e;
        e = StaticName( "nulltype",     &NullType );
        if( e < 0 )     return e;
        e = StaticName( "operatortype", &OperatorType );
        if( e < 0 )     return e;
        e = StaticName( "realtype",     &RealType );
        if( e < 0 )     return e;
        e = StaticName( "savetype",     &SaveType );
        if( e < 0 )     return e;
        e = StaticName( "stringtype",   &StringType );
        if( e < 0 )     return e;
        Init = 1;
    }

    TypeVar = OpStack[--OpStackSize];
    switch( TypeVar.Type ) {
    case TY_NULL :      Res.Val.NameVal = NullType;     break;
    case TY_INT :       Res.Val.NameVal = IntegerType;  break;
    case TY_REAL :      Res.Val.NameVal = RealType;     break;
    case TY_BOOL :      Res.Val.NameVal = BooleanType;  break;
    case TY_NAME :      Res.Val.NameVal = NameType;     break;
    case TY_OP :        Res.Val.NameVal = OperatorType; break;
    case TY_FILE :      Res.Val.NameVal = FileType;     break;
    case TY_MARK :      Res.Val.NameVal = MarkType;     break;
    case TY_SAVE :      Res.Val.NameVal = SaveType;     break;
    case TY_FONT :      Res.Val.NameVal = FontType;     break;
    case TY_ARRAY :     Res.Val.NameVal = ArrayType;    break;
    case TY_STRING :    Res.Val.NameVal = StringType;   break;
    case TY_DICT :      Res.Val.NameVal = DictType;     break;
    }

    if( IS_COMPOSITE( TypeVar.Type ) ) {
        e = DestroySeg( TypeVar.Val.ArrVal );
        if( e < 0 )     return e;
    }
    RESULT(Res);
}


int OpXcheck( int Op )
{
    Var
        Op1, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];

    if (Op1.AccType & ACC_LITERAL)
        Res.Val.IntVal = 0;
    else
        Res.Val.IntVal = 1;

    if( IS_COMPOSITE (Op1.Type) ) {
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
    }

    Res.Type = TY_BOOL;
    Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
    Res.NumElems = 0;

    RESULT(Res);
}


int OpCheck( int Op )
{
    Var
        Op1, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];

    if( !IS_COMPOSITE (Op1.Type) )      return -E_TYPECHECK;

    switch (Op) {
    case OP_RCHECK:
        if( CAN_READ (Op1.AccType) )
            Res.Val.IntVal = 1;
        else
            Res.Val.IntVal = 0;
        break;

    case OP_WCHECK:
        if( CAN_WRITE (Op1.AccType) )
            Res.Val.IntVal = 1;
        else
            Res.Val.IntVal = 0;
        break;
    }

    e = DestroySeg( Op1.Val.ArrVal );
    if( e < 0 ) return e;

    Res.Type = TY_BOOL;
    Res.AccType = ACC_UNLIMITED|ACC_LITERAL;
    Res.NumElems = 0;

    RESULT(Res);
}


int OpOnly (int Op)
{
    Var
        Op1, *Ptr;
    unsigned
        int flag;

    Op1 = OpStack[--OpStackSize];

    if( !IS_COMPOSITE (Op1.Type) )
        return -E_TYPECHECK;


    if( Op == OP_READONLY ) {
        if( Op1.AccType <= ACC_EXONLY )         /* Can't increase level */
            return -E_INVALIDACCESS;
        flag = ACC_READONLY;
    }
    else if( Op == OP_EXECUTEONLY ) {
        if( Op1.AccType == ACC_NONE )           /* Can't increase level */
            return -E_INVALIDACCESS;
        flag = ACC_EXONLY;
    }
    else if( Op == OP_NOACCESS ) {
        flag = ACC_NONE;
    }

    Op1.AccType = (Op1.AccType & ~ACC_MASK) | flag;

    if( Op1.Type == TY_DICT ) {
        Damage( Op1.Val.ArrVal );
        Ptr = VarPtr( Op1.Val.ArrVal );
        Ptr[0].AccType &= ~ACC_MASK;
        Ptr[0].AccType |= Op1.AccType & flag;
    }

    RESULT(Op1);
}


int OpCvi( int Op )
{
    Var
        Op1;
    long
        lvalue;
    float
        fvalue;
    char
        *cptr;
    int
        e;

    Op1 = OpStack[--OpStackSize];

    switch( Op1.Type ) {
    case TY_INT :
        RESULT (Op1);

    case TY_REAL :
        /* Check to make sure number isn't too big or small */
        if(     (Op1.Val.FloatVal < -2147483648.0 ) ||
                (Op1.Val.FloatVal > 2147483648.0) )
            return -E_RANGECHECK;

        lvalue = (long)Op1.Val.FloatVal;
        RESULT(IntVar(lvalue));

    case TY_STRING :
        if( !CAN_READ(Op1.AccType) )
            return -E_INVALIDACCESS;

        cptr = StrPtr (Op1.Val.ArrVal);
        switch( TypeOf( cptr, Op1.NumElems ) ) {
        case TY_INT:
            e = GetInt( cptr, Op1.NumElems, &lvalue );
            if (e < 0)  return e;
            break;

        case TY_REAL:
            e = GetFloat( cptr, Op1.NumElems, &fvalue );
            if( e < 0 ) return e;
            if( (fvalue < -2147483648.0) || (fvalue > 2147483648.0) )
                return -E_RANGECHECK;
            lvalue = (long)fvalue;
            break;

        case TY_HEX:
            e = StrToHex( cptr, &lvalue );
            if( e < 0 ) return e;
            break;

        default:
            return -E_SYNTAXERROR;
        }

        e = DestroySeg( Op1.Val.ArrVal );
        if (e < 0)      return e;

        RESULT(IntVar (lvalue));

    default :
        return -E_TYPECHECK;
    }
}


int OpCvlit( int Op )
{
    Var
        Op1;

    Op1 = OpStack[--OpStackSize];
    Op1.AccType |= ACC_LITERAL;
    RESULT( Op1 );
}


int OpCvn( int Op )
{
    Var
        Op1, Res;
    char
        *cptr;
    int
        e;

    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;

    if( !CAN_READ(Op1.AccType) )
        return -E_INVALIDACCESS;

    Res.Type = TY_NAME;
    Res.AccType = ACC_UNLIMITED;
    if( Op1.AccType & ACC_LITERAL )
        Res.AccType |= ACC_LITERAL;

    cptr = StrPtr( Op1.Val.ArrVal );
    e = AddName( cptr, &Res.Val.NameVal );
    if( e < 0 ) return e;

    RESULT(Res);
}


int OpCvr( int Op )
{
    Var
        Op1;
    float
        fvalue;
    long
        lvalue;
    char
        *cptr;
    int
        e;

    Op1 = OpStack[--OpStackSize];

    switch( Op1.Type ) {
    case TY_REAL :
        RESULT (Op1);

    case TY_INT :
        fvalue = (float)Op1.Val.IntVal;
        RESULT(FloatVar( fvalue ));

    case TY_STRING :
        if( !CAN_READ (Op1.AccType) )
            return -E_INVALIDACCESS;
        cptr = StrPtr( Op1.Val.ArrVal );

        switch( TypeOf( cptr, Op1.NumElems ) ) {
        case TY_INT :
            e = GetInt( cptr, Op1.NumElems, &lvalue );
            if( e < 0 ) return e;
            fvalue = (float) lvalue;
            break;

        case TY_REAL :
            e = GetFloat( cptr, Op1.NumElems, &fvalue );
            if( e < 0 ) return e;
            break;

        case TY_HEX :
            e = StrToHex( cptr, &lvalue );
            if( e < 0 ) return e;
            fvalue = (float)lvalue;
            break;

        default :
            return -E_SYNTAXERROR;
        }

        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;

        RESULT(FloatVar(fvalue));

    default :
        return -E_TYPECHECK;
    }
}


int OpCvrs (int Op)
{
    Var
        Op0, Op1, Op2, Res;
    long
        lvalue, base;
    char
        *str;
    int
        e, len;

    Op0 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op0.Type != TY_STRING )
        return -E_TYPECHECK;

    if(!CAN_WRITE(Op0.AccType))
        return -E_INVALIDACCESS;

    str = StrPtr (Op0.Val.ArrVal);
    e = Damage( Op0.Val.ArrVal );
    if( e < 0 ) return e;

    if( Op1.Type != TY_INT )
        return -E_TYPECHECK;

    base = Op1.Val.IntVal;

    /* Checks to see if the number is real and converts it */
    if( Op2.Type == TY_REAL )
        lvalue = (long) Op2.Val.FloatVal;
    else if( Op2.Type == TY_INT )
        lvalue = Op2.Val.IntVal;
    else
        return -E_TYPECHECK;

    /* Try to convert it to hex string */
    e = HexToStr( lvalue, base, str, Op0.NumElems );
    if( e < 0 ) return e;
    len = e;

    Res.Type = TY_STRING;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = len;
    Res.Val.ArrVal = Op0.Val.ArrVal;

    RESULT( Res );
}





int OpCvs( int Op )
{
    Var
        Op0, Op1;
    char
        *str1, *str2;
    int
        i, e, len;

    Op0 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];

    if( Op0.Type != TY_STRING )
        return -E_TYPECHECK;

    if( !CAN_WRITE(Op0.AccType) )
        return -E_INVALIDACCESS;

    len = PrintName( Op1, &str1 );

    if( len > Op0.NumElems )
        return -E_RANGECHECK;

    /* Put the resulting substring in the string */
    Op0.NumElems = len;
    e = Damage( Op0.Val.ArrVal );
    if( e < 0 ) return e;

    str2 = StrPtr( Op0.Val.ArrVal );
    for( i = 0; i < len; i++ ) {
        str2[i] = str1[i];
    }

    if( IS_COMPOSITE(Op1.Type) ) {
        e = DestroySeg( Op1.Val.ArrVal );
        if( e < 0 )     return e;
    }

    RESULT(Op0);
}


int OpCvx (int Op)
{
    Var
        Op1;

    Op1 = OpStack[--OpStackSize];

    Op1.AccType &= ACC_MASK;    /* i.e. turn off literal bit */

    RESULT( Op1 );
}


/* Gets a real number from a string */
static int GetFloat (char *str, int len, float *fvalue)
{
    char *buffer;


    /* Creates a null-terminated version of the string */
    buffer = malloc( len + 1 );
    if( !buffer )       return -E_VMERROR;

    memcpy( buffer, str, len );
    buffer[len] = 0;

    *fvalue = atof( buffer );

    free( buffer );
    return 0;
}


/* Gets a long integer from a string */
static int GetInt( char *str, int len, long *lvalue )
{
    char *buffer;

    /* Creates a null-terminated version of the string */
    buffer = malloc( len+1 );
    if( !buffer )       return -E_VMERROR;

    memcpy( buffer, str, len );
    buffer[len] = 0;

    *lvalue = atol( buffer );

    free( buffer );
    return 0;
}


/* Converts a hex string to long integer */
static int StrToHex( char *str, long *lvalue )
{
    long
        base, val, curr;
    char
        *cptr;

    /* Skips any leading spaces */
    while( isspace( *str ) )
        str++;

    /* Extracts the base */
    cptr = strchr( str, '#' );
    *(cptr++) = 0;
    base = atol( str );

    if( (base < 2) || (base > 36) )
        return -E_SYNTAXERROR;

    /* Skips any leading zeroes */
    while( *cptr == '0' )
        cptr++;

    for( val = 0; *cptr ; cptr++ ) {
        if( isdigit(*cptr) )
            curr = *cptr - '0';
        else if( isalpha (*cptr) )
            curr = 9 + tolower(*cptr) - 'a';
        else
            return -E_SYNTAXERROR;

        if( curr >= base )
            return -E_SYNTAXERROR;

        val = (base * val) + curr;
    }

    *lvalue = val;
    return 0;
}



/* Converts an integer and radix to string */
static int HexToStr( long orig_value, long base, char *str, int len )
{
    long
        val, remainder;
    int
        digit_count, x;
    char
        *buffer;

    if( len <= 0 )
        return -E_RANGECHECK;

    if( (base < 2) || (base > 36) )
        return -E_SYNTAXERROR;

    buffer = malloc( len + 1 );
    if( !buffer )       return -E_VMERROR;

    *buffer = 0;
    val = orig_value;
    digit_count = 0;

    do {
        /* If the string is too small to hold value... */
        if( digit_count == len ) {
            free (buffer);
            return -E_RANGECHECK;
        }

        remainder = val % base;
        val = val / base;

        buffer[digit_count] = Chr(remainder);
        digit_count++;

    } while (val >= base);

    if( val != 0 ) {                    /* If no leading zero... */
        if( digit_count == len ) {
            free (buffer);
            return -E_RANGECHECK;
        }
        buffer[digit_count++] = Chr(val);
    }

    buffer[digit_count] = 0;

    /* Reverses the string */
    for( x = 0 ; x < digit_count ; x++ )
        str[x] = buffer[digit_count-x-1];

    free( buffer );

    /* Return len of resulting string */
    return digit_count;
}


/*** EOF optype.c ***/
