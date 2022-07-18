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
/*** Portable requester library ***/

/* Type flags */
#define F_TYPE          0x0F00000F      /* Mask for gadget type */
#define G_WORK          0x00000000      /* Clickable work area  */
#define G_BUTTON        0x00000001      /* Command button       */
#define G_ICON          0x00000002      /* Bitmapped icon       */
#define G_ARROW         0x00000003      /* Arrow button         */
#define G_TOGGLE        0x00000004      /* Toggle switch        */
#define G_RADIO         0x00000005      /* Button value box     */
#define G_CYCLE         0x00000006      /* Cycle gadget         */
#define G_STRING        0x00000007      /* Text entry area      */
#define G_INTEGER       0x00000008      /* Integer entry area   */
#define G_LIST          0x00000009      /* Scrolled list        */
#define G_HSLIDE        0x0000000A      /* Horizontal slider    */
#define G_VSLIDE        0x0000000B      /* Vertical slider      */
#define G_LINE          0x0000000C      /* Separator            */
#define G_LABEL         0x0000000D      /* Text label           */
#define G_HVAL_0        0x0000000E      /* Horizontal valuator from 0 */
#define G_VVAL_0        0x0000000F      /* Vertical valuator from 0 */
#define G_HVAL_1        0x01000000      /* Horizontal valuator from 1*/
#define G_VVAL_1        0x01000001      /* Vertical valuator from 1 */

/* Modifier flags */
#define F_MODS          0x000000F0      /* Mask for modifiers   */
#define M_OK            0x00000010      /* Is this an 'OK' gadget? */
#define M_CANCEL        0x00000020      /* Is this a 'Cancel' gadget? */
#define S_DISABLED      0x00000040      /* Gadget is disabled   */
#define S_SELECTED      0x00000080      /* Gadget is selected   */

/* Callback flags */
#define F_CALLBACK      0x0000FF00      /* Mask for callbacks   */
#define C_SELECT        0x00000100      /* Call when selected   */
#define C_RELEASE       0x00000200      /* Call when released   */
#define C_MOVE          0x00000400      /* Call when mouse moved */
#define C_TYPE          0x00000800      /* Call when char typed */
#define C_REDRAW        0x00001000      /* Call when redrawing gadget */
#define C_RESIZE        0x00002000      /* Call when resized    */
#define C_CANCEL        0x00004000      /* Call when released outside gadget */

/* Label positioning flags */
#define F_LABEL         0x00F00000      /* Mask for LP_* */
#define L_IN            0x00100000      /* Label inside gadget */
#define L_LEFT          0x00200000      /* Label left of gadget */
#define L_RIGHT         0x00300000      /* Label right of gadget */
#define L_ABOVE         0x00400000      /* Label above gadget */
#define L_BELOW         0x00500000      /* Label below gadget */

/* Shift keys */
#define S_LEFT          0x0001          /* Left shift */
#define S_RIGHT         0x0002          /* Right shift */
#define S_CTRL          0x0004          /* Control */
#define S_ALT           0x0008          /* Alt */
#define S_LSYS          0x0010          /* Left system */
#define S_RSYS          0x0020          /* Right system */

/* Special keys that might be pressed */
/* Other keys are simply their ASCII (or ISO) code */
#define KEY_LEFT        -32767          /* Left arrow */
#define KEY_RIGHT       -32766          /* Right arrow */
#define KEY_UP          -32765          /* Up key */
#define KEY_DOWN        -32764          /* Down key */
#define KEY_HELP        -32763          /* Help key */
#define KEY_F1          -32762          /* Function keys */
#define KEY_F2          -32761
#define KEY_F3          -32760
#define KEY_F4          -32759
#define KEY_F5          -32758
#define KEY_F6          -32757
#define KEY_F7          -32756
#define KEY_F8          -32755
#define KEY_F9          -32754
#define KEY_F10         -32753

/* Structure needed for an icon */
typedef struct {
    unsigned short
        Width, Height,                  /* Size of the bitmap */
        *Bits;                          /* Actual bits of the bitmap */
}   GadIcon;


typedef struct _rg {
    /* INPUT */
    short
        Left, Top, Width, Height;       /* Position, size */
    long
        Flags;                          /* Combinations of above flags */
    char
        *Label;                         /* Name of the gadget   */
    void
        (*Callback)( int, struct _rg *, int, int, int );/* What to call */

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
                                /* GadIcon *    G_ICON */
    /* OUTPUT */
    short
        ALeft, ATop, AWidth, AHeight;   /* Actual pos, size */

    /* PRIVATE */
    void
        *ReqData;
} ReqGadget;

int
    GetRequest( ReqGadget *GL, int NG ),
    InitRequest( void ),
    ModifyGad( ReqGadget *GL, int Which ),
    GetString( char *Prompt, char *OK, char *Cancel, char *Buff, int Len ),
    GetFileName( char *Dir, char *File, char *Prompt );
void
    *GetGadWin( ReqGadget *GL ),
    TermRequest( void ),
    Error( char *String, char *OK );

/*** EOF request.h ***/
