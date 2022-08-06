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

#include <intuition/gadgetclass.h>
#include <libraries/gadtools.h>

static int
    NumMenu,
    NumAlloc;
static struct NewMenu
    *MenuList;
static char
    CommKeys[512];

struct Menu *CreateStrip( void )
{
    MenuList[NumMenu].nm_Type = NM_END;
    return CreateMenus( MenuList, GTMN_FrontPen, 1, TAG_END );
}


static void ExtendList( void )
{
    if( NumMenu >= NumAlloc ) {
        if( NumAlloc ) {
            NumAlloc *= 2;
            MenuList = nrealloc( MenuList, NumAlloc*sizeof(struct NewMenu) );
        }
        else {
            NumAlloc = 64;
            MenuList = nalloc( NumAlloc*sizeof(struct NewMenu) );
        }
    }
}


int AddMenu( char *Name )
{
    ExtendList();
    if( !MenuList )     return -1;

    MenuList[NumMenu].nm_Type = NM_TITLE;
    MenuList[NumMenu].nm_Label = Name;
    MenuList[NumMenu].nm_CommKey = 0;
    MenuList[NumMenu].nm_Flags = 0;
    MenuList[NumMenu].nm_MutualExclude = 0;
    MenuList[NumMenu].nm_UserData = 0;
    NumMenu++;
    return 0;
}


int AddItem( char *Name, int Key )
{
    int
        n;

    ExtendList();
    if( !MenuList )     return -1;

    /* KLUDGE KLUDGE KLUDGE */
    /* Delete the '>>' */
    n = strlen( Name ) - 1;
    if( Name[n] == '\273' ) {
        n--;
        while( Name[n] == ' ' ) n--;
        Name[n+1] = 0;
    }

    MenuList[NumMenu].nm_Type = NM_ITEM;
    MenuList[NumMenu].nm_Label = Name;
    if( Key ) {
        n = strlen( CommKeys );
        CommKeys[n] = Key;
        CommKeys[n+1] = 0;
        MenuList[NumMenu].nm_CommKey = CommKeys + n;
    }
    else {
        MenuList[NumMenu].nm_CommKey = 0;
    }
    MenuList[NumMenu].nm_Flags = 0;
    MenuList[NumMenu].nm_MutualExclude = 0;
    MenuList[NumMenu].nm_UserData = 0;
    NumMenu++;
    return 0;
}


int AddSubItem( char *Name, int Key )
{
    int
        n;

    ExtendList();
    if( !MenuList )     return -1;

    MenuList[NumMenu].nm_Type = NM_SUB;
    MenuList[NumMenu].nm_Label = Name;
    if( Key ) {
        n = strlen( CommKeys );
        CommKeys[n] = Key;
        CommKeys[n+1] = 0;
        MenuList[NumMenu].nm_CommKey = CommKeys + n;
    }
    else {
        MenuList[NumMenu].nm_CommKey = 0;
    }
    MenuList[NumMenu].nm_Flags = 0;
    MenuList[NumMenu].nm_MutualExclude = 0;
    MenuList[NumMenu].nm_UserData = 0;
    NumMenu++;
    return 0;
}

int AddDivider( void )
{
    ExtendList();
    if( !MenuList )     return -1;

    MenuList[NumMenu].nm_Type = NM_ITEM;
    MenuList[NumMenu].nm_Label = NM_BARLABEL;
    MenuList[NumMenu].nm_CommKey = 0;
    MenuList[NumMenu].nm_Flags = 0;
    MenuList[NumMenu].nm_MutualExclude = 0;
    MenuList[NumMenu].nm_UserData = 0;
    NumMenu++;
    return 0;
}


static int FindMenu( int N )
{
    int
        i;


    for( i = 0; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_TITLE ) {
            N--;
            if( N < 0 ) break;
        }
    }
    return i;
}

static int FindItem( int N, int M )
{
    int
        i;


    for( i = 0; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_TITLE ) {
            N--;
            if( N < 0 ) break;
        }
    }
    if( i >= NumMenu )  return i;
    i++;

    for( ; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_ITEM ) {
            M--;
            if( M < 0 ) return i;
        }
    }
    return i;
}

static int FindSub( int N, int M, int L )
{
    int
        i;


    for( i = 0; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_TITLE ) {
            N--;
            if( N < 0 ) break;
        }
    }
    if( i >= NumMenu )  return i;
    i++;

    for( ; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_ITEM ) {
            M--;
            if( M < 0 ) break;
        }
    }
    if( i >= NumMenu )  return i;
    i++;

    for( ; i < NumMenu; i++ ) {
        if( MenuList[i].nm_Type == NM_SUB ) {
            L--;
            if( L < 0 ) return i;
        }
    }
    return i;
}

int DeleteItem( char *Name )
{
    int
        i;

    for( i = 0; i < NumMenu; i++ ) {
        if( strcmp( MenuList[i].nm_Label, Name ) == 0 ) {
            break;
        }
    }
    if( i >= NumMenu )  return -1;

    NumMenu--;
    for( ; i < NumMenu; i++ ) {
        MenuList[i] = MenuList[i+1];
    }
    return 0;
}


void ChangeStrip( struct Menu *Strip )
{
    APTR
        VisualInfo;
    struct Screen
        *WB;
#if !defined(PROVECTOR)
    const int
        UseWorkBench = 0;
#endif

    if( UseWorkBench ) {
        WB = LockPubScreen( 0 );
        if( !WB )       return;
        VisualInfo = GetVisualInfo( WB, TAG_END );
    }
    else {
        VisualInfo = GetVisualInfo( MyIntScr, TAG_END );
    }

    if( VisualInfo ) {
        LayoutMenus( Strip, VisualInfo, GTMN_NewLookMenus, 1, TAG_END );
        FreeVisualInfo( VisualInfo );
    }

    if( UseWorkBench ) {
        UnlockPubScreen( 0, WB );
    }
}


void DeleteStrip( struct Menu *Strip )
{
    FreeMenus( Strip );
}


void EnableMenu( int M, int OnOff )
{
    int
        i;

    i = FindMenu( M );
    if( i >= NumMenu )  return;
    if( OnOff ) {
        MenuList[i].nm_Flags &= ~NM_ITEMDISABLED;
    }
    else {
        MenuList[i].nm_Flags |= NM_ITEMDISABLED;
    }
}

void EnableItem( int M, int N, int OnOff )
{
    int
        i;

    i = FindItem( M, N );
    if( i >= NumMenu )  return;
    if( OnOff ) {
        MenuList[i].nm_Flags &= ~NM_ITEMDISABLED;
    }
    else {
        MenuList[i].nm_Flags |= NM_ITEMDISABLED;
    }
}

void EnableSub( int M, int N, int S, int OnOff )
{
    int
        i;

    i = FindSub( M, N, S );

    if( i >= NumMenu )  return;
    if( OnOff ) {
        MenuList[i].nm_Flags &= ~NM_ITEMDISABLED;
    }
    else {
        MenuList[i].nm_Flags |= NM_ITEMDISABLED;
    }
}

void CheckItem( int M, int N, int OnOff )
{
    int
        i;

    i = FindItem( M, N );
    if( i >= NumMenu )  return;
    if( OnOff ) {
        MenuList[i].nm_Flags |= CHECKED;
    }
    else {
        MenuList[i].nm_Flags &= ~CHECKED;
    }
}


void ItemIsCheck( int M, int N, int OnOff )
{
    int
        i;

    i = FindItem( M, N );
    if( i >= NumMenu )  return;
    if( OnOff ) {
        MenuList[i].nm_Flags |= (CHECKIT|MENUTOGGLE);
    }
    else {
        MenuList[i].nm_Flags &= ~(CHECKIT|MENUTOGGLE);
    }
}


int IsChecked( struct Menu *Strip, int M, int N )
{
    struct MenuItem
        *Curr;

    for( ; Strip && M; Strip = Strip->NextMenu, M-- )
        /*NOTHING*/;
    if( !Strip )        return 0;
    for( Curr = Strip->FirstItem; Curr && N; Curr = Curr->NextItem, N-- )
        /* NOTHING */;
    if( !Curr )         return 0;
    if( Curr->Flags & CHECKED ) return 1;
    else                        return 0;
}


/*** EOF Menus.c ***/
