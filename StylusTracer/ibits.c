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
#define BODY(Bit) \
    w8 = (Width >> 3) - 1; \
    if( w8 ) do { \
        x = 0; \
        if( *Src++ & Bit )      x |= 0x80; \
        if( *Src++ & Bit )      x |= 0x40; \
        if( *Src++ & Bit )      x |= 0x20; \
        if( *Src++ & Bit )      x |= 0x10; \
        if( *Src++ & Bit )      x |= 0x08; \
        if( *Src++ & Bit )      x |= 0x04; \
        if( *Src++ & Bit )      x |= 0x02; \
        if( *Src++ & Bit )      x |= 0x01; \
        *Dst++ = x; \
    } while( --w8 >= 0 )

#define TAIL(Bit) \
    x = 0; \
    w8 = Width & 7; \
    if( !w8 )   goto End1; \
    if( *Src++ & Bit )          x |= 0x80; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x40; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x20; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x10; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x08; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x04; \
    if( !--w8 ) goto End; \
    if( *Src++ & Bit )          x |= 0x02; \
    if( !--w8 ) goto End; \
    if( *Src & Bit )            x |= 0x01; \
End : \
    *Dst = x; \
End1 :

void IBits0( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x01);
    TAIL(0x01);
}


void IBits1( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x02);
    TAIL(0x02);
}

void IBits2( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x04);
    TAIL(0x04);
}

void IBits3( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x08);
    TAIL(0x08);
}

void IBits4( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x10);
    TAIL(0x10);
}

void IBits5( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x20);
    TAIL(0x20);
}

void IBits6( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x40);
    TAIL(0x40);
}

void IBits7( unsigned char *Src, unsigned char *Dst, int Width )
{
    int
        w8;
    unsigned char
        x;

    BODY(0x80);
    TAIL(0x80);
}

/*** EOF ibits.c ***/
