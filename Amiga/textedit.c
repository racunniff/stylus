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

#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/imageclass.h>
#include <intuition/gadgetclass.h>
#include <intuition/cghooks.h>
#include <intuition/icclass.h>
#include <libraries/gadtools.h>
#include <graphics/text.h>
#include <utility/tagitem.h>
#include <utility/hooks.h>
#include "pvtextfield.h"

#include <ctype.h>

#include <clib/alib_protos.h>

static void MainLoop( void );
static int OldEditText( char *Text, int MaxLen );

#define DM      NM_MENUDISABLED
#define DI      NM_ITEMDISABLED

static struct NewMenu
    NewEditMenu[] = {
        {NM_TITLE, (UBYTE *)"Project",          NULL,   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"OK",       (UBYTE *)"O",   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Cancel",   (UBYTE *)"K",   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"About...",         NULL,   0,      0,      NULL},

        {NM_TITLE, (UBYTE *)"Edit",             NULL,   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Cut",      (UBYTE *)"X",   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Copy",     (UBYTE *)"C",   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Paste",    (UBYTE *)"V",   0,      0,      NULL},
        {NM_ITEM,  NM_BARLABEL,                 NULL,   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Erase",    (UBYTE *)"E",   0,      0,      NULL},
        {NM_ITEM,  NM_BARLABEL,                 NULL,   0,      0,      NULL},
        {NM_ITEM,  (UBYTE *)"Undo",     (UBYTE *)"U",   0,      0,      NULL},

        {NM_END,   NULL,                        NULL,   0,      0,      NULL}
    };

static Class
    *textfield_class;
static struct Window
    *window;
static struct DrawInfo
    *draw_info;
static struct Gadget
    *edit_object,
    *prop_object,
    *up_object,
    *down_object;
static struct Image
    *up_image,
    *down_image;
static struct IntuiMessage
    *msg;
static struct ClipboardHandle
    *clip_handle,
    *undo_handle;
static char
    **buffptr;
static ULONG
    length, window_sig;
static UWORD
    *pens;
static char
    *initial_text;
static struct Menu
    *EditMenu;
static APTR
    visual_info;
static int
    Saved;

static struct TagItem
    prop2edit[] = {
        { PGA_Top, TEXTFIELD_Top },
        { TAG_DONE }
    },
    edit2prop[] = {
        { TEXTFIELD_Top, PGA_Top },
        { TEXTFIELD_Visible, PGA_Visible },
        { TEXTFIELD_Lines, PGA_Total },
        { TAG_DONE }
    },
    up2edit[] = {
        { GA_ID, TEXTFIELD_Up },
        { TAG_DONE }
    },
    down2edit[] = {
        { GA_ID, TEXTFIELD_Down },
        { TAG_DONE }
    };

extern struct Library
    *IFFParseBase,
    *GadToolsBase;
extern struct Library
    *PvTextFieldBase;
extern struct IntuitionBase
    *IntuitionBase;
extern int
    UseWorkBench;
extern struct Screen
    *MyIntScr;
static char
    StatBuff[1024];

int EditText( char **Buffer )
{
    int
        UseTextfield = PvTextFieldBase ? 1 : 0;

    if( !UseTextfield ) {
        if( *Buffer ) {
            (void)strncpy( StatBuff, *Buffer, 1023 );
            StatBuff[1023] = 0;
        }
        else {
            *StatBuff = 0;
        }
        if( OldEditText( StatBuff, 1023 ) > 0 ) {
            if( *Buffer )       nfree( *Buffer );
            *Buffer = nalloc( strlen( StatBuff ) + 1 );
            (void)strcpy( *Buffer, StatBuff );
            return 1;
        }
        return 0;
    }

    buffptr = Buffer;
    Saved = 0;

    /* Open the window */
    window = OpenWindowTags(NULL,
                        WA_Flags,               WFLG_DEPTHGADGET        |
                                                WFLG_DRAGBAR            |
                                                WFLG_CLOSEGADGET        |
                                                WFLG_SIZEGADGET         |
                                                WFLG_SIZEBBOTTOM        |
                                                WFLG_SIZEBRIGHT,
                        WA_DetailPen,           1,
                        WA_BlockPen,            2,
                        WA_Activate,            TRUE,
                        WA_IDCMP,               IDCMP_CLOSEWINDOW       |
                                                IDCMP_MENUPICK,
                        WA_Left,                160,
                        WA_Top,                  10,
                        WA_Width,               320,
                        WA_Height,              180,
                        WA_NoCareRefresh,       TRUE,
                        WA_ScreenTitle,         Copyright,
UseWorkBench ? TAG_END : WA_CustomScreen,       MyIntScr,
                        TAG_END );

    if( !window ) {
        Saved = -1;
        goto Error;
    }
    window_sig = 1L << window->UserPort->mp_SigBit;

    /* Get the DrawInfo since sysiclass needs it */
    draw_info = GetScreenDrawInfo( window->WScreen );
    if( !draw_info ) {
        Saved = -1;
        goto Error;
    }

    EditMenu = CreateMenus( NewEditMenu,
                        /*GTMN_FrontPen,                1,*/
                        TAG_END );
    if( !EditMenu ) {
        Saved = -1;
        goto Error;
    }

    visual_info = GetVisualInfo( window->WScreen, TAG_END );
    LayoutMenus( EditMenu, visual_info, GTMN_NewLookMenus, 1, TAG_END );
    FreeVisualInfo( visual_info );

    SetMenuStrip( window, EditMenu );

    pens = draw_info->dri_Pens;

    /* Make some changes in the window limits */
    WindowLimits(       window, 160,
                        window->BorderTop +
                                window->BorderBottom +
                                window->WScreen->RastPort.TxHeight + 46,
                        -1, -1);

    /* Get the handle on the TextField class */
    textfield_class = PVTEXTFIELD_GetClass();

    /* Create the gadgets/images with interconnection */
    prop_object = NewObject( NULL, "propgclass",
                        GA_ID,          2,
                        GA_Top,         window->BorderTop,
                        GA_RelRight,    -(window->BorderRight - 5),
                        GA_Width,       window->BorderRight - 8,
                        GA_RelHeight,   -(window->BorderTop + (3 * window->BorderBottom)) - 2,
                        GA_RightBorder, TRUE,
                        ICA_MAP,        prop2edit,
                        PGA_NewLook,    TRUE,
                        PGA_Visible,    50, /* will get set later */
                        PGA_Total,      50, /* will get set later */
                        TAG_END );

    up_image = NewObject( NULL, "sysiclass",
                        SYSIA_DrawInfo, draw_info,
                        SYSIA_Which,    UPIMAGE,
                        IA_Width,       window->BorderRight,
                        IA_Height,      window->BorderBottom,
                        TAG_END );

    down_image = NewObject( NULL, "sysiclass",
                        SYSIA_DrawInfo, draw_info,
                        SYSIA_Which,    DOWNIMAGE,
                        IA_Width,       window->BorderRight,
                        IA_Height,      window->BorderBottom,
                        TAG_END );

    up_object = NewObject( NULL, "buttongclass",
                        GA_RelBottom,   -(3*window->BorderBottom)-1,
                        GA_RelRight,    -(window->BorderRight - 1),
                        GA_Height,      window->BorderBottom,
                        GA_Width,       window->BorderRight,
                        GA_Image,       up_image,
                        GA_RightBorder, TRUE,
                        GA_RelVerify,   TRUE,
                        GA_Previous,    prop_object,
                        ICA_MAP,        up2edit,
                        TAG_END );

    down_object = NewObject( NULL, "buttongclass",
                        GA_RelBottom,   -(2 * window->BorderBottom),
                        GA_RelRight,    -(window->BorderRight - 1),
                        GA_Height,      window->BorderBottom,
                        GA_Width,       window->BorderRight,
                        GA_Image,       down_image,
                        GA_RightBorder, TRUE,
                        GA_RelVerify,   TRUE,
                        GA_Previous,    up_object,
                        ICA_MAP,        down2edit,
                        TAG_END );

    /* Open the clipboard; no need to verify */
    clip_handle = OpenClipboard(0);
    undo_handle = OpenClipboard(42);

    edit_object = NewObject(textfield_class, NULL,
                        GA_ID,          1,
                        GA_Top,         window->BorderTop,
                        GA_Left,        window->BorderLeft,
                        GA_RelWidth,
                                -(window->BorderLeft+window->BorderRight),
                        GA_RelHeight,
                                -(window->BorderTop+window->BorderBottom),
                        GA_Previous,    down_object,
                        ICA_MAP,        edit2prop,
                        ICA_TARGET,     prop_object,
                        TEXTFIELD_Text, (ULONG)((*buffptr)?(*buffptr):""),

                        TEXTFIELD_ClipStream,   clip_handle,
                        TEXTFIELD_ClipStream2,  undo_handle,
                        TEXTFIELD_CursorPos,    0,

                        TEXTFIELD_PassCommand,  TRUE,

                        /*TEXTFIELD_VCenter,    TRUE,
                        TEXTFIELD_UserAlign,    TRUE,
                        TEXTFIELD_BlinkRate,    500000,
                        TEXTFIELD_Border,       TEXTFIELD_BORDER_DOUBLEBEVEL,
                        TEXTFIELD_Partial,      TRUE,
                        TEXTFIELD_MaxSize,      1000,
                        TEXTFIELD_Alignment,    TEXTFIELD_ALIGN_CENTER,
                        TEXTFIELD_TextAttr,     (ULONG)&font,
                        TEXTFIELD_Spacing,      10,
                        TEXTFIELD_FontStyle,    style,*/
                        TAG_END);

    if(         !edit_object || !prop_object ||
                !up_image || !down_image ||
                !up_object || !down_object )
    {
        Saved = -1;
        goto Error;
    }

    /* Adjust some of the interconnection problems */
    SetGadgetAttrs( prop_object, window, NULL,
                        ICA_TARGET, edit_object,
                        TAG_END);
    SetGadgetAttrs( up_object, window, NULL,
                        ICA_TARGET, edit_object,
                        TAG_END);
    SetGadgetAttrs( down_object, window, NULL,
                        ICA_TARGET, edit_object,
                        TAG_END);

    AddGList(window, prop_object, -1, -1, NULL);
    RefreshGList(prop_object, window, NULL, -1);

    ActivateGadget(edit_object, window, NULL);
    SetWindowTitles(window, "Edit text contents", (UBYTE *)-1);

    MainLoop();

    RemoveGList( window, prop_object, -1 );

Error :
    if( edit_object )   DisposeObject(edit_object);
    if( down_object )   DisposeObject(down_object);
    if( up_object )     DisposeObject(up_object);
    if( down_image )    DisposeObject(down_image);
    if( up_image )      DisposeObject(up_image);
    if( prop_object )   DisposeObject(prop_object);

    if( undo_handle )   CloseClipboard(undo_handle);
    if( clip_handle )   CloseClipboard(clip_handle);
    if( draw_info )     FreeScreenDrawInfo(window->WScreen, draw_info);
    if( window ) {
        if( EditMenu )  ClearMenuStrip( window );
        CloseWindow( window );
    }
    if( EditMenu )      FreeMenus( EditMenu );
    return Saved;
}


static void MainLoop( void )
{
    static ReqGadget
        About[] = {
            { 160, 10, 256, 48, 0, "About TextField", },
            {   8,  8, 240, 12, G_LABEL, "TextField.gadget Courtesy and" },
            {   8, 20, 240, 12, G_LABEL, "Copyright \256 1994 Mark Thomas" },
        };
    ULONG
        done = FALSE;
    char
        *cont;

    while (!done) {
        Wait( window_sig );
        while( msg = (void *)GetMsg((void *)window->UserPort) ) {
            switch( msg->Class ) {
            case IDCMP_CLOSEWINDOW :
                done = TRUE;
                break;
            case IDCMP_MENUPICK :
                switch( msg->Code ) {
                case FULLMENUNUM(0,0,NOSUB) :
                    /* OK */
                    SetGadgetAttrs( edit_object, window, NULL,
                                GA_Disabled,            TRUE,
                                TEXTFIELD_NoGhost,      TRUE,
                                TAG_DONE);
                    if( GetAttr( TEXTFIELD_Size, edit_object, &length ) &&
                        GetAttr( TEXTFIELD_Text, edit_object, (ULONG *)&cont) )
                    {
                        if( *buffptr )  nfree( *buffptr );
                        *buffptr = nalloc( length + 1 );
                        (void)memcpy( *buffptr, cont, length );
                        (*buffptr)[length] = 0;
                    }
                    SetGadgetAttrs( edit_object, window, NULL,
                                GA_Disabled,            FALSE,
                                TEXTFIELD_NoGhost,      FALSE,
                                TAG_DONE);
                    Saved = 1;
                    done = 1;
                    break;
                case FULLMENUNUM(0,1,NOSUB) :
                    /* Cancel */
                    done = 1;
                    break;
                case FULLMENUNUM(0,2,NOSUB) :
                    /* About */
                    (void)GetRequest( About, 3 );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                case FULLMENUNUM(1,0,NOSUB) :
                    /* Cut */
                    SetGadgetAttrs( edit_object, window, NULL,
                                        TEXTFIELD_Cut, NULL,
                                        TAG_DONE );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                case FULLMENUNUM(1,1,NOSUB) :
                    /* Copy */
                    SetGadgetAttrs( edit_object, window, NULL,
                                        TEXTFIELD_Copy, NULL,
                                        TAG_DONE );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                case FULLMENUNUM(1,2,NOSUB) :
                    /* Paste */
                    SetGadgetAttrs( edit_object, window, NULL,
                                        TEXTFIELD_Paste, NULL,
                                        TAG_DONE );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                case FULLMENUNUM(1,4,NOSUB) :
                    /* Erase */
                    SetGadgetAttrs( edit_object, window, NULL,
                                        TEXTFIELD_Erase, NULL,
                                        TAG_DONE );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                case FULLMENUNUM(1,6,NOSUB) :
                    /* Undo */
                    SetGadgetAttrs( edit_object, window, NULL,
                                        TEXTFIELD_Undo, NULL,
                                        TAG_DONE );
                    ActivateGadget(edit_object, window, NULL);
                    break;
                }
            }
            ReplyMsg((struct Message *)msg);
        }
    }
}

static int OldEditText( char *Text, int MaxLen )
{
    static ReqGadget
        GList[] = {
            { 150, 43, 300, 54, 0, 0, 0, DM_TEXT },
            {  20, 36,  64, 12, G_BUTTON|M_OK, "OK" },
            { 200, 36,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
            {   4,  4,  88, 12, G_LABEL, "Enter text:" },
            {   4, 20, 290, 12, G_STRING|S_SELECTED|M_OK },
        };

    GList[4].ISize = MaxLen;
    GList[4].PVal = Text;

    /* Get the actual characters of the text */
    if( GetRequest( GList, 5 ) <= 0 ) {
        return 0;
    }

    return 1;
}


static char
    **FontNames;
static ProjFont
    *FontList;
static int
    Current,
    FontCount;

static int FileType( FILE *InFile )
{
    int
        c;
    long
        ID, Len;

    c = getc( InFile );
    if( c == EOF )      return -1;

    if( c == 0x80 ) {
        /* Probably a PFB... */
        c = getc( InFile );
        if( c != 1 )    return -1;
        if( fread( &Len, 4, 1, InFile ) != 1 )  return -1;
        c = getc( InFile );
    }

    if( c == '%' ) {
        /* Probably a PFA... */
        c = getc( InFile );
        if( c != '!' )  return -1;
        return 1;       /* 1 = type 1 */
    }
    else if( c == 'F' ) {
        /* Maybe an OFNT */
        c = getc( InFile );
        if( c != 'O' )  return -1;
        c = getc( InFile );
        if( c != 'R' )  return -1;
        c = getc( InFile );
        if( c != 'M' )  return -1;
        if( fread( &Len, 4, 1, InFile ) != 1 )  return -1;
        if( fread( &ID, 4, 1, InFile ) != 1 )   return -1;
        if( ID != (('O'<<24)|('F'<<16)|('N'<<8)|'T') )  return -1;
        return 0;       /* 0 = OFNT */
    }
    else {
        /* Not anything we recognize... */
        return -1;
    }
}


static int GetType1Name( FILE *InFile, char s[256] )
{
    int
        n, c;
    char
        *t, *r;

    while( !feof( InFile ) ) {
        for( n = 0; n < 255; n++ ) {
            c = getc( InFile );
            s[n] = c;
            if( (c == '\r') || (c == '\n') || (c == EOF) )      break;
        }
        s[n] = 0;
        while( (c != '\r') && (c != '\n') && (c != EOF) ) {
            c = getc( InFile );
        }

        t = s;
        while( isspace(*t) )    t++;
        if( !*t || (*t == '%') )        continue;
        if( strncmp( t, "/FontName", 9 ) != 0 ) continue;
        t += 9;
        while( isspace(*t) )    t++;

        if( *t == '/' ) {
            t++;
            for( r = s; *t && !isspace(*t); t++ ) {
                *r++ = *t;
            }
            *r = 0;
            return 1;
        }
        else if( *t == '(' ) {
            t++;
            for( r = s; *t && (*t != ')'); t++ ) {
                *r++ = *t;
            }
            *r = 0;
            return 1;
        }
        else {
            return 0;
        }
    }
    return 0;
}

static int GetOFNTName( FILE *InFile, char s[256] )
{
    long
        ID, Len;
    struct OFHDstruct {
        char FontName[32];
        short FontAttrs;
        long FontTop, FontBot, FontWidth;
    } Hdr;

    while( !feof( InFile ) ) {
        if( fread( &ID, 4, 1, InFile ) != 1 )   return 0;
        if( fread( &Len, 4, 1, InFile ) != 1 )  return 0;
        if( ID != (('O'<<24)|('F'<<16)|('H'<<8)|'D') )  continue;
        if( Len != sizeof( struct OFHDstruct ) )        return 0;
        if( fread( &Hdr, sizeof(Hdr), 1, InFile ) != 1 )        return 0;
        strncpy( s, Hdr.FontName, 31 );
        s[31] = 0;
        return 1;
    }
    return 0;
}


static void FM_CB( int Event, ReqGadget *GList, int Which, int X, int Y )
{
    int
        Active, n, NeedDefault, Type;
    char
        *s;
    static char
        DirName[256],
        FileName[256];
    FILE
        *File;
    ProjFont
        New,
        Curr;

    switch( Which ) {
    case 1 :    /* List */
        Current = GList[1].IVal;
        switch( FontList[Current]->Download ) {
        case DL_OUTLINE :
        case DL_OFNT :
            GList[4].IVal = 0;
            break;
        case DL_RESIDENT :
            GList[4].IVal = 1;
            break;
        case DL_TYPE1 :
            GList[4].IVal = 2;
            break;
        }
        ModifyGad( GList, 4 );
        break;

    case 2 :    /* Add */
        if( *DirName ) {
            s = strrchr( DirName, '/' );
            if( !s ) {
                s = strrchr( DirName, ':' );
            }
            if( s ) {
                (void)strcpy( FileName, s+1 );
                if( *s == ':' ) s++;
                *s = 0;
            }
            else {
                (void)strcpy( FileName, DirName );
                *DirName = 0;
            }
        }
        if( !GetFileName( DirName, FileName, "Add font:" ) ) {
            break;
        }
        n = strlen( DirName );
        if( n && (DirName[n-1] != ':') && (DirName[n-1] != '/') ) {
            (void)strcat( DirName, "/" );
        }
        (void)strcat( DirName, FileName );
        File = fopen( DirName, "r" );
        if( !File )     break;
        Type = FileType( File );

        if( FontsUsed ) NeedDefault = 0;
        else            NeedDefault = 1;

        if( Type == 0 ) {
            /* OFNT */
            if( GetOFNTName( File, FileName ) &&
                !(New = ManageFont( FileName, DirName, DL_OFNT, 0 )) )
            {
                fclose( File );
                break;
            }
        }
        else if( Type == 1 ) {
            /* Type 1 */
            if( GetType1Name( File, FileName ) &&
                !(New = ManageFont( FileName, DirName, DL_TYPE1, 0 )) )
            {
                fclose( File );
                break;
            }
        }
        else {
            /* Dunno what this is... */
            fclose( File );
            break;
        }
        fclose( File );

        if( NeedDefault ) {
            (void)strcpy( DefaultFont, FontsUsed->FontName );
        }

        nfree( FontNames );
        nfree( FontList );

        FontCount++;
        FontNames = nalloc( (FontCount+1) * sizeof(char *) );
        FontList = nalloc( FontCount * sizeof(ProjFont) );

        Active = 0;
        for( n = 0, Curr = FontsUsed; Curr; Curr = Curr->NextFont, n++ ) {
            if( Curr == New )   Active = n;
            FontNames[n] = Curr->FontName - 5;
            FontList[n] = Curr;
        }
        FontNames[n] = 0;
        GList[1].PVal = FontNames;
        GList[1].IVal = Current = Active;
        ModifyGad( GList, 1 );
        switch( New->Download ) {
        case DL_OUTLINE :
            GList[4].IVal = 0;
            break;
        case DL_RESIDENT :
            GList[4].IVal = 1;
            break;
        case DL_TYPE1 :
            GList[4].IVal = 2;
            break;
        case DL_OFNT :
            GList[4].IVal = 0;
            break;
        }
        ModifyGad( GList, 4 );
        break;

    case 3 :    /* Remove */
        Current = GList[1].IVal;
        if( FontList[Current] == CurrFont ) {
            Error( "Can't remove current font", "" );
            break;
        }
        if( stricmp( FontList[Current]->FontName, DefaultFont ) == 0 ) {
            Error( "Can't remove default font", "" );
            break;
        }
        UnmanageFont( FontList[Current]->FontName );

        for( n = 0, Curr = FontsUsed; Curr; Curr = Curr->NextFont, n++ ) {
            FontNames[n] = Curr->FontName - 5;
            FontList[n] = Curr;
        }
        FontNames[n] = 0;
        FontCount = n;

        GList[1].PVal = FontNames;
        ModifyGad( GList, 1 );
        break;

    case 4 :    /* Cycle */
        if( FontList[Current]->Download == DL_OFNT ) {
            GList[4].IVal = 0;
            ModifyGad( GList, 4 );
        }
        else {
            switch( GList[4].IVal ) {
            case 0 :
                FontList[Current]->Download = DL_OUTLINE;
                (void)strncpy( FontList[Current]->FontName - 5, "RNDR", 4 );
                break;
            case 1 :
                FontList[Current]->Download = DL_RESIDENT;
                (void)strncpy( FontList[Current]->FontName - 5, "RESI", 4 );
                break;
            case 2 :
                FontList[Current]->Download = DL_TYPE1;
                (void)strncpy( FontList[Current]->FontName - 5, "DNLD", 4 );
                break;
            }
            ModifyGad( GList, 1 );
        }
        break;

    case 5 :    /* Default */
        Current = GList[1].IVal;
        (void)strcpy( DefaultFont, FontList[Current]->FontName );
        ModifyGad( GList, 6 );
        break;
    }
}


void FontManager( void )
{
    static char
        *CycleVals[] = { "Render", "Resident", "Download", 0 };
    static ReqGadget
        GList[] = {
            { 150, 10, 300,162, 0, "Font Manager", 0, SM_FONTMGR },
            {  20,  6, 260,100, G_LIST|C_RELEASE, 0, FM_CB },
            {  20,114,  64, 12, G_BUTTON|C_RELEASE, "Add", FM_CB },
            { 100,114,  64, 12, G_BUTTON|C_RELEASE, "Remove", FM_CB },
            { 180,114, 100, 12, G_CYCLE|C_RELEASE, 0, FM_CB, 0, 0, CycleVals },
            {  20,130,  64, 12, G_BUTTON|C_RELEASE, "Default", FM_CB },
            {  92,130, 200, 12, G_LABEL, DefaultFont },
            {  20,146,  64, 12, G_BUTTON|M_OK, "Save", FM_CB },
            { 216,146,  64, 12, G_BUTTON|M_CANCEL, "Use" },
        };
    int
        NumFonts;
    ProjFont
        Curr;

    FontCount = Current = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        if( Curr == CurrFont ) {
            Current = FontCount;
        }
        FontCount++;
    }
    FontNames = nalloc( (FontCount + 1)*sizeof(char *) );
    FontList = nalloc( FontCount * sizeof(ProjFont) );

    NumFonts = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        FontList[NumFonts] = Curr;
        FontNames[NumFonts++] = Curr->FontName - 5;
    }
    FontNames[NumFonts] = 0;

    GList[1].IVal = Current;
    GList[1].PVal = FontNames;

    if( GetRequest( GList, 9 ) > 0 ) {
        (void)WriteFontList();
    }
    nfree( FontNames );
    nfree( FontList );
}


static char
    **Fonts;

static void CB( int E, ReqGadget *G, int W, int X, int Y )
{
    ProjFont
        Curr;
    int
        NumFonts,
        Active;

    FontManager();
    nfree( Fonts );

    NumFonts = Active = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        if( Curr == CurrFont ) {
            Active = NumFonts;
        }
        NumFonts++;
    }
    Fonts = nalloc( (NumFonts + 1)*sizeof(char *) );

    NumFonts = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        Fonts[NumFonts++] = Curr->FontName;
    }
    Fonts[NumFonts] = 0;

    G[1].IVal = Current = Active;
    G[1].PVal = Fonts;
    ModifyGad( G, 1 );
}


void GetTypeface( void )
{
    static ReqGadget
        GList[] = {
            { 150, 10, 300,146, 0, "Type Control", 0, EM_TYPEFACE },
            {  20,  6, 260,100, G_LIST, 0 },
            { 128,114,  44, 12, G_INTEGER, "Point Size:" },
            {  20,130,  64, 12, G_BUTTON|M_OK, "OK" },
            { 110,130,  64, 12, G_BUTTON|C_RELEASE, "Manager", CB },
            { 200,130,  64, 12, G_BUTTON|M_CANCEL, "Cancel" },
        };
    SelectList
        Sel;
    ObjectList
        Obj, O;
    int
        Res,
        NumFonts,
        Active,
        NewSize,
        GotObj;
    ProjFont
        Curr,
        NewFont;
    float
        TextUnits,
        XSize, YSize;

    /* Find the first selected text object... */
    GotObj = 0;
    for( Sel = Proj->Selected; Sel && !GotObj; Sel = Sel->SL_Next ) {
        Obj = Sel->SL_Object;
        switch( Obj->OL_Header.OH_Kind ) {
        case O_TEXT :
            GotObj = 1;
            NewFont = Obj->OL_Data.O_Text->T_Font;
            NewSize = (int)rintf(Obj->OL_Data.O_Text->T_YSize * 72);
            break;

        case O_TEXTPATH :
            GotObj = 1;
            NewFont = Obj->OL_Data.O_TextPath->T_Font;
            NewSize = (int)rintf(Obj->OL_Data.O_TextPath->T_YSize * 72);
            break;
        }
    }

    if( !GotObj ) {
        NewFont = CurrFont;
        NewSize = TextPointSize;
    }

    NumFonts = Active = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        if( Curr == NewFont ) {
            Active = NumFonts;
        }
        NumFonts++;
    }
    Fonts = nalloc( (NumFonts + 1)*sizeof(char *) );

    NumFonts = 0;
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        Fonts[NumFonts++] = Curr->FontName;
    }
    Fonts[NumFonts] = 0;

    GList[1].IVal = Active;
    GList[1].PVal = Fonts;
    GList[2].IVal = NewSize;

    Res = GetRequest( GList, 6 );
    if( Res <= 0 ) {
        nfree( Fonts );
        return;
    }

    Active = GList[1].IVal;
    NewFont = GetFontByName( Fonts[Active] );
    nfree( Fonts );

    NewSize = GList[2].IVal;
    TextUnits = IntUnits( U_PICA, NewSize / 12.0 );
    XSize = TextUnits / 2;
    YSize = TextUnits;
    if( Proj->PaperMinX > Proj->PaperMaxX )     XSize = -XSize;
    if( Proj->PaperMinY > Proj->PaperMaxY )     YSize = -YSize;

    GotObj = 0;

    if( Proj->Selected ) {
        PushUndo();
        GadHighlight( OM_CHANGE, 1 );
    }

    for( Sel = Proj->Selected; Sel; Sel = Sel->SL_Next ) {
        Obj = Sel->SL_Object;
        switch( Obj->OL_Header.OH_Kind ) {
        case O_TEXT :
            GotObj = 1;
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

            O = CopyObject( Obj, 0.0f, 0.0f );
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

            if( NewFont ) {
                Obj->OL_Data.O_Text->T_Font = NewFont;
            }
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

            ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
            break;

        case O_TEXTPATH :
            GotObj = 1;
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );

            O = CopyObject( Obj, 0.0f, 0.0f );
            AddUndoAction( U_REPLACE, (void *)Obj, (void *)O );

            if( NewFont ) {
                Obj->OL_Data.O_TextPath->T_Font = NewFont;
            }

            Obj->OL_Data.O_TextPath->T_XSize = XSize;
            Obj->OL_Data.O_TextPath->T_YSize = YSize;

            ObjExtent( Obj, &Obj->OL_XMin, &Obj->OL_YMin,
                        &Obj->OL_XMax, &Obj->OL_YMax,   1 );
            Damage( Obj->OL_XMin, Obj->OL_YMin, Obj->OL_XMax, Obj->OL_YMax );
            break;
        }
    }

    if( Proj->Selected ) {
        GadHighlight( OM_CHANGE, 0 );
    }

    if( GotObj ) {
        UnSelect( 0 );
        Repair();
    }
    else {
        if( NewFont ) {
            CurrFont = NewFont;
        }
        TextPointSize = NewSize;
    }
}

/*** EOF TestClass.c ***/
