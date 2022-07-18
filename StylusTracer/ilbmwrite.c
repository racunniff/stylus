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
#include "ilbm.h"

int WriteILBM( Image *Img, char *Name )
{
    void
        *Out;
    unsigned char
        *Row = 0,
        *RLE = 0,
        *Curr;
    long
        Tag;
    DPI_Chunk
        DPI_Data;
    static BMHD_Chunk
        BMHD_data = {
            0, 0, 0, 0, 0, 0,   /* Width, Height, XPos, YPos, Depth, Mask */
            BM_RUNLENGTH, 0, 0, /* Compression, pad, transparency */
            0, 0,               /* XAspect, YAspect */
            0, 0,               /* PageWidth, PageHeight */
        };
    int
        Depth, i, n, bw;

    Out = OpenTagFile( Name, "w+" );
    if( !Out ) {
        return 0;
    }

    Tag = ILBM_ID;
    n = WriteTagData( Out, (char *)&Tag, 4 );
    if( n < 0 ) goto Error;

    /* Write the BMHD */
    BMHD_data.BM_Width = BMHD_data.BM_PageWidth = Img->Width;
    BMHD_data.BM_Height = BMHD_data.BM_PageHeight = Img->Height;

    if( Img->XDPI && Img->YDPI ) {
        BMHD_data.BM_XAspect = 10;
        BMHD_data.BM_YAspect = (10*Img->XDPI)/Img->YDPI;
    }
    else {
        BMHD_data.BM_XAspect = 10;
        BMHD_data.BM_YAspect = 11;
    }

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        BMHD_data.BM_Depth = Depth = 1;
        break;
    case IMG_CMAP :
        for( i = 2, n = 1; i < Img->CmapSize; i<<=1, n++ ) {
            /* NOTHING */
        }
        BMHD_data.BM_Depth = Depth = n;
        break;
    case IMG_MONO :
        BMHD_data.BM_Depth = Depth = 8;
        break;
    case IMG_RGB :
        BMHD_data.BM_Depth = Depth = 24;
        break;
    }


    n = EnterTag( Out, BMHD_ID );
    if( n < 0 ) goto Error;
    n = WriteTagData( Out, (char *)&BMHD_data, sizeof(BMHD_Chunk) );
    if( n < 0 ) goto Error;
    n = ExitTag( Out );
    if( n < 0 ) goto Error;

    /* Write the DPI chunk */
    if( Img->XDPI && Img->YDPI ) {
        n = EnterTag( Out, DPI_ID );
        if( n < 0 )     goto Error;
        DPI_Data.XDPI = Img->XDPI;
        DPI_Data.YDPI = Img->YDPI;
        n = WriteTagData( Out, (char *)&DPI_Data, sizeof(DPI_Chunk) );
        if( n < 0 )     goto Error;
        n = ExitTag( Out );
        if( n < 0 )     goto Error;
    }

    /* Write the CMAP */
    if( Img->ImageType != IMG_RGB ) {
        n = EnterTag( Out, CMAP_ID );
        if( n < 0 )     goto Error;
    }

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        n = PutTagByte( Out, 0x00 );    if( n < 0 )     goto Error;
        n = PutTagByte( Out, 0x00 );    if( n < 0 )     goto Error;
        n = PutTagByte( Out, 0x00 );    if( n < 0 )     goto Error;
        n = PutTagByte( Out, 0xFF );    if( n < 0 )     goto Error;
        n = PutTagByte( Out, 0xFF );    if( n < 0 )     goto Error;
        n = PutTagByte( Out, 0xFF );    if( n < 0 )     goto Error;
        break;
    case IMG_CMAP :
        n = WriteTagData( Out, (char *)Img->ColorMap, 3*(1<<Depth) );
        if( n < 0 )     goto Error;
        break;
    case IMG_MONO :
        for( i = 0; i < 256; i++ ) {
            n = PutTagByte( Out, i );   if( n < 0 )     goto Error;
            n = PutTagByte( Out, i );   if( n < 0 )     goto Error;
            n = PutTagByte( Out, i );   if( n < 0 )     goto Error;
        }
        break;
    }

    if( Img->ImageType != IMG_RGB ) {
        n = ExitTag( Out );
        if( n < 0 )     goto Error;
    }

    /* Write the BODY chunk */
    n = EnterTag( Out, BODY_ID );
    if( n < 0 ) goto Error;
    bw = 2*((Img->Width + 15)/16);
    Row = nalloc( bw );
    RLE = nalloc( bw + bw/2 );
    if( !Row || !RLE )  goto Error;

    Row[bw-2] = Row[bw-1] = 0;

    if( Img->ImageType == IMG_RGB ) {
        for( i = 0; i < Img->Height; i++ ) {
            /* Write the RED data */
            if( !RowDone() )    goto Error;
            Curr = GetRow( Img->Data0, i );
            if( !Curr ) goto Error;
            IBits0( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits1( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits2( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits3( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits4( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits5( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits6( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits7( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;

            /* Write the GREEN data */
            Curr = GetRow( Img->Data1, i );
            if( !Curr ) goto Error;
            IBits0( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits1( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits2( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits3( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits4( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits5( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits6( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits7( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;

            /* Write the BLUE data */
            Curr = GetRow( Img->Data2, i );
            if( !Curr ) goto Error;
            IBits0( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits1( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits2( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits3( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits4( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits5( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits6( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            IBits7( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
        }
    }
    else if( Img->ImageType == IMG_BILEVEL ) {
        /* Write out the single bitplane */
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    goto Error;
            Curr = GetRow( Img->Data0, i );
            if( !Curr ) goto Error;
            n = RLEncode( Curr, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
        }
    }
    else {
        /* Write the single channel */
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    goto Error;
            Curr = GetRow( Img->Data0, i );
            if( !Curr ) goto Error;

            IBits0( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 2 )     continue;

            IBits1( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 3 )     continue;

            IBits2( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 4 )     continue;

            IBits3( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 5 )     continue;

            IBits4( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 6 )     continue;

            IBits5( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 7 )     continue;

            IBits6( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
            if( Depth < 8 )     continue;

            IBits7( Curr, Row, Img->Width );
            n = RLEncode( Row, RLE, bw );
            n = WriteTagData( Out, (char *)RLE, n );
            if( n < 0 ) goto Error;
        }
    }

    nfree( RLE );
    nfree( Row );
    RLE = Row = 0;
    n = ExitTag( Out );
    if( n < 0 ) goto Error;

    /* Clean up */
    n = ExitTag( Out );
    if( n < 0 ) goto Error;
    n = CloseTagFile( Out );
    if( n < 0 ) return 0;
    return 1;

Error :
    if( RLE )   nfree( RLE );
    if( Row )   nfree( Row );
    if( Out )   (void)CloseTagFile( Out );
    return 0;
}

/*** EOF ilbmwrite.c ***/
