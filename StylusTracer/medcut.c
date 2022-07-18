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

struct Color {
    unsigned char
        R, G, B;
    long
        NumColors;
};

struct ColorBox {
    unsigned char
        MinR, MaxR,
        MinG, MaxG,
        MinB, MaxB;
    struct Color
        *Colors;
    long
        NumColors,
        TotPixels;
};


static long
    *Histogram;

#if 0
#define NUMHIST 32768
#define RGB2HIST(R,G,B) ((((R)&0xF8) << 7)|(((G)&0xF8)<<2)|(((B)&0xF8)>>3))
#define HIST2R(H)       (((H) >> 7) & 0xF8)
#define HIST2G(H)       (((H) >> 2) & 0xF8)
#define HIST2B(H)       (((H) << 3) & 0xF8)
#endif

#if 1
#define NUMHIST 4096
#define RGB2HIST(R,G,B) ((((R)&0xF0) << 4)|((G)&0xF0)|(((B)&0xF0)>>4))
#define HIST2R(H)       (((H) >> 4) & 0xF0)
#define HIST2G(H)       ( (H)       & 0xF0)
#define HIST2B(H)       (((H) << 4) & 0xF0)
#endif

#if 0
#define NUMHIST 512
#define RGB2HIST(R,G,B) ((((R)&0xE0) << 1)|(((G)&0xE0)>>2)|(((B)&0xE0)>>5))
#define HIST2R(H)       (((H) >> 1) & 0xE0)
#define HIST2G(H)       (((H) << 2) & 0xE0)
#define HIST2B(H)       (((H) << 5) & 0xE0)
#endif

void *InitCutTrue( void *R, void *G, void *B, int Width, int Height )
{
    unsigned char
        *RP, *GP, *BP;
    struct Color
        *Res;
    int
        i, j,           /* Loop counters */
        Curr;           /* Current color index */
    long
        NumColors;      /* Number of distinct colors */

    Histogram = nalloc( NUMHIST * sizeof(long) );
    if( !Histogram )    return 0;

    for( i = 0; i < NUMHIST; i++ ) {
        Histogram[i] = 0;
    }

    /* Make the histogram and count unique colors */
    NumColors = 0;
    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        return 0;
        RP = GetRow( R, i );
        GP = GetRow( G, i );
        BP = GetRow( B, i );
        if( !RP || !GP || !BP ) return 0;

        for( j = 0; j < Width; j++ ) {
            Curr = RGB2HIST( RP[j], GP[j], BP[j] );
            if( !Histogram[Curr] ) {
                NumColors++;
            }
            Histogram[Curr]++;
        }
    }

    Res = nalloc( (NumColors + 1) * sizeof( struct Color ) );
    if( !Res )  return 0;

    /* Create the color array */
    for( i = Curr = 0; i < NUMHIST; i++ ) {
        if( Histogram[i] ) {
            Res[Curr].R = HIST2R(i);
            Res[Curr].G = HIST2G(i);
            Res[Curr].B = HIST2B(i);
            Res[Curr].NumColors = Histogram[i];
            Curr++;
        }
    }

    Res[Curr].NumColors = -1;

    return (void *)Res;
}


void *InitCutCmap(      void *Chan, int Width, int Height,
                        unsigned char *Colors, int NumColors    )
{
    unsigned char
        *Pixels;
    struct Color
        *Res;
    int
        i, j;

    Res = nalloc( (NumColors + 1) * sizeof( struct Color ) );
    if( !Res )  return 0;

    for( i = 0; i < NumColors; i++ ) {
        Res[i].R = Colors[3*i];
        Res[i].G = Colors[3*i+1];
        Res[i].B = Colors[3*i+2];
        Res[i].NumColors = 0;
    }

    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        return 0;
        Pixels = GetRow( Chan, i );
        if( !Pixels )   return 0;
        for( j = 0; j < Width; j++ ) {
            Res[Pixels[j]].NumColors++;
        }
    }

    Res[NumColors].NumColors = -1;

    return (void *)Res;
}


static void MakeBox( struct ColorBox *C )
{
    long
        i;

    C->MinR = C->MinG = C->MinB = 255;
    C->MaxR = C->MaxG = C->MaxB = 0;
    C->TotPixels = 0;
    for( i = 0; i < C->NumColors; i++ ) {
        if( C->Colors[i].R < C->MinR )  C->MinR = C->Colors[i].R;
        if( C->Colors[i].R > C->MaxR )  C->MaxR = C->Colors[i].R;
        if( C->Colors[i].G < C->MinG )  C->MinG = C->Colors[i].G;
        if( C->Colors[i].G > C->MaxG )  C->MaxG = C->Colors[i].G;
        if( C->Colors[i].B < C->MinB )  C->MinB = C->Colors[i].B;
        if( C->Colors[i].B > C->MaxB )  C->MaxB = C->Colors[i].B;
        C->TotPixels += C->Colors[i].NumColors;
    }
}


static int CmpR( const void *a, const void *b )
{
    return ((int)((const struct Color *)a)->R) - ((int)((const struct Color *)b)->R);
}


static int CmpG( const void *a, const void *b )
{
    return ((int)((const struct Color *)a)->G) - ((int)((const struct Color *)b)->G);
}


static int CmpB( const void *a, const void *b )
{
    return ((int)((const struct Color *)a)->B) - ((int)((const struct Color *)b)->B);
}


static int CmpTot( const void *a, const void *b )
{
    long
        v1, v2,
        dr, dg, db;
    const struct ColorBox
        *c1, *c2;

    c1 = (const struct ColorBox *)a;
    c2 = (const struct ColorBox *)b;

    dr = c1->MaxR - c1->MinR + 1;
    dg = c1->MaxG - c1->MinG + 1;
    db = c1->MaxB - c1->MinB + 1;
    v1 = dr * dg * db;

    dr = c2->MaxR - c2->MinR + 1;
    dg = c2->MaxG - c2->MinG + 1;
    db = c2->MaxB - c2->MinB + 1;
    v2 = dr * dg * db;

    return v2 - v1;
}


int MedianCut( void *Data, unsigned char *Colors, int *NumColors )
{
    struct Color
        *Src;
    struct ColorBox
        *Dst;
    int
        maxa,
        i, j, n,
        First, NumDst;
    long
        dr, dg, db,
        med, tot;

    /* See whether an exact fit can be had... */
    Src = Data;
    n = 0;
    for( i = 0; Src[i].NumColors >= 0; i++ ) {
        if( Src[i].NumColors > 0 ) {
            n++;
        }
    }

    if( n <= *NumColors ) {
        /* Aha!  Just set up the remapping... */
        n = 0;
        for( i = 0; Src[i].NumColors >= 0; i++ ) {
            if( Src[i].NumColors > 0 ) {
                Colors[3*n  ] = Src[i].R;
                Colors[3*n+1] = Src[i].G;
                Colors[3*n+2] = Src[i].B;
                n++;
            }
        }
        *NumColors = n;
        nfree( Src );
        return 1;
    }

    Dst = nalloc( *NumColors * sizeof( struct ColorBox ) );
    if( !Dst )  return 0;

    /* Initiailze the box */
    Dst[0].Colors = Src;
    Dst[0].NumColors = i - 1;
    MakeBox( Dst );
    NumDst = 1;
    First = 0;

    /* Split the boxs */
    while( NumDst < *NumColors ) {
        /* Find the long axis of the largest box */
        dr = Dst[First].MaxR - Dst[First].MinR;
        dg = Dst[First].MaxG - Dst[First].MinG;
        db = Dst[First].MaxB - Dst[First].MinB;

        maxa = (dr > dg) ? ((dr > db) ? dr : db) : ((dg > db) ? dg : db);

        /* Sort by that component */
        if( maxa == dr ) {
            qsort( (void *)Dst[First].Colors, Dst[First].NumColors,
                        sizeof(struct Color), CmpR );
        }
        else if( maxa == dg ) {
            qsort( (void *)Dst[First].Colors, Dst[First].NumColors,
                        sizeof(struct Color), CmpG );
        }
        else {
            qsort( (void *)Dst[First].Colors, Dst[First].NumColors,
                        sizeof(struct Color), CmpB );
        }

        /* Find the median */
        tot = Dst[First].TotPixels / 2;
        for( i = med = 0; med < tot; i++ ) {
            med += Dst[First].Colors[i].NumColors;
        }

        if( i == Dst[First].NumColors ) {
            i--;
        }

        /* Split the box */
        if( i >= 0 ) {
            if( !RowDone() )    return 0;

            /* We have two valid (non-zero) boxs */
            Dst[NumDst].NumColors = n = Dst[First].NumColors - i;
            Dst[NumDst].Colors = Dst[First].Colors + i;
            Dst[First].NumColors -= n;
            MakeBox( Dst + First );
            MakeBox( Dst + NumDst );
            NumDst++;
            qsort( (void *)(Dst + First), NumDst - First,
                        sizeof(struct ColorBox), CmpTot );
        }
        else {
            /* Oops.  Box not splittable.  Consult next-largest box */
            First++;
            if( First >= NumDst ) {
                break;  /* from while */
            }
        }
    }

    *NumColors = NumDst;

    for( i = 0; i < NumDst; i++ ) {
        dr = dg = db = 0;
        for( j = 0; j < Dst[i].NumColors; j++ ) {
            dr += Dst[i].Colors[j].NumColors * Dst[i].Colors[j].R;
            dg += Dst[i].Colors[j].NumColors * Dst[i].Colors[j].G;
            db += Dst[i].Colors[j].NumColors * Dst[i].Colors[j].B;
        }
        if( Dst[i].TotPixels ) {
            dr /= Dst[i].TotPixels;
            dg /= Dst[i].TotPixels;
            db /= Dst[i].TotPixels;
        }
        Colors[3*i  ] = dr;
        Colors[3*i+1] = dg;
        Colors[3*i+2] = db;
    }

    nfree( Dst );
    nfree( Src );

    return 1;
}


int MapCutCmap( void *Src, void *Dst, int Width, int Height,
                unsigned char *SrcCmap, int NumSrc, 
                unsigned char *DstCmap, int NumDst      )
{
    unsigned char
        *SrcP,
        *DstP;
    int
        i, j;
    long
        min, val,
        or, og, ob,
        r, g, b, x;
    static unsigned char
        SrcDstMap[256*3];

    for( i = 0; i < NumSrc; i++ ) {
        min = 2147483647;
        or = SrcCmap[3*i];
        og = SrcCmap[3*i+1];
        ob = SrcCmap[3*i+2];
        for( j = 0; j < NumDst; j++ ) {
            r = DstCmap[3*j  ] - or;
            g = DstCmap[3*j+1] - og;
            b = DstCmap[3*j+2] - ob;
            x = r*r + g*g + b*b;
            if( x < min ) {
                val = j;        min = x;
            }
        }
        SrcDstMap[i] = val;
    }

    if( !Dst )  Dst = Src;

    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        return 0;
        SrcP = GetRow( Src, i );
        DstP = GetRow( Dst, i );
        if( !SrcP || !DstP )    return 0;
        for( j = 0; j < Width; j++ ) {
            DstP[j] = SrcDstMap[SrcP[j]];
        }
        PutRow( Dst, i );
    }

    return 1;
}


int MapCutTrue( void *R, void *G, void *B, void *Dst, int Width, int Height,
                unsigned char *DstCmap, int NumDst      )
{
    unsigned char
        *RP, *GP, *BP, *DP;
    int
        i, j;
    long
        min, val,
        or, og, ob,
        r, g, b, x;

    for( i = 0; i < NUMHIST; i++ ) {
        if( !Histogram[i] )     continue;

        min = 2147483647;
        or = HIST2R(i); og = HIST2G(i); ob = HIST2B(i);
        for( j = 0; j < NumDst; j++ ) {
            r = DstCmap[3*j  ] - or;
            g = DstCmap[3*j+1] - og;
            b = DstCmap[3*j+2] - ob;
            x = r*r + g*g + b*b;
            if( x < min ) {
                val = j;        min = x;
            }
        }
        Histogram[i] = val;
    }

    if( !Dst )  Dst = R;

    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        return 0;
        RP = GetRow( R, i );
        GP = GetRow( G, i );
        BP = GetRow( B, i );
        DP = GetRow( Dst, i );
        if( !RP || !GP || !BP || !DP )          return 0;

        for( j = 0; j < Width; j++ ) {
            x = RGB2HIST( RP[j], GP[j], BP[j] );
            DP[j] = Histogram[x];
        }
        PutRow( Dst, i );
    }

    nfree( Histogram );
    return 1;
}


/*** EOF medcut.c ***/
