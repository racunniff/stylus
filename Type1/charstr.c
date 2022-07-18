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
#include "type1.h"

#define TYPE1DEBUG      0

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


int DecodeCharStr( Font *WhichFont, unsigned char *Str, int Len )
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
                if( !GotCurr )  return -1;
                if( sp < 1 )    return -1;
                CurrY += Stack[0];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_RLINETO :
                if( !GotCurr )  return -1;
                if( sp < 2 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                CurrX += Stack[0];      CurrY += Stack[1];
                PV_CharLineTo( CurrX, CurrY );
                sp = 0;
                break;
            case OP_HLINETO :
                if( !GotCurr )  return -1;
                if( sp < 1 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                CurrX += Stack[0];
                PV_CharLineTo( CurrX, CurrY );
                sp = 0;
                break;
            case OP_VLINETO :
                if( !GotCurr )  return -1;
                if( sp < 1 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                CurrY += Stack[0];
                PV_CharLineTo( CurrX, CurrY );
                sp = 0;
                break;
            case OP_RRCURVETO :
                if( !GotCurr )  return -1;
                if( sp < 6 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                CurrX += Stack[0];      CurrY += Stack[1];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[2];      CurrY += Stack[3];
                X1 = CurrX;             Y1 = CurrY;
                CurrX += Stack[4];      CurrY += Stack[5];
                X2 = CurrX;             Y2 = CurrY;
                PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                sp = 0;
                break;
            case OP_CALLSUBR :
                if( Recurse >= MAXRECURSE ) {
                    /* TBD: Is this a bad error? */
                    /* return -1; */
                    break;
                }
                n = Stack[--sp];
                if( (n < 0) || (n >= NumSubrs) )        return -1;

                Recurse++;
                e = DecodeCharStr( WhichFont, Subrs[n], SubrLengths[n] );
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
                    if( sp < 5 ) {
                        return -1;
                    }
                    if( Recurse >= MAXRECURSE ) {
                        /*return -1;*/
                        break;
                    }
                    HaveSEAC = 1;
                    CurrX += Stack[1];  CurrY += Stack[2];
                    BChar = Stack[3];   AChar = Stack[4];

                    Recurse++;
                    e = DecodeCharStr(  WhichFont,
                                        PSCharStrings[AChar],
                                        PSCharLengths[AChar] );
                    Recurse--;

                    if( e < 0 ) {
                        return e;
                    }

                    Recurse++;
                    e = DecodeCharStr(  WhichFont,
                                        PSCharStrings[BChar],
                                        PSCharLengths[BChar] );
                    Recurse--;

                    if( e < 0 ) {
                        return e;
                    }
                    sp = 0;
                    break;
                case ESC_SBW :
                    if( sp < 4 )        return -1;
                    if( HaveSEAC ) {
                        HaveSEAC = 0;
                        /*CurrX += Stack[0];*/
                        /*CurrY += Stack[1];*/
                    }
                    else {
                        CurrX = Stack[0];       CurrY = Stack[1];
                        PV_CharSize( WhichFont, Stack[2], Stack[3] );
                    }
                    GotCurr = NeedMove = 1;
                    sp = 0;
                    break;
                case ESC_DIV :
                    if( sp < 2 )        return -1;
                    X1 = Stack[--sp];
                    X0 = Stack[--sp];
                    if( X1 == 0.0 )     return -1;
                    Stack[sp++] = X0 / X1;
                    /* sp = 0; */       /* TBD: This is a bug, I think... */
                    break;
                case ESC_CALLOTHERSUBR :
                    if( sp < 2 )        return -1;
                    n = Stack[--sp];
                    NumOtherArgs = Stack[--sp];
                    if( sp < NumOtherArgs )     return -1;

                    sp -= NumOtherArgs;
                    for( e = 0; e < NumOtherArgs; e++ ) {
                        OtherArgs[e] = Stack[sp+e];
                    }
                    NextPop = 0;
                    switch( n ) {
                    case 0 :    /* End flex */
                        if( NumFlex < 7 )       return -1;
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
                            PV_CharMoveTo( CurrX, CurrY );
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
                        return -1;
                    Stack[sp++] = OtherArgs[NextPop++];
                    break;
                case ESC_SETCURRENTPOINT :
                    if( sp < 2 )        return -1;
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
                    PV_CharSize( WhichFont, Stack[1], 0.0 );
                }
                GotCurr = NeedMove = 1;
                sp = 0;
                break;
            case OP_ENDCHAR :
                sp = 0;
                return 0;
            case OP_RMOVETO :
                if( !GotCurr )  return -1;
                if( sp < 2 )    return -1;
                CurrX += Stack[0];
                CurrY += Stack[1];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_HMOVETO :
                if( !GotCurr )  return -1;
                if( sp < 1 )    return -1;
                CurrX += Stack[0];
                NeedMove = 1;
                sp = 0;
                break;
            case OP_VHCURVETO :
                if( !GotCurr )  return -1;
                if( sp < 4 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                                        CurrY += Stack[0];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[1];      CurrY += Stack[2];
                X1 = CurrX;             Y1 = CurrY;
                CurrX += Stack[3];
                X2 = CurrX;             Y2 = CurrY;
                PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                sp = 0;
                break;
            case OP_HVCURVETO :
                if( !GotCurr )  return -1;
                if( sp < 4 )    return -1;
                if( NeedMove ) {
                    NeedMove = 0;
                    PV_CharMoveTo( CurrX, CurrY );
                }
                CurrX += Stack[0];
                X0 = CurrX;             Y0 = CurrY;
                CurrX += Stack[1];      CurrY += Stack[2];
                X1 = CurrX;             Y1 = CurrY;
                                        CurrY += Stack[3];
                X2 = CurrX;             Y2 = CurrY;
                PV_CharCurveTo( X0, Y0, X1, Y1, X2, Y2 );
                sp = 0;
                break;
            }
        }
        else if( ch < 247 ) {
            n = ch - 139;
            if( sp >= MAXSTACK )        return -1;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
        else if( ch < 251 ) {
            n = (ch - 247) * 256;
            ch = Decrypt( Str[++i], &EncryptKey );
            n += ch + 108;
            if( sp >= MAXSTACK )        return -1;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
        else if( ch < 255 ) {
            n = -(ch - 251) * 256;
            ch = Decrypt( Str[++i], &EncryptKey );
            n -= ch + 108;
            if( sp >= MAXSTACK )        return -1;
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
            if( sp >= MAXSTACK )        return -1;
            Stack[sp++] = n;
#if TYPE1DEBUG
            if( Type1Debug )    printf( "%d ", n );
#endif
        }
    }

    return 0;
}

/*** EOF charstr.c ***/
