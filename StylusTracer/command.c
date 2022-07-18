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

static char
    *OK = "OK",
    ErrBuf[256];

#define NEED_ANY        0               /* Any format will do */
#define NEED_SINGLE     1               /* Must not be IMG_RGB */
#define NEED_CONT       2               /* Must be IMG_RGB or IMG_MONO */
#define NEED_TRUE       3               /* Must be IMG_RGB */
#define NEED_BILEV      4               /* Must be IMG_BILEVEL */
#define NEED_MONO       5               /* Need monochrome */
#define TY_INT          0
#define TY_STR          1

struct Symbol {
    char        *Name;
    short       Val, NumArgs, Type, Needs;
};

static struct Symbol
    SymTab[] = {
        /* File I/O */
        { "?",                  CMD_HELP,       0, TY_INT, NEED_ANY },
        { "Open",               CMD_LOAD,       1, TY_STR, NEED_ANY },
        { "Quit",               CMD_QUIT,       0, TY_INT, NEED_ANY },
        { "Close",              CMD_CLOSE,      0, TY_INT, NEED_ANY },
#ifndef DEMO_COPY
        { "Save",               CMD_SAVE,       1, TY_STR, NEED_ANY },
        { "SaveBMP",            CMD_SAVEBMP,    1, TY_STR, NEED_ANY },
#endif
        { "Create",             CMD_CREATE,     -1, TY_INT, NEED_ANY },
        { "Undo",               CMD_UNDO,       0, TY_INT, NEED_ANY },

        /* Smoothing */
        { "AvgSmooth",          CMD_AVGSMOOTH,  3, TY_INT, NEED_CONT },
        { "MedSmooth",          CMD_MEDSMOOTH,  3, TY_INT, NEED_CONT },
        { "GradSmooth",         CMD_GRADSMOOTH, 1, TY_INT, NEED_CONT },
        { "RegSmooth",          CMD_REGSMOOTH,  1, TY_INT, NEED_CONT },
        { "MinSmooth",          CMD_MINSMOOTH,  3, TY_INT, NEED_CONT },
        { "MaxSmooth",          CMD_MAXSMOOTH,  3, TY_INT, NEED_CONT },
        { "Blur",               CMD_BLUR,       1, TY_STR, NEED_CONT },

        /* Sharpening */
        { "Sharpen",            CMD_SHARPEN,    1, TY_INT, NEED_CONT },

        /* Scaling */
        { "Shrink",             CMD_SHRINK,     2, TY_INT, NEED_CONT },
        { "Expand",             CMD_EXPAND,     2, TY_INT, NEED_ANY },
        { "Crop",               CMD_CROP,       4, TY_INT, NEED_ANY },
        { "Scale",              CMD_SCALE,      2, TY_INT, NEED_CONT },
        { "XForm",              CMD_XFORM,      8, TY_STR, NEED_CONT },
        { "Aspect",             CMD_ASPECT,     2, TY_INT, NEED_ANY },

        /* Misc image processing */
        { "Edges",              CMD_EDGES,      1, TY_INT, NEED_CONT },
        { "Invert",             CMD_INVERT,     0, TY_INT, NEED_ANY },
        { "Strip",              CMD_STRIP,      1, TY_INT, NEED_ANY },
        { "Custom",             CMD_CUSTOM,     -1, TY_INT, NEED_CONT },
        { "RegGrow",            CMD_REGGROW,    1, TY_INT, NEED_CONT },
        { "Thin",               CMD_THIN,       1, TY_INT, NEED_ANY },
        { "RemoveIsolated",     CMD_REMOVEISOLATED, 0, TY_INT, NEED_ANY },
        { "DepthFromShade",     CMD_DEPTHFROMSHADE, 3, TY_STR, NEED_MONO },

        /* Image conversion */
        { "CvtBilevel",         CMD_CVTBILEVEL, 2, TY_STR, NEED_ANY },
        { "CvtGrey",            CMD_CVTGREY,    0, TY_INT, NEED_ANY },
        { "CvtTrue",            CMD_CVTTRUE,    0, TY_INT, NEED_ANY },
        { "CvtIndexed",         CMD_CVTINDEXED, 1, TY_INT, NEED_ANY },

        /* Display */
        { "ShowGrey",           CMD_SHOWGREY,   0, TY_INT, NEED_ANY },
        { "ShowColor",          CMD_SHOWCOLOR,  0, TY_INT, NEED_ANY },

        /* Tracing */
        { "Outline",            CMD_OUTLINE,    1, TY_STR, NEED_SINGLE },

        /* Preferences */
        { "Enable",             CMD_ENABLE,     3, TY_INT, NEED_TRUE },
        { "Background",         CMD_BACKGROUND, 1, TY_STR, NEED_ANY },
        { "TraceOpts",          CMD_TRACEOPTS,  -1, TY_STR, NEED_ANY },

        /* Point operations */
        { "Contrast",           CMD_CONTRAST,   1, TY_INT, NEED_CONT },
        { "Brightness",         CMD_BRIGHTNESS, 1, TY_INT, NEED_CONT },
        { "Gamma",              CMD_GAMMA,      1, TY_STR, NEED_CONT },

        /* Rexx stuff */
        { "Define",             CMD_DEFINE,     2, TY_STR, NEED_ANY },
        { "UnDef",              CMD_UNDEF,      1, TY_STR, NEED_ANY },
        { "GetRow",             CMD_GETROW,     2, TY_INT, NEED_ANY },
        { "PutRow",             CMD_PUTROW,     2, TY_INT, NEED_ANY },
        { "ImageType",          CMD_IMAGETYPE,  0, TY_INT, NEED_ANY },
        { "ImageWidth",         CMD_IMAGEWIDTH, 0, TY_INT, NEED_ANY },
        { "ImageHeight",        CMD_IMAGEHEIGHT,0, TY_INT, NEED_ANY },
        { "ImageCmap",          CMD_IMAGECMAP,  0, TY_INT, NEED_ANY },
        { "ImageCmapSize",      CMD_IMAGECMAPSIZE, 0, TY_INT, NEED_ANY },

        /* Painting stuff */
        { "PaintColor",         CMD_PAINTCOLOR, -1,TY_INT, NEED_ANY },
        { "Brush",              CMD_BRUSH,      1, TY_INT, NEED_ANY },
        { "FloodDelta",         CMD_FLOOD_DELTA,1, TY_INT, NEED_ANY },
        { "Line",               CMD_LINE,       4, TY_INT, NEED_ANY },
        { "Rect",               CMD_RECT,       4, TY_INT, NEED_ANY },
        { "Flood",              CMD_FLOOD,      2, TY_INT, NEED_ANY },

        /* Halftoning stuff */
        { "HalfFS",             CMD_HALFFS,     0, TY_INT, NEED_CONT },
        { "Half19",             CMD_HALF19,     0, TY_INT, NEED_CONT },
        { "Half33",             CMD_HALF33,     0, TY_INT, NEED_CONT },
        { "Half129",            CMD_HALF129,    0, TY_INT, NEED_CONT },

        /* End of list */
        { 0 }
    };

/* Forward decls */
static int
    DoLoad( int, long * ),
    DoCreate( int, long * ),
    DoQuit( int, long * ),
    DoTraceOpts( int, long * ),
    DoExtract( int, long * ),
    DoDefine( int, long * ),
    DoUndef( int, long * ),
#ifndef DEMO_COPY
    DoSave( int, long * ),
#endif
    DoClose( int, long * ),
    DoAvgSmooth( int, long * ),
    DoMedSmooth( int, long * ),
    DoGradSmooth( int, long * ),
    DoRegSmooth( int, long * ),
    DoMinSmooth( int, long * ),
    DoMaxSmooth( int, long * ),
    DoBlur( int, long * ),
    DoSharpen( int, long * ),
    DoExpand( int, long * ),
    DoShrink( int, long * ),
    DoCrop( int, long * ),
    DoScale( int, long * ),
    DoXform( int, long * ),
    DoAspect( int, long * ),
    DoEdges( int, long * ),
    DoInvert( int, long * ),
    DoStrip( int, long * ),
    DoCustom( int, long * ),
    DoRegGrow( int, long * ),
    DoCvtBilevel( int, long * ),
    DoCvtGrey( int, long * ),
    DoCvtIndexed( int, long * ),
    DoCvtTrue( int, long * ),
    DoThin( int, long * ),
    DoRemoveIsolated( int, long * ),
    DoBackground( int, long * ),
    DoEnable( int, long * ),
    DoContrast( int, long * ),
    DoBrightness( int, long * ),
    DoGamma( int, long * ),
    DoGetRow( int, long * ),
    DoPutRow( int, long * ),
    DoPaintColor( int, long * ),
    DoBrush( int, long * ),
    DoFloodDelta( int, long * ),
    DoLine( int, long * ),
    DoRect( int, long * ),
    DoFlood( int, long * ),
    DoDepthFromShade( int, long * );

static InputHandler
    *HandlerList[] = {
#ifndef DEMO_COPY
        &GIFhandler,
        &TIFFhandler,
#endif
        &ILBMhandler,
        0
    };

/* Intensity map for various routines */
static char
    Intens[256];

int CloseImage( void )
{
    static ReqGadget
        GList[] = {
            {150,75,300,36, 0, "WARNING"},
            { 78, 4,144,12, G_LABEL, "Image not saved" },
            { 20,20, 72,12, G_BUTTON|M_CANCEL, "Cancel" },
            {208,20, 72,12, G_BUTTON|M_OK, "Continue" },
        };

    if( Img && (Img->ImageType != IMG_UNDEF) && !ImageSaved && !ServerMode ) {
        if( !GetRequest( GList, 4 ) )   return 0;
    }

    CloseUndo();
    if( !Img )  return 1;
    if( Img->ImageType == IMG_UNDEF )   return 1;
    if( Img->Data0 )    DestroyChannel( Img->Data0 );
    if( IS_TRUE(Img->ImageType) ) {
        if( Img->Data1 )        DestroyChannel( Img->Data1 );
        if( Img->Data1 )        DestroyChannel( Img->Data2 );
    }
    if( (Img->ImageType == IMG_CMAP) && Img->ColorMap ) {
        nfree( Img->ColorMap );
    }
    Img->ColorMap = 0;
    Img->Data0 = Img->Data1 = Img->Data2 = 0;
    Img->ImageType = IMG_UNDEF;
    PaintColor0 = PaintColor1 = PaintColor2 = 0;
    return 1;
}


int Parse( char *s, long *AV )
{
    char
        *t;
    int
        Type,
        i, Cmd, ArgC;

    t = s;
    ArgC = 0;
    while( *t ) {
        while( isspace( *t ) )  t++;
        if( *t ) {
            if( *t == '\"' ) {
                AV[ArgC++] = (long)++t;
                while( *t && (*t != '\"') ) {
                    t++;
                }
                if( *t ) {
                    *t++ = 0;
                }
            }
            else {
                AV[ArgC++] = (long)t;
                while( *t && !isspace( *t ) )  {
                    t++;
                }
                if( isspace( *t ) ) {
                    *t++ = 0;
                }
            }
        }
    }

    Cmd = -1;
    t = (char *)AV[0];
    for( i = 0; SymTab[i].Name; i++ ) {
        if( stricmp( SymTab[i].Name, t ) == 0 ) {
            if( (SymTab[i].NumArgs >= 0) && (SymTab[i].NumArgs != (ArgC - 1)) ) {
                sprintf( ErrBuf, "Wrong number of args for %s", t );
                Error( ErrBuf, OK );
                return -1;
            }
            Cmd = SymTab[i].Val;
            Type = SymTab[i].Type;
            break;
        }
    }

    if( Cmd < 0 ) {
        sprintf( ErrBuf, "Unrecognized command: %s", t );
        Error( ErrBuf, OK );
        return -1;
    }

    /* Convert args, if necessary */
    AV[0] = Cmd;
    if( Type == TY_INT ) {
        for( i = 1; i < ArgC; i++ ) {
            t = (char *)AV[i];
            AV[i] = atoi( t );
        }
    }

    return ArgC;
}


int Interp( int ac, long *av )
{
    static char
        BadImageType[] = "Bad op for image type";
    int
        i, OldSaved,
        Cmd, Need;

    Cmd = av[0];
    Need = NEED_ANY;

    for( i = 0; SymTab[i].Name; i++ ) {
        if( SymTab[i].Val == Cmd ) {
            Need = SymTab[i].Needs;
            break;
        }
    }

    /* Check on image needs */
    switch( Need ) {
    case NEED_ANY :
        break;
    case NEED_SINGLE :
        if( (Img->ImageType != IMG_UNDEF) && IS_TRUE( Img->ImageType ) ) {
            Error( BadImageType, OK );
            return -1;
        }
        break;
    case NEED_CONT :
        if( (Img->ImageType != IMG_UNDEF) && !IS_CONT( Img->ImageType ) ) {
            Error( BadImageType, OK );
            return -1;
        }
        break;
    case NEED_TRUE :
        if( (Img->ImageType != IMG_UNDEF) && !IS_TRUE( Img->ImageType ) ) {
            Error( BadImageType, OK );
            return -1;
        }
        break;
    case NEED_BILEV :
        if(     (Img->ImageType != IMG_UNDEF) &&
                (Img->ImageType != IMG_BILEVEL)         )
        {
            Error( BadImageType, OK );
            return -1;
        }
        break;
    }

    if( !IS_TRUE(Img->ImageType) ) {
        Img->Enable0 = 1;
        Img->Enable1 = 0;
        Img->Enable2 = 0;
    }

    /* Check for commands which needs no image */
    switch( Cmd ) {
    case CMD_LOAD :             return DoLoad( ac, av );
    case CMD_CREATE :           return DoCreate( ac, av );
    case CMD_HELP :             DoHelp( 0 );    return 0;
    case CMD_QUIT :             return DoQuit( ac, av );
    case CMD_TRACEOPTS :        return DoTraceOpts( ac, av );
    case CMD_DEFINE :           return DoDefine( ac, av );
    case CMD_UNDEF :            return DoUndef( ac, av );
        /* TBD: This quits StylusTracer if a screen can't be opened. */
    case CMD_SHOWGREY :         return !InitBrowse( Img, Cmd );
    case CMD_SHOWCOLOR :        return !InitBrowse( Img, Cmd );
    default :
        if( Img->ImageType == IMG_UNDEF ) {
            Error( "No image loaded", OK );
            return -1;
        }
        break;
    }

    /* Commands which require an image */
    OldSaved = ImageSaved;
    ImageSaved = 0;
    switch( Cmd ) {
#ifndef DEMO_COPY
    case CMD_SAVE :
        ImageSaved = OldSaved;
        return DoSave( ac, av );
    case CMD_SAVEBMP :
        ImageSaved = OldSaved;
        SaveBMP( Img, (char *)av[1] );
        return 0;
#endif

    case CMD_CLOSE :
        ImageSaved = OldSaved;
        return DoClose( ac, av );

    case CMD_UNDO :             DoUndo(); return 0;
    case CMD_AVGSMOOTH :        return DoAvgSmooth( ac, av );
    case CMD_MEDSMOOTH :        return DoMedSmooth( ac, av );
    case CMD_GRADSMOOTH :       return DoGradSmooth( ac, av );
    case CMD_REGSMOOTH :        return DoRegSmooth( ac, av );
    case CMD_MINSMOOTH :        return DoMinSmooth( ac, av );
    case CMD_MAXSMOOTH :        return DoMaxSmooth( ac, av );
    case CMD_BLUR :             return DoBlur( ac, av );
    case CMD_SHARPEN :          return DoSharpen( ac, av );
    case CMD_EXPAND :           return DoExpand( ac, av );
    case CMD_SHRINK :           return DoShrink( ac, av );
    case CMD_CROP :             return DoCrop( ac, av );
    case CMD_SCALE :            return DoScale( ac, av );
    case CMD_XFORM :            return DoXform( ac, av );
    case CMD_ASPECT :           return DoAspect( ac, av );
    case CMD_EDGES :            return DoEdges( ac, av );
    case CMD_INVERT :           return DoInvert( ac, av );
    case CMD_STRIP :            return DoStrip( ac, av );
    case CMD_CUSTOM :           return DoCustom( ac, av );
    case CMD_REGGROW :          return DoRegGrow( ac, av );
    case CMD_CVTBILEVEL :       return DoCvtBilevel( ac, av );
    case CMD_CVTGREY :          return DoCvtGrey( ac, av );
    case CMD_CVTINDEXED :       return DoCvtIndexed( ac, av );
    case CMD_CVTTRUE :          return DoCvtTrue( ac, av );
    case CMD_OUTLINE :
        ImageSaved = OldSaved;
        return DoExtract( ac, av );
    case CMD_THIN :             return DoThin( ac, av );
    case CMD_REMOVEISOLATED :   return DoRemoveIsolated( ac, av );
    case CMD_DEPTHFROMSHADE :   return DoDepthFromShade( ac, av );
    case CMD_BACKGROUND :       return DoBackground( ac, av );
    case CMD_ENABLE :           return DoEnable( ac, av );
    case CMD_CONTRAST :         return DoContrast( ac, av );
    case CMD_BRIGHTNESS :       return DoBrightness( ac, av );
    case CMD_GAMMA :            return DoGamma( ac, av );
    case CMD_GETROW :           return DoGetRow( ac, av );
    case CMD_PUTROW :           return DoPutRow( ac, av );
    case CMD_PAINTCOLOR :       return DoPaintColor( ac, av );
    case CMD_BRUSH :            return DoBrush( ac, av );
    case CMD_FLOOD_DELTA :      return DoFloodDelta( ac, av );
    case CMD_LINE :             return DoLine( ac, av );
    case CMD_RECT :             return DoRect( ac, av );
    case CMD_FLOOD :            return DoFlood( ac, av );

    /* The following are ARexx-only stuff... */
    case CMD_IMAGETYPE :
        ImageSaved = OldSaved;
        CmdRes = Img->ImageType;
        return 0;

    case CMD_IMAGEWIDTH :
        ImageSaved = OldSaved;
        CmdRes = Img->Width;
        return 0;

    case CMD_IMAGEHEIGHT :
        ImageSaved = OldSaved;
        CmdRes = Img->Height;
        return 0;

    case CMD_IMAGECMAP :
        ImageSaved = OldSaved;
        CmdRes = (long)Img->ColorMap;
        CmdLength = 1;
        return 0;

    case CMD_IMAGECMAPSIZE :
        ImageSaved = OldSaved;
        CmdRes = Img->CmapSize;
        return 0;

    case CMD_HALFFS :
    case CMD_HALF19 :
    case CMD_HALF33 :
    case CMD_HALF129 :
        if( Img->ImageType != IMG_MONO ) {
            Error( "Can't halftone RGB image", "OK" );
        }
        return DoHalftone( Cmd, Img );

    default :
        sprintf( ErrBuf, "Unimplemented command: %d", Cmd );
        Error( ErrBuf, OK );
        return -1;
    }
}


static int DoLoad( int ac, long *av )
{
    static ReqGadget
        GList[] = {
            {150,75,300,68},
            { 78, 4,144,12, G_LABEL, "Error reading file" },
            {  4,20,290,12, G_LABEL, },
            { 74,36,152,12, G_LABEL, "Keep partial image?" },
            { 20,52, 64,12, G_BUTTON|M_OK, "Yes" },
            {216,52, 64,12, G_BUTTON|M_CANCEL, "No" },
        };
    char
        *s;
    void
        *Handle;
    int
        i, Handler;

    if( !CloseImage() ) {
        return 0;
    }

    UpdateImage( Img );

    s = (char *)av[1];
    for( Handler = 0; HandlerList[Handler]; Handler++ ) {
        Handle = (*HandlerList[Handler]->OpenImage)( s, Img );
        if( Handle )    break;
    }
    if( !Handle ) {
        sprintf( ErrBuf, "Error opening file %s", s );
        Error( ErrBuf, OK );
        return -1;
    }

    NumToDo( "Reading image", Img->ImageType, Img, Img->Height );

    /* Do this to avoid weird CMAP bug */
    RestorePalette();

    i = (*HandlerList[Handler]->ReadImage)( Handle, Img );

    if( !i ) {
        /* Set up the filename label */
        GList[2].Label = s;
        GList[2].Width = 8*strlen(s);
        if( GList[2].Width > 292 ) {
            GList[2].Width = 292;
        }
        GList[2].Left = (300-GList[2].Width)/2;
        if( !GetRequest( GList, 6 ) ) {
            if( Img->Data0 )    DestroyChannel( Img->Data0 );
            if( Img->Data1 )    DestroyChannel( Img->Data1 );
            if( Img->Data2 )    DestroyChannel( Img->Data2 );
            Img->Data0 = Img->Data1 = Img->Data2 = 0;
            Img->ImageType = IMG_UNDEF;
            return -1;
        }
    }

    (*HandlerList[Handler]->CloseImage)( Handle );

    Img->Enable0 = Img->Enable1 = Img->Enable2 = 1;
    Img->BGType = BG_BRIGHTEST;
    Img->Background = 0;
    UpdateImage( Img );
    UndoEnabled = OpenUndo();
    ImageSaved = 1;
    return 0;
}


static int DoCreate( int ac, long *av )
{
    int
        i, w, h;
    char
        *BadSize = "Illegal size";
    unsigned char
        *p;

    if( !CloseImage() ) {
        return 0;
    }

    UpdateImage( Img );
    if( ac < 4 ) {
        Error( "Wrong number of args for Create", OK );
        return -1;
    }

    switch( av[1] ) {
    case IMG_BILEVEL :
        w = av[2]; h = av[3];
        if( (w <= 0) || (h <= 0) || (w > 32767) || (h > 32767) ) {
            Error( BadSize, OK );
            return -1;
        }
        Img->Width = w; Img->Height = h;
        Img->Data0 = CreateChannel( (w+7)/8, h );
        if( !Img->Data0 )       return -1;
        Img->ColorMap = nalloc( 6 );
        if( !Img->ColorMap ) {
            return -1;
        }
        Img->CmapSize = 2;
        Img->ColorMap[0] = Img->ColorMap[1] = Img->ColorMap[2] = 0;
        Img->ColorMap[3] = Img->ColorMap[4] = Img->ColorMap[5] = 255;
        Img->ImageType = IMG_BILEVEL;
        w = (w + 7) / 8;
        break;

    case IMG_CMAP :
        if( ac != 5 ) {
            Error( "Wrong number of args for Create", OK );
            return -1;
        }
        if( (av[2] < 2) || (av[2] > 256) ) {
            Error( "Illegal colormap size", OK );
            return -1;
        }
        w = av[3]; h = av[4];
        if( (w <= 0) || (h <= 0) || (w > 32767) || (h > 32767) ) {
            Error( BadSize, OK );
            return -1;
        }
        Img->Width = w; Img->Height = h;
        Img->Data0 = CreateChannel( w, h );
        if( !Img->Data0 )       return -1;
        /* Keep UI from barfing... */
        Img->ColorMap = nalloc( 3 * av[2] );
        if( !Img->ColorMap ) {
            return -1;
        }
        Img->ColorMap[0] = Img->ColorMap[1] = Img->ColorMap[2] = 0x00;
        Img->ColorMap[3] = Img->ColorMap[4] = Img->ColorMap[5] = 0x55;
        if( av[2] > 2 ) {
            Img->ColorMap[6] = Img->ColorMap[7] = Img->ColorMap[8] = 0xAA;
        }
        if( av[2] > 3 ) {
            Img->ColorMap[9] = Img->ColorMap[10] = Img->ColorMap[11] = 0xFF;
        }
        Img->CmapSize = av[2];
        Img->ImageType = IMG_CMAP;
        break;

    case IMG_MONO :
        w = av[2]; h = av[3];
        if( (w <= 0) || (h <= 0) || (w > 32767) || (h > 32767) ) {
            Error( BadSize, OK );
            return -1;
        }
        Img->Width = w; Img->Height = h;
        Img->Data0 = CreateChannel( w, h );
        if( !Img->Data0 )       return -1;
        Img->ImageType = IMG_MONO;
        break;

    case IMG_RGB :
        w = av[2]; h = av[3];
        if( (w <= 0) || (h <= 0) || (w > 32767) || (h > 32767) ) {
            Error( BadSize, OK );
            return -1;
        }
        Img->Width = w; Img->Height = h;
        Img->Data0 = CreateChannel( w, h );
        if( !Img->Data0 )       return -1;
        Img->Data1 = CreateChannel( w, h );
        if( !Img->Data1 ) {
            DestroyChannel( Img->Data0 );
            Img->Data0 = 0;
            return -1;
        }
        Img->Data2 = CreateChannel( w, h );
        if( !Img->Data2 ) {
            DestroyChannel( Img->Data0 );
            DestroyChannel( Img->Data1 );
            Img->Data0 = Img->Data1 = 0;
            return -1;
        }
        Img->ImageType = IMG_RGB;
        break;

    default :
        Error( "Unknown image type", OK );
        return -1;
    }

    Img->Enable0 = Img->Enable1 = Img->Enable2 = 1;
    NumToDo( "Creating image", Img->ImageType, Img, h );
    for( i = 0; i < h; i++ ) {
        if( !RowDone() )        break;
        p = GetRow( Img->Data0, i );
        if( !p )                break;
        memset( p, 0, w );
        PutRow( Img->Data0, i );
    }
    if( IS_TRUE( Img->ImageType ) ) {
        for( i = 0; i < h; i++ ) {
            if( !RowDone() )    break;
            p = GetRow( Img->Data1, i );
            if( !p )            break;
            memset( p, 0, w );
            PutRow( Img->Data1, i );
        }
        for( i = 0; i < h; i++ ) {
            if( !RowDone() )    break;
            p = GetRow( Img->Data2, i );
            if( !p )            break;
            memset( p, 0, w );
            PutRow( Img->Data2, i );
        }
    }
    Img->Background = 0;
    UpdateImage( Img );
    UndoEnabled = OpenUndo();
    return 0;
}


#ifndef DEMO_COPY
static int DoSave( int ac, long *av )
{
    NumToDo( "Saving image", IMG_MONO, Img, Img->Height );
    if( WriteILBM( Img, (char *)av[1] ) ) {
        ImageSaved = 1;
    }
    return 0;
}
#endif


static int DoQuit( int ac, long *av )
{
    for( Img = ImageList; Img < (ImageList + MAX_IMAGE); Img++ ) {
        if( !CloseImage() ) {
            return 0;
        }
    }
    Quitting = 1;
    return 1;
}


static int DoClose( int ac, long *av )
{
    if( !CloseImage() ) {
        return 0;
    }
    UpdateImage( (Image *)0 );
    return 0;
}


#ifdef DEMO_COPY
static int Null( void )
{
    return 1;
}

static struct OutMod
    NullMod = {
        (int (*)( int, int, float ))Null,
        (int (*)( float *, int ))Null,
        (int (*)( void ))Null,
        (int (*)( Image *, char *))Null,
        (int (*)( void ))Null
    };
#endif

static int DoExtract( int ac, long *av )
{
    if( !PrimMod.Init ) {
#ifdef DEMO_COPY
        PrimMod = NullMod;
#else
        PrimMod = DR2Dmod;
#endif
    }
    return -!Extract( Img, (char *)av[1] );
}


static int DoTraceOpts( int ac, long *av )
{
    int
        i;
    char
        *s;

    for( i = 1; i < ac; i++ ) {
        s = (char *)av[i];
        ParseTraceOpt( s );
    }

#ifdef DEMO_COPY
    PrimMod = SecMod = NullMod;
#endif

    if( Preview ) {
        PrimMod = PrevMod;
    }

    return 0;
}


static int DoDefine( int ac, long *av )
{
    char
        *Menu,
        *Command;
    int
        n;

    if( ServerMode )    return 0;
    if( NumUser > 29 )  return 0;

    Menu = nalloc( strlen( (char *)av[1] ) + 1 );
    if( !Menu ) return -1;
    strcpy( Menu, (char *)av[1] );

    Command = nalloc( strlen( (char *)av[2] ) + 1 );
    if( !Command )      return -1;
    strcpy( Command, (char *)av[2] );

    ClearMenus();
    n = AddItem( MenuBar, 3, Menu, 0 );
    RestoreMenus();

    if( n < 0 ) return n;

    UserMenu[2*n] = Menu;
    UserMenu[2*n+1] = Command;
    NumUser++;
    return 0;
}

static int DoUndef( int ac, long *av )
{
    int
        i, n;

    if( ServerMode )    return 0;

    ClearMenus();
    n = DeleteItem( MenuBar, 3, (char *)av[1] );
    RestoreMenus();
    if( n < 0 ) return n;

    nfree( UserMenu[2*n] );
    nfree( UserMenu[2*n+1] );
    for( i = n + 1; i <= NumUser; i++ ) {
        UserMenu[2*i-2] = UserMenu[2*i];
        UserMenu[2*i-1] = UserMenu[2*i+1];
    }
    NumUser--;
    return 0;
}


static int DoAvgSmooth( int ac, long *av )
{
    int
        n, w, h, i, r;
    void
        *t;

    n = av[1];
    w = av[2];
    h = av[3];
    NumToDo( "Average smooth", Img->ImageType, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 ) {
            t = i ? (void *)0 : UndoImage.Data0;
            r = Average( Img->Data0, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = Average( Img->Data1, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = Average( Img->Data2, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=t;
            }
        }
    }
    return 0;
}


static int DoMedSmooth( int ac, long *av )
{
    int
        n, i, w, h, r;
    void
        *t;

    n = av[1];
    w = av[2];
    h = av[3];
    NumToDo( "Median smooth", Img->ImageType, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 ) {    
            t = i ? (void *)0 : UndoImage.Data0;
            r = Median( Img->Data0, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = Median( Img->Data1, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = Median( Img->Data2, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=t;
            }
        }
    }
    return 0;
}


static int DoGradSmooth( int ac, long *av )
{
    int
        i, n, r;
    void
        *t;

    n = av[1];
    NumToDo( "Gradient smooth", Img->ImageType, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 )  {
            t = i ? (void *)0 : UndoImage.Data0;
            r = GradSmooth( Img->Data0, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = GradSmooth( Img->Data1, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = GradSmooth( Img->Data2, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=t;
            }
        }
    }
    return 0;
}


static int DoRegSmooth( int ac, long *av )
{
    int
        i, n, r;
    void
        *t;

    n = av[1];
    NumToDo( "Region smooth", Img->ImageType, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 )  {
            t = i ? (void *)0 : UndoImage.Data0;
            r = EdgeSmooth( Img->Data0, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0 = t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = EdgeSmooth( Img->Data1, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1 = t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = EdgeSmooth( Img->Data2, t, Img->Width, Img->Height );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2 = t;
            }
        }
    }
    return 0;
}


static int DoMinSmooth( int ac, long *av )
{
    int
        n, w, h, i, r;
    void
        *t;

    n = av[1];
    w = av[2];
    h = av[3];
    NumToDo( "Minimum smooth", Img->ImageType, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 )  {
            t = i ? (void *)0 : UndoImage.Data0;
            r = MinSmooth( Img->Data0, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = MinSmooth( Img->Data1, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = MinSmooth( Img->Data2, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=t;
            }
        }
    }
    return 0;
}

static int DoMaxSmooth( int ac, long *av )
{
    int
        n, w, h, i, r;
    void
        *t;

    n = av[1];
    w = av[2];
    h = av[3];
    NumToDo( "Maximum smooth", Img->ImageType, Img, n*Img->Height );
        
    for( i = 0; i < n; i++ ) {
        if( Img->Enable0 )  {
            t = i ? (void *)0 : UndoImage.Data0;
            r = MaxSmooth( Img->Data0, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=t;
            }
        }
        if( Img->Enable1 ) {
            t = i ? (void *)0 : UndoImage.Data1;
            r = MaxSmooth( Img->Data1, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=t;
            }
        }
        if( Img->Enable2 ) {
            t = i ? (void *)0 : UndoImage.Data2;
            r = MaxSmooth( Img->Data2, t, Img->Width, Img->Height, w, h );
            if( r < 0 ) return -1;
            if( !i && UndoEnabled ) {
                t=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=t;
            }
        }
    }
    return 0;
}

/* Returns the Gaussian density function of x, assuming that the mean is 0 */
float Gauss( float x, float dev )
{
    return exp( -x*x/(2*dev*dev) ) / dev;
}


static int DoBlur( int ac, long *av )
{
    float
        *FX, *TX,
        VX, VY,
        Val, Sum,
        t, dev;
    static float
        r = 0.0;
    static int
        kw, ISum,
        *Kern = 0;
    int
        *kk,
        w, ww, i, j, n,
        x, y, v;
    void
        *u;

    t = atof( (char *)av[1] );
    if( t < 0.5 )       t = 0.5;
    if( t > 7.4999 )    t = 7.4999;

    if( r != t ) {
        if( Kern )      nfree( Kern );
        Kern = 0;
        r = t;
        /* Establish std. dev as r / 2.5 */
        dev = r / 2.5;

        /* Integer radius */
        n = r + 0.5;

        /* w is ultimate width of filter kernel */
        w = kw = 2*n+1;

        /* ww is the width of the intermediate sample */
        ww = 2*w + 1;

        /* Allocate sample array */
        FX = nalloc( ww*ww*sizeof(float) );
        if( !FX )       return -1;

        /* Sample the Gaussian density function */
        TX = FX;
        Sum = 0.0;
        for( i = -w; i <= w; i++ ) {
            VX = i / 2.0;
            for( j = -w; j <= w; j++ ) {
                VY = j / 2.0;
                *TX = Gauss( sqrtf( VX*VX + VY*VY ), dev );
                Sum += *TX++;
            }
        }

        /* Put into a kernel */
        Kern = nalloc( kw*kw*sizeof(int) );
        if( !Kern )     return -1;

        ISum = 0;
        kk = Kern;
        for( i = -n; i <= n; i++ ) {
            y = 2*i + ww/2;
            for( j = -n; j <= n; j++ ) {
                x = 2*j + ww/2;
                Val  = FX[ww*(y-1)+x-1] + FX[ww*(y-1)+x+0] + FX[ww*(y-1)+x+1];
                Val += FX[ww*(y+0)+x-1] + FX[ww*(y+0)+x+0] + FX[ww*(y+0)+x+1];
                Val += FX[ww*(y+1)+x-1] + FX[ww*(y+1)+x+0] + FX[ww*(y+1)+x+1];
                v = 1000.0*(Val / (Sum*2.2)) + 0.5;
                *kk++ = v;
                ISum += v;
            }
        }

        nfree( FX );
    }

    NumToDo( "Blur", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    if( Img->Enable0 )  {
        n=Convolve(Img->Data0,UndoImage.Data0,Img->Width,Img->Height,
                        Kern,kw,kw,0,ISum);
        if( n < 0 )     return -1;
        if( UndoEnabled ) {
            u=Img->Data0; Img->Data0=UndoImage.Data0; UndoImage.Data0=u;
        }
    }
    if( Img->Enable1 ) {
        n=Convolve(Img->Data1,UndoImage.Data1,Img->Width,Img->Height,
                        Kern,kw,kw,0,ISum);
        if( n < 0 )     return -1;
        if( UndoEnabled ) {
            u=Img->Data1; Img->Data1=UndoImage.Data1; UndoImage.Data1=u;
        }
    }
    if( Img->Enable2 ) {
        n=Convolve(Img->Data2,UndoImage.Data2,Img->Width,Img->Height,
                        Kern,kw,kw,0,ISum);
        if( n < 0 )     return -1;
        if( UndoEnabled ) {
            u=Img->Data2; Img->Data2=UndoImage.Data2; UndoImage.Data2=u;
        }
    }
    return 0;
}


static int DoSharpen( int ac, long *av )
{
    static int
        Sharpen[] = {
            -1, -1, -1,
            -1, -1, -1,
            -1, -1, -1,
        };
    int
        n, r;
    void
        *t;

    n = av[1];
    Sharpen[4] = 8 + n;
    NumToDo( "Sharpen", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    if( Img->Enable0 ) {
        r = Convolve( Img->Data0, UndoImage.Data0, Img->Width, Img->Height,
                                Sharpen, 3, 3, 0, n );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r = Convolve( Img->Data1, UndoImage.Data1, Img->Width, Img->Height,
                                Sharpen, 3, 3, 0, n );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r = Convolve( Img->Data2, UndoImage.Data2, Img->Width, Img->Height,
                                Sharpen, 3, 3, 0, n );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoExpand( int ac, long *av )
{
    int
        NewWidth, NewHeight,
        w, h;
    void
        *Dest;

    w = av[1];
    h = av[2];
    if( (w <= 0) || (h <= 0) )  return 0;

    NumToDo( "Expand", Img->ImageType, Img, Img->Height );
    NewWidth = Img->Width * w;
    NewHeight = Img->Height * h;

    /* Save old image for undo... */
    UndoEnabled = CopyUndo();

    Dest = CreateChannel( NewWidth, NewHeight );
    if( !Dest ) return -1;
    if( !Expand(        Img->Data0, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
    {
        DestroyChannel( Dest );
        return -1;
    }
    if( !UndoEnabled )  DestroyChannel( Img->Data0 );
    Img->Data0 = Dest;

    if( IS_TRUE(Img->ImageType) ) {
        Dest = CreateChannel( NewWidth, NewHeight );
        if( !Dest )     goto Error;
        if( !Expand(    Img->Data1, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
        {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data1 );
        Img->Data1 = Dest;

        Dest = CreateChannel( NewWidth, NewHeight );
        if( !Dest ) {
            /* TBD: Is this the right error handling? */
            Img->ImageType = IMG_MONO;
            DestroyChannel( Img->Data1 );
            DestroyChannel( Img->Data2 );
            Img->Data1 = Img->Data2 = 0;
            return -1;
        }
        if( !Expand(    Img->Data2, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
        {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data2 );
        Img->Data2 = Dest;
    }
    Img->Width = NewWidth;      Img->Height = NewHeight;
    UpdateImage( Img );
    return 0;

Error :
    /* TBD: Is this the right error handling? */
    Img->Width = NewWidth;      Img->Height = NewHeight;
    Img->ImageType = IMG_MONO;
    DestroyChannel( Img->Data1 );
    DestroyChannel( Img->Data2 );
    Img->Data1 = Img->Data2 = 0;
    UpdateImage( Img );
    return -1;
}


static int DoShrink( int ac, long *av )
{
    int
        NewWidth, NewHeight,
        w, h;
    void
        *Dest;

    w = av[1];
    h = av[2];
    if( (w <= 0) || (h <= 0) )  return 0;

    NewWidth = Img->Width / w;
    NewHeight = Img->Height / h;
    NumToDo( "Shrink", Img->ImageType, Img, NewHeight );

    /* Save old image for undo... */
    UndoEnabled = CopyUndo();

    Dest = CreateChannel( NewWidth, NewHeight );
    if( !Dest ) return -1;
    if( !Shrink(        Img->Data0, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
    {
        DestroyChannel( Dest );
        return -1;
    }
    if( !UndoEnabled )  DestroyChannel( Img->Data0 );
    Img->Data0 = Dest;

    if( IS_TRUE(Img->ImageType) ) {
        Dest = CreateChannel( NewWidth, NewHeight );
        if( !Dest )     goto Error;
        if( !Shrink(    Img->Data1, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
        {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data1 );
        Img->Data1 = Dest;

        Dest = CreateChannel( NewWidth, NewHeight );
        if( !Dest )     goto Error;
        if( !Shrink(    Img->Data2, Img->Width, Img->Height,
                        Dest, NewWidth, NewHeight,
                        w, h ) )
        {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data2 );
        Img->Data2 = Dest;
    }
    Img->Width = NewWidth;      Img->Height = NewHeight;
    UpdateImage( Img );
    return 0;

Error :
    /* TBD: Is this the right error handling? */
    Img->Width = NewWidth;      Img->Height = NewHeight;
    Img->ImageType = IMG_MONO;
    DestroyChannel( Img->Data1 );
    DestroyChannel( Img->Data2 );
    Img->Data1 = Img->Data2 = 0;
    UpdateImage( Img );
    return -1;
}


static int DoCrop( int ac, long *av )
{
    int
        x, y, w, h;
    void
        *Dest;

    x = av[1];
    y = av[2];
    w = av[3];
    h = av[4];

    /* Error checking */
    if( x < 0 ) x = 0;
    if( y < 0 ) y = 0;
    if( (x + w) > Img->Width )  w = Img->Width - x;
    if( (y + h) > Img->Height ) h = Img->Height - y;
    if( (w <= 0) || (h <= 0) )  return 0;

    NumToDo( "Crop", Img->ImageType, Img, h );

    /* Save old image for undo... */
    UndoEnabled = CopyUndo();

    if( Img->ImageType == IMG_BILEVEL ) {
        Dest = CreateChannel( (w+7)/8, h );
        if( !Dest )     return -1;
        if( !BilevCrop( Img->Data0, Img->Width, Img->Height,
                                x, y, Dest, w, h ) )
        {
            DestroyChannel( Dest );
            return -1;
        }
    }
    else {
        Dest = CreateChannel( w, h );
        if( !Dest )     return -1;
        if( !Crop( Img->Data0, Img->Width, Img->Height, x, y, Dest, w, h ) ) {
            DestroyChannel( Dest );
            return -1;
        }
    }
    if( !UndoEnabled )  DestroyChannel( Img->Data0 );
    Img->Data0 = Dest;

    if( IS_TRUE(Img->ImageType) ) {
        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !Crop( Img->Data1, Img->Width, Img->Height, x,y, Dest, w,h ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data1 );
        Img->Data1 = Dest;

        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !Crop( Img->Data2, Img->Width, Img->Height, x,y, Dest, w,h ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data2 );
        Img->Data2 = Dest;
    }
    Img->Width = w;     Img->Height = h;
    UpdateImage( Img );
    return 0;

Error :
    /* TBD: Is this the right error handling? */
    Img->ImageType = IMG_MONO;
    DestroyChannel( Img->Data1 );
    DestroyChannel( Img->Data2 );
    Img->Data1 = Img->Data2 = 0;
    Img->Width = w;     Img->Height = h;
    UpdateImage( Img );
    return -1;
}


static int DoScale( int ac, long *av )
{
    int
        w, h;
    void
        *Dest;

    w = av[1];
    h = av[2];
    if( (w <= 0) || (h <= 0) )  return 0;

    NumToDo( "Scale", Img->ImageType, Img, h );

    /* Save old image for undo... */
    UndoEnabled = CopyUndo();

    Dest = CreateChannel( w, h );
    if( !Dest ) return -1;
    if( !Scale( Img->Data0, Img->Width, Img->Height, Dest, w, h ) ) {
        DestroyChannel( Dest );
        return -1;
    }
    if( !UndoEnabled )  DestroyChannel( Img->Data0 );
    Img->Data0 = Dest;

    if( IS_TRUE(Img->ImageType) ) {
        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !Scale( Img->Data1, Img->Width, Img->Height, Dest, w,h ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data1 );
        Img->Data1 = Dest;

        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !Scale( Img->Data2, Img->Width, Img->Height, Dest, w,h ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data2 );
        Img->Data2 = Dest;
    }
    Img->Width = w;     Img->Height = h;
    UpdateImage( Img );
    return 0;

Error :
    /* TBD: Is this the right error handling? */
    Img->Width = w;     Img->Height = h;
    Img->ImageType = IMG_MONO;
    DestroyChannel( Img->Data1 );
    DestroyChannel( Img->Data2 );
    Img->Data1 = Img->Data2 = 0;
    UpdateImage( Img );
    return -1;
}


static int DoXform( int ac, long *av )
{
    void
        *Dest;
    int
        w, h;
    float
        Mat[6];

    w = atoi((char *)av[1]);
    h = atoi((char *)av[2]);
    if( (w <= 0) || (h <= 0) )  return 0;

    Mat[0] = atof((char *)av[3]);
    Mat[1] = atof((char *)av[4]);
    Mat[2] = atof((char *)av[5]);
    Mat[3] = atof((char *)av[6]);
    Mat[4] = atof((char *)av[7]);
    Mat[5] = atof((char *)av[8]);

    NumToDo( "Transform", Img->ImageType, Img, h );

    /* Save old image for undo... */
    UndoEnabled = CopyUndo();

    Dest = CreateChannel( w, h );
    if( !Dest ) return -1;
    if( !XForm( Img->Data0, Img->Width, Img->Height, Dest, w, h, Mat ) ) {
        DestroyChannel( Dest );
        return -1;
    }
    if( !UndoEnabled )  DestroyChannel( Img->Data0 );
    Img->Data0 = Dest;

    if( IS_TRUE(Img->ImageType) ) {
        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !XForm( Img->Data1, Img->Width, Img->Height, Dest, w,h, Mat ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data1 );
        Img->Data1 = Dest;

        Dest = CreateChannel( w, h );
        if( !Dest )     goto Error;
        if( !XForm( Img->Data2, Img->Width, Img->Height, Dest, w,h, Mat ) ) {
            DestroyChannel( Dest );
            goto Error;
        }
        if( !UndoEnabled )      DestroyChannel( Img->Data2 );
        Img->Data2 = Dest;
    }
    Img->Width = w;     Img->Height = h;
    UpdateImage( Img );
    return 0;

Error :
    /* TBD: Is this the right error handling? */
    Img->Width = w;     Img->Height = h;
    Img->ImageType = IMG_MONO;
    DestroyChannel( Img->Data1 );
    DestroyChannel( Img->Data2 );
    Img->Data1 = Img->Data2 = 0;
    UpdateImage( Img );
    return -1;
}


static int DoAspect( int ac, long *av )
{
    Img->XDPI = av[1];
    Img->YDPI = av[2];
    return 0;
}


static int DoEdges( int ac, long *av )
{
    int
        r;
    void
        *t;

    NumToDo( "Edge detect", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }


    if( Img->Enable0 ) {
        r = EdgeDetect( Img->Data0, UndoImage.Data0,
                        Img->Width, Img->Height, av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r = EdgeDetect( Img->Data1, UndoImage.Data1,
                        Img->Width, Img->Height, av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r = EdgeDetect( Img->Data2, UndoImage.Data2,
                        Img->Width, Img->Height, av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoInvert( int ac, long *av )
{
    int
        i, j, w,
        r, g, b;
    unsigned char
        *Data0, *Data1, *Data2;

    if( Img->ImageType != IMG_CMAP ) {
        UndoEnabled = OpenUndo();
        if( UndoEnabled ) {
            SaveUndo( 0, 0, Img->Width, Img->Height );
        }
    }

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        NumToDo( "Invert", IMG_MONO, Img, Img->Height );
        w = (Img->Width+7)/8;
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            if( !Data0 )        return -1;
            for( j = 0; j < w; j++ ) {
                Data0[j] = ~Data0[j];
            }
            PutRow( Img->Data0, i );
        }
        break;
    case IMG_CMAP :
        for( i = 0; i < Img->CmapSize; i++ ) {
            r = Img->ColorMap[3*i];
            g = Img->ColorMap[3*i+1];
            b = Img->ColorMap[3*i+2];
            Img->ColorMap[3*i] = 255 - r;
            Img->ColorMap[3*i+1] = 255 - g;
            Img->ColorMap[3*i+2] = 255 - b;
        }
        break;
    case IMG_MONO :
    case IMG_RGB :
        NumToDo( "Invert", IMG_MONO, Img, Img->Height );
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            if( Img->Enable0 ) {
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data0[j] = 255 - Data0[j];
                }
                PutRow( Img->Data0, i );
            }
            if( Img->Enable1 ) {
                Data1 = GetRow( Img->Data1, i );
                if( !Data1 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data1[j] = 255 - Data1[j];
                }
                PutRow( Img->Data1, i );
            }
            if( Img->Enable2 ) {
                Data2 = GetRow( Img->Data2, i );
                if( !Data2 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data2[j] = 255 - Data2[j];
                }
                PutRow( Img->Data2, i );
            }
        }
        break;
    }
    return 0;
}


static int DoStrip( int ac, long *av )
{
    int
        n, i, j;
    unsigned char
        *Data0, *Data1, *Data2;

    n = ~((1 << av[1]) - 1);
    switch( Img->ImageType ) {
    case IMG_CMAP :
        for( i = 0; i < Img->CmapSize; i++ ) {
            Img->ColorMap[3*i] &= n;
            Img->ColorMap[3*i+1] &= n;
            Img->ColorMap[3*i+2] &= n;
        }
        break;
    case IMG_MONO :
    case IMG_RGB :
        NumToDo( "Strip", IMG_MONO, Img, Img->Height );
        UndoEnabled = OpenUndo();
        if( UndoEnabled ) {
            SaveUndo( 0, 0, Img->Width, Img->Height );
        }

        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            if( Img->Enable0 ) {
                Data0 = GetRow( Img->Data0, i );
                if( !Data0 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data0[j] &= n;
                }
                PutRow( Img->Data0, i );
            }
            if( Img->Enable1 ) {
                Data1 = GetRow( Img->Data1, i );
                if( !Data1 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data1[j] &= n;
                }
                PutRow( Img->Data1, i );
            }
            if( Img->Enable2 ) {
                Data2 = GetRow( Img->Data2, i );
                if( !Data2 )    return -1;
                for( j = 0; j < Img->Width; j++ ) {
                    Data2[j] &= n;
                }
                PutRow( Img->Data2, i );
            }
        }
        break;
    }
    return 0;
}


static int DoCustom( int ac, long *av )
{
    static int
        Custom[7*7];
    int
        i, w, h, n, x, r;
    void
        *t;

    w = av[1];  h = av[2];      n = av[3];      x = av[4];
    if( (ac-5) != (w*h) ) {
        Error( "Wrong number of arguments for Custom", OK );
        return -1;
    }
    if( (w*h) > (7*7) ) {
        Error( "Custom filter too big", OK );
        return -1;
    }
    for( i = 0; i < (w*h); i++ ) {
        Custom[i] = av[5+i];
    }
    NumToDo( "Custom filter", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    if( Img->Enable0 ) {
        r = Convolve(Img->Data0, UndoImage.Data0, Img->Width, Img->Height,
                        Custom, w, h, n, x);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r = Convolve(Img->Data1, UndoImage.Data1, Img->Width, Img->Height,
                        Custom, w, h, n, x);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r = Convolve(Img->Data2, UndoImage.Data2, Img->Width, Img->Height,
                        Custom, w, h, n, x);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoRegGrow( int ac, long *av )
{
    int
        n;
    void
        *Dest;

    Dest = CreateChannel( Img->Width, Img->Height );
    if( !Dest ) return -1;

    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        SaveUndo( 0, 0, Img->Width, Img->Height );
    }

    n = av[1];
    NumToDo( "Region grow", Img->ImageType, Img, 2*Img->Height );
    if( Img->Enable0 ) {
        if( FloodSmooth( Img->Data0,Dest, Img->Width,Img->Height, n ) < 0 )
            goto ErrorRegGrow;
    }
    if( Img->Enable1 ) {
        if( FloodSmooth( Img->Data1,Dest, Img->Width,Img->Height, n ) < 0 )
            goto ErrorRegGrow;
    }
    if( Img->Enable2 ) {
        (void)FloodSmooth( Img->Data2,Dest, Img->Width,Img->Height, n );
    }

ErrorRegGrow:
    DestroyChannel( Dest );
    return 0;

}


static void BilevelRow( unsigned char *Src, unsigned char *Dst,
                int W, int Op, int n )
{
    int
        i;

    switch( Op ) {
    case 1 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] < n;
        }
        break;
    case 2 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] <= n;
        }
        break;
    case 3 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] == n;
        }
        break;
    case 4 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] != n;
        }
        break;
    case 5 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] >= n;
        }
        break;
    case 6 :
        for( i = 0; i < W; i++ ) {
            Src[i] = Src[i] > n;
        }
        break;
    }
    IBits0( Src, Dst, W );
}


static int DoCvtBilevel( int ac, long *av )
{
    char
        *s;
    int
        i, j, n, w, r, g, b;
    void
        *Dest;
    unsigned char
        *Dst, *Row,
        *Data0, *Data1, *Data2;

    Row = nalloc( Img->Width );
    if( !Row )  return -1;

    Dest = CreateChannel( (Img->Width+7)/8, Img->Height );
    if( !Dest ) goto Err;

    s = (char *)av[1];
    if( strcmp( s, "<" ) == 0 )         w = 1;
    else if( strcmp( s, "<=" ) == 0 )   w = 2;
    else if( strcmp( s, "=" ) == 0 )    w = 3;
    else if( strcmp( s, "<>" ) == 0 )   w = 4;
    else if( strcmp( s, ">=" ) == 0 )   w = 5;
    else if( strcmp( s, ">" ) == 0 )    w = 6;
    else {
        sprintf( ErrBuf, "Unknown comparison: %s", s );
        Error( ErrBuf, OK );
        goto Err;
    }

    n = atoi( (char *)av[2] );
    NumToDo( "Convert to bilevel", IMG_MONO, Img,
                (Img->ImageType == IMG_MONO)?Img->Height:2*Img->Height );

    UndoEnabled = CopyUndo();

    switch( Img->ImageType ) {
    case IMG_RGB :
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            Data1 = GetRow( Img->Data1, i );
            Data2 = GetRow( Img->Data2, i );
            Dst = GetRow( Dest, i );
            if( !Data0 || !Data1 || !Data2 || !Dst )    goto Err;
            for( j = 0; j < Img->Width; j++ ) {
                r = Data0[j];
                g = Data1[j];
                b = Data2[j];
                Row[j] = RGB_TO_I(r,g,b);
            }
            BilevelRow( Row, Dst, Img->Width, w, n );
            PutRow( Dest, i );
        }
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
            DestroyChannel( Img->Data1 );
            DestroyChannel( Img->Data2 );
        }
        Img->Data1 = Img->Data2 = 0;
        break;

    case IMG_CMAP :
        for( i = 0; i < Img->CmapSize; i++ ) {
            r = Img->ColorMap[3*i];
            g = Img->ColorMap[3*i+1];
            b = Img->ColorMap[3*i+2];
            Intens[i] = RGB_TO_I(r,g,b);
        }
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    goto Err;
            Data0 = GetRow( Img->Data0, i );
            Dst = GetRow( Dest, i );
            if( !Data0 || !Dst )                goto Err;
            for( j = 0; j < Img->Width; j++ ) {
                Row[j] = Intens[Data0[j]];
            }
            BilevelRow( Row, Dst, Img->Width, w, n );
            PutRow( Dest, i );
        }
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
            nfree( Img->ColorMap );
        }
        break;

    case IMG_MONO :
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    goto Err;
            Dst = GetRow( Dest, i );
            Data0 = GetRow( Img->Data0, i );
            if( !Dst || !Data0 )        break;
            BilevelRow( Data0, Dst, Img->Width, w, n );
            PutRow( Dest, i );
        }
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
        }
        break;
    }

    Img->ColorMap = nalloc( 6 );
    if( !Img->ColorMap )        return -1;

    Img->ColorMap[0] = Img->ColorMap[1] = Img->ColorMap[2] = 0;
    Img->ColorMap[3] = Img->ColorMap[4] = Img->ColorMap[5] = 255;
    Img->CmapSize = 2;
    Img->ImageType = IMG_BILEVEL;
    Img->Data0 = Dest;

    nfree( Row );
    UpdateImage( Img );

    return 0;

Err :
    if( Row )   nfree( Row );
    if( Dest )  DestroyChannel( Dest );
    return -1;
}
                        

static int DoCvtGrey( int ac, long *av )
{
    int
        i, j, r, g, b;
    void
        *Dest;
    unsigned char
        *Dst,
        *Data0, *Data1, *Data2;

    NumToDo( "Convert to grey", IMG_MONO, Img, Img->Height );

    UndoEnabled = CopyUndo();

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        Dest = CreateChannel( Img->Width, Img->Height );
        if( !Dest )     return -1;
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            Dst = GetRow( Dest, i );
            if( !Data0 || !Dst )        return -1;
            for( j = 0; j < Img->Width; j++ ) {
                if( GETBIT(Data0,j) ) {
                    Dst[j] = 255;
                }
                else {
                    Dst[j] = 0;
                }
            }
            PutRow( Dest, j );
        }
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
            nfree( Img->ColorMap );
        }
        Img->Data0 = Dest;
        Img->ColorMap = 0;
        Img->ImageType = IMG_MONO;
        break;

    case IMG_CMAP :
        if( UndoEnabled ) {
            Dest = CreateChannel( Img->Width, Img->Height );
            if( !Dest ) return -1;
        }
        else {
            Dest = Img->Data0;
        }

        for( i = 0; i < Img->CmapSize; i++ ) {
            r = Img->ColorMap[3*i];
            g = Img->ColorMap[3*i+1];
            b = Img->ColorMap[3*i+2];
            Intens[i] = RGB_TO_I(r,g,b);
        }
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            Dst = GetRow( Dest, i );
            if( !Data0 || !Dst )                return -1;
            for( j = 0; j < Img->Width; j++ ) {
                Dst[j] = Intens[Data0[j]];
            }
            PutRow( Dest, i );
        }
        if( !UndoEnabled && Img->CmapSize ) {
            nfree( Img->ColorMap );
        }
        Img->ImageType = IMG_MONO;
        Img->Data0 = Dest;
        Img->ColorMap = 0;
        Img->CmapSize = 0;
        break;

    case IMG_RGB :
        if( UndoEnabled ) {
            Dest = CreateChannel( Img->Width, Img->Height );
            if( !Dest ) return -1;
        }
        else {
            Dest = Img->Data0;
        }

        Img->ImageType = IMG_MONO;
        Img->CmapSize = 0;
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            Data1 = GetRow( Img->Data1, i );
            Data2 = GetRow( Img->Data2, i );
            Dst = GetRow( Dest, i );
            if( !Data0 || !Data1 || !Data2 || !Dst )    return -1;
            for( j = 0; j < Img->Width; j++ ) {
                r = Data0[j];
                g = Data1[j];
                b = Data2[j];
                Dst[j] = RGB_TO_I(r,g,b);
            }
            PutRow( Dest, i );
        }

        Img->Data0 = Dest;
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data1 );
            DestroyChannel( Img->Data2 );
        }
        Img->Data1 = Img->Data2 = 0;
        break;
    }
    UpdateImage( Img );
    return 0;
}


static int DoCvtTrue( int ac, long *av )
{
    int
        i, j, c,
        r, g, b;
    void
        *Dest;
    unsigned char
        *Dst,
        *Data0, *Data1, *Data2;

    NumToDo( "Convert to true", IMG_MONO, Img, Img->Height );

    UndoEnabled = CopyUndo();

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        Dest = CreateChannel( Img->Width, Img->Height );
        Img->Data1 = CreateChannel( Img->Width, Img->Height );
        Img->Data2 = CreateChannel( Img->Width, Img->Height );
        if( !Dest | !Img->Data1 || !Img->Data2 ) {
            if( Dest )          DestroyChannel( Dest );
            if( Img->Data1 )    DestroyChannel( Img->Data1 );
            if( Img->Data2 )    DestroyChannel( Img->Data2 );
            return -1;
        }
        Img->Enable0 = Img->Enable1 = Img->Enable2 = 1;
        Img->ImageType = IMG_RGB;
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Dst = GetRow( Dest, i );
            Data0 = GetRow( Img->Data0, i );
            Data1 = GetRow( Img->Data1, i );
            Data2 = GetRow( Img->Data2, i );
            if( !Dst || !Data0 || !Data1 || !Data2 )    return -1;
            for( j = 0; j < Img->Width; j++ ) {
                c = GETBIT(Data0,j);
                r = Img->ColorMap[3*c];
                g = Img->ColorMap[3*c+1];
                b = Img->ColorMap[3*c+2];
                Dst[j] = r;
                Data1[j] = g;
                Data2[j] = b;
            }
            PutRow( Dest, i );
            PutRow( Img->Data1, i );
            PutRow( Img->Data2, i );
        }
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
            nfree( Img->ColorMap );
        }
        Img->Data0 = Dest;
        Img->ColorMap = 0;
        Img->CmapSize = 0;
        break;

    case IMG_MONO :
        Img->ColorMap = nalloc( 3*256 );
        if( !Img->ColorMap )    return -1;
        Img->CmapSize = 256;
        for( i = 0; i < 256; i++ ) {
            Img->ColorMap[3*i] = i;
            Img->ColorMap[3*i+1] = i;
            Img->ColorMap[3*i+2] = i;
        }
        /* FALLTHROUGH */
    case IMG_CMAP :
        if( UndoEnabled ) {
            Dest = CreateChannel( Img->Width, Img->Height );
        }
        else {
            Dest = Img->Data0;
        }
        Img->Data1 = CreateChannel( Img->Width, Img->Height );
        Img->Data2 = CreateChannel( Img->Width, Img->Height );
        if( !Dest || !Img->Data1 || !Img->Data2 ) {
            if( Dest != Img->Data0 ) DestroyChannel( Dest );
            if( Img->Data1 )    DestroyChannel( Img->Data1 );
            if( Img->Data2 )    DestroyChannel( Img->Data2 );
            return -1;
        }
        Img->Enable0 = Img->Enable1 = Img->Enable2 = 1;
        Img->ImageType = IMG_RGB;
        for( i = 0; i < Img->Height; i++ ) {
            if( !RowDone() )    return -1;
            Data0 = GetRow( Img->Data0, i );
            Data1 = GetRow( Img->Data1, i );
            Data2 = GetRow( Img->Data2, i );
            Dst = GetRow( Dest, i );
            if( !Dst || !Data0 || !Data1 || !Data2 )    return -1;
            for( j = 0; j < Img->Width; j++ ) {
                c = Data0[j];
                r = Img->ColorMap[3*c];
                g = Img->ColorMap[3*c+1];
                b = Img->ColorMap[3*c+2];
                Dst[j] = r;
                Data1[j] = g;
                Data2[j] = b;
            }
            PutRow( Dest, i );
            PutRow( Img->Data1, i );
            PutRow( Img->Data2, i );
        }
        if( !UndoEnabled ) {
            nfree( Img->ColorMap );
        }
        Img->Data0 = Dest;
        Img->ColorMap = 0;
        Img->CmapSize = 0;
        break;
    }
    UpdateImage( Img );
    return 0;
}


static int DoCvtIndexed( int ac, long *av )
{
    int
        i, n;
    void
        *Dest,
        *Cut;
    unsigned char
        *Data,
        *Dst,
        *CutCmap;
    static char
        Doing0[] = "Counting colors",
        Doing1[] = "Reducing colors",
        Doing2[] = "Remapping image";

    UndoEnabled = CopyUndo();

    n = av[1];
    CutCmap = nalloc( 3 * n );
    if( !CutCmap )      return -1;

    switch( Img->ImageType ) {
    case IMG_BILEVEL :
        Dest = CreateChannel( Img->Width, Img->Height );
        if( !Dest )     return -1;

        NumToDo( "Convert to Indexed", Img->ImageType, Img, Img->Height );
        for( i = 0; i < Img->Height; i++ ) {
            Dst = GetRow( Dest, i );
            Data = GetRow( Img->Data0, i );
            if( !Dst || !Data ) return -1;
            Bits0( Data, Dst, Img->Width );
            RowDone();
            PutRow( Dest, i );
        }
        Img->Data0 = Dest;
        memset( CutCmap, 0, 3*n );
        memcpy( CutCmap, Img->ColorMap, 3*Img->CmapSize );
        if( !UndoEnabled ) {
            DestroyChannel( Img->Data0 );
            nfree( Img->ColorMap );
        }
        Img->ColorMap = CutCmap;
        Img->CmapSize = n;
        Img->ImageType = IMG_CMAP;
        AllDone();
        break;

    case IMG_MONO :
        Img->ColorMap = nalloc( 3*256 );
        if( !Img->ColorMap )    return -1;
        Img->CmapSize = 256;
        for( i = 0; i < 256; i++ ) {
            Img->ColorMap[3*i] = i;
            Img->ColorMap[3*i+1] = i;
            Img->ColorMap[3*i+2] = i;
        }
        Img->ImageType = IMG_CMAP;
        /* FALLTHROUGH */
    case IMG_CMAP :
        if( UndoEnabled ) {
            Dest = CreateChannel( Img->Width, Img->Height );
            if( !Dest ) return -1;
        }
        else {
            Dest = 0;
        }
        if( n > Img->CmapSize ) {
            memset( CutCmap, 0, 3*n );
            memcpy( CutCmap, Img->ColorMap, 3*Img->CmapSize );
            if( !UndoEnabled ) {
                nfree( Img->ColorMap );
            }
            Img->ColorMap = CutCmap;
            Img->CmapSize = n;
            break;
        }

        NumToDo( Doing0, Img->ImageType, Img, Img->Height );
        Cut = InitCutCmap( Img->Data0, Img->Width, Img->Height,
                        Img->ColorMap, Img->CmapSize );
        AllDone();
        if( !Cut )      return -1;

        NumToDo( Doing1, Img->ImageType, Img, n );
        if( !MedianCut( Cut, CutCmap, &n ) ) {
            AllDone();
            return -1;
        }
        AllDone();

        NumToDo( Doing2, Img->ImageType, Img, Img->Height );
        (void)MapCutCmap(       Img->Data0, Dest, Img->Width, Img->Height,
                                Img->ColorMap, Img->CmapSize,
                                CutCmap, n );
        AllDone();

        if( UndoEnabled ) {
            Img->Data0 = Dest;
        }
        else {
            nfree( Img->ColorMap );
        }
        Img->ColorMap = CutCmap;
        Img->CmapSize = n;
        break;

    case IMG_RGB :
        if( UndoEnabled ) {
            Dest = CreateChannel( Img->Width, Img->Height );
            if( !Dest ) return -1;
        }
        else {
            Dest = 0;
        }

        NumToDo( Doing0, IMG_MONO, Img, Img->Height );
        Cut = InitCutTrue(      Img->Data0, Img->Data1, Img->Data2,
                                Img->Width, Img->Height );
        AllDone();
        if( !Cut )      return -1;

        NumToDo( Doing1, IMG_MONO, Img, n );
        if( !MedianCut( Cut, CutCmap, &n) ) {
            AllDone();
            return -1;
        }
        AllDone();

        NumToDo( Doing2, IMG_MONO, Img, Img->Height );
        (void)MapCutTrue(       Img->Data0, Img->Data1, Img->Data2, Dest,
                                Img->Width, Img->Height,
                                CutCmap, n );
        AllDone();

        if( UndoEnabled ) {
            Img->Data0 = Dest;
        }
        else {
            DestroyChannel( Img->Data1 );
            DestroyChannel( Img->Data2 );
        }
        Img->ColorMap = CutCmap;
        Img->CmapSize = n;
        Img->Data1 = Img->Data2 = 0;
        Img->ImageType = IMG_CMAP;
        break;
    }
    UpdateImage( Img );
    return 0;
}


static int DoThin( int ac, long *av )
{
    int
        i, n, r;
    void
        *t;

    if( Img->BGType == BG_NONE ) {
        Error( "Must have background to thin", "OK" );
        return -1;
    }

    if( CalcBackground() < 0 )  return -1;

    n = av[1];
    NumToDo( "Thin", IMG_MONO, Img, n*Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    for( i = 0; i < n; i++ ) {
        t = i ? (void *)0 : UndoImage.Data0;
        if( Img->ImageType == IMG_BILEVEL ) {
            r = BilevThin( Img->Data0, t,
                        Img->Width, Img->Height, Img->Background );
        }
        else {
            r = Thinner( Img->Data0, t,
                        Img->Width, Img->Height, Img->Background );
        }
        if( r < 0 )     return -1;
        if( !i && UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    return 0;
}


static int DoRemoveIsolated( int ac, long *av )
{
    int
        r;
    void
        *t;

    NumToDo( "Remove isolated", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    if( Img->Enable0 ) {
        if( Img->ImageType == IMG_BILEVEL ) {
            r=BilevIsolated(Img->Data0,UndoImage.Data0,Img->Width,Img->Height);
        }
        else {
            r = RemoveIsolated( Img->Data0, UndoImage.Data0,
                        Img->Width, Img->Height );
        }
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r=RemoveIsolated(Img->Data1,UndoImage.Data1,Img->Width,Img->Height);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r=RemoveIsolated(Img->Data2,UndoImage.Data2,Img->Width,Img->Height);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoBackground( int ac, long *av )
{
    char
        *s, *t;

    s = (char *)av[1];
    if( stricmp( s, "brightest" ) == 0 ) {
        Img->BGType = BG_BRIGHTEST;
    }
    else if( stricmp( s, "darkest" ) == 0 ) {
        Img->BGType = BG_DARKEST;
    }
    else if( stricmp( s, "most" ) == 0 ) {
        Img->BGType = BG_MOST;
    }
    else if( stricmp( s, "none" ) == 0 ) {
        Img->BGType = BG_NONE;
    }
    else {
        Img->BGType = BG_CUSTOM;
        t = strchr( s, ',' );
        if( t ) {
            *t = 0;
            Img->Background = atoi( s );
            s = t + 1;
            t = strchr( s, ',' );
            if( t ) {
                *t = 0;
                Img->Background1 = atoi( s );
                Img->Background2 = atoi( t + 1 );
            }
            else {
                Img->Background1 = atoi( s );
            }
        }
        else {
            Img->Background = atoi( s );
        }
    }
    return 0;
}

static int DoEnable( int ac, long *av )
{
    Img->Enable0 = !!av[1];
    Img->Enable1 = !!av[2];
    Img->Enable2 = !!av[3];
    return 0;
}


static int DoContrast( int ac, long *av )
{
    int
        r;
    void
        *t;

    NumToDo( "Contrast", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    if( Img->Enable0 ) {
        r=Contrast(Img->Data0,UndoImage.Data0,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r=Contrast(Img->Data1,UndoImage.Data1,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r=Contrast(Img->Data2,UndoImage.Data2,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}

static int DoBrightness( int ac, long *av )
{
    int
        r;
    void
        *t;

    NumToDo( "Brightness", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    if( Img->Enable0 ) {
        r=Brightness(Img->Data0,UndoImage.Data0,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r=Brightness(Img->Data1,UndoImage.Data1,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r=Brightness(Img->Data2,UndoImage.Data2,Img->Width,Img->Height,av[1]);
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoGamma( int ac, long *av )
{
    int
        r;
    void
        *t;

    NumToDo( "Gamma correct", Img->ImageType, Img, Img->Height );
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        UndoLeft = UndoTop = 0;
        UndoWidth = Img->Width;
        UndoHeight = Img->Height;
    }

    if( Img->Enable0 ) {
        r = Gamma( Img->Data0, UndoImage.Data0,
                        Img->Width, Img->Height, (char *)av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data0; Img->Data0 = UndoImage.Data0; UndoImage.Data0 = t;
        }
    }
    if( Img->Enable1 ) {
        r = Gamma( Img->Data1, UndoImage.Data1,
                        Img->Width, Img->Height, (char *)av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data1; Img->Data1 = UndoImage.Data1; UndoImage.Data1 = t;
        }
    }
    if( Img->Enable2 ) {
        r = Gamma( Img->Data2, UndoImage.Data2,
                        Img->Width, Img->Height, (char *)av[1] );
        if( r < 0 )     return -1;
        if( UndoEnabled ) {
            t = Img->Data2; Img->Data2 = UndoImage.Data2; UndoImage.Data2 = t;
        }
    }
    return 0;
}


static int DoGetRow( int ac, long *av )
{
    switch( av[1] ) {
    case 0 :
        CmdRes = (long)GetRow( Img->Data0, av[2] );
        CmdLength = 1;
        break;
    case 1 :
        CmdRes = (long)GetRow( Img->Data1, av[2] );
        CmdLength = 1;
        break;
    case 2 :
        CmdRes = (long)GetRow( Img->Data2, av[2] );
        CmdLength = 1;
        break;
    }
    return 0;
}

static int DoPutRow( int ac, long *av )
{
    switch( av[1] ) {
    case 0 :
        PutRow( Img->Data0, av[2] );
        break;
    case 1 :
        PutRow( Img->Data1, av[2] );
        break;
    case 2 :
        PutRow( Img->Data2, av[2] );
        break;
    }
    return 0;
}

static int DoPaintColor( int ac, long *av )
{
    switch( ac ) {
    case 2 :
        PaintColor0 = av[1];
        break;
    case 4 :
        PaintColor0 = av[1];
        PaintColor1 = av[2];
        PaintColor2 = av[3];
        break;
    default :
        break;
    }
    return 0;
}

static int DoBrush( int ac, long *av )
{
    PaintSize = av[1];
    return 0;
}

static int DoFloodDelta( int ac, long *av )
{
    PaintFloodDelta = av[1];
    return 0;
}

static int DoLine( int ac, long *av )
{
    int
        x, y, w, h,
        l, r, t;

    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        l = PaintSize / 2;      r = PaintSize - l - 1;
        x = av[1]; y = av[2]; w = av[3]; h = av[4];
        if( x > w ) { t = x; x = w; w = t; }
        if( y > h ) { t = y; y = h; h = t; }

        x -= l; y -= l; w += r; h += r;

        if( x < 0 )     x = 0;
        if( y < 0 )     y = 0;
        if( w >= Img->Width )   w = Img->Width - 1;
        if( h >= Img->Height )  h = Img->Height - 1;

        SaveUndo( x, y, w - x + 1, h - y + 1 );
    }
    FatLine( av[1], av[2], av[3], av[4] );
    return 0;
}

static int DoRect( int ac, long *av )
{
    UndoEnabled = OpenUndo();
    if( UndoEnabled ) {
        SaveUndo( av[1], av[2], av[3]-av[1]+1, av[4]-av[2]+1 );
    }
    DrawRect( av[1], av[2], av[3], av[4] );
    return 0;
}

static int DoFlood( int ac, long *av )
{
    DoArea( Img, av[1], av[2] );
    return 0;
}

static int DoDepthFromShade( int ac, long *av )
{
    int
        n;

    n = atoi( (char *)av[1] );
    NumToDo( "Shading to Depth", Img->ImageType, Img, (n+1)*Img->Height );
    return DepthFromShade( Img->Data0, Img->Width, Img->Height, n,
                atof( (char *)av[2] ), atof( (char *)av[3] ) );
}


/*** EOF command.c ***/
