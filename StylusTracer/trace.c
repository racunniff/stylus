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
        *       trace.c - implementation of an object boundary          *
        *       extraction algorithm derived from "An Improved          *
        *       Algorithm for the Sequential Extraction of Boundaries   *
        *       from a Raster Scan" by David W. Capson, published in    *
        *       Computer Vision, Graphics, and Image Processing, Vol.   *
        *       28, pp 109-125 (1984).                                  *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAX_LEFT        32765
#define MAX_RIGHT       32766
#define MAX_NEXT        32767

#define LOCAL

/* Structure for vertex allocation/deallocation */
struct VertBlock {
    int
        NumVerts,               /* # of vertexes in Verts array */
        NumFree;                /* # of nfree vertexes in Verts array */
    struct VertBlock
        *Prev,                  /* Previous block in list */
        *Next;                  /* Next block in list */
    struct Vertex
        Verts[1];               /* List of vertexes in block */
};

LOCAL struct VertBlock
    *VertList,                  /* List of vertex blocks */
    *LastVert;                  /* Tail of that list */
extern jmp_buf
    ErrorLoc;                   /* Where to go on error */
LOCAL struct Vertex
    *PrevLine,                  /* Previous line in frame */
    *CurrLine,                  /* Current line in frame */
    *NextLine,                  /* Next line in frame */
    *a_ptr, *b_ptr, *c_ptr,     /* Current segs in previous line */
    *d_ptr, *e_ptr, *f_ptr;     /* Current segs in current line */
LOCAL int
    NumLines,                   /* Number of lines in the picture */
    PrevCount,                  /* Size of previous line */
    CurrCount,                  /* Size of current line */
    NextCount,                  /* Size of next line */
    Line,                       /* Current line number in frame */
    a, b, c,                    /* Values of current segments */
    d, e, f;                    /*   in the lines (i.e. *a_ptr, *b_ptr, etc. */
LOCAL struct Active
    *FreeList,                  /* List of available nfree Active objects */
    CurrList,                   /* Current list of active objects */
    *PrevObjPtr,                /* Previous object examined */
    *CurrObjPtr;                /* Current object being examined */

LOCAL void
    Initialize( int ),          /* Initialize the tracer */
    FreeAllVerts( void ),       /* Free up all allocated vertices */
    CreateObj( void ),          /* Create a new object in the line */
    TermObj( void ),            /* Terminate an object on the previous line */
    SplitObj( void ),           /* Split an object on the current line */
    MergeObj( void ),           /* Merge two objects on the current line */
    NextPrev( void ),           /* Advance to next seg on previous line */
    NextCurr( void );           /* Advance to next seg on current line */
LOCAL int
    Advance( void );            /* Advance to next line in frame */
LOCAL struct Active
    *AllocObj( void );          /* Allocate an object */
LOCAL void
    FreeObj( struct Active * ); /* Free an object */

int GetVertexPoints( int NY )
{
    int
        err;

    Initialize( NY );

    do {
        do {
            if( e < a ) {
                CreateObj();
            }
            else if( d > b ) {
                TermObj();
            }
            else {
                if( a < MAX_LEFT && d < MAX_LEFT ) {
                    a_ptr->Next = d_ptr;        /* Connect point A to point D */
                }
                if( Connect8 ) {
                    while( f <= b || e >= c ) {
                        if( f <= b ) {
                            SplitObj();
                        }
                        else {
                            MergeObj();
                        }
                    }
                }
                else {
                    while( f < b || e > c ) {
                        if( f < b ) {
                            SplitObj();
                        }
                            else {
                            MergeObj();
                        }
                    }
                }
                if( e < MAX_LEFT && b < MAX_LEFT ) {
                    e_ptr->Next = b_ptr;        /* Connect point E to point B */
                }

                /* TBD: Is this correct? */
                PrevObjPtr = CurrObjPtr;
                if( CurrObjPtr ) {
                    CurrObjPtr = CurrObjPtr->Next;
                }

                NextPrev();
                NextCurr();
            }
        } while( a < MAX_LEFT || d < MAX_LEFT );
        err = Advance();
    } while( err > 0 );

    FreeAllVerts();

    return (err < 0) ? 0 : 1;
}


LOCAL void Initialize( int NY )
{
    VertList = LastVert = 0;
    PrevLine = CurrLine = NextLine = 0;
    PrevCount = CurrCount = NextCount = 0;
    a_ptr = b_ptr = c_ptr = 0;
    d_ptr = e_ptr = f_ptr = 0;
    Line = 0;
    PrevObjPtr = &CurrList;
    CurrObjPtr = 0;
    NumLines = NY;
    a = d = MAX_LEFT;
    b = e = MAX_RIGHT;
    c = f = MAX_NEXT;
}


LOCAL void NextPrev( void )
{
    if( a < MAX_LEFT ) {
        a_ptr = c_ptr;
        if( a_ptr && (a_ptr < (PrevLine + PrevCount)) ) {
            b_ptr = a_ptr + 1; c_ptr = a_ptr + 2;
            a = a_ptr->X; b = b_ptr->X;
            if( c_ptr < (PrevLine + PrevCount) ) {
                c = c_ptr->X;
            }
            else {
                c = MAX_LEFT;
            }
        }
        else {
            a = MAX_LEFT; b = MAX_RIGHT; c = MAX_NEXT;
        }
    }
}


LOCAL void NextCurr( void )
{
    if( d < MAX_LEFT ) {
        d_ptr = f_ptr;
        if( d_ptr && (d_ptr < (CurrLine + CurrCount)) ) {
            e_ptr = d_ptr + 1; f_ptr = d_ptr + 2;
            d = d_ptr->X; e = e_ptr->X;
            if( f_ptr < (CurrLine + CurrCount) ) {
                f = f_ptr->X;
            }
            else {
                f = MAX_LEFT;
            }
        }
        else {
            d = MAX_LEFT; e = MAX_RIGHT; f = MAX_NEXT;
        }
    }
}


LOCAL void InsertNode( struct Active *Node )
{
    struct Active
        *NewObj;

    NewObj = AllocObj();
    NewObj->Next = Node->Next;
    Node->Next = NewObj;
    NewObj->Forward = NewObj->Back = NewObj->HolePtr = 0;
    NewObj->Start = 0;
}


LOCAL int GetBounds( struct Active *Obj )
{
    struct Vertex
        *Start, *Curr;
    int
        first,
        MinX, MinY, MaxX, MaxY;

    MinX = MinY = 32767;
    MaxX = MaxY = -32767;
    for(        first = 1, Curr = Start = Obj->Start;
                Curr && (first || (Curr != Start));
                Curr = Curr->Next, first = 0    )
    {
        if( Curr->X < MinX )    MinX = Curr->X;
        if( Curr->X > MaxX )    MaxX = Curr->X;
        if( Curr->Y < MinY )    MinX = Curr->Y;
        if( Curr->Y > MaxY )    MaxX = Curr->Y;
    }

    if( !Curr ) return 0;
    Obj->MinX = MinX;
    Obj->MinY = MinY;
    Obj->MaxX = MaxX;
    Obj->MaxY = MaxY;
    return 1;
}


LOCAL void AddHole( struct Active *Hole, struct Active *List )
{
    struct Vertex
        *c_o1, *p_o1, *s_o1,
        *c_o2, *p_o2, *s_o2,
        *t;
    struct Active
        *Curr, *Prev, *Next;
    int
        f_o1, f_o2, found, n;

    if( !TraceHoles ) {
        /* Count vertexes */
        n = CountPoints( Hole->Start );
        FreeVerts( Hole->Start, n );
        FreeObj( Hole );
        return;
    }

    /* Get hole boundaries */
    if( !GetBounds( Hole ) ) {
        /* TBD: Better error handling */
        return;
    }

    /* Check Hole against every hole on the list */
    for( Prev = 0, Curr = List->HolePtr; Curr; Curr = Next ) {
        Next = Curr->HolePtr;

#if 0
        /* Check for overlap */
        /* Why is this commented out? */
        if(     (Hole->MinX > Curr->MaxX) ||
                (Hole->MaxX < Curr->MinX) ||
                (Hole->MinY > (Curr->MinY+1)) ||
                (Hole->MaxY < (Curr->MinY-1))   )
        {
            /* They can't overlap.  Go to the next one */
            Prev = Curr;
            continue;
        }
#endif
        /* Check each vertex for matches */
        found = 0;
        for(    p_o1 = Hole->Start, c_o1 = s_o1 = p_o1->Next, f_o1 = 1;
                f_o1 || (c_o1 != s_o1);
                p_o1 = c_o1, c_o1 = c_o1->Next, f_o1 = 0        )
        {
            for(        p_o2 = Curr->Start, c_o2 = s_o2 = p_o2->Next, f_o2 = 1;
                        f_o2 || (c_o2 != s_o2);
                        p_o2 = c_o2, c_o2 = c_o2->Next, f_o2 = 0        )
            {
                if( c_o1->X != c_o2->X )        continue;
                if( c_o1->Y == (c_o2->Y + 1) ) {
                    /* o1 below o2 */
                    found = 1;
                    if( p_o2->X > p_o1->X ) {
                        p_o2->Next = c_o1;
                        p_o1->Next = c_o2;
                    }
                    else {
                        t = c_o1->Next;
                        c_o1->Next = c_o2->Next;
                        c_o2->Next = t;
                    }
                    break;
                }
                else if( c_o1->Y == (c_o2->Y - 1) ) {
                    /* o1 above o2 */
                    found = 1;
                    if( p_o1->X > p_o2->X ) {
                        p_o1->Next = c_o2;
                        p_o2->Next = c_o1;
                    }
                    else {
                        t = c_o1->Next;
                        c_o1->Next = c_o2->Next;
                        c_o2->Next = t;
                    }
                    break;
                }
            }
            if( found ) break;
        }

        if( found ) {
            /* Merge bounding box */
            if( Curr->MinX < Hole->MinX )       Hole->MinX = Curr->MinX;
            if( Curr->MinY < Hole->MinY )       Hole->MinY = Curr->MinY;
            if( Curr->MaxX > Hole->MaxX )       Hole->MaxX = Curr->MaxX;
            if( Curr->MaxY > Hole->MaxY )       Hole->MaxY = Curr->MaxY;

            /* Remove Curr from the list */
            if( Prev )  Prev->HolePtr = Next;
            else        List->HolePtr = Next;
            FreeObj( Curr );
        }
        else {
            /* Go on to next one */
            Prev = Curr;
        }
    }

    /* Add the hole to the list */
    Hole->HolePtr = List->HolePtr;
    List->HolePtr = Hole;
}


LOCAL void JoinHoles( struct Active *Node, struct Active *HolePtr )
{
    struct Active
        *Next;

    if( Node && HolePtr ) {
        for( ; HolePtr; HolePtr = Next ) {
            Next = HolePtr->HolePtr;
            AddHole( HolePtr, Node );
        }
    }
}


LOCAL void CreateObj( void )
{
    e_ptr->Next = d_ptr;
    InsertNode( PrevObjPtr );
    PrevObjPtr = PrevObjPtr->Next;
    PrevObjPtr->Start = d_ptr;
    NextCurr();
}


LOCAL void TermObj( void )
{
    struct Active
        *Temp;

    a_ptr->Next = b_ptr;
    PrevObjPtr->Next = PrevObjPtr->Next->Next;
    if( CurrObjPtr->Forward || CurrObjPtr->Back ) {
        if( CurrObjPtr->Forward ) {
            CurrObjPtr->Forward->Back = CurrObjPtr->Back;
            Temp = CurrObjPtr->Forward;
        }
        if( CurrObjPtr->Back ) {
            CurrObjPtr->Back->Forward = CurrObjPtr->Forward;
            Temp = CurrObjPtr->Back;
        }
        if( CurrObjPtr->HolePtr ) {
            JoinHoles( Temp, CurrObjPtr->HolePtr );
        }
    }
    else {
        AddObject( CurrObjPtr );
    }
    CurrObjPtr = PrevObjPtr->Next;
    NextPrev();
}


LOCAL void SplitObj( void )
{
    e_ptr->Next = f_ptr;
    InsertNode( CurrObjPtr );
    if( CurrObjPtr->Forward ) {
        CurrObjPtr->Forward->Back = CurrObjPtr->Next;
        CurrObjPtr->Next->Forward = CurrObjPtr->Forward;
    }
    CurrObjPtr->Forward = CurrObjPtr->Next;
    CurrObjPtr->Next->Back = CurrObjPtr;
    PrevObjPtr = CurrObjPtr;
    CurrObjPtr = CurrObjPtr->Next;
    CurrObjPtr->Start = e_ptr;
    NextCurr();
}


LOCAL void MergeObj( void )
{
    int
        FreeIt;
    struct Active
        *Forward, *Back,
        *Curr, *Next;

    c_ptr->Next = b_ptr;
    FreeIt = 1;
    Next = CurrObjPtr->Next;
    Forward = Next->Forward;
    Back = Next->Back;

    /* Delete Next from its forward/back chain */
    if( Forward )       Forward->Back = Back;
    if( Back )          Back->Forward = Forward;

    /* Delete Next from the list */
    CurrObjPtr->Next = Next->Next;

    if( Back == CurrObjPtr ) {
        /* The next object was split from the current object */
        JoinHoles( CurrObjPtr, Next );
        FreeIt = 0;
    }
    else {
        if( Next->HolePtr ) {
            JoinHoles( CurrObjPtr, Next->HolePtr );
        }
#if 0
        /* Append Next's chain to current chain */
        /* TBD: This might be buggy... */
        if( Forward && !CurrObjPtr->Forward ) {
            Forward->Back = CurrObjPtr;
            CurrObjPtr->Forward = Forward;
        }
        if( Back && !CurrObjPtr->Back ) {
            Back->Forward = CurrObjPtr;
            CurrObjPtr->Back = Back;
        }
#else
        /* Merge Next's chain into CurrObjPtr's chain */
        if( Back ) {
            for( Curr = CurrObjPtr; Curr->Back; Curr = Curr->Back ) {
                /* NOTHING */
            }
            Curr->Back = Back;
            Back->Forward = Curr;
        }
        if( Forward ) {
            if( CurrObjPtr->Forward ) {
                for( Curr = Forward; Curr->Forward; Curr = Curr->Forward ) {
                    /* NOTHING */
                }
                Curr->Forward = CurrObjPtr->Forward;
                CurrObjPtr->Forward->Back = Curr;
            }
            CurrObjPtr->Forward = Forward;
            Forward->Back = CurrObjPtr;
        }

#endif
    }

    if( FreeIt ) {
        FreeObj( Next );
    }
    NextPrev();
}


LOCAL int Advance( void )
{
    PrevObjPtr = &CurrList;     CurrObjPtr = PrevObjPtr->Next;

    if( Line > NumLines ) {
        /* All done! */
        return 0;
    }
    else if( Line ) {
        PrevLine = CurrLine;    PrevCount = CurrCount;
        CurrLine = NextLine;    CurrCount = NextCount;
        if( Line < NumLines ) {
            NextCount = ReadLine( &NextLine );
            if( NextCount < 0 ) return -1;
        }
    }
    else {
        PrevLine = 0;   PrevCount = 0;
        CurrCount = ReadLine( &CurrLine );
        NextCount = ReadLine( &NextLine );
        if( CurrCount < 0 )     return -1;
        if( NextCount < 0 )     return -1;
    }
    Line++;

    if( PrevCount == 0 ) {
        a = MAX_LEFT;   b = MAX_RIGHT;  c = MAX_NEXT;
    }
    else if( PrevLine ){
        a_ptr = PrevLine;       b_ptr = a_ptr + 1;      c_ptr = a_ptr + 2;
        a = a_ptr->X;           b = b_ptr->X;
        if( c_ptr < (PrevLine + PrevCount) ) {
            c = c_ptr->X;
        }
        else {
            c = MAX_LEFT;
        }
    }
    else {
        a = MAX_LEFT;   b = MAX_RIGHT;  c = MAX_NEXT;
    }

    if( CurrCount == 0 ) {
        d = MAX_LEFT;   e = MAX_RIGHT;  f = MAX_NEXT;
    }
    else {
        d_ptr = CurrLine;       e_ptr = d_ptr + 1;      f_ptr = d_ptr + 2;
        d = d_ptr->X;           e = e_ptr->X;
        if( f_ptr < (CurrLine + CurrCount) ) {
            f = f_ptr->X;
        }
        else {
            f = MAX_LEFT;
        }
    }

    return 1;
}


LOCAL struct Active *AllocObj( void )
{
    struct Active
        *Res;

    if( FreeList ) {
        Res = FreeList;
        FreeList = FreeList->Next;
    }
    else {
        Res = nalloc( sizeof( struct Active ) );
    }
    if( !Res ) {
        Error( "AllocObj Failed", "OK" );
        longjmp( ErrorLoc, 1 );
    }
    return Res;
}


void FreeObj( struct Active *Obj )
{
    Obj->Next = FreeList;
    FreeList = Obj;
}

struct Vertex *AllocVerts( int N )
{
    struct VertBlock
        *Curr,
        *Res;

    Res = nalloc( sizeof(struct VertBlock) + (N-1) * sizeof(struct Vertex) );
    if( !Res ) {
        return 0;
    }
    Res->NumVerts = N;
    Res->NumFree = 0;

#if 0
    /* Find place to insert in list */
    for( Curr = VertList; Curr; Curr = Curr->Next ) {
        if( Curr->Verts > Res->Verts )  break;
    }

    /* Insert it before Curr */
    if( Curr ) {
        Res->Prev = Curr->Prev;
        Res->Next = Curr;
        if( Curr->Prev )        Curr->Prev->Next = Res;
        else                    VertList = Res;
        Curr->Prev = Res;
    }
    else if( LastVert ) {
        Res->Prev = LastVert;
        Res->Next = 0;
        LastVert->Next = Res;
        LastVert = Res;
    }
    else {
        Res->Prev = Res->Next = 0;
        VertList = LastVert = Res;
    }
#else

    Res->Next = VertList;
    VertList = Res;

#endif

    return Res->Verts;
}


LOCAL void FreeAllVerts( void )
{
    struct VertBlock
        *Curr, *Next;

    for( Curr = VertList; Curr; Curr = Next ) {
        Next = Curr->Next;
        nfree( Curr );
    }
    VertList = 0;
}


void FreeVerts( struct Vertex *L, int N )
{
#if 0
    int
        i;
    struct VertBlock
        *Curr, *Next;

    Curr = VertList;

    for( i = 0; i < N; i++, L = L->Next ) {
        /* Seek forward in the list */
        while( L > (Curr->Verts + Curr->NumVerts) ) {
            Curr = Curr->Next;
            if( !Curr ) {
                Error( "Bad nfree; L > all", "OK" );
                longjmp( ErrorLoc, 1 );
            }
        }

        /* Seek backward in the list */
        while( L < Curr->Verts ) {
            Curr = Curr->Prev;
            if( !Curr ) {
                Error( "Bad nfree; L < all", "OK" );
                longjmp( ErrorLoc, 1 );
            }
        }

        Curr->NumFree++;

        if( Curr->NumFree == Curr->NumVerts ) {
            /* Aha!  Actually nfree the VertBlock */
            if( Curr->Prev )    Curr->Prev->Next = Curr->Next;
            else                VertList = Curr->Next;
            if( Curr->Next )    Curr->Next->Prev = Curr->Prev;
            else                LastVert = Curr->Prev;
            Next = Curr->Next;
            nfree( Curr );

            if( Next )  Curr = Next;
            else        Curr = VertList;
        }
    }
#endif
}

/*** EOF trace.c ***/
