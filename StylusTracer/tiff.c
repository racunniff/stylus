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

static void *OpenTIFF( char *, Image * );
static long ReadTIFF( void *, Image * );
static void CloseTIFF( void * );

#define DEBUGGING

/* Magic numbers */
#define NATIVE_ORDER    (('M'<<8)|'M')
#define SWAB_ORDER      (('I'<<8)|'I')

InputHandler
    TIFFhandler = {
        OpenTIFF, ReadTIFF, CloseTIFF
    };

#define PRINT(t)        Error(t,"OK")

#ifdef DEBUGGING
void PrintTIFF( struct TIFFdir *Tiff )
{
    char
        t[80], u[80];
    char
        *s;

    sprintf( t, "NeedSwab: %d", Tiff->NeedSwab );
    PRINT(t);

    switch( Tiff->Compression ) {
    case TIFF_COMP_NONE :       s = "NONE";             break;
    case TIFF_COMP_FAX1D :      s = "Fax 1D";           break;
    case TIFF_COMP_FAX3 :       s = "Fax 3 (UNSUP)";    break;
    case TIFF_COMP_FAX4 :       s = "Fax 4 (UNSUP)";    break;
    case TIFF_COMP_LZW :        s = "LZW";              break;
    case TIFF_COMP_NEXT :       s = "NeXT (UNSUP)";     break;
    case TIFF_COMP_FAX1DW :     s = "Fax 1DW (UNSUP)";  break;
    case TIFF_COMP_RLE :        s = "RLE";              break;
    case TIFF_COMP_THUNDER :    s = "Thunder (UNSUP)";  break;
    case TIFF_COMP_PICIO :      s = "PICIO (UNSUP)";    break;
    case TIFF_COMP_SGI :        s = "SGI (UNSUP)";      break;
    default :
        sprintf( u, "Unknown %d", Tiff->Compression );
        s = u;
        break;
    }
    sprintf( t, "Compression: %s", s );
    PRINT(t);

    if( Tiff->Compression == TIFF_COMP_LZW ) {
        sprintf( t, "Predictor: %d", Tiff->Predictor );
        PRINT(t);
    }

    sprintf( t, "BitsPerSamp: %d %d %d %d",
                                Tiff->BitsPerSamp[0],
                                Tiff->BitsPerSamp[1],
                                Tiff->BitsPerSamp[2],
                                Tiff->BitsPerSamp[3] );
    PRINT(t);

    sprintf( t, "SampPerPix: %d", Tiff->SampPerPix );
    PRINT(t);

    switch( Tiff->Photometric ) {
    case TIFF_PHOTO_WB :        s = "White/Black";      break;
    case TIFF_PHOTO_BW :        s = "Black/White";      break;
    case TIFF_PHOTO_RGB :       s = "True color";       break;
    case TIFF_PHOTO_CMAP :      s = "Indexed";          break;
    default :
        sprintf( u, "Unknown %d", Tiff->Photometric );
        s = u;
        break;
    }
    sprintf( t, "Photometric: %s", s );
    PRINT(t);

    switch( Tiff->PlanarConfig ) {
    case TIFF_PLANE_CONTIG :    s = "Contiguous";       break;
    case TIFF_PLANE_SEP :       s = "Separate";         break;
    default :
        sprintf( u, "Unknown %d", Tiff->PlanarConfig );
        s = u;
        break;
    }
    sprintf( t, "PlanarConfig: %s", s );
    PRINT(t);

    sprintf( t, "NumStrips: %d", Tiff->NumStrips );
    PRINT(t);

    switch( Tiff->Units ) {
    case TIFF_UNIT_NONE :       s = "None";             break;
    case TIFF_UNIT_INCH :       s = "Inch";             break;
    case TIFF_UNIT_CM :         s = "CM";               break;
    default :
        sprintf( u, "Unknown %d", Tiff->Units );
        s = u;
        break;
    }
    sprintf( t, "Units: %s", s );
    PRINT(t);

    switch( Tiff->Orientation ) {
    case TIFF_ORIENT_UL :       s = "Upper left";       break;
    case TIFF_ORIENT_UR :       s = "Upper right";      break;
    case TIFF_ORIENT_BL :       s = "Bottom left";      break;
    case TIFF_ORIENT_BR :       s = "Bottom right";     break;
    case TIFF_ORIENT_LU :       s = "Left upper";       break;
    case TIFF_ORIENT_RU :       s = "Right upper";      break;
    case TIFF_ORIENT_LB :       s = "Left bottom";      break;
    case TIFF_ORIENT_RB :       s = "Right bottom";     break;
    default :
        sprintf( u, "Unknown %d", Tiff->Orientation );
        s = u;
        break;
    }
    sprintf( t, "Orientation: %s", s );
    PRINT(t);

    sprintf( t,"Width: %d", Tiff->Width );
    PRINT(t);

    sprintf( t,"Height: %d", Tiff->Height );
    PRINT(t);

    sprintf( t,"RowsPerStrip: %d", Tiff->RowsPerStrip );
    PRINT(t);

    sprintf( t,"X Resolution: %d / %d", Tiff->XRes[0], Tiff->XRes[1] );
    PRINT(t);

    sprintf( t,"Y Resolution: %d / %d", Tiff->YRes[0], Tiff->YRes[1] );
    PRINT(t);
}
#endif


static void SwabShort( unsigned short *Val )
{
    unsigned char
        *p, t;

    p = (unsigned char *)Val;
    t = p[0]; p[0] = p[1]; p[1] = t;
}

static void SwabShortArray( unsigned short *Val, int n )
{
    unsigned char
        *p, t;

    p = (unsigned char *)Val;
    while( n ) {
        t = p[0]; p[0] = p[1]; p[1] = t;
        p += 2;
        n--;
    }
}

static void SwabLong( long *Val )
{
    unsigned char
        *p, t;

    p = (unsigned char *)Val;
    t = p[1]; p[1] = p[2]; p[2] = t;
    t = p[0]; p[0] = p[3]; p[3] = t;
}

static void SwabLongArray( long *Val, int n )
{
    unsigned char
        *p, t;

    p = (unsigned char *)Val;
    while( n ) {
        t = p[1]; p[1] = p[2]; p[2] = t;
        t = p[0]; p[0] = p[3]; p[3] = t;
        p += 4;
        n--;
    }
}

static void Short2Long( long *Val )
{
    *Val = *(unsigned short *)Val;
}

static void Short2LongArray( long *Val, int n )
{
    while( n ) {
        Val[n-1] = ((unsigned short *)Val)[n-1];
    }
}

static int ReadData( FD File, int Swab, void *Data, struct TIFFdirent *Descr )
{
    long
        Length,
        CurrOffset;

    Length = Descr->Count;
    switch( Descr->Type ) {
    case TIFF_BYTE :
    case TIFF_ASCII :
        break;
    case TIFF_SHORT :
        Length *= 2;
        break;
    case TIFF_LONG :
        Length *= 4;
        break;
    case TIFF_RATIONAL :
        Length *= 8;
        break;
    }

    /* Take care of the short cases where the data fits in the Offset field */
    switch( Length ) {
    case 1 :
        if( Swab ) {
            *(char *)Data = (char)(Descr->Offset & 0xFF);
        }
        else {
            *(char *)Data = (char)(Descr->Offset >> 24L);
        }
        return 1;
    case 2 :
        if( Swab ) {
            *(short *)Data = (short)(Descr->Offset & 0xFFFF);
        }
        else {
            *(short *)Data = (short)(Descr->Offset >> 16L);
        }
        return 1;
    case 3 :
        /*  What datatype has a Count of 3 and a Size of 1? */
        /* ASCII? */
        if( Swab ) {
            ((char *)Data)[0] = ((char *)&Descr->Offset)[3];
            ((char *)Data)[1] = ((char *)&Descr->Offset)[2];
            ((char *)Data)[2] = ((char *)&Descr->Offset)[1];
        }
        else {
            ((char *)Data)[0] = ((char *)&Descr->Offset)[0];
            ((char *)Data)[1] = ((char *)&Descr->Offset)[1];
            ((char *)Data)[2] = ((char *)&Descr->Offset)[2];
        }
        return 1;
    case 4 :
        /* One long, two shorts, or four bytes */
        *(long *)Data = Descr->Offset;
        return 1;
    }

    CurrOffset = TELL(File);
    if( !SEEK(File,Descr->Offset) )     return 0;

    if( !READ(File,Data,Length) )       return 0;

    if( Swab ) {
        switch( Descr->Type ) {
        case TIFF_SHORT :
            SwabShortArray( Data, Descr->Count );
            break;
        case TIFF_LONG :
            SwabLongArray( Data, Descr->Count );
            break;
        case TIFF_RATIONAL :
            SwabLongArray( Data, 2*Descr->Count );
            break;
        }
    }

    if( !SEEK(File,CurrOffset) )        return 0;

    return 1;
}

static void *OpenTIFF( char *Name, Image *Img )
{
    struct TIFFdir
        *Res;
    struct TIFFdirent
        Curr;
    unsigned short
        Vers, NumEnt;
    long
        DirOffs;
    int
        n;

    Res = nalloc( sizeof(struct TIFFdir) );
    if( !Res )  return 0;

    /* Set defaults */
    Res->Debugging = 0;
    Res->NeedSwab = 0;
    Res->Compression = TIFF_COMP_NONE;
    Res->BitsPerSamp[0] = 1;
    Res->SampPerPix = 1;
    Res->Photometric = TIFF_PHOTO_BW;
    Res->PlanarConfig = TIFF_PLANE_CONTIG;
    Res->NumStrips = 1;
    Res->Units = TIFF_UNIT_INCH;
    Res->Orientation = TIFF_ORIENT_UL;
    Res->Predictor = TIFF_PRED_NONE;
    Res->Width = Res->Height = -1;
    Res->RowsPerStrip = 2147483647;
    Res->XRes[0] = Res->YRes[0] =72;
    Res->XRes[1] = Res->YRes[1] = 1;
    Res->Red = Res->Green = Res->Blue = 0;
    Res->StripCounts = Res->StripOffs = 0;
    Res->File = BADFILE;

    /* Open the file */
    if( Name[strlen(Name)-1] == '?' ) {
        Res->Debugging = 1;
        Name[strlen(Name)-1] = 0;
    }

    Res->File = OPEN(Name);
    if( ISBAD(Res->File) )      goto Error;

    /* Get the byte order */
    if( !READ(Res->File,&Res->NeedSwab,sizeof(short)) ) goto Error;
    if( Res->NeedSwab == NATIVE_ORDER )         Res->NeedSwab = 0;
    else if( Res->NeedSwab == SWAB_ORDER )      Res->NeedSwab = 1;
    else                                        goto Error;

    /* Get the version number */
    if( !READ(Res->File,&Vers,sizeof(short)) )  goto Error;
    if( Res->NeedSwab )         SwabShort( &Vers );
    if( Vers != TIFF_VERSION )  goto Error;

    /* Get the first directory offset */
    if( !READ(Res->File,&DirOffs,sizeof(long)) )        goto Error;
    if( Res->NeedSwab )         SwabLong( &DirOffs );

    /* Seek to the first directory */
    if( !SEEK(Res->File,DirOffs) )      goto Error;

    /* Get the number of entries in the directory */
    if( !READ(Res->File,&NumEnt,sizeof(short)) )        goto Error;
    if( Res->NeedSwab )         SwabShort( &NumEnt );

    /* Read the directory */
    while( NumEnt ) {
        /* Read the current entry */
        if( !READ(Res->File,&Curr,sizeof(struct TIFFdirent)) )  goto Error;
        if( Res->NeedSwab ) {
            SwabShort( &Curr.Tag );
            SwabShort( &Curr.Type );
            SwabLong( &Curr.Count );
            SwabLong( &Curr.Offset );
        }

        /* Read the interesting directory entries */
        switch( Curr.Tag ) {
        case TIFF_BITSPERSAMPLE :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count > 4 )                goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->BitsPerSamp, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_COLORMAP :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            Curr.Count /= 3;
            Res->Red = ALLOC( Curr.Count * sizeof(short) );
            if( !Res->Red )                     goto Error;
            Res->Green = ALLOC( Curr.Count * sizeof(short) );
            if( !Res->Green )                   goto Error;
            Res->Blue = ALLOC( Curr.Count * sizeof(short) );
            if( !Res->Blue )                    goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->Red, &Curr );
            if( !n )                            goto Error;
            Curr.Offset += Curr.Count * sizeof(short);
            n = ReadData( Res->File, Res->NeedSwab, Res->Green, &Curr );
            if( !n )                            goto Error;
            Curr.Offset += Curr.Count * sizeof(short);
            n = ReadData( Res->File, Res->NeedSwab, Res->Blue, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_COMPRESSION :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Compression, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_PREDICTOR :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Predictor, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_IMAGELENGTH :
            if( (Curr.Type != TIFF_SHORT) && (Curr.Type != TIFF_LONG) ) {
                goto Error;
            }
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Height, &Curr );
            if( !n )                            goto Error;
            if( Curr.Type == TIFF_SHORT )       Short2Long(&Res->Height);
            break;
        case TIFF_IMAGEWIDTH :
            if( (Curr.Type != TIFF_SHORT) && (Curr.Type != TIFF_LONG) ) {
                goto Error;
            }
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Width, &Curr );
            if( !n )                            goto Error;
            if( Curr.Type == TIFF_SHORT )       Short2Long(&Res->Width);
            break;
        case TIFF_PHOTOMETRIC :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Photometric, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_PLANARCONFIG :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->PlanarConfig, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_UNITS :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Units, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_ROWSPERSTRIP :
            if( Curr.Count != 1 )               goto Error;
            if( (Curr.Type != TIFF_SHORT) && (Curr.Type != TIFF_LONG) ) {
                goto Error;
            }
            n = ReadData( Res->File, Res->NeedSwab, &Res->RowsPerStrip, &Curr );
            if( !n )                            goto Error;
            if( Curr.Type == TIFF_SHORT )       Short2Long(&Res->RowsPerStrip);
            break;
        case TIFF_SAMPLESPERPIXEL :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->SampPerPix, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_STRIPBYTECOUNTS :
            if( (Curr.Type != TIFF_SHORT) && (Curr.Type != TIFF_LONG) ) {
                goto Error;
            }
            Res->StripCounts = ALLOC(Curr.Count*sizeof(long));
            if( !Res->StripCounts )             goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->StripCounts, &Curr );
            if( !n )                            goto Error;
            if( Curr.Type == TIFF_SHORT ) {
                /* Convert to long */
                Short2LongArray( Res->StripCounts, Curr.Count );
            }
            break;
        case TIFF_STRIPOFFSETS :
            if( (Curr.Type != TIFF_SHORT) && (Curr.Type != TIFF_LONG) ) {
                goto Error;
            }
            Res->StripOffs = ALLOC(Curr.Count*sizeof(long));
            if( !Res->StripOffs )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->StripOffs, &Curr );
            if( !n )                            goto Error;
            if( Curr.Type == TIFF_SHORT ) {
                /* Convert to long */
                Short2LongArray( Res->StripOffs, Curr.Count );
            }
            break;
        case TIFF_XRESOLUTION :
            if( Curr.Type != TIFF_RATIONAL )    goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->XRes, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_YRESOLUTION :
            if( Curr.Type != TIFF_RATIONAL )    goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, Res->YRes, &Curr );
            if( !n )                            goto Error;
            break;
        case TIFF_ORIENTATION :
            if( Curr.Type != TIFF_SHORT )       goto Error;
            if( Curr.Count != 1 )               goto Error;
            n = ReadData( Res->File, Res->NeedSwab, &Res->Orientation, &Curr );
            if( !n )                            goto Error;
            break;
        }

        NumEnt--;
    }

    /* Initialize the Image structure */
    if( Res->XRes[0] && Res->XRes[1] && Res->YRes[0] && Res->YRes[1] ) {
        if( Res->Units == TIFF_UNIT_CM ) {
            Img->XDPI = (254*Res->XRes[0]) / (100*Res->XRes[1]);
            Img->YDPI = (254*Res->YRes[0]) / (100*Res->YRes[1]);
        }
        else {
            Img->XDPI = Res->XRes[0] / Res->XRes[1];
            Img->YDPI = Res->YRes[0] / Res->YRes[1];
        }
    }
    else {
        /* No DPI information.  Assume 'standard' 72 dpi */
        Img->XDPI = Img->YDPI = 72;
    }

    Img->Width = Res->Width;
    Img->Height = Res->Height;

    switch( Res->Photometric ) {
    case TIFF_PHOTO_RGB :
        Img->ImageType = IMG_RGB;
        break;
    case TIFF_PHOTO_CMAP :
        Img->ImageType = IMG_CMAP;
        break;
    case TIFF_PHOTO_WB :
    case TIFF_PHOTO_BW :
        Img->ImageType = IMG_BILEVEL;
        break;
    default :
        Img->ImageType = IMG_MONO;
        break;
    }
    Img->Enable0 = Img->Enable1 = Img->Enable2 = 1;

    return Res;

Error :
    CloseTIFF( Res );
    return 0;
}


int TIFF_UnSep(         struct TIFFdir *Tiff,
                        unsigned char *Strip,
                        int BitWidth,
                        long ByteWidth,
                        void *Chan,
                        int row )
{
    int
        Bit, Byte,
        j, m, n, w;
    unsigned char
        *R;

    w = Tiff->Width;

    R = GetRow( Chan, row );
    if( !R )            return 0;
    if( !RowDone() )    return 0;

    if( BitWidth == 8 ) {
        for( j = 0; j < w; j++ ) {
            R[j] = Strip[j];
        }
    }
    else if( Tiff->Photometric == TIFF_PHOTO_WB ) {
        memcpy( R, Strip, ByteWidth );
        for( j = 0; j < ByteWidth; j++ ) {
            R[j] = ~R[j];
        }
    }
    else if( Tiff->Photometric == TIFF_PHOTO_BW ) {
        memcpy( R, Strip, ByteWidth );
    }
    else {
        Byte = 0;
        Bit = 0x80;
        for( j = 0; j < w; j++ ) {
            n = 0;
            for( m = 1<<(BitWidth-1); m; m >>= 1 ) {
                if( Strip[Byte] & Bit ) {
                    n |= m;
                }
                Bit >>= 1;
                if( !Bit ) {
                    Byte++;
                    Bit = 0x80;
                }
            }
            /* n is our value!  Transform it to 0-255 */
            m = (1 << BitWidth) - 1;
            /* TBD: use the response curves... */
            if( Tiff->Photometric == TIFF_PHOTO_RGB ) {
                n = (n*255 + m/2) / m;
                /* CMAP not here, since we don't want to remap it... */
            }
            R[j] = n;
        }
    }

    PutRow( Chan, row );
    return 1;
}


/* PlanarConfig: Separate; Compression: None */
static int TIFF_SepNone( int Samp, struct TIFFdir *Tiff, Image *Img )
{
    long
        CurrStrip,
        ByteWidth,
        row,
        i, n, w;
    unsigned char
        *Strip;
    void
        *Chan;
    int
        StripsPerChan,
        BitWidth;


    w = Tiff->Width;

    /* Get the current channel we're working on */
    switch( Samp ) {
    case 0 :    Chan = Img->Data0;      break;
    case 1 :    Chan = Img->Data1;      break;
    case 2 :    Chan = Img->Data2;      break;
    }

    /* Calculate byte width and allocate a strip */
    BitWidth = Tiff->BitsPerSamp[Samp];
    ByteWidth = (BitWidth * w + 7) / 8;
    Strip = ALLOC(ByteWidth);
    if( !Strip ) {
        /* Error */
        return 0;
    }

    /* Read the current plane */
    row = 0;
    StripsPerChan = Tiff->NumStrips;

    for( CurrStrip = 0; CurrStrip < StripsPerChan; CurrStrip++ ) {
        /* Advance to a new strip */
        n = StripsPerChan*Samp + CurrStrip;
        if( !SEEK(Tiff->File,Tiff->StripOffs[n]) ) {
            /* Error */
            FREE(Strip,ByteWidth);
            return 0;
        }
        for( i = 0; i < Tiff->RowsPerStrip; i++ ) {
            if( !READ(Tiff->File,Strip,ByteWidth) ) {
                /* Error */
                FREE(Strip,ByteWidth);
                return 0;
            }

            if( !TIFF_UnSep(Tiff, Strip, BitWidth, ByteWidth, Chan, row++) ) {
                FREE( Strip, ByteWidth );
                return 1;
            }
        }
    }

    FREE( Strip, ByteWidth );
    return 1;
}


/* PlanarConfig: Separate; Compression: RLE */
static int TIFF_SepRLE( int Samp, struct TIFFdir *Tiff, Image *Img )
{
    long
        CurrStrip,
        ByteWidth,
        row,
        i, n, j, w;
    void
        *Chan;
    unsigned char
        *Strip;
    int
        StripsPerChan,
        BitWidth,
        uc, c;

    w = Tiff->Width;

    /* Get the current channel we're working on */
    switch( Samp ) {
    case 0 :    Chan = Img->Data0;      break;
    case 1 :    Chan = Img->Data1;      break;
    case 2 :    Chan = Img->Data2;      break;
    }

    /* Calculate byte width and allocate a strip */
    BitWidth = Tiff->BitsPerSamp[Samp];
    ByteWidth = (BitWidth * w + 7) / 8;
    Strip = ALLOC(ByteWidth);
    if( !Strip ) {
        /* Error */
        return 0;
    }

    /* Read the planes */
    row = 0;
    StripsPerChan = Tiff->NumStrips;

    for( CurrStrip = 0; CurrStrip < StripsPerChan; CurrStrip++ ) {
        /* Advance to a new strip */
        n = StripsPerChan*Samp + CurrStrip;
        if( !SEEK(Tiff->File,Tiff->StripOffs[n]) ) {
            /* Error */
            FREE(Strip,ByteWidth);
            return 0;
        }
        for( i = 0; i < Tiff->RowsPerStrip; i++ ) {
            j = 0;
            while( j < ByteWidth ) {
                if( !GETC(Tiff->File,c) ) {
                    FREE(Strip,ByteWidth);
                    return 0;
                }

                /* Sign extend the character */
                if( c & 0x80 )  c |= 0xFFFFFF80;
                if( c < 0 ) {
                    /* Replicate next byte */
                    c = -c + 1;
                    if( !GETC(Tiff->File,uc) ) {
                        FREE(Strip,ByteWidth);
                        return 0;
                    }
                    while( c-- ) {
                        Strip[j++] = uc;
                    }
                }
                else if( c != 128 ) {
                    /* Copy next set of bytes directly */
                    if( !READ(Tiff->File,Strip+j,c+1) ) {
                        FREE(Strip,ByteWidth);
                        return 0;
                    }
                    j += c + 1;
                }
            }

            if(!TIFF_UnSep( Tiff, Strip, BitWidth, ByteWidth, Chan, row++ )) {
                FREE( Strip, ByteWidth );
                return 0;
            }
        }
    }

    FREE( Strip, ByteWidth );
    return 1;
}


/* Unpack a row of contiguous data into a row of the image */
int TIFF_UnContig(      struct TIFFdir *Tiff,
                        unsigned char *Strip,
                        long ByteWidth,
                        int All8,
                        Image *Img,
                        int row )
{
    long
        j, w;
    unsigned char
        *R, *G, *B;
    int
        m, n,
        Samp,
        Bit, Byte,
        BitWidth;

    w = Tiff->Width;

    R = GetRow( Img->Data0, row );
    if( !R )            return 0;
    if( !RowDone() )    return 0;
    if( Tiff->Photometric == TIFF_PHOTO_RGB ) {
        G = GetRow( Img->Data1, row );
        if( !G )                return 0;
        if( !RowDone() )        return 0;
        B = GetRow( Img->Data2, row );
        if( !B )                return 0;
        if( !RowDone() )        return 0;
    }
    else if( Tiff->Photometric == TIFF_PHOTO_BW ) {
        memcpy( R, Strip, ByteWidth );
        PutRow( Img->Data0, row );
        return 1;
    }
    else if( Tiff->Photometric == TIFF_PHOTO_WB ) {
        memcpy( R, Strip, ByteWidth );
        for( j = 0; j < ByteWidth; j++ ) {
            R[j] = ~R[j];
        }
        PutRow( Img->Data0, row );
        return 1;
    }

    /* Unpack the data into the rows */
    Byte = 0;
    Bit = 0x80;
    for( j = 0; j < w; j++ ) {
        for( Samp = 0; Samp < Tiff->SampPerPix; Samp++ ) {
            if( All8 ) {
                n = Strip[Byte++];
            }
            else {
                BitWidth = Tiff->BitsPerSamp[Samp];
                n = 0;
                for( m = 1<<(BitWidth-1); m; m >>= 1 ) {
                    if( Strip[Byte] & Bit ) {
                        n |= m;
                    }
                    Bit >>= 1;
                    if( !Bit ) {
                        Byte++;
                        Bit = 0x80;
                    }
                }
                /* n is our value!  Transform it to 0-255 */
                m = (1 << BitWidth) - 1;
                /* TBD: use the response curves... */
                if( Tiff->Photometric == TIFF_PHOTO_RGB ) {
                    n = (n*255 + m/2) / m;
                    /* CMAP not here, since we don't want to remap it... */
                }
            }
            switch( Samp ) {
            case 0 :
                R[j] = n;
                break;
            case 1 :
                if( Tiff->Photometric == TIFF_PHOTO_RGB ) {
                    G[j] = n;
                }
                break;
            case 2 :
                B[j] = n;
                break;
            }
        }
    }

    PutRow( Img->Data0, row );
    if( Tiff->Photometric == TIFF_PHOTO_RGB ) {
        PutRow( Img->Data1, row );
        PutRow( Img->Data2, row );
    }
    return 1;
}


/* PlanarConfig: Contig; Compression: None */
static int TIFF_ContNone( struct TIFFdir *Tiff, Image *Img )
{
    long
        CurrStrip,
        ByteWidth,
        row,
        i, w;
    unsigned char
        *Strip;
    int
        All8,
        Samp;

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
    if( !Strip ) {
        /* Error */
        return 0;
    }

    /* Read the planes */
    row = 0;
    for( CurrStrip = 0; CurrStrip < Tiff->NumStrips; CurrStrip++ ) {
        /* Advance to a new strip */
        if( !SEEK(Tiff->File,Tiff->StripOffs[CurrStrip]) ) {
            /* Error */
            FREE(Strip,ByteWidth);
            return 0;
        }

        for( i = 0; i < Tiff->RowsPerStrip; i++ ) {
            if( !READ(Tiff->File,Strip,ByteWidth) ) {
                /* Error */
                FREE(Strip,ByteWidth);
                return 0;
            }

            if( !TIFF_UnContig( Tiff, Strip, ByteWidth, All8, Img, row++ ) ) {
                FREE( Strip, ByteWidth );
                return 0;
            }
        }
    }

    FREE( Strip, ByteWidth );
    return 1;
}

/* PlanarConfig: Contig; Compression: RLE */
static int TIFF_ContRLE( struct TIFFdir *Tiff, Image *Img )
{
    long
        CurrStrip,
        ByteWidth,
        row,
        i, j, w;
    unsigned char
        *Strip;
    int
        uc, c,
        All8,
        Samp;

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
    if( !Strip ) {
        /* Error */
        return 0;
    }

    /* Read the planes */
    row = 0;
    for( CurrStrip = 0; CurrStrip < Tiff->NumStrips; CurrStrip++ ) {
        /* Advance to a new strip */
        if( !SEEK(Tiff->File,Tiff->StripOffs[CurrStrip]) ) {
            /* Error */
            FREE(Strip,ByteWidth);
            return 0;
        }

        for( i = 0; i < Tiff->RowsPerStrip; i++ ) {
            j = 0;
            while( j < ByteWidth ) {
                if( !GETC(Tiff->File,c) ) {
                    FREE(Strip,ByteWidth);
                    return 0;
                }

                /* Sign extend the character */
                if( c & 0x80 )  c |= 0xFFFFFF80;
                if( c < 0 ) {
                    /* Replicate next byte */
                    c = -c + 1;
                    if( !GETC(Tiff->File,uc) ) {
                        FREE(Strip,ByteWidth);
                        return 0;
                    }
                    while( c-- ) {
                        Strip[j++] = uc;
                    }
                }
                else if( c != 128 ) {
                    /* Copy next set of bytes directly */
                    if( !READ(Tiff->File,Strip+j,c+1) ) {
                        FREE(Strip,ByteWidth);
                        return 0;
                    }
                    j += c + 1;
                }
            }

            if( !TIFF_UnContig( Tiff, Strip, ByteWidth, All8, Img, row++ ) ) {
                FREE( Strip, ByteWidth );
                return 0;
            }
        }
    }

    FREE( Strip, ByteWidth );
    return 1;
}


static long ReadTIFF( void *Handle, Image *Img )
{
    struct TIFFdir
        *Tiff;
    int
        i, Samp, SampPerPix;

    Tiff = Handle;

    /* Clean up and calculate the calculated fields */
    if( Tiff->RowsPerStrip > 0 ) {
        if( Tiff->RowsPerStrip > Tiff->Height ) {
            Tiff->NumStrips = 1;
            Tiff->RowsPerStrip = Tiff->Height;
        }
        else {
            Tiff->NumStrips = (Tiff->Height+Tiff->RowsPerStrip-1)
                                / Tiff->RowsPerStrip;
        }
    }
    else {
        Tiff->RowsPerStrip = Tiff->Height;
        Tiff->NumStrips = 1;
    }

    /* Do some checking */
    if( (Tiff->Width > 32767L) || (Tiff->Height > 32767L) ) {
        goto Error;
    }

#ifdef DEBUGGING
    if( Tiff->Debugging ) {
        PrintTIFF( Tiff );
    }
#endif

    switch( Tiff->Compression ) {
    case TIFF_COMP_FAX1D :
    case TIFF_COMP_NONE :
    case TIFF_COMP_RLE :
        break;

    case TIFF_COMP_LZW :
#ifdef  UNISYS_SUCKS
        break;
#else
        Error( "Unisys prevents free use of LZW", "OK" );
        goto Error;
#endif

    default :
        Error( "Unsupported TIFF compression", "OK" );
        goto Error;
    }

    switch( Tiff->Photometric ) {
    default :
        /* Unknown photometric */
        Tiff->Photometric = TIFF_PHOTO_BW;
        /* FALLTHROUGH */
    case TIFF_PHOTO_WB :
    case TIFF_PHOTO_BW :
        Img->Data0 = CreateChannel( (Img->Width+7)/8, Img->Height );
        if( !Img->Data0 )       goto Error;
        Img->CmapSize = 2;
        Img->ColorMap = nalloc( 6 );
        Img->ColorMap[0] = Img->ColorMap[1] = Img->ColorMap[2] = 0;
        Img->ColorMap[3] = Img->ColorMap[4] = Img->ColorMap[5] = 255;
        break;
    case TIFF_PHOTO_RGB :
        Img->Data0 = CreateChannel( Img->Width, Img->Height );
        if( !Img->Data0 )       goto Error;
        Img->Data1 = CreateChannel( Img->Width, Img->Height );
        if( !Img->Data1 ) {
            DestroyChannel( Img->Data0 );
            goto Error;
        }
        Img->Data2 = CreateChannel( Img->Width, Img->Height );
        if( !Img->Data2 ) {
            DestroyChannel( Img->Data1 );
            DestroyChannel( Img->Data0 );
            goto Error;
        }
        break;
    case TIFF_PHOTO_CMAP :
        Tiff->NumColor = 1 << Tiff->BitsPerSamp[0];
        if( Tiff->NumColor > 256 ) {
            goto Error;
        }
        Img->CmapSize = Tiff->NumColor;
        Img->ColorMap = nalloc( 3*Img->CmapSize );
        if( !Img->ColorMap ) {
            goto Error;
        }
        for( i = 0; i < Img->CmapSize; i++ ) {
            Img->ColorMap[3*i  ] = Tiff->Red[i] >> 8;
            Img->ColorMap[3*i+1] = Tiff->Green[i] >> 8;
            Img->ColorMap[3*i+2] = Tiff->Blue[i] >> 8;
        }
        Img->Data0 = CreateChannel( Img->Width, Img->Height );
        if( !Img->Data0 ) {
            nfree( Img->ColorMap );
            goto Error;
        }
        break;
    }

    switch( Tiff->PlanarConfig ) {
    case TIFF_PLANE_SEP :
        SampPerPix = Tiff->SampPerPix;
        if( !(SampPerPix & 1) ) {
            /* 2 and 4 are not valid values; transform them */
            SampPerPix--;
        }

        for( Samp = 0; Samp < SampPerPix; Samp++ ) {
            switch( Tiff->Compression ) {
            case TIFF_COMP_NONE :
                if( !TIFF_SepNone( Samp, Tiff, Img ) ) {
                    return 0;
                }
                break;
            case TIFF_COMP_FAX1D :
                if( !TIFF_SepFax( Samp, Tiff, Img ) ) {
                    return 0;
                }
                break;
#ifdef UNISYS_SUCKS
            case TIFF_COMP_LZW :
                if( !TIFF_SepLZW( Samp, Tiff, Img ) ) {
                    return 0;
                }
                break;
#endif
            case TIFF_COMP_RLE :
                if( !TIFF_SepRLE( Samp, Tiff, Img ) ) {
                    return 0;
                }
                break;
            }
        }
        break;
    case TIFF_PLANE_CONTIG :
    default :
        /* Read the image */
        switch( Tiff->Compression ) {
        case TIFF_COMP_NONE :
            if( !TIFF_ContNone( Tiff, Img ) ) {
                return 0;
            }
            break;
        case TIFF_COMP_FAX1D :
            if( !TIFF_ContFax( Tiff, Img ) ) {
                return 0;
            }
            break;
#ifdef  UNISYS_SUCKS
        case TIFF_COMP_LZW :
            if( !TIFF_ContLZW( Tiff, Img ) ) {
                return 0;
            }
            break;
#endif
        case TIFF_COMP_RLE :
             if( !TIFF_ContRLE( Tiff, Img ) ) {
                return 0;
             }
            break;
        }
        break;
    }
    return 1;

Error :
    CloseTIFF( Tiff );
    return 0;
}


static void CloseTIFF( void *Handle )
{
    struct TIFFdir
        *Tiff;

    Tiff = Handle;

    if( !ISBAD(Tiff->File) )    FCLOSE(Tiff->File);
    if( Tiff->Red )             FREE(Tiff->Red,Tiff->NumColor*sizeof(short));
    if( Tiff->Green )           FREE(Tiff->Green,Tiff->NumColor*sizeof(short));
    if( Tiff->Blue )            FREE(Tiff->Blue,Tiff->NumColor*sizeof(short));
    if( Tiff->StripCounts )     FREE(Tiff->StripCounts,Tiff->NumStrips*sizeof(short *));
    if( Tiff->StripOffs)        FREE(Tiff->StripOffs,Tiff->NumStrips*sizeof(long*));
    nfree( Tiff );
}

/*** EOF tiff.c ***/
