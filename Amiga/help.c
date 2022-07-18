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
#include <libraries/amigaguide.h>
#include <clib/amigaguide_protos.h>

static AMIGAGUIDECONTEXT
    AG;
int
    AmigaGuideBit;
struct Library
    *AmigaGuideBase;
static struct NewAmigaGuide
    NAG;


static struct {
    char *Node;
    int  Command;
} Lookup[] = {
    { "Main", -1 },

    /* Project Menu */
    { "PM_NEW",         FM_NEW },
    { "PM_OPEN",        FM_OPEN },
    { "PM_CLOSE",       FM_CLOSE },
    { "PM_SAVE",        FM_SAVE },
    { "PM_SAVE_AS",     FM_SAVE_AS },
    { "FM_PAGE",        FM_PAGE },
    { "SM_OUTPUTAREA",  FM_OUTPUTSIZE },
    { "PM_IMPORT",      FM_IMPORT },
    { "PM_BITMAP",      FM_BITMAP },
    { "PM_DR2D",        FM_DR2D },
    { "PM_FPLOT",       FM_OUTPUT },
    { "PM_QUIT",        FM_QUIT },
    { "PM_ABOUT",       FM_ABOUT },

    /* Edit menu */
    { "EM_CUT",         EM_CUT },
    { "EM_COPY",        EM_COPY },
    { "EM_PASTE",       EM_PASTE },
    { "EM_PASTE_INSIDE",EM_MASK },
    { "EM_DELETE",      EM_DELETE },
    { "EM_UNDO",        EM_UNDO },
    { "EM_REDO",        EM_REDO },
    { "EM_SELECT_ALL",  EM_SELECT_ALL },

    /* Object menu */
    { "OM_ATTRS",       EM_ATTR },
    { "TM_TYPEFACE",    EM_TYPEFACE },
    { "OM_OBJ2FILL",    EM_OBJTOFILL },
    { "OM_FILL2OBJ",    EM_FILLTOOBJ },
    { "OM_CVT2OBJ",     EM_MAKEPATH },
    { "OM_ALIGN",       EM_ALIGN },
    { "OM_GROUP",       EM_GROUP },
    { "OM_UNGROUP",     EM_UNGROUP },
    { "OM_RELAYER",     EM_CHANGE },

    { "OM_OPENPATH",    EM_OPEN },
    { "OM_CLOSEPATH",   EM_CLOSE },
    { "OM_SMOOTH",      EM_SMOOTH },
    { "OM_UNSMOOTH",    EM_UNSMOOTH },
    { "OM_MERGE",       EM_JOIN },
    { "OM_SPLIT",       EM_BREAK },
    { "OM_FITCURVE",    EM_FITCURVE },

    { "OM_SKEW",        EM_SKEW },
    { "OM_MIRROR",      EM_MIRROR },
    { "OM_WARP",        EM_WARP },
    { "OM_PERSP",       EM_PERSP },
    { "OM_BLEND",       EM_BLEND },

    /* Polygon edit menu */
    { "EdObj",          EM_EDIT },

    /* View menu */
    { "VM_100",         VM_100 },
    { "VM_ZOOMIN",      VM_IN },
    { "VM_OUTZOOM",     VM_OUT },
    { "VM_PAGE",        VM_PAGE },
    { "VM_WIDTH",       VM_WIDTH },
    { "VM_HEIGHT",      VM_HEIGHT },
    { "VM_DEFINE",      VM_VARIABLE },
    { "VM_GRID",        VM_GRID },
    { "VM_LAYERS",      VM_LAYERS },
    { "VM_RULERS",      VM_RULERS },
    { "VM_REFRESH",     VM_REPAINT },

    /* Settings menu */
    { "SM_ICONS",       SM_CREATE_ICONS },
    { "SM_DISP",        SM_DISP },
    { "SM_PAGE",        SM_PAGE },
    { "SM_EDIT",        SM_EDIT },
    { "SM_FONTMGR",     SM_FONTMGR },
    { "SM_SAVE",        SM_SAVE },

    /* Help menu */
    { "Main",           HM_CONTENTS },
    { "PM_IMPORT",      HM_IMPORT },
    { "PM_FPLOT",       HM_EXPORT },
    { "UM_REXXECUTE",   HM_MACROS },

    /* User menu */
    { "UM_REXXECUTE",   FULLMENUNUM(USER_MENU,0,NOSUB) },

    /* Toolbox */
    { "VM_INZOOM",      VM_INZOOM },
    { "VM_OUTZOOM",     VM_OUTZOOM },
    { "VM_COORDS",      VM_COORDS },
    { "VM_TOOLBOX",     VM_TOOLBOX },
    { "VM_STATUS",      VM_STATUS },
    { "GM_MAGNET",      VM_GRAVITY },

    { "DM_RECTANGLE",   DM_RECTANGLE },
    { "DM_REGULAR",     DM_REGULAR },
    { "DM_ELLIPSE",     DM_ELLIPSE },
    { "DM_ARC",         DM_ARC },
    { "DM_FREEHAND",    DM_FREEHAND },
    { "DM_BEZIER",      DM_BEZIER },
    { "DM_TEXT",        DM_TEXT },

    { "GM_SNAP",        GM_LOCK },
    { "GM_DISP",        GM_DISP },

    { "OM_CLONE",       OM_COPY },
    { "OM_MOVE",        OM_MOVE },
    { "OM_MOVE_CONTROL",OM_MOVE_CONTROL },
    { "OM_SCALE",       OM_RESIZE },
    { "OM_SIZE_CONTROL",OM_SIZE_CONTROL },
    { "OM_ROTATE",      OM_ROTATE },
    { "OM_ROT_CONTROL", OM_ROT_CONTROL },
    { "OM_CHANGE",      OM_CHANGE },
    { "OM_GETSTYLE",    OM_GETSTYLE },
    { "OM_RAISE",       OM_RAISE },
    { "OM_FRONT",       OM_TOP },
    { "OM_LOWER",       OM_LOWER },
    { "OM_BACK",        OM_BOTTOM },
    { "OM_SELECT",      DM_SELECT },
    { "OM_SHFTSEL",     DM_MARQUEE },
    { "OM_REXX",        OM_REXX },
    { "OM_ACCEPT",      ACCEPT },
    { "OM_BACKSPACE",   BACKSPACE },

    { "SM_LEFT",        SM_LEFT },
    { "SM_RIGHT",       SM_RIGHT },
    { "SM_UP",          SM_UP },
    { "SM_DOWN",        SM_DOWN },
    { "SM_HORIZ",       SM_HORIZ },
    { "SM_VERT",        SM_VERT },
    { 0, -1 },
};

static char
    *Context[sizeof(Lookup)/sizeof(Lookup[0])];
static int
    ContextInit;

static int CmdToContext( int Cmd )
{
    int
        i;

    for( i = 0; Lookup[i].Node; i++ ) {
        if( Lookup[i].Command == Cmd )  return i;
    }
    return 0;
}


void InitHelp( void )
{
    static char
        HelpPath[256];
    int
        i;

    if( !ContextInit ) {
        for( i = 0; Lookup[i].Node; i++ ) {
            Context[i] = Lookup[i].Node;
        }
        Context[i] = 0;
        ContextInit = 1;
    }

    AmigaGuideBase = OpenLibrary( "amigaguide.library", 33 );
    if( !AmigaGuideBase ) {
        return;
    }

#if 0
    strcpy( HelpPath, SelectPath( "ProVector.guide" ) );
#else
    strcpy( HelpPath, SelectPath( "PV_Help" ) );
    i = strlen( HelpPath );
    if( i && (HelpPath[i-1] != ':') && (HelpPath[i-1] != '/') ) {
        strcat( HelpPath, "/" );
    }
    strcat( HelpPath, "ProVector.guide" );
#endif

    NAG.nag_BaseName = "ProVector";
    NAG.nag_Name = HelpPath;
    NAG.nag_ClientPort = "PV_HELP";
    NAG.nag_Context = (STRPTR *) Context;
    NAG.nag_Screen = 0;
    if( !UseWorkBench ) NAG.nag_Screen = MyIntScr;

    AG = OpenAmigaGuideAsync( &NAG, 0 );
    if( !AG ) {
        CloseLibrary( AmigaGuideBase );
        AmigaGuideBase = 0;
        return;
    }

    AmigaGuideBit = AmigaGuideSignal( AG );
    SetAmigaGuideContext( AG, 0L, 0 );
}


void TermHelp( void )
{
    if( AG )                    CloseAmigaGuide( AG );
    AG = 0;
    if( AmigaGuideBase )        CloseLibrary( AmigaGuideBase );
    AmigaGuideBase = 0;
}


void DoHelp( int Cmd )
{
    long
        n;

    if( !AmigaGuideBase || !AG )        return;
    n = CmdToContext( Cmd );
    SetAmigaGuideContext( AG, n, 0 );
    SendAmigaGuideContext( AG, 0 );
}


/* Why the #($*&% do we need this function? */
void HelpMsg( void )
{
    struct AmigaGuideMsg
        *AGM;

    if( !AmigaGuideBase )               return;

    while( AGM = GetAmigaGuideMsg( AG ) ) {
        ReplyAmigaGuideMsg( AGM );
    }
}

/*** EOF help.c ***/
