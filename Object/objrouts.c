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
#include "raster.h"

void FreeList( ObjectList OList )
{
    ObjectList
        Curr,
        Temp;
    RasterEntry
        *Rast;

    if( !OList )        return;

    for( Curr = OList; Curr; Curr = Temp ) {
        switch( Curr->OL_Header.OH_Kind ) {
        case O_BITMAP :
            Rast = RasterCache + Curr->OL_Data.O_Bits->ID;
            if( --Rast->RefCount <= 0 ) {
                FreeMem(        Rast->Bits,
                                RASSIZE( Rast->Width, Rast->Height ) );
                nfree( Rast->PathName );
                Rast->RefCount = 0;
                Rast->PathName = 0;
                Rast->Bits = 0;
            }
            nfree( Curr->OL_Data.O_Bits );
            break;
        case O_EXTERNAL :
            FreeList( Curr->OL_Data.O_Extern->Object );
            nfree( Curr->OL_Data.O_Extern->CallBack );
            nfree( Curr->OL_Data.O_Extern );
            break;
        case O_GROUP :
            FreeList( Curr->OL_Data.O_Objs );
            break;
        case O_TEXTPATH :
            nfree( Curr->OL_Data.O_TextPath->T_String );
            nfree( Curr->OL_Data.O_TextPath->T_Path );
            nfree( Curr->OL_Data.O_TextPath );
            break;
        case O_TEXT :
            nfree( Curr->OL_Data.O_Text->T_String );
            nfree( Curr->OL_Data.O_Text );
            break;
        case O_O_BEZ :
        case O_C_BEZ :
            nfree( Curr->OL_Data.O_Points );
            break;
        case O_MASK :
            nfree( Curr->OL_Data.O_Mask->Path );
            FreeList( Curr->OL_Data.O_Mask->Contents );
            nfree( Curr->OL_Data.O_Mask );
        }
        Temp = Curr->OL_Next;
        nfree( Curr );
    }
}


void FreeAll( void )
{
    int
        Layer;

    for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
        FreeList( Proj->LayerList[Layer] );
        Proj->LayerList[Layer] = Proj->LastList[Layer] = (ObjectList)0;
    }
}


static void MiterExtent(        ObjectList Obj, float *XMin, float *YMin,
                                                float *XMax, float *YMax )
{
    float
        TMinX, TMinY, TMaxX, TMaxY;
    int
        SaveWYSIWYG,
        SavePixels,
        SaveInterp;

    static struct _drv
        NullDrv = {
            (void (*)( Driver, void *, int ))AmiNull,
            (void (*)( Driver, int, int, int, int ))AmiNull,
            0,          /* PolyLine */
            0,          /* DefFont */
            0,          /* DrawChar */
            0,          /* DefRast */
            0,          /* Raster */
            (void (*)( Driver, int, int, int, int ))AmiNull,
            (void (*)( Driver, int, int, int ))AmiNull,
            0,          /* ClipPath */
            0,          /* EndClip */
            0,          /* NewTile */
            0,          /* NewPage */
            0,          /* Abort */
            100, 100,           /* XDPI, YDPI */
            0, 0, 500, 500,     /* Curr[XY]Pos, Curr[XY]Size */
            0, 0, 1, 1,         /* Rem[XY]Size, Num[HV] */
            0,                  /* GradQuality */
            DC_COLORS,          /* Capabilities */
        };
    static int
        NullVP = -1;

    if( NullVP < 0 ) {
        NullVP = vp_create( &NullDrv, 0, 0, 100, 100 );
    }

    SavePixels = SplinePixels;
    SaveInterp = NumInterp;
    SaveWYSIWYG = WYSIWYG;
    SplinePixels = 0;
    NumInterp = 20;
    WYSIWYG = WYSIWYG_WIRE;

    vp_scale( NullVP, Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX );
    vp_setminmax( &TMinX, &TMinY, &TMaxX, &TMaxY );

    DisplayOne( NullVP, &NullDrv, Obj, 0, 0 );

    vp_setminmax( (void *)0, (void *)0, (void *)0, (void *)0 );

    if( TMinX < *XMin ) *XMin = TMinX;
    if( TMaxX > *XMax ) *XMax = TMaxX;
    if( TMinY < *YMin ) *YMin = TMinY;
    if( TMaxY > *YMax ) *YMax = TMaxY;

    SplinePixels = SavePixels;
    NumInterp = SaveInterp;
    WYSIWYG = SaveWYSIWYG;
}


void ObjExtent( ObjectList Obj, float *XMin, float *YMin,
                                float *XMax, float *YMax,       int Top )
{
    int
        i;
    ObjectList
        Curr;
    float
        TY,
        Poly[8],
        *PPoints;

    if( Top ) {
        *XMin = *YMin = 1000000.;
        *XMax = *YMax = -1000000.;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        *XMin = Obj->OL_Data.O_Bits->XPos;
        *YMin = Obj->OL_Data.O_Bits->YPos;
        *XMax = *XMin + Obj->OL_Data.O_Bits->XSize;
        *YMax = *YMin + Obj->OL_Data.O_Bits->YSize;
        break;
    case O_EXTERNAL :
        ObjExtent( Obj->OL_Data.O_Extern->Object, XMin, YMin, XMax, YMax, 0 );
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            ObjExtent( Curr, XMin, YMin, XMax, YMax, 0 );
        }
        break;
    case O_TEXTPATH :
        PPoints = Obj->OL_Data.O_TextPath->T_Path;
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( GET_IND( PPoints, i ) ) continue;
            if( PPoints[2*i  ] < *XMin )        *XMin = PPoints[2*i  ];
            if( PPoints[2*i+1] < *YMin )        *YMin = PPoints[2*i+1];
            if( PPoints[2*i  ] > *XMax )        *XMax = PPoints[2*i  ];
            if( PPoints[2*i+1] > *YMax )        *YMax = PPoints[2*i+1];
        }
        TY = (3*Obj->OL_Data.O_TextPath->T_YSize)/4;
        if( TY < 0 )    TY = -TY;

        *XMin -= TY;    *YMin -= TY;
        *XMax += TY;    *YMax += TY;
        if(     ((Obj->OL_Header.OH_EJoin & J_MASK) == J_MITER) &&
                Obj->OL_Header.OH_Weight ) {
            MiterExtent( Obj, XMin, YMin, XMax, YMax );
        }
        else {
            TY = Obj->OL_Header.OH_Weight/2;
            if( TY < 0 )        TY = -TY;
            *XMin -= TY;            *YMin -= TY;
            *XMax += TY;            *YMax += TY;
        }
        break;
    case O_TEXT :
        MakeTextBox( Obj, Poly );
        for( i = 0; i < 4; i++ ) {
            if( Poly[2*i  ] < *XMin )   *XMin = Poly[2*i  ];
            if( Poly[2*i+1] < *YMin )   *YMin = Poly[2*i+1];
            if( Poly[2*i  ] > *XMax )   *XMax = Poly[2*i  ];
            if( Poly[2*i+1] > *YMax )   *YMax = Poly[2*i+1];
        }
        if(     ((Obj->OL_Header.OH_EJoin & J_MASK) == J_MITER) &&
                Obj->OL_Header.OH_Weight ) {
            MiterExtent( Obj, XMin, YMin, XMax, YMax );
        }
        else {
            TY = Obj->OL_Header.OH_Weight/2;
            if( TY < 0 )        TY = -TY;
            *XMin -= TY;            *YMin -= TY;
            *XMax += TY;            *YMax += TY;
        }
        break;
    case O_MASK :
        PPoints = Obj->OL_Data.O_Mask->Path;
        goto Calc;
    case O_O_BEZ :
    case O_C_BEZ :
        PPoints = Obj->OL_Data.O_Points;
Calc :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( GET_IND( PPoints, i ) ) continue;
            if( PPoints[2*i  ] < *XMin )        *XMin = PPoints[2*i  ];
            if( PPoints[2*i+1] < *YMin )        *YMin = PPoints[2*i+1];
            if( PPoints[2*i  ] > *XMax )        *XMax = PPoints[2*i  ];
            if( PPoints[2*i+1] > *YMax )        *YMax = PPoints[2*i+1];
        }
        if(     ((Obj->OL_Header.OH_EJoin & J_MASK) == J_MITER) &&
                Obj->OL_Header.OH_Weight ) {
            MiterExtent( Obj, XMin, YMin, XMax, YMax );
        }
        else {
            TY = Obj->OL_Header.OH_Weight/2;
            if( TY < 0 )        TY = -TY;
            *XMin -= TY;            *YMin -= TY;
            *XMax += TY;            *YMax += TY;
        }
        break;
    }
}


void BreakOne( ObjectList Src )
{
    ObjectList
        Obj;
    float
        *OPoints,
        *Points;
    int
        Layer, p0, i, j, n;

    if(         (Src->OL_Header.OH_Kind != O_O_BEZ) &&
                (Src->OL_Header.OH_Kind != O_C_BEZ)     )
        return;

    Layer = Src->OL_Header.OH_Layer;

    /* Remove the object from the display list */
    Damage( Src->OL_XMin, Src->OL_YMin, Src->OL_XMax, Src->OL_YMax );
    DeleteElem( (void *)Src,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
    AddUndoAction( U_UNDELETE, (void *)Src, (void *)0 );

    /* Break the object */
    n = Src->OL_Header.OH_Size;
    OPoints = Src->OL_Data.O_Points;
    for( i = p0 = 0; i < n; i++ ) {
        if(     (i != p0) &&
                GET_IND( OPoints, i ) &&
                (GET_FLG( OPoints, i ) & IND_MOVETO)    )
        {
            Points = nalloc( 2*(i-p0)*sizeof(float) );
            for( j = p0; j < i; j++ ) {
                Points[2*(j-p0)] = OPoints[2*j];
                Points[2*(j-p0)+1] = OPoints[2*j+1];
            }
            if( GET_IND( Points, 0 ) ) {
                CLR_FLG( Points, 0, IND_MOVETO );
            }

            Obj = nalloc( sizeof( struct _ol ) );
            Obj->OL_Header = Src->OL_Header;
            Obj->OL_Header.OH_Size = i - p0;
            Obj->OL_Data.O_Points = Points;

            AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );
            AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

            ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
            Damage(     Obj->OL_XMin, Obj->OL_YMin,
                        Obj->OL_XMax, Obj->OL_YMax );
            if( !(GET_FLG( OPoints, i ) & IND_SPLINE) ) {
                i++;
            }
            p0 = i;
        }
    }
    Points = nalloc( 2*(n-p0)*sizeof(float) );
    for( j = p0; j < n; j++ ) {
        Points[2*(j-p0)] = OPoints[2*j];
        Points[2*(j-p0)+1] = OPoints[2*j+1];
    }
    if( GET_IND( Points, 0 ) ) {
        CLR_FLG( Points, 0, IND_MOVETO );
    }
    Obj = nalloc( sizeof( struct _ol ) );
    Obj->OL_Header = Src->OL_Header;
    Obj->OL_Header.OH_Size = n - p0;
    Obj->OL_Data.O_Points = Points;

    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax, 1 );
    Damage(     Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


ObjectList JoinObjs( SelectList List, int Interactive )
{
    SelectList
        Sel, Next;
    ObjectList
        Src, Obj;
    float
        *OPoints,
        *Points;
    int
        Layer,
        i, j, n, total;

    if( Interactive ) {
        PushUndo();
    }

    Obj = 0;    total = 0;
    for( Sel = List; Sel; Sel = Sel->SL_Next ) {
        Src = Sel->SL_Object;
        if(     (Src->OL_Header.OH_Kind != O_O_BEZ) &&
                (Src->OL_Header.OH_Kind != O_C_BEZ) )
        {
            continue;
        }
        if( !Obj ) {
            Obj = nalloc( sizeof( struct _ol ) );
            Obj->OL_Header = Src->OL_Header;
        }
        if( total ) {
            if( !GET_IND( Src->OL_Data.O_Points, 0 ) ) {
                total++;
            }
        }
        total += Src->OL_Header.OH_Size;
    }

    Points = nalloc( 2*total*sizeof(float) );
    i = 0;

    for( Sel = List; Sel; Sel = Next ) {
        Src = Sel->SL_Object;
        if(     (Src->OL_Header.OH_Kind != O_O_BEZ) &&
                (Src->OL_Header.OH_Kind != O_C_BEZ) )
        {
            Next = Sel->SL_Next;
            nfree( Sel );
            continue;
        }

        Layer = Src->OL_Header.OH_Layer;

        /* Remove the object from the display list */
        Damage( Src->OL_XMin, Src->OL_YMin, Src->OL_XMax, Src->OL_YMax );
        DeleteElem( (void *)Src,        (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );

        /* Add this object to the final object */
        n = Src->OL_Header.OH_Size;
        OPoints = Src->OL_Data.O_Points;

        if( i > 0 ) {
            SET_IND( Points, i );
            if( GET_IND( OPoints, 0 ) ) {
                SET_FLG( Points, i, GET_FLG( OPoints, 0 ) | IND_MOVETO );
                j = 1;
            }
            else {
                SET_FLG( Points, i, IND_MOVETO );
                j = 0;
            }
            i++;
        }
        else {
            j = 0;
        }

        for( ; j < n; i++, j++ ) {
            Points[2*i] = OPoints[2*j];
            Points[2*i+1] = OPoints[2*j+1];
        }
        if( Interactive ) {
            HighlightObject( Src );
        }

        AddUndoAction( U_UNDELETE, (void *)Src, (void *)0 );

        Next = Sel->SL_Next;
        nfree( Sel );
    }

    if( Interactive ) {
        Proj->Selected = Proj->LastSelect = 0;
    }

    if( !Obj )  return 0;

    Obj->OL_Data.O_Points = Points;
    Obj->OL_Header.OH_Size = i;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;
    Layer = Proj->CurrLayer;

    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );

    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax, 1 );
    Damage(     Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

    if( Interactive ) {
        Repair();
    }

    return Obj;
}


void UnsmoothOne( ObjectList Obj, int Undo )
{
    ObjectList
        O;
    int
        i, j, k;
    float
        *Points;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
    case O_GROUP :
    case O_TEXT :
    case O_TEXTPATH :
    case O_EXTERNAL :
    case O_MASK :
        break;
    case O_C_BEZ :
    case O_O_BEZ :
        if( Undo ) {
            /* Copy the points for undo */
            O = CopyObject( Obj, 0., 0. );
        }

        Points = Obj->OL_Data.O_Points;
        for( i = j = 0; j < Obj->OL_Header.OH_Size; ) {
            if( GET_IND( Points, j ) ) {
                k = i;
                if( GET_FLG( Points, j ) & IND_MOVETO ) {
                    SET_IND( Points, i );
                    SET_FLG( Points, i, IND_MOVETO );
                    k = i++;
                }
                if( GET_FLG( Points, j ) & IND_SPLINE ) {
                    if(         (GET_FLG( Points, j ) & IND_MOVETO) ||
                                (i < 1) ||
                                ((Points[2*j+2] != Points[2*k-2]) ||
                                 (Points[2*j+3] != Points[2*k-1]) ) )
                    {
                        Points[2*i  ] = Points[2*j+2];
                        Points[2*i+1] = Points[2*j+3];
                        Points[2*i+2] = Points[2*j+8];
                        Points[2*i+3] = Points[2*j+9];
                        i += 2; j += 5;
                    }
                    else {
                        Points[2*i  ] = Points[2*j+8];
                        Points[2*i+1] = Points[2*j+9];
                        i += 1; j += 5;
                    }
                }
                else {
                    Points[2*i  ] = Points[2*j+2];
                    Points[2*i+1] = Points[2*j+3];
                    i++;        j += 2;
                }
            }
            else {
                Points[2*i  ] = Points[2*j];
                Points[2*i+1] = Points[2*j+1];
                i++;    j++;
            }
        }

        if( Undo ) {
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        }

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

        if(             (Obj->OL_Header.OH_Kind == O_C_BEZ)     &&
                        (Points[0] == Points[2*i - 2])          &&
                        (Points[1] == Points[2*i - 1])          )
            Obj->OL_Header.OH_Size = i - 1;
        else
            Obj->OL_Header.OH_Size = i;

        /* Update the extents */
        ObjExtent(       Obj,   &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        break;
    }
}


void SmoothOne( ObjectList Obj, int Undo )
{
    float
        *Points,
        *Res, *Points1;
    ObjectList
        O;
    int
        i, j, k, p0, n, n1, tot;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
    case O_EXTERNAL :
    case O_GROUP :
    case O_TEXT :
    case O_TEXTPATH :
    case O_MASK :
        break;
    case O_C_BEZ :
    case O_O_BEZ :
        if( Undo ) {
            O = CopyObject( Obj, 0., 0. );
        }

        /* First unsmooth the object */
        Points = Obj->OL_Data.O_Points;
        for( i = j = 0; j < Obj->OL_Header.OH_Size; ) {
            if( GET_IND( Points, j ) ) {
                k = i;
                if( GET_FLG( Points, j ) & IND_MOVETO ) {
                    SET_IND( Points, i );
                    SET_FLG( Points, i, IND_MOVETO );
                    k = i++;
                }
                if( GET_FLG( Points, j ) & IND_SPLINE ) {
                    if(         (GET_FLG( Points, j ) & IND_MOVETO) ||
                                (i < 1) ||
                                ((Points[2*j+2] != Points[2*k-2]) ||
                                 (Points[2*j+3] != Points[2*k-1]) ) )
                    {
                        Points[2*i  ] = Points[2*j+2];
                        Points[2*i+1] = Points[2*j+3];
                        Points[2*i+2] = Points[2*j+8];
                        Points[2*i+3] = Points[2*j+9];
                        i += 2; j += 5;
                    }
                    else {
                        Points[2*i  ] = Points[2*j+8];
                        Points[2*i+1] = Points[2*j+9];
                        i += 1; j += 5;
                    }
                }
                else {
                    Points[2*i  ] = Points[2*j+2];
                    Points[2*i+1] = Points[2*j+3];
                    i++;        j += 2;
                }
            }
            else {
                Points[2*i  ] = Points[2*j];
                Points[2*i+1] = Points[2*j+1];
                i++;    j++;
            }
        }

        if( Undo ) {
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        }

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

        if(             (Obj->OL_Header.OH_Kind == O_C_BEZ)     &&
                        (Points[0] == Points[2*i - 2])          &&
                        (Points[1] == Points[2*i - 1])          )
            i--;


        /* Next, resmooth it */
        k = i; n = 0;
        for( i = p0 = 0; i < k; i++ ) {
            if( GET_IND( Points, i ) ) {
                n += 5*(i - p0 - (Obj->OL_Header.OH_Kind == O_O_BEZ));
                p0 = i + 1;
            }
        }
        n += 5*(k - p0 - (Obj->OL_Header.OH_Kind == O_O_BEZ));

        tot = 0;
        Res = nalloc( 2*n*sizeof(float) );
        for( i = p0 = 0; i < k; i++ ) {
            if( GET_IND( Points, i ) ) {
                Points1 = vp_interpolate( Points + 2*p0, i - p0,
                                        Obj->OL_Header.OH_Kind == O_C_BEZ );
                if( tot ) {
                    ADD_FLG( Points1, 0, IND_MOVETO );
                }
                n1 = 5*(i - p0 - (Obj->OL_Header.OH_Kind == O_O_BEZ));
                for( j = 0; j < n1; j++ ) {
                    Res[2*(tot+j)] = Points1[2*j];
                    Res[2*(tot+j)+1] = Points1[2*j+1];
                }
                nfree( Points1 );
                tot += n1;
                p0 = i + 1;
            }
        }
        Points1 = vp_interpolate( Points + 2*p0, k - p0,
                                Obj->OL_Header.OH_Kind == O_C_BEZ );
        if( tot ) {
            ADD_FLG( Points1, 0, IND_MOVETO );
        }
        n1 = 5*(k - p0 - (Obj->OL_Header.OH_Kind == O_O_BEZ));
        for( j = 0; j < n1; j++ ) {
            Res[2*(tot+j)] = Points1[2*j];
            Res[2*(tot+j)+1] = Points1[2*j+1];
        }
        nfree( Points1 );

        nfree( Obj->OL_Data.O_Points );
        Obj->OL_Data.O_Points = Res;

        Obj->OL_Header.OH_Size = n;

        /* Update the extents */
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        break;
    }
}


static void SetCopyLayer( ObjectList Obj )
{
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_MASK :
        for( Obj = Obj->OL_Data.O_Mask->Contents; Obj; Obj = Obj->OL_Next ) {
            SetCopyLayer( Obj );
        }
        break;
    case O_GROUP :
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            SetCopyLayer( Obj );
        }
        break;
    case O_EXTERNAL :
        SetCopyLayer( Obj->OL_Data.O_Extern->Object );
        break;
    }
}


void CopyOne( ObjectList Obj, float PX, float PY, int Interactive )
{
    if(         Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_CLONE)      ) {
        sprintf( ExtrnCmd, "%s CLONE %d %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY) );
        CallRex( ExtrnCmd );
        return;
    }

    Obj = CopyObject( Obj, PX, PY );
    SetCopyLayer( Obj );

    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );
    AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

    DisplayNew( Obj, 0 );
}


void MakeACopyInto( ObjectList Obj, float PX, float PY, ObjectPtr *O )
{
    static ObjMask
        *Mask;
    static ObjExtern
        *Ext;
    static float
        *Poly;
    static long
        PolySize;
    static ObjBitmap
        *B;
    static ObjTextPath
        TP;
    static ObjText
        T;
    int
        i;
    static struct _ol
        NewObj;
    RasterEntry
        *Rast;

    /* Copy the object */
    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        B = nalloc( sizeof( ObjBitmap ) );
        *B = *(Obj->OL_Data.O_Bits);
        Rast = RasterCache + Obj->OL_Data.O_Bits->ID;
        Rast->RefCount++;
        B->XPos += PX;  B->YPos += PY;
        O->O_Bits = B;
        break;

    case O_EXTERNAL :
        Ext = nalloc( sizeof(ObjExtern) );
        Ext->CallBack = nalloc(strlen(Obj->OL_Data.O_Extern->CallBack)+1);
        strcpy( Ext->CallBack, Obj->OL_Data.O_Extern->CallBack );
        Ext->Flags = Obj->OL_Data.O_Extern->Flags;
        Ext->Object = CopyObject( Obj->OL_Data.O_Extern->Object, PX, PY );
        O->O_Extern = Ext;
        break;

    case O_MASK :
        CopyGroup( Obj->OL_Data.O_Mask->Contents, PX, PY, &NewObj );
        Mask = nalloc( sizeof( ObjMask ) );
        Mask->Path = nalloc( 2*Obj->OL_Header.OH_Size*sizeof(float) );
        Mask->Contents = NewObj.OL_Data.O_Objs;
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                Mask->Path[2*i] = Obj->OL_Data.O_Mask->Path[2*i];
                Mask->Path[2*i+1] = Obj->OL_Data.O_Mask->Path[2*i+1];
            }
            else {
                Mask->Path[2*i] = Obj->OL_Data.O_Mask->Path[2*i] + PX;
                Mask->Path[2*i+1] = Obj->OL_Data.O_Mask->Path[2*i+1] + PY;
            }
        }
        O->O_Mask = Mask;
        break;

    case O_GROUP :
        /* Actually copy the group */
        CopyGroup( Obj->OL_Data.O_Objs, PX, PY, &NewObj );
        O->O_Objs = NewObj.OL_Data.O_Objs;
        break;

    case O_TEXTPATH :
        TP = *(Obj->OL_Data.O_TextPath);
        if( Obj->OL_Data.O_TextPath->T_NumPath > PolySize ) {
            if( PolySize )              nfree( Poly );
            PolySize = Obj->OL_Data.O_TextPath->T_NumPath + 10;
            Poly = nalloc( 2*PolySize*sizeof(float) );
        }

        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                Poly[2*i] = Obj->OL_Data.O_TextPath->T_Path[2*i];
                Poly[2*i+1] = Obj->OL_Data.O_TextPath->T_Path[2*i+1];
            }
            else {
                Poly[2*i] = Obj->OL_Data.O_TextPath->T_Path[2*i] + PX;
                Poly[2*i+1] = Obj->OL_Data.O_TextPath->T_Path[2*i+1] + PY;
            }
        }
        TP.T_Path = Poly;
        O->O_TextPath = &TP;
        break;
        
    case O_TEXT :
        /* Copy the data */
        T = *(Obj->OL_Data.O_Text);
        T.T_XPos += PX; T.T_YPos += PY;
        for( i = 0; i < 8; i += 2 ) {
            T.T_Bounds[i  ] += PX;
            T.T_Bounds[i+1] += PY;
        }
        O->O_Text = &T;
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        if( Obj->OL_Header.OH_Size > PolySize ) {
            if( PolySize )              nfree( Poly );
            PolySize = Obj->OL_Header.OH_Size + 10;
            Poly = (float *)nalloc( 2*PolySize*sizeof(float) );
        }

        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( GET_IND( Obj->OL_Data.O_Points, i ) ) {
                Poly[2*i] = Obj->OL_Data.O_Points[2*i];
                Poly[2*i+1] = Obj->OL_Data.O_Points[2*i+1];
            }
            else {
                Poly[2*i] = Obj->OL_Data.O_Points[2*i] + PX;
                Poly[2*i+1] = Obj->OL_Data.O_Points[2*i+1] + PY;
            }
        }
        O->O_Points = Poly;
        break;
    }
}


void CopyGroup( ObjectList Obj, float PX, float PY, ObjectList NewObj )
{
    float
        *Poly;
    int
        i;
    ObjExtern
        *Ext;
    ObjBitmap
        *B;
    ObjTextPath
        *TP;
    ObjText
        *T;
    ObjMask
        *Mask;
    ObjectList
        Temp,
        Curr,
        NewTail;
    RasterEntry
        *Rast;

    /* Initialize the data pointers */
    NewTail = NewObj->OL_Data.O_Objs = (ObjectList)0;

    /* For each object in the group, do: */
    for( Curr = Obj; Curr; Curr = Curr->OL_Next ) {
        /* Allocate space to copy that object */
        Temp = (ObjectList)nalloc( sizeof( struct _ol ) );

        /* Copy that header */
        Temp->OL_Header = Curr->OL_Header;
        Temp->OL_XMin = Curr->OL_XMin + PX;
        Temp->OL_YMin = Curr->OL_YMin + PY;
        Temp->OL_XMax = Curr->OL_XMax + PX;
        Temp->OL_YMax = Curr->OL_YMax + PY;

        /* Copy the data */
        switch( Curr->OL_Header.OH_Kind ) {
        case O_BITMAP :
            B = nalloc( sizeof( ObjBitmap ) );
            *B = *(Curr->OL_Data.O_Bits);
            Rast = RasterCache + Curr->OL_Data.O_Bits->ID;
            Rast->RefCount++;
            B->XPos += PX;      B->YPos += PY;
            Temp->OL_Data.O_Bits = B;
            break;

        case O_EXTERNAL :
            Ext = nalloc( sizeof(ObjExtern) );
            Ext->CallBack = nalloc(strlen(Curr->OL_Data.O_Extern->CallBack)+1);
            strcpy( Ext->CallBack, Curr->OL_Data.O_Extern->CallBack );
            Ext->Flags = Curr->OL_Data.O_Extern->Flags;
            Ext->Object = CopyObject( Curr->OL_Data.O_Extern->Object, PX, PY );
            Temp->OL_Data.O_Extern = Ext;
            break;

        case O_MASK :
            CopyGroup( Curr->OL_Data.O_Mask->Contents, PX, PY, Temp );
            Mask = nalloc( sizeof( ObjMask ) );
            Mask->Path = nalloc( Curr->OL_Header.OH_Size*2*sizeof(float) );
            Mask->Contents = Temp->OL_Data.O_Objs;
            for( i = 0; i < Curr->OL_Header.OH_Size; i++ ) {
                if( GET_IND( Curr->OL_Data.O_Mask->Path, i ) ) {
                    Mask->Path[2*i] = Curr->OL_Data.O_Mask->Path[2*i];
                    Mask->Path[2*i+1] = Curr->OL_Data.O_Mask->Path[2*i+1];
                }
                else {
                    Mask->Path[2*i] = Curr->OL_Data.O_Mask->Path[2*i] + PX;
                    Mask->Path[2*i+1] = Curr->OL_Data.O_Mask->Path[2*i+1] + PY;
                }
            }
            Temp->OL_Data.O_Mask = Mask;
            break;

        case O_GROUP :
            /* Copy the subgroup */
            CopyGroup( Curr->OL_Data.O_Objs, PX, PY, Temp );
            break;

        case O_TEXTPATH :
            TP = (ObjTextPath *)nalloc( sizeof( ObjTextPath ) );
            *TP = *(Curr->OL_Data.O_TextPath);
            TP->T_String = nalloc( Curr->OL_Header.OH_Size );
            strcpy( TP->T_String, Curr->OL_Data.O_TextPath->T_String );
            TP->T_Path = nalloc( TP->T_NumPath * 2 * sizeof(float) );
            for( i = 0; i < TP->T_NumPath; i++ ) {
                if( GET_IND( Curr->OL_Data.O_TextPath->T_Path, i ) ) {
                    TP->T_Path[2*i] = Curr->OL_Data.O_TextPath->T_Path[2*i];
                    TP->T_Path[2*i+1] = Curr->OL_Data.O_TextPath->T_Path[2*i+1];
                }
                else {
                    TP->T_Path[2*i] = Curr->OL_Data.O_TextPath->T_Path[2*i] + PX;
                    TP->T_Path[2*i+1] = Curr->OL_Data.O_TextPath->T_Path[2*i+1] + PY;
                }
            }
            Temp->OL_Data.O_TextPath = TP;
            break;

        case O_TEXT :
            T = (ObjText *)nalloc( sizeof( ObjText ) );
            *T = *(Curr->OL_Data.O_Text);
            T->T_String = nalloc( Curr->OL_Header.OH_Size );

            T->T_XPos += PX;    T->T_YPos += PY;
            for( i = 0; i < 8; i += 2 ) {
                T->T_Bounds[i  ] += PX;
                T->T_Bounds[i+1] += PY;
            }
            strcpy( T->T_String, Curr->OL_Data.O_Text->T_String );

            Temp->OL_Data.O_Text = T;
            break;

        case O_O_BEZ :
        case O_C_BEZ :
            Poly = (float *)nalloc( Curr->OL_Header.OH_Size*2*sizeof(float) );

            for( i = 0; i < Curr->OL_Header.OH_Size; i++ ) {
                if( GET_IND( Curr->OL_Data.O_Points, i ) ) {
                    Poly[2*i] = Curr->OL_Data.O_Points[2*i];
                    Poly[2*i+1] = Curr->OL_Data.O_Points[2*i+1];
                }
                else {
                    Poly[2*i] = Curr->OL_Data.O_Points[2*i] + PX;
                    Poly[2*i+1] = Curr->OL_Data.O_Points[2*i+1] + PY;
                }
             }

            Temp->OL_Data.O_Points = Poly;
            break;
        }

        /* Place the new object into the group */
        Temp->OL_Next = (ObjectList)0;
        Temp->OL_Prev = NewTail;
        if( NewTail )   NewTail->OL_Next = Temp;
        else            NewObj->OL_Data.O_Objs = Temp;
        NewTail = Temp;
    }
}


ObjectList MakeMask( SelectList List, int InProj )
{
    int
        i, n,
        Layer;
    ObjectList
        NewObj,
        Curr,
        Head, Tail;
    SelectList
        Sel;
    float
        *Orig,
        *Points;

    if( !List ) return 0;
    Curr = List->SL_Object;
    if( Curr->OL_Header.OH_Kind != O_C_BEZ ) {
        return 0;
    }

    /* Allocate space for the object */
    NewObj = nalloc( sizeof( struct _ol ) );
    NewObj->OL_Data.O_Mask = nalloc( sizeof(ObjMask) );
    n = Curr->OL_Header.OH_Size;
    Orig = Curr->OL_Data.O_Points;
    Points = nalloc( 2*n*sizeof(float) );
    for( i = 0; i < n; i++ ) {
        Points[2*i  ] = Orig[2*i  ];
        Points[2*i+1] = Orig[2*i+1];
    }
    NewObj->OL_Data.O_Mask->Path = Points;
    Layer = Curr->OL_Header.OH_Layer;

    Damage( Curr->OL_XMin, Curr->OL_YMin, Curr->OL_XMax, Curr->OL_YMax );
    DeleteElem( (void *)Curr,   (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );

    /* Initialize the object header */
    NewObj->OL_Header = Curr->OL_Header;
    NewObj->OL_Header.OH_Kind = O_MASK;
    NewObj->OL_Header.OH_Size = n;

    /* Keep track of the extents */
    NewObj->OL_XMin = Curr->OL_XMin;
    NewObj->OL_YMin = Curr->OL_YMin;
    NewObj->OL_XMax = Curr->OL_XMax;
    NewObj->OL_YMax = Curr->OL_YMax;

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 0 );

    /* Create the object list */
    Head = Tail = 0;
    for( Sel = List->SL_Next; Sel; Sel = Sel->SL_Next ) {
        Curr = Sel->SL_Object;
        Layer = Curr->OL_Header.OH_Layer;

        Curr->OL_Header.OH_Layer = Proj->CurrLayer;

        if( InProj ) {
            /* Unlink this object from the list */
            DeMagnetize( Curr );
            Damage( Curr->OL_XMin, Curr->OL_YMin,
                        Curr->OL_XMax, Curr->OL_YMax );
            DeleteElem( (void *)Curr,   (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );
        }

        /* Add this object to the new list */
        AddToTail( (void *)Curr, (void *)&Head, (void *)&Tail );
    }

    NewObj->OL_Data.O_Mask->Contents = Head;

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );

    /* Add the group to the object list */
    Layer = NewObj->OL_Header.OH_Layer;
    AddToTail( (void *)NewObj,  (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer] );

    return NewObj;
}


ObjectList MakeGroup( SelectList List )
{
    int
        i, Layer;
    UndoGroup
        *Undo;
    ObjectList
        NewObj,
        Curr,
        Tail;
    SelectList
        Sel;

    for( i = 0, Sel = List; Sel; i++, Sel = Sel->SL_Next ) {
        /* NOTHING */
    }

    Undo = nalloc( i * sizeof(UndoGroup) );

    /* Allocate space for the object */
    NewObj = (ObjectList)nalloc( sizeof( struct _ol ) );

    /* Initialize the object header */
    NewObj->OL_Header.OH_EStyle = ObjectModes.OH_EStyle;
    NewObj->OL_Header.OH_EColor = ObjectModes.OH_EColor;
    NewObj->OL_Header.OH_EJoin  = ObjectModes.OH_EJoin;
    NewObj->OL_Header.OH_FStyle = ObjectModes.OH_FStyle;
    NewObj->OL_Header.OH_FColor = ObjectModes.OH_FColor;
    NewObj->OL_Header.OH_Weight = ObjectModes.OH_Weight;
    NewObj->OL_Header.OH_Layer = Proj->CurrLayer;
    NewObj->OL_Header.OH_Kind = O_GROUP;
    NewObj->OL_Header.OH_Size = i;

    /* Keep track of the extents */
    NewObj->OL_XMin = NewObj->OL_YMin = 1e38;
    NewObj->OL_XMax = NewObj->OL_YMax = -1e38;

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 0 );


    /* Create the object list */
    Tail = NewObj->OL_Data.O_Objs = (ObjectList)0;
    for( i = 0, Sel = List; Sel; i++, Sel = Sel->SL_Next ) {
        Curr = Sel->SL_Object;
        Undo[i].OldPrev = Curr->OL_Prev;
        Undo[i].OldLayer = Layer = Curr->OL_Header.OH_Layer;
        Curr->OL_Header.OH_Layer = Proj->CurrLayer;
        DeMagnetize( Curr );

        /* Unlink this object from the list */
        DeleteElem( (void *)Curr,       (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );

        /* Add this object to the new list */
        AddToTail( (void *)Curr,        (void *)&NewObj->OL_Data.O_Objs,
                                        (void *)&Tail   );

        if( Curr->OL_XMin < NewObj->OL_XMin )   NewObj->OL_XMin = Curr->OL_XMin;
        if( Curr->OL_XMax > NewObj->OL_XMax )   NewObj->OL_XMax = Curr->OL_XMax;
        if( Curr->OL_YMin < NewObj->OL_YMin )   NewObj->OL_YMin = Curr->OL_YMin;
        if( Curr->OL_YMax > NewObj->OL_YMax )   NewObj->OL_YMax = Curr->OL_YMax;
    }

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );

    /* Add the group to the object list */
    AddToTail( (void *)NewObj,  (void *)&Proj->LayerList[Proj->CurrLayer],
                                (void *)&Proj->LastList[Proj->CurrLayer] );

    DisplayNew( NewObj, 1 );

    AddUndoAction( U_UNGROUP, (void *)NewObj, (void *)Undo );

    return NewObj;
}


void UnGroupOne( ObjectList Obj, int Interactive )
{
    ObjectList
        Temp;
    int
        i, Layer;
    UndoGroup
        *Undo;
    ObjMask
        *Mask;

    if(         Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_UNGROUP)    ) {
        sprintf( ExtrnCmd, "%s UNGROUP %d",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj );
        CallRex( ExtrnCmd );
        return;
    }

    Layer = Obj->OL_Header.OH_Layer;

    /* Add the objects to the global list */
    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        /* TBD: Undo ungroup of an external object */
        Temp = Obj->OL_Data.O_Extern->Object;

        if( Obj->OL_Prev )      Obj->OL_Prev->OL_Next = Temp;
        else                    Proj->LayerList[Layer] = Temp;
        if( Obj->OL_Next )      Obj->OL_Next->OL_Prev = Temp;
        else                    Proj->LastList[Layer] = Temp;
        Temp->OL_Prev = Obj->OL_Prev;
        Temp->OL_Next = Obj->OL_Next;

        Temp->OL_Header.OH_Layer = Layer;
        nfree( Obj->OL_Data.O_Extern->CallBack );
        nfree( Obj->OL_Data.O_Extern );
        nfree( Obj );
        break;
    case O_GROUP :
        Undo = nalloc( Obj->OL_Header.OH_Size * sizeof(UndoGroup) );
        for(    i = 0 ,Temp = Obj->OL_Data.O_Objs;
                Temp->OL_Next;
                i++, Temp = Temp->OL_Next )
        {
            Undo[i].OldPrev = Temp;
            Undo[i].OldLayer = Layer;
            Temp->OL_Header.OH_Layer = Layer;
        }
        Undo[i].OldPrev = Temp;
        Undo[i].OldLayer = Layer;
        Temp->OL_Header.OH_Layer = Layer;

        if( Obj->OL_Prev )      Obj->OL_Prev->OL_Next = Obj->OL_Data.O_Objs;
        else                    Proj->LayerList[Layer] = Obj->OL_Data.O_Objs;
        if( Obj->OL_Next )      Obj->OL_Next->OL_Prev = Temp;
        else                    Proj->LastList[Layer] = Temp;
        Obj->OL_Data.O_Objs->OL_Prev = Obj->OL_Prev;
        Temp->OL_Next = Obj->OL_Next;

        AddUndoAction( U_REGROUP, (void *)Obj, (void *)Undo );
        break;
    case O_MASK :
        /* TBD: can't undo past a MASK */
        Mask = Obj->OL_Data.O_Mask;
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        for( Temp = Mask->Contents; Temp->OL_Next; Temp = Temp->OL_Next ) {
            Temp->OL_Header.OH_Layer = Layer;
            Damage(Temp->OL_XMin,Temp->OL_YMin,Temp->OL_XMax,Temp->OL_YMax);
        }

        Temp->OL_Header.OH_Layer = Layer;
        Damage(Temp->OL_XMin,Temp->OL_YMin,Temp->OL_XMax,Temp->OL_YMax);

        Temp->OL_Next = Obj->OL_Next;
        Mask->Contents->OL_Prev = Obj;
        if( Obj->OL_Next )      Obj->OL_Next->OL_Prev = Temp;
        else                    Proj->LastList[Layer] = Temp;
        Obj->OL_Next = Mask->Contents;
        Obj->OL_Header.OH_Kind = O_C_BEZ;
        Obj->OL_Data.O_Points = Mask->Path;
        nfree( Mask );
        break;
    }
}


void MoveOne( ObjectList Obj, float PX, float PY, int Top, int Interactive )
{
    ObjectList
        O, Curr;
    int
        i;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_MOVE)       ) {
        sprintf( ExtrnCmd, "%s MOVE %d %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY) );
        CallRex( ExtrnCmd );
        return;
    }

    if( Top ) {
        /* Save old data */
        O = CopyObject( Obj, 0., 0. );
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        Obj->OL_Data.O_Bits->XPos += PX;
        Obj->OL_Data.O_Bits->YPos += PY;
        break;
    case O_EXTERNAL :
        MoveOne( Obj->OL_Data.O_Extern->Object, PX, PY, 0, Interactive );
        break;
    case O_MASK :
        for(    Curr = Obj->OL_Data.O_Mask->Contents;
                Curr;
                Curr = Curr->OL_Next )
        {
            MoveOne( Curr, PX, PY, 0, Interactive );
        }
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                Obj->OL_Data.O_Mask->Path[2*i] += PX;
                Obj->OL_Data.O_Mask->Path[2*i+1] += PY;
            }
        }
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            MoveOne( Curr, PX, PY, 0, Interactive );
        }
        break;
    case O_TEXTPATH :
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                Obj->OL_Data.O_TextPath->T_Path[2*i] += PX;
                Obj->OL_Data.O_TextPath->T_Path[2*i+1] += PY;
            }
        }
        break;
    case O_TEXT :
        Obj->OL_Data.O_Text->T_XPos += PX;
        Obj->OL_Data.O_Text->T_YPos += PY;
        for( i = 0; i < 8; i += 2 ) {
            Obj->OL_Data.O_Text->T_Bounds[i  ] += PX;
            Obj->OL_Data.O_Text->T_Bounds[i+1] += PY;
        }
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Points, i ) ) {
                Obj->OL_Data.O_Points[2*i] += PX;
                Obj->OL_Data.O_Points[2*i+1] += PY;
            }
        }
        break;
    }

    if( Top ) {
        /* Copy it into the undo list */
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    Obj->OL_XMin += PX;         Obj->OL_YMin += PY;
    Obj->OL_XMax += PX;         Obj->OL_YMax += PY;

    if( Top ) {
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }
}


void RotOne(    ObjectList Obj, float PX, float PY, float Angle,
                float SinX, float CosX, int Top, int Interactive )
{
    SelectList
        Sel;
    ObjectList
        O, Curr;
    float
        X, Y;
    int
        Layer, i;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_ROTATE)     ) {
        sprintf( ExtrnCmd, "%s ROTATE %d %g %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY), (Angle) );
        CallRex( ExtrnCmd );
        return;
    }

    if( Top ) {
        /* Save old data */
        O = CopyObject( Obj, 0., 0. );
    }

    if( Top && (RotType & CLONE_OBJ) ) {
        /* Swap Obj and O */
        Curr = Obj; Obj = O; O = Curr;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        /* Can't rotate bitmaps! */
        break;
    case O_EXTERNAL :
        RotOne( Obj->OL_Data.O_Extern->Object,
                                 PX, PY, Angle, SinX, CosX, 0, Interactive );
        break;
    case O_MASK :
        for(    Curr = Obj->OL_Data.O_Mask->Contents;
                Curr;
                Curr = Curr->OL_Next )
        {
            RotOne( Curr, PX, PY, Angle, SinX, CosX, 0, Interactive );
        }
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                X = Obj->OL_Data.O_Mask->Path[2*i] - PX;
                Y = PY - Obj->OL_Data.O_Mask->Path[2*i+1];
                Obj->OL_Data.O_Mask->Path[2*i] =        PX + ( X)*(CosX )
                                                           - ( Y)*(SinX );
                Obj->OL_Data.O_Mask->Path[2*i+1] =      PY - ( Y)*(CosX )
                                                           - ( X)*(SinX );
            }
        }
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            RotOne( Curr, PX, PY, Angle, SinX, CosX, 0, Interactive );
        }
        break;
    case O_TEXTPATH :
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                X = Obj->OL_Data.O_TextPath->T_Path[2*i] - PX;
                Y = PY - Obj->OL_Data.O_TextPath->T_Path[2*i+1];
                Obj->OL_Data.O_TextPath->T_Path[2*i] =  PX + ( X)*(CosX )
                                                           - ( Y)*(SinX );
                Obj->OL_Data.O_TextPath->T_Path[2*i+1] =PY - ( Y)*(CosX )
                                                           - ( X)*(SinX );
            }
        }
        break;
    case O_TEXT :
        X = Obj->OL_Data.O_Text->T_XPos - PX;
        Y = PY - Obj->OL_Data.O_Text->T_YPos;
        Obj->OL_Data.O_Text->T_XPos =   PX + ( X)*(CosX )
                                           - ( Y)*(SinX );
        Obj->OL_Data.O_Text->T_YPos =   PY - ( Y)*(CosX )
                                           - ( X)*(SinX );
        Obj->OL_Data.O_Text->T_Rot -= Angle;
        if( Obj->OL_Data.O_Text->T_Font ) {
            fnt_bounds( Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds   );
        }
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Points, i ) ) {
                X = Obj->OL_Data.O_Points[2*i] - PX;
                Y = PY - Obj->OL_Data.O_Points[2*i+1];
                Obj->OL_Data.O_Points[2*i] =    PX + ( X)*(CosX )
                                                   - ( Y)*(SinX );
                Obj->OL_Data.O_Points[2*i+1] =  PY - ( Y)*(CosX )
                                                   - ( X)*(SinX );
            }
        }
        break;
    }

    if( Top ) {
        if( RotType & CLONE_OBJ ) {
            Sel = IsSelected( O );
            if( Sel )   Sel->SL_Object = Obj;

            SetCopyLayer( Obj );

            Layer = Proj->CurrLayer;
            AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
            AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );
        }
        else {
            /* Copy it into the undo list */
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

            /* Damage the old object */
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        }
    }

    /* Update the bounds */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void SizeOne(   ObjectList Obj, float PX, float PY, float SX, float SY,
                int Top, int Interactive )
{
    ObjText
        *T;
    ObjectList
        O, Curr;
    SelectList
        Sel;
    int
        Layer,
        XSign, YSign,
        TXSign, TYSign;
    float
        X, Y, X2, Y2, X3, Y3;
    int
        i;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_SIZE)       ) {
        sprintf( ExtrnCmd, "%s SIZE %d %g %g %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY), (SX), (SY) );
        CallRex( ExtrnCmd );
        return;
    }

    if( Top ) {
        /* Save old data */
        O = CopyObject( Obj, 0., 0. );
    }

    if( Top && (SizeType & CLONE_OBJ) ) {
        /* Swap Obj and Curr */
        Curr = Obj; Obj = O; O = Curr;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        X = Obj->OL_Data.O_Bits->XPos - PX;
        Y = Obj->OL_Data.O_Bits->YPos - PY;
        Obj->OL_Data.O_Bits->XPos = PX + (X)*(SX);
        Obj->OL_Data.O_Bits->YPos = PY + (Y)*(SY);
        Obj->OL_Data.O_Bits->XSize = (Obj->OL_Data.O_Bits->XSize)*(SX);
        Obj->OL_Data.O_Bits->YSize = (Obj->OL_Data.O_Bits->YSize)*(SY);
        break;
    case O_EXTERNAL :
        SizeOne( Obj->OL_Data.O_Extern->Object, PX, PY, SX, SY, 0, Interactive );
        break;
    case O_MASK :
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            SizeOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                X = Obj->OL_Data.O_Mask->Path[2*i] - PX;
                Y = Obj->OL_Data.O_Mask->Path[2*i+1] - PY;
                Obj->OL_Data.O_Mask->Path[2*i] = PX + (X)*(SX);
                Obj->OL_Data.O_Mask->Path[2*i+1] = PY + (Y)*(SY);
            }
        }
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            SizeOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        break;
    case O_TEXTPATH :
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                X = Obj->OL_Data.O_TextPath->T_Path[2*i] - PX;
                Y = Obj->OL_Data.O_TextPath->T_Path[2*i+1] - PY;
                Obj->OL_Data.O_TextPath->T_Path[2*i] = PX + (X)*(SX);
                Obj->OL_Data.O_TextPath->T_Path[2*i+1] = PY + (Y)*(SY);
            }
        }
        X = Obj->OL_Data.O_TextPath->T_XSize;
        Y = Obj->OL_Data.O_TextPath->T_YSize;
        if( SX < 0 )    SX = -SX;
        if( SY < 0 )    SY = -SY;
        Obj->OL_Data.O_TextPath->T_XSize = (X)*(SX);
        Obj->OL_Data.O_TextPath->T_YSize = (Y)*(SY);
        break;
    case O_TEXT :
        T = Obj->OL_Data.O_Text;
        X = T->T_XPos - PX;             Y = T->T_YPos - PY;
        T->T_XPos = PX + (X)*(SX); T->T_YPos = PY + (Y)*(SY);

        XSign = (SX < 0) ? -1 : 1;
        YSign = (SY < 0) ? -1 : 1;
        TXSign = (T->T_XSize < 0) ? -1 : 1;
        TYSign = (T->T_YSize < 0) ? -1 : 1;

        SX *= XSign;            SY *= YSign;
        T->T_XSize *= TXSign;   T->T_YSize *= TYSign;

        X2 = SX*T->T_XSize*icos(T->T_Rot);
        Y2 = SY*T->T_XSize*isin(T->T_Rot);
        X3 = SX*T->T_YSize*icos(T->T_Rot+90.);
        Y3 = SY*T->T_YSize*isin(T->T_Rot+90.);

        T->T_Rot = i_atan2( Y2, X2 );
        T->T_XSize = TXSign * XSign * sqrtf(X2*X2 + Y2*Y2);
        T->T_YSize = TYSign * YSign * sqrtf(X3*X3 + Y3*Y3);

        if( T->T_Font ) {
            fnt_bounds( T->T_XPos, T->T_YPos,
                        T->T_Rot,
                        T->T_XSize, T->T_YSize,
                        T->T_String,
                        T->T_Font->FontData,
                        T->T_Bounds     );
        }
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Points, i ) ) {
                X = Obj->OL_Data.O_Points[2*i] - PX;
                Y = Obj->OL_Data.O_Points[2*i+1] - PY;
                Obj->OL_Data.O_Points[2*i] = PX + (X)*(SX);
                Obj->OL_Data.O_Points[2*i+1] = PY + (Y)*(SY);
            }
        }
        break;
    default :
        Error( "Bad object in size", (char *)0 );
        break;
    }

    if( ScaleLineWeights ) {
        if( SX > SY )
            Obj->OL_Header.OH_Weight = ( Obj->OL_Header.OH_Weight)*(SX );
        else
            Obj->OL_Header.OH_Weight = ( Obj->OL_Header.OH_Weight)*(SY );
    }

    if( Top ) {
        if( SizeType & CLONE_OBJ ) {
            Sel = IsSelected( O );
            if( Sel )   Sel->SL_Object = Obj;

            SetCopyLayer( Obj );

            Layer = Proj->CurrLayer;
            AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
            AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );
        }
        else {
            /* Copy it into the undo list */
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

            /* Damage the old object */
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        }
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void SkewOne(   ObjectList Obj, float PX, float PY, float SX, float SY,
                int Top, int Interactive )
{
    ObjectList
        O, Curr;
    int
        i;
    float
        X, Y,
            BX, CX,
        AY,     CY;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_SKEW)       ) {
        sprintf( ExtrnCmd, "%s SKEW %d %g %g %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY), (SX), (SY) );
        CallRex( ExtrnCmd );
        return;
    }

    /* Establish transformation */
    BX = SX;
    CX = -(SX)*(PY);
    AY = SY;
    CY = -(SY)*(PX);

    if( Top ) {
        /* Save old data for undo */
        O = CopyObject( Obj, 0., 0. );
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        SkewOne( Obj->OL_Data.O_Extern->Object, PX, PY, SX, SY, 0, Interactive );
        break;
    case O_MASK :
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            SkewOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                X = Obj->OL_Data.O_Mask->Path[2*i];
                Y = Obj->OL_Data.O_Mask->Path[2*i+1];
                Obj->OL_Data.O_Mask->Path[2*i  ] =         X + (BX)*(Y)+CX;
                Obj->OL_Data.O_Mask->Path[2*i+1] = (AY)*(X)+         Y +CY;
            }
        }
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            SkewOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        break;
    case O_TEXTPATH :
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                X = Obj->OL_Data.O_TextPath->T_Path[2*i];
                Y = Obj->OL_Data.O_TextPath->T_Path[2*i+1];
                Obj->OL_Data.O_TextPath->T_Path[2*i  ] =
                                X +(BX)*(Y)+CX;
                Obj->OL_Data.O_TextPath->T_Path[2*i+1] =
                        (AY)*(X)+        Y +CY;
            }
        }
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Points, i ) ) {
                X = Obj->OL_Data.O_Points[2*i];
                Y = Obj->OL_Data.O_Points[2*i+1];
                Obj->OL_Data.O_Points[2*i  ] =         X + (BX)*(Y)+CX;
                Obj->OL_Data.O_Points[2*i+1] = (AY)*(X)+         Y +CY;
            }
        }
        break;

    /* TBD: Skew text, text on path, bitmap */
    }

    if( Top ) {
        AddUndoAction(  U_REPLACE, (void *)Obj, (void *)O );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void MirrorOne( ObjectList Obj, float PX, float PY, float SX, float SY,
                int Top, int Interactive )
{
    ObjectList
        O, Curr;
    int
        i;
    float
        X, Y,
        Angle,
        Sin, Cos,
        Sin2, Cos2, SinCos,
        AX, BX, CX,
        AY, BY, CY;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_MIRROR)     ) {
        sprintf( ExtrnCmd, "%s MIRROR %d %g %g %g %g",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        (PX), (PY), (SX), (SY) );
        CallRex( ExtrnCmd );
        return;
    }

    Angle = i_atan2( SY - PY, SX - PX );
    Sin = isin( Angle );
    Cos = icos( Angle );
    Sin2 = (Sin)*(Sin);
    Cos2 = (Cos)*(Cos);
    SinCos = (Sin)*(Cos);

    /* Establish transformation */
    AX = Cos2 - Sin2;
    BX = 2*SinCos;
    CX = (-Cos2+Sin2+1.)*(PX) - 2*(SinCos)*(PY);
    AY = 2*SinCos;
    BY = Sin2 - Cos2;
    CY = (-Sin2+Cos2+1.)*(PY) - 2*(SinCos)*(PX);

    if( Top ) {
        /* Save old data for undo */
        O = CopyObject( Obj, 0., 0. );
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        MirrorOne( Obj->OL_Data.O_Extern->Object, PX, PY, SX, SY, 0, Interactive );
        break;
    case O_MASK :
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            MirrorOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                X = Obj->OL_Data.O_Mask->Path[2*i];
                Y = Obj->OL_Data.O_Mask->Path[2*i+1];
                Obj->OL_Data.O_Mask->Path[2*i  ] = (AX)*(X)+(BX)*(Y)+CX;
                Obj->OL_Data.O_Mask->Path[2*i+1] = (AY)*(X)+(BY)*(Y)+CY;
            }
        }
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            MirrorOne( Curr, PX, PY, SX, SY, 0, Interactive );
        }
        break;
    case O_TEXTPATH :
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                X = Obj->OL_Data.O_TextPath->T_Path[2*i];
                Y = Obj->OL_Data.O_TextPath->T_Path[2*i+1];
                Obj->OL_Data.O_TextPath->T_Path[2*i  ] = (AX)*(X)+(BX)*(Y)+CX;
                Obj->OL_Data.O_TextPath->T_Path[2*i+1] = (AY)*(X)+(BY)*(Y)+CY;
            }
        }
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( !GET_IND( Obj->OL_Data.O_Points, i ) ) {
                X = Obj->OL_Data.O_Points[2*i];
                Y = Obj->OL_Data.O_Points[2*i+1];
                Obj->OL_Data.O_Points[2*i  ] = (AX)*(X)+(BX)*(Y)+CX;
                Obj->OL_Data.O_Points[2*i+1] = (AY)*(X)+(BY)*(Y)+CY;
            }
        }
        break;

    /* TBD: Mirror text, text on path, bitmap */
    }

    if( Top ) {
        AddUndoAction(  U_REPLACE, (void *)Obj, (void *)O );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


static int CountSub( float *Points, int N, int Closed )
{
    int
        i, j,
        Res;

    Res = 0;
    for( i = 0; i < N; i++ ) {
        j = (i + 1) % N;
        if( GET_IND( Points, i ) ) {
            Res += 5;
            i += 4;
        }
        else if( (i < (N-1)) || Closed ) {
            if( GET_IND( Points, j ) ) {
                if(     (Points[2*i  ] != Points[2*j+2]) ||
                        (Points[2*i+1] != Points[2*j+3])        )
                {
                    Res += 5;
                }
            }
            else {
                Res += 5;
            }
        }
    }
    return Res;
}


static int CurveSub( float *Points, int N, int Closed, float *Res )
{
    int
        i, j, OK,
        NumRes;

    NumRes = 0;
    for( i = 0; i < N; i++ ) {
        j = (i + 1) % N;
        OK = 0;
        if( GET_IND( Points, i ) ) {
            SET_IND( Res, 0 );
            SET_FLG( Res, 0, IND_SPLINE );
            Res[2] = Points[2*i+2];
            Res[3] = Points[2*i+3];
            Res[4] = Points[2*i+4];
            Res[5] = Points[2*i+5];
            Res[6] = Points[2*i+6];
            Res[7] = Points[2*i+7];
            Res[8] = Points[2*i+8];
            Res[9] = Points[2*i+9];
            i += 4;
            OK = 1;
        }
        else if( (i < (N-1)) || Closed ) {
            if( GET_IND( Points, j ) ) {
                if(     (Points[2*i  ] != Points[2*j+2]) ||
                        (Points[2*i+1] != Points[2*j+3])        )
                {
                    SET_IND( Res, 0 );
                    SET_FLG( Res, 0, IND_SPLINE );
                    Res[2] = Points[2*i  ];
                    Res[3] = Points[2*i+1];
                    Res[8] = Points[2*j+2];
                    Res[9] = Points[2*j+3];
                    Res[4] = (2*Res[2]+Res[8])/3;
                    Res[5] = (2*Res[3]+Res[9])/3;
                    Res[6] = (Res[2]+2*Res[8])/3;
                    Res[7] = (Res[3]+2*Res[9])/3;
                    OK = 1;
                }
            }
            else {
                SET_IND( Res, 0 );
                SET_FLG( Res, 0, IND_SPLINE );
                Res[2] = Points[2*i  ];
                Res[3] = Points[2*i+1];
                Res[8] = Points[2*j  ];
                Res[9] = Points[2*j+1];
                Res[4] = (2*Res[2]+Res[8])/3;
                Res[5] = (2*Res[3]+Res[9])/3;
                Res[6] = (Res[2]+2*Res[8])/3;
                Res[7] = (Res[3]+2*Res[9])/3;
                OK = 1;
            }
        }
        if( OK ) {
            WarpPoint( Res + 2, Res + 3 );
            WarpPoint( Res + 4, Res + 5 );
            WarpPoint( Res + 6, Res + 7 );
            WarpPoint( Res + 8, Res + 9 );
            Res += 10;
            NumRes += 5;
        }
    }
    return NumRes;
}


static int CurveAll( float *Points, int N, int Closed, float **Res )
{
    int
        i, j, p0,
        NumRes;
    float
        *New;

    /* Count the points */
    NumRes = 0;
    for( i = p0 = 0; i < N; i++ ) {
        if( GET_IND( Points, i ) && (GET_FLG( Points, i ) & IND_MOVETO) ) {
            NumRes += CountSub( Points + 2*p0, i - p0, Closed );
            if( GET_FLG( Points, i ) & IND_SPLINE ) {
                p0 = i;
            }
            else {
                p0 = i + 1;
            }
        }
    }
    NumRes += CountSub( Points + 2*p0, i - p0, Closed );

    /* Create the result */
    New = nalloc( NumRes * 2 * sizeof(float) );

    NumRes = 0;
    for( i = p0 = 0; i < N; i++ ) {
        if( GET_IND( Points, i ) && (GET_FLG( Points, i ) & IND_MOVETO) ) {
            j = CurveSub( Points + 2*p0, i - p0, Closed, New + 2*NumRes );
            if( NumRes ) {
                ADD_FLG( New, NumRes, IND_MOVETO );
            }
            NumRes += j;
            if( GET_FLG( Points, i ) & IND_SPLINE ) {
                p0 = i;
            }
            else {
                p0 = i + 1;
            }
        }
    }
    j = CurveSub( Points + 2*p0, i - p0, Closed, New + 2*NumRes );
    if( NumRes ) {
        ADD_FLG( New, NumRes, IND_MOVETO );
    }
    NumRes += j;

    *Res = New;
    return NumRes;
}


void WarpOne( ObjectList Obj, int Top, int Interactive )
{
    ObjectList
        O, Curr;
    int
        Closed, n;
    float
        *Points;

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
        /* Save old data for undo */
        O = CopyObject( Obj, 0., 0. );
    }

    Points = 0;
    Closed = 0;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        WarpOne( Obj->OL_Data.O_Extern->Object, 0, Interactive );
        break;
    case O_MASK :
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            WarpOne( Curr, 0, Interactive );
        }
        Closed = 1;
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Mask->Path;
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            WarpOne( Curr, 0, Interactive );
        }
        break;
    case O_C_BEZ :
        Closed = 1;
        /* FALLTHROUGH */
    case O_O_BEZ :
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Points;
        break;

    /* TBD: Mirror text, text on path, bitmap */
    }

    if( Points ) {
        n = CurveAll( Points, n, Closed, &Points );
        Obj->OL_Header.OH_Size = n;
        switch( Obj->OL_Header.OH_Kind ) {
        case O_O_BEZ :
        case O_C_BEZ :
            nfree( Obj->OL_Data.O_Points );
            Obj->OL_Data.O_Points = Points;
            break;
        case O_MASK :
            nfree( Obj->OL_Data.O_Mask->Path );
            Obj->OL_Data.O_Mask->Path = Points;
            break;
        }
    }

    if( Top ) {
        AddUndoAction(  U_REPLACE, (void *)Obj, (void *)O );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void PerspOne( ObjectList Obj, int Clone, int Top, int Interactive )
{
    ObjectList
        O, Curr;
    int
        i, Layer, n;
    float
        *Points;

    if(         Top && Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_OTHER)      )
    {
        sprintf( ExtrnCmd, "%s OTHER %d",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj );
        CallRex( ExtrnCmd );
        return;
    }

    if( Top || Clone ) {
        /* Save old data for undo */
        O = CopyObject( Obj, 0., 0. );
        if( Clone ) {
            Curr = O; O = Obj; Obj = Curr;
            Layer = Proj->CurrLayer;
            Obj->OL_Header.OH_Layer = Layer;
        }
    }

    Points = 0;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        PerspOne( Obj->OL_Data.O_Extern->Object, 0, 0, Interactive );
        break;
    case O_MASK :
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            PerspOne( Curr, 0, 0, Interactive );
        }
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Mask->Path;
        break;
    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            PerspOne( Curr, 0, 0, Interactive );
        }
        break;
    case O_C_BEZ :
    case O_O_BEZ :
        n = Obj->OL_Header.OH_Size;
        Points = Obj->OL_Data.O_Points;
        break;

    /* TBD: Perspective text, text on path, bitmap */
    }

    if( Points ) {
        for( i = 0; i < n; i++ ) {
            if( !GET_IND( Points, i ) ) {
                PerspPoint( Points+2*i, Points+2*i+1 );
            }
        }
    }

    if( Top ) {
        if( Clone ) {
            AddToTail(  (void *)Obj,
                        (void *)&Proj->LayerList[Layer],
                        (void *)&Proj->LastList[Layer] );
            AddUndoAction(  U_DELETE, (void *)Obj, (void *)0 );
        }
        else {
            AddUndoAction(  U_REPLACE, (void *)Obj, (void *)O );
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        }
    }

    /* Calculate new extent of object and damage it */
    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void DeleteOne( ObjectList Obj, int Interactive )
{
    int
        Layer;

    if(         Interactive &&
                (Obj->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Obj->OL_Data.O_Extern->Flags & EXT_DELETE)     ) {
        sprintf( ExtrnCmd, "%s DELETE %d",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj );
        CallRex( ExtrnCmd );
        return;
    }

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
 
    Layer = Obj->OL_Header.OH_Layer;
    DeleteElem( (void *)Obj,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );

    AddUndoAction( U_UNDELETE, (void *)Obj, (void *)0 );
}



void ObjUp( ObjectList Obj )
{
    int
        Layer;
    ObjectList
        Next;

    Next = Obj->OL_Next;
    if( !Next ) {
        return;
    }

    AddUndoAction( U_REPOSITION, (void *)Obj, (void *)Obj->OL_Prev );

    Layer = Obj->OL_Header.OH_Layer;

    DeleteElem( (void *)Obj,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer] );

    if( Next->OL_Next ) Next->OL_Next->OL_Prev = Obj;
    else                Proj->LastList[Layer] = Obj;
    Obj->OL_Next = Next->OL_Next;

    Obj->OL_Prev = Next;
    Next->OL_Next = Obj;

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void ObjDown( ObjectList Obj )
{
    int
        Layer;
    ObjectList
        Prev;


    Prev = Obj->OL_Prev;
    if( !Prev ) {
        return;
    }

    AddUndoAction( U_REPOSITION, (void *)Obj, (void *)Obj->OL_Prev );

    Layer = Obj->OL_Header.OH_Layer;

    DeleteElem( (void *)Obj,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer] );

    if( Prev->OL_Prev ) {
        Prev->OL_Prev->OL_Next = Obj;
    }
    else {
        Proj->LayerList[Layer] = Obj;
    }

    Obj->OL_Next = Prev;
    Obj->OL_Prev = Prev->OL_Prev;
    Prev->OL_Prev = Obj;

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void ObjToTop( ObjectList Obj )
{
    int
        Layer;

    Layer = Obj->OL_Header.OH_Layer;

    AddUndoAction( U_REPOSITION, (void *)Obj, (void *)Obj->OL_Prev );

    DeleteElem( (void *)Obj,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
    AddToTail( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
}


void ObjToBot( ObjectList Obj )
{
    int
        Layer;

    Layer = Obj->OL_Header.OH_Layer;

    AddUndoAction( U_REPOSITION, (void *)Obj, (void *)Obj->OL_Prev );

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

    DeleteElem( (void *)Obj,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
    AddToHead( (void *)Obj,     (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );
}


void AddObject( ObjectPtr Data )
{
    int
        Layer;
    ObjectList
        Curr;
    int
        Counter;
    RasterEntry
        *Rast;

    Curr = (ObjectList)nalloc( sizeof( struct _ol ) );
    AddUndoAction( U_DELETE, (void *)Curr, (void *)0 );

    if( ObjectModes.OH_Kind == O_C_BEZ ) {
        if( ObjectModes.OH_Size < 3 )   ObjectModes.OH_Kind = O_O_BEZ;
    }

    Curr->OL_Header = ObjectModes;
    Curr->OL_Header.OH_Layer = Layer = Proj->CurrLayer;

    switch( ObjectModes.OH_Kind ) {
    case O_BITMAP :
        Curr->OL_Data.O_Bits = Data.O_Bits;
        Rast = RasterCache + Curr->OL_Data.O_Bits->ID;
        Rast->RefCount++;
        break;
    case O_EXTERNAL :
        Curr->OL_Data.O_Extern = Data.O_Extern;
        break;
    case O_GROUP :
        Curr->OL_Data.O_Objs = Data.O_Objs;
        break;
    case O_TEXTPATH :
        Curr->OL_Data.O_TextPath = (ObjTextPath *)nalloc( sizeof( ObjTextPath ) );
        *(Curr->OL_Data.O_TextPath) = *Data.O_TextPath;

        Curr->OL_Data.O_TextPath->T_String = nalloc( ObjectModes.OH_Size );
        strcpy( Curr->OL_Data.O_TextPath->T_String, Data.O_TextPath->T_String );

        Curr->OL_Data.O_TextPath->T_Path =
                        nalloc( Data.O_TextPath->T_NumPath * 2 * sizeof(float) );
        for( Counter = 0; Counter < 2*Data.O_TextPath->T_NumPath; Counter++ ) {
            Curr->OL_Data.O_TextPath->T_Path[Counter] =
                                Data.O_TextPath->T_Path[Counter];
        }
        break;

    case O_TEXT :
        Curr->OL_Data.O_Text = (ObjText *)nalloc( sizeof( ObjText ) );
        *(Curr->OL_Data.O_Text) = *Data.O_Text;

        Curr->OL_Data.O_Text->T_String = nalloc( ObjectModes.OH_Size );
        strcpy( Curr->OL_Data.O_Text->T_String, Data.O_Text->T_String );

        if( Curr->OL_Data.O_Text->T_Font ) {
            fnt_bounds(         Curr->OL_Data.O_Text->T_XPos,
                                Curr->OL_Data.O_Text->T_YPos,
                                Curr->OL_Data.O_Text->T_Rot,
                                Curr->OL_Data.O_Text->T_XSize,
                                Curr->OL_Data.O_Text->T_YSize,
                                Curr->OL_Data.O_Text->T_String,
                                Curr->OL_Data.O_Text->T_Font->FontData,
                                Curr->OL_Data.O_Text->T_Bounds  );
        }
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        Curr->OL_Data.O_Points =
                (float *)nalloc( ObjectModes.OH_Size * 2*sizeof(float) );
        for( Counter = 0; Counter < ObjectModes.OH_Size; Counter++ ) {
            if( GET_IND( Data.O_Points, Counter ) ) {
                SET_IND( Curr->OL_Data.O_Points, Counter );
                SET_FLG( Curr->OL_Data.O_Points, Counter,
                        GET_FLG( Data.O_Points, Counter ) &
                                (IND_MOVETO|IND_SPLINE) );
            }
            else {
                Curr->OL_Data.O_Points[2*Counter] = Data.O_Points[2*Counter];
                Curr->OL_Data.O_Points[2*Counter+1]=Data.O_Points[2*Counter+1];
            }
        }
        break;
    }

    ObjExtent( Curr,    &Curr->OL_XMin, &Curr->OL_YMin,
                        &Curr->OL_XMax, &Curr->OL_YMax, 1 );

    AddToTail( (void *)Curr,    (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer]  );

    DisplayNew( Curr, 1 );
}


ObjectList CopyObject( ObjectList Obj, float PX, float PY )
{
    int
        i;
    ObjectList
        Res;
    ObjectPtr
        O;

    Res = nalloc( sizeof(struct _ol) );

    Res->OL_Header = Obj->OL_Header;
    Res->OL_XMin = Obj->OL_XMin + PX;
    Res->OL_YMin = Obj->OL_YMin + PY;
    Res->OL_XMax = Obj->OL_XMax + PX;
    Res->OL_YMax = Obj->OL_YMax + PY;
    Res->OL_Prev = Res->OL_Next = 0;

    MakeACopyInto( Obj, PX, PY, &O );

    switch( Res->OL_Header.OH_Kind ) {
    case O_BITMAP :
        Res->OL_Data.O_Bits = O.O_Bits;
        break;

    case O_EXTERNAL :
        Res->OL_Data.O_Extern = O.O_Extern;
        break;

    case O_MASK :
        Res->OL_Data.O_Mask = O.O_Mask;
        break;

    case O_GROUP :
        Res->OL_Data.O_Objs = O.O_Objs;
        break;

    case O_TEXT :
        Res->OL_Data.O_Text = nalloc(sizeof(ObjText));
        *Res->OL_Data.O_Text = *O.O_Text;
        Res->OL_Data.O_Text->T_String = nalloc( Res->OL_Header.OH_Size );
        strcpy( Res->OL_Data.O_Text->T_String, O.O_Text->T_String );
        break;

    case O_TEXTPATH :
        Res->OL_Data.O_TextPath = nalloc( sizeof(ObjTextPath) );
        *Res->OL_Data.O_TextPath = *O.O_TextPath;
        Res->OL_Data.O_TextPath->T_String = nalloc( Res->OL_Header.OH_Size );
        strcpy( Res->OL_Data.O_TextPath->T_String, O.O_TextPath->T_String );
        Res->OL_Data.O_TextPath->T_Path =
                        nalloc( O.O_TextPath->T_NumPath * 2 * sizeof(float) );
        for( i = 0; i < 2*Res->OL_Data.O_TextPath->T_NumPath; i++ )
            Res->OL_Data.O_TextPath->T_Path[i] = O.O_TextPath->T_Path[i];
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        Res->OL_Data.O_Points=nalloc(Res->OL_Header.OH_Size*2*sizeof(float));
        for( i = 0; i < 2*Res->OL_Header.OH_Size; i++ )
            Res->OL_Data.O_Points[i] = O.O_Points[i];
        break;
    }

    return Res;
}


typedef struct _ll {
    struct _ll
        *Prev, *Next;
} *LinkedList;


void DeleteElem( void *Elem, void *Head, void *Tail )
{
    register LinkedList
        LElem, *LHead, *LTail;

    LElem = (LinkedList)Elem;
    LHead = (LinkedList *)Head;
    LTail = (LinkedList *)Tail;
    if( LElem->Prev )           LElem->Prev->Next = LElem->Next;
    else                        *LHead = LElem->Next;
    if( LElem->Next )           LElem->Next->Prev = LElem->Prev;
    else                        *LTail = LElem->Prev;
}


void AddToHead( void *Elem, void *Head, void *Tail )
{
    register LinkedList
        LElem, *LHead, *LTail;

    LElem = (LinkedList)Elem;
    LHead = (LinkedList *)Head;
    LTail = (LinkedList *)Tail;
    LElem->Prev = 0;
    LElem->Next = *LHead;
    if( *LHead )        (*LHead)->Prev = LElem;
    else                *LTail = LElem;
    *LHead = LElem;
}


void AddToTail( void *Elem, void *Head, void *Tail )
{
    register LinkedList
        LElem, *LHead, *LTail;

    LElem = (LinkedList)Elem;
    LHead = (LinkedList *)Head;
    LTail = (LinkedList *)Tail;
    LElem->Prev = *LTail;
    LElem->Next = 0;
    if( *LTail )        (*LTail)->Next = LElem;
    else                *LHead = LElem;
    *LTail = LElem;
}

static ObjectList
    GroupHead, GroupTail;
static int
    NumGroup;

static int fnt_addobj(  int vp,
                        float *Joints, int Count, int close,
                        int EdgeType, int EdgeVal, int EdgeJoin, float EdgeWidth,
                        int FillType, int FillVal )
{
    int
        i;
    ObjectList
        Obj;
    void
        *nalloc();

    if( !Count ) {
        /* No points to be added (so why were we called???) */
        return 0;
    }

    if( GET_IND( Joints, 0 ) && !(GET_FLG( Joints, 0 ) & 3) ) {
        Joints += 2;
        Count--;
    }

    if( !Count ) {
        /* No points to be added (so why were we called???) */
        return 0;
    }

    Obj = nalloc( sizeof( struct _ol ) );
    Obj->OL_Header.OH_Kind = close ? O_C_BEZ : O_O_BEZ;
    Obj->OL_Header.OH_EStyle = EdgeType;
    Obj->OL_Header.OH_EColor = EdgeVal;
    Obj->OL_Header.OH_EJoin = EdgeJoin;
    Obj->OL_Header.OH_FStyle = FillType;
    Obj->OL_Header.OH_FColor = FillVal;
    Obj->OL_Header.OH_Size = Count;
    Obj->OL_Header.OH_Layer = Proj->CurrLayer;
    Obj->OL_Header.OH_Weight = EdgeWidth;
    Obj->OL_Data.O_Points = nalloc( Count * 2 * sizeof(float) );
    for( i = 0; i < Count; i++ ) {
        Obj->OL_Data.O_Points[2*i]   = Joints[2*i];
        Obj->OL_Data.O_Points[2*i+1] = Joints[2*i+1];
    }

    AddToTail( (void *)Obj, (void *)&GroupHead, (void *)&GroupTail );

    ObjExtent( Obj,     &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax, 1 );

    NumGroup++;

    return 0;
}


void CvtToPaths( ObjectList Curr )
{
    ObjectList
        Obj;
    float
        TX, TY;
    int
        Layer;

    CheckTextBounds = 0;
    NumGroup = 0;
    GroupHead = GroupTail = 0;

    fnt_style(  Curr->OL_Header.OH_EStyle,
                Curr->OL_Header.OH_EColor,
                Curr->OL_Header.OH_EJoin,
                Curr->OL_Header.OH_Weight,
                Curr->OL_Header.OH_FStyle,
                Curr->OL_Header.OH_FColor );

    switch( Curr->OL_Header.OH_Kind ) {
    case O_TEXT :
        if( Curr->OL_Data.O_Text->T_Font ) {
            TX = Curr->OL_Data.O_Text->T_XPos;
            TY = Curr->OL_Data.O_Text->T_YPos;
            fnt_str(    Proj->Paper,
                        TX, TY,
                        Curr->OL_Data.O_Text->T_Rot,
                        Curr->OL_Data.O_Text->T_XSize,
                        Curr->OL_Data.O_Text->T_YSize,
                        Curr->OL_Data.O_Text->T_String,
                        Curr->OL_Data.O_Text->T_Font->FontData,
                        fnt_addobj );
        }
        break;

    case O_TEXTPATH :
        if( Curr->OL_Data.O_Text->T_Font ) {
            fnt_strpath(        Proj->Paper,
                                Curr->OL_Data.O_TextPath->T_Path,
                                Curr->OL_Data.O_TextPath->T_NumPath,
                                Curr->OL_Data.O_TextPath->T_XSize,
                                Curr->OL_Data.O_TextPath->T_YSize,
                                Curr->OL_Data.O_TextPath->T_String,
                                Curr->OL_Data.O_TextPath->T_Font->FontData,
                                fnt_addobj );
        }
        break;
    }

    if( GroupHead ) {
        Obj = nalloc( sizeof( struct _ol ) );
        Obj->OL_Header = ObjectModes;
        Obj->OL_Header.OH_Kind = O_GROUP;
        Obj->OL_Header.OH_Layer = Proj->CurrLayer;
        Obj->OL_Header.OH_Size = NumGroup;
        Obj->OL_Data.O_Objs = GroupHead;

        Layer = Curr->OL_Header.OH_Layer;
        DeleteElem( (void *)Curr,       (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );
        AddUndoAction( U_UNDELETE, (void *)Curr, (void *)0 );

        Layer = Proj->CurrLayer;
        AddToTail( (void *)Obj, (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer]  );
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                                &Obj->OL_XMax, &Obj->OL_YMax, 1 );
        /*Don't do the following until we decide what to do... */
        /*AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );*/
    }
    CheckTextBounds = 1;

}


/*** EOF objrouts.c ***/
