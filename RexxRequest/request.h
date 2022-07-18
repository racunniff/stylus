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
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <exec/types.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <libraries/gadtools.h>
#include <rexx/storage.h>
#include <rexx/rxslib.h>
#include <libraries/dos.h>
#include "all_protos.h"

/* Type flags */
#define F_TYPE          0x0000000F      /* Mask for gadget type */
#define G_BUTTON        0x00000001      /* Command button       */
#define G_TOGGLE        0x00000002      /* Toggle switch        */
#define G_RADIO         0x00000003      /* Button value box     */
#define G_CYCLE         0x00000004      /* Cycle gadget         */
#define G_STRING        0x00000005      /* Text entry area      */
#define G_INTEGER       0x00000006      /* Integer entry area   */
#define G_LIST          0x00000007      /* Scrolled list        */
#define G_HSLIDE        0x00000008      /* Horizontal slider    */
#define G_VSLIDE        0x00000009      /* Vertical slider      */
#define G_LABEL         0x0000000A      /* Text label           */
#define G_HVAL_0        0x0000000B      /* Horizontal valuator from 0 */
#define G_VVAL_0        0x0000000C      /* Vertical valuator from 0 */
#define G_HVAL_1        0x0000000D      /* Horizontal valuator from 1*/
#define G_VVAL_1        0x0000000E      /* Vertical valuator from 1 */

/* Modifier flags */
#define F_MODS          0x000000F0      /* Mask for modifiers   */
#define M_OK            0x00000010      /* Is this an 'OK' gadget? */
#define M_CANCEL        0x00000020      /* Is this a 'Cancel' gadget? */
#define S_ACTIVE        0x00000080      /* Gadget is activated (strings) */
#define S_DISABLED      0x00000040      /* Gadget is disabled   */

typedef struct _rg {
    /* INPUT */
    short
        Left, Top, Width, Height;       /* Position, size */
    long
        Flags;                          /* Combinations of above flags */
    char
        *Label;                         /* Name of the gadget   */

    /* INPUT/OUTPUT */
    long
        IVal;                   /* Value for G_TOGGLE, G_RADIO, G_CYCLE, */
                                /* G_INTEGER, G_LIST, G_HSLIDE, G_VSLIDE */
    long
        ISize;                  /* Size of buffer for G_STRING, G_INTEGER */
                                /* Size of slider for G_HSLIDE, G_VSLIDE */
                                /* Size of list for G_RADIO, G_CYCLE, G_LIST */
    void
        *PVal;                  /* char *       G_STRING, G_INTEGER */
                                /* char **      G_RADIO, G_CYCLE, G_LIST */
                                /* struct Image * G_ICON */
    /* OUTPUT */
    short
        ALeft, ATop, AWidth, AHeight;   /* Actual pos, size */

    /* PRIVATE */
    void
        *ReqData;
} ReqGadget;

/* nalloc.c */
void
    *nalloc( long ),
    nfree( void * ),
    nexit( int );

/* request.c */
int
    GetRequest( ReqGadget *GL, int NG ),
    InitRequest( void );
void
    TermRequest( void );

/* rexx.c */
int
    InitRexx( void );
void
    CheckRexx( void ),
    TermRexx( void );

/* Global variables */
extern struct MsgPort
    AV_Port;
extern struct Library
    *RexxSysBase;
extern char
    *ScreenName;
extern struct Library
    *GadToolsBase;
extern struct Screen
    *MyIntScr;
extern int
    Done;

/*** EOF request.h ***/
