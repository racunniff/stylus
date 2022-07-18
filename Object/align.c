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

static void GetAlignPoint( ObjectList Obj, int AlignFrom, float *X, float *Y )
{
    switch( AlignFrom ) {
    case ALIGN_CENTER :
        *X = (Obj->OL_XMin + Obj->OL_XMax) / 2;
        *Y = (Obj->OL_YMin + Obj->OL_YMax) / 2;
        break;
    case ALIGN_UL :
        if( Proj->PaperMinX < Proj->PaperMaxX ) *X = Obj->OL_XMin;
        else                                    *X = Obj->OL_XMax;
        if( Proj->PaperMinY < Proj->PaperMaxY ) *Y = Obj->OL_YMin;
        else                                    *Y = Obj->OL_YMax;
        break;
    case ALIGN_UR :
        if( Proj->PaperMinX < Proj->PaperMaxX ) *X = Obj->OL_XMax;
        else                                    *X = Obj->OL_XMin;
        if( Proj->PaperMinY < Proj->PaperMaxY ) *Y = Obj->OL_YMin;
        else                                    *Y = Obj->OL_YMax;
        break;
    case ALIGN_LL :
        if( Proj->PaperMinX < Proj->PaperMaxX ) *X = Obj->OL_XMin;
        else                                    *X = Obj->OL_XMax;
        if( Proj->PaperMinY < Proj->PaperMaxY ) *Y = Obj->OL_YMax;
        else                                    *Y = Obj->OL_YMin;
        break;
    case ALIGN_LR :
        if( Proj->PaperMinX < Proj->PaperMaxX ) *X = Obj->OL_XMax;
        else                                    *X = Obj->OL_XMin;
        if( Proj->PaperMinY < Proj->PaperMaxY ) *Y = Obj->OL_YMax;
        else                                    *Y = Obj->OL_YMin;
        break;
    }
}



void RelAlign( SelectList List, int Across, int AlignFrom, int Interactive )
{
    SelectList
        Sel;
    float
        Row, Col,
        AX, AY, CX, CY;

    if( Proj->PaperMinX < Proj->PaperMaxX )     AX = FLOAT_INF;
    else                                        AX = -FLOAT_INF;
    if( Proj->PaperMinY < Proj->PaperMaxY )     AY = FLOAT_INF;
    else                                        AY = -FLOAT_INF;

    /* Get point to align to */
    for( Sel = List; Sel; Sel = Sel->SL_Next ) {
        GetAlignPoint( Sel->SL_Object, AlignFrom, &CX, &CY );
        if( Proj->PaperMinX < Proj->PaperMaxX ) {
            if( CX < AX )       { AX = CX; Row = CY; }
        }
        else {
            if( CX > AX )       { AX = CX; Row = CY; }
        }
        if( Proj->PaperMinY < Proj->PaperMaxY ) {
            if( CY < AY )       { AY = CY; Col = CX; }
        }
        else {
            if( CY > AY )       { AY = CY; Col = CX; }
        }
    }

    /* Align the objects */
    PushUndo();
    for( Sel = List; Sel; Sel = Sel->SL_Next ) {
        GetAlignPoint( Sel->SL_Object, AlignFrom, &CX, &CY );
        if( Across ) {
            MoveOne( Sel->SL_Object, 0.f, Row - CY, 1, Interactive );
        }
        else {
            MoveOne( Sel->SL_Object, Col - CX, 0.f, 1, Interactive );
        }
    }
    Repair();
}


static void ForceSnap( float *PX, float *PY )
{
    *PX = Proj->GridSize * (int)(*PX / Proj->GridSize);
    *PY = Proj->GridSize * (int)(*PY / Proj->GridSize);
}


static void AlignPoint( int DoHoriz, int DoVert, float *X, float *Y )
{
    float
        TX, TY;

    TX = *X;    TY = *Y;
    ForceSnap( &TX, &TY );
    if( DoHoriz )       *X = TX;
    if( DoVert )        *Y = TY;
}



/* TBD: Arexx for alignment? */
static void AlignOne(   ObjectList Obj,
                        int DoHoriz, int DoVert,
                        int Top, int Interactive        )
{
    ObjectList
        Curr, O;
    ObjText
        *T;
    float
        FX, FY;
    float
        *Points,
        OldDist, NewDist,
        X1, Y1, X2, Y2;
    int
        i, n;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_OTHER)      )
    {
        sprintf( ExtrnCmd, "%s OTHER %d",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj );
        CallRex( ExtrnCmd );
        return;
    }

    if( Top ) {
        /* Save old data */
        O = CopyObject( Obj, 0.f, 0.f );
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        X1 = Obj->OL_Data.O_Bits->XPos;
        Y1 = Obj->OL_Data.O_Bits->XPos;
        X2 = X1 + Obj->OL_Data.O_Bits->XSize;
        Y2 = Y1 + Obj->OL_Data.O_Bits->YSize;
        /* TBD: Rotation */
        AlignPoint( DoHoriz, DoVert, &X1, &Y1 );
        AlignPoint( DoHoriz, DoVert, &X2, &Y2 );
        Obj->OL_Data.O_Bits->XPos = X1;
        Obj->OL_Data.O_Bits->YPos = Y1;
        Obj->OL_Data.O_Bits->XSize = X2 - X1;
        Obj->OL_Data.O_Bits->YSize = Y2 - Y1;
        break;

    case O_EXTERNAL :
        AlignOne( Obj->OL_Data.O_Extern->Object, DoHoriz, DoVert, 0, Interactive );
        break;

    case O_MASK :
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Mask->Path;
        for( i = 0; i < n; i++ ) {
            if( !GET_IND( Points, i ) ) {
                AlignPoint( DoHoriz, DoVert, Points+2*i, Points+2*i+1 );
            }
        }
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            AlignOne( Curr, DoHoriz, DoVert, 0, Interactive );
        }
        break;

    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            AlignOne( Curr, DoHoriz, DoVert, 0, Interactive );
        }
        break;

    case O_TEXTPATH :
        n = Obj->OL_Data.O_TextPath->T_NumPath;
        Points = Obj->OL_Data.O_TextPath->T_Path;
        for( i = 0; i < n; i++ ) {
            if( !GET_IND( Points, i ) ) {
                AlignPoint( DoHoriz, DoVert, Points+2*i, Points+2*i+1 );
            }
        }
        break;

    case O_TEXT :
        T = Obj->OL_Data.O_Text;
        X1 = X2 = T->T_XPos;
        Y1 = X2 = T->T_YPos;
        AlignPoint( DoHoriz, DoVert, &X2, &Y2 );
        T->T_XPos = X2;
        T->T_YPos = Y2;
        X1 = X2 - X1;
        Y1 = Y2 - Y1;
        for( i = 0; i < 8; i += 2 ) {
            T->T_Bounds[i  ] += X1;
            T->T_Bounds[i+1] += Y1;
        }
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Points;
        for( i = 0; i < n; i++ ) {
            if( !GET_IND( Points, i ) ) {
                AlignPoint( DoHoriz, DoVert, Points+2*i, Points+2*i+1 );
            }
        }
        break;
    }

    if( Top ) {
        /* Copy it into the undo list */
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );

    if( Top ) {
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }
}


void GridAlign( SelectList Sel,
                int DoHoriz, int DoVert, int AlignFrom,
                int Interactive )
{
    float
        AX, AY, CX, CY;

    PushUndo();

    if( AlignFrom == ALIGN_ALL ) {
        for( /* NO INIT */; Sel; Sel = Sel->SL_Next ) {
            AlignOne( Sel->SL_Object, DoHoriz, DoVert, 1, Interactive );
        }
    }
    else {
        for( /* NO INIT */; Sel; Sel = Sel->SL_Next ) {
            GetAlignPoint( Sel->SL_Object, AlignFrom, &CX, &CY );
            AX = CX;    AY = CY;
            ForceSnap( &AX, &AY );
            if( !DoHoriz )      AX = CX;
            if( !DoVert )       AY = CY;
            MoveOne( Sel->SL_Object, AX - CX, AY - CY, 1, Interactive );
        }
    }

    Repair();
}

/*** EOF align.c ***/
