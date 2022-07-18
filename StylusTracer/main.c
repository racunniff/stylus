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

int main( int ac, char **av )
{
    extern int
        ServerMode;
    int
        i;

    ac = AmigaMain( ac, &av );

    argc = ac;
    argv = av;

    if( !InitRequest() ) {
        nexit( 1 );
    }

    InitRexx();

    for( i = 1; i < ac; i++ ) {
        if( stricmp( argv[i], "nogui" ) == 0 ) {
            ServerMode = 1;
        }
    }

    if( !ServerMode ) {
        if( !InitInterface() ) {
            (void)TermInterface();
            TermRexx();
            TermRequest();
            nexit( 1 );
        }
    }

    StartRexx();

Back:
    if( ServerMode ) {
        RexxLoop();
    }
    else {
        EventLoop();
    }

    if( !ServerMode ) {
        if( !TermInterface() ) {
            goto Back;
        }
    }

    TermRexx(); 
    TermRequest();

    nexit( 0 );

    /* NOTREACHED */
    return 0;
}


void CloseUndo( void )
{
    if( !UndoEnabled )  return;

    if( UndoImage.Data0 )       DestroyChannel( UndoImage.Data0 );
    if( IS_TRUE(UndoImage.ImageType) ) {
        if( UndoImage.Data1 )   DestroyChannel( UndoImage.Data1 );
        if( UndoImage.Data2 )   DestroyChannel( UndoImage.Data2 );
    }
    else if( (UndoImage.ImageType != IMG_MONO) && UndoImage.ColorMap ) {
        nfree( UndoImage.ColorMap );
    }
    UndoImage.CmapSize = 0;
    UndoImage.ColorMap = 0;
    UndoImage.Data0 = UndoImage.Data1 = UndoImage.Data2 = 0;
    UndoImage.ImageType = IMG_UNDEF;
}


int CopyUndo( void )
{
    int
        i, w, h;

    if( !UndoEnabled )  return 0;

    CloseUndo();

    if( !Img || (Img->ImageType == IMG_UNDEF) ) return 1;

    UndoImage = *Img;
    if( (Img->ImageType == IMG_CMAP) || (Img->ImageType == IMG_BILEVEL) ) {
        UndoImage.ColorMap = nalloc( 3*Img->CmapSize );
        if( !UndoImage.ColorMap ) {
            UndoImage.ImageType = IMG_UNDEF;
            DestroyChannel( UndoImage.Data0 );
            return 0;
        }
        memcpy( UndoImage.ColorMap, Img->ColorMap, 3*Img->CmapSize );
    }
    UndoLeft = UndoTop = 0;
    UndoWidth = Img->Width;
    UndoHeight = Img->Height;
    return 1;
}


int OpenUndo( void )
{
    int
        i, w, h;

    if( (Img->ImageType == UndoImage.ImageType) &&
        (Img->Width == UndoImage.Width) &&
        (Img->Height == UndoImage.Height) &&
        (Img->CmapSize == UndoImage.CmapSize) )
    {
        /* Already conformal... */
        return 1;
    }

    CloseUndo();

    if( !Img || (Img->ImageType == IMG_UNDEF) ) return 1;
    if( !UndoEnabled )                          return 0;

    UndoImage = *Img;
    w = UndoImage.Width;
    if( Img->ImageType == IMG_BILEVEL ) {
        w = (w + 7) / 8;
    }

    h = UndoImage.Height;
    UndoImage.Data0 = CreateChannel( w, h );
    if( !UndoImage.Data0 ) {
        UndoImage.ImageType = IMG_UNDEF;
        return 0;
    }

    if( IS_TRUE(Img->ImageType) ) {
        UndoImage.Data1 = CreateChannel( w, h );
        if( !UndoImage.Data1 ) {
            UndoImage.ImageType = IMG_UNDEF;
            DestroyChannel( UndoImage.Data0 );
            return 0;
        }
        UndoImage.Data2 = CreateChannel( w, h );
        if( !UndoImage.Data2 ) {
            UndoImage.ImageType = IMG_UNDEF;
            DestroyChannel( UndoImage.Data0 );
            DestroyChannel( UndoImage.Data1 );
            return 0;
        }
    }
    else if( Img->ImageType != IMG_MONO ) {
        UndoImage.ColorMap = nalloc( 3*Img->CmapSize );
        if( !UndoImage.ColorMap ) {
            UndoImage.ImageType = IMG_UNDEF;
            DestroyChannel( UndoImage.Data0 );
            return 0;
        }
        memcpy( UndoImage.ColorMap, Img->ColorMap, 3*Img->CmapSize );
    }

    /* Say that width/height is invalid */
    UndoWidth = UndoHeight = -1;
    return 1;
}


void SaveUndo( int Left, int Top, int Width, int Height )
{
    int
        i, r;
    unsigned char
        *Src, *Dst;

    if( !UndoEnabled )                          return;
    if( !Img || Img->ImageType == IMG_UNDEF )   return;
    if( UndoImage.ImageType == IMG_UNDEF )      return;
    if( (Width <= 0) || (Height <= 0) )         return;

    if( !IS_TRUE(Img->ImageType) ) {
        Img->Enable1 = Img->Enable2 = 0;
    }

    if( Left < 0 )      Left = 0;
    if( Top < 0 )       Top = 0;
    if( (Left+Width) > Img->Width )     Width = Img->Width - Left;
    if( (Top+Height) > Img->Height )    Height = Img->Height - Top;

    UndoLeft = Left;
    UndoTop = Top;
    UndoWidth = Width;
    UndoHeight = Height;

    if( Img->ImageType == IMG_BILEVEL ) {
        r = (Left + Width - 1) / 8;     /* Rightmost byte */
        Left /= 8;
        Width = (r - Left) + 1;
    }

    if( Img->Enable0 ) {
        for( i = 0; i < Height; i++ ) {
            Src = GetRow( Img->Data0, Top + i );
            Dst = GetRow( UndoImage.Data0, Top + i );
            if( !Src || !Dst )  return;
            memcpy( Dst + Left, Src + Left, Width );
        }
    }
    if( Img->Enable1 ) {
        for( i = 0; i < Height; i++ ) {
            Src = GetRow( Img->Data1, Top + i );
            Dst = GetRow( UndoImage.Data1, Top + i );
            if( !Src || !Dst )  return;
            memcpy( Dst + Left, Src + Left, Width );
        }
    }
    if( Img->Enable2 ) {
        for( i = 0; i < Height; i++ ) {
            Src = GetRow( Img->Data2, Top + i );
            Dst = GetRow( UndoImage.Data2, Top + i );
            if( !Src || !Dst )  return;
            memcpy( Dst + Left, Src + Left, Width );
        }
    }
}

void DoUndo( void )
{
    int
        left, top, width, height,
        i, j, t;
    unsigned char
        *Src, *Dst;
    Image
        Tmp;
    void
        *Chan;

    if( !UndoEnabled )  return;

    /* Check for type mismatch... */
    if( (Img->ImageType != UndoImage.ImageType) ||
        (Img->Width != UndoImage.Width) ||
        (Img->Height != UndoImage.Height) ||
        (Img->CmapSize != UndoImage.CmapSize) )
    {
        /* Swap the two images */
        Tmp = UndoImage; UndoImage = *Img; *Img = Tmp;
        UpdateImage( Img );
        return;
    }

    if( (UndoWidth <= 0) || (UndoHeight <= 0) ) return;

    if( (UndoLeft == 0) && (UndoTop == 0) &&
        (UndoWidth == Img->Width) && (UndoHeight == Img->Height) )
    {
        /* Swap the channel pointers */
        Chan=UndoImage.Data0; UndoImage.Data0=Img->Data0; Img->Data0=Chan;
        Chan=UndoImage.Data1; UndoImage.Data1=Img->Data1; Img->Data1=Chan;
        Chan=UndoImage.Data2; UndoImage.Data2=Img->Data2; Img->Data2=Chan;
        return;
    }

    left = UndoLeft; top = UndoTop; width = UndoWidth; height = UndoHeight;

    if( Img->ImageType == IMG_BILEVEL ) {
        t = (left + width - 1) / 8;     /* Rightmost byte */
        left = left / 8;
        width = (t - left) + 1;
    }

    for( i = 0; i < height; i++ ) {
        if( Img->Enable0 ) {
            Src = GetRow( Img->Data0, top + i ) + left;
            Dst = GetRow( UndoImage.Data0, top + i ) + left;
            for( j = 0; j < width; j++ ) {
                t = Src[j]; Src[j] = Dst[j]; Dst[j] = t;
            }
            PutRow( Img->Data0, top + i );
            PutRow( UndoImage.Data0, top + i );
        }

        if( Img->Enable1 ) {
            Src = GetRow( Img->Data1, top + i ) + left;
            Dst = GetRow( UndoImage.Data1, top + i ) + left;
            for( j = 0; j < width; j++ ) {
                t = Src[j]; Src[j] = Dst[j]; Dst[j] = t;
            }
            PutRow( Img->Data1, UndoTop + i );
            PutRow( UndoImage.Data1, UndoTop + i );
        }

        if( Img->Enable2 ) {
            Src = GetRow( Img->Data2, top + i ) + left;
            Dst = GetRow( UndoImage.Data2, top + i ) + left;
            for( j = 0; j < width; j++ ) {
                t = Src[j]; Src[j] = Dst[j]; Dst[j] = t;
            }
            PutRow( Img->Data2, top + i );
            PutRow( UndoImage.Data2, top + i );
        }
    }
}


int CalcBackground( void )
{
    static long
        Hist[256];
    int
        i, j, n, r, g, b;
    unsigned char
        *Data0;

    switch( Img->BGType ) {
    case BG_BRIGHTEST :
        if( IS_TRUE(Img->ImageType) ) {
            Img->Background = Img->Background1 = Img->Background2 = 255;
        }
        else if( Img->ImageType == IMG_MONO ) {
            NumToDo( "Find brightest", Img->ImageType, Img, Img->Height );
            n = 0;
            for( i = 0; i < Img->Height; i++ ) {
                if( !RowDone() )        return -1;
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    if( Data0[j] > n )  n = Data0[j];
                }
            }
            Img->Background = n;
        }
        else if( Img->ImageType == IMG_BILEVEL ) {
            Img->Background = 1;
        }
        else {
            NumToDo( "Find brightest", Img->ImageType, Img, Img->Height );
            for( i = 0; i < 256; i++ ) {
                Hist[i] = 0;
            }
            for( i = 0; i < Img->Height; i++ ) {
                if( !RowDone() )        return -1;
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Hist[Data0[j]] = 1;
                }
            }
            n = 0; j = 0;
            for( i = 0; i < Img->CmapSize; i++ ) {
                if( !Hist[i] )  continue;
                r = Img->ColorMap[3*i];
                g = Img->ColorMap[3*i+1];
                b = Img->ColorMap[3*i+2];
                g = RGB_TO_I(r,g,b);
                if( g > j )     { j = g; n = i; }
            }
            Img->Background = n;
        }
        break;
    case BG_DARKEST :
        if( IS_TRUE(Img->ImageType) ) {
            Img->Background = Img->Background1 = Img->Background2 = 0;
        }
        else if( Img->ImageType == IMG_MONO ) {
            NumToDo( "Find darkest", Img->ImageType, Img, Img->Height );
            n = 256;
            for( i = 0; i < Img->Height; i++ ) {
                if( !RowDone() )        return -1;
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    if( Data0[j] < n )  n = Data0[j];
                }
            }
            Img->Background = n;
        }
        else if( Img->ImageType == IMG_BILEVEL ) {
            Img->Background = 0;
        }
        else {
            NumToDo( "Find darkest", Img->ImageType, Img, Img->Height );
            for( i = 0; i < 256; i++ ) {
                Hist[i] = 0;
            }
            for( i = 0; i < Img->Height; i++ ) {
                if( !RowDone() )        return -1;
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Hist[Data0[j]] = 1;
                }
            }
            n = 0; j = 256;
            for( i = 0; i < Img->CmapSize; i++ ) {
                if( !Hist[i] )  continue;
                r = Img->ColorMap[3*i];
                g = Img->ColorMap[3*i+1];
                b = Img->ColorMap[3*i+2];
                g = RGB_TO_I(r,g,b);
                if( g < j )     { j = g; n = i; }
            }
            Img->Background = n;
        }

    case BG_MOST :
        if( IS_TRUE(Img->ImageType) ) {
            Error( "Can't count true color image", "OK" );
            Img->BGType = BG_CUSTOM;
            Img->Background = Img->Background1 = Img->Background2 = 0;
        }
        else if( Img->ImageType == IMG_BILEVEL ) {
            Error( "Can't count bilevel image", "OK" );
            Img->BGType = BG_CUSTOM;
            Img->Background = 0;
        }
        else {
            NumToDo( "Find most", Img->ImageType, Img, Img->Height );
            for( i = 0; i < 256; i++ ) {
                Hist[i] = 0;
            }
            for( i = 0; i < Img->Height; i++ ) {
                if( !RowDone() )        return -1;
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Hist[Data0[j]]++;
                }
            }
            n = 0;
            for( i = 0; i < 256; i++ ) {
                if( Hist[i] > Hist[n] ) n = i;
            }
            Img->Background = n;
        }
        break;
    case BG_NONE :
        Img->Background = Img->Background1 = Img->Background2 = 255;
        break;
    }
    return 0;
}



int Expand(     void *Source, int SW, int SH,
                void *Dest, int DW, int DH,
                int ExpW, int ExpH )
{
    unsigned char
        *Src, **Dst;
    int
        i, j, k, l;

    Dst = 0;

    if( !RequestRows( Source, 1 ) )     goto Error;
    if( !RequestRows( Dest, ExpH ) )    goto Error;

    /* Get our working buffer */
    Dst = nalloc( ExpH * sizeof(unsigned char *) );
    if( !Dst )  goto Error;

    for( i = 0; i < SH; i++ ) {
        if( !RowDone() )        goto Error;
        /* Get the source row */
        Src = GetRow( Source, i );
        if( !Src )      goto Error;

        /* Get the destination rows */
        for( j = 0; j < ExpH; j++ ) {
            Dst[j] = GetRow( Dest, ExpH*i + j );
            if( !Dst[j] )       goto Error;
        }

        /* Expand this source row */
        for( j = 0; j < SW; j++ ) {
            for( k = 0; k < ExpH; k++ ) {
                for( l = 0; l < ExpW; l++ ) {
                    Dst[k][ExpW*j+l] = Src[j];
                }
            }
        }

        /* Put the destination rows */
        for( j = 0; j < ExpH; j++ ) {
            PutRow( Dest, ExpH*i + j );
        }

    }

    ReleaseRows( Source );
    ReleaseRows( Dest );
    nfree( Dst );
    return 1;
Error :
    ReleaseRows( Source );
    ReleaseRows( Dest );
    if( Dst )   nfree( Dst );
    return 0;
}


int Shrink(     void *Source, int SW, int SH,
                void *Dest, int DW, int DH,
                int ShrinkW, int ShrinkH )
{
    unsigned char
        **Src, *Dst;
    int
        i, j, k, l,
        x;

    Src = 0;
    if( !RequestRows( Source, ShrinkH ) )       goto Error;
    if( !RequestRows( Dest, 1 ) )               goto Error;

    /* Get our working buffer */
    Src = nalloc( ShrinkH * sizeof(unsigned char *) );
    if( !Src )  goto Error;

    for( i = 0; i < DH; i++ ) {
        if( !RowDone() )        goto Error;
        /* Get the source rows */
        for( j = 0; j < ShrinkH; j++ ) {
            Src[j] = GetRow( Source, ShrinkH * i + j );
            if( !Src[j] )       goto Error;
        }

        /* Get the dest row */
        Dst = GetRow( Dest, i );
        if( !Dst )      goto Error;

        for( j = 0; j < DW; j++ ) {
            x = 0;
            for( k = 0; k < ShrinkH; k++ ) {
                for( l = 0; l < ShrinkW; l++ ) {
                    x += Src[k][ShrinkW*j + l];
                }
            }
            Dst[j] = x / (ShrinkW * ShrinkH);
        }
        PutRow( Dest, i );
    }

    ReleaseRows( Source );
    ReleaseRows( Dest );
    nfree( Src );
    return 1;

Error :
    ReleaseRows( Source );
    ReleaseRows( Dest );
    if( Src )   nfree( Src );
    return 0;
}


int Crop(       void *Source, int SW, int SH, int x, int y,
                void *Dest, int DW, int DH )
{
    unsigned char
        *Src, *Dst;
    int
        i, j;

    if( !RequestRows( Source, 1 ) )     goto Error;
    if( !RequestRows( Dest, 1 ) )       goto Error;

    for( i = 0; i < DH; i++ ) {
        if( !RowDone() )        goto Error;
        Src = GetRow( Source, y + i );
        Dst = GetRow( Dest, i );
        if( !Src || !Dst )      goto Error;

        for( j = 0; j < DW; j++ ) {
            Dst[j] = Src[x+j];
        }
        PutRow( Dest, i );
    }

    ReleaseRows( Source );
    ReleaseRows( Dest );
    return 1;

Error :
    ReleaseRows( Source );
    ReleaseRows( Dest );
    return 0;
}


int EdgeDetect( void *Source, void *Dest, int Width, int Height, int Thresh )
{
    unsigned char
        *SrcRows[3],
        *D0, *D1,
        *SrcRow,
        *DstRow;
    int
        i, j,           /* Loop counters */
#if 0
        x1, x2,         /* Gradients in two directions */
#else
        E,
#endif
        A, B, C,        /* Neighbors of the current */
        D,    F,        /*      pixel */
        G, H, I;

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )    goto Error;

    /* See if channel has enough memory to support operation */
    if( !RequestRows( Source, 3 ) )     goto Error;

    /* Initialize working area */
    for( i = 0; i < 3; i++ ) {
        SrcRows[i] = GetRow( Source, i );
        if( !SrcRows[i] )       goto Error;
    }

    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = i ? D1 : D0;

        for( j = 0; j < Width; j++ ) {
            /* Sobel edge-detection operator */
            A = B = C = D = F = G = H = I = 0;
            if( i == 0 ) {
                if( j != 0 )                    D = SrcRows[0][j-1];
#if 1
                                                E = SrcRows[0][j  ];
#endif
                if( j != (Width-1) )            F = SrcRows[0][j+1];
                if( i != (Height-1) ) {
                    if( j != 0 )                G = SrcRows[1][j-1];
                                                H = SrcRows[1][j  ];
                    if( j != (Width-1) )        I = SrcRows[1][j+1];
                }
            }
            else {
                if( j != 0 )                    A = SrcRows[0][j-1];
                                                B = SrcRows[0][j  ];
                if( j != (Width-1) )            C = SrcRows[0][j+1];
                if( j != 0 )                    D = SrcRows[1][j-1];
#if 1
                                                E = SrcRows[1][j  ];
#endif
                if( j != (Width-1) )            F = SrcRows[1][j+1];
                if( i != (Height-1) ) {
                    if( j != 0 )                G = SrcRows[2][j-1];
                                                H = SrcRows[2][j  ];
                    if( j != (Width-1) )        I = SrcRows[2][j+1];
                }
            }
#if 0
            x1 = A + 2*B + C - G - 2*H - I;
            if( x1 < 0 )        x1 = -x1;
            x2 = A + 2*D + G - C - 2*F - I;
            if( x2 < 0 )        x2 = -x2;
            A = (x1 + x2) / 6;
            if( A > 255 )       A = 255;
            DstRow[j] = A;
#else
            if( (E - A) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - B) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - C) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - D) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - F) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - G) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - H) >= Thresh ) {
                DstRow[j] = 255;
            }
            else if( (E - I) >= Thresh ) {
                DstRow[j] = 255;
            }
            else {
                DstRow[j] = 0;
            }
#endif
        }

        if( i ) {
            /* Put the data where it goes */
            if( Dest )  SrcRow = GetRow( Dest, i - 1 );
            else        SrcRow = SrcRows[0];
            DstRow = D0;
            for( j = 0; j < Width; j++ ) {
                SrcRow[j] = DstRow[j];
            }
            PutRow( Dest ? Dest : Source, i - 1 );
            SrcRow = D0; D0 = D1; D1 = SrcRow;

            /* Advance the working area if we're far enough into it */
            SrcRows[0] = SrcRows[1];
            SrcRows[1] = SrcRows[2];
            j = i + 2;
            if( j < Height ) {
                SrcRows[2] = GetRow( Source, j );
                if( !SrcRows[2] )       goto Error;
            }
        }
    }

    /* Put the last row */
    if( Dest )  SrcRow = GetRow( Dest, Height - 1 );
    else        SrcRow = SrcRows[0];
    DstRow = D0;
    for( j = 0; j < Width; j++ ) {
        SrcRow[j] = DstRow[j];
    }
    PutRow( Dest ? Dest : Source, Height - 1 );

    nfree( D0 );
    nfree( D1 );
    ReleaseRows( Source );
    return 1;
Error :
    if( D0 )    nfree( D0 );
    if( D1 )    nfree( D1 );
    ReleaseRows( Source );
    return 0;
}


int RemoveIsolated( void *Source, void *Dest, int Width, int Height )
{
    unsigned char
        *SrcRows[3],
        *D0, *D1,
        *SrcRow,
        *DstRow;
    int
        i, j,           /* Loop counters */
           B,           /* Neighbors of the current */
        D, E, F,        /*      pixel */
           H;

    D0 = nalloc( Width ); D1 = nalloc( Width );
    if( !D0 || !D1 )    goto Error;

    /* See if channel has enough memory to support operation */
    if( !RequestRows( Source, 3 ) )     goto Error;

    /* Initialize working area */
    for( i = 0; i < 3; i++ ) {
        SrcRows[i] = GetRow( Source, i );
        if( !SrcRows[i] )       goto Error;
    }

    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        DstRow = i ? D1 : D0;

        for( j = 0; j < Width; j++ ) {
            B = D = E = F = H = 0;
            if( i == 0 ) {
                if( j != 0 )                    D = SrcRows[0][j-1];
                                                E = SrcRows[0][j  ];
                if( j != (Width-1) )            F = SrcRows[0][j+1];
                if( i != (Height-1) ) {
                                                H = SrcRows[1][j  ];
                }
            }
            else {
                                                B = SrcRows[0][j  ];
                if( j != 0 )                    D = SrcRows[1][j-1];
                                                E = SrcRows[1][j  ];
                if( j != (Width-1) )            F = SrcRows[1][j+1];
                if( i != (Height-1) ) {
                                                H = SrcRows[2][j  ];
                }
            }
            if(             (E != B) &&
                (E != D) &&             (E != F) &&
                            (E != H)                    )
            {
                /* Minmax of B, D */
                if( B > D )     { E = B; B = D; D = E; }
                /* Minmax of F, H */
                if( F > H )     { E = F; F = H; H = E; }

                if( B < F ) {
                    /* Possibilities: */
                    /*  B D F H */
                    /*  B F D H */
                    /*  B F H D */
                    if( D < F ) E = D;
                    else        E = F;
                }
                else {
                    /* Possibilities: */
                    /*  F H B D */
                    /*  F B H D */
                    /*  F B D H */
                    if( H < B ) E = H;
                    else        E = B;
                }
            }
            DstRow[j] = E;
        }

        if( i ) {
            /* Put the data where it goes */
            if( Dest )  SrcRow = GetRow( Dest, i - 1 );
            else        SrcRow = SrcRows[0];
            DstRow = D0;
            for( j = 0; j < Width; j++ ) {
                SrcRow[j] = DstRow[j];
            }
            PutRow( Dest ? Dest : Source, i - 1 );
            SrcRow = D0; D0 = D1; D1 = SrcRow;

            /* Advance the working area if we're far enough into it */
            SrcRows[0] = SrcRows[1];
            SrcRows[1] = SrcRows[2];
            j = i + 2;
            if( j < Height ) {
                SrcRows[2] = GetRow( Source, j );
                if( !SrcRows[2] )       goto Error;
            }
        }
    }

    /* Put the last row */
    if( Dest )  SrcRow = GetRow( Dest, Height - 1 );
    else        SrcRow = SrcRows[0];
    DstRow = D0;
    for( j = 0; j < Width; j++ ) {
        SrcRow[j] = DstRow[j];
    }
    PutRow( Dest ? Dest : Source, Height - 1 );

    nfree( D0 );
    nfree( D1 );
    ReleaseRows( Source );
    return 1;
Error :
    if( D0 )    nfree( D0 );
    if( D1 )    nfree( D1 );
    ReleaseRows( Source );
    return 0;
}


/*** EOF main.c ***/
