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

#ifndef M_PI
#       define  M_PI    3.141592653589
#endif

#ifndef MAXFLOAT
#       define  MAXFLOAT        1e20
#endif

/* Maximum delta for parallel lines, degrees */
#define MAXPAR  ((20.0 * M_PI) / 180.0)

/* Fudge factor for comparing two floats for equality */
#define FUDGE   0.1

/* Fudge factor for line weight divergence */
/* This will allow for angles as tight as 60 degrees. */
#define GAMMA   2.5

static struct PolyHole
    *PolyHead,
    *PolyTail;
static float
    BranchWidth,
    *Branch;
static int
    NumBranch,
    MaxBranch;
static jmp_buf
    ErrorLoc;

/* Calculate the perimeter of a polygon */
static float PolyPerimeter( float *Poly, int NumPts )
{
    int
        i;
    float
        dx, dy,
        Res;

    NumPts = 2*NumPts - 2;

    /* Get length of last line segment */
    dx = Poly[0] - Poly[NumPts];
    dy = Poly[1] - Poly[NumPts+1];
    Res = sqrtf( dx*dx + dy*dy );

    /* Add lengths of other line segments */
    for( i = 0; i < NumPts; i += 2 ) {
        dx = Poly[i+2] - Poly[i];
        dy = Poly[i+3] - Poly[i+1];
        Res += sqrtf( dx*dx + dy*dy );
    }

    /* All done! */
    return Res;
}

/* Calculate the area of a polygon (non self-intersecting) */
static float PolyArea( float *Poly, int NumPts )
{
    int
        i;
    float
        Res;

    Res = 0;
    NumPts = 2*NumPts - 2;
    for( i = 0; i < NumPts; i += 2 ) {
        Res += Poly[i]*Poly[i+3] - Poly[i+2]*Poly[i+1];
    }
    Res += Poly[NumPts]*Poly[1] - Poly[0]*Poly[NumPts+1];
    if( Res < 0 )       Res = -Res;
    return Res/2;
}

/* Add a point to a branch */
static void AddToBranch( float X, float Y )
{
    if( NumBranch >= MaxBranch ) {
        if( MaxBranch ) {
            MaxBranch *= 2;
            Branch = nrealloc( Branch, MaxBranch * 2 * sizeof(float) );
        }
        else {
            MaxBranch = 16;
            Branch = nalloc( MaxBranch * 2 * sizeof(float) );
        }
        if( !Branch ) {
            Error( "Centerline: out of memory", "OK" );
            longjmp( ErrorLoc, 1 );
        }
    }

    if( !NumBranch                      ||
        (Branch[2*NumBranch-2] != X)    ||
        (Branch[2*NumBranch-1] !=Y )    )
    {
        Branch[2*NumBranch] = X;
        Branch[2*NumBranch+1] = Y;
        NumBranch++;
    }
}


/* Trace the centerline of a branch.  Stop when the branch diverges enough */
/* from parallel, or when no more points can be found. */

static void Centerline( float *Poly, int NPoints,       /* The polygon */
                        int StartA, int StartB,         /* Where to start */
                        int *EndA, int *EndB,           /* Return last point */
                        float *EndTA, float *EndTB )    /* Return last dist */
{
    float
        Width,                  /* Width of the line */
        PAX, PAY, PBX, PBY,     /* Vertex coords of PA and PB */
        PCX, PCY, PDX, PDY,     /* Vertex coords of PC and PD */
        TA, TB, TC, TD,                 /* Current parametric coord of points */
        AInc, BInc,             /* Increment amounts on (PC-PA) and (PD-PB) */
        AX, AY, BX, BY,         /* Current points on polygon */
        CX, CY, DX, DY,         /* Next points on polygon */
        DelX, DelY,             /* Intermediate results */
        D0, D1, D2, D3;         /* See diagram below for defs */
    int
        IncA, IncB,             /* Increment A? Increment B? */
        RealA, RealB,           /* REAL current vertex number */
        RealC, RealD,           /* REAL current vertex number */
        CurrA, CurrB,           /* Current PA & PB vertex numbers */
        CurrC, CurrD;           /* Current PC & PD vertex numbers */

    /* Geometry of the local neighborhood:
     *
     *  PA   A    C    PC
     *  +----+----+----+-->     D1 = |AD|, D2 = |BC|, D3 = |CD|, D0= |AB|
     *       |\  /|
     *       | \/ |
     *       | /\ |
     *       |/  \|
     *  +----+----+----+-->
     *  PB   B    D    PD
     */

    NumBranch = 0;

    NPoints *= 2;

    /* Initialize up vertex numbers */
    CurrA = StartA*2;
    CurrB = StartB*2;
    CurrC = (CurrA + 2) % NPoints;
    CurrD = (CurrB + NPoints - 2) % NPoints;

    /* Initialize up vertex coords */
    PAX = Poly[CurrA]; PAY = Poly[CurrA+1];
    PBX = Poly[CurrB]; PBY = Poly[CurrB+1];
    PCX = Poly[CurrC]; PCY = Poly[CurrC+1];
    PDX = Poly[CurrD]; PDY = Poly[CurrD+1];

    /* Initial line width */
    DelX = PBX - PAX; DelY = PBY - PAY;
    Width = sqrtf(DelX*DelX+DelY*DelY);
    if( Width <= FUDGE )        Width = 1.0;
    BranchWidth = Width;
    D0 = Width;
    Width *= GAMMA;

    /* Initialize parametric increments */
    DelX = PCX - PAX; DelY = PCY - PAY;
    D1 = sqrtf(DelX*DelX+DelY*DelY);
    if( D1 < 1.0 )      AInc = 1.0;
    else                AInc = 1.0 / (int)D1;

    DelX = PDX - PBX; DelY = PDY - PBY;
    D1 = sqrtf(DelX*DelX+DelY*DelY);
    if( D1 < 1.0 )      BInc = 1.0;
    else                BInc = 1.0 / (int)D1;

    /* Initialize parametric and derived coords */
    AX = PAX;   AY = PAY;
    BX = PBX;   BY = PBY;

    TC = AInc;
    CX = PAX + (PCX-PAX)*TC;    CY = PAY + (PCY-PAY)*TC;

    TD = BInc;
    DX = PBX + (PDX-PBX)*TD;    DY = PBY + (PDY-PBY)*TD;

    *EndA = CurrA/2;    *EndB = CurrB/2;
    *EndTA = TA = 0.0;  *EndTB = TB = 0.0;

    /* Main centerline loop */
    RealA = CurrA;      RealB = CurrB;
    RealC = CurrC;      RealD = CurrD;
    while(      (RealA != StartB) && (RealB != StartA) &&
                (RealC != RealB)  && (RealD != RealA)  &&
                (RealA != RealB)  && (D0 <= Width) )
    {
        AddToBranch( (AX+BX)/2, (AY+BY)/2 );
        *EndA = RealA/2;        *EndTA = TA;
        *EndB = RealB/2;        *EndTB = TB;
        RealA = CurrA;  RealB = CurrB;
        RealC = CurrC;  RealD = CurrD;

        IncA = IncB = 0;
        DelX = AX - DX; DelY = AY - DY;
        D1 = sqrtf( DelX*DelX + DelY*DelY );
        DelX = BX - CX; DelY = BY - CY;
        D2 = sqrtf( DelX*DelX + DelY*DelY );
        DelX = CX - DX; DelY = CY - DY;
        D3 = sqrtf( DelX*DelX + DelY*DelY );

        if( fabs(D1-D2) < FUDGE ) {
            /* Diagonal is equal; advance both A and B */
            IncA = IncB = 1;
        }
        else {
            if( D1 < D2 ) {
                if( D1 < D3 ) {
                    IncB = 1;
                }
                else {
                    IncA = IncB = 1;
                }
            }
            else {
                if( D2 < D3 ) {
                    IncA = 1;
                }
                else {
                    IncA = IncB = 1;
                }
            }
        }

        /* Figure out new baseline size */
        if( IncA && IncB ) {
            D0 = D3;
        }
        else if( IncA ) {
            D0 = D2;
        }
        else {
            D0 = D1;
        }

        /* Increment, if necessary */
        if( IncA ) {
            AX = CX; AY = CY; TA = TC;
            TC += AInc;
            if( TC < 1.0 ) {
                CX = PAX + TC*(PCX-PAX);
                CY = PAY + TC*(PCY-PAY);
            }
            else {
                CurrA = CurrC;
                CurrC = (CurrA + 2) % NPoints;
                CX = PAX = PCX;         CY = PAY = PCY;
                PCX = Poly[CurrC];      PCY = Poly[CurrC+1];
                /* Initialize increments */
                DelX = PCX - PAX;       DelY = PCY - PAY;
                D1 = sqrtf( DelX*DelX + DelY*DelY );
                if( D1 < 1.0 )          AInc = 1.0;
                else                    AInc = 1.0 / (int)D1;
                TC = 0.0;
            }
        }

        if( IncB ) {
            BX = DX; BY = DY; TB = TD;
            TD += BInc;
            if( TD < 1.0 ) {
                DX = PBX + TD*(PDX-PBX);
                DY = PBY + TD*(PDY-PBY);
            }
            else {
                CurrB = CurrD;
                CurrD = (CurrB + NPoints - 2) % NPoints;
                DX = PBX = PDX;         DY = PBY = PDY;
                PDX = Poly[CurrD];      PDY = Poly[CurrD+1];
                /* Initialize increments */
                DelX = PDX - PBX;       DelY = PDY - PBY;
                D1 = sqrtf( DelX*DelX + DelY*DelY );
                if( D1 < 1.0 )          BInc = 1.0;
                else                    BInc = 1.0 / (int)D1;
                TD = 0.0;
            }
        }
    }

    if( D0 <= Width ) {
        *EndA = RealA/2;        *EndTA = TA;
        *EndB = RealB/2;        *EndTB = TB;
        AddToBranch( (AX+BX)/2, (AY+BY)/2 );
    }
}


/* Split a polygon into two subpolygons at the given split points; */
/* put the holes into the proper polygons. */
static void SplitPoly(  struct PolyHole *Poly,
                        int *A, int *B, float TA, float TB )
{
}


/* Merge a polygon and a hole into one polygon at the given points */
static void MergePolys( struct PolyHole *PolyA, struct PolyHole *PolyB,
                        int *A, int *B, float TA, float TB )
{
    float
        px, py,
        x, y,
        *Poly,
        *NewPoly;
    int
        i, ni, first,
        NumPoly,
        NewNum;

    NewNum = PolyA->NumPoly + PolyB->NumPoly + 4;
    NewPoly = nalloc( 2 * NewNum * sizeof( float ) );
    if( !NewPoly ) {
        Error( "Centerline: out of memory", "OK" );
        longjmp( ErrorLoc, 1 );
    }

    /* First, do the polygon... */
    NumPoly = PolyA->NumPoly;
    Poly = PolyA->Poly;
    i = *A;
    ni = (i + 1) % NumPoly;
    NewPoly[0] = px = (1.0 - TA)*Poly[2*i  ] + TA*Poly[2*ni  ];
    NewPoly[1] = py = (1.0 - TA)*Poly[2*i+1] + TA*Poly[2*ni+1];
    NewNum = 1;
    for( i = ni, first = 1; first || (i != ni); i = (i + 1) % NumPoly ) {
        first = 0;
        x = Poly[2*i]; y = Poly[2*i+1];
        if( (x != px) || (y != py) ) {
            NewPoly[2*NewNum  ] = x;
            NewPoly[2*NewNum+1] = y;
            NewNum++;
        }
        px = x;         py = y;
    }
    ni = *A;
    x = (1.0 - TA)*Poly[2*ni  ] + TA*Poly[2*i  ];
    y = (1.0 - TA)*Poly[2*ni+1] + TA*Poly[2*i+1];
    if( (x != px) || (y != py) ) {
        NewPoly[2*NewNum  ] = x;
        NewPoly[2*NewNum+1] = y;
        NewNum++;
    }

    /* Now, add the hole... */
    NumPoly = PolyB->NumPoly;
    Poly = PolyB->Poly;
    i = *B;
    ni = (i + 1) % NumPoly;
    NewPoly[2*NewNum  ] = px = (1.0 - TB)*Poly[2*i  ] + TB*Poly[2*ni  ];
    NewPoly[2*NewNum+1] = py = (1.0 - TB)*Poly[2*i+1] + TB*Poly[2*ni+1];
    NewNum++;
    for( i = ni, first = 1; first || (i != ni); i = (i + 1) % NumPoly ) {
        first = 0;
        x = Poly[2*i]; y = Poly[2*i+1];
        if( (x != px) || (y != py) ) {
            NewPoly[2*NewNum  ] = x;
            NewPoly[2*NewNum+1] = y;
            NewNum++;
        }
        px = x;         py = y;
    }
    ni = *B;
    x = (1.0 - TB)*Poly[2*ni  ] + TB*Poly[2*i  ];
    y = (1.0 - TB)*Poly[2*ni+1] + TB*Poly[2*i+1];
    if( (x != px) || (y != py) ) {
        NewPoly[2*NewNum  ] = x;
        NewPoly[2*NewNum+1] = y;
        NewNum++;
    }

    /* OK, now rearrange the polygon list... */
    nfree( PolyA->Poly );
    nfree( PolyB->Poly );
    PolyA->Poly = NewPoly;
    PolyA->NumPoly = NewNum;
    if( PolyB->Prev )   PolyB->Prev->Next = PolyB->Next;
    else                PolyHead = PolyB->Next;
    if( PolyB->Next )   PolyB->Next->Prev = PolyB->Prev;
    else                PolyTail = PolyB->Prev;

    *A = 0;
    *B = NewNum - 1;

    nfree( PolyB );
}

/* Search the polygon and its holes for a branch.  If a branch cannot */
/* be found, see if one can be created.  If one cannot be created, then */
/* punt. */
static int FindBranch( int *A, int *B, struct PolyHole **Res )
{
    float
        ix, iy,                 /* Start of current segment */
        jx, jy,                 /* Start of opposing segment */
        nix, niy,               /* End of current segment */
        njx, njy,               /* End of opposing segment */
        d1, d2, d3,             /* Intermediates */
        Best,                   /* Closest apar */
        sina, cosa,             /* Angle of current segment */
        x1, y1, x2,             /* Rotated current segment */
        tx1, ty1, tx2, ty2,     /* Rotated next segment */
        SplitA, SplitB,         /* Percent of lines to split... */
        Area,                   /* Area of the whole figure */
        Perimeter,              /* Perimeter of whole figure */
        Thick;                  /* Average thickness of polygon */
    int
        Found,
        IsBranch,
        BestIsBranch,
        BestI, BestJ,
        StartB, EndB,
        GoBack,
        i, ni,
        j, nj;
    struct PolyHole
        *PolyA, *PolyB,
        *BestA, *BestB;

    /* Calculate statistics */
    Area = 0.0;
    Perimeter = 0.0;
    for( PolyA = PolyHead; PolyA; PolyA = PolyA->Next ) {
        if( PolyA->IsHole ) {
            Area -= PolyArea( PolyA->Poly, PolyA->NumPoly );
        }
        else {
            Area += PolyArea( PolyA->Poly, PolyA->NumPoly );
        }
        Perimeter += PolyPerimeter( PolyA->Poly, PolyA->NumPoly );
    }

    /* See if no distance...  */
    if( !Perimeter )    return 0;

    /* Calculate 'average' thickness */
    Thick = 1.0 + 2*Area / Perimeter;
    Thick = GAMMA*Thick*Thick;

    Found = 0;
    Best = MAXFLOAT;
    BestIsBranch = 0;
    BestA = BestB = 0;

    /* Find closest apars */
    for( PolyA = PolyHead; PolyA; PolyA = PolyA->Next ) {
        for( i = 0; i < PolyA->NumPoly; i++ ) {
            /* Get coordinates of segment */
            ni = (i + 1) % PolyA->NumPoly;
            ix = PolyA->Poly[2*i]; iy = PolyA->Poly[2*i+1];
            nix = PolyA->Poly[2*ni]; niy = PolyA->Poly[2*ni+1];
            if( (nix == ix) && (niy == iy) ) {
                /* Oops - zero length vector. */
                continue;
            }

            /* Get the de-rotation angle */
            d1 = nix - ix;      d2 = niy - iy;
            d3 = sqrtf( d1*d1 + d2*d2 );
            sina = -d2 / d3;    cosa = d1 / d3;

            /* Get rotated segment */
            x1 = ix * cosa - iy * sina; y1 = ix * sina + iy * cosa;
            x2 = nix * cosa - niy * sina;

            for( PolyB = PolyA; PolyB; PolyB = PolyB->Next ) {
                if( (PolyA != PolyB) && !PolyB->IsHole ) {
                    /* Can't have apars between two objects. */
                    break;
                }

                if( PolyA == PolyB ) {
                    IsBranch = 1;
                    StartB = (i + PolyA->NumPoly - 1) % PolyA->NumPoly;
                    EndB = i;
                    GoBack = 1;
                }
                else {
                    IsBranch = 0;
                    StartB = PolyB->NumPoly - 1;
                    EndB = 0;
                    GoBack = 0;
                }

                for( j = StartB; j != EndB; j = nj ) {
                    if( GoBack ) {
                        nj = (j + PolyB->NumPoly - 1) % PolyB->NumPoly;
                        jx = PolyB->Poly[2*j]; jy = PolyB->Poly[2*j+1];
                        njx = PolyB->Poly[2*nj]; njy = PolyB->Poly[2*nj+1];
                    }
                    else {
                        nj = (j + 1) % PolyB->NumPoly;
                        jx = PolyB->Poly[2*nj]; jy = PolyB->Poly[2*nj+1];
                        njx = PolyB->Poly[2*j]; njy = PolyB->Poly[2*j+1];
                    }

                    d1 = jx - ix;       d2 = jy - iy;

                    /* See if it's still a branch */
                    if( (PolyA == PolyB) && (Thick < (d1*d1 + d2*d2)) ) {
                        IsBranch = 0;
                    }

                    /* Get rotated segment */
                    tx1 = jx * cosa - jy * sina;
                    ty1 = jx * sina + jy * cosa;
                    tx2 = njx * cosa - njy * sina;
                    ty2 = njx * sina + njy * cosa;

                    /* First, ty1 and ty2 must both be less than y1 */
                    if( (ty1 >= (y1 - FUDGE)) || (ty2 >= (y1 - FUDGE)) ) {
                        continue;
                    }

                    /* tx1 and tx2 must be in the range of x1 and x2 */
                    if( tx1 > tx2 )     continue;
                    if( tx2 < x1 )      continue;
                    if( tx1 > x2 )      continue;

                    d1 = (2*y1 - ty1 - ty2) / 2;
                    tx1 = atan2( ty2 - ty1, tx2 - tx1 );
                    if( tx1 < 0 )       tx1 = -tx1;
                    if( tx1 > M_PI )    tx1 = (2*M_PI) - tx1;

                    if( tx1 > MAXPAR ) {
                        if( d1 < Best ) {
                            Found = 0;
                        }
                        continue;
                    }

                    /* See if this is the 'best' branch to start with */
                    if( IsBranch ) {
                        if( BestIsBranch ) {
                            if( d1 >= (Best-FUDGE) ) {
                                continue;
                            }
                        }
                        else {
                            if( d1 >= (Best+FUDGE) ) {
                                continue;
                            }
                        }
                    }
                    else if( (PolyA == PolyB) ||  (d1 >= (Best-FUDGE)) ) {
                        continue;
                    }

                    /* Gotcha!!! */
                    Best = d1;
                    BestI = i;
                    if( GoBack ) {
                        BestJ = j;
                    }
                    else {
                        BestJ = nj;
                    }
                    BestA = PolyA;
                    BestB = PolyB;
                    Found = 1;
                    BestIsBranch = IsBranch;
                }
            }
        }
    }

    if( !Found )        return 0;

    if( !BestIsBranch ) {
        /* Get segments */
        ni = (BestI + 1) % BestA->NumPoly;
        ix = BestA->Poly[2*BestI]; iy = BestA->Poly[2*BestI+1];
        nix = BestA->Poly[2*ni]; niy = BestA->Poly[2*ni+1];

        nj = (BestJ + BestB->NumPoly - 1) % BestB->NumPoly;
        jx = BestB->Poly[2*BestJ]; jy = BestB->Poly[2*BestJ+1];
        njx = BestB->Poly[2*nj]; njy = BestB->Poly[2*nj+1];

        /* Get the de-rotation angle */
        d1 = nix - ix;  d2 = niy - iy;
        d3 = sqrtf( d1*d1 + d2*d2 );
        sina = -d2 / d3;        cosa = d1 / d3;

        /* Get rotated segments */
        x1 = ix * cosa - iy * sina;
        x2 = nix * cosa - niy * sina;

        tx1 = jx * cosa - jy * sina;
        tx2 = njx * cosa - njy * sina;

        /* OK, now figure out break points... */
        if( x1 < tx1 ) {
            SplitA = (tx1 - x1) / (x2 - x1);
            SplitB = 0.0;
        }
        else {
            SplitA = 0.0;
            SplitB = (x1 - tx1) / (tx2 - tx1);
        }

        if( BestA == BestB ) {
            SplitPoly( BestA, &BestI, &BestJ, SplitA, SplitB );
            /* TBD: Remove this when SplitPoly works... */
            return 0;
        }
        else {
            MergePolys( BestA, BestB, &BestI, &BestJ, SplitA, SplitB );
        }
    }

    *A = BestI;
    *B = BestJ;
    *Res = BestA;
    return 1;
}


/* Prune a branch from a polygon, returning the number of points */
/* left in it. */
static int RemoveBranch(        float *Poly, int NumPoly,
                                int EndA, int EndB,
                                float EndTA, float EndTB        )
{
    int
        i, n;
    float
        *NewPoly,
        x, y,
        x1, y1, x2, y2;

    /* Create the partial points */
    n = (EndA + 1) % NumPoly;
    x1 = Poly[2*EndA];          y1 = Poly[2*EndA+1];
    x2 = Poly[2*n];             y2 = Poly[2*n+1];
    x = x1 + EndTA*(x2-x1);     y = y1 + EndTA*(y2-y1);
    Poly[2*EndA] = x;           Poly[2*EndA+1] = y;

    n = (EndB + NumPoly - 1) % NumPoly;
    x1 = Poly[2*EndB];          y1 = Poly[2*EndB+1];
    x2 = Poly[2*n];             y2 = Poly[2*n+1];
    x = x1 + EndTB*(x2-x1);     y = y1 + EndTB*(y2-y1);
    Poly[2*EndB] = x;           Poly[2*EndB+1] = y;

    /* Now, remove the points */
    if( EndB >= EndA ) {
        n = EndB - EndA + 1;
    }
    else {
        n = NumPoly + EndB - EndA + 1;
    }
    if( n < 3 ) return 0;

    NewPoly = nalloc( n * 2 * sizeof(float) );
    if( !NewPoly ) {
        Error( "Centerline: out of memory", "OK " );
        longjmp( ErrorLoc, 1 );
    }

    for( i = 0; i < n; i++ ) {
        NewPoly[2*i]   = Poly[2*((EndA+i)%NumPoly)];
        NewPoly[2*i+1] = Poly[2*((EndA+i)%NumPoly)+1];
    }

    for( i = 0; i < n; i++ ) {
        Poly[2*i]   = NewPoly[2*i];
        Poly[2*i+1] = NewPoly[2*i+1];
    }

    nfree( NewPoly );
    return n;
}

static int CompressPoly( float *Poly, int NumPoly )
{
    float
        DX0, DY0, DX1, DY1;
    int
        i, p0, n;

    /* Remove collinear points */
    n = 2*NumPoly;
    for( i = p0 = 2; i < n; i += 2 ) {
        DX0 = Poly[i  ] - Poly[p0-2];
        if( fabs(DX0) < FUDGE ) {
            DY0 = MAXFLOAT;
        }
        else {
            DY0 = (Poly[i+1] - Poly[p0-1]) / DX0;
        }
        DY1 = DY0;

        while( (i < n) && (fabs(DY0-DY1) < 0.001) ) {
            i += 2;
            if( i >= n )        break;
            DX1 = Poly[i  ] - Poly[p0-2];
            if( fabs(DX1) < FUDGE ) {
                DY1 = MAXFLOAT;
            }
            else {
                DY1 = (Poly[i+1] - Poly[p0-1]) / DX1;
            }
        }
        i -= 2;

        if( i != p0 ) {
            Poly[p0  ] = Poly[i  ];
            Poly[p0+1] = Poly[i+1];
        }
        p0 += 2;
    }
    return p0 / 2;
}


void DoCenterline( struct PolyHole *Head, struct PolyHole *Tail )
{
    struct PolyHole
        *PA,
        *Next;
    float
        *Dest,
        Area,
        EndTA, EndTB;
    int
        NumDest,
        StartA, StartB,
        EndA, EndB;

    PolyHead = Head;
    PolyTail = Tail;

    if( setjmp( ErrorLoc ) )    goto Error;

    while( FindBranch( &StartA, &StartB, &PA ) ) {
        Centerline( PA->Poly, PA->NumPoly, StartA, StartB,
                                &EndA, &EndB, &EndTA, &EndTB );

        /* Squeeze redundant information out of the polygon */
        NumBranch = CompressPoly( Branch, NumBranch );

        /* Fit curves to it... */
        if( NumBranch > 1 ) {
            if( Smoothing > 1 ) {
                NumDest = FitCurve( Branch, &Dest, NumBranch, 0 );
                if( !NumDest || !Dest )         goto Error;
            }
            else {
                Dest = Branch;
                NumDest = NumBranch;
            }
            /* Save the branch in a DR2D file... */
            /* TBD: Line weight information */
            /* TBD: Check for small polygons... */
            if( !PrimMod.Begin( PA->Color, 0, BranchWidth ) ) goto Error;
            if( !PrimMod.Write( Dest, NumDest ) )               goto Error;
            if( !PrimMod.End() )                                goto Error;
            if( Dest != Branch )        nfree( Dest );
        }

        /* Remove the branch from the polygon */
        PA->NumPoly = RemoveBranch(     PA->Poly, PA->NumPoly,
                                        EndA, EndB, EndTA, EndTB );
        if( !PA->NumPoly ) {
            /* We removed the whole polygon :-) */
            if( PA->Prev ) {
                PA->Prev->Next = PA->Next;
            }
            else {
                PolyHead = PA->Next;
            }
            if( PA->Next ) {
                PA->Next->Prev = PA->Prev;
            }
            else {
                PolyTail = PA->Prev;
            }
            nfree( PA->Poly );
            nfree( PA );
        }
    }

    /* TBD Connect branch ends... */

    if( TraceObjs && PolyHead ) {
        /* Calculate area */
        Area = 0.0;
        for( PA = PolyHead; PA; PA = PA->Next ) {
            if( PA->IsHole ) {
                Area -= PolyArea( PA->Poly, PA->NumPoly );
            }
            else {
                Area += PolyArea( PA->Poly, PA->NumPoly );
            }
        }

        if( Area > FUDGE ) {
            /* Put out the filled polygons */
            if( !PrimMod.Begin( PolyHead->Color, 1, 0.0 ) )     goto Error;
            for( PA = PolyHead; PA; PA = PA->Next ) {
                if( Smoothing > 1 ) {
                    NumDest = FitCurve( PA->Poly, &Dest, PA->NumPoly, 0 );
                    if( !NumDest || !Dest )     goto Error;
                }
                else {
                    Dest = PA->Poly;
                    NumDest = PA->NumPoly;
                }
                PrimMod.Write( Dest, NumDest );

                if( Dest != PA->Poly )  nfree( Dest );
            }
            (void)PrimMod.End();
        }
    }

Error :
    /* Free all of the polygons */
    for( PA = PolyHead; PA; PA = Next ) {
        Next = PA->Next;
        nfree( PA->Poly );
        nfree( PA );
    }
}

/*** EOF centerline.c ***/
