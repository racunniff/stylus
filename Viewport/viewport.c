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

/* TBD: Prototypes... */
void geta4( void );

/* Initial size of viewport list */
#define MAX_VP  16

static int
    NumVP = MAX_VP;
ViewPort
    *_VP_List;
float
    _clip_l, _clip_r,
    _clip_t, _clip_b;

int vp_create( Driver gfd, int x1, int y1, int x2, int y2 )
{
    int
        i, j;

    if( !_VP_List ) {
        _VP_List = nalloc( NumVP * sizeof( ViewPort ) );
        for( i = 0; i < NumVP; i++ ) {
            _VP_List[i].vp_opened = -1;
        }
    }

    for( i = 0; i < NumVP; i++ ) {
        if( _VP_List[i].vp_opened <= 0 ) {
            break;
        }
    }

    if( i >= NumVP ) {
        NumVP *= 2;
        _VP_List = nrealloc( _VP_List, NumVP * sizeof(ViewPort) );
        for( j = i; j < NumVP; j++ ) {
            _VP_List[j].vp_opened = -1;
        }
    }

    _VP_List[i].vp_opened = 1;
    _VP_List[i].dev_x1 = x1;    _VP_List[i].dev_y1 = y1;
    _VP_List[i].dev_x2 = x2;    _VP_List[i].dev_y2 = y2;
    _VP_List[i].vp_x1 = -10.;
    _VP_List[i].vp_y1 = 10.;
    _VP_List[i].vp_x2 = 10.;
    _VP_List[i].vp_y2 = -10.;
    _VP_List[i].vp_xoff = 0.;
    _VP_List[i].vp_yoff = 0.;
    _VP_List[i].dev_xdiff = x2 - x1;
    _VP_List[i].dev_ydiff = y2 - y1;
    _VP_List[i].vp_xdiff = 20.;
    _VP_List[i].vp_ydiff = -20.;
    _VP_List[i].vp_gdev = gfd;
    _VP_List[i].vp_cres = 20;
    _VP_List[i].vp_cliplen = 0;
    return i;
}


int _vp_bad( int vp )
{
    if( (vp < 0) || (vp >= MAX_VP) ) {
        return 1;
    }
    if( _VP_List[vp].vp_opened <= 0 ) {
        return 1;
    }
    return 0;
}


void vp_inquire( int vp, int16 *x1, int16 *y1, int16 *x2, int16 *y2 )
{
    if( _vp_bad( vp ) ) {
        return;
    }
    *x1 = _VP_List[vp].dev_x1;  *y1 = _VP_List[vp].dev_y1;
    *x2 = _VP_List[vp].dev_x2;  *y2 = _VP_List[vp].dev_y2;
}


void vp_destroy( int vp )
{
    if( _vp_bad( vp ) ) {
        return;
    }
    _VP_List[vp].vp_opened = 0;
}


void vp_scale( int vp, float x1, float y1, float x2, float y2 )
{
    if( _vp_bad( vp ) ) {
        return;
    }
    if( (x1 == x2) || (y1 == y2) ) {
        return;
    }
    _VP_List[vp].vp_x1 = x1; _VP_List[vp].vp_y1 = y1;
    _VP_List[vp].vp_x2 = x2; _VP_List[vp].vp_y2 = y2;
    _VP_List[vp].vp_xdiff = x2 - x1;
    _VP_List[vp].vp_ydiff = y2 - y1;
}


void vp_gtov( int vp, int sx, int sy, float *dx, float *dy )
{
    register float
        temp;

    if( _vp_bad( vp ) ) {
        return;
    }
    temp = sx - _VP_List[vp].dev_x1;
    *dx =               _VP_List[vp].vp_x1
                +       (_VP_List[vp].vp_xdiff * temp) / _VP_List[vp].dev_xdiff;

    temp = sy - _VP_List[vp].dev_y1;
    *dy =               _VP_List[vp].vp_y1
                +       (_VP_List[vp].vp_ydiff * temp) / _VP_List[vp].dev_ydiff;

    *dx -= _VP_List[vp].vp_xoff;
    *dy -= _VP_List[vp].vp_yoff;
}


void vp_vtog( int vp, float sx, float sy, int16 *dx, int16 *dy )
{
    register float
        temp;

    if( _vp_bad( vp ) ) {
        return;
    }
    sx += _VP_List[vp].vp_xoff;         sy += _VP_List[vp].vp_yoff;
    temp = (sx - _VP_List[vp].vp_x1) / _VP_List[vp].vp_xdiff;
    *dx = _VP_List[vp].dev_x1 + (int)rintf( _VP_List[vp].dev_xdiff * temp );

    temp = (sy - _VP_List[vp].vp_y1) / _VP_List[vp].vp_ydiff;
    *dy = _VP_List[vp].dev_y1 + (int)rintf( _VP_List[vp].dev_ydiff * temp );
}


static void _vp_setclip( int vp )
{
    if( _VP_List[vp].vp_x1 < _VP_List[vp].vp_x2 ) {
        _clip_l = _VP_List[vp].vp_x1 - _VP_List[vp].vp_xoff;
        _clip_r = _VP_List[vp].vp_x2 - _VP_List[vp].vp_xoff;
    }
    else {
        _clip_l = _VP_List[vp].vp_x2 - _VP_List[vp].vp_xoff;
        _clip_r = _VP_List[vp].vp_x1 - _VP_List[vp].vp_xoff;
    }

    if( _VP_List[vp].vp_y1 < _VP_List[vp].vp_y2 ) {
        _clip_b = _VP_List[vp].vp_y1 - _VP_List[vp].vp_yoff;
        _clip_t = _VP_List[vp].vp_y2 - _VP_List[vp].vp_yoff;
    }
    else {
        _clip_b = _VP_List[vp].vp_y2 - _VP_List[vp].vp_yoff;
        _clip_t = _VP_List[vp].vp_y1 - _VP_List[vp].vp_yoff;
    }
}


void vp_line( int vp, float x1, float y1, float x2, float y2 )
{
    int16
        dx1, dy1, dx2, dy2;

    if( _vp_bad( vp ) ) {
        return;
    }

    _vp_setclip( vp );

    if( _clipline( vp, x1, y1, x2, y2, &dx1, &dy1, &dx2, &dy2 ) ) {
        (*_VP_List[vp].vp_gdev->Line)(_VP_List[vp].vp_gdev,dx1,dy1,dx2,dy2);
        geta4();
    }
}


void vp_box( int vp, float x1, float y1, float x2, float y2, int close )
{
    float
        poly[8];
    int
        i, numd;
    int16
        dst[8],
        cx1, cy1, cx2, cy2;

    if( _vp_bad( vp ) ) {
        return;
    }

    poly[0] = x1;       poly[1] = y1;
    poly[2] = x1;       poly[3] = y2;
    poly[4] = x2;       poly[5] = y2;
    poly[6] = x2;       poly[7] = y1;

    _vp_setclip( vp );

    if( close ) {
        _polyclip( vp, poly, 4, dst, &numd );
        if( numd ) {
            (*_VP_List[vp].vp_gdev->Rectangle)( _VP_List[vp].vp_gdev,
                                dst[0], dst[1], dst[4], dst[5] );
            geta4();
        }
    }
    else {
        for( i = 0; i < 4; i++ ) {
            if( _clipline( vp,  poly[(2*i)%8],          poly[(2*i+1)%8],
                                poly[(2*i+2)%8],        poly[(2*i+3)%8],
                                &cx1, &cy1, &cx2, &cy2 ) )
            {
                (*_VP_List[vp].vp_gdev->Line)(_VP_List[vp].vp_gdev,
                                        cx1, cy1, cx2, cy2 );
                geta4();
            }
        }
    }
}


void vp_close( int vp, float *poly, int numpts )
{
    int
        i;
    float
        x1, y1;

    if( GET_IND( poly, 0 ) ) {
        x1 = poly[2]; y1 = poly[3];
    }
    else {
        x1 = poly[0]; y1 = poly[1];
    }

    for( i = 0; i < numpts; i++ ) {
        if( GET_IND( poly, i ) && (GET_FLG( poly, i ) & IND_MOVETO) ) {
            vp_line(vp,poly[2*i-2],poly[2*i-1],x1,y1);
            i++;
            x1 = poly[2*i];     y1 = poly[2*i+1];
        }
    }
    vp_line(vp,poly[2*numpts-2],poly[2*numpts-1],x1,y1);
}


static float
    *_vp_pxmin, *_vp_pymin,
    *_vp_pxmax, *_vp_pymax;


void vp_setminmax( float *xmin, float *ymin, float *xmax, float *ymax )
{
    _vp_pxmin = xmin;   _vp_pymin = ymin;
    _vp_pxmax = xmax;   _vp_pymax = ymax;

    if( xmin && ymin && xmax && ymax ) {
        *xmin = *ymin =  1e38;
        *xmax = *ymax = -1e38;
    }
}


void vp_poly( int vp, float *poly, int numpts, int close )
{
    int16
        *dst,
        cx1, cy1, cx2, cy2;
    int
        i, numd, p0, total;

    if( _vp_pxmin && _vp_pymin && _vp_pxmax && _vp_pymax ) {
        for( i = 0; i < numpts; i++ ) {
            if( !GET_IND( poly, i ) ) {
                if( poly[2*i] < *_vp_pxmin )    *_vp_pxmin = poly[2*i];
                if( poly[2*i] > *_vp_pxmax )    *_vp_pxmax = poly[2*i];
                if( poly[2*i+1] < *_vp_pymin )  *_vp_pymin = poly[2*i+1];
                if( poly[2*i+1] > *_vp_pymax )  *_vp_pymax = poly[2*i+1];
            }
        }
    }

    if( _vp_bad( vp ) ) {
        return;
    }

    if( close ) {
        dst = (int16 *)nalloc( numpts * 6 * sizeof( int16 ) );
        if( !dst ) {
            return;
        }
    }

    _vp_setclip( vp );

    if( close ) {
        p0 = total = 0;
        for( i = 0; i < numpts; i++ ) {
            if( GET_IND( poly, i ) ) {
                /* Add a new subpolygon */
                if( total > 0 ) {
                    dst[2*total] = -32768;      dst[2*total+1] = 0x2;
                    total++;
                }
                _polyclip( vp, poly+2*p0, i - p0, dst + 2*total, &numd );
                p0 = ++i;
                if( numd ) {
                    total += numd;
                }
                else {
                    if( total > 0 )     total--;
                }
            }
        }
        if( total > 0 ) {
            dst[2*total] = -32768;      dst[2*total+1] = 0x2;
            total++;
        }
        _polyclip( vp, poly+2*p0, numpts-p0, dst + 2*total, &numd );
        if( numd ) {
            total += numd;
        }
        else {
            if( total > 0 )     total--;
        }
        if( total ) {
            (*_VP_List[vp].vp_gdev->Polygon)(_VP_List[vp].vp_gdev, dst, total );
        }
        geta4();
        nfree( dst );
    }
    else {
        for( i = 0; i < (numpts - 1); i++ ) {
            if( GET_IND( poly, i+1 ) ) {
                i++;
                continue;
            }
            else if( _clipline( vp,     poly[2*i],      poly[2*i+1],
                                        poly[2*i+2],    poly[2*i+3],
                                        &cx1, &cy1, &cx2, &cy2 ) )
            {
                (*_VP_List[vp].vp_gdev->Line)(_VP_List[vp].vp_gdev,
                                                cx1, cy1, cx2, cy2 );
                geta4();
            }
        }
    }
}


void vp_cliptopath( int vp, float *poly, int numpts )
{
    int16
        *dst;
    int
        i, numd, p0, total;

    if( _vp_bad( vp ) ) {
        return;
    }

    if( _VP_List[vp].vp_gdev->DeviceCaps & DC_SPLINES ) {
        total = _vp_usercoords( vp, poly, numpts, &dst );
        (*_VP_List[vp].vp_gdev->ClipToPath)( _VP_List[vp].vp_gdev, dst, total );
        geta4();
    }
    else {
        numpts = _vp_flatten( vp, poly, numpts, 1, &poly );

        dst = (int16 *)nalloc( numpts * 4 * sizeof( int16 ) );
        if( !dst ) {
            return;
        }

        _vp_setclip( vp );

        p0 = total = 0;
        for( i = 0; i < numpts; i++ ) {
            if( GET_IND( poly, i ) ) {
                /* Add a new subpolygon */
                if( total > 0 ) {
                    dst[2*total] = -32768;      dst[2*total+1] = 0x2;
                    total++;
                }
                _polyclip( vp, poly+2*p0, i - p0, dst + 2*total, &numd );
                p0 = ++i;
                if( numd ) {
                    total += numd;
                }
                else {
                    if( total > 0 )     total--;
                }
            }
        }
        if( total > 0 ) {
            dst[2*total] = -32768;      dst[2*total+1] = 0x2;
            total++;
        }
        _polyclip( vp, poly+2*p0, numpts-p0, dst + 2*total, &numd );
        if( numd ) {
            total += numd;
        }
        else {
            if( total > 0 )     total--;
        }
        (*_VP_List[vp].vp_gdev->ClipToPath)(_VP_List[vp].vp_gdev, dst, total );
        geta4();

        nfree( dst );
        nfree( poly );
    }
}


void vp_endclip( int vp )
{
    if( _vp_bad( vp ) ) {
        return;
    }

    if( _VP_List[vp].vp_gdev->DeviceCaps & DC_CLIPS ) {
        (*_VP_List[vp].vp_gdev->EndClip)( _VP_List[vp].vp_gdev );
        geta4();
    }
}


void vp_offset( int vp, float xoff, float yoff )
{
    if( _vp_bad( vp ) ) {
        return;
    }

    _VP_List[vp].vp_xoff = xoff;
    _VP_List[vp].vp_yoff = yoff;
}


/*** EOF viewport.c ***/
