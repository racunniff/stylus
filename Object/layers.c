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

/* Defines for gadget indices */
#define G_LAYERS        1
#define G_CURRENT       2
#define G_STATE         3
#       define  G_HIDE  0
#       define  G_SHOW  1
#       define  G_EDIT  2
#define G_UP            4
#define G_DOWN          5
#define G_TOP           6
#define G_BOT           7
#define G_RENAME        8
#define G_CREATE        9
#define G_DELETE        10
#define G_LAYER         11

/* Flags for layer actions */
#define L_CURRENT       0x80
#define L_RENAME        0x40
#define L_CREATE        0x20
#define L_DELETE        0x10
#define L_HIDE          0x08
#define L_SHOW          0x04
#define L_EDIT          0x02
#define L_MODIFIED      0x01

static unsigned char
    ActionBuff[NUM_LAYR];       /* Buffer of mask things, above */
static char
    *Display[NUM_LAYR+1],       /* Display list */
    DispBuff[NUM_LAYR][22],     /* Gosh this is a lot of memory... */
    *RenameList[NUM_LAYR],      /* Current list of renamed layers */
    *LayerList[NUM_LAYR];       /* Current list of layers */
static int
    LayerAct,                   /* L_CREATE or L_RENAME */
    ChangeCurr,                 /* Did we modify the attrs of the current layer? */
    ChangeOther = -1,           /* Did we modify the attrs of some other layer? */
    CurrLayer,                  /* Currently selected layer */
    NumLayer;                   /* Size of layer list */
static char
    LayrBuff[20];

static void
    UpdateStrings( void ),
    UpdateDisplay( ReqGadget *, int (*)( ReqGadget *, int ) );


static void Sel(        int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    CurrLayer = GList[Which].IVal;
    UpdateDisplay( GList, ModifyGad );
}


static void Current(    int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    int
        i;

    if(         !(ActionBuff[CurrLayer] & L_CURRENT) &&
                !(ActionBuff[CurrLayer] & L_HIDE) &&
                !(ActionBuff[CurrLayer] & L_SHOW)       )
    {
        for( i = 0; i < NumLayer; i++ ) {
            if( ActionBuff[i] & L_CURRENT ) {
                ActionBuff[i] &= ~L_CURRENT;
                ActionBuff[i] |= L_MODIFIED;
                ChangeOther = i;
            }
        }
        ActionBuff[CurrLayer] |= (L_CURRENT | L_MODIFIED);
        ChangeCurr = 1;
        UpdateStrings();
    }
    UpdateDisplay( GList, ModifyGad );
}


static void SetState(   int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    if( ActionBuff[CurrLayer] & L_CURRENT ) {
        GList[G_STATE].IVal = G_EDIT;
        ModifyGad( GList, G_STATE );
        return;
    }
    else {
        switch( GList[G_STATE].IVal ) {
        case G_HIDE :
            ActionBuff[CurrLayer] &= ~(L_SHOW | L_EDIT);
            ActionBuff[CurrLayer] |= (L_HIDE | L_MODIFIED);
            break;
        case G_SHOW :
            ActionBuff[CurrLayer] &= ~(L_HIDE | L_EDIT);
            ActionBuff[CurrLayer] |= (L_SHOW | L_MODIFIED);
            break;
        case G_EDIT :
            ActionBuff[CurrLayer] &= ~(L_HIDE | L_SHOW);
            ActionBuff[CurrLayer] |= (L_EDIT | L_MODIFIED);
            break;
        }
        ChangeCurr = 1;
        UpdateStrings();
    }
    UpdateDisplay( GList, ModifyGad );
}


static void RenLayer(   int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    LayerAct = L_RENAME;
    GList[G_LAYER].Flags |= S_SELECTED;
    ModifyGad( GList, G_LAYER );
}


static void Create(     int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    if( NumLayer >= NUM_LAYR )  return;
    LayerAct = L_CREATE;
    GList[G_LAYER].Flags |= S_SELECTED;
    ModifyGad( GList, G_LAYER );
}


static void Delete(     int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    if( !(ActionBuff[CurrLayer] & L_CURRENT) ) {
        ActionBuff[CurrLayer] ^= L_DELETE;
        ActionBuff[CurrLayer] |= L_MODIFIED;
        ChangeCurr = 1;
        UpdateStrings();
    }
    UpdateDisplay( GList, ModifyGad );
}


static void ChangeVal(  int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    int
        i;
    char
        *v;

    GList[G_LAYER].Flags &= ~S_SELECTED;
    ModifyGad( GList, G_LAYER );

    v = GList[G_LAYER].PVal;
    /* Check to see whether name already exists... */
    for( i = 0; i < NumLayer; i++ ) {
        if(     (stricmp( LayerList[i], v ) == 0) ||
                ((ActionBuff[i] & L_RENAME) && (stricmp( RenameList[i], v ) == 0)) )
        {
            UpdateDisplay( GList, ModifyGad );
            return;
        }
    }

    switch( LayerAct ) {
    case L_RENAME :
        ChangeCurr = 1;
        ActionBuff[CurrLayer] |= (L_MODIFIED | L_RENAME);
        if( !RenameList[CurrLayer] ) {
            RenameList[CurrLayer] = nalloc( 16 );
        }
        strncpy( RenameList[CurrLayer], v, 15 );
        RenameList[CurrLayer][15] = 0;
        UpdateStrings();
        break;
    case L_CREATE :
        for( i = NumLayer++; i > 0; i-- ) {
            ActionBuff[i] = ActionBuff[i-1];
            RenameList[i] = RenameList[i-1];
            LayerList[i] = LayerList[i-1];
        }
        ActionBuff[0] = L_MODIFIED | L_CREATE | L_EDIT;
        RenameList[0] = 0;
        LayerList[0] = nalloc( 16 );
        strncpy( LayerList[0], v, 15 );
        LayerList[0][15] = 0;
        CurrLayer = 0;
        UpdateStrings();
        break;
    }
    UpdateDisplay( GList, ModifyGad );
}


static void MvLayer(    int Event, ReqGadget *GList, int Which,
                        int X, int Y    )
{
    unsigned char
        OldAction;
    char
        *OldRename,
        *OldLayer;
    int
        i;

    switch( Which ) {
    case G_UP :
        if( CurrLayer == 0 )    return;

        OldAction = ActionBuff[CurrLayer-1];
        OldRename = RenameList[CurrLayer-1];
        OldLayer = LayerList[CurrLayer-1];

        ActionBuff[CurrLayer-1] = ActionBuff[CurrLayer];
        RenameList[CurrLayer-1] = RenameList[CurrLayer];
        LayerList[CurrLayer-1] = LayerList[CurrLayer];

        ActionBuff[CurrLayer] = OldAction;
        RenameList[CurrLayer] = OldRename;
        LayerList[CurrLayer] = OldLayer;

        CurrLayer--;
        break;

    case G_DOWN :
        if( CurrLayer == (NumLayer - 1) )       return;

        OldAction = ActionBuff[CurrLayer+1];
        OldRename = RenameList[CurrLayer+1];
        OldLayer = LayerList[CurrLayer+1];

        ActionBuff[CurrLayer+1] = ActionBuff[CurrLayer];
        RenameList[CurrLayer+1] = RenameList[CurrLayer];
        LayerList[CurrLayer+1] = LayerList[CurrLayer];

        ActionBuff[CurrLayer] = OldAction;
        RenameList[CurrLayer] = OldRename;
        LayerList[CurrLayer] = OldLayer;

        CurrLayer++;
        break;

    case G_TOP :
        if( CurrLayer == 0 )    break;

        OldAction = ActionBuff[CurrLayer];
        OldRename = RenameList[CurrLayer];
        OldLayer = LayerList[CurrLayer];

        for( i = CurrLayer; i > 0; i-- ) {
            ActionBuff[i] = ActionBuff[i-1];
            RenameList[i] = RenameList[i-1];
            LayerList[i] = LayerList[i-1];
        }

        ActionBuff[0] = OldAction;
        RenameList[0] = OldRename;
        LayerList[0] = OldLayer;

        CurrLayer = 0;
        break;
    case G_BOT :
        if( CurrLayer == (NumLayer - 1) )       break;

        OldAction = ActionBuff[CurrLayer];
        OldRename = RenameList[CurrLayer];
        OldLayer = LayerList[CurrLayer];

        for( i = CurrLayer; i < (NumLayer - 1); i++ ) {
            ActionBuff[i] = ActionBuff[i+1];
            RenameList[i] = RenameList[i+1];
            LayerList[i] = LayerList[i+1];
        }

        ActionBuff[NumLayer-1] = OldAction;
        RenameList[NumLayer-1] = OldRename;
        LayerList[NumLayer-1] = OldLayer;

        CurrLayer = NumLayer - 1;
        break;
    }

    UpdateStrings();
    ModifyGad( GList, G_LAYERS );
}


static void UpdateDisplay(      ReqGadget *GList,
                                int (*Modify)( ReqGadget *, int ) )
{
    GList[G_LAYERS].IVal = CurrLayer;
    if( Modify ) {
        (*Modify)( GList, G_LAYERS );
    }

    if( ActionBuff[CurrLayer] & L_HIDE ) {
        GList[G_STATE].IVal = G_HIDE;
        if( Modify )    (*Modify)( GList, G_STATE );
    }
    else if( ActionBuff[CurrLayer] & L_SHOW ) {
        GList[G_STATE].IVal = G_SHOW;
        if( Modify )    (*Modify)( GList, G_STATE );
    }
    else {
        GList[G_STATE].IVal = G_EDIT;
        if( Modify )    (*Modify)( GList, G_STATE );
    }

    if( ActionBuff[CurrLayer] & L_CURRENT ) {
        if( !(GList[G_CURRENT].Flags & S_SELECTED) ) {
            GList[G_CURRENT].Flags |= S_SELECTED;
            if( Modify )        (*Modify)( GList, G_CURRENT );
        }
    }
    else {
        if( GList[G_CURRENT].Flags & S_SELECTED ) {
            GList[G_CURRENT].Flags &= ~S_SELECTED;
            if( Modify )        (*Modify)( GList, G_CURRENT );
        }
    }

    ChangeCurr = 0;
}


static char
    *StateVals[] = {
        "Hide", "Lock", "Edit", 0
    };
static ReqGadget
    GList[] = {
        { 145,  20, 290, 164, 0, "Layers", 0, VM_LAYERS },
        { 100,   8, 186,  88, G_LIST|C_RELEASE, 0, Sel, 0, 0, Display },
        {  10,  12,  64,  12, G_TOGGLE|C_RELEASE, "Current", Current },
        {  10,  30,  64,  12, G_RADIO|C_RELEASE,0,SetState,0,0,StateVals },
        {   4, 100,  64,  12, G_BUTTON|C_RELEASE, "Up", MvLayer },
        {  75, 100,  64,  12, G_BUTTON|C_RELEASE, "Down", MvLayer },
        { 149, 100,  64,  12, G_BUTTON|C_RELEASE, "Top", MvLayer },
        { 222, 100,  64,  12, G_BUTTON|C_RELEASE, "Bottom", MvLayer },
        {  33, 116,  64,  12, G_BUTTON|C_RELEASE, "Rename", RenLayer },
        { 109, 116,  64,  12, G_BUTTON|C_RELEASE, "Create", Create },
        { 185, 116,  64,  12, G_BUTTON|C_RELEASE, "Delete", Delete },
        {  95, 132, 128,  12, G_STRING|C_RELEASE, "Layer:",
                                        ChangeVal, 0, 16, LayrBuff },
        {  49, 148,  64,  12, G_BUTTON|M_OK, "OK" },
        { 159, 148,  64,  12, G_BUTTON|M_CANCEL, "Cancel" },
    };

static void UpdateStrings( void )
{
    int 
        i, ch1, ch2;
    char
        *s;

    for( i = 0; i < NumLayer; i++ ) {
        Display[i] = DispBuff[i];
        if( ActionBuff[i] & L_CURRENT )         ch1 = 'C';
        else if( ActionBuff[i] & L_HIDE )       ch1 = 'H';
        else if( ActionBuff[i] & L_SHOW )       ch1 = 'L';
        else                                    ch1 = 'E';
        if( ActionBuff[i] & L_DELETE )          ch2 = '-';
        else if( ActionBuff[i] & L_CREATE )     ch2 = '+';
        else if( ActionBuff[i] & L_MODIFIED )   ch2 = '*';
        else                                    ch2 = ' ';
        if( ActionBuff[i] & L_RENAME )          s = RenameList[i];
        else                                    s = LayerList[i];
        sprintf( DispBuff[i], " %c%c %-15s", ch1, ch2, s );
    }
    for( ; i < NUM_LAYR; i++ ) {
        Display[i] = 0;
        strcpy( DispBuff[i], "                     " );
    }
    Display[NUM_LAYR] = 0;
    GList[G_LAYERS].IVal = CurrLayer;
    GList[G_LAYERS].PVal = Display;
}


int EditLayers( void )
{
    static char
        Msg[40];
    int
        i, j, l, res;
    char
        *Which;
    char
        *OldName;
    int
        OldFlag;
    ObjectList
        OldObjs, OldLast;

    /* Initialize the local lists */
    for( NumLayer = 0, i = Proj->NumLayers - 1; i >= 0; NumLayer++, i-- ) {
        RenameList[NumLayer] = 0;
        LayerList[NumLayer] = nalloc( 16 );
        strncpy( LayerList[NumLayer], Proj->LayerNames[i], 15 );
        LayerList[NumLayer][15] = 0;
        if( Proj->LayerFlags[i] & LF_ACTIVE )
            ActionBuff[NumLayer] = L_EDIT;
        else if( Proj->LayerFlags[i] & LF_DISPLAYED )
            ActionBuff[NumLayer] = L_SHOW;
        else
            ActionBuff[NumLayer] = L_HIDE;
        if( i == Proj->CurrLayer )
            ActionBuff[NumLayer] |= L_CURRENT;
    }
    CurrLayer = 0;
    LayerAct = 0;

    /* Initialize the display */
    UpdateStrings();
    UpdateDisplay( GList, 0 );

    res = GetRequest( GList, 14 );
    if( res ) {
        l = 0;
        for( i = 0; i < NumLayer; i++ ) {
            if( (ActionBuff[i] & L_DELETE) && !(ActionBuff[i] & L_CREATE) ) {
                l++;
            }
        }
        if( l ) {
            sprintf( Msg, "Delete %d layers (NO UNDO)?", l );
            res = GetString( Msg, "Yes", "No", (char *)0, 0 );
        }
    }

    if( !res )  return res;

    res = 0;
    Proj->CurrLayer = -1;
    for( i = 0; i < NumLayer; i++ ) {
        Which = LayerList[i];
        if( (ActionBuff[i] & L_CREATE) && !(ActionBuff[i] & L_DELETE) ) {
            AddLayer( Which );
        }
        if( !(ActionBuff[i] & L_CREATE) && (ActionBuff[i] & L_DELETE) ) {
            res = 1;
            DelLayer( Which, 0 );
            /* Go to next one; deleting invalidates everything else */
            continue;
        }
        if( ActionBuff[i] & L_RENAME ) {
            RenameLayer( Which, RenameList[i] );
            Which = RenameList[i];
        }
        l = FindLayerIndex( Which );
        if( l >= 0 ) {
            if( ActionBuff[i] & L_HIDE ) {
                if( Proj->LayerFlags[l] )       res = 1;
                Proj->LayerFlags[l] = 0;
            }
            else if( ActionBuff[i] & L_SHOW ) {
                if( !(Proj->LayerFlags[l] & LF_DISPLAYED) )     res = 1;
                Proj->LayerFlags[l] = LF_DISPLAYED;
            }
            else {
                if( !(Proj->LayerFlags[l] & LF_DISPLAYED) )     res = 1;
                Proj->LayerFlags[l] = LF_DISPLAYED | LF_ACTIVE;
            }
        }
    }

    /* Now, move things around... */
    j = 0;
    for( i = NumLayer-1; i >= 0; i-- ) {
        if( ActionBuff[i] & L_DELETE )  continue;

        if( ActionBuff[i] & L_RENAME )  Which = RenameList[i];
        else                            Which = LayerList[i];

        l = FindLayerIndex(Which);
        if( l > j ) {
            res = 1;
            OldName = Proj->LayerNames[j];
            OldFlag = Proj->LayerFlags[j];
            OldObjs = Proj->LayerList[j];
            OldLast = Proj->LastList[j];
            Proj->LayerNames[j] = Proj->LayerNames[l];
            Proj->LayerFlags[j] = Proj->LayerFlags[l];
            Proj->LayerList[j] = Proj->LayerList[l];
            Proj->LastList[j] = Proj->LastList[l];
            Proj->LayerNames[l] = OldName;
            Proj->LayerFlags[l] = OldFlag;
            Proj->LayerList[l] = OldObjs;
            Proj->LastList[l] = OldLast;
            ChangeUndoLayer( l, -1 );
            ChangeUndoLayer( j, l );
            ChangeUndoLayer( -1, j );
            for(        OldObjs = Proj->LayerList[j];
                        OldObjs;
                        OldObjs = OldObjs->OL_Next )
            {
                OldObjs->OL_Header.OH_Layer = j;
            }
            for(        OldObjs = Proj->LayerList[l];
                        OldObjs;
                        OldObjs = OldObjs->OL_Next )
            {
                OldObjs->OL_Header.OH_Layer = l;
            }
        }
        if( ActionBuff[i] & L_CURRENT ) {
            Proj->CurrLayer = j;
        }
        j++;
    }


    /* Free up the rename list */
    for( i = 0; i < NUM_LAYR; i++ ) {
        if( RenameList[i] )     nfree( RenameList[i] );
        if( LayerList[i] )      nfree( LayerList[i] );
        RenameList[i] = LayerList[i] = 0;
    }

    return res;
}


int FindLayerIndex( char *Which )
{
    int
        i;

    for( i = 0; i < Proj->NumLayers; i++ ) {
        if( stricmp( Proj->LayerNames[i], Which ) == 0 )        return i;
    }
    return -1;
}



void AddLayer( char *Which )
{
    int
        i, m;
    char
        **NewLayerNames;
    unsigned char
        *NewLayerFlags;
    ObjectList
        *NewLayerList,
        *NewLastList;

    if( FindLayerIndex( Which ) >= 0 ) {
        /* Layer already exists */
        return;
    }

    /* Allocate space for the new layers */
    if( Proj->NumLayers >= Proj->MaxLayers ) {
        m = Proj->MaxLayers * 2;
        if( !m )        m = 2;
        NewLayerNames = nalloc( m * sizeof(char *) );
        NewLayerFlags = nalloc( m * sizeof(unsigned char) );
        NewLayerList = nalloc( m * sizeof(ObjectList) );
        NewLastList = nalloc( m * sizeof(ObjectList) );
        for( i = 0; i < Proj->MaxLayers; i++ ) {
            NewLayerNames[i] = Proj->LayerNames[i];
            NewLayerFlags[i] = Proj->LayerFlags[i];
            NewLayerList[i] = Proj->LayerList[i];
            NewLastList[i] = Proj->LastList[i];
        }
        for( ; i < m; i++ ) {
            NewLayerNames[i] = 0;
            NewLayerFlags[i] = 0;
            NewLayerList[i] = 0;
            NewLastList[i] = 0;
        }
        if( Proj->MaxLayers ) {
            nfree( Proj->LayerNames );  nfree( Proj->LayerFlags );
            nfree( Proj->LayerList );   nfree( Proj->LastList );
        }
        Proj->LayerNames = NewLayerNames;
        Proj->LayerFlags = NewLayerFlags;
        Proj->LayerList = NewLayerList; Proj->LastList = NewLastList;
        Proj->MaxLayers = m;
    }

    i = Proj->NumLayers;

    /* Allocate and copy the name */
    Proj->LayerNames[i] = nalloc( 16 );
    strncpy( Proj->LayerNames[i], Which, 15 );
    Proj->LayerNames[i][15] = 0;

    Proj->LayerFlags[i] = LF_ACTIVE | LF_DISPLAYED;
    Proj->LayerList[i] = Proj->LastList[i] = 0;

    Proj->NumLayers++;

    /* All done! */
}


void DelLayer( char *Which, int Rep )
{
    int
        i, j;
    ObjectList
        Curr;

    if(         (Proj->CurrLayer >= 0) &&
                (stricmp( Proj->LayerNames[Proj->CurrLayer], Which ) == 0) )
    {
        /* Oops - can't delete current layer */
        return;
    }

    i = FindLayerIndex( Which );
    if( i < 0 ) {
        /* Oops - layer doesn't exist */
        return;
    }

    /* Delete the objects */
    if( Rep ) {
        for( Curr = Proj->LayerList[i]; Curr; Curr = Curr->OL_Next ) {
            Damage(     Curr->OL_XMin, Curr->OL_YMin,
                        Curr->OL_XMax, Curr->OL_YMax );
        }
    }

    DelUndoLayer( i );

    FreeList( Proj->LayerList[i] );
    UnSelect( 1 );

    /* Free the layer name */
    nfree( Proj->LayerNames[i] );

    for( j = i; j < (Proj->NumLayers - 1); j++ ) {
        ChangeUndoLayer( j + 1, j );
        Proj->LayerNames[j] = Proj->LayerNames[j+1];
        Proj->LayerFlags[j] = Proj->LayerFlags[j+1];
        Proj->LayerList[j] = Proj->LayerList[j+1];
        Proj->LastList[j] = Proj->LastList[j+1];
        for( Curr = Proj->LayerList[j]; Curr; Curr = Curr->OL_Next ) {
            Curr->OL_Header.OH_Layer = j;
        }
    }
    Proj->NumLayers--;

    /* All done! */
    if( Rep ) {
        Repair();
    }
}


void RenameLayer( char *Which, char *NewName )
{
    int
        i;

    if( FindLayerIndex( NewName ) >= 0 ) {
        /* Layer already exists */
        return;
    }

    i = FindLayerIndex( Which );
    if( i < 0 ) {
        /* Oops - layer doesn't exist */
        return;
    }

    strncpy( Proj->LayerNames[i], NewName, 15 );
    Proj->LayerNames[i][15] = 0;
}


void ReLayer( ObjectList Obj, char *Which )
{
    int
        l, i;
    UndoGroup
        *U;

    i = FindLayerIndex( Which );
    if( i < 0 ) {
        /* Oops - layer doesn't exist */
        return;
    }
    U = nalloc( sizeof( UndoGroup ) );
    U->OldPrev = Obj->OL_Prev;
    U->OldLayer = l = Obj->OL_Header.OH_Layer;
    AddUndoAction( U_RELAYER, (void *)Obj, (void *)U );

    if( Obj->OL_Prev )          Obj->OL_Prev->OL_Next = Obj->OL_Next;
    else                        Proj->LayerList[l] = Obj->OL_Next;
    if( Obj->OL_Next )          Obj->OL_Next->OL_Prev = Obj->OL_Prev;
    else                        Proj->LastList[l] = Obj->OL_Prev;

    Obj->OL_Prev = Proj->LastList[i];
    Obj->OL_Next = 0;

    if( Proj->LastList[i] )     Proj->LastList[i]->OL_Next = Obj;
    else                        Proj->LayerList[i] = Obj;
    Proj->LastList[i] = Obj;

    Obj->OL_Header.OH_Layer = i;

    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void LayerToTop( char *Which )
{
    int
        i, j, ChangeCurr;
    char
        *OldName;
    int
        OldFlag;
    ObjectList
        OldObjs, OldLast;

    i = FindLayerIndex( Which );
    if( i < 0 ) {
        /* Oops - layer doesn't exist */
        return;
    }

    if( i == Proj->CurrLayer )  ChangeCurr = 1;

    OldName = Proj->LayerNames[i];
    OldFlag = Proj->LayerFlags[i];
    OldObjs = Proj->LayerList[i];
    OldLast = Proj->LastList[i];

    for( j = i; j < (Proj->NumLayers - 1); j++ ) {
        Proj->LayerNames[j] = Proj->LayerNames[j+1];
        Proj->LayerFlags[j] = Proj->LayerFlags[j+1];
        Proj->LayerList[j] = Proj->LayerList[j+1];
        Proj->LastList[j] = Proj->LastList[j+1];
    }

    Proj->LayerNames[Proj->NumLayers - 1] = OldName;
    Proj->LayerFlags[Proj->NumLayers - 1] = OldFlag;
    Proj->LayerList[Proj->NumLayers - 1] = OldObjs;
    Proj->LastList[Proj->NumLayers - 1] = OldLast;

    for( ; OldObjs; OldObjs = OldObjs->OL_Next ) {
        OldObjs->OL_Header.OH_Layer = Proj->NumLayers - 1;
        DisplayNew( OldObjs, 1 );
    }

    if( ChangeCurr )    Proj->CurrLayer = Proj->NumLayers - 1;
}


void LayerToBot( char *Which )
{
    int
        i, j, ChangeCurr;
    char
        *OldName;
    int
        OldFlag;
    ObjectList
        OldObjs, OldLast;

    i = FindLayerIndex( Which );
    if( i < 0 ) {
        /* Oops - layer doesn't exist */
        return;
    }

    if( i == Proj->CurrLayer )  ChangeCurr = 1;

    OldName = Proj->LayerNames[i];
    OldFlag = Proj->LayerFlags[i];
    OldObjs = Proj->LayerList[i];
    OldLast = Proj->LastList[i];

    for( j = i; j > 0; j-- ) {
        Proj->LayerNames[j] = Proj->LayerNames[j-1];
        Proj->LayerFlags[j] = Proj->LayerFlags[j-1];
        Proj->LayerList[j] = Proj->LayerList[j-1];
        Proj->LastList[j] = Proj->LastList[j-1];
    }

    Proj->LayerNames[0] = OldName;
    Proj->LayerFlags[0] = OldFlag;
    Proj->LayerList[0] = OldObjs;
    Proj->LastList[0] = OldLast;

    for( ; OldObjs; OldObjs = OldObjs->OL_Next ) {
        OldObjs->OL_Header.OH_Layer = 0;
        Damage( OldObjs->OL_XMin, OldObjs->OL_YMin,
                OldObjs->OL_XMax, OldObjs->OL_YMax );
    }
    Repair();

    if( ChangeCurr )    Proj->CurrLayer = 0;
}


/*** EOF layers.c ***/
