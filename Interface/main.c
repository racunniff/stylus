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
#include <libraries/dos.h>

/* TBD: Prototypes somewhere else */
char *BaseName( char * );

int main( int argc, char **argv )
{
    argc = AmigaMain( argc, &argv );

    GlobInit( argc, argv );

    GadHighlight( DM_BEZIER, 1 );
    DoZoom( Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX );

    Done = 0;

Restarted :
    if( setjmp( reopen_buf ) ) {
        /* We re-opened the display.  Restart. */
        goto Restarted;
    }

    EventLoop( MyMsgPort );

    GlobTerm();
    DrawProcess->pr_WindowPtr = OldWindowPtr;
    UseWorkBench = 1;
    nexit( 0 );

    /*NOTREACHED*/
    return 0;
}

void HandleEvent( int event, int mx, int my, int item )
{
    switch( event ) {
    case RESIZE :
        if( !Proj )     break;
        ResizeWindow();
        vp_destroy( Proj->Paper );
        Proj->Paper = MakeVP(   Proj,
                                Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY );
        /* Fallthru */
    case REFRESH :
        if( !Proj )     break;
        SaveEcho();
        Color0();
        ProjRect(       Proj->DMinX, Proj->DMinY,
                        Proj->DMaxX, Proj->DMaxY        );
        DisplayAll();
        UnSelect( 0 );
        RestoreEcho();
        DoCommand( REFRESH, 0, 0, CurrGadget );
        break;

    case CANCEL :
        EndAction();    
        if( !Proj )     break;
        Repeat = -2.;
        UpdateStatus();
        DoCommand( CANCEL, 0, 0, CurrGadget );
        break;

    case GADGET_PICK :
        MainGadget( item, mx, my );
        break;

    default :
        if( !Proj )     break;
        DoCommand( event, mx, my, CurrGadget );
        break;
    }
}


void MainGadget( int NewCommand, int MouseX, int MouseY )
{
    if( (MENUNUM( NewCommand ) != FILE_MENU) && Proj )
        ActivateProj();

    switch( MENUNUM( NewCommand ) ) {
    case FILE_MENU :
        if( DoFileMenu( NewCommand ) ) {
            Done = 1;
        }
        break;
    case EDIT_MENU :
    case EDIT2_MENU :
        DoEditMenu( NewCommand, MouseX, MouseY );
        break;
    case MVIEW_MENU :
        DoMViewMenu( NewCommand );
        break;
    case SETTINGS_MENU :
        DoSettings( NewCommand );
        break;
    case HELP_MENU :
        DoHelpMenu( NewCommand );
        break;
    case USER_MENU :
        DoUserMenu( NewCommand );
        break;

    case VIEW_MENU :
        DoViewMenu( NewCommand );
        break;
    case DRAW_MENU :
        DoDrawMenu( NewCommand );
        break;
    case OBJECT_MENU :
        DoObjectMenu( NewCommand );
        break;
    case GRID_MENU :
        DoGridMenu( NewCommand );
        break;
    case SLIDE_MENU :
        DoSlideMenu( NewCommand );
        break;
    case KEYBOARD_MENU :
        DoKeyMenu( NewCommand );
        break;
    }
}


Project *MakeNewProj( char *FileName, char *DirName, int Old )
{
    Project
        *NewProj;
    extern char
        DefaultFont[];

    NewProj = CreateProject( DirName, FileName );
    if( !NewProj )      return 0;
    NewProj->NextProject = ProjList;
    ProjList = NewProj;
    NewProj = NewProj->NextProject;

    /* Turn off grid and magnet display */
    if( Proj ) {
        if( Proj->GridOn )      GadHighlight( GM_LOCK, 0 );
        if( Proj->GridDisp )    GadHighlight( GM_DISP, 0 );
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 0 );
    }

    /*NewProj = Proj;*/
    Proj = ProjList;
    CurrFont = GetFontByName( DefaultFont );
    NoCancel = 1;
    if( *FileName || *DirName ) {
        (void)strcpy( OutputName, DirName );
        if(     *DirName &&
                (DirName[ strlen( DirName ) - 1 ] != ':') &&
                (DirName[ strlen( DirName ) - 1 ] != '/') )
        {
            (void)strcat( OutputName, "/" );
        }

        (void)strcat( OutputName, FileName );
        (void)strcpy( InputName, OutputName );

        StartSnooze();
        (void)ReadFile();
        EndSnooze();
    }
    if( !Proj->NumLayers )  {
        if( !MakeDefault( Proj ) ) {
            Proj = ProjList = NewProj;
        }
    }
    ActivateProj();
    DoZoom( Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX );
    NoCancel = 0;
    UpdateStatus();
    /*if( NewProj )     Proj = NewProj;*/
}


int DoFileMenu( int Which )
{
    Project
        *NewProj,
        *CreateProject();
    static char
        FullPath[ FCHARS + MAXPATH + 1 ],
        DirName[MAXPATH],
        FileName[FCHARS + 1];
    int
        i, n,
        RetValue;
    void
        SaveFile();

    RetValue = 0;

    if( (CurrGadget == EM_EDIT) || (CurrGadget == VM_INZOOM) ) {
        return 0;
    }

    switch( Which ) {
    case FM_ABOUT :
        DoAbout();
        break;

    case FM_QUIT :
        RetValue = 1;
        for(NewProj=ProjList;NewProj;NewProj=NewProj->NextProject) {
            if( !NewProj->Saved ) {
                RetValue = GetString( "Current changes will be lost!",
                                                "OK", "Cancel", (char *)0, 0 );
                break;
            }
        }
        if( RetValue && !OKToClose() ) {
            RetValue = 0;
        }
        break;

#ifndef DEMO_COPY
    case FM_SAVE_AS :
        if( !Proj )     return 0;
        if( !GetFileName( Proj->DirName, Proj->FileName, "Save as:" ) ) {
            break;
        }
        /* FALLTHROUGH */

    case FM_SAVE :
        if( !Proj )     return 0;
        (void)strcpy( OutputName, Proj->DirName );
        if(             *Proj->DirName &&
                        (Proj->DirName[ strlen( Proj->DirName ) - 1 ] != ':') &&
                        (Proj->DirName[ strlen( Proj->DirName ) - 1 ] != '/') )
        {
                (void)strcat( OutputName, "/" );
        }
        (void)strcat( OutputName, Proj->FileName );
        SaveFile( Which );
        break;
#endif

    case FM_NEW :
        (void)MakeNewProj( "", "", 0 );
        break;

    case FM_OPEN :
        if( GetFileName( DirName, FileName, "Open File:" ) ) {
            (void)MakeNewProj( FileName, DirName, 0 );
        }
        break;

    case FM_CLOSE :
        if( !Proj )             return 0;
        RetValue = CloseProj();
        break;

    case FM_OUTPUTSIZE :
        if( !Proj )     return 0;
        for( i = GadgetSP; i >= 0; i-- ) {
            DoCommand( CANCEL, 0, 0, CurrGadget );
        }
        PushGadget();
        CurrGadget = Which;
        break;

    case FM_PAGE :
        if( !Proj )     return 0;
        if( ProjectPrefs() < 0 )        break;
        UpdateStatus();
        FullZoom();
        break;

    case FM_IMPORT :
        Import();
        break;

    case FM_BITMAP :
        if( !Proj )             return 0;
        if( !GetFileName( DirName, FileName, "Import Bitmap" ) )
            break;

        strcpy( FullPath, DirName );
        if( *FullPath &&        (FullPath[strlen(FullPath)-1] != ':') &&
                                (FullPath[strlen(FullPath)-1] != '/') )
        {
            strcat( FullPath, "/" );
        }
        strcat( FullPath, FileName );
        ReadBitmap( FullPath, 1, (ObjBitmap **)0 );
        break;

    case FM_DR2D :
        if( !Proj )             return 0;
        if( !GetFileName( DirName, FileName, "Import DR2D" ) )
            break;
        strcpy( FullPath, DirName );
        if( *FullPath &&        (FullPath[strlen(FullPath)-1] != ':') &&
                                (FullPath[strlen(FullPath)-1] != '/') )
        {
                strcat( FullPath, "/" );
        }
        strcat( FullPath, FileName );
        ImportFile( FullPath );
        break;

#ifndef DEMO_COPY
    case FM_OUTPUT :
        if( !Proj )             return 0;
        StartSnooze();
        DoPlot(Proj->P_XMIN, Proj->P_YMIN, Proj->P_XMAX, Proj->P_YMAX, "");
        EndSnooze();
        break;
#endif

    default :
        if( !Proj )             return 0;

        switch( ITEMNUM(Which) ) {
        case FMI_IMPORT :
            n = SUBNUM(Which) - 3;
            strcpy( FullPath, ImportPath );
            if( FullPath[strlen(FullPath)-1] != ':' ) {
                strcat( FullPath, "/" );
            }
            strcat( FullPath, ImportDrivers[n] );
            DoImport( FullPath );
            break;

#ifndef DEMO_COPY
        case FMI_OUTPUT :
            StartSnooze();
            n = SUBNUM(Which) - 1;
            strcpy( FullPath, ExportPath );
            if( FullPath[strlen(FullPath)-1] != ':' ) {
                strcat( FullPath, "/" );
            }
            strcat( FullPath, ExportDrivers[n] );
            DoPlot(     Proj->PlotMinX, Proj->PlotMinY,
                        Proj->PlotMaxX, Proj->PlotMaxY,
                        FullPath );
            EndSnooze();
            break;
#endif
        }
        break;
    }

    return RetValue;
}


#ifndef DEMO_COPY
void SaveFile( int Which )
{
    char
        *Base,
        *BaseName();
    long
        Lock(),
        FileLock;
    void
        UnLock();

    if( !*OutputName ) {
        if( GetFileName( Proj->DirName, Proj->FileName, "Save As:" ) ) {
            (void)strcpy( OutputName, Proj->DirName );
            if(         *Proj->DirName &&
                        (Proj->DirName[ strlen( Proj->DirName ) - 1 ] != ':') &&
                        (Proj->DirName[ strlen( Proj->DirName ) - 1 ] != '/') )
            {
                (void)strcat( OutputName, "/" );
            }
            (void)strcat( OutputName, Proj->FileName );
        }
        else {
            return;
        }
    }

    if( !*OutputName ) {
        ProjTitle( "Untitled" );
        return;
    }

    strcpy( Proj->DirName, OutputName );
    Base = BaseName( Proj->DirName );
    strcpy( Proj->FileName, Base );
    if( (Base == Proj->DirName) || (Base[-1] == ':') ) {
        Base[0] = 0;
    }
    else {
        Base[-1] = 0;
    }

    ProjTitle( Proj->FileName );

    if( Which == FM_SAVE_AS ) {
        FileLock = Lock( OutputName, ACCESS_READ );
        if( FileLock ) {
            UnLock( FileLock );
            if( !GetString( "File exists. Replace it?",
                                "Yes", "No", (char *)0, 0 ) )
            {
                return;
            }
        }
    }
    StartSnooze();
    (void)WriteFile();
    if( SaveIcons )     SaveIcon( OutputName );
    EndSnooze();
    Proj->Saved = 1;
}
#endif


static int CheckFillStyle( ObjectList Obj )
{
    int
        Res;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_C_BEZ :
    case O_TEXTPATH :
    case O_TEXT :
        Res = Obj->OL_Header.OH_FStyle == F_PATTERN;
        if( Res ) {
            Obj->OL_Header.OH_FStyle = F_COLOR;
        }
        break;

    case O_EXTERNAL :
        Res = CheckFillStyle( Obj->OL_Data.O_Extern->Object );
        break;

    case O_MASK :
        Res = 1;
        break;

    case O_GROUP :
        Res = 0;
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            if( CheckFillStyle( Obj ) ) Res = 1;
        }
        break;

    default :
        Res = 0;
    }

    return Res;
}

void DoEditMenu( int Which, int MouseX, int MouseY )
{
    SelectList
        List, Tail, Curr;
    ObjectList
        Obj;
    ObjectHeader
        Styles;
    int
        i, n, Val;

    if( !Proj ) return;

    if( (CurrGadget == EM_EDIT) || (CurrGadget == VM_INZOOM) ) {
        return;
    }

    for( i = GadgetSP; i >= 0; i-- ) {
        DoCommand( CANCEL, 0, 0, CurrGadget );
    }

    switch( Which ) {
    case EM_ATTR :
        Obj = 0;
        for( Curr = Proj->Selected; Curr && !Obj; Curr = Curr->SL_Next ) {
            switch( Curr->SL_Object->OL_Header.OH_Kind ) {
            case O_TEXT :
            case O_TEXTPATH :
            case O_O_BEZ :
            case O_C_BEZ :
            case O_MASK :
                Obj = Curr->SL_Object;
                break;
            }
        }

        if( Obj ) {
            Styles = Obj->OL_Header;
        }
        else {
            Styles = ObjectModes;
        }

        n = GetStyles( &Styles );
        if( n != 0 ) {
            if( Proj->Selected ) {
                ChangeObjs(     ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                                &Styles,
                                CH_FSTYLE | CH_FCOLOR | CH_ECAP |
                                CH_ESTYLE | CH_ECOLOR | CH_WEIGHT |
                                CH_EJOIN );
                if( n > 0 )     Repair();
            }
            else {
                ObjectModes.OH_EStyle = Styles.OH_EStyle;
                ObjectModes.OH_EJoin  = Styles.OH_EJoin;
                ObjectModes.OH_FStyle = Styles.OH_FStyle;
                ObjectModes.OH_EColor = Styles.OH_EColor;
                ObjectModes.OH_FColor = Styles.OH_FColor;
                ObjectModes.OH_Weight = Styles.OH_Weight;
                UpdateStatus();
            }
        }
        if( n < 0 ) {
            DisplayAll();
            UnSelect( 0 );
        }
        break;
    case EM_OBJTOFILL :
        if( ObjectModes.OH_FStyle != 2 )                break;
        if( !Proj->Selected )                   break;
        Val = ObjectModes.OH_FColor;
        if( Proj->LinePatts[Val] )              FreeList(Proj->LinePatts[Val]);
        Obj = CopyObject( Proj->Selected->SL_Object, 0., 0. );
        if( CheckFillStyle( Obj ) ) {
            Error( "Can't have nested patterns", (char *)0 );
        }
        Proj->LinePatts[Val] = Obj;
        UpdatePat( Val );
        Proj->PattChanged[Val] = 1;
        DisplayAll();
        UnSelect(0);
        RestoreEcho();
        UpdateStatus();
        break;
    case EM_FILLTOOBJ :
        if( ObjectModes.OH_FStyle != 2 )                break;
        Val = ObjectModes.OH_FColor;
        if( !Proj->LinePatts[Val] )                     break;

        /* Add the object to the object list */
        Obj = CopyObject( Proj->LinePatts[Val], 0., 0. );
        Obj->OL_Header.OH_Layer = Proj->CurrLayer;
        Obj->OL_Prev = Proj->LastList[Proj->CurrLayer];
        Obj->OL_Next = 0;
        if( Proj->LastList[Proj->CurrLayer] )
            Proj->LastList[Proj->CurrLayer]->OL_Next = Obj;
        else
            Proj->LayerList[Proj->CurrLayer] = Obj;
        Proj->LastList[Proj->CurrLayer] = Obj;

        /* Add the object to the undo list */
        PushUndo();
        AddUndoAction( U_DELETE, (void *)Obj, (void *)0 );

        /* Display the object */
        DisplayNew( Obj, 1 );
        break;
    case EM_TYPEFACE :
        GetTypeface();
        break;
    case EM_UNDO :              PerformUndo();                  break;
    case EM_REDO :              PerformRedo();                  break;
#ifndef DEMO_COPY
    case EM_CUT :               DoCut( Proj->Selected, 1 );     break;
    case EM_COPY :              DoCopy( Proj->Selected, 1 );    break;
#endif
    case EM_PASTE :             DoPaste();                      break;
    case EM_SELECT_ALL :        SelectAll();                    break;
    case EM_SMOOTH :            SmoothObjs();                   break;
    case EM_UNSMOOTH :          UnsmoothObjs();                 break;
    case EM_BREAK :             BreakObjs();                    break;
    case EM_JOIN :              JoinObjs( Proj->Selected, 1 );  break;
    case EM_ALIGN :             AlignObjs();                    break;
    case EM_DELETE :            DeleteObjs();                   break;
    case EM_GROUP :             GroupObjs();                    break;
    case EM_UNGROUP :           UngroupObjs();                  break;
    case EM_EDIT :
        DoEditPoly( Proj->Paper, SHIFT_CLICK, MouseX, MouseY );
        break;
    case EM_MAKEPATH :
        DoTextToObj();
        break;
    case EM_CHANGE :
        List = Tail = 0;
        PushUndo();

        for( i = 0; i < Proj->NumLayers; i++ ) {
            for( Obj = Proj->LayerList[i]; Obj; Obj = Obj->OL_Next ) {
                if( IsSelected( Obj ) ) {
                    Curr = nalloc( sizeof( struct _sl ) );
                    Curr->SL_Object = Obj;
                    AddToTail( (void *)Curr, (void *)&List, (void *)&Tail );
                }
            }
        }
        for( Curr = List; Curr; Curr = Tail ) {
            Tail = Curr->SL_Next;
            ReLayer( Curr->SL_Object, Proj->LayerNames[Proj->CurrLayer] );
            nfree( Curr );
        }

        UnSelect( 1 );
        Repair();
        break;

    case EM_FITCURVE :  DoFitCurve();           break;
    case EM_MASK :      DoPasteInside();        break;

    case EM_OPEN :
        ObjectModes.OH_Kind = O_O_BEZ;
        ChangeObjs( (1<<O_O_BEZ)|(1<<O_C_BEZ), &ObjectModes, CH_KIND );
        Repair();
        break;

    case EM_CLOSE :
        ObjectModes.OH_Kind = O_C_BEZ;
        ChangeObjs( (1<<O_O_BEZ)|(1<<O_C_BEZ), &ObjectModes, CH_KIND );
        Repair();
        break;

    case EM_WARP :      DoWarp();               break;
    case EM_BLEND :     DoBlend();              break;
    case EM_PERSP :     DoPerspective();        break;

    case EM_SKEW :
    case EM_MIRROR :
        PushGadget();
        CurrGadget = Which;
        break;
    }
    Proj->Saved = 0;
}


static void NewZoom( float X, float Y, float W, float H )
{
    if( Proj->P_XMIN < Proj->P_XMAX ) {
        if( Proj->P_YMIN < Proj->P_YMAX ) {
            DoZoom( X, Y, X+W, Y+H );
        }
        else {
            DoZoom( X, Y, X+W, Y-H );
        }
    }
    else {
        if( Proj->P_YMIN < Proj->P_YMAX ) {
            DoZoom( X, Y, X-W, Y+H );
        }
        else {
            DoZoom( X, Y, X-W, Y-H );
        }
    }
    UnSelect( 0 );
}


void DoMViewMenu( int Which )
{
    static char
        Request[80];
    float
        Temp;
    double
        atof();
    float
        W, H, G,
        X, Y,
        WW, HH;

    if( !Proj ) return;
    if( CurrGadget == VM_INZOOM ) {
        DoCommand( CANCEL, 0, 0, VM_INZOOM );
    }

    switch( Which ) {
    case VM_100 :
        WindowUnits( &W, &H );
        NewZoom( Proj->P_XMIN, Proj->P_YMIN, W, H );
        break;
    case VM_IN :
        X = (Proj->PaperMinX + Proj->PaperMaxX) / 2;
        Y = (Proj->PaperMinX + Proj->PaperMaxX) / 2;
        WW = (Proj->PaperMaxX - Proj->PaperMinX) / 2;
        HH = (Proj->PaperMaxY - Proj->PaperMinY) / 2;
        if( WW < 0 )    WW = -WW;
        if( HH < 0 )    HH = -HH;
        if( Proj->P_XMIN < Proj->P_XMAX )       X -= WW / 2;
        else                                    X += WW / 2;
        if( Proj->P_YMIN < Proj->P_YMAX )       Y -= HH / 2;
        else                                    Y += HH / 2;
        NewZoom( X, Y, WW, HH );
        break;
    case VM_OUT :
        ZoomOut();
        UnSelect( 0 );
        break;
    case VM_WIDTH :
        WindowUnits( &W, &H );
        WW = Proj->P_XMAX - Proj->P_XMIN;
        if( WW < 0 )    WW = -WW;
        G = (WW)/(W);           /* Expansion factor */
        NewZoom( Proj->P_XMIN, Proj->P_YMIN, WW, (G)*(H) );
        break;
    case VM_HEIGHT :
        WindowUnits( &W, &H );
        HH = Proj->P_YMAX - Proj->P_YMIN;
        if( HH < 0 )    HH = -HH;
        G = (HH)/(H);           /* Expansion factor */
        NewZoom( Proj->P_XMIN, Proj->P_YMIN, (G)*(W), HH );
        break;
    case VM_VARIABLE :
        if( !GetString( "Zoom percent:", "OK", "Cancel", Request, 80 ) ) {
            break;
        }
        G = (atof(Request) / 100.0);
        if( (G < EPSILON) || (G > 1600.) )      break;

        WW = (Proj->P_XMAX - Proj->P_XMIN) / G;
        HH = (Proj->P_YMAX - Proj->P_YMIN) / G;
        if( WW < 0 )    WW = -WW;
        if( HH < 0 )    HH = -HH;
        if( G > 1. ) {
            /* Zoom in... */
            X = (Proj->P_XMAX + Proj->P_XMIN) / 2;
            Y = (Proj->P_YMAX + Proj->P_YMIN) / 2;
            if( Proj->P_XMIN < Proj->P_XMAX )   X -= WW / 2;
            else                                X += WW / 2;
            if( Proj->P_YMIN < Proj->P_YMAX )   Y -= HH / 2;
            else                                Y += HH / 2;
        }
        else {
            /* Zoom out... */
            X = Proj->P_XMIN;
            Y = Proj->P_YMIN;
        }
        NewZoom( X, Y, WW, HH );
        break;

    case VM_PAGE :
        FullZoom();
        break;

    case VM_GRID :
        G = ExtUnits( Proj->Units, Proj->GridSize );

        (void)sprintf( Request, G_FORMAT, (G) );
        if( GetString( "Grid size:", "OK", "Cancel", Request, 80 ) ) {
            Temp = atof( Request );
            if( Temp < (1.0/1024.0) ) {
                Temp = (1.0/1024.0);
            }

            Proj->GridSize = IntUnits( Proj->Units, Temp );

            if( Proj->GridDisp == 1 ) {
                DisplayAll();
                UnSelect( 0 );
            }
        }
        break;

    case VM_LAYERS :
        if( EditLayers() ) {
            Proj->Saved = 0;
            DisplayAll();
            UnSelect( 0 );
        }
        return;

    case VM_RULERS :
        SetRulers();
        break;

    case VM_REPAINT :
        SaveEcho();
        Color0();
        ProjRect(       Proj->DMinX, Proj->DMinY,
                        Proj->DMaxX, Proj->DMaxY        );
        DisplayAll();
        UnSelect( 0 );
        RestoreEcho();
        DoCommand( REFRESH, 0, 0, CurrGadget );
        break;
    }
}


void DoSettings( int Which )
{
    int
        i;
    Project
        *SaveProj;

    switch( Which ) {
    case SM_CREATE_ICONS :
        SaveIcons = IsChecked( MenuBar, 4, 0 );
        break;

    case SM_SAVE :
        SaveSettings();
        break;

    case SM_EDIT :
        ChangeEditPrefs();
        break;

    case SM_PAGE :
        SaveProj = Proj;
        Proj = &ProjProto;
        (void)ProjectPrefs();
        Proj = SaveProj;
        break;

    case SM_DISP :
        ChangePrefs();
        break;

    case SM_FONTMGR :
        FontManager();
        break;
    }
}


void DoDrawMenu( int Which )
{
    int
        i;

    if( !Proj ) return;

    for( i = GadgetSP; i >= 0; i-- ) {
        DoCommand( CANCEL, 0, 0, CurrGadget );
    }

    switch( Which ) {
    case DM_REGULAR :
        SetRegular();
        return;
    case DM_ARC :
        SetArc();
        return;
    case DM_MARQUEE :
        PushGadget();
        CurrGadget = DM_MARQUEE;
        return;
    }

    switch( Which ) {
    case DM_SELECT :
        if( CurrGadget == DM_SELECT ) {
            UnSelect(1);
        }
        break;
    }

    GadHighlight( CurrGadget, 0 );
    CurrGadget = Which;
    GadHighlight( Which, 1 );
}


void DoObjectMenu( int Which )
{
    ObjectList
        Obj;
    float
        TY;
    int
        i;

    if( Which == OM_REXX ) {
        if( RxIcon && *RxIcon ) CallRex( RxIcon );
        return;
    }

    if( !Proj ) return;

    for( i = GadgetSP; i >= 0; i-- ) {
        DoCommand( CANCEL, 0, 0, CurrGadget );
    }

    switch( Which ) {
    case OM_MOVE_CONTROL :      DoAbsMove();    break;
    case OM_SIZE_CONTROL :      SetSize();      break;
    case OM_ROT_CONTROL :       SetRot();       break;

    case OM_RESIZE :            DoResize();     break;
    case OM_ROTATE :            DoRotate();     break;

    case OM_COPY :
    case OM_MOVE :
        if( !Proj->Selected )   break;
        GadHighlight( Which, 1 );
        PushGadget();
        CurrGadget = Which;
        break;

    case OM_GETSTYLE :
        if( !Proj->Selected )   break;
        Obj = Proj->Selected->SL_Object;
        if( Obj->OL_Header.OH_Kind == O_BITMAP )        break;
        ObjectModes.OH_EStyle = Obj->OL_Header.OH_EStyle;
        ObjectModes.OH_EColor = Obj->OL_Header.OH_EColor;
        ObjectModes.OH_EJoin  = Obj->OL_Header.OH_EJoin;
        ObjectModes.OH_FStyle = Obj->OL_Header.OH_FStyle;
        ObjectModes.OH_FColor = Obj->OL_Header.OH_FColor;
        ObjectModes.OH_Weight = Obj->OL_Header.OH_Weight;
        switch( Obj->OL_Header.OH_Kind ) {
        case O_TEXT :
            TY = ExtUnits( U_PICA, Obj->OL_Data.O_Text->T_YSize );
            TextPointSize = 0.5 + 12*(TY);
            CurrFont = Obj->OL_Data.O_Text->T_Font;
            break;
        case O_TEXTPATH :
            TY = ExtUnits( U_PICA, Obj->OL_Data.O_TextPath->T_YSize );
            TextPointSize = 0.5 + 12*(TY);
            CurrFont = Obj->OL_Data.O_TextPath->T_Font;
            break;
        }
        UpdateStatus();
        break;

    case OM_CHANGE :
        ChangeObjs(     ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes,
                        CH_ALL & ~CH_KIND );
        Repair();
        break;
    case OM_RAISE :     RaiseObjs();            break;
    case OM_LOWER :     LowerObjs();            break;
    case OM_TOP :       TopObjs();              break;
    case OM_BOTTOM :    BotObjs();              break;
    }
}


void DoViewMenu( int Which )
{
    switch( Which ) {
    case VM_INZOOM :
        if( !Proj )     return;
        if( CurrGadget == VM_INZOOM ) {
            DoCommand( CANCEL, 0, 0, VM_INZOOM );
        }
        GadHighlight( VM_INZOOM, 1 );
        PushGadget();
        CurrGadget = VM_INZOOM;
        break;

    case VM_OUTZOOM :
        if( !Proj )     return;
        if( CurrGadget == VM_INZOOM ) {
            DoCommand( CANCEL, 0, 0, VM_INZOOM );
        }
        ZoomOut();
        UnSelect( 0 );
        break;

    case VM_COORDS :
        if( CoordWindow )       CloseCoords();
        else                    OpenCoords();
        break;

    case VM_TOOLBOX :   ToggleTools();  break;

    case VM_STATUS :
        if( StatusWindow )      CloseStatus();
        else                    OpenStatus( 0 );
        break;

    case VM_GRAVITY :
        if( !Proj )             break;
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 0 );
        MakeMagnet();
        if( Proj->Magnets )     GadHighlight( VM_GRAVITY, 1 );
        break;
   }
}


void DoUserMenu( int Which )
{
    static char
        RexxDir[ MAXPATH ] = "Rexx:#?.pvrx",
        RexxName[ FCHARS + 1 ],
        RexxPath[ MAXPATH + FCHARS + 1 ];
    static int
        Init;

    if( !Init ) {
        strcpy( RexxDir, SelectPath( "REXX" ) );
        Init = 1;
    }

    if( stricmp( RexxDir, "Rexx:" ) == 0 ) {
        (void)strcpy( RexxDir, "Rexx:#?.pvrx" );
    }
    Which = ITEMNUM(Which);
    if( !Which ) {
        if( !GetFileName( RexxDir, RexxName, "Rexxecute:" ) ) {
            return;
        }
        (void)strcpy( RexxPath, RexxDir );
        if( *RexxDir && (RexxDir[strlen(RexxDir) - 1] != ':') &&
                        (RexxDir[strlen(RexxDir) - 1] != '/') )
        {
            (void)strcat( RexxPath, "/" );
        }
        (void)strcat( RexxPath, RexxName );
        CallRex( RexxPath );
    }
    else {
        CallRex( UserMenu[2*Which + 1] );
    }
}


void DoHelpMenu( int Which )
{
    switch( Which ) {
    case HM_TECH_SUPPORT :
    case HM_CONTENTS :
        DoHelp( -1 );
        break;
    case HM_MACROS :
    case HM_AREXX :
    case HM_IMPORT :
    case HM_EXPORT :
        DoHelp( Which );
        break;
    }
}


void DoGridMenu( int Which )
{
    if( !Proj ) return;

    if( Proj->GridOn == 1 ) {
        GadHighlight( GM_LOCK, 0 );
    }
    if( Proj->GridDisp == 1 ) {
        GadHighlight( GM_DISP, 0 );
    }

    switch( Which ) {
    case GM_DISP :
        Proj->GridDisp = !Proj->GridDisp;
        if( Proj->GridDisp ) {
            DisplayGrid();
        }
        else {
            DisplayAll();
            UnSelect( 0 );
        }
        break;
    case GM_LOCK :
        Proj->GridOn = !Proj->GridOn;
        break;
    }
    if( Proj->GridOn == 1 ) {
        GadHighlight( GM_LOCK, 1 );
    }
    if( Proj->GridDisp == 1 ) {
        GadHighlight( GM_DISP, 1 );
    }
}

void DoKeyMenu( int Which )
{
    ObjectList
        Obj;
    ObjectHeader
        Hdr;
    int
        n;
    double
        atof();

    if( !Proj ) return;

    Obj = 0;
    switch( Which ) {
    case KM_SETWEIGHT :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( (int)rintf(Repeat) >= 0 ) {
            ObjectModes.OH_Weight = IntUnits( U_PICA, Repeat ) / 12.0;
        }
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_WEIGHT );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    /* TBD: All of the incremental ones are going to change all */
    /* of the fills to the same value... */
    case KM_NEXTJOIN :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) <= 3) )
            ObjectModes.OH_EJoin = (int)rintf(Repeat);
        else
            ObjectModes.OH_EJoin = (ObjectModes.OH_EJoin + 1) % 4;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes,
                        CH_EJOIN );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_PREVJOIN :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) <= 3) )
            ObjectModes.OH_EJoin = (int)rintf(Repeat);
        else
            ObjectModes.OH_EJoin = (ObjectModes.OH_EJoin + 3) % 4;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes,
                        CH_EJOIN );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_NEXTFILL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= F_NONE) && ((int)rintf(Repeat) <= F_GRADIENT) )
            ObjectModes.OH_FStyle = (int)rintf(Repeat);
        else {
            switch( ObjectModes.OH_FStyle ) {
            case F_NONE :       ObjectModes.OH_FStyle = F_COLOR;        break;
            case F_COLOR :      ObjectModes.OH_FStyle = F_PATTERN;      break;
            case F_PATTERN :    ObjectModes.OH_FStyle = F_GRADIENT;     break;
            case F_GRADIENT :   ObjectModes.OH_FStyle = F_NONE;         break;
            }
        }

        n = 1;
        switch( ObjectModes.OH_FStyle ) {
        case F_COLOR :          n = NUM_RGB;            break;
        case F_PATTERN :        n = NUM_PATT;           break;
        case F_GRADIENT :       n = Proj->NumGrads;     break;
        }
        if( n <= 0 )    n = 1;
        ObjectModes.OH_FStyle %= n;

        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_FSTYLE );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_PREVFILL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= F_NONE) && ((int)rintf(Repeat) <= F_GRADIENT) )
            ObjectModes.OH_FStyle = (int)rintf(Repeat);
        else {
            switch( ObjectModes.OH_FStyle ) {
            case F_NONE :       ObjectModes.OH_FStyle = F_GRADIENT;     break;
            case F_COLOR :      ObjectModes.OH_FStyle = F_NONE;         break;
            case F_PATTERN :    ObjectModes.OH_FStyle = F_COLOR;        break;
            case F_GRADIENT :   ObjectModes.OH_FStyle = F_PATTERN;      break;
            }
        }

        n = 1;
        switch( ObjectModes.OH_FStyle ) {
        case F_COLOR :          n = NUM_RGB;            break;
        case F_PATTERN :        n = NUM_PATT;           break;
        case F_GRADIENT :       n = Proj->NumGrads;     break;
        }
        if( n <= 0 )    n = 1;
        ObjectModes.OH_FStyle %= n;

        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_FSTYLE );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_NEXTEDGE :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) <= 5) )
            ObjectModes.OH_EStyle = (int)rintf(Repeat);
        else
            ObjectModes.OH_EStyle = (ObjectModes.OH_EStyle + 1) % 5;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes,  CH_ESTYLE );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;
    case KM_PREVEDGE :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) <= 5) )
            ObjectModes.OH_EStyle = (int)rintf(Repeat);
        else
            ObjectModes.OH_EStyle = (ObjectModes.OH_EStyle + 4) % 5;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes,  CH_ESTYLE );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_NEXTFVAL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        switch( ObjectModes.OH_FStyle ) {
        case F_COLOR :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_RGB) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor=(ObjectModes.OH_FColor+1) % NUM_RGB;
            break;
        case F_PATTERN :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_PATT) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor=(ObjectModes.OH_FColor+1) % NUM_PATT;
            break;
        case F_GRADIENT :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < Proj->NumGrads) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor=(ObjectModes.OH_FColor+1)%Proj->NumGrads;
            break;
        }
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_FCOLOR );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;
    case KM_PREVFVAL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        switch( ObjectModes.OH_FStyle ) {
        case F_COLOR :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_RGB) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor =
                                (ObjectModes.OH_FColor+NUM_RGB-1) % NUM_RGB;
            break;
        case F_PATTERN :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_PATT) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor = (ObjectModes.OH_FColor+NUM_PATT-1)
                                                % NUM_PATT;
            break;
        case F_GRADIENT :
            if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < Proj->NumGrads) )
                ObjectModes.OH_FColor = (int)rintf(Repeat);
            else
                ObjectModes.OH_FColor=
                (ObjectModes.OH_FColor+Proj->NumGrads-1)%Proj->NumGrads;
        }
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_FCOLOR );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;

    case KM_NEXTEVAL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_RGB) )
            ObjectModes.OH_EColor = (int)rintf(Repeat);
        else
            ObjectModes.OH_EColor = (ObjectModes.OH_EColor + 1) % NUM_RGB;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_ECOLOR );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;
    case KM_PREVEVAL :
        if( Proj->Selected ) {
            Obj = Proj->Selected->SL_Object;
            Hdr = ObjectModes;
            ObjectModes = Obj->OL_Header;
        }
        if( ((int)rintf(Repeat) >= 0) && ((int)rintf(Repeat) < NUM_RGB) )
            ObjectModes.OH_EColor = (int)rintf(Repeat);
        else
            ObjectModes.OH_EColor =
                        (ObjectModes.OH_EColor+NUM_RGB-1) % NUM_RGB;
        if( Obj ) {
            ChangeObjs( ~0/*~((1<<O_TEXT)|(1<<O_TEXTPATH))*/,
                        &ObjectModes, CH_ECOLOR );
            Repair();
            ObjectModes = Hdr;
        }
        Repeat = -2.;
        UpdateStatus();
        break;
    }
}


/*** EOF main.c ***/
