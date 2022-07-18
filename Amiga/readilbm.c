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
        /***************************************************************\
        *                                                               *
        *       FILE:                                                   *
        *               readilbm.c                                      *
        *       AUTHOR:                                                 *
        *               Ross Cunniff                                    *
        *       HISTORY:                                                *
        *               8/2/87 - created by RC                          *
        *       DESCRIPTION:                                            *
        *               This file contains a routine for reading        *
        *               an ILBM file into memory.  If the symbol        *
        *               TESTING is defined, it includes a main program  *
        *               that creates an appropriate screen and displays *
        *               the named file on that screen.  Routines        *
        *               exported are:                                   *
        *                                                               *
        *               ReadILBM( InputName, FileImage, ImageSize,      *
        *                               RGB, CMAP_Size, Modes, DoDith )-*
        *                       Read the ILBM file named InputName,     *
        *                       returning the image in the Image        *
        *                       structure pointed to by FileImage.      *
        *                       The size of the memory allocated for    *
        *                       the bitplanes of FileImage is returned  *
        *                       in the integer pointed to by ImageSize. *
        *                       The character array RGB[][3] will       *
        *                       contain the color map found, if any.    *
        *                       The number of entries in the color      *
        *                       map is returned in the integer pointed  *
        *                       to by CMAP_Size.  A suggested set of    *
        *                       ViewModes for a screen is returned      *
        *                       in the integer pointed to by Modes.     *
        *                       If the file is read successfully,       *
        *                       0 is returned; otherwise, -1 is         *
        *                       returned.                               *
        *                                                               *
        \***************************************************************/

#ifdef ILBM_TO_C
    #define EXEC_TYPES_H 1
    #include <stdint.h>
    struct Image {
        int16_t LeftEdge;
        int16_t TopEdge;
        int16_t Width;
        int16_t Height;
        int16_t Depth;
        uint16_t *ImageData;
        uint8_t PlanePick, PlaneOnOff;
        struct Image *NextImage;
    };
    #define MEMF_CHIP (1<<1)
    #define MEMF_CLEAR (1<<16)
    #define AllocMem(a,b) malloc(a)
    #define FreeMem(a,b) free(a)
    #define HIRES               0x8000
    #define LACE                0x0004
    #define HAM                 0x0800
    #define EXTRA_HALFBRITE     0x0080
#endif

#ifdef STYLUS_LITTLE_ENDIAN
static void swab4(void *val)
{
    uint8_t t, *pVal = (uint8_t *)val;
    t = pVal[0]; pVal[0] = pVal[3]; pVal[3] = t;
    t = pVal[1]; pVal[1] = pVal[2]; pVal[2] = t;
}
static void swab2(void *val)
{
    uint8_t t, *pVal = (uint8_t *)val;
    t = pVal[0]; pVal[0] = pVal[1]; pVal[1] = t;
}

#else
#define swab4(a)
#define swab2(a)
#endif


#include "iff.h"

#ifdef ILBM_TO_C
#       define  nalloc  malloc
#       define  nfree   free
#       define  Error( a, b )   fprintf( stderr, a, b ); fprintf( stderr, "\n" )
//#     include <exec/types.h>
//#     include <exec/memory.h>
//#     include <intuition/intuition.h>
//#     include <clib/exec_protos.h>
#       include <stdio.h>
#       include <stdlib.h>
#       include <string.h>
#else
#       include "globals.h"
#endif

extern void
    IBits0( void *, void *, int ),
    Bits0( void *, void *, int ),
    Bits1( void *, void *, int ),
    Bits2( void *, void *, int ),
    Bits3( void *, void *, int ),
    Bits4( void *, void *, int ),
    Bits5( void *, void *, int ),
    Bits6( void *, void *, int ),
    Bits7( void *, void *, int );

static int
    Dither[16] = {
          0,   8,   2,  10,
         12,   4,  14,   6,
          3,  11,   1,   9,
         15,   7,  13,   5,
    };

int ReadILBM(   char *InputName,        /* Input file name              */
                struct Image *FileImage,/* The actual image read        */
                int *ImageSize,         /* The size of the bitmap       */
                int *Modes,             /* Suggested screen modes       */
                int DoDith )            /* Should we dither?            */
{
    FILE
        *InputFile = 0;                 /* Input file handle            */
    static unsigned char
        RGB[256][3];
    unsigned char
        *BitPlanes[ 24 ],               /* List of bitplanes            */
        *Pixels0 = 0,                   /* Pixels, or red channel       */
        *Pixels1 = 0,                   /* Green channel                */
        *Pixels2 = 0,                   /* Blue channel                 */
        *CurrRow[8],                    /* Current row in bitplanes     */
        *PlanePtr;                      /* Current bitplane             */
    short
        *Errors = 0;                    /* Error terms                  */
    ChunkHdr
        FormHdr,                        /* Header of the FORM           */
        Header;                         /* Generic header               */
    char
        ILBM_Hdr[ 4 ],                  /* The ILBM string              */
        InByte,                         /* The input byte               */
        *READ_ERROR = "Read error #%d.";/* An error message             */
    BMHD_Chunk
        BitmapDesc;                     /* The actual BMHD              */
    CAMG_Chunk
        CAMG_Modes;                     /* The actual CAMG              */
    int
        Width,                          /* Actual width                 */
        First, Last, Inc,               /* Parameters for F-S dither    */
        e0, e1, e2, e3,                 /* Error terms                  */
        i, j, k, l, m,                  /* Loop counters                */
        R, G, B, Grey,                  /* Color values                 */
        CAMG_Read = 0,                  /* Did we read a CAMG?          */
        ByteVal,                        /* Value of current byte        */
        Count,                          /* Count for decompression      */
        ByteWidth;                      /* Width of image, in bytes     */

    /* Initialize some of the parms */
    *Modes = 0;

    /* Open the file */
    InputFile = fopen( InputName, "rb" );
    if( InputFile == (FILE *)0 ) {
        /*Error( "Can't open %s", InputName );*/
        return -1;
    }

    /* Read in the FORM header */
    if( fread( (char *)&FormHdr, sizeof( ChunkHdr ), 1, InputFile ) != 1 ) {
        Error( READ_ERROR, (char *)1 );
        fclose( InputFile );
        return -1;
    }
    swab4(&FormHdr.CH_Size);

    if( strncmp( FormHdr.CH_ID, FORM_ID, 4 ) != 0 ) {
        Error( "Bad FORM header.", (char *)0 );
        fclose( InputFile );
        return -1;
    }


    /* Read in the ILBM ID */
    if( fread( ILBM_Hdr, 4, 1, InputFile ) != 1 ) {
        Error( READ_ERROR, (char *)2 );
        fclose( InputFile );
        return -1;
    }
    if( strncmp( ILBM_Hdr, ILBM_ID, 4 ) != 0 ) {
        Error( "Bad ILBM type", (char *)0 );
        fclose( InputFile );
        return -1;
    }


    /* Read in the rest of the chunks */
    do {
        /* Read in a header */
        if( fread( (char *)&Header, sizeof( ChunkHdr ), 1, InputFile ) != 1 ) {
            Error( READ_ERROR, (char *)5 );
            fclose( InputFile );
            return -1;
        }
        swab4(&Header.CH_Size);

        /* Interpret the header */
        if( strncmp( Header.CH_ID, CAMG_ID, 4 ) == 0 ) {
            CAMG_Read = 1;
            if(fread((char *)&CAMG_Modes,sizeof(CAMG_Chunk),1,InputFile)!= 1) {
                Error( READ_ERROR, (char *)6 );
                fclose( InputFile );
                return -1;
            }
            swab4(&CAMG_Modes.CA_Modes);
            *Modes = CAMG_Modes.CA_Modes & (HIRES | LACE | HAM | EXTRA_HALFBRITE);
        }
        else if( strncmp( Header.CH_ID, CMAP_ID, 4 ) == 0 ) {
            if(fread((char *)RGB,Header.CH_Size,1,InputFile) != 1 ) {
                Error( READ_ERROR, (char *)7 );
                fclose( InputFile );
                return -1;
            }
        }
        else if( strncmp( Header.CH_ID, BMHD_ID, 4 ) == 0 ) {
            if( fread((char *)&BitmapDesc,sizeof(BMHD_Chunk),1,InputFile) != 1 ) {
                Error( READ_ERROR, (char *)4 );
                fclose( InputFile );
                return -1;
            }
            swab2(&BitmapDesc.BM_Width);
            swab2(&BitmapDesc.BM_Height);
            swab2(&BitmapDesc.BM_XPos);
            swab2(&BitmapDesc.BM_YPos);
            swab2(&BitmapDesc.BM_Trans);
            swab2(&BitmapDesc.BM_PageWidth);
            swab2(&BitmapDesc.BM_PageHeight);
        }
        else if( strncmp( Header.CH_ID, BODY_ID, 4 ) != 0 ) {
            /* Read in a random chunk */
            for( i = 0; i < Header.CH_Size; i++ ) {
                if( fread( &InByte, 1, 1, InputFile ) != 1 ) {
                    Error( READ_ERROR, (char *)8 );
                    fclose( InputFile );
                    return -1;
                }
            }
        }
        if( (strncmp( Header.CH_ID, BODY_ID, 4 ) != 0) && (Header.CH_Size & 1) ) {
            /* Read pad byte */
            if( fread( &InByte, 1, 1, InputFile ) != 1 ) {
                Error( READ_ERROR, (char *)8 );
                fclose( InputFile );
                return -1;
            }
        }
    } while( strncmp( Header.CH_ID, BODY_ID, 4 ) != 0 );

    if( !CAMG_Read ) {
        if( (BitmapDesc.BM_Depth > 4) || (BitmapDesc.BM_Width <= 400) ) {
            *Modes = 0;
        }
        else {
            *Modes = HIRES;
        }

        if( BitmapDesc.BM_Height > 300 ) {
            *Modes |= LACE;
        }
    }

    /* Calculate the width of the raster (word aligned!) */
    Width = BitmapDesc.BM_Width;
    ByteWidth = ((BitmapDesc.BM_Width + 15) / 16);
    ByteWidth *= 2;

    /* Copy some data */
    FileImage->LeftEdge = FileImage->TopEdge = 0;
#ifdef ILBM_TO_C
    FileImage->Depth = BitmapDesc.BM_Depth;
#else
    FileImage->Depth = 1;
#endif
    FileImage->Width = BitmapDesc.BM_Width;
    FileImage->Height = BitmapDesc.BM_Height;
    FileImage->PlanePick = 1;
    FileImage->PlaneOnOff = 0;
    FileImage->NextImage = 0;
#ifdef ILBM_TO_C
    *ImageSize = BitmapDesc.BM_Height * BitmapDesc.BM_Depth * ByteWidth;
#else
    *ImageSize = BitmapDesc.BM_Height * ByteWidth;
#endif

    /* Allocate the channels */
    Pixels0 = nalloc( BitmapDesc.BM_Width );
    if( BitmapDesc.BM_Depth > 8 ) {
        /* Do RGB */
        Pixels1 = nalloc( BitmapDesc.BM_Width );
        Pixels2 = nalloc( BitmapDesc.BM_Width );
    }
    else {
        Pixels1 = Pixels2 = 0;
    }
    Errors = nalloc( Width * sizeof(short) );
    for( i = 0; i < Width; i++ ) {
        Errors[i] = 0;
    }

    for( i = 0; i < BitmapDesc.BM_Depth; i++ ) {
        BitPlanes[ i ] = nalloc( ByteWidth );
    }


    /* Allocate the bitplanes */
    PlanePtr = (unsigned char *)AllocMem( *ImageSize, MEMF_CHIP | MEMF_CLEAR );
    if( !PlanePtr ) {
        Error( "Not enough memory", (char *)0 );
        FileImage->ImageData = 0;
        goto Error;
    }

    FileImage->ImageData = (int16_t *)PlanePtr;

    /* For each row, do */
#ifdef ILBM_TO_C
    for( i = 0; i < BitmapDesc.BM_Depth; i++ ) {
        CurrRow[i] = PlanePtr + i * ByteWidth * FileImage->Height;
    }
#else
    CurrRow[0] = PlanePtr;
#endif
    if( *Modes & EXTRA_HALFBRITE ) {
        /* Fill in upper 32 registers */
        for( i = 0; i < 32; i++ ) {
            RGB[i+32][0] = RGB[i][0] / 2;
            RGB[i+32][1] = RGB[i][1] / 2;
            RGB[i+32][2] = RGB[i][2] / 2;
        }
    }

    if( !(*Modes & HAM) && (BitmapDesc.BM_Depth <= 8) ) {
        /* Convert to greyscale */
        for( i = 0; i < (1<<BitmapDesc.BM_Depth); i++ ) {
            R = RGB[i][0]; G = RGB[i][1]; B = RGB[i][2];
            RGB[i][0] = (5*R + 8*G + 2*B) / 15;
        }
    }

    for( i = 0; i < BitmapDesc.BM_Height; i++ ) {

        /* For each plane, do */
        for( j = 0; j < BitmapDesc.BM_Depth; j++ ) {

            /* Read the row */
            PlanePtr = BitPlanes[ j ];

            switch( BitmapDesc.BM_Compression ) {
            /* Decompress the file */

            case BM_RUNLENGTH :
                /* Electronic Arts Run-Length compression */
                Count = 0;
                while( Count < ByteWidth ) {
                    /* Read the control character */
                    if( fread( &InByte, 1, 1, InputFile ) != 1 ) {
                        Error( READ_ERROR, (char *)9 );
                        goto Error;
                    }
                    ByteVal = (int)InByte;

                    /* Examine the control character */
                    if( ByteVal >= 0) {
                        /* A string of non-compressed bytes */
                        ByteVal++;
                        if( fread(      (char *)PlanePtr,
                                                ByteVal, 1, InputFile ) != 1 )
                        {
                            Error( READ_ERROR, (char *)10 );
                            goto Error;
                        }
                    }
                    else if( ByteVal > -128 ) {
                        /* A run-length encoded string */
                        ByteVal = 1 - ByteVal;
                        if( fread( &InByte, 1, 1, InputFile ) != 1) {
                            Error( READ_ERROR, (char *)11 );
                            goto Error;
                        }
                        for( k = 0; k < ByteVal; k++ ) {
                            PlanePtr[ k ] = (unsigned char)InByte;
                        }
                    }
                    else {
                        /* This value should actually never be seen */
                        ByteVal = 0;
                    }
                    Count += ByteVal;
                    PlanePtr += ByteVal;
                }
                break;

            case BM_NONE :
                /* Not compressed */
                if( fread((char *)PlanePtr, ByteWidth, 1, InputFile) != 1 ) {
                    Error( READ_ERROR, (char *)12 );
                    goto Error;
                }

                break;

            default :
                Error( "Bad compression", (char *)0 );
                goto Error;
            } /* End switch */

        } /* End forall planes */

        /* Convert to chunky */
        if( DoDith && (BitmapDesc.BM_Depth > 8) ) {
            switch( BitmapDesc.BM_Depth ) {
            case 24 :
                Bits0( BitPlanes[ 0], Pixels0, Width );
                Bits1( BitPlanes[ 1], Pixels0, Width );
                Bits2( BitPlanes[ 2], Pixels0, Width );
                Bits3( BitPlanes[ 3], Pixels0, Width );
                Bits4( BitPlanes[ 4], Pixels0, Width );
                Bits5( BitPlanes[ 5], Pixels0, Width );
                Bits6( BitPlanes[ 6], Pixels0, Width );
                Bits7( BitPlanes[ 7], Pixels0, Width );

                Bits0( BitPlanes[ 8], Pixels1, Width );
                Bits1( BitPlanes[ 9], Pixels1, Width );
                Bits2( BitPlanes[10], Pixels1, Width );
                Bits3( BitPlanes[11], Pixels1, Width );
                Bits4( BitPlanes[12], Pixels1, Width );
                Bits5( BitPlanes[13], Pixels1, Width );
                Bits6( BitPlanes[14], Pixels1, Width );
                Bits7( BitPlanes[15], Pixels1, Width );

                Bits0( BitPlanes[16], Pixels2, Width );
                Bits1( BitPlanes[17], Pixels2, Width );
                Bits2( BitPlanes[18], Pixels2, Width );
                Bits3( BitPlanes[19], Pixels2, Width );
                Bits4( BitPlanes[20], Pixels2, Width );
                Bits5( BitPlanes[21], Pixels2, Width );
                Bits6( BitPlanes[22], Pixels2, Width );
                Bits7( BitPlanes[23], Pixels2, Width );
                break;
            case 21 :
                Bits0( BitPlanes[ 0], Pixels0, Width );
                Bits1( BitPlanes[ 1], Pixels0, Width );
                Bits2( BitPlanes[ 2], Pixels0, Width );
                Bits3( BitPlanes[ 3], Pixels0, Width );
                Bits4( BitPlanes[ 4], Pixels0, Width );
                Bits5( BitPlanes[ 5], Pixels0, Width );
                Bits6( BitPlanes[ 6], Pixels0, Width );

                Bits0( BitPlanes[ 7], Pixels1, Width );
                Bits1( BitPlanes[ 8], Pixels1, Width );
                Bits2( BitPlanes[ 9], Pixels1, Width );
                Bits3( BitPlanes[10], Pixels1, Width );
                Bits4( BitPlanes[11], Pixels1, Width );
                Bits5( BitPlanes[12], Pixels1, Width );
                Bits6( BitPlanes[13], Pixels1, Width );

                Bits0( BitPlanes[14], Pixels2, Width );
                Bits1( BitPlanes[15], Pixels2, Width );
                Bits2( BitPlanes[16], Pixels2, Width );
                Bits3( BitPlanes[17], Pixels2, Width );
                Bits4( BitPlanes[18], Pixels2, Width );
                Bits5( BitPlanes[19], Pixels2, Width );
                Bits6( BitPlanes[20], Pixels2, Width );
                break;
            case 18 :
                Bits0( BitPlanes[ 0], Pixels0, Width );
                Bits1( BitPlanes[ 1], Pixels0, Width );
                Bits2( BitPlanes[ 2], Pixels0, Width );
                Bits3( BitPlanes[ 3], Pixels0, Width );
                Bits4( BitPlanes[ 4], Pixels0, Width );
                Bits5( BitPlanes[ 5], Pixels0, Width );

                Bits0( BitPlanes[ 6], Pixels1, Width );
                Bits1( BitPlanes[ 7], Pixels1, Width );
                Bits2( BitPlanes[ 8], Pixels1, Width );
                Bits3( BitPlanes[ 9], Pixels1, Width );
                Bits4( BitPlanes[10], Pixels1, Width );
                Bits5( BitPlanes[11], Pixels1, Width );

                Bits0( BitPlanes[12], Pixels2, Width );
                Bits1( BitPlanes[13], Pixels2, Width );
                Bits2( BitPlanes[14], Pixels2, Width );
                Bits3( BitPlanes[15], Pixels2, Width );
                Bits4( BitPlanes[16], Pixels2, Width );
                Bits5( BitPlanes[17], Pixels2, Width );
                break;
            case 15 :
                Bits0( BitPlanes[ 0], Pixels0, Width );
                Bits1( BitPlanes[ 1], Pixels0, Width );
                Bits2( BitPlanes[ 2], Pixels0, Width );
                Bits3( BitPlanes[ 3], Pixels0, Width );
                Bits4( BitPlanes[ 4], Pixels0, Width );

                Bits0( BitPlanes[ 5], Pixels1, Width );
                Bits1( BitPlanes[ 6], Pixels1, Width );
                Bits2( BitPlanes[ 7], Pixels1, Width );
                Bits3( BitPlanes[ 8], Pixels1, Width );
                Bits4( BitPlanes[ 9], Pixels1, Width );

                Bits0( BitPlanes[10], Pixels2, Width );
                Bits1( BitPlanes[11], Pixels2, Width );
                Bits2( BitPlanes[12], Pixels2, Width );
                Bits3( BitPlanes[13], Pixels2, Width );
                Bits4( BitPlanes[14], Pixels2, Width );
                break;
            case 12 :
                Bits0( BitPlanes[ 0], Pixels0, Width );
                Bits1( BitPlanes[ 1], Pixels0, Width );
                Bits2( BitPlanes[ 2], Pixels0, Width );
                Bits3( BitPlanes[ 3], Pixels0, Width );

                Bits0( BitPlanes[ 4], Pixels1, Width );
                Bits1( BitPlanes[ 5], Pixels1, Width );
                Bits2( BitPlanes[ 6], Pixels1, Width );
                Bits3( BitPlanes[ 7], Pixels1, Width );

                Bits0( BitPlanes[ 8], Pixels2, Width );
                Bits1( BitPlanes[ 9], Pixels2, Width );
                Bits2( BitPlanes[10], Pixels2, Width );
                Bits3( BitPlanes[11], Pixels2, Width );
                break;
            }
        }
        else if( DoDith ) {
            Bits0( BitPlanes[0], Pixels0, Width );
            switch( BitmapDesc.BM_Depth ) {
            case 8 :
                Bits7( BitPlanes[7], Pixels0, Width );
                /* FALLTHROUGH */
            case 7 :
                Bits6( BitPlanes[6], Pixels0, Width );
                /* FALLTHROUGH */
            case 6 :
                Bits5( BitPlanes[5], Pixels0, Width );
                /* FALLTHROUGH */
            case 5 :
                Bits4( BitPlanes[4], Pixels0, Width );
                /* FALLTHROUGH */
            case 4 :
                Bits3( BitPlanes[3], Pixels0, Width );
                /* FALLTHROUGH */
            case 3 :
                Bits2( BitPlanes[2], Pixels0, Width );
                /* FALLTHROUGH */
            case 2 :
                Bits1( BitPlanes[1], Pixels0, Width );
                break;
            }
        }

        if( DoDith ) {
            /* Now, dither it into the result */
            if( BitmapDesc.BM_Depth > 8 ) {
                for( j = 0; j < Width; j++ ) {
                    R = Pixels0[j];
                    G = Pixels1[j];
                    B = Pixels2[j];
                    Pixels0[j] = (5*R + 8*G + 2*B) / 15;
                }
            }
            else if( *Modes & HAM ) {
                R = RGB[0][0];  G = RGB[0][1];  B = RGB[0][2];
                if( BitmapDesc.BM_Depth > 6 ) {
                    for( j = 0; j < Width; j++ ) { 
                        m = Pixels0[j]; l = m & 0x3F;
                        switch( m & 0xC0 ) {
                        case 0x00 :
                            R = RGB[l][0]; G = RGB[l][1]; B = RGB[l][2];
                            break;
                        case 0x40 :
                            B = (B & 0x03) | (l << 2);
                            break;
                        case 0x80 :
                            R = (R & 0x03) | (l << 2);
                            break;
                        case 0xC0 :
                            G = (G & 0x03) | (l << 2);
                            break;
                        }
                        Pixels0[j] = (5*R + 8*G + 2*B) / 15;
                    }
                }
                else {
                    for( j = 0; j < Width; j++ ) { 
                        m = Pixels0[j]; l = m & 0x0F;
                        switch( m & 0x30 ) {
                        case 0x00 :
                            R = RGB[l][0]; G = RGB[l][1]; B = RGB[l][2];
                            break;
                        case 0x10 :
                            B = (l << 4) | l;
                            break;
                        case 0x20 :
                            R = (l << 4) | l;
                            break;
                        case 0x30 :
                            G = (l << 4) | l;
                            break;
                        }
                        Pixels0[j] = (5*R + 8*G + 2*B) / 15;
                    }
                }
            }
            else {
                for( j = 0; j < Width; j++ ) {
                    Pixels0[j] = RGB[Pixels0[j]][0];
                }
            }

            if( i & 1 ) {
                /* Odd scanline - right to left */
                First = Width-1; Last = 0; Inc = -1;
            }
            else {
                /* Even scanline - left to right */
                First = 0; Last = Width-1; Inc = 1;
            }

            /* Now, F-S dither it */
            m = Errors[First];  /* From left */
            Errors[First] = 0;

            /* First, the leftmost pixel */
            Grey = ((int)Pixels0[First]) + m;
            if( Grey > 127 ) {
                Grey = Grey - 255;
                Pixels0[First] = 1;
            }
            else {
                Pixels0[First] = 0;
            }

            /* Calculate error terms */
            e0 = (3*Grey) / 16;         /* Down, left */
            e1 = (5*Grey) / 16;         /* Straight down */
            e2 = (1*Grey) / 16;         /* Down, right */
            e3 = Grey - (e0+e1+e2);     /* Right */

            /* Distribute */
            /* Errors[-1] += e0;        Down, left */
            Errors[First] += e1;                /* Straight down */
            m = Errors[First+Inc] + e3;         /* Right */
            Errors[First+Inc] = e2;             /* Down, right */

            for( j = (First+Inc); j != Last; j += Inc ) {
                /* Get pixel plus error from above, left */
                Grey = ((int)Pixels0[j]) + m;
                if( Grey > 127 ) {
                    Grey = Grey - 255;
                    Pixels0[j] = 1;
                }
                else {
                    Pixels0[j] = 0;
                }

                /* Calculate error terms */
                e0 = (3*Grey) / 16;             /* Down, left */
                e1 = (5*Grey) / 16;             /* Straight down */
                e2 = (1*Grey) / 16;             /* Down, right */
                e3 = Grey - (e0+e1+e2);         /* Right */

                /* Distribute */
                Errors[j-Inc] += e0;    /* Down, left */
                Errors[j] += e1;        /* Straight down */
                m = Errors[j+Inc] + e3; /* Right */
                Errors[j+Inc] = e2;     /* Down, right */
            }

            /* Do last pixel */
            Grey = ((int)Pixels0[Last]) + m;
            if( Grey > 127 ) {
                Grey = Grey - 255;
                Pixels0[Last] = 1;
            }
            else {
                Pixels0[Last] = 0;
            }

            /* Calculate error terms */
            e0 = (3*Grey) / 16;         /* Down, left */
            e1 = (5*Grey) / 16;         /* Straight down */
            /*e2 = (1*Grey) / 16;          Down, right */
            /*e3 = Grey - (e0+e1+e2);      Right */

            /* Distribute */
            Errors[Last-Inc] += e0;     /* Down, left */
            Errors[Last] += e1;         /* Straight down */
            /* Errors[Last+Inc] = e2;      Down, right */

            IBits0( Pixels0, CurrRow[0], Width );
        }
        else {
#ifdef ILBM_TO_C
            for( k = 0; k < BitmapDesc.BM_Depth; k++ ) {
                for( j = 0; j < ByteWidth; j++ ) {
                    CurrRow[k][j] = BitPlanes[k][j];
                }
            }
#else
            for( j = 0; j < ByteWidth; j++ ) {
                CurrRow[0][j] = BitPlanes[0][j];
            }
#endif
        }

#ifdef ILBM_TO_C
        for( k = 0; k < BitmapDesc.BM_Depth; k++ ) {
            CurrRow[k] += ByteWidth;
        }
#else
        CurrRow[0] += ByteWidth;
#endif
    } /* End forall rows */


    for( i = 0; i < BitmapDesc.BM_Depth; i++ ) {
        nfree( BitPlanes[i] );
    }
    nfree( Pixels0 );
    if( Pixels1 ) nfree( Pixels1 );
    if( Pixels2 ) nfree( Pixels2 );

    *Modes &= ~(HAM | EXTRA_HALFBRITE);

    fclose( InputFile );
    return 0;

Error :
    for( i = 0; i < BitmapDesc.BM_Depth; i++ ) {
        if( BitPlanes[i] ) nfree( BitPlanes[i] );
    }
    if( InputFile )     fclose( InputFile );
    if( Pixels0 ) nfree( Pixels0 );
    if( Pixels1 ) nfree( Pixels1 );
    if( Pixels2 ) nfree( Pixels2 );
    if( Errors )  nfree( Errors );
    if( FileImage->ImageData ) {
        FreeMem( FileImage->ImageData, *ImageSize );
    }
    return -1;

} /* End ReadILBM */


#ifdef ILBM_TO_C

void usage( void )
{
    fprintf( stderr, "Usage: ILBMtoC infile outfile [-crop w h] [-name name]\n" );
    exit( 1 );
}

int main( int argc, char **argv )
{
    struct Image
        Img;
    int
        i, j, n,
        plane, Modes,
        ImageSize;
    char
        *InName = NULL,
        *OutName = NULL,
        *NameBase = "image";
    int
        CropW = -1, CropH = -1,
        ImageW, ImageH,
        WordW, Stride;
    FILE
        *OutFile;
    uint8_t
        *ImagePtr;

    for( i = 1; i < argc; i++ ) {
        if( *argv[i] == '-' ) {
            if( strcmp( argv[i], "-name" ) == 0 ) {
                if( i >= (argc - 1) ) usage();
                NameBase = argv[++i];
            }
            else if( strcmp( argv[i], "-crop") == 0 ) {
                if( i >= (argc - 2) ) usage();
                CropW = atoi(argv[++i]);
                CropH = atoi(argv[++i]);
            }
            else {
                usage();
            }
        }
        else if( InName ) {
            OutName = argv[i];
        }
        else if( !OutName ) {
            InName = argv[i];
        }
        else {
            usage();
        }
    }

    if( ReadILBM( InName, &Img, &ImageSize, &Modes, 0 ) < 0 ) {
        fprintf( stderr, "Error reading %s\n", InName );
        exit( 1 );
    }

    OutFile = fopen( OutName, "w" );
    if( !OutFile ) {
        fprintf( stderr, "Unable to write %s\n", OutName );
        FreeMem( Img.ImageData, ImageSize );
        exit( 1 );
    }

    ImageW = Img.Width;
    ImageH = Img.Height;

    if( (CropW > 0) && (ImageW >= CropW) ) {
        ImageW = CropW;
    }
    if( (CropH > 0) && (ImageH >= CropH) ) {
        ImageH = CropH;
    }

    Stride = 2*((Img.Width + 15) / 16); // In bytes
    WordW = (ImageW + 15) / 16; // In 16-bit words


    fputs( "/*\n", OutFile);
    fputs( " * Copyright (c) 2022 Ross Cunniff\n", OutFile);
    fputs( " *\n", OutFile);
    fputs( " * Permission is hereby granted, free of charge, to any person obtaining a copy\n", OutFile);
    fputs( " * of this software and associated documentation files (the \"Software\"), to deal\n", OutFile);
    fputs( " * in the Software without restriction, including without limitation the rights\n", OutFile);
    fputs( " * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell\n", OutFile);
    fputs( " * copies of the Software, and to permit persons to whom the Software is\n", OutFile);
    fputs( " * furnished to do so, subject to the following conditions:\n", OutFile);
    fputs( " *\n", OutFile);
    fputs( " * The above copyright notice and this permission notice shall be included in\n", OutFile);
    fputs( " * all copies or substantial portions of the Software.\n", OutFile);
    fputs( " *\n", OutFile);
    fputs( " * THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR\n", OutFile);
    fputs( " * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,\n", OutFile);
    fputs( " * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE\n", OutFile);
    fputs( " * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER\n", OutFile);
    fputs( " * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,\n", OutFile);
    fputs( " * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN\n", OutFile);
    fputs( " * THE SOFTWARE.\n", OutFile);
    fputs( " */\n", OutFile);

    fprintf( OutFile, "#define %s_W %d\n", NameBase, ImageW );
    fprintf( OutFile, "#define %s_H %d\n", NameBase, ImageH );
    fprintf( OutFile, "#define %s_D %d\n", NameBase, Img.Depth );
    fprintf( OutFile, "unsigned short __attribute__((chip)) %s_bits[] = {\n\t", NameBase );

    ImagePtr = (uint8_t *) Img.ImageData;
    for( i = n = 0; i < ImageH; i++ ) {
        for( plane = 0; plane < Img.Depth; plane++ ) {
            for( j = 0; j < WordW; j++, n++ ) {
                fprintf( OutFile, "0x%02x%02x,", ImagePtr[2*j], ImagePtr[2*j+1] );
                if( (n % 8) == 7 ) {
                    fprintf( OutFile, "\n\t" );
                }
                else {
                    fprintf( OutFile, " " );
                }
            }
            ImagePtr += Stride;
        }
    }

    fprintf( OutFile, "\n};\n" );
    fclose( OutFile );
    FreeMem( Img.ImageData, ImageSize );
    exit( 0 );
}


#endif


/*** EOF readilbm.c ***/
