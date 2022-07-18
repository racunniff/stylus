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
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>

#include "all_protos.h"

#include <libraries/dos.h>
#include <libraries/dosextens.h>

#include <intuition/gadgetclass.h>
#include <libraries/gadtools.h>
#include <libraries/asl.h>
#include <dos/dosasl.h>
#include <stdlib.h>

#include "request.h"

#define HELPKEY 95

struct Screen
    *MyIntScr;
struct Window
    *MyIntWin;
struct IntuitionBase
    *IntuitionBase;
struct GfxBase
    *GfxBase;
struct Library
    *AslBase,
    *GadToolsBase;

/* Font - currently we're stuck at a fixed 8-point fontsize... */
static struct TextAttr
    MyFont = { "topaz.font", 8, 0, 0 };

/* Structure for globals, and for reentrant code */
struct StaticReq {
    struct Window
        *Win;                   /* Request window */
    ReqGadget
        *GList;                 /* User-defined list of gadgets */
    struct Gadget
        *IntuiGads;             /* List of Intuition gadgets */
    APTR
        VisualInfo;             /* Result of GetVisualInfo() */
    int
        HasWork,                /* Does this request have work areas? */
        ActiveGad,              /* Currently active gadget */
        NumGads;                /* # of gadgets in request */
    struct StaticReq
        *Next;                  /* Next request in stack */
    struct List
        *MyList;                /* The list for the only allowed G_LIST */
};

static struct StaticReq
    *Glob;

int InitRequest( void )
{
    GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 37L );
    IntuitionBase = (struct IntuitionBase *)
                        OpenLibrary( "intuition.library", 37L );
    if( !GfxBase || !IntuitionBase )    return 0;
    GadToolsBase = OpenLibrary( "gadtools.library", 37L );
    AslBase = OpenLibrary( "asl.library", 37L );
    if( !GadToolsBase || !AslBase )     return 0;
    return 1;
}

void TermRequest( void )
{
    if( AslBase )       CloseLibrary( AslBase );
    if( GadToolsBase )  CloseLibrary( GadToolsBase );
    if( IntuitionBase ) CloseLibrary( (struct Library *)IntuitionBase );
    if( GfxBase )       CloseLibrary( (struct Library *)GfxBase );
    AslBase = 0;
    GadToolsBase = 0;
    IntuitionBase = 0;
    GfxBase = 0;
}

static void FreeExecList( struct List *List )
{
    struct Node
        *Curr, *Next;

    Curr = List->lh_Head;
    while( Next = Curr->ln_Succ ) {
        free( Curr );
        Curr = Next;
    }
    free( List );
}

static struct List *MakeList( char **NameList )
{
    int
        i;
    struct List
        *Res;
    struct Node
        *Node;

    /* Initialize the list */
    Res = malloc( sizeof(struct List) );
    NewList( Res );

    for( i = 0; NameList[i]; i++ ) {
        Node = malloc( sizeof(struct Node) );
        Node->ln_Name = NameList[i];
        AddTail( Res, Node );
    }
    return Res;
}

int GetRequest( ReqGadget *GList, int NumGads )
{
    unsigned long
        AddGad,
        IDCMP;
    int
        LeftAdjust, RightAdjust, TopAdjust, BotAdjust,
        Done, NumTags, i, j, Res;
    struct StringInfo
        *Str;
    struct Screen
        *Scr;
    struct StaticReq
        *New;
    struct Gadget
        *Curr;
    struct NewGadget
        Gad;
    struct IntuiMessage
        Vals,
        *Msg;
    static struct TagItem
        Tags[32];

    /* Get current default screen */
    if( MyIntScr ) {
        Scr = MyIntScr;
    }
    else {
        Scr = LockPubScreen( (char *)0 );
    }
    if( !Scr )  return -1;

    Res = -1;
    LeftAdjust = Scr->WBorLeft;
    RightAdjust = Scr->WBorRight;
    TopAdjust = Scr->WBorTop + Scr->Font->ta_YSize + 1;
    BotAdjust = Scr->WBorBottom;

    /* Set up new global structure */
    New = malloc( sizeof(struct StaticReq) );
    if( !New )  goto Error;
    New->Next = Glob;
    Glob = New;

    New->Win = 0;
    New->GList = GList;
    New->ActiveGad = 0;
    New->HasWork = 0;
    New->NumGads = NumGads;
    New->MyList = 0;
    New->VisualInfo = GetVisualInfo( Scr, TAG_END );
    if( !New->VisualInfo )      goto Error;

    Curr = CreateContext( &New->IntuiGads );

    Gad.ng_TextAttr = &MyFont;
    Gad.ng_VisualInfo = Glob->VisualInfo;
    Gad.ng_UserData = 0;

    IDCMP = 0;

    /* Initialize gadget list */
    for( i = 1; i < NumGads; i++ ) {
        /* Correct for various factors */
        GList[i].ALeft = GList[i].Left + LeftAdjust;
        GList[i].ATop = GList[i].Top + TopAdjust;
        GList[i].AWidth = GList[i].Width;
        GList[i].AHeight = GList[i].Height;

        /* Initialize fields for this gadget */
        AddGad = 0;
        Gad.ng_LeftEdge = GList[i].ALeft;
        Gad.ng_TopEdge = GList[i].ATop;
        Gad.ng_Width = GList[i].AWidth;
        Gad.ng_Height = GList[i].AHeight;
        Gad.ng_GadgetText = GList[i].Label;
        Gad.ng_GadgetID = i;

        NumTags = 0;
        if( GList[i].Flags & S_DISABLED ) {
            Tags[NumTags].ti_Tag = GA_Disabled;
            Tags[NumTags].ti_Data = 1;
            NumTags++;
        }

        /* This tag so we can track gadget activations */
        Tags[NumTags].ti_Tag = GA_Immediate;
        Tags[NumTags].ti_Data = 1;
        NumTags++;

        Gad.ng_Flags = 0;

        switch( GList[i].Flags & F_TYPE ) {
        case G_WORK :
            Glob->HasWork = 1;
            break;
        case G_BUTTON :
            Gad.ng_Flags = PLACETEXT_IN;
            AddGad = BUTTON_KIND;
            IDCMP |= BUTTONIDCMP;
            break;
        case G_ICON :
            /* TBD */
            break;
        case G_ARROW :
            /* TBD */
            break;
        case G_TOGGLE :
            AddGad = CHECKBOX_KIND;
            Gad.ng_Flags = PLACETEXT_RIGHT;
            IDCMP |= CHECKBOXIDCMP;
            if( GList[i].Flags & S_SELECTED ) {
                Tags[NumTags].ti_Tag = GTCB_Checked;
                Tags[NumTags].ti_Data = 1;
                NumTags++;
            }
            break;
        case G_RADIO :
            AddGad = MX_KIND;
            Gad.ng_Flags = PLACETEXT_RIGHT;
            IDCMP |= MXIDCMP;
            Tags[NumTags].ti_Tag = GTMX_Labels;
            Tags[NumTags].ti_Data = (ULONG)GList[i].PVal;
            NumTags++;
            Tags[NumTags].ti_Tag = GTMX_Active;
            Tags[NumTags].ti_Data = (ULONG)GList[i].IVal;
            NumTags++;
            break;
        case G_CYCLE :
            AddGad = CYCLE_KIND;
            IDCMP |= CYCLEIDCMP;
            Tags[NumTags].ti_Tag = GTCY_Labels;
            Tags[NumTags].ti_Data = (ULONG)GList[i].PVal;
            NumTags++;
            Tags[NumTags].ti_Tag = GTCY_Active;
            Tags[NumTags].ti_Data = (ULONG)GList[i].IVal;
            NumTags++;
            break;
        case G_STRING :
            AddGad = STRING_KIND;
            IDCMP |= STRINGIDCMP;
            Tags[NumTags].ti_Tag = GTST_String;
            Tags[NumTags].ti_Data = (ULONG)GList[i].PVal;
            NumTags++;
            if( GList[i].ISize ) {
                Tags[NumTags].ti_Tag = GTST_MaxChars;
                Tags[NumTags].ti_Data = (ULONG)GList[i].ISize;
                NumTags++;
            }
            if( GList[i].Flags & S_SELECTED ) {
                Glob->ActiveGad = i;
            }
            break;
        case G_INTEGER :
            AddGad = INTEGER_KIND;
            IDCMP |= INTEGERIDCMP;
            Tags[NumTags].ti_Tag = GTIN_Number;
            Tags[NumTags].ti_Data = (ULONG)GList[i].IVal;
            NumTags++;
            if( GList[i].ISize ) {
                Tags[NumTags].ti_Tag = GTIN_MaxChars;
                Tags[NumTags].ti_Data = (ULONG)GList[i].ISize;
                NumTags++;
            }
            if( GList[i].Flags & S_SELECTED ) {
                Glob->ActiveGad = i;
            }
            break;
        case G_LIST :
            if( New->MyList )   break;
            New->MyList = MakeList( GList[i].PVal );
            if( !New->MyList )  break;
            AddGad = LISTVIEW_KIND;
            IDCMP |= INTEGERIDCMP;
            Tags[NumTags].ti_Tag = GTLV_Labels;
            Tags[NumTags].ti_Data = (ULONG)New->MyList;
            NumTags++;
            Tags[NumTags].ti_Tag = GTLV_ShowSelected;
            Tags[NumTags].ti_Data = 0;
            NumTags++;
            Tags[NumTags].ti_Tag = GTLV_Selected;
            Tags[NumTags].ti_Data = GList[i].IVal;
            NumTags++;
            /* TBD: We need to save more than one list... */
            break;
        case G_HVAL_0 :
        case G_VVAL_0 :
        case G_HVAL_1 :
        case G_VVAL_1 :
            AddGad = SLIDER_KIND;
            IDCMP |= SLIDERIDCMP;
            Tags[NumTags].ti_Tag = PGA_Freedom;
            if( ((GList[i].Flags & F_TYPE) == G_HVAL_0) ||
                ((GList[i].Flags & F_TYPE) == G_HVAL_1) )
            {
                Tags[NumTags].ti_Data = LORIENT_HORIZ;
            }
            else {
                Tags[NumTags].ti_Data = LORIENT_VERT;
            }
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_Min;
            if( ((GList[i].Flags & F_TYPE) == G_HVAL_0) ||
                ((GList[i].Flags & F_TYPE) == G_VVAL_0) )
            {
                Tags[NumTags].ti_Data = 0;
            }
            else {
                Tags[NumTags].ti_Data = 1;
            }
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_Max;
            Tags[NumTags].ti_Data = GList[i].ISize;
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_Level;
            Tags[NumTags].ti_Data = GList[i].IVal;
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_LevelFormat;
            Tags[NumTags].ti_Data = (long)"%ld";
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_MaxLevelLen;
            if( GList[i].ISize < 10 ) {
                Tags[NumTags].ti_Data = 1;
            }
            else if( GList[i].ISize < 100 ) {
                Tags[NumTags].ti_Data = 2;
            }
            else if( GList[i].ISize < 1000 ) {
                Tags[NumTags].ti_Data = 3;
            }
            else if( GList[i].ISize < 10000 ) {
                Tags[NumTags].ti_Data = 4;
            }
            else if( GList[i].ISize < 100000 ) {
                Tags[NumTags].ti_Data = 5;
            }
            else if( GList[i].ISize < 1000000 ) {
                Tags[NumTags].ti_Data = 6;
            }
            else if( GList[i].ISize < 10000000 ) {
                Tags[NumTags].ti_Data = 7;
            }
            else if( GList[i].ISize < 100000000 ) {
                Tags[NumTags].ti_Data = 8;
            }
            else if( GList[i].ISize < 1000000000 ) {
                Tags[NumTags].ti_Data = 9;
            }
            else {
                Tags[NumTags].ti_Data = 10;
            }
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_LevelPlace;
            switch( GList[i].Flags & F_LABEL ) {
            case L_RIGHT : Tags[NumTags].ti_Data = PLACETEXT_LEFT; break;
            case L_ABOVE : Tags[NumTags].ti_Data = PLACETEXT_BELOW; break;
            case L_BELOW : Tags[NumTags].ti_Data = PLACETEXT_ABOVE; break;
            case L_LEFT :
            default :      Tags[NumTags].ti_Data = PLACETEXT_RIGHT;  break;
            }
            NumTags++;
            Tags[NumTags].ti_Tag = GA_RelVerify;
            Tags[NumTags].ti_Data = 1;
            NumTags++;
            break;
        case G_HSLIDE :
        case G_VSLIDE :
            AddGad = SCROLLER_KIND;
            IDCMP |= SLIDERIDCMP;
            Tags[NumTags].ti_Tag = PGA_Freedom;
            if( (GList[i].Flags & F_TYPE) == G_HSLIDE ) {
                Tags[NumTags].ti_Data = LORIENT_HORIZ;
            }
            else {
                Tags[NumTags].ti_Data = LORIENT_VERT;
            }
            NumTags++;
            Tags[NumTags].ti_Tag = GTSC_Total;
            Tags[NumTags].ti_Data = 65535;
            NumTags++;
            Tags[NumTags].ti_Tag = GTSC_Top;
            Tags[NumTags].ti_Data = GList[i].IVal;
            NumTags++;
            Tags[NumTags].ti_Tag = GTSC_Visible;
            Tags[NumTags].ti_Data = GList[i].ISize;
            NumTags++;
            Tags[NumTags].ti_Tag = GA_RelVerify;
            Tags[NumTags].ti_Data = 1;
            NumTags++;
            break;
        case G_LINE :
            /* TBD */
            break;
        case G_LABEL :
            Gad.ng_GadgetText = 0;
            AddGad = TEXT_KIND;
            Tags[NumTags].ti_Tag = GTTX_Text;
            Tags[NumTags].ti_Data = (ULONG)GList[i].Label;
            NumTags++;
            break;
        default :
            goto Error;
        }

        /* Override defaults if set... */
        switch( GList[i].Flags & F_LABEL ) {
        case L_IN :     Gad.ng_Flags = PLACETEXT_IN;    break;
        case L_LEFT :   Gad.ng_Flags = PLACETEXT_LEFT;  break;
        case L_RIGHT :  Gad.ng_Flags = PLACETEXT_RIGHT; break;
        case L_ABOVE :  Gad.ng_Flags = PLACETEXT_ABOVE; break;
        case L_BELOW :  Gad.ng_Flags = PLACETEXT_BELOW; break;
        }

        if( AddGad ) {
            Tags[NumTags].ti_Tag = TAG_END;
            Curr = CreateGadgetA( AddGad, Curr, &Gad, Tags );
            GList[i].ReqData = Curr;

            /* KLUDGE KLUDGE KLUDGE */
            /* This code is to patch up the GADGIMMEDIATE flag for strings */
            if( Curr && (GadToolsBase->lib_Version <= 37) ) {
                switch( GList[i].Flags & F_TYPE ) {
                case G_INTEGER :
                case G_STRING :
                    Curr->Activation |= GACT_IMMEDIATE;
                    break;
                }
            }
        }
        else {
            GList[i].ReqData = 0;
        }
    }

    if( !Curr ) goto Error;

    /* Open window */
    Glob->Win = OpenWindowTags( (struct NewWindow *)0,
                                WA_Title,       GList[0].Label,
                                WA_DragBar,     1,
                                WA_DepthGadget, 1,
                                WA_Activate,    1,
                                WA_SimpleRefresh, 1,
                                WA_Left,        GList[0].Left,
                                WA_Top,         GList[0].Top,
                                WA_Width,       GList[0].Width +
                                                LeftAdjust +
                                                RightAdjust,
                                WA_Height,      GList[0].Height +
                                                TopAdjust +
                                                BotAdjust,
                                WA_IDCMP,       IDCMP_CLOSEWINDOW |
                                                IDCMP_REFRESHWINDOW |
                                                IDCMP_MOUSEBUTTONS |
                                                IDCMP_MOUSEMOVE |
                                                IDCMP_RAWKEY |
                                                IDCMP_VANILLAKEY |
                                                IDCMP_GADGETDOWN |
                                                IDCMP,
                                WA_CloseGadget, TRUE,
                                WA_Gadgets,     Glob->IntuiGads,
                                !MyIntScr ? TAG_END : WA_CustomScreen,
                                        MyIntScr,
                                TAG_END );
    if( !Glob->Win )    goto Error;
    Glob->Win->RPort->Mask = 3;

    GT_RefreshWindow( Glob->Win, NULL );
    if( (GList[0].Flags & C_REDRAW) && GList[0].Callback ) {
        (*GList[0].Callback)( C_REDRAW, GList, 0, 0, 0 );
    }
    if( Glob->HasWork ) {
        for( i = 1; i < NumGads; i++ ) {
            if( (GList[i].Flags & C_REDRAW) && GList[i].Callback ) {
                (*GList[i].Callback)( C_REDRAW, GList, i, 0, 0 );
            }
        }
    }

    if( Glob->ActiveGad ) {
        ActivateGadget( GList[Glob->ActiveGad].ReqData, Glob->Win, (void *)0 );
    }

    /* Handle events */
    Done = 0;
    while( !Done ) {
        Wait( 1<<Glob->Win->UserPort->mp_SigBit );
        while( Msg = GT_GetIMsg( Glob->Win->UserPort ) ) {
            Vals = *Msg;
            GT_ReplyIMsg( Msg );

            switch( Vals.Class ) {
            case IDCMP_MOUSEMOVE :
                if( !Glob->HasWork )    break;
                i = Glob->ActiveGad;
                if( !i )        break;
                if( (GList[i].Flags & C_MOVE) && GList[i].Callback ) {
                    (*GList[i].Callback)( C_MOVE, GList, i, 0, 0 );
                }
                break;

            case IDCMP_MOUSEBUTTONS :
                i = Glob->ActiveGad;
                Glob->ActiveGad = 0;
                if( Vals.Code == SELECTUP ) {
                    if( (GList[i].Flags & C_RELEASE) &&
                        ((GList[i].Flags & F_TYPE) == G_WORK) &&
                        GList[i].Callback )
                    {
                        (*GList[i].Callback)( C_RELEASE, GList, i,
                                                Vals.MouseX, Vals.MouseY );
                    }
                    break;
                }
                if( Vals.Code != SELECTDOWN )   break;

                /* Get string info... */
                switch( GList[i].Flags & F_TYPE ) {
                case G_INTEGER :
                case G_STRING :
                    Curr = GList[i].ReqData;
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    if( (GList[i].Flags & F_TYPE) == G_INTEGER ) {
                        GList[i].IVal = Str->LongInt;
                    }
                    else {
                        strcpy( (char *)GList[i].PVal, Str->Buffer );
                    }
                    if( (GList[i].Flags & C_RELEASE) && GList[i].Callback ) {
                        (*GList[i].Callback)( C_RELEASE, GList, i, 0, 0 );
                    }
                    break;
                }

                for( i = 1; i < NumGads; i++ ) {
                    if( (Vals.MouseX >= GList[i].ALeft) &&
                        (Vals.MouseY >= GList[i].ATop) &&
                        (Vals.MouseX <= (GList[i].ALeft+GList[i].AWidth)) &&
                        (Vals.MouseY <= (GList[i].ATop+GList[i].AHeight)) )
                    {
                        if(     (GList[i].Flags & C_SELECT) &&
                                (GList[i].Callback)     )
                        {
                            (*GList[i].Callback)( C_SELECT, GList, i,
                                                Vals.MouseX, Vals.MouseY );
                        }
                        Glob->ActiveGad = i;
                        break;
                    }
                }
                break;

            case IDCMP_CLOSEWINDOW :
                Done = 1;
                Res = 0;
                break;

            case IDCMP_REFRESHWINDOW :
                GT_BeginRefresh( Glob->Win );
                if( (GList[0].Flags & C_REDRAW) && GList[0].Callback ) {
                    (*GList[0].Callback)( C_REDRAW, GList, 0, 0, 0 );
                }
                if( Glob->HasWork ) {
                    for( i = 1; i < NumGads; i++ ) {
                        if( (GList[i].Flags & C_REDRAW) &&GList[i].Callback ) {
                            (*GList[i].Callback)( C_REDRAW, GList, i, 0, 0 );
                        }
                    }
                }
                GT_EndRefresh( Glob->Win, TRUE );
                break;

            case IDCMP_RAWKEY :
                if( Vals.Code == HELPKEY ) {
                    /* TBD: Do HELP action */
                }
                break;

            case IDCMP_VANILLAKEY :
                if( Vals.Code == '\n' ) {
                    /* OK */
                    Res = 1;
                    Done = 1;
                }
                else if( Vals.Code == '\033' ) {
                    /* Cancel */
                    Res = 0;
                    Done = 1;
                }
                else {
                    /* TBD: Check for gadget equivs */
                }
                break;

            case IDCMP_GADGETDOWN :
                /* Get string info... */
                i = Glob->ActiveGad;
                switch( GList[i].Flags & F_TYPE ) {
                case G_INTEGER :
                case G_STRING :
                    Curr = GList[i].ReqData;
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    if( (GList[i].Flags & F_TYPE) == G_INTEGER ) {
                        GList[i].IVal = Str->LongInt;
                    }
                    else {
                        strcpy( (char *)GList[i].PVal, Str->Buffer );
                    }
                    if( (GList[i].Flags & C_RELEASE) && GList[i].Callback ) {
                        (*GList[i].Callback)( C_RELEASE, GList, i, 0, 0 );
                    }
                    break;
                }

                Curr = (struct Gadget *)Vals.IAddress;
                i = Curr->GadgetID;
                if( i <= 0 )    break;
                Glob->ActiveGad = i;

                switch( GList[i].Flags & F_TYPE ) {
                case G_HVAL_0 :
                case G_VVAL_0 :
                case G_HVAL_1 :
                case G_VVAL_1 :
                case G_HSLIDE :
                case G_VSLIDE :
                case G_RADIO :
                    GList[i].IVal = Vals.Code;
                    break;
                }
                if( (GList[i].Flags & C_SELECT) && GList[i].Callback ){
                    (*GList[i].Callback)( C_SELECT, GList, i, 0, 0 );
                }
                if( (GList[i].Flags & F_TYPE) == G_RADIO ) {
                    if( (GList[i].Flags & C_RELEASE) && GList[i].Callback ) {
                        (*GList[i].Callback)( C_RELEASE, GList, i, 0, 0 );
                    }
                }
                break;

            case IDCMP_GADGETUP :
                Curr = (struct Gadget *)Vals.IAddress;
                i = Curr->GadgetID;
                Glob->ActiveGad = 0;

                if( (i <= 0) || (i >= Glob->NumGads) )  break;

                switch( GList[i].Flags & F_TYPE ) {
                case G_HVAL_0 :
                case G_VVAL_0 :
                case G_HVAL_1 :
                case G_VVAL_1 :
                case G_HSLIDE :
                case G_VSLIDE :
                case G_CYCLE :
                case G_LIST :
                    GList[i].IVal = Vals.Code;
                    break;
                case G_TOGGLE :
                    if( Curr->Flags & GFLG_SELECTED ) {
                        GList[i].Flags |= S_SELECTED;
                    }
                    else {
                        GList[i].Flags &= ~S_SELECTED;
                    }
                    break;
                case G_STRING :
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    strcpy( (char *)GList[i].PVal, Str->Buffer );
                    Curr = 0;
                    for( j = i+1; (j < NumGads) && !Curr; j++ ) {
                        if( GList[j].Flags & S_DISABLED )       continue;
                        if(     ((GList[j].Flags & F_TYPE) == G_STRING) ||
                                ((GList[j].Flags & F_TYPE) == G_INTEGER) )
                        {
                            Curr = GList[j].ReqData;
                        }
                    }
                    for( j = 1; (j < i) && !Curr; j++ ) {
                        if( GList[j].Flags & S_DISABLED )       continue;
                        if(     ((GList[j].Flags & F_TYPE) == G_STRING) ||
                                ((GList[j].Flags & F_TYPE) == G_INTEGER) )
                        {
                            Curr = GList[j].ReqData;
                        }
                    }
                    if( Curr ) {
                        ActivateGadget( Curr, Glob->Win, (void *)0 );
                    }
                    break;
                case G_INTEGER:
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    GList[i].IVal = Str->LongInt;
                    Curr = 0;
                    for( j = i+1; (j < NumGads) && !Curr; j++ ) {
                        if( GList[j].Flags & S_DISABLED )       continue;
                        if(     ((GList[j].Flags & F_TYPE) == G_STRING) ||
                                ((GList[j].Flags & F_TYPE) == G_INTEGER) )
                        {
                            Curr = GList[j].ReqData;
                        }
                    }
                    for( j = 1; (j < i) && !Curr; j++ ) {
                        if( GList[j].Flags & S_DISABLED )       continue;
                        if(     ((GList[j].Flags & F_TYPE) == G_STRING) ||
                                ((GList[j].Flags & F_TYPE) == G_INTEGER) )
                        {
                            Curr = GList[j].ReqData;
                        }
                    }
                    if( Curr ) {
                        ActivateGadget( Curr, Glob->Win, (void *)0 );
                    }
                    break;
                case G_ICON :
                case G_ARROW :
                    /* TBD */
                    break;
                }
                if( (GList[i].Flags & C_RELEASE) && GList[i].Callback ){
                    (*GList[i].Callback)( C_RELEASE, GList, i, 0, 0 );
                }
                if( GList[i].Flags & M_OK ) {
                    Done = 1;
                    Res = 1;
                }
                if( GList[i].Flags & M_CANCEL ) {
                    Done = 1;
                    Res = 0;
                }
                break;
            }
        }
    }

Error :
    /* Clean up */
    if( Scr && !MyIntScr ) {
        UnlockPubScreen( NULL, Scr );
    }

    if( New && New->MyList ) {
        /* TBD: Free a list of these... */
        FreeExecList( New->MyList );
    }
    if( New && New->Win ) {
        CloseWindow( New->Win );
    }
    if( New && New->IntuiGads ) {
        FreeGadgets( New->IntuiGads );
    }
    if( New && New->VisualInfo ) {
        FreeVisualInfo( New->VisualInfo );
    }
    if( New ) {
        New = Glob->Next;
        free( Glob );
        Glob = New;
    }

    return Res;
}


void *GetGadWin( ReqGadget *GList )
{
    struct StaticReq
        *Req;

    for( Req = Glob; Req; Req = Req->Next ) {
        if( Req->GList == GList ) {
            return Req->Win;
        }
    }
    return 0;
}


int ModifyGad( ReqGadget *GList, int i )
{
    int
        Activate, NumTags;
    static struct TagItem
        Tags[8];
    struct List
        *SaveList;

    Activate = 0;
    NumTags = 0;

    /* Always toggle enabled/disabled */
    Tags[NumTags].ti_Tag = GA_Disabled;
    Tags[NumTags].ti_Data = (GList[i].Flags & S_DISABLED) != 0;
    NumTags++;

    switch( GList[i].Flags & F_TYPE ) {
    case G_ICON :
    case G_ARROW :
        /* TBD */
        break;
    case G_TOGGLE :
        Tags[NumTags].ti_Tag = GTCB_Checked;
        Tags[NumTags].ti_Data = (GList[i].Flags & S_SELECTED) != 0;
        NumTags++;
        break;
    case G_RADIO :
        Tags[NumTags].ti_Tag = GTMX_Active;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        break;
    case G_CYCLE :
        Tags[NumTags].ti_Tag = GTCY_Labels;
        Tags[NumTags].ti_Data = (ULONG)GList[i].PVal;
        NumTags++;
        Tags[NumTags].ti_Tag = GTCY_Active;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        break;
    case G_STRING :
        if( GList[i].Flags & S_SELECTED )       Activate = 1;
        Tags[NumTags].ti_Tag = GTST_String;
        Tags[NumTags].ti_Data = (ULONG)GList[i].PVal;
        NumTags++;
        break;
    case G_INTEGER :
        if( GList[i].Flags & S_SELECTED )       Activate = 1;
        Tags[NumTags].ti_Tag = GTIN_Number;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        break;
    case G_LIST :
        Tags[NumTags].ti_Tag = GTLV_Selected;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        SaveList = Glob->MyList;
        Glob->MyList = MakeList( GList[i].PVal );
        if( Glob->MyList ) {
            Tags[NumTags].ti_Tag = GTLV_Labels;
            Tags[NumTags].ti_Data = (ULONG)Glob->MyList;
            NumTags++;
        }
        if( SaveList ) {
            FreeExecList( SaveList );
        }
        break;
    case G_HVAL_0 :
    case G_VVAL_0 :
    case G_HVAL_1 :
    case G_VVAL_1 :
        Tags[NumTags].ti_Tag = GTSL_Level;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        Tags[NumTags].ti_Tag = GTSL_Max;
        Tags[NumTags].ti_Data = GList[i].ISize;
        NumTags++;
        break;
    case G_HSLIDE :
    case G_VSLIDE :
        Tags[NumTags].ti_Tag = GTSC_Top;
        Tags[NumTags].ti_Data = GList[i].IVal;
        NumTags++;
        Tags[NumTags].ti_Tag = GTSC_Visible;
        Tags[NumTags].ti_Data = GList[i].ISize;
        NumTags++;
        break;
    case G_LABEL :
        Tags[NumTags].ti_Tag = GTTX_Text;
        Tags[NumTags].ti_Data = (ULONG)GList[i].Label;
        NumTags++;
        break;
    }

    Tags[NumTags].ti_Tag = TAG_END;
    GT_SetGadgetAttrsA( GList[i].ReqData, Glob->Win, 0, Tags );

    if( Activate ) {
        ActivateGadget( GList[i].ReqData, Glob->Win, (void *)0 );
    }
    return 1;
}

void Error( char *String, char *OK )
{
    static ReqGadget
        GList[] = {
            { 150, 75, 300, 36 },                       /* Window */
            {  20, 20,  64, 12, G_BUTTON|M_OK },        /* OK button */
            {   4,  4, 290, 12, G_LABEL },              /* Prompt area */
        };

    GList[1].Label = OK; GList[2].Label = String;
    (void)GetRequest( GList, 3 );
}


int GetString( char *Prompt, char *OK, char *Cancel, char *Buff, int BuffLen )
{
    static ReqGadget
        GList[] = {
            { 150, 75, 300, 52 },                       /* Window */
            {  20, 36,  64, 12, G_BUTTON|M_OK },        /* OK button */
            { 200, 36,  64, 12, G_BUTTON|M_CANCEL },    /* Cancel button */
            {   4,  4, 290, 12, G_LABEL },              /* Prompt area */
            {   4, 20, 290, 12, G_STRING|S_SELECTED|M_OK },/* Text area */
        };

    GList[1].Label = OK; GList[2].Label = Cancel; GList[3].Label = Prompt;
    GList[4].ISize = BuffLen; GList[4].PVal = Buff;

    if( BuffLen )
        return GetRequest( GList, 5 );
    else
        return GetRequest( GList, 4 );
}


static int WildFunc( long Mask, void *Object )
{
    char
        *strrchr(), *dotinfo;
    struct AnchorPath
        *Info;

    if( Mask == FILF_DOWILDFUNC ) {
        Info = (struct AnchorPath *)Object;
        dotinfo = strrchr( Info->ap_Info.fib_FileName, '.' );
        if( !dotinfo )  return 0;
        if( stricmp( dotinfo, ".info" ) == 0 )  return 1;
        return 0;
    }
    return 0;
}


int GetFileName( char *Dir, char *File, char *Prompt )
{
    struct FileRequester
        *Req;
    int
        res;
    static struct TagItem
        Tags[] = {
            {ASL_Hail},
            {ASL_HookFunc},
            {ASL_File},
            {ASL_Dir},
            {ASL_FuncFlags},
            {ASL_Window},
            {TAG_DONE}
        };

    if( !AslBase )      return -1;
    Req = AllocFileRequest();
    if( !Req )  return -1;

    Tags[0].ti_Data = (ULONG)Prompt;
    Tags[1].ti_Data = (ULONG)WildFunc;
    Tags[2].ti_Data = (ULONG)File;
    Tags[3].ti_Data = (ULONG)Dir;
    Tags[4].ti_Data = FILF_DOWILDFUNC;

    if( MyIntWin ) {
        Tags[5].ti_Data = (ULONG)MyIntWin;
    }
    else {
        Tags[5].ti_Tag = TAG_DONE;
    }

    res = AslRequest( Req, Tags );
    strcpy( File, Req->rf_File );
    strcpy( Dir, Req->rf_Dir );
    FreeAslRequest( Req );

    return !!res;
}


/*** EOF request.c ***/
