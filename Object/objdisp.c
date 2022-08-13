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

/* TBD: Prototypes elsewhere... */
void geta4( void );

static int
    DrawingFill,                        /* Are we nesting O-O fills? */
    ChkEsc;                             /* Are we checking for escapes? */
static ObjectList
    CurrObj;                            /* Current object being displayed */

#define TRUNC(x)        (int)(x)

static void HighlightPoints( float *Points, int NPoints )
{
    int
        i, NumLine;

    NumLine = 0;

    /* Draw initial and final points */
    if( GET_IND(Points,0) ) {
        DrawDigit( 0, Points[2], Points[3] );
    }
    else {
        DrawDigit( 0, Points[0], Points[1] );
    }
    DrawDigit( 1, Points[2*NPoints-2], Points[2*NPoints-1] );

    for( i = 0; i < NPoints; i++ ) {
        if( GET_IND( Points, i ) ) {
            if( GET_FLG(Points,i) & IND_SPLINE ) {
                NumLine = 3;
            }
            if( GET_FLG(Points,i) & IND_MOVETO ) {
                /* Draw final and initial points */
                DrawDigit( 1, Points[2*i-2], Points[2*i-1] );
                DrawDigit( 0, Points[2*i+2], Points[2*i+3] );
            }
        }
        else {
            if(         (NumLine != 3) || (i == 0) ||
                        (Points[2*i-4] != Points[2*i]) ||
                        (Points[2*i-3] != Points[2*i+1])        )
            {
                DrawPoint( Points[2*i], Points[2*i+1] );
            }
            if( NumLine ) {
                SetLinePat( 0x8420 );
                vp_line( Proj->Paper,
                                Points[2*i], Points[2*i+1],
                                Points[2*i+2], Points[2*i+3]    );
                SetLinePat( 0xFFFF );
                NumLine--;
            }
        }
    }
}


void SetCheckEsc( int Doit )
{
    ChkEsc = Doit;
}


void HighlightObject( ObjectList Obj )
{
    float
        Poly[8];
    int
        i;

    if( ChkEsc && CheckForEscape( MyMsgPort ) ) return;

    BG_Fill();  InverseVid();

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        DrawPoint( Obj->OL_Data.O_Bits->XPos, Obj->OL_Data.O_Bits->YPos );
        DrawPoint( Obj->OL_Data.O_Bits->XPos + Obj->OL_Data.O_Bits->XSize,
                        Obj->OL_Data.O_Bits->YPos );
        DrawPoint( Obj->OL_Data.O_Bits->XPos,
                        Obj->OL_Data.O_Bits->YPos+Obj->OL_Data.O_Bits->YSize );
        DrawPoint( Obj->OL_Data.O_Bits->XPos + Obj->OL_Data.O_Bits->XSize,
                        Obj->OL_Data.O_Bits->YPos+Obj->OL_Data.O_Bits->YSize );
        break;

    case O_EXTERNAL :
    case O_GROUP :
        DrawPoint( Obj->OL_XMin, Obj->OL_YMin );
        DrawPoint( Obj->OL_XMax, Obj->OL_YMin );
        DrawPoint( Obj->OL_XMax, Obj->OL_YMax );
        DrawPoint( Obj->OL_XMin, Obj->OL_YMax );
        break;

    case O_TEXT :
        MakeTextBox( Obj, Poly );
        for( i = 0; i < 4; i++ ) {
            DrawPoint( Poly[2*i], Poly[2*i + 1] );
        }
        break;
    case O_TEXTPATH :
        HighlightPoints(        Obj->OL_Data.O_TextPath->T_Path,
                                Obj->OL_Data.O_TextPath->T_NumPath );
        break;
    case O_MASK :
        HighlightPoints(        Obj->OL_Data.O_Mask->Path,
                                Obj->OL_Header.OH_Size  );
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        HighlightPoints( Obj->OL_Data.O_Points, Obj->OL_Header.OH_Size );
        break;
    }
    Background();
}



void DisplayPlotArea( void )
{
    /* Display the plot area */
    InverseVid();
    SetLinePat( 0xF0F0 );
    vp_box( Proj->Paper, Proj->PlotMinX, Proj->PlotMinY,
                        Proj->PlotMaxX, Proj->PlotMaxY, 0 );
    Background();
}


void DisplayGrid( void )
{
    int16
        X, Y1, Y2,
        LX, LY, UX, UY;
    int
        OldGrid;
    SelectList
        OldMag;
    float
        XMin, YMin, XMax, YMax,
        XNum, YNum;

    if( !Proj->GridDisp )       return;

    /* Check to see whether it's too small... */
    vp_vtog( Proj->Paper, 0.f, 0.f, &X, &Y1 );
    vp_vtog( Proj->Paper, 0.f, Proj->GridSize, &X, &Y2 );
    Y1 -= Y2;   if( Y1 < 0 )    Y1 = -Y1;
    if( Y1 < 8 )                return;

    OldMag = Proj->Magnets;     OldGrid = Proj->GridOn;
    Proj->Magnets = 0;          Proj->GridOn = 1;

    XMin = Proj->PaperMinX;     YMin = Proj->PaperMinY;
    XMax = Proj->PaperMaxX;     YMax = Proj->PaperMaxY;
    vp_vtog( Proj->Paper, XMin, YMin, &LX, &LY );
    vp_vtog( Proj->Paper, XMax, YMax, &UX, &UY );
    if( XMin > XMax )   { XNum = XMin; XMin = XMax; XMax = XNum; }
    if( YMin > YMax )   { YNum = YMin; YMin = YMax; YMax = YNum; }
    if( LX > UX )       { X = LX; LX = UX; UX = X; }
    if( LY > UY )       { Y1 = LY; LY = UY; UY = Y1; }

    XMin -= Proj->GridSize;     YMin -= Proj->GridSize;
    XMax += Proj->GridSize;     YMax += Proj->GridSize;

    InverseVid();

    for( XNum = XMin; XNum <= XMax; XNum += Proj->GridSize ) {
        for( YNum = YMin; YNum <= YMax; YNum += Proj->GridSize ) {
            GridSnap( &XNum, &YNum );
            vp_vtog( Proj->Paper, XNum, YNum, &X, &Y1 );
            if( (X < LX) || (X > UX) || (Y1 < LY) || (Y1 > UY) )
                continue;

            ProjPixel( X, Y1 );
        }
    }

    Proj->Magnets = OldMag;     Proj->GridOn = OldGrid;
    Background();
}


void DisplayAll( void )
{
    int
        Layer;
    ObjectList
        Curr;

    /* Erase the background */
    if( Depth == 1 || (!Monochrome && (Depth == 3)) ) {
        FG_Fill();
    }
    else {
        Fill0();
    }
    ProjRect( Proj->DMinX, Proj->DMinY, Proj->DMaxX, Proj->DMaxY );

    if( Proj->ShowRulers )      DrawRulers();

    Background();
    vp_box( Proj->Paper,        Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY, 1 );
    for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
        if( Proj->LayerFlags[Layer] & LF_DISPLAYED ) {
            for( Curr = Proj->LayerList[Layer]; Curr; Curr = Curr->OL_Next ) {
                if( CheckForEscape( MyMsgPort ) )       return;
                DisplayOne( Proj->Paper, Proj->Drv, Curr, 1, 1 );
            }
        }
    }
    BG_Fill();

    DisplayGrid();
    DisplayPlotArea();
}

static int DoPattern( int vp, float *Joints, int Count, int FillVal )
{
    float
        t, x1, y1, x2, y2,
        xw, yw, xs, ys;
    ObjectList
        Curr;
    int
        r;

    if( !(Proj->Drv->DeviceCaps & DC_CLIPS)  || (WYSIWYG<WYSIWYG_PATT) || DrawingFill ) {
        return 0;
    }
    Curr = Proj->LinePatts[ FillVal ];
    if( !Curr ) return 0;

    r = 0;

    /* Get bounds of display */
    x1 = Proj->PaperMinX;       y1 = Proj->PaperMinY;
    x2 = Proj->PaperMaxX;       y2 = Proj->PaperMaxY;
    if( x1 > x2 )       { t = x1; x1 = x2; x2 = t; }
    if( y1 > y2 )       { t = y1; y1 = y2; y2 = t; }
    if( x1 < CurrObj->OL_XMin ) x1 = CurrObj->OL_XMin;
    if( y1 < CurrObj->OL_YMin ) y1 = CurrObj->OL_YMin;
    if( x2 > CurrObj->OL_XMax ) x2 = CurrObj->OL_XMax;
    if( y2 > CurrObj->OL_YMax ) y2 = CurrObj->OL_YMax;

    vp_cliptopath( vp, Joints, Count );

    /* Get width, height of pattern */
    xw = Curr->OL_XMax - Curr->OL_XMin;
    if( xw < EPSILON )  xw = 1.;
    yw = Curr->OL_YMax - Curr->OL_YMin;
    if( yw < EPSILON )  yw = 1.;

    /* Loop - display fill object over bounds */
    if( !(Proj->Drv->DeviceCaps & DC_NESTCLIP) )  DrawingFill = 1;

    for( xs = xw*TRUNC((x1)/(xw)); xs < x2; xs += xw ) {
        for( ys = yw*TRUNC((y1)/(yw)); ys < y2; ys += yw ) {
            vp_offset( vp, xs - Curr->OL_XMin, ys - Curr->OL_YMin );
            DisplayOne( vp, Proj->Drv, Curr, ChkEsc, 0 );
            /* TBD: Portable way of doing this... */
            if( Proj->Drv->DeviceCaps & DC_INTERACTIVE ) {
                (*Proj->Drv->EndObj)( Proj->Drv );
            }
            if( ChkEsc && CheckForEscape( MyMsgPort ) ) {
                r = -1;
                goto EndClipLoop;
            }
        }
    }
EndClipLoop:
    DrawingFill = 0;
    vp_offset( vp, 0., 0. );

    vp_endclip( vp );
    return r;
}


int DoGrad(     Driver          Drv,            /* Which driver to use */
                int             VP,             /* Which viewport to use */
                ObjectList      Obj,            /* Which object to draw */
                GradFill        *Grad,          /* Gradient to draw */
                float           *Points,        /* The points of the object */
                int             NumPoints,      /* How many points */
                int             Qual    )       /* How well to do it */
{
    int
        FillType, FillVal,      /* Fill color, for preview */
        c0, m0, y0, k0,         /* Previous color */
        c1, m1, y1, k1,         /* Next color */
        c,  m,  y,  k,          /* Current color */
        i, j, n, num, p, iu,    /* Loop counters */
        Res,                    /* Return value */
        NumSteps,               /* Number of steps in gradient */
        Steps, Steps2, jmax;    /* Number of color steps per object */
    float
        DX, DY,                 /* Size of the object */
        SinX, CosX,             /* Sin/Cos of the angle */
        CentX, CentY,           /* Center of the fill */
        ObjX, ObjY,             /* Center of the object */
        RadX, RadY,             /* Adjusted elliptical radii */
        X1, Y1, X2, Y2,         /* Rotated bounding box */
        t, t1, tn, u, un,       /* Parametric counters */
        Angle,                  /* Angle for conic fill */
        *NewPts;                /* New points */
    static float
        StaticPoints[40],       /* Ellipse/triangle/rectangle */
        Static1[40];            /* Calculated ellipse */

    FillType = F_NONE;
    FillVal = 0;
    NewPts = 0;
    Res = 1;

    if( !Grad ) {
        goto Error;
    }
    if( !(Drv->DeviceCaps & DC_CLIPS) || (WYSIWYG<WYSIWYG_GRAD) || DrawingFill ) {
        if( (WYSIWYG != WYSIWYG_WIRE) && Grad->NumColors ) {
            c = m = y = k = 0;
            for( i = 0; i < Grad->NumColors; i++ ) {
                n = Grad->GradColors[i];
                c += Proj->ColorMap[n][0];
                m += Proj->ColorMap[n][1];
                y += Proj->ColorMap[n][2];
                k += Proj->ColorMap[n][3];
            }
            c = (c + Grad->NumColors/2) / Grad->NumColors;
            m = (m + Grad->NumColors/2) / Grad->NumColors;
            y = (y + Grad->NumColors/2) / Grad->NumColors;
            k = (k + Grad->NumColors/2) / Grad->NumColors;
            FillType = F_CMYK; FillVal = CMYK_TO_I(c,m,y,k);
        }
        goto Error;
    }

    /* Find the number of steps per color band */
    if( !Qual ) {
        Steps = 1;
    }
    else {
        n = Grad->GradColors[0];
        c0 = Proj->ColorMap[n][0]; m0 = Proj->ColorMap[n][1];
        y0 = Proj->ColorMap[n][2]; k0 = Proj->ColorMap[n][3];
        num = Grad->NumColors;
        for( i = 1, Steps = 0; i < num; i++ ) {
            n = Grad->GradColors[i];
            c = Proj->ColorMap[n][0]; m = Proj->ColorMap[n][1];
            y = Proj->ColorMap[n][2]; k = Proj->ColorMap[n][3];
            n = c - c0;   if( n < 0 ) n = -n;   if( n > Steps ) Steps = n;
            n = m - m0;   if( n < 0 ) n = -n;   if( n > Steps ) Steps = n;
            n = y - y0;   if( n < 0 ) n = -n;   if( n > Steps ) Steps = n;
            n = k - k0;   if( n < 0 ) n = -n;   if( n > Steps ) Steps = n;
            c0 = c; m0 = m; y0 = y; k0 = k;
        }
        Steps = (Steps * Qual + 127) / 255;
        if( Steps > 255 )       Steps = 255;
    }

    if( !Steps ) {
        /* All colors are identical!  Just draw the object. */
        if( Obj ) {
            vp_bez( VP, Points, NumPoints, 1,
                        Obj->OL_Header.OH_EStyle,
                        Obj->OL_Header.OH_EColor,
                        Obj->OL_Header.OH_EJoin,
                        Obj->OL_Header.OH_Weight,
                        F_COLOR, Grad->GradColors[0] );
        }
        return 0;
    }

    Angle = Grad->GradParms[2];
    SinX = isin( Angle );
    CosX = icos( Angle );

    /* Get actual bounds... */
    X1 = Y1 = FLOAT_INF;
    X2 = Y2 = -FLOAT_INF;
    switch( Grad->GradType ) {
    case G_RADIAL :
        /* TBD: Find smallest bounding ELLIPSE... */
    case G_CONIC :
    case G_SHAPE :
        for( i = 0; i < NumPoints; i++ ) {
            if( GET_IND(Points,i) )     continue;
            if( Points[2*i  ] < X1 )    X1 = Points[2*i  ];
            if( Points[2*i  ] > X2 )    X2 = Points[2*i  ];
            if( Points[2*i+1] < Y1 )    Y1 = Points[2*i+1];
            if( Points[2*i+1] > Y2 )    Y2 = Points[2*i+1];
        }
        break;
    case G_LINEAR :
        for( i = 0; i < NumPoints; i++ ) {
            if( GET_IND(Points,i) )     continue;
            ObjX = (CosX)*(Points[2*i]) - (SinX)*(Points[2*i+1]);
            ObjY = (SinX)*(Points[2*i]) + (CosX)*(Points[2*i+1]);
            if( ObjX < X1 )     X1 = ObjX;
            if( ObjX > X2 )     X2 = ObjX;
            if( ObjY < Y1 )     Y1 = ObjY;
            if( ObjY > Y2 )     Y2 = ObjY;
        }
        break;
    }

    /* Initialize the gradient data... */
    DX = X2 - X1; DY = Y2 - Y1;
    CentX = X1 + (Grad->GradParms[0])*(DX);
    CentY = Y1 + (Grad->GradParms[1])*(DY);
    RadX = (PV_SQRT_2)*(DX/2);
    RadY = (PV_SQRT_2)*(DY/2);

    switch( Grad->GradType ) {
    case G_CONIC :
        Angle = Grad->GradParms[2];
        StaticPoints[0] = CentX;
        StaticPoints[1] = CentY;
        ObjX = (X1 + X2) / 2;
        ObjY = (Y1 + Y2) / 2;
        break;
    case G_SHAPE :
        NewPts = nalloc( NumPoints * 2 * sizeof(float) );
        break;
    case G_RADIAL :
        vp_arc(         X1 + DX / 2, Y1 + DY / 2,
                        RadX, RadY,
                        0.f, 360.f,
                        StaticPoints,
                        1 );
        break;
    }

    n = Grad->NumColors - 1;    /* N is number of color ranges */
    NumSteps = n*Steps+1;       /* Total number of steps */
    Steps2 = Steps / 2;

    j = Grad->GradColors[0];
    c1 = Proj->ColorMap[j][0]; m1 = Proj->ColorMap[j][1];
    y1 = Proj->ColorMap[j][2]; k1 = Proj->ColorMap[j][3];

    /* Draw the objects */
    vp_cliptopath( VP, Points, NumPoints );

    un = 0.;
    for( i = iu = 0; i < n; i++ ) {
        /* Get current color range*/
        c0 = c1; m0 = m1; y0 = y1; k0 = k1;
        j = Grad->GradColors[i+1];
        c1 = Proj->ColorMap[j][0]; m1 = Proj->ColorMap[j][1];
        y1 = Proj->ColorMap[j][2]; k1 = Proj->ColorMap[j][3];

        /* Draw current color range */
        jmax = Steps;
        if( i == (n-1) ) {
            /* Make sure to draw last object... */
            jmax++;
        }

        for( j = 0; j < jmax; j++, iu++ ) {
            /* See if user cancelled redraw... */
            if( ChkEsc && CheckForEscape( MyMsgPort ) ) {
                Res = 0;
                goto Error;
            }

            /* Establish current interpolation parameter */
            u = un;
            un = (iu+1.0) / NumSteps;
            if( u > 1. )        u = 1.;
            if( un > 1. )       un = 1.;

            switch( Grad->GradInterp ) {
            case I_LINEAR :
                t = u;
                tn = un;
                break;
            case I_ACCEL :
                t = ACCEL(u);
                tn = ACCEL(un);
                break;
            case I_DECEL :
                t = DECEL(u);
                tn = DECEL(un);
                break;
            case I_SINE :
                t = SINE(u);
                tn = SINE(un);
                break;
            case I_ARCSINE :
                t = ARCSINE(u);
                tn = ARCSINE(un);
                break;
            }

            /* Get current color */
            c = ((Steps-j)*c0 + j*c1 + Steps2) / Steps;
            m = ((Steps-j)*m0 + j*m1 + Steps2) / Steps;
            y = ((Steps-j)*y0 + j*y1 + Steps2) / Steps;
            k = ((Steps-j)*k0 + j*k1 + Steps2) / Steps;

            /* Draw current band(s) */
            switch( Grad->GradType ) {
            case G_CONIC :
                t1 = Angle + (1.-t)*180;
                StaticPoints[2] = ObjX + RadX*icos(t1);
                StaticPoints[3] = ObjY - RadY*isin(t1);
                t1 = Angle + (1.-tn)*180;
                StaticPoints[4] = ObjX + RadX*icos(t1);
                StaticPoints[5] = ObjY - RadY*isin(t1);
                vp_bez( VP, StaticPoints, 3, 1,
                        0, 0, 0, 0.,
                        F_CMYK, CMYK_TO_I(c,m,y,k) );
                t1 = Angle - (1.-t)*180;
                StaticPoints[2] = ObjX + RadX*icos(t1);
                StaticPoints[3] = ObjY - RadY*isin(t1);
                t1 = Angle - (1.-tn)*180;
                StaticPoints[4] = ObjX + RadX*icos(t1);
                StaticPoints[5] = ObjY - RadY*isin(t1);
                vp_bez( VP, StaticPoints, 3, 1,
                        0, 0, 0, 0.,
                        F_CMYK, CMYK_TO_I(c,m,y,k) );
                break;
            case G_LINEAR :
                t1 = 1. - t;
                StaticPoints[0] = (t1)*(X1) + (t)*(X2);
                StaticPoints[1] = Y1;
                StaticPoints[2] = StaticPoints[0];
                StaticPoints[3] = Y2;
                t1 = 1. - tn;
                StaticPoints[4] = (t1)*(X1) + (tn)*(X2);
                StaticPoints[5] = Y2;
                StaticPoints[6] = StaticPoints[4];
                StaticPoints[7] = Y1;
                for( p = 0; p < 4; p++ ) {
                    ObjX = (CosX)*(StaticPoints[2*p])+
                                (SinX)*(StaticPoints[2*p+1]);
                    ObjY = -(SinX)*(StaticPoints[2*p])+
                                (CosX)*(StaticPoints[2*p+1]);
                    StaticPoints[2*p  ] = ObjX;
                    StaticPoints[2*p+1] = ObjY;
                }
                vp_bez( VP, StaticPoints, 4, 1,
                        0, 0, 0, 0.,
                        F_CMYK, CMYK_TO_I(c,m,y,k) );
                break;
            case G_RADIAL :
                t1 = 1. - t;
                for( p = 0; p < 20; p++ ) {
                    if( GET_IND(StaticPoints,p) ) {
                        Static1[2*p  ] = StaticPoints[2*p  ];
                        Static1[2*p+1] = StaticPoints[2*p+1];
                    }
                    else {
                        Static1[2*p  ] = (t)*(CentX) +
                                        (t1)*(StaticPoints[2*p  ]);
                        Static1[2*p+1] = (t)*(CentY) +
                                        (t1)*(StaticPoints[2*p+1]);
                    }
                }
                vp_bez( VP, Static1, 20, 1,
                        0, 0, 0, 0.,
                        F_CMYK, CMYK_TO_I(c,m,y,k) );
                break;
            case G_SHAPE :
                t1 = 1. - t;
                for( p = 0; p < NumPoints; p++ ) {
                    if( GET_IND(Points,p) ) {
                        NewPts[2*p  ] = Points[2*p  ];
                        NewPts[2*p+1] = Points[2*p+1];
                    }
                    else {
                        NewPts[2*p  ] = (t)*(CentX) + (t1)*(Points[2*p  ]);
                        NewPts[2*p+1] = (t)*(CentY) + (t1)*(Points[2*p+1]);
                    }
                }
                vp_bez( VP, NewPts, NumPoints, 1,
                        0, 0, 0, 0.,
                        F_CMYK, CMYK_TO_I(c,m,y,k) );
                break;
            default :
                Error( "Bad grad type...", "" );
                break;
            }           /* end switch( Grad->GradType ) */
            if( Proj->Drv->DeviceCaps & DC_INTERACTIVE ) {
                (*Proj->Drv->EndObj)( Proj->Drv );
            }
        }               /* end for( j = 0; j < Steps; j++ ) */
    }                   /* end for( i = 0; i < n; i++ ) */

Error :
    if( (Grad->GradType == G_SHAPE) && NewPts ) {
        nfree( NewPts );
    }

    if( (Drv->DeviceCaps & DC_CLIPS) && (WYSIWYG >= WYSIWYG_GRAD) && !DrawingFill ) {
        vp_endclip( VP );
    }

    /* Draw the outline */
    if( Obj ) {
        vp_bez( VP, Points, NumPoints, 1,
                        Obj->OL_Header.OH_EStyle,
                        Obj->OL_Header.OH_EColor,
                        Obj->OL_Header.OH_EJoin,
                        Obj->OL_Header.OH_Weight,
                        FillType, FillVal );
    }
    return Res;
}


static int fnt_bez(     int vp, float *Joints, int Count, int close,
                        int EdgeType, int EdgeVal, int EdgeJoin, float EdgeWidth,
                        int FillType, int FillVal )
{
    int
        r;

    if( WYSIWYG == WYSIWYG_WIRE ) {
        EdgeWidth = 0.;
        EdgeType = E_SOLID;
        /* TBD: Make edge black... */
        EdgeVal = 0;
        FillType = F_NONE;
    }

    if( !Count ) {
        /* No points in current polygon (so why were we called???) */
        return 0;
    }

    if( ChkEsc && CheckForEscape( MyMsgPort ) )         return -1;

    r = 0;
    if( close && (FillType == F_PATTERN) ) {
        r = DoPattern( vp, Joints, Count, FillVal );
        if( r >= 0 ) {
            /* Draw the outline */
            vp_bez( vp, Joints, Count, close,
                                EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                                F_NONE, 0 );
        }
    }
    else if( close && (FillType == F_GRADIENT) ) {
        if( FillVal < Proj->NumGrads ) {
            r = DoGrad( Proj->Drv, Proj->Paper, CurrObj, Proj->Grads[FillVal],
                                Joints, Count, Proj->Drv->GradQuality );
        }
    }
    else {
        vp_bez( vp, Joints, Count, close,
                                EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                                FillType, FillVal );
    }
    return r;
}


void DisplayOne( int VP, Driver D, ObjectList Object, int CheckEsc, int CheckBounds )
{
    int16
        CX1, CY1, CX2, CY2,
        X, Y, W, H;
    float
        EdgeWidth;
    int
        EdgeType, EdgeVal, EdgeJoin,
        FillType, FillVal;
    float
        S_EdgeWidth;
    int
        S_EdgeType, S_EdgeVal, S_EdgeJoin,
        S_FillType, S_FillVal;
    ObjectList
        Curr, OldCurrObj;
    RasterEntry
        *Rast;

    if( CheckEsc && CheckForEscape( MyMsgPort ) )       return;

    EdgeType = Object->OL_Header.OH_EStyle;
    EdgeVal = Object->OL_Header.OH_EColor;
    EdgeJoin = Object->OL_Header.OH_EJoin;
    EdgeWidth = Object->OL_Header.OH_Weight;
    FillType = Object->OL_Header.OH_FStyle;
    FillVal = Object->OL_Header.OH_FColor;

    if( CheckBounds ) {
        if( Proj->PaperMinX < Proj->PaperMaxX ) {
            if( (Object->OL_XMin > Proj->PaperMaxX) ||
                (Object->OL_XMax < Proj->PaperMinX)     )
                return;
        }
        else {
            if( (Object->OL_XMin > Proj->PaperMinX) ||
                (Object->OL_XMax < Proj->PaperMaxX)     )
                return;
        }
        if( Proj->PaperMinY < Proj->PaperMaxY ) {
            if( (Object->OL_YMin > Proj->PaperMaxY) ||
                (Object->OL_YMax < Proj->PaperMinY)     )
                return;
        }
        else {
            if( (Object->OL_YMin > Proj->PaperMinY) ||
                (Object->OL_YMax < Proj->PaperMaxY)     )
                return;
        }
    }

    switch( Object->OL_Header.OH_Kind ) {
    case O_BITMAP :
        if( D->DeviceCaps & DC_INTERACTIVE ) {
            if( !D->Bitmap )    return;
            vp_inquire( VP, &CX1, &CY1, &CX2, &CY2 );
            vp_vtog( VP,
                    Object->OL_Data.O_Bits->XPos,
                    Object->OL_Data.O_Bits->YPos,
                    &X, &Y );
            vp_vtog( VP,
                    Object->OL_Data.O_Bits->XPos+Object->OL_Data.O_Bits->XSize,
                    Object->OL_Data.O_Bits->YPos+Object->OL_Data.O_Bits->YSize,
                    &W, &H );
            Rast = RasterCache + Object->OL_Data.O_Bits->ID;
            (*D->Bitmap)( D, X, Y, (W-X)+1, (H-Y)+1, CX1, CY1, CX2, CY2,
                        (uint16_t *) Rast->Bits,
                        Rast->Width,
                        Rast->Height,
                        Rast->PathName );
        }
        else {
            float
                FPlace[4];
            int
                ID;
            int16
                *RPlace, np;

            ID = Object->OL_Data.O_Bits->ID;
            if( ID < 0 )        return;
            if( !D->Raster )    return;

            FPlace[0] = Object->OL_Data.O_Bits->XPos;
            FPlace[1] = Object->OL_Data.O_Bits->YPos;
            FPlace[2] = FPlace[0] + Object->OL_Data.O_Bits->XSize;
            FPlace[3] = FPlace[1] + Object->OL_Data.O_Bits->YSize;
            np = _vp_usercoords( VP, FPlace, 2, &RPlace );
            if( np < 0 )        return;
            (*D->Raster)( D, ID, RPlace );
            geta4();
            nfree( RPlace );
        }

        break;

    case O_O_BEZ :
        if( WYSIWYG != WYSIWYG_WIRE ) {
            vp_bez( VP,         Object->OL_Data.O_Points,
                                Object->OL_Header.OH_Size, 0,
                                EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                                FillType, FillVal );
        }
        else {
            vp_bez( VP,         Object->OL_Data.O_Points,
                                Object->OL_Header.OH_Size, 0,
                                E_SOLID, 0, J_NONE, 0.,
                                F_NONE, 0 );
        }
        break;

    case O_C_BEZ :
        ChkEsc = CheckEsc;
        OldCurrObj = CurrObj;
        CurrObj = Object;
        (void)fnt_bez( VP, Object->OL_Data.O_Points,
                                Object->OL_Header.OH_Size, 1,
                                Object->OL_Header.OH_EStyle,
                                Object->OL_Header.OH_EColor,
                                Object->OL_Header.OH_EJoin,
                                Object->OL_Header.OH_Weight,
                                Object->OL_Header.OH_FStyle,
                                Object->OL_Header.OH_FColor     );
        CurrObj = OldCurrObj;
        break;

    case O_TEXTPATH :
        ChkEsc = CheckEsc;
        OldCurrObj = CurrObj;
        CurrObj = Object;
        if( Object->OL_Data.O_TextPath->T_Font ) {
            fnt_save(   &S_EdgeType, &S_EdgeVal, &S_EdgeJoin, &S_EdgeWidth,
                                &S_FillType, &S_FillVal );
            fnt_style(  EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                                FillType, FillVal );
            fnt_strpath(        VP,
                                Object->OL_Data.O_TextPath->T_Path,
                                Object->OL_Data.O_TextPath->T_NumPath,
                                Object->OL_Data.O_TextPath->T_XSize,
                                Object->OL_Data.O_TextPath->T_YSize,
                                Object->OL_Data.O_TextPath->T_String,
                                Object->OL_Data.O_TextPath->T_Font->FontData,
                                fnt_bez );
            fnt_style(  S_EdgeType, S_EdgeVal, S_EdgeJoin, S_EdgeWidth,
                                S_FillType, S_FillVal );
        }
        CurrObj = OldCurrObj;
        break;

    case O_TEXT :
        ChkEsc = CheckEsc;
        OldCurrObj = CurrObj;
        CurrObj = Object;
        if( Object->OL_Data.O_Text->T_Font ) {
            fnt_save(   &S_EdgeType, &S_EdgeVal, &S_EdgeJoin, &S_EdgeWidth,
                                &S_FillType, &S_FillVal );
            fnt_style(  EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                                FillType, FillVal );
            fnt_str(    VP,
                                Object->OL_Data.O_Text->T_XPos,
                                Object->OL_Data.O_Text->T_YPos,
                                Object->OL_Data.O_Text->T_Rot,
                                Object->OL_Data.O_Text->T_XSize,
                                Object->OL_Data.O_Text->T_YSize,
                                Object->OL_Data.O_Text->T_String,
                                Object->OL_Data.O_Text->T_Font->FontData,
                                fnt_bez );
            fnt_style(  S_EdgeType, S_EdgeVal, S_EdgeJoin, S_EdgeWidth,
                                S_FillType, S_FillVal );
        }
        CurrObj = OldCurrObj;
        break;

    case O_EXTERNAL :
        DisplayOne( VP, D, Object->OL_Data.O_Extern->Object,
                                        CheckEsc, CheckBounds );
        break;

    case O_GROUP :
        for( Curr = Object->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            DisplayOne( VP, D, Curr, CheckEsc, CheckBounds );
        }
        break;

    case O_MASK :
        ChkEsc = CheckEsc;
        OldCurrObj = CurrObj;
        CurrObj = Object;
        if( (FillType != F_NONE) && (WYSIWYG != WYSIWYG_WIRE) ) {
            vp_bez( VP, Object->OL_Data.O_Mask->Path,
                        Object->OL_Header.OH_Size,
                        1, E_NONE, 0, 0, 0.,
                        FillType, FillVal );
        }
        if( (D->DeviceCaps & DC_CLIPS) && (WYSIWYG > WYSIWYG_FILL) && !DrawingFill ) {
            vp_cliptopath( VP, Object->OL_Data.O_Mask->Path,
                        Object->OL_Header.OH_Size );
            if( !(D->DeviceCaps & DC_NESTCLIP) )        DrawingFill = 1;
            for(        Curr = Object->OL_Data.O_Mask->Contents;
                        Curr;
                        Curr = Curr->OL_Next    )
            {
                DisplayOne( VP, D, Curr, CheckEsc, CheckBounds );
                if( D->DeviceCaps & DC_INTERACTIVE ) {
                    (*D->EndObj)( D );
                }
                if( ChkEsc && CheckForEscape( MyMsgPort ) ) {
                    break;
                }
            }
            DrawingFill = 0;
            vp_endclip( VP );
        }
        if( WYSIWYG != WYSIWYG_WIRE ) {
            vp_bez( VP, Object->OL_Data.O_Mask->Path, Object->OL_Header.OH_Size,
                        1, EdgeType, EdgeVal, EdgeJoin, EdgeWidth,
                        F_NONE, 0 );
        }
        else {
            vp_bez( VP, Object->OL_Data.O_Mask->Path, Object->OL_Header.OH_Size,
                        1, E_SOLID, 0, J_NONE, 0.,
                        F_NONE, 0 );
        }
        CurrObj = OldCurrObj;
        break;
    }
}


static int
    NeedRep;

void DisplayNew( ObjectList Obj, int Rep )
{
    /* Display the new group */
    if( Obj->OL_Header.OH_Layer == (Proj->NumLayers - 1) ) {
        DisplayOne( Proj->Paper, Proj->Drv, Obj, 1, 1 );
        BG_Fill();
    }
    else {
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        if( Rep ) {
            NeedRep = 0;
            Repair();
        }
        else {
            NeedRep = 1;
        }
    }
}


void FinishNew( void )
{
    if( NeedRep ) {
        NeedRep = 0;
        Repair();
    }
    else {
        UnSelect( 0 );
    }
}

/*** EOF objdisp.c ***/
