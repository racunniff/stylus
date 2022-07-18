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
/* Kludge kludge kludge kludge */
#define CLIB_MATHFFP_PROTOS_H
#define CLIB_MATHTRANS_PROTOS_H

long SPFieee( long );
long SPTieee( long );

#include "globals.h"
#include "dr2d.h"

#define FFPBUG  1

static void
    *Out;
static float
    XDiv, YDiv;
static struct POLYstruct
    POLY;

static int BeginPOLY( int Color, int Closed, float Weight )
{
    long
        ID, t;
    static struct ATTRstruct
        ATTR = { FT_COLOR, JT_BEVEL, 0, 0, 0, 0, 0, 0.0 };

    /* ATTR chunk */
    ATTR.FillValue = ATTR.EdgeValue = Color;
    if( Closed ) {
        ATTR.EdgePattern = 0;
        ATTR.EdgeThick = 0.0;
    }
    else {
        ATTR.EdgePattern = 1;
        Weight /= YDiv;
#ifdef FFP
# if FFPBUG
        t = SPTieee( *(long *)&Weight );
        ATTR.EdgeThick = *(float *)&t;
# else
        ATTR.EdgeThick = SPTieee( Weight );
# endif
#else
        ATTR.EdgeThick = Weight;
#endif
    }
    if( EnterTag( Out, ID_ATTR ) < 0 ) return 0;
    if( WriteTagData( Out, (char *)&ATTR, sizeof(ATTR) ) < 0 ) return 0;
    if( ExitTag( Out ) < 0 ) return 0;

    /* CPLY chunk */
    ID = Closed ? ID_CPLY : ID_OPLY;
    POLY.NumPoints = 0;
    if( EnterTag( Out, ID ) < 0 )       return 0;
    if( WriteTagData( Out, (char *)&POLY, sizeof(POLY) ) < 0 ) return 0;
    return 1;
}


static int WritePOLY( float *Poly, int Size )
{
    float
        FX, FY;
#ifdef FFP
    long
        LX, LY;
#endif
    int
        i, n;
    static long
        Ind[2] = {DR2D_IND, DR2D_MOVETO};


    if( POLY.NumPoints ) {
        /* Add a MOVETO (TBD: If the first is a CURVETO, merge it) */
        if( ((long *)Poly)[0] == DR2D_IND ) {
            ((long *)Poly)[1] |= DR2D_MOVETO;
        }
        else {
            POLY.NumPoints++;
            if( WriteTagData( Out, (char *)Ind, sizeof(Ind) ) < 0 ) {
                return 0;
            }
        }
    }
    POLY.NumPoints += Size;

    for( i = 0; i < Size; i++ ) {
        if( ((long *)Poly)[2*i] == DR2D_IND ) {
            if( WriteTagData( Out, (char *)&Poly[2*i], 2*sizeof(IEEE) ) < 0 ) {
                return 0;
            }
        }
        else {
            FX = Poly[2*i]; FY = Poly[2*i+1];
            FX /= XDiv;     FY /= YDiv;
#ifdef FFP
# if FFPBUG
            LX = SPTieee( *(long *)&FX );
            LY = SPTieee( *(long *)&FY );
            if( WriteTagData( Out, (char *)&LX, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
            if( WriteTagData( Out, (char *)&LY, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
# else
            FX = SPTieee( FX );
            FY = SPTieee( FY );
            if( WriteTagData( Out, (char *)&FX, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
            if( WriteTagData( Out, (char *)&FY, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
# endif
#else
            if( WriteTagData( Out, (char *)&FX, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
            if( WriteTagData( Out, (char *)&FY, sizeof(IEEE) ) < 0 ) {
                return 0;
            }
#endif
        }
    }
    return 1;
}


static int EndPOLY( void )
{
    if( !POLY.NumPoints ) {
        if( PopTag( Out ) < 0 )         return 0;
        return 1;
    }

    if( RewriteTagData( Out, (char *)&POLY, sizeof(POLY) ) < 0 ) return 0;
    if( ExitTag( Out ) < 0 ) return 0;
    return 1;
}


static int InitDR2D( Image *Img, char *Name )
{
    long
        XDPI, YDPI,
        DR2D = ID_DR2D;
    struct DRHDstruct
        DRHD;
#ifdef FFP
    long
        t;
#endif

    static struct LAYRstruct
        LAYR = { 0, "Default", LAYR_ACTIVE|LAYR_DISPLAYED, 0 };
    static struct DASHstruct
        DASH = { 1, 0 };
    int
        i;

    /* This code breaks horribly under SC 6.0 on:
     * if( Img->XDPI && Img->YDPI ) {
     *     XDiv = Img->XDPI;
     *     YDiv = Img->YDPI;
     * }
     * TBD: Report this to SAS
     */

    XDPI = Img->XDPI; YDPI = Img->YDPI;
    if( XDPI && YDPI ) {
        XDiv = XDPI;
        YDiv = YDPI;
    }
    else {
        XDiv = 72.0;
        YDiv = 72.0;
    }

    Out = OpenTagFile( Name, "w+" );
    if( !Out ) {
        Error( "Cannot open output file", "OK" );
        return 0;
    }

    /* FORM DR2D */
    if( WriteTagData( Out, (char *)&DR2D, 4 ) < 0 )
        goto Error;

    /* DRHD */
    if( EnterTag( Out, ID_DRHD ) < 0 )
        goto Error;
    DRHD.p_xmin = DRHD.p_ymin = 0;
    DRHD.p_xmax = Img->Width / XDiv;
    DRHD.p_ymax = Img->Height / YDiv;
#ifdef FFP
# if FFPBUG
    t = SPTieee( *(long *)&DRHD.p_xmax );
    DRHD.p_xmax = *(float *)&t;
    t = SPTieee( *(long *)&DRHD.p_ymax );
    DRHD.p_ymax = *(float *)&t;
# else
    DRHD.p_xmax = SPTieee( DRHD.p_xmax );
    DRHD.p_ymax = SPTieee( DRHD.p_ymax );
# endif
#endif

    if( WriteTagData( Out, (char *)&DRHD, sizeof(DRHD) ) < 0 )
        goto Error;
    if( ExitTag( Out ) < 0 )
        goto Error;

    /* CMAP */
    if( EnterTag( Out, ID_CMAP ) < 0 )
        goto Error;
    if( Img->ImageType == IMG_MONO ) {
        for( i = 0; i < 256; i++ ) {
            if( PutTagByte( Out, i ) < 0 )
                goto Error;
            if( PutTagByte( Out, i ) < 0 )
                goto Error;
            if( PutTagByte( Out, i ) < 0 )
                goto Error;
        }
    }
    else {
        if( WriteTagData( Out, (char *)Img->ColorMap, 3*Img->CmapSize ) < 0 )
            goto Error;
    }
    if( ExitTag( Out ) < 0 )
        goto Error;

    /* LAYR */
    if( EnterTag( Out, ID_LAYR ) < 0 )
        goto Error;
    if( WriteTagData( Out, (char *)&LAYR, sizeof(LAYR) ) < 0 )
        goto Error;
    if( ExitTag( Out ) < 0 )
        goto Error;

    /* DASH */
    if( EnterTag( Out, ID_DASH ) < 0 )
        goto Error;
    if( WriteTagData( Out, (char *)&DASH, sizeof(DASH) ) < 0 )
        goto Error;
    if( ExitTag( Out ) < 0 )
        goto Error;

    return 1;

Error :
    return 0;
}


static int TermDR2D( void )
{
    /* Close DR2D */
    if( ExitTag( Out ) < 0 )    goto Error;
    /* Close file */
    if( CloseTagFile( Out ) < 0 )       goto Error;
    return 1;

Error :
    return 0;
}

    
struct OutMod
    DR2Dmod = {
        BeginPOLY,
        WritePOLY,
        EndPOLY,
        InitDR2D,
        TermDR2D
    };

/*** EOF dr2d.c ***/
