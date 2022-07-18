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

jmp_buf
    ErrorLoc;
static struct PolyHole
    **PolyList,
    *PolyHead,
    *PolyTail;
static int
    CurrColor,
    Background;
static Image
    *PixImg;
static unsigned char
    *PrevRow,
    *CurrRow,
    *NextRow;
static int
    NextLine;
static float
    *NewPoly,
    *Dest;
static int
    XMin, YMin, XMax, YMax;
static int
    NumDest,
    DestAlloc,
    DeltaX, DeltaY,
    LastX = -1, LastY = -1;

int Extract( Image *Img, char *Name )
{
    struct PolyHole
        *Curr, *Next;
    unsigned char
        *r;
    static char
        Hist[256];
    int
        m, n;

    if( !RequestRows( Img->Data0, 3 ) ) return 0;
    if( !PrimMod.Init( Img, Name ) )    return 0;

    if( TraceObjs && !TraceHoles ) {
        PolyList = nalloc( Img->Height * sizeof(struct PolyHole *) );
        if( !PolyList )                 goto Error;
        for( n = 0; n < Img->Height; n++ ) {
            PolyList[n] = 0;
        }
    }

    if( setjmp( ErrorLoc ) ) {
        Error( "Trace error", "OK" );
        goto Error;
    }

    PixImg = Img;

    if( CalcBackground() < 0 )  goto Error;

    if( Img->BGType == BG_NONE ) {
        Background = -1;
    }
    else {
        Background = Img->Background;
    }

    if( TraceObjs ) {
        Connect8 = 1;
        for( n = 0; n < 256; n++ ) {
            Hist[n] = 0;
        }

        if( PixImg->ImageType == IMG_BILEVEL ) {
            if( Background != 0 ) {
                Hist[0] = 1;
            }
            if( Background != 1 ) {
                Hist[1] = 1;
            }
            PrevRow = CurrRow = NextRow = 0;
            CurrRast = nalloc( PixImg->Width );
            if( !CurrRast )     goto Error;
        }
        else {
            NumToDo( "Checking image", IMG_MONO, Img, Img->Height );
            for( m = 0; m < Img->Height; m++ ) {
                if( !RowDone() )        return 0;
                CurrRow = GetRow( PixImg->Data0, m );
                for( n = 0; n < Img->Width; n++ ) {
                    if( CurrRow[n] != Background ) {
                        Hist[CurrRow[n]] = 1;
                    }
                }
            }
            AllDone();
        }
        for( n = m = 0; n < 256; n++ ) {
            m += Hist[n];
        }

        NumToDo( "Trace objs", IMG_MONO, Img, m*Img->Height );

        for( CurrColor = 0; CurrColor < 256; CurrColor++ ) {
            if( Hist[CurrColor] ) {
                NextLine = 0;
                GetVertexPoints( Img->Height );
            }
        }
        AllDone();
        if( (Img->ImageType == IMG_BILEVEL) && CurrRast ) nfree( CurrRast );
    }
    else if( TraceLines ) {
        CurrRast = nalloc( Img->Width );
        if( !CurrRast ) goto Error;

        NumToDo( "Trace lines", IMG_MONO, Img, Img->Height );
        NextLine = 0;
        if( Img->ImageType == IMG_BILEVEL ) {
            PrevRow = nalloc( PixImg->Width );
            CurrRow = nalloc( PixImg->Width );
            NextRow = nalloc( PixImg->Width );
            if( !PrevRow || !CurrRow || !NextRow )      goto Error;

            memset( PrevRow, 0, PixImg->Width );
            r = GetRow( PixImg->Data0, 0 );
            Bits0( r, CurrRow, Img->Width );
            r = GetRow( PixImg->Data0, 1 );
            Bits0( r, NextRow, Img->Width );
        }
        else {
            PrevRow = 0;
            CurrRow = GetRow( PixImg->Data0, 0 );
            NextRow = GetRow( PixImg->Data0, 1 );
        }
        LineTrace( PixImg->Width, PixImg->Height, Background );
        AllDone();
        if( CurrRast )  nfree( CurrRast );
    }

    if( TraceObjs && !TraceHoles ) {
        for( n = 0; n < Img->Height; n++ ) {
            for( Curr = PolyList[n]; Curr; Curr = Next ) {
                Next = Curr->Next;
                if( Curr->Poly ) {
                    PrimMod.Begin( Curr->Color, 1, 0.0 );
                    (void)PrimMod.Write( Curr->Poly, Curr->NumPoly );
                    (void)PrimMod.End();
                    nfree( Curr->Poly );
                }
                nfree( Curr );
            }
        }
    }

Error :
    if( (Img->ImageType == IMG_BILEVEL) && TraceLines ) {
        if( PrevRow )   nfree( PrevRow );
        if( NextRow )   nfree( NextRow );
        if( CurrRow )   nfree( CurrRow );
    }
    (void)PrimMod.Term();
    ReleaseRows( Img->Data0 );

    if( PolyList )      nfree( PolyList );
    PolyList = 0;
    PrevRow = CurrRow = NextRow = CurrRast = 0;
    return 1;
}


int GetThin( int WantThin )
{
    int
        i, n, w, bg;
    unsigned char
        *t,
        NH[9];

    if( NextLine >= PixImg->Height )    return 1;

    w = PixImg->Width;
    if( !RowDone() )    goto Error;

    /* Get thin vs. thick pixels */
    /* Initialize the neighborhood */
    /* It is arranged as follows: */
    /*          3 2 1   */
    /*          4 8 0   */
    /*          5 6 7   */
    bg = PixImg->Background;
    NH[3] = bg;
    if( PrevRow ) {
        NH[2] = PrevRow[0];
        NH[1] = PrevRow[1];
    }
    else {
        NH[2] = bg;
        NH[1] = bg;
    }
    NH[4] = bg;
    NH[8] = CurrRow[0];
    NH[0] = CurrRow[1];
    NH[5] = bg;
    if( NextRow ) {
        NH[6] = NextRow[0];
        NH[7] = NextRow[1];
    }
    else {
        NH[6] = bg;
        NH[7] = bg;
    }

    /* Separate the thin from the thick */
    for( i = 0; i < w; i++ ) {
        if( NH[8] == bg ) {
            CurrRast[i] = bg;
        }
        else {
            n = 0;
            if( NH[0] == NH[8] )        n |= 1;
            if( NH[1] == NH[8] )        n |= 2;
            if( NH[2] == NH[8] )        n |= 4;
            if( NH[3] == NH[8] )        n |= 8;
            if( NH[4] == NH[8] )        n |= 16;
            if( NH[5] == NH[8] )        n |= 32;
            if( NH[6] == NH[8] )        n |= 64;
            if( NH[7] == NH[8] )        n |= 128;
            if( IsThin[n] & WantThin ) {
                CurrRast[i] = NH[8];
            }
            else {
                CurrRast[i] = bg;
            }
        }

        /* Advance the neighborhood */
        NH[3] = NH[2]; NH[2] = NH[1];
        NH[4] = NH[8]; NH[8] = NH[0];
        NH[5] = NH[6]; NH[6] = NH[7];
        if( i < (w-2) ) {
            if( PrevRow )       NH[1] = PrevRow[i+2];
            else                NH[1] = bg;
                                NH[0] = CurrRow[i+2];
            if( NextRow )       NH[7] = NextRow[i+2];
            else                NH[7] = bg;
        }
        else {
            NH[1] = bg;
            NH[0] = bg;
            NH[7] = bg;
        }
    }

    NextLine++;

    t = PrevRow;
    PrevRow = CurrRow;
    CurrRow = NextRow;
    NextRow = t;

    if( NextLine < (PixImg->Height-1) ) {
        if( PixImg->ImageType == IMG_BILEVEL ) {
            t = GetRow( PixImg->Data0, NextLine+1 );
            Bits0( t, NextRow, Img->Width );
        }
        else {
            NextRow = GetRow( PixImg->Data0, NextLine+1 );
        }
        if( !NextRow )  goto Error;
    }
    else {
        NextRow = 0;
    }
    return 1;

Error :
    NextLine = PixImg->Height;
    return 0;
}


void AddPoint( int X, int Y )
{
    int
        DX, DY;

    if( !Connect8 )     X /= 2;

    if( !DestAlloc ) {
        DestAlloc = 16;
        Dest = nalloc( DestAlloc*2*sizeof(float) );
    }
    else if( NumDest >= DestAlloc ) {
        DestAlloc *= 2;
        Dest = nrealloc( Dest, DestAlloc*2*sizeof(float) );
    }
    if( !Dest ) {
        Error( "AddPoint: OUT OF MEMORY", "OK" );
        longjmp( ErrorLoc, 1 );
    }

    if( NumDest ) {
        DX = X - LastX;
        DY = Y - LastY;
        if( !DX && !DY )        return;

        if( (DX == DeltaX) && (DY == DeltaY) ) {
            Dest[2*NumDest-2] = X;
            Dest[2*NumDest-1] = Y;
        }
        else {
            Dest[2*NumDest] = X;
            Dest[2*NumDest+1] = Y;
            NumDest++;
        }
        DeltaX = DX;    DeltaY = DY;
    }
    else {
        Dest[0] = X;
        Dest[1] = Y;
        NumDest = 1;
    }
    LastX = X;  LastY = Y;
    if( X < XMin )      XMin = X;
    if( X > XMax )      XMax = X;
    if( Y < YMin )      YMin = Y;
    if( Y > YMax )      YMax = Y;
}


void BeginPoly( void )
{
    XMin = YMin = 32767;
    XMax = YMax = -32768;
    LastX = LastY = -1;
    DeltaX = DeltaY = 0;
    NumDest = 0;
}


void EndPoly( int Closed )
{
    struct PolyHole
        *SavePoly;
    float
        DX, DY,
        *Poly0,
        *Poly;
    int
        i;

    DX = XMax - XMin;
    DY = YMax - YMin;
    if( (DX < MinObjSize) && (DY < MinObjSize) ) {
        return;
    }

    Poly = 0;

    if( Closed ) {
        /* Fit lines to it */
        if( Smoothing ) {
            NumDest = PolySmooth( Dest, NumDest, Closed );
            if( !NumDest ) {
                Error( "Failed PolySmooth", "OK" );
                longjmp( ErrorLoc, 1 );
            }

            /* Fix PolySmooth's approximations */
            DX = LineFit; LineFit = 0.5;
            NumDest = FitLines( Dest, NumDest, &Poly );
            LineFit = DX;
            if( (NumDest <= 0) || !Poly ) {
                Error( "Failed FitLines", "OK" );
                longjmp( ErrorLoc, 1 );
            }
        }
        else {
            Poly = Dest;
        }

        if( TraceLines ) {
            /* We don't write it out immediately; rather, we */
            /* save it for later centerline tracing */
            SavePoly = nalloc( sizeof(struct PolyHole) );
            if( !SavePoly ) {
                if( Poly != Dest )      nfree( Poly );
                Error( "No SavePoly", "OK" );
                longjmp( ErrorLoc, 1 );
            }

            Poly0 = nalloc( NumDest * 2 * sizeof(float) );
            if( !Poly0 ) {
                if( Poly != Dest )      nfree( Poly );
                nfree( SavePoly );
                Error( "No Poly0", "OK" );
                longjmp( ErrorLoc, 1 );
            }

            for( i = 0; i < NumDest; i++ ) {
                Poly0[2*i] = Poly[2*i];
                Poly0[2*i+1] = Poly[2*i+1];
            }
            if( Poly != Dest ) {
                nfree( Poly );
            }
            SavePoly->Color = CurrColor;
            SavePoly->IsHole = 1;
            SavePoly->NumPoly = NumDest;
            SavePoly->Poly = Poly0;
            SavePoly->Prev = PolyTail;
            SavePoly->Next = 0;
            if( PolyTail )      PolyTail->Next = SavePoly;
            else                PolyHead = SavePoly;
            PolyTail = SavePoly;
        }
        else if( Smoothing > 1 ) {
            /* Fit curves to it and write it out */
            NumDest = FitCurve( Poly, &Poly0, NumDest, Closed );
            if( Poly != Dest ) {
                nfree( Poly );
            }
            if( !NumDest || !Poly0 ) {
                Error( "Failed FitCurve", "OK" );
                longjmp( ErrorLoc, 1 );
            }
            if( TraceHoles ) {
                /* When tracing holes, immediately write to output file */
                (void)PrimMod.Write( Poly0, NumDest );
                nfree( Poly0 );
            }
            else {
                /* Save data for stacking order fixup */
                NewPoly = Poly0;
            }
        }
        else {
            if( TraceHoles ) {
                /* Write it out without tracing curves */
                (void)PrimMod.Write( Poly, NumDest );
                if( Poly != Dest ) {
                    nfree( Poly );
                }
            }
            else {
                /* Not tracing holes; we need to save it for later writing */
                /* (when the stacking order has been determined) */
                Poly0 = nalloc( NumDest * 2 * sizeof(float) );
                if( !Poly0 ) {
                    Error( "Can't save for later", "OK" );
                    longjmp( ErrorLoc, 1 );
                }
                for( i = 0; i < NumDest; i++ ) {
                    Poly0[2*i  ] = Poly[2*i  ];
                    Poly0[2*i+1] = Poly[2*i+1];
                }
                if( Poly != Dest ) {
                    nfree( Poly );
                }
                NewPoly = Poly0;
            }
        }
    }
    else {
        if( Smoothing ) {
            /* Fit lines to it */
            NumDest = FitLines( Dest, NumDest, &Poly );
            if( (NumDest <= 0) || !Poly ) {
                Error( "Failed FitLines #2", "OK" );
                longjmp( ErrorLoc, 1 );
            }
        }
        else {
            Poly = Dest;
        }

        /* Fit curves to it */
        if( Smoothing > 1 ) {
            NumDest = FitCurve( Poly, &Poly0, NumDest, Closed );
            if( !NumDest || !Poly0 ) {
                Error( "Failed FitCurve #2", "OK" );
                longjmp( ErrorLoc, 1 );
            }
            if( Poly != Dest ) {
                nfree( Poly );
            }
            Poly = Poly0;
        }

        /* Write it out */
        (void)PrimMod.Write( Poly, NumDest );
        if( Poly != Dest )      nfree( Poly );
    }
}


int CountPoints( struct Vertex *Start )
{
    int
        n;
    struct Vertex
        *Curr;

    n = 1;
    Curr = Start->Next;
    if( Curr->Next == Start ) {
        /* Don't consider these degenerates.  TBD: Parameterize this? */
        return 2;
    }
    while( Curr && (Curr != Start) ) {
        Curr = Curr->Next;
        n++;
    }
    return n;
}


static int PrintPoints( struct Vertex *Start )
{
    int
        n, Dir;
    struct Vertex
        *Curr, *Next;

    BeginPoly();

#ifdef FASTSMOOTH
    n = 1;
    Curr = Start->Next;
    if( Curr->Next == Start ) {
        /* Don't consider these degenerates.  TBD: Parameterize this? */
        return 2;
    }
    AddPoint( Start->X, Start->Y );
    while( Curr && (Curr != Start) ) {
        AddPoint( Curr->X, Curr->Y );
        Curr = Curr->Next;
        n++;
    }
#else
    n = 0;
    Curr = Start;
    Next = Start->Next;
    while( Curr && (Next != Start) && (Curr->Y == Next->Y) ) {
        Curr = Next;
        Next = Next->Next;
    }
    Start = Curr;
    Dir = 0;
    do {
        Next = Curr->Next;
        if( Next->Y < Curr->Y ) {
            Dir = 0;
            AddPoint( Curr->X, Curr->Y + 1 );
            AddPoint( Curr->X, Curr->Y );
        }
        else if( Next->Y > Curr->Y ) {
            Dir = 1;
            AddPoint( Curr->X, Curr->Y );
            AddPoint( Curr->X, Curr->Y + 1 );
        }
        else {
            if( Dir ) {
                AddPoint( Curr->X, Curr->Y );
                AddPoint( Curr->X, Curr->Y + 1 );
            }
            else {
                AddPoint( Curr->X, Curr->Y + 1 );
                AddPoint( Curr->X, Curr->Y );
            }
            Dir = !Dir;
        }
        n++;
        Curr = Next;
    } while( Curr != Start );
#endif

    EndPoly( 1 );

    return n;
}


void AddObject( struct Active *Obj )
{
    struct PolyHole
        *New;
    struct Active
        *CurrH, *NextH;
    int
        n;

    PolyHead = PolyTail = 0;
    if( !TraceLines && TraceHoles ) {
        if( !PrimMod.Begin( CurrColor, 1, 0.0 ) ) {
            Error( "Failed PrimMod.Begin", "OK" );
            longjmp( ErrorLoc, 1 );
        }
    }

    n = PrintPoints( Obj->Start );
    FreeVerts( Obj->Start, n );
    if( TraceLines && PolyHead ) {
        PolyHead->IsHole = 0;
    }

    /* Print the holes */
    for( CurrH = Obj->HolePtr; CurrH; CurrH = NextH ) {
        NextH = CurrH->HolePtr;
        if( TraceHoles ) {
            n = PrintPoints( CurrH->Start );
        }
        else {
            n = CountPoints( CurrH->Start );
        }
        FreeVerts( CurrH->Start, n );
        FreeObj( CurrH );
    }

    FreeObj( Obj );

    if( TraceLines ) {
        DoCenterline( PolyHead, PolyTail );
    }
    else if( TraceHoles ) {
        (void)PrimMod.End();
    }
    else if( NumDest && NewPoly ) {
        New = nalloc( sizeof( struct PolyHole ) );
        if( !New ) {
            Error( "AddObject: no mem", "OK" );
            longjmp( ErrorLoc, 1 );
        }
        New->Poly = NewPoly;
        New->Prev = 0;
        New->Next = PolyList[YMin];
        PolyList[YMin] = New;
        New->NumPoly = NumDest;
        New->Color = CurrColor;
        New->IsHole = 0;
    }
}


int ReadLine( struct Vertex **Verts )
{
    int
        L, w, h, i, n, t;
    unsigned char
        *p;
    struct Vertex
        *V;

    /* Get convenient units */
    w = PixImg->Width;  h = PixImg->Height;

    if( NextLine >= h ) {
        /* All done! */
        *Verts = 0;
        return 0;
    }

    if( !RowDone() )            return -1;

    if( PixImg->ImageType == IMG_BILEVEL ) {
        p = GetRow( PixImg->Data0, NextLine++ );
        if( !p )                return -1;
        Bits0( p, CurrRast, PixImg->Width );
    }
    else {
        CurrRast = GetRow( PixImg->Data0, NextLine++ );
        if( !CurrRast )         return -1;
    }

    /* Count the vertices */
    n = 0;
    for( i = 0, L = Background; i < w; i++ ) {
        if( CurrRast[i] == CurrColor ) {
            if( L != CurrColor ) n++;
            L = CurrColor;
        }
        else {
            if( L == CurrColor ) n++;
            L = Background;
        }
    }
    if( L == CurrColor ) {
        n++;
    }

    if( !n ) {
        *Verts = 0;
        return 0;
    }

    /* Create the vertices */
    *Verts = AllocVerts( n );
    if( !*Verts ) {
        Error( "Bad AllocVerts", "OK" );
        longjmp( ErrorLoc, 1 );
    }

    V = *Verts;

    for( i = 0; i < n; i++ ) {
        V[i].Next = 0;
        V[i].Y = NextLine;
    }

    for( i = t = 0, L = Background; i < w; i++ ) {
        if( CurrRast[i] == CurrColor ) {
            if( L != CurrColor ) {
                /* Off-to-on transition */
                if( Connect8 )  V[t++].X = i;
                else            V[t++].X = 2*i+1;
            }
            L = CurrColor;
        }
        else {
            if( L == CurrColor ) {
                /* On-to-off transition */
                if( Connect8 )  V[t++].X = i;
                else            V[t++].X = 2*i;
            }
            L = Background;
        }
    }
    if( L == CurrColor ) {
        /* On-to-off transition */
        if( Connect8 )  V[t++].X = w;
        else            V[t++].X = 2*w;
    }

    return t;
}

/*** EOF extract.c ***/
