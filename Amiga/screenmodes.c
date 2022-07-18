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

int GetScreenMode( void )
{
    struct ScreenModeRequester
        *smr;
    int
        OK;
    DisplayInfoHandle
        Disp;
    struct DisplayInfo
        DispInfo;
    struct DimensionInfo
        DimInfo;

    smr = AllocAslRequestTags(  ASL_ScreenModeRequest,
                                ASLSM_InitialDisplayID, ScreenMode,
                                ASLSM_InitialDisplayWidth, ScreenWidth,
                                ASLSM_InitialDisplayHeight, ScreenHeight,
                                ASLSM_InitialDisplayDepth, ScreenDepth,
                                ASLSM_InitialOverscanType, ScreenOScan,
                                ASLSM_InitialAutoScroll, ScreenScroll,
                                ASLSM_DoDepth,          TRUE,
                                ASLSM_PropertyFlags,    0,
                                ASLSM_DoWidth,          TRUE,
                                ASLSM_DoHeight,         TRUE,
                                ASLSM_DoAutoScroll,     TRUE,
                                ASLSM_DoOverscanType,   TRUE,
                                MyIntScr?ASLSM_Screen:TAG_DONE, MyIntScr,
                                TAG_DONE );

    OK = 0;
    if( smr ) {
        OK = AslRequest( smr, NULL );

        if( OK ) {
            /* Get extra info from the display database */
            Disp = FindDisplayInfo( smr->sm_DisplayID );
            if( !Disp ) {
                OK = 0; goto Error;
            }

            if( !GetDisplayInfoData( Disp, (UBYTE *)&DispInfo,
                sizeof(struct DisplayInfo), DTAG_DISP, NULL ) )
            {
                OK = 0; goto Error;
            }


            if( !GetDisplayInfoData( Disp, (UBYTE *)&DimInfo,
                sizeof(struct DimensionInfo), DTAG_DIMS, NULL ) )
            {
                OK = 0; goto Error;
            }

            /* The following should never be true... */
            if( DispInfo.NotAvailable ) {
                OK = 0; goto Error;
            }

            /* Copy info from the ScreenModeRequester */
            ScreenMode = smr->sm_DisplayID;
            ScreenWidth = smr->sm_DisplayWidth;
            ScreenHeight = smr->sm_DisplayHeight;
            ScreenDepth = smr->sm_DisplayDepth;
            ScreenOScan = smr->sm_OverscanType;
            ScreenScroll = smr->sm_AutoScroll;

            if( (ScreenWidth / ScreenHeight) > 1 ) {
                YMag = 2;
            }
            else {
                YMag = 1;
            }

            if( ScreenWidth < 640 )     {DoAutoScroll = 1;ScreenWidth = 320;}
            if( ScreenHeight < 200 )    {DoAutoScroll = 1;ScreenHeight = 200;}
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
        }
    }

Error :
    if( smr )   FreeAslRequest( smr );
    return OK;
}

/*** EOF screenmodes.c ***/
