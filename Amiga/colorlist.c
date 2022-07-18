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

/* For now, design for a fixed, 8-point font... */
#define CSIZE   8
#define CWIDTH  16      /* Width of the color patch */

#define LHEIGHT (CSIZE+3)

#define FG_PEN  1       /* Black, foreground color */
#define BG_PEN  0       /* Background color */
#define TS_PEN  2       /* 'Top-shadow', or shine */
#define BS_PEN  1       /* 'Bottom-shadow', or shade */
#define HL_PEN  3       /* Highlight color */

static void DrawColor(  struct RastPort *, int, int,
                        struct ColorList *, int, int, int, int );

void BevelBox( void *Win, int X1, int Y1, int X2, int Y2, int State )
{
    struct RastPort
        *RP;

    RP = ((struct Window *)Win)->RPort;

    SetAPen( RP, State ? BS_PEN : TS_PEN );
    Move( RP, X1, Y2 );         Draw( RP, X1, Y1 );
    Move( RP, X1+1, Y2-1 );     Draw( RP, X1+1, Y1 );   Draw( RP, X2, Y1 );

    SetAPen( RP, State ? TS_PEN : BS_PEN );
    Move( RP, X1+1, Y2 );       Draw( RP, X2-1, Y2 );   Draw( RP, X2-1, Y1+1 );
    Move( RP, X2, Y1 );         Draw( RP, X2, Y2 );
}

void ColorListCB( struct ColorList *CL, int Event, int Which, int X, int Y )
{
    int
        n, m, p;
    struct Window
        *Win;
    struct RastPort
        *RP;

    Win = CL->Win;
    RP = Win->RPort;
    RP->Mask = 255;
    if( Which == CL->Start ) {
        /* Clicked/dragged/released in work area */
        n = (Y - CL->Top - 4) / LHEIGHT;
        m = CL->TopColor + n;
        p = CL->CurrColor;
        if(     (n >= 0) && (n < CL->NumShown) && (m != CL->CurrColor) &&
                (m < CL->NumColors) )
        {
            X = CL->Left + 3;
            Y = CL->Top + 4 + n*LHEIGHT;
            DrawColor( RP, X, Y, CL, m, TS_PEN, HL_PEN, 0 );

            n = CL->CurrColor;
            CL->CurrColor = m;
            m = n;
            n -= CL->TopColor;
            if( (n >= 0) && (n < CL->NumShown) ) {
                Y = CL->Top + 4 + n*LHEIGHT;
                DrawColor( RP, X, Y, CL, m, FG_PEN, BG_PEN, 0 );
            }

        }
        if( (Event & F_CALLBACK) == C_RELEASE ) {
            if( CL->Selected ) {
                (*CL->Selected)( CL, CL->CurrColor );
            }
        }
        else if( (Event & F_CALLBACK) == C_SELECT ) {
            if( CL->Shifted && (Event & (S_LEFT|S_RIGHT|S_CAPS)) ) {
                (*CL->Shifted)( CL, CL->CurrColor );
            }
            if( (p == CL->CurrColor) && CL->Double && (Event & S_DOUBLE) ) {
                (*CL->Double)( CL, CL->CurrColor );
            }
        }
    }
    else {
        /* Modified scroller */
        n = CL->GList[Which].IVal;
        if( (n != CL->TopColor) && (n >= 0) && (n < CL->NumColors) ) {
            /* TBD: ScrollRaster */
            CL->TopColor = n;
            DrawColorList( CL );
        }
    }
    RP->Mask = 3;
}

void InitColorList( struct ColorList *CL )
{
    ReqGadget
        *GL;

    GL = CL->GList;
    CL->Win = GetGadWin( GL );
    GL += CL->Start;
    CL->Left = GL->ALeft;
    CL->Top = GL->ATop;
    CL->Width = GL->AWidth;
    CL->Height = GL->AHeight;
    CL->NumShown = (CL->Height - 6) / LHEIGHT;
    CL->NumChars = (CL->Width - CWIDTH - 12) / CSIZE;

    if( CL->CurrColor >= CL->NumColors ) {
        CL->CurrColor = CL->NumColors - 1;
        if( CL->Selected ) {
            (*CL->Selected)( CL, CL->CurrColor );
        }
    }
    if( CL->TopColor < 0 ) {
        CL->TopColor = 0;
    }
    else if( CL->TopColor > (CL->NumColors - CL->NumShown) ) {
        CL->TopColor = CL->NumColors - CL->NumShown;
        if( CL->TopColor < 0 )  CL->TopColor = 0;
    }

    GL[1].IVal = CL->TopColor;
    GL[1].ISize = CL->NumShown;
    GL[1].PVal = (void *)CL->NumColors;
}

void DrawColorList( struct ColorList *CL )
{
    struct Window
        *Win;
    struct RastPort
        *RP;
    int
        X1, Y1, X2, Y2,
        i, Top, Curr, n;

    Win = (struct Window *)CL->Win;
    RP = Win->RPort;
    X1 = CL->Left;      X2 = X1 + CL->Width - 1;
    Y1 = CL->Top;       Y2 = Y1 + CL->Height - 1;

    /* First, erase old rectangle */
    RP->Mask = 255;
    SetAfPt( RP, 0, 0 );
    SetAPen( RP, BG_PEN );
    SetDrMd( RP, JAM1 );
    RectFill( RP, X1, Y1, X2, Y2 );

    /* Now, draw shine/shade */
    BevelBox( Win, X1, Y1, X2, Y2, 0 );

    /* Now, draw each color */
    Top = CL->TopColor;
    Curr = CL->CurrColor;
    n = Top + CL->NumShown;
    X1 += 3; Y1 += 4;

    for( i = Top; i < n; i++ ) {
        if( i >= CL->NumColors )        break;
        DrawColor( RP, X1, Y1, CL, i,
                                (i == Curr) ? TS_PEN : FG_PEN,
                                (i == Curr) ? HL_PEN : BG_PEN, 1 );
        Y1 += LHEIGHT;
    }
    RP->Mask = 3;
}

static void DrawColor(  struct RastPort *RP, int X, int Y,
                        struct ColorList *CL, int Which,
                        int ForeColor, int BackColor, int DrawSwatch )
{
    static unsigned short __attribute__((chip))
        FillPat[4*8];
    unsigned char
        *Color,
        t;
    unsigned short
        **Patts;
    char
        *Name;
    static char
        Str[64];
    int
        i, NumChars;

    if( DrawSwatch ) {
        if( CL->IsCMYK ) {
            Color = ((unsigned char (*)[4])CL->Colors)[Which];
            /* Draw the color swatch */
            if( DoDither ) {
                MakeColor( Color[0], Color[1], Color[2], Color[3],
                        FillPat, 1, YMag == 2 );
                SetAfPt( RP, FillPat, -2 );
                SetAPen( RP, 255 );     SetBPen( RP, 0 );
                SetDrMd( RP, JAM2 );    BNDRYOFF( RP );
            }
            else {
                SetAfPt( RP, 0, 0 );
                SetDrMd( RP, JAM1 );
                FindLineColors( &t, (unsigned char (*)[4])Color, 1 );
                SetAPen( RP, t );
            }

        }
        else {
            Patts = CL->Colors;
            SetAfPt( RP, Patts[Which], LP_FACT );
            SetAPen( RP, FG_PEN );
            SetBPen( RP, BG_PEN );
            SetDrMd( RP, JAM2 );        BNDRYOFF( RP );
        }
        RectFill( RP, X+1, Y+1, X+CWIDTH, Y+CSIZE );

        SetAfPt( RP, 0, 0 );
        SetAPen( RP, FG_PEN );
        SetDrMd( RP, JAM1 );
        Move( RP, X, Y );
        Draw( RP, X+CWIDTH+1, Y );
        Draw( RP, X+CWIDTH+1, Y+CSIZE+1 );
        Draw( RP, X, Y+CSIZE+1 );
        Draw( RP, X, Y );
    }

    if( CL->ColorNames )        Name = CL->ColorNames[Which];
    else                        Name = 0;
    NumChars = CL->NumChars;

    /* Now, draw the string */
    if( Name ) {
        for( i = 0; Name[i] && (i < NumChars); i++ ) {
            Str[i] = Name[i];
        }
    }
    else {
        sprintf( Str, "#%d", Which );
        i = strlen( Str );
    }
    for( ; i < NumChars; i++ ) {
        Str[i] = ' ';
    }

    SetAPen( RP, ForeColor );
    SetBPen( RP, BackColor );
    SetDrMd( RP, JAM2 );
    Move( RP, X+CWIDTH+4, Y+CSIZE-1 );
    SetFont( RP, WindowFont );
    Text( RP, (STRPTR)Str, (ULONG)NumChars );
}

/*** EOF ColorList.c ***/
