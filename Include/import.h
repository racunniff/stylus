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
/* Get message definitions */
#include <exec/types.h>
#include <exec/ports.h>


/* Excerpts from dr2d.h */

#define CHUNKID(a,b,c,d)        (((a)<<24)|((b)<<16)|((c)<<8)|(d))

#ifndef IEEE
#       define  IEEE    float
#endif

        /***************************************************************\
        *                                                               *
        *       Define current attribute set                            *
        *                                                               *
        \***************************************************************/

#define IMP_ATTR        CHUNKID('A','T','T','R')

/* Various fill types */
#define FT_NONE         0       /* No fill                      */
#define FT_COLOR        1       /* Fill with color from palette */
#define FT_OBJECTS      2

/* Join types */
#define JT_NONE         0       /* No join */
#define JT_MITER        1       /* Mitered join */
#define JT_BEVEL        2       /* Beveled join */
#define JT_ROUND        3       /* Round join */

struct IMP_ATTRstruct {
    unsigned char       FillType;       /* One of FT_*, above   */
    unsigned char       JoinType;       /* One of JT_*, above   */
    unsigned char       EdgePattern;    /* Lookup into edge pat */
    unsigned char       ArrowHeads;     /* Ignored              */
    unsigned short      FillValue;      /* See note 3           */
    unsigned short      EdgeValue;      /* Edge color index     */
    unsigned short      WhichLayer;     /* Which layer it's in  */
    IEEE                EdgeThick;      /* Line width           */
};


        /***************************************************************\
        *                                                               *
        *       Define a new font                                       *
        *                                                               *
        \***************************************************************/

#define IMP_FONS        CHUNKID('F','O','N','S')


        /***************************************************************\
        *                                                               *
        *       Define a new text string                                *
        *                                                               *
        \***************************************************************/

#define IMP_STXT        CHUNKID('S','T','X','T')

struct IMP_STXTstruct {
    long        WhichFont;
    IEEE        CharW, CharH,
                BaseX, BaseY,
                Rotation;
    short       NumChars;
    char        *TextChars;
};


        /***************************************************************\
        *                                                               *
        *       Define a new object                                     *
        *                                                               *
        \***************************************************************/

#define IMP_CPLY        CHUNKID('C','P','L','Y')
#define IMP_OPLY        CHUNKID('O','P','L','Y')

#define IMP_IND         0xFFFFFFFF
#define IMP_SPLINE      0x00000001
#define IMP_MOVETO      0x00000002

struct IMP_POLYstruct {
    short       NumPoints;
    IEEE        *PolyPoints;
};

        /***************************************************************\
        *                                                               *
        *       Define a new mask                                       *
        *                                                               *
        \***************************************************************/

#define IMP_BMSK        CHUNKID('B','M','S','K')
#define IMP_EMSK        CHUNKID('E','M','S','K')

        /***************************************************************\
        *                                                               *
        *       Define a new group                                      *
        *                                                               *
        \***************************************************************/

#define IMP_BGRP        CHUNKID('B','G','R','P')
#define IMP_EGRP        CHUNKID('E','G','R','P')

        /***************************************************************\
        *                                                               *
        *       Define a new layer                                      *
        *                                                               *
        \***************************************************************/

#define IMP_LAYR        CHUNKID('L','A','Y','R')

struct IMP_LAYRstruct {
    unsigned short      LayerIndex;
    char                LayerName[16];
    unsigned char       Flags,
                        Pad0;
};

        /***************************************************************\
        *                                                               *
        *       Get project data                                        *
        *                                                               *
        \***************************************************************/

#define IMP_DATA                CHUNKID('D','A','T','A')

/* Set up page type flags */
#ifndef PT_STANDARD
#       define  PT_STANDARD     0
#       define  PT_LEGAL        1
#       define  PT_B4           2
#       define  PT_B5           3
#       define  PT_CUSTOM       4
#       define  PT_A3           5
#       define  PT_A4           6
#       define  PT_A5           7
#endif

/* Set up unit types */
#ifndef U_INCH
#       define  U_INCH          0
#       define  U_CM            1
#       define  U_PICA          2
#endif

/* Set up layer flags */
#ifndef LF_ACTIVE
#       define  LF_ACTIVE       0x01
#       define  LF_DISPLAYED    0x02
#endif

struct IMP_DATAstruct {
    float
        PaperMinX, PaperMinY,           /* Upper left corner of page */
        PaperMaxX, PaperMaxY;           /* Lower right corner of page */
    unsigned char
        PageType, PageUnits, Portrait,  /* Page parameters */
        *ColorMap;                      /* Color palette */
    char
        **LayerNames;                   /* Names of the layers in the project */
    unsigned char
        *LayerFlags;                    /* List of LF_* */
    short
        NumColor,                       /* # of colors in palette */
        CurrLayer,                      /* Index of the current layer */
        NumLayers;                      /* Number of layers in the project */
    void
        *ReqWindow,                     /* A window on PV's screen */
        *ReqScreen;                     /* PV's screen */
};


        /***************************************************************\
        *                                                               *
        *       Get the first selected object                           *
        *                                                               *
        \***************************************************************/

#define IMP_SEL1        CHUNKID('S','E','L','1')


        /***************************************************************\
        *                                                               *
        *       Get the next selected object                            *
        *                                                               *
        \***************************************************************/

#define IMP_SELN        CHUNKID('S','E','L','N')

struct IMP_SELstruct {
    long
        SelID, ObjType;
    struct IMP_ATTRstruct
        *Attr;
    struct IMP_POLYstruct
        *Points;
};


        /***************************************************************\
        *                                                               *
        *       Get a color index                                       *
        *                                                               *
        \***************************************************************/

#define IMP_COLR        CHUNKID('C','O','L','R')

struct IMP_COLRstruct {
    unsigned short
        Index;
    unsigned char
        Red, Green, Blue;
};


#define IMP_CMYK        CHUNKID('C','M','Y','K')

struct IMP_CMYKstruct {
    unsigned short
        Index;
    unsigned char
        CMYK[4];
};


        /***************************************************************\
        *                                                               *
        *       Quit importing                                          *
        *                                                               *
        \***************************************************************/


#define IMP_QUIT        CHUNKID('Q','U','I','T')


        /***************************************************************\
        *                                                               *
        *       Structure of an import message                          *
        *                                                               *
        \***************************************************************/


struct ImportMessage {
    struct Message      ExecMessage;    /* The actual Exec message */
    long                MessageID;      /* One of IMP_*, above */
    void                *MessageData;   /* Pointer to message specific data */
};



/* The following is a skeleton application that uses this
 * message scheme:
 *
 *      #include "import.h"
 *
 *      main( argc, argv )
 *      int argc;
 *      char **argv;
 *      {
 *          struct MsgPort
 *              *Port,
 *              *ReplyPort,
 *              *CreatePort(),
 *              *FindPort();
 *          struct ImportData
 *              ImpData;
 *          struct ImportMessage
 *              ImpMsg;
 *          char
 *              *PortName = "PV_Import",
 *              *ReplyName = "ImportDriverName";
 *          int
 *              i;
 *          ObjectList
 *              Obj;
 *
 *          for( i = 1; i < argc; i++ ) {
 *              if( strnicmp( argv[i], "PORT=", 5 ) == 0 ) {
 *                  PortName = s + 5;
 *              }
 *          }
 *
 *          / * Find the message ports * /
 *          Port = FindPort( PortName );
 *          ReplyPort = CreatePort( ReplyName, 0 );
 *
 *          / * Initialize the ImpMsg * /
 *          ImpMsg.ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
 *          ImpMsg.ExecMessage.mn_ReplyPort = ReplyPort;
 *
 *          / * Get data about current project * /
 *          ImpMsg.MessageID = IMP_DATA;
 *          ImpMsg.MessageData = &ImpData;
 *          PutMsg( Port, &ImpMsg );
 *
 *          / * Since this will be ImpMsg, no need to store the result * /
 *          (void)Wait( 1<<ReplyPort->mp_SigBit );
 *          (void)GetMsg( ReplyPort );
 *
 *          / * Add an object * /
 *          ImpMsg.MessageID = ATTR;
 *          ImpMsg.MessageData = Obj;
 *          PutMsg( Port, &ImpMsg );
 *          Wait( 1<<ReplyPort->mp_SigBit );
 *          (void)GetMsg( ReplyPort );
 *
 *          / * All done; send quit message... * /
 *          ImpMsg.MessageID = IMP_QUIT;
 *          ImpMsg.MessageData = 0;
 *          PutMsg( Port, &ImpMsg );
 *
 *          / * Delete our port * /
 *          DeletePort( ReplyPort );
 *      }
 */

/*** EOF import.h ***/

