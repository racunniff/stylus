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

#define GAD_FLAGS       (IDCMP_MENUHELP|MENUPICK|CLOSEWINDOW|RAWKEY|VANILLAKEY)

static struct NewWindow
    NewStatWin = {
        0, 145, 70, 54, 0, 1,
        GAD_FLAGS,
        WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE | NOCAREREFRESH | WFLG_NEWLOOKMENUS,
        NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0,
        CUSTOMSCREEN
    },
    NewCoordWin = {
        440, 0, 200, 25, 0, 1,
        0,
        WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE | NOCAREREFRESH | WFLG_NEWLOOKMENUS,
        NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN
    };


static float
    MyRepeat, MyLineWeight;
static int
    MyEdgeVal;
static char
    Str[80];

void OpenCoords( void )
{
    if( CoordWindow )   return;
    if( UseWorkBench ) {
        NewCoordWin.Screen = NULL;
        NewCoordWin.Type = WBENCHSCREEN;
    }
    else {
        NewCoordWin.Screen = MyIntScr;
        NewCoordWin.Type = CUSTOMSCREEN;
    }
    NewCoordWin.DetailPen = FG_COLOR;
    NewCoordWin.BlockPen = BACKFILL;
    NewCoordWin.Height = 15 + MyIntScr->BarHeight;

    CoordWindow = OpenWindowTags( &NewCoordWin, WA_MenuHelp, 1, TAG_END );
    if( !CoordWindow )  return;
    SetFont( CoordWindow->RPort, WindowFont );
    CoordWindow->UserPort = MyMsgPort;
    ModifyIDCMP( CoordWindow, GAD_FLAGS );

    if( MenuBar ) {
        ChangeStrip( MenuBar );
        SetMenuStrip( CoordWindow, MenuBar );
    }

    SetWindowTitles( CoordWindow, "Coords", Copyright );
}


void UpdateCoords( float x, float y, int u )
{
    static char
        Buff[80];
    static struct IntuiText
        Msg = { 0, 1, JAM2, 0, 0, NULL, Buff, NULL };

    if( !CoordWindow || !Proj ) return;

    Msg.FrontPen = FG_COLOR;
    Msg.BackPen = 0;
    GridSnap( &x, &y );

    if( u ) {
        x = ExtUnits( Proj->Units, x );         y = ExtUnits( Proj->Units, y );
    }

    sprintf( Buff, G_FORMAT "     ", x );       Buff[10] = 0;
    PrintIText( CoordWindow->RPort, &Msg, 8, 3 + MyIntScr->BarHeight );

    sprintf( Buff, G_FORMAT "     ", y );       Buff[10] = 0;
    PrintIText( CoordWindow->RPort, &Msg, 102, 3 + MyIntScr->BarHeight );
}


void CloseCoords( void )
{
    if( !CoordWindow )  return;
    ClearMenuStrip( CoordWindow );
    ClearQueue();
    if( Proj ) {
        CloseWindowSafely( CoordWindow, (long)(Proj->MD.MyWindow) );
    }
    else {
        CloseWindowSafely( CoordWindow, (long)GadWindow );
    }
    CoordWindow = 0;
}


void OpenStatus( int First )
{
    MyRepeat = -2.0;
    MyLineWeight = -2.0;
    MyEdgeVal = -2;

    if( YMag == 1 ) {
        NewStatWin.TopEdge = 155;
        NewStatWin.Height = 35 + MyIntScr->BarHeight;
    }
    else {
        NewStatWin.TopEdge = 247;
        NewStatWin.Height = 116 + MyIntScr->BarHeight;
    }

    if( First ) NewStatWin.IDCMPFlags = GAD_FLAGS;
    else        NewStatWin.IDCMPFlags = 0;

    if( UseWorkBench ) {
        NewStatWin.Screen = NULL;
        NewStatWin.Type = WBENCHSCREEN;
    }
    else {
        NewStatWin.Screen = MyIntScr;
        NewStatWin.Type = CUSTOMSCREEN;
    }
    NewStatWin.DetailPen = FG_COLOR;
    NewStatWin.BlockPen = BACKFILL;
    StatusWindow = OpenWindowTags( &NewStatWin, WA_MenuHelp, 1, TAG_END );
    if( !StatusWindow ) {
        /* This shouldn't cause PV to barf... */
        return;
    }
    SetFont( StatusWindow->RPort, WindowFont );

    if( MenuBar ) {
        ChangeStrip( MenuBar );
        SetMenuStrip( StatusWindow, MenuBar );
    }

    SetWindowTitles( StatusWindow, (char *)0, Copyright );

    if( First ) {
        MyMsgPort = StatusWindow->UserPort;
    }
    else {
        StatusWindow->UserPort = MyMsgPort;
        ModifyIDCMP( StatusWindow, GAD_FLAGS );
    }
    UpdateStatus();
}


void CloseStatus( void )
{
    if( !StatusWindow )         return;
    ClearMenuStrip( StatusWindow );
    if( Snoozing )      ClearPointer( StatusWindow );
    ClearQueue();
    if( Proj ) {
        CloseWindowSafely( StatusWindow, (long)(Proj->MD.MyWindow) );
    }
    else {
        CloseWindowSafely( StatusWindow, (long)GadWindow );
    }
    StatusWindow = 0;
}


void UpdateStatus( void )
{
    int
        y1, y2;
    struct RastPort
        *OldScreen;

    if( !StatusWindow || !Proj )        return;

    OldScreen = Proj->MD.MyScreen;
    Proj->MD.MyScreen = StatusWindow->RPort;

    if( YMag == 1 ) {
        y1 = 3 + MyIntScr->BarHeight;   y2 = 10 + MyIntScr->BarHeight;
    }
    else {
        y1 = 6 + MyIntScr->BarHeight;   y2 = 37 + MyIntScr->BarHeight;
    }

    SetAfPt( StatusWindow->RPort, FillPats[1], 3 );
    SetDrMd( StatusWindow->RPort, JAM1 );
    BNDRYOFF( StatusWindow->RPort );
    SetAPen( StatusWindow->RPort, 0 );
    AmiRect( Proj->Drv,  8, y1, 31, y2 );
    AmiRect( Proj->Drv, 40, y1, 63, y2 );

    if( ObjectModes.OH_FStyle == F_NONE ) {
        SetAPen( StatusWindow->RPort, FG_COLOR );
        SetDrPt( StatusWindow->RPort, 0xFFFF );
        SetDrMd( StatusWindow->RPort, JAM1 );
        Move( StatusWindow->RPort,  8, y1 );
        Draw( StatusWindow->RPort, 31, y2 );
        Move( StatusWindow->RPort, 31, y1 );
        Draw( StatusWindow->RPort,  8, y2 );
    }
    else {
        AmiPolyType( Proj->Drv, ObjectModes.OH_FStyle, ObjectModes.OH_FColor,
                                ObjectModes.OH_EColor );
        AmiRect( Proj->Drv, 8, y1, 31, y2 );
    }

    AmiPolyType( Proj->Drv, F_COLOR, ObjectModes.OH_EColor,
                                ObjectModes.OH_EColor );
    AmiRect( Proj->Drv, 40, y1, 63, y2 );

    Proj->MD.MyScreen = OldScreen;

    if( ObjectModes.OH_EStyle != MyEdgeVal ) {
        MyEdgeVal = ObjectModes.OH_EStyle;
        SetDrMd( StatusWindow->RPort, JAM2 );
        SetAPen( StatusWindow->RPort, FG_COLOR );
        SetBPen( StatusWindow->RPort, 0 );
        switch( MyEdgeVal ) {
        case 0 :        SetDrPt( StatusWindow->RPort, 0x0000 );         break;
        case 1 :        SetDrPt( StatusWindow->RPort, 0xFFFF );         break;
        case 2 :        SetDrPt( StatusWindow->RPort, 0xFF00 );         break;
        case 3 :        SetDrPt( StatusWindow->RPort, 0xF0F0 );         break;
        case 4 :        SetDrPt( StatusWindow->RPort, 0xFF08 );         break;
        }
        if( YMag == 1 ) {
            Move( StatusWindow->RPort, 8, 13 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 13 + MyIntScr->BarHeight );
            Move( StatusWindow->RPort, 8, 14 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 14 + MyIntScr->BarHeight );
        }
        else {
            Move( StatusWindow->RPort, 8, 50 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 50 + MyIntScr->BarHeight );
            Move( StatusWindow->RPort, 8, 51 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 51 + MyIntScr->BarHeight );
            Move( StatusWindow->RPort, 8, 52 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 52 + MyIntScr->BarHeight );
            Move( StatusWindow->RPort, 8, 53 + MyIntScr->BarHeight );
            Draw( StatusWindow->RPort, 63, 53 + MyIntScr->BarHeight );
        }
    }

    UpdateLineWeight();
    UpdateRepeat();
}


void UpdateLineWeight( void )
{
    float
        w;

    if( !StatusWindow || !Proj )        return;

    w = 12.0 * ExtUnits( U_PICA, ObjectModes.OH_Weight );
    if( w != MyLineWeight )
        sprintf( Str, "W:" G_FORMAT, w );
    else
        return;
    if( YMag == 1 )
        TinyWinText( (void *)StatusWindow, 8, 17 + MyIntScr->BarHeight, Str );
    else
        TinyWinText( (void *)StatusWindow, 8, 66 + MyIntScr->BarHeight, Str );
    MyLineWeight = w;
}


void UpdateRepeat( void )
{
    if( !StatusWindow || !Proj )        return;

    if( Repeat < 0.0 )
        strcpy( Str, "=:            " );
    else if( Repeat != MyRepeat )
        sprintf( Str, "=:" G_FORMAT, Repeat );
    else
        return;
    if( YMag == 1 )
        TinyWinText( (void *)StatusWindow, 8, 23 + MyIntScr->BarHeight, Str );
    else
        TinyWinText( (void *)StatusWindow, 8, 78 + MyIntScr->BarHeight, Str );
    MyRepeat = Repeat;
}

/*** EOF status.c ***/
