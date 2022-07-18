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

/*** List of operators from other files ***/

extern int
    OpToken( int ),
    OpRun( int ),
    OpStackOp( int ),
    OpCopy( int ),
    OpIndex( int ),
    OpRoll( int ),
    OpMul( int ),
    OpIDiv( int ),
    OpMod( int ),
    OpDiv( int ),
    OpAdd( int ),
    OpSub( int ),
    OpAbs( int ),
    OpNeg( int ),
    OpCeil( int ),
    OpFloor( int ),
    OpRound( int ),
    OpTrunc( int ),
    OpSqrt( int ),
    OpAtan( int ),
    OpCos( int ),
    OpSin( int ),
    OpExp( int ),
    OpLn( int ),
    OpLog( int ),
    OpRand( int ),
    OpSRand( int ),
    OpRRand( int ),
    OpBegin( int ),
    OpEnd( int ),
    OpDef( int ),
    OpLoad( int ),
    OpKnown( int ),
    OpWhere( int ),
    OpCurrentDict( int ),
    OpEquals( int ),
    OpCompare( int ),
    OpBits( int ),
    OpNot( int ),
    OpShift( int ),
    OpMark( int ),
    OpExit( int ),
    OpQuit( int ),
    OpLoop( int ),
    OpRepeat( int ),
    OpFor( int ),
    OpForAll( int ),
    OpIf( int ),
    OpExec( int ),
    OpEExec( int ),
    OpStop( int ),
    OpStopped( int ),
    OpType( int ),
    OpEQ( int ),
    OpEQEQ( int ),
    OpSStack( int ),
    OpPStack( int ),
    OpPrint( int ),
    OpSave( int ),
    OpRestore( int ),
    OpBind( int ),
    OpCreate( int ),
    OpLength( int ),
    OpGet( int ),
    OpPut( int ),
    OpGetInterval( int ),
    OpPutInterval( int ),
    OpALoad( int ),
    OpAStore( int ),
    OpPathBBox( int ),
    OpNewPath( int ),
    OpCurrPoint( int ),
    OpMoveTo( int ),
    OpCurveTo( int ),
    OpClosePath( int ),
    OpArc( int ),
    OpImage( int ),
    OpPaint( int ),
    OpShowpage( int ),
    OpGSave( int ),
    OpGRestore( int ),
    OpGRestoreAll( int ),
    OpInitGraphics( int ),
    OpSetStyle( int ),
    OpGetStyle( int ),
    OpMatrix( int ),
    OpInitMatrix( int ),
    OpDefaultMatrix( int ),
    OpInvertMatrix( int ),
    OpCurrentMat( int ),
    OpSetMatrix( int ),
    OpTranslate( int ),
    OpConcat( int ),
    OpConcatMat( int ),
    OpXForm( int ),
    OpFont( int ),
    OpText( int ),
    OpCache( int ),
    OpVersion( int ),
    OpPush1( int ),
    OpPush3( int ),
    OpNOP( int ),
    OpMaxlength( int ),
    OpStore( int ),
    OpCountdictstack( int ),
    OpDictstack( int ),
    OpCountexecstack( int ),
    OpExecstack( int ),
    OpXcheck( int ),
    OpCheck( int ),
    OpOnly( int ),
    OpCvi( int ),
    OpCvlit( int ),
    OpCvn( int ),
    OpCvr( int ),
    OpCvrs( int ),
    OpCvs( int ),
    OpCvx( int ),
    OpAnchorsearch( int ),
    OpSearch( int ),
    OpCurrentFile( int ),
    OpFile( int ),
    OpClosefile( int ),
    OpRead( int ),
    OpReadstring( int ),
    OpReadline( int ),
    OpReadhexstr( int ),
    OpWrite( int ),
    OpWritestring( int ),
    OpWritehexstr( int ),
    OpFlush( int ),
    OpFlushfile( int ),
    OpStatus( int ),
    OpIdmatrix( int );

/*** Yet to be done, or irrelevant operators ***/

int OpCache( int Op )
{
    int
        i, e;

    switch( Op ) {
    case OP_CACHESTATUS :
        for( i = 0; i < 7; i++ ) {
            e = Push( IntVar(0) );
            if( e < 0 ) return e;
        }
        break;

    case OP_SETCACHEDEVICE :
        OpStackSize -= 6;
        break;

    case OP_SETCHARWIDTH :
        OpStackSize -= 2;
        break;

    case OP_SETCACHELIMIT :
        OpStackSize -= 1;
        break;
    }

    return 0;
}


int OpVersion( int Op )
{
    int
        e;
    static Var
        Res = { TY_STRING, ACC_UNLIMITED|ACC_LITERAL, 0 };
    static char
        Vers[] = "23.0";
    SegPtr
        Str;
    char
        *Ptr;

    e = CreateString( strlen(Vers), &Str );
    if( e < 0 ) return e;

    Ptr = StrPtr( Str );
    if( !Ptr ) {
        if( Debugging ) printf( "OpVersion\n" );
        return -E_INTERNAL;
    }

    strncpy( Ptr, Vers, strlen(Vers) );
    Res.NumElems = strlen( Vers );
    Res.Val.ArrVal = Str;

    return Push( Res );
}


int OpDummy( int Op )
{
    int
        i, e,
        NumRes,
        Types[12];
    Var
        Res;

    NumRes = 0;
    switch( Op ) {
    case OP_VMSTATUS :
        NumRes = 3;
        Types[0] = Types[1] = Types[2] = TY_INT;
        break;
    case OP_USERTIME :
    case OP_CURRENTLINECAP :
    case OP_CURRENTMITERLIMIT :
    case OP_CURRENTFLAT :
        NumRes = 1;
        Types[0] = TY_INT;
        break;
    case OP_CURRENTSCREEN :
        NumRes = 3;
        Types[0] = TY_INT;
        Types[1] = TY_INT;
        Types[2] = TY_ARRAY;
        break;
    case OP_CURRENTTRANSFER :
        NumRes = 1;
        Types[0] = TY_ARRAY;
        break;
    case OP_CURRENTCOLORSCREEN :
        NumRes = 12;
        Types[0] = TY_INT;
        Types[1] = TY_INT;
        Types[2] = TY_ARRAY;
        Types[3] = TY_INT;
        Types[4] = TY_INT;
        Types[5] = TY_ARRAY;
        Types[6] = TY_INT;
        Types[7] = TY_INT;
        Types[8] = TY_ARRAY;
        Types[9] = TY_INT;
        Types[10] = TY_INT;
        Types[11] = TY_ARRAY;
        break;
    case OP_CURRENTCOLORTRANSFER :
        NumRes = 4;
        Types[0] = Types[1] = Types[2] = Types[3] = TY_ARRAY;
        break;
    case OP_CURRENTBLACKGENERATION :
    case OP_CURRENTUNDERCOLORREMOVAL :
        NumRes = 1;
        Types[0] = TY_ARRAY;
        break;
    }

    for( i = 0; i < NumRes; i++ ) {
        switch( Types[i] ) {
        case TY_INT :
            Res = IntVar( 0 );
            break;
        case TY_ARRAY :
            Res.Type = TY_ARRAY;
            Res.AccType = ACC_UNLIMITED;
            Res.NumElems = 0;
            e = CreateArray( 0, &Res.Val.ArrVal );
            if( e < 0 ) return e;
            break;
        }
        e = Push( Res );
        if( e < 0 )     return e;
    }
    return 0;
}


int OpNOP( int Op )
{
    int
        i, e;

    for( i = OpStackSize - OpTable[Op].NumArgs; i < OpStackSize; i++ ) {
        if( IS_COMPOSITE( OpStack[i].Type ) ) {
            e = DestroySeg( OpStack[i].Val.ArrVal );
            if( e < 0 ) return e;
        }
    }
    OpStackSize -= OpTable[Op].NumArgs;
    return 0;
}


/* The table of opcodes */

struct _op
    OpTable[] = {
        /* Just a placeholder */
        "",                     OpNOP,          0,

        /* Stack operators */
        "pop",                  OpStackOp,      1,
        "exch",                 OpStackOp,      2,
        "dup",                  OpStackOp,      1,
        "copy",                 OpCopy,         1,
        "index",                OpIndex,        1,
        "roll",                 OpRoll,         2,
        "clear",                OpStackOp,      0,
        "count",                OpStackOp,      0,
        "mark",                 OpMark,         0,
        "cleartomark",          OpStackOp,      1,
        "counttomark",          OpStackOp,      1,

        /* Math operators */
        "add",                  OpAdd,          2,
        "div",                  OpDiv,          2,
        "idiv",                 OpIDiv,         2,
        "mod",                  OpMod,          2,
        "mul",                  OpMul,          2,
        "sub",                  OpSub,          2,
        "abs",                  OpAbs,          1,
        "neg",                  OpNeg,          1,
        "ceiling",              OpCeil,         1,
        "floor",                OpFloor,        1,
        "round",                OpRound,        1,
        "truncate",             OpTrunc,        1,
        "sqrt",                 OpSqrt,         1,
        "atan",                 OpAtan,         2,
        "cos",                  OpCos,          1,
        "sin",                  OpSin,          1,
        "exp",                  OpExp,          2,
        "ln",                   OpLn,           1,
        "log",                  OpLog,          1,
        "rand",                 OpRand,         0,
        "srand",                OpSRand,        1,
        "rrand",                OpRRand,        0,

        /* Array operators */
        "array",                OpCreate,       1,
        0,                      OpMark,         1,      /* OP_ENDMARK */
        "length",               OpLength,       1,
        "get",                  OpGet,          2,
        "put",                  OpPut,          3,
        "getinterval",          OpGetInterval,  3,
        "putinterval",          OpPutInterval,  3,
        "aload",                OpALoad,        1,
        "astore",               OpAStore,       1,
        "forall",               OpForAll,       2,

        /* Dictionary operators */
        "dict",                 OpCreate,       1,
        "maxlength",            OpMaxlength,    1,
        "begin",                OpBegin,        1,
        "end",                  OpEnd,          0,
        "def",                  OpDef,          2,
        "load",                 OpLoad,         1,
        "store",                OpStore,        2,
        "known",                OpKnown,        2,
        "where",                OpWhere,        1,
        "currentdict",          OpCurrentDict,  0,
        "countdictstack",       OpCountdictstack,0,
        "dictstack",            OpDictstack,    1,

        /* String operators */
        "string",               OpCreate,       1,
        "anchorsearch",         OpAnchorsearch, 2,
        "search",               OpSearch,       2,
        "token",                OpToken,        1,

        /* Relational, boolean, and bitwise operators */
        "eq",                   OpEquals,       2,
        "ne",                   OpEquals,       2,
        "ge",                   OpCompare,      2,
        "gt",                   OpCompare,      2,
        "le",                   OpCompare,      2,
        "lt",                   OpCompare,      2,
        "and",                  OpBits,         2,
        "not",                  OpNot,          1,
        "or",                   OpBits,         2,
        "xor",                  OpBits,         2,
        "bitshift",             OpShift,        2,

        /* Control operators */
        "exec",                 OpExec,         1,
        "eexec",                OpEExec,        1,
        "if",                   OpIf,           2,
        "ifelse",               OpIf,           3,
        "for",                  OpFor,          4,
        "repeat",               OpRepeat,       2,
        "loop",                 OpLoop,         1,
        "exit",                 OpExit,         0,
        "stop",                 OpStop,         0,
        "stopped",              OpStopped,      1,
        "countexecstack",       OpCountexecstack,0,
        "execstack",            OpExecstack,    1,
        "quit",                 OpQuit,         0,
        "start",                OpNOP,          0,

        /* Type", attribute, and conversion operators */
        "type",                 OpType,         1,
        "cvlit",                OpCvlit,        1,
        "cvx",                  OpCvx,          1,
        "xcheck",               OpXcheck,       1,
        "executeonly",          OpOnly,         1,
        "noaccess",             OpOnly,         1,
        "readonly",             OpOnly,         1,
        "rcheck",               OpCheck,        1,
        "wcheck",               OpCheck,        1,
        "cvi",                  OpCvi,          1,
        "cvn",                  OpCvn,          1,
        "cvr",                  OpCvr,          1,
        "cvrs",                 OpCvrs,         3,
        "cvs",                  OpCvs,          2,

        /* File operators */
        "file",                 OpFile,         2,
        "closefile",            OpClosefile,    1,
        "read",                 OpRead,         1,
        "write",                OpWrite,        2,
        "readhexstring",        OpReadhexstr,   2,
        "writehexstring",       OpWritehexstr,  2,
        "readstring",           OpReadstring,   2,
        "writestring",          OpWritestring,  2,
        "readline",             OpReadline,     2,
        "bytesavailable",       OpNOP,          1,
        "flush",                OpFlush,        0,
        "flushfile",            OpFlushfile,    1,
        "resetfile",            OpNOP,          1,
        "status",               OpStatus,       1,
        "run",                  OpRun,          1,
        "currentfile",          OpCurrentFile,  0,
        "print",                OpPrint,        1,
        "=",                    OpEQ,           1,
        "stack",                OpSStack,       0,
        "==",                   OpEQEQ,         1,
        "pstack",               OpPStack,       0,
        "prompt",               OpNOP,          0,
        "echo",                 OpNOP,          1,

        /* Virtual memory operators */
        "save",                 OpSave,         0,
        "restore",              OpRestore,      1,
        "vmstatus",             OpDummy,        0,

        /* Misc operators */
        "bind",                 OpBind,         1,
        "usertime",             OpDummy,        0,
        "version",              OpVersion,      0,

        /* Graphics operators */
        "gsave",                OpGSave,        0,
        "grestore",             OpGRestore,     0,
        "grestoreall",          OpGRestoreAll,  0,
        "initgraphics",         OpInitGraphics, 0,
        "setlinewidth",         OpSetStyle,     1,
        "currentlinewidth",     OpGetStyle,     0,
        "setlinecap",           OpNOP,          1,
        "currentlinecap",       OpDummy,        0,
        "setlinejoin",          OpSetStyle,     1,
        "currentlinejoin",      OpGetStyle,     0,
        "setmiterlimit",        OpNOP,          1,
        "currentmiterlimit",    OpDummy,        0,
        "setdash",              OpSetStyle,     2,
        "currentdash",          OpGetStyle,     0,
        "setflat",              OpNOP,          1,
        "currentflat",          OpDummy,        0,
        "setgray",              OpSetStyle,     1,
        "currentgray",          OpGetStyle,     0,
        "sethsbcolor",          OpSetStyle,     3,
        "currenthsbcolor",      OpGetStyle,     0,
        "setrgbcolor",          OpSetStyle,     3,
        "currentrgbcolor",      OpGetStyle,     0,
        "setscreen",            OpNOP,          3,
        "currentscreen",        OpDummy,        0,
        "settransfer",          OpNOP,          1,
        "currenttransfer",      OpDummy,        0,

        /* Coordinate system and matrix operators */
        "matrix",               OpMatrix,       0,
        "initmatrix",           OpInitMatrix,   0,
        "identmatrix",          OpIdmatrix,     1,
        "defaultmatrix",        OpDefaultMatrix,1,
        "currentmatrix",        OpCurrentMat,   1,
        "setmatrix",            OpSetMatrix,    1,
        "translate",            OpTranslate,    2,
        "scale",                OpTranslate,    2,
        "rotate",               OpTranslate,    1,
        "concat",               OpConcat,       1,
        "concatmatrix",         OpConcatMat,    3,
        "transform",            OpXForm,        2,
        "dtransform",           OpXForm,        2,
        "itransform",           OpXForm,        2,
        "idtransform",          OpXForm,        2,
        "invertmatrix",         OpInvertMatrix, 2,

        /* Path construction  operators */
        "newpath",              OpNewPath,      0,
        "currentpoint",         OpCurrPoint,    0,
        "moveto",               OpMoveTo,       2,
        "rmoveto",              OpMoveTo,       2,
        "lineto",               OpMoveTo,       2,
        "rlineto",              OpMoveTo,       2,
        "arc",                  OpArc,          5,
        "arcn",                 OpArc,          5,
        "arcto",                OpArc,          5,
        "curveto",              OpCurveTo,      6,
        "rcurveto",             OpCurveTo,      6,
        "closepath",            OpClosePath,    0,
        "flattenpath",          OpNOP,          0,
        "reversepath",          OpNOP,          0,
        "strokepath",           OpNOP,          0,
        "charpath",             OpNOP,          2,
        "clippath",             OpNOP,          0,
        "pathbbox",             OpPathBBox,     0,

        "pathforall",           OpNOP,          4,
        "initclip",             OpPaint,        0,
        "clip",                 OpPaint,        0,
        "eoclip",               OpPaint,        0,

        /* Painting operators */
        "erasepage",            OpNOP,          0,
        "fill",                 OpPaint,        0,
        "eofill",               OpPaint,        0,
        "stroke",               OpPaint,        0,
        "image",                OpImage,        5,
        "imagemask",            OpImage,        5,

        /* Device setup and output operators */
        "showpage",             OpShowpage,     0,
        "copypage",             OpNOP,          0,
        "banddevice",           OpNOP,          4,
        "framedevice",          OpNOP,          4,
        "nulldevice",           OpNOP,          0,
        "renderbands",          OpNOP,          1,

        /* Character and font operators */
        "definefont",           OpFont,         2,
        "findfont",             OpFont,         1,
        "scalefont",            OpFont,         2,
        "makefont",             OpFont,         2,
        "setfont",              OpFont,         1,
        "currentfont",          OpFont,         0,
        "show",                 OpText,         1,
        "ashow",                OpText,         3,
        "widthshow",            OpText,         4,
        "awidthshow",           OpText,         6,
        "kshow",                OpText,         2,
        "stringwidth",          OpFont,         1,

        /* TBD: Are fontdirectory and standardencoding procedures or vars? */

        /* Font cache operators */
        "cachestatus",          OpCache,        0,
        "setcachedevice",       OpCache,        6,
        "setcharwidth",         OpCache,        2,
        "setcachelimit",        OpCache,        1,

        /* Color PostScript operators */
        "colorimage",           OpImage,        7,
        "setcolorscreen",       OpNOP,          12,
        "currentcolorscreen",   OpDummy,        0,
        "setcolortransfer",     OpNOP,          4,
        "currentcolortransfer", OpDummy,        0,
        "setblackgeneration",   OpNOP,          1,
        "currentblackgeneration", OpDummy,      0,
        "setundercolorremoval", OpNOP,          1,
        "currentundercolorremoveal", OpDummy,   0,
        "setcmykcolor",         OpSetStyle,     4,
        "currentcmykcolor",     OpGetStyle,     0,
    };

/*** EOF opcodes.c ***/
