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
/* Routines for reading PFBs and eexec'd files */
#include "type1.h"

static int
    IsPFB,              /* 1 iff file is PFB */
    IsCrypt,            /* 1 iff inside eexec */
    PFBLength,          /* Length of current PFB section */
    PFBState,           /* Current PFB state (1 = text, 2 = binary) */
    Ungotten,           /* Is an unget pending? */
    Unget,              /* If so, what is it? */
    NextPFB,            /* Next char to return for PFB */
    EncryptHex;         /* 1 iff eexec is in hex mode, 0 if in binary mode */
unsigned short
    EncryptKey;         /* Current encryption key for eexec */
static FILE
    *Buff;              /* Current input buffer */

static int PFBGet( void )
{
    int
        res;
    long
        Len;
    static char
        Hex[] = "0123456789ABCDEF";

    if( !PFBLength )    PFBState = 0;

    while( !PFBState ) {
        /* Get another code */
        res = getc( Buff );
        if( res == EOF )        return EOF;
        if( res != 0x80 )       return EOF;

        res = getc( Buff );
        if( res == EOF )        return EOF;
        if( (res != 1) && (res != 2 ) ) return EOF;

        PFBState = res;
        Len = getc( Buff );
        Len |= getc( Buff ) << 8;
        Len |= ((long)getc( Buff )) << 16;
        Len |= ((long)getc( Buff )) << 24;
        PFBLength = Len;
    }

    switch( PFBState ) {
    case 1 :    /* Clear text */
        PFBLength--;
        return getc( Buff );

    case 2 :    /* Binary hex */
        if( NextPFB ) {
            res = NextPFB;
            NextPFB = 0;
            return res;
        }
        else {
            PFBLength--;
            res = getc( Buff );
            if( res == EOF )    return EOF;
            NextPFB = Hex[res & 0xF];
            return (int)Hex[(res >> 4)&0xF];
        }
    }

    /* NOTREACHED */
    return EOF;
}


int Decrypt( int cipher, unsigned short *rp )
{
    int
        res;
    unsigned short
        r;
    static unsigned short
        c1 = 52845,
        c2 = 22719;

    r = *rp;
    cipher &= 0xFF;
    res = r;
    res = (cipher ^ (res>>8)) & 0xFF;
    r = ((unsigned short)((cipher + r) * c1)) + c2;
    *rp = r;
    return res;
}


static int CryptGet( void )
{
    int
        ch1, ch2;

    if( EncryptHex ) {
        do {
            if( IsPFB ) ch1 = PFBGet();
            else        ch1 = getc( Buff );
            if( ch1 == EOF ) {
                return EOF;
            }
        } while( !isxdigit(ch1) );
        do {
            if( IsPFB ) ch2 = PFBGet();
            else        ch2 = getc( Buff );
            if( ch2 == EOF ) {
                return EOF;
            }
        } while( !isxdigit(ch2) );

        if( isalpha(ch1) )      ch1 = toupper(ch1) - 'A' + 10;
        else                    ch1 -= '0';
        if( isalpha(ch2) )      ch2 = toupper(ch2) - 'A' + 10;
        else                    ch2 -= '0';

        ch1 = 16*ch1 + ch2;
    }
    else {
        if( IsPFB )     ch1 = PFBGet();
        else            ch1 = getc( Buff );
        if( ch1 == EOF ) {
            return EOF;
        }
    }

    return Decrypt( ch1 & 0xFF, &EncryptKey );
}


int InitCrypt( void )
{
    int
        ch1, ch2, ch3, ch4;

    EncryptKey = 55665U;
    EncryptHex = 0;
    IsCrypt = 1;

    /* Figure out the type of the file and skip the first 4 bytes */
    /* Can't use isspace, since it thinks all sorts of stuff is a space */
    if( IsPFB ) ch1 = PFBGet();
    else        ch1 = getc( Buff );
    ch1 &= 0xFF;
    if( (ch1==' ')||(ch1=='\n')||(ch1=='\r')||(ch1=='\t') ) {
        EncryptHex = 1;
        /* Skip first four bytes */
        (void)CryptGet();
        (void)CryptGet();
        (void)CryptGet();
        (void)CryptGet();
    }
    else if( isxdigit(ch1) ) {
        if( IsPFB )     ch2 = PFBGet();
        else            ch2 = getc( Buff );
        if( IsPFB )     ch3 = PFBGet();
        else            ch3 = getc( Buff );
        if( IsPFB )     ch4 = PFBGet();
        else            ch4 = getc( Buff );
        ch2 &= 0xFF; ch3 &= 0xFF; ch4 &= 0xFF;
        if( isxdigit(ch2) && isxdigit(ch3) && isxdigit(ch4) ) {
            EncryptHex = 1;
            if( isalpha(ch1) )  ch1 = toupper(ch1) - 'A' + 10;
            else                ch1 -= '0';
            if( isalpha(ch2) )  ch2 = toupper(ch2) - 'A' + 10;
            else                ch2 -= '0';
            if( isalpha(ch3) )  ch3 = toupper(ch3) - 'A' + 10;
            else                ch3 -= '0';
            if( isalpha(ch4) )  ch4 = toupper(ch4) - 'A' + 10;
            else                ch4 -= '0';
            ch1 = 16*ch1 + ch2;
            ch3 = 16*ch3 + ch4;
            (void)Decrypt( ch1, &EncryptKey );
            (void)Decrypt( ch3, &EncryptKey );
            (void)CryptGet();
            (void)CryptGet();
        }
    }
    else {
        if( IsPFB )     ch2 = PFBGet();
        else            ch2 = getc( Buff );
        if( IsPFB )     ch3 = PFBGet();
        else            ch3 = getc( Buff );
        if( IsPFB )     ch4 = PFBGet();
        else            ch4 = getc( Buff );
        ch2 &= 0xFF; ch3 &= 0xFF; ch4 &= 0xFF;
    }

    if( !EncryptHex ) {
        (void)Decrypt( ch1, &EncryptKey );
        (void)Decrypt( ch2, &EncryptKey );
        (void)Decrypt( ch3, &EncryptKey );
        (void)Decrypt( ch4, &EncryptKey );
    }

    return 0;
}


void TermCrypt( void )
{
    IsCrypt = 0;
}


static int InitPFB( void )
{
    int
        State;
    long
        Length;

    State = getc( Buff );
    Length = getc( Buff );
    Length |= getc( Buff ) << 8;
    Length |= getc( Buff ) << 16;
    Length |= getc( Buff ) << 24;

    PFBLength = Length;
    PFBState = State;
    NextPFB = 0;
    return 0;
}

#if 0
extern int
    CurrRow, CurrCol;
#endif

int GetChar( void )
{
    int
        c;

    if( Ungotten ) {
        Ungotten = 0;
        return Unget;
    }
    if( IsCrypt )       c = CryptGet();
    else if( IsPFB )    c = PFBGet();
    else                c = getc( Buff );

#if 0
    /* Listing... */
    if( c == '\r' ) {
        if( Debug )     putchar( '\n' );
        CurrRow++;
        CurrCol = 0;
    }
    else if( c < 32 ) {
        if( CurrCol > 78 ) {
            if( Debug ) putchar( '\n' );
            CurrRow++;
            CurrCol = 0;
        }
        if( Debug ) {
            putchar( '^' );
            putchar( 'A'+c );
        }
        CurrCol += 2;
    }
    else if( (c > 127) && (c < 160) ) {
        if( CurrCol > 76 ) {
            if( Debug ) putchar( '\n' );
            CurrRow++;
            CurrCol = 0;
        }
        if( Debug ) {
            putchar( 'M' );
            putchar( '-' );
            putchar( '^' );
            putchar( 'A'+c-128 );
        }
        CurrCol += 4;
    }
    else if( c > 159 ) {
        if( CurrCol > 77 ) {
            if( Debug ) putchar( '\n' );
            CurrRow++;
            CurrCol = 0;
        }
        if( Debug ) {
            putchar( 'M' );
            putchar( '-' );
            putchar( c-128 );
        }
        CurrCol += 3;
    }
    else {
        if( CurrCol > 79 ) {
            if( Debug ) putchar( '\n' );
            CurrRow++;
            CurrCol = 0;
        }
        if( Debug )     putchar( c );
        CurrCol += 1;
    }
#endif

    return c;
}


void UngetChar( int ch )
{
    Unget = ch;
    Ungotten = 1;
}


void InitIO( FILE *InFile )
{
    int
        ch;

    Buff = InFile;
    Ungotten = 0;

    ch = getc( Buff ) & 0xFF;
    if( ch == 0x80 ) {
        IsPFB = 1;
        InitPFB();
    }
    else {
        IsPFB = 0;
        Unget = ch;
        Ungotten = 1;
    }
}

/*** EOF type1io.c ***/
