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
#include <dos/dos.h>
#include <dos/dostags.h>

#define PV_2_1_BUG

#define IEEE    long

#include "import.h"

static struct IMP_ATTRstruct
    CurrAttrs;

static struct MsgPort
    *StartImport( void );
static int
    CheckImport( void );
static void
    EndImport( void );

struct ObjBuff {
    float
        *MaskBounds;
    int
        MaskSize;
    ObjectList
        Head, Tail;
    int
        NumObjs,
        Layer;
    struct ObjBuff
        *Next;
};

struct ObjBuff
    *BuffObjs;

static void IMPtoPV( struct IMP_ATTRstruct *imp, ObjectList pv )
{
    pv->OL_Header.OH_FStyle = imp->FillType;
    pv->OL_Header.OH_FColor = imp->FillValue;
    pv->OL_Header.OH_EStyle = imp->EdgePattern;
    pv->OL_Header.OH_EColor = imp->EdgeValue;

    switch( imp->JoinType ) {
    case JT_NONE :      pv->OL_Header.OH_EJoin = J_NONE;        break;
    case JT_MITER :     pv->OL_Header.OH_EJoin = J_MITER;       break;
    case JT_BEVEL :     pv->OL_Header.OH_EJoin = J_BEVEL;       break;
    case JT_ROUND :     pv->OL_Header.OH_EJoin = J_ROUND;       break;
    }

    pv->OL_Header.OH_Layer = imp->WhichLayer;

    IEEEtoFLOAT( imp->EdgeThick, &pv->OL_Header.OH_Weight );
    ObjExtent( pv,      &pv->OL_XMin, &pv->OL_YMin,
                        &pv->OL_XMax, &pv->OL_YMax, 1 );
}



static void PVtoIMP( ObjectList pv, struct IMP_ATTRstruct *imp )
{
    imp->FillType = pv->OL_Header.OH_FStyle;
    imp->FillValue = pv->OL_Header.OH_FColor;
    imp->EdgePattern = pv->OL_Header.OH_EStyle;
    imp->EdgeValue = pv->OL_Header.OH_EColor;

    switch( pv->OL_Header.OH_EJoin ) {
    case J_NONE :       imp->JoinType = JT_NONE;        break;
    case J_MITER :      imp->JoinType = JT_MITER;       break;
    case J_BEVEL :      imp->JoinType = JT_BEVEL;       break;
    case J_ROUND :      imp->JoinType = JT_ROUND;       break;
    }

    imp->WhichLayer = pv->OL_Header.OH_Layer;

    FLOATtoIEEE( pv->OL_Header.OH_Weight, &imp->EdgeThick );
}


static int AddColor( int cc, int cm, int cy, int ck )
{
    char
        **List;
    unsigned char
        (*New)[4];      /* New colormap if needed */
    int
        i;              /* Loop counter */
    TRAP_TYPE
        *NewTrap;

    if( Proj->MaxColors <= Proj->NumColors ) {
        Proj->MaxColors = (3*Proj->MaxColors)/2;
        New = nalloc( 4*Proj->MaxColors );
        List = nalloc( Proj->MaxColors*sizeof(char *) );
        NewTrap = nalloc( Proj->MaxColors * 4 * sizeof(TRAP_TYPE) );
        for( i = 0; i < Proj->NumColors; i++ ) {
            New[i][0] = Proj->ColorMap[i][0];
            New[i][1] = Proj->ColorMap[i][1];
            New[i][2] = Proj->ColorMap[i][2];
            New[i][3] = Proj->ColorMap[i][3];
            List[i] = Proj->ColorNames[i];
            NewTrap[4*i  ] = Proj->Trapping[4*i  ];
            NewTrap[4*i+1] = Proj->Trapping[4*i+1];
            NewTrap[4*i+2] = Proj->Trapping[4*i+2];
            NewTrap[4*i+3] = Proj->Trapping[4*i+3];
        }
        for( ; i < Proj->MaxColors; i++ ) {
            List[i] = 0;
        }
        nfree( Proj->Trapping );
        nfree( Proj->ColorNames );
        nfree( Proj->ColorMap );
        Proj->ColorMap = New;
        Proj->ColorNames = List;
        Proj->Trapping = NewTrap;
    }

    i = Proj->NumColors++;
    Proj->ColorMap[i][0] = cc;
    Proj->ColorMap[i][1] = cm;
    Proj->ColorMap[i][2] = cy;
    Proj->ColorMap[i][3] = ck;
    Proj->Trapping[4*i  ] = 0;
    Proj->Trapping[4*i+1] = 0;
    Proj->Trapping[4*i+2] = 0;
    Proj->Trapping[4*i+3] = 0;
    if( i < STATIC_RGB ) {
        if( DoDither ) {
            UpdateColor( i );
        }
        Proj->LineColors[i] = FindOneColor( cc, cm, cy, ck );
    }
    if( Proj->ColorNames[i] )   nfree( Proj->ColorNames[i] );
    Proj->ColorNames[i] = 0;

    return i;
}


static void ImpCMYK( struct IMP_CMYKstruct *Color )
{
    int
        i,              /* Loop counter */
        cc, cm, cy, ck, /* The color we're looking for */
        c, m, y, k;     /* The current color */

    cc = Color->CMYK[0];
    cm = Color->CMYK[1];
    cy = Color->CMYK[2];
    ck = Color->CMYK[3];

    for( i = 0; i < Proj->NumColors; i++ ) {
        c = Proj->ColorMap[i][0];
        m = Proj->ColorMap[i][1];
        y = Proj->ColorMap[i][2];
        k = Proj->ColorMap[i][3];
        if( (c == cc) && (m == cm) && (y == cy) && (k == ck) ) {
            Color->Index =  i;
            return;
        }
    }

    Color->Index = AddColor( cc, cm, cy, ck );
}


static void ImpColor( struct IMP_COLRstruct *Color )
{
    int
        i,              /* Loop counter */
        cc, cm, cy, ck, /* The color we're looking for */
        c, m, y, k;     /* The current color */

    RGBtoCMYK(Color->Red,Color->Green,Color->Blue,&cc,&cm,&cy,&ck);

    for( i = 0; i < Proj->NumColors; i++ ) {
        c = Proj->ColorMap[i][0];
        m = Proj->ColorMap[i][1];
        y = Proj->ColorMap[i][2];
        k = Proj->ColorMap[i][3];
        if( (c == cc) && (m == cm) && (y == cy) && (k == ck) ) {
            Color->Index =  i;
            return;
        }
    }

    Color->Index = AddColor( cc, cm, cy, ck );
}


static void ImpLayer( struct IMP_LAYRstruct *Layer )
{
    int
        n;

    n = FindLayerIndex( Layer->LayerName );
    if( n < 0 ) {
        n = Proj->NumLayers;
        AddLayer( Layer->LayerName );
        Proj->LayerFlags[n] = Layer->Flags;
    }
    Layer->LayerIndex = n;
}


static void GetSel( struct IMP_SELstruct *SELdata, SelectList Sel )
{
    ObjectList
        Obj;
    int
        i, n;
    float
        *Orig;
    IEEE
        *Points;

    SELdata->SelID = (long)Sel;
    Obj = Sel->SL_Object;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_O_BEZ :
        SELdata->ObjType = IMP_OPLY;
        goto GetData;

    case O_C_BEZ :
        SELdata->ObjType = IMP_CPLY;

GetData:
        PVtoIMP( Obj, SELdata->Attr );
        n = Obj->OL_Header.OH_Size;
        Orig = Obj->OL_Data.O_Points;
        Points = nalloc( n * 2 * sizeof(IEEE) );
        SELdata->Points->NumPoints = n;
        SELdata->Points->PolyPoints = Points;
        for( i = 0; i < n; i++ ) {
            if( GET_IND( Orig, i ) ) {
                ((long *)Points)[2*i] = IMP_IND;
                ((long *)Points)[2*i+1] = GET_FLG( Orig, i );
            }
            else {
                FLOATtoIEEE( Orig[2*i  ], Points + 2*i );
                FLOATtoIEEE( Orig[2*i+1], Points + 2*i + 1 );
            }
        }
        break;

    default :
        SELdata->ObjType = 0;
        SELdata->Points = 0;
        break;
    }
}


static int ImportCommand( struct ImportMessage *Msg )
{
    struct ObjBuff
        *NewBuff;
    ProjFont
        MyFont;
    struct _ol
        Orig;
    ObjectList
        Obj;
    SelectList
        Sel;
    struct IMP_SELstruct
        *SELdata;
    char
        *s;
    int
        Res,
        i, n;
    struct IMP_STXTstruct
        *Text;
    struct IMP_ATTRstruct
        *Attrs;
    struct IMP_POLYstruct
        *Poly;
    struct IMP_DATAstruct
        *Imp;
    float
        *Points = 0;
    long
        *LPoints;

    Res = 0;

    switch( Msg->MessageID ) {

    case IMP_FONS :
        s = Msg->MessageData;
        MyFont = GetFontByName( s );
        if( !MyFont ) {
            MyFont = GetFontByName( DefaultFont );
        }
        Msg->MessageData = MyFont;
        break;

    case IMP_STXT :
        Text = Msg->MessageData;
        Obj = (ObjectList)nalloc( sizeof(struct _ol) );
        Obj->OL_Header.OH_Kind = O_TEXT;
        Obj->OL_Header.OH_Size = n = Text->NumChars;

        Obj->OL_Data.O_Text = (ObjText *)nalloc( sizeof( ObjText ) );
        Obj->OL_Data.O_Text->T_String = s = nalloc( n );
        strcpy( s, Text->TextChars );
        Obj->OL_Data.O_Text->T_Font = (ProjFont)Text->WhichFont;

        IEEEtoFLOAT( Text->BaseX, &Obj->OL_Data.O_Text->T_XPos );
        IEEEtoFLOAT( Text->BaseY, &Obj->OL_Data.O_Text->T_YPos );
        IEEEtoFLOAT( Text->CharW, &Obj->OL_Data.O_Text->T_XSize );
        IEEEtoFLOAT( Text->CharH, &Obj->OL_Data.O_Text->T_YSize );
        IEEEtoFLOAT( Text->Rotation, &Obj->OL_Data.O_Text->T_Rot );

        if( Obj->OL_Data.O_Text->T_Font ) {
            fnt_bounds( Obj->OL_Data.O_Text->T_XPos,
                        Obj->OL_Data.O_Text->T_YPos,
                        Obj->OL_Data.O_Text->T_Rot,
                        Obj->OL_Data.O_Text->T_XSize,
                        Obj->OL_Data.O_Text->T_YSize,
                        Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Data.O_Text->T_Font->FontData,
                        Obj->OL_Data.O_Text->T_Bounds   );
        }

        FLOATtoIEEE( Obj->OL_Data.O_Text->T_Bounds[6], &Text->BaseX );
        FLOATtoIEEE( Obj->OL_Data.O_Text->T_Bounds[7], &Text->BaseY );

        IMPtoPV( &CurrAttrs, Obj );
        goto AddObject;

    case IMP_ATTR :
        Attrs = Msg->MessageData;
        CurrAttrs = *Attrs;
        break;

    case IMP_BGRP :
        NewBuff = nalloc( sizeof(struct ObjBuff) );
        NewBuff->MaskBounds = 0;
        NewBuff->MaskSize = 0;
        NewBuff->Head = NewBuff->Tail = 0;
        NewBuff->Layer = CurrAttrs.WhichLayer;
        NewBuff->Next = BuffObjs;
        BuffObjs = NewBuff;
        break;

    case IMP_EGRP :
        if( !BuffObjs ) {
            Res = -1;
            break;
        }
        Obj = nalloc( sizeof(struct _ol) );
        Obj->OL_Header.OH_Kind = O_GROUP;
        Obj->OL_Header.OH_Size = BuffObjs->NumObjs;
        Obj->OL_Data.O_Objs = BuffObjs->Head;
        IMPtoPV( &CurrAttrs, Obj );

        NewBuff = BuffObjs->Next;
        nfree( BuffObjs );
        BuffObjs = NewBuff;

        goto AddObject;

    case IMP_BMSK :
        Poly = Msg->MessageData;
        NewBuff = nalloc( sizeof(struct ObjBuff) );
        NewBuff->MaskSize = n = Poly->NumPoints;
        NewBuff->MaskBounds = Points = nalloc( 2*n*sizeof(float) );
        LPoints = (long *)Poly->PolyPoints;

        for( i = 0; i < n; i++ ) {
            if( LPoints[2*i] == IMP_IND ) {
                SET_IND( Points, i );
                SET_FLG( Points, i, LPoints[2*i+1] );
            }
            else {
                IEEEtoFLOAT( LPoints[2*i  ], &Points[2*i  ] );
                IEEEtoFLOAT( LPoints[2*i+1], &Points[2*i+1] );
            }
        }

        NewBuff->Head = NewBuff->Tail = 0;
        NewBuff->Layer = CurrAttrs.WhichLayer;
        NewBuff->Next = BuffObjs;
        BuffObjs = NewBuff;
        Points = 0;
        break;

    case IMP_EMSK :
        if( !BuffObjs ) {
            Res = -1;
            break;
        }
        Obj = nalloc( sizeof(struct _ol) );
        Obj->OL_Data.O_Mask = nalloc( sizeof(ObjMask) );
        Obj->OL_Header.OH_Kind = O_MASK;
        Obj->OL_Header.OH_Size = BuffObjs->MaskSize;
        Obj->OL_Data.O_Mask->Path = BuffObjs->MaskBounds;
        Obj->OL_Data.O_Mask->Contents = BuffObjs->Head;
        IMPtoPV( &CurrAttrs, Obj );

        NewBuff = BuffObjs->Next;
        nfree( BuffObjs );
        BuffObjs = NewBuff;

        goto AddObject;

    case IMP_OPLY :
    case IMP_CPLY :
        Poly = Msg->MessageData;
        n = Poly->NumPoints;
        LPoints = Poly->PolyPoints;
        Points = nalloc( n * 2 * sizeof(float) );

        for( i = 0; i < n; i++ ) {
            if( LPoints[2*i] == IMP_IND ) {
                SET_IND( Points, i );
                SET_FLG( Points, i, LPoints[2*i+1] );
            }
            else {
                IEEEtoFLOAT( LPoints[2*i],   Points + 2*i );
                IEEEtoFLOAT( LPoints[2*i+1], Points + 2*i+1 );
            }
        }
        Orig.OL_Header.OH_Size = n;

        if( Msg->MessageID == IMP_OPLY ) {
            Orig.OL_Header.OH_Kind = O_O_BEZ;
        }
        else {
            Orig.OL_Header.OH_Kind = O_C_BEZ;
        }

        Orig.OL_Data.O_Points = Points;
        IMPtoPV( &CurrAttrs, &Orig );

        Obj = CopyObject( &Orig, 0., 0. );

AddObject :
        if( BuffObjs ) {
            Obj->OL_Header.OH_Layer = BuffObjs->Layer;
            AddToTail( (void *)Obj,     (void *)&BuffObjs->Head,
                                        (void *)&BuffObjs->Tail );
            BuffObjs->NumObjs++;
        }
        else {
            n = Obj->OL_Header.OH_Layer;
            AddToTail( (void *)Obj,     (void *)&Proj->LayerList[n],
                                        (void *)&Proj->LastList[n] );
            DisplayNew( Obj, 1 );
        }
        Proj->Saved = 0;
        if( Points )    nfree( Points );
        Points = 0;
        break;

    case IMP_DATA :
        Imp = Msg->MessageData;
        FLOATtoIEEE( Proj->P_XMIN, (long *)&Imp->PaperMinX );
        FLOATtoIEEE( Proj->P_YMIN, (long *)&Imp->PaperMinY );
        FLOATtoIEEE( Proj->P_XMAX, (long *)&Imp->PaperMaxX );
        FLOATtoIEEE( Proj->P_YMAX, (long *)&Imp->PaperMaxY );
        Imp->PageType = Proj->PageType & PT_MASK;
        Imp->PageUnits = Proj->Units;
        Imp->Portrait = (Proj->PageType & PT_PORTRAIT) ? 1 : 0;
        Imp->ColorMap = (unsigned char *)Proj->ColorMap;
        Imp->NumColor = NUM_RGB;
        Imp->LayerNames = Proj->LayerNames;
        Imp->LayerFlags = Proj->LayerFlags;
        Imp->CurrLayer = Proj->CurrLayer;
        Imp->NumLayers = Proj->NumLayers;
        Imp->ReqWindow = ReqWindow;
#ifdef PV_2_1_BUG
        if( UseWorkBench ) {
            Imp->ReqScreen = MyIntScr;
        }
        else {
            Imp->ReqScreen = 0;
        }
#else
        if( UseWorkBench ) {
            Imp->ReqScreen = 0;
        }
        else {
            Imp->ReqScreen = MyIntScr;
        }
#endif
        break;

    case IMP_LAYR :
        ImpLayer( Msg->MessageData );
        break;

    case IMP_CMYK :
        ImpCMYK( Msg->MessageData );
        break;

    case IMP_COLR :
        ImpColor( Msg->MessageData );
        break;

    case IMP_SEL1 :
        GetSel( Msg->MessageData, Proj->Selected );
        break;

    case IMP_SELN :
        SELdata = Msg->MessageData;
        if( SELdata->Points )   free( SELdata->Points );
        Sel = (SelectList)SELdata->SelID;
        if( Sel )       Sel = Sel->SL_Next;
        GetSel( SELdata, Sel );
        break;

    case IMP_QUIT :
        Res = 1;
        break;

    default :
        Res = -1;
        break;
    }
    Msg->MessageID = Res;
    return Res;
}


void DoImport( char *Driver )
{
    struct MsgPort
        *AbortPort,
        *InPort;
    struct ImportMessage
        *Msg;
    int
        Done,
        Error,
        CC;
    long
        IntuiBit,
        InBit,
        Flags;

    BuffObjs = 0;

    InPort = CreatePort( "PV_Import", 0 );
    if( !InPort ) {
        return;
    }

    {
        long ifh, ofh;
        ifh = Open( "NIL:", 1004 );
        ofh = Open( "NIL:", 1004 );
        Error = SystemTags( Driver,
                SYS_Asynch, 1, SYS_Input, ifh, SYS_Output, ofh, TAG_END );
        if( Error < 0 ) {
            Close( ifh );
            Close( ofh );
            DeletePort( InPort );
            return;
        }
    }

    AbortPort = StartImport();
    if( !AbortPort ) {
        DeletePort( InPort );
    }

    IntuiBit = 1 << AbortPort->mp_SigBit;
    InBit = 1 << InPort->mp_SigBit;

    Done = 0;
    while( !Done ) {
        Flags = Wait( InBit | IntuiBit );
        if( Flags & InBit ) {
            do {
                Msg = (struct ImportMessage *)GetMsg( InPort );
                if( Msg ) {
                    CC = ImportCommand( Msg );
                    if( CC > 0 )        Done = 1;
                    if( Msg->ExecMessage.mn_ReplyPort )  {
                        ReplyMsg( (struct Message *)Msg );
                    }
                }
            } while( Msg );
        }

        if( Flags & IntuiBit ) {
            Done = CheckImport();
        }
    }

    EndImport();

    /* Clear up any messages still pending */
    while( Msg = (struct ImportMessage *)GetMsg( InPort ) ) {
        if( Msg->ExecMessage.mn_ReplyPort ) {
            ReplyMsg( (struct Message *)Msg );
        }
    }
    DeletePort( InPort );

    /* Clean up after ourselves */
    FinishNew();
}


void Import( void )
{
    static char
        ImportDir[MAXPATH],
        ImportName[FCHARS+1],
        FullPath[MAXPATH + FCHARS + 1];
    static int
        Init = 0;

    if( !Init ) {
        strcpy( ImportDir, ImportPath );
        Init = 1;
    }

    if( !GetFileName( ImportDir, ImportName, "Import:" ) ) {
        return;
    }

    strcpy( FullPath, ImportDir );
    if( *ImportDir &&   (ImportDir[ strlen(ImportDir) - 1 ] != ':') &&
                        (ImportDir[ strlen(ImportDir) - 1 ] != '/') )
    {
        strcat( FullPath, "/" );
    }
    strcat( FullPath, ImportName );

    DoImport( FullPath );
}


static struct Gadget
    *FirstGad, *LastGad;
static APTR
    VisualInfo;
static struct TextAttr
    MyFont = { "topaz.font", 8, 0, 0 };
static struct NewGadget
    NewGad = {
        24, 24, 64, 12,
        "CANCEL",
        &MyFont,
        0,
        PLACETEXT_IN,
        0,
        0,
    };
static struct NewWindow
    NewImportWindow = {
        50, 50, 140, 60, 0, 1,
        BUTTONIDCMP,
        ACTIVATE|NOCAREREFRESH|WINDOWDRAG,
        0, 0, "Importing..."
    };
static struct Window
    *ImportWindow;
static int
    Cancelled;

static struct MsgPort *StartImport( void )
{
    struct Window
        *OpenWindow();
    struct Screen
        *Scr;

    if( UseWorkBench ) {
        NewImportWindow.Screen = NULL;
        NewImportWindow.Type = WBENCHSCREEN;
        Scr = LockPubScreen( 0 );
    }
    else {
        NewImportWindow.Screen = MyIntScr;
        NewImportWindow.Type = CUSTOMSCREEN;
        Scr = MyIntScr;
    }

    VisualInfo = GetVisualInfo( Scr, TAG_END );
    if( !VisualInfo )   goto Error;
    NewGad.ng_VisualInfo = VisualInfo;
    LastGad = CreateContext( &FirstGad );
    LastGad = CreateGadget( BUTTON_KIND, LastGad, &NewGad, TAG_END );
    if( !FirstGad )     goto Error;
    NewImportWindow.FirstGadget = FirstGad;

    ImportWindow = OpenWindow( &NewImportWindow );
    if( !ImportWindow ) return 0;
    if( UseWorkBench ) {
        UnlockPubScreen( NULL, Scr );
    }
    return ImportWindow->UserPort;
Error :
    if( UseWorkBench ) {
        UnlockPubScreen( NULL, Scr );
    }
    Cancelled = 0;
    return 0;
}


static int CheckImport( void )
{
    long
        Class;
    int
        Result;
    struct IntuiMessage
        *Msg;

    if( !ImportWindow ) return 0;
    if( Cancelled )     return 1;

    Result = 0;

    while( Msg = (struct IntuiMessage *)GT_GetIMsg( ImportWindow->UserPort ) ) {
        Class = Msg->Class;
        GT_ReplyIMsg( Msg );
        if( Class == GADGETUP ) {
            Cancelled = Result = 1;
        }
    }
    return Result;
}


static void EndImport( void )
{
    void
        CloseWindow();
    struct ImportMessage
        Msg;

    /* Clean up any pending groups or clips... */
    while( BuffObjs ) {
        if( BuffObjs->MaskSize ) {
            Msg.MessageID = IMP_EMSK;
        }
        else {
            Msg.MessageID = IMP_EGRP;
        }
        (void)ImportCommand( &Msg );
    }

    if( ImportWindow )  CloseWindowSafely( ImportWindow, NULL );
    if( FirstGad )      FreeGadgets( FirstGad );
    if( VisualInfo )    FreeVisualInfo( VisualInfo );
    Cancelled = 0;
    ImportWindow = 0;
}


/*** EOF import.c ***/
