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
#include "request.h"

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
    GadToolsBase = OpenLibrary( "gadtools.library", 37L );
    if( !GadToolsBase ) return 0;
    return 1;
}

void TermRequest( void )
{
    if( GadToolsBase )  CloseLibrary( GadToolsBase );
    GadToolsBase = 0;
}

static void FreeExecList( struct List *List )
{
    struct Node
        *Curr, *Next;

    Curr = List->lh_Head;
    while( Next = Curr->ln_Succ ) {
        nfree( Curr );
        Curr = Next;
    }
    nfree( List );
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
    Res = nalloc( sizeof(struct List) );
    NewList( Res );

    for( i = 0; NameList[i]; i++ ) {
        Node = nalloc( sizeof(struct Node) );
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
        Bit, BitGot,
        LeftAdjust, RightAdjust, TopAdjust, BotAdjust,
        Done, NumTags, i, n, Res;
    struct StringInfo
        *Str;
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
    char
        s[10];

    /* Get current default screen */
    MyIntScr = LockPubScreen( ScreenName );
    if( ScreenName && !MyIntScr ) {
        MyIntScr = LockPubScreen( (char *)0 );
        ScreenName = 0;
    }
    if( !MyIntScr )     return -1;

    Res = -1;
    LeftAdjust = MyIntScr->WBorLeft;
    RightAdjust = MyIntScr->WBorRight;
    TopAdjust = MyIntScr->WBorTop + MyIntScr->Font->ta_YSize + 1;
    BotAdjust = MyIntScr->WBorBottom;

    /* Set up new global structure */
    New = nalloc( sizeof(struct StaticReq) );
    if( !New )  goto Error;
    New->Next = Glob;
    Glob = New;

    New->Win = 0;
    New->GList = GList;
    New->ActiveGad = 0;
    New->NumGads = NumGads;
    New->MyList = 0;
    New->VisualInfo = GetVisualInfo( MyIntScr, TAG_END );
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
        case G_BUTTON :
            Gad.ng_Flags = PLACETEXT_IN;
            AddGad = BUTTON_KIND;
            IDCMP |= BUTTONIDCMP;
            break;
        case G_TOGGLE :
            AddGad = CHECKBOX_KIND;
            Gad.ng_Flags = PLACETEXT_RIGHT;
            IDCMP |= CHECKBOXIDCMP;
            if( GList[i].IVal ) {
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
            if( GList[i].Flags & S_ACTIVE ) {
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
            if( GList[i].Flags & S_ACTIVE ) {
                Glob->ActiveGad = i;
            }
            break;
        case G_LIST :
            if( New->MyList )   break;
            New->MyList = MakeList( GList[i].PVal );
            if( !New->MyList )  break;
            AddGad = LISTVIEW_KIND;
            IDCMP |= LISTVIEWIDCMP;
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
            Tags[NumTags].ti_Tag = GTSL_MaxLevelLen;
            if( GList[i].ISize < 10 ) {
                Tags[NumTags].ti_Data = n = 1;
            }
            else if( GList[i].ISize < 100 ) {
                Tags[NumTags].ti_Data = n = 2;
            }
            else if( GList[i].ISize < 1000 ) {
                Tags[NumTags].ti_Data = n = 3;
            }
            else if( GList[i].ISize < 10000 ) {
                Tags[NumTags].ti_Data = n = 4;
            }
            else if( GList[i].ISize < 100000 ) {
                Tags[NumTags].ti_Data = n = 5;
            }
            else if( GList[i].ISize < 1000000 ) {
                Tags[NumTags].ti_Data = n = 6;
            }
            else if( GList[i].ISize < 10000000 ) {
                Tags[NumTags].ti_Data = n = 7;
            }
            else if( GList[i].ISize < 100000000 ) {
                Tags[NumTags].ti_Data = n = 8;
            }
            else if( GList[i].ISize < 1000000000 ) {
                Tags[NumTags].ti_Data = n = 9;
            }
            else {
                Tags[NumTags].ti_Data = n = 10;
            }
            NumTags++;
            /* TBD: This sorta implies that all sliders in a window */
            /* have the same max val... */
            sprintf( s, "%%%dld", n );
            Tags[NumTags].ti_Tag = GTSL_LevelFormat;
            Tags[NumTags].ti_Data = (long)s;
            NumTags++;
            Tags[NumTags].ti_Tag = GTSL_LevelPlace;

            if( ((GList[i].Flags & F_TYPE) == G_HVAL_0) ||
                ((GList[i].Flags & F_TYPE) == G_HVAL_1) )
            {
                Tags[NumTags].ti_Data = PLACETEXT_RIGHT;
            }
            else {
                Tags[NumTags].ti_Data = PLACETEXT_ABOVE;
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

        if( AddGad ) {
            Tags[NumTags].ti_Tag = TAG_END;
            Curr = CreateGadgetA( AddGad, Curr, &Gad, Tags );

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

        GList[i].ReqData = Curr;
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
                                                IDCMP_VANILLAKEY |
                                                IDCMP_GADGETDOWN |
                                                IDCMP,
                                WA_CloseGadget, TRUE,
                                WA_Gadgets,     Glob->IntuiGads,
                                WA_PubScreen,   MyIntScr,
                                TAG_END );
    if( !Glob->Win )    goto Error;
    Glob->Win->RPort->Mask = 3;

    GT_RefreshWindow( Glob->Win, NULL );

    if( Glob->ActiveGad ) {
        ActivateGadget( GList[Glob->ActiveGad].ReqData, Glob->Win, (void *)0 );
    }

    /* Handle events */
    Done = 0;
    Bit = 1<<Glob->Win->UserPort->mp_SigBit;
    while( !Done ) {
        BitGot = Wait( Bit );

        if( !(BitGot & Bit) )   continue;

        while( Msg = GT_GetIMsg( Glob->Win->UserPort ) ) {
            Vals = *Msg;
            GT_ReplyIMsg( Msg );

            switch( Vals.Class ) {

            case IDCMP_MOUSEBUTTONS :
                i = Glob->ActiveGad;
                Glob->ActiveGad = 0;
                if( Vals.Code == SELECTUP ) {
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
                    break;
                }

                for( i = 1; i < NumGads; i++ ) {
                    if( (Vals.MouseX >= GList[i].ALeft) &&
                        (Vals.MouseY >= GList[i].ATop) &&
                        (Vals.MouseX <= (GList[i].ALeft+GList[i].AWidth)) &&
                        (Vals.MouseY <= (GList[i].ATop+GList[i].AHeight)) )
                    {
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
                GT_EndRefresh( Glob->Win, TRUE );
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
                break;

            case IDCMP_GADGETUP :
                Curr = (struct Gadget *)Vals.IAddress;
                i = Curr->GadgetID;
                Glob->ActiveGad = 0;
                if( i <= 0 )    break;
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
                        GList[i].IVal = 1;
                    }
                    else {
                        GList[i].IVal = 0;
                    }
                    break;
                case G_STRING :
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    strcpy( (char *)GList[i].PVal, Str->Buffer );
                    break;
                case G_INTEGER:
                    Str = (struct StringInfo *)Curr->SpecialInfo;
                    GList[i].IVal = Str->LongInt;
                    break;
                }
                if( GList[i].Flags & M_OK ) {
                    Done = 1;
                    Res = i;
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
    if( MyIntScr ) {
        UnlockPubScreen( NULL, MyIntScr );
    }

    if( New && New->MyList ) {
        /* TBD: Free a list of these... */
        FreeExecList( New->MyList );
    }
    if( New && New->Win ) {
        New->Win->RPort->Mask = 255;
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
        nfree( Glob );
        Glob = New;
    }

    return Res;
}


/*** EOF request.c ***/
