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

/* Stuff for saving/restoring echos */
static float
    GAX, GAY, GAX1, GAY1, GAX2, GAY2;
static int
    EchoSave;

/* Stuff for UpdateEcho */
static float
    ShiftX, ShiftY,
    Curve0, Curve1,
    Curve2, Curve3,
    Curve4, Curve5,
    XForm[6],
    EchoPoly[20];
static int
    FromCorner,
    NumPoly, PolyPos;

void RotateFrom( float *X, float *Y )
{
    float
        X1, Y1, X2, Y2;

    ShiftX = *X;        ShiftY = *Y;
    switch( RotType & FROM_MASK ) {
    case FROM_CENTER :
        SelectExtent( &X1, &Y1, &X2, &Y2 );
        *X = (X1 + X2)/2;
        *Y = (Y1 + Y2)/2;
        break;
    case FROM_SELECT :
        /* TBD: Eventually use X and Y registers */
        break;
    case FROM_POINT :
        *X = RotPX;     *Y = RotPY;
        break;
    }
}


void ScaleFrom( float *X, float *Y )
{
    float
        X1, Y1, X2, Y2;

    ShiftX = *X;        ShiftY = *Y;
    switch( SizeType & FROM_MASK ) {
    case FROM_CENTER :
        SelectExtent( &X1, &Y1, &X2, &Y2 );
        *X = (X1 + X2)/2;
        *Y = (Y1 + Y2)/2;
        break;
    case FROM_CORNER :
        SelectExtent( &X1, &Y1, &X2, &Y2 );
        if( Proj->PaperMinX < Proj->PaperMaxX ) *X = X1;
        else                                    *X = X2;
        if( Proj->PaperMinY < Proj->PaperMaxY ) *Y = Y1;
        else                                    *Y = Y2;
        break;
    case FROM_SELECT :
        /* TBD: Eventually use X and Y registers */
        break;
    case FROM_POINT :
        *X = SizePX;    *Y = SizePY;
        break;
    }
}


void PointToAngle( float *X, float *Y )
{
    *X = i_atan2( *Y - AnchorY1, *X - AnchorX1 ) - AnchorX2;
    if( ((RotType & ROT_MASK) == ROT_INCR) && (RotAngle != 0.) ) {
        *X = RotAngle * (int)rintf( ( *X)/(RotAngle ) );
    }
}


void PointToScale( float *X, float *Y )
{
    if( AnchorX2 == AnchorX1 ) {
        *X = *X - AnchorX1;
    }
    else {
        *X = ( *X - AnchorX1)/(AnchorX2 - AnchorX1 );
    }

    if( AnchorY2 == AnchorY1 ) {
        *Y = *Y - AnchorY1;
    }
    else {
        *Y = ( *Y - AnchorY1)/(AnchorY2 - AnchorY1 );
    }
}


void SetShift( float X, float Y )
{
    ShiftX = X; ShiftY = Y;
}


void ShiftMove( float *X, float *Y )
{
    float
        Angle,
        TX, TY;
    int
        Octant;

    switch( EchoType ) {
    /* Shifting has no effect on these... */
    case LOC_CHAR :
    case LOC_HSIZE :
    case LOC_VSIZE :
    case LOC_PSIZE :
    case LOC_PPOLY :
    case LOC_NONE :     return;
    /* TBD: Shift according to some other criteria... */
    case LOC_ROT :
    case LOC_SIZE :
    case LOC_ANCH :
    case LOC_POINT :
    case LOC_BEZ12 :
    case LOC_BEZ2 :
    case LOC_CURVE :    return;
    }

    TX = *X - ShiftX;   TY = *Y - ShiftY;
    Angle = i_atan2( TY, TX );
    while( Angle < 0. ) Angle += 360.;

    Octant = (int)rintf(Angle+22.5)/45;
    switch( Octant ) {
    case 8 :
    case 0 :
        /* 0 degrees right */
        *Y = ShiftY;
        break;
    case 1 :
        /* 45 degrees up right */
        if( TX > TY ) {
            *X = ShiftX + TX;   *Y = ShiftY + TX;
        }
        else {
            *X = ShiftX + TY;   *Y = ShiftY + TY;
        }
        break;
    case 2 :
        /* 90 degrees up */
        *X = ShiftX;
        break;
    case 3 :
        /* 135 degrees up left */
        if( (-TX) > TY ) {
            *X = ShiftX + TX;   *Y = ShiftY - TX;
        }
        else {
            *X = ShiftX - TY;   *Y = ShiftY + TY;
        }
        break;
    case 4 :
        /* 180 degrees left */
        *Y = ShiftY;
        break;
    case 5 :
        /* 225 degrees down left */
        if( (-TX) > (-TY) ) {
            *X = ShiftX + TX;   *Y = ShiftY + TX;
        }
        else {
            *X = ShiftX + TY;   *Y = ShiftY + TY;
        }
        break;
    case 6 :
        /* 270 degrees down */
        *X = ShiftX;
        break;
    case 7 :
        /* 315 degrees down right */
        if( TX > (-TY) ) {
            *X = ShiftX + TX;   *Y = ShiftY - TX;
        }
        else {
            *X = ShiftX - TY;   *Y = ShiftY + TY;
        }
        break;
    }
}


static void DoXForm( float *X, float *Y )
{
    float
        TX, TY;

    TX = (XForm[0])*(*X) + (XForm[2])*(*Y) + XForm[4];
    TY = (XForm[1])*(*X) + (XForm[3])*(*Y) + XForm[5];
    *X = TX;    *Y = TY;
}


static void DisplayPoly( float *p, int n, int k )
{
    int
        i, j, p0;
    float
        X1, Y1, X2, Y2;

    if( GET_IND( p, 0 ) ) {
        p0 = 1;
    }
    else {
        p0 = 0;
    }

    for( i = 0; i < n; i++ ) {
        if( GET_IND( p, i ) ) {
            if( GET_FLG( p, i ) & IND_MOVETO ) {
                p0 = i + 1;
            }
            if( GET_FLG( p, i ) & IND_SPLINE ) {
                for( j = 0; j < 10; j++ )  {
                    EchoPoly[j] = p[2*i+j];
                }
                SET_FLG( EchoPoly, 0, IND_SPLINE );
                for( j = 2; j < 10; j += 2 ) {
                    DoXForm( EchoPoly + j, EchoPoly + j + 1 );
                }
                vp_bez( Proj->Paper, EchoPoly, 5, 0, 1, 255, 0, 0., 0, 0 );
                i += 3;
            }
        }
        else {
            X1 = p[2*i];        Y1 = p[2*i+1];
            DoXForm( &X1, &Y1 );
            if( i < (n - 1) ) {
                if( GET_IND( p, i+1 ) ) {
                    if( GET_FLG( p, i+1 ) & IND_MOVETO ) {
                        if( k ) {
                            X2 = p[2*p0];       Y2 = p[2*p0+1];
                            DoXForm( &X2, &Y2 );
                            vp_line( Proj->Paper, X1, Y1, X2, Y2 );
                        }
                    }
                    else {
                        X2 = p[2*i+4];  Y2 = p[2*i+5];
                        DoXForm( &X2, &Y2 );
                        vp_line( Proj->Paper, X1, Y1, X2, Y2 );
                    }
                }
                else {
                    X2 = p[2*i+2];      Y2 = p[2*i+3];
                    DoXForm( &X2, &Y2 );
                    vp_line( Proj->Paper, X1, Y1, X2, Y2 );
                }
            }
            else if( k ) {
                X2 = p[2*p0];   Y2 = p[2*p0+1];
                DoXForm( &X2, &Y2 );
                vp_line( Proj->Paper, X1, Y1, X2, Y2 );
            }
        }
    }
}


static void DisplayXForm( ObjectList Obj )
{
    if( Proj->PaperMinX < Proj->PaperMaxX ) {
        if(     (Obj->OL_XMin > Proj->PaperMaxX) ||
                (Obj->OL_XMax < Proj->PaperMinX)        )
            return;
    }
    else {
        if(     (Obj->OL_XMin > Proj->PaperMinX) ||
                (Obj->OL_XMax < Proj->PaperMaxX)        )
            return;
    }
    if( Proj->PaperMinY < Proj->PaperMaxY ) {
        if(     (Obj->OL_YMin > Proj->PaperMaxY) ||
                (Obj->OL_YMax < Proj->PaperMinY)        )
            return;
    }
    else {
        if(     (Obj->OL_YMin > Proj->PaperMinY) ||
                (Obj->OL_YMax < Proj->PaperMaxY)        )
            return;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        /* TBD: Rotation */
        EchoPoly[0] = Obj->OL_Data.O_Bits->XPos;
        EchoPoly[1] = Obj->OL_Data.O_Bits->YPos;
        EchoPoly[2] = EchoPoly[0] + Obj->OL_Data.O_Bits->XSize;
        EchoPoly[3] = EchoPoly[1];
        EchoPoly[4] = EchoPoly[0] + Obj->OL_Data.O_Bits->XSize;
        EchoPoly[5] = EchoPoly[1] + Obj->OL_Data.O_Bits->YSize;
        EchoPoly[6] = EchoPoly[0];
        EchoPoly[7] = EchoPoly[1] + Obj->OL_Data.O_Bits->YSize;
        DisplayPoly( EchoPoly, 4, 1 );
        break;

    case O_TEXTPATH :
        DisplayPoly(    Obj->OL_Data.O_TextPath->T_Path,
                        Obj->OL_Data.O_TextPath->T_NumPath,
                        0 );
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        DisplayPoly(    Obj->OL_Data.O_Points,
                        Obj->OL_Header.OH_Size,
                        Obj->OL_Header.OH_Kind == O_C_BEZ );
        break;

    case O_TEXT :
        MakeTextBox( Obj, EchoPoly );
        DisplayPoly( EchoPoly, 4, 1 );
        break;

    case O_EXTERNAL :
        DisplayXForm( Obj->OL_Data.O_Extern->Object );
        break;

    case O_MASK :
        DisplayPoly(    Obj->OL_Data.O_Mask->Path,
                        Obj->OL_Header.OH_Size,
                        1 );
        break;

    case O_GROUP :
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            DisplayXForm( Obj );
        }
        break;

    }
}


static void EchoAt( float X, float Y, int Echo, int Coords )
{
    SelectList
        Curr;
    float
        DX, DY,
        TX, TY,
        Angle,
        Cos2, Sin2,
        SinCos,
        CosX, SinX;

#define XPOINT(CX,X,Y)  ((CX) + (X)*CosX - (Y)*SinX)
#define YPOINT(CY,X,Y)  ((CY) - (Y)*CosX - (X)*SinX)

    InverseVid();       SetLinePat( 0xFFFF );
    Highlighting = 1;

    /* Fix up location to be in the correct quadrant */
    if( !FromCorner ) {
        switch( Echo ) {
        case LOC_POLY :
        case LOC_PPOLY :
            if( Proj->PaperMinX < Proj->PaperMaxX ) {
                if( X < AnchorX1 )      X = 2*AnchorX1 - X;
            }
            else {
                if( X > AnchorX1 )      X = 2*AnchorX1 - X;
            }
            if( Proj->PaperMinY < Proj->PaperMaxY ) {
                if( Y < AnchorY1 )      Y = 2*AnchorY1 - Y;
            }
            else {
                if( Y > AnchorY1 )      Y = 2*AnchorY1 - Y;
            }
            break;
        }
    }

    switch( Echo ) {
    case LOC_POLY :
    case LOC_SIZE :
        DX = X; DY = Y;
        PointToScale( &DX, &DY );
        XForm[0] = DX;          XForm[1] = 0.;
        XForm[2] = 0.;  XForm[3] = DY;
        XForm[4] = -(AnchorX1)*(DX) + AnchorX1;
        XForm[5] = -(AnchorY1)*(DY) + AnchorY1;

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else if( Echo == LOC_POLY ) {
            DisplayPoly( AnchPoly, NumAnchPoly, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( X - AnchorX1, Y - AnchorY1, 1 );
        break;

    case LOC_BOX :
        vp_box( Proj->Paper, AnchorX, AnchorY, X, Y, 0 );
        if( Coords ) UpdateCoords( X - AnchorX, Y - AnchorY, 1 );
        break;

    case LOC_LINE :
        vp_line( Proj->Paper, AnchorX, AnchorY, X, Y );
        if( Coords ) UpdateCoords( X, Y, 1 );
        break;

    case LOC_2LINE :
        vp_line( Proj->Paper, AnchorX1, AnchorY1, X, Y );
        vp_line( Proj->Paper, AnchorX2, AnchorY2, X, Y );
        if( Coords ) UpdateCoords( X, Y, 1 );
        break;

    case LOC_ROT :
        Angle = X;
        PointToAngle( &Angle, &Y );
        CosX = icos(Angle);             SinX = isin(Angle);

        /* Set up transformation matrix */
        XForm[0] = CosX;        XForm[1] = SinX;
        XForm[2] = -SinX;       XForm[3] = CosX;
        XForm[4] = -(AnchorX1)*(CosX) + (AnchorY1)*(SinX) + AnchorX1;
        XForm[5] = -(AnchorX1)*(SinX) - (AnchorY1)*(CosX) + AnchorY1;

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 7, 0 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( Angle, 0., 0 );
        break;

    case LOC_HSIZE :
        DX = X;
        PointToScale( &DX, &Y );
        XForm[0] = DX;          XForm[1] = 0.;
        XForm[2] = 0.;  XForm[3] = 1.;
        XForm[4] = -(AnchorX1)*(DX) + AnchorX1;
        XForm[5] = 0.;

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( X, AnchorY2, 1 );
        break;

    case LOC_VSIZE :
        DY = Y;
        PointToScale( &X, &DY );
        XForm[0] = 1.;  XForm[1] = 0.;
        XForm[2] = 0.;  XForm[3] = DY;
        XForm[4] = 0.;
        XForm[5] = -(AnchorY1)*(DY) + AnchorY1;

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( AnchorX2, Y, 1 );
        break;

    case LOC_PPOLY :
    case LOC_PSIZE :
        TX = X; TY = Y;
        PointToScale( &TX, &TY );

        DX = X - AnchorX1;      DY = Y - AnchorY1;
        if( Proj->PaperMinX > Proj->PaperMaxX ) DX = -DX;
        if( Proj->PaperMinY > Proj->PaperMaxY ) DY = -DY;

        if( fabsf(TY) > fabsf(TX) ) {
            if( FSIGN(DX) == FSIGN(DY) )        TX = TY;
            else                                TX = -TY;
        }
        else {
            if( FSIGN(DX) == FSIGN(DY) )        TY = TX;
            else                                TY = -TX;
        }
        XForm[0] = TX;  XForm[1] = 0.;
        XForm[2] = 0.;  XForm[3] = TY;
        XForm[4] = -(AnchorX1)*(TX) + AnchorX1;
        XForm[5] = -(AnchorY1)*(TY) + AnchorY1;

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else if( Echo == LOC_PPOLY ) {
            DisplayPoly( AnchPoly, NumAnchPoly, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        break;

    case LOC_MOVE :
        if( FastEdit ) {
            vp_box( Proj->Paper,        X + AnchorX1, Y + AnchorY1,
                                        X + AnchorX2, Y + AnchorY2,     0 );
        }
        else {
            XForm[0] = 1.;      XForm[1] = 0.;
            XForm[2] = 0.;      XForm[3] = 1.;
            XForm[4] = X - AnchorX1;
            XForm[5] = Y - AnchorY1;

            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( X, Y, 1 );
        break;

    case LOC_SKEW :
        if( AnchorY1 != AnchorY2 )
            TX = (X - AnchorX1)/(AnchorY1-AnchorY2);
        else
            TX = 0.;
        if( AnchorX1 != AnchorX2 )
            TY = (Y - AnchorY1)/(AnchorX1-AnchorX2);
        else
            TY = 0.;

        XForm[0] = 1.;  XForm[1] = TY;
        XForm[2] = TX;          XForm[3] = 1.;
        XForm[4] = -(TX)*(AnchorY2);
        XForm[5] = -(TY)*(AnchorX2);
        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( TX, TY, 1 );
        break;

    case LOC_MIRROR :
        Angle = i_atan2( Y - AnchorY1, X - AnchorX1 );
        CosX = icos(Angle);             SinX = isin(Angle);
        Cos2 = (CosX)*(CosX);
        Sin2 = (SinX)*(SinX);
        SinCos = (SinX)*(CosX);

        XForm[0] = Cos2 - Sin2;
        XForm[2] = 2*SinCos;
        XForm[4] = (-Cos2+Sin2+1.)*(AnchorX1) - 2*(SinCos)*(AnchorY1);
        XForm[1] = 2*SinCos;
        XForm[3] = Sin2 - Cos2;
        XForm[5] = (-Sin2+Cos2+1.)*(AnchorY1) - 2*(SinCos)*(AnchorX1);

        SetLinePat( 0xF0F0 );
        vp_line( Proj->Paper, 2*AnchorX1-X, 2*AnchorY1-Y, X, Y );
        SetLinePat( 0xFFFF );

        if( FastEdit ) {
            DisplayPoly( EchoPoly, 4, 1 );
        }
        else {
            for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
                DisplayXForm( Curr->SL_Object );
            }
        }
        if( Coords ) UpdateCoords( Angle, 0., 0 );
        break;

    case LOC_CHAR :
        vp_box( Proj->Paper,    X + AnchorX1, Y + AnchorY1,
                                X + AnchorX2, Y + AnchorY2,     0 );
        if( Coords ) UpdateCoords( X, Y, 1 );
        break;

    case LOC_CURVE :
        if( FastEdit ) {
            EchoPoly[2] = Curve0 + X - Curve2;
            EchoPoly[3] = Curve1 + Y - Curve3;
            EchoPoly[4] = X;
            EchoPoly[5] = Y;
            EchoPoly[6] = Curve4 + X - Curve2;
            EchoPoly[7] = Curve5 + Y - Curve3;
            vp_bez( Proj->Paper, EchoPoly, 5, 0, 1, 255, 0, 0., 0, 0 );
        }
        else {
            EchoPoly[6] = Curve0 + X - Curve2;
            EchoPoly[7] = Curve1 + Y - Curve3;
            EchoPoly[8] = EchoPoly[12] = X;
            EchoPoly[9] = EchoPoly[13] = Y;
            EchoPoly[14] = Curve4 + X - Curve2;
            EchoPoly[15] = Curve5 + Y - Curve3;
            vp_bez( Proj->Paper, EchoPoly, 10, 0, 1, 255, 0, 0., 0, 0 );
        }
        if( Coords )    UpdateCoords( X, Y, 1 );
        break;

    case LOC_ANCH :
        EchoPoly[8] = EchoPoly[12] = X;
        EchoPoly[9] = EchoPoly[13] = Y;
        vp_bez( Proj->Paper, EchoPoly, 10, 0, 1, 255, 0, 0., 0, 0 );
        if( Coords )    UpdateCoords( X, Y, 1 );
        break;

    case LOC_POINT :
        EchoPoly[2*PolyPos] = X;
        EchoPoly[2*PolyPos+1] = Y;
        vp_bez( Proj->Paper, EchoPoly, NumPoly, 0, 1, 255, 0, 0., 0, 0 );
        if( Coords )    UpdateCoords( X, Y, 1 );
        break;

    case LOC_BEZ12 :
        EchoPoly[4] = EchoPoly[6] = X;
        EchoPoly[5] = EchoPoly[7] = Y;
        vp_bez( Proj->Paper, EchoPoly, 5, 0, 1, 255, 0, 0., 0, 0 );
        if( Coords )    UpdateCoords( X, Y, 1 );
        break;

    case LOC_BEZ2 :
        EchoPoly[6] = X;        EchoPoly[7] = Y;
        vp_bez( Proj->Paper, EchoPoly, 5, 0, 1, 255, 0, 0., 0, 0 );
        if( Coords )    UpdateCoords( X, Y, 1 );
        break;
    }

}


void UpdateEcho( float X1, float Y1, float X2, float Y2, int Echo, int Flags )
{
    if( Flags & 0x01 ) {
        EchoAt( X1, Y1, Echo, 0 );
    }

    if( Flags & 0x02 ) {
        EchoAt( X2, Y2, Echo, 1 );
        return;
    }
    Highlighting = 0;
}


void SetEcho( int VP, int Echo, float X1, float Y1, float X2, float Y2 )
{
    int
        InBez, i, n, l;

    if( Echo != LOC_NONE ) {
        FromCorner = 0;
        if( Echo < 0 ) {
            FromCorner = 1;
            Echo = -Echo;
        }
    }

    switch( Echo ) {
    case LOC_BOX   :
    case LOC_LINE  :
        EFlags = 0x02;
        AnchorX = ShiftX = X1;  AnchorY = ShiftY = Y1;
        break;
    case LOC_PPOLY :
    case LOC_PSIZE :
        if( fabsf(X2 - X1) < EPSILON ) {
            X2 = X1 + 1.;
        }
        if( fabsf(Y2 - Y1) < EPSILON ) {
            Y2 = Y1 + 1.;
        }
        /* FALLTHROUGH */
    case LOC_POLY :
        ShiftX = X1;    ShiftY = Y1;
        /* FALLTHROUGH */
    case LOC_HSIZE :
    case LOC_VSIZE:
    case LOC_SIZE :
        EFlags = 0x02;
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        if( FastEdit ) {
            if( (Echo == LOC_POLY) || (Echo == LOC_PPOLY) ) {
                if( FromCorner ) {
                    EchoPoly[0] = X1;           EchoPoly[1] = Y1;
                }
                else {
                    EchoPoly[0] = X1 - 1.;      EchoPoly[1] = Y1 - 1.;
                }
                EchoPoly[4] = X1 + 1.;  EchoPoly[5] = Y1 + 1.;
            }
            else {
                SelectExtent( EchoPoly, EchoPoly+1, EchoPoly+4, EchoPoly+5 );
            }
            EchoPoly[2] = EchoPoly[4];
            EchoPoly[3] = EchoPoly[1];
            EchoPoly[6] = EchoPoly[0];
            EchoPoly[7] = EchoPoly[5];
        }
        break;

    case LOC_CHAR :
        EFlags = 0x02;
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        break;

    case LOC_2LINE :
        EFlags = 0x02;
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        ShiftX = (X1 + X2) / 2; ShiftY = (Y1 + Y2) / 2;
        break;

    case LOC_MOVE :
        EFlags = 0x02;
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        ShiftX = X1;    ShiftY = Y1;
        break;

    case LOC_SKEW :
    case LOC_MIRROR :
        EFlags = 0x02;
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        ShiftX = X1;    ShiftY = Y1;
        if( FastEdit ) {
            SelectExtent( &X1, &Y1, &X2, &Y2 );
            EchoPoly[0] = X1;   EchoPoly[1] = Y1;
            EchoPoly[2] = X1;   EchoPoly[3] = Y2;
            EchoPoly[4] = X2;   EchoPoly[5] = Y2;
            EchoPoly[6] = X2;   EchoPoly[7] = Y1;
        }
        break;

    case LOC_ROT :
        AnchorX1 = X1;  AnchorY1 = Y1;
        AnchorX2 = X2;  AnchorY2 = Y2;
        EFlags = 0x02;
        if( FastEdit ) {
            SelectExtent( &X1, &Y1, &X2, &Y2 );
            EchoPoly[0] = (X1 + X2) / 2;        EchoPoly[1] = (Y1 + Y2) / 2;
            EchoPoly[2] = X2;                   EchoPoly[3] = (Y1 + Y2) / 2;
            EchoPoly[4] = X2;                   EchoPoly[5] = Y1;
            EchoPoly[6] = X1;                   EchoPoly[7] = Y1;
            EchoPoly[8] = X1;                   EchoPoly[9] = Y2;
            EchoPoly[10] = X2;                  EchoPoly[11] = Y2;
            EchoPoly[12] = X2;                  EchoPoly[13] = (Y1 + Y2) / 2;
        }
        break;

    case LOC_NONE  :
        if( (EchoType != LOC_NONE) && (EFlags & 0x01) ) {
            UpdateEcho( CurrX, CurrY, 0., 0., EchoType, 0x01 );
            FromCorner = 0;
        }
        EchoType = LOC_NONE;
        return;

    case LOC_CURVE :
        EFlags = 0x02;
        n = NumAnchPoly * 2;
        if( PointAnchPoly == 1 ) {
            EchoPoly[0] = AnchPoly[n - 6];
            EchoPoly[1] = AnchPoly[n - 5];
            Curve0 = AnchPoly[n - 4];
            Curve1 = AnchPoly[n - 3];
            Curve2 = AnchPoly[2];
            Curve3 = AnchPoly[3];
            Curve4 = AnchPoly[4];
            Curve5 = AnchPoly[5];
            EchoPoly[8] = AnchPoly[6];
            EchoPoly[9] = AnchPoly[7];
        }
        else {
            EchoPoly[0] = AnchPoly[2*PointAnchPoly - 4];
            EchoPoly[1] = AnchPoly[2*PointAnchPoly - 3];
            Curve0 = AnchPoly[2*PointAnchPoly - 2];
            Curve1 = AnchPoly[2*PointAnchPoly - 1];
            Curve2 = AnchPoly[2*PointAnchPoly];
            Curve3 = AnchPoly[2*PointAnchPoly + 1];
            Curve4 = AnchPoly[2*PointAnchPoly + 6];
            Curve5 = AnchPoly[2*PointAnchPoly + 7];
            EchoPoly[8] = AnchPoly[2*PointAnchPoly + 8];
            EchoPoly[9] = AnchPoly[2*PointAnchPoly + 9];
        }
        if( !FastEdit ) {
            for( i = 0; i < 20; i++ ) {
                if( PointAnchPoly == 1 ) {
                    EchoPoly[i] = AnchPoly[(2*PointAnchPoly + n - 12 + i)%n];
                }
                else {
                    EchoPoly[i] = AnchPoly[(2*PointAnchPoly + n - 8 + i)%n];
                }
            }
            SET_FLG( EchoPoly, 0, IND_SPLINE );
        }
        break;

    case LOC_ANCH :
        EFlags = 0x02;
        n = NumAnchPoly * 2;
        if( FastEdit ) {
            Echo = LOC_2LINE;
            if( PointAnchPoly == 1 ) {
                AnchorX1 = AnchPoly[(2*PointAnchPoly+n-6)%n];
                AnchorY1 = AnchPoly[(2*PointAnchPoly+n-5)%n];
                AnchorX2 = AnchPoly[2*PointAnchPoly+2];
                AnchorY2 = AnchPoly[2*PointAnchPoly+3];
            }
            else {
                AnchorX1 = AnchPoly[2*PointAnchPoly-2];
                AnchorY1 = AnchPoly[2*PointAnchPoly-1];
                AnchorX2 = AnchPoly[2*PointAnchPoly+6];
                AnchorY2 = AnchPoly[2*PointAnchPoly+7];
            }
        }
        else {
            for( i = 0; i < 20; i++ ) {
                if( PointAnchPoly == 1 ) {
                    EchoPoly[i] = AnchPoly[(2*PointAnchPoly + n - 12 + i)%n];
                }
                else {
                    EchoPoly[i] = AnchPoly[(2*PointAnchPoly + n - 8 + i)%n];
                }
            }
            SET_FLG( EchoPoly, 0, IND_SPLINE );
        }
        break;

    case LOC_POINT :
        EFlags = 0x02;
        /* See if we're in a spline */
        InBez = 0;
        n = NumAnchPoly*2;

        for( l = PointAnchPoly; (l >= 0) && (l >= PointAnchPoly - 4); l-- ) {
            if( GET_IND(AnchPoly,l) && (GET_FLG(AnchPoly,l) & IND_SPLINE) ) {
                InBez = 1;
                break;
            }
        }

        if( InBez ) {
            switch( PointAnchPoly - l ) {
            case 1 :
                EchoPoly[0] = AnchPoly[(2*l+n-2)%n];
                EchoPoly[1] = AnchPoly[(2*l+n-1)%n];
                if( FastEdit ) {
                    EchoPoly[4] = AnchPoly[2*l+4];
                    EchoPoly[5] = AnchPoly[2*l+5];
                    NumPoly = 3;        PolyPos = 1;
                }
                else {
                    for( i = 0; i < 10; i++ ) {
                        EchoPoly[i+2] = AnchPoly[2*l+i];
                    }
                    SET_FLG( EchoPoly, 1, IND_SPLINE );
                    NumPoly = 6;        PolyPos = 2;
                }
                break;
            case 2 :
            case 3 :
                if( FastEdit ) {
                    EchoPoly[0] = AnchPoly[2*PointAnchPoly-2];
                    EchoPoly[1] = AnchPoly[2*PointAnchPoly-1];
                    EchoPoly[4] = AnchPoly[2*PointAnchPoly+2];
                    EchoPoly[5] = AnchPoly[2*PointAnchPoly+3];
                    NumPoly = 3;        PolyPos = 1;
                }
                else {
                    for( i = 0; i < 10; i++ ) {
                        EchoPoly[i] = AnchPoly[2*l+i];
                    }
                    SET_FLG( EchoPoly, 0, IND_SPLINE );
                    NumPoly = 5;
                    PolyPos = PointAnchPoly - l;
                }
                break;
            case 4 :
                if( FastEdit ) {
                    EchoPoly[0] = AnchPoly[2*PointAnchPoly-2];
                    EchoPoly[1] = AnchPoly[2*PointAnchPoly-1];
                    if( GET_IND( AnchPoly, (l+5)%NumAnchPoly ) ) {
                        EchoPoly[4] = AnchPoly[(2*l+12)%n];
                        EchoPoly[5] = AnchPoly[(2*l+13)%n];
                    }
                    else {
                        EchoPoly[4] = AnchPoly[(2*l+10)%n];
                        EchoPoly[5] = AnchPoly[(2*l+11)%n];
                    }
                    NumPoly = 3;        PolyPos = 1;
                }
                else {
                    for( i = 0; i < 10; i++ ) {
                        EchoPoly[i] = AnchPoly[2*l+i];
                    }
                    SET_FLG( EchoPoly, 0, IND_SPLINE );
                    if( GET_IND( AnchPoly, (l+5)%NumAnchPoly ) ) {
                        EchoPoly[10] = AnchPoly[(2*l+12)%n];
                        EchoPoly[11] = AnchPoly[(2*l+13)%n];
                    }
                    else {
                        EchoPoly[10] = AnchPoly[(2*l+10)%n];
                        EchoPoly[11] = AnchPoly[(2*l+11)%n];
                    }
                    NumPoly = 6;        PolyPos = 4;
                }
                break;
            }
        }
        else {
            i = 2*PointAnchPoly;
            if( GET_IND(AnchPoly,(PointAnchPoly+NumAnchPoly-1)%NumAnchPoly) ) {
                EchoPoly[0] = AnchPoly[(i+n-4)%n];
                EchoPoly[1] = AnchPoly[(i+n-3)%n];
            }
            else {
                EchoPoly[0] = AnchPoly[(i+n-2)%n];
                EchoPoly[1] = AnchPoly[(i+n-1)%n];
            }
            EchoPoly[2] = AnchPoly[i];
            EchoPoly[3] = AnchPoly[i+1];
            if( GET_IND( AnchPoly, (PointAnchPoly+1)%NumAnchPoly ) ) {
                EchoPoly[4] = AnchPoly[(i+4)%n];
                EchoPoly[5] = AnchPoly[(i+5)%n];
            }
            else {
                EchoPoly[4] = AnchPoly[(i+2)%n];
                EchoPoly[5] = AnchPoly[(i+3)%n];
            }
            NumPoly = 3;        PolyPos = 1;
        }
        break;
    case LOC_BEZ12 :
    case LOC_BEZ2 :
        EFlags = 0x02;
        if( FastEdit ) {
            if( Echo == LOC_BEZ12 ) {
                AnchorX1 = AnchPoly[2];
                AnchorY1 = AnchPoly[3];
            }
            else {
                AnchorX1 = AnchPoly[4];
                AnchorY1 = AnchPoly[5];
            }
            Echo = LOC_2LINE;
            AnchorX2 = AnchPoly[8];
            AnchorY2 = AnchPoly[9];
        }
        else {
            for( i = 0; i < 10; i++ ) {
                EchoPoly[i] = AnchPoly[i];
            }
            SET_FLG( EchoPoly, 0, IND_SPLINE );
        }
        break;
    default :
        EFlags = 0x02;
        break;
    }
    EchoType = Echo;
}


void SaveEcho( void )
{
    /* Fix the echo, if necessary */
    EchoSave = EchoType;
    if( EchoType == LOC_NONE )  return;

    GAX = AnchorX;      GAY = AnchorY;
    GAX1 = AnchorX1;    GAY1 = AnchorY1;
    GAX2 = AnchorX2;    GAY2 = AnchorY2;

    SetEcho( Proj->Paper, LOC_NONE, 0., 0., 0., 0. );
}


void RestoreEcho( void )
{
    if( EchoSave == LOC_NONE )  return;

    switch( EchoSave ) {
    case LOC_BOX :      case LOC_LINE :
    case LOC_SIZE :
        SetEcho( Proj->Paper, EchoSave, GAX, GAY, 0., 0. );
        break;

    case LOC_2LINE :
    case LOC_MOVE :
    case LOC_HSIZE :
    case LOC_VSIZE :
    case LOC_PSIZE :
    case LOC_ROT :
    case LOC_SKEW :
    case LOC_MIRROR :
        SetEcho( Proj->Paper, EchoSave, GAX1, GAY1, GAX2, GAY2 );
        break;
    }
    return;
}


/*** EOF echo.c ***/
