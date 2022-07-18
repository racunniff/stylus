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

/* Interesting things found in a font dict */
int
    StdEncoding = 1,
    Type1Debug = 0,
    lenIV = 4,
    PaintType = 0,
    FontType = 1;
float
    FontMatrix[6] = { 0.001, 0.0, 0.0, 0.001, 0.0, 0.0 },
    FontBBox[4] = {0, 0, 1000, 1000};
char
    *PSCopyright,
    *PSFontName;
short
    InitEncode[256] = {
/*000*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*010*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*020*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*030*/ N_breve,        N_caron,        N_circumflex,   N_dotaccent,
        N_hungarumlaut, N_ogonek,       N_ring,         N_tilde,
/*040*/ N_space,        N_exclam,       N_quotedbl,     N_numbersign,
        N_dollar,       N_percent,      N_ampersand,    N_quoteright,
/*050*/ N_parenleft,    N_parenright,   N_asterisk,     N_plus,
        N_comma,        N_hyphen,       N_period,       N_slash,
/*060*/ N_zero,         N_one,          N_two,          N_three,
        N_four,         N_five,         N_six,          N_seven,
/*070*/ N_eight,        N_nine,         N_colon,        N_semicolon,
        N_less,         N_equal,        N_greater,      N_question,
/*100*/ N_at,           N_A,            N_B,            N_C,
        N_D,            N_E,            N_F,            N_G,
/*110*/ N_H,            N_I,            N_J,            N_K,
        N_L,            N_M,            N_N,            N_O,
/*120*/ N_P,            N_Q,            N_R,            N_S,
        N_T,            N_U,            N_V,            N_W,
/*130*/ N_X,            N_Y,            N_Z,            N_bracketleft,
        N_backslash,    N_bracketright, N_asciicircum,  N_underscore,
/*140*/ N_quoteleft,    N_a,            N_b,            N_c,
        N_d,            N_e,            N_f,            N_g,
/*150*/ N_h,            N_i,            N_j,            N_k,
        N_l,            N_m,            N_n,            N_o,
/*160*/ N_p,            N_q,            N_r,            N_s,
        N_t,            N_u,            N_v,            N_w,
/*170*/ N_x,            N_y,            N_z,            N_braceleft,
        N_bar,          N_braceright,   N_asciitilde,   N_notdef,
/*200*/ N_bullet,       N_dagger,       N_daggerdbl,    N_ellipsis,
        N_emdash,       N_endash,       N_florin,       N_fraction,
/*210*/ N_guilsinglleft,N_guilsinglright,N_minus,       N_perthousand,
        N_quotedblbase, N_quotedblleft, N_quotedblright,N_quoteleft,
/*220*/ N_quoteright,   N_quotesinglbase,N_trademark,   N_fi,
        N_fl,           N_Lslash,       N_OE,           N_Scaron,
/*230*/ N_Ydieresis,    N_Zcaron,       N_dotlessi,     N_lslash,
        N_oe,           N_scaron,       N_zcaron,       N_notdef,
/*240*/ N_space,        N_exclamdown,   N_cent,         N_sterling,
        N_currency,     N_yen,          N_florin,       N_section,
/*250*/ N_dieresis,     N_copyright,    N_ordfeminine,  N_guillemotleft,
        N_logicalnot,   N_hyphen,       N_registered,   N_macron,
/*260*/ N_degree,       N_plusminus,    N_twosuperior,  N_threesuperior,
        N_acute,        N_mu,           N_paragraph,    N_periodcentered,
/*270*/ N_cedilla,      N_onesuperior,  N_ordmasculine, N_guillemotright,
        N_onequarter,   N_onehalf,      N_threequarters,N_questiondown,
/*300*/ N_Agrave,       N_Aacute,       N_Acircumflex,  N_Atilde,
        N_Adieresis,    N_Aring,        N_AE,           N_Ccedilla,
/*310*/ N_Egrave,       N_Eacute,       N_Ecircumflex,  N_Edieresis,
        N_Igrave,       N_Iacute,       N_Icircumflex,  N_Idieresis,
/*320*/ N_Eth,          N_Ntilde,       N_Ograve,       N_Oacute,
        N_Ocircumflex,  N_Otilde,       N_Odieresis,    N_multiply,
/*330*/ N_Oslash,       N_Ugrave,       N_Uacute,       N_Ucircumflex,
        N_Udieresis,    N_Yacute,       N_Thorn,        N_germandbls,
/*340*/ N_agrave,       N_aacute,       N_acircumflex,  N_atilde,
        N_adieresis,    N_aring,        N_ae,           N_ccedilla,
/*350*/ N_egrave,       N_eacute,       N_ecircumflex,  N_edieresis,
        N_igrave,       N_iacute,       N_icircumflex,  N_idieresis,
/*360*/ N_eth,          N_ntilde,       N_ograve,       N_oacute,
        N_ocircumflex,  N_otilde,       N_odieresis,    N_divide,
/*370*/ N_oslash,       N_ugrave,       N_uacute,       N_ucircumflex,
        N_udieresis,    N_yacute,       N_thorn,        N_ydieresis
    },
    PSEncoding[256] = {
/*000*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*010*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*020*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*030*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*040*/ N_space,        N_exclam,       N_quotedbl,     N_numbersign,
        N_dollar,       N_percent,      N_ampersand,    N_quoteright,
/*050*/ N_parenleft,    N_parenright,   N_asterisk,     N_plus,
        N_comma,        N_hyphen,       N_period,       N_slash,
/*060*/ N_zero,         N_one,          N_two,          N_three,
        N_four,         N_five,         N_six,          N_seven,
/*070*/ N_eight,        N_nine,         N_colon,        N_semicolon,
        N_less,         N_equal,        N_greater,      N_question,
/*100*/ N_at,           N_A,            N_B,            N_C,
        N_D,            N_E,            N_F,            N_G,
/*110*/ N_H,            N_I,            N_J,            N_K,
        N_L,            N_M,            N_N,            N_O,
/*120*/ N_P,            N_Q,            N_R,            N_S,
        N_T,            N_U,            N_V,            N_W,
/*130*/ N_X,            N_Y,            N_Z,            N_bracketleft,
        N_backslash,    N_bracketright, N_asciicircum,  N_underscore,
/*140*/ N_quoteleft,    N_a,            N_b,            N_c,
        N_d,            N_e,            N_f,            N_g,
/*150*/ N_h,            N_i,            N_j,            N_k,
        N_l,            N_m,            N_n,            N_o,
/*160*/ N_p,            N_q,            N_r,            N_s,
        N_t,            N_u,            N_v,            N_w,
/*170*/ N_x,            N_y,            N_z,            N_braceleft,
        N_bar,          N_braceright,   N_asciitilde,   N_notdef,
/*200*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*210*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*220*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*230*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*240*/ N_notdef,       N_exclamdown,   N_cent,         N_sterling,
        N_fraction,     N_yen,          N_florin,       N_section,
/*250*/ N_currency,     N_quotesingle,  N_quotedblleft, N_guillemotleft,
        N_guilsinglleft,N_guilsinglright,N_fi,          N_fl,
/*260*/ N_notdef,       N_endash,       N_dagger,       N_daggerdbl,
        N_periodcentered,N_notdef,      N_paragraph,    N_bullet,
/*270*/ N_quotesinglbase,N_quotedblbase,N_quotedblright, N_guillemotright,
        N_ellipsis,     N_perthousand,  N_notdef,       N_questiondown,
/*300*/ N_notdef,       N_grave,        N_acute,        N_circumflex,
        N_tilde,        N_macron,       N_breve,        N_dotaccent,
/*310*/ N_dieresis,     N_notdef,       N_ring,         N_cedilla,
        N_notdef,       N_hungarumlaut, N_ogonek,       N_caron,
/*320*/ N_emdash,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*330*/ N_notdef,       N_notdef,       N_notdef,       N_notdef,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*340*/ N_notdef,       N_AE,           N_notdef,       N_ordfeminine,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*350*/ N_Lslash,       N_Oslash,       N_OE,           N_ordmasculine,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
/*360*/ N_notdef,       N_ae,           N_notdef,       N_notdef,
        N_notdef,       N_dotlessi,     N_notdef,       N_notdef,
/*370*/ N_lslash,       N_oslash,       N_oe,           N_germandbls,
        N_notdef,       N_notdef,       N_notdef,       N_notdef,
    },
    Encoding[256];
unsigned char
    *CharStrings[256],
    *PSCharStrings[256],
    **Subrs;
int
    NumSubrs,
    *SubrLengths,               /* Length of subrs */
    CharLengths[256],
    PSCharLengths[256];

int ReadType1( Font *WhichFont, FILE *InFile )
{
    int
        i, e;
    static char
        ErrBuff[80];

    InitLex();
    InitIO( InFile );

    /* Initialize the encoding vector and intitalize the arrays... */
    for( i = 0; i < 256; i++ ) {
        Encoding[i] = InitEncode[i];
        CharStrings[i] = 0;
        CharLengths[i] = 0;
        PSCharStrings[i] = 0;
    }
    Subrs = 0;
    SubrLengths = 0;
    NumSubrs = 0;
    PSCopyright = 0;
    PSFontName = 0;
    StdEncoding = 1;

    lenIV = 4;
    PaintType = 0;
    FontType = 1;

    FontMatrix[0] = 0.001;
    FontMatrix[1] = 0.0;
    FontMatrix[2] = 0.0;
    FontMatrix[3] = 0.001;
    FontMatrix[4] = 0.0;
    FontMatrix[5] = 0.0;

    FontBBox[0] = 0;
    FontBBox[1] = 0;
    FontBBox[2] = 1000;
    FontBBox[3] = 1000;

    e = Parser();
    if( e < 0 ) goto Error;

    /* Now, save the font... */
    PV_BeginFont( WhichFont, PSFontName );

    for( i = 0; i < 256; i++ ) {
        if( Encoding[i] == N_notdef )   continue;
        if( !CharStrings[i] ) {
            continue;
        }
        PV_BeginChar( WhichFont, i );
        e = DecodeCharStr( WhichFont, CharStrings[i], CharLengths[i] );
        if( e < 0 ) {
            sprintf( ErrBuff, "Error %d decoding char %d", e, i );
            PV_Error( ErrBuff );
            (void)PV_EndFont( WhichFont, 0 );
            goto Error;
        }
        PV_EndChar( WhichFont );
    }
    PV_EndFont( WhichFont, 1 );
    WhichFont->Desc.IsType1 = 1;
    WhichFont->Desc.StdEncoding = StdEncoding;
    e = 0;

Error :
    /* Now, free up the resources */
    for( i = 0; i < 256; i++ ) {
        if( CharStrings[i] )    nfree( CharStrings[i] );
        if( PSCharStrings[i] )  nfree( PSCharStrings[i] );
    }
    for( i = 0; i < NumSubrs; i++ ) {
        if( Subrs[i] )  nfree( Subrs[i] );
    }
    if( Subrs )         nfree( Subrs );
    if( SubrLengths )   nfree( SubrLengths );
    if( PSCopyright )   nfree( PSCopyright );
    if( PSFontName )    nfree( PSFontName );
    TermLex();
    TermCrypt();

    if( e < 0 ) return e;
    return 0;
}


/*** EOF type1.c ***/
