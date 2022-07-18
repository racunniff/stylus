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

int
    LineNum;
static FILE
    *DebugFile;

static int Sclose( Stream str )
{
    return 0;
}


static int Sget( Stream str )
{
    char
        **Buff;

    Buff = str->Buff;
    if( !**Buff )       return EOF;
    return (int)*(*Buff)++;
}


static int Suget( Stream str, int ch )
{
    char
        *Start,
        **Buff;

    if( ch == EOF )     return -1;
    Buff = str->Buff;
    Start = str->BuffStart;
    if( *Buff > Start ) {
        *--(*Buff) = ch;
        return 0;
    }
    else {
        return -1;
    }
}


static long Stell( Stream str )
{
    char
        *Start,
        **Buff;

    Buff = str->Buff;
    Start = str->BuffStart;
    return *Buff - Start;
}


static int Sseek( Stream str, long where )
{
    char
        *Start,
        **Buff;

    Buff = str->Buff;
    Start = str->BuffStart;
    *Buff = Start + where;
    return 0;
}


static int Sputc( Stream str, int c )
{
    return 0;
}


static int Sputs( Stream str, char *s, int len )
{
    return 0;
}



static int Fclose( Stream str )
{
    FILE
        *Buff;

    Buff = str->Buff;
    return fclose( Buff );
}


static int Fget( Stream str )
{
    FILE
        *Buff;
    int
        ch;

    if( !str->OpenFlag )        return EOF;

    Buff = str->Buff;

    if( str->BuffPos >= str->BuffLen ) {
        return EOF;
    }

    str->BuffPos++;

    ch = getc( Buff );
    if( (ch == '\r') || (ch == '\n') )  LineNum++;
    if( Debugging && DebugFile ) {
        (void)putc( ch, DebugFile );
        (void)fflush(DebugFile);
    }
    return ch;
}


static int Fuget( Stream str, int ch )
{
    FILE
        *Buff;

    if( str->BuffPos < 0 )      return EOF;
    str->BuffPos--;

    Buff = str->Buff;
    if( (ch == '\r') || (ch == '\n') )  LineNum--;
    return ungetc( ch, Buff );
}


static long Ftell( Stream str )
{
    FILE
        *Buff;

    Buff = str->Buff;
    return ftell( Buff );
}


static int Fseek( Stream str, long where )
{
    FILE
        *Buff;

    Buff = str->Buff;
    return fseek( Buff, where, 0 );
}



static int Fputc( Stream str, int ch )
{
    str->BuffPos++;
    return fputc( ch, str->Buff );
}



static int Fputs( Stream str, char *s, int len )
{
    str->BuffPos += len;
    return fwrite( s, 1, len, str->Buff );
}


int StrFILE( FILE *f, long Length, Stream *res )
{
#if 0
    if( Debugging && !DebugFile ) {
        DebugFile = fopen("debug.out","w");
    }
#endif

    *res = MALLOC( sizeof(struct _strm) );
    if( !*res ) {
        return -E_VMERROR;
    }

    (*res)->cget = Fget;
    (*res)->uget = Fuget;
    (*res)->seek = Fseek;
    (*res)->tell = Ftell;
    (*res)->cput = Fputc;
    (*res)->sput = Fputs;
    (*res)->close = Fclose;
    (*res)->Buff = f;
    (*res)->BuffPos = 0;
    (*res)->BuffLen = Length;
    (*res)->OpenFlag = 1;
    return 0;
}


static int PFBget( Stream str )
{
    int
        res;
    long
        Len;
    static char
        Hex[] = "0123456789ABCDEF";

    if( !str->OpenFlag )        return EOF;

    if( str->Ungotten ) {
        str->Ungotten = 0;
        return (int)str->Unget;
    }

Top:
    switch( str->PFBState ) {
    case 1 :    /* Clear text */
        if( str->BuffPos >= str->BuffLen )      break;
        str->BuffPos++;
        return getc( (FILE *)str->Buff );

    case 2 :    /* Binary hex */
        if( str->NextPFB ) {
            res = str->NextPFB;
            str->NextPFB = 0;
            return res;
        }
        else {
            if( str->BuffPos >= str->BuffLen )  break;
            str->BuffPos++;
            res = getc( (FILE *)str->Buff );
            if( res == EOF )    return EOF;
            str->NextPFB = Hex[res & 0xF];
            return (int)Hex[(res >> 4)&0xF];
        }
    }

    /* If we get here, we need to get another code */
    res = getc( (FILE *)str->Buff );
    if( res == EOF )    return EOF;
    if( res != 0x80 )   return EOF;
    res = getc( (FILE *)str->Buff );
    if( res == EOF )    return EOF;
    if( (res != 1) && (res != 2 ) )     return EOF;
    str->PFBState = res;
    Len = getc( (FILE *)str->Buff );
    Len |= getc( (FILE *)str->Buff ) << 8;
    Len |= ((long)getc( (FILE *)str->Buff )) << 16;
    Len |= ((long)getc( (FILE *)str->Buff )) << 24;
    str->BuffLen = Len;
    str->BuffPos = 0;
    goto Top;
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
    res = (cipher ^ (r >> 8)) & 0xFF;
    r = ((unsigned short)((cipher + r) * c1)) + c2;
    *rp = r;
    return res;
}


static int Cclose( Stream str )
{
    /* Pop the systemdict from the stack */
    PopDict();
    return 0;
}


static int Cget( Stream str )
{
    Stream
        Orig;
    int
        ch1, ch2;

    if( !str->OpenFlag )        return EOF;

    if( str->Ungotten ) {
        str->Ungotten = 0;
        return (int)str->Unget;
    }

    Orig = str->Buff;

    if( str->EncryptHex ) {
        do {
            ch1 = SGET(Orig);
            if( ch1 == EOF ) {
                return EOF;
            }
        } while( !isxdigit(ch1) );
        do {
            ch2 = SGET(Orig);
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
        ch1 = SGET(Orig);
        if( ch1 == EOF ) {
            return EOF;
        }
    }

    return Decrypt( ch1 & 0xFF, &str->EncryptKey );
}


static int Cuget( Stream str, int ch )
{
    if( str->Ungotten ) return -1;

    str->Ungotten = 1;
    str->Unget = ch;
    return 0;
}


static long Ctell( Stream str )
{
    return 0;
}


static int Cseek( Stream str, long where )
{
    return -1;
}


static int Cputc( Stream str, int c )
{
    return 0;
}


static int Cputs( Stream str, char *s, int len )
{
    return 0;
}


int StrCrypt( Stream str, Stream *res )
{
    int
        ch1, ch2, ch3, ch4;

    *res = MALLOC( sizeof(struct _strm) );
    if( !*res ) {
        return -E_VMERROR;
    }

    (*res)->cget = Cget;
    (*res)->uget = Cuget;
    (*res)->seek = Cseek;
    (*res)->tell = Ctell;
    (*res)->cput = Cputc;
    (*res)->sput = Cputs;
    (*res)->close = Cclose;
    (*res)->Buff = str;
    (*res)->BuffPos = 0;
    (*res)->BuffLen = 2147483648;
    (*res)->EncryptKey = 55665U;
    (*res)->Ungotten = 0;
    (*res)->EncryptHex = 0;
    (*res)->OpenFlag = 1;

    /* Figure out the type of the file and skip the first 4 bytes */
    /* Can't use isspace, since it thinks all sorts of stuff is a space */
    ch1 = SGET(str) & 0xFF;
    if( (ch1==' ')||(ch1=='\n')||(ch1=='\r')||(ch1=='\t') ) {
        (*res)->EncryptHex = 1;
        (void)Cget( *res );
        (void)Cget( *res );
        (void)Cget( *res );
        (void)Cget( *res );
    }
    else if( isxdigit(ch1) ) {
        ch2 = SGET(str) & 0xFF;
        ch3 = SGET(str) & 0xFF;
        ch4 = SGET(str) & 0xFF;
        if( isxdigit(ch2) && isxdigit(ch3) && isxdigit(ch4) ) {
            (*res)->EncryptHex = 1;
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
            (void)Decrypt( ch1, &(*res)->EncryptKey );
            (void)Decrypt( ch3, &(*res)->EncryptKey );
            (void)Cget( *res );
            (void)Cget( *res );
        }
    }
    else {
        ch2 = SGET(str) & 0xFF;
        ch3 = SGET(str) & 0xFF;
        ch4 = SGET(str) & 0xFF;
    }

    if( !(*res)->EncryptHex ) {
        (void)Decrypt( ch1, &(*res)->EncryptKey );
        (void)Decrypt( ch2, &(*res)->EncryptKey );
        (void)Decrypt( ch3, &(*res)->EncryptKey );
        (void)Decrypt( ch4, &(*res)->EncryptKey );
    }

    return 0;
}


int StrPFB( FILE *f, Stream *res )
{
    int
        State;
    long
        Length;

    *res = MALLOC( sizeof(struct _strm) );
    if( !*res ) {
        return -E_VMERROR;
    }

    State = getc( f );
    Length = getc( f );
    Length |= getc( f ) << 8;
    Length |= getc( f ) << 16;
    Length |= getc( f ) << 24;

    (*res)->cget = PFBget;
    (*res)->uget = Fuget;
    (*res)->seek = Cseek;
    (*res)->tell = Ctell;
    (*res)->cput = Sputc;
    (*res)->sput = Sputs;
    (*res)->close = Fclose;
    (*res)->Buff = f;
    (*res)->BuffPos = 0;
    (*res)->BuffLen = Length;
    (*res)->OpenFlag = 1;
    (*res)->PFBState = State;
    (*res)->Ungotten = 0;
    (*res)->NextPFB = 0;
    return 0;
}


int StrChar( char *s, long Length, Stream *res )
{
    char
        **t;

    *res = MALLOC( sizeof(struct _strm) + sizeof(char **) );
    if( !*res ) {
        return -E_VMERROR;
    }

    (*res)->cget = Sget;
    (*res)->uget = Suget;
    (*res)->seek = Sseek;
    (*res)->tell = Stell;
    (*res)->cput = Sputc;
    (*res)->sput = Sputs;
    (*res)->close = Sclose;
    (*res)->BuffStart = s;
    t = (char **)(((char *)*res) + sizeof(**res));
    *t = s;
    (*res)->Buff = t;
    (*res)->BuffPos = 0;
    (*res)->BuffLen = Length;
    (*res)->OpenFlag = 1;

    return 0;
}


void CloseStr( Stream str )
{
    str->OpenFlag = 0;
    (void)(*str->close)( str );
}


/*** EOF streams.c ***/
