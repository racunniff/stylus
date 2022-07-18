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
#include <utility/tagitem.h>
#include <ctype.h>
#include "request.h"

/* Possible error returns */
#define E_CANCELED      10              /* The user cancelled the request */
#define E_MISSING       20              /* A required field is missing */
#define E_BADVAL        30              /* An illegal value was specified */
#define E_BADCMD        40              /* An illegal commands was given */
#define E_INTERNAL      50              /* An internal error occurred */
#define E_ASLALLOC      60              /* ASL allocation failed */
#define E_SETRXVAR      70              /* SetRexxVar failed */
#define E_ASLCANCEL     0               /* ASL user canceled */

static char
    PortName[] = "REXXREQUEST";

// Emulation routines for AREXX
void PvInitPort( struct MsgPort *PortPtr, char *PortName )
{
    uint8_t
        Sig;

    Sig = AllocSignal(-1);

    PortPtr->mp_Node.ln_Name = PortName;
    PortPtr->mp_Node.ln_Pri = 0;
    PortPtr->mp_Node.ln_Type = NT_MSGPORT;
    PortPtr->mp_Flags = PA_SIGNAL;
    PortPtr->mp_SigBit = Sig;
    PortPtr->mp_SigTask = FindTask( (STRPTR)0 );
    NewList( &PortPtr->mp_MsgList );
}

void PvFreePort(struct MsgPort *PortPtr)
{
    PortPtr->mp_Node.ln_Type = 0xff;
    PortPtr->mp_MsgList.lh_Head = (struct Node *)-1;
    FreeSignal(PortPtr->mp_SigBit);
}


int InitRexx( void )
{
    struct MsgPort
        *RxPort;

    RxPort = FindPort( PortName );
    if( RxPort ) {
        CloseLibrary( RexxSysBase );
    }

    RxPort = FindPort( "REXX" );
    if( !RxPort ) {
        return 0;
    }

    RexxSysBase = OpenLibrary( "rexxsyslib.library", 0L );
    if( !RexxSysBase ) {
        return 0;
    }

    PvInitPort( &AV_Port, PortName );
    AddPort( &AV_Port );
    return 1;
}


static int GetRxVar( void *Port, char *Name, char **Res )
{
    int
        n;

    n = GetRexxVar( Port, Name, Res );
    if( n )     return 0;
    if( !*Res ) return 0;
    return 1;
}


static int DoRequest( struct RexxMsg *RxMsg, char *Arg )
{
    static char
        ScrName[256],
        VarName[256],
        VarVal[256];
    char
        **List,
        *s,
        *Val;
    ReqGadget
        *GList;
    int
        i, j, n, Res, Res1,
        NumGlist;

    GList = 0;
    Res = 0;
    Res1 = E_MISSING;

    /* Get the pub screen name */
    sprintf( VarName, "%s.PUBSCREEN", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( ScrName, Val );
        ScreenName = ScrName;
    }
    else {
        ScreenName = 0;
    }

    /* Get the number of gadgets */
    sprintf( VarName, "%s.NUMGADS", Arg );
    if( !GetRxVar( (void *)RxMsg, VarName, &Val ) )     goto Error;
    NumGlist = atoi( Val );

    /* Get the request list */
    GList = nalloc( NumGlist * sizeof(ReqGadget) );
    if( !GList ) {
        Res1 = E_INTERNAL;
        goto Error;
    }
    for( i = 0; i < NumGlist; i++ ) {
        GList[i].Label = 0;
        GList[i].PVal = 0;
    }

    for( i = 0; i < NumGlist; i++ ) {
        sprintf( VarName, "%s.%d.LEFTEDGE", Arg, i );
        if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
        GList[i].Left = atoi(Val);

        sprintf( VarName, "%s.%d.TOPEDGE", Arg, i );
        if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
        GList[i].Top = atoi(Val);

        sprintf( VarName, "%s.%d.WIDTH", Arg, i );
        if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
        GList[i].Width = atoi(Val);

        sprintf( VarName, "%s.%d.HEIGHT", Arg, i );
        if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
        GList[i].Height = atoi(Val);

        sprintf( VarName, "%s.%d.LABEL", Arg, i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            GList[i].Label = nalloc( strlen( Val ) + 1 );
            if( !GList[i].Label ) {
                Res1 = E_INTERNAL;
                goto Error;
            }
            strcpy( GList[i].Label, Val );
        }

        if( !i )        continue;

        sprintf( VarName, "%s.%d.TYPE", Arg,  i );
        if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
        if( strcmp( Val, "TOGGLE" ) == 0 ) {
            GList[i].Flags = G_TOGGLE;
        }
        else if( strcmp( Val, "RADIO" ) == 0 ) {
            GList[i].Flags = G_RADIO;
        }
        else if( strcmp( Val, "CYCLE" ) == 0 ) {
            GList[i].Flags = G_CYCLE;
        }
        else if( strcmp( Val, "BUTTON" ) == 0 ) {
            GList[i].Flags = G_BUTTON;
        }
        else if( strcmp( Val, "HSLIDE" ) == 0 ) {
            GList[i].Flags = G_HSLIDE;
        }
        else if( strcmp( Val, "HVAL0" ) == 0 ) {
            GList[i].Flags = G_HVAL_0;
        }
        else if( strcmp( Val, "HVAL1" ) == 0 ) {
            GList[i].Flags = G_HVAL_1;
        }
        else if( strcmp( Val, "VSLIDE" ) == 0 ) {
            GList[i].Flags = G_VSLIDE;
        }
        else if( strcmp( Val, "VVAL0" ) == 0 ) {
            GList[i].Flags = G_VVAL_0;
        }
        else if( strcmp( Val, "VVAL1" ) == 0 ) {
            GList[i].Flags = G_VVAL_1;
        }
        else if( strcmp( Val, "LIST" ) == 0 ) {
            GList[i].Flags = G_LIST;
        }
        else if( strcmp( Val, "INTEGER" ) == 0 ) {
            GList[i].Flags = G_INTEGER;
        }
        else if( strcmp( Val, "STRING" ) == 0 ) {
            GList[i].Flags = G_STRING;
        }
        else if( strcmp( Val, "LABEL" ) == 0 ) {
            GList[i].Flags = G_LABEL;
        }
        else {
            Res1 = E_BADVAL;
            goto Error;
        }

        /* Get the flag bits */
        sprintf( VarName, "%s.%d.ENDGAD", Arg, i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            n = atoi( Val );
            if( n > 0 ) {
                GList[i].Flags |= M_OK;
            }
            else if( n < 0 ) {
                GList[i].Flags |= M_CANCEL;
            }
        }

        sprintf( VarName, "%s.%d.DISABLED", Arg,  i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            n = atoi( Val );
            if( n ) {
                GList[i].Flags |= S_DISABLED;
            }
        }

        sprintf( VarName, "%s.%d.ACTIVE", Arg, i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            n = atoi( Val );
            if( n ) {
                GList[i].Flags |= S_ACTIVE;
            }
        }

        /* Get the initial size */
        sprintf( VarName, "%s.%d.SIZE", Arg, i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            GList[i].ISize = atoi( Val  );
        }
        else {
            GList[i].ISize = 0;
        }

        /* Get the initial description */
        switch( GList[i].Flags & F_TYPE ) {
        case G_RADIO :
        case G_LIST :
        case G_CYCLE :
            /* We need a list of strings... */
            n = GList[i].ISize;
            if( n < 1 ) {
                Res1 = E_BADVAL;
                goto Error;
            }

            List = nalloc( (n + 1) * sizeof(char *) );
            if( !List ) {
                Res1 = E_INTERNAL;
                goto Error;
            }
            GList[i].PVal = List;
            for( j = 0; j <= n; j++ ) {
                List[j] = 0;
            }
            for( j = 0; j < n; j++ ) {
                sprintf( VarName, "%s.%d.DESCR.%d", Arg, i, j );
                if( !GetRxVar( (void *)RxMsg, VarName, &Val ) ) goto Error;
                List[j] = nalloc( strlen( Val ) + 1 );
                if( !List[j] ) {
                    Res1 = E_INTERNAL;
                    goto Error;
                }
                strcpy( List[j], Val );
            }
            break;
        }

        /* Get the intial value */
        sprintf( VarName, "%s.%d.VALUE", Arg, i );
        if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
            if( (GList[i].Flags & F_TYPE) == G_STRING ) {
                if( !GList[i].ISize ) {
                    goto Error;
                }
                s = nalloc( GList[i].ISize + 1 );
                if( !s ) {
                    Res1 = E_INTERNAL;
                    goto Error;
                }
                strncpy( s, Val, GList[i].ISize );
                s[GList[i].ISize] = 0;
                GList[i].PVal = s;
            }
            else {
                GList[i].IVal = atoi( Val );
            }
        }
        else {
            GList[i].IVal = 0;
        }
    }   /* end for( i = 0; i < NumGlist; i++ ) */

    /* Get the request */
    Res = GetRequest( GList, NumGlist );
    if( Res < 0 ) {
        Res1 = E_INTERNAL;
        goto Error;
    }
    else if( !Res ) {
        Res = -1;
        Res1 = 0;
        goto Error;
    }

    /* Set the results */
    Res1 = 0;
    for( i = 0; i < NumGlist; i++ ) {
        sprintf( VarName, "%s.%d.VALUE", Arg, i );
        if( (GList[i].Flags & F_TYPE) == G_STRING ) {
            s = GList[i].PVal;
        }
        else if( (GList[i].Flags & F_TYPE) != G_LABEL ) {
            sprintf( VarVal, "%d", GList[i].IVal );
            s = VarVal;
        }
        if( SetRexxVar( (void *)RxMsg, VarName, s, strlen(s) ) != 0 ) {
            Res1 = E_INTERNAL;
            goto Error;
        }
    }

Error :
    /* Free the GList */
    for( i = 0; i < NumGlist; i++ ) {
        if( GList[i].Label )    nfree( GList[i].Label );
        if( GList[i].PVal ) {
            switch( GList[i].Flags & F_TYPE ) {
            case G_RADIO :
            case G_CYCLE :
            case G_LIST :
                List = GList[i].PVal;
                for( j = 0; List[j]; j++ ) {
                    nfree( List[j] );
                }
                break;
            }
            nfree( GList[i].PVal );
        }
    }
    if( GList ) nfree( GList );
    RxMsg->rm_Result1 = Res1;
    return Res;
}


static int DoFiles( struct RexxMsg *RxMsg, char *Arg )
{
    static char
        VarName[256],
        Var2Str[256],
        ScrName[256],
        Title[256],
        PosName[256],
        NegName[256],
        FileName[256],
        DirName[256],
        PattName[256];
    char
        *Val;
    int
        Res, Res1, i, Errk, StrSize;
    struct FileRequester
        *FReq = 0;
    static struct TagItem
        FRTags[] = {
            ASLFR_InitialLeftEdge,      0,
            ASLFR_InitialTopEdge,       11,
            ASLFR_InitialWidth,         320,
            ASLFR_InitialHeight,        200,
            ASLFR_PubScreenName,        (ULONG)"WORKBENCH",
            ASLFR_TitleText,            (ULONG)"",
            ASLFR_PositiveText,         (ULONG)"OK",
            ASLFR_NegativeText,         (ULONG)"Cancel",
            ASLFR_InitialFile,          (ULONG)"",
            ASLFR_InitialDrawer,        (ULONG)"",
            ASLFR_InitialPattern,       (ULONG)"",
            ASLFR_DoSaveMode,           0,
            ASLFR_DoMultiSelect,        0,
            ASLFR_DoPatterns,           0,
            ASLFR_DrawersOnly,          0,
            ASLFR_RejectIcons,          1,
            ASLFR_FilterDrawers,        0,
            TAG_DONE, 
        };

    Res = 0;
    Res1 = 0;

    /* Check for MISSING RVI arg */
    if( Arg == NULL ) {
        Res1 = E_MISSING;
        goto Error;
    }


    /* Get RVI/Position Tags from Rexx */
    sprintf( VarName, "%s.LEFTEDGE", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[0].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.TOPEDGE", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[1].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.WIDTH", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[2].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.HEIGHT", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[3].ti_Data = atoi(Val);
    }

    /* Get the pub screen name */
    sprintf( VarName, "%s.PUBSCREEN", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        if ( strlen(Val) > 0 ) {
            strcpy( ScrName, Val );
            FRTags[4].ti_Data = (ULONG)ScrName;
        }
    }

    /* Get the requester title */
    sprintf( VarName, "%s.TITLE", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( Title, Val );
        FRTags[5].ti_Data = (ULONG)Title;
    }

    /* Get the OK gadget text */
    sprintf( VarName, "%s.OK", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( PosName, Val );
        FRTags[6].ti_Data = (ULONG)PosName;
    }

    /* Get the CANCEL gadget text */
    sprintf( VarName, "%s.CANCEL", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( NegName, Val );
        FRTags[7].ti_Data = (ULONG)NegName;
    }

    /* Get the initial filename */
    sprintf( VarName, "%s.FILE", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( FileName, Val );
        FRTags[8].ti_Data = (ULONG)FileName;
    }

    /* Get the initial directory */
    sprintf( VarName, "%s.DIR", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( DirName, Val );
        FRTags[9].ti_Data = (ULONG)DirName;
    }

    /* Get the wildcard pattern */
    sprintf( VarName, "%s.PATT", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        strcpy( PattName, Val );
        FRTags[10].ti_Data = (ULONG)PattName;
    }

    sprintf( VarName, "%s.SAVE", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[11].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.MULTI", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[12].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.PATTGAD", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[13].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.DIRONLY", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[14].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.NOICONS", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[15].ti_Data = atoi(Val);
    }

    sprintf( VarName, "%s.FILTDIRS", Arg );
    if( GetRxVar( (void *)RxMsg, VarName, &Val ) ) {
        FRTags[16].ti_Data = atoi(Val);
    }

    /* Allocate ASL request structure */

    FReq = AllocAslRequest( ASL_FileRequest, FRTags );
    if( FReq == NULL ) {
        Res1 = E_ASLALLOC;
        goto Error;
    }

    /* Call requester - Hmm, getting a little messy in here... */
    if( AslRequest( FReq, FRTags ) ) {
        sprintf( VarName, "%s.DIR", Arg );
        Errk = SetRexxVar( (void *)RxMsg, VarName, FReq->fr_Drawer,
                                strlen(FReq->fr_Drawer) );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }

        sprintf( VarName, "%s.FILE", Arg );
        Errk = SetRexxVar( (void *)RxMsg, VarName, FReq->fr_File,
                        strlen(FReq->fr_File) );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }

        /* Multi-sel puts first file in fr_File & fr_ArgList; give user both */
        if( FReq->fr_NumArgs > 0 ) {
            Res = FReq->fr_NumArgs;
            for( i=0; i<Res; ++i ) {
                sprintf( VarName, "%s.MULTI.%i", Arg, i );
                SetRexxVar( (void *)RxMsg, VarName,
                                FReq->fr_ArgList[i].wa_Name,
                                strlen(FReq->fr_ArgList[i].wa_Name) );

                if( Errk != 0 ) {
                    Res1 = E_SETRXVAR;
                    goto Error;
                }
            }
        }
        else {
            Res = 1;
        }

        StrSize = sprintf( Var2Str, "%i", FReq->fr_LeftEdge );
        sprintf( VarName, "%s.LEFTEDGE", Arg ); 
        Errk = SetRexxVar( (void *)RxMsg, VarName, Var2Str, StrSize );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }

        StrSize = sprintf( Var2Str, "%i", FReq->fr_TopEdge );
        sprintf( VarName, "%s.TOPEDGE", Arg );  
        Errk = SetRexxVar( (void *)RxMsg, VarName, Var2Str, StrSize );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }

        StrSize = sprintf( Var2Str, "%i", FReq->fr_Width );
        sprintf( VarName, "%s.WIDTH", Arg );    
        Errk = SetRexxVar( (void *)RxMsg, VarName, Var2Str, StrSize );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }

        StrSize = sprintf( Var2Str, "%i", FReq->fr_Height );
        sprintf( VarName, "%s.HEIGHT", Arg );   
        Errk = SetRexxVar( (void *)RxMsg, VarName, Var2Str, StrSize );
        if( Errk != 0 ) {
            Res1 = E_SETRXVAR;
            goto Error;
        }
    }
    else{
        Res = E_ASLCANCEL;
    }

Error :
    RxMsg->rm_Result1 = Res1;
    if( FReq )  FreeAslRequest( FReq );
    return Res;
}


void CheckRexx( void )
{
    struct RexxMsg
        *RMsg;
    static char
        Res2[32];
    char
        *Cmd,
        *Arg,
        *s, *t;

    if( !RexxSysBase )          return;

    for(        RMsg = (void *)GetMsg( &AV_Port );
                RMsg;
                RMsg = (void *)GetMsg( &AV_Port ) )
    {
        t = RMsg->rm_Args[0];
        s = nalloc( strlen(t) + 1 );
        if( !s ) {
            RMsg->rm_Result1 = E_INTERNAL;
            ReplyMsg( (void *)RMsg );
            continue;
        }

        strcpy( s, t );
        t = s;

        /* Find start of command name */
        while( isspace(*t) )            t++;
        Cmd = t;
        Arg = 0;

        /* Find end of command name */
        while( *t && !isspace(*t) ) {
            if( islower(*t) )   *t = toupper(*t);
            t++;
        }

        if( *t ) {
            *t++ = 0;
            /* Find start of argument */
            while( isspace(*t) )        t++;
            if( *t ) {
                Arg = t;
                /* Find end of argument */
                while( *t && !isspace(*t) ) {
                    if( islower(*t) )   *t = toupper(*t);
                    t++;
                }
                *t = 0;
            }
        }

        /* Interpret command */
        if( strcmp( Cmd, "GETREQUEST" ) == 0 ) {
            RMsg->rm_Result1 = 0;
            RMsg->rm_Result2 = 0;
            sprintf( Res2, "%d", DoRequest( RMsg, Arg ) );
            if( !RMsg->rm_Result1 ) {
                RMsg->rm_Result2 = (long)CreateArgstring( Res2, strlen(Res2) );
            }
        }
        else if( strcmp( Cmd, "GETFILES" ) == 0 ) {
            RMsg->rm_Result1 = 0;
            RMsg->rm_Result2 = 0;
            sprintf( Res2, "%d", DoFiles( RMsg, Arg ) );
            if( !RMsg->rm_Result1 ) {
                        RMsg->rm_Result2 = (long)CreateArgstring( Res2, strlen(Res2) );
            }
        }
        else if( strcmp( Cmd, "QUIT" ) == 0 ) {
            Done = 1;
            RMsg->rm_Result1 = 0;
            RMsg->rm_Result2 = 0;
        }
        else {
            RMsg->rm_Result1 = E_BADCMD;
        }

        /* Reply to the message */
        nfree( s );
        ReplyMsg( (void *)RMsg );
    }
}


void TermRexx( void )
{
    if( !RexxSysBase )          return;

    RemPort( &AV_Port );
    PvFreePort( &AV_Port );
    CloseLibrary( RexxSysBase );
    RexxSysBase = 0;
}

/*** EOF rexx.c ***/
