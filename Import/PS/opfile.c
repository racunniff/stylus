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

#define HexToNum(i)             ( (isdigit (i)) ? (i - '0') : (i - 'A' + 10))

int OpToken( int Op )
{
    Var
        Arg,
        TokRes;
    static Var
        BoolRes = {TY_BOOL, 0, 0 },
        PostRes = {TY_STRING, 0, 0 };
    Stream
        Str;
    char
        *s;
    long
        BuffPos;
    int
        IsChar, e;

    Arg = OpStack[--OpStackSize];
    if( Arg.Type == TY_FILE ) {
        Str = (Stream)Arg.Val.PtrVal;
        IsChar = 0;
    }
    else if( Arg.Type == TY_STRING ) {
        s = StrPtr( Arg.Val.ArrVal );
        e = StrChar( s, Arg.NumElems, &Str );
        if( e < 0 )     return e;
        IsChar = 1;
    }
    else {
        return -E_TYPECHECK;
    }
    if( !CAN_READ(Arg.AccType) )        return -E_INVALIDACCESS;

    e = GetToken( Str, IsChar, &TokRes );
    if( e < 0 ) return e;
    if( !e ) {
        BoolRes.Val.IntVal = 0;
        OpStack[OpStackSize++] = BoolRes;
        if( Arg.Type == TY_FILE ) {
            /* Close the file */
            CloseStr( (Stream)Arg.Val.PtrVal );
        }
        return 0;
    }
    BoolRes.Val.IntVal = 1;

    if( Arg.Type == TY_STRING ) {
        BuffPos = STELL(Str);
        PostRes.AccType = Arg.AccType;
        PostRes.NumElems = Arg.NumElems - BuffPos;
        e = StringSection( Arg.Val.ArrVal, BuffPos, &PostRes.Val.ArrVal );
        if( e < 0 )     return e;
        e = DestroySeg( Arg.Val.ArrVal );
        if( e < 0 )     return e;
        e = Push( PostRes );
        if( e < 0 )     return e;
    }

    e = Push( TokRes );
    if( e < 0 ) return e;
    e = Push( BoolRes );
    if( e < 0 ) return e;
    return 0;
}


int OpRun( int Op )
{
    Var
        Res,
        FileVar;
    Stream
        Str;
    static char
        FileName[512];
    FILE
        *InputFile;
    int
        e;

    FileVar = OpStack[--OpStackSize];
    if( FileVar.Type == TY_STRING ) {
        (void)strncpy( FileName, StrPtr( FileVar.Val.ArrVal ), FileVar.NumElems );
        FileName[FileVar.NumElems] = 0;
    }
    else if( FileVar.Type == TY_NAME ) {
        (void)strcpy( FileName, FileVar.Val.NameVal );
    }
    else {
        return -E_TYPECHECK;
    }

    InputFile = fopen( FileName, "r" );
    if( !InputFile ) {
        return -E_UNDEFINEDFILENAME;
    }

    if( FileVar.Type == TY_STRING ) {
        e = DestroySeg( FileVar.Val.ArrVal );
        if( e < 0 )     return e;
    }

    e = StrFILE( InputFile, 2147483647, &Str );
    if( e < 0 ) {
        return e;
    }

    Res.Type = TY_FILE;
    Res.AccType = ACC_READONLY;
    Res.NumElems = 0;
    Res.Val.PtrVal = (void *)Str;

    return ExecProc( Res );
}





int OpFile( int Op )
{
    Var
        Op1, Op2, Res;
    FILE
        *f;
    char
        *ptr, *fname, access[2];
    Stream
        newstream;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( (Op1.Type != TY_STRING) || (Op2.Type != TY_STRING) )
        return -E_TYPECHECK;


    /* Check to see if "access" has a valid value... */
    ptr = StrPtr( Op1.Val.ArrVal );
    if( (Op1.NumElems != 1) || ((*ptr != 'r') && (*ptr != 'w')) )
        return -E_INVALIDFILEACCESS;

    access[0] = *ptr;
    access[1] = 0;

    /* Copies the file name */
    ptr = StrPtr( Op2.Val.ArrVal );
    fname = malloc( Op2.NumElems + 1 );
    if( !fname )        return -E_VMERROR;
    memcpy( fname, ptr, Op2.NumElems );
    fname[Op2.NumElems] = 0;

    f = fopen( fname, access );
    free( fname );

    /* If the file doesn't exist... */
    if( !f ) {
        if( *access == 'r' )    return -E_UNDEFINEDFILENAME;
        return -E_IOERROR;
    }

    e = StrFILE( f, 2147483647, &newstream );
    if( e < 0 ) return e;

    Res.Type = TY_FILE;
    Res.AccType = (*access == 'r') ? ACC_READONLY : ACC_UNLIMITED;
    Res.AccType |= ACC_LITERAL;
    Res.NumElems = 0;
    Res.Val.PtrVal = (void *)newstream;

    e = DestroySeg (Op1.Val.ArrVal);
    if (e < 0)  return e;
    e = DestroySeg (Op2.Val.ArrVal);
    if (e < 0)  return e;


    RESULT( Res );
}


int OpClosefile( int Op )
{
    Var
        Op1;


    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_FILE ) return -E_TYPECHECK;

    CloseStr( (Stream)Op1.Val.PtrVal );
    return 0;
}


int OpRead( int Op )
{
    Var
        Op1;
    int
        newchar;


    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_FILE )
        return -E_TYPECHECK;

    if( !CAN_READ( Op1.AccType ) )
        return -E_INVALIDACCESS;

    newchar = SGET( (Stream)Op1.Val.PtrVal );

    /* If at EOF... */
    if( newchar == EOF ) {
        CloseStr( (Stream)Op1.Val.PtrVal );
        RESULT( BoolVar(0) );
    }

    OpStack[OpStackSize++] = IntVar((long)newchar);
    RESULT (BoolVar(1));
}
 

int OpReadstring( int Op )
{
    Var
        Op1, Op2, Res;
    int
        newchar, i, e;
    char
        *str1;


    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;
    if( !CAN_WRITE( Op1.AccType ) )
        return -E_INVALIDACCESS;

    e = Damage( Op1.Val.ArrVal );
    if( e < 0 ) return e;

    str1 = StrPtr( Op1.Val.ArrVal );

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;

    if( !CAN_READ( Op2.AccType ) )
        return -E_INVALIDACCESS;

    for( i = 0; i < Op1.NumElems; i++ ) {
        newchar = SGET( (Stream)Op2.Val.PtrVal );
        if( newchar == EOF )
            break;
        str1[i] = (char)newchar;
    }

    Res.Type = TY_STRING;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = i;
    Res.Val.ArrVal = Op1.Val.ArrVal;

    OpStack[OpStackSize++] = Res;
    RESULT( BoolVar( newchar != EOF ) );
}


int OpReadline( int Op )
{
    Var
        Op1, Op2, Res;
    int
        newchar, i, e;
    char
        *str1;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;
    if( !CAN_WRITE( Op1.AccType ) )     return -E_INVALIDACCESS;

    e = Damage( Op1.Val.ArrVal );
    if( e < 0 ) return e;
    str1 = StrPtr( Op1.Val.ArrVal );

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;
    if( !CAN_READ( Op2.AccType ) )
        return -E_INVALIDACCESS;

    i = 0;
    while( (newchar = SGET((Stream)Op2.Val.PtrVal)) != EOF ) {
        if( newchar == '\r' )   continue;       /* Ignore it */
        if( newchar == '\n' )   break;          /* End of line */

        /* If string is too small... */
        if( i == Op1.NumElems ) return -E_RANGECHECK;

        str1[i++] = newchar;
    }

    Res.Type = TY_STRING;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = i;
    Res.Val.ArrVal = Op1.Val.ArrVal;

    OpStack[OpStackSize++] = Res;
    RESULT( BoolVar( newchar != EOF ) );
}


int OpReadhexstr( int Op )
{
    Var
        Op1, Op2, Res;
    int
        newchar, i, e;
    char
        *str1;
    int
        hex[2];
    int
        which = 0;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;
    if( !CAN_WRITE(Op1.Type) )
        return -E_INVALIDACCESS;

    e = Damage( Op1.Val.ArrVal );
    if( e < 0 ) return e;
    str1 = StrPtr (Op1.Val.ArrVal);

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;

    if( !CAN_READ( Op2.AccType ) )
        return -E_INVALIDACCESS;

    for( i = 0; i < Op1.NumElems; /* NO INCR */ ) {
        newchar = SGET( (Stream)Op2.Val.PtrVal );
        if( newchar == EOF )
            break;

        if( isxdigit( newchar ) ) {
            hex[which++] = HexToNum( newchar );
            if( which == 2 ) {
                str1[i++] = (hex[0]*16) + hex[1];
                which = 0;
            }
        }
    }

    Res.Type = TY_STRING;
    Res.AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res.NumElems = i;
    Res.Val.ArrVal = Op1.Val.ArrVal;

    OpStack[OpStackSize++] = Res;
    RESULT( BoolVar( newchar != EOF ) );
}


int OpWrite( int Op )
{
    Var
        Op1, Op2;
    Stream
        str;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_INT )
        return -E_TYPECHECK;

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;

    if( !CAN_WRITE(Op2.AccType) )
        return -E_INVALIDACCESS;

    str = (Stream)Op2.Val.PtrVal;

    if( SPUTC( str, (int)Op1.Val.IntVal ) == EOF)
        return -E_IOERROR;

    return 0;
}


int OpPrint( int Op )
{
    Var
        Op1;
    char
        *s;
    int
        i, n, e;

    Op1 = OpStack[--OpStackSize];
    if( Op1.Type != TY_STRING )         return -E_TYPECHECK;
    if( !CAN_READ(Op1.AccType) )        return -E_INVALIDACCESS;

    s = StrPtr( Op1.Val.ArrVal );
    n = Op1.NumElems;
    for( i = 0; i < n; i++ ) {
        putchar( s[i] );
    }

    e = DestroySeg( Op1.Val.ArrVal );
    if( e < 0 ) return e;

    return 0;
}


int OpWritestring( int Op )
{
    Var
        Op1, Op2;
    Stream
        str;
    char
        *string;
    int
        e;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;
    if( !CAN_READ(Op1.AccType) )
        return -E_INVALIDACCESS;

    string = StrPtr( Op1.Val.ArrVal );

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;
    if( !CAN_WRITE( Op2.AccType ) )
        return -E_INVALIDACCESS;

    str = (Stream)Op2.Val.PtrVal;

    e = SPUTS( str, string, Op1.NumElems );
    if( e < Op1.NumElems )
        return -E_IOERROR;

    return DestroySeg( Op1.Val.ArrVal );
}


int OpWritehexstr( int Op )
{
    Var
        Op1, Op2;
    Stream
        str;
    char
        *string;
    char
        hex[3];
    int x;

    Op1 = OpStack[--OpStackSize];
    Op2 = OpStack[--OpStackSize];

    if( Op1.Type != TY_STRING )
        return -E_TYPECHECK;
    if( !CAN_READ(Op1.AccType) )
        return -E_INVALIDACCESS;

    if( Op2.Type != TY_FILE )
        return -E_TYPECHECK;
    if( !CAN_WRITE(Op2.AccType) )
        return -E_INVALIDACCESS;

    string = StrPtr (Op1.Val.ArrVal);
    str = (Stream)Op2.Val.PtrVal;

    for( x = 0; x < Op1.NumElems; x++ ) {
        sprintf( hex, "%02x", string[x] );
        if( SPUTS( str, hex, 2 ) < 2 )
            return -E_IOERROR;
    }

    return DestroySeg( Op1.Val.ArrVal );
}


int OpFlush( int Op )
{
    if( fflush( stdout ) == EOF )
        return -E_IOERROR;

    return 0;
}


int OpFlushfile( int Op )
{
    Var
        Op1;
    Stream
        Str;

    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_FILE )
        return -E_TYPECHECK;

    Str = (Stream)Op1.Val.PtrVal;

    if( fflush( Str->Buff ) == EOF )
        return -E_IOERROR;

    return 0;
}


int OpStatus( int Op )
{
    Var
        Op1;
    Stream
        Str;

    Op1 = OpStack[--OpStackSize];

    if( Op1.Type != TY_FILE )
        return -E_TYPECHECK;

    Str = (Stream)Op1.Val.PtrVal;

    RESULT( BoolVar( Str->OpenFlag ) );
}

/*** EOF opfile.c ***/
