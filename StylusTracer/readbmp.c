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
#include "bmp.h"

static void *OpenBMP( char *, Image * );
static long ReadBMP( void *, Image * );
static void CloseBMP( void * );

InputHandler
    BMPHandler = { OpenBMP, ReadBMP, CloseBMP };

static void SwabShort( unsigned short *Data )
{
    int
        t;
    char
        *s;

    s = (char *)Data;
    t = s[0]; s[0] = s[1]; s[1] = t;
}

static void SwabLong( unsigned long *Data )
{
    int
        t;
    char
        *s;

    s = (char *)Data;
    t = s[0]; s[0] = s[3]; s[3] = t;
    t = s[1]; s[1] = s[2]; s[2] = t;
}


static FILE
    *InFile;
static struct BMFileHeader
    Hdr;
static BMInfoHeader
    Info;

static void *OpenBMP( char *FileName, Image *Img )
{
    int
        n;

    InFile = fopen( FileName, "r" );
    if( !InFile )       return 0;

    if( fread( (char *)&Hdr, sizeof(Hdr), 1, InFile ) != 1 )    goto Error;

    if( Hdr.ID != (('B'<<8)|'M') ) goto Error;

    SwabLong( &Hdr.FileSize );
    SwabLong( &Hdr.BitOffset );

    (void)memset( (char *)&Info, sizeof(Info), 0 );

    n = fread( (char *)&Info.StructSize, sizeof(long), 1, InFile );
    if( n != 1 )        goto Error;
    SwabLong( &Info.StructSize );

    if( Info.StructSize <= sizeof(Info) ) {
        n = fread( (char *)&Info.ImageWidth, Info.StructSize-4, 1, InFile );
        if( n != 1 )    goto Error;
    }
    else {
        n = fread( (char *)&Info.ImageWidth, sizeof(Info)-4, 1, InFile );
        if( n != 1 )    goto Error;
        for( n = sizeof(Info); n < Info.StructSize; n++ ) {
            if( getc( InFile ) == EOF ) goto Error;
        }
    }
    SwabLong( &Info.ImageWidth );
    SwabLong( &Info.ImageHeight );
    SwabShort( &Info.ImagePlanes );
    SwabShort( &Info.BitsPerPixel );
    SwabLong( &Info.Compression );
    SwabLong( &Info.ImageSize );
    SwabLong( &Info.XPPM );
    SwabLong( &Info.YPPM );
    SwabLong( &Info.ColorsUsed );
    SwabLong( &Info.ImportantColors );

    Img->CmapSize = 0;

    if( Info.ImagePlanes != 1 ) goto Error;
    switch( Info.BitsPerPixel ) {
    case 1 :
        if( Info.ColorsUsed ) {
            Img->ImageType = IMG_CMAP;
        }
        else {
            Img->ImageType = IMG_BILEVEL;
            Img->CmapSize = 2;
        }
        break;
    case 2 :
    case 4 :
    case 8 :
        if( Info.ColorsUsed ) {
            Img->ImageType = IMG_CMAP;
        }
        else {
            Img->ImageType = IMG_MONO;
        }
        break;
    case 24 :
        Img->ImageType = IMG_RGB;
        break;
    default :
        goto Error;
    }

    if( Img->ImageType == IMG_CMAP ) {
        Img->CmapSize = 1 << Info.BitsPerPixel;
    }

    Img->Width = Info.ImageWidth;
    Img->Height = Info.ImageHeight;

    return (void *)1;

Error :
    if( InFile ) {
        fclose( InFile );
        InFile = 0;
        return 0;
    }
}


static long ReadBMP( void *Foo, Image *Img )
{
}


static void CloseBMP( void *Foo )
{
}

/*** EOF readbmp.c ***/
