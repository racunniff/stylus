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

#define MAXTOKLEN       256

char
    StatTok[MAXTOKLEN],
    *Token;
int
    TokLen,
    TokVal,
    TokClass;

char
    NameChars[257] = {          /* List of characters that could be in a name */
        0,                              /* EOF */
/*0*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
/*1*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
/*2*/   0,1,1,1,1,0,1,1,0,0,1,1,1,1,1,0,        /*  !"#$%&'()*+,-./ */
/*3*/   1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,        /* 0123456789:;<=>? */
/*4*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,        /* @ABCDEFGHIJKLMNO */
/*5*/   1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,1,        /* PQRSTUVWXYZ[\]^_ */
/*6*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,        /* `abcdefghijklmno */
/*7*/   1,1,1,1,1,1,1,1,1,1,1,0,1,0,1,0,        /* pqrstuvwxyz{|}~  */
/*8*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,        /* In most 8-bit charsets, */
/*9*/   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,        /*      these are ctrl chars */
/*A*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,        /*      and the rest are */
/*B*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,        /*      printable */
/*C*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
/*D*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
/*E*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
/*F*/   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    };

static int GetTok( int AllocStr )
{
    int
        parlev,
        nb, n, x,
        IsLit,
        Base, Num,
        State,
        ch;
    char
        *s;

    /* Skip blank spaces and comments */
    do {
        ch = GetChar();
        if( ch == '%' ) {
            do {
                ch = GetChar();
            } while( (ch != '\n') && (ch != '\r') && (ch != EOF) );
        }
    } while( isspace( ch ) || !ch );

    IsLit = 0;
    Token = StatTok;
    switch( ch ) {
    case EOF :
        return EOF;

    case '[' :
        return TY_LBRACK;

    case ']' :
        return TY_RBRACK;

    case '{' :
        return TY_LBRACE;

    case '}' :
        return TY_RBRACE;

    case '(' :                  /* String */
        if( AllocStr ) {
            nb = 16;    n = 0;
            Token = nalloc( nb+1 );
        }
        parlev = 1;
        do {
            ch = GetChar();
            if( AllocStr ) {
                if( n == (nb - 1) ) {
                    nb *= 2;
                    Token = nrealloc( Token, nb );
                }
                Token[n++] = ch;
            }
            if( ch == '(' )             parlev++;
            else if( ch == ')' )        parlev--;
        } while( ch != EOF && parlev );
        if( AllocStr ) {
            TokLen = --n;
            Token[TokLen] = 0;
        }
        else {
            Token = 0;
            TokLen = 0;
        }
        return TY_STRING;

    case '<' :                  /* Hexstring */
        if( AllocStr ) {
            nb = 16;    n = 0;  x = 0;
            Token = nalloc( nb );
        }
        do {
            ch = GetChar();
            if( isxdigit(ch) ) {
                if( isdigit(ch) )       ch -= '0';
                else if( isupper(ch) )  ch -= 'A' - 10;
                else                    ch -= 'a' - 10;
                if( AllocStr && (n & 1) ) {
                    if( (n/2) == (nb - 1) ) {
                        nb *= 2;
                        Token = nrealloc( Token, nb );
                    }
                    Token[n/2] = x | ch;
                }
                else {
                    x = ch << 4;
                }
                n++;
            }
        } while( ch != EOF && ch != '>' );
        if( AllocStr ) {
            if( n & 1 ) {
                Token[n/2] = x;
                n++;
            }
            TokLen = n/2;
            Token[TokLen] = 0;
        }
        else {
            Token = 0;
            TokLen = 0;
        }
        return TY_STRING;

    case '/' :                  /* Literal name */
        IsLit = 1;
        ch = GetChar();
        if( !NameChars[ch+1] ) {
            PV_Error( "Illegal name" );
            if( ch && !isspace( ch ) ) {
                UngetChar( ch );
            }
            *Token = 0;
            TokLen = 0;
            TokClass = CL_CODE;
            TokVal = N_notdef;
            return TY_LITERAL;
        }
        /* FALLTHROUGH */

    default :                   /* Some other name or number */
        s = Token = StatTok;
        *s++ = ch;
        do {
            ch = GetChar();
            if( (s - StatTok) < (MAXTOKLEN-1) ) {
                *s++ = ch;
            }
        } while( NameChars[ch+1] );

        if( ch && !isspace( ch ) ) {
            UngetChar( ch );
        }
        *--s = 0;
        TokLen = s - Token;

        /* Try to figure out what it is */
        if( IsLit ) {
            return TY_LITERAL;
        }
        else {
            s = Token;  State = 0;
            while( 1 ) {
                ch = *s++;
                switch( State ) {
                case 0 :        /* Initial */
                    if( isdigit(ch) )           State = 1;
                    else if( ch == '+' )        State = 2;
                    else if( ch == '-' )        State = 2;
                    else if( ch == '.' )        State = 3;
                    else                        return TY_NAME;
                    break;
                case 1 :        /* {+,-,}[0-9]+ (ACC)*/
                    if( isdigit(ch) )           State = 1;
                    else if( ch == '.' )        State = 4;
                    else if( ch == 'e' )        State = 5;
                    else if( ch == 'E' )        State = 5;
                    else if( ch == '#' )        State = 8;
                    else if( !ch )              return TY_INT;
                    else                        return TY_NAME;
                    break;
                case 2 :        /* {+,-} */
                    if( isdigit(ch) )           State = 1;
                    else if( ch == '.' )        State = 3;
                    else                        return TY_NAME;
                    break;
                case 3 :        /* {+,-,}. */
                    if( isdigit(ch) )           State = 4;
                    else                        return TY_NAME;
                    break;
                case 4 :        /* {+,-,}[0-9]*.[0-9]+ (ACC)*/
                    if( isdigit(ch) )           State = 4;
                    else if( ch == 'e' )        State = 5;
                    else if( ch == 'E' )        State = 5;
                    else if( !ch )              return TY_REAL;
                    else                        return TY_NAME;
                    break;
                case 5 :        /* {+,-,}[0-9]*.[0-9]+[eE] */
                    if( isdigit(ch) )           State = 7;
                    else if( ch == '+' )        State = 6;
                    else if( ch == '-' )        State = 6;
                    else                        return TY_NAME;
                    break;
                case 6 :        /* {+,-,}[0-9]*.[0-9]+[eE]{+,-} */
                    if( isdigit(ch) )           State = 7;
                    else                        return TY_NAME;
                    break;
                case 7 :        /* {+,-,}[0-9]*.[0-9]+[eE]{+,-,}[0-9]+ (ACC) */
                    if( isdigit(ch) )           State = 7;
                    else if( !ch )              return TY_REAL;
                    else                        return TY_NAME;
                    break;
                case 8 :        /* {+,-,}[0-9]+#[0-9A-Za-z]+ (ACC)*/
                    if( isdigit(ch) )           State = 8;
                    else if( isalpha(ch) )      State = 8;
                    else if( !ch ) {
                        /* Convert radix integer to regular... */
                        s = strchr( Token, '#' );
                        Base = atoi( Token );
                        Num = 0;
                        while( *++s ) {
                            Num = Num*Base;
                            if( isdigit( *s ) )         Num += *s - '0';
                            else if( islower(*s) )      Num += 10 + *s - 'a';
                            else if( isupper(*s) )      Num += 10 + *s - 'A';
                        }
                        sprintf( Token, "%d", Num );
                        return TY_INT;
                    }
                    else                        return TY_NAME;
                    break;
                }
            }
        }
    }
}

/* Lookup table for lexer */
struct Symbol {
    char
        *SymName;
    int
        SymVal,
        SymClass;
    struct Symbol
        *Next;          /* For hashing */
};

#define MAXHASH 251     /* A prime number */

int
    NumNew,
    NewCode = N_LastName + 1,
    MaxNew;
struct Symbol
    *HashTab[MAXHASH],
    *NewSymb,
    SymTab[] = {
        { "FontName",           N_FontName,             CL_ENT },
        { "Encoding",           N_Encoding,             CL_OP },
        { "PaintType",          N_PaintType,            CL_ENT },
        { "FontType",           N_FontType,             CL_ENT },
        { "FontMatrix",         N_FontMatrix,           CL_ENT },
        { "FontBBox",           N_FontBBox,             CL_ENT },
        { "CharStrings",        N_CharStrings,          CL_OP },
        { "RD",                 N_RD,                   CL_OP },
        { "_R",                 N_RD,                   CL_OP },
        { "-|",                 N_RD,                   CL_OP },
        { "ND",                 N_ND,                   CL_OP },
        { "_D",                 N_ND,                   CL_OP },
        { "|-",                 N_ND,                   CL_OP },
        { "NP",                 N_NP,                   CL_OP },
        { "_P",                 N_NP,                   CL_OP },
        { "|",                  N_NP,                   CL_OP },
        { "Subrs",              N_Subrs,                CL_OP },
        { "lenIV",              N_lenIV,                CL_ENT },
        { "true",               N_true,                 CL_OP },
        { "false",              N_false,                CL_OP },
        { "eexec",              N_eexec,                CL_OP },
        { "StandardEncoding",   N_StandardEncoding,     CL_OP },
        { "readonly",           N_access,               CL_OP },
        { "executeonly",        N_access,               CL_OP },
        { "noaccess",           N_access,               CL_OP },
        { "def",                N_def,                  CL_OP },
        { "dup",                N_dup,                  CL_OP },
        { "put",                N_put,                  CL_OP },
        { "definefont",         N_definefont,           CL_OP },
        { "Notice",             N_Notice,               CL_ENT },

        /* Character codes from here on down */
        { ".notdef",            N_notdef,               CL_CODE },
        { "space",              N_space,                CL_CODE },
        { "exclam",             N_exclam,               CL_CODE },
        { "quotedbl",           N_quotedbl,             CL_CODE },
        { "numbersign",         N_numbersign,           CL_CODE },
        { "dollar",             N_dollar,               CL_CODE },
        { "percent",            N_percent,              CL_CODE },
        { "ampersand",          N_ampersand,            CL_CODE },
        { "quoteright",         N_quoteright,           CL_CODE },
        { "parenleft",          N_parenleft,            CL_CODE },
        { "parenright",         N_parenright,           CL_CODE },
        { "asterisk",           N_asterisk,             CL_CODE },
        { "plus",               N_plus,                 CL_CODE },
        { "comma",              N_comma,                CL_CODE },
        { "hyphen",             N_hyphen,               CL_CODE },
        { "period",             N_period,               CL_CODE },
        { "slash",              N_slash,                CL_CODE },
        { "zero",               N_zero,                 CL_CODE },
        { "one",                N_one,                  CL_CODE },
        { "two",                N_two,                  CL_CODE },
        { "three",              N_three,                CL_CODE },
        { "four",               N_four,                 CL_CODE },
        { "five",               N_five,                 CL_CODE },
        { "six",                N_six,                  CL_CODE },
        { "seven",              N_seven,                CL_CODE },
        { "eight",              N_eight,                CL_CODE },
        { "nine",               N_nine,                 CL_CODE },
        { "colon",              N_colon,                CL_CODE },
        { "semicolon",          N_semicolon,            CL_CODE },
        { "less",               N_less,                 CL_CODE },
        { "equal",              N_equal,                CL_CODE },
        { "greater",            N_greater,              CL_CODE },
        { "question",           N_question,             CL_CODE },
        { "at",                 N_at,                   CL_CODE },
        { "A",                  N_A,                    CL_CODE },
        { "B",                  N_B,                    CL_CODE },
        { "C",                  N_C,                    CL_CODE },
        { "D",                  N_D,                    CL_CODE },
        { "E",                  N_E,                    CL_CODE },
        { "F",                  N_F,                    CL_CODE },
        { "G",                  N_G,                    CL_CODE },
        { "H",                  N_H,                    CL_CODE },
        { "I",                  N_I,                    CL_CODE },
        { "J",                  N_J,                    CL_CODE },
        { "K",                  N_K,                    CL_CODE },
        { "L",                  N_L,                    CL_CODE },
        { "M",                  N_M,                    CL_CODE },
        { "N",                  N_N,                    CL_CODE },
        { "O",                  N_O,                    CL_CODE },
        { "P",                  N_P,                    CL_CODE },
        { "Q",                  N_Q,                    CL_CODE },
        { "R",                  N_R,                    CL_CODE },
        { "S",                  N_S,                    CL_CODE },
        { "T",                  N_T,                    CL_CODE },
        { "U",                  N_U,                    CL_CODE },
        { "V",                  N_V,                    CL_CODE },
        { "W",                  N_W,                    CL_CODE },
        { "X",                  N_X,                    CL_CODE },
        { "Y",                  N_Y,                    CL_CODE },
        { "Z",                  N_Z,                    CL_CODE },
        { "bracketleft",        N_bracketleft,          CL_CODE },
        { "backslash",          N_backslash,            CL_CODE },
        { "bracketright",       N_bracketright,         CL_CODE },
        { "asciicircum",        N_asciicircum,          CL_CODE },
        { "underscore",         N_underscore,           CL_CODE },
        { "quoteleft",          N_quoteleft,            CL_CODE },
        { "a",                  N_a,                    CL_CODE },
        { "b",                  N_b,                    CL_CODE },
        { "c",                  N_c,                    CL_CODE },
        { "d",                  N_d,                    CL_CODE },
        { "e",                  N_e,                    CL_CODE },
        { "f",                  N_f,                    CL_CODE },
        { "g",                  N_g,                    CL_CODE },
        { "h",                  N_h,                    CL_CODE },
        { "i",                  N_i,                    CL_CODE },
        { "j",                  N_j,                    CL_CODE },
        { "k",                  N_k,                    CL_CODE },
        { "l",                  N_l,                    CL_CODE },
        { "m",                  N_m,                    CL_CODE },
        { "n",                  N_n,                    CL_CODE },
        { "o",                  N_o,                    CL_CODE },
        { "p",                  N_p,                    CL_CODE },
        { "q",                  N_q,                    CL_CODE },
        { "r",                  N_r,                    CL_CODE },
        { "s",                  N_s,                    CL_CODE },
        { "t",                  N_t,                    CL_CODE },
        { "u",                  N_u,                    CL_CODE },
        { "v",                  N_v,                    CL_CODE },
        { "w",                  N_w,                    CL_CODE },
        { "x",                  N_x,                    CL_CODE },
        { "y",                  N_y,                    CL_CODE },
        { "z",                  N_z,                    CL_CODE },
        { "braceleft",          N_braceleft,            CL_CODE },
        { "bar",                N_bar,                  CL_CODE },
        { "braceright",         N_braceright,           CL_CODE },
        /* DEL */
        { "exclamdown",         N_exclamdown,           CL_CODE },
        { "cent",               N_cent,                 CL_CODE },
        { "sterling",           N_sterling,             CL_CODE },
        { "fraction",           N_fraction,             CL_CODE },
        { "yen",                N_yen,                  CL_CODE },
        { "florin",             N_florin,               CL_CODE },
        { "section",            N_section,              CL_CODE },
        { "currency",           N_currency,             CL_CODE },
        { "quotesingle",        N_quotesingle,          CL_CODE },
        { "quotedblleft",       N_quotedblleft,         CL_CODE },
        { "guillemotleft",      N_guillemotleft,        CL_CODE },
        { "guilsinglleft",      N_guilsinglleft,        CL_CODE },
        { "guilsinglright",     N_guilsinglright,       CL_CODE },
        { "fi",                 N_fi,                   CL_CODE },
        { "fl",                 N_fl,                   CL_CODE },
        { "endash",             N_endash,               CL_CODE },
        { "dagger",             N_dagger,               CL_CODE },
        { "daggerdbl",          N_daggerdbl,            CL_CODE },
        { "periodcentered",     N_periodcentered,       CL_CODE },
        { "paragraph",          N_paragraph,            CL_CODE },
        { "bullet",             N_bullet,               CL_CODE },
        { "quotesinglbase",     N_quotesinglbase,       CL_CODE },
        { "quotedblbase",       N_quotedblbase,         CL_CODE },
        { "quotedblright",      N_quotedblright,        CL_CODE },
        { "guillemotright",     N_guillemotright,       CL_CODE },
        { "ellipsis",           N_ellipsis,             CL_CODE },
        { "perthousand",        N_perthousand,          CL_CODE },
        { "questiondown",       N_questiondown,         CL_CODE },
        { "grave",              N_grave,                CL_CODE },
        { "acute",              N_acute,                CL_CODE },
        { "circumflex",         N_circumflex,           CL_CODE },
        { "asciitilde",         N_asciitilde,           CL_CODE },
        { "tilde",              N_tilde,                CL_CODE },
        { "macron",             N_macron,               CL_CODE },
        { "breve",              N_breve,                CL_CODE },
        { "dotaccent",          N_dotaccent,            CL_CODE },
        { "dieresis",           N_dieresis,             CL_CODE },
        { "ring",               N_ring,                 CL_CODE },
        { "copyright",          N_copyright,            CL_CODE },
        { "registered",         N_registered,           CL_CODE },
        { "trademark",          N_trademark,            CL_CODE },
        { "onesuperior",        N_onesuperior,          CL_CODE },
        { "twosuperior",        N_twosuperior,          CL_CODE },
        { "threesuperior",      N_threesuperior,        CL_CODE },
        { "onequarter",         N_onequarter,           CL_CODE },
        { "onehalf",            N_onehalf,              CL_CODE },
        { "threequarters",      N_threequarters,        CL_CODE },
        { "Eth",                N_Eth,                  CL_CODE },
        { "eth",                N_eth,                  CL_CODE },
        { "Yacute",             N_Yacute,               CL_CODE },
        { "yacute",             N_yacute,               CL_CODE },
        { "Thorn",              N_Thorn,                CL_CODE },
        { "thorn",              N_thorn,                CL_CODE },
        { "cedilla",            N_cedilla,              CL_CODE },
        { "hungarumlaut",       N_hungarumlaut,         CL_CODE },
        { "ogonek",             N_ogonek,               CL_CODE },
        { "caron",              N_caron,                CL_CODE },
        { "emdash",             N_emdash,               CL_CODE },
        { "AE",                 N_AE,                   CL_CODE },
        { "ordfeminine",        N_ordfeminine,          CL_CODE },
        { "Lslash",             N_Lslash,               CL_CODE },
        { "Oslash",             N_Oslash,               CL_CODE },
        { "OE",                 N_OE,                   CL_CODE },
        { "ordmasculine",       N_ordmasculine,         CL_CODE },
        { "ae",                 N_ae,                   CL_CODE },
        { "dotlessi",           N_dotlessi,             CL_CODE },
        { "lslash",             N_lslash,               CL_CODE },
        { "oslash",             N_oslash,               CL_CODE },
        { "oe",                 N_oe,                   CL_CODE },
        { "germandbls",         N_germandbls,           CL_CODE },
        { "Aacute",             N_Aacute,               CL_CODE },
        { "Acircumflex",        N_Acircumflex,          CL_CODE },
        { "Adieresis",          N_Adieresis,            CL_CODE },
        { "Agrave",             N_Agrave,               CL_CODE },
        { "Aring",              N_Aring,                CL_CODE },
        { "Atilde",             N_Atilde,               CL_CODE },
        { "Ccedilla",           N_Ccedilla,             CL_CODE },
        { "Eacute",             N_Eacute,               CL_CODE },
        { "Ecircumflex",        N_Ecircumflex,          CL_CODE },
        { "Edieresis",          N_Edieresis,            CL_CODE },
        { "Egrave",             N_Egrave,               CL_CODE },
        { "Iacute",             N_Iacute,               CL_CODE },
        { "Icircumflex",        N_Icircumflex,          CL_CODE },
        { "Idieresis",          N_Idieresis,            CL_CODE },
        { "Igrave",             N_Igrave,               CL_CODE },
        { "Ntilde",             N_Ntilde,               CL_CODE },
        { "Oacute",             N_Oacute,               CL_CODE },
        { "Ocircumflex",        N_Ocircumflex,          CL_CODE },
        { "Odieresis",          N_Odieresis,            CL_CODE },
        { "Ograve",             N_Ograve,               CL_CODE },
        { "Otilde",             N_Otilde,               CL_CODE },
        { "Scaron",             N_Scaron,               CL_CODE },
        { "Uacute",             N_Uacute,               CL_CODE },
        { "Ucircumflex",        N_Ucircumflex,          CL_CODE },
        { "Udieresis",          N_Udieresis,            CL_CODE },
        { "Ugrave",             N_Ugrave,               CL_CODE },
        { "Ydieresis",          N_Ydieresis,            CL_CODE },
        { "Zcaron",             N_Zcaron,               CL_CODE },
        { "aacute",             N_aacute,               CL_CODE },
        { "acircumflex",        N_acircumflex,          CL_CODE },
        { "adieresis",          N_adieresis,            CL_CODE },
        { "agrave",             N_agrave,               CL_CODE },
        { "aring",              N_aring,                CL_CODE },
        { "atilde",             N_atilde,               CL_CODE },
        { "ccedilla",           N_ccedilla,             CL_CODE },
        { "eacute",             N_eacute,               CL_CODE },
        { "ecircumflex",        N_ecircumflex,          CL_CODE },
        { "edieresis",          N_edieresis,            CL_CODE },
        { "egrave",             N_egrave,               CL_CODE },
        { "iacute",             N_iacute,               CL_CODE },
        { "icircumflex",        N_icircumflex,          CL_CODE },
        { "idieresis",          N_idieresis,            CL_CODE },
        { "igrave",             N_igrave,               CL_CODE },
        { "ntilde",             N_ntilde,               CL_CODE },
        { "oacute",             N_oacute,               CL_CODE },
        { "ocircumflex",        N_ocircumflex,          CL_CODE },
        { "odieresis",          N_odieresis,            CL_CODE },
        { "ograve",             N_ograve,               CL_CODE },
        { "otilde",             N_otilde,               CL_CODE },
        { "scaron",             N_scaron,               CL_CODE },
        { "uacute",             N_uacute,               CL_CODE },
        { "ucircumflex",        N_ucircumflex,          CL_CODE },
        { "udieresis",          N_udieresis,            CL_CODE },
        { "ugrave",             N_ugrave,               CL_CODE },
        { "ydieresis",          N_ydieresis,            CL_CODE },
        { "zcaron",             N_zcaron,               CL_CODE },
        { "universal",          N_universal,            CL_CODE },
        { "existential",        N_existential,          CL_CODE },
        { "suchthat",           N_suchthat,             CL_CODE },
        { "asteriskmath",       N_asteriskmath,         CL_CODE },
        { "congruent",          N_congruent,            CL_CODE },
        { "Alpha",              N_Alpha,                CL_CODE },
        { "Beta",               N_Beta,                 CL_CODE },
        { "Chi",                N_Chi,                  CL_CODE },
        { "Delta",              N_Delta,                CL_CODE },
        { "Epsilon",            N_Epsilon,              CL_CODE },
        { "Phi",                N_Phi,                  CL_CODE },
        { "Gamma",              N_Gamma,                CL_CODE },
        { "Eta",                N_Eta,                  CL_CODE },
        { "Iota",               N_Iota,                 CL_CODE },
        { "theta1",             N_theta1,               CL_CODE },
        { "Kappa",              N_Kappa,                CL_CODE },
        { "Lambda",             N_Lambda,               CL_CODE },
        { "Mu",                 N_Mu,                   CL_CODE },
        { "Nu",                 N_Nu,                   CL_CODE },
        { "Omicron",            N_Omicron,              CL_CODE },
        { "Pi",                 N_Pi,                   CL_CODE },
        { "Theta",              N_Theta,                CL_CODE },
        { "Rho",                N_Rho,                  CL_CODE },
        { "Sigma",              N_Sigma,                CL_CODE },
        { "Tau",                N_Tau,                  CL_CODE },
        { "Upsilon",            N_Upsilon,              CL_CODE },
        { "sigma1",             N_sigma1,               CL_CODE },
        { "Omega",              N_Omega,                CL_CODE },
        { "Xi",                 N_Xi,                   CL_CODE },
        { "Psi",                N_Psi,                  CL_CODE },
        { "Zeta",               N_Zeta,                 CL_CODE },
        { "therefore",          N_therefore,            CL_CODE },
        { "perpendicular",      N_perpendicular,        CL_CODE },
        { "radicalex",          N_radicalex,            CL_CODE },
        { "alpha",              N_alpha,                CL_CODE },
        { "beta",               N_beta,                 CL_CODE },
        { "chi",                N_chi,                  CL_CODE },
        { "delta",              N_delta,                CL_CODE },
        { "epsilon",            N_epsilon,              CL_CODE },
        { "phi",                N_phi,                  CL_CODE },
        { "gamma",              N_gamma,                CL_CODE },
        { "eta",                N_eta,                  CL_CODE },
        { "iota",               N_iota,                 CL_CODE },
        { "phi1",               N_phi1,                 CL_CODE },
        { "kappa",              N_kappa,                CL_CODE },
        { "lambda",             N_lambda,               CL_CODE },
        { "mu",                 N_mu,                   CL_CODE },
        { "nu",                 N_nu,                   CL_CODE },
        { "omicron",            N_omicron,              CL_CODE },
        { "pi",                 N_pi,                   CL_CODE },
        { "theta",              N_theta,                CL_CODE },
        { "rho",                N_rho,                  CL_CODE },
        { "sigma",              N_sigma,                CL_CODE },
        { "tau",                N_tau,                  CL_CODE },
        { "upsilon",            N_upsilon,              CL_CODE },
        { "omega1",             N_omega1,               CL_CODE },
        { "omega",              N_omega,                CL_CODE },
        { "xi",                 N_xi,                   CL_CODE },
        { "psi",                N_psi,                  CL_CODE },
        { "zeta",               N_zeta,                 CL_CODE },
        { "similar",            N_similar,              CL_CODE },
        { "Upsilon1",           N_Upsilon1,             CL_CODE },
        { "minute",             N_minute,               CL_CODE },
        { "minus",              N_minus,                CL_CODE },
        { "lessequal",          N_lessequal,            CL_CODE },
        { "infinity",           N_infinity,             CL_CODE },
        { "club",               N_club,                 CL_CODE },
        { "diamond",            N_diamond,              CL_CODE },
        { "heart",              N_heart,                CL_CODE },
        { "spade",              N_spade,                CL_CODE },
        { "arrowboth",          N_arrowboth,            CL_CODE },
        { "arrowleft",          N_arrowleft,            CL_CODE },
        { "arrowup",            N_arrowup,              CL_CODE },
        { "arrowright",         N_arrowright,           CL_CODE },
        { "arrowdown",          N_arrowdown,            CL_CODE },
        { "degree",             N_degree,               CL_CODE },
        { "plusminus",          N_plusminus,            CL_CODE },
        { "second",             N_second,               CL_CODE },
        { "greaterequal",       N_greaterequal,         CL_CODE },
        { "multiply",           N_multiply,             CL_CODE },
        { "proportional",       N_proportional,         CL_CODE },
        { "partialdiff",        N_partialdiff,          CL_CODE },
        { "divide",             N_divide,               CL_CODE },
        { "notequal",           N_notequal,             CL_CODE },
        { "equivalence",        N_equivalence,          CL_CODE },
        { "approxequal",        N_approxequal,          CL_CODE },
        { "arrowvertex",        N_arrowvertex,          CL_CODE },
        { "arrowhorizex",       N_arrowhorizex,         CL_CODE },
        { "carriagereturn",     N_carriagereturn,       CL_CODE },
        { "aleph",              N_aleph,                CL_CODE },
        { "Ifraktur",           N_Ifraktur,             CL_CODE },
        { "Rfraktur",           N_Rfraktur,             CL_CODE },
        { "weierstrass",        N_weierstrass,          CL_CODE },
        { "circlemultiply",     N_circlemultiply,       CL_CODE },
        { "circleplus",         N_circleplus,           CL_CODE },
        { "emptyset",           N_emptyset,             CL_CODE },
        { "intersection",       N_intersection,         CL_CODE },
        { "union",              N_union,                CL_CODE },
        { "propersuperset",     N_propersuperset,       CL_CODE },
        { "reflexsuperset",     N_reflexsuperset,       CL_CODE },
        { "notsubset",          N_notsubset,            CL_CODE },
        { "propersubset",       N_propersubset,         CL_CODE },
        { "reflexsubset",       N_reflexsubset,         CL_CODE },
        { "element",            N_element,              CL_CODE },
        { "notelement",         N_notelement,           CL_CODE },
        { "angle",              N_angle,                CL_CODE },
        { "gradient",           N_gradient,             CL_CODE },
        { "registerserif",      N_registerserif,        CL_CODE },
        { "copyrightserif",     N_copyrightserif,       CL_CODE },
        { "trademarkserif",     N_trademarkserif,       CL_CODE },
        { "product",            N_product,              CL_CODE },
        { "radical",            N_radical,              CL_CODE },
        { "dotmath",            N_dotmath,              CL_CODE },
        { "logicalnot",         N_logicalnot,           CL_CODE },
        { "logicaland",         N_logicaland,           CL_CODE },
        { "logicalor",          N_logicalor,            CL_CODE },
        { "arrowdblboth",       N_arrowdblboth,         CL_CODE },
        { "arrowdblleft",       N_arrowdblleft,         CL_CODE },
        { "arrowdblup",         N_arrowdblup,           CL_CODE },
        { "arrowdblright",      N_arrowdblright,        CL_CODE },
        { "arrowdbldown",       N_arrowdbldown,         CL_CODE },
        { "lozenge",            N_lozenge,              CL_CODE },
        { "angleleft",          N_angleleft,            CL_CODE },
        { "registersans",       N_registersans,         CL_CODE },
        { "copyrightsans",      N_copyrightsans,        CL_CODE },
        { "trademarksans",      N_trademarksans,        CL_CODE },
        { "summation",          N_summation,            CL_CODE },
        { "parenlefttp",        N_parenlefttp,          CL_CODE },
        { "parenleftex",        N_parenleftex,          CL_CODE },
        { "parenleftbt",        N_parenleftbt,          CL_CODE },
        { "brackedlefttp",      N_brackedlefttp,        CL_CODE },
        { "bracketleftex",      N_bracketleftex,        CL_CODE },
        { "bracketleftbt",      N_bracketleftbt,        CL_CODE },
        { "bracelefttp",        N_bracelefttp,          CL_CODE },
        { "braceleftmid",       N_braceleftmid,         CL_CODE },
        { "braceleftbt",        N_braceleftbt,          CL_CODE },
        { "braceex",            N_braceex,              CL_CODE },
        { "angleright",         N_angleright,           CL_CODE },
        { "integral",           N_integral,             CL_CODE },
        { "integraltp",         N_integraltp,           CL_CODE },
        { "integralex",         N_integralex,           CL_CODE },
        { "integralbt",         N_integralbt,           CL_CODE },
        { "parenrighttp",       N_parenrighttp,         CL_CODE },
        { "parenrightex",       N_parenrightex,         CL_CODE },
        { "parenrightbt",       N_parenrightbt,         CL_CODE },
        { "bracketrighttp",     N_bracketrighttp,       CL_CODE },
        { "bracketrightex",     N_bracketrightex,       CL_CODE },
        { "bracketrightbt",     N_bracketrightbt,       CL_CODE },
        { "bracerighttp",       N_bracerighttp,         CL_CODE },
        { "bracerightmid",      N_bracerightmid,        CL_CODE },
        { "bracerightbt",       N_bracerightbt,         CL_CODE },
        { 0, 0, 0 }
    };


static int
    UnLexed = -1;

void InitLex( void )
{
    NumNew = MaxNew = 0;
    NewCode = N_LastName + 1;
    UnLexed = -1;
}


void TermLex( void )
{
    int
        i;

    for( i = 0; i < NumNew; i++ ) {
        if( NewSymb[i].SymName )        nfree( NewSymb[i].SymName );
    }
    if( NewSymb )       nfree( NewSymb );
    NewSymb = 0;
}


void UnLex( int Tok )
{
    UnLexed = Tok;
}


int Lexer( int AllocStr )
{
    int
        i, Res;

    if( UnLexed >= 0 ) {
        Res = UnLexed;
        UnLexed = -1;
        return Res;
    }

    Res = GetTok( AllocStr );
    if( Res == TY_LITERAL || Res == TY_NAME ) {
        for( i = 0; SymTab[i].SymName; i++ ) {
            if( strcmp( SymTab[i].SymName, Token ) == 0 ) {
                TokVal = SymTab[i].SymVal;
                TokClass = SymTab[i].SymClass;
                return Res;
            }
        }
        for( i = 0; i < NumNew; i++ ) {
            if( strcmp( NewSymb[i].SymName, Token ) == 0 ) {
                TokVal = NewSymb[i].SymVal;
                TokClass = NewSymb[i].SymClass;
                return Res;
            }
        }

        /* Unknown names get a class of CL_CODE, */
        /* and get incremented and added */
        if( !strlen( Token ) ) {
            TokVal = N_notdef;
            TokClass = CL_CODE;
            return Res;
        }

        if( NumNew >= MaxNew ) {
            if( MaxNew ) {
                MaxNew *= 2;
                NewSymb = nrealloc( NewSymb, MaxNew * sizeof(struct Symbol) );
            }
            else {
                MaxNew = 128;
                NewSymb = nalloc( MaxNew * sizeof(struct Symbol) );
            }
        }
        NewSymb[NumNew].SymName = nalloc( strlen( Token ) + 1 );
        strcpy( NewSymb[NumNew].SymName, Token );
        TokVal = NewSymb[NumNew].SymVal = NewCode++;
        TokClass = NewSymb[NumNew].SymClass = CL_CODE;
        NumNew++;
        return Res;
    }
    else {
        return Res;
    }
}

/*** EOF lexer.c ***/
