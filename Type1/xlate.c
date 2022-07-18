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
/* Type 1 font support */
#include "type1.h"
#include "ofnt.h"

#define STATPATH        4000
static float
    TPoints[2*STATPATH+2];
static int
    CurrChar,
    NumPath;
static int
    NumPath, LastInd;
static float
    *FontMat;

void PV_Error( char *s )
{
    Error( s, "" );
}


static void Transform( float *X, float *Y, float Mat[6] )
{
    float
        TX, TY;

    TX = *X * Mat[0] + *Y * Mat[2] + Mat[4];
    TY = *X * Mat[1] + *Y * Mat[3] + Mat[5];
    *X = TX;    *Y = TY;
}


void PV_EndFont( Font *WhichFont, int OK )
{
    int
        n;

    if( !OK ) {
        for( n = 0; n < 224; n++ ) {
            if( WhichFont->Data[n].Points ) {
                nfree( WhichFont->Data[n].Points );
                WhichFont->Data[n].Points = 0;
            }
            WhichFont->Data[n].NumPoints = 0;
        }
    }

    WhichFont->Desc.FontWidth = 0.5;
    WhichFont->Desc.FontTop = 0.75;
    WhichFont->Desc.FontBot = -0.25;
}


void PV_BeginFont( Font *WhichFont, char *Name )
{
    int
        i;

    (void)strncpy( WhichFont->Desc.FontName, Name, 255 );
    WhichFont->Desc.FontName[255] = 0;

    for( i = 0; i < 224; i++ ) {
        WhichFont->Data[i].NumPoints = 0;
        WhichFont->Data[i].Width = 0.;
        WhichFont->Data[i].Points = 0;
    }

    FontMat = FontMatrix;
    Transform( FontBBox, FontBBox+1, FontMat );
    Transform( FontBBox+2, FontBBox+3, FontMat );

    FontBBox[2] -= FontBBox[0];
    if( FontBBox[2] < 0 ) FontBBox[2] = -FontBBox[2];

    WhichFont->Desc.FontTop = (FontBBox[3]);
    WhichFont->Desc.FontBot = (FontBBox[1]);
    WhichFont->Desc.FontWidth = (FontBBox[2]);
}


void PV_BeginChar( Font *WhichFont, int WhichChar )
{
    CurrChar = WhichChar - ' ';
    if( CurrChar < 0 )  return;

    WhichFont->Data[CurrChar].NumPoints = 0;
    NumPath = LastInd = 0;
}


void PV_CharSize( Font *WhichFont, double X, double Y )
{
    float
        FX, FY;

    if( CurrChar < 0 )  return;

    FX = X; FY = Y;
    Transform( &FX, &FY, FontMat );
    WhichFont->Data[CurrChar].Width = (FX);
}


void PV_CharMoveTo( double X, double Y )
{
    if( CurrChar < 0 )  return;

    if( NumPath == 0 ) {
        TPoints[0] = X; TPoints[1] = Y;
        Transform( TPoints+0, TPoints+1, FontMat );
        NumPath = 1;
    }
    else if( NumPath < (STATPATH-3) ) {
        ((long *)TPoints)[2*NumPath] = OFNT_IND;
        ((long *)TPoints)[2*NumPath+1] = IND_MOVETO;
        TPoints[2*NumPath+2] = X;
        TPoints[2*NumPath+3] = Y;
        Transform( TPoints+2*NumPath+2, TPoints+2*NumPath+3, FontMat );
        LastInd = NumPath;
        NumPath += 2;
    }
}


void PV_CharLineTo( double X, double Y )
{
    if( CurrChar < 0 )  return;

    if( NumPath < STATPATH ) {
        TPoints[2*NumPath] = X;
        TPoints[2*NumPath+1] = Y;
        Transform( TPoints+2*NumPath, TPoints+2*NumPath+1, FontMat );
        NumPath++;
    }
}


void PV_CharCurveTo(    double X1, double Y1,
                        double X2, double Y2,
                        double X3, double Y3 )
{
    if( CurrChar < 0 )  return;

    if( NumPath < 3 ) {
        TPoints[2*NumPath  ] = TPoints[2*NumPath-2];
        TPoints[2*NumPath+1] = TPoints[2*NumPath-1];
        ((long *)TPoints)[2*NumPath-2] = OFNT_IND;
        ((long *)TPoints)[2*NumPath-1] = IND_SPLINE;
        LastInd = NumPath;
        NumPath++;
    }
    else if( (NumPath - LastInd) < 3 ) {
        if( NumPath < (STATPATH-2) ) {
            ((long *)TPoints)[2*LastInd+1] |= IND_SPLINE;
        }
    }
    else if( NumPath < (STATPATH-4) ) {
        ((long *)TPoints)[2*NumPath] = OFNT_IND;
        ((long *)TPoints)[2*NumPath+1] = IND_SPLINE;
        TPoints[2*NumPath+2] = TPoints[2*NumPath-2];
        TPoints[2*NumPath+3] = TPoints[2*NumPath-1];
        LastInd = NumPath;
        NumPath += 2;
    }
    if( NumPath >= (STATPATH-2) )       return;

    TPoints[2*NumPath  ] = X1;
    TPoints[2*NumPath+1] = Y1;
    TPoints[2*NumPath+2] = X2;
    TPoints[2*NumPath+3] = Y2;
    TPoints[2*NumPath+4] = X3;
    TPoints[2*NumPath+5] = Y3;
    Transform( TPoints+2*NumPath  , TPoints+2*NumPath+1, FontMat );
    Transform( TPoints+2*NumPath+2, TPoints+2*NumPath+3, FontMat );
    Transform( TPoints+2*NumPath+4, TPoints+2*NumPath+5, FontMat );
    NumPath += 3;
}


void PV_EndChar( Font *WhichFont )
{
    int
        n;
    float
        *Path;

    if( CurrChar < 0 )  return;

    ((long *)TPoints)[2*NumPath] = OFNT_IND;
    ((long *)TPoints)[2*NumPath+1] = IND_FILL;
    NumPath++;

    WhichFont->Data[CurrChar].NumPoints = NumPath;
    Path = nalloc( 2*NumPath*sizeof(float) );
    WhichFont->Data[CurrChar].Points = Path;

    for( n = 0; n < NumPath; n++ ) {
        if( ((long *)TPoints)[2*n] == OFNT_IND ) {
            SET_IND( Path, n );
            SET_FLG( Path, n, ((long *)TPoints)[2*n+1] );
        }
        else {
            Path[2*n  ] = (TPoints[2*n  ]);
            Path[2*n+1] = (TPoints[2*n+1]);
        }
    }
}


/*** EOF xlate.c ***/
