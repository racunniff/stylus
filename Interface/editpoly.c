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

#define DELTA   4               /* Pixels within which to click */

#define MOVE_GAD        10
#define BEFORE_GAD      20
#define AFTER_GAD       30
#define DELETE_GAD      40
#define CANCEL_GAD      50
#define SPLINE_GAD      60
#define USPLINE_GAD     70
#define MADJUST_GAD     80
#define BADJUST_GAD     90
#define AADJUST_GAD     100
#define JOIN_GAD        110
#define CUT_GAD         120
#define SPLIT_GAD       130
#define CURVE_GAD       140

static int
    Index = 0,
    MinPts,
    CurrAction = 0,
    NeedSplit = 0,
    InBez = 0;

static int
    GetAction( ObjectList, int, int, int ),
    ShowMenu( int X, int Y );
static void
    SetEcho2( float, float, float, float ),
    FindNeighbors( float *, int, int, int *, int *, int *, int * ),
    AddPopup( char *, int );

int DoMovePoint( int X, int Y )
{
    SelectList
        Curr;

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        switch( EditPoly( Curr->SL_Object, X, Y, 0 ) ) {
        case -1 :               /* Error */
            return 0;
        case 0 :                /* Not this object */
            continue;
        case 1 :                /* Not reachable? */
            return 0;
        case 2 :                /* Aha!!! */
            PolyObj = Curr->SL_Object;
            return 1;
        }
    }
    return 0;
}


void DoEditPoly( int VP, int Cmd, int X, int Y )
{
    int
        Done;
    SelectList
        Curr;

    Done = 0;
    for( Curr = Proj->Selected; Curr && !Done; Curr = Curr->SL_Next ) {
        Done = EditPoly( Curr->SL_Object, X, Y, 1 );
        switch( Done ) {
        case -1 :       return;
        case 0 :        continue;
        case 1 :        return;
        case 2 :        PolyObj = Curr->SL_Object;      break;
        }
    }
}


int EditPoly( ObjectList Obj, int MouseX, int MouseY, int CheckMenu )
{
    ObjectList
        O;
    int
        i, n, p0;
    void
        *nalloc();
    float
        *Points,
        *O_Points,
        **O_O_Points;
    int
        NumPoints;
    float
        X, Y;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_MASK :
        O_O_Points = &Obj->OL_Data.O_Mask->Path;
        O_Points = *O_O_Points;
        NumPoints = Obj->OL_Header.OH_Size;
        break;
    case O_O_BEZ :      case O_C_BEZ :
        O_O_Points = &Obj->OL_Data.O_Points;
        O_Points = *O_O_Points;
        NumPoints = Obj->OL_Header.OH_Size;
        break;
    case O_TEXTPATH :
        O_O_Points = &Obj->OL_Data.O_TextPath->T_Path;
        O_Points = *O_O_Points;
        NumPoints = Obj->OL_Data.O_TextPath->T_NumPath;
    }

    switch( CurrAction ) {
    case 0 :
        return GetAction( Obj, MouseX, MouseY, CheckMenu );

    case CURVE_GAD :
        EndEditPoly( 1 );
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void  *)O );
        vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );
        GridSnap( &X, &Y );
        Proj->Saved = 0;
        if( PointAnchPoly == 1 ) {
            n = 2*NumAnchPoly;
            AnchPoly[n-4] += X - AnchPoly[2];
            AnchPoly[n-3] += Y - AnchPoly[3];
            AnchPoly[4] += X - AnchPoly[2];
            AnchPoly[5] += Y - AnchPoly[3];
            AnchPoly[n-2] = AnchPoly[2] = X;
            AnchPoly[n-1] = AnchPoly[3] = Y;
        }
        else {
            n = 2*PointAnchPoly;
            AnchPoly[n-2] += X - AnchPoly[n];
            AnchPoly[n-1] += Y - AnchPoly[n+1];
            AnchPoly[n+6] += X - AnchPoly[n];
            AnchPoly[n+7] += Y - AnchPoly[n+1];
            AnchPoly[n] = AnchPoly[n+4] = X;
            AnchPoly[n+1] = AnchPoly[n+5] = Y;
        }
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        break;

    case SPLIT_GAD :
        EndEditPoly( 1 );
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );
        GridSnap( &X, &Y );
        Proj->Saved = 0;
        goto DoSplitGad;

    case MOVE_GAD :
        EndEditPoly( 1 );
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );
        GridSnap( &X, &Y );
        Proj->Saved = 0;
        Points = O_Points;

        for( i = p0 = 0; i < Index; i++ ) {
            if( GET_IND( Points, i ) && (GET_FLG( Points, i ) & IND_MOVETO) ) {
                p0 = i;
            }
        }

        if( NeedSplit ) {
            if( Index == (p0+1) ) {
                for( p0++; p0 < NumPoints; p0++ ) {
                    if( GET_IND( Points, p0 ) &&
                        (GET_FLG( Points, p0 ) & IND_MOVETO) )
                    {
                        break;
                    }
                }
                if(     (Points[2*Index] == Points[2*p0-2]) &&
                        (Points[2*Index+1] == Points[2*p0-1]) )
                {
                    O_Points[2*p0-2] = X;
                    O_Points[2*p0-1] = Y;
                }
            }
            else if(    (Index < (NumPoints - 2)) &&
                        GET_IND( Points, Index+1 ) &&
                        (GET_FLG( Points, Index+1 ) & IND_SPLINE)       )
            {
                if(     (Points[2*Index] == Points[2*Index+4]) &&
                        (Points[2*Index+1] == Points[2*Index+5]) )
                {
                    O_Points[2*Index+4] = X;
                    O_Points[2*Index+5] = Y;
                }
            }
        }

DoSplitGad :
        O_Points[ 2*Index     ] = X;
        O_Points[ 2*Index + 1 ] = Y;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        break;

    case BEFORE_GAD :
        EndEditPoly( 1 );
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );
        GridSnap( &X, &Y );
        Proj->Saved = 0;
        NumPoints++;
        Points = (float *)nalloc(2*NumPoints*sizeof(float));

        /* This is after the nalloc, in case it fails */
        switch( Obj->OL_Header.OH_Kind ) {
        case O_MASK :
        case O_O_BEZ :  case O_C_BEZ :
            Obj->OL_Header.OH_Size = NumPoints;
            break;
        case O_TEXTPATH :
            Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
            break;
        }

        for( i = 0; i < Index; i++ ) {
            Points[ 2*i     ] = O_Points[ 2*i     ];
            Points[ 2*i + 1 ] = O_Points[ 2*i + 1 ];
        }
        Points[ 2*Index     ] = X;
        Points[ 2*Index + 1 ] = Y;
        for( i = Index; i < (NumPoints - 1); i++ ) {
            Points[ 2*i + 2 ] = O_Points[ 2*i     ];
            Points[ 2*i + 3 ] = O_Points[ 2*i + 1 ];
        }
        nfree( O_Points );
        *O_O_Points = Points;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        break;

    case AFTER_GAD :
        EndEditPoly( 1 );
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );
        GridSnap( &X, &Y );
        Proj->Saved = 0;
        NumPoints++;
        Points = (float *)nalloc(2*NumPoints*sizeof(float));
        switch( Obj->OL_Header.OH_Kind ) {
        case O_MASK :
        case O_O_BEZ :  case O_C_BEZ :
            Obj->OL_Header.OH_Size = NumPoints;
            break;
        case O_TEXTPATH :
            Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
            break;
        }

        for( i = 0; i <= Index; i++ ) {
            Points[ 2*i     ] = O_Points[ 2*i     ];
            Points[ 2*i + 1 ] = O_Points[ 2*i + 1 ];
        }
        Points[ 2*Index + 2 ] = X;
        Points[ 2*Index + 3 ] = Y;
        for( i = Index + 1; i < (NumPoints - 1); i++ ) {
            Points[ 2*i + 2 ] = O_Points[ 2*i     ];
            Points[ 2*i + 3 ] = O_Points[ 2*i + 1 ];
        }
        nfree( O_Points );
        *O_O_Points = Points;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        break;

    }

    return 1;
} /* End EditPoly */


void EndEditPoly( int UnStack )
{
    SetEcho( Proj->Paper, LOC_NONE, 0., 0., 0., 0. );
    CurrAction = 0;
    if( Proj->FileName && *Proj->FileName ) {
        ProjTitle( Proj->FileName );
    }
    else {
        ProjTitle( "Untitled" );
    }
    if( UnStack )       PopGadget();
}

static void ClickButton(        int Event,
                                ReqGadget *GList, int i,
                                int x, int y    )
{
    GList[3].Flags |= S_SELECTED;
    ModifyGad( GList, 3 );
}


static int GetAction( ObjectList Obj, int MouseX, int MouseY, int CheckMenu )
{
    ObjectList
        O;
    int
        Ind, Size, Cmd,
        MinPoints, MaxPoints,
        B1, B2, A1, A2,
        i, p0, Done;
    double
        PX0, PY0,
        PX1, PY1,
        PX2, PY2,
        DX1, DY1,
        DX2, DY2,
        DX3, DY3,
        D1;
    float
        X, Y,
        X1, Y1;
    int16
        PX, PY, TN,
        CX, CY;
    void
        *nalloc();
    float
        *O_Points,
        **O_O_Points,
        *Points;
    int
        NumPoints;

    /* Find the point */
    vp_vtog( Proj->Paper, Obj->OL_XMin, Obj->OL_YMin, &PX, &PY );
    vp_vtog( Proj->Paper, Obj->OL_XMax, Obj->OL_YMax, &CX, &CY );
    if( PX > CX ) { TN = PX; PX = CX; CX = TN; }
    if( PY > CY ) { TN = PY; PY = CY; CY = TN; }

    PX -= DELTA;        PY -= DELTA;
    CX += DELTA;        CY += DELTA;
    if( (MouseX < PX) || (MouseX > CX) || (MouseY < PY) || (MouseY > CY) ) {
        /* Not within bounding box */
        return 0;
    }

    vp_gtov( Proj->Paper, MouseX, MouseY, &X, &Y );

    switch( Obj->OL_Header.OH_Kind ) {
    case O_O_BEZ :
        MinPts = 2;
        NumPoints = Obj->OL_Header.OH_Size;
        O_O_Points = &Obj->OL_Data.O_Points;
        O_Points = *O_O_Points;
        break;

    case O_MASK :
        MinPts = 3;
        NumPoints = Obj->OL_Header.OH_Size;
        O_O_Points = &Obj->OL_Data.O_Mask->Path;
        O_Points = *O_O_Points;
        break;

    case O_C_BEZ :
        MinPts = 3;
        NumPoints = Obj->OL_Header.OH_Size;
        O_O_Points = &Obj->OL_Data.O_Points;
        O_Points = *O_O_Points;
        break;

    case O_TEXTPATH :
        MinPts = 2;
        NumPoints = Obj->OL_Data.O_TextPath->T_NumPath;
        O_O_Points = &Obj->OL_Data.O_TextPath->T_Path;
        O_Points = *O_O_Points;
        break;

    case O_TEXT :
        if( !CheckMenu )        return 1;
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        (void)EditText( &Obj->OL_Data.O_Text->T_String );
        PushUndo();
        Obj->OL_Header.OH_Size = strlen( Obj->OL_Data.O_Text->T_String ) + 1;
        if( !Obj->OL_Data.O_Text->T_Font ) {
            return 1;
        }
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        fnt_bounds(     Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds   );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        return 1;
    default :
        return 0;
    }

    PX = MouseX;                PY = MouseY;
    Done = 0;
    Size = NumPoints;
    MinPoints = 0;
    for( Index = 0; Index < Size; Index++ ) {
        if( GET_IND( O_Points, Index ) ) {
            if( GET_FLG( O_Points, Index ) & IND_MOVETO ) {
                MinPoints = Index + 1;
            }
        }
        else {
            vp_vtog( Proj->Paper, O_Points[2*Index], O_Points[2*Index+1],
                                &CX, &CY );
            if( (abs( CX - PX ) < DELTA) && (abs( CY - PY ) < DELTA) ) {
                Done = 1;
                break;
            }
        }
    }

    if( !Done ) {
        if( Obj->OL_Header.OH_Kind == O_TEXTPATH ) {
            if( !CheckMenu )    return 1;
            O = CopyObject( Obj, 0., 0. );
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
            (void)EditText( &Obj->OL_Data.O_TextPath->T_String );
            PushUndo();
            Obj->OL_Header.OH_Size =
                        strlen( Obj->OL_Data.O_TextPath->T_String ) + 1;

            if( !Obj->OL_Data.O_TextPath->T_Font ) {
                return 1;
            }
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
            UnSelect( 0 );
            Repair();
            return 1;
        }
        else {
            return 0;
        }
    }

    Points = O_Points;
    for( i = p0 = 0; i < Index; i++ ) {
        if( GET_IND( Points, i ) && (GET_FLG( Points, i ) & IND_MOVETO) ) {
            p0 = i;
        }
    }

    for( NumAnchPoly = p0 + 1; NumAnchPoly < NumPoints; NumAnchPoly++ ) {
        if(      GET_IND( Points, NumAnchPoly ) &&
                (GET_FLG( Points, NumAnchPoly ) & IND_MOVETO)   )
        {
            break;
        }
    }

    if( (p0 == 0) || (GET_FLG( Points, p0 ) & IND_SPLINE) ) {
        AnchPoly = Points + 2*p0;
        PointAnchPoly = Index - p0;
        NumAnchPoly -= p0;
    }
    else {
        AnchPoly = Points + 2*p0 + 2;
        PointAnchPoly = Index - (p0 + 1);
        NumAnchPoly -= p0 + 1;
    }

    /* See what we have */
    InBez = 0;
    for( Ind = Index - 1; (Ind >= 0) && (Ind >= Index - 4); Ind-- ) {
        if(     GET_IND( Points, Ind ) &&
                (GET_FLG( Points, Ind ) & IND_SPLINE)   )
        {
            InBez = 1;
            break;
        }
    }

    NeedSplit = 0;
    if( InBez ) {
        if( Index == (p0+1) ) {
            for( p0++; p0 < NumPoints; p0++ ) {
                if(     GET_IND( Points, p0 ) &&
                        (GET_FLG( Points, p0 ) & IND_MOVETO)    )
                {
                    break;
                }
            }
            if( (Points[2*Index] == Points[2*p0-2]) &&
                (Points[2*Index+1] == Points[2*p0-1]) )
            {
                NeedSplit = 1;
            }
        }
        else if(        (Index < (Obj->OL_Header.OH_Size - 2)) &&
                GET_IND( Points, Index+1 ) &&
                (GET_FLG( Points, Index+1 ) & IND_SPLINE)       )
        {
            if( (Points[2*Index] == Points[2*Index+4]) &&
                (Points[2*Index+1] == Points[2*Index+5]) )
            {
                NeedSplit = 1;
            }
        }
    }

    if( !CheckMenu ) {
        Cmd = MOVE_GAD;
        goto CheckCommand;
    }

    AddPopup( "Move       ", MOVE_GAD );

    for( MaxPoints = Index; MaxPoints < Size; MaxPoints++ ) {
        if(     GET_IND( Points, MaxPoints ) &&
                (GET_FLG( Points, MaxPoints ) & IND_MOVETO)     )
        {
            break;      /* We found the beginning of the next subpolygon */
        }
    }

    if( InBez ) {
        AddPopup( "UnCurve    ", USPLINE_GAD );
        switch( Index - Ind ) {
        case 1 :
            if( GET_FLG( Points, Ind ) & IND_MOVETO ) {
                AddPopup( "Join Sub   ", JOIN_GAD );
            }
            else if( (Index > (MinPoints+2)) && (Index < (MaxPoints - 1)) ) {
                AddPopup( "Break Sub  ", CUT_GAD );
            }
            AddPopup( "Add Before ", BEFORE_GAD );
        case 2 :
            AddPopup( "Adjust     ", BADJUST_GAD );
            break;
        case 4 :
            AddPopup( "Add After  ", AFTER_GAD );
            if( Index < (MaxPoints-1) ) {
                if(     !GET_IND( Points, Ind+5 ) ||
                        (Points[2*Ind+10] != Points[2*Ind+2]) ||
                        (Points[2*Ind+11] != Points[2*Ind+3])   )
                {
                    AddPopup( "Make Curve ", SPLINE_GAD );
                }
            }
            else {
                if(     (Points[2*Ind+10] != Points[2*MinPoints]) ||
                        (Points[2*Ind+11] != Points[2*MinPoints+1])     )
                {
                    AddPopup( "Make Curve ", SPLINE_GAD );
                }
            }
        case 3 :
            AddPopup( "Adjust     ", AADJUST_GAD );
            break;
        }
    }
    else {
        AddPopup( "Add Before ", BEFORE_GAD );
        AddPopup( "Add After  ", AFTER_GAD );
        AddPopup( "Delete     ", DELETE_GAD );
        AddPopup( "Make Curve ", SPLINE_GAD );
        AddPopup( "Adjust     ", MADJUST_GAD );
        if(     (Index > 0) &&
                GET_IND( Points, Index-1 ) &&
                (GET_FLG( Points, Index-1 ) & IND_MOVETO)       )
        {
            AddPopup( "Join Sub   ", JOIN_GAD );
        }
        else if( (Index > (MinPoints+1)) && (Index < (MaxPoints-1)) ) {
            AddPopup( "Break Sub  ", CUT_GAD );
        }
    }

    if( NeedSplit ) {
        AddPopup( "Split Anch.", SPLIT_GAD );
        AddPopup( "Move Curve ", CURVE_GAD );
    }
    AddPopup( "Cancel     ", CANCEL_GAD );
    
    Cmd = ShowMenu( PX, PY );

CheckCommand :
    CurrAction = Cmd;
    switch( Cmd ) {
    case CURVE_GAD :
        SetEcho( Proj->Paper, LOC_CURVE, 0., 0., 0., 0. );
        break;
    case MOVE_GAD :
    case SPLIT_GAD :
        if( (Cmd != SPLIT_GAD) && NeedSplit ) {
            SetEcho( Proj->Paper, LOC_ANCH, 0., 0., 0., 0. );
        }
        else {
            SetEcho( Proj->Paper, LOC_POINT, 0., 0., 0., 0. );
        }
        break;

    case BEFORE_GAD :
        X = O_Points[2*((Index + Size - 1)%Size)     ];
        Y = O_Points[2*((Index + Size - 1)%Size) + 1 ];
        X1 = O_Points[ 2*Index     ];
        Y1 = O_Points[ 2*Index + 1 ];
        if( GET_IND( &X, 0 ) ) {
            X = O_Points[2*((Index + Size - 2)%Size)     ];
            Y = O_Points[2*((Index + Size - 2)%Size) + 1 ];
            Index--;
        }
        SetEcho2( X, Y, X1, Y1 );
        break;

    case AFTER_GAD :
        X = O_Points[ 2*Index     ];
        Y = O_Points[ 2*Index + 1 ];
        X1 = O_Points[ 2*((Index + 1) % Size)     ];
        Y1 = O_Points[ 2*((Index + 1) % Size) + 1 ];
        if( GET_IND( &X1, 0 ) ) {
            X1 = O_Points[ 2*((Index + 2)%Size)     ];
            Y1 = O_Points[ 2*((Index + 2)%Size) + 1 ];
        }
        SetEcho2( X, Y, X1, Y1 );
        break;

    case CUT_GAD :
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        if( GET_IND( O_Points, Index-1 ) ) {
            ADD_FLG( O_Points, Index-1, IND_MOVETO );
        }
        else {
            NumPoints++;
            Points = (float *)nalloc(2*NumPoints*sizeof(float));

            switch( Obj->OL_Header.OH_Kind ) {
            case O_MASK :
            case O_O_BEZ :      case O_C_BEZ :
                Obj->OL_Header.OH_Size = NumPoints;
                break;
            case O_TEXTPATH :
                Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
                break;
            }

            for( i = 0; i < Index; i++ ) {
                Points[ 2*i     ] = O_Points[ 2*i     ];
                Points[ 2*i + 1 ] = O_Points[ 2*i + 1 ];
            }
            SET_IND( Points, Index );
            SET_FLG( Points, Index, IND_MOVETO );
            for( i = Index; i < (NumPoints - 1); i++ ) {
                Points[ 2*i + 2 ] = O_Points[ 2*i     ];
                Points[ 2*i + 3 ] = O_Points[ 2*i + 1 ];
            }
            nfree( O_Points );
            *O_O_Points = Points;
        }

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;

    case JOIN_GAD :
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        CLR_FLG( O_Points, Index-1, IND_MOVETO );
        if( !GET_FLG( O_Points, Index-1 ) ) {
            NumPoints--;
            Points = (float *)nalloc(2*NumPoints*sizeof(float));

            switch( Obj->OL_Header.OH_Kind ) {
            case O_MASK :
            case O_O_BEZ :      case O_C_BEZ :
                Obj->OL_Header.OH_Size = NumPoints;
                break;
            case O_TEXTPATH :
                Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
                break;
            }

            for( i = 0; i < Index-1; i++ ) {
                Points[ 2 * i     ] = O_Points[ 2 * i     ];
                Points[ 2 * i + 1 ] = O_Points[ 2 * i + 1 ];
            }
            for( i = Index-1; i < NumPoints; i++ ) {
                Points[ 2 * i     ] = O_Points[ 2 * i + 2 ];
                Points[ 2 * i + 1 ] = O_Points[ 2 * i + 3 ];
            }
            nfree( O_Points );
            *O_O_Points = Points;
        }

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;

    case DELETE_GAD :
        if( NumPoints <= MinPts ) {
            EndEditPoly( 0 );
            return 1;
        }
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;
        NumPoints--;
        Points = (float *)nalloc(2*NumPoints*sizeof(float));

        switch( Obj->OL_Header.OH_Kind ) {
        case O_MASK :
        case O_O_BEZ :  case O_C_BEZ :
            Obj->OL_Header.OH_Size = NumPoints;
            break;
        case O_TEXTPATH :
            Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
            break;
        }

        for( i = 0; i < Index; i++ ) {
            Points[ 2 * i     ] = O_Points[ 2 * i     ];
            Points[ 2 * i + 1 ] = O_Points[ 2 * i + 1 ];
        }
        for( i = Index; i < NumPoints; i++ ) {
            Points[ 2 * i     ] = O_Points[ 2 * i + 2 ];
            Points[ 2 * i + 1 ] = O_Points[ 2 * i + 3 ];
        }
        nfree( O_Points );
        *O_O_Points = Points;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;

    case BADJUST_GAD :
        Points = O_Points;

        PX0 = (Points[2*Index]);        PY0 = (Points[2*Index+1]);
        FindNeighbors( Points, Size, Index, &B1, &B2, &A1, &A2 );
        PX1 = (Points[B1]);             PY1 = (Points[B1+1]);
        PX2 = (Points[B2]);             PY2 = (Points[B2+1]);

        DX3 = PX1 - PX2;        DY3 = PY1 - PY2;
        DX3 = DX3 * DX3;        DY3 = DY3 * DY3;

        if( DX3 == 0.0 && DY3 == 0.0 ) {
            FindNeighbors( Points, Size, Index-1, &B1, &B2, &A1, &A2 );
            PX1 = (Points[B1]);         PY1 = (Points[B1+1]);
            PX2 = (Points[B2]);         PY2 = (Points[B2+1]);

            DX3 = PX1 - PX2;    DY3 = PY1 - PY2;
            DX3 = DX3 * DX3;    DY3 = DY3 * DY3;
            if( DX3 == 0.0 && DY3 == 0.0 ) {
                EndEditPoly( 0 );
                return 1;
            }
        }

        DX1 = PX0 - PX1;        DY1 = PY0 - PY1;
        DX1 = DX1 * DX1;        DY1 = DY1 * DY1;

        D1 = sqrtf( DX1 + DY1 );
        D1 = 1.0 + D1 / sqrtf( DX3 + DY3 );

        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        Points[2*Index  ] = ( PX2 + D1 * (PX1 - PX2) );
        Points[2*Index+1] = ( PY2 + D1 * (PY1 - PY2) );

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;


    case AADJUST_GAD :
        Points = O_Points;

        PX0 = (Points[2*Index]);        PY0 = (Points[2*Index+1]);
        FindNeighbors( Points, Size, Index, &B1, &B2, &A1, &A2 );
        PX1 = (Points[A1]);             PY1 = (Points[A1+1]);
        PX2 = (Points[A2]);             PY2 = (Points[A2+1]);

        DX3 = PX1 - PX2;        DY3 = PY1 - PY2;
        DX3 = DX3 * DX3;        DY3 = DY3 * DY3;

        if( DX3 == 0.0 && DY3 == 0.0 ) {
            FindNeighbors( Points, Size, Index+1, &B1, &B2, &A1, &A2 );
            PX1 = (Points[A1]);         PY1 = (Points[A1+1]);
            PX2 = (Points[A2]);         PY2 = (Points[A2+1]);

            DX3 = PX1 - PX2;    DY3 = PY1 - PY2;
            DX3 = DX3 * DX3;    DY3 = DY3 * DY3;

            if( DX3 == 0.0 && DY3 == 0.0 ) {
                EndEditPoly( 0 );
                return 1;
            }
        }

        DX1 = PX0 - PX1;        DY1 = PY0 - PY1;
        DX1 = DX1 * DX1;        DY1 = DY1 * DY1;

        D1 = sqrtf( DX1 + DY1 );
        D1 = 1.0 + D1 / sqrtf( DX3 + DY3 );

        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        Points[2*Index  ] = ( PX2 + D1 * (PX1 - PX2) );
        Points[2*Index+1] = ( PY2 + D1 * (PY1 - PY2) );

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;


    case MADJUST_GAD :
        Points = O_Points;

        PX0 = (Points[2*Index]);        PY0 = (Points[2*Index+1]);
        FindNeighbors( Points, Size, Index, &B1, &B2, &A1, &A2 );
        PX1 = (Points[B1]);             PY1 = (Points[B1+1]);
        PX2 = (Points[A1]);             PY2 = (Points[A1+1]);

        DX1 = PX0 - PX1;        DY1 = PY0 - PY1;
        DX1 = DX1 * DX1;        DY1 = DY1 * DY1;
        DX2 = PX0 - PX2;        DY2 = PY0 - PY2;
        DX2 = DX2 * DX2;        DY2 = DY2 * DY2;

        if( DX1 == 0.0 && DX2 == 0.0 && DY1 == 0.0 && DY2 == 0.0 ) {
            EndEditPoly( 0 );
            return 1;
        }

        D1 = sqrtf( DX1 + DY1 );
        D1 = D1 / (D1 + sqrtf( DX2 + DY2 ));

        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        Points[2*Index  ] = ( PX1 + D1 * (PX2 - PX1) );
        Points[2*Index+1] = ( PY1 + D1 * (PY2 - PY1) );

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;

    case SPLINE_GAD :
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;
        PX0 = O_Points[2*Index  ]; PY0 = O_Points[2*Index+1];
        if( Index == (MaxPoints - 1) ) {
            /* Oops - adding at the end of the subpoly */
            NumPoints++;        /* Final point */
            if( GET_IND( O_Points, MinPoints ) ) {
                PX1 = O_Points[2*MinPoints+2]; PY1 = O_Points[2*MinPoints+3];
            }
            else {
                PX1 = O_Points[2*MinPoints]; PY1 = O_Points[2*MinPoints+1];
            }
        }
        else if( GET_IND( O_Points, Index+1 ) ) {
            NumPoints++;        /* Duplicate the point */
            PX1 = O_Points[2*Index+4]; PY1 = O_Points[2*Index+5];
        }
        else {
            PX1 = O_Points[2*Index+2]; PY1 = O_Points[2*Index+3];
        }
        NumPoints += 3; /* indicator, anchor1, anchor2 */
        if( InBez ) {
            /* Oops - need to add an extra point, also... */
            NumPoints++;
        }

        Points = (float *)nalloc(2*NumPoints*sizeof(float));

        switch( Obj->OL_Header.OH_Kind ) {
        case O_MASK :
        case O_O_BEZ :  case O_C_BEZ :
            Obj->OL_Header.OH_Size = NumPoints;
            break;
        case O_TEXTPATH :
            Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
            break;
        }

        for( i = 0; i < Index; i++ ) {
            Points[2*i  ] = O_Points[2*i  ];
            Points[2*i+1] = O_Points[2*i+1];
        }

        DX1 = (2*PX0 + PX1) / 3; DY1 = (2*PY0 + PY1) / 3;
        DX2 = (PX0 + 2*PX1) / 3; DY2 = (PY0 + 2*PY1) / 3;
        if( InBez ) {
            /* Copy the last point... */
            Points[2*i  ] = PX0; Points[2*i+1] = PY0;
            SET_IND( Points, i+1 );
            SET_FLG( Points, i+1, IND_SPLINE );
            Points[2*i+4] = PX0; Points[2*i+5] = PY0;
            Points[2*i+6] = DX1; Points[2*i+7] = DY1;
            Points[2*i+8] = DX2; Points[2*i+9] = DY2;
            Points[2*i+10] = PX1;Points[2*i+11] = PY1;
            i += 6;
            if( GET_IND( O_Points, Index+1 ) ) {
                for( ; i < NumPoints; i++ ) {
                    Points[2*i  ] = O_Points[2*i-10];
                    Points[2*i+1] = O_Points[2*i-9];
                }
            }
            else {
                for( ; i < NumPoints; i++ ) {
                    Points[2*i  ] = O_Points[2*i-8];
                    Points[2*i+1] = O_Points[2*i-7];
                }
            }
        }
        else {
            SET_IND( Points, i );
            SET_FLG( Points, i, IND_SPLINE );
            Points[2*i+2] = PX0; Points[2*i+3] = PY0;
            Points[2*i+4] = DX1; Points[2*i+5] = DY1;
            Points[2*i+6] = DX2; Points[2*i+7] = DY2;
            Points[2*i+8] = PX1; Points[2*i+9] = PY1;
            i += 5;
            if( GET_IND( O_Points, Index+1 ) ) {
                for( ; i < NumPoints; i++ ) {
                    Points[2*i  ] = O_Points[2*i-8];
                    Points[2*i+1] = O_Points[2*i-7];
                }
            }
            else {
                for( ; i < NumPoints; i++ ) {
                    Points[2*i  ] = O_Points[2*i-6];
                    Points[2*i+1] = O_Points[2*i-5];
                }
            }
        }
        nfree( O_Points );
        *O_O_Points = Points;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;


    case USPLINE_GAD :
        PushUndo();
        O = CopyObject( Obj, 0., 0. );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Proj->Saved = 0;

        if( Ind > MinPoints ) {
            /* Not at beginning... */
            p0 = Ind - 1;
        } 
        else {
            /* At beginning */
            p0 = MaxPoints - 1;
        }
        PX0 = Points[2*p0];     PY0 = Points[2*p0+1];
        PX1 = Points[2*Ind+2];  PY1 = Points[2*Ind+3];
        if( (PX0 == PX1) && (PY0 == PY1) ) {
            NumPoints--;        /* Also, delete 1 point */
        }
        NumPoints -= 3; /* Indicator, two anchors */

        Points = (float *)nalloc(2*NumPoints*sizeof(float));

        switch( Obj->OL_Header.OH_Kind ) {
        case O_MASK :
        case O_O_BEZ :  case O_C_BEZ :
            Obj->OL_Header.OH_Size = NumPoints;
            break;
        case O_TEXTPATH :
            Obj->OL_Data.O_TextPath->T_NumPath = NumPoints;
            break;
        }

        for( i = 0; i < Ind; i++ ) {
            Points[ 2 * i     ] = O_Points[ 2 * i     ];
            Points[ 2 * i + 1 ] = O_Points[ 2 * i + 1 ];
        }

        if( (PX0 != PX1) || (PY0 != PY1) ) {
            Points[2*i  ] = O_Points[2*i+2];
            Points[2*i+1] = O_Points[2*i+3];
            Points[2*i+2] = O_Points[2*i+8];
            Points[2*i+3] = O_Points[2*i+9];
            i += 2;
            for( ; i < NumPoints; i++ ) {
                Points[2*i  ] = O_Points[2*i+6];
                Points[2*i+1] = O_Points[2*i+7];
            }
        }
        else {
            Points[2*i  ] = O_Points[2*i+8];
            Points[2*i+1] = O_Points[2*i+9];
            i++;
            for( ; i < NumPoints; i++ ) {
                Points[2*i  ] = O_Points[2*i+8];
                Points[2*i+1] = O_Points[2*i+9];
            }
        }

        nfree( O_Points );
        *O_O_Points = Points;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax,   1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        UnSelect( 0 );
        Repair();
        EndEditPoly( 0 );
        return 1;
        break;

    case CANCEL_GAD :
        EndEditPoly( 0 );
        return 1;
        break;

    }                   /* End switch */
    ScreenTitle( "Polygon Edit Mode" );
    PushGadget();
    CurrGadget = EM_EDIT;
    return 2;
}


static void SetEcho2( float X, float Y, float X1, float Y1 )
{
    if( (X == X1) && (Y == Y1) ) {
        SetEcho( Proj->Paper, LOC_LINE, X, Y, 0., 0. );
    }
    else {
        SetEcho( Proj->Paper, LOC_2LINE, X, Y, X1, Y1 );
    }
}


static void FindNeighbors( float *Poly, int Size, int Which,
                                int *B1, int *B2, int *A1, int *A2 )
{
    if( GET_IND( Poly, (Which + Size - 1)%Size ) ) {
        *B1 = 2*((Which + Size - 2)%Size);
        *B2 = 2*((Which + Size - 3)%Size);
    }
    else if( GET_IND( Poly, (Which + Size - 2)%Size ) ) {
        *B1 = 2*((Which + Size - 1)%Size);
        *B2 = 2*((Which + Size - 3)%Size);
    }
    else {
        *B1 = 2*((Which + Size - 1)%Size);
        *B2 = 2*((Which + Size - 2)%Size);
    }
    if( GET_IND( Poly, (Which + 1)%Size ) ) {
        *A1 = 2*((Which + 2)%Size);
        *A2 = 2*((Which + 3)%Size);
    }
    else if( GET_IND( Poly, (Which + 2) % Size ) ) {
        *A1 = 2*((Which + 1)%Size);
        *A2 = 2*((Which + 3)%Size);
    }
    else {
        *A1 = 2*((Which + 1)%Size);
        *A2 = 2*((Which + 2)%Size);
    }
}


#define TEXT_W  100
#define TEXT_H  16

static ReqGadget
    GList[14];
static int
    GadSelected,
    NumGad = 1,
    CurrYSize = 2;

static void HitButton( int Event, ReqGadget *GList, int Which, int x, int y )
{
    GadSelected = Which;
}


static void AddPopup( char *Message, int Value )
{
    GList[NumGad].Left = 4;
    GList[NumGad].Top = CurrYSize;
    GList[NumGad].Width = TEXT_W - 4;
    GList[NumGad].Height = 12;
    GList[NumGad].Flags = G_BUTTON|M_OK|C_RELEASE;
    GList[NumGad].Label = Message;
    GList[NumGad].IVal = Value;
    GList[NumGad].Callback = HitButton;
    NumGad++;
    CurrYSize += TEXT_H;
}


static int ShowMenu( int X, int Y )
{
    CurrYSize += 2;

    GList[0].Width = TEXT_W + 4;
    GList[0].Height = CurrYSize;
    GList[0].IVal = EM_EDIT;

    CenterRequest( GList, X, Y );

    if( !GetRequest( GList, NumGad ) ) {
        NumGad = 1;     CurrYSize = 2;
        return CANCEL_GAD;
    }

    NumGad = 1;         CurrYSize = 2;

    return (int)GList[GadSelected].IVal;
}



/*** EOF editpoly.c ***/
