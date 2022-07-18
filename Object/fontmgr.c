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
#include <ctype.h>
#include "globals.h"

static FILE *OpenFontFile( char *Mode )
{
    FILE
        *Res;
    static char
        FileName[256];
    int
        n;

    (void)strcpy( FileName, FontDir );
    n = strlen( FileName );
    if( n && (FileName[n-1] != ':') && (FileName[n-1] != '/') ) {
        (void)strcat( FileName, "/" );
    }
    (void)strcat( FileName, "PV_FontList" );

    Res = fopen( FileName, Mode );
    if( !Res ) {
        Error( "Can't open PV_FontList", "" );
    }
    return Res;
}


int ReadFontList( void )
{
    FILE
        *InFile;
    char
        *Name,
        *Path;
    static char
        Line[512];
    int
        c, Type, n;

    InFile = OpenFontFile( "r" );
    if( !InFile )       return 0;

    while( !feof( InFile ) ) {
        if( !fgets( Line, 511, InFile ) )       break;
        Line[511] = 0;
        n = strlen( Line );
        if( Line[n-1] == '\n' ) {
            Line[n-1] = 0;
        }
        else {
            do {
                c = getc( InFile );
            } while( (c != EOF) && (c != '\n') );
            if( c == EOF )      break;
        }

        if( strncmp( Line, "OFNT ", 5 ) == 0 ) {
            Type = DL_OFNT;
        }
        else if( strncmp( Line, "RNDR ", 5 ) == 0 ) {
            Type = DL_OUTLINE;
        }
        else if( strncmp( Line, "DNLD ", 5 ) == 0 ) {
            Type = DL_TYPE1;
        }
        else if( strncmp( Line, "RESI ", 5 ) == 0 ) {
            Type = DL_RESIDENT;
        }
        else {
            /* Bad line - ignore it */
            continue;
        }

        /* Get the name of the font... */
        Name = Line + 5;
        while( *Name && isspace(*Name) )        Name++;
        if( !*Name )    continue;

        /* Get to the path */
        Path = Name;
        while( *Path && !isspace( *Path ) )     Path++;
        if( !*Path )    continue;
        *Path++ = 0;
        while( *Path && isspace( *Path ) )      Path++;
        if( !*Path )    continue;

        /* Now manage it... */
        (void)ManageFont( Name, Path, Type, 0 );
    }
    fclose( InFile );
    return 1;
}

int WriteFontList( void )
{
    FILE
        *OutFile;
    ProjFont
        Curr;

    OutFile = OpenFontFile( "w" );
    if( !OutFile )      return 0;

    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        fprintf( OutFile, "%s %s\n", Curr->FontName - 5, Curr->FontPath );
    }
    fclose( OutFile );
    return 1;
}


ProjFont ManageFont( char *FontName, char *FontPath, int Type, int Flag )
{
    static char
        *Types[4] = { "RNDR ", "RESI ", "DNLD ", "OFNT " };
    int
        n = -1;
    ProjFont
        Prev,
        Curr,
        New;

    /* See if it's already defined... */
    for( Prev=0, Curr=FontsUsed; Curr; Prev=Curr, Curr=Curr->NextFont ) {
        n = stricmp( Curr->FontName, FontName );
        if( n >= 0 )    break;
    }
    if( n == 0 )        return 0;

    New = nalloc( sizeof(struct _pfont) );

    if( Prev ) {
        New->NextFont = Prev->NextFont;
        Prev->NextFont = New;
    }
    else {
        New->NextFont = FontsUsed;
        FontsUsed = New;
    }

    New->FontName = nalloc( strlen(FontName) + 6 );
    (void)strcpy( New->FontName, Types[Type] );
    New->FontName += 5;
    (void)strcpy( New->FontName, FontName );

    New->FontPath = nalloc( strlen(FontPath) + 1 );
    (void)strcpy( New->FontPath, FontPath );

    New->Download = Type;
    New->FontID = -1;
    New->NumUses = 0;
    New->FontData = 0;
    New->Flag = Flag;

    return New;
}


static int RemapFont( ObjectList Obj, ProjFont Old, ProjFont New )
{
    int
        Res;

    Res = 0;
    switch( Obj->OL_Header.OH_Kind ) {
    case O_GROUP :
        for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
            Res |= RemapFont( Obj, Old, New );
        }
        break;
    case O_MASK :
        Res = RemapFont( Obj->OL_Data.O_Mask->Contents, Old, New );
        break;
    case O_EXTERNAL :
        Res = RemapFont( Obj->OL_Data.O_Extern->Object, Old, New );
        break;
    case O_TEXT :
        if( Obj->OL_Data.O_Text->T_Font == Old ) {
            Obj->OL_Data.O_Text->T_Font = New;
        }
        Res = 1;
        break;
    case O_TEXTPATH :
        if( Obj->OL_Data.O_TextPath->T_Font == Old ) {
            Obj->OL_Data.O_TextPath->T_Font = New;
        }
        Res = 1;
        break;
    }
    return Res;
}


static int RemapUndo( UndoList Undo, ProjFont Old, ProjFont New )
{
    int
        Res;

    Res = 0;
    switch( Undo->UndoAction ) {
    case U_REPLACE :
    case U_UNDELETE :
        Res = RemapFont( (ObjectList)Undo->Obj1, Old, New );
        Res |= RemapFont( (ObjectList)Undo->Obj2, Old, New );
        break;
    case U_MULTIPLE :
        for( Undo = Undo->Obj1; Undo; Undo = Undo->Next ) {
            Res |= RemapUndo( Undo, Old, New );
        }
        break;
    }
    return Res;
}


void UnmanageFont( char *FontName )
{
    Project
        *Curr;
    ProjFont
        Prev,
        Default,
        Which;
    int
        i, Changed;
    ObjectList
        Obj;
    UndoList
        Undo;

    for( Which = FontsUsed; Which; Which = Which->NextFont ) {
        if( stricmp( Which->FontName, DefaultFont ) == 0 ) {
            Default = Which;
        }
    }
    for( Prev=0, Which=FontsUsed; Which; Prev=Which, Which=Which->NextFont ) {
        if( stricmp( Which->FontName, FontName ) == 0 ) {
            break;
        }
    }
    if( !Which )        return;

    if( Prev ) {
        Prev->NextFont = Which->NextFont;
    }
    else {
        FontsUsed = Which->NextFont;
    }

    if( Which->FontPath )       nfree( Which->FontPath );
    if( Which->FontData )       fnt_close( Which->FontData );

    for( Curr = ProjList; Curr; Curr = Curr->NextProject ) {
        Changed = 0;
        for( i = 0; i < Curr->NumLayers; i++ ) {
            for( Obj = Curr->LayerList[i]; Obj; Obj = Obj->OL_Next ) {
                Changed |= RemapFont( Obj, Which, Default );
            }
        }
        for( i = 0; i < NUM_PATT; i++ ) {
            if( Curr->LinePatts[i] ) {
                Changed |= RemapFont( Curr->LinePatts[i], Which, Default );
            }
        }
        for( Undo = Curr->UndoStack; Undo; Undo = Undo->Next ) {
            Changed |= RemapUndo( Undo, Which, Default );
        }
        if( Curr->RedoAction ) {
            Changed |= RemapUndo( Curr->RedoAction, Which, Default );
        }
        if( Changed ) {
            Curr->Saved = 0;
        }
    }
}


ProjFont GetFontByName( char *FontName )
{
    ProjFont
        Curr;

    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        if( stricmp( Curr->FontName, FontName ) == 0 ) {
            if( !Curr->FontData ) {
                Curr->FontData = fnt_open( Curr->FontPath );
                if( !Curr->FontData ) {
                    Error( "Error opening: %s", FontName );
                    return 0;
                }
                if( Curr->FontData->Desc.StdEncoding ) {
                    Curr->Flag = 0;
                }
                else {
                    Curr->Flag = FL_NONSTD;
                }
            }
            return Curr;
        }
    }

    Error( "Font not loaded: %s", FontName );
    return 0;
}


ProjFont GetFontByNum( int Num )
{
    ProjFont
        Curr;

    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        if( Curr->FontID == Num ) {
            return Curr;
        }
    }
    return GetFontByName( DefaultFont );
}

/*** EOF fontmgr.c ***/
