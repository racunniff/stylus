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

/*TBD: Move into machdep.h */
#include <dos/dostags.h>

#ifndef DEMO_COPY

static float
    SaveXMin, SaveYMin,         /* Upper left corner of plot */
    SaveXMax, SaveYMax;         /* Lower right corner of plot */
static int
    NumObjs,            /* Number of objects in the project */
    CurrObj,            /* Current object being worked on */
    PctDone,            /* Current percent done... */
    NumX, NumY;         /* Total size of output device */
static struct _prp
    Props;

#define GW      64
#define GH      10
#define NV      15

static struct Gadget
    *FirstGad, *LastGad;
static APTR
    VisualInfo;
static struct TextAttr
    MyFont = { "topaz.font", 8, 0, 0 };
static struct NewGadget
    NewGad = {
        24, 40, 64, 12,
        "CANCEL",
        &MyFont,
        0,
        PLACETEXT_IN,
        0,
        0,
    };
static struct NewWindow
    NewPrintWindow = {
        50, 50, 160, 64, 0, 1,
        BUTTONIDCMP,
        ACTIVATE|NOCAREREFRESH|WINDOWDRAG,
        0, 0, "Plotting..."
    };
static struct Window
    *PrintWindow;
static int
    Cancelled;

static void StartPrint( void )
{
    struct Screen
        *Scr;
    struct Window
        *OpenWindow();

    if( UseWorkBench ) {
        NewPrintWindow.Screen = NULL;
        NewPrintWindow.Type = WBENCHSCREEN;
        Scr = LockPubScreen( 0 );
    }
    else {
        NewPrintWindow.Screen = MyIntScr;
        NewPrintWindow.Type = CUSTOMSCREEN;
        Scr = MyIntScr;
    }

    VisualInfo = GetVisualInfo( Scr, TAG_END );
    if( !VisualInfo )   goto Error;
    NewGad.ng_VisualInfo = VisualInfo;
    LastGad = CreateContext( &FirstGad );
    LastGad = CreateGadget( BUTTON_KIND, LastGad, &NewGad, TAG_END );
    if( !FirstGad )     goto Error;
    NewPrintWindow.FirstGadget = FirstGad;
    PrintWindow = OpenWindow( &NewPrintWindow );
    if( !PrintWindow )  goto Error;
    Cancelled = 0;
    CurrObj = PctDone = 0;
Error :
    if( UseWorkBench ) {
        UnlockPubScreen( NULL, Scr );
    }
}


static int CheckPrint( void )
{
    long
        Class;
    int
        Pct,
        Result;
    struct IntuiMessage
        *Msg;
    static char
        MsgBuff[256];
    static struct IntuiText
        MsgTxt = {1,0,JAM2,0,0,0,MsgBuff,0};

    if( !PrintWindow )  return 0;
    if( Cancelled )     return 1;

    Pct = (100 * CurrObj + NumObjs/2) / NumObjs;
    if( Pct != PctDone ) {
        sprintf( MsgBuff, "%3d percent done", Pct );
        PrintIText( PrintWindow->RPort, &MsgTxt,
                        PrintWindow->BorderLeft+2, PrintWindow->BorderTop+8 );
        PctDone = Pct;
    }

    Result = 0;
    while( Msg = (struct IntuiMessage *)GT_GetIMsg( PrintWindow->UserPort ) ) {
        Class = Msg->Class;
        GT_ReplyIMsg( Msg );
        if( Class == GADGETUP ) {
            Cancelled = Result = 1;
        }
    }
    return Result;
}



static void EndPrint( void )
{
    void
        CloseWindow();

    if( PrintWindow )   CloseWindowSafely( PrintWindow, NULL );
    if( FirstGad )      FreeGadgets( FirstGad );
    if( VisualInfo )    FreeVisualInfo( VisualInfo );
    Cancelled = 0;
    PrintWindow = 0;
}


static void PlotOneSection(     Driver D,
                                float XMin, float YMin,
                                float XMax, float YMax,
                                int LastX )
{
    int
        Pass, Passes,
        layer, tvp,
        TXMin, TYMin, TXMax, TYMax,
        DXMin, DYMin, DXMax, DYMax;
    ObjectList
        Curr;

    if( SaveXMin < SaveXMax ) {
        if( (XMax < SaveXMin) || (XMin > SaveXMax) ) {
            (*D->NewTile)( D, LastX );  geta4();        return;
        }
    }
    else {
        if( (XMax < SaveXMax) || (XMin > SaveXMin) ) {
            (*D->NewTile)( D, LastX );  geta4();        return;
        }
    }
    if( SaveYMin < SaveYMax ) {
        if( (YMax < SaveYMin) || (YMin > SaveYMax) ) {
            (*D->NewTile)( D, LastX );  geta4();        return;
        }
    }
    else {
        if( (YMax < SaveYMax) || (YMin > SaveYMin) ) {
            (*D->NewTile)( D, LastX );  geta4();        return;
        }
    }

    tvp = vp_create( D, 0, 0, D->CurrXSize - 1, D->CurrYSize - 1 );
    vp_scale( tvp, XMin, YMin, XMax, YMax );
    vp_gtov( tvp, 0 - D->LPad, 0 - D->TPad, &XMin, &YMin );
    vp_gtov(tvp, D->CurrXSize+D->RPad-1, D->CurrYSize+D->BPad-1, &XMax, &YMax);
    vp_destroy( tvp );

    TXMin = DXMin = 0 - D->LPad;        TXMax = DXMax = D->CurrXSize + D->RPad;
    TYMin = DYMin = 0 - D->TPad;        TYMax = DYMax = D->CurrYSize + D->BPad;

    if( SaveXMin < SaveXMax ) {
        if( XMin < SaveXMin )
            TXMin = DXMin + ((SaveXMin-XMin)/(XMax-XMin))*(DXMax-DXMin);
        if( XMax > SaveXMax )
            TXMax = DXMin + ((SaveXMax-XMin)/(XMax-XMin))*(DXMax-DXMin);

        DXMin = TXMin;  DXMax = TXMax;

        if( XMin < SaveXMin )   XMin = SaveXMin;
        if( XMax > SaveXMax )   XMax = SaveXMax;
    }
    else {
        if( XMin > SaveXMin )
            TXMin = DXMin + ((SaveXMin-XMin)/(XMax-XMin))*(DXMax-DXMin);
        if( XMax < SaveXMax )
            TXMax = DXMin + ((SaveXMax-XMin)/(XMax-XMin))*(DXMax-DXMin);

        DXMin = TXMin;  DXMax = TXMax;

        if( XMin > SaveXMin )   XMin = SaveXMin;
        if( XMax < SaveXMax )   XMax = SaveXMax;
    }
    if( SaveYMin < SaveYMax ) {
        if( YMin < SaveYMin )
            TYMin = DYMin + ((SaveYMin-YMin)/(YMax-YMin))*(DYMax-DYMin);
        if( YMax > SaveYMax )
            TYMax = DYMin + ((SaveYMax-YMin)/(YMax-YMin))*(DYMax-DYMin);

        DYMin = TYMin;  DYMax = TYMax;

        if( YMin < SaveYMin )   YMin = SaveYMin;
        if( YMax > SaveYMax )   YMax = SaveYMax;
    }
    else {
        if( YMin > SaveYMin )
            TYMin = DYMin + ((SaveYMin-YMin)/(YMax-YMin))*(DYMax-DYMin);
        if( YMax < SaveYMax )
            TYMax = DYMin + ((SaveYMax-YMin)/(YMax-YMin))*(DYMax-DYMin);

        DYMin = TYMin;  DYMax = TYMax;

        if( YMin > SaveYMin )   YMin = SaveYMin;
        if( YMax < SaveYMax )   YMax = SaveYMax;
    }

    Proj->PaperMinX = XMin;     Proj->PaperMinY = YMin;
    Proj->PaperMaxX = XMax;     Proj->PaperMaxY = YMax;
    Proj->Paper = vp_create( D, DXMin, DYMin, DXMax - 1, DYMax - 1 );
    vp_scale( Proj->Paper, XMin, YMin, XMax, YMax );

    Passes = 1;
    if( D->NumPasses )  Passes = D->NumPasses;

    for( Pass = 0; Pass < Passes; Pass++ ) {
        for( layer = 0; layer < Proj->NumLayers; layer++ ) {
            if( Proj->LayerFlags[layer] & LF_DISPLAYED ) {
                for(    Curr = Proj->LayerList[layer];
                        Curr;
                        Curr = Curr->OL_Next )
                {
                    DisplayOne( Proj->Paper, Proj->Drv, Curr, 0, 1 );
                    if( Curr->OL_Header.OH_Kind == O_GROUP ) {
                        CurrObj += Curr->OL_Header.OH_Size;
                    }
                    else {
                        CurrObj++;
                    }
                    if( CheckPrint() )  goto AbortPrint;
                }
            }
        }
        (*D->NewTile)( D, LastX );
        geta4();
    }

AbortPrint :
    vp_destroy( Proj->Paper );
    return;
}


static int MakePlotVP(  Driver D,
                        float CMinX, float CMinY,
                        float CMaxX, float CMaxY )
{
    float
        GWidth, GHeight,                /* of gfd, in inches            */
        Width, Height,                  /* Of viewport, in 'inches'     */
        GRatio, Ratio,                  /* Ratios of above              */
        GX1, GX2,
        GY1, GY2;
    int
        xmin, ymin,
        xmax, ymax,
        xwid, ywid,
        vp;

    xmin = 0;   xwid = NumX;
    ymin = 0;   ywid = NumY;

    GWidth = xwid / (float)D->X_DPI;
    GHeight = ywid / (float)D->Y_DPI;

    Width = fabsf( CMaxX - CMinX );     Height= fabsf( CMaxY - CMinY );

    GRatio = GWidth / GHeight;
    Ratio = Width / Height;

    if( Ratio > GRatio ) {
        Ratio = GWidth / Width;
        Height = Height * Ratio;
        GY1 = (GHeight - Height) / 2;
        GY2 = GHeight - GY1;
        GX1 = 0.0;      GX2 = GWidth;
    }
    else {
        Ratio = GHeight / Height;
        Width = Width * Ratio;
        GX1 = (GWidth - Width) / 2;
        GX2 = GWidth - GX1;
        GY1 = 0.0;      GY2 = GHeight;
    }

    xmax = xmin + ((int)( GX2*D->X_DPI )) - 1;
    ymax = ymin + ((int)( GY2*D->Y_DPI )) - 1;
    xmin = xmin + (int)( GX1*D->X_DPI );
    ymin = ymin + (int)( GY1*D->Y_DPI );

    vp = vp_create( D, xmin, ymin, xmax, ymax );
    vp_scale( vp, CMinX, CMinY, CMaxX, CMaxY );

    return vp;
}


static void StringChecker( char *FontName )
{
    ProjFont
        NewFont;

    NewFont = GetFontByName( FontName );
    if( NewFont && NewFont->FontData ) {
        NewFont->NumUses = 1;
    }
}


static void ObjChecker( Driver D, ObjectList Obj )
{
    RasterEntry
        *Rast;

    if( !Obj )  return;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        if( D->DeviceCaps & DC_RASTERS ) {
            Rast = RasterCache + Obj->OL_Data.O_Bits->ID;
            (*D->DefRast)( D, Rast->PathName, Obj->OL_Data.O_Bits->ID );
            geta4();
        }
        break;
    case O_GROUP :
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            ObjChecker( D, Obj );
        }
        break;
    case O_EXTERNAL :
        ObjChecker( D, Obj->OL_Data.O_Extern->Object );
        break;
    case O_MASK :
        for( Obj = Obj->OL_Data.O_Mask->Contents; Obj; Obj = Obj->OL_Next ) {
            ObjChecker( D, Obj );
        }
        break;
    case O_TEXT :
        if( Obj->OL_Data.O_Text->T_Font ) {
            Obj->OL_Data.O_Text->T_Font->NumUses = 1;
        }
        fnt_checkfonts( Obj->OL_Data.O_Text->T_String, StringChecker );
        break;
    case O_TEXTPATH :
        if( Obj->OL_Data.O_TextPath->T_Font ) {
            Obj->OL_Data.O_TextPath->T_Font->NumUses = 1;
        }
        fnt_checkfonts( Obj->OL_Data.O_TextPath->T_String, StringChecker );
        break;
    }
}


static void PlotAll( Driver D )
{
    int16
        dx1, dy1, dx2, dy2;
    ObjectList
        Curr;
    float
        x1, y1, x2, y2;
    int
        i;
    float
        DXMin, DYMin, DXMax, DYMax,     /* Virtual bounds of device */
        AvgX, AvgY, RemX, RemY,         /* Increments: avg, remainder */
        XMin, YMin, XMax, YMax,         /* Current viewport */
        OldXMin, OldYMin, OldXMax, OldYMax;     /* Save area for original */
    int
        SaveX, SaveY,                   /* Save for remainder portions */
        x, y,                           /* Current position in output device */
        OldWYSIWYG,                     /* Save area for original */
        OldPaper;                       /* Save area for original */
    Driver
        OldDriver;                      /* Save area for original */
    ProjFont
        F;

    geta4();

    OldWYSIWYG = WYSIWYG;
    OldPaper = Proj->Paper;
    OldDriver = Proj->Drv;
    OldXMin = Proj->PaperMinX;  OldYMin = Proj->PaperMinY;
    OldXMax = Proj->PaperMaxX;  OldYMax = Proj->PaperMaxY;

    NumX = D->NumHoriz * D->CurrXSize + D->RemXSize;
    NumY = D->NumVert * D->CurrYSize + D->RemYSize;

    WYSIWYG = WYSIWYG_GRAD;

    Proj->Drv = D;
    Proj->Paper = MakePlotVP( D, SaveXMin, SaveYMin, SaveXMax, SaveYMax );
    vp_gtov( Proj->Paper, 0, 0, &DXMin, &DYMin );
    vp_gtov( Proj->Paper, NumX - 1, NumY - 1, &DXMax, &DYMax );

    /* Create the properties */
    x1 = y1 = FLOAT_INF;
    x2 = y2 = -FLOAT_INF;

    if( !D->DefRast || !D->Raster ) {
        D->DeviceCaps &= ~DC_RASTERS;
    }
    if( !D->DefFont || !D->DrawChar ) {
        D->DeviceCaps &= ~DC_TEXT;
    }

    if( D->DeviceCaps & DC_TEXT ) {
        for( F = FontsUsed; F; F = F->NextFont ) {
            F->FontID = -1;
            F->NumUses = 0;
            if( F->FontData ) {
                F->FontData->Desc.FontID = -1;
            }
        }
    }

    NumObjs = 0;
    for( i = 0; i < Proj->NumLayers; i++ ) {
        if( Proj->LayerFlags[i] & LF_DISPLAYED ) {
            for( Curr = Proj->LayerList[i]; Curr; Curr = Curr->OL_Next ) {
                if( Curr->OL_Header.OH_Kind == O_GROUP ) {
                    NumObjs += Curr->OL_Header.OH_Size;
                }
                else {
                    NumObjs++;
                }
                if( Curr->OL_XMin < x1 )        x1 = Curr->OL_XMin;
                if( Curr->OL_YMin < y1 )        y1 = Curr->OL_YMin;
                if( Curr->OL_XMax > x2 )        x2 = Curr->OL_XMax;
                if( Curr->OL_YMax > y2 )        y2 = Curr->OL_YMax;
                if( !(D->DeviceCaps & (DC_RASTERS|DC_TEXT)) ) {
                    continue;
                }
                switch( Curr->OL_Header.OH_Kind ) {
                case O_TEXT :
                case O_TEXTPATH :
                case O_BITMAP :
                case O_EXTERNAL :
                case O_GROUP :
                case O_MASK :
                    ObjChecker( D, Curr );
                    break;
                }
            }
        }
    }

    if( D->NumPasses ) {
        NumObjs *= D->NumPasses;
    }

    if( !NumObjs ) {
        /* Oops - nothing to plot! */
        Error( "Project Empty!", (char *)0 );
        goto AbortPrint;
    }

    if(         (D->DeviceCaps & (DC_RASTERS|DC_TEXT)) &&
                (D->DeviceCaps & DC_CLIPS) )
    {
        for( i = 0; i < NUM_PATT; i++ ) {
            ObjChecker( D, Proj->LinePatts[i] );
        }
    }

    if( D->DeviceCaps & DC_TEXT ) {
        for( i = 0, F = FontsUsed; F; i++, F = F->NextFont ) {
            if( !F->NumUses )   continue;
            if( !F->FontData )  continue;
            switch( F->Download ) {
            case DL_RESIDENT :
                F->FontID = i;
                F->FontData->Desc.FontID = i;
                (*D->DefFont)( D, F->FontName, 0, F->FontID, F->Flag );
                break;
            case DL_TYPE1 :
                F->FontID = i;
                F->FontData->Desc.FontID = i;
                (*D->DefFont)( D, F->FontName, F->FontPath, F->FontID, F->Flag );
                break;
            }
        }
    }

    /* Clip bounds to plot region */
    if( SaveXMin < SaveXMax ) {
        if( x1 < SaveXMin )     x1 = SaveXMin;
        if( x1 > SaveXMax )     x1 = SaveXMax;
        if( x2 < SaveXMin )     x2 = SaveXMin;
        if( x2 > SaveXMax )     x2 = SaveXMax;
    }
    else {
        if( x1 > SaveXMin )     x1 = SaveXMin;
        if( x1 < SaveXMax )     x1 = SaveXMax;
        if( x2 > SaveXMin )     x2 = SaveXMin;
        if( x2 < SaveXMax )     x2 = SaveXMax;
    }
    if( SaveYMin < SaveYMax ) {
        if( y1 < SaveYMin )     y1 = SaveYMin;
        if( y1 > SaveYMax )     y1 = SaveYMax;
        if( y2 < SaveYMin )     y2 = SaveYMin;
        if( y2 > SaveYMax )     y2 = SaveYMax;
    }
    else {
        if( y1 > SaveYMin )     y1 = SaveYMin;
        if( y1 < SaveYMax )     y1 = SaveYMax;
        if( y2 > SaveYMin )     y2 = SaveYMin;
        if( y2 < SaveYMax )     y2 = SaveYMax;
    }

    /* Convert bounds to proper coordinate system */
    vp_vtog( Proj->Paper, x1, y1, &dx1, &dy1 );
    vp_vtog( Proj->Paper, x2, y2, &dx2, &dy2 );

    /* Save bounds */
    Props.O_XMIN = dx1;         Props.O_YMIN = dy1;
    Props.O_XMAX = dx2;         Props.O_YMAX = dy2;

    vp_destroy( Proj->Paper );

    AvgX = (D->CurrXSize / (float)NumX) * (DXMax-DXMin);
    AvgY = (D->CurrYSize / (float)NumY) * (DYMax-DYMin);
    RemX = (D->RemXSize / (float)NumX) * (DXMax-DXMin);
    RemY = (D->RemYSize / (float)NumY) * (DYMax-DYMin);

    StartPrint();

    x = D->NumHoriz + (D->RemXSize != 0);
    y = D->NumVert + (D->RemYSize != 0);
    NumObjs *= x * y;

    if( D->DeviceCaps & DC_LANDSCAPE ) {
        /* It's a portrait output device - swap x and y */
        if( D->RemXSize ) {
            XMin = DXMin + D->NumHoriz * AvgX;  XMax = XMin + RemX;
            SaveX = D->CurrXSize;       D->CurrXSize = D->RemXSize;
            YMin = DYMin;       YMax = DYMin + AvgY;
            for( y = 0; y < D->NumVert; y++ ) {
                PlotOneSection( D, XMin, YMin, XMax, YMax,
                                (y == (D->NumVert - 1)) && !D->RemYSize );
                if( CheckPrint() )      goto AbortPrint;
                YMin = YMax;    YMax += AvgY;
            }
            if( D->RemYSize ) {
                YMax = YMin + RemY;
                SaveY = D->CurrYSize;   D->CurrYSize = D->RemYSize;
                PlotOneSection( D, XMin, YMin, XMax, YMax, 1 );
                if( CheckPrint() )      goto AbortPrint;
                D->CurrYSize = SaveY;
            }
            D->CurrXSize = SaveX;
        }

        XMin = DXMin + (D->NumHoriz - 1)*AvgX;  XMax = XMin + AvgX;
        for( x = D->NumHoriz - 1; x >= 0; x-- ) {
            YMin = DYMin;       YMax = DYMin + AvgY;
            for( y = 0; y < D->NumVert; y++ ) {
                PlotOneSection( D, XMin, YMin, XMax, YMax,
                                (y == (D->NumVert - 1)) && !D->RemYSize );
                if( CheckPrint() )      goto AbortPrint;
                YMin = YMax;    YMax += AvgY;
            }
            if( D->RemYSize ) {
                YMax = YMin + RemY;
                SaveX = D->CurrYSize;   D->CurrYSize = D->RemYSize;
                PlotOneSection( D, XMin, YMin, XMax, YMax, 1 );
                if( CheckPrint() )      goto AbortPrint;
                D->CurrYSize = SaveX;
            }
            XMax = XMin;        XMin -= AvgX;
        }
    }
    else {
        YMin = DYMin;   YMax = DYMin + AvgY;
        for( y = 0; y < D->NumVert; y++ ) {
            XMin = DXMin;       XMax = DXMin + AvgX;
            for( x = 0; x < D->NumHoriz; x++ ) {
                PlotOneSection( D, XMin, YMin, XMax, YMax,
                                (x == (D->NumHoriz - 1)) && !D->RemXSize );
                if( CheckPrint() )      goto AbortPrint;
                XMin = XMax;    XMax += AvgX;
            }
            if( D->RemXSize ) {
                XMax = XMin + RemX;
                SaveX = D->CurrXSize;   D->CurrXSize = D->RemXSize;
                PlotOneSection( D, XMin, YMin, XMax, YMax, 1 );
                if( CheckPrint() )      goto AbortPrint;
                D->CurrXSize = SaveX;
            }
            YMin = YMax;        YMax += AvgY;
        }

        if( D->RemYSize ) {
            YMax = YMin + RemY;
            XMin = DXMin;       XMax = DXMin + AvgX;
            D->CurrYSize = D->RemYSize;
            for( x = 0; x < D->NumHoriz; x++ ) {
                PlotOneSection( D, XMin, YMin, XMax, YMax,
                                (x == (D->NumHoriz - 1)) && !D->RemXSize );
                if( CheckPrint() )      goto AbortPrint;
                XMin = XMax;    XMax += AvgX;
            }
            if( D->RemXSize ) {
                XMax = XMin + RemX;
                D->CurrXSize = D->RemXSize;
                PlotOneSection( D, XMin, YMin, XMax, YMax, 1 );
                if( CheckPrint() )      goto AbortPrint;
            }
        }
    }

    goto SkipAbort;
AbortPrint:
    if( D->Abort )      (*D->Abort)( D );
    ;
SkipAbort :
    EndPrint();
    WYSIWYG = OldWYSIWYG;
    Proj->Paper = OldPaper;
    Proj->Drv = OldDriver;
    Proj->PaperMinX = OldXMin;  Proj->PaperMinY = OldYMin;
    Proj->PaperMaxX = OldXMax;  Proj->PaperMaxY = OldYMax;
    if( D->DeviceCaps & DC_TEXT ) {
        for( F = FontsUsed; F; F = F->NextFont ) {
            F->FontID = -1;
            F->NumUses = 0;
            if( F->FontData ) {
                F->FontData->Desc.FontID = -1;
            }
        }
    }
}


void DoPlot( float XMin, float YMin, float XMax, float YMax, char *DriverName )
{
#if 1
    long
        fh;
#endif
    int
        MaxColor, MaxFill, MaxEdge;
    static char
        DriveDir[MAXPATH],
        DriveName[FCHARS + 1] = "";
    static int
        DriveInit;
    char
        FullPath[MAXPATH + FCHARS + 1],
        ArgList[80];
    float
        XSize, YSize;

    SaveXMin = XMin;    SaveYMin = YMin;
    SaveXMax = XMax;    SaveYMax = YMax;

    if( DriverName && *DriverName ) {
        strcpy( FullPath, DriverName );
    }
    else {
        if( !DriveInit ) {
            strcpy( DriveDir, ExportPath );
            DriveInit = 1;
        }

        /* Get the driver name */
        if( !GetFileName( DriveDir, DriveName, "Driver:" ) ) {
            return;
        }

        /* Create the full path name */
        strcpy( FullPath, DriveDir );
        if( *DriveDir && (DriveDir[ strlen(DriveDir) - 1 ] != ':') &&
                         (DriveDir[ strlen(DriveDir) - 1 ] != '/') )
        {
            strcat( FullPath, "/" );
        }
        strcat( FullPath, DriveName );
    }

    Props.Version = PV_VERSION;
    XSize = XMax - XMin;        if( XSize < 0 ) XSize = -XSize;
    YSize = YMax - YMin;        if( YSize < 0 ) YSize = -YSize;

    Props.PageType = Proj->PageType & PT_MASK;
    Props.PageUnits = Proj->Units;
    Props.Portrait = (Proj->PageType & PT_PORTRAIT) != 0;
    FindMaxes( &MaxColor, &MaxFill, &MaxEdge );
    Props.NumColor = MaxColor;

    XSize = ExtUnits( Proj->Units, XSize );
    YSize = ExtUnits( Proj->Units, YSize );

    FLOATtoIEEE( XSize, (long *)&Props.PaperWidth );
    FLOATtoIEEE( YSize, (long *)&Props.PaperHeight );

    Props.ColorMap = (unsigned char *)Proj->ColorMap;
    Props.Trapping = Proj->Trapping;

    if( UseWorkBench )          Props.PV_Screen = 0;
    else                        Props.PV_Screen = MyIntScr;

    Props.DocName = Proj->FileName;
    Props.DisplayAll = PlotAll;

    /* Call the driver */
    sprintf( ArgList, " PROP=%ld WIN=%ld", (long)&Props, (long)ReqWindow );
    strcat( FullPath, ArgList );

#if 1
    fh = Open( "NIL:", 1004 );
    Execute( FullPath, 0L, fh );
    Close( fh );
#else
    SystemTags( FullPath, TAG_END );
#endif

    /* All done */
}


#endif

/*** EOF output.c ***/
