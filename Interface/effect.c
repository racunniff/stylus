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

/* Variables for Warp */
#define THRESH  5

static float
    WarpX, WarpY, WarpW, WarpH,         /* Bounding box of selected objs */
    WarpLeft[8],
    WarpRight[8],
    WarpTop[8],
    WarpBot[8],
    WarpPoly[40];                       /* How to warp the above */

/* Variables for Perspective */
static float
    Matrix[4][4],                       /* The pre-persp. matrix */
    CentX, CentY,                       /* Center of selection */
    EyeZ = 1.,                  /* Eye Z distance */
    PreX, PreY,                         /* Pre-motion */
    RotX, RotY, RotZ,                   /* Rotation */
    PostX, PostY, PostZ;                /* Post-motion */
static int
    PerspClone = 1,
    XTiles = 1, YTiles = 1;
static char
    XRotBuff[10],
    YRotBuff[10],
    ZRotBuff[10],
    XMoveBuff[10],
    YMoveBuff[10],
    ZMoveBuff[10],
    EyeBuff[10];

static int ConcatPath(  float *A, int NA,
                        float *B, int NB, int F,
                        float **Res )
{
    int
        i, n;
    float
        *New;

    if( !NA ) {
        if( F ) {
            *Res = B;
        }
        else {
            New = nalloc( NB * 2 * sizeof(float) );
            for( i = 0; i < NB; i++ ) {
                New[2*i  ] = B[2*i  ];
                New[2*i+1] = B[2*i+1];
            }
            *Res = New;
        }
        return NB;
    }

    n = NA + NB + 1;
    New = nalloc( n * 2 * sizeof(float) );
    for( i = 0; i < NA; i++ ) {
        New[2*i  ] = A[2*i  ];
        New[2*i+1] = A[2*i+1];
    }

    if( GET_IND( B, 0 ) ) {
        n--;
        ADD_FLG( B, 1, IND_MOVETO );
    }
    else {
        SET_IND( New, NA );
        SET_FLG( New, NA, IND_MOVETO );
        NA++;
    }

    for( i = 0; i < NB; i++ ) {
        New[2*(NA+i)  ] = B[2*i  ];
        New[2*(NA+i)+1] = B[2*i+1];
    }

    *Res = New;

    if( F ) {
        nfree( B );
    }
    nfree( A );

    return n;
}


void DoFitCurve( void )
{
    ObjectList
        O;
    ObjectList
        Obj;
    SelectList
        Curr;
    float
        *Points, *DPoints, *Flat, *Res,
        X1, Y1, X2, Y2;
    int
        NumRes, NeedFree,
        i, p0, n, r, closed;

    /* Calculate closeness parameter */
    vp_gtov( Proj->Paper, 0, 0, &X1, &Y1 );
    vp_gtov( Proj->Paper, Closeness, Closeness, &X2, &Y2 );
    if( X2 < X1 ) { Y1 = X1; X1 = X2; X2 = X1; }

    /* Set up the undo stack */
    PushUndo();

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        Obj = Curr->SL_Object;

        switch( Obj->OL_Header.OH_Kind ) {
        case O_O_BEZ :
            closed = 0;
            Points = Obj->OL_Data.O_Points;
            break;
        case O_C_BEZ :
            closed = 1;
            Points = Obj->OL_Data.O_Points;
            break;
        case O_MASK :
            closed = 1;
            Points = Obj->OL_Data.O_Mask->Path;
            break;
        default :
            continue;
        }

        /* Save the undo state */
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

        /* Flatten the path */
        n = Obj->OL_Header.OH_Size;
        n = _vp_flatten( Proj->Paper, Points, n, closed, &Flat );

        /* Fit new curves to it */
        NumRes = 0;
        Res = 0;
        for( i = p0 = 0; i < n; i++ ) {
            if( GET_IND( Flat, i ) ) {
                /* End of subpath */
                NeedFree = 1;
                r = FitCurve( Flat + 2*p0, &DPoints, i - p0, X2 - X1 );
                if( r < 0 ) {
                    DPoints = Flat + 2*p0;
                    r = i - p0;
                    NeedFree = 0;
                }
                NumRes = ConcatPath( Res, NumRes, DPoints, r, NeedFree, &Res );
                p0 = i + 1;
            }
        }

        NeedFree = 1;
        r = FitCurve( Flat + 2*p0, &DPoints, i - p0, X2 - X1 );
        if( r < 0 ) {
            DPoints = Flat + 2*p0;
            r = i - p0;
            NeedFree = 0;
        }
        NumRes = ConcatPath( Res, NumRes, DPoints, r, NeedFree, &Res );

        /* Free the flattened path */
        nfree( Flat );

        /* OK.  Now, replace the old path with the new. */
        Obj->OL_Header.OH_Size = NumRes;
        switch( Obj->OL_Header.OH_Kind ) {
        case O_O_BEZ :
        case O_C_BEZ :
            Obj->OL_Data.O_Points = Res;
            break;
        case O_MASK :
            Obj->OL_Data.O_Mask->Path = Res;
            break;
        }

        /* Now, update the damage list */
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    /* Repair the damage.  All done. */
    Repair();
}


void DoPasteInside( void )
{
    long
        NBytes;
    ObjectList
        Curr;
    SelectList
        Sel, Head, Tail;
    int
        res;
    float
        CX, CY,
        DX, DY,
        XMin, YMin, XMax, YMax;

    if(         !Proj->Selected ||
                Proj->Selected->SL_Next ||
                (Proj->Selected->SL_Object->OL_Header.OH_Kind != O_C_BEZ) )
    {
        Error( "Requires one closed path", (char *)0 );
        return;
    }

    if( StartRead() < 0 ) {
        Error( "Can't open clipboard", (char *)0 );
        return;
    }

    if( !ReadHeader( ReadClip, &NBytes, (void *)0 ) ) {
        Error( "Can't read clipboard", (char *)0 );
        EndRead();
        return;
    }

    StartSnooze();
    ChangeDefs = 0;

    Head = Tail = 0;

    XMin = YMin = FLOAT_INF;
    XMax = YMax = -FLOAT_INF;

    /* Paste the objects, getting a select list */
    do {
        res = ReadObject( &Curr, ReadClip, (void *)0, (int *)&NBytes );
        if( res > 0 && Curr ) {
            Sel = nalloc( sizeof(struct _sl) );
            Sel->SL_Object = Curr;

            if( Curr->OL_XMin < XMin )  XMin = Curr->OL_XMin;
            if( Curr->OL_XMin > XMax )  XMax = Curr->OL_XMin;
            if( Curr->OL_XMax < XMin )  XMin = Curr->OL_XMax;
            if( Curr->OL_XMax > XMax )  XMax = Curr->OL_XMax;

            if( Curr->OL_YMin < YMin )  YMin = Curr->OL_YMin;
            if( Curr->OL_YMin > YMax )  YMax = Curr->OL_YMin;
            if( Curr->OL_YMax < YMin )  YMin = Curr->OL_YMax;
            if( Curr->OL_YMax > YMax )  YMax = Curr->OL_YMax;

            AddToTail( (void *)Sel, (void *)&Head, (void *)&Tail );
            Curr->OL_Header.OH_Layer = Proj->CurrLayer;
        }
    } while( res > 0 );
    WrapupRead( 0 );
    EndSnooze();
    EndRead();

    if( res < 0 ) {
        Error( "Error reading clipboard.", (char *)0 );
    }

#if 0
    /* Decided this was undesirable behavior... */
    /* Now, move the selected objects to be centered on the mask */
    Curr = Proj->Selected->SL_Object;
    CX = (Curr->OL_XMin + Curr->OL_XMax) / 2;
    CY = (Curr->OL_YMin + Curr->OL_YMax) / 2;

    DX = (XMin + XMax) / 2;
    DY = (YMin + YMax) / 2;

    DX = CX - DX;
    DY = CY - DY;

    for( Sel = Head; Sel; Sel = Sel->SL_Next ) {
        MoveOne( Sel->SL_Object, DX, DY, 0, 0 );
    }
#endif

    /* Finally, make the mask */
    Proj->Selected->SL_Next = Head;
    Head = Proj->Selected;

    /* First, save the undo stuff */
    PushUndo();
    AddUndoAction( U_UNDELETE, (void *)Head->SL_Object, 0 );

    Curr = MakeMask( Head, 0 );
    AddUndoAction( U_DELETE, (void *)Curr, 0 );

    /* Free the select list */
    for( Head = Head->SL_Next; Head; Head = Tail ) {
        Tail = Head->SL_Next;
        nfree( Head );
    }

    /* Set it up */
    Proj->Selected->SL_Next = 0;
    Proj->Selected->SL_Object = Curr;

    /* All done! */
    Repair();
}


int XForm( float Point[3], float Mat[4][4] )
{
    float
        X, Y, Z, W;

    X = (Point[0])*(Mat[0][0])+(Point[1])*(Mat[0][1])
        +(Point[2])*(Mat[0][2])+Mat[0][3];
    Y = (Point[0])*(Mat[1][0])+(Point[1])*(Mat[1][1])
        +(Point[2])*(Mat[1][2])+Mat[1][3];
    Z = (Point[0])*(Mat[2][0])+(Point[1])*(Mat[2][1])
        +(Point[2])*(Mat[2][2])+Mat[2][3];
    W = (Point[0])*(Mat[3][0])+(Point[1])*(Mat[3][1])
        +(Point[2])*(Mat[3][2])+Mat[3][3];
    if( W == 0. )       return 0;
    Point[0] = (X)/(W);
    Point[1] = (Y)/(W);
    Point[2] = (Z)/(W);
    return 1;
}


void PerspPoint( float *X, float *Y )
{
    float
        Pnt[3],
        dx, dy,
        den;

    Pnt[0] = *X;
    Pnt[1] = *Y;
    Pnt[2] = 0.;
    if( !XForm( Pnt, Matrix ) ) {
        Pnt[0] = Pnt[1] = Pnt[2] = 0.;
    }

    den = Pnt[2] + EyeZ;                /* Point distance */
    if( den == 0. ) {
        /* Oops - divide by zero! */
        *X = CentX;
        *Y = CentY;
        return;
    }

    /* Get deltas */
    dx = Pnt[0] - CentX;
    dy = Pnt[1] - CentY;

    /* Calculate result */
    *X = (EyeZ*dx)/den + CentX;
    *Y = (EyeZ*dy)/den + CentY;
}


void MatMult( float Res[4][4], float A[4][4], float B[4][4] )
{
    int
        i, j, k;
    float
        t;

    for( i = 0; i < 4; i++ ) {
        for( j = 0; j < 4; j++ ) {
            t = 0;
            for( k = 0; k < 4; k++ ) {
                t += (A[i][k])*(B[k][j]);
            }
            Res[i][j] = t;
        }
    }
}


static void Identity( float Res[4][4] )
{
    int
        i, j;

    for( i = 0; i < 4; i++ ) {
        for( j = 0; j < 4; j++ ) {
            Res[i][j] = 0.;
        }
    }
    for( i = 0; i < 4; i++ ) {
        Res[i][i] = 1.;
    }
}


static void XLate( float Res[4][4], float XT, float YT, float ZT )
{
    Identity( Res );
    Res[0][3] = XT;
    Res[1][3] = YT;
    Res[2][3] = ZT;
}


static void RotateX( float Res[4][4], float Angle )
{
    float
        ca, sa;

    ca = icos( Angle );
    sa = isin( Angle );
    Identity( Res );
    Res[1][1] = ca;
    Res[1][2] = -sa;
    Res[2][1] = sa;
    Res[2][2] = ca;
}


static void RotateY( float Res[4][4], float Angle )
{
    float
        ca, sa;

    ca = icos( Angle );
    sa = isin( Angle );
    Identity( Res );
    Res[0][0] = ca;
    Res[0][2] = sa;
    Res[2][0] = -sa;
    Res[2][2] = ca;
}


static void RotateZ( float Res[4][4], float Angle )
{
    float
        ca, sa;

    ca = icos( Angle );
    sa = isin( Angle );
    Identity( Res );
    Res[0][0] = ca;
    Res[0][1] = -sa;
    Res[1][0] = sa;
    Res[1][1] = ca;
}


static void SetMatrix( void )
{
    float
        TMat[4][4],
        UMat[4][4];

    /* Move to origin */
    XLate( TMat, PreX-CentX, PreY-CentY, 0. );

    /* Rotate about X, then Y, then Z */
    RotateX( UMat, RotX );
    MatMult( Matrix, UMat, TMat );

    RotateY( TMat, RotY );
    MatMult( UMat, TMat, Matrix );

    RotateZ( Matrix, RotZ );
    MatMult( TMat, Matrix, UMat );

    /* Translate according to request, and then back to center */
    XLate( UMat, PostX+CentX, PostY+CentY, PostZ );
    MatMult( Matrix, UMat, TMat );
}


static void HighPersp( ObjectList Obj )
{
    static float
        Bez[10];
    int
        Closed, i, j, p0, n;
    float
        p0x, p0y,
        *Points;
    ObjectList
        Curr;

    Points = 0;
    Closed = 0;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_C_BEZ :
        Closed = 1;
        /* FALLTHROUGH */
    case O_O_BEZ :
        Points = Obj->OL_Data.O_Points;
        break;
    case O_MASK :
        Closed = 1;
        for( Curr=Obj->OL_Data.O_Mask->Contents; Curr; Curr=Curr->OL_Next ) {
            HighPersp( Curr );
        }
        Points = Obj->OL_Data.O_Mask->Path;
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            HighPersp( Curr );
        }
        break;
    }

    if( !Points )       return;
    n = Obj->OL_Header.OH_Size;
    if( GET_IND( Points, 0 ) ) {
        p0x = Points[2]; p0y = Points[3];
        p0 = 1;
    }
    else {
        p0x = Points[0]; p0y = Points[1];
        p0 = 0;
    }

    for( i = 0; i < n; i++ ) {
        if( i >= (n-1) ) {
            j = p0;
        }
        else {
            j = i + 1;
        }

        if( GET_IND( Points, i ) ) {
            if( GET_FLG( Points, i ) & IND_MOVETO ) {
                if( Closed ) {
                    Bez[0] = Points[2*i-2];
                    Bez[1] = Points[2*i-1];
                    Bez[2] = p0x;
                    Bez[3] = p0y;
                    if( (Bez[0] != Bez[2]) || (Bez[1] != Bez[3]) ) {
                        PerspPoint( Bez+0, Bez+1 );
                        PerspPoint( Bez+2, Bez+3 );
                        vp_line( Proj->Paper, Bez[0], Bez[1], Bez[2], Bez[3] );
                    }
                }
                p0 = i + 1;
                p0x = Points[2*p0  ];
                p0y = Points[2*p0+1];
            }
            if( GET_FLG( Points, i ) & IND_SPLINE ) {
                SET_IND( Bez, 0 );
                SET_FLG( Bez, 0, IND_SPLINE );
                Bez[2] = Points[2*i+2];
                Bez[3] = Points[2*i+3];
                Bez[4] = Points[2*i+4];
                Bez[5] = Points[2*i+5];
                Bez[6] = Points[2*i+6];
                Bez[7] = Points[2*i+7];
                Bez[8] = Points[2*i+8];
                Bez[9] = Points[2*i+9];
                PerspPoint( Bez+2, Bez+3 );
                PerspPoint( Bez+4, Bez+5 );
                PerspPoint( Bez+6, Bez+7 );
                PerspPoint( Bez+8, Bez+9 );
                vp_bez( Proj->Paper, Bez, 5, 0, 1, 255, 0, 0., 0, 0 );
                i += 4;
            }
        }
        else if( !GET_IND( Points, j ) ) {
            Bez[0] = Points[2*i  ];
            Bez[1] = Points[2*i+1];
            Bez[2] = Points[2*j  ];
            Bez[3] = Points[2*j+1];
            if( (Bez[0] != Bez[2]) || (Bez[1] != Bez[3]) ) {
                PerspPoint( Bez+0, Bez+1 );
                PerspPoint( Bez+2, Bez+3 );
                vp_line( Proj->Paper, Bez[0], Bez[1], Bez[2], Bez[3] );
            }
        }
    }
}


static void RefreshPersp( void )
{
    SelectList
        Sel;

    InverseVid();
    Highlighting = 1;
    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        HighPersp( Sel->SL_Object );
    }
    Highlighting = 0;
    Color0();
}


#define MOVE_INC        0.25
#define ROT_INC         5.

static void CB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    char
        *s;

    /* Turn off highlighting */
    RefreshPersp();

    switch( Which ) {
    case 1 :
        PostX = (atof(XMoveBuff));
        break;
    case 2 :
        PostX -= MOVE_INC;
        sprintf( XMoveBuff, G_FORMAT, (PostX) );
        s = strchr( XMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 1 );
        break;
    case 3 :
        PostX += MOVE_INC;
        sprintf( XMoveBuff, G_FORMAT, (PostX) );
        s = strchr( XMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 1 );
        break;

    case 4 :
        PostY = (atof(YMoveBuff));
        break;
    case 5 :
        PostY -= MOVE_INC;
        sprintf( YMoveBuff, G_FORMAT, (PostY) );
        s = strchr( YMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 4 );
        break;
    case 6 :
        PostY += MOVE_INC;
        sprintf( YMoveBuff, G_FORMAT, (PostY) );
        s = strchr( YMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 4 );
        break;

    case 7 :
        PostZ = (atof(ZMoveBuff));
        break;
    case 8 :
        PostZ -= MOVE_INC;
        sprintf( ZMoveBuff, G_FORMAT, (PostZ) );
        s = strchr( ZMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 7 );
        break;
    case 9 :
        PostZ += MOVE_INC;
        sprintf( ZMoveBuff, G_FORMAT, (PostZ) );
        s = strchr( ZMoveBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 7 );
        break;

    case 10 :
        RotX = (atof(XRotBuff));
        break;
    case 11 :
        RotX -= ROT_INC;
        sprintf( XRotBuff, G_FORMAT, (RotX) );
        s = strchr( XRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 10 );
        break;
    case 12 :
        RotX += ROT_INC;
        sprintf( XRotBuff, G_FORMAT, (RotX) );
        s = strchr( XRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 10 );
        break;

    case 13 :
        RotY = (atof(YRotBuff));
        break;
    case 14 :
        RotY -= ROT_INC;
        sprintf( YRotBuff, G_FORMAT, (RotY) );
        s = strchr( YRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 13 );
        break;
    case 15 :
        RotY += ROT_INC;
        sprintf( YRotBuff, G_FORMAT, (RotY) );
        s = strchr( YRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 13 );
        break;

    case 16 :
        RotZ = (atof(ZRotBuff));
        break;
    case 17 :
        RotZ -= ROT_INC;
        sprintf( ZRotBuff, G_FORMAT, (RotZ) );
        s = strchr( ZRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 16 );
        break;
    case 18 :
        RotZ += ROT_INC;
        sprintf( ZRotBuff, G_FORMAT, (RotZ) );
        s = strchr( ZRotBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 16 );
        break;

    case 21 :
        EyeZ = (atof(EyeBuff));
        break;
    case 22 :
        EyeZ = (3*EyeZ)/4;
        sprintf( EyeBuff, G_FORMAT, (EyeZ) );
        s = strchr( EyeBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 21 );
        break;
    case 23 :
        EyeZ = (4*EyeZ)/3;
        sprintf( EyeBuff, G_FORMAT, (EyeZ) );
        s = strchr( EyeBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 21 );
        break;

    case 25:
        /* Reset values */
        RotX = RotY = RotZ = 0.;
        PostX = PostY = PostZ = 0.;
        EyeZ = 1.;
        sprintf( XRotBuff, G_FORMAT, (RotX) );
        sprintf( YRotBuff, G_FORMAT, (RotY) );
        sprintf( ZRotBuff, G_FORMAT, (RotZ) );
        sprintf( XMoveBuff, G_FORMAT, (PostX) );
        sprintf( YMoveBuff, G_FORMAT, (PostY) );
        sprintf( ZMoveBuff, G_FORMAT, (PostZ) );
        sprintf( EyeBuff, G_FORMAT, (EyeZ) );
        s = strchr( XRotBuff, ' ' ); if( s ) *s = 0;
        s = strchr( YRotBuff, ' ' ); if( s ) *s = 0;
        s = strchr( ZRotBuff, ' ' ); if( s ) *s = 0;
        s = strchr( XMoveBuff, ' ' ); if( s ) *s = 0;
        s = strchr( YMoveBuff, ' ' ); if( s ) *s = 0;
        s = strchr( ZMoveBuff, ' ' ); if( s ) *s = 0;
        s = strchr( EyeBuff, ' ' ); if( s ) *s = 0;
        ModifyGad( GList, 1 );
        ModifyGad( GList, 4 );
        ModifyGad( GList, 7 );
        ModifyGad( GList, 10 );
        ModifyGad( GList, 13 );
        ModifyGad( GList, 16 );
        ModifyGad( GList, 21 );
        break;
    }

    /* Change the matrix */
    SetMatrix();

    /* Turn on highlighting */
    RefreshPersp();
}


void DoPerspective( void )
{
    static char
        Plus[] = "+",
        Minus[] = "-";
    SelectList
        Sel;
    int
        DoClone,
        i, j;
    char
        *s;
    ObjectList
        Obj;
    ReqGadget
        GList[] = {
            { 32, 32, 348, 128, 0, "Perspective", 0, EM_PERSP },
            { 76,  8,  56,  12, G_STRING|C_RELEASE, "X Dist:",CB,0,8,XMoveBuff },
            {136,  8,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {152,  8,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            { 76, 24,  56,  12, G_STRING|C_RELEASE, "Y Dist:",CB,0,8,YMoveBuff },
            {136, 24,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {152, 24,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            { 76, 40,  56,  12, G_STRING|C_RELEASE, "Z Dist:",CB,0,8,ZMoveBuff },
            {136, 40,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {152, 40,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            {240,  8,  56,  12, G_STRING|C_RELEASE, "X Rot:",CB,0,8,XRotBuff },
            {300,  8,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {316,  8,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            {240, 24,  56,  12, G_STRING|C_RELEASE, "Y Rot:",CB,0,8,YRotBuff },
            {300, 24,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {316, 24,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            {240, 40,  56,  12, G_STRING|C_RELEASE, "Z Rot:",CB,0,8,ZRotBuff },
            {300, 40,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {316, 40,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            { 76, 64,  56,  12, G_INTEGER, "X Tiles", },
            { 76, 80,  56,  12, G_INTEGER, "Y Tiles", },
            {240, 64,  56,  12, G_STRING|C_RELEASE, "Eye Dist:",CB,0,8,EyeBuff },
            {300, 64,  16,  12, G_BUTTON|C_RELEASE, Minus, CB },
            {316, 64,  16,  12, G_BUTTON|C_RELEASE, Plus, CB },
            {240, 80,  16,  12, G_TOGGLE, "Clone" },
            {134,104,  64,  12, G_BUTTON|C_RELEASE, "Reset", CB },
            { 26,104,  64,  12, G_BUTTON|M_OK, "OK" },
            {242,104,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
        };

    /* Initialize variables */
    SelectExtent( &WarpX, &WarpY, &WarpW, &WarpH );
    CentX = (WarpX+WarpW) / 2;
    CentY = (WarpY+WarpH) / 2;
    PreX = PreY = 0.;
    WarpW -= WarpX; WarpH -= WarpY;

    sprintf( XRotBuff, G_FORMAT, (RotX) );
    sprintf( YRotBuff, G_FORMAT, (RotY) );
    sprintf( ZRotBuff, G_FORMAT, (RotZ) );
    sprintf( XMoveBuff, G_FORMAT, (PostX) );
    sprintf( YMoveBuff, G_FORMAT, (PostY) );
    sprintf( ZMoveBuff, G_FORMAT, (PostZ) );
    sprintf( EyeBuff, G_FORMAT, (EyeZ) );
    s = strchr( XRotBuff, ' ' ); if( s ) *s = 0;
    s = strchr( YRotBuff, ' ' ); if( s ) *s = 0;
    s = strchr( ZRotBuff, ' ' ); if( s ) *s = 0;
    s = strchr( XMoveBuff, ' ' ); if( s ) *s = 0;
    s = strchr( YMoveBuff, ' ' ); if( s ) *s = 0;
    s = strchr( ZMoveBuff, ' ' ); if( s ) *s = 0;
    s = strchr( EyeBuff, ' ' ); if( s ) *s = 0;
    GList[19].IVal = XTiles;
    GList[20].IVal = YTiles;
    if( PerspClone )    GList[24].Flags |= S_SELECTED;
    else                GList[24].Flags &= ~S_SELECTED;

    /* Initialize the matrix */
    SetMatrix();

    /* Turn on highlighting */
    RefreshPersp();

    if( GetRequest( GList, 28 ) <= 0 ) {
        /* Turn off highlighting */
        RefreshPersp();
        return;
    }

    if( GList[24].Flags & S_SELECTED )  PerspClone = 1;
    else                                PerspClone = 0;
    XTiles = GList[19].IVal;
    YTiles = GList[20].IVal;

    DoClone = PerspClone;
    if( XTiles < 1 )    XTiles = 1;
    if( YTiles < 1 )    YTiles = 1;
    if( (XTiles > 1) || (YTiles > 1) )  DoClone = 1;

    /* Turn off highlighting */
    RefreshPersp();

    /* Perspectify the objects */
    PushUndo();

    if( DoClone && !PerspClone ) {
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 0 );
    }

    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        Obj = Sel->SL_Object;
        for( i = 0; i < XTiles; i++ ) {
            for( j = 0; j < YTiles; j++ ) {
                PreX = (i - (XTiles/2))*WarpW;
                PreY = (j - (YTiles/2))*WarpH;
                SetMatrix();
                PerspOne( Sel->SL_Object, DoClone, 1, 1 );
            }
        }
        if( DoClone && !PerspClone ) {
            Sel->SL_Object = 0;
            DeMagnetize( Obj );
            DeleteOne( Obj, 1 );
        }
    }

    if( DoClone && !PerspClone ) {
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 1 );
        UnSelect( 1 );
    }

    Repair();
}


void WarpPoint( float *X, float *Y )
{
    float
        AX, AY,
        BX, BY,
        CX, CY,
        DX, DY,
        NX, NY,
        X1, Y1,
        X2, Y2,
        TX, TY,
        TX1, TY1;

    /* [TX,TY] are the parametric coordinates of [X,Y] */
    TX = (*X-WarpX)/(WarpW);
    TY = (*Y-WarpY)/(WarpH);
    TX1 = 1. - TX;
    TY1 = 1. - TY;

    if( TX <= 0.3333333 ) {
        _vp_deboor( WarpPoly+32, TY1, &AX, &AY );
        _vp_deboor( WarpLeft, TY, &BX, &BY );
        NX = 3*TX;
    }
    else if( TX < 0.6666667 ) {
        _vp_deboor( WarpLeft, TY, &AX, &AY );
        _vp_deboor( WarpRight, TY, &BX, &BY );
        NX = 3*(TX-0.3333333);
    }
    else {
        _vp_deboor( WarpRight, TY, &AX, &AY );
        _vp_deboor( WarpPoly+12, TY, &BX, &BY );
        NX = 3*(TX-0.6666667);
    }

    if( TY <= 0.3333333 ) {
        _vp_deboor( WarpPoly+2, TX, &CX, &CY );
        _vp_deboor( WarpTop, TX, &DX, &DY );
        NY = 3*TY;
    }
    else if( TY < 0.6666667 ) {
        _vp_deboor( WarpTop, TX, &CX, &CY );
        _vp_deboor( WarpBot, TX, &DX, &DY );
        NY = 3*(TY-0.3333333);
    }
    else {
        _vp_deboor( WarpBot, TX, &CX, &CY );
        _vp_deboor( WarpPoly+22, TX1, &DX, &DY );
        NY = 3*(TY-0.6666667);
    }

    TX1 = 1. - NX;
    TY1 = 1. - NY;

    X1 = (TX1)*(AX) + (NX)*(BX);
    Y1 = (TX1)*(AY) + (NX)*(BY);
    X2 = (TY1)*(CX) + (NY)*(DX);
    Y2 = (TY1)*(CY) + (NY)*(DY);

    *X = (X1+X2)/2;
    *Y = (Y1+Y2)/2;
}


static void ShowWarpPoly( void )
{
    int
        i, j, n;

    /* First, draw the outline of the warp */
    InverseVid();
    Highlighting = 1;
    SetLinePat( 0xF0F0 );
    vp_bez( Proj->Paper, WarpPoly, 20, 0, 1, 255, 0, 0., 0, 0 );
    SetLinePat( 0xFFFF );
    Highlighting = 0;

    /* Now, draw the points */
    for( i = 0; i < 4; i++ ) {
        for( j = 0; j < 3; j++ ) {
            n = 1 + 5*i + j;
            DrawPoint( WarpPoly[2*n], WarpPoly[2*n+1] );
        }
    }
}


static void WarpSub( float *Points, int n, int Closed )
{
    int
        i, j, OK;
    float
        Bez[10];

    SET_IND( Bez, 0 );
    SET_FLG( Bez, 0, IND_SPLINE );

    for( i = 0; i < n; i++ ) {
        j = (i + 1) % n;
        OK = 0;
        if( GET_IND( Points, i ) ) {
            Bez[2] = Points[2*i+2];
            Bez[3] = Points[2*i+3];
            Bez[4] = Points[2*i+4];
            Bez[5] = Points[2*i+5];
            Bez[6] = Points[2*i+6];
            Bez[7] = Points[2*i+7];
            Bez[8] = Points[2*i+8];
            Bez[9] = Points[2*i+9];
            OK = 1;
            i += 4;
        }
        else if( (i < (n-1)) || Closed ) {
            if( GET_IND( Points, j ) ) {
                if(     (Points[2*i  ] != Points[2*j+2]) ||
                        (Points[2*i+1] != Points[2*j+3])        )
                {
                    Bez[2] = Points[2*i  ];
                    Bez[3] = Points[2*i+1];
                    Bez[8] = Points[2*j+2];
                    Bez[9] = Points[2*j+3];
                    Bez[4] = (2*Bez[2]+Bez[8])/3;
                    Bez[5] = (2*Bez[3]+Bez[9])/3;
                    Bez[6] = (Bez[2]+2*Bez[8])/3;
                    Bez[7] = (Bez[3]+2*Bez[9])/3;
                    OK = 1;
                }
            }
            else {
                Bez[2] = Points[2*i  ];
                Bez[3] = Points[2*i+1];
                Bez[8] = Points[2*j  ];
                Bez[9] = Points[2*j+1];
                Bez[4] = (2*Bez[2]+Bez[8])/3;
                Bez[5] = (2*Bez[3]+Bez[9])/3;
                Bez[6] = (Bez[2]+2*Bez[8])/3;
                Bez[7] = (Bez[3]+2*Bez[9])/3;
                OK = 1;
            }
        }
        if( OK ) {
            WarpPoint( Bez + 2, Bez + 3 );
            WarpPoint( Bez + 4, Bez + 5 );
            WarpPoint( Bez + 6, Bez + 7 );
            WarpPoint( Bez + 8, Bez + 9 );
            vp_bez( Proj->Paper, Bez, 5, 0, 1, 255, 0, 0., 0, 0 );
        }
    }
}


static void ShowOneWarp( ObjectList Obj )
{
    int
        Closed,
        i, n, p0;
    float
        *Points;

    Points = 0;
    Closed = 0;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_C_BEZ :
        Closed = 1;
        /* FALLTHROUGH */
    case O_O_BEZ :
        Points = Obj->OL_Data.O_Points;
        n = Obj->OL_Header.OH_Size;
        break;

    case O_MASK :
        Closed = 1;
        Points = Obj->OL_Data.O_Mask->Path;
        n = Obj->OL_Header.OH_Size;
        break;

    case O_GROUP :
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            ShowOneWarp( Obj );
        }
        break;
    /* TBD: Warp text, bitmaps, etc.? */
    }

    if( !Points )       return;

    for( i = p0 = 0; i < n; i++ ) {
        if(     GET_IND( Points, i ) &&
                (GET_FLG( Points, i ) & IND_MOVETO)     )
        {
            WarpSub( Points + 2*p0, i - p0, Closed );
            if( GET_FLG( Points, i ) & IND_SPLINE ) {
                p0 = i;
            }
            else {
                p0 = i + 1;
            }
        }
    }
    WarpSub( Points + 2*p0, i - p0, Closed );
}


static void ShowWarped( void )
{
    SelectList
        Sel;
    if( FastEdit )      return;

    InverseVid();
    SetLinePat( 0xFFFF );
    Highlighting = 1;
    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        ShowOneWarp( Sel->SL_Object );
    }
    Highlighting = 0;
    Color0();
}


static void ResetWarp( void )
{
    float
        X1, Y1, X2, Y2;

    /* Reset the warp lines */
    _vp_deboor( WarpPoly+ 2, 0.3333333, WarpLeft+ 0, WarpLeft+ 1 );
    _vp_deboor( WarpPoly+22, 0.6666667, WarpLeft+ 6, WarpLeft+ 7 );

    _vp_deboor( WarpPoly+ 2, 0.6666667, WarpRight+0, WarpRight+1 );
    _vp_deboor( WarpPoly+22, 0.3333333, WarpRight+6, WarpRight+7 );

    _vp_deboor( WarpPoly+32, 0.6666667, WarpTop+  0, WarpTop+  1 );
    _vp_deboor( WarpPoly+12, 0.3333333, WarpTop+  6, WarpTop+  7 );

    _vp_deboor( WarpPoly+32, 0.3333333, WarpBot+  0, WarpBot+  1 );
    _vp_deboor( WarpPoly+12, 0.6666667, WarpBot+  6, WarpBot+  7 );

    X1 = (2*WarpTop[0]+WarpTop[6])/3;
    Y1 = (2*WarpTop[1]+WarpTop[7])/3;
    X2 = (2*WarpLeft[0]+WarpLeft[6])/3;
    Y2 = (2*WarpLeft[1]+WarpLeft[7])/3;
    WarpTop[2] = WarpLeft[2] = (X1+X2)/2;
    WarpTop[3] = WarpLeft[3] = (Y1+Y2)/2;

    X1 = (WarpTop[0]+2*WarpTop[6])/3;
    Y1 = (WarpTop[1]+2*WarpTop[7])/3;
    X2 = (2*WarpRight[0]+WarpRight[6])/3;
    Y2 = (2*WarpRight[1]+WarpRight[7])/3;
    WarpTop[4] = WarpRight[2] = (X1+X2)/2;
    WarpTop[5] = WarpRight[3] = (Y1+Y2)/2;

    X1 = (WarpBot[0]+2*WarpBot[6])/3;
    Y1 = (WarpBot[1]+2*WarpBot[7])/3;
    X2 = (WarpRight[0]+2*WarpRight[6])/3;
    Y2 = (WarpRight[1]+2*WarpRight[7])/3;
    WarpBot[4] = WarpRight[4] = (X1+X2)/2;
    WarpBot[5] = WarpRight[5] = (Y1+Y2)/2;

    X1 = (2*WarpBot[0]+WarpBot[6])/3;
    Y1 = (2*WarpBot[1]+WarpBot[7])/3;
    X2 = (WarpLeft[0]+2*WarpLeft[6])/3;
    Y2 = (WarpLeft[1]+2*WarpLeft[7])/3;
    WarpBot[2] = WarpLeft[4] = (X1+X2)/2;
    WarpBot[3] = WarpLeft[5] = (Y1+Y2)/2;
}


void WarpHandler( int VP, int Cmd, int X, int Y )
{
    int
        i, j, n, Echo,
        dx, dy;
    int16
        tx, ty;
    float
        PX, PY;
    static int
        WhichMove = 0,
        Moving = 0;
    SelectList
        Sel;

    switch( Cmd ) {
    case MOUSE_CLICK :
        vp_gtov( Proj->Paper, X, Y, &PX, &PY );
        GridSnap( &PX, &PY );
        vp_vtog( Proj->Paper, PX, PY, &tx, &ty );
        X = tx; Y = ty;
        for( i = 0; i < 4; i++ ) {
            for( j = 0; j < 3; j++ ) {
                n = 1 + 5*i + j;
                vp_vtog( Proj->Paper, WarpPoly[2*n],WarpPoly[2*n+1], &tx,&ty );
                dx = X - tx;    dy = Y - ty;
                if( dx < 0 )    dx = -dx;
                if( dy < 0 )    dy = -dy;
                if( (dx < THRESH) && (dy < THRESH) ) {
                    Moving = 1;
                    WhichMove = n;
                    break;
                }
            }
        }
        if( Moving ) {
            AnchPoly = WarpPoly;
            NumAnchPoly = 20;
            switch( WhichMove ) {
            case 1 :
                Echo = LOC_ANCH;
                PointAnchPoly = WhichMove;
                break;
            case 6 : case 11 : case 16 :
                Echo = LOC_ANCH;
                PointAnchPoly = WhichMove - 2;
                break;
            default :
                Echo = LOC_POINT;
                PointAnchPoly = WhichMove;
                break;
            }
            SetEcho( Proj->Paper, Echo, 0.,0.,0.,0. );
        }
        break;

    case MOUSE_RELEASE :
        if( !Moving )   break;

        SetEcho( Proj->Paper, LOC_NONE, 0.,0.,0.,0. );

        vp_gtov( Proj->Paper, X, Y, &PX, &PY );
        GridSnap( &PX, &PY );

        /* Turn off highlighting */
        ShowWarped();
        ShowWarpPoly();

        WarpPoly[2*WhichMove  ] = PX;
        WarpPoly[2*WhichMove+1] = PY;
        switch( WhichMove ) {
        case 1 :        case 6 :
        case 11 :       case 16 :
            WarpPoly[(2*WhichMove+36)%40] = PX;
            WarpPoly[(2*WhichMove+37)%40] = PY;
            break;
        }

        /* Turn highlighting back on */
        ResetWarp();
        ShowWarped();
        ShowWarpPoly();

        Moving = 0;
        break;

    case ACCEPT :
        ShowWarped();
        ShowWarpPoly();
        PopGadget();

        PushUndo();
        for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
            WarpOne( Sel->SL_Object, 1, 1 );
        }
        Repair();
        break;

    case REFRESH :
        UnSelect( 0 );
        ShowWarped();
        ShowWarpPoly();
        break;

    case CANCEL :
        if( Moving ) {
            SetEcho( Proj->Paper, LOC_NONE, 0.,0.,0.,0. );
            Moving = WhichMove = 0;
        }
        else {
            UnSelect( 0 );
            ShowWarped();
            ShowWarpPoly();
            PopGadget();
        }
        break;
    }
}


void DoWarp( void )
{
    if( !Proj->Selected )       return;

    SelectExtent( &WarpX, &WarpY, &WarpW, &WarpH );

    /* Set up warping polygon - initially same as bounding box */
    SET_IND( WarpPoly, 0 );
    SET_FLG( WarpPoly, 0, IND_SPLINE );
    WarpPoly[2] = WarpX;
    WarpPoly[3] = WarpY;
    WarpPoly[4] = (2*WarpX+WarpW)/3;
    WarpPoly[5] = WarpY;
    WarpPoly[6] = (WarpX+2*WarpW)/3;
    WarpPoly[7] = WarpY;
    WarpPoly[8] = WarpW;
    WarpPoly[9] = WarpY;
    SET_IND( WarpPoly, 5 );
    SET_FLG( WarpPoly, 5, IND_SPLINE );
    WarpPoly[12] = WarpW;
    WarpPoly[13] = WarpY;
    WarpPoly[14] = WarpW;
    WarpPoly[15] = (2*WarpY+WarpH)/3;
    WarpPoly[16] = WarpW;
    WarpPoly[17] = (WarpY+2*WarpH)/3;
    WarpPoly[18] = WarpW;
    WarpPoly[19] = WarpH;
    SET_IND( WarpPoly, 10 );
    SET_FLG( WarpPoly, 10, IND_SPLINE );
    WarpPoly[22] = WarpW;
    WarpPoly[23] = WarpH;
    WarpPoly[24] = (2*WarpW+WarpX)/3;
    WarpPoly[25] = WarpH;
    WarpPoly[26] = (WarpW+2*WarpX)/3;
    WarpPoly[27] = WarpH;
    WarpPoly[28] = WarpX;
    WarpPoly[29] = WarpH;
    SET_IND( WarpPoly, 15 );
    SET_FLG( WarpPoly, 15, IND_SPLINE );
    WarpPoly[32] = WarpX;
    WarpPoly[33] = WarpH;
    WarpPoly[34] = WarpX;
    WarpPoly[35] = (2*WarpH+WarpY)/3;
    WarpPoly[36] = WarpX;
    WarpPoly[37] = (WarpH+2*WarpY)/3;
    WarpPoly[38] = WarpX;
    WarpPoly[39] = WarpY;
    ResetWarp();

    /* Set up actual width/height */
    WarpW -= WarpX;     WarpH -= WarpY;

    /* Remove the highlighting from the selected objects */
    UnSelect( 0 );

    /* Draw the warp polygon */
    ShowWarpPoly();

    /* Highlight the objects */
    ShowWarped();

    /* Enter warp mode */
    PushGadget();
    CurrGadget = EM_WARP;
}


static void MakeColors( int Num )
{
    int
        i, New;

    New = Proj->NumColors + Num;
    if( New >= Proj->MaxColors ) {
        /* Allocate new colors */
        while( New >= Proj->MaxColors ) {
            Proj->MaxColors *= 2;
        }
        Proj->ColorMap = nrealloc( Proj->ColorMap, 4*Proj->MaxColors );
        Proj->ColorNames = nrealloc( Proj->ColorNames,
                                        Proj->MaxColors * sizeof(char *) );
        Proj->Trapping = nrealloc( Proj->Trapping,
                                Proj->MaxColors * 4 * sizeof(TRAP_TYPE) );
        for( i = Proj->NumColors; i < Proj->MaxColors; i++ ) {
            Proj->ColorNames[i] = 0;
        }
    }
    for( i = Proj->NumColors; i < New; i++ ) {
        Proj->ColorNames[i] = 0;
        Proj->Trapping[4*i  ] = 0;
        Proj->Trapping[4*i+1] = 0;
        Proj->Trapping[4*i+2] = 0;
        Proj->Trapping[4*i+3] = 0;
    }
    Proj->NumColors = New;
}


static void NewSpread( int o1, int o2, int f1, int f2 )
{
    int
        i, n1, n2, Steps, Steps2,
        c1, m1, y1, k1, /* Color of object 1 */
        c2, m2, y2, k2, /* Color of object 2 */
        cc, cm, cy, ck; /* Current color */

    Steps = f2 - f1 + 1;
    Steps2 = Steps / 2;
    c1 = Proj->ColorMap[o1][0]; m1 = Proj->ColorMap[o1][1];
    y1 = Proj->ColorMap[o1][2]; k1 = Proj->ColorMap[o1][3];
    c2 = Proj->ColorMap[o2][0]; m2 = Proj->ColorMap[o2][1];
    y2 = Proj->ColorMap[o2][2]; k2 = Proj->ColorMap[o2][3];
    for( i = f1, n1 = 0, n2 = Steps; i <= f2; i++, n1++, n2-- ) {
        cc = (n2*c1 + n1*c2 + Steps2) / Steps;
        cm = (n2*m1 + n1*m2 + Steps2) / Steps;
        cy = (n2*y1 + n1*y2 + Steps2) / Steps;
        ck = (n2*k1 + n1*k2 + Steps2) / Steps;
        Proj->ColorMap[i][0] = cc;
        Proj->ColorMap[i][1] = cm;
        Proj->ColorMap[i][2] = cy;
        Proj->ColorMap[i][3] = ck;
        if( i < STATIC_RGB ) {
            if( DoDither ) {
                UpdateColor( i );
            }
            Proj->LineColors[i] = FindOneColor( cc, cm, cy, ck );
        }
    }
}

#define B_STEPS         1
#define B_SPEED         2
#define B_START         3
#define B_END           4
#define B_FILLS         5
#define B_LINES         6
#define B_NEWCOLORS     7
#define B_LENGTH        8


static void StepClick( int E, ReqGadget *GList, int Which, int mx, int my )
{
    int
        Steps;

    Steps = GList[B_STEPS].IVal;
    if( Steps < 3 )     Steps = 3;
    Steps--;
    GList[B_START].IVal = (100 + Steps/2) / Steps;
    GList[B_END].IVal = 100 - GList[B_START].IVal;
    ModifyGad( GList, B_START );
    ModifyGad( GList, B_END );
}


void DoBlend( void )
{
    ObjectList
        Obj1, Obj2,
        NewObj;
    static char
        *Speeds[] = { "Const", "Accel", "Decel", "Sine", "ASine",0 };
    static ReqGadget
        GList[] = {
            { 20, 20, 220, 120, 0, "Blend", 0, EM_BLEND },
            { 80,  8,  80,  12, G_INTEGER|C_RELEASE, "Steps:", StepClick, 5 },
            { 80, 24,  80,  12, G_CYCLE, "Speed:", 0, 0, 0, Speeds },
            { 80, 40,  80,  12, G_HVAL_0, "Start %:", 0, 0, 100 },
            { 80, 56,  80,  12, G_HVAL_0, "End %:", 0, 100, 100 },
            { 20, 72,  80,  12, G_TOGGLE|S_SELECTED, "Fills" },
            {136, 72,  80,  12, G_TOGGLE, "Lines" },
            { 20, 88,  80,  12, G_TOGGLE, "New Colors" },
            {136, 88,  80,  12, G_TOGGLE, "Length Based" },
            { 20,104,  64,  12, G_BUTTON|M_OK, "OK" },
            {136,104,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    float
        *Points,        /* New points... */
        w1, w2,         /* Old weights... */
        t, t0, tot, inc; /* Current parametric value */
    int
        Type,           /* Type of blend */
        n, DoFills, DoLines,
        i, Steps,       /* Counter, # of steps */
        l1, l2,         /* Line color range */
        f1, f2,         /* Fill color range */
        FlipLines = 0, FlipFills = 0,   /* Flip color ranges? */
        NumLines,       /* Size of line color range */
        NumFills;       /* Size of fill color range */

    if( !Proj->Selected ||
        !Proj->Selected->SL_Next ||
        Proj->Selected->SL_Next->SL_Next )
    {
        Error( "Must select 2 objs", (char *)0 );
        return;
    }
    Obj1 = Proj->Selected->SL_Object;
    Obj2 = Proj->Selected->SL_Next->SL_Object;

    if( ((Obj1->OL_Header.OH_Kind != O_O_BEZ) &&
         (Obj1->OL_Header.OH_Kind != O_C_BEZ)) ||
        ((Obj2->OL_Header.OH_Kind != O_O_BEZ) &&
         (Obj2->OL_Header.OH_Kind != O_C_BEZ)) ||
        (Obj1->OL_Header.OH_Kind != Obj2->OL_Header.OH_Kind) )
    {
        Error( "Can only blend polys", (char *)0 );
        return;
    }

    if( (Obj1->OL_Header.OH_FStyle != F_COLOR) ||
        (Obj2->OL_Header.OH_FStyle != F_COLOR) )
    {
        NumFills = -1;
    }
    else {
        GList[B_FILLS].Flags &= ~S_DISABLED;
        f1 = Obj1->OL_Header.OH_FColor;
        f2 = Obj2->OL_Header.OH_FColor;
        if( f1 > f2 ) { i = f1; f1 = f2; f2 = i; FlipFills = 1; }
        NumFills = f2 - f1 + 1;
        if( NumFills <= 1 )     NumFills = -1;
    }

    if( NumFills < 0 ) {
        GList[B_FILLS].Flags |= S_DISABLED;
        GList[B_FILLS].Flags &= ~S_SELECTED;
    }

    if( Obj1->OL_Header.OH_EStyle != Obj2->OL_Header.OH_EStyle ) {
        NumLines = -2;
    }
    else {
        GList[B_LINES].Flags &= ~S_DISABLED;
        l1 = Obj1->OL_Header.OH_EColor;
        l2 = Obj2->OL_Header.OH_EColor;
        if( l1 > l2 ) { i = l1; l1 = l2; l2 = i; FlipLines = 1; }
        NumLines = l2 - l1 + 1;
        if( NumLines <= 1 )     NumLines = -2;
    }

    if( NumLines < 0 ) {
        GList[B_LINES].Flags |= S_DISABLED;
        GList[B_LINES].Flags &= ~S_SELECTED;
    }

    if( (NumLines > 0) && (NumLines == NumFills) ) {
        GList[B_STEPS].IVal = NumLines;
        GList[B_NEWCOLORS].Flags &= ~(S_SELECTED|S_DISABLED);
    }
    else if( NumFills > 0 ) {
        GList[B_STEPS].IVal = NumFills;
        GList[B_NEWCOLORS].Flags &= ~(S_SELECTED|S_DISABLED);
    }
    else {
        GList[B_NEWCOLORS].Flags |= (S_SELECTED|S_DISABLED);
    }

    Steps = GList[B_STEPS].IVal;
    if( Steps < 3 )     Steps = 3;
    Steps--;
    GList[B_START].IVal = (100 + Steps/2) / Steps;
    GList[B_END].IVal = 100 - GList[B_START].IVal;

    if( GetRequest( GList, 11 ) <= 0 )  return;

    Steps = GList[B_STEPS].IVal;
    if( !Steps )        return;
    Type = GList[B_SPEED].IVal;

    DoFills = (GList[B_FILLS].Flags & S_SELECTED) != 0;
    DoLines = (GList[B_LINES].Flags & S_SELECTED) != 0;

    /* Initialize the blend */
    InitBlend(  Obj1->OL_Data.O_Points, Obj1->OL_Header.OH_Size,
                Obj2->OL_Data.O_Points, Obj2->OL_Header.OH_Size,
                Obj1->OL_Header.OH_Kind == O_C_BEZ,
                (GList[B_LENGTH].Flags & S_SELECTED) != 0 );

    /* Create colors */
    if( GList[B_NEWCOLORS].Flags & S_SELECTED ) {
        /* Create new line and fill colors */
        if( DoFills ) {
            f1 = Proj->NumColors;
            f2 = f1 + Steps - 1;
            FlipFills = 0;
            MakeColors( Steps );
            NewSpread( Obj1->OL_Header.OH_FColor, Obj2->OL_Header.OH_FColor,
                        f1, f2 );
        }
        if( DoLines ) {
            l1 = Proj->NumColors;
            l2 = l1 + Steps - 1;
            FlipLines = 0;
            MakeColors( Steps );
            NewSpread( Obj1->OL_Header.OH_EColor, Obj2->OL_Header.OH_EColor,
                        l1, l2 );
        }
    }
    else {
        if( DoFills && (Steps != NumFills) ) {
            /* Create new fill colors */
            f1 = Proj->NumColors;
            f2 = f1 + Steps - 1;
            FlipFills = 0;
            MakeColors( Steps );
            NewSpread( Obj1->OL_Header.OH_FColor, Obj2->OL_Header.OH_FColor,
                        f1, f2 );
        }
        if( DoLines && (Steps != NumLines) ) {
            /* Create new line colors */
            l1 = Proj->NumColors;
            l2 = l1 + Steps - 1;
            FlipLines = 0;
            MakeColors( Steps );
            NewSpread( Obj1->OL_Header.OH_EColor, Obj2->OL_Header.OH_EColor,
                        l1, l2 );
        }
    }

    /* Actually do the blend */
    t0 = GList[B_START].IVal/100.;
    tot = (GList[B_END].IVal - GList[B_START].IVal) / 100.;
    if( Steps > 3 )     inc = tot / (Steps-3);
    else                inc = 0.;

    w1 = Obj1->OL_Header.OH_Weight;
    w2 = Obj2->OL_Header.OH_Weight;

    PushUndo();
    for( i = 1; i < (Steps-1); i++ ) {
        t = t0 + (i-1)*inc;
        switch( Type ) {
        case 0 :                        break;
        case 1 :        t = ACCEL(t);   break;
        case 2 :        t = DECEL(t);   break;
        case 3 :        t = SINE(t);    break;
        case 4 :        t = ARCSINE(t); break;
        }
        n = BlendStep( t, &Points );
        NewObj = nalloc( sizeof(struct _ol) );
        NewObj->OL_Header = Obj1->OL_Header;
        NewObj->OL_Header.OH_Size = n;
        NewObj->OL_Header.OH_Layer = Proj->CurrLayer;
        if( DoFills ) {
            if( FlipFills ) {
                NewObj->OL_Header.OH_FColor = f2 - i;
            }
            else {
                NewObj->OL_Header.OH_FColor = f1 + i;
            }
        }
        if( DoLines ) {
            if( FlipLines ) {
                NewObj->OL_Header.OH_EColor = l2 - i;
            }
            else {
                NewObj->OL_Header.OH_EColor = l1 + i;
            }
            NewObj->OL_Header.OH_Weight = ((Steps-i)*w1 + i*w2) / Steps;
        }
        NewObj->OL_Data.O_Points = Points;

        AddToTail( (void *)NewObj,
                        (void *)&Proj->LayerList[Proj->CurrLayer],
                        (void *)&Proj->LastList[Proj->CurrLayer] );
        AddUndoAction( U_DELETE, (void *)NewObj, (void *)0 );
        ObjExtent( NewObj,      &NewObj->OL_XMin, &NewObj->OL_YMin,
                                &NewObj->OL_XMax, &NewObj->OL_YMax, 1 );
        DisplayNew( NewObj, 0 );
    }
    FinishNew();

    Damage( Obj2->OL_XMin, Obj2->OL_YMin, Obj2->OL_XMax, Obj2->OL_YMax );
    ObjToTop( Obj2 );
    Repair();
}

/*** EOF effect.c ***/
