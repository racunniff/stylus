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

/* TBD: Prototypes elsewhere... */
void UnGroupOne( ObjectList, int );

void BreakObjs( void )
{
    SelectList
        Sel, Next;
    ObjectList
        Src;

    PushUndo();

    for( Sel = Proj->Selected; Sel; Sel = Next ) {
        Src = Sel->SL_Object;
        HighlightObject( Src );
        BreakOne( Src );

        Next = Sel->SL_Next;
        nfree( Sel );
    }
    Proj->Selected = Proj->LastSelect = 0;
    Repair();
}


void UnsmoothObjs( void )
{
    SelectList
        Curr;

    PushUndo();

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        UnsmoothOne( Curr->SL_Object, 1 );
    }
    Repair();
}


void SmoothObjs( void )
{
    SelectList
        Curr;

    PushUndo();
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        SmoothOne( Curr->SL_Object, 1 );
    }
    Repair();
}


void DeleteObjs( void )
{
    SelectList
        Curr;
    ObjectList
        Obj;

    PushUndo();

    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 0 );
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        Obj = Curr->SL_Object;
        Curr->SL_Object = (ObjectList)0;
        DeMagnetize( Obj );
        DeleteOne( Obj, 1 );
    }
    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );
    UnSelect( 1 );
    Repair();
}


static void ChangeOne( ObjectList Obj, int Interactive,
                int Kinds, ObjectHeader *Hdr, int Mask )
{
    ObjectList
        Curr;
    int
        ChangeBounds;
    float
        TextUnits,
        XSize, YSize;

    TextUnits = IntUnits( U_PICA, (float)(TextPointSize/12.0) );
    XSize = TextUnits / 2;
    YSize = TextUnits;
    if( Proj->PaperMinX > Proj->PaperMaxX )     XSize = -XSize;
    if( Proj->PaperMinY > Proj->PaperMaxY )     YSize = -YSize;

    ChangeBounds = 0;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_O_BEZ :
    case O_C_BEZ :
        if( Mask & CH_KIND ) {
            Obj->OL_Header.OH_Kind = Hdr->OH_Kind;
        }
        break;

    case O_TEXTPATH :
        if( Mask & CH_FONT ) {
            if( !CurrFont )     break;
            Obj->OL_Data.O_TextPath->T_Font = CurrFont;
            Obj->OL_Data.O_TextPath->T_XSize = XSize;
            Obj->OL_Data.O_TextPath->T_YSize = YSize;
            ChangeBounds = 1;
        }
        break;

    case O_TEXT :
        if( Mask & CH_FONT ) {
            if( !CurrFont )     break;
            Obj->OL_Data.O_Text->T_Font = CurrFont;
            Obj->OL_Data.O_Text->T_XSize = XSize;
            Obj->OL_Data.O_Text->T_YSize = YSize;
            fnt_bounds( Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds   );
            ChangeBounds = 1;
        }
        break;

    case O_EXTERNAL :
        if( Interactive && Obj->OL_Data.O_Extern->Flags & EXT_CHANGE ) {
            sprintf( ExtrnCmd, "%s CHANGE %d %d %d %d %d %g %d %s",
                        Obj->OL_Data.O_Extern->CallBack, (long)Obj,
                        Hdr->OH_EStyle, Hdr->OH_EColor,
                        Hdr->OH_FStyle, Hdr->OH_FColor,
                        Hdr->OH_Weight, Hdr->OH_EJoin,
                        CurrFont->FontName );
            CallRex( ExtrnCmd );
        }
        else {
            Curr = Obj->OL_Data.O_Extern->Object;
            if( Kinds & (1 << Curr->OL_Header.OH_Kind) ) {
                ChangeOne( Curr, 0, Kinds, Hdr, Mask );
            }
        }
        /* Short circuit stuff below... */
        return;

    case O_GROUP :
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            if( !(Kinds & (1 << Curr->OL_Header.OH_Kind)) )     continue;
            ChangeOne( Curr, 0, Kinds, Hdr, Mask );
        }
        ChangeBounds = 1;
        break;

    case O_MASK :       /* TBD: ? */
        break;

    case O_BITMAP :
        return;
    }

    if( Mask & CH_ESTYLE ) {
        Obj->OL_Header.OH_EStyle = Hdr->OH_EStyle;
    }
    if( Mask & CH_ECOLOR ) {
        Obj->OL_Header.OH_EColor = Hdr->OH_EColor;
    }
    if( Mask & CH_FSTYLE ) {
        Obj->OL_Header.OH_FStyle = Hdr->OH_FStyle;
    }
    if( Mask & CH_FCOLOR ) {
        Obj->OL_Header.OH_FColor = Hdr->OH_FColor;
    }
    if( Mask & CH_EJOIN ) {
        Obj->OL_Header.OH_EJoin = Hdr->OH_EJoin;
    }
    if( Mask & CH_WEIGHT ) {
        Obj->OL_Header.OH_Weight = Hdr->OH_Weight;
        ChangeBounds = 1;
    }

    if( ChangeBounds ) {
        ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,
                        1 );
    }
    Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
}


void ChangeObjs( int Kinds, ObjectHeader *Hdr, int Mask )
{
    SelectList
        Curr;
    ObjectList
        Obj, O;

    PushUndo();

    GadHighlight( OM_CHANGE, 1 );
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        Obj = Curr->SL_Object;
        if( !(Kinds & (1 << Obj->OL_Header.OH_Kind)) )  continue;
        O = CopyObject( Obj, 0.f, 0.f );
        AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );
        Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
        ChangeOne( Obj, 1, Kinds, Hdr, Mask );
    }

    GadHighlight( OM_CHANGE, 0 );
}



void GroupObjs( void )
{
    SelectList
        Sel, OldSel, NewSel, Next;
    ObjectList
        Curr, NewObj,
        MakeGroup();
    int
        AcrossLayers, i;

    if( !Proj->Selected )       return;

    UnSelect( 0 );

    /* Get SelectList in order */
    AcrossLayers = 0;
    Sel = Next = 0;
    for( i = 0; i < Proj->NumLayers; i++ ) {
        for( Curr = Proj->LayerList[i]; Curr; Curr = Curr->OL_Next ) {
            OldSel = IsSelected( Curr );
            if( OldSel ) {
                if( Curr->OL_Header.OH_Layer != Proj->CurrLayer ) {
                    AcrossLayers = 1;
                }
                OldSel->SL_Object = 0;
                NewSel = nalloc( sizeof( struct _sl ) );
                NewSel->SL_Object = Curr;
                AddToTail( (void *)NewSel, (void *)&Sel, (void *)&Next );
            }
        }
    }

    /* Unselect everything */
    for( OldSel = Proj->Selected; OldSel; OldSel = NewSel ) {
        NewSel = OldSel->SL_Next;
        nfree( OldSel );
    }
    Proj->Selected = Proj->LastSelect = 0;

    if( AcrossLayers ) {
        if( !GetString( "Group across layers?", "Yes", "No", (char *)0, 0 ) ) {
            Proj->Selected = Sel;
            Proj->LastSelect = Next;
            UnSelect( 0 );
            return;
        }
    }

    PushUndo();

    /* Create the group */
    NewObj = MakeGroup( Sel );

    /* Free the temp list */
    for( /* NO INIT */; Sel; Sel = Next ) {
        Next = Sel->SL_Next;
        nfree( Sel );
    }

    Sel = nalloc( sizeof(struct _sl) );
    Sel->SL_Object = NewObj;
    Sel->SL_Prev = Sel->SL_Next = 0;
    Proj->Selected = Proj->LastSelect = Sel;
    HighlightObject( NewObj );
}


void UngroupObjs( void )
{
    ObjectList
        Obj;
    SelectList
        Sel;

    PushUndo();

    UnSelect( 0 );
    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 0 );
    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        Obj = Sel->SL_Object;
        Sel->SL_Object = (ObjectList)0;
        DeMagnetize( Obj );
        UnGroupOne( Obj, 1 );
    }
    if( Proj->Magnets ) GadHighlight( VM_GRAVITY, 1 );

    UnSelect( 1 );
    Repair();
}


void RaiseObjs( void )
{
    SelectList
        Curr;

    PushUndo();
    GadHighlight( OM_RAISE, 1 );
    UnSelect( 0 );

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        ObjUp( Curr->SL_Object );
    }
    Repair();

    GadHighlight( OM_RAISE, 0 );
}


void LowerObjs( void )
{
    SelectList
        Curr;

    PushUndo();
    GadHighlight( OM_LOWER, 1 );
    UnSelect( 0 );

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        ObjDown( Curr->SL_Object );
    }
    Repair();

    GadHighlight( OM_LOWER, 0 );
}


void TopObjs( void )
{
    SelectList
        Curr;

    PushUndo();

    GadHighlight( OM_RAISE, 1 );

    UnSelect( 0 );
    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        ObjToTop( Curr->SL_Object );
        DisplayNew( Curr->SL_Object, 0 );
    }
    FinishNew();

    GadHighlight( OM_RAISE, 0 );
}


void BotObjs( void )
{
    SelectList
        Curr;

    PushUndo();

    GadHighlight( OM_LOWER, 1 );

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
        ObjToBot( Curr->SL_Object );
    }
    Repair();

    GadHighlight( OM_LOWER, 0 );
}

/*** EOF objcmd.c ***/
