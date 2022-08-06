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

#define UARROW          76
#define DARROW          77
#define RARROW          78
#define LARROW          79

#define MZ      8

static unsigned char
    ColorMap[256*3],
    IndexMap[256];
static int
    NumColors;

static struct Process
    *AVProc;
static APTR
    OldWindowPtr;
static int
    NonLaceMode = 0,
    CommandSave,
    ScrWidth, ScrHeight;

#define MAX_W   1600
#define MAX_H   900

static unsigned char
    *OutRed,            /* Output buffer: Red */
    *OutGreen,          /*              : Green */
    *OutBlue,           /*              : Blue */
    *NextRed,           /* Save areas for F-S dithering */
    *NextGreen,
    *NextBlue,
    *OutLine,           /* Final output pixels */
    GMap[256];

static short
    *ErrRed,            /* Error buffer : Red */
    *ErrGreen,          /*              : Green */
    *ErrBlue;           /*              : Blue */

static unsigned long
    OutWidth = 0,
    ScrDepth,
    ScrMode;

static int
    RtgDepth = 0;

static short
    ScrPens[] = {
        ~0              /* End of array */
    };

static struct NewWindow
    NewWin = {
        0, 0, MAX_W, MAX_H,
        0, 1,
        RAWKEY|MENUPICK|MENUVERIFY|MOUSEBUTTONS|MOUSEMOVE|IDCMP_MENUHELP,
        REPORTMOUSE|ACTIVATE|NOCAREREFRESH|BORDERLESS|BACKDROP|WFLG_NEWLOOKMENUS,
        0, 0, 0, 0, 0, ~0, ~0, 0xFFFF, 0xFFFF, CUSTOMSCREEN,
    };
static struct TextAttr
    ScrFont = { "topaz.font", 8, FS_NORMAL, FPF_DESIGNED | FPF_ROMFONT };

/* Stuff for DeadKeyConvert() */
static int
    ConsoleOpen = 0;                    /* Is the console.device open?  */
struct Library
    *ConsoleDevice;
static struct IOStdReq
    *ConsoleReq;
static struct Port
    *ConsolePort;

static short
    Dither[16][16] = {
        {  0,127, 32,159,  8,135, 40,167,  2,129, 34,161, 10,137, 42,169,},
        {191, 64,223, 96,199, 72,231,104,193, 66,225, 98,201, 74,233,106,},
        { 48,175, 16,143, 56,183, 24,151, 50,177, 18,145, 58,185, 26,153,},
        {239,112,207, 80,247,120,215, 88,241,114,209, 82,249,122,217, 90,},
        { 12,139, 44,171,  4,131, 36,163, 14,141, 46,173,  6,133, 38,165,},
        {203, 76,235,108,195, 68,227,100,205, 78,237,110,197, 70,229,102,},
        { 60,187, 28,155, 52,179, 20,147, 62,189, 30,157, 54,181, 22,149,},
        {251,124,219, 92,243,116,211, 84,253,126,221, 94,245,118,213, 86,},
        {  3,130, 35,162, 11,138, 43,170,  1,128, 33,160,  9,136, 41,168,},
        {194, 67,226, 99,202, 75,234,107,192, 65,224, 97,200, 73,232,105,},
        { 51,178, 19,146, 59,186, 27,154, 49,176, 17,144, 57,184, 25,152,},
        {242,115,210, 83,250,123,218, 91,240,113,208, 81,248,121,216, 89,},
        { 15,142, 47,174,  7,134, 39,166, 13,140, 45,172,  5,132, 37,164,},
        {206, 79,238,111,198, 71,230,103,204, 77,236,109,196, 69,228,101,},
        { 63,190, 31,158, 55,182, 23,150, 61,188, 29,156, 53,180, 21,148,},
        {254,127,222, 95,246,119,214, 87,252,125,220, 93,244,117,212, 85,},
    };

#define DITHER2(n,i,j)          (Dither[(i)%16][(j)%16] < (n))
#define DITHER3(n,i,j)          ((2*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER4(n,i,j)          ((3*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER5(n,i,j)          ((4*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER6(n,i,j)          ((5*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER8(n,i,j)          ((7*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER16(n,i,j)         ((15*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER32(n,i,j)         ((31*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER64(n,i,j)         ((63*(n)+Dither[(i)%16][(j)%16])/255)
#define DITHER128(n,i,j)        ((127*(n)+Dither[(i)%16][(j)%16])/255)


static unsigned char
    MapMap[3*16] = {
          0,   0,   0,  128, 128,   0,  128,   0, 128,  255,   0,   0,
          0, 128, 128,    0, 255,   0,    0,   0, 255,  128, 128, 128,
        128, 128, 128,  255, 255,   0,  255,   0, 255,  255, 128, 128,
          0, 255, 255,  128, 255, 128,  128, 128, 255,  255, 255, 255,
    };


#define MAPRGB( res, R, G, B )  { \
    res = 0;    \
    if( (R + G + B) > 382 )     res |= 8;       \
    if( (-R + G + B) > 127 )    res |= 4;       \
    if( (R - G + B) > 127 )     res |= 2;       \
    if( (R + G - B) > 127 )     res |= 1;       \
}


static int OpenUp( void );
static int CloseUp( void );

int OpenDisplay( void )
{
    AVProc = (void *)FindTask( 0 );
    OldWindowPtr = AVProc->pr_WindowPtr;

    /* Open the console.device */
    ConsolePort = (void *)CreatePort( "avcon.key", 0 );
    if( !ConsolePort ) {
        (void)CloseDisplay();
        return 0;
    }
    ConsoleReq = CreateStdIO( (void *)ConsolePort );
    if( !ConsoleReq ) {
        (void)CloseDisplay();
        return 0;
    }
    ConsoleOpen = !OpenDevice( "console.device", -1, (void *)ConsoleReq, 0 );
    if( !ConsoleOpen ) {
        (void)CloseDisplay();
        return 0;
    }
    ConsoleDevice = (void *)ConsoleReq->io_Device;

    CyberGfxBase = OpenLibrary("cybergraphics.library", 0);
    P96Base = OpenLibrary("Picasso96API.library", 0);

    return OpenUp();
}


int CloseDisplay( void )
{
    if( !CloseUp() )    return 0;
    if( CyberGfxBase)   CloseLibrary( CyberGfxBase );
    if( P96Base )       CloseLibrary( P96Base );
    if( ConsoleOpen )   CloseDevice( (void *)ConsoleReq );
    if( ConsoleReq )    DeleteStdIO( (void *)ConsoleReq );
    if( ConsolePort )   DeletePort( (void *)ConsolePort );
    if( AVProc )        AVProc->pr_WindowPtr = OldWindowPtr;
    return 1;
}


static int CloseUp()
{
    int
        OK, i;

    if( Scr ) {
        OK = PubScreenStatus( Scr, PSNF_PRIVATE );
        if( !OK ) {
            Error( "Close all windows first", "OK" );
            return 0;
        }
    }

    AllDone();
    if( Win ) {
        ClearMenuStrip( Win );
        CloseWindow( Win );
    }

    for( i = 0; i < TempBM.Depth; i++ ) {
        if( TempBM.Planes[i] ) {
            FreeRaster( TempBM.Planes[i], ScrWidth, 1 );
        }
        TempBM.Planes[i] = 0;
    }

    if( Scr )           CloseScreen( Scr );
    Win = 0;
    Scr = 0;
    return 1;
}


static int OpenUp( void )
{
    int
        i, Depth;
    unsigned long
        r, g, b;

    Depth = GrayDepth;
    if( Depth < 2 )     Depth = 2;

    if( !Scr || (Depth != ScrDepth) || (ScreenMode != ScrMode) ||
                (ScreenWidth != ScrWidth) || (ScreenHeight != ScrHeight) )
    {
        if( Scr ) {
            if( !CloseUp() )    return 0;
        }

        ScrDepth = Depth;
        ScrWidth = ScreenWidth;
        ScrHeight = ScreenHeight;
        ScrMode = ScreenMode;

        if( ScreenWidth > OutWidth ) {
            /* Reallocate temp buffers */
            if( OutRed ) nfree( OutRed );
            if( OutGreen ) nfree( OutGreen );
            if( OutBlue ) nfree( OutBlue );
            if( NextRed ) nfree( NextRed );
            if( NextGreen ) nfree( NextGreen );
            if( NextBlue ) nfree( NextBlue );
            if( OutLine ) nfree( OutLine );
            if( ErrRed ) nfree( ErrRed );
            if( ErrGreen ) nfree( ErrGreen );
            if( ErrBlue ) nfree( ErrBlue );

            OutWidth = ScreenWidth;
            OutRed = (unsigned char *) nalloc( OutWidth );
            OutGreen = (unsigned char *) nalloc( OutWidth );
            OutBlue = (unsigned char *) nalloc( OutWidth );
            NextRed = (unsigned char *) nalloc( OutWidth );
            NextGreen = (unsigned char *) nalloc( OutWidth );
            NextBlue = (unsigned char *) nalloc( OutWidth );
            OutLine = (unsigned char *) nalloc( OutWidth );
            ErrRed = (short *) nalloc( OutWidth*sizeof(short) );
            ErrGreen = (short *) nalloc( OutWidth*sizeof(short) );
            ErrBlue = (short *) nalloc( OutWidth*sizeof(short) );
        }

        /* TBD: Public screens */
        Scr = OpenScreenTags(   NULL,
                                SA_DisplayID,   ScreenMode,
                                SA_Overscan,    ScreenOScan,
                                SA_Depth,       Depth,
                                SA_Width,       ScreenWidth,
                                SA_Height,      ScreenHeight,
                                SA_AutoScroll,  DoAutoScroll,
                                SA_Title,       Copyright,
                                SA_Pens,        ScrPens,
                                SA_Font,        &ScrFont,
                                SA_PubName,     "STYLUSTRACER",
                                TAG_END );
        if( !Scr )      return 0;

        RtgDepth = 0;
        if( CyberGfxBase ) {
            if( IsCyberModeID( ScreenMode ) ) {
                RtgMode = RTG_MODE_CGFX;
                RtgDepth = GetCyberIDAttr( CYBRIDATTR_DEPTH, ScrMode );
            }
        }
        else if( P96Base ) {
            if( p96GetModeIDAttr( ScrMode, P96IDA_ISP96 ) ) {
                RtgMode = RTG_MODE_P96;
                RtgDepth = p96GetModeIDAttr( ScrMode, P96IDA_DEPTH );
            }
        }

        /* Set up default palette */
        if( SysVers < VERSION_3_0 ) {
            for( i = 0; i < 4; i++ ) {
                r = DefaultPalette[3*i  ] >> 4;
                g = DefaultPalette[3*i+1] >> 4;
                b = DefaultPalette[3*i+2] >> 4;
                SetRGB4( &Scr->ViewPort, i, r, g, b );
            }
        }
        else {
            for( i = 0; i < 4; i++ ) {
                r = DefaultPalette[3*i  ] * 0x01010101U;
                g = DefaultPalette[3*i+1] * 0x01010101U;
                b = DefaultPalette[3*i+2] * 0x01010101U;
                SetRGB32( &Scr->ViewPort, i, r, g, b);
            }
        }

        NewWin.Width = ScreenWidth;
        NewWin.Height = ScreenHeight;
        NewWin.Screen = Scr;
        Win = OpenWindowTags( &NewWin, WA_MenuHelp, 1, TAG_END );
        if( !Win ) {
            (void)CloseUp();
            return 0;
        }

        MyIntScr = Scr;
        MyIntWin = Win;
        AVProc->pr_WindowPtr = (APTR)MyIntWin;

        if( MenuBar ) {
            SetMenuStrip( Win, MenuBar );
        }

        /* Set up display offset */
        DisplayLeft = XMag * (2 * ICON_W + 6);
        DisplayTop = Scr->BarHeight + 2;
        DisplayWidth = ScreenWidth - DisplayLeft;
        DisplayHeight = ScreenHeight - DisplayTop;
        DrawIcons();

        if( RtgMode == RTG_MODE_AGA ) {
            /* Allocate temp rastport for WriteScanLine */
            InitBitMap( &TempBM, Depth, ScreenWidth, 1 );
            InitRastPort( &TempRP );
            TempRP.BitMap = &TempBM;
            for( i = 0; i < Depth; i++ ) {
                TempBM.Planes[i] = AllocRaster( ScreenWidth, 1 );
                if( !TempBM.Planes[i] )     return 0;
            }
        }

        /* Take the screen public */
        PubScreenStatus( Scr, 0 );
    }
    else {
        SetAPen( Win->RPort, 0 );
        RectFill( Win->RPort, DisplayLeft, DisplayTop,
                                ScreenWidth-1, ScreenHeight - 1 );
    }

    return 1;
}


/**************************** Getters *****************************/

static int GetGray(     Image *Img,
                        unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int x, int y, int mag    )
{
    long
        r, g, b;
    int
        i, j, inc;
    unsigned char
        *Pix0,
        *Pix1,
        *Pix2;

    inc = 1;
    if( mag < 0 ) {
        inc = -mag;
        mag = 1;
    }
    switch( Img->ImageType ) {

    case IMG_BILEVEL :
        for( i = 0; i < Img->CmapSize; i++ ) {
            r = Img->ColorMap[3*i  ];
            g = Img->ColorMap[3*i+1];
            b = Img->ColorMap[3*i+2];
            GMap[i] = RGB_TO_I(r,g,b);
        }
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            j = x+i;
            g = GMap[GETBIT(Pix0,j)];
            for( j = 0; j < mag; j++ ) {
                *Red++ = g;
            }
        }
        break;

    case IMG_CMAP :
        for( i = 0; i < Img->CmapSize; i++ ) {
            r = Img->ColorMap[3*i  ];
            g = Img->ColorMap[3*i+1];
            b = Img->ColorMap[3*i+2];
            GMap[i] = RGB_TO_I(r,g,b);
        }
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            g = GMap[Pix0[x+i]];
            for( j = 0; j < mag; j++ ) {
                *Red++ = g;
            }
        }
        break;

    case IMG_MONO :
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            g = Pix0[x+i];
            for( j = 0; j < mag; j++ ) {
                *Red++ = g;
            }
        }
        break;

    case IMG_RGB :
        Pix0 = GetRow( Img->Data0, y );
        Pix1 = GetRow( Img->Data1, y );
        Pix2 = GetRow( Img->Data2, y );
        if( !Pix0 || !Pix1 || !Pix2 )   return 0;
        for( i = 0; i < w; i += inc ) {
            r = Pix0[x+i];
            g = Pix1[x+i];
            b = Pix2[x+i];
            g = RGB_TO_I(r,g,b);
            for( j = 0; j < mag; j++ ) {
                *Red++ = g;
            }
        }
        break;
    }

    return 1;
}


static int GetColor(    Image *Img,
                        unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int x, int y, int mag    )
{
    long
        r, g, b, p;
    int
        i, j, inc;
    unsigned char
        *Pix0,
        *Pix1,
        *Pix2;

    inc = 1;
    if( mag < 0 ) {
        inc = -mag;
        mag = 1;
    }

    switch( Img->ImageType ) {

    case IMG_BILEVEL :
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            j = x+i;
            p = 3*GETBIT(Pix0,i);
            r = Img->ColorMap[p  ];
            g = Img->ColorMap[p+1];
            b = Img->ColorMap[p+2];
            for( j = 0; j < mag; j++ ) {
                *Red++ = r;
                *Green++ = g;
                *Blue++ = b;
            }
        }
        break;

    case IMG_CMAP :
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            p = 3*Pix0[x+i];
            r = Img->ColorMap[p  ];
            g = Img->ColorMap[p+1];
            b = Img->ColorMap[p+2];
            for( j = 0; j < mag; j++ ) {
                *Red++ = r;
                *Green++ = g;
                *Blue++ = b;
            }
        }
        break;

    case IMG_MONO :
        Pix0 = GetRow( Img->Data0, y );
        if( !Pix0 )     return 0;
        for( i = 0; i < w; i += inc ) {
            g = Pix0[x+i];
            for( j = 0; j < mag; j++ ) {
                *Red++ = g;
                *Green++ = g;
                *Blue++ = g;
            }
        }
        break;

    case IMG_RGB :
        Pix0 = GetRow( Img->Data0, y );
        Pix1 = GetRow( Img->Data1, y );
        Pix2 = GetRow( Img->Data2, y );
        if( !Pix0 || !Pix1 || !Pix2 )   return 0;
        for( i = 0; i < w; i += inc ) {
            r = Pix0[x+i];
            g = Pix1[x+i];
            b = Pix2[x+i];
            for( j = 0; j < mag; j++ ) {
                *Red++ = r;
                *Green++ = g;
                *Blue++ = b;
            }
        }
        break;
    }

    return 1;
}


static int GetBilevel(  Image *Img,
                        unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int x, int y, int mag    )
{
    int
        i, j, c, inc;
    unsigned char
        *Pix0;

    inc = 1;
    if( mag < 0 ) {
        inc = -mag;
        mag = 1;
    }

    /* Only applies to IMG_BILEVEL! */
    Pix0 = GetRow( Img->Data0, y );
    if( !Pix0 ) return 0;

    for( i = 0; i < w; i += inc ) {
        j = x + i;
        c = GETBIT(Pix0,j);
        for( j = 0; j < mag; j++ ) {
            *Red++ = c;
        }
    }
    return 1;
}


static int GetCmap(     Image *Img,
                        unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int x, int y, int mag    )
{
    int
        i, j, c, inc;
    unsigned char
        *Pix0;

    inc = 1;
    if( mag < 0 ) {
        inc = -mag;
        mag = 1;
    }

    /* Only applies to IMG_CMAP! */
    Pix0 = GetRow( Img->Data0, y );
    if( !Pix0 ) return 0;
    for( i = 0; i < w; i += inc ) {
        c = Pix0[x+i];
        for( j = 0; j < mag; j++ ) {
            *Red++ = c;
        }
    }
    return 1;
}


/**************************** Showers ****************************************
 * ("Show" prefix assumed)
 *
 * AGA Color:
 * 1       2       3       4       5       6       7       8       HAM6    HAM8
 *                 RGB3    RGB4    RGB5    RGB6    RGB7    RGGB8   HAM6    HAM8
 *                 RGB3D   RGB4D   RGB5D   RGB6D   RGB7D   RGB8D   HAM6D   HAM8D
 *
 * AGA Grey:
 * 1       2       3       4       5       6       7       8
 * Mono1   Mono2   Mono3   Mono4   Mono5   Mono6   Mono7   Mono8D
 * Mono1D  Mono2D  Mono3D  Mono4D  Mono5D  Mono6D  Mono7D  Mono8D
 *
 * AGA CI:
 * Cmap
 *
 * ("ShowP96" or "ShowCGFX" prefix assumed)
 *
 * RTG Color:
 * 8       16      32
 * rgb2x   rgb     rgb
 * rgb2x_d ?       rgb
 *
 * RTG Grey:
 * 8       16      32
 * mono    rgb2i   rgb2i
 * mono    ?       rgb2i
 *
 * RTG CI:
 * 8       16      32
 * idx     x2rgb   x2rgb
 * idx     ?       x2rgb
 */

/******************************** AGA showers [ *******************************/
static int ShowCmap(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    int
        i;

    for( i = 0; i < w; i++ ) {
        OutLine[i] = IndexMap[Red[i]];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono1D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER2(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono2D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER4(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono3D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER8(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono4D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER16(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono5D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER32(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono6D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER64(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono7D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER128(Red[j],i,j);
            OutLine[j] = IndexMap[r];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono8D(  unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i;

    for( i = 0; i < w; i++ ) {
        OutLine[i] = IndexMap[Red[i]];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono1(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 7];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono2(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 6];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono3(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 5];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono4(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 4];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono5(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 3];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono6(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 2];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowMono7(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j;

    for( j = 0; j < w; j++ ) {
        OutLine[j] = IndexMap[Red[j] >> 1];
    }

    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB3(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = (Red[j]   > 127) ? 4 : 0;
        g = (Green[j] > 127) ? 2 : 0;
        b = (Blue[j]  > 127) ? 1 : 0;
        OutLine[j] = IndexMap[r|g|b];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB4(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = Red[j]; g = Green[j]; b = Blue[j];
        if( (r == g) && (g == b) ) {
            r = (r > 127) ? 15 : 0;
            OutLine[j] = IndexMap[r];
        }
        else {
            r = (r > 127) ? 8 : 0;
            g = (g /  64) << 1;
            b = (b > 127) ? 1 : 0;
            OutLine[j] = IndexMap[r|g|b];
        }
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB5(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        OutLine[j] = IndexMap[9*(r/86) + 3*(g/86) + (b/86)];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB6(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        OutLine[j] = IndexMap[16*(r/64) + 4*(g/64) + (b/64)];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB7(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        OutLine[j] = IndexMap[25*(r/52) + 5*(g/52) + (b/52)];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB8(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        OutLine[j] = IndexMap[36*(r/43) + 6*(g/43) + (b/43)];
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}

static int ShowRGB3D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = DITHER2(Red[j],i,j) ? 4 : 0;
            g = DITHER2(Green[j],i,j) ? 2 : 0;
            b = DITHER2(Blue[j],i,j) ? 1 : 0;
            OutLine[j] = IndexMap[r|g|b];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB4D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j]; g = Green[j]; b = Blue[j];
            if( (r == g) && (g == b) ) {
                r = DITHER2(r,i,j) ? 15 : 0;
                OutLine[j] = IndexMap[r];
            }
            else {
                r = DITHER2(r,i,j) ? 8 : 0;
                g = DITHER4(g,i,j) << 1;
                b = DITHER2(b,i,j) ? 1 : 0;
                OutLine[j] = IndexMap[r|g|b];
            }
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB5D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER3(r,i,j);
            g = DITHER3(g,i,j);
            b = DITHER3(b,i,j);
            OutLine[j] = IndexMap[9*r + 3*g + b];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB6D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER4(r,i,j);
            g = DITHER4(g,i,j);
            b = DITHER4(b,i,j);
            OutLine[j] = IndexMap[16*r + 4*g + b];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB7D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER5(r,i,j);
            g = DITHER5(g,i,j);
            b = DITHER5(b,i,j);
            OutLine[j] = IndexMap[25*r + 5*g + b];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowRGB8D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER6(r,i,j);
            g = DITHER6(g,i,j);
            b = DITHER6(b,i,j);
            OutLine[j] = IndexMap[36*r + 6*g + b];
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}



static int ShowHAM6(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    long
        dist,
        dist1;
    short
        mode,
        c, cr, cg, cb, pr, pg, pb, dr, dg, db;

    pr = ColorMap[0]; pg = ColorMap[1]; pb = ColorMap[2];

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        MAPRGB( c, r, g, b );
        cr = MapMap[3*c  ];
        cg = MapMap[3*c+1];
        cb = MapMap[3*c+2];

        dr = r - cr; dg = g - cg; db = b - cb;
        mode = IndexMap[c];

        dist = dr*dr + dg*dg + db*db;
        dr = r - 17*(r>>4); dg = g - pg; db = b - pb;
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            dist = dist1;
            mode = 0x20 | (r>>4);
            cr = 17*(r>>4); cg = pg; cb = pb;
        }

        dr = r - pr; dg = g - 17*(g>>4); db = b - pb;
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            dist = dist1;
            mode = 0x30 | (g>>4);
            cr = pr; cg = 17*(g>>4); cb = pb;
        }

        dr = r - pr; dg = g - pg; db = b - 17*(b>>4);
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            mode = 0x10 | (b>>4);
            cr = pr; cg = pg; cb = 17*(b>>4);
        }

        OutLine[j] = mode;
        pr = cr; pg = cg; pb = cb;
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowHAM8(    unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    long
        dist,
        dist1;
    short
        mode,
        c, cr, cg, cb, pr, pg, pb, dr, dg, db;

    pr = ColorMap[0]; pg = ColorMap[1]; pb = ColorMap[2];

    for( j = 0; j < w; j++ ) {
        r = Red[j];
        g = Green[j];
        b = Blue[j];
        c = ((r >> 6) << 4) | ((g >> 6) << 2) | (b >> 6);
        mode = IndexMap[c];
        cr = ColorMap[3*mode  ];
        cg = ColorMap[3*mode+1];
        cb = ColorMap[3*mode+2];

        dr = r - cr; dg = g - cg; db = b - cb;

        dist = dr*dr + dg*dg + db*db;
        dr = r & 3; dg = g - pg; db = b - pb;
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            dist = dist1;
            mode = 0x80 | (r>>2);
            cr = r&0xFC; cg = pg; cb = pb;
        }

        dr = r - pr; dg = g&3; db = b - pb;
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            dist = dist1;
            mode = 0xC0 | (g>>2);
            cr = pr; cg = g&0xFC; cb = pb;
        }

        dr = r - pr; dg = g - pg; db = b & 3;
        dist1 = dr*dr + dg*dg + db*db;
        if( dist1 < dist ) {
            mode = 0x40 | (b>>2);
            cr = pr; cg = pg; cb = b&0xFC;
        }

        OutLine[j] = mode;
        pr = cr; pg = cg; pb = cb;
    }
    for( i = y, y += mag; i < y; i++ ) {
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowHAM6D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        ErrR, ErrG, ErrB,
        i, j, r, g, b;
    long
        dist,
        dist1;
    short
        mode,
        c, cr, cg, cb, pr, pg, pb, dr, dg, db;

    if( !y ) {
        /* Initialize the error buffers */
        memset( ErrRed, 0, ScreenWidth*sizeof(short) );
        memset( ErrGreen, 0, ScreenWidth*sizeof(short) );
        memset( ErrBlue, 0, ScreenWidth*sizeof(short) );
    }

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];

            /* Error diffusion from above */
            r += ErrRed[j];
            g += ErrGreen[j];
            b += ErrBlue[j];
            if( r < 0 ) r = 0;
            if( g < 0 ) g = 0;
            if( b < 0 ) b = 0;
            if( r > 255 )       r = 255;
            if( g > 255 )       g = 255;
            if( b > 255 )       b = 255;

            /* Save results for next pass */
            NextRed[j] = r;
            NextGreen[j] = g;
            NextBlue[j] = b;

            /* Zero out error buffer */
            ErrRed[j] = ErrGreen[j] = ErrBlue[j] = 0;
        }

        ErrR = ErrG = ErrB = 0;
        pr = ColorMap[0]; pg = ColorMap[1]; pb = ColorMap[2];

        for( j = 0; j < w; j++ ) {
            /* Error diffusion from the left */
            r = NextRed[j] + ErrR;
            g = NextGreen[j] + ErrG;
            b = NextBlue[j] + ErrB;
            if( r < 0 ) r = 0;
            if( g < 0 ) g = 0;
            if( b < 0 ) b = 0;
            if( r > 255 )       r = 255;
            if( g > 255 )       g = 255;
            if( b > 255 )       b = 255;

            /* Find best color */
            MAPRGB( c, r, g, b );

            cr = MapMap[3*c  ];
            cg = MapMap[3*c+1];
            cb = MapMap[3*c+2];

            dr = r - cr; dg = g - cg; db = b - cb;
            mode = IndexMap[c];
            dist = dr*dr + dg*dg + db*db;

            dr = r - 17*(r>>4); dg = g - pg; db = b - pb;
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                dist = dist1;
                mode = 0x20 | (r>>4);
                cr = 17*(r>>4); cg = pg; cb = pb;
            }

            dr = r - pr; dg = g - 17*(g>>4); db = b - pb;
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                dist = dist1;
                mode = 0x30 | (g>>4);
                cr = pr; cg = 17*(g>>4); cb = pb;
            }

            dr = r - pr; dg = g - pg; db = b - 17*(b>>4);
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                mode = 0x10 | (b>>4);
                cr = pr; cg = pg; cb = 17*(b>>4);
            }

            OutLine[j] = mode;
            pr = cr; pg = cg; pb = cb;
            ErrR = r - cr;
            ErrG = g - cg;
            ErrB = b - cb;
            if( j ) {
                ErrRed[j-1] += ErrR/8;
                ErrGreen[j-1] += ErrG/8;
                ErrBlue[j-1] += ErrB/8;
            }
            /* Strong DOWN component to make up for HAM fringies */
            ErrRed[j] += ErrR/2;
            ErrGreen[j] += ErrG/2;
            ErrBlue[j] += ErrB/2;
            if( j < w ) {
                ErrRed[j+1] = ErrR/8;
                ErrGreen[j+1] = ErrG/8;
                ErrBlue[j+1] = ErrB/8;
            }
            ErrR -= ErrR/8 + ErrR/2 + ErrR/8;
            ErrG -= ErrG/8 + ErrG/2 + ErrG/8;
            ErrB -= ErrB/8 + ErrB/2 + ErrB/8;
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}


static int ShowHAM8D(   unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    short
        ErrR, ErrG, ErrB,
        i, j, r, g, b;
    long
        dist,
        dist1;
    short
        mode,
        c, cr, cg, cb, pr, pg, pb, dr, dg, db;

    if( !y ) {
        /* Initialize the error buffers */
        memset( ErrRed, 0, ScreenWidth*sizeof(short) );
        memset( ErrGreen, 0, ScreenWidth*sizeof(short) );
        memset( ErrBlue, 0, ScreenWidth*sizeof(short) );
    }

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];

            /* Error diffusion from above */
            r += ErrRed[j];
            g += ErrGreen[j];
            b += ErrBlue[j];
            if( r < 0 ) r = 0;
            if( g < 0 ) g = 0;
            if( b < 0 ) b = 0;
            if( r > 255 )       r = 255;
            if( g > 255 )       g = 255;
            if( b > 255 )       b = 255;

            /* Save results for next pass */
            NextRed[j] = r;
            NextGreen[j] = g;
            NextBlue[j] = b;

            /* Zero out error buffer */
            ErrRed[j] = ErrGreen[j] = ErrBlue[j] = 0;
        }

        ErrR = ErrG = ErrB = 0;
        pr = ColorMap[0]; pg = ColorMap[1]; pb = ColorMap[2];

        for( j = 0; j < w; j++ ) {
            /* Error diffusion from the left */
            r = NextRed[j] + ErrR;
            g = NextGreen[j] + ErrG;
            b = NextBlue[j] + ErrB;
            if( r < 0 ) r = 0;
            if( g < 0 ) g = 0;
            if( b < 0 ) b = 0;
            if( r > 255 )       r = 255;
            if( g > 255 )       g = 255;
            if( b > 255 )       b = 255;

            /* Find best color */
            c = ((r >> 6) << 4) | ((g >> 6) << 2) | (b >> 6);
            mode = IndexMap[c];
            cr = ColorMap[3*mode  ];
            cg = ColorMap[3*mode+1];
            cb = ColorMap[3*mode+2];
            dr = r - cr; dg = g - cg; db = b - cb;
            dist = dr*dr + dg*dg + db*db;

            dr = r & 3; dg = g - pg; db = b - pb;
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                dist = dist1;
                mode = 0x80 | (r>>2);
                cr = r & 0xFC; cg = pg; cb = pb;
            }

            dr = r - pr; dg = g & 3; db = b - pb;
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                dist = dist1;
                mode = 0xC0 | (g>>2);
                cr = pr; cg = g & 0xFC; cb = pb;
            }

            dr = r - pr; dg = g - pg; db = b & 3;
            dist1 = dr*dr + dg*dg + db*db;
            if( dist1 < dist ) {
                mode = 0x40 | (b>>2);
                cr = pr; cg = pg; cb = b & 0xFC;
            }

            OutLine[j] = mode;
            pr = cr; pg = cg; pb = cb;
            ErrR = r - cr;
            ErrG = g - cg;
            ErrB = b - cb;
            if( j ) {
                ErrRed[j-1] += ErrR/8;
                ErrGreen[j-1] += ErrG/8;
                ErrBlue[j-1] += ErrB/8;
            }
            /* Strong DOWN component to make up for HAM fringies */
            ErrRed[j] += ErrR/2;
            ErrGreen[j] += ErrG/2;
            ErrBlue[j] += ErrB/2;
            if( j < w ) {
                ErrRed[j+1] = ErrR/8;
                ErrGreen[j+1] = ErrG/8;
                ErrBlue[j+1] = ErrB/8;
            }
            ErrR -= ErrR/8 + ErrR/2 + ErrR/8;
            ErrG -= ErrG/8 + ErrG/2 + ErrG/8;
            ErrB -= ErrB/8 + ErrB/2 + ErrB/8;
        }
        WriteScanLine( OutLine, w, DisplayLeft, DisplayTop+i );
    }
    return 1;
}

/* ] */

/*********************** P96 showers [ *****************************/
/* Picasso96 - color image on truecolor display */
static int ShowP96rgb( unsigned char *Red,
                       unsigned char *Green,
                       unsigned char *Blue,
                       int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Green;
    tci.BlueData = Blue;

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

/* Picasso96 - greyscale on truecolor display */
static int ShowP96rgb2i( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Red;
    tci.BlueData = Red;

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowP96rgb2x( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;

    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            OutLine[j] = IndexMap[36*(r/43) + 6*(g/43) + (b/43)];
        }
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
    return 1;
}

static int ShowP96rgb2x_d( unsigned char *Red,
                           unsigned char *Green,
                           unsigned char *Blue,
                           int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;

    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER6(r,i,j);
            g = DITHER6(g,i,j);
            b = DITHER6(b,i,j);
            OutLine[j] = IndexMap[36*r + 6*g + b];
        }
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
    return 1;
}

static int ShowP96idx( unsigned char *Red,
                       unsigned char *Green,
                       unsigned char *Blue,
                       int w, int y, int mag   )
{
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    for( i = 0; i < w; i++ ) {
        OutLine[i] = IndexMap[Red[i]];
    }
    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;
    for (i = y, y += mag; i < y; i++) {
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowP96x2rgb( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i, x, r, g, b;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Green;
    tci.BlueData = Blue;

    for (i = 0; i < w; i++) {
        x = Red[i];
        r = ColorMap[3*x  ];
        g = ColorMap[3*x+1];
        b = ColorMap[3*x+2];
        Red[i] = r;
        Green[i] = g;
        Blue[i] = b;
    }

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowP96mono( unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    ri.Memory = (APTR) Red;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;
    for (i = y, y += mag; i < y; i++) {
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

/* ] */

/*********************** CGFX showers [ *****************************/
/* CGFX - color image on truecolor display */
static int ShowCGFXrgb( unsigned char *Red,
                       unsigned char *Green,
                       unsigned char *Blue,
                       int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Green;
    tci.BlueData = Blue;

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

/* CGFX - greyscale on truecolor display */
static int ShowCGFXrgb2i( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Red;
    tci.BlueData = Red;

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowCGFXrgb2x( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;

    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            OutLine[j] = IndexMap[36*(r/43) + 6*(g/43) + (b/43)];
        }
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
    return 1;
}

static int ShowCGFXrgb2x_d( unsigned char *Red,
                           unsigned char *Green,
                           unsigned char *Blue,
                           int w, int y, int mag   )
{
    short
        i, j, r, g, b;
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;

    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;

    for( i = y, y += mag; i < y; i++ ) {
        for( j = 0; j < w; j++ ) {
            r = Red[j];
            g = Green[j];
            b = Blue[j];
            r = DITHER6(r,i,j);
            g = DITHER6(g,i,j);
            b = DITHER6(b,i,j);
            OutLine[j] = IndexMap[36*r + 6*g + b];
        }
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
    return 1;
}

static int ShowCGFXidx( unsigned char *Red,
                       unsigned char *Green,
                       unsigned char *Blue,
                       int w, int y, int mag   )
{
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    for( i = 0; i < w; i++ ) {
        OutLine[i] = IndexMap[Red[i]];
    }
    ri.Memory = (APTR) OutLine;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;
    for (i = y, y += mag; i < y; i++) {
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowCGFXx2rgb( unsigned char *Red,
                         unsigned char *Green,
                         unsigned char *Blue,
                         int w, int y, int mag   )
{
    struct TrueColorInfo
        tci;
    struct RastPort
        *rp = Win->RPort;
    int
        i, x, r, g, b;

    tci.PixelDistance = 1;
    tci.BytesPerRow = w;
    tci.RedData = Red;
    tci.GreenData = Green;
    tci.BlueData = Blue;

    for (i = 0; i < w; i++) {
        x = Red[i];
        r = ColorMap[3*x  ];
        g = ColorMap[3*x+1];
        b = ColorMap[3*x+2];
        Red[i] = r;
        Green[i] = g;
        Blue[i] = b;
    }

    for (i = y, y += mag; i < y; i++) {
        p96WriteTrueColorData( &tci, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

static int ShowCGFXmono( unsigned char *Red,
                        unsigned char *Green,
                        unsigned char *Blue,
                        int w, int y, int mag   )
{
    struct RenderInfo
        ri;
    struct RastPort
        *rp = Win->RPort;
    int
        i;

    ri.Memory = (APTR) Red;
    ri.BytesPerRow = w;
    ri.pad = 0;
    ri.RGBFormat = RGBFB_CLUT;
    for (i = y, y += mag; i < y; i++) {
        p96WritePixelArray( &ri, 0, 0, rp, DisplayLeft, DisplayTop+i, w, 1);
    }
}

/* ] */

static unsigned char
    FillIndex[8][16];

#define COOKPAT( Pat ) \
    switch( GrayDepth ) { \
    case 8 : IBits7( (unsigned char *)FillIndex, Pat+56, 128 ); \
    case 7 : IBits6( (unsigned char *)FillIndex, Pat+48, 128 ); \
    case 6 : IBits5( (unsigned char *)FillIndex, Pat+40, 128 ); \
    case 5 : IBits4( (unsigned char *)FillIndex, Pat+32, 128 ); \
    case 4 : IBits3( (unsigned char *)FillIndex, Pat+24, 128 ); \
    case 3 : IBits2( (unsigned char *)FillIndex, Pat+16, 128 ); \
    case 2 : IBits1( (unsigned char *)FillIndex, Pat+ 8, 128 ); \
    case 1 : IBits0( (unsigned char *)FillIndex, Pat   , 128 ); \
    }

void GetHAMFill( int r, int g, int b, unsigned short *Pat )
{
    int
        i, j;

    if( GrayDepth == 6 ) {
        r >>= 4;        g >>= 4;        b >>= 4;
        for( i = 0; i < 15; i += 3 ) {
            FillIndex[0][i  ] = 0x20 | r;
            FillIndex[0][i+1] = 0x30 | g;
            FillIndex[0][i+2] = 0x10 | b;
        }
        FillIndex[0][15] = 0x20 | r;
        for( i = 1; i < 8; i++ ) {
            for( j = 0; j < 16; j++ ) {
                FillIndex[i][j] = FillIndex[0][j];
            }
        }
    }
    else {
        r >>= 2;        g >>= 2;        b >>= 2;
        for( i = 0; i < 15; i += 3 ) {
            FillIndex[0][i  ] = 0x80 | r;
            FillIndex[0][i+1] = 0xC0 | g;
            FillIndex[0][i+2] = 0x40 | b;
        }
        FillIndex[0][15] = 0x80 | r;
        for( i = 1; i < 8; i++ ) {
            for( j = 0; j < 16; j++ ) {
                FillIndex[i][j] = FillIndex[0][j];
            }
        }
    }

    COOKPAT( Pat );
}


void GetIndexFill( int Index, unsigned short *Pat )
{
    int
        r, g, b,
        i, j;

    if( HamMode ) {
        r = Img->ColorMap[3*Index  ];
        g = Img->ColorMap[3*Index+1];
        b = Img->ColorMap[3*Index+2];
        GetHAMFill( r, g, b, Pat );
        return;
    }
    else if( CurrBrowse == CMD_SHOWGREY ) {
        r = Img->ColorMap[3*Index  ];
        g = Img->ColorMap[3*Index+1];
        b = Img->ColorMap[3*Index+2];
        GetGreyFill( RGB_TO_I(r,g,b), Pat );
        return;
    }
    else if( Img->CmapSize > (1<<GrayDepth) ) {
        r = Img->ColorMap[3*Index  ];
        g = Img->ColorMap[3*Index+1];
        b = Img->ColorMap[3*Index+2];
        GetRGBFill( r, g, b, Pat );
        return;
    }

    Index = IndexMap[Index];
    for( i = 0; i < 8; i++ ) {
        for( j = 0; j < 8; j++ ) {
            FillIndex[i][j] = FillIndex[i][j+8] = Index;
        }
    }
    COOKPAT( Pat );
}


void GetGreyFill( int Grey, unsigned short *Pat )
{
    int
        i, j, n;

    if( CurrBrowse == CMD_SHOWCOLOR ) {
        GetRGBFill( Grey, Grey, Grey, Pat );
        return;
    }

    if( DoDither ) {
        switch( GrayDepth ) {
        case 1 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER2(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 2 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER4(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 3 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER8(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 4 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER16(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 5 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER32(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 6 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER64(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 7 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    n = IndexMap[ DITHER128(Grey,i,j) ];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 8 :
            n = IndexMap[ Grey ];
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        }
    }
    else {
        n = IndexMap[ Grey >> (8 - GrayDepth) ];
        for( i = 0; i < 8; i++ ) {
            for( j = 0; j < 8; j++ ) {
                FillIndex[i][j] = FillIndex[i][j+8] = n;
            }
        }
    }
    COOKPAT( Pat );
}


void GetRGBFill( int R, int G, int B, unsigned short *Pat )
{
    int
        dr, dg, db,
        i, j, n;

    if( HamMode ) {
        GetHAMFill( R, G, B, Pat );
        return;
    }
    else if( CurrBrowse == CMD_SHOWGREY ) {
        GetGreyFill( RGB_TO_I(R,G,B), Pat );
        return;
    }

    if( DoDither ) {
        switch( GrayDepth ) {
        case 4 :
#if 1
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER2(R,i,j);
                    dg = DITHER4(G,i,j);
                    db = DITHER2(B,i,j);
                    n = IndexMap[(dr<<3)|(dg<<1)|db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
#endif
        case 3 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER2(R,i,j);
                    dg = DITHER2(G,i,j);
                    db = DITHER2(B,i,j);
                    n = IndexMap[(dr?4:0)|(dg?2:0)|db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 5 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER3(R,i,j);
                    dg = DITHER3(G,i,j);
                    db = DITHER3(B,i,j);
                    n = IndexMap[9*dr + 3*dg + db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 6 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER4(R,i,j);
                    dg = DITHER4(G,i,j);
                    db = DITHER4(B,i,j);
                    n = IndexMap[16*dr + 4*dg + db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 7 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER5(R,i,j);
                    dg = DITHER5(G,i,j);
                    db = DITHER5(B,i,j);
                    n = IndexMap[25*dr + 5*dg + db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        case 8 :
            for( i = 0; i < 8; i++ ) {
                for( j = 0; j < 8; j++ ) {
                    dr = DITHER6(R,i,j);
                    dg = DITHER6(G,i,j);
                    db = DITHER6(B,i,j);
                    n = IndexMap[36*dr + 6*dg + db];
                    FillIndex[i][j] = FillIndex[i][j+8] = n;
                }
            }
            break;
        }
    }
    else {
        switch( GrayDepth ) {
        case 4 :
#if 1
            n  = (R > 127) ? 8 : 0;
            n |= (G/64) << 1;
            n |= (B > 127) ? 1 : 0;
            n = IndexMap[n];
            break;
#endif
        case 3 :
            n  = (R > 127) ? 4 : 0;
            n |= (G > 127) ? 2 : 0;
            n |= (B > 127) ? 1 : 0;
            n = IndexMap[n];
            break;
        case 5 :
            n = IndexMap[9*(R/86) + 3*(G/86) + (B/86)];
            break;
        case 6 :
            n = IndexMap[16*(R/64) + 4*(G/64) + (B/64)];
            break;
        case 7 :
            n = IndexMap[25*(R/52) + 5*(G/52) + (B/52)];
            break;
        case 8 :
            n = IndexMap[36*(R/43) + 6*(G/43) + (B/43)];
            break;
        }
        for( i = 0; i < 8; i++ ) {
            for( j = 0; j < 8; j++ ) {
                FillIndex[i][j] = FillIndex[i][j+8] = n;
            }
        }
    }
    COOKPAT( Pat );
}


static int DeadKeyConvert( struct IntuiMessage *msg, UBYTE *buff, int size )
{
    static struct InputEvent
        ievent = { NULL, IECLASS_RAWKEY, 0, 0, 0 };

    if( msg->Class != RAWKEY )          return 0;

    ievent.ie_Code = msg->Code;
    ievent.ie_Qualifier = msg->Qualifier;
    ievent.ie_position.ie_addr = *((APTR *)msg->IAddress);
    return RawKeyConvert( &ievent, buff, size, 0L );
}


/* Browse parameters */
static int
    (*GetColors)( Image *, unsigned char *, unsigned char *, unsigned char *,
                        int, int, int, int ),
    (*ShowColors)( unsigned char *, unsigned char *, unsigned char *,
                        int, int, int ),
    Width, Height;      /* Size of window */
static Image
    *CurrImg;           /* Current image */


void TermBrowse( void )
{
    CurrImg = 0;
}


static void SetShow( int Command )
{
    switch( Command ) {
    case CMD_SHOWCOLOR :
        if( RtgMode == RTG_MODE_P96 ) {
            if( RtgDepth == 8 ) {
                if( DoDither ) {
                    ShowColors = ShowP96rgb2x_d;
                }
                else {
                    ShowColors = ShowP96rgb2x;
                }
            }
            else {
                ShowColors = ShowP96rgb;
            }
        }
        else if( RtgMode == RTG_MODE_CGFX ) {
            if( RtgDepth == 8 ) {
                if( DoDither ) {
                    ShowColors = ShowCGFXrgb2x_d;
                }
                else {
                    ShowColors = ShowCGFXrgb2x;
                }
            }
            else {
                ShowColors = ShowCGFXrgb;
            }
        }
        else if( HamMode ) {
            if( DoDither ) {
                if( GrayDepth == 6 )    ShowColors = ShowHAM6D;
                else                    ShowColors = ShowHAM8D;
            }
            else {
                if( GrayDepth == 6 )    ShowColors = ShowHAM6;
                else                    ShowColors = ShowHAM8;
            }
        }
        else if( DoDither ) {
            switch( GrayDepth ) {
            case 3 :    ShowColors = ShowRGB3D;         break;
            case 4 :    ShowColors = ShowRGB4D;         break;
            case 5 :    ShowColors = ShowRGB5D;         break;
            case 6 :    ShowColors = ShowRGB6D;         break;
            case 7 :    ShowColors = ShowRGB7D;         break;
            case 8 :    ShowColors = ShowRGB8D;         break;
            }
        }
        else {
            switch( GrayDepth ) {
            case 3 :    ShowColors = ShowRGB3;          break;
            case 4 :    ShowColors = ShowRGB4;          break;
            case 5 :    ShowColors = ShowRGB5;          break;
            case 6 :    ShowColors = ShowRGB6;          break;
            case 7 :    ShowColors = ShowRGB7;          break;
            case 8 :    ShowColors = ShowRGB8;          break;
            }
        }
        break;
    case CMD_SHOWGREY :
        if( RtgMode == RTG_MODE_P96 ) {
            if( RtgDepth == 8 ) {
                ShowColors = ShowP96mono;
            }
            else {
                ShowColors = ShowP96rgb2i;
            }
        }
        else if( RtgMode == RTG_MODE_CGFX ) {
            if( RtgDepth == 8 ) {
                ShowColors = ShowCGFXmono;
            }
            else {
                ShowColors = ShowCGFXrgb2i;
            }
        }
        else if( DoDither ) {
            switch( GrayDepth ) {
            case 1 :    ShowColors = ShowMono1D;        break;
            case 2 :    ShowColors = ShowMono2D;        break;
            case 3 :    ShowColors = ShowMono3D;        break;
            case 4 :    ShowColors = ShowMono4D;        break;
            case 5 :    ShowColors = ShowMono5D;        break;
            case 6 :    ShowColors = ShowMono6D;        break;
            case 7 :    ShowColors = ShowMono7D;        break;
            case 8 :    ShowColors = ShowMono8D;        break;
            }
        }
        else {
            switch( GrayDepth ) {
            case 1 :    ShowColors = ShowMono1;         break;
            case 2 :    ShowColors = ShowMono2;         break;
            case 3 :    ShowColors = ShowMono3;         break;
            case 4 :    ShowColors = ShowMono4;         break;
            case 5 :    ShowColors = ShowMono5;         break;
            case 6 :    ShowColors = ShowMono6;         break;
            case 7 :    ShowColors = ShowMono7;         break;
            case 8 :    ShowColors = ShowMono8D;        break;
            }
        }
        break;
    default :
        if( RtgMode == RTG_MODE_P96 ) {
            if( RtgDepth == 8 ) {
                ShowColors = ShowP96idx;
            }
            else {
                ShowColors = ShowP96x2rgb;
            }
        }
        else if( RtgMode == RTG_MODE_CGFX ) {
            if( RtgDepth == 8 ) {
                ShowColors = ShowCGFXidx;
            }
            else {
                ShowColors = ShowCGFXx2rgb;
            }
        }
        else {
            ShowColors = ShowCmap;
        }
        break;
    }
}

static int FindIntense( int Intens )
{
    int
        i, G, D, N;

    N = 0;
    G = RGB_TO_I(ColorMap[0],ColorMap[1],ColorMap[2]);
    D = Intens - G;
    if( D < 0 ) D = -D;

    for( i = 0; i < NumColors; i++ ) {
        G = RGB_TO_I(ColorMap[3*i],ColorMap[3*i+1],ColorMap[3*i+2]);
        G -= Intens;
        if( G < 0 )     G = -G;
        if( G < D ) {
            D = G;
            N = i;
        }
    }
    return N;
}

static void SetupFills( void )
{
    int
        i;

    /* Initialize the fill patterns */
    if( Img ) {
        switch( Img->ImageType ) {
        case IMG_RGB :
            GetRGBFill( PaintColor0, PaintColor1, PaintColor2, FillPats[0] );
            break;
        case IMG_MONO :
            for( i = 0; i < 256; i++ ) {
                GetGreyFill( i, FillPats[i] );
            }
            break;
        case IMG_BILEVEL :
        case IMG_CMAP :
            for( i = 0; i < Img->CmapSize; i++ ) {
                GetIndexFill( i, FillPats[i] );
            }
            break;
        }
    }
    UpdateFill();
}


int InitBrowse( Image *Img, int Command )
{
    unsigned char
        SaveMap[4*3];
    unsigned long
        r, g, b;
    int
        Remap[4],
        i, j, m;

    if( !OpenUp() )     return 0;
    if( !Img || (Img->ImageType == IMG_UNDEF) ) return 1;

    if(         !HamMode &&
                (Command == CMD_SHOWCOLOR) &&
                ((Img->ImageType == IMG_BILEVEL) ||
                 (Img->ImageType == IMG_CMAP))  )
    {
        if( Img->CmapSize <= (1<<GrayDepth) ) {
            Command = -GrayDepth;
        }
    }

    SetShow( Command );
    CommandSave = Command;

    switch( Command ) {
    case CMD_SHOWCOLOR :
        GetColors = GetColor;
        switch( GrayDepth ) {
        case 4 :
            for( i = 0; i < 16; i++ ) {
                ColorMap[3*i  ] = (i & 8) ? 255 : 0;
                ColorMap[3*i+1] = 85*((i & 6) >> 1);
                ColorMap[3*i+2] = (i & 1) ? 255 : 0;
            }
            NumColors = 16;
            break;
        case 3 :
            for( i = 0; i < 8; i++ ) {
                ColorMap[3*i  ] = (i & 4) ? 255 : 0;
                ColorMap[3*i+1] = (i & 2) ? 255 : 0;
                ColorMap[3*i+2] = (i & 1) ? 255 : 0;
            }
            NumColors = 8;
            break;
        case 5 :
            for( i = 0; i < 27; i++ ) {
                r = i / 9;
                g = (i % 9) / 3;
                b = i % 3;
                ColorMap[3*i  ] = 127*r;
                ColorMap[3*i+1] = 127*g;
                ColorMap[3*i+2] = 127*b;
            }
            NumColors = 27;
            break;
        case 6 :
            if( HamMode ) {
                for( i = 0; i < 16; i++ ) {
                    ColorMap[3*i  ] = MapMap[3*i  ];
                    ColorMap[3*i+1] = MapMap[3*i+1];
                    ColorMap[3*i+2] = MapMap[3*i+2];
                }
                NumColors = 16;
            }
            else {
                for( i = 0; i < 64; i++ ) {
                    r = i / 16;
                    g = (i % 16) / 4;
                    b = i % 4;
                    ColorMap[3*i  ] = 85*r;
                    ColorMap[3*i+1] = 85*g;
                    ColorMap[3*i+2] = 85*b;
                }
                NumColors = 64;
            }
            break;
        case 7 :
            for( i = 0; i < 125; i++ ) {
                r = i / 25;
                g = (i % 25) / 5;
                b = i % 5;
                ColorMap[3*i  ] = (255*r+2)/4;
                ColorMap[3*i+1] = (255*g+2)/4;
                ColorMap[3*i+2] = (255*b+2)/4;
            }
            NumColors = 125;
            break;
        case 8 :
            if( HamMode ) {
                for( i = 0; i < 64; i++ ) {
                    r = i / 16;
                    g = (i % 16) / 4;
                    b = i % 4;
                    ColorMap[3*i  ] = 85*r;
                    ColorMap[3*i+1] = 85*g;
                    ColorMap[3*i+2] = 85*b;
                }
                NumColors = 64;
            }
            else {
                for( i = 0; i < 216; i++ ) {
                    r = i / 36;
                    g = (i % 36) / 6;
                    b = i % 6;
                    ColorMap[3*i  ] = (255*r+2)/5;
                    ColorMap[3*i+1] = (255*g+2)/5;
                    ColorMap[3*i+2] = (255*b+2)/5;
                }
                NumColors = 216;
            }
            break;
        }
        break;
    case CMD_SHOWGREY :
        GetColors = GetGray;
        if( (ScreenShades < 256) && (GrayDepth == 5) ) {
            /* Kludge to handle ECS 32-color mode (only 4 bits of color...) */
            ColorMap[0] = ColorMap[1] = ColorMap[2] = 0;
            ColorMap[3] = ColorMap[4] = ColorMap[5] = 0;
            for( i = 1; i < 16; i++ ) {
                ColorMap[6*i  ] = 17*(i-1);
                ColorMap[6*i+1] = 17*i;
                ColorMap[6*i+2] = 17*i;
                ColorMap[6*i+3] = 17*i;
                ColorMap[6*i+4] = 17*i;
                ColorMap[6*i+5] = 17*i;
            }
        }
        else {
            m = (1<<GrayDepth) - 1;
            for( i = 0; i <= m; i++ ) {
                g = (255*i + m/2) / m;
                ColorMap[3*i] = ColorMap[3*i+1] = ColorMap[3*i+2] = g;
            }
        }
        NumColors = 1 << GrayDepth;
        break;
    default :
        /* Placemarker from above */
        if( Img->ImageType == IMG_BILEVEL ) {
            GetColors = GetBilevel;
        }
        else {
            GetColors = GetCmap;
        }
        for( i = 0; i < Img->CmapSize; i++ ) {
            ColorMap[3*i  ] = Img->ColorMap[3*i  ];
            ColorMap[3*i+1] = Img->ColorMap[3*i+1];
            ColorMap[3*i+2] = Img->ColorMap[3*i+2];
        }
        NumColors = Img->CmapSize;
        break;
    }

    /* Initialize the colors */
    for( i = 0; i < 256; i++ ) {
        IndexMap[i] = i;
    }

    if( RtgDepth > 8 ) {
        /* No remapping */
    }
    else if( !HamMode && (NumColors <= ((1 << GrayDepth)-4)) ) {
        /* Simply shift all the colors up by 4 */
        for( i = NumColors + 3; i > 3; i-- ) {
            ColorMap[3*i  ] = ColorMap[3*i-12];
            ColorMap[3*i+1] = ColorMap[3*i-11];
            ColorMap[3*i+2] = ColorMap[3*i-10];
        }
        for( i = 0; i < 4; i++ ) {
            ColorMap[3*i  ] = DefaultPalette[3*i  ];
            ColorMap[3*i+1] = DefaultPalette[3*i+1];
            ColorMap[3*i+2] = DefaultPalette[3*i+2];
        }
        for( i = 0; i < 256; i++ ) {
            IndexMap[i] += 4;
        }
        NumColors += 4;
    }
    else {
        /* Set up an index map */
        if( (Command == CMD_SHOWGREY) && (GrayDepth < 3) ) {
            /* TBD: This peeks directly at the UI colors.  Bad, bad... */
            if( GrayDepth == 1 ) {
                IndexMap[0] = 1;
                IndexMap[1] = 2;
            }
            else {
                IndexMap[0] = 1;
                IndexMap[1] = 3;
                IndexMap[2] = 0;
                IndexMap[3] = 2;
            }
            for( i = 0; i < 4; i++ ) {
                ColorMap[3*i  ] = ColorMap[3*i+1] =
                                ColorMap[3*i+2] = DefaultPalette[3*i];
            }
            NumColors = 4;
        }
        else {
            /* Find UI colors */
            for( i = 0; i < 4; i++ ) {
                Remap[i] = FindIntense( DefaultPalette[3*i+1] );
            }

            /* Check to see if remapping is not 1 to 1 */
            m = 1;
            for( i = 0; i < 4; i++ ) {
                for( j = 0; j < i; j++ ) {
                    if( Remap[i] == Remap[j] )  m = 0;
                }
            }

            if( m ) {
                /* We have a valid mapping.  Set it up. */

                /* Save old color entries */
                for( i = 0; i < 4; i++ ) {
                    SaveMap[3*i  ] = ColorMap[3*Remap[i]  ];
                    SaveMap[3*i+1] = ColorMap[3*Remap[i]+1];
                    SaveMap[3*i+2] = ColorMap[3*Remap[i]+2];
                }

                /* Squeeze them out of the color table */
                for( i = j = NumColors - 1; j >= 0; j-- ) {
                    for( m = 0; m < 4; m++ ) {
                        if( Remap[m] == j ) {
                            break;
                        }
                    }
                    if( m >= 4 ) {
                        /* We want to keep this color */
                        ColorMap[3*i  ] = ColorMap[3*j  ];
                        ColorMap[3*i+1] = ColorMap[3*j+1];
                        ColorMap[3*i+2] = ColorMap[3*j+2];
                        IndexMap[j] = i;
                        i--;
                    }
                    else {
                        IndexMap[j] = m;
                    }
                }

                /* Put them in the first 4 entries */
                for( i = 0; i < 4; i++ ) {
                    ColorMap[3*i  ] = SaveMap[3*i  ];
                    ColorMap[3*i+1] = SaveMap[3*i+1];
                    ColorMap[3*i+2] = SaveMap[3*i+2];
                }
            }
        }
    }

    SetupFills();

    if( SysVers < VERSION_3_0 ) {
        for( i = 0; i < NumColors; i++ ) {
            r = ColorMap[3*i  ] >> 4;
            g = ColorMap[3*i+1] >> 4;
            b = ColorMap[3*i+2] >> 4;
            SetRGB4( &Scr->ViewPort, i, r, g, b );
        }
    }
    else {
        for( i = 0; i < NumColors; i++ ) {
            r = ColorMap[3*i  ] * 0x01010101U;
            g = ColorMap[3*i+1] * 0x01010101U;
            b = ColorMap[3*i+2] * 0x01010101U;
            SetRGB32( &Scr->ViewPort, i, r, g, b );
        }
    }

    /* Width/height of displayed area */
    if( XZoom < 0 ) {
        Width = DisplayWidth * -XZoom;
    }
    else {
        Width = DisplayWidth / XZoom;
    }
    if( YZoom < 0 ) {
        Height = DisplayHeight * -YZoom;
    }
    else {
        Height = DisplayHeight / YZoom;
    }

    if( Width > Img->Width )    Width = Img->Width;
    if( Height > Img->Height )  Height = Img->Height;

    CurrImg = Img;

    NeedRefresh = 1;
    return 1;
}


struct IntuiMessage *Refresh( void )
{
    struct IntuiMessage
        *Msg;
    int
        x, y, w, h,
        i, yz, inc;

    if( !CurrImg )      return 0;

    if( PicX < 0 )      PicX = 0;
    if( PicY < 0 )      PicY = 0;
    if( (PicX + Width) >= CurrImg->Width ) {
        PicX = CurrImg->Width - Width;
    }
    if( (PicY + Height) >= CurrImg->Height ) {
        PicY = CurrImg->Height - Height;
    }

    SetAPen( Win->RPort, 0 );

    if( XZoom < 0 )     x = Width / -XZoom;
    else                x = XZoom*Width;
    if( YZoom < 0 )     y = Height / -YZoom;
    else                y = YZoom*Height;

    if( x < DisplayWidth ) {
        RectFill( Win->RPort, DisplayLeft + x, DisplayTop,
                                ScreenWidth - 1, ScreenHeight - 1 );
    }
    if( y < DisplayHeight ) {
        RectFill( Win->RPort, DisplayLeft, DisplayTop + y,
                                ScreenWidth - 1, ScreenHeight - 1 );
    }

    if( YZoom < 0 ) {
        yz = 1;
        inc = -YZoom;
    }
    else {
        yz = YZoom;
        inc = 1;
    }

    if( XZoom < 0 ) {
        w = Width / -XZoom;
    }
    else {
        w = Width * XZoom;
    }

    for( i = 0; i < Height; i += inc ) {
        (*GetColors)( CurrImg, OutRed, OutGreen, OutBlue,
                                Width, PicX, PicY+i, XZoom );
        (*ShowColors)( OutRed, OutGreen, OutBlue,
                                w, (yz*i)/inc, yz );

        Msg = (struct IntuiMessage *)GetMsg( Win->UserPort );
        if( Msg ) {
            switch( Msg->Class ) {
            case MOUSEMOVE :
                /* Ignore mousemoves */
                break;
            case RAWKEY :
                if( Msg->Code < 0x80 )          return Msg;
                break;
            case MOUSEBUTTONS :
                if( Msg->Code == SELECTDOWN )   return Msg;
                break;
            default :
                return Msg;
            }
            ReplyMsg( (void *)Msg );
        }
    }
    return 0;
}


int ZoomIn( int x, int y )
{
    if( !XZoom || !YZoom || !CurrImg )  return 0;
    if( (XZoom < MZ) && (YZoom < MZ) ) {
        /* Adjust pixel position */
        if( XZoom < 0 ) {
            PicX += (x - DisplayLeft) * -XZoom - Width / 4;
        }
        else {
            PicX += (x - DisplayLeft) / XZoom - Width / 4;
        }
        if( YZoom < 0 ) {
            PicY += (y - DisplayTop) * -YZoom - Height / 4;
        }
        else {
            PicY += (y - DisplayTop) / YZoom - Height / 4;
        }
        if( PicX < 0 )  PicX = 0;
        if( PicY < 0 )  PicY = 0;

        /* Zoom in */
        if( XZoom == -2 ) {
            XZoom = 1;
        }
        else if( XZoom < 0 ) {
            XZoom /= 2;
        }
        else {
            XZoom *= 2;
        }
        if( YZoom == -2 ) {
            YZoom = 1;
        }
        else if( YZoom < 0 ) {
            YZoom /= 2;
        }
        else {
            YZoom *= 2;
        }

        /* Set new parameters */
        if( XZoom < 0 ) {
            Width = DisplayWidth * -XZoom;
        }
        else {
            Width = DisplayWidth / XZoom;
        }
        if( YZoom < 0 ) {
            Height = DisplayHeight * -YZoom;
        }
        else {
            Height = DisplayHeight / YZoom;
        }

        /* Clip */
        if( Width > CurrImg->Width )    Width = CurrImg->Width;
        if( Height > CurrImg->Height )  Height = CurrImg->Height;
        if( CurrImg->Width <= (PicX + Width) ) {
            PicX = CurrImg->Width - Width;
        }
        if( CurrImg->Height <= (PicY + Height) ) {
            PicX = CurrImg->Height - Height;
        }
        PaintCancel( 0 );
        return 1;
    }
    return 0;
}


int ZoomOut( void )
{
    if( (XZoom > -MZ) && (YZoom > -MZ) ) {
        if( XZoom == 1 ) {
            XZoom = -2;
        }
        else if( XZoom < 0 ) {
            XZoom *= 2;
        }
        else {
            XZoom /= 2;
        }
        if( YZoom == 1 ) {
            YZoom = -2;
        }
        else if( YZoom < 0 ) {
            YZoom *= 2;
        }
        else {
            YZoom /= 2;
        }
        PicX -= Width / 2;
        PicY -= Height / 2;
        if( XZoom < 0 ) {
            Width = DisplayWidth * -XZoom;
        }
        else {
            Width = DisplayWidth / XZoom;
        }
        if( YZoom < 0 ) {
            Height = DisplayHeight * -YZoom;
        }
        else {
            Height = DisplayHeight / YZoom;
        }
        if( Width > CurrImg->Width )    Width = CurrImg->Width;
        if( Height > CurrImg->Height )  Height = CurrImg->Height;
        PaintCancel( 0 );
        return 1;
    }
    return 0;
}


int HandleKey( struct IntuiMessage *Msg )
{
    int
        n, Changed;
    static char
        Buff[16];

    if( !CurrImg )      return 0;

    Changed = 0;
    n = DeadKeyConvert( Msg, Buff, 16 );
    if( n == 1 ) {
        switch( Buff[0] ) {
        case ' ' :
            Changed = 1;
            break;
        case 'x' : case 'X' :
            if( XZoom < MZ ) {
                if( XZoom == -2 )       XZoom = 1;
                else if( XZoom < 0 )    XZoom /= 2;
                else                    XZoom *= 2;

                if( XZoom < 0 ) Width = DisplayWidth * -XZoom;
                else            Width = DisplayWidth / XZoom;
                if( Width > CurrImg->Width )    Width = CurrImg->Width;
                Changed = 1;
            }
            break;
        case 'y' : case 'Y' :
            if( YZoom < MZ ) {
                if( YZoom == -2 )       YZoom = 1;
                else if( YZoom < 0 )    YZoom /= 2;
                else                    YZoom *= 2;

                if( YZoom < 0 ) Height = DisplayHeight * -YZoom;
                else            Height = DisplayHeight / YZoom;
                if( Height > CurrImg->Height )  Height = CurrImg->Height;
                Changed = 1;
            }
            break;
        case 'i' : case 'I' : case '>' : case '+' :
            Changed = ZoomIn(   DisplayLeft + DisplayWidth / 2,
                                DisplayTop + DisplayHeight / 2 );
            break;
        case 'o' : case 'O' : case '<' : case '-' :
            Changed = ZoomOut();
            break;
        case 'g' : case 'G' :
            if( HamMode )       break;
            if( CurrBrowse == CMD_SHOWGREY ) {
                if(     (GrayDepth > 2) ||
                        (Img->CmapSize && (Img->CmapSize <= (1<<GrayDepth))) )
                {
                    CurrBrowse = CMD_SHOWCOLOR;
                }
            }
            else {
                CurrBrowse = CMD_SHOWGREY;
            }
            InitBrowse( CurrImg, CurrBrowse );
            NeedRefresh = 1;
            break;
        case 'd' : case 'D' :
            DoDither = !DoDither;
            SetShow( CommandSave );
            SetupFills();
            Changed = 1;
            break;
        case 27 : /* ESC */
            PaintCancel( -1 );
            if( PaintCmd == PAINT_BRUSH )       PaintCursor( CURS_PAINT );
            break;
        }
    }
    else {
        switch( Msg->Code ) {
        case LARROW :
            if( XZoom < 0 )     PicX -= DisplayWidth * (-2*XZoom);
            else                PicX -= DisplayWidth / (2*XZoom);
            Changed = 1;
            break;
        case RARROW :
            if( XZoom < 0 )     PicX += DisplayWidth * (-2*XZoom);
            else                PicX += DisplayWidth / (2*XZoom);
            Changed = 1;
            break;
        case UARROW :
            if( YZoom < 0 )     PicY -= DisplayHeight * (-2*YZoom);
            else                PicY -= DisplayHeight / (2*YZoom);
            Changed = 1;
            break;
        case DARROW :
            if( YZoom < 0 )     PicY += DisplayHeight * (-2*YZoom);
            else                PicY += DisplayHeight / (2*YZoom);
            Changed = 1;
            break;
        }
    }

    return Changed;
}

void SetIndex( int Index, int r, int g, int b )
{
    if( !Img || (Img->ImageType != IMG_CMAP) )  return;
    Img->ColorMap[3*Index  ] = r;
    Img->ColorMap[3*Index+1] = g;
    Img->ColorMap[3*Index+2] = b;
    GetIndexFill( Index, FillPats[Index] );
    if( Index == PaintColor0 ) {
        UpdateFill();
    }
    if( (CurrBrowse == CMD_SHOWCOLOR) && (Img->CmapSize <= (1<<GrayDepth)) ) {
        Index = IndexMap[Index];
        ColorMap[3*Index  ] = r;
        ColorMap[3*Index+1] = g;
        ColorMap[3*Index+2] = b;
        if( SysVers >= VERSION_3_0 ) {
            SetRGB32( &Scr->ViewPort, Index,
                        r*0x01010101, g*0x01010101, b*0x01010101 );
        }
        else {
            SetRGB4( &Scr->ViewPort, Index, r>>4, g>>4, b>>4 );
        }
    }
}

/*** EOF display.c ***/
