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

#define UNISYS_SUCKS

#define GIF_ID          "GIF"           /* First 3 bytes of GIF file    */

/* Masks for bit extraction */
#define MAP_MASK        0x80            /* Mask of 'M' bit              */
#define LACE_MASK       0x40            /* Mask of 'I' bit              */
#define RES_SHIFT       4               /* Shift for color resolution   */
#define RES_MASK        0x07            /* Mask for color resolution    */
#define PIX_MASK        0x07            /* Mask for bits per pixel      */

/* Magic characters for file decoding */
#define IMAGE_SEP       ','             /* Image separator introducer   */
#define GIF_EXT         '!'             /* Extension block introducer   */
#define GIF_TERM        ';'             /* Termination character        */

/* Definitions for LZW decompression */
#define MAX_ENTRY       4096            /* Maximum entry                */

/* Structure of the GIF header, as returned by ReadHeader() */
typedef struct {
    char
        Version[4];                     /* Version of GIF file          */
    unsigned int
        Width, Height,                  /* Size of screen               */
        NumColors;                      /* Number of colors on screen   */
    unsigned char
        ColorMapHere,                   /* Is there a global cmap?      */
        ColorRes,                       /* Color resolution (???)       */
        BitsPerPixel,                   /* Bits per pixel. Si?          */
        Background;                     /* Background color index       */
} GifHeader;


/* Structure of an Image Descriptor, as returned by ReadImageDesc() */
typedef struct {
    unsigned int
        Left, Top,                      /* Left edge, top edge,         */
        Width, Height,                  /*      width, height of image  */
        NumColors;                      /* Number of colors in image    */
    unsigned char
        UseGlobal,                      /* Use the global cmap?         */
        IsInterlaced,                   /* Is the data interlaced?      */
        BitsPerPixel;                   /* Bits per pixel in image      */
} ImageDescriptor;


/* Structure of a GIF input file undergoing decompression */
typedef struct {
    FILE
        *Infile;                        /* Input file                   */
    unsigned char
        Data[512];                      /* Data buffer                  */
    int
        Count,                          /* Size of data buffer          */
        CurrCodeSize,                   /* Current code size            */
        MaxCode,                        /* Current top of code table    */
        MaxCodeSize,                    /* Current maximum code size    */
        CurrBit;                        /* Current bit number           */
} GifFile;


static FILE
    *Infile;            /* Current input file                   */
static GifHeader
    Header;             /* GIF header of the file               */
static int
    ReadHeader( FILE *, GifHeader *);
static char
    FileErr[] = "File I/O error",
    FileOK[] = "OK";

#ifdef  UNISYS_SUCKS
static ImageDescriptor
    ImageDesc;          /* Image descriptor of current image    */
static unsigned char
    OneByte,            /* Current GIF separator                */
    *ColorMap,          /* Global color map                     */
    *LocalMap;          /* Local color map                      */
static int
    ProcessByte( int ),
    ReadCMap( FILE *, int, unsigned char ** ),
    ReadImageDesc( FILE *, ImageDescriptor * ),
    ReadGifExtension( FILE * ),
    DisplayImage( FILE *, ImageDescriptor *, Image * ),
    GetGifCode( GifFile * );
#endif

static void *OpenImage( char *, Image *);
static long ReadImage( void *, Image *);
static void CloseFile( void * );

InputHandler
    GIFhandler = {OpenImage, ReadImage, CloseFile};

static void *OpenImage( char *FileName, Image *Img )
{
    /* Open the input file */
    Infile = fopen( FileName, "r" );
    if( !Infile ) {
        return 0;
    }

    /* Read in the header file */
    if( !ReadHeader( Infile, &Header ) ) {
        fclose( Infile );
        Infile = 0;
        return 0;
    }

#ifdef  UNISYS_SUCKS
    /* Read in the color map, if present */
    if(         Header.ColorMapHere &&
                !ReadCMap( Infile, Header.NumColors, &ColorMap ) )
    {
        fclose( Infile );
        Infile = 0;
        return 0;
    }

    do {
        if( fread( &OneByte, 1, 1, Infile ) != 1 ) {
            Error( FileErr, FileOK );
            fclose( Infile );
            Infile = 0;
            return 0;
        }
        if( !ProcessByte( OneByte ) ) {
            Error( FileErr, FileOK );
            fclose( Infile );
            Infile = 0;
            return 0;
        }
    } while( OneByte != IMAGE_SEP );

    /* TBD: GIF has no aspect ratio or resolution information... */
    Img->XDPI = Img->YDPI = 72;

    Img->Width = ImageDesc.Width;
    Img->Height = ImageDesc.Height;
    Img->ImageType = IMG_CMAP;
    Img->CmapSize = ImageDesc.UseGlobal ?       Header.NumColors
                                        :       ImageDesc.NumColors;
    Img->Data0 = CreateChannel( ImageDesc.Width, ImageDesc.Height );
    Img->ColorMap = ImageDesc.UseGlobal ? ColorMap : LocalMap;

    return (void *)1;
#else
    return 0;
#endif
}


static long ReadImage( void *NotUsed, Image *Img )
{
#ifdef  UNISYS_SUCKS
    /* Uncompress the image */
    return DisplayImage( Infile, &ImageDesc, Img );
#else
    return 0;
#endif
}


#ifdef  UNISYS_SUCKS
static int ProcessByte( int OneByte )
{
    switch( OneByte ) {

    case IMAGE_SEP :
        /* Read the image descriptor */
        if( !ReadImageDesc( Infile, &ImageDesc ) ) {
            return 0;
        }

        /* Read the local color map, if present */
        LocalMap = 0;
        if(     !ImageDesc.UseGlobal    &&
                !ReadCMap( Infile, ImageDesc.NumColors, &LocalMap ) )
        {
            return 0;
        }
        return 1;


    case GIF_EXT :
        /* This is a GIF extension block.  Read and ignore it. */
        if( !ReadGifExtension( Infile ) ) {
            return 0;
        }
        return 1;


    case GIF_TERM :
        /* This is the end of the GIF file. */
        return 0;


    default :
        /* GIF says to skip unrecognized bytes */
        return 1;

    } /* end switch */
}
#endif

static void CloseFile( void *NotUsed )
{
#ifdef  UNISYS_SUCKS
    if( Infile )        fclose( Infile );
#endif
}


        /***************************************************************\
        *                                                               *
        *       ReadHeader( Infile, Header ) - Read the GIF header      *
        *       information from Infile and return it in Header.        *
        *                                                               *
        \***************************************************************/

static int ReadHeader( FILE *Infile, GifHeader *Header )
{
    char
        ID[4];          /* String for reading ID and version */
    unsigned char
        LSB,            /* Least significant byte */
        MSB;            /* Most significant byte */

    /* Read and check the GIF ID */
    if( fread( ID, 3, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ID[3] = 0;
    if( strcmp( ID, GIF_ID ) != 0 ) {
        /* Don't report this - it might be an ILBM or something... */
        return 0;
    }

#ifdef  UNISYS_SUCKS
    /* Get the version number */
    if( fread( ID, 3, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ID[3] = 0;
    strcpy( Header->Version, ID );

    /* Get the width of the display */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    Header->Width = (MSB << 8) | (LSB & 0xFF);


    /* Get the height of the display */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    Header->Height = (MSB << 8) | (LSB & 0xFF);


    /* Get the miscellaneous bits */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }

    if( LSB & MAP_MASK ) {
        Header->ColorMapHere = 1;
    }
    else {
        Header->ColorMapHere = 0;
    }

    Header->ColorRes = ((LSB >> RES_SHIFT) & RES_MASK) + 1;
    Header->BitsPerPixel = (LSB & PIX_MASK) + 1;
    Header->NumColors = 1 << Header->BitsPerPixel;


    /* Get the background color */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    Header->Background = LSB;


    /* Last byte in header should be 0 */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( LSB != 0 ) {
        return 0;
    }

    return 1;
#else
    Error( "Unisys prevents free use of GIF", "OK" );
    return 0;
#endif
}


#ifdef  UNISYS_SUCKS
        /***************************************************************\
        *                                                               *
        *       ReadCMap( Infile, NumColors, CMap ) - Read a color      *
        *       map in from Infile.                                     *
        *                                                               *
        \***************************************************************/

static int ReadCMap( FILE *Infile, int NumColors, unsigned char **CMap )
{
    *CMap = (unsigned char *)nalloc( NumColors * 3 );
    if( !*CMap ) {
        Error( "Not enough memory", "OK" );
        return 0;
    }

    if( fread( *CMap, NumColors, 3, Infile ) != 3 ) {
        Error( FileErr, FileOK );
        nfree( *CMap );
        return 0;
    }

    return 1;
}


        /***************************************************************\
        *                                                               *
        *       ReadImageDesc( Infile, Header, ImageDesc ) - Read       *
        *       the image descriptor information from the GIF file      *
        *       and return it in ImageDesc.                             *
        *                                                               *
        \***************************************************************/

static int ReadImageDesc(       FILE *Infile,
                                ImageDescriptor *ImageDesc )
{
    unsigned char
        LSB,            /* Least significant byte */
        MSB;            /* Most significant byte */

    /* Read in the left offset of the image */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ImageDesc->Left = (MSB << 8) | (LSB & 0xFF);


    /* Read in the top offset of the image */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ImageDesc->Top = (MSB << 8) | (LSB & 0xFF);


    /* Read in the width of the image */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ImageDesc->Width = (MSB << 8) | (LSB & 0xFF);


    /* Read in the height of the image */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    if( fread( &MSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }
    ImageDesc->Height = (MSB << 8) | (LSB & 0xFF);


    /* Read in the misc. bits */
    if( fread( &LSB, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }

    if( LSB & MAP_MASK ) {
        ImageDesc->UseGlobal = 0;
    }
    else {
        ImageDesc->UseGlobal = 1;
    }

    if( LSB & LACE_MASK ) {
        ImageDesc->IsInterlaced = 1;
    }
    else {
        ImageDesc->IsInterlaced = 0;
    }

    ImageDesc->BitsPerPixel = (LSB & PIX_MASK) + 1;
    ImageDesc->NumColors = 1 << ImageDesc->BitsPerPixel;
    return 1;
}


        /***************************************************************\
        *                                                               *
        *       ReadGifExtension( Infile ) - Read and ignore a GIF      *
        *       extension block.                                        *
        *                                                               *
        \***************************************************************/

static int ReadGifExtension( FILE *Infile )
{
    unsigned char
        OneByte,
        Count,
        Array[ 256 ];

    if( fread( &OneByte, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        return 0;
    }

    do {
        if( fread( &Count, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
            return 0;
        }
        if( Count && (fread( Array, Count, 1, Infile ) != 1) ) {
            Error( FileErr, FileOK );
            return 0;
        }
    } while( Count );

    return 1;
}


        /***************************************************************\
        *                                                               *
        *       Increment( Header, ImageDesc, CurrX, CurrY ) - go       *
        *       to the next pixel position in the image                 *
        *                                                               *
        \***************************************************************/

#define INCREMENT( W, H, L, CX, CY, CH, ROW )   { \
    if( ++CX >= W ) { \
        CX = 0; \
        PutRow( CH, CY ); \
        if( L ) { \
            if( (CY % 2) == 1 )         { CY += 2; } \
            else if( (CY % 4) == 2 )    { CY += 4; if( CY >= H ) { CY = 1; } } \
            else if( (CY % 8) == 4 )    { CY += 8; if( CY >= H ) { CY = 2; } } \
            else                        { CY += 8; if( CY >= H ) { CY = 4; } } \
        } \
        else { \
            ++CY; \
        } \
        if( CY >= H )   goto Success; \
        if( !RowDone() ) goto Error; \
        ROW = GetRow( CH, CY ); \
        if( !ROW )      goto Error; \
    } \
}

        /***************************************************************\
        *                                                               *
        *       DisplayImage( Infile, Header, ImageDesc ) - Uncompress  *
        *       and display the image in the GIF file.  The compression *
        *       is a modified LZW compression, as described in DOC.GIF  *
        *       and "A Technique for High-Performance Data Compression" *
        *       by Terry A. Welch, published in IEEE Computer magazine, *
        *       Volume 17, Number 6 (June 1984).                        *
        *                                                               *
        \***************************************************************/

static int DisplayImage(        FILE *Infile,
                                ImageDescriptor *ImageDesc,
                                Image *Img )
{
    unsigned char
        CodeSize;                       /* Initial code size            */
    short
        *TablePrefix;                   /* String table                 */
    unsigned char
        *TableSuffix,                   /* Suffixes                     */
        *StackBuffer,                   /* Stack for output             */
        *Stack;                         /* Current stack pointer        */
    int
        i,                              /* Loop counter                 */
        FirstInChar,                    /* First input character        */
        InCode,                         /* Save area for code           */
        Code,                           /* Current input code           */
        OldCode,                        /* Last input code              */
        W, H, L,                        /* Parameters to INCREMENT      */
        CurrX, CurrY,                   /* Current pos. in image        */
        ClearCode,                      /* Special code to clear parms  */
        EndCode;                        /* Special code for end of image*/
    GifFile
        InData;                         /* GIF input data structure     */
    unsigned char
        *CurrRow;                       /* Current Row */

    TableSuffix = 0;
    StackBuffer = 0;

    /* Initialize the table and stack buffers */
    TablePrefix = ALLOC( MAX_ENTRY * sizeof(short) );
    if( !TablePrefix )  goto Error;
    TableSuffix = ALLOC( MAX_ENTRY * sizeof(char) );
    if( !TableSuffix )  goto Error;
    StackBuffer = ALLOC( MAX_ENTRY * 2 * sizeof(char) );
    if( !StackBuffer )  goto Error;

    /* Get the code size */
    if( fread( &CodeSize, 1, 1, Infile ) != 1 ) {
        Error( FileErr, FileOK );
        goto Error;
    }

    /* Initialize some variables */
    CurrX = CurrY = 0;
    ClearCode = 1 << CodeSize;
    EndCode = ClearCode + 1;
    Stack = StackBuffer;


    /* Initialize the table */
    for( i = 0; i < ClearCode; i++ ) {
        TablePrefix[i] = 0;
        TableSuffix[i] = i;
    }
    for( i = ClearCode; i < MAX_ENTRY; i++ ) {
        TablePrefix[i] = 0;
        TableSuffix[i] = 0;
    }


    /* Set up the input data structure */
    InData.Infile = Infile;
    InData.Count = 0;
    InData.CurrCodeSize = CodeSize + 1;
    InData.MaxCode = ClearCode + 2;
    InData.MaxCodeSize = 2 * ClearCode;
    InData.CurrBit = 0;


    /* Get to the first *REAL* byte in the image */
    do {
        FirstInChar = OldCode = GetGifCode( &InData );
        if( OldCode < 0 ) {
            goto Success;
        }
    } while( FirstInChar == ClearCode );


    /* Set it (it *MUST* be a terminal) */
    if( !RowDone() )    goto Error;
    CurrRow = GetRow( Img->Data0, CurrY );
    if( !CurrRow )      goto Error;
    CurrRow[CurrX] = FirstInChar;
    W = ImageDesc->Width;
    H = ImageDesc->Height;
    L = ImageDesc->IsInterlaced;
    INCREMENT( W, H, L, CurrX, CurrY, Img->Data0, CurrRow );

    /* Main loop for decompression */
    while( (Code = GetGifCode( &InData )) >= 0 ) {

        if( Code == ClearCode ) {
            /* Reset decompression parameters */
            for( i = 0; i < ClearCode; i++ ) {
                TablePrefix[i] = 0;
                TableSuffix[i] = i;
            }
            for( i = ClearCode; i < MAX_ENTRY; i++ ) {
                TablePrefix[i] = 0;
                TableSuffix[i] = 0;
            }
            InData.MaxCode = ClearCode + 2;
            InData.CurrCodeSize = CodeSize + 1;
            InData.MaxCodeSize = 2 * ClearCode;

            /* Get back in synch with input stream */
            do {
                FirstInChar = OldCode = GetGifCode( &InData );
                if( OldCode < 0 ) {
                    goto Success;
                }
            } while( FirstInChar == ClearCode );

            CurrRow[CurrX] = FirstInChar;
            INCREMENT( W, H, L, CurrX, CurrY, Img->Data0, CurrRow );

            Stack = StackBuffer;

            /* Go back to top of while loop */
            continue;
        }
        else if( Code == EndCode ) {
            /* The image is complete.  Return. */
            goto Success;
        }

        /* Default case for codes encountered */

        InCode = Code;          /* Save code for later use */

        if( Code >= InData.MaxCode ) {
            /* Special case for KwKwK input */
            *Stack++ = FirstInChar;
            Code = OldCode;
        }

        /* Push string on stack (in reverse order) */
        while( Code >= ClearCode ) {
            *Stack++ = TableSuffix[Code];
            if( Code == TablePrefix[Code] ) {
                /* OOPS!  If we get here, we have a bug. */
                Code = 0;
            }
            Code = TablePrefix[Code];
        }
        *Stack++ = FirstInChar = TableSuffix[Code];


        /* Pop stack onto output */
        do {
            CurrRow[CurrX] = *--Stack;
            INCREMENT( W, H, L, CurrX, CurrY, Img->Data0, CurrRow );
        } while( Stack > StackBuffer );


        /* Put new code into string table */
        if( (Code = InData.MaxCode) < MAX_ENTRY ) {
            TablePrefix[Code] = OldCode;
            TableSuffix[Code] = FirstInChar;
            InData.MaxCode++;
        }


        /* Save old code */
        OldCode = InCode;
    }

    /* All done! */
Success :
    if( TablePrefix )   FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    if( TableSuffix )   FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    if( StackBuffer )   FREE( StackBuffer, MAX_ENTRY * 2 * sizeof(char) );
    return 1;
Error :
    if( TablePrefix )   FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    if( TableSuffix )   FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    if( StackBuffer )   FREE( StackBuffer, MAX_ENTRY * 2 * sizeof(char) );
    return 0;
}



        /***************************************************************\
        *                                                               *
        *       GetGifCode( InData ) - Get the next code from the input *
        *       stream, modifying the number of bits per code if        *
        *       necessary.                                              *
        *                                                               *
        \***************************************************************/

static int GetGifCode( GifFile *InData )
{
    static unsigned char
        NewCount,               /* New count, if buffer empty           */
        NewBuff[ 512 ];         /* New buffer                           */
    int
        i, j, k,                /* Loop counters                        */
        res,                    /* Return value                         */
        BitCount,               /* Number of bits in buffer             */
        NewBuffRead;            /* Have we read a new buffer?           */

    /* See if we should increase # of bits per code */
    if(         (InData->MaxCode >= InData->MaxCodeSize) &&
                (InData->MaxCodeSize < MAX_ENTRY)       )
    {
        /* Next entry would be too big; increase code size */
        InData->MaxCodeSize *= 2;
        InData->CurrCodeSize++;
    }


    /* Read a new buffer if necessary */
    NewBuffRead = 0;
    BitCount = InData->Count * 8;
    if( (InData->CurrBit + InData->CurrCodeSize) >= BitCount ) {
        /* The data would overflow the buffer; read a new one */
        if( fread( &NewCount, 1, 1, InData->Infile ) != 1 ) {
            Error( FileErr, FileOK );
            return -1;
        }
        if( !NewCount ) {
            return -1;
        }
        else if( fread( NewBuff, NewCount, 1, InData->Infile ) != 1 ) {
            Error( FileErr, FileOK );
            return -1;
        }
        NewBuffRead = 1;
    }


    /* Accumulate the result */
    res = 0;
    for( i = InData->CurrBit, j = 0; j < InData->CurrCodeSize; i++, j++ ) {
        if( i < BitCount ) {
            res |= ((InData->Data[ i / 8 ] & (1 << (i % 8))) != 0) << j;
        }
        else {
            k = i - BitCount;
            res |= ((NewBuff[ k / 8 ] & (1 << (k % 8))) != 0) << j;
        }
    }


    /* Update the bit pointer */
    if( NewBuffRead ) {
        InData->Count = NewCount;
        for( i = 0; i < NewCount; i++ ) {
            InData->Data[i] = NewBuff[ i ];
        }
        InData->CurrBit = (InData->CurrBit + InData->CurrCodeSize) - BitCount;
    }
    else {
        InData->CurrBit += InData->CurrCodeSize;
    }

    /* All done! */
    return res;
}
#endif

/*** EOF GIF.c ***/
