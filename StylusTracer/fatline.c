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

static void DrawLine( int x1, int y1, int x2, int y2 );


void FatLine( int x1, int y1, int x2, int y2 )
{
    int
        t, l, r;
    static short
        Poly[12];

    if( PaintSize < 2 ) {
        DrawLine( x1, y1, x2, y2 );
    }

    l = PaintSize / 2;
    r = PaintSize - l - 1;

    if( y1 == y2 ) {
        if( x1 < x2 )   DrawRect( x1 - l, y1 - l, x2 + r, y2 + r );
        else            DrawRect( x2 - l, y2 - l, x1 + r, y1 + r );
    }
    else if( x1 == x2 ) {
        if( y1 < y2 )   DrawRect( x1 - l, y1 - l, x2 + r, y2 + r );
        else            DrawRect( x2 - l, y2 - l, x1 + r, y1 + r );
    }
    else {
        if( y1 > y2 ) {
            t = x1; x1 = x2; x2 = t;
            t = y1; y1 = y2; y2 = t;
        }
        if( x1 < x2 ) {
            Poly[0] = x1 - l;   Poly[1] = y1 + r;
            Poly[2] = x1 - l;   Poly[3] = y1 - l;
            Poly[4] = x1 + r;   Poly[5] = y1 - l;
            Poly[6] = x2 + r;   Poly[7] = y2 - l;
            Poly[8] = x2 + r;   Poly[9] = y2 + r;
            Poly[10] = x2 - l;  Poly[11] = y2 + r;
        }
        else {
            Poly[0] = x1 - l;   Poly[1] = y1 - l;
            Poly[2] = x1 + r;   Poly[3] = y1 - l;
            Poly[4] = x1 + r;   Poly[5] = y1 + r;
            Poly[6] = x2 + r;   Poly[7] = y2 + r;
            Poly[8] = x2 - l;   Poly[9] = y2 + r;
            Poly[10] = x2 - l;  Poly[11] = y2 - l;
        }
        DrawPoly( Poly, 6 );
    }
}

#define MINCOORD        -32768
#define MAXCOORD        32767
#define INDICATOR       -32768

/* Structure of an active polygon edge */
struct Edge {
    short
        y1, y2,                 /* Starting and ending scanline */
        midx,                   /* Midpoint of current seg */
        x,                      /* Current point */
        ax, ay,                 /* Initial error terms */
        d,                      /* Current error term */
        sx;                     /* Sign of edge */
    struct Edge
        *Next;                  /* Next edge in list */
};      /* 20 bytes */


static struct Edge *MakeEdge( short x1, short y1, short x2, short y2 )
{
    struct Edge
        *Res;
    short
        t, dx, dy;

    Res = nalloc( sizeof(struct Edge) );
    if( !Res )  return 0;

    if( y2 < y1 ) {
        /* Swap endpoints so line begins at top */
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    Res->midx = x1;

    Res->x = x1;        Res->y1 = y1;
    Res->y2 = y2;

    dx = x2 - x1;       dy = y2 - y1;
    if( dx < 0 ) {
        Res->ax = -dx * 2;
        Res->sx = -1;
    }
    else {
        Res->ax = dx * 2;
        Res->sx = 1;
    }
    Res->ay = dy * 2;

    if( Res->ax > Res->ay ) {
        Res->d = Res->ay - Res->ax / 2;
    }
    else {
        Res->d = Res->ax - Res->ay / 2;
    }

    return Res;

}


static int EdgeCmp( const void *a, const void *b )
{
    return (*(struct Edge **)a)->x - (*(struct Edge **)b)->x;
}


void DrawPoly( short *Poly, int NumPts )
{
    unsigned char
        *Data;
    struct Edge
        *Prev, *Curr, *Next,    /* Loop counters */
        *Active = 0,            /* List of active edges */
        *Below = 0,             /* List of edges below us */
        **Sorted = 0;           /* Sorted list of edges */
    short
        *CurrPoly,              /* Current subpolygon */
        NumCurr,                /* Size of current subpolygon */
        NumSorted = 0,          /* Size of the sorted list */
        NumActive = 0,          /* Number of active edges */
        MinRow = MAXCOORD,      /* Minimum Y of polygon */
        MaxRow = MINCOORD,      /* Maximum Y of polygon */
        x1, x2,
        i, j,                   /* Loop counters */
        Row,                    /* Current row */
        ax, ay, sx, x, d;       /* Current values for stepping */

    /* Initialize edge list */
    NumPts *= 2;
    for( i = 0; i < NumPts; i += NumCurr + 2 ) {
        /* Get the current subpolygon */
        CurrPoly = Poly + i;
        NumCurr = NumPts - i;
        for( j = 0; (j < NumCurr) && (CurrPoly[j] != INDICATOR); j += 2 ) {
            /* NOTHING */
        }
        if( j < NumCurr )       NumCurr = j;

        /* Add the edges */
        for( j = 0; j < NumCurr; j += 2 ) {
            if( CurrPoly[j+1] < MinRow )        MinRow = CurrPoly[j+1];
            if( CurrPoly[j+1] > MaxRow )        MaxRow = CurrPoly[j+1];
            if( CurrPoly[j+1] != CurrPoly[(j+3)%NumCurr] ) {
                Curr = MakeEdge(        CurrPoly[j], CurrPoly[j+1],
                                        CurrPoly[(j+2)%NumCurr],
                                        CurrPoly[(j+3)%NumCurr] );
                if( !Curr ) {
                    goto Error;
                }

                Curr->Next = Below;
                Below = Curr;
            }
        }
    }

    /* Draw polygon */
    for( Row = MinRow; Row <= MaxRow; Row++ ) {
        /* Find newly activated edges */
        for( Prev = 0, Curr = Below; Curr; Curr = Next ) {
            Next = Curr->Next;
            if( Curr->y1 <= Row ) {
                if( Prev )      Prev->Next = Next;
                else            Below = Next;
                Curr->Next = Active;
                Active = Curr;
                NumActive++;
            }
            else {
                Prev = Curr;
            }
        }

        /* Remove newly inactivated edges */
        for( Prev = 0, Curr = Active; Curr; Curr = Next ) {
            Next = Curr->Next;
            if( Curr->y2 <= Row ) {
                if( Prev )      Prev->Next = Next;
                else            Active = Next;
                nfree( Curr );
                NumActive--;
            }
            else {
                Prev = Curr;
            }
        }

        if( NumActive > NumSorted ) {
            /* Increase the memory for the sorted list */
            if( NumSorted ) {
                NumSorted *= 2;
                Sorted = nrealloc( Sorted, NumSorted * sizeof(struct Edge *) );
            }
            else {
                NumSorted = NumActive;
                Sorted = nalloc( NumSorted * sizeof(struct Edge *) );
            }
            if( !Sorted ) {
                goto Error;
            }
        }

        /* Sort the active list */
        for( i = 0, Curr = Active; Curr; Curr = Curr->Next, i++ ) {
            Sorted[i] = Curr;
        }
        qsort( Sorted, NumActive, sizeof(struct Edge *), EdgeCmp );

        /* Step all of the edges down */
        for( Curr = Active; Curr; Curr = Curr->Next ) {
            ax = Curr->ax;
            ay = Curr->ay;
            sx = Curr->sx;
            x = Curr->x;
            d = Curr->d;

            if( ax > ay ) {
                /* Skip until we increment in y */
                /* TBD: It would be nice to get the midpoint of the run... */
                x1 = x;
                while( d < 0 ) {
                    x += sx; d += ay;
                }
                d -= ax;
        
                /* Skip one more time in x */
                x += sx; d += ay;
                x2 = x;
            }
            else {
                if( d >= 0 ) {
                    x += sx; d -= ay;
                }
                d += ax;
                x1 = x2 = x;
            }
            Curr->x = x; Curr->d = d;
            Curr->midx = (x1 + x2) / 2;
        }

        /* Render the scanlines */
        for( i = 0; i < NumActive; i += 2 ) {
            x1 = Sorted[i]->midx;
            x2 = Sorted[i+1]->midx;
            ScreenScanline( Row, x1, x2 );

            Data = GetRow( Img->Data0, Row );
            if( Img->ImageType == IMG_BILEVEL ) {
                /* TBD: Speed this up... */
                if( PaintColor0 ) {
                    for( j = x1; j <= x2; j++ ) {
                        SETBIT(Data,j);
                    }
                }
                else {
                    for( j = x1; j <= x2; j++ ) {
                        CLRBIT(Data,j);
                    }
                }
            }
            else {
                for( j = x1; j <= x2; j++ ) {
                    Data[j] = PaintColor0;
                }
            }
            PutRow( Img->Data0, Row );

            if( Img->ImageType != IMG_RGB )     continue;
            Data = GetRow( Img->Data1, Row );
            for( j = x1; j <= x2; j++ ) {
                Data[j] = PaintColor1;
            }
            PutRow( Img->Data1, Row );

            Data = GetRow( Img->Data2, Row );
            for( j = x1; j <= x2; j++ ) {
                Data[j] = PaintColor2;
            }
            PutRow( Img->Data2, Row );
        }
    }

    return;

Error :
    /* Error handling and cleanup */
    for( Curr = Active; Curr; Curr = Next ) {
        Next = Curr->Next;
        nfree( Curr );
    }
    for( Curr = Below; Curr; Curr = Next ) {
        Next = Curr->Next;
        nfree( Curr );
    }
    if( Sorted )        nfree( Sorted );
}


static void DrawLine( int x1, int y1, int x2, int y2 )
{
    int
        dx, dy,                 /* Deltas */
        x, y,                   /* Current point */
        ax, ay,                 /* Initial error terms */
        d,                      /* Current error term */
        sx, sy;                 /* Sign of edge */

    if( (x1 == x2) || (y1 == y2) ) {
        DrawRect( x1, y1, x2, y2 );
        return;
    }

    x = x1;     y = y1;

    dx = x2 - x1;
    if( dx < 0 )        { ax = -dx * 2; sx = -1; }
    else                { ax =  dx * 2; sx =  1; }

    dy = y2 - y1;
    if( dy < 0 )        { ay = -dy * 2; sy = -1; }
    else                { ay =  dy * 2; sy =  1; }

    if( ax > ay ) {     /* x dominant */
        d = ay - ax / 2;
        while( 1 ) {
            DrawRect( x, y, x, y );
            if( x == x2 )       return;
            if( d >= 0 ) {
                y += sy;
                d -= ax;
            }
            x += sx;
            d += ay;
        }
    }
    else {              /* y dominant */
        d = ax - ay / 2;
        while( 1 ) {
            DrawRect( x, y, x, y );
            if( y == y2 )       return;
            if( d >= 0 ) {
                x += sx;
                d -= ay;
            }
            y += sy;
            d += ax;
        }
    }
}


void DrawRect( int x1, int y1, int x2, int y2 )
{
    int
        i, j;
    unsigned char
        *Row;

    if( x1 > x2 ) { i = x1; x1 = x2; x2 = i; }
    if( y1 > y2 ) { i = y1; y1 = y2; y2 = i; }

    /* Fill the memory image */
    for( i = y1; i <= y2; i++ ) {
        ScreenScanline( i, x1, x2 );
        Row = GetRow( Img->Data0, i );
        if( !Row )      break;
        if( Img->ImageType == IMG_BILEVEL ) {
            /* TBD: Speed this up... */
            if( PaintColor0 ) {
                for( j = x1; j <= x2; j++ ) {
                    SETBIT(Row,j);
                }
            }
            else {
                for( j = x1; j <= x2; j++ ) {
                    CLRBIT(Row,j);
                }
            }
        }
        else {
            for( j = x1; j <= x2; j++ ) {
                Row[j] = PaintColor0;
            }
        }
        PutRow( Img->Data0, i );

        if( Img->ImageType == IMG_RGB ) {
            Row = GetRow( Img->Data1, i );
            if( !Row )  break;
            for( j = x1; j <= x2; j++ ) {
                Row[j] = PaintColor1;
            }
            PutRow( Img->Data1, i );

            Row = GetRow( Img->Data2, i );
            if( !Row )  break;
            for( j = x1; j <= x2; j++ ) {
                Row[j] = PaintColor2;
            }
            PutRow( Img->Data2, i );
        }
    }
}

/*** EOF fatline.c ***/
