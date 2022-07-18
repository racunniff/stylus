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

static int
    WhichPoint = 0;

int Between( float p, float x1, float x2 )
{
    if( x1 < x2 ) {
        return (x1 <= p) && (p <= x2);
    }
    else {
        return (x1 >= p) && (p >= x2);
    }
}


int ZoomIn( int Cmd, int DCMouseX, int DCMouseY )
{
    static float
        PropPoly[8],
        TMinX, TMinY,
        X1, Y1,
        X2, Y2;
    float
        DX, DY, Size,
        MouseX, MouseY;

    switch( Cmd ) {
    case MOUSE_CLICK :
    case SHIFT_CLICK :
    case MOUSE_RELEASE :
    case CANCEL :
        break;
    default :
        return 0;
    }

    switch( WhichPoint ) {
    case 0 :
        if( Cmd == CANCEL ) {
            GadHighlight( VM_INZOOM, 0 );
            return 1;
        }
        SaveEcho();
        vp_gtov( Proj->Paper, DCMouseX, DCMouseY, &MouseX, &MouseY );
        GridSnap( &MouseX, &MouseY );
        TMinX = MouseX; TMinY = MouseY;
        vp_gtov( Proj->Paper, Proj->DMinX, Proj->DMinY, &X1, &Y1 );
        vp_gtov( Proj->Paper, Proj->DMaxX, Proj->DMaxY, &X2, &Y2 );
        DX = fabsf(X2-X1);
        DY = fabsf(Y2-Y1);
        if( DX < DY ) {
            DX = (DX)/(DY);
            DY = 1.;
        }
        else {
            DY = (DY)/(DX);
            DX = 1.;
        }
        PropPoly[0] = MouseX - DX;      PropPoly[1] = MouseY - DY;
        PropPoly[2] = MouseX + DX;      PropPoly[3] = MouseY - DY;
        PropPoly[4] = MouseX + DX;      PropPoly[5] = MouseY + DY;
        PropPoly[6] = MouseX - DX;      PropPoly[7] = MouseY + DY;
        AnchPoly = PropPoly;
        NumAnchPoly = 4;

        SetEcho( Proj->Paper, LOC_PPOLY, MouseX, MouseY,
                                         MouseX+1., MouseY+1. );
        WhichPoint = 1;
        return 0;

    case 1 :
        WhichPoint = 0;
        GadHighlight( VM_INZOOM, 0 );
        SetEcho( Proj->Paper, LOC_NONE, 0., 0., 0., 0. );
        RestoreEcho();
        if( Cmd == CANCEL ) {
            return 1;
        }
        vp_gtov( Proj->Paper, DCMouseX, DCMouseY, &MouseX, &MouseY );
        GridSnap( &MouseX, &MouseY );

        DX = fabsf(MouseX - TMinX);
        DY = fabsf(MouseY - TMinY);
        Size = (DX < DY) ? DY : DX;
        if( Size < EPSILON )    return 1;

        DX = fabsf(X2-X1)/2;    DY = fabsf(Y2-Y1)/2;
        if( DX < DY ) {
            DX = (Size * DX) / DY;
            DY = Size;
        }
        else {
            DY = (Size * DY) / DX;
            DX = Size;
        }

        DoZoom( TMinX - DX, TMinY - DY, TMinX + DX, TMinY + DY );
        UnSelect( 0 );
        return 1;
    }
    return 0;
}


void ZoomOut( void )
{
    float
        XDiff,
        YDiff;

    XDiff = (Proj->PaperMaxX - Proj->PaperMinX) / 2.;
    YDiff = (Proj->PaperMaxY - Proj->PaperMinY) / 2.;
    DoZoom(     Proj->PaperMinX - XDiff,
                Proj->PaperMinY - YDiff,
                Proj->PaperMaxX + XDiff,
                Proj->PaperMaxY + YDiff         );
}


/*** EOF zoom.c ***/
