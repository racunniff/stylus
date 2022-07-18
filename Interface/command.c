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

#define MAX_POINTS      512
#define FLUSH_ON        48      /* Turn on flushing at this point */
#define FLUSH_OFF       496     /* Turn off flushing at this point */

#define MIN_FH_DIST     2

#define THRESH          2       /* Threshhold for significant move */

static float
    *FreehandPoints,            /* The accumulated freehand point array */
    Points[2*MAX_POINTS],       /* The accumulated point array */
    EchoPoints[128],            /* For ellipse/polygon handling */
    TextUnits,
    StartAngle,                 /* Starting angle of rotation */
    Point0, Point1,             /* First point for rotate/resize */
    AnchX1, AnchY1, AnchX2, AnchY2;
static int
    NumFreehand,                /* Size of FreehandPoints */
    CenterFound,                /* For OM_RESIZE/OM_SCALE */
    DrawingPoly,                /* Are we drawing a polygon? */
    IsDone,                     /* Are we done? */
    MaxPoints,                  /* Max points in object */
    MinPoints,                  /* Min points in object */
    NumPoints,                  /* The number of points */
    LastStart,                  /* The start of the current subpolygon */
    NumBez,                     /* The number of points in the current seg */
    Echo;                       /* The echo type */


static void
    FinishHandler( int, int ),
    EventHandler( int, int, int, int, int ),
    GenericHandler( int, int, int, int ),
    FreehandInput( int, int, int, int ),
    BezierInput( int, int, int, int ),
    AddFreehand( void ),
    FreehandTerm( void ),
    OutputTerm( void ),
    EllipseHandler( int ),
    RectHandler( int ),
    TextHandler( int ),
    PolyHandler( int ),
    MarqueeHandler( int ),
    SelectHandler( int, int, int, int ),
    UserHandler( int ),
    CopyHandler( int ),
    MoveHandler( int ),
    SkewHandler( int ),
    MirrorHandler( int ),
    RotateHandler( int ),
    ResizeHandler( int );

void DoCommand( int Cmd, int X, int Y, int Gad )
{
    EventHandler( Proj->Paper, Cmd, X, Y, Gad );
    if( IsDone != 0 ) {
        if( IsDone > 0 ) {
            FinishHandler( Proj->Paper, Gad );
        }
        IsDone = 0;
        NumPoints = LastStart = CenterFound = 0;
        NumBez = 0;
        Echo = LOC_NONE;
    }
}


static void EventHandler( int VP, int Cmd, int X, int Y, int Gad )
{
    if( Gad == VM_INZOOM ) {
        if( ZoomIn( Cmd, X, Y ) ) {
            PopGadget();
            EventHandler( VP, REFRESH, 0, 0, CurrGadget );
        }
    }
    else switch( Gad ) {
    case OM_USERDATA :
        DrawingPoly = (UserEcho == LOC_LINE);
        MinPoints = UserMin;    MaxPoints = UserMax;
        Echo = UserEcho;
        GenericHandler( VP, Cmd, X, Y );
        if( IsDone < 0 ) {
            PopGadget();
            UserData = 0;       NumUserData = 0;
            CallRex( CancelMacro );
            nfree( UserMacro );         UserMacro = 0;
            nfree( CancelMacro );       CancelMacro = 0;
        }
        break;

    case OM_COPY :
    case OM_MOVE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_MOVE;
        GenericHandler( VP, Cmd, X, Y );
        if( IsDone < 0 )        GadHighlight( Gad, 0 );
        break;

    case EM_SKEW :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_SKEW;
        GenericHandler( VP, Cmd, X,Y );
        break;

    case EM_MIRROR :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_MIRROR;
        GenericHandler( VP, Cmd, X,Y );
        break;

    case OM_ROTATE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_ROT;
        GenericHandler( VP, Cmd, X, Y );
        if( IsDone < 0 ) {
            GadHighlight( Gad, 0 );
            if( CenterFound )   DrawCross( Point0, Point1 );
        }
        break;

    case OM_RESIZE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;

        if( SizeType & SIZE_PROP )                      Echo = LOC_PSIZE;
        else if( (SizeType & 0x0003) == SIZE_HORIZ )    Echo = LOC_HSIZE;
        else if( (SizeType & 0x0003) == SIZE_VERT )     Echo = LOC_VSIZE;
        else                                            Echo = LOC_SIZE;

        GenericHandler( VP, Cmd, X, Y );
        if( IsDone < 0 ) {
            GadHighlight( Gad, 0 );
            if( CenterFound )   DrawCross( Point0, Point1 );
        }
        break;

    case EM_EDIT :
        switch( Cmd ) {
        case CANCEL :
            EndEditPoly( 1 );
            break;
        case MOUSE_CLICK :
        case SHIFT_CLICK :
            EditPoly( PolyObj, X, Y, 0 );
            break;
        case SHIFT_RELEASE :
        case ALT_RELEASE :
        case MOUSE_RELEASE :
            EditPoly( PolyObj, X, Y, 0 );
            break;
        }
        break;

    case EM_WARP :
        WarpHandler( VP, Cmd, X, Y );
        break;

    case DM_SELECT :
        SelectHandler( VP, Cmd, X, Y );
        break;

    case DM_TEXT :
        /* TBD: WYSIWYG text handling */
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_CHAR;
        GenericHandler( VP, Cmd, X, Y );
        break;

    case FM_OUTPUTSIZE :
    case DM_MARQUEE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;          Echo = LOC_BOX;
        GenericHandler( VP, Cmd, X, Y );
        break;

    case DM_ELLIPSE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;
        if( DoCircle )  Echo = LOC_PPOLY;
        else            Echo = LOC_POLY;
        if( EllipseType == FROM_CORNER )        Echo = -Echo;
        GenericHandler( VP, Cmd, X, Y );
        break;

    case DM_RECTANGLE :
        DrawingPoly = 0;
        MinPoints = 2;  MaxPoints = 2;
        if( DoSquare )  Echo = LOC_PPOLY;
        else            Echo = LOC_POLY;
        if( RegularType == FROM_CORNER )        Echo = -Echo;
        GenericHandler( VP, Cmd, X, Y );
        break;

    case DM_BEZIER :
        BezierInput( VP, Cmd, X, Y );
        break;

    case DM_FREEHAND :
        FreehandInput( VP, Cmd, X, Y );
        break;
    }
}


static void FinishHandler( int VP, int Gad )
{
    Proj->Saved = 0;
    switch( Gad ) {
    case OM_USERDATA :  UserHandler( VP );      break;
    case OM_COPY :      CopyHandler( VP );      break;
    case OM_MOVE :      MoveHandler( VP );      break;
    case EM_SKEW :      SkewHandler( VP );      break;
    case EM_MIRROR :    MirrorHandler( VP );    break;
    case OM_ROTATE :    RotateHandler( VP );    break;
    case OM_RESIZE :    ResizeHandler( VP );    break;
    case DM_MARQUEE :   MarqueeHandler( VP );   break;
    case DM_ELLIPSE :   EllipseHandler( VP );   break;
    case DM_RECTANGLE : RectHandler( VP );      break;
    case DM_TEXT :      TextHandler( VP );      break;
    case DM_BEZIER :    PolyHandler( VP );      break;
    case DM_FREEHAND :  FreehandTerm();         break;
    case FM_OUTPUTSIZE :        OutputTerm();           break;
    }
}


static void MakeRegular( float X1, float Y1, float DX, float DY, float *Poly )
{
    int
        i;
    float
        DA, Angle;

    if( RegularType != FROM_CENTER ) {
        /* TBD: What about flipped coordinate systems? */
        DX /= 2;        DY /= 2;
        X1 += DX;       Y1 += DY;
    }

    if( NumSides == 4 ) {
        Poly[0] = X1 - DX;      Poly[1] = Y1 - DY;
        Poly[2] = X1 - DX;      Poly[3] = Y1 + DY;
        Poly[4] = X1 + DX;      Poly[5] = Y1 + DY;
        Poly[6] = X1 + DX;      Poly[7] = Y1 - DY;
    }
    else {
        DA = 360. / NumSides;
        for( i = 0, Angle = 0.; i < NumSides; i++, Angle += DA ) {
            Poly[2*i] = X1 + DX*icos(Angle);
            Poly[2*i+1] = Y1 - DY*isin(Angle);
        }
    }
}


static void GenericHandler( int VP, int Cmd, int X, int Y )
{
    float
        DX, DY;
    int
        Count;

    switch( Cmd ) {
    case REFRESH :
        switch( CurrGadget ) {
        case OM_RESIZE :
        case OM_MOVE :
        case OM_COPY :
        case OM_ROTATE :
        case EM_SKEW :
        case EM_MIRROR :
            if( !NumPoints || !FastEdit )               break;
            InverseVid();       SetLinePat( 0xF0F0 );
            vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
            break;
        }

        if( NumPoints && DrawingPoly ) {
            InverseVid();       SetLinePat( 0xFFFF );
            for( Count = 0; Count < (NumPoints-1); Count++ ) {
                if( GET_IND( Points, Count ) ) {
                    if( Count > 0 ) {
                        vp_line( VP,    Points[2*Count-2], Points[2*Count-1],
                                        Points[2*Count+2], Points[2*Count+3] );
                    }
                }
                else if( !GET_IND( Points, Count+1 ) ) {
                    vp_line( VP,        Points[2*Count], Points[2*Count+1],
                                        Points[2*Count+2], Points[2*Count+3] );
                }
            }
        }
        break;

    case SHIFT_RELEASE :
    case ALT_RELEASE :
    case MOUSE_RELEASE :
        if( (MaxPoints != 2) || !NumPoints )    break;
        /* Convert to virtual coordinates */
        vp_gtov( VP, X, Y, &DX, &DY );
        if( Cmd == SHIFT_RELEASE ) {
            ShiftMove( &DX, &DY );
        }
        GridSnap( &DX, &DY );
        IsDone = 1;
        Points[2*NumPoints] = DX;       Points[2*NumPoints+1] = DY;
        NumPoints++;
        break;

    case SHIFT_CLICK :
    case ALT_CLICK :
    case MOUSE_CLICK :
        /* Convert to virtual coordinates */
        vp_gtov( VP, X, Y, &DX, &DY );
        GridSnap( &DX, &DY );

        switch( CurrGadget ) {
        case OM_RESIZE :
            if( ((SizeType & FROM_MASK) == FROM_SELECT) && !CenterFound ) {
                Point0 = DX;    Point1 = DY;
                CenterFound = 1;
                DrawCross( Point0, Point1 );
                if( ((int)rintf(Repeat) >= 0) || (SizeType & SIZE_NUM) ) {
                    IsDone = 1;
                }
                return;
            }
            break;
        case OM_ROTATE :
            if( ((RotType & FROM_MASK) == FROM_SELECT) && !CenterFound ) {
                Point0 = DX;    Point1 = DY;
                CenterFound = 1;
                DrawCross( Point0, Point1 );
                if( ((int)rintf(Repeat) >= 0) || ((RotType & ROT_MASK) == ROT_FIXED) ) {
                    IsDone = 1;
                }
                return;
            }
            break;
        }

        if(             DrawingPoly && (Cmd == SHIFT_CLICK) && 
                        ((NumPoints - LastStart) >= MinPoints) )
        {
            SET_IND( Points, NumPoints );
            SET_FLG( Points, NumPoints, IND_MOVETO );
            LastStart = NumPoints + 1;
            NumPoints++;
        }

        Points[2*NumPoints] = DX;       Points[2*NumPoints + 1] = DY;

        /* Draw the line */
        if( Echo ) {
            SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
        }
        if( NumPoints && DrawingPoly ) {
            InverseVid();       SetLinePat( 0xFFFF );
            if( GET_IND( Points, NumPoints-1 ) ) {
                if( NumPoints > 1 ) {
                    vp_line( VP,        Points[2*NumPoints-4],
                                        Points[2*NumPoints-3],
                                        Points[2*NumPoints],
                                        Points[2*NumPoints+1] );
                }
            }
            else {
                vp_line( VP, Points[2*NumPoints-2], Points[2*NumPoints-1],
                                 Points[2*NumPoints], Points[2*NumPoints+1] );
            }
        }

        switch( CurrGadget ) {
        case DM_TEXT :
            TextUnits = IntUnits( U_PICA, (float)(TextPointSize/12.0) );

            AnchX1 = 0.;                AnchX2 = TextUnits / 2;
            AnchY1 = -3 * TextUnits / 4;        AnchY2 = TextUnits / 4;
            if( Proj->PaperMinX > Proj->PaperMaxX ) {
                AnchX1 = -AnchX1;       AnchX2 = -AnchX2;
            }
            if( Proj->PaperMinY > Proj->PaperMaxY ) {
                AnchY1 = -AnchY1;       AnchY2 = -AnchY2;
            }
            SetEcho( VP, Echo, AnchX1, AnchY1, AnchX2, AnchY2 );
            break;

        case OM_RESIZE :
            if( !NumPoints ) {
                if( FastEdit ) {
                    InverseVid();       SetLinePat( 0xF0F0 );
                    SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );
                    vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
                }
                AnchX1 = Point0;        AnchY1 = Point1;
                AnchX2 = DX;            AnchY2 = DY;
                ScaleFrom( &AnchX1, &AnchY1 );
                if( AnchX1 == AnchX2 ) {
                    if( AnchY1 == AnchY2 ) {
                        AnchX2 = AnchX1 + 1.;
                    }
                    else {
                        AnchX2 = AnchX1 + AnchY2 - AnchY1;
                    }
                }
                if( AnchY1 == AnchY2 )  AnchY2 = AnchY1 + AnchX2 - AnchX1;
                SetEcho( VP, Echo, AnchX1, AnchY1, AnchX2, AnchY2 );
            }
            break;
        case OM_ROTATE :
            if( !NumPoints ) {
                AnchX1 = Point0;        AnchY1 = Point1;
                RotateFrom( &AnchX1, &AnchY1 );
                if( (DX == AnchX1) && (DY == AnchY1) ) {
                    StartAngle = 0.;
                }
                else {
                    StartAngle = i_atan2( DY - AnchY1, DX - AnchX1 );
                }
                DX = AnchX1;    DY = AnchY1;

                if( FastEdit ) {
                    SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );
                    InverseVid();       SetLinePat( 0xF0F0 );
                    vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
                }

                SetEcho( VP, Echo, DX, DY, StartAngle, 0. );
            }
            break;

        case EM_SKEW :
        case EM_MIRROR :
            if( !NumPoints ) {
                SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );

                if( FastEdit ) {
                    InverseVid();       SetLinePat( 0xF0F0 );
                    vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
                }

                SetEcho( VP, Echo,
                        DX, DY,
                        (AnchX1+AnchX2)/2, (AnchY1+AnchY2)/2 );
            }
            break;

        case OM_COPY :
        case OM_MOVE :
            if( !NumPoints ) {
                SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );

                if( FastEdit ) {
                    InverseVid();       SetLinePat( 0xF0F0 );
                    vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
                }

                if( FastEdit ) {
                    SetShift( DX, DY );
                    SetEcho( VP, Echo,          AnchX1 - DX, AnchY1 - DY,
                                                AnchX2 - DX, AnchY2 - DY );
                }
                else {
                    SetEcho( VP, Echo,  DX, DY,
                                        DX + AnchX2 - AnchX1,
                                        DY + AnchY2 - AnchY1 );
                }
            }
            break;
        }
        NumPoints++;

        /* See if we can be done */
        if( (Cmd == MOUSE_CLICK) && (NumPoints == MaxPoints) ) {
            IsDone = 1;
        }

        if( !IsDone ) {
            /* Make the rubberband echo */
            switch( CurrGadget ) {
            case OM_MOVE :      case OM_COPY :
            case EM_SKEW :      case EM_MIRROR :
            case OM_ROTATE :    case OM_RESIZE :
            case DM_TEXT :
                break;
            case DM_ELLIPSE :
                if( EllipseType == FROM_CENTER ) {
                    NumAnchPoly = vp_arc(       DX, DY, 1., 1.,
                                                Angle1, Angle2, EchoPoints, 1 );
                }
                else {
                    NumAnchPoly = vp_arc(       DX + 0.5, DY + 0.5,
                                                0.5, 0.5,
                                                Angle1, Angle2, EchoPoints, 1 );
                }
                AnchPoly = EchoPoints;

                if( DoCircle ) {
                    if( Proj->PaperMinX < Proj->PaperMaxX )     AnchX1 = 1.;
                    else                                        AnchX1 = -1.;
                    if( Proj->PaperMinY < Proj->PaperMaxY )     AnchY1 = 1.;
                    else                                        AnchY1 = -1.;
                    SetEcho( VP, Echo, DX, DY, DX + AnchX1, DY + AnchY1 );
                    break;
                }
                SetEcho( VP, Echo, DX, DY, DX + 1., DY + 1. );
                break;
            case DM_RECTANGLE :
                if( Proj->PaperMinX < Proj->PaperMaxX ) AnchX1 = 1.;
                else                                    AnchX1 = -1.;
                if( Proj->PaperMinY < Proj->PaperMaxY ) AnchY1 = 1.;
                else                                    AnchY1 = -1.;

                MakeRegular( DX, DY, 1., 1., EchoPoints );
                AnchPoly = EchoPoints;
                NumAnchPoly = NumSides;

                if( DoSquare ) {
                    SetEcho( VP, Echo, DX, DY, DX + AnchX1, DY + AnchY1 );
                }
                else {
                    SetEcho( VP, Echo, DX, DY, DX + 1., DY + 1. );
                }
                break;

            default :
                SetEcho( VP, Echo, DX, DY, 0., 0. );
                break;
            }
        }
        break;

    case DOUBLE_CLICK :
        /* The user is done */
        if( (NumPoints - LastStart) >= MinPoints ) {
            IsDone = 1;
        }
        break;

    case CANCEL :
        /* The user cancelled the command */
        IsDone = -1;

        switch( CurrGadget ) {
        case DM_MARQUEE :
            PopGadget();
            break;
        case OM_RESIZE :
        case OM_MOVE :
        case OM_COPY :
        case EM_SKEW :
        case EM_MIRROR :
        case OM_ROTATE :
            PopGadget();
            if( NumPoints && FastEdit ) {
                SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );
                InverseVid();   SetLinePat( 0xF0F0 );
                vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
            }
            break;
        }

        if( !DrawingPoly ) {
            break;
        }

        /* Erase the lines we drew */
        InverseVid();   SetLinePat( 0xFFFF );
        for( Count = 0; Count < (NumPoints - 1); Count++ ) {
            if( GET_IND( Points, Count ) ) {
                if( Count > 0 ) {
                    vp_line( VP,        Points[2*Count-2], Points[2*Count-1],
                                        Points[2*Count+2], Points[2*Count+3] );
                }
            }
            else if( !GET_IND( Points, Count+1 ) ) {
                vp_line( VP,    Points[2*Count], Points[2*Count+1],
                                Points[2*Count+2], Points[2*Count+3] );
            }
        }
        break;
    }

    if( (IsDone != 0) && NumPoints && Echo ) {
        /* There is an echo going and we're done; turn it off */
        SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
    }
}


static void FreehandInput( int VP, int Cmd, int X, int Y )
{
    int16
        OX, OY;
    int
        i;

    switch( Cmd ) {
    case SHIFT_CLICK :
    case MOUSE_CLICK :
        if( NumFreehand ) {
            nfree( FreehandPoints );
            NumFreehand = 0;
            FreehandPoints = 0;
        }
        vp_gtov( VP, X, Y, &Points[0], &Points[1] );
        NumPoints = 1;
        break;

    case CANCEL :
        FlushMoves = 1;

        InverseVid();   SetLinePat( 0xFFFF );

        if( NumFreehand ) {
            vp_bez( Proj->Paper, FreehandPoints, NumFreehand, 0,
                                1, 255, 0, 0., 0, 0 );
        }
        for( i = 1; i < NumPoints; i++ ) {
            vp_line( VP, Points[2*i-2], Points[2*i-1],
                                Points[2*i], Points[2*i+1] );
        }

        if( NumFreehand ) {
            nfree( FreehandPoints );
            NumFreehand = 0;
            FreehandPoints = 0;
        }
        IsDone = -1;
        break;

    case REFRESH :
        InverseVid();   SetLinePat( 0xFFFF );

        /* Draw over the already computed points */
        if( NumFreehand ) {
            vp_bez( Proj->Paper, FreehandPoints, NumFreehand, 0,
                                1, 255, 0, 0., 0, 0 );
        }
        for( i = 1; i < NumPoints; i++ ) {
            vp_line( VP, Points[2*i-2], Points[2*i-1],
                                Points[2*i], Points[2*i+1] );
        }
        break;

    case SHIFT_RELEASE :
    case ALT_RELEASE :
    case MOUSE_RELEASE :
        FlushMoves = 1;
        IsDone = 1;
        break;

    case SHIFT_MOVE :
    case ALT_MOVE :
    case MOUSE_MOVE :
        if( !NumPoints )        break;

        /* We want not to flush at the critical point of redrawing */
        if( NumPoints > FLUSH_ON )              FlushMoves = 1;
        if( NumPoints > FLUSH_OFF )             FlushMoves = 0;

        vp_vtog(VP,Points[2*NumPoints-2], Points[2*NumPoints-1], &OX, &OY);
        vp_gtov( VP, X, Y, &Points[2*NumPoints], &Points[2*NumPoints+1]);

        OX -= X;        if( OX < 0 )    OX = -OX;
        OY -= Y;        if( OY < 0 )    OY = -OY;
        if( (OX < MIN_FH_DIST) && (OY < MIN_FH_DIST) ) {
            break;
        }

        InverseVid();   SetLinePat( 0xFFFF );
        vp_line( VP,    Points[2*NumPoints-2], Points[2*NumPoints-1],
                                Points[2*NumPoints  ], Points[2*NumPoints+1] );
        NumPoints++;
        if( NumPoints < MAX_POINTS )    break;

        /* If we get here, interpolate and continue... */
        AddFreehand();

        vp_gtov( VP, X, Y, &Points[0], &Points[1] );
        NumPoints = 1;
        break;
    }
}


static void BezierInput( int VP, int Cmd, int X, int Y )
{
    int
        NumLine, i, TX, TY;
    static int
        NumDrawn,
        LastSpline = -1,
        MouseDown,
        MouseX, MouseY;
    float
        FX, FY;

    switch( Cmd ) {
    case MOUSE_CLICK :
    case SHIFT_CLICK :
    case ALT_CLICK :
        vp_gtov( VP, X, Y, &FX, &FY );
        if( Cmd == SHIFT_CLICK )        ShiftMove( &FX, &FY );
        GridSnap( &FX, &FY );
        SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
        if( NumBez ) {
            NumBez--;
            Points[2*NumPoints - 4] = FX;
            Points[2*NumPoints - 3] = FY;

            /* Draw the spline */
            InverseVid();       SetLinePat( 0xFFFF );
            Highlighting = 1;
            vp_bez( VP, Points + 2*NumPoints - 10, 5, 0, 1, 255, 0, 0., 0, 0 );
            SetLinePat( 0x8420 );
            vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 6 ], Points[ 2*NumPoints - 5 ],
                        Points[ 2*NumPoints - 4 ], Points[ 2*NumPoints - 3 ]    );
            vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 4 ], Points[ 2*NumPoints - 3 ],
                        Points[ 2*NumPoints - 2 ], Points[ 2*NumPoints - 1 ]    );
            SetLinePat( 0xFFFF );

            Highlighting = 0;
            NumDrawn = NumPoints;

            SetEcho( VP, LOC_LINE, Points[2*NumPoints-2], Points[2*NumPoints-1],
                                0., 0. );
        }
        else {
            if(         (Cmd == ALT_CLICK)      &&
                        ((NumPoints - LastStart) >= 2)  &&
                        ((NumPoints + 3) < MAX_POINTS) )
            {
                SET_IND( Points, NumPoints );
                SET_FLG( Points, NumPoints, IND_MOVETO );
                LastStart = NumPoints + 1;
                NumPoints++;
            }
            Points[2*NumPoints] = FX;
            Points[2*NumPoints+1] = FY;
            NumPoints++;
            if( NumPoints == MAX_POINTS ) {
                IsDone = 1;
            }
            else {
                MouseDown = 1;
                MouseX = X;     MouseY = Y;
                SetEcho( VP, LOC_LINE, FX, FY, 0., 0. );
            }
        }
        break;

    case CANCEL :
        IsDone = -1;
        NumBez = 0;
        MouseDown = 0;
        NumPoints = 0;
        LastSpline = -1;
        SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
        /* FALLTHROUGH */

    case REFRESH :
        InverseVid();   SetLinePat( 0xFFFF );
        for( i = NumLine = 0; i < (NumDrawn-1); i++ ) {
            if( GET_IND( Points, i ) ) {
                if( GET_FLG( Points, i ) & IND_SPLINE ) {
                    NumLine = 3;
                }
                if( i > 0 ) {
                    vp_line( VP,        Points[2*i-2], Points[2*i-1],
                                        Points[2*i+2], Points[2*i+3] );
                }
                if(     (i < (NumDrawn - 4)) &&
                        (GET_FLG( Points, i ) & IND_SPLINE)     )
                {
                    Highlighting = 1;
                    vp_bez( VP, Points + 2*i, 5, 0, 1, 255, 0, 0., 0, 0 );
                    Highlighting = 0;
                }
            }
            else if( NumLine ) {
                SetLinePat( 0x8420 );
                vp_line( Proj->Paper,
                                Points[2*i], Points[2*i+1],
                                Points[2*i+2], Points[2*i+3]    );
                SetLinePat( 0xFFFF );
                NumLine--;
            }
            else if( !GET_IND( Points, i+1 ) ) {
                vp_line( VP,    Points[2*i], Points[2*i+1],
                                Points[2*i+2], Points[2*i+3] );
            }
        }
        if( Cmd == CANCEL )     NumDrawn = 0;
        break;

    case SHIFT_RELEASE :
    case ALT_RELEASE :
    case MOUSE_RELEASE :
        MouseDown = 0;
        if( NumBez == 2 ) {
            NumBez--;
            vp_gtov( VP, X, Y, Points + 2*NumPoints - 6, Points + 2*NumPoints - 5 );
            if( Cmd == SHIFT_RELEASE ) {
                ShiftMove( Points+2*NumPoints-6, Points+2*NumPoints-5 );
            }
            GridSnap( Points + 2*NumPoints - 6, Points + 2*NumPoints - 5 );
            SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
            InverseVid();       SetLinePat( 0x8420 );
            vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 8 ], Points[ 2*NumPoints - 7 ],
                        Points[ 2*NumPoints - 6 ], Points[ 2*NumPoints - 5 ]    );
            NumDrawn = NumPoints - 2;
            SetLinePat( 0xFFFF );
            SetEcho( VP, LOC_BEZ2, 0., 0., 0., 0. );
        }
        else if( NumBez == 0 ) {
            if( (NumPoints > 1) &&
                ((LastSpline < 0) || (LastSpline <= (NumPoints - 6))) )
            {
                SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
                InverseVid();   SetLinePat( 0xFFFF );

                if( !GET_IND( Points, NumPoints-2 ) ) {
                    vp_line( VP,Points[2*NumPoints-4], Points[2*NumPoints-3],
                                Points[2*NumPoints-2], Points[2*NumPoints-1] );
                }
                NumDrawn = NumPoints;

                SetEcho( VP, LOC_LINE,
                                Points[2*NumPoints-2], Points[2*NumPoints-1],
                                0., 0. );
            }
        }
        break;

    case BACKSPACE :
        SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
        if( NumBez ) {
            /* We're in the middle of a Bezier segment */
            if( NumBez == 1 ) {
                InverseVid(); SetLinePat( 0x8420 );
                vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 8 ], Points[ 2*NumPoints - 7 ],
                        Points[ 2*NumPoints - 6 ], Points[ 2*NumPoints - 5 ]    );
                SetLinePat( 0xFFFF );
            }
            NumPoints -= 5;
            if( (Points[2*NumPoints-2] != Points[2*NumPoints+2]) ||
                (Points[2*NumPoints-1] != Points[2*NumPoints+3]) )
            {
                /* Don't delete the line */
                Points[2*NumPoints  ] = Points[2*NumPoints+2];
                Points[2*NumPoints+1] = Points[2*NumPoints+3];
                NumPoints++;
            }
            NumBez = 0;
        }
        else if( NumPoints ) {
            if(         (NumPoints >= 5) &&
                        GET_IND( Points, NumPoints-5 ) &&
                        (GET_FLG( Points, NumPoints-5 ) & IND_SPLINE)   )
            {
                /* Previous segment was a Bezier */
                InverseVid();   SetLinePat( 0xFFFF );
                Highlighting = 1;
                vp_bez(VP,Points+2*NumPoints-10,5,0,1,255,0,0.,0,0);
                SetLinePat( 0x8420 );
                vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 8 ], Points[ 2*NumPoints - 7 ],
                        Points[ 2*NumPoints - 6 ], Points[ 2*NumPoints - 5 ] );
                vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 6 ], Points[ 2*NumPoints - 5 ],
                        Points[ 2*NumPoints - 4 ], Points[ 2*NumPoints - 3 ] );
                vp_line( Proj->Paper,
                        Points[ 2*NumPoints - 4 ], Points[ 2*NumPoints - 3 ],
                        Points[ 2*NumPoints - 2 ], Points[ 2*NumPoints - 1 ] );
                SetLinePat( 0xFFFF );
                Highlighting = 0;
                NumPoints -= 5;
                if(     (Points[2*NumPoints-2] != Points[2*NumPoints+2]) ||
                        (Points[2*NumPoints-1] != Points[2*NumPoints+3]) )
                {
                    /* Don't delete the line */
                    Points[2*NumPoints  ] = Points[2*NumPoints+2];
                    Points[2*NumPoints+1] = Points[2*NumPoints+3];
                    NumPoints++;
                }
            }
            else {
                InverseVid();   SetLinePat( 0xFFFF );
                NumPoints--;
                if( NumPoints ) {
                    if( GET_IND( Points, NumPoints-1 ) ) {
                        NumPoints--;
                    }
                    else {
                        vp_line(VP,Points[2*NumPoints-2],Points[2*NumPoints-1],
                                Points[2*NumPoints  ], Points[2*NumPoints+1] );
                    }
                }
            }
        }
        NumDrawn = NumPoints;
        if( NumPoints ) {
            SetEcho( VP, LOC_LINE,
                        Points[2*NumPoints-2], Points[2*NumPoints-1],
                        0., 0. );
        }
        LastSpline = -1;
        if(     (NumPoints >= 5) &&
                GET_IND( Points, NumPoints-5 ) &&
                (GET_FLG( Points, NumPoints-5 ) & IND_SPLINE)   )
        {
            LastSpline = NumPoints - 5;
        }
        break;

    case ACCEPT :
    case DOUBLE_CLICK :
        if( NumBez )                            break;
        if( (NumPoints - LastStart) < 2 )       break;

        SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
        IsDone = 1;
        NumDrawn = MouseDown = 0;
        LastSpline = -1;
        break;

    case SHIFT_MOVE :
    case ALT_MOVE :
    case MOUSE_MOVE :
        if( NumPoints < 2 )     break;
        if( !MouseDown )        break;
        if( NumBez )            break;
        if( GET_IND( Points, NumPoints-2 ) )    break;

        TX = MouseX - X;        TY = MouseY - Y;
        if( TX < 0 )    TX = -TX;
        if( TY < 0 )    TY = -TY;
        if(     (NumPoints < (MAX_POINTS - 5)) &&
                ((TX >= THRESH) || (TY >= THRESH)) )
        {
            /* A spline - need 2 more points */
            NumBez = 2;

            vp_gtov( VP, X, Y, Points+2*NumPoints, Points+2*NumPoints+1 );
            if( Cmd == SHIFT_MOVE ) {
                ShiftMove( Points+2*NumPoints, Points+2*NumPoints+1 );
            }
            GridSnap( Points+2*NumPoints, Points+2*NumPoints+1 );

            if( (NumPoints > 3) && GET_IND( Points, NumPoints-3 ) ) {
                ADD_FLG( Points, NumPoints-3, IND_SPLINE );
                Points[2*NumPoints+2] = Points[2*NumPoints-2];
                Points[2*NumPoints+3] = Points[2*NumPoints-1];
                LastSpline = NumPoints - 3;
                NumPoints += 2;
            }
            else if( (NumPoints > 4) && (LastSpline == (NumPoints - 6)) ) {
                Points[2*NumPoints+6] = Points[2*NumPoints-2];
                Points[2*NumPoints+7] = Points[2*NumPoints-1];
                Points[2*NumPoints  ] = Points[2*NumPoints-4];
                Points[2*NumPoints+1] = Points[2*NumPoints-3];
                SET_IND( Points, NumPoints-1 );
                SET_FLG( Points, NumPoints-1, IND_SPLINE );
                LastSpline = NumPoints - 1;
                NumPoints += 4;
            }
            else {
                Points[2*NumPoints+2] = Points[2*NumPoints];
                Points[2*NumPoints+3] = Points[2*NumPoints+1];
                Points[2*NumPoints+4] = Points[2*NumPoints-2];
                Points[2*NumPoints+5] = Points[2*NumPoints-1];
                Points[2*NumPoints-2] = Points[2*NumPoints-4];
                Points[2*NumPoints-1] = Points[2*NumPoints-3];
                SET_IND( Points, NumPoints-2 );
                SET_FLG( Points, NumPoints-2, IND_SPLINE );
                LastSpline = NumPoints - 2;
                NumPoints += 3;
            }
            AnchPoly = Points + 2*LastSpline;
            SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
            SetEcho( VP, LOC_BEZ12, 0., 0., 0., 0. );
        }
        break;
    }
}


void GridSnap( float *PX, float *PY )
{
    if( Proj->Magnets ) {
        if( CheckMagnets( PX, PY ) )    return;
    }

    if( Proj->GridOn ) {
        *PX = Proj->GridSize * (int)rintf( ( *PX)/(Proj->GridSize ) );
        *PY = Proj->GridSize * (int)rintf( ( *PY)/(Proj->GridSize ) );
    }
}


static void AddFreehand( void )
{
    void
        *nalloc();
    float
        X1, Y1,
        X2, Y2,
        *NewPoints,
        *DPoints;
    int
        i, r;

    if( NumPoints < 3 ) return;

    StartSnooze();

    /* Erase lines */
    InverseVid();       SetLinePat( 0xFFFF );

    vp_gtov( Proj->Paper, 0, 0, &X1, &Y1 );
    vp_gtov( Proj->Paper, Closeness, Closeness, &X2, &Y2 );
    if( X2 < X1 ) { Y1 = X1; X1 = X2; X2 = Y1; }

    r = FitCurve( Points, &DPoints, NumPoints, X2 - X1 );

    if( r < 0 ) {
        /* Just add the points to the end of the buffer */
        NewPoints = nalloc( 2*(NumPoints+NumFreehand)*sizeof(float) );
        for( i = 0; i < NumFreehand; i++ ) {
            NewPoints[2*i] = FreehandPoints[2*i];
            NewPoints[2*i+1] = FreehandPoints[2*i+1];
        }
        for( i = 0; i < NumPoints; i++ ) {
            NewPoints[2*(NumFreehand+i)] = Points[2*i];
            NewPoints[2*(NumFreehand+i)+1] = Points[2*i+1];
        }
        NumFreehand += NumPoints;
    }
    else {
        /* Add the interpolated points */
        for( i = 1; i < NumPoints; i++ )
            vp_line( Proj->Paper,       Points[2*i-2], Points[2*i-1],
                                        Points[2*i], Points[2*i+1] );

        vp_bez( Proj->Paper, DPoints, r, 0,
                                1, 255, 0, 0., 0, 0 );
        NewPoints = nalloc( 2*(r+NumFreehand)*sizeof(float) );
        for( i = 0; i < NumFreehand; i++ ) {
            NewPoints[2*i] = FreehandPoints[2*i];
            NewPoints[2*i+1] = FreehandPoints[2*i+1];
        }
        for( i = 0; i < r; i++ ) {
            NewPoints[2*(NumFreehand+i)] = DPoints[2*i];
            NewPoints[2*(NumFreehand+i)+1] = DPoints[2*i+1];
        }
        NumFreehand += r;
        nfree( DPoints );
    }
    if( FreehandPoints )        nfree( FreehandPoints );
    FreehandPoints = NewPoints;
    EndSnooze();
}


static void FreehandTerm( void )
{
    int16
        IX0, IY0,
        IXN, IYN;
    float
        X0, Y0,
        XN, YN;
    ObjectPtr
        Obj;
    int
        SaveStyle;

    AddFreehand();

    if( !NumFreehand )          return;

    PushUndo();

    ObjectModes.OH_Size = NumFreehand;
    Obj.O_Points = FreehandPoints;
    UnSelect( 1 );

    /* See if this should be a closed path */
    if( GET_IND( FreehandPoints, 0 ) ) {
        X0 = FreehandPoints[2];
        Y0 = FreehandPoints[3];
    }
    else {
        X0 = FreehandPoints[0];
        Y0 = FreehandPoints[1];
    }
    XN = FreehandPoints[2*NumFreehand-2];
    YN = FreehandPoints[2*NumFreehand-1];
    vp_vtog( Proj->Paper, X0, Y0, &IX0, &IY0 );
    vp_vtog( Proj->Paper, XN, YN, &IXN, &IYN );
    IX0 -= IXN; IY0 -= IYN;
    if( IX0 < 0 )       IX0 = -IX0;
    if( IY0 < 0 )       IY0 = -IY0;

    SaveStyle = ObjectModes.OH_EStyle;

    if( (IX0 < THRESH) && (IY0 < THRESH) ) {
        ObjectModes.OH_Kind = O_C_BEZ;
        if(     !GET_IND( FreehandPoints, NumFreehand-5 ) ||
                !(GET_FLG( FreehandPoints, NumFreehand-5 ) & IND_SPLINE) )
        {
            NumFreehand--;
        }
    }
    else {
        ObjectModes.OH_Kind = O_O_BEZ;
        if( ObjectModes.OH_EStyle == E_NONE ) {
            ObjectModes.OH_EStyle = E_SOLID;
        }
    }

    AddObject( Obj );

    if( DoSelectNew ) {
        Select( Proj->LastList[Proj->CurrLayer] );
    }
    nfree( FreehandPoints );
    NumPoints = 0;
    FreehandPoints = 0;
    NumFreehand = 0;
    ObjectModes.OH_EStyle = SaveStyle;
}


static void EllipseHandler( int VP )
{
    float
        CX, CY,                 /* The center of the ellipse */
        DX, DY;                 /* Length of the axes of the ellipse */
    ObjectPtr
        Obj;

    PushUndo();

    if( DoCircle ) {
        DX = fabsf(Points[2] - Points[0]);
        DY = fabsf(Points[3] - Points[1]);
        if( DX < DY )   DX = DY;

        if( Points[2] > Points[0] )     Points[2] = Points[0] + DX;
        else                            Points[2] = Points[0] - DX;
        if( Points[3] > Points[1] )     Points[3] = Points[1] + DX;
        else                            Points[3] = Points[1] - DX;
    }

    /* Find the center and size of the ellipse */
    if( EllipseType == FROM_CENTER ) {
        CX = Points[0];
        CY = Points[1];
        DX = fabsf(Points[2] - CX);
        DY = fabsf(Points[3] - CY);
    }
    else {
        CX = (Points[0] + Points[2]) / 2;
        CY = (Points[1] + Points[3]) / 2;
        DX = Points[2] - CX;
        DY = Points[3] - CY;
    }

    if( (fabsf(DX) < EPSILON) || (fabsf(DY) < EPSILON) ) {
        /* The ellipse is too small - don't bother with it */
        return;
    }

    /* Add the object to the display list */
    ObjectModes.OH_Size = vp_arc( CX, CY, DX, DY, Angle1, Angle2, Points, 1 );
    ObjectModes.OH_Kind = O_C_BEZ;
    Obj.O_Points = Points;
    UnSelect( 1 );
    AddObject( Obj );

    if( DoSelectNew ) {
        Select( Proj->LastList[Proj->CurrLayer] );
    }
}


static void RectHandler( int VP )
{
    float
        X1, Y1, DX, DY;
    ObjectPtr
        Obj;

    PushUndo();

    if( DoSquare ) {
        DX = fabsf(Points[2] - Points[0]);
        DY = fabsf(Points[3] - Points[1]);
        if( DX < DY )   DX = DY;

        if( Points[2] > Points[0] )     Points[2] = Points[0] + DX;
        else                            Points[2] = Points[0] - DX;
        if( Points[3] > Points[1] )     Points[3] = Points[1] + DX;
        else                            Points[3] = Points[1] - DX;
    }

    X1 = Points[0];
    Y1 = Points[1];
    if( RegularType == FROM_CORNER ) {
        DX = Points[2] - X1;            DY = Points[3] - Y1;
    }
    else {
        DX = fabsf(Points[2] - X1);     DY = fabsf(Points[3] - Y1);
    }

    if( (fabsf(DX) < EPSILON) || (fabsf(DY) < EPSILON) ) {
        /* The object is too small - don't bother with it */
        return;
    }

    MakeRegular( X1, Y1, DX, DY, Points );

    /* Add the object to the display list */
    ObjectModes.OH_Size = NumSides;
    Obj.O_Points = Points;
    UnSelect( 1 );
    ObjectModes.OH_Kind = O_C_BEZ;
    AddObject( Obj );
    if( DoSelectNew ) {
        Select( Proj->LastList[Proj->CurrLayer] );
    }
}


static void TextHandler( int VP )
{
    char
        *String;
    int
        PathAvail;
    float
        XSize, YSize;           /* Temporary storage of text units */
    ObjTextPath
        TP;
    ObjText
        T;
    ObjectPtr
        Obj;
    ObjectList
        Curr;
    ObjectHeader
        Hdr;

    PathAvail = 0;
    if( Proj->Selected && !Proj->Selected->SL_Next ) {
        Curr = Proj->Selected->SL_Object;
        if( Curr->OL_Header.OH_Kind == O_O_BEZ ) {
            if( ObjectSelected( Curr, Points[2], Points[3] ) ) {
                PathAvail = 1;
            }
        }
    }

    String = 0;
    if( !EditText( &String ) )  return;

    PushUndo();

    XSize = TextUnits / 2;
    YSize = TextUnits;
    if( Proj->PaperMinX > Proj->PaperMaxX )     XSize = -XSize;
    if( Proj->PaperMinY > Proj->PaperMaxY )     YSize = -YSize;

    Hdr = ObjectModes;
#if 0
    ObjectModes = TextModes;
#endif

    if( PathAvail ) {
        TP.T_Font = CurrFont;
        TP.T_XSize = XSize;     TP.T_YSize = YSize;
        TP.T_String = String;
        TP.T_Path = Curr->OL_Data.O_Points;
        TP.T_NumPath = Curr->OL_Header.OH_Size;
        ObjectModes.OH_Kind = O_TEXTPATH;
        Obj.O_TextPath = &TP;
    }
    else {
        /* Copy the data */
        T.T_XPos = Points[2];   T.T_YPos = Points[3];
        T.T_XSize = XSize;      T.T_YSize = YSize;
        T.T_Rot = 0.;           /* Initially not rotated */
        T.T_String = String;
        T.T_Font = CurrFont;
        ObjectModes.OH_Kind = O_TEXT;
        Obj.O_Text = &T;
    }

    /* Add this object to the list */
    UnSelect( 1 );

    ObjectModes.OH_Size = strlen( String ) + 1;

    AddObject( Obj );
    if( DoSelectNew ) {
        Select( Proj->LastList[Proj->CurrLayer] );
    }
    ObjectModes = Hdr;
    nfree( String );
}


static void PolyHandler( int VP )
{
    int
        SaveStyle,
        NumLine, Count;
    ObjectPtr
        Obj;
    float
        X0, Y0, XN, YN;
    int16
        IX0, IY0, IXN, IYN;

    /* Erase the lines we drew */
    InverseVid();       SetLinePat( 0xFFFF );
    for( Count = NumLine = 0; Count < (NumPoints - 1); Count++ ) {
        if( GET_IND( Points, Count ) ) {
            if( GET_FLG( Points, Count ) & IND_SPLINE ) {
                NumLine = 3;
                Highlighting = 1;
                vp_bez( Proj->Paper, Points + 2*Count, 5, 0,
                                     1, 255, 0, 0., 0, 0 );
                Highlighting = 0;
            }
        }
        else if( NumLine ) {
            SetLinePat( 0x8420 );
            vp_line( Proj->Paper,
                                Points[2*Count], Points[2*Count+1],
                                Points[2*Count+2], Points[2*Count+3] );
            SetLinePat( 0xFFFF );
            NumLine--;
        }
        else if( !GET_IND( Points, Count+1 ) ) {
            vp_line( VP,        Points[2*Count], Points[2*Count+1],
                                Points[2*Count+2], Points[2*Count+3] );
        }
    }

    PushUndo();

    /* See if this should be a closed path */
    if( GET_IND( Points, 0 ) ) {
        X0 = Points[2];
        Y0 = Points[3];
    }
    else {
        X0 = Points[0];
        Y0 = Points[1];
    }
    XN = Points[2*NumPoints-2];
    YN = Points[2*NumPoints-1];
    vp_vtog( Proj->Paper, X0, Y0, &IX0, &IY0 );
    vp_vtog( Proj->Paper, XN, YN, &IXN, &IYN );
    IX0 -= IXN; IY0 -= IYN;
    if( IX0 < 0 )       IX0 = -IX0;
    if( IY0 < 0 )       IY0 = -IY0;

    SaveStyle = ObjectModes.OH_EStyle;

    if( (IX0 < THRESH) && (IY0 < THRESH) ) {
        ObjectModes.OH_Kind = O_C_BEZ;
        if(     GET_IND( Points, NumPoints-5 ) &&
                (GET_FLG( Points, NumPoints-5 ) & IND_SPLINE) )
        {
            Points[2*NumPoints-2] = X0;
            Points[2*NumPoints-1] = Y0;
        }
        else {
            NumPoints--;
        }
    }
    else {
        ObjectModes.OH_Kind = O_O_BEZ;
        if( ObjectModes.OH_EStyle == E_NONE ) {
            ObjectModes.OH_EStyle = E_SOLID;
        }
    }

    /* Add this object to the list */
    ObjectModes.OH_Size = NumPoints;
    Obj.O_Points = Points;
    UnSelect( 1 );
    AddObject( Obj );
    if( DoSelectNew ) {
        Select( Proj->LastList[Proj->CurrLayer] );
    }

    ObjectModes.OH_EStyle = SaveStyle;
}


static void MarqueeHandler( int VP )
{
    float
        X1, Y1, X2, Y2, t;
    ObjectList
        Obj;
    int
        Layer;

    PopGadget();
    X1 = Points[0];     Y1 = Points[1];
    X2 = Points[2];     Y2 = Points[3];
    if( X1 > X2 ) {
        t = X1; X1 = X2; X2 = t;
    }
    if( Y1 > Y2 ) {
        t = Y1; Y1 = Y2; Y2 = t;
    }
    for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
        if( Proj->LayerFlags[Layer] & LF_ACTIVE ) {
            for( Obj = Proj->LayerList[Layer]; Obj; Obj = Obj->OL_Next ) {
                if(     !IsSelected( Obj ) &&
                        Obj->OL_XMin >= X1 && Obj->OL_XMin <= X2 &&
                        Obj->OL_XMax >= X1 && Obj->OL_XMax <= X2 &&
                        Obj->OL_YMin >= Y1 && Obj->OL_YMin <= Y2 &&
                        Obj->OL_YMax >= Y1 && Obj->OL_YMax <= Y2        )
                {
                    Select( Obj );
                }
            }
        }
    }
}


static void OutputTerm( void )
{
    float
        X1, Y1, X2, Y2, t;

    PopGadget();
    X1 = Points[0];     Y1 = Points[1];
    X2 = Points[2];     Y2 = Points[3];

    if( X1 > X2 ) {
        t = X1; X1 = X2; X2 = t;
    }
    if( Y1 > Y2 ) {
        t = Y1; Y1 = Y2; Y2 = t;
    }

    DisplayPlotArea();
    if( Proj->PaperMinX > Proj->PaperMaxX ) {
        Proj->PlotMinX = X2;    Proj->PlotMaxX = X1;
    }
    else {
        Proj->PlotMinX = X1;    Proj->PlotMaxX = X2;
    }

    if( Proj->PaperMinY > Proj->PaperMaxY ) {
        Proj->PlotMinY = Y2;    Proj->PlotMaxY = Y1;
    }
    else {
        Proj->PlotMinY = Y1;    Proj->PlotMaxY = Y2;
    }
    DisplayPlotArea();
}


static void SelectHandler( int VP, int Cmd, int X, int Y )
{
    static int
        OldValid,
        OldX, OldY;
    float
        PX, PY;
    ObjectList
        Obj;
    int
        TX, TY,
        DoUnselect;

    switch( Cmd ) {
    case ALT_CLICK :
    case SHIFT_CLICK :
        OldX = X;
        OldY = Y;
        OldValid = 1;
        DoUnselect = 0;
        break;
    case MOUSE_CLICK :
        OldX = X;
        OldY = Y;
        OldValid = 1;
        DoUnselect = 1;
        break;
    case SHIFT_MOVE :
    case ALT_MOVE :
    case MOUSE_MOVE :
        if( !OldValid ) return;
        TX = X - OldX;
        TY = Y - OldY;
#if 1
        if( TX < 0 )    TX = -TX;
        if( TY < 0 )    TY = -TY;
        if( (TX >= THRESH) || (TY >= THRESH) )
#else
        if( TX || TY )
#endif
        {
            PushGadget();
            CurrGadget = OM_MOVE;
            GadHighlight( OM_MOVE, 1 );
            DoCommand( MOUSE_CLICK, OldX, OldY, OM_MOVE );
            DoCommand( MOUSE_MOVE, X, Y, OM_MOVE );
            OldValid = 0;
        }
        return;
    case SHIFT_RELEASE :
    case ALT_RELEASE :
    case MOUSE_RELEASE :
        OldValid = 0;
        return;
    case CANCEL :
        OldValid = 0;
        return;
    default :
        return;
    }

    if( DoMovePoint( X, Y ) ) {
        OldValid = 0;
        return;
    }

    if( DoUnselect ) {
        UnSelect( 1 );
    }

    vp_gtov( VP, X, Y, &PX, &PY );

    Obj = FindObject( PX, PY );

    if( Obj ) {
        SetCheckEsc( 0 );
        if( IsSelected( Obj ) ) {
            if( Cmd == ALT_CLICK )      UnSelectOne( Obj );
        }
        else {
            Select( Obj );
        }
        SetCheckEsc( 1 );
    }
    else {
        GridSnap( &PX, &PY );
        Points[0] = PX; Points[1] = PY;
        NumPoints = 1;
        Echo = LOC_BOX;
        DrawingPoly = 0; MinPoints = 2; MaxPoints = 2;
        SetEcho( VP, Echo, PX, PY, 0., 0. );
        PushGadget();
        CurrGadget = DM_MARQUEE;
        OldValid = 0;
    }
}


static void UserHandler( int VP )
{
    int
        i;

    SetEcho( VP, LOC_NONE, 0., 0., 0., 0. );
    if( DrawingPoly ) {
        /* Erase the lines we drew */
        InverseVid();   SetLinePat( 0xFFFF );
        for( i = 0; i < (NumPoints - 1); i++ ) {
            if( GET_IND( Points, i ) ) {
                if( i > 0 ) {
                    vp_line( VP,        Points[2*i-2], Points[2*i-1],
                                        Points[2*i+2], Points[2*i+3] );
                }
            }
            else if( !GET_IND( Points, i+1 ) ) {
                vp_line( VP,    Points[2*i], Points[2*i+1],
                                Points[2*i+2], Points[2*i+3] );
            }
        }
    }
    UserData = nalloc( 2 * NumPoints * sizeof(float) );
    NumUserData = NumPoints;
    for( i = 0; i < 2*NumPoints; i++ ) {
        UserData[i] = Points[i];
    }
    PopGadget();
    CallRex( UserMacro );
    nfree( UserMacro );         UserMacro = 0;
    nfree( CancelMacro );       CancelMacro = 0;
}


static void CopyHandler( int VP )
{
    float
        DX, DY;
    SelectList
        Curr, New, Next;
    ObjectList
        Obj;
    void
        *nalloc();

    if( FastEdit ) {
        InverseVid();   SetLinePat( 0xF0F0 );
        vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
    }

    DX = Points[2] - Points[0]; DY = Points[3] - Points[1];

    PushUndo();

    Next = Proj->Selected;
    Proj->Selected = Proj->LastSelect = 0;
    for( Curr = Next; Curr; Curr = Next ) {
        Next = Curr->SL_Next;
        HighlightObject( Curr->SL_Object );
        CopyOne( Curr->SL_Object, DX, DY, 1 );
        nfree( Curr );

        Obj = Proj->LastList[Proj->CurrLayer];

        if(     (Obj->OL_Header.OH_Kind != O_EXTERNAL) ||
                !(Obj->OL_Data.O_Extern->Flags & EXT_CLONE)     )
        {
            New = nalloc( sizeof( struct _sl ) );
            New->SL_Object = Obj;

            AddToTail( (void *)New,     (void *)&Proj->Selected,
                                        (void *)&Proj->LastSelect );
        }
    }
    FinishNew();

    if( !StickyTools ) {
        PopGadget();
        GadHighlight( OM_COPY, 0 );
    }
}


static void MoveHandler( int VP )
{
    float
        DX, DY;
    SelectList
        Curr;

    if( FastEdit ) {
        InverseVid();   SetLinePat( 0xF0F0 );
        vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
    }

    DX = Points[2] - Points[0]; DY = Points[3] - Points[1];

    PushUndo();

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        MoveOne( Curr->SL_Object, DX, DY, 1, 1 );
    }
    Repair();

    if( !StickyTools ) {
        PopGadget();
        GadHighlight( OM_MOVE, 0 );
    }
}


void DoRotate( void )
{
    if( !Proj->Selected )       return;

    if( ((int)rintf(Repeat) >= 0) || ((RotType & ROT_MASK) == ROT_FIXED) ) {
        if( (RotType & FROM_MASK) == FROM_SELECT ) {
            GadHighlight( OM_ROTATE, 1 );
            PushGadget();
            CurrGadget = OM_ROTATE;
        }
        else {
            RotateHandler( Proj->Paper );
        }
    }
    else {
        GadHighlight( OM_ROTATE, 1 );
        PushGadget();
        CurrGadget = OM_ROTATE;
    }
}


static void RotateHandler( int VP )
{
    float
        CX, CY, Angle, CosX, SinX;
    SelectList
        Curr;

    if( CenterFound )   DrawCross( Point0, Point1 );

    if( ((int)rintf(Repeat) >= 0) || ((RotType & ROT_MASK) == ROT_FIXED) ) {
        if( !StickyTools && ((RotType & FROM_MASK) == FROM_SELECT) ) {
            GadHighlight( OM_ROTATE, 0 );
            PopGadget();
        }
        CX = Point0;    CY = Point1;
        RotateFrom( &CX, &CY );
        if( (int)rintf(Repeat) >= 0 ) {
            Angle = Repeat;
            Repeat = -2.;
            UpdateStatus();
        }
        else {
            Angle = RotAngle;
        }
        CosX = icos(Angle);     SinX = isin(Angle);
    }
    else {
        if( !StickyTools ) {
            GadHighlight( OM_ROTATE, 0 );
            PopGadget();
        }

        if( FastEdit ) {
            SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );
            InverseVid();       SetLinePat( 0xF0F0 );
            vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
        }

        Points[0] = Point0;     Points[1] = Point1;
        RotateFrom( Points, Points+1 );

        Angle = StartAngle - i_atan2( Points[3]-Points[1], Points[2]-Points[0] );
        if( ((RotType & ROT_MASK) == ROT_INCR) && (RotAngle != 0.) ) {
            Angle = RotAngle * (int)rintf( ( Angle)/(RotAngle ) );
        }
        CosX = icos(Angle);             SinX = isin(Angle);
        CX = Points[0]; CY = Points[1];
    }

    PushUndo();

    UnSelect( 0 );
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        RotOne( Curr->SL_Object, CX, CY, Angle, SinX, CosX, 1,1 );
    }

    Repair();
}


void DoAbsMove( void )
{
    static char
        XBuff[14] = "0.0",
        YBuff[14] = "0.0",
        *MoveTypes[] = {
            "Relative",
            "Absolute",
            0
        };

    static ReqGadget
        GList[] = {
            { 180, 32, 230, 76, 0, "Move controls", 0, OM_MOVE_CONTROL },
            {   8,  8,  64, 12, G_RADIO, 0, 0, 0, 0, MoveTypes },
            { 148,  8,  64, 12, G_STRING, "X:", 0, 0, 14, XBuff },
            { 148, 24,  64, 12, G_STRING, "Y:", 0, 0, 14, YBuff },
            {   8, 40,  64, 12, G_TOGGLE, "Clone", },
            {   8, 60,  64, 12, G_BUTTON|M_OK, "OK" },
            { 148, 60,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    int
        Clone,
        Absolute;
    float
        X, Y,
        DX, DY;
    ObjectList
        Obj;
    SelectList
        Curr;

    if( !Proj->Selected )               return;

    if( !GetRequest( GList, 7 ) )       return;
    Proj->Saved = 0;
    Absolute = GList[1].IVal;
    Clone = (GList[4].Flags & S_SELECTED) != 0;

    X = IntUnits( Proj->Units, atof( XBuff ) );
    Y = IntUnits( Proj->Units, atof( YBuff ) );

    PushUndo();

    if( Absolute ) {
        for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
            Obj = Curr->SL_Object;
            DX = (Obj->OL_XMin + Obj->OL_XMax) / 2;
            DY = (Obj->OL_YMin + Obj->OL_YMax) / 2;
            if( Clone ) {
                HighlightObject( Obj );
                CopyOne( Obj, X - DX, Y - DY, 1 );
                Obj = Proj->LastList[Proj->CurrLayer];
                Curr->SL_Object = Obj;
            }
            else {
                MoveOne( Obj, X - DX, Y - DY, 1, 1 );
            }
        }
    }
    else {
        for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
            Obj = Curr->SL_Object;
            if( Clone ) {
                HighlightObject( Obj );
                CopyOne( Obj, X, Y, 1 );
                Obj = Proj->LastList[Proj->CurrLayer];
                Curr->SL_Object = Obj;
            }
            else {
                MoveOne( Obj, X, Y, 1, 1 );
            }
        }
    }

    Repair();
}


void DoResize( void )
{
    if( !Proj->Selected )       return;

    if( ((int)rintf(Repeat) >= 0) || (SizeType & SIZE_NUM) ) {
        if( (SizeType & FROM_MASK) == FROM_SELECT ) {
            GadHighlight( OM_RESIZE, 1 );
            PushGadget();
            CurrGadget = OM_RESIZE;
        }
        else {
            ResizeHandler( Proj->Paper );
        }
    }
    else {
        GadHighlight( OM_RESIZE, 1 );
        PushGadget();
        CurrGadget = OM_RESIZE;
    }
}


static void ResizeHandler( int VP )
{
    int
        SignX, SignY;
    float
        CX, CY, SX, SY;
    SelectList
        Curr;

    if( CenterFound )   DrawCross( Point0, Point1 );

    if( ((int)rintf(Repeat) >= 0) || (SizeType & SIZE_NUM) ) {
        if( !StickyTools && ((SizeType & FROM_MASK) == FROM_SELECT) ) {
            GadHighlight( OM_RESIZE, 0 );
            PopGadget();
        }
        CX = Point0;    CY = Point1;
        ScaleFrom( &CX, &CY );
        if( (int)rintf(Repeat) >= 0 ) {
            if( SizeType & SIZE_PROP ) {
                SX = SY = Repeat;
            }
            else {
                if( SizeType & SIZE_HORIZ )     SX = Repeat;
                else                            SX = 1.;
                if( SizeType & SIZE_VERT )      SY = Repeat;
                else                            SY = 1.;
            }
            Repeat = -2.;
            UpdateStatus();
        }
        else {
            if( SizeType & SIZE_PROP ) {
                SX = SY = SizeFactor;
            }
            else {
                if( SizeType & SIZE_HORIZ )     SX = SizeFactor;
                else                            SX = 1.;
                if( SizeType & SIZE_VERT )      SY = SizeFactor;
                else                            SY = 1.;
            }
        }
    }
    else {
        if( !StickyTools ) {
            GadHighlight( OM_RESIZE, 0 );
            PopGadget();
        }

        Points[0] = AnchX1;     Points[1] = AnchY1;
        Points[4] = Points[2];  Points[5] = Points[3];
        Points[2] = AnchX2;     Points[3] = AnchY2;

        if( FastEdit ) {
            SelectExtent( &AnchX1, &AnchY1, &AnchX2, &AnchY2 );
            InverseVid();       SetLinePat( 0xF0F0 );
            vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
        }

        if( SizeType & SIZE_HORIZ ) {
            if( fabsf(Points[2] - Points[0]) < EPSILON )
                SX = 1.;
            else
                SX = ( Points[4] - Points[0])/(Points[2] - Points[0] );
        }
        else
            SX = 1.;
        if( SizeType & SIZE_VERT ) {
            if( fabsf(Points[3] - Points[1]) < EPSILON )
                SY = 1.;
            else
                SY = ( Points[5] - Points[1])/(Points[3] - Points[1] );
        }
        else
            SY = 1.;
        if( SizeType & SIZE_PROP ) {
            if( fabsf(Points[2] - Points[0]) < EPSILON )
                SX = 1.;
            else
                SX = ( Points[4] - Points[0])/(Points[2] - Points[0] );
            if( fabsf(Points[3] - Points[1]) < EPSILON )
                SY = 1.;
            else
                SY = ( Points[5] - Points[1])/(Points[3] - Points[1] );
            SignX = FSIGN(SX);  SignY = FSIGN(SY);
            if( fabsf(SX) < fabsf(SY) ) SX = SignX*SignY*SY;
            else                        SY = SignX*SignY*SX;
        }
        CX = Points[0]; CY = Points[1];
    }

    PushUndo();

    UnSelect( 0 );
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        SizeOne( Curr->SL_Object, CX, CY, SX, SY, 1, 1 );
    }

    Repair();
}


void DoTextToObj( void )
{
    SelectList
        Sel;
    ObjectList
        Curr;

    PushUndo();
    UnSelect( 0 );

    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        Curr = Sel->SL_Object;
        Sel->SL_Object = 0;
        CvtToPaths( Curr );
    }
    UnSelect( 1 );
}

static void SkewHandler( int VP )
{
    float
        CX, CY,
        TX, TY;
    SelectList
        Curr;

    if( FastEdit ) {
        InverseVid();   SetLinePat( 0xF0F0 );
        vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
        Color0();
        SetLinePat( 0xFFFF );
    }

    CX = (AnchX1+AnchX2) / 2;
    CY = (AnchY1+AnchY2) / 2;

    if( CY != Points[1] )
        TX = (Points[2] - Points[0])/(Points[1]-CY);
    else
        TX = 0.;
    if( CX != Points[0] )
        TY = (Points[3] - Points[1])/(Points[0]-CX);
    else
        TY = 0.;

    PushUndo();

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        SkewOne( Curr->SL_Object, CX, CY, TX, TY, 1, 1 );
    }
    Repair();

    if( !StickyTools ) {
        PopGadget();
    }
}

static void MirrorHandler( int VP )
{
    SelectList
        Curr;

    if( FastEdit ) {
        InverseVid();   SetLinePat( 0xF0F0 );
        vp_box(Proj->Paper, AnchX1, AnchY1, AnchX2, AnchY2, 0 );
        Color0();
        SetLinePat( 0xFFFF );
    }

    PushUndo();

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        MirrorOne( Curr->SL_Object, Points[0], Points[1],
                        Points[2], Points[3], 1, 1 );
    }
    Repair();

    if( !StickyTools ) {
        PopGadget();
    }
}

/*** EOF command.c ***/
