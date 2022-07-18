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

static float
    r1x1, r1y1, r1x2, r1y2,
    r2x1, r2y1, r2x2, r2y2;
static int
    r1, r2;

static void
    DisplayRegion( float, float, float, float );

void Damage( float x1, float y1, float x2, float y2 )
{
    /* Do a little clipping */
    if( Proj->PaperMinX < Proj->PaperMaxX ) {
        if( (x1 > Proj->PaperMaxX) || (x2 < Proj->PaperMinX) )  return;
        if( x1 < Proj->PaperMinX )      x1 = Proj->PaperMinX;
        if( x2 > Proj->PaperMaxX )      x2 = Proj->PaperMaxX;
    }
    else {
        if( (x1 > Proj->PaperMinX) || (x2 < Proj->PaperMaxX) )  return;
        if( x1 < Proj->PaperMaxX )      x1 = Proj->PaperMaxX;
        if( x2 > Proj->PaperMinX )      x2 = Proj->PaperMinX;
    }
    if( Proj->PaperMinY < Proj->PaperMaxY ) {
        if( (y1 > Proj->PaperMaxY) || (y2 < Proj->PaperMinY) )  return;
        if( y1 < Proj->PaperMinY )      y1 = Proj->PaperMinY;
        if( y2 > Proj->PaperMaxY )      y2 = Proj->PaperMaxY;
    }
    else {
        if( (y1 > Proj->PaperMinY) || (y2 < Proj->PaperMaxY) )  return;
        if( y1 < Proj->PaperMaxY )      y1 = Proj->PaperMaxY;
        if( y2 > Proj->PaperMinY )      y2 = Proj->PaperMinY;
    }

    if( !r1 ) {
        r1 = 1;
        r1x1 = x1;      r1y1 = y1;
        r1x2 = x2;      r1y2 = y2;
        return;
    }

    if(         (x1 > r1x2) || (y1 > r1y2) ||
                (x2 < r1x1) || (y2 < r1y1) )
    {
        /* We should merge with r2 */
        if( r2 ) {
            if( x1 < r2x1 )     r2x1 = x1;
            if( y1 < r2y1 )     r2y1 = y1;
            if( x2 > r2x2 )     r2x2 = x2;
            if( y2 > r2y2 )     r2y2 = y2;
        }
        else {
            r2 = 1;
            r2x1 = x1;  r2y1 = y1;
            r2x2 = x2;  r2y2 = y2;
        }
    }
    else {
        /* We should merge with r1 */
        if( x1 < r1x1 ) r1x1 = x1;
        if( y1 < r1y1 ) r1y1 = y1;
        if( x2 > r1x2 ) r1x2 = x2;
        if( y2 > r1y2 ) r1y2 = y2;
    }

    if( r1 && r2 ) {
        /* Check to see whether we should merge the two regions */
        if(     (r2x1 > r1x2) || (r2y1 > r1y2) ||
                (r2x2 < r1x1) || (r2y2 < r1y1) )
            return;

        /* Sigh.  Merge them. */
        if( r2x1 < r1x1 )       r1x1 = r2x1;
        if( r2y1 < r1y1 )       r1y1 = r2y1;
        if( r2x2 > r1x2 )       r1x2 = r2x2;
        if( r2y2 > r1y2 )       r1y2 = r2y2;
        r2 = 0;
    }
}


void Repair( void )
{
    /*UnSelect( 0 );*/
    if( r1 )            DisplayRegion( r1x1, r1y1, r1x2, r1y2 );
    if( r2 )            DisplayRegion( r2x1, r2y1, r2x2, r2y2 );
    UnSelect( 0 );
    r1 = r2 = 0;
}


static void DisplayRegion( float x1, float y1, float x2, float y2 )
{
    int
        Layer;
    ObjectList
        Curr;
    int16
        dx1, dy1, dx2, dy2,
        px1, py1, px2, py2;
    float
        ox1, oy1, ox2, oy2;
    int
        OldPaper;

    vp_vtog( Proj->Paper, x1, y1, &dx1, &dy1 );
    vp_vtog( Proj->Paper, x2, y2, &dx2, &dy2 );
    vp_vtog( Proj->Paper, Proj->PaperMinX, Proj->PaperMinY, &px1, &py1 );
    vp_vtog( Proj->Paper, Proj->PaperMaxX, Proj->PaperMaxY, &px2, &py2 );
    if( Proj->PaperMinX < Proj->PaperMaxX ) {
        dx1 -= 3; dx2 += 7;
        if( dx1 < px1 ) dx1 = px1;
        if( dx2 > px2 ) dx2 = px2;
    }
    else {
        dx1 += 7; dx2 -= 3;
        if( dx2 < px2 ) dx2 = px2;
        if( dx1 > px1 ) dx1 = px1;
    }
    if( Proj->PaperMinY < Proj->PaperMaxY ) {
        dy1 -= 3; dy2 += 8;
        if( dy1 < py1 ) dy1 = py1;
        if( dy2 > py2 ) dy2 = py2;
    }
    else {
        dy1 += 8; dy2 -= 3;
        if( dy2 < py2 ) dy2 = py2;
        if( dy1 > py1 ) dy1 = py1;
    }

    vp_gtov( Proj->Paper, dx1, dy1, &x1, &y1 );
    vp_gtov( Proj->Paper, dx2, dy2, &x2, &y2 );

    OldPaper = Proj->Paper;
    ox1 = Proj->PaperMinX;      oy1 = Proj->PaperMinY;
    ox2 = Proj->PaperMaxX;      oy2 = Proj->PaperMaxY;
    Proj->PaperMinX = x1;       Proj->PaperMinY = y1;
    Proj->PaperMaxX = x2;       Proj->PaperMaxY = y2;

    Proj->Paper = vp_create( Proj->Drv, dx1, dy1, dx2, dy2 );
    vp_scale( Proj->Paper, x1, y1, x2, y2 );

    BG_Fill();
    vp_box( Proj->Paper,        Proj->PaperMinX, Proj->PaperMinY,
                                Proj->PaperMaxX, Proj->PaperMaxY, 1 );
    for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
        if( Proj->LayerFlags[Layer] & LF_DISPLAYED ) {
            for( Curr = Proj->LayerList[Layer]; Curr; Curr = Curr->OL_Next ) {
                if( CheckForEscape( MyMsgPort ) )       goto Restore;
                DisplayOne( Proj->Paper, Proj->Drv, Curr, 1, 1 );
            }
        }
    }

    BG_Fill();
    DisplayGrid();
    DisplayPlotArea();

Restore:
    vp_destroy( Proj->Paper );
    Proj->Paper = OldPaper;
    Proj->PaperMinX = ox1;      Proj->PaperMinY = oy1;
    Proj->PaperMaxX = ox2;      Proj->PaperMaxY = oy2;
}

/*** EOF damage.c ***/
