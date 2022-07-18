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
#include "hpgl.h"

        /***************************************************************\
        *                                                               *
        *       NOP - does nothing                                      *
        *                                                               *
        \***************************************************************/

int CmdNOP( void )
{
    return 1;
}


        /***************************************************************\
        *                                                               *
        *       Rectangle Group                                         *
        *                                                               *
        \***************************************************************/

int CmdEA( void )
{
    float
        X, Y;

    if( NumParms != 2 ) return 0;
    if( ParmTypes[0] == PT_INT )        X = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y = ParmVals[1].FVal;
    else                                return 0;

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    /* Edge the rectangle */
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !AddPoint( X, CurrY ) )                 return 0;
    if( !AddPoint( X, Y ) )                     return 0;
    if( !AddPoint( CurrX, Y ) )                 return 0;
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !EmitPoly( Line, NumLine, 0 ) )         return 0;
    NumLine = 0;
    return 1;
}

int CmdER( void )
{
    float
        X, Y;

    if( NumParms != 2 ) return 0;
    if( ParmTypes[0] == PT_INT )        X = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y = ParmVals[1].FVal;
    else                                return 0;

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    /* Edge the rectangle */
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !AddPoint( CurrX+X, CurrY ) )           return 0;
    if( !AddPoint( CurrX+X, CurrY+Y ) )         return 0;
    if( !AddPoint( CurrX, CurrY+Y ) )           return 0;
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !EmitPoly( Line, NumLine, 0 ) )         return 0;
    NumLine = 0;
    return 1;
}

int CmdRA( void )
{
    float
        X, Y;

    if( NumParms != 2 ) return 0;
    if( ParmTypes[0] == PT_INT )        X = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y = ParmVals[1].FVal;
    else                                return 0;

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    /* Edge the rectangle */
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !AddPoint( X, CurrY ) )                 return 0;
    if( !AddPoint( X, Y ) )                     return 0;
    if( !AddPoint( CurrX, Y ) )                 return 0;
    if( !EmitPoly( Line, NumLine, 1 ) )         return 0;
    NumLine = 0;
    return 1;
}

int CmdRR( void )
{
    float
        X, Y;

    if( NumParms != 2 ) return 0;
    if( ParmTypes[0] == PT_INT )        X = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y = ParmVals[1].FVal;
    else                                return 0;

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    /* Edge the rectangle */
    if( !AddPoint( CurrX, CurrY ) )             return 0;
    if( !AddPoint( CurrX+X, CurrY ) )           return 0;
    if( !AddPoint( CurrX+X, CurrY+Y ) )         return 0;
    if( !AddPoint( CurrX, CurrY+Y ) )           return 0;
    if( !EmitPoly( Line, NumLine, 1 ) )         return 0;
    NumLine = 0;
    return 1;
}

        /***************************************************************\
        *                                                               *
        *       Arc Group                                               *
        *                                                               *
        \***************************************************************/

static int DoArc( float CX, float CY, float SweepAngle, float ChordAngle )
{
    float
        Radius,
        InitAngle, Angle,
        TX, TY;

    /* Get chord and sweep angles into normal ranges */
    if( ChordAngle < 0 )        ChordAngle = -ChordAngle;
    while( ChordAngle > 360 )   ChordAngle -= 360;
    while( SweepAngle > 360 )   SweepAngle -= 360;
    while( SweepAngle < -360 )  SweepAngle += 360;

    /* Convert to radians */
    ChordAngle = ChordAngle * M_PI / 180.0;
    SweepAngle = SweepAngle * M_PI / 180.0;

    TX = CurrX - CX;    TY = CurrY - CY;
    Radius = sqrt( TX*TX + TY*TY );
    InitAngle = atan2( TY, TX );

    if( PenState ) {
        if( SweepAngle < 0 ) {
            for( Angle = -ChordAngle; Angle > SweepAngle; Angle -= ChordAngle) {
                TX = CX + Radius * cos(InitAngle+Angle);
                TY = CY + Radius * sin(InitAngle+Angle);
                if( !AddPoint( TX, TY ) )       return 0;
            }
        }
        else {
            for( Angle = ChordAngle; Angle < SweepAngle; Angle += ChordAngle ) {
                TX = CX + Radius * cos(InitAngle+Angle);
                TY = CY + Radius * sin(InitAngle+Angle);
                if( !AddPoint( TX, TY ) )       return 0;
            }
        }
    }

    CurrX = CX + Radius * cos(InitAngle+SweepAngle);
    CurrY = CY + Radius * sin(InitAngle+SweepAngle);

    if( PenState ) {
        return AddPoint( CurrX, CurrY );
    }

    return 1;
}

int CmdAA( void )
{
    float
        ChordAngle = 5,
        SweepAngle,
        CX, CY;

    if( NumParms < 3 )                  return 0;
    if( ParmTypes[0] == PT_INT )        CX = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) CX = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        CY = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) CY = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        SweepAngle = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) SweepAngle = ParmVals[2].FVal;
    else                                return 0;
    if( NumParms > 3 ) {
        if( ParmTypes[3] == PT_INT )            ChordAngle = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     ChordAngle = ParmVals[3].FVal;
        else                                    return 0;
    }
    return DoArc( CX, CY, SweepAngle, ChordAngle );
}


int CmdAR( void )
{
    float
        ChordAngle = 5,
        SweepAngle,
        CX, CY;

    if( NumParms < 3 )                  return 0;
    if( ParmTypes[0] == PT_INT )        CX = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) CX = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        CY = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) CY = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        SweepAngle = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) SweepAngle = ParmVals[2].FVal;
    else                                return 0;
    if( NumParms > 3 ) {
        if( ParmTypes[3] == PT_INT )            ChordAngle = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     ChordAngle = ParmVals[3].FVal;
        else                                    return 0;
    }
    return DoArc( CurrX+CX, CurrX+CY, SweepAngle, ChordAngle );
}

static int DoArcTo( float X2, float Y2, float X3, float Y3, float ChordAngle )
{
    float
        CX, CY,
        StartAngle,
        MidAngle,
        EndAngle,
        SweepAngle,
        R;

    if( (CurrX == X3) && (CurrY == Y3) ) {
        /* Draw a circle whose diameter is (X2,Y2) and (X3,Y3) */
        X3 = CurrX - X2;        Y3 = CurrY - Y2;
        R = sqrt(X3*X3 + Y3*Y3);
        CX = (CurrX + X2) / 2.0;        CY = (CurrY + Y2) / 2.0;
        return DoArc( CX, CY, 360.0, ChordAngle );
    }
    else if( !Circle3( CurrX, CurrY, X2, Y2, X3, Y3, &CX, &CY, &R ) ) {
        /* Linear or point */
        if( !AddPoint( X2, Y2 ) )       return 0;
        CurrX = X3;     CurrY = Y3;
        return AddPoint( CurrX, CurrY );
    }
    else {
        StartAngle = 180.0*atan2( CurrY - CY, CurrX - CX ) / M_PI;
        MidAngle = 180.0*atan2( Y2 - CY, X2 - CX ) / M_PI;
        EndAngle = 180.0*atan2( Y3 - CY, X3 - CX ) / M_PI;

        MidAngle -= StartAngle;
        EndAngle -= StartAngle;

        /* Get all angles from 0 to 360 */
        while( MidAngle < 0.0 )         MidAngle += 360.0;
        while( EndAngle < 0.0 )         EndAngle += 360.0;

        while( MidAngle > 360.0 )       MidAngle -= 360.0;
        while( EndAngle > 360.0 )       EndAngle -= 360.0;

        if( MidAngle < EndAngle ) {
            /* Positive sweep */
            SweepAngle = EndAngle;
        }
        else {
            /* Negative sweep */
            SweepAngle = EndAngle - 360.0;
        }
        return DoArc( CX, CY, SweepAngle, ChordAngle );
    }
}

int CmdAT( void )
{
    float
        X2, Y2,
        X3, Y3,
        ChordAngle = 5.0;

    if( NumParms < 4 )                  return 0;
    if( ParmTypes[0] == PT_INT )        X2 = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X2 = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y2 = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y2 = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        X3 = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) X3 = ParmVals[2].FVal;
    else                                return 0;
    if( ParmTypes[3] == PT_INT )        Y3 = ParmVals[3].IVal;
    else if( ParmTypes[3] == PT_FLOAT ) Y3 = ParmVals[3].FVal;
    else                                return 0;
    if( NumParms > 4 ) {
        if( ParmTypes[4] == PT_INT )            ChordAngle = ParmVals[4].IVal;
        else if( ParmTypes[4] == PT_FLOAT )     ChordAngle = ParmVals[4].FVal;
        else                                    return 0;
    }
    return DoArcTo( X2, Y2, X3, Y3, ChordAngle );
}


int CmdRT( void )
{
    float
        X2, Y2,
        X3, Y3,
        ChordAngle = 5.0;

    if( NumParms < 4 )                  return 0;
    if( ParmTypes[0] == PT_INT )        X2 = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) X2 = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        Y2 = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) Y2 = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        X3 = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) X3 = ParmVals[2].FVal;
    else                                return 0;
    if( ParmTypes[3] == PT_INT )        Y3 = ParmVals[3].IVal;
    else if( ParmTypes[3] == PT_FLOAT ) Y3 = ParmVals[3].FVal;
    else                                return 0;
    if( NumParms > 4 ) {
        if( ParmTypes[4] == PT_INT )            ChordAngle = ParmVals[4].IVal;
        else if( ParmTypes[4] == PT_FLOAT )     ChordAngle = ParmVals[4].FVal;
        else                                    return 0;
    }
    return DoArcTo( CurrX+X2, CurrY+Y2, CurrX+X3, CurrY+Y3, ChordAngle );
}


int CmdCI( void )
{
    float
        CX, CY, R, ChordAngle = 5;

    /* Emit previous poly */
    if( !PolyMode && NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    if( NumParms < 1 )  return 0;
    if( ParmTypes[0] == PT_INT )        R = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) R = ParmVals[0].FVal;
    else                                return 0;
    if( NumParms > 1 ) {
        if( ParmTypes[1] == PT_INT )            ChordAngle = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     ChordAngle = ParmVals[1].FVal;
        else                                    return 0;
    }

    CX = CurrX;         CY = CurrY;     CurrX += R;

    /* Put the pen down */
    PenState = 1;
    if( !AddPoint( CurrX, CurrY ) )     return 0;
    return DoArc( CX, CY, 360.0, ChordAngle );
}

int CmdEW( void )
{
    float
        ChordAngle = 5,
        StartAngle,
        SweepAngle,
        Radius,
        CX, CY;

    if( NumParms < 3 )                  return 0;
    if( ParmTypes[0] == PT_INT )        Radius = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) Radius = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        StartAngle = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) StartAngle = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        SweepAngle = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) SweepAngle = ParmVals[2].FVal;
    else                                return 0;
    if( NumParms > 3 ) {
        if( ParmTypes[3] == PT_INT )            ChordAngle = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     ChordAngle = ParmVals[3].FVal;
        else                                    return 0;
    }

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    CX = CurrX; CY = CurrY;
    StartAngle *= M_PI/180.0;
    CurrX += Radius * cos(StartAngle);
    CurrY += Radius * sin(StartAngle);

    if( !AddPoint( CX, CY ) )                           return 0;
    if( !AddPoint( CurrX, CurrY ) )                     return 0;
    if( !DoArc( CX, CY, SweepAngle, ChordAngle ) )      return 0;
    if( !AddPoint( CX, CY ) )                           return 0;
    if( !EmitPoly( Line, NumLine, 0 ) )                 return 0;
    NumLine = 0;
    CurrX = CX; CurrY = CY;
    return 1;
}

int CmdWG( void )
{
    float
        ChordAngle = 5,
        StartAngle,
        SweepAngle,
        Radius,
        CX, CY;

    if( NumParms < 3 )                  return 0;
    if( ParmTypes[0] == PT_INT )        Radius = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) Radius = ParmVals[0].FVal;
    else                                return 0;
    if( ParmTypes[1] == PT_INT )        StartAngle = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) StartAngle = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        SweepAngle = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) SweepAngle = ParmVals[2].FVal;
    else                                return 0;
    if( NumParms > 3 ) {
        if( ParmTypes[3] == PT_INT )            ChordAngle = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     ChordAngle = ParmVals[3].FVal;
        else                                    return 0;
    }

    /* Emit previous poly */
    if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    CX = CurrX; CY = CurrY;
    StartAngle *= M_PI/180.0;
    CurrX += Radius * cos(StartAngle);
    CurrY += Radius * sin(StartAngle);

    if( !AddPoint( CX, CY ) )                           return 0;
    if( !AddPoint( CurrX, CurrY ) )                     return 0;
    if( !DoArc( CX, CY, SweepAngle, ChordAngle ) )      return 0;
    if( !EmitPoly( Line, NumLine, 1 ) )                 return 0;
    NumLine = 0;
    CurrX = CX; CurrY = CY;
    return 1;
}


        /***************************************************************\
        *                                                               *
        *       Tick Group (eeww)                                       *
        *               Yet TBD                                         *
        *                                                               *
        \***************************************************************/

int CmdXT( void )
{
    return 1;
}

int CmdYT( void )
{
    return 1;
}

int CmdTL( void )
{
    return 1;
}

int CmdPT( void )
{
    return 1;
}

        /***************************************************************\
        *                                                               *
        *       Definition Group                                        *
        *                                                               *
        \***************************************************************/

int CmdPC( void )
{
    int
        Num,
        ir, ig, ib;
    float
        r, g, b;

    if( NumParms != 4 )                 return 0;
    if( ParmTypes[0] != PT_INT )        return 0;
    Num = ParmVals[0].IVal;
    if( ParmTypes[1] == PT_INT )        r = ParmVals[1].IVal;
    else if( ParmTypes[1] == PT_FLOAT ) r = ParmVals[1].FVal;
    else                                return 0;
    if( ParmTypes[2] == PT_INT )        g = ParmVals[2].IVal;
    else if( ParmTypes[2] == PT_FLOAT ) g = ParmVals[2].FVal;
    else                                return 0;
    if( ParmTypes[3] == PT_INT )        b = ParmVals[3].IVal;
    else if( ParmTypes[3] == PT_FLOAT ) b = ParmVals[3].FVal;
    else                                return 0;

    ir = 255.0 * r / 100.0 + 0.5;
    ig = 255.0 * g / 100.0 + 0.5;
    ib = 255.0 * b / 100.0 + 0.5;
    PenMap[Num] = AddColor( ir, ig, ib );
    return 1;
}


int CmdSI( void )
{
    TextWidth = 0.5;
    TextHeight = 1.0;
    if( NumParms > 1 ) {
        if( ParmTypes[0] == PT_INT )            TextWidth = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     TextWidth = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            TextHeight = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     TextHeight = ParmVals[1].FVal;
        else                                    return 0;
    }
    return 1;
}

int CmdSR( void )
{
    float
        DX, DY, D;

    TextWidth = 0.75;
    TextHeight = 1.5;
    if( NumParms > 1 ) {
        if( ParmTypes[0] == PT_INT )            TextWidth = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     TextWidth = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            TextHeight = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     TextHeight = ParmVals[1].FVal;
        else                                    return 0;
    }
    DX = P1X - P2X;
    DY = P1Y - P2Y;
    D = sqrt( DX*DX + DY*DY ) / 100.0;;
    TextWidth *= D;
    TextHeight *= D;
    return 1;
}

int CmdDI( void )
{
    SinText = 0.0;
    CosText = 1.0;
    if( NumParms > 1 ) {
        if( ParmTypes[0] == PT_INT )            CosText = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     CosText = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            SinText = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     SinText = ParmVals[1].FVal;
        else                                    return 0;
    }
    return 1;
}

int CmdDR( void )
{
    float
        DX, DY;

    SinText = 0.0;
    CosText = 1.0;
    if( NumParms > 1 ) {
        if( ParmTypes[0] == PT_INT )            CosText = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     CosText = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            SinText = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     SinText = ParmVals[1].FVal;
        else                                    return 0;
        /* TBD: This calculation freezes the value.  The HPGL standard */
        /* specifies that changes in P1,P2 affect the relative direction... */
        DX = (P2X - P1X) /100.0;
        DY = (P2Y - P1Y) /100.0;
        CosText *= DX;
        SinText *= DY;
    }
    return 1;
}

int CmdCF( void )
{
    TextFill = 0;
    TextBorder = -1;
    if( NumParms < 1 )                  return 0;
    if( ParmTypes[0] != PT_INT )        return 0;
    TextFill = ParmVals[0].IVal;
    if( NumParms > 1 ) {
        if( ParmTypes[1] != PT_INT )    return 0;
        TextBorder = ParmVals[1].IVal;
    }
    return 1;
}

int CmdIN( void )
{
    int
        i;

    if( PolyMode ) {
        NumLine = 0;
        NumPoly = 0;
        PolyMode = 0;
    }
    else if( NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }
    PenState = 0;
    CurrX = CurrY = 0;
    Rotate = 0;
    P1X = PaperX1;      P1Y = PaperY1;
    P2X = PaperX2;      P2Y = PaperY2;
    for( i = 0; i < 256; i++ ) {
        PenWeights[i] = 1;
    }
    return 1;
}

int CmdDF( void )
{
    int
        i;

    if( PolyMode ) {
        NumLine = 0;
        NumPoly = 0;
        PolyMode = 0;
    }
    RelMode = 0;
    ScaleMode = 0;
    FillType = 1;
    LineType = 256;
    LineJoin = 1;
    TextFill = 0;
    TextBorder = -1;
    SymbolMode = 0;
    for( i = 0; i < 256; i++ ) {
        CharClass[i] &= ~C_ETX;
    }
    CharClass[3] |= C_ETX;
    SinText = 0.0;
    CosText = 1.0;
    TextWidth = 0.5;
    TextHeight = 1.0;
    P1X = PaperX1;      P1Y = PaperY1;
    P2X = PaperX2;      P2Y = PaperY2;
    return 1;
}


int CmdPB( void )
{
    /* TBD */
    return 1;
}


int CmdSM( void )
{
    int
        ch;

    SymbolMode = 0;
    ch = getc( InFile );
    if( ch > 32 && (ch != ';') ) {
        SymbolMode = ch;
    }
    return 1;
}


int CmdRO( void )
{
    Rotate = 0;
    if( NumParms ) {
        if( ParmTypes[0] == PT_INT )            Rotate = ParmVals[0].IVal;
        else                                    return 0;
    }
    Rotate = 90 * ((Rotate + 45) / 90);
    while( Rotate < 0 )         Rotate += 360;
    while( Rotate >= 360 )      Rotate -= 360;
    return 1;
}

int CmdSC( void )
{
    if( NumParms < 4 ) {
        ScaleMode = 0;
    }
    else if( NumParms == 4 ) {
        ScaleMode = 1;
        if( ParmTypes[0] == PT_INT )            UX1 = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     UX1 = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            UX2 = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     UX2 = ParmVals[1].FVal;
        else                                    return 0;
        if( ParmTypes[2] == PT_INT )            UY1 = ParmVals[2].IVal;
        else if( ParmTypes[2] == PT_FLOAT )     UY1 = ParmVals[2].FVal;
        else                                    return 0;
        if( ParmTypes[3] == PT_INT )            UY2 = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     UY2 = ParmVals[3].FVal;
        else                                    return 0;
    }

    return 1;
}

int CmdIP( void )
{
    if( NumParms >= 4 ) {
        NumParms -= 2;
        if( ParmTypes[2] == PT_INT )            P2X = ParmVals[2].IVal;
        else if( ParmTypes[2] == PT_FLOAT )     P2X = ParmVals[2].FVal;
        else                                    return 0;
        if( ParmTypes[3] == PT_INT )            P2Y = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     P2Y = ParmVals[3].FVal;
        else                                    return 0;
    }
    if( NumParms >= 2 ) {
        if( ParmTypes[0] == PT_INT )            P1X = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     P1X = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            P1Y = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     P1Y = ParmVals[1].FVal;
        else                                    return 0;
    }
    if( NumParms < 2 ) {
        P1X = PaperX1;  P1Y = PaperY1;
        P2X = PaperX2;  P2Y = PaperY2;
    }

    return 1;
}

int CmdIR( void )
{
    float
        DX, DY;

    if( NumParms >= 4 ) {
        NumParms -= 2;
        if( ParmTypes[2] == PT_INT )            P2X = ParmVals[2].IVal;
        else if( ParmTypes[2] == PT_FLOAT )     P2X = ParmVals[2].FVal;
        else                                    return 0;
        if( ParmTypes[3] == PT_INT )            P2Y = ParmVals[3].IVal;
        else if( ParmTypes[3] == PT_FLOAT )     P2Y = ParmVals[3].FVal;
        else                                    return 0;
    }
    if( NumParms >= 2 ) {
        if( ParmTypes[0] == PT_INT )            P1X = ParmVals[0].IVal;
        else if( ParmTypes[0] == PT_FLOAT )     P1X = ParmVals[0].FVal;
        else                                    return 0;
        if( ParmTypes[1] == PT_INT )            P1Y = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     P1Y = ParmVals[1].FVal;
        else                                    return 0;
    }
    if( NumParms < 2 ) {
        P1X = P1Y = 0;
        P2X = 100.0;
        P2Y = 100.0;
    }

    DX = (PaperX2 - PaperX1) / 100.0;
    DY = (PaperY2 - PaperY1) / 100.0;
    P1X *= DX;  P1Y *= DY;
    P2X *= DX;  P2Y *= DY;

    return 1;
}


int CmdIW( void )
{
    /* TBD */
    return 1;
}


int CmdDT( void )
{
    int
        i, n, ch;

    ch = getc( InFile );
    if( ch == EOF ) {
        return 0;
    }
    else if( (ch == ';') || (ch == '\n') ) {
        n = 3;
    }
    else if( (ch == 0) || (ch == 5) || (ch == 27) ) {
        n = 0;
    }
    else {
        n = ch;
        ch = getc( InFile );
    }
    if( n ) {
        for( i = 0; i < 256; i++ ) {
            CharClass[i] &= ~C_ETX;
        }
        CharClass[n] |= C_ETX;
    }

    while( (ch != EOF) && !(CharClass[ch] & (C_TRM|C_ALF|C_SPC)) ) {
        ch = getc( InFile );
    }
    return 1;
}


int CmdLA( void )
{
    int
        i;

    LineJoin = 1;
    for( i = 0; i < NumParms; i += 2 ) {
        if( ParmTypes[i] != PT_INT )    return 0;
        if( ParmVals[i].IVal != 2 )     continue;
        if( ParmTypes[i+1] != PT_INT )  return 0;
        LineJoin = ParmVals[i+1].IVal;
    }
    return 1;
}


int CmdLT( void )
{
    LineType = 256;
    if( NumParms ) {
        if( ParmTypes[0] != PT_INT )    return 0;
        LineType = ParmVals[0].IVal;
    }
    return 1;
}


int CmdPW( void )
{
    int
        i;

    if( !NumParms ) {
        for( i = 0; i < 256; i++ ) {
            PenWeights[i] = 1.0;
        }
        return 1;
    }
    if( NumParms != 2 ) return 0;
    if( ParmTypes[1] != PT_INT )                return 0;
    i = ParmVals[1].IVal;
    if( ParmTypes[0] == PT_INT )        PenWeights[i] = ParmVals[0].IVal;
    else if( ParmTypes[0] == PT_FLOAT ) PenWeights[i] = ParmVals[0].FVal;
    else                                return 0;

    /* TBD: Check pen thickness mode and scale it? */
    return 1;
}

int CmdFT( void )
{

    if( NumParms < 1 ) {
        FillType = 1;
        return 0;
    }

    if( ParmTypes[0] != PT_INT )        return 0;
    FillType = ParmVals[0].IVal;
    FillSpace = FillAngle = 0;
    if( NumParms > 1 ) {
        if( ParmTypes[1] == PT_INT )            FillSpace = ParmVals[1].IVal;
        else if( ParmTypes[1] == PT_FLOAT )     FillSpace = ParmVals[1].IVal;
        else                                    return 0;
    }
    if( NumParms > 2 ) {
        if( ParmTypes[2] == PT_INT )            FillAngle = ParmVals[2].IVal;
        else if( ParmTypes[2] == PT_FLOAT )     FillAngle = ParmVals[2].IVal;
        else                                    return 0;
    }
    while( FillAngle < 0.0 )    FillAngle += 360.0;
    while( FillAngle >= 360.0 ) FillAngle -= 360.0;
    return 1;
}

        /***************************************************************\
        *                                                               *
        *       Label Group                                             *
        *                                                               *
        \***************************************************************/

int CmdBL( void )
{
    int
        ch;

    /* Eat argument */
    do {
        ch = getc( InFile );
    } while( (ch != EOF) && !(CharClass[ch] & C_ETX) );
    return 1;
}

int CmdLB( void )
{
    int
        ch;
    char
        *s;
    static char
        Buff[256];

    /* Eat argument */
    s = Buff;
    do {
        ch = getc( InFile );
        if( (s - Buff) < 255 ) {
            *s++ = ch;
        }
    } while( (ch != EOF) && !(CharClass[ch] & C_ETX) );
    *--s = 0;
    return EmitLabel( Buff );
}


        /***************************************************************\
        *                                                               *
        *       Pen Group                                               *
        *                                                               *
        \***************************************************************/

int CmdPU( void )
{
    int
        i;
    float
        X, Y;
    char
        Buff[2];

    /* Emit previous poly */
    if( !PolyMode && NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    PenState = 0;
    Buff[0] = SymbolMode;
    Buff[1] = 0;
    NumParms = (NumParms+1) & ~1;       /* Round to even # */
    for( i = 0; i < NumParms; i += 2 ) {
        if( ParmTypes[i] == PT_INT )            X = ParmVals[i].IVal;
        else if( ParmTypes[i] == PT_FLOAT )     X = ParmVals[i].FVal;
        else                                    return 0;
        if( ParmTypes[i+1] == PT_INT )          Y = ParmVals[i+1].IVal;
        else if( ParmTypes[i+1] == PT_FLOAT )   Y = ParmVals[i+1].FVal;
        else                                    return 0;
        if( RelMode ) {
            CurrX += X; CurrY += Y;
        }
        else {
            CurrX = X;  CurrY = Y;
        }
        if( PolyMode ) {
            if( !AddPoint( CurrX, CurrY ) )     return 0;
        }
        else if( SymbolMode ) {
            if( !EmitLabel( Buff ) )    return 0;
        }
    }
    return 1;
}

int CmdPD( void )
{
    int
        i;
    float
        X, Y;
    char
        Buff[2];

    PenState = 1;
    Buff[0] = SymbolMode;
    Buff[1] = 0;
    NumParms = (NumParms+1) & ~1;       /* Round to even # */
    if( !AddPoint( CurrX, CurrY ) )     return 0;
    for( i = 0; i < NumParms; i += 2 ) {
        if( ParmTypes[i] == PT_INT )            X = ParmVals[i].IVal;
        else if( ParmTypes[i] == PT_FLOAT )     X = ParmVals[i].FVal;
        else                                    return 0;
        if( ParmTypes[i+1] == PT_INT )          Y = ParmVals[i+1].IVal;
        else if( ParmTypes[i+1] == PT_FLOAT )   Y = ParmVals[i+1].FVal;
        else                                    return 0;
        if( RelMode ) {
            CurrX += X; CurrY += Y;
        }
        else {
            CurrX = X;  CurrY = Y;
        }
        if( SymbolMode ) {
            if( !EmitLabel( Buff ) )    return 0;
        }
        if( !AddPoint( CurrX, CurrY ) ) return 0;
    }
    return 1;
}

int CmdPA( void )
{
    int
        i;
    float
        X, Y;
    char
        Buff[2];

    RelMode = 0;
    Buff[0] = SymbolMode;
    Buff[1] = 0;
    NumParms = (NumParms+1) & ~1;       /* Round to even # */
    for( i = 0; i < NumParms; i += 2 ) {
        if( ParmTypes[i] == PT_INT )            X = ParmVals[i].IVal;
        else if( ParmTypes[i] == PT_FLOAT )     X = ParmVals[i].FVal;
        else                                    return 0;
        if( ParmTypes[i+1] == PT_INT )          Y = ParmVals[i+1].IVal;
        else if( ParmTypes[i+1] == PT_FLOAT )   Y = ParmVals[i+1].FVal;
        else                                    return 0;
        CurrX = X;      CurrY = Y;
        if( PenState || PolyMode ) {
            if( !AddPoint( CurrX, CurrY ) )     return 0;
        }
        if( SymbolMode && !PolyMode ) {
            if( !EmitLabel( Buff ) )            return 0;
        }
    }
    return 1;
}

static int GetIVal( int base )
{
    int
        ch,
        Mul;
    unsigned
        Res;

    Mul = 1;
    Res = 0;
    do {
        ch = getc( InFile );
        if( ch == EOF ) {
            /* TBD */
            return -2147483647;
        }
        if( ch < (base+63) ) {
            Res += Mul*(ch - 63);
            Mul *= base;
        }
    } while( ch < (base+63) );

    if( base == 32 )    Res += Mul*(ch - 95);
    else                Res += Mul*(ch - 191);

    if( Res & 1 ) {
        /* Negative number */
        return -(int)(Res>>1);
    }
    else {
        /* Positive number */
        return Res>>1;
    }
}

static float GetFVal( int fracsize, int base )
{
    int
        Res;

    Res = GetIVal( base );
    if( fracsize < 0 ) {
        return Res * (double)(1<<fracsize);
    }
    else {
        return Res / (double)(1<<fracsize);
    }
}

int CmdPE( void )
{
    int
        fracsize = 0,
        base = 64,
        absolute = 0,
        ch;
    float
        X, Y;
    char
        Buff[2];

    /* Emit previous poly */
    if( !PolyMode && NumLine ) {
        if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
        NumLine = 0;
    }

    Buff[0] = SymbolMode;
    Buff[1] = 0;

    if( PenState ) {
        /* Begin at the current point */
        if( !AddPoint( CurrX, CurrY ) )         return 0;
    }

    do {
        ch = getc( InFile );
        switch( ch ) {
        case ':' :      /* Select pen */
        case ':' | 0x80 :
            if( PolyMode )      break;
            if( NumLine ) {
                if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
                NumLine = 0;
            }
            CurrPen = GetIVal( base );
            break;
        case '<' :      /* Pen up */
        case '<' | 0x80 :
            if( !PolyMode && NumLine ) {
                if( !EmitPoly( Line, NumLine, 0 ) )     return 0;
                NumLine = 0;
            }
            PenState = 0;
            break;
        case '>' :      /* Fractional data size */
        case '>' | 0x80 :
            fracsize = GetIVal( base );
            break;
        case '=' :      /* Next point is absolute */
        case '=' | 0x80 :
            absolute = 1;
            break;
        case '7' :      /* 7-bit mode */
        case '7' | 0x80 :
            base = 32;
            break;
        case ';' :
        case EOF :
            break;
        default :
            /* Coordinate */
            (void)ungetc( ch, InFile );
            X = GetFVal( fracsize, base );
            Y = GetFVal( fracsize, base );
            if( absolute ) {
                absolute = 0;
                CurrX = X; CurrY = Y;
            }
            else {
                CurrX += X; CurrY += Y;
            }
            if( !AddPoint( CurrX, CurrY ) )     return 0;
            if( SymbolMode && !PolyMode ) {
                if( !EmitLabel( Buff ) )                return 0;
            }
            break;
        }
    } while( (ch != ';') && (ch != EOF) );
    return 1;
}

int CmdPR( void )
{
    int
        i;
    float
        X, Y;
    char
        Buff[2];

    Buff[0] = SymbolMode;
    Buff[1] = 0;

    RelMode = 1;
    NumParms = (NumParms+1) & ~1;       /* Round to even # */
    for( i = 0; i < NumParms; i += 2 ) {
        if( ParmTypes[i] == PT_INT )            X = ParmVals[i].IVal;
        else if( ParmTypes[i] == PT_FLOAT )     X = ParmVals[i].FVal;
        else                                    return 0;
        if( ParmTypes[i+1] == PT_INT )          Y = ParmVals[i+1].IVal;
        else if( ParmTypes[i+1] == PT_FLOAT )   Y = ParmVals[i+1].FVal;
        else                                    return 0;
        CurrX += X;     CurrY += Y;
        if( PenState || PolyMode ) {
            if( !AddPoint( CurrX, CurrY ) )     return 0;
        }
        if( SymbolMode && !PolyMode ) {
            if( !EmitLabel( Buff ) )            return 0;
        }
    }
    return 1;
}

int CmdSP( void )
{
    /* Can't SP in polygon mode */
    if( PolyMode )      return 1;
    if( NumParms ) {
        if( ParmTypes[0] != PT_INT )    return 0;
        CurrPen = ParmVals[0].IVal;
    }
    else {
        CurrPen = 1;
    }
    return 1;
}

        /***************************************************************\
        *                                                               *
        *       Polygon Group                                           *
        *                                                               *
        \***************************************************************/

int CmdPM( void )
{
    int
        n;
    float
        *t;

    if( !NumParms )     return 1;
    if( ParmTypes[0] != PT_INT )        return 1;
    n = ParmVals[0].IVal;
    switch( n ) {
    case 0 :
        if( NumLine ) {
            if( !EmitPoly( Line, NumLine, 0 ) ) return 0;
            NumLine = 0;
        }
        /* Clear out Poly buffer */
        NumPoly = 0;
        PolyMode = 1;
        break;
    case 1 :
        if( !AddMoveto() )              return 0;
        PolyMode = 1;
        break;
    case 2 :
        /* Swap Line buffer into Poly */
        n = MaxPoly; MaxPoly = MaxLine; MaxLine = n;
        t = Poly; Poly = Line; Line = t;
        NumPoly = NumLine;
        NumLine = 0;
        PolyMode = 0;
    }
    return 1;
}

int CmdEP( void )
{
    /* Can't EP in poly mode */
    if( PolyMode )      return 1;
    if( NumPoly ) {
        if( !EmitPoly( Poly, NumPoly, 0 ) )     return 0;
    }
    return 1;
}

int CmdFP( void )
{
    /* Can't FP in poly mode */
    if( PolyMode )      return 1;
    if( NumPoly ) {
        if( !EmitPoly( Poly, NumPoly, 1 ) )     return 0;
    }
    return 1;
}

/*** EOF interp.c ***/
