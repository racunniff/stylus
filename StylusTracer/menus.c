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
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>

#define CHAR_WIDTH      8
#define CHAR_HEIGHT     10
#define ITEM_WIDTH      140

#define FG_COLOR        1
#define BACKFILL        2

struct Menu *CreateStrip( char *Name0 )
{
    struct Menu
        *Result;

    Result = (struct Menu *)AllocMem(   sizeof( struct Menu ),
                                        MEMF_PUBLIC | MEMF_CLEAR );
    if( !Result ) {
        return 0;
    }

    Result->Flags = MENUENABLED;
    Result->MenuName = Name0;
    Result->Width = CHAR_WIDTH * (strlen(Name0) + 2);
    Result->Height = CHAR_HEIGHT;
    return Result;
}


int AddMenu( struct Menu *Strip, char *Name )
{
   struct Menu
        *Curr, *Result;
    int
        Col, Count;

    Result = (struct Menu *)AllocMem(   sizeof( struct Menu ),
                                        MEMF_PUBLIC | MEMF_CLEAR );
    if( !Result ) {
        return -1;
    }

    Result->Flags = MENUENABLED;
    Result->MenuName = Name;
    Result->Width = CHAR_WIDTH * (strlen(Name) + 2);
    Result->Height = CHAR_HEIGHT;
    for(        Col = 0, Count = 0,  Curr=Strip;
                Curr->NextMenu;
                Count++, Curr = Curr->NextMenu )
    {
        Col += Curr->Width;
    }
    Col += Curr->Width;

    Result->LeftEdge = Col;
    Curr->NextMenu = Result;

    return Count + 1;
}


int AddItem( struct Menu *Strip, int Which, char *Name, int Key )
{
    int
        Row;
    struct MenuItem
        *Curr, *Res;
    struct IntuiText
        *Text;

    for( ; Strip && Which; Strip = Strip->NextMenu, Which-- )
        /* NOTHING */;
    if( !Strip ) {
        return -1;
    }

    Text = (struct IntuiText *)AllocMem(        sizeof(struct IntuiText),
                                                MEMF_PUBLIC | MEMF_CLEAR );
    if( !Text ) {
        return -1;
    }

    if( SysVers >= VERSION_3_0 ) {
        Text->FrontPen = FG_COLOR;
        Text->BackPen = BACKFILL;
    }
    else {
        Text->FrontPen = BACKFILL;
        Text->BackPen = FG_COLOR;
    }
    Text->DrawMode = JAM2;
    Text->IText = Name;

    Res = (struct MenuItem *)AllocMem(  sizeof(struct MenuItem),
                                        MEMF_PUBLIC | MEMF_CLEAR );
    if( !Res ) {
        FreeMem( Text, sizeof(struct IntuiText) );
        return -1;
    }
    Res->Width = ITEM_WIDTH;
    Res->Height = CHAR_HEIGHT + 1;
    Res->Flags = ITEMTEXT | ITEMENABLED | HIGHCOMP | (Key ? COMMSEQ : 0);
    Res->ItemFill = (APTR)Text;
    Res->Command = Key;

    for(        Row = 0, Curr = Strip->FirstItem;
                Curr && Curr->NextItem;
                Row++, Curr = Curr->NextItem )
        /* NOTHING */;

    if( Curr ) {
        Curr->NextItem = Res;
        Row += 1;
    }
    else {
        Strip->FirstItem = Res;
    }

#if 0
    if( Row > 15 ) {
        Res->LeftEdge = ITEM_WIDTH + 2*CHAR_HEIGHT;
        Res->TopEdge = (Row - 15) * (CHAR_HEIGHT + 1);
    }
    else {
#endif
        Res->TopEdge = Row * (CHAR_HEIGHT + 1);
#if 0
    }
#endif
    return Row;
}


int AddSubItem( struct Menu *Strip, int Which, int INum, char *Name, int Key )
{
    int
        Row;
    struct MenuItem
        *Item, *Curr, *Res;
    struct IntuiText
        *Text;

    /* Find menu */
    for( ; Strip && Which; Strip = Strip->NextMenu, Which-- )
        /* NOTHING */;
    if( !Strip ) {
        return -1;
    }

    /* Find item */
    for(        Row = 0, Item = Strip->FirstItem;
                Item && (Row < INum);
                Row++, Item = Item->NextItem )
        /* NOTHING */;
    if( !Item ) {
        /* No such row */
        return -1;
    }

    Text = (struct IntuiText *)AllocMem(        sizeof(struct IntuiText),
                                                MEMF_PUBLIC | MEMF_CLEAR );
    if( !Text ) {
        return -1;
    }

    if( SysVers >= VERSION_3_0 ) {
        Text->FrontPen = FG_COLOR;
        Text->BackPen = BACKFILL;
    }
    else {
        Text->FrontPen = BACKFILL;
        Text->BackPen = FG_COLOR;
    }
    Text->DrawMode = JAM2;
    Text->IText = Name;

    Res = (struct MenuItem *)AllocMem(  sizeof(struct MenuItem),
                                        MEMF_PUBLIC | MEMF_CLEAR );
    if( !Res ) {
        FreeMem( Text, sizeof(struct IntuiText) );
        return -1;
    }
    Res->Width = ITEM_WIDTH;
    Res->Height = CHAR_HEIGHT + 1;
    Res->Flags = ITEMTEXT | ITEMENABLED | HIGHCOMP | (Key ? COMMSEQ : 0);
    Res->ItemFill = (APTR)Text;
    Res->Command = Key;

    /* Get to the end of the list */
    for(        Row = 0, Curr = Item->SubItem;
                Curr && Curr->NextItem;
                Row++, Curr = Curr->NextItem )
        /* NOTHING */;
    if( Curr ) {
        Curr->NextItem = Res;
        Row += 1;
    }
    else {
        Item->SubItem = Res;
    }

    Res->LeftEdge = ITEM_WIDTH - 8*CHAR_HEIGHT;
    Res->TopEdge = Row * (CHAR_HEIGHT + 1);

    return Row;
}


int AddDivider( struct Menu *Strip, int Which )
{
    int
        Row;
    char
        *Name = "----------------";
    struct MenuItem
        *Curr, *Res;
    struct IntuiText
        *Text;

    for( ; Strip && Which; Strip = Strip->NextMenu, Which-- )
        /* NOTHING */;
    if( !Strip ) {
        return -1;
    }

    Text = (struct IntuiText *)AllocMem(        sizeof(struct IntuiText),
                                                MEMF_PUBLIC | MEMF_CLEAR );
    if( !Text ) {
        return -1;
    }

    if( SysVers >= VERSION_3_0 ) {
        Text->FrontPen = FG_COLOR;
        Text->BackPen = BACKFILL;
    }
    else {
        Text->FrontPen = BACKFILL;
        Text->BackPen = FG_COLOR;
    }
    Text->DrawMode = JAM2;
    Text->IText = Name;

    Res = (struct MenuItem *)AllocMem(  sizeof(struct MenuItem),
                                        MEMF_PUBLIC | MEMF_CLEAR );
    if( !Res ) {
        FreeMem( Text, sizeof(struct IntuiText) );
        return -1;
    }
    Res->Width = ITEM_WIDTH;
    Res->Height = CHAR_HEIGHT + 1;
    Res->Flags = ITEMTEXT;
    Res->ItemFill = (APTR)Text;

    for(        Row = 0, Curr = Strip->FirstItem;
                Curr && Curr->NextItem;
                Row++, Curr = Curr->NextItem )
        /* NOTHING */;

    if( Curr ) {
        Curr->NextItem = Res;
        Row += 1;
    }
    else {
        Strip->FirstItem = Res;
    }

    Res->TopEdge = Row * (CHAR_HEIGHT + 1);

    return Row;
}


void ChangeItem( struct Menu *Strip, int Which, char *OldName, char *NewName )
{
    struct MenuItem
        *Curr;

    for( ; Strip && Which; Strip = Strip->NextMenu, Which-- )
        /* NOTHING */;
    if( !Strip ) {
        return;
    }

    for(        Curr = Strip->FirstItem;
                Curr;
                Curr = Curr->NextItem   )
    {
        if( strcmp(((struct IntuiText *)Curr->ItemFill)->IText, OldName) == 0 )
            break;
    }

    if( !Curr ) {
        return;
    }

    ((struct IntuiText *)Curr->ItemFill)->IText = NewName;
}


int DeleteItem( struct Menu *Strip, int Which, char *Name )
{
    int
        Res, Row;
    struct MenuItem
        *Curr, *Prev;

    for( ; Strip && Which; Strip = Strip->NextMenu, Which-- )
        /* NOTHING */;
    if( !Strip ) {
        return -1;
    }

    for(        Res = 0, Prev = 0, Curr = Strip->FirstItem;
                Curr;
                Res++, Prev = Curr, Curr = Curr->NextItem       )
    {
        if( strcmp(((struct IntuiText *)Curr->ItemFill)->IText, Name) == 0 )
            break;
    }

    if( !Curr ) {
        return -1;
    }

    /* Delete it from the list */
    if( Prev )  Prev->NextItem = Curr->NextItem;
    else        Strip->FirstItem = Curr->NextItem;

    /* Free it */
    FreeMem( Curr->ItemFill, sizeof(struct IntuiText) );
    FreeMem( Curr, sizeof(struct MenuItem) );

    if( Prev )  Curr = Prev->NextItem;
    else        Curr = Strip->FirstItem;

    for( Row = Res; Curr; Row++, Curr = Curr->NextItem ) {
#if 0
        if( Row > 15 ) {
            Curr->LeftEdge = ITEM_WIDTH + 2*CHAR_HEIGHT;
            Curr->TopEdge = (Row - 15) * (CHAR_HEIGHT + 1);
        }
        else {
#endif
            Curr->LeftEdge = 0;
            Curr->TopEdge = Row * (CHAR_HEIGHT + 1);
#if 0
        }
#endif
    }

    return Res;
}


void ChangeStrip( struct Menu *Strip )
{
    struct MenuItem
        *Curr;
    struct IntuiText
        *Txt;

    for( ; Strip; Strip = Strip->NextMenu ) {
        for( Curr = Strip->FirstItem; Curr; Curr = Curr->NextItem ) {
            Txt = (struct IntuiText *)Curr->ItemFill;
#if 0
            Txt->ITextFont = &ScrFont;
#else
            Txt->ITextFont = 0;
#endif
            if( SysVers >= VERSION_3_0 ) {
                Txt->FrontPen = FG_COLOR;
                Txt->BackPen = BACKFILL;
            }
            else {
                Txt->FrontPen = BACKFILL;
                Txt->BackPen = FG_COLOR;
            }
            Txt->DrawMode = JAM2;
        }
    }
}


void DeleteStrip( struct Menu *Strip )
{
    struct Menu
        *Next;
    struct MenuItem
        *Sub, *AfterSub,
        *Curr, *After;

    for( ; Strip; Strip = Next ) {
        for( Curr = Strip->FirstItem; Curr; Curr = After ) {
            After = Curr->NextItem;
            for( Sub = Curr->SubItem; Sub; Sub = AfterSub ) {
                AfterSub = Sub->NextItem;
                FreeMem( Sub->ItemFill, sizeof(struct IntuiText) );
                FreeMem( Sub, sizeof(struct MenuItem) );
            }
            FreeMem( Curr->ItemFill, sizeof(struct IntuiText) );
            FreeMem( Curr, sizeof(struct MenuItem) );
        }
        Next = Strip->NextMenu;
        FreeMem( Strip, sizeof(struct Menu) );
    }
}


void EnableMenu( struct Menu *Strip, int M, int OnOff )
{
    struct MenuItem
        *Curr;

    for( ; Strip && M; Strip = Strip->NextMenu, M-- )
        /*NOTHING*/;
    if( !Strip )        return;
    if( OnOff )
        Strip->Flags |= MENUENABLED;
    else
        Strip->Flags &= ~MENUENABLED;
}

void EnableItem( struct Menu *Strip, int M, int N, int OnOff )
{
    struct MenuItem
        *Curr;

    for( ; Strip && M; Strip = Strip->NextMenu, M-- )
        /*NOTHING*/;
    if( !Strip )        return;
    for( Curr = Strip->FirstItem; Curr && N; Curr = Curr->NextItem, N-- )
        /* NOTHING */;
    if( !Curr )         return;
    if( OnOff )
        Curr->Flags |= ITEMENABLED;
    else
        Curr->Flags &= ~ITEMENABLED;
}

void EnableSub( struct Menu *Strip, int M, int N, int S, int OnOff )
{
    struct MenuItem
        *Curr;

    for( ; Strip && M; Strip = Strip->NextMenu, M-- )
        /*NOTHING*/;
    if( !Strip )        return;
    for( Curr = Strip->FirstItem; Curr && N; Curr = Curr->NextItem, N-- )
        /* NOTHING */;
    if( !Curr )         return;
    for( Curr = Curr->SubItem; Curr && S; Curr = Curr->NextItem, S-- )
        /* NOTHING */;
    if( !Curr )         return;
    if( OnOff )
        Curr->Flags |= ITEMENABLED;
    else
        Curr->Flags &= ~ITEMENABLED;
}

/*** EOF Menus.c ***/
