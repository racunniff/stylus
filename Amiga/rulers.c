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

#define TRUNC(x)        (int)(x)

/* Ruler parameters */
/* NOTE: Copies of RULER_WIDTH and RULER_HEIGHT at amiga/project.c */
#define RULER_WIDTH     30
#define RULER_HEIGHT    (12*YMag)
#define RULER_MIN       90
#define LABEL_WIDTH     24
#define LABEL_HEIGHT    (10*YMag)
#define MAJOR_WIDTH     6
#define MAJOR_HEIGHT    (3*YMag)
#define MINOR_WIDTH     3
#define MINOR_HEIGHT    (YMag+1)
#define MIN_BETWEEN     3

void RulersOn( int Disp )
{
    if( Proj->ShowRulers )      return;
    if( (Proj->DMaxX < RULER_MIN) || (Proj->DMaxY < RULER_MIN) )        return;

    Proj->DMinX += RULER_WIDTH;
    Proj->DMinY += RULER_HEIGHT;
    Proj->RulerX = Proj->RulerY = FLOAT_INF;
    Proj->ShowRulers = 1;
    if( Disp ) {
        vp_destroy( Proj->Paper );
        Proj->Paper = MakeVP(   Proj,
                                Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY        );
        DisplayAll();
        UnSelect( 0 );
    }
}


void RulersOff( int Disp )
{
    if( !Proj->ShowRulers )     return;
    Proj->DMinX -= RULER_WIDTH;
    Proj->DMinY -= RULER_HEIGHT;
    Proj->RulerX = Proj->RulerY = FLOAT_INF;
    Proj->ShowRulers = 0;
    if( Disp ) {
        vp_destroy( Proj->Paper );
        Proj->Paper = MakeVP(   Proj,
                                Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY        );
        DisplayAll();
        UnSelect( 0 );
    }
}


void DrawRulers( void )
{
    float
        t, u, du, v,
        LabDist,
        MinX, MaxX,
        MinY, MaxY;
    int
        MinText,
        LabShown,
        ShowLab, ShowText, ShowMaj, ShowMin,
        RulerTop, RulerBot,
        RulerLeft, RulerRight,
        ProjBot, ProjRight,
        Maj, Min,
        NMaj, NMin;
    int16
        DX, DY,
        DX1, DY1;
    char
        Lab[20];

    if( !Proj->ShowRulers )     return;
    Fill0();

    RulerLeft = Proj->DMinX - RULER_WIDTH + 2;
    RulerRight = Proj->DMinX - 2;
    RulerTop = Proj->DMinY - RULER_HEIGHT + YMag;
    RulerBot = Proj->DMinY - 1;
    ProjBot = Proj->DMaxY - YMag;
    ProjRight = Proj->DMaxX - 2;

    ProjRect(   RulerLeft, RulerTop, ProjRight, RulerBot );
    ProjRect(   RulerLeft, RulerTop, RulerRight, ProjBot );
    Background();
    WinLinePat( Proj->MD.MyWindow, 0xFFFF );
    WinLine( Proj->MD.MyWindow, RulerLeft, ProjBot, RulerLeft, RulerTop );
    WinLine( Proj->MD.MyWindow, RulerLeft, RulerTop, ProjRight, RulerTop );
    Foreground();
    WinLine( Proj->MD.MyWindow, RulerRight, ProjBot, RulerRight, RulerBot );
    WinLine( Proj->MD.MyWindow, RulerRight, RulerBot, ProjRight, RulerBot );
    WinLine( Proj->MD.MyWindow, RulerLeft, ProjBot, RulerRight, ProjBot );
    WinLine( Proj->MD.MyWindow, ProjRight, RulerTop, ProjRight, RulerBot );

    Proj->RulerX = Proj->RulerY = FLOAT_INF;

    vp_gtov( Proj->Paper, RulerLeft, RulerTop, &MinX, &MinY );
    vp_gtov( Proj->Paper, ProjRight, ProjBot, &MaxX, &MaxY );

    if( MinX > MaxX )   { t = MinX; MinX = MaxX; MaxX = t; }
    if( MinY > MaxY )   { t = MinY; MinY = MaxY; MaxY = t; }

#if 1
    LabDist = IntUnits( Proj->Units, Proj->LabelDist );
#else
    LabDist = Proj->LabelDist;
#endif
    NMaj = Proj->MajorDivs;
    NMin = Proj->MinorDivs;

    /* Figure out whether to show various tics */
    ShowLab = ShowMaj = ShowMin = ShowText = 1;
    vp_vtog( Proj->Paper, 0.0f, 0.0f, &DX, &DY );
    vp_vtog( Proj->Paper, 0.0f, LabDist, &DX1, &DY1 );

    DY -= DY1;
    if( DY < 0 )        DY = -DY;

    if( DY < MIN_BETWEEN )      ShowLab = 0;
    LabShown = 0;

    if( ShowLab ) {
        /* Figure out whether we should show the text */
        MinText = 0;
        for( t = LabDist*TRUNC(MinX/LabDist); t <= MaxX; t += LabDist ) {
            sprintf( Lab, "%g", ExtUnits(Proj->Units,t) );
            Lab[5] = 0;
            if( strlen( Lab ) > MinText )       MinText = strlen( Lab );
        }

        MinText *= 6;
        if( DY < MinText )      ShowText = 0;

        DY /= NMaj;
        if( DY < MIN_BETWEEN )  ShowMaj = 0;

        DY /= NMin;
        if( DY < MIN_BETWEEN )  ShowMin = 0;

        for( t = LabDist*TRUNC(MinX/LabDist); t <= MaxX; t += LabDist ) {
            vp_vtog( Proj->Paper, t, 0.0f, &DX, &DY );
            if( (DX > Proj->DMinX) && (DX < Proj->DMaxX) ) {
                Foreground();
                WinLine( (void *)Proj->MD.MyWindow,
                        DX, RulerBot, DX, RulerBot - LABEL_HEIGHT );
            }
            if( ShowText && (DX > Proj->DMinX) && (DX < (Proj->DMaxX-(MinText+4))) ) {
                sprintf( Lab, "%g", ExtUnits(Proj->Units,t) );
                Lab[5] = 0;
                TinyProjText( DX + 4, RulerTop + YMag, Lab );
                LabShown |= 1;
            }

            if( !ShowMaj )      continue;

            for( Maj = 0; Maj < NMaj; Maj++ ) {
                u = t + (LabDist * Maj) / NMaj;
                vp_vtog( Proj->Paper, u, 0.0f, &DX, &DY );
                if( (DX > Proj->DMinX) && (DX < Proj->DMaxX) ) {
                    Foreground();
                    WinLine( (void *)Proj->MD.MyWindow,
                                DX, RulerBot, DX, RulerBot - MAJOR_HEIGHT );
                }
                if( !ShowMin )  continue;

                du = t + (LabDist * (Maj + 1)) / NMaj - u;
                for( Min = 1; Min < NMin; Min++ ) {
                    v = u + (du * Min) / NMin;
                    vp_vtog( Proj->Paper, v, 0.0f, &DX, &DY );
                    if( (DX > Proj->DMinX) && (DX < Proj->DMaxX) ) {
                        Foreground();
                        WinLine( (void *)Proj->MD.MyWindow,
                                DX, RulerBot, DX, RulerBot - MINOR_HEIGHT );
                    }
                }
            }
        }

        for( t = LabDist*TRUNC(MinY/LabDist); t <= MaxY; t += LabDist ) {
            vp_vtog( Proj->Paper, 0.0f, t, &DX, &DY );
            if( (DY > Proj->DMinY) && (DY < Proj->DMaxY) ) {
                Foreground();
                WinLine( (void *)Proj->MD.MyWindow,
                                RulerRight, DY, RulerRight - LABEL_WIDTH, DY );
            }
            if( ShowText && (DY > Proj->DMinY) && (DY < (Proj->DMaxY - 7*YMag)) ) {
                sprintf( Lab, "%g", ExtUnits(Proj->Units,t) );
                Lab[5] = 0;
                TinyProjText( RulerLeft + 2, DY + 2*YMag, Lab );
                LabShown |= 2;
            }

            if( !ShowMaj )      continue;

            for( Maj = 0; Maj < NMaj; Maj++ ) {
                u = t + (LabDist * Maj) / NMaj;
                vp_vtog( Proj->Paper, 0.0f, u, &DX, &DY );
                if( (DY > Proj->DMinY) && (DY < Proj->DMaxY) ) {
                    Foreground();
                    WinLine( (void *)Proj->MD.MyWindow,
                                RulerRight, DY, RulerRight - MAJOR_WIDTH, DY );
                }
                if( !ShowMin )  continue;

                du = t + (LabDist * (Maj + 1)) / NMaj - u;
                for( Min = 1; Min < NMin; Min++ ) {
                    v = u + (du * Min) / NMin;
                    vp_vtog( Proj->Paper, 0.0f, v, &DX, &DY );
                    if( (DY > Proj->DMinY) && (DY < Proj->DMaxY) ) {
                        Foreground();
                        WinLine( (void *)Proj->MD.MyWindow,
                                RulerRight, DY, RulerRight - MINOR_WIDTH, DY );
                    }
                }
            }
        }
    }

    if( LabShown != 3 ) {
        vp_gtov( Proj->Paper, Proj->DMinX, Proj->DMinY, &t, &u );
        sprintf( Lab, "%g", ExtUnits(Proj->Units,t) );
        Lab[5] = 0;
        TinyProjText( RulerLeft + 2, RulerTop + YMag, Lab );

        sprintf( Lab, "%g", ExtUnits(Proj->Units,u) );
        Lab[5] = 0;
        TinyProjText( RulerLeft + 2, RulerTop + 7*YMag, Lab );
    }
}



static void DrawTrack( float X, float Y )
{
    int16
        DX, DY;

    vp_vtog( Proj->Paper, X, Y, &DX, &DY );
    WinLinePat( Proj->MD.MyWindow, 0xFFFF );

    if( (DX > Proj->DMinX) && (DX < Proj->DMaxX ) ) {
        WinLine( (void *)Proj->MD.MyWindow,
                                DX, Proj->DMinY - RULER_HEIGHT + YMag,
                                DX, Proj->DMinY - 1 );
    }
    if( (DY > Proj->DMinY) && (DY < Proj->DMaxY ) ) {
        WinLine( (void *)Proj->MD.MyWindow,
                                Proj->DMinX - RULER_WIDTH + 2, DY,
                                Proj->DMinX - 2, DY );
    }
}



void TrackRuler( float X, float Y )
{
    if( !Proj->ShowRulers )     return;

    GridSnap( &X, &Y );
    if( (X == Proj->RulerX) && (Y == Proj->RulerY) )    return;

    BG_Fill();  InverseVid();

    /* TBD: ProjLine() call */

    /* Erase the old track, if present */
    if( (Proj->RulerX != FLOAT_INF) || (Proj->RulerY != FLOAT_INF) ) {
        DrawTrack( Proj->RulerX, Proj->RulerY );
    }

    /* Draw the new track */
    DrawTrack( X, Y );
    Proj->RulerX = X;   Proj->RulerY = Y;

    Background();
}


/*** EOF rulers.c ***/
