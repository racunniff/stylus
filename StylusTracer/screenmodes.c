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

#define MONITOR_PART(id)        ((id) & MONITOR_ID_MASK)

int NameFromID( unsigned long ModeID, char *Result )
{
    struct NameInfo
        NameInf;
    struct DisplayInfo
        DispInf;
    struct DimensionInfo
        DimInf;
    struct MonitorInfo
        MonInf;
    static char
        Buff[DISPLAYNAMELEN+1];
    char
        *HAMstr,
        *DPFstr,
        *LACEstr;
    int
        Len;
    DisplayInfoHandle
        DH;

    Result[0] = 0;

    DH = FindDisplayInfo( ModeID );
    if( !GetDisplayInfoData( DH, (APTR)&DispInf, sizeof(DispInf),
                DTAG_DISP, INVALID_ID ) )
    {
        return 0;
    }

    if( DispInf.NotAvailable ) {
        return 0;
    }

    if( !GetDisplayInfoData( DH, (APTR)&DimInf, sizeof(DimInf),
                DTAG_DIMS, INVALID_ID ) )
    {
        return 0;
    }

    if( GetDisplayInfoData( DH, (APTR)&NameInf, sizeof(NameInf),
                DTAG_NAME, INVALID_ID ) )
    {
        /* This one has a name - return it! */
        strcpy( Result, NameInf.Name );
        Len = strlen( Result );
        while( Result[Len] == ' ' ) {
            Result[Len] = 0;
            Len--;
        }
        return 1;
    }

    if( GetDisplayInfoData( DH, (APTR)&MonInf, sizeof(MonInf),
                DTAG_MNTR, INVALID_ID ) )
    {
        /* Monitor name... */
        if( MonInf.Mspc && MonInf.Mspc->ms_Node.xln_Name ) {
            (void)strcpy( Buff, MonInf.Mspc->ms_Node.xln_Name );
            Len = strlen( Buff );
            if( (Len > 8) && (strnicmp( Buff+Len-8, ".monitor", 8)==0) ) {
                Buff[Len-8] = 0;
                Len -= 8;
            }
            while( Len >= 0 ) {
                Buff[Len] = toupper( Buff[Len] );
                Len--;
            }
        }
    }

    HAMstr = "";
    DPFstr = "";
    LACEstr = "";

    if( DispInf.PropertyFlags & DIPF_IS_HAM ) {
        HAMstr = "HAM ";
    }
    else if( DispInf.PropertyFlags & DIPF_IS_EXTRAHALFBRITE ) {
        HAMstr = "EHB ";
    }

    if( DispInf.PropertyFlags & DIPF_IS_PF2PRI ) {
        DPFstr = "DPF2 ";
    }
    else if( DispInf.PropertyFlags & DIPF_IS_DUALPF ) {
        DPFstr = "DPF ";
    }

    if( DispInf.PropertyFlags & DIPF_IS_LACE ) {
        LACEstr = "Laced ";
    }

    sprintf( Result, "%s:%lu x %lu %s%s%s",
                Buff,
                DimInf.Nominal.MaxX - DimInf.Nominal.MinX + 1,
                DimInf.Nominal.MaxY - DimInf.Nominal.MinY + 1,
                HAMstr, DPFstr, LACEstr );

    Len = strlen(Result) - 1;
    while( Result[Len] == ' ' ) {
        Result[Len] = 0;
        Len--;
    }

    return 1;
}


unsigned long NameToID( char *Name )
{
    unsigned long
        ModeID;
    static char
        NewName[256];

    ModeID = INVALID_ID;
    while( (ModeID = NextDisplayInfo( ModeID )) != INVALID_ID ) {
        if( !MONITOR_PART( ModeID ) )           continue;
        if( !NameFromID( ModeID, NewName ) )    continue;
        if( stricmp( Name, NewName ) == 0 ) {
            return ModeID;
        }
    }
    return INVALID_ID;

}


int GetResolution( void )
{
    struct ScreenModeRequester
        *smr;
    int
        OK;
    smr = AllocAslRequestTags(  ASL_ScreenModeRequest,
                                ASLSM_InitialDisplayID, ScreenMode,
                                ASLSM_InitialDisplayWidth, ScreenWidth,
                                ASLSM_InitialDisplayHeight, ScreenHeight,
                                ASLSM_InitialDisplayDepth, GrayDepth,
                                ASLSM_InitialOverscanType, ScreenOScan,
                                ASLSM_InitialAutoScroll, DoAutoScroll,
                                ASLSM_DoDepth,          TRUE,
                                ASLSM_PropertyFlags,    0,
                                ASLSM_DoWidth,          TRUE,
                                ASLSM_DoHeight,         TRUE,
                                ASLSM_DoAutoScroll,     TRUE,
                                ASLSM_DoOverscanType,   TRUE,
                                ASLSM_PropertyMask,     DIPF_IS_DUALPF |
                                                        DIPF_IS_PF2PRI |
                                                        DIPF_IS_EXTRAHALFBRITE,
                                MyIntScr?ASLSM_Screen:TAG_DONE, MyIntScr,
                                TAG_DONE );

    OK = 0;
    if( smr ) {
        if( MyIntScr )  SavePalette();
        OK = AslRequest( smr, NULL );
        if( MyIntScr )  RestorePalette();
        if( OK ) {
            ScreenMode = smr->sm_DisplayID;
            ScreenWidth = smr->sm_DisplayWidth;
            ScreenHeight = smr->sm_DisplayHeight;
            GrayDepth = smr->sm_DisplayDepth;
if( GrayDepth > 8 ) GrayDepth = 8; // HACK!
            ScreenOScan = smr->sm_OverscanType;
            DoAutoScroll = smr->sm_AutoScroll;
        }
        FreeAslRequest( smr );
    }

    return OK;
}


/* Get extra info from the display database */
int FixScreen( void )
{
    int
        w, h;
    DisplayInfoHandle
        Disp;
    struct DisplayInfo
        DispInfo;
    struct DimensionInfo
        DimInfo;

    Disp = FindDisplayInfo( ScreenMode );
    if( !Disp ) {
        return 0;
    }
    if( !GetDisplayInfoData( Disp, (UBYTE *)&DispInfo,
        sizeof(struct DisplayInfo), DTAG_DISP, 0 ) )
    {
        return 0;
    }

    if( !GetDisplayInfoData( Disp, (UBYTE *)&DimInfo,
        sizeof(struct DimensionInfo), DTAG_DIMS, 0 ) )
    {
        return 0;
    }
            /* Set icon aspect ratio */
    /* Icons were designed at a nominal resolution of 320x200 */
    w = DimInfo.Nominal.MaxX - DimInfo.Nominal.MinX + 1;
    h = DimInfo.Nominal.MaxY - DimInfo.Nominal.MinY + 1;
    if( w >= 1280 )     XMag = 4;
    else if( w >= 960 ) XMag = 3;
    else if( w >= 640 ) XMag = 2;
    else                XMag = 1;
    if( h >= 800 )      YMag = 4;
    else if( h >= 600 ) YMag = 3;
    else if( h >= 400 ) YMag = 2;
    else                YMag = 1;

    /* The following should never be true... */
    if( DispInfo.NotAvailable ) {
        return 0;
    }

    if( DispInfo.PropertyFlags & DIPF_IS_HAM ) {
        HamMode = 1;
    }
    else {
        HamMode = 0;
    }

    /* Copy info from the ScreenModeRequester */
    if( ScreenWidth < 320 )     {DoAutoScroll = 1;ScreenWidth = 320;}
    if( ScreenHeight < 200 )    {DoAutoScroll = 1;ScreenHeight = 200;}
    if( GrayDepth < 3 )         CurrBrowse = CMD_SHOWGREY;
    else if( HamMode )          CurrBrowse = CMD_SHOWCOLOR;

    if( SysVers >= VERSION_3_0 ) {
        ScreenShades = 1<<DispInfo.BlueBits;
    }
    else {
        ScreenShades = 0;
        while(  (ScreenShades*ScreenShades*ScreenShades)
                < DispInfo.PaletteRange )
        {
            ScreenShades++;
        }
    }
    return 1;
}

/*** EOF screenmodes.c ***/
