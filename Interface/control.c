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

double
    atof();
static char
    FontStr[24];

void DoAbout( void )
{
    unsigned long
        chip_avail,
        fast_avail;
    static char
        ChipStr[20],
        FastStr[20],
        TotStr[20];
    static ReqGadget
        GList[] = {
            {180,  0, 370,180, C_REDRAW, "About ProVector\256", DrawAbout },
            { 70,124,  80, 12, G_LABEL, ChipStr },
            { 70,134,  80, 12, G_LABEL, FastStr },
            { 70,144,  80, 12, G_LABEL, TotStr },
        };

    /* TBD: Amiga system dependency */
    chip_avail = AvailMem( MEMF_CHIP );
    fast_avail = AvailMem( MEMF_FAST );
    sprintf( ChipStr, "%10ld", chip_avail );
    sprintf( FastStr, "%10ld", fast_avail );
    sprintf( TotStr,  "%10ld", chip_avail+fast_avail );

    (void)GetRequest( GList, 4 );
}


static char
    *DrawVals[] = {
        "Center", "Corner", 0
    };

void SetRegular( void )
{
    static ReqGadget
        GList[] = {
            { 180, 80, 300, 88, 0, "Regular polygon controls", 0, DM_REGULAR },
            {  20, 72,  64, 12, G_BUTTON|M_OK, "OK" },
            { 200, 72,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
            { 148,  8,  80, 12, G_INTEGER|S_SELECTED|M_OK, "# of Sides:" },
            { 148, 40,  80, 12, G_TOGGLE, "Constrain" },
            {   4, 40,  80, 18, G_RADIO, 0, 0, 0, 0, DrawVals },
            {   4, 24,  80, 12, G_LABEL, "Draw from:" },
        };

    GList[4].Flags &= ~S_SELECTED;
    if( DoSquare )                      GList[4].Flags |= S_SELECTED;
    if( RegularType == FROM_CENTER )    GList[5].IVal = 0;
    if( RegularType == FROM_CORNER )    GList[5].IVal = 1;

    GList[3].IVal = NumSides;
    if( GetRequest( GList, 7 ) ) {
        NumSides = GList[3].IVal;
        if( NumSides < 3 )      NumSides = 3;
        if( NumSides > 64 )     NumSides = 64;
        if( GList[4].Flags & S_SELECTED )       DoSquare = 1;
        else                                    DoSquare = 0;
        if( GList[5].IVal )     RegularType = FROM_CORNER;
        else                    RegularType = FROM_CENTER;
    }
}


void SetArc( void )
{
    static char
        FromBuff[10],
        ToBuff[10];
    static ReqGadget
        GList[] = {
            {  180, 80,300,100, 0, "Ellipse controls", 0, DM_ARC },
            {  20, 80,  64, 12, G_BUTTON|M_OK, "OK" },
            { 200, 80,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
/* 3 */     { 140,  8,  80, 12, G_STRING|S_SELECTED, "Arc from:",
                                0, 0, 10, FromBuff },
/* 4 */     { 140, 24,  80, 12, G_STRING, "Arc to:", 0, 0, 10, ToBuff },
            { 140, 56,  80, 12, G_TOGGLE, "Constrain" },
            {   4, 56,  80, 18, G_RADIO, 0, 0, 0, 0, DrawVals },
            {   4, 40,  80, 12, G_LABEL, "Draw from:" },
        };

    sprintf( FromBuff, "%-7.2f", (Angle1) );
    sprintf( ToBuff, "%-7.2f", (Angle2) );

    GList[5].Flags &= ~S_SELECTED;

    if( DoCircle )                      GList[5].Flags |= S_SELECTED;
    if( EllipseType == FROM_CENTER )    GList[6].IVal = 0;
    if( EllipseType == FROM_CORNER )    GList[6].IVal = 1;

    if( GetRequest( GList, 8 ) ) {
        Angle1 = (atof(FromBuff));
        Angle2 = (atof(ToBuff));
        while( Angle1 < 0 )             Angle1 += 360.;
        while( Angle2 < 0 )             Angle2 += 360.;
        while( Angle1 >= 360. ) Angle1 -= 360.;
        while( Angle2 >= 360. ) Angle2 -= 360.;
        if( GList[5].Flags & S_SELECTED )       DoCircle = 1;
        else                                    DoCircle = 0;
        if( GList[6].IVal )     EllipseType = FROM_CORNER;
        else                    EllipseType = FROM_CENTER;
    }
}


void SetSize( void )
{
    static char
        SizeBuff[14],
        XBuff[14],
        YBuff[14];

#define SC_SIZE         1
#define SC_TYPE         2
#define         SC_FREE         0
#define         SC_FIXED        1
#define SC_CLONE        3
#define SC_SCALE        4
#define         SC_HORIZ        0
#define         SC_VERT         1
#define         SC_BOTH         2
#define         SC_PROP         3
#define SC_FROM         5
#define         SC_CENTER       0
#define         SC_CORNER       1
#define         SC_SELECT       2
#define         SC_POINT        3
#define SC_PX           6
#define SC_PY           7
#define SC_NUMGAD       13

    static char
        *FreeVals[] = { "Free", "Fixed", 0 },
        *ScaleVals[] = { "Horiz", "Vert", "Both", "Prop", 0 },
        *FromVals[] = { "Center", "Corner", "Select", "Point", 0 };
    static ReqGadget
        GList[] = {
            { 180, 10, 300, 128, 0, "Scale controls", 0, OM_SIZE_CONTROL },
            {  68, 42,  64,12, G_STRING, "Factor:", 0, 0, 14, SizeBuff },
            {   4, 16,  64,18, G_RADIO, 0, 0, 0, 0, FreeVals },
            { 216, 92,  64,12, G_TOGGLE|L_LEFT, "Clone:" },
            {   4, 70,  64,36, G_RADIO, 0, 0, 0, 0, ScaleVals },
            { 168, 16,  64,36, G_RADIO, 0, 0, 0, 0, FromVals },
            { 188, 60,  64,12, G_STRING, "X:", 0, 0, 14, XBuff },
            { 188, 76,  64,12, G_STRING, "Y:", 0, 0, 14, YBuff },
            {  20,112,  64,12, G_BUTTON|M_OK, "OK" },
            { 216,112,  64,12, G_BUTTON|M_CANCEL, "Cancel" },
            {   4,  4,  64,12, G_LABEL, "Type:" },
            {   4, 58,  64,12, G_LABEL, "Scale:" },
            { 168,  4,  64,12, G_LABEL, "From:" },
        };

    sprintf( SizeBuff, "%g", (SizeFactor) );
    sprintf( XBuff, "%g", (SizePX) );
    sprintf( YBuff, "%g", (SizePY) );

    if( SizeType & SIZE_NUM )   GList[SC_TYPE].IVal = SC_FIXED;
    else                        GList[SC_TYPE].IVal = SC_FREE;

    if( SizeType & SIZE_PROP ) {
        GList[SC_SCALE].IVal = SC_PROP;
    }
    else if( SizeType & SIZE_HORIZ ) {
        if( SizeType & SIZE_VERT ) {
            GList[SC_SCALE].IVal = SC_BOTH;
        }
        else {
            GList[SC_SCALE].IVal = SC_HORIZ;
        }
    }
    else {
        GList[SC_SCALE].IVal = SC_VERT;
    }

    switch( SizeType & FROM_MASK )  {
    case FROM_CORNER :  GList[SC_FROM].IVal = SC_CORNER;        break;
    case FROM_CENTER :  GList[SC_FROM].IVal = SC_CENTER;        break;
    case FROM_POINT :   GList[SC_FROM].IVal = SC_POINT;         break;
    case FROM_SELECT :  GList[SC_FROM].IVal = SC_SELECT;        break;
    }

    if( SizeType & CLONE_OBJ )  GList[SC_CLONE].Flags |= S_SELECTED;

    if( GetRequest( GList, SC_NUMGAD ) ) {
        SizeFactor = ( atof(SizeBuff) );
        if( (SizeFactor < 0) && (SizeFactor > -0.01) )
            SizeFactor = -0.01;
        if( (SizeFactor >= 0) && (SizeFactor < 0.01) )
            SizeFactor = 0.01;
        SizePX = ( atof(XBuff) );
        SizePY = ( atof(YBuff) );
        SizeType = 0;
        if( GList[SC_TYPE].IVal == SC_FIXED )   SizeType |= SIZE_NUM;
        if( GList[SC_SCALE].IVal == SC_HORIZ )
            SizeType |= SIZE_HORIZ;
        else if( GList[SC_SCALE].IVal == SC_VERT )
            SizeType |= SIZE_VERT;
        else if( GList[SC_SCALE].IVal == SC_BOTH )
            SizeType |= SIZE_HORIZ | SIZE_VERT;
        else if( GList[SC_SCALE].IVal == SC_PROP )
            SizeType |= SIZE_PROP;
        if( GList[SC_FROM].IVal == SC_CENTER )
            SizeType |= FROM_CENTER;
        else if( GList[SC_FROM].IVal == SC_POINT )
            SizeType |= FROM_POINT;
        else if( GList[SC_FROM].IVal == SC_SELECT )
            SizeType |= FROM_SELECT;
        else if( GList[SC_FROM].IVal == SC_CORNER )
            SizeType |= FROM_CORNER;
        if( GList[SC_CLONE].Flags & S_SELECTED )
            SizeType |= CLONE_OBJ;
    }
}


void SetRot( void )
{
    static char
        *FreeVals[] = { "Free", "Incr", "Fixed", 0 },
        *FromVals[] = { "Center", "Point", "Select", 0 },
        AngleBuff[20],
        XBuff[14],
        YBuff[14];

#define RC_ANGLE        1
#define RC_ROT          2
#       define  RC_FREE         0
#       define  RC_INCR         1
#       define  RC_FIXED        2
#define RC_CLONE        3
#define RC_FROM         4
#       define  RC_CENTER       0
#       define  RC_POINT        1
#       define  RC_SELECT       2
#define RC_PX           5
#define RC_PY           6
#define RC_NUMGAD       11

    static ReqGadget
        GList[] = {
            { 180, 32, 300, 106, 0, "Rotate controls", 0, OM_ROT_CONTROL },

            {  56, 52,  64,12, G_STRING, "Angle:", 0, 0, 20, AngleBuff },
            {   4, 16,  64,27, G_RADIO, 0, 0, 0, 0, FreeVals },
            {  56, 68,  64,12, G_TOGGLE|L_LEFT, "Clone:" },

            { 168, 16,  64,27, G_RADIO, 0, 0, 0, 0, FromVals },
            { 184, 52,  64,12, G_STRING, "X:", 0, 0, 14, XBuff },
            { 184, 68,  64,12, G_STRING, "Y:", 0, 0, 14, YBuff },

            {  20, 90,  64,12, G_BUTTON|M_OK, "OK" },
            { 216, 90,  64,12, G_BUTTON|M_CANCEL, "Cancel" },
            {   4,  4,  64,12, G_LABEL, "Rotate:" },
            { 168,  4,  64,12, G_LABEL, "From:" },
        };

    sprintf( AngleBuff, "%-7.2f", (RotAngle) );
    sprintf( XBuff, "%g", (RotPX) );
    sprintf( YBuff, "%g", (RotPY) );

    GList[RC_CLONE].Flags &= ~S_SELECTED;

    switch( RotType & ROT_MASK ) {
    case ROT_FREE :     GList[RC_ROT].IVal = RC_FREE;   break;
    case ROT_INCR :     GList[RC_ROT].IVal = RC_INCR;   break;
    case ROT_FIXED :    GList[RC_ROT].IVal = RC_FIXED;  break;
    }

    switch( RotType & FROM_MASK )  {
    case FROM_CENTER :  GList[RC_FROM].IVal = RC_CENTER;        break;
    case FROM_POINT :   GList[RC_FROM].IVal = RC_POINT;         break;
    case FROM_SELECT :  GList[RC_FROM].IVal = RC_SELECT;        break;
    }

    if( RotType & CLONE_OBJ )   GList[RC_CLONE].Flags |= S_SELECTED;

    if( GetRequest( GList, RC_NUMGAD ) ) {
        RotAngle = ( atof(AngleBuff) );
        RotPX = ( atof(XBuff) );
        RotPY = ( atof(YBuff) );
        RotType = 0;
        if( GList[RC_ROT].IVal == RC_FREE )     RotType |= ROT_FREE;
        if( GList[RC_ROT].IVal == RC_INCR )     RotType |= ROT_INCR;
        if( GList[RC_ROT].IVal == RC_FIXED )    RotType |= ROT_FIXED;
        if( GList[RC_FROM].IVal == RC_CENTER )  RotType |= FROM_CENTER;
        if( GList[RC_FROM].IVal == RC_POINT )   RotType |= FROM_POINT;
        if( GList[RC_FROM].IVal == RC_SELECT )  RotType |= FROM_SELECT;
        if( GList[RC_CLONE].Flags & S_SELECTED ) RotType |= CLONE_OBJ;
        if( (RotType & ROT_FIXED) && (RotAngle < 1.) ) {
            RotAngle = 1.;
        }
    }
}


#define AR_UL           2
#define AR_UR           3
#define AR_CENTERS      4
#define AR_LL           5
#define AR_LR           6
#define AR_POINTS       7
#define AR_HORIZ        10
#define AR_VERT         11
#define AR_BOTH         12
#define AR_ACROSS       13
#define AR_DOWN         14
#define AR_NUMGAD       28

static void SetWhat( int Event, ReqGadget *GList, int i, int x, int y )
{
    int
        j;

    for( j = AR_UL; j <= AR_POINTS; j++ ) {
        if( j == i ) {
            GList[j].Flags |= S_SELECTED;
            ModifyGad( GList, j );
        }
        else if( GList[j].Flags & S_SELECTED ) {
            GList[j].Flags &= ~S_SELECTED;
            ModifyGad( GList, j );
        }
    }
}

static void SetRelative( int Event, ReqGadget *GList, int i, int x, int y )
{
    int
        j;

    for( j = AR_HORIZ; j <= AR_DOWN; j++ ) {
        if( j == i ) {
            GList[j].Flags |= S_SELECTED;
            ModifyGad( GList, j );
        }
        else if( GList[j].Flags & S_SELECTED ) {
            GList[j].Flags &= ~S_SELECTED;
            ModifyGad( GList, j );
        }
    }

    if( GList[AR_POINTS].Flags & S_SELECTED ) {
        GList[AR_CENTERS].Flags |= S_SELECTED;
        ModifyGad( GList, AR_CENTERS );
    }
    GList[AR_POINTS].Flags &= ~S_SELECTED;
    GList[AR_POINTS].Flags |= S_DISABLED;
    ModifyGad( GList, AR_POINTS );
}


static void SetGrid( int Event, ReqGadget *GList, int i, int x, int y )
{
    int
        j;

    for( j = AR_HORIZ; j <= AR_DOWN; j++ ) {
        if( j == i ) {
            GList[j].Flags |= S_SELECTED;
            ModifyGad( GList, j );
        }
        else if( GList[j].Flags & S_SELECTED ) {
            GList[j].Flags &= ~S_SELECTED;
            ModifyGad( GList, j );
        }
    }

    GList[AR_POINTS].Flags &= ~S_DISABLED;
    ModifyGad( GList, AR_POINTS );
}

/* TBD: Should be in machdep... */
static unsigned short __attribute__((chip))
    /* Unselected button */
    MX_Data1[2][9] = {
        { 0x3FF8,0x6000,0xC7E0,0xCFF0,0xCFF0,0xCFF0,0xC7E0,0x6000,0x2000 },
        { 0x0004,0x0006,0x07E3,0x0FF3,0x0FF3,0x0FF3,0x07E3,0x0006,0x1FFC }
    },
    /* Selected button */
    MX_Data0[2][9] = {
        { 0x0004,0x0006,0x0003,0x0003,0x0003,0x0003,0x0003,0x0006,0x1FFC },
        { 0x3FF8,0x6000,0xC000,0xC000,0xC000,0xC000,0xC000,0x6000,0x2000 }
    };

static struct Image
    MX_Img0 = {
        0, 1, 16, 9, 2,         /* Left, Top, Width, Height, Depth */
        &MX_Data0[0][0],        /* Data */
        0x03, 0x00,             /* PlanePick, PlaneOnOff */
        0,                      /* NextImage */
    },
    MX_Img1 = {
        0, 1, 16, 9, 2,         /* Left, Top, Width, Height, Depth */
        &MX_Data1[0][0],        /* Data */
        0x03, 0x00,             /* PlanePick, PlaneOnOff */
        0,                      /* NextImage */
    };


void AlignObjs( void )
{
    static ReqGadget
        GList[] = {
            { 180, 32, 332, 156, 0, "Align objects", 0, EM_ALIGN },
            {   4,  4,  48, 12, G_LABEL, "Align:" },
            {  36, 20,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },
            { 144, 20,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },
            {  90, 36,  16, 12, G_ICON|C_RELEASE|S_SELECTED,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },
            {  36, 52,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },
            { 144, 52,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },
            { 236, 36,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetWhat, 0, 0, &MX_Img1 },

            {   4, 68, 184, 12, G_LABEL, "Relative to grid lines:" },
            {   4,100, 152, 12, G_LABEL, "Relative to object:" },

            {  36, 84,  16, 12, G_ICON|S_SELECTED|C_RELEASE,
                        (char *)&MX_Img0, SetGrid, 0, 0, &MX_Img1 },
            { 144, 84,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetGrid, 0, 0, &MX_Img1 },
            { 236, 84,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetGrid, 0, 0, &MX_Img1 },

            {  36,116,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetRelative, 0, 0, &MX_Img1 },
            { 144,116,  16, 12, G_ICON|C_RELEASE,
                        (char *)&MX_Img0, SetRelative, 0, 0, &MX_Img1 },

            {  20,140,  64, 12, G_BUTTON|M_OK, "OK" },
            { 236,140,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },

            {  60, 20,  64, 12, G_LABEL, "Top Left" },
            { 168, 20,  72, 12, G_LABEL, "Top Right" },
            { 114, 36,  64, 12, G_LABEL, "Centers" },
            { 260, 36,  64, 12, G_LABEL, "Points" },
            {  60, 52,  64, 12, G_LABEL, "Bot Left" },
            { 168, 52,  72, 12, G_LABEL, "Bot Right" },

            {  60, 84,  64, 12, G_LABEL, "Horiz" },
            { 168, 84,  64, 12, G_LABEL, "Vert" },
            { 260, 84,  64, 12, G_LABEL, "Both" },

            {  60,116,  64, 12, G_LABEL, "Across" },
            { 168,116,  64, 12, G_LABEL, "Down" },

        };
    int
        AlignFrom,
        DoHoriz,
        DoVert,
        DoGrid;

    if( GetRequest( GList, AR_NUMGAD ) ) {
        if( GList[AR_UL].Flags & S_SELECTED )           AlignFrom = ALIGN_UL;
        if( GList[AR_UR].Flags & S_SELECTED )           AlignFrom = ALIGN_UR;
        if( GList[AR_LL].Flags & S_SELECTED )           AlignFrom = ALIGN_LL;
        if( GList[AR_LR].Flags & S_SELECTED )           AlignFrom = ALIGN_LR;
        if( GList[AR_CENTERS].Flags & S_SELECTED )      AlignFrom = ALIGN_CENTER;
        if( GList[AR_POINTS].Flags & S_SELECTED )       AlignFrom = ALIGN_ALL;
        if( GList[AR_HORIZ].Flags & S_SELECTED ) {
            DoHoriz = 0;        DoVert = 1;     DoGrid = 1;
        }
        if( GList[AR_VERT].Flags & S_SELECTED ) {
            DoHoriz = 1;        DoVert = 0;     DoGrid = 1;
        }
        if( GList[AR_BOTH].Flags & S_SELECTED ) {
            DoHoriz = 1;        DoVert = 1;     DoGrid = 1;
        }
        if( GList[AR_ACROSS].Flags & S_SELECTED ) {
            DoHoriz = 1;        DoVert = 0;     DoGrid = 0;
        }
        if( GList[AR_DOWN].Flags & S_SELECTED ) {
            DoHoriz = 0;        DoVert = 0;     DoGrid = 0;
        }

        if( DoGrid ) {
            GridAlign( Proj->Selected, DoHoriz, DoVert, AlignFrom, 1 );
        }
        else {
            RelAlign( Proj->Selected, DoHoriz, AlignFrom, 1 );
        }
    }
}


void SetRulers( void )
{

#define RU_SHOW         1
#define RU_MEASURE      2
#define RU_MAJOR        3
#define RU_MINOR        4
#define RU_NUMGAD       7

    static char
        LabBuff[10];
    static ReqGadget
        GList[] = {
            { 180, 32, 244, 84, 0, "Set rulers:", 0, VM_RULERS },
            { 152,  4,  64, 12, G_TOGGLE|L_LEFT, "Visible" },

            { 152, 20,  64, 12, G_STRING, "Units:", 0, 0, 10, LabBuff },
            { 152, 36,  64, 12, G_INTEGER, "Major divisions:" },
            { 152, 52,  64, 12, G_INTEGER,"Minor divisions:" }, 

            {   4, 68,  64, 12, G_BUTTON|M_OK, "OK" },
            { 172, 68,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
     int
        OldShow,
        NewShow;

    if( !Proj ) {
        return;
    }

    if( Proj->ShowRulers )      GList[RU_SHOW].Flags |= S_SELECTED;
    else                        GList[RU_SHOW].Flags &= ~S_SELECTED;
    OldShow = Proj->ShowRulers;

    sprintf( LabBuff, "%g", Proj->LabelDist );
    GList[RU_MAJOR].IVal = Proj->MajorDivs;
    GList[RU_MINOR].IVal = Proj->MinorDivs;

    if( GetRequest( GList, RU_NUMGAD ) ) {
        Proj->LabelDist = atof( LabBuff );
        Proj->MajorDivs = GList[RU_MAJOR].IVal;
        Proj->MinorDivs = GList[RU_MINOR].IVal;
        if( Proj->MajorDivs < 1 )       Proj->MajorDivs = 1;
        if( Proj->MinorDivs < 1 )       Proj->MinorDivs = 1;
        if( Proj->MajorDivs > 16 )      Proj->MajorDivs = 16;
        if( Proj->MinorDivs > 16 )      Proj->MinorDivs = 16;
        if( GList[RU_SHOW].Flags & S_SELECTED ) NewShow = 1;
        else                                    NewShow = 0;
        if( NewShow ) {
            if( OldShow ) {
                DrawRulers();
            }
            else {
                RulersOn( 1 );
            }
        }
        else {
            RulersOff( 1 );
        }
    }
}


/*** EOF control.c ***/
