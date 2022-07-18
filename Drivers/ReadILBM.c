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
#include <stdlib.h>
#include <string.h>
#include "image.h"
#include "ilbm.h"

void *OpenILBM( char *, Image * );
long ReadILBM( void *, Image * );
static void CloseILBM( void * );

void Bits0( void *, void *, int );
void Bits1( void *, void *, int );
void Bits2( void *, void *, int );
void Bits3( void *, void *, int );
void Bits4( void *, void *, int );
void Bits5( void *, void *, int );
void Bits6( void *, void *, int );
void Bits7( void *, void *, int );

InputHandler
    ILBMhandler = {OpenILBM, ReadILBM, CloseILBM};

static unsigned char
    *BitPlanes[ 25 ];                   /* List of bitplanes */
static BMHD_Chunk
    BitmapDesc;                         /* The actual BMHD */
static unsigned char
    RCLUT[256], GCLUT[256], BCLUT[256]; /* Color lookup tables */
static CLUT_Chunk
    CLUT;
static int
    InvertBM,                           /* Invert a bitmap? */
    DPIFound,                           /* Did we find a DPI chunk? */
    RCFound, GCFound, BCFound,          /* Whether the above CLUTS were found */
    RGB_Depth,                          /* # of bits per pixel in RGB mode */
    RGB_Div,                            /* 1 << RGB_Depth */
    Modes,                              /* Suggested screen modes */
    ByteWidth;                          /* Width of image, in bytes */
static unsigned char
    RGB[256][3];                        /* The color map */

void *OpenILBM( char *Name, Image *Img )
{
    void
        *InputFile;                     /* Input file handle */
    long
        Tag;                            /* Current tag */
    CAMG_Chunk
        CAMG_Modes;                     /* The actual CAMG */
    DPI_Chunk
        DPI_Vals;                       /* The resolution we read */
    int
        i, j,                           /* Loop counters */
        n,                              /* Number of bytes read */
        CAMG_Read = 0;                  /* Did we read a CAMG? */
    unsigned char
        *CMap;

    /* Open the file */
    InputFile = OpenTagFile( Name, "r" );
    if( !InputFile ) {
        return 0;
    }

    /* Read in the ILBM ID */
    n = ReadTagData( InputFile, (char *)&Tag, 4 );
    if( n < 0 ) {
        CloseTagFile( InputFile );
        return 0;
    }
    if( Tag != ILBM_ID ) {
        CloseTagFile( InputFile );
        return 0;
    }


    RCFound = GCFound = BCFound = DPIFound = 0;

    /* Read in the rest of the chunks */
    do {
        /* Read in a header */
        Tag = EnterTag( InputFile, 0 );
        if( Tag < 0 ) {
            CloseTagFile( InputFile );
            return 0;
        }

        /* Interpret the header */
        switch( Tag ) {
        case DPI_ID :
            DPIFound = 1;
            n = ReadTagData(InputFile,(char *)&DPI_Vals,sizeof(DPI_Chunk));
            if( n < 0 ) {
                CloseTagFile( InputFile );
                return 0;
            }
            break;
        case CAMG_ID :
            CAMG_Read = 1;
            n = ReadTagData(InputFile,(char *)&CAMG_Modes,sizeof(CAMG_Chunk));
            if( n < 0 ) {
                CloseTagFile( InputFile );
                return 0;
            }
            Modes = CAMG_Modes.CA_Modes & (HIRES|LACE|HAM|EXTRA_HALFBRITE);
            break;
        case BMHD_ID :
            n = ReadTagData(InputFile,(char *)&BitmapDesc,sizeof(BMHD_Chunk));
            if( n < 0 ) {
                CloseTagFile( InputFile );
                return 0;
            }
            break;
        case CMAP_ID :
            n = TagBytesLeft( InputFile );
            if( n > 256*3 )     n = 256*3;
            n = ReadTagData( InputFile, (char *)RGB, n );
            if( n < 0 ) {
                CloseTagFile( InputFile );
                return 0;
            }
            break;
        case CLUT_ID :
            n = ReadTagData( InputFile, (char *)&CLUT, sizeof(CLUT_Chunk) );
            if( n < 0 ) {
                CloseTagFile( InputFile );
                return 0;
            }
            switch( CLUT.Type ) {
            case CLUT_RED :
                RCFound = 1;
                for( i = 0; i < 256; i++ )      RCLUT[i] = CLUT.LUT[i];
                break;
            case CLUT_GREEN :
                GCFound = 1;
                for( i = 0; i < 256; i++ )      GCLUT[i] = CLUT.LUT[i];
                break;
            case CLUT_BLUE :
                BCFound = 1;
                for( i = 0; i < 256; i++ )      BCLUT[i] = CLUT.LUT[i];
                break;
            }
            break;
        }

        if( Tag != BODY_ID ) {
            (void)ExitTag( InputFile );
        }
    } while( Tag != BODY_ID );

    if( !CAMG_Read ) {
        Modes = 0;
    }

    if( !RCFound ) {
        for( i = 0; i < 256; i++ )      RCLUT[i] = i;
    }
    if( !GCFound ) {
        for( i = 0; i < 256; i++ )      GCLUT[i] = i;
    }
    if( !BCFound ) {
        for( i = 0; i < 256; i++ )      BCLUT[i] = i;
    }

    /* Calculate the width of the raster (word aligned!) */
    ByteWidth = ((BitmapDesc.BM_Width + 15) / 16);
    ByteWidth *= 2;

    /* Copy some data */
    Img->Width = BitmapDesc.BM_Width;
    Img->Height = BitmapDesc.BM_Height;

    /* Establish DPI resolution */
    if( DPIFound ) {
        Img->XDPI = DPI_Vals.XDPI;
        Img->YDPI = DPI_Vals.YDPI;
    }
    else if( BitmapDesc.BM_XAspect && BitmapDesc.BM_YAspect ) {
        if( Modes & HIRES ) {
            Img->XDPI = 64;
            Img->YDPI = (64*BitmapDesc.BM_XAspect)/BitmapDesc.BM_YAspect;
        }
        else {
            Img->XDPI = 32;
            Img->YDPI = (32*BitmapDesc.BM_XAspect)/BitmapDesc.BM_YAspect;
        }
    }
    else {
        if( Modes & HIRES ) {
            Img->XDPI = 64;
        }
        else {
            Img->XDPI = 32;
        }
        if( Modes & LACE ) {
            Img->YDPI = 56;
        }
        else {
            Img->YDPI = 29;
        }
    }

    if( Modes & EXTRA_HALFBRITE ) {
        /* Fill in the colormap with extra-halfbrite colors */
        for( i = 0; i < 32; i++ ) {
            RGB[i+32][0] = RGB[i][0] / 2;
            RGB[i+32][1] = RGB[i][1] / 2;
            RGB[i+32][2] = RGB[i][2] / 2;
        }
    }

    if( BitmapDesc.BM_Depth > 8 ) {
        RGB_Depth = BitmapDesc.BM_Depth / 3;
        RGB_Div = (1 << RGB_Depth) - 1;
    }
    else {
        RGB_Depth = 0;
    }

    if( (BitmapDesc.BM_Depth > 8) || (Modes & HAM) ) {
        i = Img->Width; j = Img->Height;

        Img->ImageType = IMG_RGB;
        Img->Data0 = CreateChannel( i, j );
        if( !Img->Data0 ) {
            CloseTagFile( InputFile );
            return 0;
        }
        Img->Data1 = CreateChannel( i, j );
        if( !Img->Data1 ) {
            DestroyChannel( Img->Data0 );
            CloseTagFile( InputFile );
            return 0;
        }
        Img->Data2 = CreateChannel( i, j );
        if( !Img->Data2 ) {
            DestroyChannel( Img->Data0 );
            DestroyChannel( Img->Data1 );
            CloseTagFile( InputFile );
            return 0;
        }
        Img->CmapSize = 0;
        Img->ColorMap = 0;
    }
    else {
        Img->ImageType = IMG_CMAP;
        if( BitmapDesc.BM_Depth == 8 ) {
            /* Might be IMG_MONO */
            Img->ImageType = IMG_MONO;
            for( i = 0; i < 256; i++ ) {
                if( RGB[i][0] != i ) {Img->ImageType = IMG_CMAP; break;}
                if( RGB[i][1] != i ) {Img->ImageType = IMG_CMAP; break;}
                if( RGB[i][2] != i ) {Img->ImageType = IMG_CMAP; break;}
            }
        }
        else if( BitmapDesc.BM_Depth == 1 ) {
            /* Check for IMG_BILEVEL... */
            if( (RGB[0][0] == RGB[0][1]) && (RGB[0][2] == RGB[0][2]) &&
                (RGB[1][0] == RGB[1][1]) && (RGB[1][1] == RGB[1][2]) )
            {
                if( (RGB[0][0] == 0) && (RGB[1][0] == 255) ) {
                    /* IMG_BILEVEL... */
                    InvertBM = 0;
                }
                else if( (RGB[0][0] == 0) && (RGB[1][0] == 0xF0) ) {
                    Img->ImageType = IMG_BILEVEL;
                    InvertBM = 0;
                }
                else if( (RGB[0][0] == 255) && (RGB[1][0] == 0) ) {
                    Img->ImageType = IMG_BILEVEL;
                    InvertBM = 1;
                }
                else if( (RGB[0][0] == 0xF0) && (RGB[1][0] == 0) ) {
                    Img->ImageType = IMG_BILEVEL;
                    InvertBM = 1;
                }
            }
        }

        i = Img->Width; j = Img->Height;

        if( Img->ImageType == IMG_BILEVEL ) {
            Img->Data0 = CreateChannel( (i+7)/8, j );
            RGB[0][0] = RGB[0][1] = RGB[0][2] = 0;
            RGB[1][0] = RGB[1][1] = RGB[1][2] = 255;
        }
        else {
            Img->Data0 = CreateChannel( i, j );
        }
        if( !Img->Data0 ) {
            CloseTagFile( InputFile );
            return 0;
        }

        Img->CmapSize = 1 << BitmapDesc.BM_Depth;
        Img->ColorMap = malloc( 3 * Img->CmapSize );
        if( !Img->ColorMap ) {
            DestroyChannel( Img->Data0 );
            CloseTagFile( InputFile );
            return 0;
        }
        CMap = Img->ColorMap;
        n = 0;
        for( i = 0; i < Img->CmapSize; i++ ) {
            CMap[3*i  ] = RGB[i][0];
            CMap[3*i+1] = RGB[i][1];
            CMap[3*i+2] = RGB[i][2];
            if( RGB[i][0] & 0x0F ) n = 1;
            if( RGB[i][1] & 0x0F ) n = 1;
            if( RGB[i][2] & 0x0F ) n = 1;
        }
        if( !n ) {
            /* No colors have low-order-bits set */
            for( i = 0; i < Img->CmapSize; i++ ) {
                CMap[3*i  ] |= (CMap[3*i  ] >> 4) & 0x0F;
                CMap[3*i+1] |= (CMap[3*i+1] >> 4) & 0x0F;
                CMap[3*i+2] |= (CMap[3*i+2] >> 4) & 0x0F;
            }
        }
    }

    n = BitmapDesc.BM_Depth;
    if( BitmapDesc.BM_Mask == BM_MSK_HASMASK )  n++;

    for( i = 0; i < n; i++ ) {
        BitPlanes[ i ] = malloc( ByteWidth );
        if( !BitPlanes[i] ) {
            for( i--; i >= 0; i-- ) {
                free( BitPlanes[i] );
            }
            return 0;
        }
    }

    return (void *)InputFile;
}

#define HAM8( P, r, g, b )      { \
    int _V_ = P & 0xC0; \
    P &= 0x3F; \
    switch( _V_ ) { \
    case 0x00 : r = RGB[P][0]; g = RGB[P][1]; b = RGB[P][2]; break; \
    case 0x40 : b = (b & 0x03) | (P<<2); break; \
    case 0x80 : r = (r & 0x03) | (P<<2); break; \
    case 0xC0 : g = (g & 0x03) | (P<<2); break; \
    } \
}


#define HAMPIX( P, r, g, b )    { \
    int _V_ = P & 0x30; \
    P &= 0x0F; \
    switch( _V_ ) { \
    case 0x00 : r = RGB[P][0]; g = RGB[P][1]; b = RGB[P][2]; break; \
    case 0x10 : b = 0x11 * P; break; \
    case 0x20 : r = 0x11 * P; break; \
    case 0x30 : g = 0x11 * P; break; \
    } \
}


long ReadILBM( void *v, Image *Img )
{
    unsigned char
        *PlanePtr,
        *Data0,
        *Data1,
        *Data2;
    int
        Byte, n, t;
    char
        ByteVal;
    short
        Count,
        dd,
        r, g, b,
        i, j, k;

    dd = BitmapDesc.BM_Depth;
    if( BitmapDesc.BM_Mask == BM_MSK_HASMASK )  dd++;

    /* For each row, do */
    for( i = 0; i < Img->Height; i++ ) {
        Data0 = GetRow( Img->Data0, i );
        if( Img->ImageType == IMG_RGB ) {
            Data1 = GetRow( Img->Data1, i );
            Data2 = GetRow( Img->Data2, i );
        }

        /* For each plane, do */
        for( j = 0; j < dd; j++ ) {

            /* Read the row */
            PlanePtr = BitPlanes[ j ];

            switch( BitmapDesc.BM_Compression ) {
            /* Decompress the file */

            case BM_RUNLENGTH :
                /* Electronic Arts Run-Length compression */
                Count = 0;
                while( Count < ByteWidth ) {
                    /* Read the control character */
                    Byte = GetTagByte( v );
                    if( Byte < 0 ) {
                        for( i = 0; i < dd; i++ ) {
                            free( BitPlanes[i] );
                        }
                        CloseTagFile( v );
                        return /*0;*/1;
                    }
                    ByteVal = Byte;

                    /* Examine the control character */
                    if( ByteVal >= 0) {
                        /* A string of non-compressed bytes */
                        for( k = 0; k <= ByteVal; k++ ) {
                            Byte = GetTagByte( v );
                            if( Byte < 0 ) {
                                for( i = 0; i < dd; i++ ) {
                                    free( BitPlanes[i] );
                                }
                                CloseTagFile( v );
                                return /*0;*/1;
                            }
                            *PlanePtr++ = Byte;
                        }
                        Count += 1 + (int)ByteVal;
                    }
                    else if( ByteVal > -128 ) {
                        /* A run-length encoded string */
                        Byte = GetTagByte( v );
                        if( Byte < 0 ) {
                            for( i = 0; i < dd; i++ ) {
                                free( BitPlanes[i] );
                            }
                            CloseTagFile( v );
                            return /*0;*/1;
                        }
                        for( k = 0; k >= ByteVal; k-- ) {
                            *PlanePtr++ = (unsigned char)Byte;
                        }
                        Count += 1 - (int)ByteVal;
                    }
                    else {
                        /* This value should actually never be seen */
                        ByteVal = 0;
                    }
                }
                break;

            case BM_NONE :
                /* Not compressed */
                n = ReadTagData( v, (char *)PlanePtr, ByteWidth );
                if( n < 0 ) {
                    for( i = 0; i < dd; i++ ) {
                        free( BitPlanes[i] );
                    }
                    CloseTagFile( v );
                    return /*0;*/1;
                }
                break;

            default :
                for( i = 0; i < dd; i++ ) {
                    free( BitPlanes[i] );
                }
                CloseTagFile( v );
                return /*0;*/1;
            } /* End switch */
        } /* End forall planes */

        if( RGB_Depth ) {
            Bits0( BitPlanes[0], Data0, Img->Width );
            Bits0( BitPlanes[RGB_Depth], Data1, Img->Width );
            Bits0( BitPlanes[2*RGB_Depth], Data2, Img->Width );
            switch( RGB_Depth ) {
            case 8 :
                Bits7( BitPlanes[7], Data0, Img->Width );
                Bits7( BitPlanes[RGB_Depth+7], Data1, Img->Width );
                Bits7( BitPlanes[2*RGB_Depth+7], Data2, Img->Width );
                /* FALLTHROUGH */
            case 7 :
                Bits6( BitPlanes[6], Data0, Img->Width );
                Bits6( BitPlanes[RGB_Depth+6], Data1, Img->Width );
                Bits6( BitPlanes[2*RGB_Depth+6], Data2, Img->Width );
                /* FALLTHROUGH */
            case 6 :
                Bits5( BitPlanes[5], Data0, Img->Width );
                Bits5( BitPlanes[RGB_Depth+5], Data1, Img->Width );
                Bits5( BitPlanes[2*RGB_Depth+5], Data2, Img->Width );
                /* FALLTHROUGH */
            case 5 :
                Bits4( BitPlanes[4], Data0, Img->Width );
                Bits4( BitPlanes[RGB_Depth+4], Data1, Img->Width );
                Bits4( BitPlanes[2*RGB_Depth+4], Data2, Img->Width );
                /* FALLTHROUGH */
            case 4 :
                Bits3( BitPlanes[3], Data0, Img->Width );
                Bits3( BitPlanes[RGB_Depth+3], Data1, Img->Width );
                Bits3( BitPlanes[2*RGB_Depth+3], Data2, Img->Width );
                /* FALLTHROUGH */
            case 3 :
                Bits2( BitPlanes[2], Data0, Img->Width );
                Bits2( BitPlanes[RGB_Depth+2], Data1, Img->Width );
                Bits2( BitPlanes[2*RGB_Depth+2], Data2, Img->Width );
                /* FALLTHROUGH */
            case 2 :
                Bits1( BitPlanes[1], Data0, Img->Width );
                Bits1( BitPlanes[RGB_Depth+1], Data1, Img->Width );
                Bits1( BitPlanes[2*RGB_Depth+1], Data2, Img->Width );
                break;
            }
            if( RGB_Depth < 8 ) {
                for( j = 0; j < Img->Width; j++ ) {
                    r = Data0[j];
                    g = Data1[j];
                    b = Data2[j];
                    Data0[j] = RCLUT[(255*r)/RGB_Div];
                    Data1[j] = GCLUT[(255*g)/RGB_Div];
                    Data2[j] = BCLUT[(255*b)/RGB_Div];
                }
            }
            else {
                for( j = 0; j < Img->Width; j++ ) {
                    Data0[j] = RCLUT[Data0[j]];
                    Data1[j] = GCLUT[Data1[j]];
                    Data2[j] = BCLUT[Data2[j]];
                }
            }
        }
        else if( Img->ImageType == IMG_BILEVEL ) {
            if( InvertBM ) {
                for( j = 0; j < ByteWidth; j++ ) {
                    BitPlanes[0][j] = ~BitPlanes[0][j];
                }
            }
            memcpy( Data0, BitPlanes[0], ByteWidth );
        }
        else {
            Bits0( BitPlanes[0], Data0, Img->Width );
            switch( BitmapDesc.BM_Depth ) {
            case 8 :
                Bits7( BitPlanes[7], Data0, Img->Width );
                /* FALLTHROUGH */
            case 7 :
                Bits6( BitPlanes[6], Data0, Img->Width );
                /* FALLTHROUGH */
            case 6 :
                Bits5( BitPlanes[5], Data0, Img->Width );
                /* FALLTHROUGH */
            case 5 :
                Bits4( BitPlanes[4], Data0, Img->Width );
                /* FALLTHROUGH */
            case 4 :
                Bits3( BitPlanes[3], Data0, Img->Width );
                /* FALLTHROUGH */
            case 3 :
                Bits2( BitPlanes[2], Data0, Img->Width );
                /* FALLTHROUGH */
            case 2 :
                Bits1( BitPlanes[1], Data0, Img->Width );
                break;
            }
            if( Modes & HAM ) {
                r = RGB[0][0];  g = RGB[0][1];  b = RGB[0][2];
                if( BitmapDesc.BM_Depth > 6 ) {
                    for( j = 0; j < Img->Width; j++ ) {
                        t = Data0[j];
                        HAM8( t, r, g, b );
                        Data0[j] = r;
                        Data1[j] = g;
                        Data2[j] = b;
                    }
                }
                else {
                    for( j = 0; j < Img->Width; j++ ) {
                        t = Data0[j];
                        HAMPIX( t, r, g, b );
                        Data0[j] = r;
                        Data1[j] = g;
                        Data2[j] = b;
                    }
                }
            }
        }


        PutRow( Img->Data0, i );
        if( Img->ImageType == IMG_RGB ) {
            PutRow( Img->Data1, i );
            PutRow( Img->Data2, i );
        }
    } /* End forall rows */

    for( i = 0; i < dd; i++ ) {
        free( BitPlanes[i] );
    }

    (void)ExitTag( v ); /* BODY */
    (void)ExitTag( v ); /* FORM */
    CloseTagFile( v );
    return 1;
}


static void CloseILBM( void *v )
{
    /* Nothing really done here... */
}


/*** EOF readilbm.c ***/
