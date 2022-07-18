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

extern struct NewWindow
    NewGadWin;
extern struct Window
    *GadWindow;

typedef struct _gadget {
    unsigned short
        G_BVal;
    int16
        G_State,
        G_XPos, G_YPos,
        G_Width, G_Height;
    struct _gadget
        *G_Next;
    struct Gadget
        GadGadget;
    struct Image
        GadImage;
} *MyGadget;

static MyGadget
    GadgetList;

void Change_Gadget(     int BVal,       /* Value returned if button hit in gadget */
                        int XPos, int YPos,     /* Position of gadget */
                        int Width, int Height ) /* Width and height of the gadget */
{
    int
        XOffs, YOffs;
    MyGadget
        Curr;

    XOffs = MyIntScr->WBorLeft;
    YOffs = MyIntScr->WBorTop + MyIntScr->Font->ta_YSize + 1;

    for( Curr = GadgetList; Curr; Curr = Curr->G_Next ) {
        if( Curr->G_BVal == BVal ) {
            Curr->G_XPos = XPos + XOffs;
            Curr->G_YPos = YPos + YOffs;
            Curr->G_Width = Width;      Curr->G_Height = Height;
            Curr->G_State = 0;

            Curr->GadGadget.LeftEdge = Curr->G_XPos;
            Curr->GadGadget.TopEdge = Curr->G_YPos;
            Curr->GadGadget.Width = Width;
            Curr->GadGadget.Height = Height;
            
            return;
        }
    }
}


void Add_Gadget(        int BVal,       /* Value returned if button hit in gadget */
                        int XPos, int YPos,     /* Position of gadget */
                        int Width, int Height ) /* Width and height of the gadget */
{
    int
        XOffs, YOffs;
    MyGadget
        Curr;

    XOffs = MyIntScr->WBorLeft;
    YOffs = MyIntScr->WBorTop + MyIntScr->Font->ta_YSize + 1;

    Curr = (MyGadget)nalloc( sizeof( struct _gadget ) );

    Curr->G_BVal = BVal;        Curr->G_State = 0;
    Curr->G_XPos = XPos + XOffs;
    Curr->G_YPos = YPos + YOffs;
    Curr->G_Width = Width;      Curr->G_Height = Height;

    Curr->GadGadget.LeftEdge = Curr->G_XPos;
    Curr->GadGadget.TopEdge = Curr->G_YPos;
    Curr->GadGadget.Width = Width;
    Curr->GadGadget.Height = Height;
    Curr->GadGadget.Flags = GADGHCOMP;
    Curr->GadGadget.Activation = GADGIMMEDIATE | RELVERIFY;
    Curr->GadGadget.GadgetType = BOOLGADGET;
    Curr->GadGadget.GadgetRender = (APTR)NULL;
    Curr->GadGadget.SelectRender = (APTR)NULL;
    Curr->GadGadget.GadgetText = (struct IntuiText *)0;
    Curr->GadGadget.MutualExclude = 0L;
    Curr->GadGadget.SpecialInfo = (APTR)NULL;
    Curr->GadGadget.GadgetID = BVal;
    Curr->GadGadget.UserData = (APTR)NULL;

    Curr->GadGadget.NextGadget = NewGadWin.FirstGadget;
    NewGadWin.FirstGadget = &Curr->GadGadget;

    Curr->G_Next = GadgetList;
    GadgetList = Curr;
}


static void HighlightOne( MyGadget Curr )
{
    int
        X1, Y1, X2, Y2;

    if( !GadWindow )    return;

    SetDrMd( GadWindow->RPort, COMPLEMENT );
    SetAPen( GadWindow->RPort, 3 );
    SetDrPt( GadWindow->RPort, 0xFFFF );


    X1 = Curr->G_XPos;          Y1 = Curr->G_YPos;
    X2 = Curr->G_XPos + Curr->G_Width - 1;
    Y2 = Curr->G_YPos + Curr->G_Height - 1;

    if( (Depth == 1) || (!Monochrome && (Depth == 3)) ) {
        GadWindow->RPort->Mask = 1;
    }
    else {
        GadWindow->RPort->Mask = 3;
    }
    RectFill( GadWindow->RPort, X1 + 1, Y1 + 1, X2 - 1, Y2 - 1 );

    GadWindow->RPort->Mask = 255;

    if( Curr->G_State ) {
        SetAPen( GadWindow->RPort, BG_COLOR );
    }
    else {
        SetAPen( GadWindow->RPort, FG_COLOR );
    }
    SetDrMd( GadWindow->RPort, JAM1 );
    Move( GadWindow->RPort, X1, Y2 );
    Draw( GadWindow->RPort, X2, Y2 );
    Draw( GadWindow->RPort, X2, Y1 );
    if( Curr->G_State ) {
        SetAPen( GadWindow->RPort, FG_COLOR );
    }
    else {
        SetAPen( GadWindow->RPort, BG_COLOR );
    }
    Move( GadWindow->RPort, X2, Y1 );
    Draw( GadWindow->RPort, X1, Y1 );
    Draw( GadWindow->RPort, X1, Y2 );
}

void GadHighlight( int BVal, int State )
{
    MyGadget
        Curr;

    for( Curr = GadgetList; Curr; Curr = Curr->G_Next ) {
        if( Curr->G_BVal == BVal ) {
            if( Curr->G_State != State ) {
                Curr->G_State = State;
                HighlightOne( Curr );
            }
            return;
        }
    }
}


static int
    CharTab[] = {
        /* Icons */
        'F',    DM_FREEHAND,    'D',    DM_BEZIER,
        'R',    DM_RECTANGLE,   'E',    DM_ELLIPSE,
        'T',    DM_TEXT,        'S',    DM_SELECT,

        'g',    GM_LOCK,        'G',    GM_DISP,
        'M',    VM_GRAVITY,     'z',    VM_INZOOM,      'Z', VM_OUTZOOM,

        'c',    OM_COPY,        'm',    OM_MOVE,
        'r',    OM_ROTATE,      's',    OM_RESIZE,
        't',    OM_TOP,         'C',    OM_CHANGE,
        'b',    OM_BOTTOM,

        /* Menus */
        'o',    EM_OPEN,
        'x',    EM_CLOSE,
        'f',    EM_FITCURVE,
        '/',    EM_SKEW,
        '|',    EM_MIRROR,
        '#',    EM_BLEND,
        'p',    EM_PERSP,
        'W',    EM_WARP,

        'a',    EM_ALIGN,
        'j',    EM_GROUP,
        'u',    EM_UNGROUP,
        'l',    EM_CHANGE,
        127,    EM_DELETE,

        /* No menu */
        '(',            KM_PREVFILL,            ')',    KM_NEXTFILL,
        '<',            KM_PREVEDGE,            '>',    KM_NEXTEDGE,
        '[',            KM_PREVFVAL,            ']',    KM_NEXTFVAL,
        '{',            KM_PREVEVAL,            '}',    KM_NEXTEVAL,
        '-',            KM_PREVJOIN,            '=',    KM_NEXTJOIN,
        'w',            KM_SETWEIGHT,

        /* End of array */
        -1, -1
    },
    DoubleTab[] = {
        GM_LOCK,        VM_GRID,
        GM_DISP,        VM_GRID,
        VM_INZOOM,      VM_OUTZOOM,
        DM_TEXT,        EM_TYPEFACE,
        DM_FREEHAND,    EM_ATTR,
        DM_BEZIER,      EM_ATTR,
        DM_RECTANGLE,   DM_REGULAR,
        DM_ELLIPSE,     DM_ARC,
        DM_SELECT,      DM_MARQUEE,
        OM_RESIZE,      OM_SIZE_CONTROL,
        OM_ROTATE,      OM_ROT_CONTROL,
        OM_MOVE,        OM_MOVE_CONTROL,
        OM_CHANGE,      OM_GETSTYLE,
        OM_RAISE,       OM_TOP,
        OM_LOWER,       OM_BOTTOM,

        /* End of array */
        -1, -1
    };

static char
    *RexxChars[26];


int DefineRexxChar( int CH, char *Str )
{
    if( (CH < 1) || (CH > 26) ) {
        return 0;
    }
    if( RexxChars[CH-1] ) {
        nfree( RexxChars[CH-1] );
    }
    RexxChars[CH-1] = nalloc(strlen(Str)+1);
    strcpy( RexxChars[CH-1], Str );
    return 1;
}


int CheckRexxChar( int CH )
{
    if( (CH < 1) || (CH > 26) ) {
        return 0;
    }
    if( !RexxChars[CH-1] ) {
        return 0;
    }
    CallRex( RexxChars[CH-1] );
    return 1;
}


int CheckCharacter( int CH )
{
    static int
        PointSeen;
    int
        i;

    if( ((CH >= '0') && (CH <= '9')) || (CH == '.') ) {
        if( (int)rintf(Repeat) < 0 ) {
            PointSeen = 0;
            Repeat = 0.;
        }
        if( (CH == '.') && !PointSeen ) {
            PointSeen = 10;
        }
        else if( PointSeen ) {
            Repeat = Repeat + (CH - '0') / (float) PointSeen;
            PointSeen = PointSeen * 10;
        }
        else {
            Repeat = 10.*Repeat + CH - '0';
        }
        UpdateRepeat();
        return -1;
    }

    for( i = 0; CharTab[i] >= 0; i += 2 ) {
        if( CharTab[i] == CH ) {
            return CharTab[i+1];
        }
    }
    return -1;
}


int CheckDouble( int gad )
{
    int
        i;

    for( i = 0; DoubleTab[i] >= 0; i += 2 ) {
        if( DoubleTab[i] == gad ) {
            return DoubleTab[i + 1];
        }
    }
    return -1;
}


int CheckGadgets( APTR item )
{
    struct Gadget
        *Curr;

    if( item ) {
        Curr = (struct Gadget *)item;
        return (int)Curr->GadgetID;
    }
    else {
        return -1;
    }
}


void ResetGadStates( void )
{
    int
        X1, Y1, X2, Y2;
    MyGadget
        Curr;

    if( !GadWindow )    return;

    for( Curr = GadgetList; Curr; Curr = Curr->G_Next ) {
        Curr->G_State = 0;
        X1 = Curr->G_XPos;
        Y1 = Curr->G_YPos;
        X2 = Curr->G_XPos + Curr->G_Width - 1;
        Y2 = Curr->G_YPos + Curr->G_Height - 1;
        SetAPen( GadWindow->RPort, FG_COLOR );
        SetDrMd( GadWindow->RPort, JAM1 );
        Move( GadWindow->RPort, X1, Y2 );
        Draw( GadWindow->RPort, X2, Y2 );
        Draw( GadWindow->RPort, X2, Y1 );
        SetAPen( GadWindow->RPort, BG_COLOR );
        Move( GadWindow->RPort, X2, Y1 );
        Draw( GadWindow->RPort, X1, Y1 );
        Draw( GadWindow->RPort, X1, Y2 );
    }
}

/*** EOF gadget.c ***/
