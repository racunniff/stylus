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
#include <time.h>
#include "globals.h"
#include "dr2d.h"

#define OFFS_TITLE      2
#define OFFS_DATE       3
#define OFFS_BBOX       4

static float
    XDiv, YDiv,
    XMax, YMax;
static FILE
    *Out;
static int
    IsClosed;
static Image
    *OutImg;

static char
    *Header[] = {
        "%!PS-Adobe-2.0 EPSF-1.2\n",
        "%%Creator: Adobe Illustrator 88(TM) 1.0b2-\n",
        "%%%%Title: (%s)\n",
        "%%%%CreationDate: %s",
        "%%%%BoundingBox:0 0 %d %d\n",
        "%%DocumentProcSets: StylusProcs 0 0\n",
        "%%RealCreator: StylusTracer\n",
        "%%EndComments\n",
        "%%BeginProcSet: StylusProcs\n",
        "userdict /StylusProcs 50 dict dup begin put\n",

        /* Utilities */
        "/bd {bind def} bind def\n",
        "/xd {exch def} bd\n",
        "/ld {load def} bd\n",

        /* Initialization procs */
        "/initialize { StylusProcs begin } bd\n",
        "/terminate /end ld\n",

        /* Set up for cmykcolor, since it's not defined... */
        "/setcmykcolor where\n",
        "{ pop }\n",
        "{\n",
        " /as {\n",
        "   add dup 1.0 gt { pop 1.0 } if\n",
        "   neg 1.0 add\n",
        " } bd\n",
        " /setcmykcolor {\n",
        "   /kk xd /yy xd /mm xd /cc xd\n",
        "   cc kk as mm kk as yy kk as setrgbcolor\n",
        " }bd\n",
        "}ifelse\n",

        /* Path painting operators */
        "/f {_c _m _y _k setcmykcolor closepath fill} bd\n",
        "/s {_C _M _Y _K setcmykcolor closepath stroke} bd\n",
        "/S {_C _M _Y _K setcmykcolor stroke} bd\n",
        "/B {gsave f grestore s} bd\n",
        "/b {closepath gsave f grestore s} bd\n",
        "/n /newpath ld\n",

        /* Path creation operators */
        "/m /moveto ld\n",
        "/L /lineto ld\n",
        "/C /curveto ld\n",

        /* Attribute operators */
        "/w /setlinewidth ld\n",
        "/d /setdash ld\n",
        "/j /setlinejoin ld\n",
        "/J /setlinecap ld\n",
        "/k {/_k xd /_y xd /_m xd /_c xd} bd\n",        /* For fills */
        "/K {/_K xd /_Y xd /_M xd /_C xd} bd\n",        /* For strokes */
        "/g {1.0 exch sub /_k xd 0 /_c xd 0 /_m xd 0 /_y xd} bd\n",
        "/G {1.0 exch sub /_K xd 0 /_C xd 0 /_M xd 0 /_Y xd} bd\n",

        /* Clean up the prolog */
        "end\n",
        "%%EndProcSet\n",
        "%%EndProlog\n",
        "%%BeginSetup\n",
        "StylusProcs /initialize get exec\n",
        "%%EndSetup\n",
        "%%Note:\n",
        0
    },
    *Trailer[] = {
        "%%PageTrailer\n",
        "%%Trailer\n",
        "StylusProcs /terminate get exec\n",
        "showpage\n",
        "%%EOF\n",
        0
    };


#define min3(a,b,c)     ((a<b?a:b)<c?(a<b?a:b):c)

static int AIBegin( int Color, int Closed, float Width )
{
    float
        r, g, b,
        c, m, y, k;

    if( OutImg->ImageType == IMG_CMAP ) {
        r = OutImg->ColorMap[3*Color  ] / 255.0;
        g = OutImg->ColorMap[3*Color+1] / 255.0;
        b = OutImg->ColorMap[3*Color+2] / 255.0;
        c = 1.0 - r; m = 1.0 - g; y = 1.0 - b;
        k = min3( c, m, y );
        c -= k; m -= k; y -= k;
        if( Closed ) {
            fprintf( Out, "%g %g %g %g k\n", c, m, y, k );
        }
        else {
            fprintf( Out, "%g %g %g %g K\n", c, m, y, k );
            fprintf( Out, "%g w\n", Width );
        }
    }
    else {
        g = Color / 255.0;
        if( Closed ) {
            fprintf( Out, "%g g\n", g );
        }
        else {
            fprintf( Out, "%g G\n", g );
            fprintf( Out, "%g w\n", Width );
        }
    }
    IsClosed = Closed;
    return 1;
}


static int AIWrite( float *Poly, int Size )
{
    float
        X, Y,
        X1, Y1, X2, Y2, X3, Y3;
    int
        NextMove,
        i;

    NextMove = 1;
    for( i = 0; i < Size; i++ ) {
        if( ((long *)Poly)[2*i] == DR2D_IND ) {
            X = Poly[2*i+2] / XDiv;
            Y = YMax - Poly[2*i+3] / YDiv;
            if( NextMove ) {
                fprintf( Out, "%g %g m\n", X, Y );
                NextMove = 0;
            }
            else {
                fprintf( Out, "%g %g L\n", X, Y );
            }
            X1 = Poly[2*i+4] / XDiv;
            Y1 = YMax - Poly[2*i+5] / YDiv;
            X2 = Poly[2*i+6] / XDiv;
            Y2 = YMax - Poly[2*i+7] / YDiv;
            X3 = Poly[2*i+8] / XDiv;
            Y3 = YMax - Poly[2*i+9] / YDiv;
            fprintf( Out, "%g %g %g %g %g %g C\n", X1,Y1, X2,Y2, X3,Y3 );
            i += 4;
        }
        else {
            X = Poly[2*i] / XDiv;
            Y = YMax - Poly[2*i+1] / YDiv;
            if( NextMove ) {
                fprintf( Out, "%g %g m\n", X, Y );
                NextMove = 0;
            }
            else {
                fprintf( Out, "%g %g L\n", X, Y );
            }
        }
    }

    return 1;
}


static int AIEnd( void )
{
    if( IsClosed ) {
        fputs( "f\n", Out );
    }
    else {
        fputs( "S\n", Out );
    }
    return 1;
}


static int AIInit( Image *Img, char *Name )
{
    long
        tm,
        XDPI, YDPI;
    int
        i;

    OutImg = Img;

    Out = fopen( Name, "w" );
    if( !Out ) {
        Error( "Cannot open output file", "OK" );
        return 0;
    }

    XDPI = Img->XDPI; YDPI = Img->YDPI;
    if( XDPI && YDPI ) {
        XDiv = XDPI / 72.0;
        YDiv = YDPI / 72.0;
    }
    else {
        XDiv = YDiv = 1.0;
    }

    XMax = Img->Width / XDiv;
    YMax = Img->Height / YDiv;

    for( i = 0; Header[i]; i++ ) {
        switch( i ) {
        case OFFS_TITLE :
            fprintf( Out, Header[i], Name );
            break;
        case OFFS_DATE :
            time( &tm );
            fprintf( Out, Header[i], ctime( &tm ) );
            break;
        case OFFS_BBOX :
            fprintf( Out, Header[i], (int)(XMax + 0.5), (int)(YMax + 0.5) );
            break;
        default :
            fputs( Header[i], Out );
            break;
        }
    }
    return 1;
}


static int AITerm( void )
{
    int
        i;

    if( Out ) {
        for( i = 0; Trailer[i]; i++ ) {
            fputs( Trailer[i], Out );
        }
        fclose( Out );
    }
    Out = 0;
    return 1;
}


struct OutMod
    AImod = {
        AIBegin,
        AIWrite,
        AIEnd,
        AIInit,
        AITerm,
    };
