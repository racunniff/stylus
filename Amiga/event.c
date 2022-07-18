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
#include <devices/inputevent.h>

/* LSHIFT, RSHIFT */
#define SHIFT_KEYS      (IEQUALIFIER_LSHIFT|IEQUALIFIER_RSHIFT)

/* LALT, RALT */
#define ALT_KEYS        (IEQUALIFIER_LALT|IEQUALIFIER_RALT)

#define HELPKEY         95              /* RAW keycode of Help key-down */
#define UARROW          76
#define DARROW          77
#define RARROW          78
#define LARROW          79
#define FUNC1           80
#define FUNC2           81
#define FUNC3           82

struct QueueEvent {
    struct IntuiMessage
        *Msg;
    struct QueueEvent
        *Next;
};

static struct QueueEvent
    *EventQueue,
    *LastEvent;

static int
    Escaped;
int
    FlushMoves = 1;


static void GadgetHelp( int X, int Y )
{
    Project
        *Curr;
    struct Window
        *Win;
    struct Gadget
        *Gad;
    int
        WX, WY,
        X1, Y1, X2, Y2;

    /* Check the gadget window */
    if( GadWindow ) {
        WX = X - GadWindow->LeftEdge;   WY = Y - GadWindow->TopEdge;
        if(     (WX >= 0) && (WY >= 0) &&
                (WX < GadWindow->Width) && (WY < GadWindow->Height)     )
        {
            for( Gad = GadWindow->FirstGadget; Gad; Gad = Gad->NextGadget ) {
                X1 = Gad->LeftEdge;             Y1 = Gad->TopEdge;
                X2 = X1 + Gad->Width - 1;       Y2 = Y1 + Gad->Height - 1;
                if( (WX >= X1) && (WX <= X2) && (WY >= Y1) && (WY <= Y2) ) {
                    DoHelp( Gad->GadgetID & 0xFFFF );
                    return;
                }
            }
        }
    }

    /* Check the project windows */
    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        Win = Curr->MD.MyWindow;
        WX = X - Win->LeftEdge; WY = Y - Win->TopEdge;
        if(      (WX < 0) || (WY < 0) ||
                 (WX >= Win->Width) || (WY >= Win->Height)      )
        {
            continue;
        }
        for( Gad = Win->FirstGadget; Gad; Gad = Gad->NextGadget ) {
            X1 = Gad->LeftEdge;         Y1 = Gad->TopEdge;
            X2 = X1 + Gad->Width - 1;   Y2 = Y1 + Gad->Height - 1;
            if( (WX >= X1) && (WX <= X2) && (WY >= Y1) && (WY <= Y2) ) {
                DoHelp( Gad->GadgetID & 0xFFFF );
                return;
            }
        }
    }

    /* Just do the general help */
    DoHelp( -1 );
}


static void EnQueue( struct IntuiMessage *Msg )
{
    struct QueueEvent
        *Ev;

    Ev = nalloc( sizeof( struct QueueEvent ) );

    Ev->Msg = Msg;
    Ev->Next = 0;

    if( LastEvent ) {
        LastEvent->Next = Ev;
    }
    else {
        EventQueue = Ev;
    }
    LastEvent = Ev;
}


void ClearQueue( void )
{
    struct QueueEvent
        *Next;

    for( ; EventQueue; EventQueue = Next ) {
        Next = EventQueue->Next;
        ReplyMsg( (struct Message *)EventQueue->Msg );
        nfree( EventQueue );
    }
}


static struct IntuiMessage *DeQueue( struct MsgPort *Port )
{
    struct IntuiMessage
        *Res;
    struct QueueEvent
        *Next;

    Escaped = 0;
    if( EventQueue ) {
        Res = EventQueue->Msg;
        Next = EventQueue->Next;
        nfree( EventQueue );
        EventQueue = Next;
        if( !EventQueue )       LastEvent = 0;
    }
    else {
        Res = (struct IntuiMessage *)GetMsg( Port );
#ifdef DEMO_INPUT
        if( Res && EventFile )  RecordEvent( Res );
#endif
    }
    return Res;
}


void EventLoop( struct MsgPort *Port )
{
    Project
        *P;
    long
        RMask, IMask, res;
    int
        DoBreak,
        tx, ty,
        n, GadDone;
    struct IntuiMessage
        *Msg;
    float
        MX, MY;
    static struct IntuiMessage
        Vals, OldVals;
    static long
        *MenuList;
    static int
        NumMenu;
    long
        CurrMenu;
    int
        NumCurr;
    void
        *nalloc();

    while( !Done ) {
        RMask = 1 << PV_Port.mp_SigBit;
        RMask |= 1 << ReplyPort.mp_SigBit;
        IMask = 1 << Port->mp_SigBit;

        res = Wait( RMask | IMask | AmigaGuideBit );

        if( res & AmigaGuideBit ) {
            HelpMsg();
        }

        if( res & RMask ) {
            CheckRexx();
        }

        if( res & IMask ) {
            Msg = DeQueue( Port );
            while( Msg ) {
                Vals = *Msg;
                if( Msg->Class != MENUPICK ) {
                    ReplyMsg( (struct Message *)Msg );
                }
                if( RexxLocked() ) switch( Vals.Class ) {

                case RAWKEY :
                    if( Msg->Code == HELPKEY ) {
                        UnlockRexx();
                    }
                    break;

                case MENUPICK :
                    ReplyMsg( (struct Message *)Msg );
                    break;

                }
                else switch( Vals.Class ) {

                case CLOSEWINDOW :
                    OldVals = Vals;
                    if( Vals.IDCMPWindow == GadWindow ) {
                        HandleEvent( GADGET_PICK, 0, 0, VM_TOOLBOX );
                    }
                    else if( Vals.IDCMPWindow == StatusWindow ) {
                        HandleEvent( GADGET_PICK, 0, 0, VM_STATUS );
                    }
                    else if( Vals.IDCMPWindow == CoordWindow ) {
                        HandleEvent( GADGET_PICK, 0, 0, VM_COORDS );
                    }
                    else {
                        HandleEvent( GADGET_PICK, 0, 0, FM_CLOSE );
                    }
                    break;

                case ACTIVEWINDOW :
                    for( P = ProjList; P; P = P->NextProject ) {
                        if( P->MD.MyWindow == Vals.IDCMPWindow )        break;
                    }
                    if( !P )            break;
                    if( P == Proj )     break;

                    HandleEvent( CANCEL, 0, 0, 0 );
                    if( P->GridOn != Proj->GridOn )
                        GadHighlight( GM_LOCK, P->GridOn );
                    if( P->GridDisp != Proj->GridDisp )
                        GadHighlight( GM_DISP, P->GridDisp );
                    if( (!P->Magnets) != (!Proj->Magnets) )
                        GadHighlight( VM_GRAVITY, P->Magnets != 0 );
                    Proj = P;
                    UpdateStatus();
                    break;

                case NEWSIZE :
                    OldVals = Vals;
                    HandleEvent( RESIZE,        Vals.IDCMPWindow->Width,
                                                Vals.IDCMPWindow->Height, 0 );
                    break;

                case IDCMP_MENUHELP :
                    DoHelp( Vals.Code );
                    break;

                case MENUPICK :
                    if(         (OldVals.Class == MENUPICK) &&
                                (OldVals.Code == MENUNULL) &&
                                (Vals.Code == MENUNULL) &&
                                DoubleClick(    OldVals.Seconds, OldVals.Micros,
                                                Vals.Seconds, Vals.Micros ) )
                    {
                        OldVals.Class = 0;
                        HandleEvent( GADGET_PICK, Vals.MouseX, Vals.MouseY,
                                                EM_EDIT );

                        /* Reply to the Intuition message */
                        ReplyMsg( (struct Message *)Msg );
                    }
                    else {
                        OldVals = Vals;

                        /* Count number of menu picks present */
                        NumCurr = 0;
                        CurrMenu = Vals.Code;
                        while( CurrMenu != MENUNULL ) {
                            NumCurr++;
                            CurrMenu = ItemAddress( MenuBar, CurrMenu )->
                                                                NextSelect;
                        }

                        /* Allocate more memory, if needed */
                        if( NumCurr > NumMenu ) {
                            if( NumMenu )       nfree( MenuList );
                            MenuList = nalloc( NumCurr * sizeof(long) );
                            NumMenu = NumCurr;
                        }

                        /* Copy the message list */
                        NumCurr = 0;
                        CurrMenu = Vals.Code;
                        while( CurrMenu != MENUNULL ) {
                            MenuList[NumCurr] = CurrMenu;
                            NumCurr++;
                            CurrMenu = ItemAddress( MenuBar, CurrMenu )->
                                                                NextSelect;
                        }

                        /* Reply to the Intuition message */
                        ReplyMsg( (struct Message *)Msg );

                        /* Handle the events */
                        for( n = 0; n < NumCurr; n++ ) {
                            HandleEvent( GADGET_PICK, 0, 0, MenuList[n] );
                        }
                    }
                    break;

                case RAWKEY :
                    OldVals = Vals;
                    switch( Msg->Code ) {
                    case HELPKEY :
                        GadgetHelp( Vals.IDCMPWindow->LeftEdge+Vals.MouseX,
                                    Vals.IDCMPWindow->TopEdge+Vals.MouseY );
                        break;
                    case LARROW :
                        HandleEvent( GADGET_PICK, 0, 0, SM_LEFT );
                        break;
                    case RARROW :
                        HandleEvent( GADGET_PICK, 0, 0, SM_RIGHT );
                        break;
                    case UARROW :
                        HandleEvent( GADGET_PICK, 0, 0, SM_UP );
                        break;
                    case DARROW :
                        HandleEvent( GADGET_PICK, 0, 0, SM_DOWN );
                        break;
                    case FUNC1 :
                        HandleEvent( GADGET_PICK, 0, 0, VM_TOOLBOX );
                        break;
                    case FUNC2 :
                        HandleEvent( GADGET_PICK, 0, 0, VM_STATUS );
                        break;
                    case FUNC3 :
                        HandleEvent( GADGET_PICK, 0, 0, VM_COORDS );
                        break;
                    }
                    break;

                case VANILLAKEY :
                    OldVals = Vals;
                    switch( Vals.Code ) {
                    case ' ' :
                        HandleEvent( REFRESH, 0, 0, 0 );
                        break;
                    case '\033' :               /* Escape */
                        HandleEvent( CANCEL, 0, 0, 0 );
                        break;
                    case '\r' : case '\n' :     /* Return */
                        HandleEvent( ACCEPT, 0, 0, 0 );
                        break;
                    case '\b' :                 /* Backspace */
                        HandleEvent( BACKSPACE, 0, 0, 0 );
                        break;
                    default :
                        if( CheckRexxChar( Vals.Code ) )        break;
                        GadDone = CheckCharacter( Vals.Code );
                        if( GadDone < 0 )                       break;
                        HandleEvent( GADGET_PICK, 0, 0, GadDone );
                        break;
                    }
                    break;

                case MOUSEBUTTONS :
                    switch( Vals.Code ) {
                    case SELECTUP :
                        if( Vals.Qualifier & SHIFT_KEYS ) {
                            HandleEvent( SHIFT_RELEASE,
                                        Vals.MouseX,Vals.MouseY, 0 );
                        }
                        else if( Vals.Qualifier & ALT_KEYS ) {
                            HandleEvent( ALT_RELEASE,
                                        Vals.MouseX,Vals.MouseY, 0 );
                        }
                        else {
                            HandleEvent( MOUSE_RELEASE,
                                        Vals.MouseX,Vals.MouseY, 0 );
                        }
                        DoBreak = 1;
                        break;
                    case MIDDLEDOWN :
                        /* Treat middle down as same as double menu click */
                        OldVals = Vals;
                        HandleEvent( GADGET_PICK, Vals.MouseX, Vals.MouseY,
                                                EM_EDIT );
                        DoBreak = 1;
                        break;
                    default :
                        DoBreak = 1;
                        break;
                    case SELECTDOWN :
                        DoBreak = 0;
                        break;
                    }

                    if( DoBreak ) {
                        break;
                    }

                    if( (OldVals.Class == MOUSEBUTTONS) &&
                        (OldVals.Code == SELECTDOWN) &&
                        DoubleClick(    OldVals.Seconds, OldVals.Micros,
                                        Vals.Seconds, Vals.Micros ) )
                    {
                        OldVals.Class = 0;
                        HandleEvent( DOUBLE_CLICK, Vals.MouseX,Vals.MouseY, 0 );
                    }
                    else if( Vals.Qualifier & SHIFT_KEYS ) {
                        OldVals = Vals;
                        HandleEvent( SHIFT_CLICK, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    else if( Vals.Qualifier & ALT_KEYS ) {
                        OldVals = Vals;
                        HandleEvent( ALT_CLICK, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    else {
                        OldVals = Vals;
                        HandleEvent( MOUSE_CLICK, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    break;

                case GADGETUP :
                    GadDone = CheckDouble(
                                ((struct Gadget *)Vals.IAddress)->GadgetID );
                    if( (Vals.Qualifier & SHIFT_KEYS) && (GadDone >= 0) ) {
                        OldVals.Class = 0;
                        HandleEvent( GADGET_PICK, 0, 0, GadDone );
                    }
                    else {
                        OldVals = Vals;
                        HandleEvent( GADGET_PICK, 0, 0,
                                ((struct Gadget *)Vals.IAddress)->GadgetID );
                    }
                    break;

                case MOUSEMOVE :
                    if(         (OldVals.Class == MOUSEBUTTONS) &&
                                (OldVals.Code == SELECTDOWN)    )
                    {
                        tx = Vals.MouseX - OldVals.MouseX;
                        if( tx < 0 )    tx = -tx;
                        ty = Vals.MouseY - OldVals.MouseY;
                        if( ty < 0 )    ty = -ty;

                        if( (tx > 10) || (ty > 10) ) {
                            OldVals = Vals;
                        }
                    }

                    if( FlushMoves ) {
                        Msg = DeQueue( Port );
                        if( Msg ) {
                            /* Skip DeQueue(), below */
                            continue;   /* with while(Msg) */
                        }
                    }

                    if( Proj &&
                                (Proj->ShowRulers       ||
                                CoordWindow ||
                                (EchoType != LOC_NONE)) )
                    {
                        vp_gtov(Proj->Paper,Vals.MouseX,Vals.MouseY,&MX,&MY);
                        if( Vals.Qualifier & SHIFT_KEYS ) {
                            /* Munge the mouse location... */
                            ShiftMove( &MX, &MY );
                        }
                        if( Proj->ShowRulers ) {
                            TrackRuler( MX, MY );
                        }
                        if( EchoType != LOC_NONE ) {
                            UpdateEcho(CurrX, CurrY, MX, MY, EchoType, EFlags);
                            CurrX = MX; CurrY = MY;
                            EFlags = 0x03;
                        }
                        else if( CoordWindow ) {
                            UpdateCoords( MX, MY, 1 );
                        }
                    }
                    if( Vals.Qualifier & SHIFT_KEYS ) {
                        HandleEvent( SHIFT_MOVE, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    else if( Vals.Qualifier & ALT_KEYS ) {
                        HandleEvent( ALT_MOVE, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    else {
                        HandleEvent( MOUSE_MOVE, Vals.MouseX, Vals.MouseY, 0 );
                    }
                    break;

                default :
                    break;
                }                       /* End Switch */
                Msg = DeQueue( Port );
            }                   /* End while( Msg = GetMsg( Port ) */
        }                       /* End if( mask & IMask ) */

    }                           /* End while( !Done ) */
    return;
}                               /* End EventLoop() */


int CheckForEscape( struct MsgPort *Port )
{
    struct IntuiMessage
        *Msg;

    if( RexxLocked() )  return 0;
    if( Escaped )       return 1;

    while( Msg = (struct IntuiMessage *)GetMsg( Port ) ) {

#ifdef DEMO_INPUT
        if( EventFile ) RecordEvent( Msg );
#endif

        switch( Msg->Class ) {
        case MOUSEMOVE :
            /* Always ignore these */
            ReplyMsg( (struct Message *)Msg );
            break;

        case MOUSEBUTTONS :
            if( (Msg->Code != SELECTDOWN) && (Msg->Code != MIDDLEDOWN) ) {
                /* Only pay attention to selectdown msgs */
                ReplyMsg( (struct Message *)Msg );
                break;
            }
            EnQueue( Msg );
            return Escaped = 1;

        case RAWKEY :
            if( Msg->Code >= 0x80 ) {
                /* Key-up code; we ignore them. */
                ReplyMsg( (struct Message *)Msg );
                break;
            }
            EnQueue( Msg );
            return Escaped = 1;

        case VANILLAKEY :
        case GADGETUP :
        case MENUPICK :
        case IDCMP_MENUHELP :
        case MENUVERIFY :
            EnQueue( Msg );
            return Escaped = 1;

        default :
            EnQueue( Msg );
            return 0;
        }
    }
    return 0;
}


/*** EOF event.c ***/
