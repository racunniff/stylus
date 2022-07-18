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

/* Free a single undo action */
void FreeUndo( UndoList Act )
{
    ObjectList
        Obj;
    UndoList
        Curr, Next;

    if( !Act )  return;

    switch( Act->UndoAction ) {
    case U_REPOSITION :
    case U_DELETE :
        break;

    case U_REPLACE :
        Obj = (ObjectList)Act->Obj2;
        Obj->OL_Prev = Obj->OL_Next = 0;
        FreeList( Obj );
        break;

    case U_UNDELETE :
        Obj = (ObjectList)Act->Obj1;
        Obj->OL_Prev = Obj->OL_Next = 0;
        FreeList( Obj );
        break;

    case U_REGROUP :
        nfree( Act->Obj1 );
    case U_UNGROUP :
    case U_RELAYER :
        nfree( Act->Obj2 );
        break;

    case U_MULTIPLE :
        for( Curr = (UndoList)Act->Obj1; Curr; Curr = Next ) {
            Next = Curr->Next;
            FreeUndo( Curr );
        }
        break;
    }
    nfree( (void *)Act );
}


/* Delete all undo actions that refer to a given layer */
void DelUndoLayer( int Layer )
{
    UndoList
        Undo, Curr, Prev, Next;
    UndoGroup
        *UG;
    ObjectList
        Obj1;
    int
        Deleted;

    for( Undo = Proj->UndoStack; Undo; Undo = Undo->Next ) {
        for( Prev = 0, Curr = Undo->Obj1; Curr; Curr = Next ) {
            Next = Curr->Next;
            Deleted = 0;
            switch( Curr->UndoAction ) {
            case U_RELAYER :
                Obj1 = Curr->Obj1;
                UG = Curr->Obj2;
                Deleted = (Obj1->OL_Header.OH_Layer == Layer) ||
                                (UG->OldLayer == Layer);
                break;
            case U_REPOSITION :
            case U_DELETE :
            case U_REPLACE :
            case U_UNDELETE :
            case U_REGROUP :
            case U_UNGROUP :
                Obj1 = Curr->Obj1;
                Deleted = Obj1->OL_Header.OH_Layer == Layer;
                break;
            }
            if( Deleted ) {
                if( Prev )      Prev->Next = Next;
                else            Undo->Obj1 = Next;
                FreeUndo( Curr );
            }
            else {
                Prev = Curr;
            }
        }
    }
}


/* Renumber any undo actions that refer to layer #Old */
void ChangeUndoLayer( int Old, int New )
{
    UndoList
        Undo, Curr;
    ObjectList
        Obj1;
    int
        i, n;
    UndoGroup
        *UG;

    for( Undo = Proj->UndoStack; Undo; Undo = Undo->Next ) {
        for( Curr = Undo->Obj1; Curr; Curr = Curr->Next ) {
            switch( Curr->UndoAction ) {
            case U_REPLACE :
                Obj1 = Curr->Obj2;
                if( Obj1->OL_Header.OH_Layer == Old ) {
                    Obj1->OL_Header.OH_Layer = New;
                }
                break;
            case U_UNGROUP :
            case U_REGROUP :
                UG = Curr->Obj2;
                Obj1 = Curr->Obj1;
                n = Obj1->OL_Header.OH_Size;
                for( i = 0; i < n; i++ ) {
                    if( UG[i].OldLayer == Old ) {
                        UG[i].OldLayer = New;
                    }
                }
                if( Obj1->OL_Header.OH_Layer == Old ) {
                    Obj1->OL_Header.OH_Layer = New;
                }
                break;
            case U_RELAYER :
                UG = Curr->Obj2;
                if( UG->OldLayer == Old ) {
                    UG->OldLayer = New;
                }
                /* FALLTHROUGH */
            case U_UNDELETE :
                Obj1 = Curr->Obj1;
                if( Obj1->OL_Header.OH_Layer == Old ) {
                    Obj1->OL_Header.OH_Layer = New;
                }
                break;
            }
        }
    }
}



void KillUndos( void )
{
    int
        i;
    UndoList
        Prev, Curr, Next;
    Project
        *P;

    for( P = ProjList; P; P = P->NextProject ) {
        /* Leave UndoStackDepth elements on the undo stack */
        for(    i = 0, Prev = 0, Curr = P->UndoStack;
                (i < UndoStackDepth) && Curr;
                i++, Prev = Curr, Curr = Curr->Next     )
        {
            /* NOTHING */
        }

        /* Free up the remainder of the undo stack */
        if( Prev )      Prev->Next = 0;
        else            P->UndoStack = 0;
        for( /* NO INIT */; Curr; Curr = Next ) {
            Next = Curr->Next;
            FreeUndo( Curr );
        }
        if( !P->UndoStack ) {
            if( P->RedoAction ) FreeUndo( P->RedoAction );
            P->CurrUndo = P->RedoAction = 0;
        }
    }
}


void PushUndo( void )
{
    int
        i;
    UndoList
        Prev, Curr, Next;

    /* Leave (UndoStackDepth - 1) elements on the undo stack */
    for(        i = 1, Prev = 0, Curr = Proj->UndoStack;
                (i < UndoStackDepth) && Curr;
                i++, Prev = Curr, Curr = Curr->Next     )
    {
        /* NOTHING */
    }

    /* Free up the remainder of the undo stack */
    if( Prev )          Prev->Next = 0;
    else                Proj->UndoStack = 0;
    for( /* NO INIT */; Curr; Curr = Next ) {
        Next = Curr->Next;
        FreeUndo( Curr );
    }

    /* Free the redo action */
    if( Proj->RedoAction ) {
        FreeUndo( Proj->RedoAction );
        Proj->RedoAction = 0;
    }

    /* If undo stack depth is 0, just bomb out */
    if( UndoStackDepth == 0 ) {
        Proj->CurrUndo = Proj->UndoStack = 0;
        return;
    }

    /* Allocate the new undo entry */
    Curr = (UndoList)nalloc( sizeof(struct _ul) );
    Curr->UndoAction = U_MULTIPLE;
    Curr->Obj1 = Curr->Obj2 = 0;
    Curr->Next = Proj->UndoStack;
    Proj->CurrUndo = Proj->UndoStack = Curr;
}


void StartMultiple( void )
{
    UndoList
        New;

    if( !UndoStackDepth )       return;

    New = (UndoList)nalloc( sizeof(struct _ul) );
    New->UndoAction = U_MULTIPLE;

    New->Obj1 = 0;                              /* List of children     */
    New->Obj2 = (void *)Proj->CurrUndo;         /* Parent               */
    New->Next = (UndoList)Proj->CurrUndo->Obj1; /* List of siblings     */
    Proj->CurrUndo->Obj1 = (void *)New;         /* Stick it on head of list */
    Proj->CurrUndo = New;                       /* and stack list       */
}


void EndMultiple( void )
{
    if( !UndoStackDepth )       return;

    Proj->CurrUndo = (UndoList)Proj->CurrUndo->Obj2;    /* Get parent   */
}


void AddUndoAction( int Action, void *Obj1, void *Obj2 )
{
    UndoList
        New;
    ObjectList
        Obj;

    if( !UndoStackDepth ) {
        switch( Action ) {
        case U_REGROUP :
            nfree( Obj1 );
        case U_RELAYER :
        case U_UNGROUP :
            nfree( Obj2 );
            break;

        case U_REPLACE :
            Obj = (ObjectList)Obj2;
            Obj->OL_Prev = Obj->OL_Next = 0;
            FreeList( Obj );
            break;

        case U_UNDELETE :
            Obj = (ObjectList)Obj1;
            Obj->OL_Prev = Obj->OL_Next = 0;
            FreeList( Obj );
            break;
        }
        return;
    }

    New = (UndoList)nalloc( sizeof(struct _ul) );

    /* Store requested action */
    New->UndoAction = Action;
    New->Obj1 = Obj1;
    New->Obj2 = Obj2;

    if( !Proj->CurrUndo ) {
        /* Oops; about to add to a non-existent list */
        PushUndo();
    }

    /* Stick it on the list */
    New->Next = (UndoList)Proj->CurrUndo->Obj1; /* List of siblings */
    Proj->CurrUndo->Obj1 = (void *)New;
}


static UndoList DoOneUndo( UndoList Item )
{
    SelectList
        Sel;
    struct _ol
        Temp;
    UndoGroup
        *List;
    ObjectList
        Curr, Tail, NextObj,
        Obj1, Obj2;
    int
        i, Layer;
    UndoList
        New, RetVal, Next;

    RetVal = 0;

    switch( Item->UndoAction ) {

    case U_DELETE :
        Obj1 = (ObjectList)Item->Obj1;
        Sel = IsSelected( Obj1 );
        if( Sel ) {
            /* UnSelect this object */
            DeleteElem( (void *)Sel,    (void *)&Proj->Selected,
                                        (void *)&Proj->LastSelect );
            nfree( (void *)Sel );
        }
        Damage( Obj1->OL_XMin, Obj1->OL_YMin, Obj1->OL_XMax, Obj1->OL_YMax );
        Layer = Obj1->OL_Header.OH_Layer;

        /* Remove the object from the list */
        DeleteElem( Obj1,       (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer] );
        Item->UndoAction = U_UNDELETE;
        RetVal = Item;
        break;

    case U_REPLACE :
        Obj1 = (ObjectList)Item->Obj1;
        Obj2 = (ObjectList)Item->Obj2;

        Temp = *Obj1;   *Obj1 = *Obj2;  *Obj2 = Temp;
        Obj1->OL_Prev = Temp.OL_Prev;   Obj1->OL_Next = Temp.OL_Next;

        Damage( Obj1->OL_XMin, Obj1->OL_YMin, Obj1->OL_XMax, Obj1->OL_YMax );
        Damage( Obj2->OL_XMin, Obj2->OL_YMin, Obj2->OL_XMax, Obj2->OL_YMax );

        RetVal = Item;
        break;

    case U_UNDELETE :
        Obj1 = (ObjectList)Item->Obj1;
        Layer = Obj1->OL_Header.OH_Layer;

        if( Obj1->OL_Prev )     Obj1->OL_Prev->OL_Next = Obj1;
        else                    Proj->LayerList[Layer] = Obj1;
        if( Obj1->OL_Next )     Obj1->OL_Next->OL_Prev = Obj1;
        else                    Proj->LastList[Layer]  = Obj1;

        Damage( Obj1->OL_XMin, Obj1->OL_YMin, Obj1->OL_XMax, Obj1->OL_YMax );

        Item->UndoAction = U_DELETE;

        RetVal = Item;
        break;

    case U_REGROUP :
        Obj1 = Item->Obj1;
        List = Item->Obj2;
        Layer = Obj1->OL_Header.OH_Layer;

        for(    i = 0, Obj1->OL_Data.O_Objs = Tail = 0;
                i < Obj1->OL_Header.OH_Size;
                i++     )
        {
            Layer = List[i].OldLayer;
            Obj2 = List[i].OldPrev;
            List[i].OldPrev = Obj2->OL_Prev;

            Sel = IsSelected( Obj2 );
            if( Sel ) {
                /* UnSelect this object */
                HighlightObject( Obj1 );
                DeleteElem(     (void *)Sel,    (void *)&Proj->Selected,
                                                (void *)&Proj->LastSelect );
                nfree( (void *)Sel );
            }

            Obj2->OL_Header.OH_Layer = Obj1->OL_Header.OH_Layer;

            DeleteElem( (void *)Obj2,   (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
            AddToTail( (void *)Obj2,    (void *)&Obj1->OL_Data.O_Objs,
                                        (void *)&Tail );
            Damage( Obj2->OL_XMin, Obj2->OL_YMin, Obj2->OL_XMax, Obj2->OL_YMax );
        }

        if( Obj1->OL_Prev )     Obj1->OL_Prev->OL_Next = Obj1;
        else                    Proj->LayerList[Layer] = Obj1;
        if( Obj1->OL_Next )     Obj1->OL_Next->OL_Prev = Obj1;
        else                    Proj->LastList[Layer] = Obj1;

        Item->UndoAction = U_UNGROUP;
        RetVal = Item;
        break;

    case U_UNGROUP :
        Obj1 = Item->Obj1;
        List = Item->Obj2;
        Layer = Obj1->OL_Header.OH_Layer;

        Sel = IsSelected( Obj1 );
        if( Sel ) {
            /* UnSelect this object */
            HighlightObject( Obj1 );
            DeleteElem( (void *)Sel,    (void *)&Proj->Selected,
                                        (void *)&Proj->LastSelect );
            nfree( (void *)Sel );
        }

        DeleteElem( (void *)Obj1,       (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );

        /* Find the tail of the list - it needs to be undone in reverse order */
        for(    i = 0, Curr = Obj1->OL_Data.O_Objs;
                Curr->OL_Next;
                i++, Curr = Curr->OL_Next       )
        {
            /* Nothing */
        }

        /* Go through and replace the objects */
        for(    /* NO INIT */;
                Curr;
                i--, Curr = NextObj )
        {
            NextObj = Curr->OL_Prev;
            Layer = List[i].OldLayer;
            Obj2 = List[i].OldPrev;
            List[i].OldPrev = Curr;

            Curr->OL_Prev = Obj2;
            if( Obj2 )  Curr->OL_Next = Obj2->OL_Next;
            else        Curr->OL_Next = Proj->LayerList[Layer];

            if( Curr->OL_Prev ) Curr->OL_Prev->OL_Next = Curr;
            else                Proj->LayerList[Layer] = Curr;

            if( Curr->OL_Next ) Curr->OL_Next->OL_Prev = Curr;
            else                Proj->LastList[Layer] = Curr;

            Damage( Curr->OL_XMin, Curr->OL_YMin, Curr->OL_XMax, Curr->OL_YMax );
        }
        Item->UndoAction = U_REGROUP;
        RetVal = Item;
        break;

    case U_RELAYER :
        Obj1 = Item->Obj1;
        List = Item->Obj2;
        Layer = Obj1->OL_Header.OH_Layer;
        DeleteElem( (void *)Obj1,       (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
        Layer = List->OldLayer;
        Obj2 = List->OldPrev;

        List->OldLayer = Obj1->OL_Header.OH_Layer;
        List->OldPrev = Obj1->OL_Prev;

        Obj1->OL_Header.OH_Layer = Layer;
        goto RePos;

    case U_REPOSITION :
        Obj1 = (ObjectList)Item->Obj1;
        Obj2 = (ObjectList)Item->Obj2;

        Layer = Obj1->OL_Header.OH_Layer;

        /* Save for re-reposition */
        Item->Obj2 = Obj1->OL_Prev;

        DeleteElem( Obj1,       (void *)&Proj->LayerList[Layer],
                                (void *)&Proj->LastList[Layer] );
RePos:
        Obj1->OL_Prev = Obj2;
        if( Obj2 )              Obj1->OL_Next = Obj2->OL_Next;
        else                    Obj1->OL_Next = Proj->LayerList[Layer];

        if( Obj1->OL_Prev )     Obj1->OL_Prev->OL_Next = Obj1;
        else                    Proj->LayerList[Layer] = Obj1;

        if( Obj1->OL_Next )     Obj1->OL_Next->OL_Prev = Obj1;
        else                    Proj->LastList[Layer] = Obj1;

        Damage( Obj1->OL_XMin, Obj1->OL_YMin, Obj1->OL_XMax, Obj1->OL_YMax );

        RetVal = Item;
        break;

    case U_MULTIPLE :
        RetVal = 0;
        for( New = (UndoList)Item->Obj1; New; New = Next ) {
            Next = New->Next;
            New = DoOneUndo( New );
            New->Next = RetVal;
            RetVal = New;
        }
        Item->Obj1 = (void *)RetVal;
        RetVal = Item;
        break;
    }

    return RetVal;
}


void PerformUndo( void )
{
    if( !Proj->UndoStack )      return;

    if( Proj->RedoAction )      FreeUndo( Proj->RedoAction );

    Proj->RedoAction = Proj->UndoStack;
    Proj->UndoStack = Proj->UndoStack->Next;
    (void)DoOneUndo( Proj->RedoAction );
    Repair();
}


void PerformRedo( void )
{
    if( !Proj->RedoAction )     return;

    (void)DoOneUndo( Proj->RedoAction );
    Repair();

    /* The Next field is already set up for this; just reset the pointers */
    /* This is so that the undo stack is always in a consistent state */
    /* Note that the undo list is only freed in PushUndo() */
    Proj->UndoStack = Proj->RedoAction;
    Proj->RedoAction = 0;
}

/*** EOF objundo.c ***/
