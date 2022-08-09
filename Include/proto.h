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
/*** SAS system func ***/
void
    geta4( void );

/*** From Amiga/amidriver.c ***/
void
    AmiNull( void ),
    AmiClipPath( Driver, void *, int ),
    AmiEndClip( Driver ),
    AmiEndObject( Driver ),
    AmiLine( Driver, int, int, int, int ),
    AmiRect( Driver, int, int, int, int ),
    AmiPolygon( Driver, void *, int ),
    AmiLineType( Driver, int, int, int, int ),
    AmiPolyType( Driver, int, int, int );

/*** From Amiga/amimain.c ***/
int
    AmigaMain( int, char ***);
void
    DebugOutput( const char *fmt, ... );

/*** From Amiga/bitmap.c ***/
int
    ReadBitmap( char *, int, ObjBitmap ** );
void
    AmiBitmap( Driver,  int, int, int, int,  int, int, int, int,
                        unsigned short *,  int, int, char * ),
    DrawBitmap( struct RastPort *, int, int, unsigned short *, int, int, int, int );

/*** From Amiga/clipboard.c ***/
int
    ReadClip( char *, int, int, void * ),
    WriteClip( char *, int, int, void * );
void
    OpenClip( void ),
    EndRead( void ),
    EndWrite( void ),
    CloseClip( void );
int
    StartRead( void ),
    StartWrite( void );

/*** From Amiga/closewin.c ***/
void
    CloseWindowSafely( struct Window *, long );

/*** From Amiga/dither.c ***/
void
    MakeColor( int, int, int, int, unsigned short *, int, int ),
    MakeLine( ObjectList, USHORT *, int );

/*** From Amiga/event.c ***/
void
    EventLoop( struct MsgPort * ),
    ClearQueue( void );
int
    CheckForEscape( struct MsgPort * );

/*** From Amiga/gadget.c ***/
void
    Change_Gadget( int, int, int, int, int ),
    Add_Gadget( int, int, int, int, int ),
    GadHighlight( int, int ),
    ResetGadStates( void );
int
    DefineRexxChar( int, char * ),
    CheckRexxChar( int ),
    CheckCharacter( int ),
    CheckDouble( int ),
    CheckGadgets( APTR );

/*** From Amiga/globals.c ***/
void
    FatalError( char * ),
    GlobInit( int, char ** ),
    InitPage( Project * ),
    SaveSettings( void ),
    ParsePageString( char *, Project * ),
    ParseArgString( char *, PrefStruct * ),
    CreateMenuStrip( void ),
    ClearMenus( void ),
    RestoreMenus( void ),
    OpenToolBox( int ),
    ToggleTools( void ),
    InitColors( struct Screen *, int ),
    SetColors( void ),
    OpenDisplay( int, int ),
    InitWYSIWYG( void ),
    TermWYSIWYG( void ),
    GlobTerm( void ),
    CloseToolBox( struct Window * ),
    CloseDisplay( void ),
    FindLineColors( unsigned char *, unsigned char [][4], int ),
    CheckPageSize( float *, float * ),
    Error( char *, char * ),
    LowMemory( void ),
    OutOfMemory( void ),
    StartAction( char * ),
    EndAction( void ),
    PushGadget( void ),
    PopGadget( void ),
    StartSnooze( void ),
    WindowUnits( float *, float * ),
    EndSnooze( void );
int
    InitMapping( void ),
    OKToClose( void ),
    FindOneColor( int, int, int, int ),
    MakeVP( Project *, float, float, float, float ),
    NameFromID( unsigned long, char * ),
    GetScreenMode( PrefStruct * );
unsigned long
    NameToID( char * );
char
    *SelectPath( char * );

#ifdef DEMO_COPY
        void
            InitInput( void ),
            GenEvent( char **, int ),
            TermInput( void ),
            RecordEvent( struct IntuiMessage * );
#endif /* DEMO_COPY */

/*** From Amiga/help.c ***/
void
    InitHelp( void ),
    TermHelp( void ),
    DoHelp( int ),
    HelpMsg( void );

/*** From Amiga/import.c ***/
void
    DoImport( char * ),
    Import( void );

/*** From Amiga/machdep.c ***/
void
    SaveRect( void *, int, int, int, int ),
    RestoreRect( void *, int, int, int, int ),
    SaveColors( unsigned char *, int, int ),
    StoreColors( unsigned char *, int, int ),
    WinImage( void *, int, int, unsigned short *, int, int, int ),
    BevelBox( void *, int, int, int, int, int ),
    WinInvertRect( void *, int, int, int, int ),
    WinBitmap( void *, int, int, unsigned short *, int, int, int, int ),
    WinLine( void *, int, int, int, int ),
    DoZoom( float, float, float, float ),
    FullMask( void * ),
    UIMask( void * ),
    FullZoom( void ),
    PattFill( void *, int ),
    ColorFill( void *, int, int, int, int ),
    UpdateColor( int ),
    UpdatePat( int ),
    ScreenTitle( char * ),
    ProjTitle( char * ),
    ActivateProj( void ),
    WinRect( void *, int, int, int, int ),
    ProjRect( int, int, int, int ),
    ProjPixel( int, int ),
    WinFG( void * ),
    WinBG( void * ),
    WinN( void *, int ),
    Win0( void * ),
    FG_Fill( void ),
    BG_Fill( void ),
    Fill0( void ),
    WinFGLine( void * ),
    Foreground( void ),
    Background( void ),
    Color0( void ),
    InverseVid( void ),
    WinLinePat( void *, long ),
    SetLinePat( long ),
    ResizeWindow( void ),
    DrawDigit( int, float, float ),
    DrawPoint( float, float ),
    DrawCross( float, float ),
    DoSlideMenu( int ),
    TinyWinText( void *, int, int, char * ),
    TinyProjText( int, int, char * ),
    DrawAbout( int, ReqGadget *, int, int, int );
int
    GetFileName( char *, char *, char * );

/*** From Amiga/menus.c ***/
struct Menu
    *CreateStrip( void );
int
    AddMenu( char * ),
    AddItem( char *, int ),
    AddSubItem( char *, int ),
    AddDivider( void ),
    DeleteItem( char * ),
    IsChecked( struct Menu *, int, int );
void
    ChangeItem( char *, char * ),
    ChangeStrip( struct Menu * ),
    DeleteStrip( struct Menu * ),
    EnableItem( int, int, int ),
    CheckItem( int M, int N, int OnOff ),
    ItemIsCheck( int M, int N, int OnOff );

/*** From Amiga/nalloc.c ***/
void
    *nalloc( long ),
    *ncalloc( long, long ),
    *nrealloc( void *, long ),
    nfree( void * ),
    nexit( long );

/*** From Amiga/output.c ***/
void
    DoPlot( float, float, float, float, char * );

/*** From Amiga/preferences.c ***/
void
    GetPrefStruct( PrefStruct * ),
    ChangePrefs( void );
int
    GetEditPrefs( PrefStruct * ),
    ProjectPrefs( void ),
    GetResolution( int, PrefStruct * ),
    ChangeEditPrefs( void ),
    ChangePrefStruct( PrefStruct * );

/*** From Amiga/project.c ***/
void
    ProjInit( void ),
    ProjTerm( void ),
    ReDither( Project * ),
    ReOpenProj( Project * ),
    DestroyProject( Project ** );
Project
    *CreateProject( char *, char * );
int
    MakeDefault( Project * ),
    CloseProj( void );
void
    SaveIcon( char * );

/*** From Amiga/readilbm.c ***/
int
    ReadILBM(   char *,
                struct Image *, int *,
                int *, int );

/*** From Amiga/request.c ***/
void
    QuitRequest( ReqGadget *, int ),
    CenterRequest( ReqGadget *, int, int );
int
    GetRequest( ReqGadget *, int ),
    GetString( char *, char *, char *, char *, int );

/*** From Amiga/rexxfuncs.c ***/
void
    InitRexx( void ),
    CallRex( char * ),
    CheckRexx( void ),
    UnlockRexx( void ),
    TermRexx( void );
int
    RexxLocked( void );

/*** From Amiga/rulers.c ***/
void
    RulersOn( int ),
    RulersOff( int ),
    DrawRulers( void ),
    TrackRuler( float, float );

/*** From Amiga/status.c ***/
void
    OpenCoords( void ),
    UpdateCoords( float, float, int ),
    CloseCoords( void ),
    OpenStatus( int ),
    CloseStatus( void ),
    UpdateStatus( void ),
    UpdateLineWeight( void ),
    UpdateRepeat( void );

/*** From Amiga/textedit.c ***/
void
    FontManager( void ),
    GetTypeface( void );
int
    EditText( char ** );

/*** From Interface/command.c ***/
void
    DoCommand( int, int, int, int ),
    GridSnap( float *, float * ),
    DoRotate( void ),
    DoResize( void ),
    DoAbsMove( void ),
    DoTextToObj( void );

/*** From Interface/control.c ***/
void
    DoAbout( void ),
    SetTextParams( void ),
    SetRegular( void ),
    SetArc( void ),
    SetSize( void ),
    SetRot( void ),
    AlignObjs( void ),
    SetRulers( void );

/*** From Interface/echo.c ***/
void
    UpdateEcho( float, float, float, float, int, int ),
    SetEcho( int, int, float, float, float, float ),
    RotateFrom( float *, float * ),
    PointToAngle( float *, float * ),
    ScaleFrom( float *, float * ),
    ShiftMove( float *, float * ),
    SetShift( float, float ),
    PointToScale( float *, float * ),
    SaveEcho( void ),
    RestoreEcho( void );
   
/*** From Interface/editpoly.c ***/
int
    DoMovePoint( int, int ),
    EditPoly( ObjectList, int, int, int );
void
    EndEditPoly( int ),
    DoEditPoly( int, int, int, int );

/*** From interface/effects.c ***/
void
    WarpPoint( float *, float * ),
    PerspPoint( float *, float * ),
    WarpHandler( int, int, int, int ),
    DoFitCurve( void ),
    DoPasteInside( void ),
    DoWarp( void ),
    DoBlend( void ),
    DoPerspective( void );

/*** From Interface/fillreq.c ***/
int
    GetStyles( ObjectHeader * );

/*** From Interface/main.c ***/
int
    main( int, char ** ),
    DoFileMenu( int );          /* TBD: Local to main? */
void
    HandleEvent( int, int, int, int ),
    MainGadget( int, int, int ),/* TBD: Local to main? */
    SaveFile( int ),            /* TBD: Local to main? */
    DoEditMenu( int, int, int ),/* TBD: Local to main? */
    DoDrawMenu( int ),          /* TBD: Local to main? */
    DoObjectMenu( int ),        /* TBD: Local to main? */
    DoViewMenu( int ),          /* TBD: Local to main? */
    DoMViewMenu( int ),         /* TBD: Local to main? */
    DoSettings( int ),          /* TBD: Local to main? */
    DoHelpMenu( int ),          /* TBD: Local to main? */
    DoUserMenu( int ),          /* TBD: Local to main? */
    DoGridMenu( int ),          /* TBD: Local to main? */
    DoKeyMenu( int ),           /* TBD: Local to main? */
    DoTextMenu( int );          /* TBD: Local to main? */

Project
    *MakeNewProj( char *, char *, int );

/*** From Hershey/fontdsp.c ***/
Font
    *fnt_open( char * );
void
    fnt_close( Font * ),
    fnt_save( int *, int *, int *, float *, int *, int * ),
    fnt_style( int, int, int, float, int, int ),
    fnt_checkfonts( unsigned char *, void (*)( char * ) ),
    fnt_bounds(         float, float, float, float, float,
                        unsigned char *, Font *, float * );
int
    fnt_strpath( int, float *, int, float, float,
                        unsigned char *, Font *,
                        int (*)(int, float *, int,
                                int, int, int, int, float,
                                int, int) ),
    fnt_str( int, float, float, float, float, float,
                        unsigned char *, Font *,
                        int (*)(int, float *, int,
                                int, int, int, int, float,
                                int, int) );

#ifdef FONT_EDITOR
int
    fnt_nextobj( int, float **, int *, Font * );
void
    fnt_write( Font *, char *, char * ),
    fnt_replace( int, float *, int, int, Font * ),
    fnt_append( int, float *, int, int, Font * );
#endif

/*** From Object/align.c ***/
void
    RelAlign( SelectList, int, int, int ),
    GridAlign( SelectList, int, int, int, int );

/*** From Object/blend.c ***/
void
    InitBlend( float *, int, float *, int, int, int );
int
    BlendStep( float, float ** );

/*** From Object/convert.c ***/
void
    IEEEtoFLOAT( long, float * ),
    FLOATtoIEEE( float, long * );
float
    ExtUnits( int, float ),
    IntUnits( int, float );
void
    RGBtoCMYK( int, int, int, int *, int *, int *, int * ),
    CMYKtoRGB( int, int, int, int, int *, int *, int * ),
    RGBtoHSL( int, int, int, int *, int *, int * ),
    HSLtoRGB( int, int, int, int *, int *, int * );

/*** From Object/curvefit.c ***/
int
    FitCurve( float *, float **, int, float );

/*** From Object/damage.c ***/
void
    Damage( float, float, float, float ),
    Repair( void );

/*** From Object/fontmgr.c ***/
int
    ReadFontList( void ),
    WriteFontList( void );
ProjFont
    ManageFont( char *, char *, int, int );
void
    UnmanageFont( char * );
ProjFont
    GetFontByName( char * ),
    GetFontByNum( int );

/*** From Object/gad_tab.c ***/
void
    ResetGads( void ),
    InitGadgets( void );

/*** From Object/layers.c ***/
int
    EditLayers( void ),
    FindLayerIndex( char * );
void
    AddLayer( char * ),
    DelLayer( char *, int ),
    RenameLayer( char *, char * ),
    ReLayer( ObjectList, char * ),
    LayerToTop( char * ),
    LayerToBot( char * );

/*** From Object/magnet.c ***/
int
    CheckMagnets( float *, float * );
void
    DeMagnetize( ObjectList ),
    MakeMagnet( void );

/*** From Object/objclip.c ***/
void
    DoCut( SelectList, int ),
    DoCopy( SelectList, int ),
    DoPaste( void );

/*** From Object/objcmd.c ***/
void
    BreakObjs( void ),
    UnsmoothObjs( void ),
    SmoothObjs( void ),
    DeleteObjs( void ),
    ChangeObjs( int, ObjectHeader *, int ),
    GroupObjs( void ),
    UngroupObjs( void ),
    RaiseObjs( void ),
    LowerObjs( void ),
    TopObjs( void ),
    BotObjs( void );

/*** From Object/objdisp.c ***/
void
    SetCheckEsc( int ),
    HighlightObject( ObjectList ),
    DisplayPlotArea( void ),
    DisplayGrid( void ),
    DisplayAll( void ),
    DisplayOne( int, Driver, ObjectList, int, int ),
    DisplayNew( ObjectList, int ),
    FinishNew( void );
int
    DoGrad( Driver, int, ObjectList, GradFill *, float *, int, int );

/*** From Object/objread.c ***/
int
    ReadObject( ObjectList *, int (*)(), void *, int * ),
    ReadHeader( int (*)(), long *, void * ),
    ReadFile( void ),
    ImportFile( char * );
void
    WrapupRead( int );

/*** From Object/objrouts.c ***/
void
    FreeList( ObjectList ),
    FreeAll( void ),
    ObjExtent( ObjectList, float *, float *, float *, float *, int ),
    BreakOne( ObjectList ),
    UnsmoothOne( ObjectList, int ),
    SmoothOne( ObjectList, int ),
    CopyOne( ObjectList, float, float, int ),
    MakeACopyInto( ObjectList, float, float, ObjectPtr * ),
    CopyGroup( ObjectList, float, float, ObjectList ),
    UngroupOne( ObjectList, int ),
    MoveOne( ObjectList, float, float, int, int ),
    RotOne( ObjectList, float, float, float, float, float, int, int ),
    SizeOne( ObjectList, float, float, float, float, int, int ),
    SkewOne( ObjectList, float, float, float, float, int, int ),
    MirrorOne( ObjectList, float, float, float, float, int, int ),
    WarpOne( ObjectList, int, int ),
    PerspOne( ObjectList, int, int, int ),
    DeleteOne( ObjectList, int ),
    CvtToPaths( ObjectList ),
    ObjUp( ObjectList ),
    ObjDown( ObjectList ),
    ObjToTop( ObjectList ),
    ObjToBot( ObjectList ),
    AddObject( ObjectPtr ),
    DeleteElem( void *, void *, void * ),
    AddToHead( void *, void *, void * ),
    AddToTail( void *, void *, void * );
ObjectList
    JoinObjs( SelectList, int ),
    MakeMask( SelectList, int ),
    MakeGroup( SelectList ),
    CopyObject( ObjectList, float, float );

/*** From Object/objundo.c ***/
void
    FreeUndo( UndoList ),
    DelUndoLayer( int ),
    ChangeUndoLayer( int, int ),
    KillUndos( void ),
    PushUndo( void ),
    StartMultiple( void ),      /* ??? */
    EndMultiple( void ),        /* ??? */
    AddUndoAction( int, void *, void * ),
    PerformUndo( void ),
    PerformRedo( void );

/*** From Object/objwrite.c ***/
long
    ObjectSize( ObjectList );
int
    WriteObject( ObjectList, int (*)(), void * ),
    WriteHeader( int (*)(), void *, long ),
    WriteFile( void );
void
    FindMaxes( int *, int *, int * ),
    WrapupWrite( void );

/*** From Object/select.c ***/
ObjectList
    FindObject( float, float );
SelectList
    IsSelected( ObjectList );
void
    UnSelectOne( ObjectList ),
    SelectExtent( float *, float *, float *, float * ),
    SelectAll( void ),
    Select( ObjectList ),
    UnSelect( int ),
    MakeTextBox( ObjectList, float * );
int
    ObjectSelected( ObjectList, float, float );

/*** From Object/zoom.c ***/
int
    Between( float, float, float ),
    ZoomIn( int, int, int );
void
    ZoomOut( void );

/*** From type1/type1.c ***/
int ReadType1( Font *, FILE * );

/*** From Viewport/arc.c ***/
int
    vp_arc( float, float, float, float, float, float, float *, int );

/*** From Viewport/clip.c ***/
float
    _intersect( float, float, float, float, float );
int
    _clipline( int,     float, float,
                        float, float,
                        int16 *, int16 *,
                        int16 *, int16 * );
void
    _polyclip( int, float *, int, int16 *, int * );

/*** From Viewport/fatline.c ***/
void
    vp_miter( int, float, float *, int, int, float *, int ),
    vp_bevel( int, float, float *, int, int, float *, int ),
    vp_round( int, float, float *, int, int, float *, int ),
    vp_none( int, float, float *, int, int, float *, int );

/*** From Viewport/spline.c ***/
float
    *vp_interpolate( float *, int, int );
int
    _vp_flatten( int, float *, int, int, float ** ),
    _vp_usercoords( int, float *, int, int16 ** );
void
    _vp_render( int,    float *, int, int,
                        int, int, int, float,
                        int, int ),
    _vp_deboor( float *, float, float *, float * ),
    vp_spline( int,     float *, int ),
    vp_bez( int,        float *, int, int,
                        int, int, int, float,
                        int, int ),
    _vp_fatline( int,   float *, int, int,
                        int, int, int, float );

/*** From Viewport/viewport.c ***/
int
    vp_create( Driver, int, int, int, int ),
    _vp_bad( int );
void
    vp_inquire( int, int16 *, int16 *, int16 *, int16 * ),
    vp_destroy( int ),
    vp_scale( int, float, float, float, float ),
    vp_gtov( int, int, int, float *, float * ),
    vp_vtog( int, float, float, int16 *, int16 * ),
    vp_line( int, float, float, float, float ),
    vp_box( int, float, float, float, float, int ),
    vp_close( int, float *, int ),
    vp_setminmax( float *, float *, float *, float * ),
    vp_poly( int, float *, int, int ),
    vp_cliptopath( int, float *, int ),
    vp_endclip( int ),
    vp_offset( int, float, float );

/*** EOF proto.h ***/
