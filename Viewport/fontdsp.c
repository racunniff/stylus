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
#include "ofnt.h"
#include <ctype.h>

/*#define UNIX*/

#ifdef AMIGA
#  define FONT_DIR      "PV_Type"
#  define PATH1_SEP     ":"
#  define PATH2_SEP     "/"
#  define GETENV( x )   ((char *)0)
#endif

#ifdef UNIX
#  define FONT_DIR      "."
#  define PATH1_SEP     "/"
#  define PATH2_SEP     "/"
#  define GETENV        getenv
   char *getenv();
#endif

#ifdef MSDOS
#  define FONT_DIR      "."
#  define PATH1_SEP     "/"
#  define PATH2_SEP     "/"
#  define GETENV        getenv
   char *getenv();
#endif

        /***************************************************************\
        *                                                               *
        *       fnt_open( style, name ) - Opens the font with the       *
        *       given style and name, and returns the font.             *
        *                                                               *
        \***************************************************************/

static int
    _f_EdgeType, _f_EdgeVal, _f_EdgeJoin,
    _f_FillType, _f_FillVal;
static float
    _fnt_xmin, _fnt_xmax, _fnt_ymin, _fnt_ymax,
    _f_EdgeWidth;
static struct FORMstruct
    FORMchunk;
static struct OFHDstruct
    OFHDchunk;
static struct CHDFstruct
    CHDFchunk;
extern int
    SplinePixels,
    NumInterp;
static int (*Renderer)( int vp, int ch, float sine, float cosine,
                        float slantsine, float slantcosine,
                        float xpos, float ypos, float xscale, float yscale,
                        Font *font,
                        int (*render)( int, float *, int, int,
                                        int, int, int, float,
                                        int, int ) );

static int
    fnt_read( FILE *, Font * );


Font *fnt_open( char *name )
{
    FILE
        *font_file;
    Font
        *font;
    int
        i;

    font_file = fopen( name, "r" );
    if( !font_file ) {
        return 0;
    }

    if( (font = (Font *)nalloc( sizeof( Font ) )) == (Font *)0 ) {
        fclose( font_file );
        return (Font *)0;
    }
    for( i = 0; i < 224; i++ ) {
        font->Data[i].NumPoints = 0;
        font->Data[i].Points = 0;
    }
    font->Desc.StdEncoding = 1;

    i = fnt_read( font_file, font );
    if( i < 0 ) {
        Error( "fnt_read: %d", (char *)i );
        fclose( font_file );
        nfree( (char *)font );
        return (Font *)0;
    }

    fclose( font_file );
    return font;
}

        /***************************************************************\
        *                                                               *
        *       fnt_close( font ) - closes and frees the specifed       *
        *       font.                                                   *
        *                                                               *
        \***************************************************************/

void fnt_close( Font *font )
{
    int
        i;

    for( i = 0; i < 224; i++ ) {
        if( font->Data[i].NumPoints ) {
            nfree( (char *)font->Data[i].Points );
        }
    }
    nfree( font );
}


void fnt_save(  int *EdgeType, int *EdgeVal, int *EdgeJoin, float *EdgeWidth,
                int *FillType, int *FillVal )
{
    *EdgeType = _f_EdgeType;
    *EdgeVal = _f_EdgeVal;
    *EdgeJoin = _f_EdgeJoin;
    *FillType = _f_FillType;
    *FillVal = _f_FillVal;
    *EdgeWidth = _f_EdgeWidth;
}


void fnt_style( int EdgeType, int EdgeVal, int EdgeJoin, float EdgeWidth,
                int FillType, int FillVal )
{
    _f_EdgeType = EdgeType;
    _f_EdgeVal = EdgeVal;
    _f_EdgeJoin = EdgeJoin;
    _f_FillType = FillType;
    _f_FillVal = FillVal;
    _f_EdgeWidth = EdgeWidth;
}


static int fnt_extent(  int vp, int ch, float sine, float cosine,
                        float slantsine, float slantcosine,
                        float xpos, float ypos, float xscale, float yscale,
                        Font *font,
                        int (*render)( int, float *, int, int,
                                        int, int, int, float,
                                        int, int ) )
{
    float
        tx, ty,
        x, y, rad,
        TPoints[8],
        *Points;
    int
        i, n;

    if( (ch < 0) || (ch > 223) )        return 0;

    n = font->Data[ch].NumPoints;
    Points = font->Data[ch].Points;
    if( !n ) {
        x = 0.;
        y = font->Desc.FontBot;
        tx = font->Desc.FontWidth;
        ty = font->Desc.FontTop;
        TPoints[0] = x;         TPoints[1] = y;
        TPoints[2] = x;         TPoints[3] = ty;
        TPoints[4] = tx;        TPoints[5] = ty;
        TPoints[6] = tx;        TPoints[7] = y;
        Points = TPoints;
        n = 4;
    }

    /* Scale, slant, rotate, and translate the char */
    for( i = 0; i < n; i++ ) {
        if( !GET_IND( Points, i ) ) {
            /* Scale... */
            x = (xscale)*(Points[2*i]);
            y = (yscale)*(Points[2*i+1]);

            /* Slant... */
            rad = (y)/(slantcosine);
            x += (rad)*(slantsine);

            /* Rotate and translate... */
            tx = xpos + (x)*(cosine) + (y)*(sine);
            ty = ypos - (y)*(cosine) + (x)*(sine);

            /* Copy bounds */
            if( tx < _fnt_xmin )        _fnt_xmin = tx;
            if( tx > _fnt_xmax )        _fnt_xmax = tx;
            if( ty < _fnt_ymin )        _fnt_ymin = ty;
            if( ty > _fnt_ymax )        _fnt_ymax = ty;
        }
    }
    return 0;
}


static int CharRender(  int vp, int ch, float sine, float cosine,
                        float slantsine, float slantcosine,
                        float xpos, float ypos, float xscale, float yscale,
                        Font *font      )
{
    float
        Coords[6];
    void
        *Res;
    Driver
        D;

    /* See if it's a downloadable font */
    if( font->Desc.FontID < 0 )         return 0;

    /* See if the fill is OK */
    if( _f_FillType != F_COLOR )        return 0;

    /* See if the edge is OK */
    if( (_f_EdgeType != E_NONE) &&
        ((_f_EdgeWidth > 0.) || (_f_EdgeVal != _f_FillVal)) )
    {
        return 0;
    }

    /* For now, can only render non-slanted, non-rotated characters */
    if( (sine != 0.) || (cosine != 1.) ||
        (slantsine != 0.) || (slantcosine != 1.) )
    {
        return 0;
    }

    /* Now we can render it! */
    Coords[0] = xpos;
    Coords[1] = ypos;
    Coords[2] = 0;
    Coords[3] = 0;
    Coords[4] = xscale;
    Coords[5] = yscale;
    (void)_vp_usercoords( vp, Coords, 3, (int16 **)&Res );
    D = _VP_List[vp].vp_gdev;
    (*D->SetPolyType)( D, F_COLOR, _f_FillVal, E_NONE );
    geta4();
    (*D->DrawChar)( D, ch+' ', font->Desc.FontID, Res );
    geta4();
    nfree( Res );
    return 1;
}


static int fnt_render(  int vp, int ch, float sine, float cosine,
                        float slantsine, float slantcosine,
                        float xpos, float ypos, float xscale, float yscale,
                        Font *font,
                        int (*render)( int, float *, int, int,
                                        int, int, int, float,
                                        int, int ) )
{
    float
        xmin, ymin, xmax, ymax,
        x1, y1, x2, y2,
        x, y, rad,
        *Points,
        *NewPoints;
    int
        i, p0, r, n;

    if( (ch < 0) || (ch > 223) )        return 0;
    if( _VP_List[vp].vp_gdev->DeviceCaps & DC_TEXT ) {
        /* See if we can render it as a character */
        if( CharRender( vp, ch, sine, cosine,
                                slantsine, slantcosine,
                                xpos, ypos, xscale, yscale,
                                font ) )
        {
            return 0;
        }
    }

    n = font->Data[ch].NumPoints;
    Points = font->Data[ch].Points;
    if( !n )                            return 0;

    NewPoints = (float *)nalloc( 2*n*sizeof(float) );
    if( !NewPoints )                    return -1;

    r = 0;

    /* Scale, slant, rotate, and translate the char */
    xmin = ymin = 1000000.;
    xmax = ymax = -1000000.;
    for( i = 0; i < n; i++ ) {
        if( GET_IND( Points, i ) ) {
            NewPoints[2*i] = Points[2*i];
            NewPoints[2*i+1] = Points[2*i+1];
        }
        else {
            /* Scale... */
            x = (xscale)*(Points[2*i]);
            y = (yscale)*(Points[2*i+1]);

            /* Slant... */
            rad = (y)/(slantcosine);
            x += (rad)*(slantsine);

            /* Rotate and translate... */
            NewPoints[2*i] = xpos + (x)*(cosine) + (y)*(sine);
            NewPoints[2*i+1] = ypos - (y)*(cosine) + (x)*(sine);

            /* Copy bounds */
            if( NewPoints[2*i] < xmin )         xmin = NewPoints[2*i];
            if( NewPoints[2*i] > xmax )         xmax = NewPoints[2*i];
            if( NewPoints[2*i+1] < ymin )       ymin = NewPoints[2*i+1];
            if( NewPoints[2*i+1] > ymax )       ymax = NewPoints[2*i+1];
        }
    }

    /* Compare bounding boxes */
    if( CheckTextBounds ) {
        x1 = _VP_List[vp].vp_x1 - _VP_List[vp].vp_xoff;
        y1 = _VP_List[vp].vp_y1 - _VP_List[vp].vp_yoff;
        x2 = _VP_List[vp].vp_x2 - _VP_List[vp].vp_xoff;
        y2 = _VP_List[vp].vp_y2 - _VP_List[vp].vp_yoff;
        if( x1 > x2 )   { x = x1; x1 = x2; x2 = x; };
        if( y1 > y2 )   { y = y1; y1 = y2; y2 = y; };
        if(     (xmin > x2) || (ymin > y2) || (xmax < x1) || (ymax < y1) ) {
            goto EndRender;
        }
    }

    /* Render the char */
    for( i = p0 = 0; i < n; i++ ) {
        if( GET_IND( NewPoints, i ) ) {
            if( GET_FLG( NewPoints, i ) & IND_STROKE ) {
                r = (*render)( vp, NewPoints + 2*p0, i - p0, 0,
                                _f_EdgeType, _f_EdgeVal, _f_EdgeJoin, _f_EdgeWidth,
                                _f_FillType, _f_FillVal );
                if( r < 0 )     goto EndRender;
                CLR_FLG( NewPoints, i, IND_STROKE );
                p0 = i;
            }
            else if( GET_FLG( NewPoints, i ) & IND_FILL ) {
                r = (*render)( vp, NewPoints + 2*p0, i - p0, 1,
                                _f_EdgeType, _f_EdgeVal, _f_EdgeJoin, _f_EdgeWidth,
                                _f_FillType, _f_FillVal );
                if( r < 0 )     goto EndRender;
                CLR_FLG( NewPoints, i, IND_FILL );
                p0 = i;
            }
        }
    }

EndRender:
    nfree( NewPoints );
    return r;
}


#define ID2(a,b)        (((a)<<8)|(b))
#define MAXPARM         64

static int GetEscape( unsigned char **Str, char *Parm )
{
    char
        *s, *t;
    int
        ch,
        N, Res;

    s = *Str;
    if( *s == '\\' ) {
        *Str = s + 1;
        *Parm = 0;
        return '\\';
    }

    /* Get the escape code */
    N = *s++;
    Res = *s++;
    if( !N || !Res )    return 0;

    if( isupper(Res) )  Res = tolower(Res);
    if( isupper(N) )    N = tolower(N);
    Res |= N << 8;

    /* Get the args */
    if( *s != '(' ) {
        *Str = s;
        *Parm = 0;
        return Res;
    }

    s++;
    t = Parm;
    N = 0;
    while( 1 ) {
        ch = *s++;
        if( !ch ) {
            /* Unexpected end of string */
            return 0;
        }
        else if( ch == ')' ) {
            /* End of parameter list */
            break;
        }
        else if( N < (MAXPARM-1) ) {
            /* Accumulate parameters */
            *t++ = ch;
            N++;
        }
    }

    *t = 0;
    *Str = s;
    return Res;
}


void fnt_checkfonts( unsigned char *str, void (*check)( char * ) )
{
    int
        Cmd;
    static char
        Parm[MAXPARM];

    while( *str ) {
        if( *str == '\\' ) {
            Cmd = GetEscape( &str, Parm );
            if( !Cmd )  return;
            switch( Cmd ) {
            case ID2('f','n') :
                (*check)( Parm );
                break;
            }
        }
        else {
            str++;
        }
    }
}


int fnt_strpath(        int vp,
                        float *path, int nump,
                        float xscale, float yscale,
                        unsigned char *str,
                        Font *font,
                        int (*render)(int, float *, int,
                                int, int, int, int, float,
                                int, int) )
{
    static char
        Parm[MAXPARM];
    int
        numflat, r;
    float
        angle, *flat, dist,
        sine, cosine, width, adjust,
        tx, ty,
        currx, curry;
    int
        Cmd,
        OldSplinePixels, OldNumInterp,
        ch, currp;

    if( !font ) {
        return 0;
    }

    if( !Renderer )     Renderer = fnt_render;

    OldSplinePixels = SplinePixels;     OldNumInterp = NumInterp;
    SplinePixels = 0;                   NumInterp = 20;

    xscale = (xscale)/(font->Desc.FontWidth);
    yscale = (yscale)/(font->Desc.FontTop - font->Desc.FontBot);

    numflat = _vp_flatten( vp, path, nump, 0, &flat );
    /* Get the first point */
    currx = flat[0];    curry = flat[1];

    /* Skip initial escape sequences */
    while( *str == '\\' ) {
        str++;
        Cmd = GetEscape( &str, Parm );
        if( Cmd == '\\' ) {
            str--;
            break;
        }
        else if( !Cmd ) {
            r = 0;
            goto EndRender;
        }
    }

    /* Get the first character */
    ch = *str++;

    /* Get next escape sequences */
    adjust = 0.;
    while( *str == '\\' ) {
        str++;
        Cmd = GetEscape( &str, Parm );
        if( Cmd == ID2('h','m') ) {
            adjust = ( atof( Parm ) ) / 72;
        }
        else if( Cmd == '\\' ) {
            str -= 2;
            break;
        }
        else if( !Cmd ) {
            r = 0;
            goto EndRender;
        }
    }
    if( (ch < 32) || (ch > 255) ) {
        ch = ' ';
    }
    ch -= 32;
    if( font->Data[ch].NumPoints )
        width = ( xscale)*(font->Data[ch].Width );
    else
        width = ( xscale)*(font->Desc.FontWidth );
    if( width < 0 )     width = -width;
    width += adjust;

    r = 0;

    for( currp = 0; currp < numflat; currp++ ) {
        if( GET_IND( flat, currp ) ) {
            currx = flat[2*currp+2];    curry = flat[2*currp+3];
            continue;
        }
        tx = flat[2*currp] - currx;     ty = flat[2*currp+1] - curry;
        dist = sqrtf(tx*tx + ty*ty);

        if( dist >= width ) {
            /* Render the character(s) */
            angle = i_atan2( ty, tx );
            sine = isin( angle ); cosine = icos( angle );

            while( dist >= width ) {
                if( xscale < 0 ) {
                    r = (*Renderer)( vp, ch, sine, cosine,
                                0., 1.,
                                flat[2*currp], flat[2*currp+1],
                                xscale, yscale, font, render );
                }
                else {
                    r = (*Renderer)( vp, ch, sine, cosine,
                                0., 1.,
                                currx, curry,
                                xscale, yscale, font, render );
                }
                if( r < 0 )     goto EndRender;

                dist -= width;
                currx += ( width)*(cosine );
                curry += ( width)*(sine );

                /* Get next character */
                ch = *str++;
                if( !ch ) {
                    /* All done with the string! */
                    r = 0;
                    goto EndRender;
                }

                adjust = 0.;
                while( *str == '\\' ) {
                    str++;
                    Cmd = GetEscape( &str, Parm );
                    if( Cmd == ID2('h','m') ) {
                        adjust = ( atof( Parm ) ) / 72;
                    }
                    else if( Cmd == '\\' ) {
                        str--;
                        break;
                    }
                    else if( !Cmd ) {
                        r = 0;
                        goto EndRender;
                    }
                }
                if( (ch < 32) || (ch > 255) ) {
                    ch = ' ';
                }
                ch -= 32;

                /* Get the next series of parameters */
                if( font->Data[ch].NumPoints )
                    width = ( xscale)*(font->Data[ch].Width );
                else
                    width = ( xscale)*(font->Desc.FontWidth );
                if( width < 0 ) width = -width;
                width += adjust;
            }
            currx = flat[2*currp];      curry = flat[2*currp+1];
        }
    }

EndRender :
    /* All done with the path! */
    nfree( flat );
    SplinePixels = OldSplinePixels;
    NumInterp = OldNumInterp;
    return r;
}


int fnt_str(    int vp, float xpos, float ypos, float angle,
                        float xsize, float ysize,
                        unsigned char *str, Font *font,
                        int (*render)(int, float *, int,
                                int, int, int, int, float,
                                int, int) )
{
    static char
        Parm[MAXPARM];
    float
        aspect, fw, fh,
        xscale, yscale,
        hspace, vspace, wspace, extra,
        startx, starty,
        xinc, yinc,
        rotsine, rotcosine, rotangle,
        slantsine, slantcosine, slantangle,
        sine, cosine, width;
    int
        Cmd,
        r, ch;
    ProjFont
        NewFont;

    if( !font ) {
        return 0;
    }

    if( !Renderer )     Renderer = fnt_render;

    sine = isin( angle );       cosine = icos( angle );
    rotsine = sine;             rotcosine = cosine;
    slantsine = 0.;     slantcosine = 1.;

    xinc = -(ysize)*(sine);     yinc = (ysize)*(cosine);
    startx = xpos;              starty = ypos;

    fw = font->Desc.FontWidth;
    fh = font->Desc.FontTop - font->Desc.FontBot;

    xscale = (xsize)/(fw );
    yscale = (ysize)/(fh );
    aspect = (xsize)/(ysize);

    hspace = vspace = wspace = 0.;

    while( *str ) {
        ch = *str++;
        if( ch == '\n' ) {
            startx += xinc;     starty += yinc;
            xpos = startx;      ypos = starty;
            continue;
        }
        else if( ch == '\\' ) {
            Cmd = GetEscape( &str, Parm );
            if( !Cmd )  return 0;
            if( Cmd != '\\' ) {
                switch( Cmd ) {
                case ID2('c','n') :
                    /* Character number */
                    ch = atoi( Parm );
                    break;

                case ID2('n','l') :
                    /* Newline */
                    startx += xinc;     starty += yinc;
                    xpos = startx;      ypos = starty;
                    break;

                case ID2('h','m') :
                    /* Horizontal motion */
                    width = ( atof( Parm ) ) / 72;
                    xpos += ( width)*(cosine );
                    ypos += ( width)*(sine );
                    break;

                case ID2('v','m') :
                    /* Vertical motion */
                    width = ( atof( Parm ) ) / 72;
                    xpos -= ( width)*(sine );
                    ypos -= ( width)*(cosine );
                    break;

                case ID2('r','o') :
                    /* Rotate */
                    rotangle = angle + ( atof( Parm ) );
                    rotsine = isin(rotangle);
                    rotcosine = icos(rotangle);
                    break;

                case ID2('s','l') :
                    /* Slant */
                    slantangle = ( atof( Parm ) );
                    if( slantangle < -75. )     slantangle = -75.;
                    if( slantangle > 75. )              slantangle = 75.;
                    slantsine = isin(slantangle);
                    slantcosine = icos(slantangle);
                    break;

                case ID2('f','n') :
                    /* Font Name */
                    NewFont = GetFontByName( Parm );
                    if( !NewFont )      break;
                    if( !NewFont->FontData )    break;
                    font = NewFont->FontData;
                    fw = font->Desc.FontWidth;
                    fh = font->Desc.FontTop - font->Desc.FontBot;
                    xscale = (xsize)/(fw );
                    yscale = (ysize)/(fh );
                    break;

                case ID2('f','s') :
                    /* Fill Style */
                    _f_FillType = atoi( Parm );
                    break;

                case ID2('f','v') :
                    /* Fill Value */
                    _f_FillVal = atoi( Parm );
                    break;

                case ID2('e','s') :
                    /* Edge Style */
                    _f_EdgeType = atoi( Parm );
                    break;

                case ID2('e','v') :
                    /* Edge Value */
                    _f_EdgeVal = atoi( Parm );
                    break;

                case ID2('e','w') :
                    /* Edge weight */
                    _f_EdgeWidth = ( atof( Parm) ) / 72;
                    break;

                case ID2('p','s') :
                    /* Point size */
                    ysize = ( atof( Parm ) ) / 72;
                    xsize = (ysize)*(aspect);

                    xinc = -(ysize)*(sine);
                    yinc = (ysize)*(cosine);

                    xscale = (xsize)/(fw);
                    yscale = (ysize)/(fh);
                    break;

                case ID2('a','r') :
                    /* Aspect ratio */
                    aspect = ( atof( Parm ) ) / 2;
                    xsize = (ysize)*(aspect);

                    xinc = -(ysize)*(sine);
                    yinc = (ysize)*(cosine);

                    xscale = (xsize)/(fw);
                    yscale = (ysize)/(fh);
                    break;

                case ID2('h','s') :
                    /* Horizontal spacing */
                    hspace = ( atof( Parm ) ) / 72;
                    break;

                case ID2('v','s') :
                    /* Vertical spacing */
                    vspace = ( atof( Parm ) ) / 72;
                    xinc -= (vspace)*(sine);
                    yinc += (vspace)*(cosine);
                    break;

                case ID2('w','s') :
                    /* Word spacing */
                    wspace = ( atof( Parm ) ) / 72;
                    break;
                }

                if( Cmd != ID2('c','n') ) {
                    continue;   /* with while(*str) loop... */
                }
            }
        }

        if( (ch < 32) || (ch > 255) ) {
            /* TBD: Other ASCII control characters */
            continue;
        }

        if( ch == ' ' ) {
            extra = wspace;
        }
        else {
            extra = hspace;
        }

        ch -= 32;
        if( font->Data[ch].NumPoints )
            width = ( xscale)*(font->Data[ch].Width );
        else
            width = ( xscale)*(font->Desc.FontWidth );

        r = (*Renderer)( vp, ch, rotsine, rotcosine,
                        slantsine, slantcosine,
                        xpos, ypos, xscale, yscale,
                        font, render );
        if( r < 0 )     goto EndRender;

        width += extra;
        xpos += ( width)*(cosine );
        ypos += ( width)*(sine );
    }

EndRender :
    return r;
}


void fnt_bounds(        float xpos, float ypos, float angle,
                        float xscale, float yscale,
                        unsigned char *str, Font *font,
                        float *Points )
{
    float
        tx, ty,
        sine, cosine;

    _fnt_xmin = _fnt_xmax = xpos;
    _fnt_ymin = _fnt_ymax = ypos;

    Renderer = fnt_extent;
    (void)fnt_str( 0, xpos, ypos, 0., xscale, yscale, str, font, 0 );
    Renderer = fnt_render;

    /* Order in points is: xmin ymin xmax ymin xmax ymax xmin ymax */
    sine = isin( angle );       cosine = icos( angle );

    tx = _fnt_xmin - xpos; ty = _fnt_ymin - ypos;
    Points[0] = xpos + ( tx)*(cosine ) - ( ty)*(sine );
    Points[1] = ypos + ( ty)*(cosine ) + ( tx)*(sine );

    tx = _fnt_xmax - xpos; ty = _fnt_ymin - ypos;
    Points[2] = xpos + ( tx)*(cosine ) - ( ty)*(sine );
    Points[3] = ypos + ( ty)*(cosine ) + ( tx)*(sine );

    tx = _fnt_xmax - xpos; ty = _fnt_ymax - ypos;
    Points[4] = xpos + ( tx)*(cosine ) - ( ty)*(sine );
    Points[5] = ypos + ( ty)*(cosine ) + ( tx)*(sine );

    tx = _fnt_xmin - xpos; ty = _fnt_ymax - ypos;
    Points[6] = xpos + ( tx)*(cosine ) - ( ty)*(sine );
    Points[7] = ypos + ( ty)*(cosine ) + ( tx)*(sine );
}


static int fnt_read( FILE *f, Font *font )
{
    long
        ID, Size;
    static char
        Buff[2];
    int
        i, n, ch, np;
    long
        *LPoints;
    float
        *Points;

    n = fread( (char *)&FORMchunk, sizeof(struct FORMstruct), 1, f );
    if( n != 1 )                return -1;
    if( FORMchunk.ID != FORM ) {
        /* Not an OFNT. Try Type 1. */
        (void)fseek( f, 0L, 0 );
        return ReadType1( font, f );
    }

    n = fread( (char *)&ID, sizeof(long), 1, f );
    if( n != 1 )                return -3;
    if( ID != OFNT )            return -4;

    font->Desc.IsType1 = 0;

    Size = FORMchunk.Size - sizeof(long);
    while( Size > 0 ) {
        /* Read the form header */
        n = fread( (char *)&FORMchunk, sizeof(struct FORMstruct), 1, f );
        if( n != 1 )            return -5;
        Size -= sizeof(struct FORMstruct);

        switch( FORMchunk.ID ) {
        case OFHD :
            n = fread( (char *)&OFHDchunk, sizeof(struct OFHDstruct), 1, f );
            if( n != 1 )        return -6;
            Size -= sizeof(struct OFHDstruct);
            (void)strncpy( font->Desc.FontName, OFHDchunk.FontName, 31 );
            font->Desc.FontName[31] = 0;
            IEEEtoFLOAT( OFHDchunk.FontWidth, &font->Desc.FontWidth );
            IEEEtoFLOAT( OFHDchunk.FontTop, &font->Desc.FontTop );
            IEEEtoFLOAT( OFHDchunk.FontBot, &font->Desc.FontBot );
            break;

        case CHDF :
            /* Read the CHDF */
            n = fread( (char *)&CHDFchunk, sizeof(struct CHDFstruct), 1, f );
            if( n != 1 )        return -7;
            Size -= sizeof(struct CHDFstruct);

            ch = CHDFchunk.Ch;  np = CHDFchunk.NumPoints;

            /* Read the points in the CHDF */
            LPoints = nalloc( 2*sizeof(long)*np );
            Points = (float *)nalloc( 2*sizeof(float)*np );
            n = fread(  (char *)LPoints, 2*sizeof(long)*np, 1, f );
            if( n != 1 ) {
                nfree( LPoints );
                return -8;
            }
            Size -= 2*sizeof(long)*np;

            /* Transform the points to fixmath space */
            for( i = 0; i < np; i++ ) {
                if( LPoints[2*i] == OFNT_IND ) {
                    SET_IND( Points, i );
                    SET_FLG( Points, i, LPoints[2*i+1] );
                }
                else {
                    IEEEtoFLOAT( LPoints[2*i], Points + 2*i );
                    IEEEtoFLOAT( LPoints[2*i+1], Points + 2*i+1 );
                }
            }
            nfree( LPoints );

            /* Copy the data */
            if( (ch < 32) || (ch > 255) ) {
                nfree( Points );
                break;
            }

            ch -= 32;
            if( font->Data[ch].Points )
                nfree( font->Data[ch].Points );
            font->Data[ch].NumPoints = np;
            font->Data[ch].Points = Points;
            IEEEtoFLOAT( CHDFchunk.XWidth, &font->Data[ch].Width );
            break;

        default   :
            /* Eat the unknown chunk */
            for( i = 0; i < FORMchunk.Size; i += 2 ) {
                n = fread( Buff, 2, 1, f );
                if( n != 1 )    return -9;
                Size -= 2;
            }
        }
    }
    if( Size == 0 )     return 0;
    else                return -10;
}

/*** EOF fontdsp.c ***/
