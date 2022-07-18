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

int MakeFont( char *Name )
{
    static char
        *N_Encoding,            /* 256 array */
        *N_FontMatrix,          /* e.g. [ 1 0 0 1 0 0 ] */
        *N_FontName;            /* e.g. /Helvetica */
    static Var
        N_Name = { TY_NAME, ACC_LITERAL | ACC_UNLIMITED, 0 },
        V_Dict = { TY_DICT, ACC_LITERAL | ACC_UNLIMITED, 0 },
        A_Encoding = { TY_ARRAY, ACC_LITERAL | ACC_READONLY, 256 },
        V_Encoding = { TY_NAME, ACC_LITERAL | ACC_UNLIMITED, 0 },
        V_FontMatrix = { TY_NAME, ACC_LITERAL | ACC_UNLIMITED, 0 },
        V_Mat = { TY_ARRAY, ACC_LITERAL | ACC_UNLIMITED, 6 },
        V_FontName = { TY_NAME,  ACC_LITERAL | ACC_UNLIMITED, 0 };
    static int
        Initialized;
    Var
        *MatV;
    int
        i, e;
    SegPtr
        Mat,
        Res;

    if( !Initialized ) {
        e = StaticName( "Encoding",     &N_Encoding );
        if( e < 0 )     return e;
        V_Encoding.Val.NameVal = N_Encoding;

        e = StaticName( "FontName",     &N_FontName );
        if( e < 0 )     return e;
        V_FontName.Val.NameVal = N_FontName;

        e = StaticName( "FontMatrix",   &N_FontMatrix );
        if( e < 0 )     return e;
        V_FontMatrix.Val.NameVal = N_FontMatrix;

        A_Encoding.Val.ArrVal = StandardEncoding;

        Initialized = 1;
    }

    e = AddName( Name, &Name );
    if( e < 0 )         return e;
    N_Name.Val.NameVal = Name;

    e = CreateDict( 3, &Res );
    if( e < 0 )         return e;
    V_Dict.Val.ArrVal = Res;

    if( !DefaultFont.Seg ) {
        CurrState.CurrFont = DefaultFont = Res;
        e = AddRef( DefaultFont );
        if( e < 0 )     return e;
    }

    e = SetItem( Res, V_FontName, N_Name );
    if( e < 0 )         return e;

    e = AddRef( StandardEncoding );
    if( e < 0 ) return e;
    e = SetItem( Res, V_Encoding, A_Encoding );
    if( e < 0 )         return e;

    /* Create the FontMatrix */
    e = CreateArray( 6, &Mat );
    if( e < 0 )         return e;
    MatV = VarPtr( Mat );
    if( !MatV )         return -E_INTERNAL;
    for( i = 0; i < 6; i++ ) {
        MatV[i] = FloatVar( 0.0 );
    }
    MatV[0] = MatV[3] = FloatVar( 1.0 );
    V_Mat.Val.ArrVal = Mat;
    e = SetItem( Res, V_FontMatrix, V_Mat );
    if( e < 0 )         return e;

    return SetItem( FontDict, N_Name, V_Dict );
}
