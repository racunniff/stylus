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



/*** Miscellany ***/

void PrintEQ( Var Val )
{
    int
        i, n;
    char
        *Ptr;

    n = PrintName( Val, &Ptr );
    for( i = 0; i < n; i++ ) {
        PUTCHAR( Ptr[i] );
    }
    PUTCHAR( '\n' );
}


/*ARGSUSED*/
int OpEQ( int Op )
{
    Var
        Val;
    int
        e;

    Val = OpStack[--OpStackSize];
    PrintEQ( Val );
    if( IS_COMPOSITE(Val.Type) ) {
        e = DestroySeg( Val.Val.ArrVal );
        if( e < 0 )     return e;
    }
    (void)fflush( stdout );
    return 0;
}


void PrintEQEQ( Var Val )
{
    int
        i, n;
    Var
        *Arr;
    char
        *Pre, *Post,
        *Ptr;

    if( Val.Type == TY_ARRAY ) {
        if( Val.AccType & ACC_LITERAL ) {
            PUTCHAR( '[' );
        }
        else {
            PUTCHAR( '{' );
        }
        PUTCHAR( ' ' );
        n = Val.NumElems;
        Arr = VarPtr( Val.Val.ArrVal );
        for( i = 0; i < n; i++ ) {
            PrintEQEQ( Arr[i] );
            PUTCHAR( ' ' );
        }
        if( Val.AccType & ACC_LITERAL ) {
            PUTCHAR( ']' );
        }
        else {
            PUTCHAR( '}' );
        }
        return;
    }

    Pre = Post = "";
    n = PrintName( Val, &Ptr );

    switch( Val.Type ) {
    case TY_NULL :
        Ptr = "-nulltype-";
        n = strlen( Ptr );
        break;
    case TY_NAME :
        if( Val.AccType & ACC_LITERAL ) {
            Pre = "/";
        }
        break;
    case TY_OP :
        Pre = Post = "--";
        break;
    case TY_FILE :
        Ptr = "-filetype-";
        n = strlen( Ptr );
        break;
    case TY_MARK :
        Ptr = "-marktype-";
        n = strlen( Ptr );
        break;
    case TY_SAVE :
        Ptr = "-savetype-";
        n = strlen( Ptr );
        break;
    case TY_FONT :
        Ptr = "-fonttype-";
        n = strlen( Ptr );
        break;
    case TY_STRING :
        Pre = "(";      Post = ")";
        n = strlen( Ptr );
        break;
    case TY_DICT :
        Ptr = "-dicttype-";
        n = strlen( Ptr );
        break;
    }

    (void)fputs( Pre, stdout );
    for( i = 0; i < n; i++ ) {
        PUTCHAR( Ptr[i] );
    }
    (void)fputs( Post, stdout );
}


/*ARGSUSED*/
int OpEQEQ( int Op )
{
    Var
        Val;
    int
        e;

    Val = OpStack[--OpStackSize];
    PrintEQEQ( Val );
    PUTCHAR( '\n' );
    (void)fflush( stdout );

    if( IS_COMPOSITE(Val.Type) ) {
        e = DestroySeg( Val.Val.ArrVal );
        if( e < 0 )     return e;
    }

    return 0;
}

/*ARGSUSED*/
int OpSStack( int Op )
{
    int
        i;

    for( i = OpStackSize - 1; i >= 0; i-- ) {
        PrintEQ( OpStack[i] );
    }
    (void)fflush( stdout );
    return 0;
}


/*ARGSUSED*/
int OpPStack( int Op )
{
    int
        i;

    for( i = OpStackSize - 1; i >= 0; i-- ) {
        PrintEQEQ( OpStack[i] );
        PUTCHAR( '\n' );
    }
    (void)fflush( stdout );
    return 0;
}


/*ARGSUSED*/
int OpSave( int Op )
{
    Var
        Res;
    int
        e;

    e = DoSave( &Res );
    if( e < 0 ) return e;

    RESULT( Res );
}


/*ARGSUSED*/
int OpRestore( int Op )
{
    Var
        Tok;

    Tok = OpStack[--OpStackSize];
    if( Tok.Type != TY_SAVE ) {
        return -E_INVALIDRESTORE;
    }
    return DoRestore( Tok );
}


int DoBind( Var Arr )
{
    int
        i, e;
    Var
        Val, *Ptr;
    
    if( !CAN_WRITE(Arr.AccType) ) {
        return 0;
    }

    e = Damage( Arr.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Arr.Val.ArrVal );
    for( i = 0; i < (int)Arr.NumElems; i++ ) {
        if( (Ptr[i].Type == TY_ARRAY) && !(Ptr[i].AccType & ACC_LITERAL) ) {
            e = DoBind( Ptr[i] );
            if( e < 0 ) return e;
        }
        else if( (Ptr[i].Type == TY_NAME) && !(Ptr[i].AccType & ACC_LITERAL) ) {
            e = SearchDicts( Ptr[i], &Val );
            if( (e >= 0) && (Val.Type == TY_OP) ) {
                Ptr[i] = Val;
            }
        }
    }

    return 0;
}


/*ARGSUSED*/
int OpBind( int Op )
{
    Var
        Op1;

    Op1 = OpStack[OpStackSize - 1];     /* I.e. don't pop it */

    if( (Op1.Type != TY_ARRAY) || (Op1.AccType & ACC_LITERAL) ) {
        return -E_TYPECHECK;
    }

    return DoBind( Op1 );
}


/*** Array/string/dictionary ***/

int OpCreate( int Op )
{
    Var
        Op1, Res;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type != TY_INT ) {
        return -E_TYPECHECK;
    }
    if( (Op1.Val.IntVal < 0) || (Op1.Val.IntVal > 65535L) ) {
        return -E_RANGECHECK;
    }

    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = (unsigned short)Op1.Val.IntVal;

    switch( Op ) {
    case OP_ARRAY :
        Res.Type = TY_ARRAY;
        e = CreateArray( Op1.Val.IntVal, &Res.Val.ArrVal );
        if( e < 0 )     return e;
        break;
    case OP_STRING :
        Res.Type = TY_STRING;
        e = CreateString( Op1.Val.IntVal, &Res.Val.ArrVal );
        if( e < 0 )     return e;
        break;
    case OP_DICT :
        Res.Type = TY_DICT;
        e = CreateDict( Op1.Val.IntVal, &Res.Val.ArrVal );
        if( e < 0 )     return e;
        break;
    }
    RESULT( Res );
}


/*ARGSUSED*/
int OpLength( int Op )
{
    Var
        Op1;
    int
        Res,
        e;

    Op1 = OpStack[--OpStackSize];

    switch( Op1.Type ) {
    case TY_ARRAY :
    case TY_STRING :
        Res = Op1.NumElems;
        break;
    case TY_DICT :
        Res = CurrDictSize( Op1.Val.ArrVal );
        break;
    default :
        return -E_TYPECHECK;
    }
    e = DestroySeg( Op1.Val.ArrVal );
    if( e < 0 ) return e;

    RESULT( IntVar( Res ) );
}


/*ARGSUSED*/
int OpGet( int Op )
{
    Var
        *Ptr,
        Op1, Op2, Res;
    unsigned char
        *CPtr;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];
    switch( Op2.Type ) {
    case TY_STRING :
    case TY_ARRAY :
        if( Op1.Type != TY_INT ) {
            return -E_TYPECHECK;
        }
        if( (Op1.Val.IntVal < 0) || (Op1.Val.IntVal >= Op2.NumElems) ) {
            return -E_RANGECHECK;
        }
        if( !CAN_READ(Op2.AccType) ) {
            return -E_INVALIDACCESS;
        }
        if( Op2.Type == TY_STRING ) {
            CPtr = (unsigned char *)StrPtr( Op2.Val.ArrVal );
            Res = IntVar( CPtr[Op1.Val.IntVal] );
        }
        else {
            Ptr = VarPtr( Op2.Val.ArrVal );
            Res = Ptr[Op1.Val.IntVal];
        }
        break;

    case TY_DICT :
        e = FindElem( Op2.Val.ArrVal, Op1, &Ptr );
        if( e < 0 )     return e;
        if( !Ptr ) {
            return -E_UNDEFINED;
        }

        Res = *Ptr;
        if( IS_COMPOSITE( Op1.Type ) ) {
            e = DestroySeg( Op1.Val.ArrVal );
            if( e < 0 ) return e;
        }
        break;

    default :
        return -E_TYPECHECK;
    }

    if( IS_COMPOSITE( Res.Type ) ) {
        e = AddRef( Res.Val.ArrVal );
        if( e < 0 )     return e;
    }
    e = DestroySeg( Op2.Val.ArrVal );
    if( e < 0 ) return e;

    RESULT( Res );
}


/*ARGSUSED*/
int OpPut( int Op )
{
    Var
        *Ptr,
        Op0, Op1, Op2;
    unsigned char
        *CPtr;
    int
        e;

    Op0 = OpStack[--OpStackSize];
    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];
    switch( Op2.Type ) {
    case TY_STRING :
    case TY_ARRAY :
        if( Op1.Type != TY_INT ) {
            return -E_TYPECHECK;
        }
        if( (Op1.Val.IntVal < 0) || (Op1.Val.IntVal >= Op2.NumElems) ) {
            return -E_RANGECHECK;
        }
        if( !CAN_WRITE(Op2.AccType) ) {
            return -E_INVALIDACCESS;
        }

        e = Damage( Op2.Val.ArrVal );
        if( e < 0 )     return e;

        if( Op2.Type == TY_STRING ) {
            if( Op0.Type != TY_INT ) {
                return -E_TYPECHECK;
            }
            CPtr = (unsigned char *)StrPtr( Op2.Val.ArrVal );
            CPtr[ Op1.Val.IntVal ] = (unsigned short)Op0.Val.IntVal;
        }
        else {
            Ptr = VarPtr( Op2.Val.ArrVal );
            if( IS_COMPOSITE( Ptr[ Op1.Val.IntVal ].Type ) ) {
                e = DestroySeg( Ptr[ Op1.Val.IntVal ].Val.ArrVal );
                if( e < 0 )     return e;
            }
            Ptr[ Op1.Val.IntVal ] = Op0;
        }
        break;

    case TY_DICT :
        e = SetItem( Op2.Val.ArrVal, Op1, Op0 );
        if( e < 0 )     return e;
        break;

    default :
        return -E_TYPECHECK;
    }

    return DestroySeg( Op2.Val.ArrVal );
}


/*ARGSUSED*/
int OpGetInterval( int Op )
{
    Var
        Res, Src, Idx, Cnt;
    int
        i, n, e;

    Cnt = OpStack[--OpStackSize];
    Idx = OpStack[--OpStackSize];
    Src = OpStack[--OpStackSize];

    if(         (Idx.Type != TY_INT) || (Cnt.Type != TY_INT) ||
                ((Src.Type != TY_ARRAY) && (Src.Type != TY_STRING))     )
    {
        return -E_TYPECHECK;
    }

    if( !CAN_READ(Src.AccType) )        return -E_INVALIDACCESS;

    i = Idx.Val.IntVal; n = Cnt.Val.IntVal;

    if( (i < 0) || (n < 0) || ((i + n) > (int)Src.NumElems) ) {
        return -E_RANGECHECK;
    }

    Res = Src;
    Res.NumElems = n;
    if( Res.Type == TY_ARRAY ) {
        e = ArraySection( Src.Val.ArrVal, i, &Res.Val.ArrVal );
    }
    else {
        e = StringSection( Src.Val.ArrVal, i, &Res.Val.ArrVal );
    }
    if( e < 0 ) return e;

    RESULT(Res);
}


/*ARGSUSED*/
int OpPutInterval( int Op )
{
    Var
        *SrcPtr, *DstPtr,
        Dst, Idx, Src;
    int
        i, j, n, e;
    char
        *SrcStr, *DstStr;

    Src = OpStack[--OpStackSize];
    Idx = OpStack[--OpStackSize];
    Dst = OpStack[--OpStackSize];

    if(         (Idx.Type != TY_INT) || (Src.Type != Dst.Type) ||
                ((Src.Type != TY_ARRAY) && (Src.Type != TY_STRING))     )
    {
        return -E_TYPECHECK;
    }

    if( !CAN_READ(Src.AccType) )        return -E_INVALIDACCESS;
    if( !CAN_WRITE(Dst.AccType) )       return -E_INVALIDACCESS;

    i = Idx.Val.IntVal;
    n = Src.NumElems;

    if( (i < 0) || ((i + n) > (int)Dst.NumElems) ) {
        return -E_RANGECHECK;
    }

    e = Damage( Dst.Val.ArrVal );
    if( e < 0 ) return e;

    if( Src.Type == TY_ARRAY ) {
        SrcPtr = VarPtr( Src.Val.ArrVal );
        DstPtr = VarPtr( Dst.Val.ArrVal );
        for( j = 0; j < n; j++ ) {
            if( IS_COMPOSITE( SrcPtr[j].Type ) ) {
                e = AddRef( SrcPtr[j].Val.ArrVal );
                if( e < 0 )     return e;
            }
            if( IS_COMPOSITE( DstPtr[i+j].Type ) ) {
                e = DestroySeg( DstPtr[i+j].Val.ArrVal );
                if( e < 0 )     return e;
            }
            DstPtr[i+j] = SrcPtr[j];
        }
    }
    else {
        SrcStr = StrPtr( Src.Val.ArrVal );
        DstStr = StrPtr( Dst.Val.ArrVal );
        for( j = 0; j < n; j++ ) {
            DstStr[i+j] = SrcStr[j];
        }
    }

    return 0;
}


/*ARGSUSED*/
int OpALoad( int Op )
{
    Var
        *Ptr, Src;
    int
        i, e;

    Src = OpStack[--OpStackSize];

    if( Src.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( !CAN_READ( Src.AccType ) )      return -E_INVALIDACCESS;
    if( (int)(OpStackSize + Src.NumElems + 1) >= OPSTACKSIZE ) {
        return -E_STACKOVERFLOW;
    }

    Ptr = VarPtr( Src.Val.ArrVal );
    for( i = 0; i < (int)Src.NumElems; i++ ) {
        if( IS_COMPOSITE( Ptr[i].Type ) ) {
            e = AddRef( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        OpStack[OpStackSize++] = Ptr[i];
    }

    RESULT(Src);
}


/*ARGSUSED*/
int OpAStore( int Op )
{
    Var
        *Ptr, Dst;
    int
        i, e;

    Dst = OpStack[--OpStackSize];

    if( Dst.Type != TY_ARRAY )          return -E_TYPECHECK;
    if( !CAN_WRITE( Dst.AccType ) )     return -E_INVALIDACCESS;
    if( OpStackSize < (int)Dst.NumElems )       return -E_STACKUNDERFLOW;

    e = Damage( Dst.Val.ArrVal );
    if( e < 0 ) return e;

    Ptr = VarPtr( Dst.Val.ArrVal );
    for( i = Dst.NumElems - 1; i >= 0; i-- ) {
        if( IS_COMPOSITE( Ptr[i].Type ) ) {
            e = DestroySeg( Ptr[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
        Ptr[i] = OpStack[--OpStackSize];
    }

    RESULT(Dst);
}



int OpAnchorsearch( int Op )
{
    Var
        String, Seek, Match, Post;
    char
        *Ptr1, *Ptr2;
    int
        e;

    Seek = OpStack[--OpStackSize];
    String = OpStack[--OpStackSize];

    if( (Seek.Type != TY_STRING) || (String.Type != TY_STRING) )
        return -E_TYPECHECK;

    if( !CAN_READ(Seek.AccType) || !CAN_READ(String.AccType) )
        return -E_INVALIDACCESS;

    /* If Seek is longer than String, then return FALSE */
    if( Seek.NumElems > String.NumElems ) {
        if( (OpStackSize + 2) >= OPSTACKSIZE )
            return -E_STACKOVERFLOW;
        e = DestroySeg( Seek.Val.ArrVal );
        if (e < 0)      return e;
        OpStack[OpStackSize++] = String;
        RESULT( BoolVar(0) );
    }

    Ptr1 = StrPtr( String.Val.ArrVal );
    Ptr2 = StrPtr( Seek.Val.ArrVal );

    /* If no match, then return FALSE */
    if( CmpString( Ptr1, Seek.NumElems, Ptr2, Seek.NumElems ) != 0 ) {
        if( (OpStackSize + 2) >= OPSTACKSIZE )
            return -E_STACKOVERFLOW;
        e = DestroySeg( Seek.Val.ArrVal );
        if( e < 0 )     return e;
        OpStack[OpStackSize++] = String;
        RESULT( BoolVar(0) );
    }

    if( (OpStackSize + 3) >= OPSTACKSIZE )
        return -E_STACKOVERFLOW;

    e = DestroySeg (Seek.Val.ArrVal);
    if (e < 0)  return e;

    /* Break up the string into Match and Post strings */
    Post.Type = TY_STRING;
    Post.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Post.NumElems = String.NumElems - Seek.NumElems;
    e = StringSection( String.Val.ArrVal, Seek.NumElems, &Post.Val.ArrVal );
    if (e < 0)  return e;

    Match.Type = TY_STRING;
    Match.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Match.NumElems = Seek.NumElems;
    Match.Val.ArrVal = String.Val.ArrVal;

    OpStack[OpStackSize++] = Post;
    OpStack[OpStackSize++] = Match;
    RESULT( BoolVar(1) );
}



int OpSearch( int Op )
{
    Var
        String, Seek, Pre, Match, Post;
    char
        *Ptr1, *Ptr2;
    int
        Res, e, x, n;

    Seek = OpStack[--OpStackSize];
    String = OpStack[--OpStackSize];

    if( (Seek.Type != TY_STRING) || (String.Type != TY_STRING) )
        return -E_TYPECHECK;

    if( !CAN_READ(Seek.AccType) || !CAN_READ(String.AccType))
        return -E_INVALIDACCESS;

    /* If Seek is longer than String, then return FALSE */
    if( Seek.NumElems > String.NumElems ) {
        if ((OpStackSize + 2) >= OPSTACKSIZE)
            return -E_STACKOVERFLOW;
        e = DestroySeg (Seek.Val.ArrVal);
        if (e < 0)      return e;
        OpStack[OpStackSize++] = String;
        RESULT( BoolVar(0) );
    }

    Ptr1 = StrPtr( String.Val.ArrVal );
    Ptr2 = StrPtr( Seek.Val.ArrVal );

    /* Look for that substring... */
    n = String.NumElems - Seek.NumElems + 1;
    Res = 0;
    for ( x = 0; x <  n; x++ ) {
        if( CmpString( Ptr1 + x, Seek.NumElems, Ptr2, Seek.NumElems ) == 0 ) {
            Res = 1;
            break;
        }
    }

    /* If not found... */
    if( !Res ) {
        if( (OpStackSize + 2) >= OPSTACKSIZE )
            return -E_STACKOVERFLOW;
        e = DestroySeg( Seek.Val.ArrVal );
        if (e < 0)      return e;
        OpStack[OpStackSize++] = String;
        RESULT( BoolVar(0) );
    }


    if( (OpStackSize + 4) >= OPSTACKSIZE )
        return -E_STACKOVERFLOW;

    /* Break up the string into Pre, Match and Post strings */
    Pre.Type = TY_STRING;
    Pre.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Pre.NumElems = x;
    Pre.Val.ArrVal = String.Val.ArrVal;

    Match.Type = TY_STRING;
    Match.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Match.NumElems = Seek.NumElems;
    e = StringSection( String.Val.ArrVal, x, &Match.Val.ArrVal );
    if (e < 0)  return e;

    Post.Type = TY_STRING;
    Post.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Post.NumElems = String.NumElems - (x + Seek.NumElems);
    e = StringSection (String.Val.ArrVal, x+Seek.NumElems, &Post.Val.ArrVal);
    if (e < 0)  return e;

    e = DestroySeg (Seek.Val.ArrVal);
    if (e < 0)  return e;

    OpStack[OpStackSize++] = Post;
    OpStack[OpStackSize++] = Match;
    OpStack[OpStackSize++] = Pre;
    RESULT( BoolVar(1) );
}



/*** EOF opmisc.c ***/
