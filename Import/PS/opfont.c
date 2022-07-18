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

/* This function looks up names in a dictionary quickly, ignoring */
/* access attributes and only looking at TY_NAMEs */

static int GetKey( char *Name, Var *Dict, Var *Res )
{
    int
        i, e, n;

    if( !Dict ) return -E_INTERNAL;

    /* Get name in hash table */
    e = AddName( Name, &Name );
    if( e < 0 ) return e;

    n = Dict[0].Val.IntVal;
    for( i = 0; i < n; i++ ) {
        if(     (Dict[2*i+1].Type == TY_NAME) &&
                (Dict[2*i+1].Val.NameVal == Name) )
        {
            *Res = Dict[2*i+2];
            return 0;
        }
    }

    return -E_INVALIDFONT;
}


#if 0
/*** Character and font operators ***/

extern int
    ImportType1,                                /* TBD: Put in globals.h... */
    Decrypt( int, unsigned short * );
/* Interesting things found in a font dict */
static int
    Type1Debug = 0,
    lenIV,                      /* From Private */
    PaintType,
    FontType;
static float
    FontMatrix[6],
    FontBBox[4];
static char
    *Encoding[256];
static int
    NumSubrs,
    *SubrLengths;               /* Length of subrs */
static char
    **Subrs;            /* From Private */
static Var
    *CharStrings;

#define TYPE1DEBUG      0

/* Charstring opcode definitions */
#define OP_HSTEM                1       /* y dy hstem */
#define OP_VSTEM                3       /* x dx vstem */
#define OP_VMOVETO              4       /* dy vmoveto */
#define OP_RLINETO              5       /* dx dy rlineto */
#define OP_HLINETO              6       /* dx hlineto */
#define OP_VLINETO              7       /* dy vlineto */
#define OP_RRCURVETO            8       /* dx1 dy1 dx2 dy2 dx3 dy3 rrcurveto */
#define OP_CLOSEPATH            9       /* closepath */
#define OP_CALLSUBR             10      /* # callsubr */
#define OP_RETURN               11      /* return */
#define OP_ESCAPE               12      /* args escape cmd */
#define OP_HSBW                 13      /* sbx wx hsbw */
#define OP_ENDCHAR              14      /* endchar */
#define OP_RMOVETO              21      /* dx dy rmoveto */
#define OP_HMOVETO              22      /* dx hmoveto */
#define OP_VHCURVETO            30      /* dy1 dx2 dy2 dx3 vhcurveto */
#define OP_HVCURVETO            31      /* dx1 dx2 dy2 dy3 hvcurveto */

/* OP_ESCAPE prefixed */
#define ESC_DOTSECTION          0       /* dotsection */
#define ESC_VSTEM3              1       /* x0 dx0 x1 dx1 x2 dx2 vstem3 */
#define ESC_HSTEM3              2       /* y0 dy0 y1 dy1 y2 dy2 hstem3 */
#define ESC_SEAC                6       /* asb adx ady bchar achar seac */
#define ESC_SBW                 7       /* sbx sby wx wy sbw */
#define ESC_DIV                 12      /* num1 num2 div quot */
#define ESC_CALLOTHERSUBR       16      /* arg1 ... argn n # callothersubr */
#define ESC_POP                 17      /* pop */
#define ESC_SETCURRENTPOINT     33      /* x y setcurrentpoint */

#if TYPE1DEBUG
static char
    *OpNames[32] = {
        0, "hstem", 0, "vstem", "vmoveto", "rlineto", "hlineto",
        "vlineto", "rrcurveto", "closepath", "callsubr", "return",
        0, "hsbw", "endchar", 0, 0, 0, 0, 0, 0,
        "rmoveto", "hmoveto", 0, 0, 0, 0, 0, 0, 0,
        "vhcurveto", "hvcurveto"
    },
    *EscNames[34] = {
        "dotsection", "vstem3", "hstem3", 0, 0, 0,
        "seac", "sbw", 0, 0, 0, 0, "div", 0, 0, 0,
        "callothersubr", "pop", 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, "setcurrentpoint"
    };
#endif


static int DecodeCharStr( unsigned char *Str, int Len )
{
#define MAXSTACK        24
#define MAXRECURSE      10
    static float
        XA[7], YA[7],
        Stack[MAXSTACK],
        OtherArgs[MAXSTACK],
        CurrX, CurrY;
    static int
        HaveSEAC = 0,
        NextPop = 0,
        NumOtherArgs = 0,
        Recurse = 0,
        GotCurr = 0,
        NeedMove = 0,
        NumFlex = 0,
        sp = 0;
    unsigned short
        EncryptKey = 4330;
    float
        X0, Y0, X1, Y1, X2, Y2;
    int
        AChar, BChar,
        i, n, e, ch;
    Var
        Val;

    if( Recurse == 0 ) {
        /* Initialize variables */
        HaveSEAC = 0;
        NextPop = 0;
        NumOtherArgs = 0;
        Recurse = 0;
        GotCurr = 0;
        NeedMove = 0;
        NumFlex = 0;
        sp = 0;
    }

    /* Skip initial bytes */
    for( i = 0; i < lenIV; i++ ) {
        (void)Decrypt( Str[i], &EncryptKey );
    }

    /* Decrypt the string */
    for( /* NO INIT */; i < Len; i++ ) {
        ch = Decrypt( Str[i], &EncryptKey );
        if( ch < 32 ) {
#if TYPE1DEBUG
            if( Type1Debug && OpNames[ch] ) {
                printf( "%s\n", OpNames[ch] );
            }
#endif
            switch( ch ) {
            case OP_HSTEM :
            case OP_VSTEM :
            case OP_CLOSEPATH :
                /* ignore */
                sp = 0;
                break;
            case OP_VMOVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 1 )    return -E_INVALIDFONT;
                CurrY += Stack[0];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_RLINETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 2 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                CurrX += Stack[0];      CurrY += Stack[1];
                e = PV_CharLineTo( CurrX, CurrY );
                if( e < 0 )     return e;
                sp = 0;
                break;
            case OP_HLINETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 1 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                CurrX += Stack[0];
                e = PV_CharLineTo( CurrX, CurrY );
                if( e < 0 )     return e;
                sp = 0;
                break;
            case OP_VLINETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 1 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                CurrY += Stack[0];
                e = PV_CharLineTo( CurrX, CurrY );
                if( e < 0 )     return e;
                sp = 0;
                break;
            case OP_RRCURVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 6 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                CurrX += Stack[0];      CurrY += Stack[1];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[2];      CurrY += Stack[3];
                X1 = CurrX;             Y1 = CurrY;
                CurrX += Stack[4];      CurrY += Stack[5];
                X2 = CurrX;             Y2 = CurrY;
                e = PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                if( e < 0 )     return e;
                sp = 0;
                break;
            case OP_CALLSUBR :
                if( Recurse >= MAXRECURSE )     return -E_INVALIDFONT;
                n = Stack[--sp];
                if( (n < 0) || (n >= NumSubrs) )        return -E_INVALIDFONT;

                Recurse++;
                e = DecodeCharStr( (unsigned char *)Subrs[n], SubrLengths[n] );
                Recurse--;

                if( e < 0 )     return e;
                break;
            case OP_RETURN :
                return 0;
            case OP_ESCAPE :
                ch = Decrypt( Str[++i], &EncryptKey );
#if TYPE1DEBUG
                if( Type1Debug && EscNames[ch] ) {
                    printf( " %s\n", EscNames[ch] );
                }
#endif
                switch( ch ) {
                case ESC_DOTSECTION :
                case ESC_VSTEM3 :
                case ESC_HSTEM3 :
                    /* Ignore */
                    sp = 0;
                    break;
                case ESC_SEAC :
                    if( sp < 5 )        return -E_INVALIDFONT;
                    if( Recurse >= MAXRECURSE ) return -E_INVALIDFONT;
                    HaveSEAC = 1;
                    CurrX += Stack[1];  CurrY += Stack[2];
                    BChar = Stack[3];   AChar = Stack[4];
                    e = GetKey( PSEncoding[AChar], CharStrings, &Val );
                    if( (e < 0) || (Val.Type != TY_STRING) )
                        return 0;

                    Recurse++;
                    e = DecodeCharStr( (unsigned char *)StrPtr( Val.Val.ArrVal ),
                                                Val.NumElems );
                    Recurse--;

                    if( e < 0 ) return e;

                    e = GetKey( PSEncoding[BChar], CharStrings, &Val );
                    if( (e < 0) || (Val.Type != TY_STRING) )
                        return 0;

                    Recurse++;
                    e = DecodeCharStr( (unsigned char *)StrPtr( Val.Val.ArrVal ),
                                                Val.NumElems );
                    Recurse--;

                    if( e < 0 ) return e;
                    sp = 0;
                    break;
                case ESC_SBW :
                    if( sp < 4 )        return -E_INVALIDFONT;
                    if( HaveSEAC ) {
                        HaveSEAC = 0;
                        /*CurrX += Stack[0];*/
                        /*CurrY += Stack[1];*/
                    }
                    else {
                        CurrX = Stack[0];       CurrY = Stack[1];
                        PV_CharSize( Stack[2], Stack[3] );
                    }
                    GotCurr = NeedMove = 1;
                    sp = 0;
                    break;
                case ESC_DIV :
                    if( sp < 2 )        return -E_INVALIDFONT;
                    X1 = Stack[--sp];
                    X0 = Stack[--sp];
                    if( X1 == 0.0 )     return -E_INVALIDFONT;
                    Stack[sp++] = X0 / X1;
                    sp = 0;
                    break;
                case ESC_CALLOTHERSUBR :
                    if( sp < 2 )        return -E_INVALIDFONT;
                    n = Stack[--sp];
                    NumOtherArgs = Stack[--sp];
                    if( sp < NumOtherArgs )     return -E_INVALIDFONT;

                    sp -= NumOtherArgs;
                    for( e = 0; e < NumOtherArgs; e++ ) {
                        OtherArgs[e] = Stack[sp+e];
                    }
                    NextPop = 0;
                    switch( n ) {
                    case 0 :    /* End flex */
                        if( NumFlex < 7 )       return -E_INVALIDFONT;
                        PV_CharCurveTo( XA[1],YA[1],XA[2],YA[2],XA[3],YA[3] );
                        PV_CharCurveTo( XA[4],YA[4],XA[5],YA[5],XA[6],YA[6] );
                        NumOtherArgs = 2;
                        OtherArgs[0] = XA[6];
                        OtherArgs[1] = YA[6];
                        NeedMove = 0;
                        break;
                    case 1 :    /* Start flex */
                        if( NeedMove ) {
                            NeedMove = 0;
                            e = PV_CharMoveTo( CurrX, CurrY );
                            if( e < 0 ) return e;
                        }
                        NumFlex = 0;
                        break;
                    case 2 :    /* More flex */
                        XA[NumFlex] = CurrX;    YA[NumFlex] = CurrY;
                        NumFlex++;
                        break;
                    case 3 :    /* Hint replacement */
                        OtherArgs[0] = 3;
                        break;
                    }
                    break;
                case ESC_POP :
                    if( (NextPop >= NumOtherArgs) || (sp >= MAXSTACK) )
                        return -E_INVALIDFONT;
                    Stack[sp++] = OtherArgs[NextPop++];
                    break;
                case ESC_SETCURRENTPOINT :
                    if( sp < 2 )        return -E_INVALIDFONT;
                    CurrX = Stack[0];
                    CurrY = Stack[1];
                    GotCurr = 1;
                    sp = 0;
                    break;
                }
                break;
            case OP_HSBW :
                if( HaveSEAC ) {
                    HaveSEAC = 0;
                    /*CurrX += Stack[0];*/
                }
                else {
                    CurrX = Stack[0];   CurrY = 0.0;
                    PV_CharSize( Stack[1], 0.0 );
                }
                GotCurr = NeedMove = 1;
                sp = 0;
                break;
            case OP_ENDCHAR :
                sp = 0;
                return 0;
            case OP_RMOVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 2 )    return -E_INVALIDFONT;
                CurrX += Stack[0];
                CurrY += Stack[1];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_HMOVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 1 )    return -E_INVALIDFONT;
                CurrX += Stack[0];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_VHCURVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 4 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                                        CurrY += Stack[0];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[1];      CurrY += Stack[2];
                X1 = CurrX;             Y1 = CurrY;
                CurrX += Stack[3];
                X2 = CurrX;             Y2 = CurrY;
                e = PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                if( e < 0 )     return e;
                sp = 0;
                break;
            case OP_HVCURVETO :
                if( !GotCurr )  return -E_INVALIDFONT;
                if( sp < 4 )    return -E_INVALIDFONT;
                if( NeedMove ) {
                    NeedMove = 0;
                    e = PV_CharMoveTo( CurrX, CurrY );
                    if( e < 0 ) return e;
                }
                CurrX += Stack[0];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[1];      CurrY += Stack[2];
                X1 = CurrX;             Y1 = CurrY;
                                        CurrY += Stack[3];
                X2 = CurrX;             Y2 = CurrY;
                e = PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                if( e < 0 )     return e;
                sp = 0;
                break;
            }
        }
        else if( ch < 247 ) {
            n = ch - 139;
            if( sp >= MAXSTACK )        return -E_INVALIDFONT;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
        else if( ch < 251 ) {
            n = (ch - 247) * 256;
            ch = Decrypt( Str[++i], &EncryptKey );
            n += ch + 108;
            if( sp >= MAXSTACK )        return -E_INVALIDFONT;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
        else if( ch < 255 ) {
            n = -(ch - 251) * 256;
            ch = Decrypt( Str[++i], &EncryptKey );
            n -= ch + 108;
            if( sp >= MAXSTACK )        return -E_INVALIDFONT;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
        else {
            ch = Decrypt( Str[++i], &EncryptKey );
            n = ch << 24;
            ch = Decrypt( Str[++i], &EncryptKey );
            n |= ch << 16;
            ch = Decrypt( Str[++i], &EncryptKey );
            n |= ch << 8;
            ch = Decrypt( Str[++i], &EncryptKey );
            n |= ch;
            if( sp >= MAXSTACK )        return -E_INVALIDFONT;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
    }

    return 0;
}
#endif


static int DefineFont( Var Name, Var Dict )
{
#if 1
    int
        e;

    /* Push the result */
    OpStack[OpStackSize++] = Dict;

    if( Dict.Type != TY_DICT ) {
        return -E_TYPECHECK;
    }

    /* Add it to the font dictionary */
    e = AddRef( Dict.Val.ArrVal );
    if( e < 0 ) return e;
    return SetItem( FontDict, Name, Dict );

#else
    char
        *FontName;
    int
        i, e, NameLen;
    Var
        *Ptr,
        Val;
    Var
        *TempPtr,
        *DictPtr;


    /* Push the result */
    OpStack[OpStackSize++] = Dict;

    /* Do type checking */
    if( Name.Type == TY_NAME ) {
        FontName = Name.Val.NameVal;
        NameLen = strlen( FontName );
    }
    else if( Name.Type == TY_STRING ) {
        FontName = StrPtr( Name.Val.ArrVal );
        NameLen = Name.NumElems;
    }
    else if( ImportType1 ) {
        return -E_TYPECHECK;
    }

    if( Dict.Type != TY_DICT ) {
        return -E_TYPECHECK;
    }

    if( !ImportType1 ) {
        /* Add it to the font dictionary */
        e = AddRef( Dict.Val.ArrVal );
        if( e < 0 )     return e;
        return SetItem( FontDict, Name, Dict );
    }

    /* Get the interesting things */
    DictPtr = VarPtr( Dict.Val.ArrVal );

    e = GetKey( "FontType", DictPtr, &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_INT )    return -E_INVALIDFONT;
    FontType = Val.Val.IntVal;
    if( FontType != 1 ) { PV_NotType1(); return 0; }

    e = GetKey( "PaintType", DictPtr, &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_INT )    return -E_INVALIDFONT;
    PaintType = Val.Val.IntVal;

    e = GetKey( "FontMatrix", DictPtr, &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_ARRAY )  return -E_INVALIDFONT;
    if( Val.NumElems < 6 )      return -E_INVALIDFONT;
    Ptr = VarPtr( Val.Val.ArrVal );
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT ) {
            FontMatrix[i] = Ptr[i].Val.IntVal;
        }
        else if( Ptr[i].Type == TY_REAL ) {
            FontMatrix[i] = Ptr[i].Val.FloatVal;
        }
        else {
            return -E_INVALIDFONT;
        }
    }

    e = GetKey( "FontBBox", DictPtr, &Val );
    if( e < 0 ) {
        FontBBox[0] = FontBBox[1] = 0;
        FontBBox[2] = FontBBox[3] = 1000;
    }
    else {
        if( Val.NumElems < 4 )  return -E_INVALIDFONT;
        Ptr = VarPtr( Val.Val.ArrVal );
        for( i = 0; i < 4; i++ ) {
            if( Ptr[i].Type == TY_INT ) {
                FontBBox[i] = Ptr[i].Val.IntVal;
            }
            else if( Ptr[i].Type == TY_REAL ) {
                FontBBox[i] = Ptr[i].Val.FloatVal;
            }
            else {
                return -E_INVALIDFONT;
            }
        }
    }

    e = GetKey( "Encoding", DictPtr, &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_ARRAY )  return -E_INVALIDFONT;
    if( Val.NumElems < 256 )    return -E_INVALIDFONT;
    Ptr = VarPtr( Val.Val.ArrVal );
    for( i = 0; i < 256; i++ ) {
        if( Ptr[i].Type != TY_NAME )    return -E_INVALIDFONT;
        Encoding[i] = Ptr[i].Val.NameVal;
    }

    e = GetKey( "Private", DictPtr, &Val );
    if( e >= 0 ) {
        if( Val.Type != TY_DICT )       return -E_INVALIDFONT;
        TempPtr = VarPtr( Val.Val.ArrVal );

        e = GetKey( "lenIV", TempPtr, &Val );
        if( e < 0 ) {
            lenIV = 4;
        }
        else {
            if( Val.Type != TY_INT )    return -E_INVALIDFONT;
            lenIV = Val.Val.IntVal;
        }

        e = GetKey( "Subrs", TempPtr, &Val );
        if( e < 0 ) {
            NumSubrs = 0;
        }
        else {
            if( Val.Type != TY_ARRAY )  return -E_INVALIDFONT;
            NumSubrs = Val.NumElems;
            Subrs = MALLOC( NumSubrs * sizeof(char *) );
            if( !Subrs )        return -E_VMERROR;
            SubrLengths = MALLOC( NumSubrs * sizeof(int) );
            if( !SubrLengths )  return -E_VMERROR;
            Ptr = VarPtr( Val.Val.ArrVal );
            for( i = 0; i < NumSubrs; i++ ) {
                if( Ptr[i].Type != TY_STRING )  return -E_INVALIDFONT;
                SubrLengths[i] = Ptr[i].NumElems;
                Subrs[i] = StrPtr( Ptr[i].Val.ArrVal );
            }
        }
    }
    else {
        lenIV = 4;
        NumSubrs = 0;
    }

    e = GetKey( "CharStrings", DictPtr, &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_DICT )   return -E_INVALIDFONT;
    CharStrings = VarPtr( Val.Val.ArrVal );

    if( PV_BeginFont( FontName, NameLen, FontBBox, FontMatrix ) < 0 ) {
        return 0;
    }

    e = GetKey( "FontInfo", DictPtr, &Val );
    if( !e && (Val.Type == TY_DICT) ) {
        e = GetKey( "Notice", VarPtr( Val.Val.ArrVal ), &Val );
        if( !e && (Val.Type == TY_STRING) ) {
            e = PV_Copyright( StrPtr(Val.Val.ArrVal), Val.NumElems );
            if( !e ) {
                (void)PV_EndFont( 0 );  return 0;
            }
        }
    }

    /* Actually decode the charstrings */
    for( i = 0; i < 256; i++ ) {
        if( strcmp( Encoding[i], ".notdef" ) == 0 )     continue;
        e = GetKey( Encoding[i], CharStrings, &Val );
        if( e < 0 )     continue;
        if( Val.Type != TY_STRING )     continue;

        PV_BeginChar( i );
        e = DecodeCharStr( (unsigned char *)StrPtr( Val.Val.ArrVal ),
                                Val.NumElems );
        if( e < 0 )     { (void)PV_EndFont( 0 ); return e; }
        e = PV_EndChar();
        if( e < 0 )     { (void)PV_EndFont( 0 ); return e; }
    }

    if( NumSubrs ) {
        FREE( SubrLengths );
        FREE( Subrs );
    }

    return PV_EndFont( 1 );
#endif
}


int OpFont( int Op )
{
    SegPtr
        Dict;
    Var
        MatName, Mat,
        Op1, Op2,
        *Src, *Dst,
        *Res;
    static float
        NewMat[6],
        OrigMat[6],
        DstMat[6];
    int
        i, n, e;

    if( OpTable[Op].NumArgs > 0 ) {
        Op1 = OpStack[--OpStackSize];
    }
    if( OpTable[Op].NumArgs > 1 ) {
        Op2 = OpStack[--OpStackSize];
    }

    switch( Op ) {
    case OP_DEFINEFONT :
        return DefineFont( Op2, Op1 );

    case OP_SCALEFONT :
    case OP_MAKEFONT :
        if( Op2.Type != TY_DICT ) {
            return -E_TYPECHECK;
        }
        if( Op == OP_MAKEFONT ) {
            if( Op1.Type != TY_ARRAY ) {
                return -E_TYPECHECK;
            }
            if( Op1.NumElems != 6 ) {
                return -E_RANGECHECK;
            }
            Src = VarPtr( Op1.Val.ArrVal );
            if( !Src )  return -E_INTERNAL;
            for( i = 0; i < 6; i++ ) {
                if( Src[i].Type == TY_INT ) {
                    NewMat[i] = Src[i].Val.IntVal;
                }
                else if( Src[i].Type == TY_REAL ) {
                    NewMat[i] = Src[i].Val.FloatVal;
                }
                else {
                    return -E_TYPECHECK;
                }
            }
            e = DestroySeg( Op1.Val.ArrVal );
            if( e < 0 ) return e;
        }
        else {
            if( Op1.Type == TY_INT ) {
                Op1.Type = TY_REAL;
                Op1.Val.FloatVal = Op1.Val.IntVal;
            }
            if( Op1.Type != TY_REAL ) {
                return -E_TYPECHECK;
            }
            NewMat[1] = NewMat[2] = NewMat[4] = NewMat[5] = 0.0;
            NewMat[0] = NewMat[3] = Op1.Val.FloatVal;
        }

        /* Copy the font dictionary */
        e = CreateDict( MaxDictSize(Op2.Val.ArrVal), &Dict );
        if( e < 0 )     return e;
        n = 2*CurrDictSize( Op2.Val.ArrVal ) + 1;
        Src = VarPtr( Op2.Val.ArrVal );
        if( !Src )      return -E_INTERNAL;
        Dst = VarPtr( Dict );
        if( !Dst )      return -E_INTERNAL;
        for( i = 0; i < n; i++ ) {
            if( IS_COMPOSITE(Src[i].Type) ) {
                e = AddRef( Src[i].Val.ArrVal );
                if( e < 0 )     return e;
            }
            Dst[i] = Src[i];
        }

        /* Find the font matrix */
        e = GetKey( "FontMatrix", Src, &Mat );
        if( e < 0 )     return e;
        if( Mat.Type != TY_ARRAY ) {
            return -E_TYPECHECK;
        }
        if( Mat.NumElems != 6 )         return -E_RANGECHECK;
        Src = VarPtr( Mat.Val.ArrVal );
        if( !Src )      return -E_INTERNAL;
        for( i = 0; i < 6; i++ ) {
            if( Src[i].Type == TY_INT ) {
                OrigMat[i] = Src[i].Val.IntVal;
            }
            else if( Src[i].Type == TY_REAL ) {
                OrigMat[i] = Src[i].Val.FloatVal;
            }
            else {
                return -E_TYPECHECK;
            }
        }

        /* Get the new matrix */
        MatMult( DstMat, NewMat, OrigMat );
        e = CreateArray( 6, &Mat.Val.ArrVal );
        if( e < 0 )     return e;
        Dst = VarPtr( Mat.Val.ArrVal );
        if( !Dst )      return -E_INTERNAL;
        for( i = 0; i < 6; i++ ) {
            Dst[i] = FloatVar( DstMat[i] );
        }

        /* Set the matrix */
        MatName.Type = TY_NAME;
        MatName.NumElems = 0;
        MatName.AccType = ACC_UNLIMITED | ACC_LITERAL;
        e = StaticName( "FontMatrix", &MatName.Val.NameVal );
        if( e < 0 )     return e;
        e = SetItem( Dict, MatName, Mat );
        if( e < 0 )     return e;
        DestroySeg( Op2.Val.ArrVal );

        /* Return the result */
        e = AddRef( Dict );
        if( e < 0 )     return e;

        Mat.Type = TY_DICT;
        Mat.NumElems = 0;
        Mat.AccType = ACC_UNLIMITED | ACC_LITERAL;
        Mat.Val.ArrVal = Dict;
        return Push( Mat );

    case OP_CURRENTFONT :
        e = AddRef( CurrState.CurrFont );
        if( e < 0 )     return e;
        Mat.Type = TY_DICT;
        Mat.NumElems = 0;
        Mat.AccType = ACC_UNLIMITED | ACC_LITERAL;
        Mat.Val.ArrVal = CurrState.CurrFont;
        return Push( Mat );

    case OP_SETFONT :
        if( Op1.Type != TY_DICT )       return -E_TYPECHECK;
        e = DestroySeg( CurrState.CurrFont );
        if( e < 0 )     return e;
        CurrState.CurrFont = Op1.Val.ArrVal;
        return 0;

    case OP_FINDFONT :
        e = FindElem( FontDict, Op1, &Res );
        if( e < 0 )     return e;

        if( !Res ) {
            /* Substitute default font */
            Res = &Op2;
            Op2.Type = TY_DICT; Op2.AccType = ACC_UNLIMITED | ACC_LITERAL;
            Op2.NumElems = 0;   Op2.Val.ArrVal = DefaultFont;
        }

        if( IS_COMPOSITE(Res->Type) ) {
            e = AddRef( Res->Val.ArrVal );
            if( e < 0 ) return e;
        }
        if( IS_COMPOSITE(Op1.Type) ) {
            e = DestroySeg( Op1.Val.ArrVal );
            if( e < 0 ) return e;
        }

        RESULT(*Res);

    case OP_STRINGWIDTH :
        OpStack[OpStackSize++] = FloatVar( 0.0 );
        return Push( FloatVar( 0.0 ) );
    }

    /* NOTREACHED */
    return 0;
}


int OpText( int Op )
{
    char
        *s, *Name;
    int
        i, e, n;
    Var
        *Ptr, Val;
    float
        Matrix[6];

    switch( Op ) {
    case OP_SHOW :
        Val = OpStack[--OpStackSize];
        break;
    case OP_ASHOW :
        Val = OpStack[--OpStackSize];
        --OpStackSize;
        --OpStackSize;
        break;
    case OP_WIDTHSHOW :
        Val = OpStack[--OpStackSize];
        --OpStackSize;
        --OpStackSize;
        --OpStackSize;
        break;
    case OP_AWIDTHSHOW :
        Val = OpStack[--OpStackSize];
        --OpStackSize;
        --OpStackSize;
        --OpStackSize;
        --OpStackSize;
        --OpStackSize;
        break;
    case OP_KSHOW :
        Val = OpStack[--OpStackSize];
        --OpStackSize;
        break;
    }

    if( Val.Type == TY_STRING ) {
        n = Val.NumElems;
        s = StrPtr( Val.Val.ArrVal );
    }
    else if( Val.Type == TY_NAME ) {
        s = Val.Val.NameVal;
        n = strlen( s );
    }
    else {
        return -E_TYPECHECK; 
    }

    e = GetKey( "FontName", VarPtr( CurrState.CurrFont ), &Val );
    if( e < 0 ) return e;
    if( Val.Type == TY_STRING ) {
        Name = StrPtr( Val.Val.ArrVal );
    }
    else if( Val.Type == TY_NAME ) {
        Name = Val.Val.NameVal;
    }
    else {
        return -E_TYPECHECK;
    }

    e = GetKey( "FontMatrix", VarPtr( CurrState.CurrFont ), &Val );
    if( e < 0 ) return e;
    if( Val.Type != TY_ARRAY )  return -E_TYPECHECK;
    if( Val.NumElems != 6 )     return -E_RANGECHECK;
    Ptr = VarPtr( Val.Val.ArrVal );
    if( !Ptr )  return -E_INTERNAL;
    for( i = 0; i < 6; i++ ) {
        if( Ptr[i].Type == TY_INT ) {
            Matrix[i] = Ptr[i].Val.IntVal;
        }
        else if( Ptr[i].Type == TY_REAL ) {
            Matrix[i] = Ptr[i].Val.FloatVal;
        }
        else {
            return -E_TYPECHECK;
        }
    }

    PV_String( s, n, Name, Matrix );
    return 0;
}


/*** EOF opfont.c ***/
