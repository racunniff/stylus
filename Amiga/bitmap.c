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
#include "raster.h"

RasterEntry
    *RasterCache;
int
    RasterCacheAlloc,
    RasterCacheSize;

/* TBD: Put this in proto.h... */
extern void AmiBounds( int x1, int y1, int x2, int y2 );

int ReadBitmap( char *FullPath, int Interactive, ObjBitmap **FromFile )
{
    /* This needs mondo fixage. */
    static char
        Path[MAXPATH],
        FileName[FCHARS + 1],
        DirName[MAXPATH];
    static ReqGadget
        GList[] = {
            { 150, 75, 300, 68 },
            {  20, 52,  64, 12, G_BUTTON|M_OK, "OK" },
            { 200, 52,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
            {   4,  4, 290, 12, G_LABEL, "Can't open ILBM" },
            {   4, 20, 290, 12, G_LABEL, },
            {   4, 36, 290, 12, G_LABEL, "rename it?" },
        };
    ObjBitmap
        *OBits;
    ObjectPtr
        Obj;
    int
        i, t;
    int
        Modes;
    struct Image
        BMImage;
    int
        BMSize;

    if( Interactive )   StartSnooze();

    OBits = nalloc( sizeof( ObjBitmap ) );

    OBits->XPos = OBits->YPos = 0.;

    while( 1 ) {
        /* See if this image already exists... */
        t = -1;
        for( i = 0; i < RasterCacheSize; i++ ) {
            if( RasterCache[i].RefCount <= 0 )  continue;
            if( stricmp( RasterCache[i].PathName, FullPath ) == 0 ) {
                t = i;
                break;
            }
        }

        if( t >= 0 ) {
            OBits->ID = t;
            break;      /* from while() */
        }

        if( ReadILBM( FullPath, &BMImage, &BMSize, &Modes, 1 ) >= 0 ) {
            t = -1;
            for( i = 0; i < RasterCacheSize; i++ ) {
                if( RasterCache[i].RefCount <= 0 ) {
                    t = i;
                    break;
                }
            }

            if( (t < 0) && (RasterCacheSize >= RasterCacheAlloc) ) {
                if( !RasterCacheAlloc ) RasterCacheAlloc = 2;
                RasterCacheAlloc *= 2;
                RasterCache = nrealloc( RasterCache,
                                RasterCacheAlloc*sizeof(RasterEntry) );
            }

            if( t < 0 ) {
                t = RasterCacheSize++;
            }

            /* Initialize this raster cache entry */
            RasterCache[t].PathName = nalloc( strlen(FullPath) + 1 );
            (void)strcpy( RasterCache[t].PathName, FullPath );
            RasterCache[t].RefCount = 0;
            RasterCache[t].Width = BMImage.Width;
            RasterCache[t].Height = BMImage.Height;
            RasterCache[t].Bits = (unsigned char *)BMImage.ImageData;

            /* Figure out size - TBD: Use DPI in file... */
            if( Modes & HIRES ) RasterCache[i].XDPI = 131;
            else                RasterCache[i].XDPI = 65;
            if( Modes & LACE )  RasterCache[i].YDPI = 104;
            else                RasterCache[i].YDPI = 57;

            OBits->ID = t;
            break;      /* from while() */
        }

        GList[4].Label = FullPath;
        if( GetRequest( GList, 6 ) > 0 ) {
            if( GetFileName( DirName, FileName, "Rename ILBM:" ) ) {
                strcpy( Path, DirName );
                if( *DirName && (DirName[strlen(DirName)-1] != ':') &&
                                (DirName[strlen(DirName)-1] != '/') )
                {
                    strcat( Path, "/" );
                }
                strcat( Path, FileName );
                FullPath = Path; 
            }
            else {
                EndSnooze();
                return -1;
            }
        }
        else {
            EndSnooze();
            return -1;
        }
    }

    if( Interactive )   EndSnooze();

    t = OBits->ID;
    OBits->XSize = RasterCache[t].Width / (float)RasterCache[t].XDPI;
    OBits->YSize = RasterCache[t].Height / (float)RasterCache[t].YDPI;
    OBits->Rotation = 0.0;

    if( FromFile ) {
        *FromFile = OBits;
        RasterCache[t].RefCount++;
    }
    else {
        Obj.O_Bits = OBits;
        Proj->Saved = 0;
        if( Interactive ) {
            PushUndo();
            UnSelect( 1 );
        }
        t = ObjectModes.OH_Kind;
        ObjectModes.OH_Kind = O_BITMAP;
        AddObject( Obj );
        ObjectModes.OH_Kind = t;

        if( Interactive ) {
            Select( Proj->LastList[Proj->CurrLayer] );
        }
    }

    return 0;
}


static void bmscale(    unsigned short *src,    /* The source bitmap */
                        int srcw, int srch,     /* Size of source bitmap, pixels */
                        int srcx, int srcy,     /* Where to start in source */
                        int numx, int numy,     /* How far to go in source */
                        int dstx, int dsty,     /* Where to go in destination */
                        int dstw, int dsth )    /* How big to make it */
{
    int
        inth,                   /* Intermediate height variable */
        xmax,                   /* Maximum positions in source bitmap */
        avgw, avgh,             /* Average width of magnified pixel */
        extw, exth,             /* Number of left-over pixels */
        limw, limh,             /* Size of individual magnified pixel */
        i, j, di, dj,           /* Various loop counters */
        errw, errh;             /* Error accumulators */
    struct BitMap
        SrcB, DstB;
    static struct Image
        DstI;
    unsigned short
        *TmpData;
    void
        *AllocMem(),
        FreeMem();

    if( numy > dsth )   inth = numy;
    else                inth = dsth;

    /* Initialize src, dst bitmaps and the dst image */
    InitBitMap( &SrcB, 1, srcw, srch );
    SrcB.Planes[0] = (PLANEPTR)src;

    InitBitMap( &DstB, 1, dstw, inth );
    DstB.Planes[0] = AllocMem( RASSIZE(dstw,inth), MEMF_CHIP | MEMF_CLEAR );
    if( !DstB.Planes[0] )       return;

    TmpData = AllocMem( RASSIZE(dstw,1), MEMF_CHIP );
    if( !TmpData ) {
        FreeMem( DstB.Planes[0], RASSIZE(dstw, inth) );
        return;
    }

    DstI.Width = dstw;  DstI.Height = dsth;
    DstI.Depth = 1;     DstI.ImageData = (USHORT *)DstB.Planes[0];
    DstI.PlanePick = BG_COLOR;

    WaitBlit();

    if( numx <= dstw ) {
        xmax = srcx + numx;
        avgw = dstw / numx;
        extw = dstw % numx;
        for( j = srcx, errw = dj = 0; j < xmax; j++ ) {
            limw = avgw;        errw += extw;
            if( errw >= numx ) { errw -= numx; limw++; }
            while( limw-- ) {
                BltBitMap( &SrcB, j, srcy, &DstB, dj++, 0, 1, numy,
                                0xC0, 0xFF, (unsigned char *)TmpData );
                WaitBlit();
            }
        }
    }
    else {
        avgw = numx / dstw;
        extw = numx % dstw;
        for( j = srcx, errw = dj = 0; dj < dstw; j += limw, dj++ ) {
            limw = avgw;        errw += extw;
            if( errw >= dstw )  { errw -= dstw; limw++; }
            BltBitMap( &SrcB, j, srcy, &DstB, dj, 0, 1, numy,
                                0xC0, 0xFF, (unsigned char *)TmpData );
            WaitBlit();
        }
    }

    if( numy <= dsth ) {
        avgh = dsth / numy;
        exth = dsth % numy;
        for( i = numy-1, di = dsth-1, errh = 0; i >= 0; i-- ) {
            limh = avgh;        errh += exth;
            if( errh >= numy ) { errh -= numy; limh++; }
            while( limh-- ) {
                if( i == di ) {
                    di--;
                }
                else {
                    BltBitMap( &DstB, 0, i, &DstB, 0, di--, dstw, 1,
                                0xC0, 0xFF, (unsigned char *)TmpData );
                    WaitBlit();
                }
            }
        }
    }
    else {
        avgh = numy / dsth;
        exth = numy % dsth;
        for( i = di = errh = 0; di < dsth; i += limh, di++ ) {
            limh = avgh;        errh += exth;
            if( errh >= dsth )  { errh -= dsth; limh++; }
            if( i != di ) {
                BltBitMap( &DstB, 0, i, &DstB, 0, di, dstw, 1,
                                0xC0, 0xFF, (unsigned char *)TmpData );
                WaitBlit();
            }
        }
    }

    if( DoingClipPath ) {
        AmiBounds( dstx, dsty, dstx + DstI.Width - 1, dsty + DstI.Height - 1 );
        DrawBitmap( &TempRP, dstx, dsty,
                        DstI.ImageData, DstI.Width, DstI.Height,
                        FG_COLOR, BG_COLOR );
    }
    else {
        DrawBitmap( Proj->MD.MyWindow->RPort, dstx, dsty,
                        DstI.ImageData, DstI.Width, DstI.Height,
                        FG_COLOR, BG_COLOR );
    }
    WaitBlit();

    /* Free the memory */
    FreeMem( TmpData, RASSIZE(dstw, 1) );
    FreeMem( DstB.Planes[0], RASSIZE(dstw, inth) );
}


void AmiBitmap( Driver D, int X, int Y, int W, int H,
                        int CX1, int CY1, int CX2, int CY2,
                        unsigned short *Bits,
                        int BW, int BH, char *BP )
{
    int
        srcx, srcy, numx, numy, dstx, dsty, dstw, dsth, t;

    dstx = X;   dsty = Y;       dstw = X + W - 1;       dsth = Y + H - 1;

    /* Flip things around if they're backwards */
    if( dstx > dstw )   { t = dstx; dstx = dstw; dstw = t; X = dstx; W = -W; }
    if( dsty > dsth )   { t = dsty; dsty = dsth; dsth = t; Y = dsty; H = -H; }
    if( CX1 > CX2 )     { t = CX1; CX1 = CX2; CX2 = t;  }
    if( CY1 > CY2 )     { t = CY1; CY1 = CY2; CY2 = t;  }

    if( dstx < CX1 )    dstx = CX1;
    if( dsty < CY1 )    dsty = CY1;
    if( dstw >= CX2 )   dstw = CX2 - 1;
    if( dsth >= CY2 )   dsth = CY2 - 1;
    srcx = 0.5 + ((dstx - X) / (float)W) * BW;
    srcy = 0.5 + ((dsty - Y) / (float)H) * BH;
    numx = -srcx + (int)(0.5 + ((dstw - X) / (float)W) * BW);
    numy = -srcy + (int)(0.5 + ((dsth - Y) / (float)H) * BH);
    dstw = dstw - dstx + 1;     dsth = dsth - dsty + 1;

    /*StartSnooze();*/
    bmscale(Bits, BW,BH, srcx,srcy, numx,numy, dstx,dsty, dstw,dsth);
    /*EndSnooze();*/
}


void DrawBitmap(        struct RastPort *RP,            /* Where to draw it */
                        int X, int Y,                   /* Position to draw at */
                        unsigned short *BM,             /* Bitmap to draw */
                        int W, int H,                   /* Size of bitmap */
                        int Color0, int Color1 )        /* Black and white pixels */
{
    unsigned char
        Ones,
        Zeros;
    struct RastPort
        OneRast,
        ZeroRast;
    struct BitMap
        OneBits,
        ZeroBits;
    int
        i;


    InitBitMap( &OneBits, Depth, W, H );
    InitBitMap( &ZeroBits, Depth, W, H );
    InitRastPort( &OneRast );
    InitRastPort( &ZeroRast );
    OneRast.BitMap = &OneBits;
    ZeroRast.BitMap = &ZeroBits;

    Ones = Zeros = 0;
    for( i = 0; i < Depth; i++ ) {
        OneBits.Planes[i] = ZeroBits.Planes[i] = (unsigned char *)BM;
        if( Color0 & (1 << i) ) {
            Ones |= 1 << i;
        }
        else {
            Zeros |= 1 << i;
        }
    }

    if( Ones ) {
        RP->Mask = Ones;
        /* 0xB0 = (NOT A) OR B */
        ClipBlit( &OneRast, 0, 0, RP, X, Y, W, H, 0xB0 );
    }
    if( Zeros ) {
        RP->Mask = Zeros;
        /* 0x80 = A AND B */
        ClipBlit( &ZeroRast, 0, 0, RP, X, Y, W, H, 0x80 );
    }

    Ones = Zeros = 0;
    for( i = 0; i < Depth; i++ ) {
        OneBits.Planes[i] = ZeroBits.Planes[i] = (unsigned char *)BM;
        if( Color1 & (1 << i) ) {
            Ones |= 1 << i;
        }
        else {
            Zeros |= 1 << i;
        }
    }

    if( Ones ) {
        RP->Mask = Ones;
        /* 0xE0 = A OR B */
        ClipBlit( &OneRast, 0, 0, RP, X, Y, W, H, 0xE0 );
    }
    if( Zeros ) {
        RP->Mask = Zeros;
        /* 0x20 = (NOT A) AND B */
        ClipBlit( &ZeroRast, 0, 0, RP, X, Y, W, H, 0x20 );
    }
    RP->Mask = 0xFF;
}

/*** EOF bitmap.c ***/
