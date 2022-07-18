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
#define UNISYS_SUCKS

#include <stdlib.h>
#include "globals.h"
#include "tiff.h"

/* LZW stuff */
#define MAX_ENTRY       4096
#define MAX_SIZE        12
#define CODE_DELTA      2
#define CODE_SIZE       9
#define CLEAR_CODE      256
#define END_CODE        257

#define INIT_TABLE { \
        for( i = 0; i < CLEAR_CODE; i++ ) { \
            TablePrefix[i] = 0; \
            TableSuffix[i] = i; \
        } \
        for( i = CLEAR_CODE; i < MAX_ENTRY; i++ ) { \
            TablePrefix[i] = 0; \
            TableSuffix[i] = 0; \
        } \
        MaxCode = CLEAR_CODE + 2; \
        CodeSize = CODE_SIZE; \
        MaxCodeSize = (1 << CODE_SIZE) - CODE_DELTA; \
        Stack = StackBuffer; \
    }

#define GET_CODE(c) { \
        c = 0; \
        for( DstBit = 1<<(CodeSize-1); DstBit; DstBit >>= 1 ) { \
            if( !SrcBit ) { \
                SrcBit = 0x80; \
                if( !GETC(Tiff->File,Byte) )    goto Error; \
            } \
            if( Byte & SrcBit ) c |= DstBit; \
            SrcBit >>= 1; \
        } \
    }


static void PredictLZW( struct TIFFdir *Tiff, void *Chan, int Row )
{
    unsigned char
        *R;
    int
        i, w;

    if( Tiff->Predictor == TIFF_PRED_DIFF ) {
        /* Forward differencing prediction */
        w = Tiff->Width;
        R = GetRow( Chan, Row );
        if( !R )        return;
        for( i = 1; i < w; i++ ) {
            R[i] += R[i-1];
        }
        PutRow( Chan, Row );
    }
}



/* PlanarConfig: Separate; Compression: LZW */
int TIFF_SepLZW( int Samp, struct TIFFdir *Tiff, Image *Img )
{
#ifdef  UNISYS_SUCKS
    short
        *TablePrefix;                   /* String table                 */
    unsigned char
        *Strip,                         /* Current row                  */
        *TableSuffix,                   /* Suffixes                     */
        *StackBuffer,                   /* Stack for output             */
        *Stack;                         /* Current stack pointer        */
    long
        StripsPerChan,
        CurrStrip;
    int
        ByteWidth,
        BitWidth,
        SrcBit, Byte,
        DstBit,
        w, y, i, j, n, row,
        CodeSize,
        MaxCode,
        MaxCodeSize,
        FirstInChar,
        InCode,
        Code,
        OldCode;
    void
        *Chan;

    TableSuffix = 0;
    StackBuffer = 0;
    Strip = 0;

    /* Initialize the table and stack buffers */
    TablePrefix = ALLOC( MAX_ENTRY * sizeof(short) );
    if( !TablePrefix )  goto Error;
    TableSuffix = ALLOC( MAX_ENTRY * sizeof(char) );
    if( !TableSuffix )  goto Error;
    StackBuffer = ALLOC( MAX_ENTRY * sizeof(char) );
    if( !StackBuffer )  goto Error;

    w = Tiff->Width;

    /* Get the current channel we're working on */
    switch( Samp ) {
    case 0 :    Chan = Img->Data0;      break;
    case 1 :    Chan = Img->Data1;      break;
    case 2 :    Chan = Img->Data2;      break;
    default :   Error( "Bad channel", "OK" );   goto Error;
    }

    /* Calculate byte width and allocate a strip */
    BitWidth = Tiff->BitsPerSamp[Samp];
    ByteWidth = (BitWidth * w + 7) / 8;
    Strip = ALLOC(ByteWidth);
    if( !Strip )        goto Error;

    /* Read the planes */
    row = 0;
    StripsPerChan = Tiff->NumStrips;

    for( CurrStrip = 0; CurrStrip < StripsPerChan; CurrStrip++ ) {
        /* Advance to a new strip */
        n = StripsPerChan*Samp + CurrStrip;
        if( !SEEK(Tiff->File,Tiff->StripOffs[n]) )      goto Error;

        /* Initialize the decoder */
        INIT_TABLE;

        if( !GETC(Tiff->File,Byte) )    goto Error;
        SrcBit = 0x80;

        /* Decode some rows */
        y = j = 0;
        GET_CODE(Code); 
        if( Code != CLEAR_CODE ) {
            /* TIFF spec specifies that the first code is a clear code */
            Error( "Corrupt image data", "OK" );
            return 0;
        }

        while( (y < Tiff->RowsPerStrip) && (Code != END_CODE) ) {
            if( Code == CLEAR_CODE ) {
                /* Reset decompression parameters */
                INIT_TABLE;

                /* Re-synch with input */
                GET_CODE(OldCode);
                if( OldCode == END_CODE ) {
                    break;
                }
                FirstInChar = OldCode;
                Strip[j] = OldCode;
                if( ++j >= ByteWidth ) {
                    y++;
                    j = 0;
                    if(!TIFF_UnSep(Tiff,Strip,BitWidth,ByteWidth,Chan,row)) {
                        goto Error;
                    }
                    PredictLZW( Tiff, Chan, row++ );
                }

                GET_CODE(Code);
                continue;
            }

            InCode = Code;
            if( Code >= MaxCode ) {
                *Stack++ = FirstInChar;
                Code = OldCode;
            }

            /* Push string on stack (in reverse order) */
            while( Code >= CLEAR_CODE ) {
                if( (Stack - StackBuffer) > (MAX_ENTRY - 2) ) {
                    Error( "LZW stack overflow", "OK" );
                    goto Error;
                }
                else {
                    *Stack++ = TableSuffix[Code];
                    Code = TablePrefix[Code];
                }
            }
            *Stack++ = FirstInChar = TableSuffix[Code];

            /* Output stack */
            do {
                Strip[j] = *--Stack;
                if( ++j >= ByteWidth ) {
                    y++; j = 0;
                    if(!TIFF_UnSep(Tiff,Strip,BitWidth,ByteWidth,Chan,row)) {
                        goto Error;
                    }
                    PredictLZW( Tiff, Chan, row++ );
                }
            } while( Stack > StackBuffer );

            /* Put new code into string table */
            if( (Code = MaxCode) < MAX_ENTRY ) {
                TablePrefix[Code] = OldCode;
                TableSuffix[Code] = FirstInChar;
                MaxCode++;
                if( MaxCode > MaxCodeSize ) {
                    CodeSize++;
                    if( CodeSize > MAX_SIZE ) {
                        CodeSize = MAX_SIZE;
                    }
                    MaxCodeSize = (1 << CodeSize) - CODE_DELTA;
                }
            }

            OldCode = InCode;
            GET_CODE(Code);
        }
        if( j ) {
            /* Partial row - why? */
            if( !TIFF_UnSep(Tiff,Strip,BitWidth,ByteWidth,Chan,row) ) {
                goto Error;
            }
            PredictLZW( Tiff, Chan, row++ );
        }
    }

    FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    FREE( StackBuffer, MAX_ENTRY * sizeof(char) );
    FREE( Strip, ByteWidth );
    return 1;

Error :
    if( TablePrefix )   FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    if( TableSuffix )   FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    if( StackBuffer )   FREE( StackBuffer, MAX_ENTRY * sizeof(char) );
    if( Strip )         FREE( Strip, ByteWidth );
#endif
    return 0;
}


/* PlanarConfig: Contig; Compression: LZW */
int TIFF_ContLZW( struct TIFFdir *Tiff, Image *Img )
{
#ifdef  UNISYS_SUCKS
    short
        *TablePrefix;                   /* String table                 */
    unsigned char
        *Strip,                         /* Current row                  */
        *TableSuffix,                   /* Suffixes                     */
        *StackBuffer,                   /* Stack for output             */
        *Stack;                         /* Current stack pointer        */
    long
        CurrStrip;
    int
        Samp, All8,
        ByteWidth,
        SrcBit, Byte,
        DstBit,
        w, y, i, j, row,
        CodeSize,
        MaxCode,
        MaxCodeSize,
        FirstInChar,
        InCode,
        Code,
        OldCode;

    TableSuffix = 0;
    StackBuffer = 0;
    Strip = 0;

    /* Initialize the table and stack buffers */
    TablePrefix = ALLOC( MAX_ENTRY * sizeof(short) );
    if( !TablePrefix )  goto Error;
    TableSuffix = ALLOC( MAX_ENTRY * sizeof(char) );
    if( !TableSuffix )  goto Error;
    StackBuffer = ALLOC( MAX_ENTRY * sizeof(char) );
    if( !StackBuffer )  goto Error;

    w = Tiff->Width;

    /* Calculate byte width */
    ByteWidth = 0;
    All8 = 1;
    for( Samp = 0; Samp < Tiff->SampPerPix; Samp++ ) {
        ByteWidth += Tiff->BitsPerSamp[Samp];
        if( Tiff->BitsPerSamp[Samp] != 8 )      All8 = 0;
    }
    ByteWidth = (ByteWidth * w + 7) / 8;

    Strip = ALLOC(ByteWidth);
    if( !Strip )        goto Error;

    /* Read the planes */
    row = 0;
    for( CurrStrip = 0; CurrStrip < Tiff->NumStrips; CurrStrip++ ) {
        /* Advance to a new strip */
        if( !SEEK(Tiff->File,Tiff->StripOffs[CurrStrip]) )      goto Error;

        /* Initialize the decoder */
        INIT_TABLE;

        if( !GETC(Tiff->File,Byte) )    goto Error;
        SrcBit = 0x80;

        /* Decode some rows */
        y = j = 0;
        GET_CODE(Code); 
        if( Code != CLEAR_CODE ) {
            /* TIFF spec specifies that the first code is a clear code */
            Error( "Corrupt image data", "OK" );
            return 0;
        }

        while( (y < Tiff->RowsPerStrip) && (Code != END_CODE) ) {
            if( Code == CLEAR_CODE ) {
                /* Reset decompression parameters */
                INIT_TABLE;

                /* Re-synch with input */
                GET_CODE(OldCode);
                if( OldCode == END_CODE ) {
                    break;
                }
                FirstInChar = OldCode;
                Strip[j] = OldCode;
                if( ++j >= ByteWidth ) {
                    y++;
                    j = 0;
                    if( !TIFF_UnContig(Tiff,Strip,ByteWidth,All8,Img,row) ) {
                        goto Error;
                    }
                    PredictLZW( Tiff, Img->Data0, row );
                    if( Img->ImageType == IMG_RGB ) {
                        PredictLZW( Tiff, Img->Data1, row );
                        PredictLZW( Tiff, Img->Data2, row );
                    }
                    row++;
                }

                GET_CODE(Code);
                continue;
            }

            InCode = Code;
            if( Code >= MaxCode ) {
                *Stack++ = FirstInChar;
                Code = OldCode;
            }

            /* Push string on stack (in reverse order) */
            while( Code >= CLEAR_CODE ) {
                if( (Stack - StackBuffer) > (MAX_ENTRY - 2) ) {
                    Error( "LZW stack overflow", "OK" );
                    goto Error;
                }
                else {
                    *Stack++ = TableSuffix[Code];
                    Code = TablePrefix[Code];
                }
            }
            *Stack++ = FirstInChar = TableSuffix[Code];

            /* Output stack */
            do {
                Strip[j] = *--Stack;
                if( ++j >= ByteWidth ) {
                    y++; j = 0;
                    if( !TIFF_UnContig(Tiff,Strip,ByteWidth,All8,Img,row) ) {
                        goto Error;
                    }
                    PredictLZW( Tiff, Img->Data0, row );
                    if( Img->ImageType == IMG_RGB ) {
                        PredictLZW( Tiff, Img->Data1, row );
                        PredictLZW( Tiff, Img->Data2, row );
                    }
                    row++;
                }
            } while( Stack > StackBuffer );

            /* Put new code into string table */
            if( (Code = MaxCode) < MAX_ENTRY ) {
                TablePrefix[Code] = OldCode;
                TableSuffix[Code] = FirstInChar;
                MaxCode++;
                if( MaxCode > MaxCodeSize ) {
                    CodeSize++;
                    if( CodeSize > MAX_SIZE ) {
                        CodeSize = MAX_SIZE;
                    }
                    MaxCodeSize = (1 << CodeSize) - CODE_DELTA;
                }
            }

            OldCode = InCode;
            GET_CODE(Code);
        }
        if( j ) {
            /* Partial row - why? */
            if( !TIFF_UnContig(Tiff,Strip,ByteWidth,All8,Img,row) ) {
                goto Error;
            }
            PredictLZW( Tiff, Img->Data0, row );
            if( Img->ImageType == IMG_RGB ) {
                PredictLZW( Tiff, Img->Data1, row );
                PredictLZW( Tiff, Img->Data2, row );
            }
            row++;
        }
    }

    FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    FREE( StackBuffer, MAX_ENTRY * sizeof(char) );
    FREE( Strip, ByteWidth );
    return 1;

Error :
    if( TablePrefix )   FREE( TablePrefix, MAX_ENTRY * sizeof(short) );
    if( TableSuffix )   FREE( TableSuffix, MAX_ENTRY * sizeof(char) );
    if( StackBuffer )   FREE( StackBuffer, MAX_ENTRY * sizeof(char) );
    if( Strip )         FREE( Strip, ByteWidth );
#endif
    return 0;
}


/*** EOF tiff_lzw.c ***/
