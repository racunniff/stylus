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


#ifndef DEMO_COPY
void DoCut( SelectList Sel, int Interactive )
{
    ObjectList
        Obj;
    SelectList
        Curr;
    long
        ObjSize;
    int
        i;
     ProjFont
        Which;

    if( StartWrite() < 0 ) {
        Error( "Can't open clipboard", (char *)0 );
        return;
    }

    for( Which = FontsUsed; Which; Which = Which->NextFont ) {
        Which->NumUses = 0;
    }

    ObjSize = 0;
    for( Curr = Sel; Curr; Curr = Curr->SL_Next ) {
        ObjSize += ObjectSize( Curr->SL_Object );
    }

    WriteDefs = 0;
    if( !WriteHeader( WriteClip, (void *)0, ObjSize ) ) {
        Error( "Can't write clip", (char *)0 );
        EndWrite();
        return;
    }

    for( i = 0; i < Proj->NumLayers; i++ ) {
        for( Obj = Proj->LayerList[i]; Obj; Obj = Obj->OL_Next ) {
            if( IsSelected( Obj ) ) {
                if( WriteObject( Obj, WriteClip, (void *)0 ) < 0 ) {
                    Error( "Can't write clip", (char *)0 );
                    WrapupWrite();
                    EndWrite();
                    return;
                }
            }
        }
    }

    WrapupWrite();
    EndWrite();

    PushUndo();
    for( Curr = Sel; Curr; Curr = Curr->SL_Next ) {
        if(     Interactive &&
                (Curr->SL_Object->OL_Header.OH_Kind == O_EXTERNAL) &&
                (Curr->SL_Object->OL_Data.O_Extern->Flags & EXT_CUT)    ) {
            sprintf( ExtrnCmd, "%s CUT %d",
                        Curr->SL_Object->OL_Data.O_Extern->CallBack,
                        (long)Curr->SL_Object->OL_Data.O_Extern->Object );
            CallRex( ExtrnCmd );
        }
        else {
            if( !Interactive && IsSelected( Curr->SL_Object ) )
                UnSelectOne( Curr->SL_Object );
            DeleteOne( Curr->SL_Object, 0 );
            Curr->SL_Object = (ObjectList)0;
        }
    }

    if( Interactive ) {
        UnSelect( 1 );  /* ??? */
        Repair();
    }
}


void DoCopy( SelectList Sel, int Interactive )
{
    ObjectList
        Obj;
    SelectList
        Curr;
    long
        ObjSize;
    int
        i;
    ProjFont
        Which;

    if( StartWrite() < 0 ) {
        Error( "Can't open clipboard", (char *)0 );
        return;
    }

    for( Which = FontsUsed; Which; Which = Which->NextFont ) {
        Which->NumUses = 0;
    }

    ObjSize = 0;
    for( Curr = Sel; Curr; Curr = Curr->SL_Next ) {
        ObjSize += ObjectSize( Curr->SL_Object );
    }

    WriteDefs = 0;
    if( !WriteHeader( WriteClip, (void *)0, ObjSize ) ) {
        Error( "Can't write clip", (char *)0 );
        EndWrite();
        return;
    }

    for( i = 0; i < Proj->NumLayers; i++ ) {
        for( Obj = Proj->LayerList[i]; Obj; Obj = Obj->OL_Next ) {
            if( IsSelected( Obj ) ) {
                if( WriteObject( Obj, WriteClip, (void *)0 ) < 0 ) {
                    WrapupWrite();
                    EndWrite();
                    Error( "Error writing clipboard.", (char *)0 );
                }
            }
        }
    }

    WrapupWrite();
    EndWrite();
}
#endif


void DoPaste( void )
{
    long
        NBytes;
    ObjectList
        Last,
        Curr;
    SelectList
        Sel;
    int
        res;
    int16
        TX, TY;
    float
        XMin, YMin, XMax, YMax;

    if( StartRead() < 0 ) {
        Error( "Can't open clipboard", (char *)0 );
        return;
    }

    if( !ReadHeader( ReadClip, &NBytes, (void *)0 ) ) {
        Error( "Can't read clipboard", (char *)0 );
        EndRead();
        return;
    }

    StartSnooze();
    ChangeDefs = 0;
    PushUndo();

    Last = 0;
    do {
        res = ReadObject( &Curr, ReadClip, (void *)0, (int *)&NBytes );
        if( res > 0 && Curr ) {
            AddToTail(  (void *)Curr,
                        (void *)&Proj->LayerList[Proj->CurrLayer],
                        (void *)&Proj->LastList[Proj->CurrLayer]        );
            Curr->OL_Header.OH_Layer = Proj->CurrLayer;

            AddUndoAction( U_DELETE, (void *)Curr, (void *)0 );
            if( !Last ) Last = Curr;
        }
    } while( res > 0 );

    BG_Fill();

    WrapupRead( 0 );
    EndSnooze();

    /* Select the pasted objects */
    XMin = YMin = FLOAT_INF;
    XMax = YMax = -FLOAT_INF;

    UnSelect( 1 );
    for( Curr = Last; Curr; Curr = Curr->OL_Next ) {
        Sel = nalloc( sizeof(struct _sl) );
        Sel->SL_Object = Curr;

        if( Curr->OL_XMin < XMin )      XMin = Curr->OL_XMin;
        if( Curr->OL_XMin > XMax )      XMax = Curr->OL_XMin;
        if( Curr->OL_XMax < XMin )      XMin = Curr->OL_XMax;
        if( Curr->OL_XMax > XMax )      XMax = Curr->OL_XMax;

        if( Curr->OL_YMin < YMin )      YMin = Curr->OL_YMin;
        if( Curr->OL_YMin > YMax )      YMax = Curr->OL_YMin;
        if( Curr->OL_YMax < YMin )      YMin = Curr->OL_YMax;
        if( Curr->OL_YMax > YMax )      YMax = Curr->OL_YMax;

        AddToTail( (void *)Sel, (void *)&Proj->Selected,
                                (void *)&Proj->LastSelect       );
    }

    /* Go into MOVE mode */
    if( Proj->Selected ) {
        GadHighlight( OM_MOVE, 1 );
        PushGadget();
        CurrGadget = OM_MOVE;
        vp_vtog( Proj->Paper, (XMin+XMax)/2, (YMin+YMax)/2, &TX, &TY );
        DoCommand( MOUSE_CLICK, TX, TY, OM_MOVE );
    }

    EndRead();

    if( res < 0 ) {
        Error( "Error reading clipboard.", (char *)0 );
    }
}

/*** EOF objclip.c ***/
