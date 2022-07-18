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


void SaveBMP( Image *Img, char *FileName )
{
    FILE
        *f;
    struct BMFileHeader
        Hdr;
    struct BMInfoHeader
        Info;
    int
        RowPad,
        i, j, w;
    long
        Pad = 0,
        CmapSize,
        ByteSize;
    unsigned char
        *d0, *d1, *d2;

    f = fopen( FileName, "w+" );
    if( !f )    return;

    Hdr.ID = ('B' << 8) | 'M';
    Hdr.FileSize = sizeof(Hdr) + sizeof(Info);
    Hdr.Reserved1 = Hdr.Reserved2 = 0;
    Hdr.BitOffset = sizeof(Hdr) + sizeof(Info);

    Info.StructSize = sizeof(Info);
    Info.ImageWidth = Img->Width;
    Info.ImageHeight = Img->Height;
    Info.ImagePlanes = 1;
    Info.ColorsUsed = Img->CmapSize;
    Info.Compression = 0;
    Info.XPPM = Img->XDPI * 40;
    Info.YPPM = Img->YDPI * 40;
    Info.ColorsUsed = Info.ImportantColors = CmapSize = Img->CmapSize;

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        ByteSize = (Img->Width + 7) / 8;
        RowPad = 4 - ByteSize % 4;
        ByteSize *= Img->Height;
        Info.BitsPerPixel = 1;
        Info.ColorsUsed = Info.ImportantColors = CmapSize = 2;
        break;

    case IMG_CMAP :
        if( Img->CmapSize > 16 ) {
            ByteSize = Img->Width * Img->Height;
            RowPad = 4 - Img->Width % 4;
            Info.BitsPerPixel = 8;
        }
        else if( Img->CmapSize > 2 ) {
            ByteSize = (Img->Width + 1) / 2;
            RowPad = 4 - ByteSize % 4;
            ByteSize *= Img->Height;
            Info.BitsPerPixel = 4;
        }
        else {
            ByteSize = (Img->Width + 7) / 8;
            RowPad = 4 - ByteSize % 4;
            ByteSize *= Img->Height;
            Info.BitsPerPixel = 1;
        }
        break;

    case IMG_MONO :
        ByteSize = Img->Width * Img->Height;
        RowPad = 4 - Img->Width % 4;
        Info.BitsPerPixel = 8;
        Info.ColorsUsed = Info.ImportantColors = CmapSize = 256;
        break;

    case IMG_RGB :
        Info.ColorsUsed = Info.ImportantColors = CmapSize = 0;
        ByteSize = Img->Width * Img->Height * 3;
        RowPad = 4 - (Img->Width * 3) % 4;
        Info.BitsPerPixel = 24;
        break;
    }

    if( RowPad == 4 )   RowPad = 0;
    ByteSize += Img->Height * RowPad;

    Info.ImageSize = ByteSize;
    Hdr.BitOffset += 4*Info.ColorsUsed;
    Hdr.FileSize += 4*Info.ColorsUsed + ByteSize;

    SwabLong( &Hdr.FileSize );
    SwabLong( &Hdr.BitOffset );

    SwabLong( &Info.StructSize );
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

    if( fwrite( (char *)&Hdr, sizeof(Hdr), 1, f ) != 1 )        goto Error;
    if( fwrite( (char *)&Info, sizeof(Info), 1, f ) != 1 )      goto Error;

    if( Img->ImageType == IMG_MONO ) {
        for( i = 0; i < CmapSize; i++ ) {
            if( putc( i, f ) == EOF )   goto Error;
            if( putc( i, f ) == EOF )   goto Error;
            if( putc( i, f ) == EOF )   goto Error;
            if( putc( 0, f ) == EOF )   goto Error;
        }
    }
    else {
        for( i = 0; i < CmapSize; i++ ) {
            if( putc( Img->ColorMap[3*i+2], f ) == EOF )        goto Error;
            if( putc( Img->ColorMap[3*i+1], f ) == EOF )        goto Error;
            if( putc( Img->ColorMap[3*i  ], f ) == EOF )        goto Error;
            if( putc( 0, f ) == EOF )                           goto Error;
        }
    }

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        w = (Img->Width + 7) / 8;
        for( i = Img->Height - 1; i >= 0; i-- ) {
            d0 = GetRow( Img->Data0, i );
            if( !d0 )   goto Error;
            if( fwrite( (char *)d0, w, 1, f ) != 1 )    goto Error;
            if( RowPad ) {
                if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
            }
        }
        break;
    case IMG_CMAP :
        if( Img->CmapSize > 16 ) {
            for( i = Img->Height - 1; i >= 0; i-- ) {
                d0 = GetRow( Img->Data0, i );
                if( !d0 )       goto Error;
                if( fwrite( (char *)d0, Img->Width, 1, f ) != 1 ) goto Error;
                if( RowPad ) {
                    if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
                }
            }
        }
        else if( Img->CmapSize > 2 ) {
            for( i = Img->Height - 1; i >= 0; i-- ) {
                d0 = GetRow( Img->Data0, i );
                if( !d0 )       goto Error;
                for( j = 0; j < Img->Width; j += 2 ) {
                    w  = (d0[j  ] & 0x0F) << 4;
                    w |= (d0[j+1] & 0x0F);
                    if( putc( w, f ) == EOF )   goto Error;
                }
                if( RowPad ) {
                    if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
                }
            }
        }
        else {
            for( i = Img->Height - 1; i >= 0; i-- ) {
                d0 = GetRow( Img->Data0, i );
                if( !d0 )       goto Error;
                for( j = 0; j < Img->Width; j += 8 ) {
                    w  = (d0[j  ] & 0x01) << 7;
                    w |= (d0[j+1] & 0x01) << 6;
                    w |= (d0[j+2] & 0x01) << 5;
                    w |= (d0[j+3] & 0x01) << 4;
                    w |= (d0[j+4] & 0x01) << 3;
                    w |= (d0[j+5] & 0x01) << 2;
                    w |= (d0[j+6] & 0x01) << 1;
                    w |= (d0[j+7] & 0x01);
                    if( putc( w, f ) == EOF )   goto Error;
                }
                if( RowPad ) {
                    if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
                }
            }
        }
        break;
    case IMG_MONO :
        for( i = Img->Height - 1; i >= 0; i-- ) {
            d0 = GetRow( Img->Data0, i );
            if( !d0 )   goto Error;
            if( fwrite( (char *)d0, Img->Width, 1, f ) != 1 )   goto Error;
            if( RowPad ) {
                if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
            }
        }
        break;
    case IMG_RGB :
        for( i = Img->Height - 1; i >= 0; i-- ) {
            d0 = GetRow( Img->Data0, i );
            d1 = GetRow( Img->Data1, i );
            d2 = GetRow( Img->Data2, i );
            if( !d0 || !d1 || !d2 )     goto Error;
            for( j = 0; j < Img->Width; j++ ) {
                if( putc( d2[j], f ) == EOF )   goto Error;
                if( putc( d1[j], f ) == EOF )   goto Error;
                if( putc( d0[j], f ) == EOF )   goto Error;
            }
            if( RowPad ) {
                if( fwrite( (char *)&Pad, RowPad, 1, f ) != 1 ) goto Error;
            }
        }
        break;
    }

Error :
    fclose( f );
}

/*** EOF savebmp.c ***/
