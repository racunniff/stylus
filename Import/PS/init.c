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

SegPtr
    StatusDict,
    ErrorDict,
    DollarError,
    OStack,
    EStack,
    DStack,
    FontDict,
    DefaultFont,
    SystemDict,
    UserDict,
    StandardEncoding;
Var
    SystemDictVar = { TY_DICT, ACC_READONLY|ACC_LITERAL, 0 },
    UserDictVar = { TY_DICT, ACC_READONLY|ACC_LITERAL, 0 },
    FontDictVar = { TY_DICT, ACC_UNLIMITED|ACC_LITERAL, 0 },
    StatusDictVar = { TY_DICT, ACC_READONLY|ACC_LITERAL, 0 };
char
    *PSEncoding[256],
    *ErrNames[] = {
        "",             /* Success code */
        "internal",
        "dictfull",
        "dictstackoverflow",
        "dictstackunderflow",
        "execstackoverflow",
        "interrupt",
        "invalidaccess",
        "invalidexit",
        "invalidfileaccess",
        "invalidfont",
        "invalidrestore",
        "ioerror",
        "limitcheck",
        "nocurrentpoint",
        "rangecheck",
        "stackoverflow",
        "stackunderflow",
        "syntaxerror",
        "timeout",
        "typecheck",
        "undefined",
        "undefinedfilename",
        "undefinedresult",
        "unmatchedmark",
        "unregistered",
        "VMerror"
    };
float
    AllPaths[MAXPATH*2];
char
    AllIndicators[MAXPATH];
GState
    CurrState = {
        {10.0,0.0, 0.0,10.0, 0.0,0.0},  /* CTM */
        {0.10,0.0, 0.0,0.10, 0.0,0.0},  /* ICTM */
        0.0, 0.0,                       /* XY */
        0.0, 0.0, 0.0, 1.0,             /* CMYK */
        1.0,                            /* Width */
        AllPaths,                       /* Current path */
        {0.0},                          /* Dash */
        AllIndicators,                  /* Indicators */
        0, 0, MAXPATH,                  /* PathBot, NumPath, MaxPath */
        {0,0},                          /* Font */
        1, 0, 0, 0, 0,          /* ICTM_Valid, NumDash, LineJoin, PathMod */
    },
    GSaveStack[MAXGSAVES];
int
    NumGSave = -1;

static void
    MakeEncoding( Var * );

int Initialize( void )
{
    int
        i, e;
    static Var
        TrueVar = { TY_BOOL, ACC_UNLIMITED|ACC_LITERAL, 0, 1 },
        FalseVar = { TY_BOOL, ACC_UNLIMITED|ACC_LITERAL, 0, 0 };
    Var
        *Ptr;
    static Var
        Arr = {TY_ARRAY, ACC_READONLY|ACC_LITERAL, 0},
        Key = {TY_NAME, ACC_UNLIMITED, 0},
        Val = {TY_OP, ACC_UNLIMITED, 0};

    e = CreateDict( MAXSYSTEMDICT, &SystemDict );
    if( e < 0 ) return e;

    e = CreateDict( MAXUSERDICT, &UserDict );
    if( e < 0 ) return e;

    e = CreateDict( 1, &StatusDict );
    if( e < 0 ) return e;

    SystemDictVar.Val.ArrVal = SystemDict;
    UserDictVar.Val.ArrVal = UserDict;
    StatusDictVar.Val.ArrVal = StatusDict;

    e = StaticName( "systemdict", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, SystemDictVar );
    if( e < 0 ) return e;

    e = StaticName( "userdict", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, UserDictVar );
    if( e < 0 ) return e;

    e = StaticName( "statusdict", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, StatusDictVar );
    if( e < 0 ) return e;

    e = StaticName( "true", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, TrueVar );
    if( e < 0 ) return e;

    e = StaticName( "false", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, FalseVar );
    if( e < 0 ) return e;

    e = StaticName( "null", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, NullVar );
    if( e < 0 ) return e;

    /* Create the standard encoding vector */
    e = CreateArray( 256, &StandardEncoding );
    if( e < 0 ) return e;
    Ptr = VarPtr( StandardEncoding );
    MakeEncoding( Ptr );
    Arr.NumElems = 256;
    Arr.Val.ArrVal = StandardEncoding;
    e = StaticName( "StandardEncoding", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, Arr );
    if( e < 0 ) return e;

    /* Create the font dictionary */
    e = CreateDict( MAXFONTS, &FontDict );
    if( e < 0 ) return e;
    e = MakeFont( "Times-Roman" );
    if( e < 0 ) return e;
    e = MakeFont( "Times-Italic" );
    if( e < 0 ) return e;
    e = MakeFont( "Times-Bold" );
    if( e < 0 ) return e;
    e = MakeFont( "Times-BoldItalic" );
    if( e < 0 ) return e;
    e = MakeFont( "Helvetica" );
    if( e < 0 ) return e;
    e = MakeFont( "Helvetica-Oblique" );
    if( e < 0 ) return e;
    e = MakeFont( "Helvetica-Bold" );
    if( e < 0 ) return e;
    e = MakeFont( "Helvetica-BoldOblique" );
    if( e < 0 ) return e;
    e = MakeFont( "Courier" );
    if( e < 0 ) return e;
    e = MakeFont( "Courier-Oblique" );
    if( e < 0 ) return e;
    e = MakeFont( "Courier-Bold" );
    if( e < 0 ) return e;
    e = MakeFont( "Courier-BoldOblique" );
    if( e < 0 ) return e;

    FontDictVar.Val.ArrVal = FontDict;
    e = StaticName( "FontDirectory", &Key.Val.NameVal );
    if( e < 0 ) return e;
    e = SetItem( SystemDict, Key, FontDictVar );
    if( e < 0 ) return e;
    
    for( i = 1; i < (((int)OP_END_OP)-1); i++ ) {
        if( OpTable[i].OpName ) {
            e = StaticName( OpTable[i].OpName, &Key.Val.NameVal );
            if( e < 0 ) return e;
            Val.Val.IntVal = i;
            e = SetItem( SystemDict, Key, Val );
            if( e < 0 ) return e;
        }
    }

    Ptr = VarPtr( SystemDict );
    Ptr[0].AccType = ACC_READONLY | ACC_LITERAL;

    e = PushDict( SystemDict );
    if( e < 0 ) return e;

    e = PushDict( UserDict );
    if( e < 0 ) return e;

    return 0;
}


static void MakeEncoding( Var *Ptr )
{
    int
        i;

    for( i = 0; i < 256; i++ ) {
        Ptr[i].Type = TY_NAME;
        Ptr[i].AccType = ACC_UNLIMITED | ACC_LITERAL;
        Ptr[i].NumElems = 0;
    }
    (void)StaticName( ".notdef",        &Ptr[  0].Val.NameVal );
    for( i = 1; i < 32; i++ )           Ptr[i] = Ptr[0];
    (void)StaticName( "space",          &Ptr[ 32].Val.NameVal );
    (void)StaticName( "exclam",         &Ptr[ 33].Val.NameVal );
    (void)StaticName( "quotedbl",       &Ptr[ 34].Val.NameVal );
    (void)StaticName( "numbersign",     &Ptr[ 35].Val.NameVal );
    (void)StaticName( "dollar",         &Ptr[ 36].Val.NameVal );
    (void)StaticName( "percent",        &Ptr[ 37].Val.NameVal );
    (void)StaticName( "ampersand",      &Ptr[ 38].Val.NameVal );
    (void)StaticName( "quoteright",     &Ptr[ 39].Val.NameVal );
    (void)StaticName( "parenleft",      &Ptr[ 40].Val.NameVal );
    (void)StaticName( "parenright",     &Ptr[ 41].Val.NameVal );
    (void)StaticName( "asterisk",       &Ptr[ 42].Val.NameVal );
    (void)StaticName( "plus",           &Ptr[ 43].Val.NameVal );
    (void)StaticName( "comma",          &Ptr[ 44].Val.NameVal );
    (void)StaticName( "hyphen",         &Ptr[ 45].Val.NameVal );
    (void)StaticName( "period",         &Ptr[ 46].Val.NameVal );
    (void)StaticName( "slash",          &Ptr[ 47].Val.NameVal );
    (void)StaticName( "zero",           &Ptr[ 48].Val.NameVal );
    (void)StaticName( "one",            &Ptr[ 49].Val.NameVal );
    (void)StaticName( "two",            &Ptr[ 50].Val.NameVal );
    (void)StaticName( "three",          &Ptr[ 51].Val.NameVal );
    (void)StaticName( "four",           &Ptr[ 52].Val.NameVal );
    (void)StaticName( "five",           &Ptr[ 53].Val.NameVal );
    (void)StaticName( "six",            &Ptr[ 54].Val.NameVal );
    (void)StaticName( "seven",          &Ptr[ 55].Val.NameVal );
    (void)StaticName( "eight",          &Ptr[ 56].Val.NameVal );
    (void)StaticName( "nine",           &Ptr[ 57].Val.NameVal );
    (void)StaticName( "colon",          &Ptr[ 58].Val.NameVal );
    (void)StaticName( "semicolon",      &Ptr[ 59].Val.NameVal );
    (void)StaticName( "less",           &Ptr[ 60].Val.NameVal );
    (void)StaticName( "equal",          &Ptr[ 61].Val.NameVal );
    (void)StaticName( "greater",        &Ptr[ 62].Val.NameVal );
    (void)StaticName( "question",       &Ptr[ 63].Val.NameVal );
    (void)StaticName( "at",             &Ptr[ 64].Val.NameVal );
    (void)StaticName( "A",              &Ptr[ 65].Val.NameVal );
    (void)StaticName( "B",              &Ptr[ 66].Val.NameVal );
    (void)StaticName( "C",              &Ptr[ 67].Val.NameVal );
    (void)StaticName( "D",              &Ptr[ 68].Val.NameVal );
    (void)StaticName( "E",              &Ptr[ 69].Val.NameVal );
    (void)StaticName( "F",              &Ptr[ 70].Val.NameVal );
    (void)StaticName( "G",              &Ptr[ 71].Val.NameVal );
    (void)StaticName( "H",              &Ptr[ 72].Val.NameVal );
    (void)StaticName( "I",              &Ptr[ 73].Val.NameVal );
    (void)StaticName( "J",              &Ptr[ 74].Val.NameVal );
    (void)StaticName( "K",              &Ptr[ 75].Val.NameVal );
    (void)StaticName( "L",              &Ptr[ 76].Val.NameVal );
    (void)StaticName( "M",              &Ptr[ 77].Val.NameVal );
    (void)StaticName( "N",              &Ptr[ 78].Val.NameVal );
    (void)StaticName( "O",              &Ptr[ 79].Val.NameVal );
    (void)StaticName( "P",              &Ptr[ 80].Val.NameVal );
    (void)StaticName( "Q",              &Ptr[ 81].Val.NameVal );
    (void)StaticName( "R",              &Ptr[ 82].Val.NameVal );
    (void)StaticName( "S",              &Ptr[ 83].Val.NameVal );
    (void)StaticName( "T",              &Ptr[ 84].Val.NameVal );
    (void)StaticName( "U",              &Ptr[ 85].Val.NameVal );
    (void)StaticName( "V",              &Ptr[ 86].Val.NameVal );
    (void)StaticName( "W",              &Ptr[ 87].Val.NameVal );
    (void)StaticName( "X",              &Ptr[ 88].Val.NameVal );
    (void)StaticName( "Y",              &Ptr[ 89].Val.NameVal );
    (void)StaticName( "Z",              &Ptr[ 90].Val.NameVal );
    (void)StaticName( "bracketleft",    &Ptr[ 91].Val.NameVal );
    (void)StaticName( "backslash",      &Ptr[ 92].Val.NameVal );
    (void)StaticName( "bracketright",   &Ptr[ 93].Val.NameVal );
    (void)StaticName( "asciicircum",    &Ptr[ 94].Val.NameVal );
    (void)StaticName( "underscore",     &Ptr[ 95].Val.NameVal );
    (void)StaticName( "quoteleft",      &Ptr[ 96].Val.NameVal );
    (void)StaticName( "a",              &Ptr[ 97].Val.NameVal );
    (void)StaticName( "b",              &Ptr[ 98].Val.NameVal );
    (void)StaticName( "c",              &Ptr[ 99].Val.NameVal );
    (void)StaticName( "d",              &Ptr[100].Val.NameVal );
    (void)StaticName( "e",              &Ptr[101].Val.NameVal );
    (void)StaticName( "f",              &Ptr[102].Val.NameVal );
    (void)StaticName( "g",              &Ptr[103].Val.NameVal );
    (void)StaticName( "h",              &Ptr[104].Val.NameVal );
    (void)StaticName( "i",              &Ptr[105].Val.NameVal );
    (void)StaticName( "j",              &Ptr[106].Val.NameVal );
    (void)StaticName( "k",              &Ptr[107].Val.NameVal );
    (void)StaticName( "l",              &Ptr[108].Val.NameVal );
    (void)StaticName( "m",              &Ptr[109].Val.NameVal );
    (void)StaticName( "n",              &Ptr[110].Val.NameVal );
    (void)StaticName( "o",              &Ptr[111].Val.NameVal );
    (void)StaticName( "p",              &Ptr[112].Val.NameVal );
    (void)StaticName( "q",              &Ptr[113].Val.NameVal );
    (void)StaticName( "r",              &Ptr[114].Val.NameVal );
    (void)StaticName( "s",              &Ptr[115].Val.NameVal );
    (void)StaticName( "t",              &Ptr[116].Val.NameVal );
    (void)StaticName( "u",              &Ptr[117].Val.NameVal );
    (void)StaticName( "v",              &Ptr[118].Val.NameVal );
    (void)StaticName( "w",              &Ptr[119].Val.NameVal );
    (void)StaticName( "x",              &Ptr[120].Val.NameVal );
    (void)StaticName( "y",              &Ptr[121].Val.NameVal );
    (void)StaticName( "z",              &Ptr[122].Val.NameVal );
    (void)StaticName( "braceleft",      &Ptr[123].Val.NameVal );
    (void)StaticName( "bar",            &Ptr[124].Val.NameVal );
    (void)StaticName( "braceright",     &Ptr[125].Val.NameVal );
    (void)StaticName( "asciitilde",     &Ptr[126].Val.NameVal );
    for( i = 127; i < 160; i++ )        Ptr[i] = Ptr[0];
    Ptr[160] = Ptr[32]; /* Space */
    (void)StaticName( "exclamdown",     &Ptr[161].Val.NameVal );
    (void)StaticName( "cent",           &Ptr[162].Val.NameVal );
    (void)StaticName( "sterling",       &Ptr[163].Val.NameVal );
    (void)StaticName( "currency",       &Ptr[164].Val.NameVal );
    (void)StaticName( "yen",            &Ptr[165].Val.NameVal );
    (void)StaticName( "brokenbar",      &Ptr[166].Val.NameVal );
    (void)StaticName( "section",        &Ptr[167].Val.NameVal );
    (void)StaticName( "dieresis",       &Ptr[168].Val.NameVal );
    (void)StaticName( "copyright",      &Ptr[169].Val.NameVal );
    (void)StaticName( "ordfeminine",    &Ptr[170].Val.NameVal );
    (void)StaticName( "guillemotleft",  &Ptr[171].Val.NameVal );
    (void)StaticName( "logicalnot",     &Ptr[172].Val.NameVal );
    Ptr[173] = Ptr[45]; /* Hyphen */
    (void)StaticName( "registered",     &Ptr[174].Val.NameVal );
    (void)StaticName( "macron",         &Ptr[175].Val.NameVal );
    (void)StaticName( "degree",         &Ptr[176].Val.NameVal );
    (void)StaticName( "plusminus",      &Ptr[177].Val.NameVal );
    (void)StaticName( "twosuperior",    &Ptr[178].Val.NameVal );
    (void)StaticName( "threesuperior",  &Ptr[179].Val.NameVal );
    (void)StaticName( "acute",          &Ptr[180].Val.NameVal );
    (void)StaticName( "mu",             &Ptr[181].Val.NameVal );
    (void)StaticName( "paragraph",      &Ptr[182].Val.NameVal );
    (void)StaticName( "periodcentered", &Ptr[183].Val.NameVal );
    (void)StaticName( "cedilla",        &Ptr[184].Val.NameVal );
    (void)StaticName( "onesuperior",    &Ptr[185].Val.NameVal );
    (void)StaticName( "ordmasculine",   &Ptr[186].Val.NameVal );
    (void)StaticName( "guillemotright", &Ptr[187].Val.NameVal );
    (void)StaticName( "onequarter",     &Ptr[188].Val.NameVal );
    (void)StaticName( "onehalf",        &Ptr[189].Val.NameVal );
    (void)StaticName( "threequarters",  &Ptr[190].Val.NameVal );
    (void)StaticName( "questiondown",   &Ptr[191].Val.NameVal );
    (void)StaticName( "Agrave",         &Ptr[192].Val.NameVal );
    (void)StaticName( "Aacute",         &Ptr[193].Val.NameVal );
    (void)StaticName( "Acircumflex",    &Ptr[194].Val.NameVal );
    (void)StaticName( "Atilde",         &Ptr[195].Val.NameVal );
    (void)StaticName( "Adieresis",      &Ptr[196].Val.NameVal );
    (void)StaticName( "Aring",          &Ptr[197].Val.NameVal );
    (void)StaticName( "AE",             &Ptr[198].Val.NameVal );
    (void)StaticName( "Ccedilla",       &Ptr[199].Val.NameVal );
    (void)StaticName( "Egrave",         &Ptr[200].Val.NameVal );
    (void)StaticName( "Eacute",         &Ptr[201].Val.NameVal );
    (void)StaticName( "Ecircumflex",    &Ptr[202].Val.NameVal );
    (void)StaticName( "Edieresis",      &Ptr[203].Val.NameVal );
    (void)StaticName( "Igrave",         &Ptr[204].Val.NameVal );
    (void)StaticName( "Iacute",         &Ptr[205].Val.NameVal );
    (void)StaticName( "Icircumflex",    &Ptr[206].Val.NameVal );
    (void)StaticName( "Idieresis",      &Ptr[207].Val.NameVal );
    (void)StaticName( "Eth",            &Ptr[208].Val.NameVal );
    (void)StaticName( "Ntilde",         &Ptr[209].Val.NameVal );
    (void)StaticName( "Ograve",         &Ptr[210].Val.NameVal );
    (void)StaticName( "Oacute",         &Ptr[211].Val.NameVal );
    (void)StaticName( "Ocircumflex",    &Ptr[212].Val.NameVal );
    (void)StaticName( "Otilde",         &Ptr[213].Val.NameVal );
    (void)StaticName( "Odieresis",      &Ptr[214].Val.NameVal );
    (void)StaticName( "multiply",       &Ptr[215].Val.NameVal );
    (void)StaticName( "Oslash",         &Ptr[216].Val.NameVal );
    (void)StaticName( "Ugrave",         &Ptr[217].Val.NameVal );
    (void)StaticName( "Uacute",         &Ptr[218].Val.NameVal );
    (void)StaticName( "Ucircumflex",    &Ptr[219].Val.NameVal );
    (void)StaticName( "Udieresis",      &Ptr[220].Val.NameVal );
    (void)StaticName( "Yacute",         &Ptr[221].Val.NameVal );
    (void)StaticName( "Thorn",          &Ptr[222].Val.NameVal );
    (void)StaticName( "germandbls",     &Ptr[223].Val.NameVal );
    (void)StaticName( "agrave",         &Ptr[224].Val.NameVal );
    (void)StaticName( "aacute",         &Ptr[225].Val.NameVal );
    (void)StaticName( "acircumflex",    &Ptr[226].Val.NameVal );
    (void)StaticName( "atilde",         &Ptr[227].Val.NameVal );
    (void)StaticName( "adieresis",      &Ptr[228].Val.NameVal );
    (void)StaticName( "aring",          &Ptr[229].Val.NameVal );
    (void)StaticName( "ae",             &Ptr[230].Val.NameVal );
    (void)StaticName( "ccedilla",       &Ptr[231].Val.NameVal );
    (void)StaticName( "egrave",         &Ptr[232].Val.NameVal );
    (void)StaticName( "eacute",         &Ptr[233].Val.NameVal );
    (void)StaticName( "ecircumflex",    &Ptr[234].Val.NameVal );
    (void)StaticName( "edieresis",      &Ptr[235].Val.NameVal );
    (void)StaticName( "igrave",         &Ptr[236].Val.NameVal );
    (void)StaticName( "iacute",         &Ptr[237].Val.NameVal );
    (void)StaticName( "icircumflex",    &Ptr[238].Val.NameVal );
    (void)StaticName( "idieresis",      &Ptr[239].Val.NameVal );
    (void)StaticName( "eth",            &Ptr[240].Val.NameVal );
    (void)StaticName( "ntilde",         &Ptr[241].Val.NameVal );
    (void)StaticName( "ograve",         &Ptr[242].Val.NameVal );
    (void)StaticName( "oacute",         &Ptr[243].Val.NameVal );
    (void)StaticName( "ocircumflex",    &Ptr[244].Val.NameVal );
    (void)StaticName( "otilde",         &Ptr[245].Val.NameVal );
    (void)StaticName( "odieresis",      &Ptr[246].Val.NameVal );
    (void)StaticName( "divide",         &Ptr[247].Val.NameVal );
    (void)StaticName( "oslash",         &Ptr[248].Val.NameVal );
    (void)StaticName( "ugrave",         &Ptr[249].Val.NameVal );
    (void)StaticName( "uacute",         &Ptr[250].Val.NameVal );
    (void)StaticName( "ucircumflex",    &Ptr[251].Val.NameVal );
    (void)StaticName( "udieresis",      &Ptr[252].Val.NameVal );
    (void)StaticName( "yacute",         &Ptr[253].Val.NameVal );
    (void)StaticName( "thorn",          &Ptr[254].Val.NameVal );
    (void)StaticName( "ydieresis",      &Ptr[255].Val.NameVal );

    /* Create PSEncoding (for use by seac in Type 1 fonts) */
    for( i = 0; i < 128; i++ ) {
        PSEncoding[i] = Ptr[i].Val.NameVal;
    }
    for( i = 128; i < 256; i++ ) {
        PSEncoding[i] = Ptr[0].Val.NameVal;
    }

    PSEncoding[0241] = Ptr[161].Val.NameVal;    /* exclamdown */
    PSEncoding[0242] = Ptr[162].Val.NameVal;    /* cent */
    PSEncoding[0243] = Ptr[163].Val.NameVal;    /* sterling */
    (void)StaticName( "fraction",       PSEncoding + 0244 );
    PSEncoding[0245] = Ptr[165].Val.NameVal;    /* yen */
    (void)StaticName( "florin",         PSEncoding + 0246 );
    PSEncoding[0247] = Ptr[167].Val.NameVal;    /* section */
    PSEncoding[0250] = Ptr[164].Val.NameVal;    /* currency */
    (void)StaticName( "quotesingle",    PSEncoding + 0251 );
    (void)StaticName( "quotedblleft",   PSEncoding + 0252 );
    PSEncoding[0253] = Ptr[171].Val.NameVal;    /* guillemotleft */
    (void)StaticName( "guilsinglleft",  PSEncoding + 0254 );
    (void)StaticName( "guilsinglright", PSEncoding + 0255 );
    (void)StaticName( "fi",             PSEncoding + 0256 );
    (void)StaticName( "fl",             PSEncoding + 0257 );
    /* Skip 0260 */
    (void)StaticName( "endash",         PSEncoding + 0261 );
    (void)StaticName( "dagger",         PSEncoding + 0262 );
    (void)StaticName( "daggerdbl",      PSEncoding + 0263 );
    PSEncoding[0264] = Ptr[183].Val.NameVal;    /* periodcentered */
    /* Skip 0265 */
    PSEncoding[0266] = Ptr[182].Val.NameVal;    /* paragraph */
    (void)StaticName( "bullet",         PSEncoding + 0267 );
    (void)StaticName( "quotesinglbase", PSEncoding + 0270 );
    (void)StaticName( "quotedbllbase",  PSEncoding + 0271 );
    (void)StaticName( "quotedblright",  PSEncoding + 0272 );
    PSEncoding[0273] = Ptr[187].Val.NameVal;    /* guillemotright */
    (void)StaticName( "ellipsis",       PSEncoding + 0274 );
    (void)StaticName( "perthousand",    PSEncoding + 0275 );
    /* Skip 0276 */
    PSEncoding[0277] = Ptr[191].Val.NameVal;    /* questiondown */
    /* Skip 0300 */
    (void)StaticName( "grave",          PSEncoding + 0301 );
    PSEncoding[0302] = Ptr[180].Val.NameVal;    /* acute */
    (void)StaticName( "circumflex",     PSEncoding + 0303 );
    (void)StaticName( "tilde",          PSEncoding + 0304 );
    (void)StaticName( "macron",         PSEncoding + 0305 );
    (void)StaticName( "breve",          PSEncoding + 0306 );
    (void)StaticName( "dotaccent",      PSEncoding + 0307 );
    PSEncoding[0310] = Ptr[168].Val.NameVal;    /* dieresis */
    /* Skip 0311 */
    (void)StaticName( "ring",           PSEncoding + 0312 );
    (void)StaticName( "cedilla",        PSEncoding + 0313 );
    /* Skip 0312 */
    (void)StaticName( "hungarumlaut",   PSEncoding + 0315 );
    (void)StaticName( "ogonek",         PSEncoding + 0316 );
    (void)StaticName( "caron",          PSEncoding + 0317 );
    (void)StaticName( "emdash",         PSEncoding + 0320 );
    /* Skip 0321 - 0340 */
    PSEncoding[0341] = Ptr[198].Val.NameVal;    /* AE */
    /* Skip 0343 */
    PSEncoding[0343] = Ptr[170].Val.NameVal;    /* ordfeminine */
    /* Skip 0344 - 0347 */
    (void)StaticName( "Lslash",         PSEncoding + 0350 );
    PSEncoding[0351] = Ptr[216].Val.NameVal;    /* Oslash */
    (void)StaticName( "OE",             PSEncoding + 0352 );
    PSEncoding[0353] = Ptr[186].Val.NameVal;    /* ordmasculine */
    /* Skip 0354 - 0360 */
    PSEncoding[0361] = Ptr[230].Val.NameVal;    /* ae */
    /* Skip 0362 - 0364 */
    (void)StaticName( "dotlessi",       PSEncoding + 0365 );
    /* Skip 0366 - 0367 */
    (void)StaticName( "lslash",         PSEncoding + 0370 );
    PSEncoding[0371] = Ptr[248].Val.NameVal;    /* oslash */
    (void)StaticName( "oe",             PSEncoding + 0372 );
    PSEncoding[0373] = Ptr[223].Val.NameVal;    /* germandbls */
}

/*** EOF init.c ***/
