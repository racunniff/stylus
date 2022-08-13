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

#define DISTANCE        4.0             /* Max. distance for selection  */
#define ISNEG(x)        ((x) < 0)

ObjectList FindObject( float PX, float PY )
{
    int
        Layer;
    ObjectList
        Curr;

    for( Layer = Proj->NumLayers - 1; Layer >= 0; Layer-- ) {
        if( Proj->LayerFlags[Layer] & LF_ACTIVE ) {
            for( Curr = Proj->LastList[Layer]; Curr; Curr = Curr->OL_Prev ) {
                if( ObjectSelected( Curr, PX, PY ) ) {
                    return Curr;
                }
            }
        }
    }
    return (ObjectList)0;
}


SelectList IsSelected( ObjectList Obj )
{
    SelectList
        Curr;

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        if( Curr->SL_Object == Obj ) {
            return Curr;
        }
    }
    return (SelectList)0;
}


void UnSelectOne( ObjectList Obj )
{
    SelectList
        Curr;

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        if( Curr->SL_Object == Obj ) {
            DeleteElem( (void *)Curr,   (void *)&Proj->Selected,
                                        (void *)&Proj->LastSelect );
            if( Curr->SL_Object ) {
                HighlightObject( Curr->SL_Object );
            }
            nfree( Curr );
            return;
        }
    }
}


void SelectExtent( float *XMin, float *YMin, float *XMax, float *YMax )
{
    SelectList
        Curr;
    ObjectList
        Obj;

    *XMin = *YMin = 1e38;
    *XMax = *YMax = -1e38;
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        Obj = Curr->SL_Object;
        if( Obj->OL_XMin < *XMin )      *XMin = Obj->OL_XMin;
        if( Obj->OL_YMin < *YMin )      *YMin = Obj->OL_YMin;
        if( Obj->OL_XMax > *XMax )      *XMax = Obj->OL_XMax;
        if( Obj->OL_YMax > *YMax )      *YMax = Obj->OL_YMax;
    }
}


void SelectAll( void )
{
    int
        Layer;
    ObjectList
        Obj;

    /* UnSelect( 1 ); */
    for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
        if( Proj->LayerFlags[Layer] & LF_ACTIVE ) {
            for( Obj = Proj->LayerList[Layer]; Obj; Obj = Obj->OL_Next ) {
                if( !IsSelected( Obj ) )        Select( Obj );
            }
        }
    }
}


void Select( ObjectList Obj )
{
    SelectList
        Curr;

    Curr = (SelectList)nalloc( sizeof( struct _sl ) );
    Curr->SL_Object = Obj;

    AddToTail( (void *)Curr,    (void *)&Proj->Selected,
                                (void *)&Proj->LastSelect       );

    HighlightObject( Obj );
}


void UnSelect( int Delete )
{
    int
        Layer,
        DelThis;
    SelectList
        Temp,
        Curr;

    for( Curr = Proj->Selected; Curr; /* NO INCR */ ) {
        Temp = Curr->SL_Next;
        DelThis = 0;

        if( Curr->SL_Object ) {
            Layer = Curr->SL_Object->OL_Header.OH_Layer;
            if( !(Proj->LayerFlags[Layer] & LF_ACTIVE) ) {
                /* Oops - can't select an object on a non-active layer */
                DelThis = 1;
            }
            else if( Delete >= 0 ) {
                HighlightObject( Curr->SL_Object );
            }
        }

        if( Delete != 0 ) {
            DelThis = 1;
        }

        if( DelThis ) {
            if( Curr->SL_Prev ) {
                Curr->SL_Prev->SL_Next = Curr->SL_Next;
            }
            else {
                Proj->Selected = Curr->SL_Next;
            }
            if( Curr->SL_Next ) {
                Curr->SL_Next->SL_Prev = Curr->SL_Prev;
            }
            else {
                Proj->LastSelect = Curr->SL_Prev;
            }
            nfree( Curr );
        }

        Curr = Temp;
    }
}


void MakeTextBox( ObjectList Obj, float *Poly )
{
    (void)memcpy( Poly, Obj->OL_Data.O_Text->T_Bounds, 8*sizeof(float) );
}


static int pt_on_line(  float dx, float dy,
                        float dx1, float dy1,
                        float dx2, float dy2,
                        double maxdist )
{
    /* Note: this routine uses FLOATING POINT arithmetic
     * (not FIXED POINT arithmetic) to improve accuracy;
     * however, this reduces efficiency.  Sigh.
     */
    int16
        DX, DY;
    double
        x1, y1, x2, y2, px, py,
        a, b, c,
        dist;

    vp_vtog( Proj->Paper, dx1, dy1, &DX, &DY ); x1 = DX;        y1 = DY;
    vp_vtog( Proj->Paper, dx2, dy2, &DX, &DY ); x2 = DX;        y2 = DY;
    vp_vtog( Proj->Paper, dx, dy, &DX, &DY );   px = DX;        py = DY;

    if( fabs( x2 - x1 ) <= DISTANCE ) {
        /* The line is vertical */
        if( (fabs( px-x1 ) > DISTANCE) || (fabs( px-x2 ) > DISTANCE) ) {
            /* The point isn't close to that horizontal region */
            return 0;
        }
        else if( ((py < y1) && (py < y2)) || ((py > y1) && (py > y2)) ) {
            /* The point is outside the vertical range */
            return 0;
        }
        else {
            /* The point is close to the line! */
            return 1;
        }
    }
    else if( fabs( y2 - y1 ) <= DISTANCE ) {
        /* The line is horizontal */
        if( (fabs( py-y1 ) > DISTANCE) || (fabs( py-y2 ) > DISTANCE) ) {
            /* The point isn't close to that vertical region */
            return 0;
        }
        else if( ((px < x1) && (px < x2)) || ((px > x1) && (px > x2)) ) {
            /* The point is outside the horizontal range */
            return 0;
        }
        else {
            /* The point is close to the line! */
            return 1;
        }
    }

    if(         (((px < x1) && (px < x2)) || ((px > x1) && (px > x2))) ||
                (((py < y1) && (py < y2)) || ((py > y1) && (py > y2)))  )
    {
        /* The point is outside the bounding box */
        return 0;
    }

    /* [a,b,c] is the homogeneous representation of the line */
    a = y2 - y1;        b = x1 - x2;    c = x2*y1 - y2*x1;

    /* dist is the distance from the point to the line */
    dist = (a*px + b*py + c) / sqrtf( a*a + b*b );

    if( fabs( dist ) <= maxdist ) {
        /* The point is close to the line! */
        return 1;
    }
    else {
        /* The point is far from the line */
        return 0;
    }
}


static int intersects(  float x, float y,
                        float y0,
                        float x1, float y1,
                        float x2, float y2,
                        float y3 )
{
    float
        temp;

    if( y1 == y2 ) {
        /* Horizontal line */
        if( y == y1 ) {
            if( ISNEG(y-y0) != ISNEG(y-y3) ) {
                /* The line is:          _/     */
                /*                      /       */
                return 0;
            }
            else {
                /* The line is:          \_/    */
                return x <= x1;
            }
        }
        else {
            return 0;
        }
    }

    if( ((y < y1) && (y < y2)) || ((y > y1) && (y > y2)) ) {
        /* The point can't intersect the line */
        return 0;
    }

    if( y == y2 ) {
        if( (y3 != y2) && (ISNEG(y-y3) == ISNEG(y-y1)) ) {
            /* We are at a pointy bit */
            return x <= x2;
        }
        else {
            /* Can't intersect second point */
            return 0;
        }
    }

    temp = _intersect( y1, x1, y2, x2, y );

    if( temp >= x ) {
        /* The intersection is to the right of the point */
        return 1;
    }
    else {
        /* The intersection is to the left of the point */
        return 0;
    }
}


static int pt_in_sub( float *Poly, int n, float X, float Y )
{
    int
        count, i;

    n *= 2;
    count = 0;

    for( i = 0; i < n; i += 2 ) {
        if( GET_IND( Poly, ((i+n-2)%n)/2 ) ) {
            count += intersects( X, Y,  Poly[(i+n-3)%n],
                                        Poly[i],        Poly[i+1],
                                        Poly[(i+2)%n],  Poly[(i+3)%n],
                                        Poly[(i+5)%n] );
        }
        else if( GET_IND( Poly, ((i+2)%n)/2 ) ) {
            count += intersects( X, Y,  Poly[(i+n-1)%n],
                                        Poly[i],        Poly[i+1],
                                        Poly[(i+4)%n],  Poly[(i+5)%n],
                                        Poly[(i+7)%n] );
        }
        else if( GET_IND( Poly, ((i+4)%n)/2 ) ) {
            count += intersects( X, Y,  Poly[(i+n-1)%n],
                                        Poly[i],        Poly[i+1],
                                        Poly[(i+2)%n],  Poly[(i+3)%n],
                                        Poly[(i+7)%n] );
        }
        else if( !GET_IND( Poly, i/2 ) ) {
            count += intersects( X, Y,  Poly[(i+n-1)%n],
                                        Poly[i],        Poly[i+1],
                                        Poly[(i+2)%n],  Poly[(i+3)%n],
                                        Poly[(i+5)%n] );
        }
    }

    return count;
}


static int pt_in_poly( float *Poly, int n, float X, float Y )
{
    int
        sum, i, p0;

    for( i = sum = p0 = 0; i < n; i++ ) {
        if( GET_IND( Poly, i ) && (GET_FLG( Poly, i ) & IND_MOVETO) ) {
            sum += pt_in_sub( Poly + 2*p0, i - p0, X, Y );
            if( GET_FLG( Poly, i ) & ~IND_MOVETO ) {
                p0 = i;
            }
            else {
                p0 = i + 1;
            }
        }
    }
    sum += pt_in_sub( Poly + 2*p0, n - p0, X, Y );
    return sum % 2;
}


static int PolySelected(        float *Poly, int n, float X, float Y,
                                float weight, int CheckInside )
{
    int
        i, p0, res;
    int16
        tx, y1, y2;
    float
        Dist;

    n = _vp_flatten( Proj->Paper, Poly, n, CheckInside, &Poly );

    vp_vtog( Proj->Paper, 0., 0., &tx, &y1 );
    vp_vtog( Proj->Paper, 0., weight, &tx, &y2 );
    Dist = y2 - y1;     if( Dist < 0 )  Dist = -Dist;
    if( Dist < DISTANCE )       Dist = DISTANCE;

    if( CheckInside && (WYSIWYG != WYSIWYG_WIRE) ) {
        res = pt_in_poly( Poly, n, X, Y );
        if( res ) {
            nfree( (void *)Poly );
            return 1;
        }
    }

    n *= 2;
    for( i = p0 = 0; i < n; ) {
        if( GET_IND( Poly, i/2 ) ) {
            if( CheckInside ) {
                res = pt_on_line( X, Y, Poly[i-2],Poly[i-1],
                                        Poly[p0],Poly[p0+1],
                                        Dist );
                if( res ) {
                    nfree( (void *)Poly );
                    return 1;
                }
            }
            p0 = i + 2;
        }
        else if( (i < (n-2)) && !GET_IND( Poly, (i+2)/2 ) ) {
            if( pt_on_line( X, Y,       Poly[i  ],      Poly[i+1],
                                        Poly[i+2],      Poly[i+3],
                                        Dist ) )
            {
                nfree( (void *)Poly );
                return 1;
            }
        }
        i += 2;
    }
    if( CheckInside ) {
        res = pt_on_line( X, Y, Poly[n-2],Poly[n-1],
                                Poly[p0],Poly[p0+1],
                                Dist );
        if( res ) {
            nfree( (void *)Poly );
            return 1;
        }
    }
    nfree( (void *)Poly );
    return 0;
}


static int GroupSelected( ObjectList Obj, float X, float Y )
{
    for( /* NO INIT */; Obj; Obj = Obj->OL_Next ) {
        if( ObjectSelected( Obj, X, Y ) ) {
            return 1;
        }
    }
    return 0;
}


static int TextSelected( ObjectList Obj, float X, float Y )
{
    float
        Poly[8];

    MakeTextBox( Obj, Poly );
    return pt_in_poly( Poly, 4, X, Y );
}


int ObjectSelected( ObjectList Obj, float SelX, float SelY )
{
    int
        Save,
        RetVal;
    float
        TW,
        X1, Y1, X2, Y2,
        DX, DY;

    vp_gtov( Proj->Paper, 0, 0, &X1, &Y1 );
    vp_gtov( Proj->Paper, 3, 3, &X2, &Y2 );
    DX = X2 - X1;       DY = Y2 - Y1;

    if(         ((Obj->OL_XMax - Obj->OL_XMin) > DX) &&
                ((Obj->OL_YMax - Obj->OL_YMin) > DY) &&
                        ((SelX < Obj->OL_XMin) || (SelY < Obj->OL_YMin) ||
                         (SelX > Obj->OL_XMax) || (SelY > Obj->OL_YMax))    ) {
        return 0;
    }

    switch( Obj->OL_Header.OH_Kind ) {
        case O_TEXT :
            RetVal = TextSelected( Obj, SelX, SelY );
            break;
        case O_TEXTPATH :
            TW = (3*Obj->OL_Data.O_TextPath->T_YSize)/4;
            RetVal = PolySelected(      Obj->OL_Data.O_TextPath->T_Path,
                                        Obj->OL_Data.O_TextPath->T_NumPath,
                                        SelX, SelY,
                                        TW, 0 );
            break;
        case O_C_BEZ :
            Save = WYSIWYG;
            if( Obj->OL_Header.OH_FStyle == F_NONE )    WYSIWYG = WYSIWYG_WIRE;
            RetVal = PolySelected(      Obj->OL_Data.O_Points,
                                        Obj->OL_Header.OH_Size,
                                        SelX, SelY,
                                        Obj->OL_Header.OH_Weight, 1 );
            WYSIWYG = Save;
            break;
        case O_MASK :
            /* See if border selected... */
            Save = WYSIWYG;
            if( Obj->OL_Header.OH_FStyle == F_NONE )    WYSIWYG = WYSIWYG_WIRE;
            RetVal = PolySelected(      Obj->OL_Data.O_Mask->Path,
                                        Obj->OL_Header.OH_Size,
                                        SelX, SelY,
                                        Obj->OL_Header.OH_Weight, 1 );
            WYSIWYG = Save;

            /* See if interior selected... */
            if( !RetVal ) {
                RetVal = PolySelected(  Obj->OL_Data.O_Mask->Path,
                                        Obj->OL_Header.OH_Size,
                                        SelX, SelY,
                                        Obj->OL_Header.OH_Weight, 1 );
                if( RetVal ) {
                    RetVal = GroupSelected( Obj->OL_Data.O_Mask->Contents,
                                                SelX, SelY );
                }
            }
            break;
        case O_O_BEZ :
            RetVal = PolySelected(      Obj->OL_Data.O_Points,
                                        Obj->OL_Header.OH_Size,
                                        SelX, SelY,
                                        Obj->OL_Header.OH_Weight, 0 );
            break;
        case O_EXTERNAL :
            RetVal = ObjectSelected(Obj->OL_Data.O_Extern->Object, SelX, SelY);
            break;
        case O_GROUP :
            RetVal = GroupSelected( Obj->OL_Data.O_Objs, SelX, SelY );
            break;
        case O_BITMAP :
            /* TBD: Rotation */
            if( (SelX>=Obj->OL_Data.O_Bits->XPos) &&
                (SelY>=Obj->OL_Data.O_Bits->YPos) &&
                (SelX<=(Obj->OL_Data.O_Bits->XPos+Obj->OL_Data.O_Bits->XSize))&&
                (SelY<=(Obj->OL_Data.O_Bits->YPos+Obj->OL_Data.O_Bits->YSize)) )
            {
                RetVal = 1;
            }
            else {
                RetVal = 0;
            }
            break;
    }

    return RetVal;
}


/*** EOF select.c ***/
