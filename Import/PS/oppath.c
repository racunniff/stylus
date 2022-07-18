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

/*** Path construction ***/

int OpPathBBox( int Op )
{
    int
        i, e;
    float
        xmin, ymin,
        xmax, ymax,
        Points[8];

    if( !CurrState.NumPath )    return -E_NOCURRENTPOINT;
    if( !CurrState.ICTM_Valid ) return -E_UNDEFINED;

    /* Find bounding box in device coordinates */
    xmin = ymin = 1e37;
    xmax = ymax = -1e37;
    for( i = 0; i < CurrState.NumPath; i++ ) {
        if( CurrState.Path[2*i] < xmin )        xmin = CurrState.Path[2*i];
        if( CurrState.Path[2*i] > xmax )        xmax = CurrState.Path[2*i];
        if( CurrState.Path[2*i+1] < ymin )      ymin = CurrState.Path[2*i+1];
        if( CurrState.Path[2*i+1] > ymax )      ymax = CurrState.Path[2*i+1];
    }

    /* Fill out the rectangle */
    Points[0] = xmin;   Points[1] = ymin;
    Points[2] = xmin;   Points[3] = ymax;
    Points[4] = xmax;   Points[5] = ymax;
    Points[6] = xmax;   Points[7] = ymin;

    /* Transform into user coordinates */
    for( i = 0; i < 4; i++ ) {
        Transform( Points + 2*i, Points + 2*i + 1, CurrState.ICTM );
    }

    /* Find user-coordinate bounding box of device coordinate bounding box */
    xmin = ymin = 1e37;
    xmax = ymax = -1e37;
    for( i = 0; i < 4; i++ ) {
        if( Points[2*i] < xmin )        xmin = Points[2*i];
        if( Points[2*i] > xmax )        xmax = Points[2*i];
        if( Points[2*i+1] < ymin )      ymin = Points[2*i+1];
        if( Points[2*i+1] > ymax )      ymax = Points[2*i+1];
    }

    /* Push the result */
    e = Push( FloatVar( xmin ) );
    if( e < 0 ) return e;

    e = Push( FloatVar( ymin ) );
    if( e < 0 ) return e;

    e = Push( FloatVar( xmax ) );
    if( e < 0 ) return e;

    e = Push( FloatVar( ymax ) );
    if( e < 0 ) return e;

    /* All done! */
    return 0;
}


int OpNewPath( int Op )
{
    CurrState.Path += 2*CurrState.PathBot;
    CurrState.Indicators += CurrState.PathBot;
    CurrState.MaxPath -= CurrState.PathBot;
    CurrState.PathBot = 0;
    CurrState.NumPath = 0;
    if( (Op != OP_FILL) && (Op != OP_EOFILL) )  CurrState.PathMod = 1;
    return 0;
}


/*ARGSUSED*/
int OpCurrPoint( int Op )
{
    Var
        VX, VY;
    float
        CX, CY;
    int
        e;

    if( !CurrState.NumPath )    return -E_NOCURRENTPOINT;
    if( !CurrState.ICTM_Valid ) return -E_UNDEFINED;

    CX = CurrState.X;   CY = CurrState.Y;
    Transform( &CX, &CY, CurrState.ICTM );
    VX = FloatVar( CX );
    VY = FloatVar( CY );

    e = Push( VX );
    if( e < 0 ) return e;
    return Push( VY );
}


int OpMoveTo( int Op )
{
    Var
        OpX, OpY;
    float
        CX, CY;
    int
        n;

    if( CurrState.NumPath >= CurrState.MaxPath ) {
        return -E_LIMITCHECK;
    }

    n = CurrState.NumPath;

    OpY = OpStack[--OpStackSize];
    OpX = OpStack[--OpStackSize];
    if( !IS_NUMERIC(OpX.Type) || !IS_NUMERIC(OpY.Type) ) {
        return -E_TYPECHECK;
    }

    if( OpX.Type == TY_INT )    OpX.Val.FloatVal = OpX.Val.IntVal;
    if( OpY.Type == TY_INT )    OpY.Val.FloatVal = OpY.Val.IntVal;

    switch( Op ) {
    case OP_MOVETO :
        if( (n > 0) && (CurrState.Indicators[n-1] == P_MOVETO) ) {
            n--;        /* Replace this moveto with current moveto */
        }
        else {
            CurrState.Indicators[n] = P_MOVETO;
        }
        break;
    case OP_RMOVETO :
        if( n == 0 )    return -E_NOCURRENTPOINT;
        if( !CurrState.ICTM_Valid )     return -E_UNDEFINED;

        if( CurrState.Indicators[n-1] == P_MOVETO ) {
            n--;
        }
        else {
            CurrState.Indicators[n] = P_MOVETO;
        }

        CX = CurrState.X;       CY = CurrState.Y;
        Transform( &CX, &CY, CurrState.ICTM );
        OpX.Val.FloatVal += CX;
        OpY.Val.FloatVal += CY;
        break;
    case OP_RLINETO :
        if( !CurrState.ICTM_Valid )     return -E_UNDEFINED;

        CX = CurrState.X;       CY = CurrState.Y;
        Transform( &CX, &CY, CurrState.ICTM );
        OpX.Val.FloatVal += CX;
        OpY.Val.FloatVal += CY;
        /* FALLTHROUGH */
    case OP_LINETO :
        if( n == 0 )    return -E_NOCURRENTPOINT;
        CurrState.Indicators[n] = P_LINETO;
        break;
    }

    CurrState.Path[2*n  ] = OpX.Val.FloatVal;
    CurrState.Path[2*n+1] = OpY.Val.FloatVal;
    Transform( CurrState.Path + 2*n, CurrState.Path + 2*n+1, CurrState.CTM );

    /* Save the TRANFORMED current point */
    CurrState.X = CurrState.Path[2*n];
    CurrState.Y = CurrState.Path[2*n+1];

    CurrState.NumPath =  n + 1;

    CurrState.PathMod = 1;
    return 0;
}


int OpCurveTo( int Op )
{
    Var
        OpX0, OpY0,
        OpX1, OpY1,
        OpX2, OpY2;
    float
        CX, CY;
    int
        n;

    if( (CurrState.NumPath + 2) >= CurrState.MaxPath ) {
        return -E_LIMITCHECK;
    }
    if( CurrState.NumPath == 0 ) {
        return -E_NOCURRENTPOINT;
    }

    OpY2 = OpStack[--OpStackSize];
    OpX2 = OpStack[--OpStackSize];
    OpY1 = OpStack[--OpStackSize];
    OpX1 = OpStack[--OpStackSize];
    OpY0 = OpStack[--OpStackSize];
    OpX0 = OpStack[--OpStackSize];

    if(         !IS_NUMERIC(OpX0.Type) || !IS_NUMERIC(OpY0.Type) ||
                !IS_NUMERIC(OpX1.Type) || !IS_NUMERIC(OpY1.Type) ||
                !IS_NUMERIC(OpX2.Type) || !IS_NUMERIC(OpY2.Type)        )
    {
        return -E_TYPECHECK;
    }

    if( OpX0.Type == TY_INT )   OpX0.Val.FloatVal = OpX0.Val.IntVal;
    if( OpY0.Type == TY_INT )   OpY0.Val.FloatVal = OpY0.Val.IntVal;
    if( OpX1.Type == TY_INT )   OpX1.Val.FloatVal = OpX1.Val.IntVal;
    if( OpY1.Type == TY_INT )   OpY1.Val.FloatVal = OpY1.Val.IntVal;
    if( OpX2.Type == TY_INT )   OpX2.Val.FloatVal = OpX2.Val.IntVal;
    if( OpY2.Type == TY_INT )   OpY2.Val.FloatVal = OpY2.Val.IntVal;

    if( Op == OP_RCURVETO ) {
        if( !CurrState.ICTM_Valid )     return -E_UNDEFINED;

        CX = CurrState.X;       CY = CurrState.Y;
        Transform( &CX, &CY, CurrState.ICTM );
        OpX2.Val.FloatVal += CX;
        OpY2.Val.FloatVal += CY;
        OpX1.Val.FloatVal += CX;
        OpY1.Val.FloatVal += CY;
        OpX0.Val.FloatVal += CX;
        OpY0.Val.FloatVal += CY;
    }

    n = CurrState.NumPath;
    CurrState.Path[2*n  ] = OpX0.Val.FloatVal;
    CurrState.Path[2*n+1] = OpY0.Val.FloatVal;
    CurrState.Path[2*n+2] = OpX1.Val.FloatVal;
    CurrState.Path[2*n+3] = OpY1.Val.FloatVal;
    CurrState.Path[2*n+4] = OpX2.Val.FloatVal;
    CurrState.Path[2*n+5] =  OpY2.Val.FloatVal;
    Transform( CurrState.Path + 2*n  , CurrState.Path + 2*n+1, CurrState.CTM );
    Transform( CurrState.Path + 2*n+2, CurrState.Path + 2*n+3, CurrState.CTM );
    Transform( CurrState.Path + 2*n+4, CurrState.Path + 2*n+5, CurrState.CTM );
    CurrState.X = CurrState.Path[2*n+4];
    CurrState.Y = CurrState.Path[2*n+5];

    CurrState.Indicators[n  ] = P_CURVETO;
    CurrState.Indicators[n+1] = P_CURVETO;
    CurrState.Indicators[n+2] = P_CURVETO;

    CurrState.NumPath += 3;

    CurrState.PathMod = 1;
    return 0;
}


/*ARGSUSED*/
int OpClosePath( int Op )
{
    int
        i, n;

    if( CurrState.NumPath >= CurrState.MaxPath ) {
        return -E_LIMITCHECK;
    }

    n = CurrState.NumPath;
    if( (n <= 0) || (CurrState.Indicators[n-1] == P_CLOSEPATH) ) {
        /* Empty path or already closed */
        return 0;
    }

    for( i = n - 1; i >= 0; i-- ) {
        if( CurrState.Indicators[i] == P_CLOSEPATH )    break;
    }
    CurrState.Indicators[n] = P_CLOSEPATH;
    CurrState.Path[2*n  ] = CurrState.X = CurrState.Path[2*i+2];
    CurrState.Path[2*n+1] = CurrState.Y = CurrState.Path[2*i+3];

    CurrState.NumPath++;

    CurrState.PathMod = 1;
    return 0;
}


/*** Painting ***/

int OpImage( int Op )
{
    Var
        OpW, OpH, OpB, OpM, OpP, OpP1, OpP2, OpP3;
    int
        NComp, Multi,
        Width, Height, Bits,
        e, Count;

    Multi = 0;
    NComp = 1;

    if( Op == OP_COLORIMAGE ) {
        /* Get the number of componenents */
        OpB = OpStack[--OpStackSize];
        if( OpB.Type != TY_INT )        return -E_TYPECHECK;
        NComp = OpB.Val.IntVal;

        /* Get the Multi flag */
        OpB = OpStack[--OpStackSize];
        if( OpB.Type != TY_BOOL )       return -E_TYPECHECK;
        Multi = OpB.Val.IntVal;

        /* Get the other data sources */
        if( Multi ) {
            switch( NComp ) {
            case 4 :
                if( OpStackSize < 8 )   return -E_STACKUNDERFLOW;
                OpP3 = OpStack[--OpStackSize];
                if( (OpP3.Type != TY_ARRAY) && (OpP3.Type != TY_STRING) ) {
                    return -E_TYPECHECK;
                }
                /* FALLTHROUGH */
            case 3 :
                if( OpStackSize < 7 )   return -E_STACKUNDERFLOW;
                OpP2 = OpStack[--OpStackSize];
                OpP1 = OpStack[--OpStackSize];
                if(     ((OpP2.Type != TY_ARRAY)&&(OpP2.Type != TY_STRING)) ||
                        ((OpP2.Type != TY_ARRAY)&&(OpP2.Type != TY_STRING)) )
                {
                    return -E_TYPECHECK;
                }
                break;
            }
        }
    }

    OpP = OpStack[--OpStackSize];       /* Procedure */
    OpM = OpStack[--OpStackSize];       /* Transformation matrix */
    OpB = OpStack[--OpStackSize];       /* Bits per pixel */
    OpH = OpStack[--OpStackSize];       /* Height */
    OpW = OpStack[--OpStackSize];       /* Width */

    if( (OpP.Type != TY_ARRAY) || (OpP.AccType & ACC_LITERAL) ||
        (OpM.Type != TY_ARRAY) || (OpH.Type != TY_INT) ||
        (OpW.Type != TY_INT) )
    {
        return -E_TYPECHECK;
    }

    e = DestroySeg( OpM.Val.ArrVal );
    if( e < 0 ) return e;

    Width = OpW.Val.IntVal;
    Height = OpH.Val.IntVal;

    switch( Op ) {
    case OP_IMAGE :
    case OP_COLORIMAGE :
        if( OpB.Type != TY_INT )        return -E_TYPECHECK;
        Bits = OpB.Val.IntVal;
        break;
    case OP_IMAGEMASK :
        if( OpB.Type != TY_BOOL )       return -E_TYPECHECK;
        Bits = 1;
        break;
    }

    Width = (Width * Bits + 7) / 8;
    Count = NComp * Width * Height;
    while( Count > 0 ) {
        e = AddRef( OpP.Val.ArrVal );
        if( e < 0 )     return e;

        e = ExecTok( OpP );
        if( e < 0 )     return e;

        if( !OpStackSize )              return -E_STACKUNDERFLOW;
        OpB = OpStack[--OpStackSize];
        if( OpB.Type != TY_STRING )     return -E_TYPECHECK;
        Count -= OpB.NumElems;

        if( Multi && (Count > 0) ) {
            if( (NComp > 2) && (Count > 0) ) {
                e = AddRef( OpP1.Val.ArrVal );
                if( e < 0 )     return e;
                e = ExecTok( OpP1 );
                if( e < 0 )     return e;
                if( !OpStackSize )              return -E_STACKUNDERFLOW;
                OpB = OpStack[--OpStackSize];
                if( OpB.Type != TY_STRING )     return -E_TYPECHECK;
                Count -= OpB.NumElems;

                if( Count > 0 ) {
                    e = AddRef( OpP2.Val.ArrVal );
                    if( e < 0 ) return e;
                    e = ExecTok( OpP2 );
                    if( e < 0 ) return e;
                    if( !OpStackSize )          return -E_STACKUNDERFLOW;
                    OpB = OpStack[--OpStackSize];
                    if( OpB.Type != TY_STRING ) return -E_TYPECHECK;
                    Count -= OpB.NumElems;
                }

                if( (NComp > 3) && (Count > 0) ) {
                    e = AddRef( OpP3.Val.ArrVal );
                    if( e < 0 ) return e;
                    e = ExecTok( OpP3 );
                    if( e < 0 ) return e;
                    if( !OpStackSize )          return -E_STACKUNDERFLOW;
                    OpB = OpStack[--OpStackSize];
                    if( OpB.Type != TY_STRING ) return -E_TYPECHECK;
                    Count -= OpB.NumElems;
                }
            }
        }
    }

    return 0;
}


int OpPaint( int Op )
{
    switch( Op ) {
    case OP_STROKE :
        PV_Stroke();
        break;
    case OP_CLIP :
    case OP_EOCLIP :
        PV_Clip();
        break;
    case OP_FILL :
    case OP_EOFILL :
        PV_Fill();
        break;
    case OP_INITCLIP :
        return 0;
    }

    return OpNewPath( Op );
}


#define RTOD(a)         (180.*(a)/PI)

int OpArc( int Op )
{
    Var
        Arg;
    int
        Rev;
    float
        x0, y0,
        cx, cy, rad,
        x2, y2, ang1, ang2,
        Radius, Dist,
        dx, dy,
        pct0, pct1,
        dist0, dist1,
        xt1, yt1, xt2, yt2,
        ang;

    Rev = 0;
    switch( Op ) {
    case OP_ARCN :
        Rev = 1;
        /* FALLTHROUGH */
    case OP_ARC :
        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        ang2 = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  ang2 = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        ang1 = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  ang1 = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        rad = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  rad = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        cy = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  cy = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        cx = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  cx = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        break;

    case OP_ARCTO :
        if( CurrState.NumPath == 0 )    return -E_NOCURRENTPOINT;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        rad = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  rad = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        y2 = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  y2 = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        x2 = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  x2 = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        cy = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  cy = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        Arg = OpStack[--OpStackSize];
        if( Arg.Type == TY_INT )        cx = Arg.Val.IntVal;
        else if( Arg.Type == TY_REAL )  cx = Arg.Val.FloatVal;
        else                            return -E_TYPECHECK;

        if( !CurrState.ICTM_Valid )     return -E_UNDEFINED;
        x0 = CurrState.X;       y0 = CurrState.Y;
        Transform( &x0, &y0, CurrState.ICTM );

        dx = x0 - cx;   dy = y0 - cy;
        dist0 = sqrt( dx*dx + dy*dy );
        ang1 = atan2( dy, dx );

        dx = x2 - cx;   dy = y2 - cy;
        dist1 = sqrt( dx*dx + dy*dy );
        ang2 = atan2( dy, dx );

        ang = ang1 - ang2;
        if( ang < 0 )   ang += 2*PI;
        if( ang >= 2*PI )       ang -= 2*PI;

        /* Convert to canonical */
        if( ang > PI ) {
            ang -= PI;
            Rev = 1;
        }
        else {
            Rev = 0;
        }

        ang /= 2;

        if( fabs(ang) < 0.00001 ) {
            return -E_UNDEFINEDRESULT;
        }

        Radius = rad / sin(ang);
        Dist = Radius * cos(ang);

        pct0 = (dist0 - Dist) / dist0;
        pct1 = (dist1 - Dist) / dist1;

        xt1 = (1-pct0)*x0+pct0*cx;      yt1 = (1-pct0)*y0+pct0*cy;
        xt2 = (1-pct1)*x2+pct1*cx;      yt2 = (1-pct1)*y2+pct1*cy;

        if( Rev ) {
            ang += ang1;
        }
        else {
            ang += ang2;
        }

        cx += Radius * cos(ang);
        cy += Radius * sin(ang);
        ang1 = RTOD(atan2( yt1 - cy, xt1 - cx ));
        ang2 = RTOD(atan2( yt2 - cy, xt2 - cx ));

        OpStack[OpStackSize++] = FloatVar( xt1 );
        OpStack[OpStackSize++] = FloatVar( yt1 );
        OpStack[OpStackSize++] = FloatVar( xt2 );
        OpStack[OpStackSize++] = FloatVar( yt2 );
        break;
    }

    return DoArc( cx, cy, rad, ang1, ang2, Rev );
}


int OpShowpage( int Op )
{
    PV_Page();
    return 0;
}

/*** EOF oppath.c ***/
