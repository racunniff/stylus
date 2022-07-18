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

        /***************************************************************\
        *                                                               *
        *       clip.c - routines for the clipping of lines and         *
        *       polygons.                                               *
        *                                                               *
        *       Adapted from:                                           *
        *               Principles of Interactive Computer Graphics     *
        *               William M. Newman and Robert F. Sproull         *
        *               McGraw-Hill Book Company, New York 1979         *
        *       by:                                                     *
        *               Ross Cunniff                                    *
        *               Hewlett-Packard System Software Operation       *
        *                                                               *
        \***************************************************************/

#include "globals.h"

        /***************************************************************\
        *                                                               *
        *       Intersect finds the intersection of two lines, one of   *
        *       which is horizontal or vertical.  (vertical case        *
        *       diagramed below)                                        *
        *                                                               *
        *                    a=c                                        *
        *                     |                                         *
        *                     | a-> increasing                          *
        *       a1b1.         |                                         *
        *            **       |                                         *
        *              **     |                 b                       *
        *                **   |                 |                       *
        *                  ** |                 v                       *
        *                    *p            increasing                   *
        *                     |**                                       *
        *                     |  **                                     *
        *                     |    **                                   *
        *                     |      **                                 *
        *                     |    a2b2.                                *
        *                                                               *
        *       Intersect finds and returns the 'b' coordinate of point *
        *       'p' above.  A and b can be either the x or y ordinals   *
        *       of the point.  A1 must not equal a2!  Intersect         *
        *       does no error checking!                                 *
        *                                                               *
        \***************************************************************/

float _intersect( float a1, float b1, float a2, float b2, float c )
{
    return (float)(b1 + (c - a1)*(b2 - b1) / (a2 - a1));
}


        /***************************************************************\
        *                                                               *
        *       _clipline( x1, y1, x2, y2, rx1, ry1, rx2, ry2 ) -       *
        *               clips the line from [x1,y1]-[x2,y2].  Returns   *
        *               0 if the line is not visible at all, 1          *
        *               otherwise.  The resulting line is returned      *
        *               in [*rx1,*ry1]-[*rx2,*ry2]                      *
        *                                                               *
        \***************************************************************/

/* Code sets for _intersect */
#define LEFT    0x0008
#define RIGHT   0x0004
#define BOTTOM  0x0002
#define TOP     0x0001

static int code( float x, float y )
{
    int
        result;

    result = 0;

    if( x < _clip_l )           result = LEFT;
    else if( x > _clip_r )      result = RIGHT;

    if( y < _clip_b )           result |= BOTTOM;
    else if( y > _clip_t )      result |= TOP;

    return result;
}


int _clipline( int vp,  float x1, float y1,
                        float x2, float y2,
                        int16 *rx1, int16 *ry1,
                        int16 *rx2, int16 *ry2 )
{
    int
        c, c1, c2;
    float
        x, y;

    c1 = code( x1, y1 );        c2 = code( x2, y2 );

    while( (c1 != 0) || (c2 != 0) ) {
        if( (c1 & c2) != 0 ) {
            return 0;
        }

        c = c1;
        if( c == 0 )    c = c2;

        if( c & LEFT ) {
            y = _intersect( x1, y1, x2, y2, _clip_l );
            x = _clip_l;
        }
        else if( c & RIGHT ) {
            y = _intersect( x1, y1, x2, y2, _clip_r );
            x = _clip_r;
        }
        else if( c & BOTTOM ) {
            x = _intersect( y1, x1, y2, x2, _clip_b );
            y = _clip_b;
        }
        else if( c & TOP ) {
            x = _intersect( y1, x1, y2, x2, _clip_t );
            y = _clip_t;
        }

        if( c == c1 ) {
            x1 = x; y1 = y;
            c1 = code( x, y );
        }
        else {
            x2 = x; y2 = y;
            c2 = code( x, y );
        }
    }

    vp_vtog( vp, x1, y1, rx1, ry1 );
    vp_vtog( vp, x2, y2, rx2, ry2 );

    return 1;
}

        /***************************************************************\
        *                                                               *
        *       _polyclip( vp, src, nums, dst, numd ) -                 *
        *               Clips the polygon src and returns the           *
        *               result in dst.  nums is the number of           *
        *               vertices in src.  *numd is the number           *
        *               of vertices in dst.  src and dst                *
        *               are both pointers to an array of                *
        *               integers.  The integers are stored like:        *
        *                       { X0, Y0, X1, Y1, X2, Y2, ... }         *
        *                                                               *
        \***************************************************************/

static int
    _first[ 4 ],        /* Is this the first edge to be clipped?        */
    _numdest;           /* Number of coords in destination poly         */
static float
    _clip[ 4 ],         /* Clipping boundaries                          */
    _startx[ 4 ],       /* X coord of first endpoint                    */
    _starty[ 4 ],       /* Y coord of first endpoint                    */
    _prevx[ 4 ],        /* X coord of previous endpoint                 */
    _prevy[ 4 ];        /* Y coord of previous endpoint                 */

static int16
    *_dst_poly; /* Pointer to desination poly                   */

static int crosses( float l, float m, float r )
{
    if( (l == m) && (m == r) ) {
        return 0;
    }
    else {
        return (((l <= m) && (m <= r)) || ((l >= m) && (m >= r)));
    }
}


static int visible( int index, float x, float y )
{
    switch( index ) {
        case 0 : return (x > _clip[ index ]);
        case 1 : return (y > _clip[ index ]);
        case 2 : return (x < _clip[ index ]);
        case 3 : return (y < _clip[ index ]);
    }
    return 0;
}


static void clip_one( int vp, int index, float x, float y )
{
    float
        temp;


    if( _first[ index ] ) {
        _first[ index ] = 0;
        _startx[ index ] = x;
        _starty[ index ] = y;
    }
    else {
        if( (index == 3) || (index == 1) ) {
            if( crosses( _prevy[ index ], _clip[ index ], y ) ) {
                temp = _intersect( _prevy[ index ], _prevx[ index ], y, x,
                                                _clip[ index ] );
                clip_one( vp, index - 1, temp, _clip[ index ] );
            }
        }
        else {
            if( crosses( _prevx[ index ], _clip[ index ], x ) ) {
                temp = _intersect( _prevx[ index ], _prevy[ index ], x, y,
                                                _clip[ index ] );
                if( index > 0 ) {
                    clip_one( vp, index - 1, _clip[ index ], temp );
                }
                else {
                    vp_vtog( vp,        _clip[ index ], temp,
                                        &_dst_poly[ _numdest ],
                                        &_dst_poly[ _numdest + 1 ] );
                    _numdest += 2;
                }
            }
        }
    }
    _prevx[ index ] = x;        _prevy[ index ] = y;
    if( visible( index, x, y ) ) {
        if( index > 0 ) {
            clip_one( vp, index - 1, x, y );
        }
        else {
            vp_vtog( vp,        x, y,
                                &_dst_poly[ _numdest ],
                                &_dst_poly[ _numdest + 1 ] );
            _numdest += 2;
        }
    }
}


static void close_one( int vp, int index )
{
    float
        temp;

    if( (index == 3) || (index == 1) ) {
        if( crosses( _prevy[ index ], _clip[ index ], _starty[ index ] ) ) {
            temp = _intersect(  _prevy[ index ], _prevx[ index ],
                                _starty[ index ], _startx[ index ],
                                _clip[ index ] );
            clip_one( vp, index - 1, temp, _clip[ index ] );
        }
    }
    else {
        if( crosses( _prevx[ index ], _clip[ index ], _startx[ index ] ) ) {
            temp = _intersect(  _prevx[ index ], _prevy[ index ],
                                _startx[ index ], _starty[ index ],
                                _clip[ index ] );
            if( index > 0 ) {
                clip_one( vp, index - 1, _clip[ index ], temp );
            }
            else {
                vp_vtog( vp,    _clip[ index ], temp,
                                &_dst_poly[ _numdest ],
                                &_dst_poly[ _numdest + 1 ] );
                _numdest += 2;
            }
        }
    }

    if( index > 0 ) {
        close_one( vp, index - 1 );
    }
}


void _polyclip( int vp, float *src, int nums, int16 *dst, int *numd )
{
    int
        i, count;

    _clip[ 0 ] = _clip_l;       _clip[ 1 ] = _clip_b;
    _clip[ 2 ] = _clip_r;       _clip[ 3 ] = _clip_t;

    _first[ 0 ] = _first[ 1 ] = _first[ 2 ] = _first[ 3 ] = 1;

    _numdest = 0;
    _dst_poly = dst;

    count = nums * 2;
    for( i = 0; i < count; i += 2 ) {
        clip_one( vp, 3, src[ i ], src[ i + 1 ] );
    }

    close_one( vp, 3 );

    *numd = _numdest / 2;
}

/*** EOF clip.c ***/
