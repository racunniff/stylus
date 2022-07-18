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

/*#define CONNECT8*/

static void
    *SrcRast,
    *SrcRast1,
    *SrcRast2,
    *TmpRast,           /* Have we visited this point? */
    *DstRast;
static int
    MinX, MinY,         /* Bounds of the flooded region */
    MaxX, MaxY,
    Intense0,           /* Intensity of the starting pixel */
    Intense1,           /* Green component */
    Intense2,           /* Blue component */
    MaxDel,             /* Maximum difference allowed */
    SrcW, SrcH;         /* Size of SrcRast */
static long
    NumPix, PixSum;

/* Distance lookup table for indexed fill */
static long
    Dists[256];

/* OO routines to do flooding */
static void
    /* Seek back and forth from [X,Y] to find an acceptable scan range */
    (*GetScan)( int, int, int *, int * );

static int
    /* Set the current scan to OCCUPIED - return 0 if already OCCUPIED */
    (*SetOccupied)( int, int, int );

static void
    /* Get the delta between the pixel at [X,Y] and the start color */
    (*GetDel)( int, int, int *, int * );

struct FloodStack {
    short
        X0, X1, Y;
    struct FloodStack
        *Next;
};

#define NUM_ALLOC       128

struct FloodStackAlloc {
    struct FloodStackAlloc
        *Next;
    struct FloodStack
        Buf[NUM_ALLOC];
};

static struct FloodStackAlloc
    *StackAlloc;
static struct FloodStack
    *FreeList;


static struct FloodStack *AllocStack( void )
{
    int
        i;
    struct FloodStackAlloc
        *All;
    struct FloodStack
        *Res;

    if( !FreeList ) {
        All = ALLOC( sizeof(struct FloodStackAlloc) );
        if( !All )      return 0;
        All->Next = StackAlloc;
        StackAlloc = All;
        for( i = 0; i < (NUM_ALLOC-1); i++ ) {
            All->Buf[i].Next = &All->Buf[i+1];
        }
        All->Buf[i].Next = 0;
        FreeList = All->Buf;
    }

    Res = FreeList;
    FreeList = FreeList->Next;
    return Res;
}


static void FreeAll( void )
{
    struct FloodStackAlloc
        *All,
        *Next;

    for( All = StackAlloc; All; All = Next ) {
        Next = All->Next;
        FREE( All, sizeof(struct FloodStackAlloc) );
    }
    StackAlloc = 0;
    FreeList = 0;
}


static void FreeStack( struct FloodStack *Node )
{
    Node->Next = FreeList;
    FreeList = Node;
}


static void GetRGBScan( int X, int Y, int *First, int *Last )
{
    unsigned char
        *Tmp,
        *Src0,
        *Src1,
        *Src2;
    int
        R, G, B,
        DR, DG, DB,
        Visited,
        Del;

    Src0 = GetRow( SrcRast, Y );
    Src1 = GetRow( SrcRast1, Y );
    Src2 = GetRow( SrcRast2, Y );
    Tmp = GetRow( TmpRast, Y );
    if( !Tmp || !Src0 || !Src1 || !Src2 )       return;

    /* Seek left to beginning of row */
    R = Src0[X]; G = Src1[X]; B = Src2[X];
    DR = R-Intense0; DG = G-Intense1; DB = B-Intense2;
    if( DR < 0 )        DR = -DR;
    if( DG < 0 )        DG = -DG;
    if( DB < 0 )        DB = -DB;
    Del = DR;
    if( DG > Del )      Del = DG;
    if( DB > Del )      Del = DB;
    Visited = GETBIT( Tmp, X );

    while( (X > 0) && (Del <= MaxDel) && !Visited ) {
        X--;
        R = Src0[X]; G = Src1[X]; B = Src2[X];
        DR = R-Intense0; DG = G-Intense1; DB = B-Intense2;
        if( DR < 0 )    DR = -DR;
        if( DG < 0 )    DG = -DG;
        if( DB < 0 )    DB = -DB;
        Del = DR;
        if( DG > Del )  Del = DG;
        if( DB > Del )  Del = DB;
        Visited = GETBIT( Tmp, X );
    }

    /* Increment one if we went too far */
    if( (Del > MaxDel) || Visited ) {
        X++;
        R = Src0[X]; G = Src1[X]; B = Src2[X];
        DR = R-Intense0; DG = G-Intense1; DB = B-Intense2;
        if( DR < 0 )    DR = -DR;
        if( DG < 0 )    DG = -DG;
        if( DB < 0 )    DB = -DB;
        Del = DR;
        if( DG > Del )  Del = DG;
        if( DB > Del )  Del = DB;
        Visited = GETBIT( Tmp, X );
    }

    /* Save as the first point */
    *First = X;

    /* Find the last point */
    while( (X < SrcW) && (Del <= MaxDel) && !Visited ) {
        X++;
        if( X < SrcW ) {
            R = Src0[X]; G = Src1[X]; B = Src2[X];
            DR = R-Intense0; DG = G-Intense1; DB = B-Intense2;
            if( DR < 0 )        DR = -DR;
            if( DG < 0 )        DG = -DG;
            if( DB < 0 )        DB = -DB;
            Del = DR;
            if( DG > Del )      Del = DG;
            if( DB > Del )      Del = DB;
            Visited = GETBIT( Tmp, X );
        }
    }

    /* Save as the last point */
    *Last = X;
}


static void GetMonoScan( int X, int Y, int *First, int *Last )
{
    unsigned char
        *Tmp,
        *Src;
    int
        Visited,
        Intense, Del;

    Src = GetRow( SrcRast, Y );
    Tmp = GetRow( TmpRast, Y );
    if( !Tmp || !Src )  return;

    /* Seek left to beginning of row */
    Intense = Src[X];
    Del = Intense - Intense0;
    if( Del < 0 )       Del = -Del;
    Visited = GETBIT(Tmp,X);

    while( (X > 0) && (Del <= MaxDel) && !Visited ) {
        X--;
        Intense = Src[X];
        Del = Intense - Intense0;
        if( Del < 0 )   Del = -Del;
        Visited = GETBIT(Tmp,X);
    }

    /* Increment one if we went too far */
    if( (Del > MaxDel) || Visited ) {
        X++;
        Intense = Src[X];
        Del = Intense - Intense0;
        if( Del < 0 )   Del = -Del;
        Visited = GETBIT(Tmp,X);
    }

    /* Save as the first point */
    *First = X;

    /* Find the last point */
    while( (X < SrcW) && (Del <= MaxDel) && !Visited ) {
        X++;
        if( X < SrcW ) {
            Intense = Src[X];
            Del = Intense - Intense0;
            if( Del < 0 )       Del = -Del;
            Visited = GETBIT(Tmp,X);
        }
    }

    /* Save as the last point */
    *Last = X;
}


static void GetCMapScan( int X, int Y, int *First, int *Last )
{
    unsigned char
        *Tmp,
        *Src;
    int
        Visited,
        Pix,
        Del;

    Src = GetRow( SrcRast, Y );
    Tmp = GetRow( TmpRast, Y );
    if( !Src || !Tmp )  return;

    /* Seek left to beginning of row */
    Pix = Src[X]; Del = Dists[Pix];
    Visited = GETBIT(Tmp,X);
    while( (X > 0) && (Del <= MaxDel) && !Visited ) {
        X--;
        Pix = Src[X]; Del = Dists[Pix];
        Visited = GETBIT(Tmp,X);
    }

    /* Increment one if we went too far */
    if( (Del > MaxDel) || Visited ) {
        X++;
        Pix = Src[X]; Del = Dists[Pix];
        Visited = GETBIT(Tmp,X);
    }

    /* Save as the first point */
    *First = X;

    /* Find the last point */
    while( (X < SrcW) && (Del <= MaxDel) && !Visited ) {
        X++;
        if( X < SrcW ) {
            Pix = Src[X]; Del = Dists[Pix];
            Visited = GETBIT(Tmp,X);
        }
    }

    /* Save as the last point */
    *Last = X;
}


static void GetBitScan( int X, int Y, int *First, int *Last )
{
    unsigned char
        *Src,
        *Tmp;
    int
        Visited,
        Pix,
        Del;

    Src = GetRow( SrcRast, Y );
    Tmp = GetRow( TmpRast, Y );
    if( !Tmp || !Src )  return;

    /* Seek left to beginning of row */
    Pix = GETBIT(Src,X); Del = Dists[Pix];
    Visited = GETBIT(Tmp,X);

    while( (X > 0) && (Del <= MaxDel) && !Visited ) {
        X--;
        Pix = GETBIT(Src,X); Del = Dists[Pix];
        Visited = GETBIT(Tmp,X);
    }

    /* Increment one if we went too far */
    if( (Del > MaxDel) || Visited ) {
        X++;
        Pix = GETBIT(Src,X); Del = Dists[Pix];
        Visited = GETBIT(Tmp,X);
    }

    /* Save as the first point */
    *First = X;

    /* Find the last point */
    while( (X < SrcW) && (Del <= MaxDel) && !Visited ) {
        X++;
        if( X < SrcW ) {
            Pix = GETBIT(Src,X); Del = Dists[Pix];
            Visited = GETBIT(Tmp,X);
        }
    }

    /* Save as the last point */
    *Last = X;
}


static int SetRGBScan( int X, int Y, int Last )
{
    unsigned char
        *Tmp;
    int
        i, res;

    Tmp = GetRow( TmpRast, Y );

    res = 1;
    if( GETBIT(Tmp,X) ) {
        res = 0;
    }

    for( i = X; i < Last; i++ ) {
        SETBIT(Tmp,i);
    }

    ScreenScanline( Y, X, Last-1 );
    return res;
}


static int SetMonoScan( int X, int Y, int Last )
{
    unsigned char
        *Tmp;
    int
        i, res;

    Tmp = GetRow( TmpRast, Y );

    res = 1;
    if( GETBIT(Tmp,X) ) res = 0;

    for( i = X; i < Last; i++ ) {
        SETBIT(Tmp,i);
    }

    ScreenScanline( Y, X, Last-1 );
    return res;
}


static int SetCMapScan( int X, int Y, int Last )
{
    unsigned char
        *Tmp;
    int
        i, res;

    Tmp = GetRow( TmpRast, Y );

    res = 1;
    if( GETBIT(Tmp,X) ) res = 0;
    for( i = X; i < Last; i++ ) {
        SETBIT(Tmp,i);
    }

    ScreenScanline( Y, X, Last-1 );
    return res;
}


static int SetBitScan( int X, int Y, int Last )
{
    unsigned char
        *Tmp;
    int
        i, res;

    Tmp = GetRow( TmpRast, Y );

    res = 1;
    if( GETBIT(Tmp,X) ) res = 0;

    for( i = X; i < Last; i++ ) {
        SETBIT(Tmp,i);
    }

    ScreenScanline( Y, X, Last-1 );
    return res;
}


static void DelRGB( int X, int Y, int *Del, int *OK )
{
    unsigned char
        *Tmp,
        *Dst,
        *Dst1,
        *Dst2;
    int
        R, G, B;

    Tmp = GetRow( TmpRast, Y );
    Dst = GetRow( SrcRast, Y );
    Dst1 = GetRow( SrcRast1, Y );
    Dst2 = GetRow( SrcRast2, Y );

    *OK = !GETBIT(Tmp,X);

    R = Dst[X]; G = Dst1[X]; B = Dst2[X];
    R -= Intense0; G -= Intense1; B -= Intense2;
    if( R < 0 ) R = -R;
    if( G < 0 ) G = -G;
    if( B < 0 ) B = -B;
    *Del = R;
    if( G > *Del )      *Del = G;
    if( B > *Del )      *Del = B;
}


static void DelMono( int X, int Y, int *Del, int *OK )
{
    unsigned char
        *Tmp,
        *Dst;
    int
        i;

    Tmp = GetRow( TmpRast, Y );
    Dst = GetRow( SrcRast, Y );

    *OK = !GETBIT(Tmp,X);
    i = Dst[X];
    *Del = i - Intense0;
    if( *Del < 0 )      *Del = -*Del;
}


static void DelCMap( int X, int Y, int *Del, int *OK )
{
    unsigned char
        *Tmp,
        *Dst;

    Tmp = GetRow( TmpRast, Y );
    Dst = GetRow( SrcRast, Y );

    *OK = !GETBIT(Tmp,X);
    *Del = Dists[Dst[X]];
}


static void DelBit( int X, int Y, int *Del, int *OK )
{
    unsigned char
        *Tmp,
        *Dst;
    int
        t;

    Tmp = GetRow( TmpRast, Y );
    Dst = GetRow( SrcRast, Y );
    t = GETBIT(Dst,X);
    *OK = !GETBIT(Tmp,X);
    *Del = Dists[t];
}


static void ExArea( int X, int Y )
{
    int
        i, Last, Del, Done, OK,
        X0, X1;
    struct FloodStack
        *Stack,
        *New;

    /* Empty the stack */
    Stack = 0;

    /* Get the first run */
    (*GetScan)( X, Y, &X, &Last );

    /* Loop to avoid recursion */
    Done = 0;
    while( !Done ) {
        if( !(*SetOccupied)( X, Y, Last ) )     goto PopStack;

        /* Copy bounds */
        if( Y < MinY )  MinY = Y;
        if( Y > MaxY )  MaxY = Y;
        if( X < MinX )  MinX = X;
        if( (Last - 1) > MaxX ) MaxX = Last - 1;

#ifdef CONNECT8
        /* Spread out for 8-connection */
        if( X > 0 )             X--;
        if( Last < SrcW )       Last++;
#endif

        /* Flood up */
        if( Y > 0 ) {
            for( i = X; i < Last; /* NO INCR */ ) {
                (*GetDel)( i, Y-1, &Del, &OK );
                if( (Del <= MaxDel) && OK ) {
                    /* Push a new run on the stack */
                    (*GetScan)( i, (int)(Y - 1), &X0, &X1 );
                    New = AllocStack();
                    if( !New )  return;
                    New->X0 = X0;       New->X1 = X1;   New->Y = Y - 1;
                    New->Next = Stack;  Stack = New;
                    i = X1;
                }
                else {
                    i++;
                }
            }
        }

        /* Flood down */
        if( Y < (SrcH - 1) ) {
            for( i = X; i < Last; /* NO INCR */ ) {
                (*GetDel)( i, Y+1, &Del, &OK );
                if( (Del <= MaxDel) && OK ) {
                    /* Push a new run on the stack */
                    (*GetScan)( i, (int)(Y + 1), &X0, &X1 );
                    New = AllocStack();
                    if( !New )  return;
                    New->X0 = X0;       New->X1 = X1;   New->Y = Y + 1;
                    New->Next = Stack;  Stack = New;
                    i = X1;
                }
                else {
                    i++;
                }
            }
        }

PopStack:
        if( Stack ) {
            /* More runs to be considered */
            X = Stack->X0;
            Last = Stack->X1;
            Y = Stack->Y;
            New = Stack->Next;
            FreeStack( Stack );
            Stack = New;
        }
        else {
            /* All done! */
            Done = 1;
        }
    }
}

void DoArea( Image *Img, int X, int Y )
{
    unsigned char
        *d0,
        *s1, *s2, *s3;
    int
        i, j, w,
        ii, jj, k,
        dr, dg, db,
        r, g, b;

    ImageSaved = 0;

    MinX = MinY = 32767;
    MaxX = MaxY = 0;

    w = (Img->Width + 7) / 8;
    TmpRast = CreateChannel( w, Img->Height );
    if( !TmpRast ) {
        return;
    }
    for( i = 0; i < Img->Height; i++ ) {
        s1 = GetRow( TmpRast, i );
        memset( s1, 0, w );
        PutRow( TmpRast, i );
    }

    SrcRast = Img->Data0;
    SrcRast1 = Img->Data1;
    SrcRast2 = Img->Data2;
    if( SrcRast  && !RequestRows( SrcRast , 1 ) )       goto Error;
    if( SrcRast1 && !RequestRows( SrcRast1, 1 ) )       goto Error;
    if( SrcRast2 && !RequestRows( SrcRast2, 1 ) )       goto Error;

    SrcW = Img->Width;
    SrcH = Img->Height;

    /* Set up OO hooks and initialize the first pixel */
    MaxDel = (255 * PaintFloodDelta + 50) / 100;
    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        GetScan = GetBitScan;
        SetOccupied = SetBitScan;
        GetDel = DelBit;
        s1 = GetRow( SrcRast, Y );
        if( !s1 )       goto Error;
        Intense0 = GETBIT(s1,X);
        r = Img->ColorMap[3*Intense0  ];
        g = Img->ColorMap[3*Intense0+1];
        b = Img->ColorMap[3*Intense0+2];
        for( i = 0; i < Img->CmapSize; i++ ) {
            dr = Img->ColorMap[3*i  ];
            dg = Img->ColorMap[3*i+1];
            db = Img->ColorMap[3*i+2];
            dr -= r;    dg -= g;        db -= b;
            if( dr < 0 )        dr = -dr;
            if( dg < 0 )        dg = -dg;
            if( db < 0 )        db = -db;
            Dists[i] = dr;
            if( dg > Dists[i] ) Dists[i] = dg;
            if( db > Dists[i] ) Dists[i] = db;
        }
        break;
    case IMG_CMAP :
        GetScan = GetCMapScan;
        SetOccupied = SetCMapScan;
        GetDel = DelCMap;
        s1 = GetRow( SrcRast, Y );
        if( !s1 )       goto Error;
        Intense0 = s1[X];
        r = Img->ColorMap[3*Intense0  ];
        g = Img->ColorMap[3*Intense0+1];
        b = Img->ColorMap[3*Intense0+2];
        for( i = 0; i < Img->CmapSize; i++ ) {
            dr = Img->ColorMap[3*i  ];
            dg = Img->ColorMap[3*i+1];
            db = Img->ColorMap[3*i+2];
            dr -= r;    dg -= g;        db -= b;
            if( dr < 0 )        dr = -dr;
            if( dg < 0 )        dg = -dg;
            if( db < 0 )        db = -db;
            Dists[i] = dr;
            if( dg > Dists[i] ) Dists[i] = dg;
            if( db > Dists[i] ) Dists[i] = db;
        }
        break;
    case IMG_MONO :
        GetScan = GetMonoScan;
        SetOccupied = SetMonoScan;
        GetDel = DelMono;
        s1 = GetRow( SrcRast, Y );
        if( !s1 )       goto Error;
        Intense0 = s1[X];
        break;
    case IMG_RGB :
        GetScan = GetRGBScan;
        SetOccupied = SetRGBScan;
        GetDel = DelRGB;
        s1 = GetRow( SrcRast, Y );
        s2 = GetRow( SrcRast1, Y );
        s3 = GetRow( SrcRast2, Y );
        if( !s1 || !s2 || !s3 ) goto Error;
        Intense0 = s1[X];
        Intense1 = s2[X];
        Intense2 = s3[X];
        break;
    }

    ExArea( X, Y );

    if( (MinX > MaxX) || (MinY > MaxY) )        goto Error;

    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        SaveUndo( MinX, MinY, MaxX-MinX+1, MaxY-MinY+1 );
    }

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        for( i = MinY; i <= MaxY; i++ ) {
            d0 = GetRow( TmpRast, i );
            s1 = GetRow( Img->Data0, i );
            for( j = MinX; j <= MaxX; j++ ) {
                if( GETBIT(d0,j) ) {
                    if( PaintColor0 )   SETBIT(s1,j);
                    else                CLRBIT(s1,j);
                }
            }
            PutRow( Img->Data0, i );
        }
        break;
    case IMG_MONO :
    case IMG_CMAP :
        for( i = MinY; i <= MaxY; i++ ) {
            d0 = GetRow( TmpRast, i );
            s1 = GetRow( Img->Data0, i );
            for( j = MinX; j <= MaxX; j++ ) {
                if( GETBIT(d0,j) ) {
                    s1[j] = PaintColor0;
                }
            }
            PutRow( Img->Data0, i );
        }
        break;
    case IMG_RGB :
        for( i = MinY; i <= MaxY; i++ ) {
            d0 = GetRow( TmpRast, i );
            s1 = GetRow( Img->Data0, i );
            s2 = GetRow( Img->Data1, i );
            s3 = GetRow( Img->Data2, i );
            for( j = MinX; j <= MaxX; j++ ) {
                if( GETBIT(d0,j) ) {
                    if( Img->Enable0 )  s1[j] = PaintColor0;
                    if( Img->Enable1 )  s2[j] = PaintColor1;
                    if( Img->Enable2 )  s3[j] = PaintColor2;
                }
            }
            PutRow( Img->Data0, i );
            PutRow( Img->Data1, i );
            PutRow( Img->Data2, i );
        }
        break;
    }

Error :
    DestroyChannel( TmpRast );
    if( SrcRast )       ReleaseRows( SrcRast );
    if( SrcRast1 )      ReleaseRows( SrcRast1 );
    if( SrcRast2 )      ReleaseRows( SrcRast2 );
    FreeAll();
}


static void GetRun( int X, int Y, int *First, int *Last )
{
    unsigned char
        *Src, *Dst;
    int
        Del;

    Src = GetRow( SrcRast, Y );
    Dst = GetRow( DstRast, Y );
    if( !Src || !Dst )  return;

    /* Seek left to beginning of row */
    Del = ((int)Src[X]) - Intense0;
    if( Del < 0 )       Del = -Del;
    while( (X > 0) && (Del <= MaxDel) && !Dst[X] ) {
        X--;
        Del = ((int)Src[X]) - Intense0;
        if( Del < 0 )   Del = -Del;
    }

    /* Increment one if we went too far */
    if( (Del > MaxDel) || Dst[X] ) {
        X++;
        Del = ((int)Src[X]) - Intense0;
        if( Del < 0 )   Del = -Del;
    }

    /* Save as the first point */
    *First = X;

    /* Find the last point */
    while( (X < SrcW) && (Del <= MaxDel) && !Dst[X] ) {
        X++;
        if( X < SrcW ) {
            Del = ((int)Src[X]) - Intense0;
            if( Del < 0 )       Del = -Del;
        }
    }

    /* Save as the last point */
    *Last = X;
}


static void ExFlood( int X, int Y )
{
    int
        i, Last, Del, Done,
        X0, X1;
    unsigned char
        *Src,
        *Dst;
    struct FloodStack
        *Stack,
        *New;

    /* Empty the stack */
    Stack = 0;

    /* Get the first run */
    GetRun( X, Y, &X, &Last );

    /* Loop to avoid recursion */
    Done = 0;
    while( !Done ) {
        /* Get the current row */
        Src = GetRow( SrcRast, Y );
        Dst = GetRow( DstRast, Y );
        if( !Src || !Dst )      return;

        if( Dst[X] == 2 ) {
            /* This run has already been done */
            goto PopStack;
        }

        /* Set the run to 'occupied' and accumulate the result */
        for( i = X; i < Last; i++ ) {
            PixSum += Src[i];   NumPix++;
            Dst[i] = 2;
        }
        PutRow( DstRast, Y );

        /* Copy bounds */
        if( Y < MinY )  MinY = Y;
        if( Y > MaxY )  MaxY = Y;
        if( X < MinX )  MinX = X;
        if( (Last - 1) > MaxX ) MaxX = Last - 1;

#ifdef CONNECT8
        /* Spread out for 8-connection */
        if( X > 0 )             X--;
        if( Last < SrcW )       Last++;
#endif

        /* Flood up */
        if( Y > 0 ) {
            Src = GetRow( SrcRast, Y - 1 );
            Dst = GetRow( DstRast, Y - 1 );
            if( !Src || !Dst )  return;

            for( i = X; i < Last; /* NO INCR */ ) {
                Del = ((int)Src[i]) - Intense0;
                if( Del < 0 )   Del = -Del;
                if( (Del <= MaxDel) && !Dst[i] ) {
                    /* Push a new run on the stack */
                    GetRun( i, (int)(Y - 1), &X0, &X1 );
                    New = AllocStack();
                    if( !New )  return;
                    New->X0 = X0;       New->X1 = X1;   New->Y = Y - 1;
                    New->Next = Stack;  Stack = New;
                    i = X1;
                }
                else {
                    i++;
                }
            }
        }

        /* Flood down */
        if( Y < (SrcH - 1) ) {
            Src = GetRow( SrcRast, Y + 1 );
            Dst = GetRow( DstRast, Y + 1 );
            if( !Src || !Dst )  return;

            for( i = X; i < Last; i++ ) {
                Del = ((int)Src[i]) - Intense0;
                if( Del < 0 )   Del = -Del;
                if( (Del <= MaxDel) && !Dst[i] ) {
                    /* Push a new run on the stack */
                    GetRun( i, (int)(Y + 1), &X0, &X1 );
                    New = AllocStack();
                    if( !New )  return;
                    New->X0 = X0;       New->X1 = X1;   New->Y = Y + 1;
                    New->Next = Stack;  Stack = New;
                    i = X1;
                }
                else {
                    i++;
                }
            }
        }

PopStack:
        if( Stack ) {
            /* More runs to be considered */
            X = Stack->X0;
            Last = Stack->X1;
            Y = Stack->Y;
            New = Stack->Next;
            FreeStack( Stack );
            Stack = New;
        }
        else {
            /* All done! */
            Done = 1;
        }
    }
}


void DoFlood(   void *Source, void *Dest,
                int Width, int Height,
                int X, int Y, int Color, int Delta              )
{
    /* Initialize globals */
    if( !RequestRows( Source, 1 ) )     goto Error;
    if( !RequestRows( Dest, 1 ) )       goto Error;
    SrcRast = Source;
    DstRast = Dest;
    SrcW = Width;
    SrcH = Height;
    Intense0 = Color;
    MaxDel = Delta;
    ExFlood( X, Y );
    FreeAll();
Error :
    ReleaseRows( Source );
    ReleaseRows( Dest );
}



int FloodSmooth( void *Source, void *Dest, int Width, int Height, int MaxD )
{
    unsigned char
        *Src, *Dst;
    int
        Val,
        i, j,
        x, y;

    if( !RequestRows( Source, 1 ) )     goto Error;
    if( !RequestRows( Dest, 1 ) )       goto Error;

    /* Initialize globals */
    SrcRast = Source;
    DstRast = Dest;
    MaxDel = MaxD;
    SrcW = Width;
    SrcH = Height;

    /* Zero out Dest */
    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        Dst = GetRow( Dest, i );
        if( !Dst )      goto Error;

        for( j = 0; j < Width; j++ ) {
            Dst[j] = 0;
        }
        PutRow( Dest, i );
    }

    /* Flood smooth Source */
    for( i = 0; i < Height; i++ ) {
        if( !RowDone() )        goto Error;
        Src = GetRow( Source, i );
        Dst = GetRow( Dest, i );
        if( !Src || !Dst )      goto Error;

        for( j = 0; j < Width; j++ ) {
            if( !Dst[j] ) {
                /* An un-smoothed pixel; smooth it */
                NumPix = PixSum = 0;
                MinX = Width;   MinY = Height;
                MaxX = -1;      MaxY = -1;
                Intense0 = Src[j];
                ExFlood( j, i );

                /* Replace pixels by average */
                Val = (PixSum + NumPix/2) / NumPix;
                for( y = MinY; y <= MaxY; y++ ) {
                    Src = GetRow( Source, y );
                    Dst = GetRow( Dest, y );
                    if( !Src || !Dst )  goto Error;

                    for( x = MinX; x <= MaxX; x++ ) {
                        if( Dst[x] == 2 ) {
                            Src[x] = Val;
                            Dst[x] = 1;
                        }
                    }
                    PutRow( Source, y );
                    PutRow( Dest, y );
                }
                Src = GetRow( Source, i );
                Dst = GetRow( Dest, i );
                if( !Src || !Dst )      goto Error;
            }
        }
    }

    ReleaseRows( Source );
    ReleaseRows( Dest );
    FreeAll();
    return 1;
Error :
    ReleaseRows( Source );
    ReleaseRows( Dest );
    FreeAll();
    return 0;
}

/*** EOF flood.c ***/
