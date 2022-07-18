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
typedef struct _strm *Stream;
struct _strm {
    int
        (*cget)( Stream ),
        (*uget)( Stream, int ),
        (*seek)( Stream, long ),
        (*cput)( Stream, int ),
        (*sput)( Stream, char *, int ),
        (*close)( Stream );
    long
        (*tell)( Stream );
    void
        *Buff,
        *BuffStart;
    long
        BuffPos,
        BuffLen;
    unsigned short
        EncryptKey;                     /* For EEXEC */
    char
        Ungotten,                       /* Did an unget? */
        Unget;                          /* If so, what it is */
    unsigned char
        EncryptHex,                     /* 0 = binary, 1 = hex */
        OpenFlag,                       /* Still open? */
        PFBState,                       /* State of PFB */
        NextPFB;                        /* Next PFB character */
};

#define SGET(s)         (*(s)->cget)( (s) )
#define SUNGET(s,c)     (*(s)->uget)( (s), (c) )
#define SSEEK(s,w)      (*(s)->seek)( (s), (w) )
#define STELL(s)        (*(s)->tell)( (s) )
#define SPUTC(s,c)      (*(s)->cput)( (s), (c) )
#define SPUTS(s,c,i)    (*(s)->sput)( (s), (c), (i) )
#define SCLOSE(s)       (*(s)->close)( (s) )

int
    StrFILE( FILE *, long, Stream * ),
    StrPFB( FILE *, Stream * ),
    StrCrypt( Stream, Stream * ),
    StrChar( char *, long, Stream * );
void
    CloseStr( Stream );

/*** EOF streams.h ***/
