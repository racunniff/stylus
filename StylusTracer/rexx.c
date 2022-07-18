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
    PortName[] = "STYLUSTRACER",
    ReplyName[] = "STYLUSTRACER_R";
static struct RexxMsg
    *RxMsg;
static int
    NumReplys;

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

extern char *SelectPath( char *Path );
static int FindProg( char *ProgName, char *Buff )
{
    long
        FileLock;
    char
        *Space;
    int
        n;

    Space = strchr( ProgName, ' ' );
    if( Space ) {
        *Space = 0;
    }

    strcpy( Buff, ProgName );
    FileLock = Lock( Buff, ACCESS_READ );
    if( !FileLock ) {
        (void)strcpy( Buff, SelectPath( "REXX" ) );
        n = strlen( Buff );
        if( n && (Buff[n-1] != '/') && (Buff[n-1] != ':') ) {
            (void)strcat( Buff, "/" );
        }
        (void)strcat( Buff, ProgName );
        FileLock = Lock( Buff, ACCESS_READ );
    }
    if( !FileLock ) {
        (void)strcat( Buff, ".strx" );
        FileLock = Lock( Buff, ACCESS_READ );
    }

    if( Space ) {
        strcat( Buff, " " );
        strcat( Buff, Space+1 );
        *Space = ' ';
    }

    if( FileLock ) {
        UnLock( FileLock );
        return 1;
    }
    else {
        return 0;
    }
}


void CallRexx( char *Str )
{
    static char
        MacroPath[512];
    struct MsgPort
        *RxPort,
        *FindPort();
    struct RexxMsg
        *RMsg,
        *CreateRexxMsg();

    if( !RexxSysBase )                  return;
    if( !FindProg( Str, MacroPath ) )   return;
 
    RMsg = CreateRexxMsg( &ReplyPort, "strx", PortName );
    RMsg->rm_Action = RXCOMM | (1 << RXFB_NOIO);
    RMsg->rm_Args[0] = (STRPTR)CreateArgstring( MacroPath, strlen(MacroPath) );

    Forbid();
    RxPort = FindPort( "REXX" );
    if( RxPort ) {
        PutMsg( RxPort, (struct Message *) RMsg );
        NumReplys++;
    }
    Permit();
}


void InitRexx( void )
{
    struct MsgPort
        *RxPort,
        *FindPort();

    RexxSysBase = OpenLibrary( "rexxsyslib.library", 0L );
    if( !RexxSysBase ) {
        Error( "Rexx not available!", "OK" );
        return;
    }

    RxPort = FindPort( PortName );
    if( RxPort ) {
        Error( "StylusTracer already running", "OK" );
        CloseLibrary( RexxSysBase );
        (void)TermInterface();
        TermRequest();
        nexit( 1 );
    }

    RxPort = FindPort( "REXX" );
    if( !RxPort ) {
        Error( "Rexx not available!", "OK" );
        CloseLibrary( RexxSysBase );
        RexxSysBase = 0;
        return;
    }

    PvInitPort( &ReplyPort, ReplyName );
    AddPort( &ReplyPort );

    PvInitPort( &AV_Port, PortName );
    AddPort( &AV_Port );
}


void StartRexx( void )
{
    CallRexx( StartupName );
}


void CheckRexx( void )
{
    struct RexxMsg
        *SaveMsg,
        *RMsg;
    int
        AC;
    static long
        AV[256],
        Res1;
    static char
        Res2[32];
    char
        *s, *t;

    if( !RexxSysBase )          return;

    /* Make this function reentrant */
    SaveMsg = RxMsg;

    for( RMsg = (struct RexxMsg *) GetMsg( &ReplyPort ); RMsg; RMsg = (struct RexxMsg *) GetMsg( &ReplyPort ) ) {
        DeleteArgstring( RMsg->rm_Args[0] );
        DeleteRexxMsg( RMsg );
        NumReplys--;
    }

    for( RMsg = (struct RexxMsg *) GetMsg( &AV_Port ); RMsg; RMsg = (struct RexxMsg *) GetMsg( &AV_Port ) ) {
        RxMsg = RMsg;
        t = RMsg->rm_Args[0];
        s = nalloc( strlen(t) + 1 );
        if( !s )        continue;
        strcpy( s, t );
        AC = Parse( s, AV );
        if( AC < 0 ) {
            /* TBD: Error reporting */
            RMsg->rm_Result1 = 20;
        }
        CmdRes = CmdLength = 0;
        Res1 = Interp( AC, AV );
        AllDone();
        if( Res1 < 0 )  Res1 = 20;
        nfree( s );

        /* TBD: Return values */
        RMsg->rm_Result1 = Res1;
        if( Res1 ) {
            RMsg->rm_Result2 = 0;
        }
        else if( CmdLength ) {
            RMsg->rm_Result2 = (LONG) (intptr_t) CreateArgstring( (char *)&CmdRes, 4 );
        }
        else {
            sprintf( Res2, "%ld", CmdRes );
            RMsg->rm_Result2 = (LONG) (intptr_t) CreateArgstring( Res2, strlen(Res2) );
        }
        ReplyMsg( (struct Message *) RMsg );
    }

    /* Make this function reentrant */
    RxMsg = SaveMsg;
}


#if 0
static void UpperCase( char *Name )
{
    for( ; *Name; Name++ ) {
        *Name = toupper( *Name );
    }
}


static char *ValOf( char *Name )
{
    char
        *Res;

    if( (*Name == '-') || (*Name == '.') || isdigit(*Name) ) {
        return Name;
    }
    UpperCase( Name );
    if( GetRexxVar( RxMsg, Name, &Res ) != 0 ) {
        return Name;
    }
    if( !Res ) {
        return Name;
    }
    nfree( Name );
    Name = nalloc( strlen( Res ) + 1 );
    if( Name ) {
        strcpy( Name, Res );
    }
    return Name;
}

static char *GetVar( char *VarName, int SubScript, char *DotName, int Err )
{
    char
        *Res;

    if( SubScript < 0 ) {
        sprintf( WholeName, "%s%s", VarName, DotName );
    }
    else {
        sprintf( WholeName, "%s.%d%s", VarName, SubScript, DotName );
    }
    UpperCase( WholeName );
    if( GetRexxVar( RxMsg, WholeName, &Res ) != 0 ) {
        if( Err )       longjmp( ErrLoc, 1 );
        else            return 0;
    }
    if( !Res ) {
        if( Err )       longjmp( ErrLoc, 1 );
        else            return 0;
    }
    return Res;
}


static void SetVar( char *VarName, int SubScript, char *DotName, char *Value )
{
    if( SubScript < 0 ) {
        sprintf( WholeName, "%s%s", VarName, DotName );
    }
    else {
        sprintf( WholeName, "%s.%d%s", VarName, SubScript, DotName );
    }
    UpperCase( WholeName );
    if( SetRexxVar( RxMsg, WholeName, Value, strlen(Value) ) != 0 ) {
        longjmp( ErrLoc, 1 );
    }
}
#endif

void TermRexx( void )
{
    struct RexxMsg
        *RMsg;

    if( !RexxSysBase )          return;

    while( NumReplys ) {
        Wait( 1 << ReplyPort.mp_SigBit );
        for( RMsg = (struct RexxMsg *) GetMsg( &ReplyPort ); RMsg; RMsg = (struct RexxMsg *) GetMsg( &ReplyPort ) ) {
            DeleteArgstring( RMsg->rm_Args[0] );
            DeleteRexxMsg( RMsg );
            NumReplys--;
        }
    }

    RemPort( &ReplyPort );
    PvFreePort( &ReplyPort );
    RemPort( &AV_Port );
    PvFreePort( &AV_Port );
    CloseLibrary( RexxSysBase );
    RexxSysBase = 0;
}

/*** EOF rexx.c ***/
