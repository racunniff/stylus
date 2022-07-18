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

static unsigned short
    Gadgets1[][5] = {
        /* XXX  YYY, WW, HH, VVV,       */
        {    0,   0, 31, 14, DM_FREEHAND        },
        {   31,   0, 31, 14, DM_BEZIER          },
        {    0,  14, 31, 14, DM_RECTANGLE       },
        {   31,  14, 31, 14, DM_ELLIPSE         },
        {    0,  28, 31, 14, DM_TEXT            },
        {   31,  28, 31, 14, DM_SELECT          },

        {    0,  44, 31, 14, GM_DISP            },
        {   31,  44, 31, 14, GM_LOCK            },
        {    0,  58, 31, 14, VM_GRAVITY         },
        {   31,  58, 31, 14, VM_INZOOM          },

        {    0,  74, 31, 14, OM_COPY            },
        {   31,  74, 31, 14, OM_MOVE            },
        {    0,  88, 31, 14, OM_ROTATE          },
        {   31,  88, 31, 14, OM_RESIZE          },
        {    0, 102, 31, 14, OM_RAISE           },
        {   31, 102, 31, 14, OM_CHANGE          },
        {    0, 116, 31, 14, OM_LOWER           },
        {   31, 116, 31, 14, OM_REXX            },

        {   0 },
    },
    Gadgets2[][5] = {
        /* XXX  YYY, WW, HH, VVV,       */
        {    0,   0, 31, 24, DM_FREEHAND        },
        {   31,   0, 31, 24, DM_BEZIER          },
        {    0,  24, 31, 24, DM_RECTANGLE       },
        {   31,  24, 31, 24, DM_ELLIPSE         },
        {    0,  48, 31, 24, DM_TEXT            },
        {   31,  48, 31, 24, DM_SELECT          },

        {    0,  75, 31, 24, GM_DISP            },
        {   31,  75, 31, 24, GM_LOCK            },
        {    0,  99, 31, 24, VM_GRAVITY         },
        {   31,  99, 31, 24, VM_INZOOM          },

        {    0, 126, 31, 24, OM_COPY            },
        {   31, 126, 31, 24, OM_MOVE            },
        {    0, 150, 31, 24, OM_ROTATE          },
        {   31, 150, 31, 24, OM_RESIZE          },
        {    0, 174, 31, 24, OM_RAISE           },
        {   31, 174, 31, 24, OM_CHANGE          },
        {    0, 198, 31, 24, OM_LOWER           },
        {   31, 198, 31, 24, OM_REXX            },

        {   0 },
    };

void ResetGads( void )
{
    int
        i;
    unsigned short
        (*Gads)[5];

    if( YMag == 1 ) {
        Gads = Gadgets1;
    }
    else {
        Gads = Gadgets2;
    }

    /* Add the gadgets */
    for( i = 0; Gads[i][4]; i++ ) {
        Change_Gadget(  Gads[i][4],
                        Gads[i][0], Gads[i][1],
                        Gads[i][2], Gads[i][3]  );
    }
}


void InitGadgets( void )
{
    int
        i;
    unsigned short
        (*Gads)[5];

    if( YMag == 1 ) {
        Gads = Gadgets1;
    }
    else {
        Gads = Gadgets2;
    }

    /* Add the gadgets */
    for( i = 0; Gads[i][4]; i++ ) {
        Add_Gadget(     Gads[i][4],
                        Gads[i][0], Gads[i][1],
                        Gads[i][2], Gads[i][3] );
    }
}

/*** EOF gad_tab.c ***/
