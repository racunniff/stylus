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
        *       linetrace.c - extract in a single pass all of the       *
        *       thin line-like structures from a raster.                *
        *                                                               *
        *       Ross Cunniff                                            *
        *       Stylus, Inc.                                            *
        *       August 15, 1992                                         *
        *                                                               *
        \***************************************************************/

#include "globals.h"

#define MAXADJ          4       /* Number of neighbors a node could have */
#define NALLOC          16      /* Number of nodes to allocate at a time */

/* Structure of a node in a line segment list */
struct LineNode {
    struct LineNode
        *Next,                  /* Next node in a list */
        *Adjacent[MAXADJ];      /* Neighbors of this node */
    unsigned short
        X, Y;                   /* Position of this node */
    unsigned char
        Color,                  /* Color of the line */
        Singlet,                /* If it's a single-pixel-wide */
        Count;                  /* Number of active connections */
};      /* 26 bytes */

/* A block of nodes to be allocated */
struct LineNodeBlock {
    struct LineNodeBlock
        *Next;
    struct LineNode
        LineNodes[NALLOC];
};


/* Forward declarations for utility functions */
static struct LineNode *NewLineNode( int X, int Y, int Color );
static void LinkLineNodes( struct LineNode *A, struct LineNode *B );
static void BreakLineNodes( struct LineNode *A, struct LineNode *B );
static struct LineNode *Advance( struct LineNode *N );
static int Split( struct LineNode *Which, struct LineNode *Where );
void StartTrace( void );
void StartLine( void );
int BeginRun( int X, int Y, int Color );
int EndRun( int X, int Y );
int EndLine( void );
int EndTrace( void );
void CleanUpTrace( void );

/* Static module variables */
static struct LineNode
    *FinalList,         /* Full list of nodes */
    *FinalTail,         /* End of list */
    *PrevList,          /* List of previously active nodes */
    *LineNodeList,              /* List of currently active nodes */
    *LineNodeTail,              /* Tail of currently active nodes */
    *LineNodesFree;             /* Free list for node allocation/deallocation */
static struct LineNodeBlock
    *AllocList;

extern unsigned char
    *CurrRast;

void LineTrace( int w, int h, int bg )
{
    int
        i, j, l;
    unsigned char
        *Curr;

    Connect8 = 1;

    StartTrace();
    for( i = 0; i < h; i++ ) {
        if( !GetThin( 1 ) )     goto Error;
        Curr = CurrRast;

        StartLine();
        l = bg;
        for( j = 0; j < w; j++ ) {
            if( Curr[j] != l ) {
                if( Curr[j] == bg ) {
                    /* On-to-off transition */
                    if( !EndRun( j-1, i ) )                     goto Error;
                }
                else if( l == bg ) {
                    /* Off-to-on transition */
                    if( !BeginRun( j, i, Curr[j] ) )            goto Error;
                }
                else {
                    /* On-to-on transition */
                    if( !EndRun( j-1, i ) )                     goto Error;
                    if( !BeginRun( j, i, Curr[j] ) )            goto Error;
                }
                l = Curr[j];
            }
        }
        if( l != bg ) {
            /* On-to-off transition */
            if( !EndRun( j-1, i ) )                             goto Error;
        }

        if( !EndLine() )                                        goto Error;
    }
    (void)EndTrace();

Error :
    CleanUpTrace();
}


void StartTrace( void )
{
    FinalList = FinalTail = PrevList = 0;
    LineNodeList = LineNodeTail = LineNodesFree = 0;
    AllocList = 0;
}


void StartLine( void )
{
    PrevList = LineNodeList;
    if( FinalTail ) {
        FinalTail->Next = PrevList;
    }
    else {
        FinalList = PrevList;
    }
    if( LineNodeTail ) {
        FinalTail = LineNodeTail;
    }
    LineNodeList = LineNodeTail = 0;
}


int BeginRun( int X, int Y, int Color )
{
    struct LineNode
        *Curr;

    Curr = NewLineNode( X, Y, Color );
    if( !Curr ) return 0;
    if( LineNodeTail ) {
        LineNodeTail->Next = Curr;
    }
    else {
        LineNodeList = Curr;
    }
    LineNodeTail = Curr;
    return 1;
}


int EndRun( int X, int Y )
{
    struct LineNode
        *Curr;

    if( !LineNodeTail ) return 0;
    if( LineNodeTail->X == X ) {
        LineNodeTail->Singlet = 1;
    }
    else {
        Curr = NewLineNode( X, Y, LineNodeTail->Color );
        if( !Curr )     return 0;
        LinkLineNodes( LineNodeTail, Curr );
        LineNodeTail->Next = Curr;
        LineNodeTail = Curr;
    }
    return 1;
}


int EndLine( void )
{
    struct LineNode
        *Prev, *NPrev,          /* LineNode on previous line */
        *Curr, *NCurr;          /* LineNode on current line */
    int
        PX1, PX2,
        CX1, CX2;

    Prev = PrevList;
    Curr = LineNodeList;

    while( Prev && Curr ) {
        PX1 = Prev->X;
        if( Prev->Singlet )     PX2 = PX1;
        else                    PX2 = Prev->Next->X;

        CX1 = Curr->X;
        if( Curr->Singlet )     CX2 = CX1;
        else                    CX2 = Curr->Next->X;

        /* Skip non-matching segments */
        while( Prev && Curr && (Prev->Color != Curr->Color) ) {
            if( PX2 == CX2 ) {
                /* See if we have the following situation:
                 *      xxyy
                 *      yyxx
                 */
                NPrev = Advance( Prev );
                NCurr = Advance( Curr );

                if( !NPrev ) {
                    Curr = NCurr;
                }
                else if( !NCurr ) {
                    Prev = NPrev;
                }
                else if(        (NPrev->Color == Curr->Color) &&
                                (NCurr->Color == Prev->Color)   )
                {
                    /* Link the upper left with the lower right and */
                    /* let the processing below handle the rest */
                    if( Prev->Singlet ) {
                        LinkLineNodes( Prev, NCurr );
                    }
                    else {
                        LinkLineNodes( Prev->Next, NCurr );
                    }
                    Prev = NPrev;
                }
                else if( NPrev->Color == Curr->Color ) {
                    Prev = NPrev;
                }
                else if( Prev->Color == NCurr->Color ) {
                    Curr = NCurr;
                }
                else {
                    Prev = NPrev;
                    Curr = NCurr;
                }
            }
            else if( (PX1 < CX1) || (PX2 < CX2) ) {
                Prev = Advance( Prev );
            }
            else {
                Curr = Advance( Curr );
            }

            if( Prev ) {
                PX1 = Prev->X;
                if( Prev->Singlet )     PX2 = PX1;
                else                    PX2 = Prev->Next->X;
            }
 
            if( Curr ) {
                CX1 = Curr->X;
                if( Curr->Singlet )     CX2 = CX1;
                else                    CX2 = Curr->Next->X;
            }
        }
        if( !Prev || !Curr )    break;

        /* Various situations Prev and Curr can be in:
         *      ***             1. Prev completely before Curr
         *          ***
         *
         *      ***             2. Prev JUST before Curr
         *         ***
         *
         *      ***             2. Prev overlaps Curr by 1 pixel
         *        ***
         *
         *        ***           3. Prev overlaps Curr by 1 pixel
         *      ***
         *
         *         ***          3. Prev JUST after Curr
         *      ***
         *
         *          ***         4. Prev completely after Curr
         *      ***
         *
         *       *              5. Singlet Prev overlapped by Curr
         *      ***
         *
         *      ***             6. Prev overlaps singlet Curr
         *       *
         */
        if( PX2 < (CX1-1) ) {
            /* Case 1: Prev completely before Curr */
            Prev = Advance( Prev );
        }
        else if( (PX2 == (CX1-1)) || (PX2 == CX1) ) {
            /* Case 2: Prev touches Curr - Connect Prev to Curr */
            if( Prev->Singlet ) {
                LinkLineNodes( Prev, Curr );
            }
            else {
                LinkLineNodes( Prev->Next, Curr );
            }
            Prev = Advance( Prev );
        }
        else if( (PX1 == (CX2+1)) || (PX1 == CX2) ) {
            /* Case 3: Prev touches Curr - Connect Prev to Curr */
            if( Curr->Singlet ) {
                LinkLineNodes( Prev, Curr );
            }
            else {
                LinkLineNodes( Prev, Curr->Next );
            }
            Curr = Advance( Curr );
        }
        else if( PX1 > (CX2+1) ) {
            /* Case 4: Prev completely after Curr - advance Curr */
            Curr = Advance( Curr );
        }
        else if( Prev->Singlet ) {
            /* Case 5: Singlet Prev overlapped by Curr */
            /* Break the Curr segment */
            if( !Split( Curr, Prev ) )  return 0;
            Curr = Advance( Curr );
            Prev = Advance( Prev );
        }
        else if( Curr->Singlet ) {
            /* Case 6: Singlet Curr overlapped by Prev - break Prev */
            if( !Split( Prev, Curr ) )  return 0;
            Curr = Advance( Curr );
            Prev = Advance( Prev );
        }
        else {
            /* This really shouldn't happen if the picture really is thin; */
            /* however, robust software doesn't drop bits on the floor :-) */
            if( (PX1 < CX1) || (PX2 < CX2) ) {
                Prev = Advance( Prev );
            }
            else {
                Curr = Advance( Curr );
            }
        }
    }
    return 1;
}

/* Proceed to the next run of pixels */
static struct LineNode *Advance( struct LineNode *N )
{
    if( N->Singlet )    return N->Next;
    else                return N->Next->Next;
}

/* Split a run of pixels into two runs */
static int Split( struct LineNode *Which, struct LineNode *Where )
{
    struct LineNode
        *New1, *New2;

    /* Create the two new nodes */
    New1 = NewLineNode( Where->X, Which->Y, Which->Color );
    if( !New1 ) return 0;
    if( Which->Next->X  == (Where->X + 1) ) {
        New2 = 0;
        Which->Next->Singlet = 1;
    }
    else {
        New2 = NewLineNode( Where->X + 1, Which->Y, Which->Color );
        if( !New2 )     return 0;
    }

    /* Separate this row */
    BreakLineNodes( Which, Which->Next );

    /* Splice the new nodes into the row */
    LinkLineNodes( Which, New1 );
    if( New2 ) {
        LinkLineNodes( New1, New2 );
        LinkLineNodes( New2, Which->Next );
    }
    else {
        LinkLineNodes( New1, Which->Next );
    }

    /* Splice them into the list */
    if( New2 ) {
        New2->Next = Which->Next;
        New1->Next = New2;
        Which->Next = New1;
    }
    else {
        New1->Next = Which->Next;
        Which->Next = New1;
    }

    /* Join the Where node with the New1 node */
    LinkLineNodes( New1, Where );
    return 1;
}

/* Trace out all of the node structures */
int EndTrace( void )
{
    struct LineNode
        *Prev, *Curr, *Next, *First;
    int
        Done, i;

    /* Make sure the previous scan line is attached to the FinalList */
    StartLine();

    do {
        Curr = FinalList;
        Prev = 0;
        First = 0;
        Done = 0;

        /* Find a node that has connections */
        /* Also, preferentially select nodes with Counts other */
        /* than 2.  This is to avoid starting a line in the */
        /* middle. */
        while( !Done ) {
            if( !Curr ) {
                Done = 1;
            }
            else if( Curr->Count == 0 ) {
                if( Prev ) {
                    Prev->Next = Curr->Next;
                }
                else {
                    FinalList = Curr->Next;
                }
                Curr = Curr->Next;
            }
            else if( Curr->Count == 2 ) {
                if( !First ) {
                    First = Curr;
                }
                Prev = Curr;
                Curr = Curr->Next;
            }
            else {
                Done = 1;
            }
        }

        if( !Curr && First ) {
            /* Can't find a count other than 2.  So use the first */
            /* object with a Count of 2. */
            Curr = First;
        }

        if( Curr ) {
            Done = 0;
            (void)PrimMod.Begin( Curr->Color, 0, 1.0 );
            BeginPoly();
            for( /* NO INIT */; Curr; Curr = Next ) {
                if( Connect8 )  AddPoint( Curr->X, Curr->Y );
                else            AddPoint( 2*Curr->X, Curr->Y );
                Next = 0;
                for( i = 0; i < MAXADJ; i++ ) {
                    if( Curr->Adjacent[i] ) {
                        Next = Curr->Adjacent[i];
                        Curr->Adjacent[i] = 0;
                        Curr->Count--;
                        break;
                    }
                }
                if( Next ) {
                    for( i = 0; i < MAXADJ; i++ ) {
                        if( Next->Adjacent[i] == Curr ) {
                            Next->Adjacent[i] = 0;
                            Next->Count--;
                            break;
                        }
                    }
                }
            }
            EndPoly( 0 );
            (void)PrimMod.End();
        }
        else {
            Done = 1;
        }
    } while( !Done );
    return 1;
}

void CleanUpTrace( void )
{
    struct LineNodeBlock
        *NextBlock;

    /* Free all of the nodes */
    for( /* NO INIT */; AllocList; AllocList = NextBlock ) {
        NextBlock = AllocList->Next;
        nfree( AllocList );
    }
}

/* Allocate a new LineNode structure and initialize it */
static struct LineNode *NewLineNode( int X, int Y, int Color )
{
    struct LineNode
        *Res;
    struct LineNodeBlock
        *Alloc;
    int
        i;

    if( LineNodesFree ) {
        Res = LineNodesFree;
        LineNodesFree = LineNodesFree->Next;
    }
    else {
        Alloc = nalloc( sizeof(struct LineNodeBlock) );
        if( !Alloc )    return 0;
        LineNodesFree = Alloc->LineNodes + 1;
        for( i = 1; i < (NALLOC-1); i++ ) {
            Alloc->LineNodes[i].Next = Alloc->LineNodes + i + 1;
        }
        Alloc->LineNodes[i].Next = 0;
        Alloc->Next = AllocList;
        AllocList = Alloc;
        Res = Alloc->LineNodes;
    }
    Res->Color = Color;
    Res->Singlet = 0;
    Res->Count = 0;
    Res->X = X;
    Res->Y = Y;
    Res->Next = 0;
    for( i = 0; i < MAXADJ; i++ ) {
        Res->Adjacent[i] = 0;
    }
    return Res;
}

/* Link up two nodes with both forward and backward pointers */
static void LinkLineNodes( struct LineNode *A, struct LineNode *B )
{
    int
        i;

    for( i = 0; i < MAXADJ; i++ ) {
        if( !A->Adjacent[i] ) {
            A->Adjacent[i] = B;
            break;
        }
    }
    for( i = 0; i < MAXADJ; i++ ) {
        if( !B->Adjacent[i] ) {
            B->Adjacent[i] = A;
            break;
        }
    }
    A->Count++;
    B->Count++;
}

/* Break up two linked nodes */
static void BreakLineNodes( struct LineNode *A, struct LineNode *B )
{
    int
        i;

    for( i = 0; i < MAXADJ; i++ ) {
        if( A->Adjacent[i] == B ) {
            A->Adjacent[i] = 0;
            break;
        }
    }
    for( i = 0; i < MAXADJ; i++ ) {
        if( B->Adjacent[i] == A ) {
            B->Adjacent[i] = 0;
            break;
        }
    }
    A->Count--;
    B->Count--;
}

/*** EOF linetrace.c ***/
