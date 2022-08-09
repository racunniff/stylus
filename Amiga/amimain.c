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
#include <stdarg.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <workbench/startup.h>
#include <libraries/dos.h>
#include <libraries/dosextens.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <exec/execbase.h>

#define WB_MAXPATH      1024

int AmigaMain( int argc, char ***pArgv )
{
    struct WBStartup
        *WBenchMsg;
    char
        *TmpPath,
        **argv;

    if( argc == 0 ) {
        /* Traditionally, argv is the WBStartup message
         * if it was started from Workbench
         */
        WBenchMsg = (struct WBStartup *) *pArgv;
        TmpPath = AllocMem( WB_MAXPATH, 0 );
        if( !TmpPath ) OutOfMemory();

        argc = WBenchMsg->sm_NumArgs;

        /* Add space for NULL at end */
        argv = AllocMem( (argc + 1)*sizeof(char *), 0 );
        if( !argv ) OutOfMemory();

        argv[0] = WBenchMsg->sm_ArgList[0].wa_Name;

        for( int i = 1; i < argc; i++ ) {
            int PathLen, NameLen;
            char *FileName;

            if( !NameFromLock( WBenchMsg->sm_ArgList[i].wa_Lock, TmpPath, WB_MAXPATH ) ) {
                FatalError( "Cannot find WB arg" );
            }
            FileName = WBenchMsg->sm_ArgList[i].wa_Name;
            PathLen = strlen(TmpPath);
            NameLen = PathLen + strlen(FileName) + 2;
            argv[i] = AllocMem( NameLen, 0 );
            if( !argv[i] ) OutOfMemory();

            switch( TmpPath[PathLen-1] ) {
            case ':' : case '/' :
                snprintf( argv[i], NameLen, "%s%s", TmpPath, FileName );
                break;
            default :
                snprintf( argv[i], NameLen, "%s/%s", TmpPath, FileName );
                break;
            }
        }

        FreeMem( TmpPath, WB_MAXPATH );
        argv[argc] = NULL;
        *pArgv = argv;
    }

    return argc;
}

void DebugOutput( const char *format, ... )
{
#if 1
    FILE
        *f = fopen( "pv:Debug.txt", "a" );
    va_list
        ap;

    if( !f ) return;


    va_start( ap, format );
    vfprintf( f, format, ap );
    va_end( ap );

    fclose( f );
#endif
}
