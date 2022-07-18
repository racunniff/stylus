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
#include "dr2d.h"

typedef int (*RP)( void *, int, int, void * );

struct OldATTRstruct {
    unsigned char       FillType;       /* One of FT_*, above   */
    unsigned char       JoinType;       /* One of JT_*, above   */
    unsigned char       EdgePattern;    /* Lookup into edge pat */
    unsigned char       ArrowHeads;     /* Ignored              */
    unsigned char       FillValue;      /* See note 3           */
    unsigned char       EdgeValue;      /* Edge color index     */
    unsigned short      WhichLayer;     /* Which layer it's in  */
    IEEE                EdgeThick;      /* Line width           */
};

typedef struct {
    unsigned short      LayerID;
    char                *LayerName;
} LayerInfoRec;

static LayerInfoRec
    LayerInfo[NUM_LAYR];        /* List of LAYR chunks we've read */
static int
    NumInfo;            /* Number of above found */

static int
    FoundBadAttr,       /* Did we find a bad object attribute? */
    FoundBad;           /* Did we read an object we didn't understand? */
static struct ATTRstruct
    ATTRheader;
static struct BBOXstruct
    BBOXheader;
static int
    CMYKread,
    BBOXvalid;
static long
    CHUNKsize,
    CHUNK_ID;


static void DR2DtoPV( struct ATTRstruct *dr2d, ObjectList pv )
{
    int
        i, n, t, v;

    /* Error checking... */
    t = dr2d->FillType;
    v = dr2d->FillValue;
    switch( t ) {
    case FT_NONE :
        v = 0;
        break;
    case FT_COLOR :
        if( v >= Proj->NumColors ) {
            FoundBadAttr = 1;
            v = Proj->NumColors - 1;
        }
        break;
    case FT_OBJECTS :
        if( v >= NUM_PATT ) {
            FoundBadAttr = 1;
            v = NUM_PATT - 1;
        }
        break;
    case FT_GRADIENT :
        if( v >= Proj->NumGrads ) {
            FoundBadAttr = 1;
            v = Proj->NumGrads - 1;
        }
        break;
    default :
        t = FT_NONE;
        FoundBadAttr = 1;
        break;
    }

    pv->OL_Header.OH_FStyle = t;
    pv->OL_Header.OH_FColor = v;

    /* More error checking */
    t = dr2d->EdgePattern;
    if( t > E_FANCY ) {
        /* MONDO KLUDGE ALERT! */
        FoundBadAttr = 1;
        t = E_FANCY;
    }

    v = dr2d->EdgeValue;
    if( v >= Proj->NumColors ) {
        FoundBadAttr = 1;
        v = Proj->NumColors - 1;
    }

    pv->OL_Header.OH_EStyle = dr2d->EdgePattern;
    pv->OL_Header.OH_EColor = v;

    switch( dr2d->JoinType & 0x03 ) {
    case JT_NONE :      pv->OL_Header.OH_EJoin = J_NONE;        break;
    case JT_MITER :     pv->OL_Header.OH_EJoin = J_MITER;       break;
    case JT_BEVEL :     pv->OL_Header.OH_EJoin = J_BEVEL;       break;
    case JT_ROUND :     pv->OL_Header.OH_EJoin = J_ROUND;       break;
    }
    switch( dr2d->JoinType & 0x0C ) {
    case CT_NONE :      pv->OL_Header.OH_EJoin |= C_NONE;       break;
    case CT_SQUARE :    pv->OL_Header.OH_EJoin |= C_SQUARE;     break;
    case CT_ROUND :     pv->OL_Header.OH_EJoin |= C_ROUND;      break;
    }

    if( ChangeDefs ) {
        if( !NumInfo && !Proj->NumLayers ) {
            /* No LAYR chunk found - make a default layer */
            MakeDefault( Proj );
            LayerInfo[0].LayerID = 65535;
            LayerInfo[0].LayerName = "Default";
            NumInfo++;
        }

        n = 0;
        for( i = 0; i < NumInfo; i++ ) {
            if( LayerInfo[i].LayerID == dr2d->WhichLayer ) {
                n = FindLayerIndex( LayerInfo[i].LayerName );
                break;
            }
        }
    }
    else {
        n = Proj->CurrLayer;
    }

    pv->OL_Header.OH_Layer = n;
    IEEEtoFLOAT( dr2d->EdgeThick, &pv->OL_Header.OH_Weight );
    if( BBOXvalid ) {
        IEEEtoFLOAT( BBOXheader.XMin, &pv->OL_XMin );
        IEEEtoFLOAT( BBOXheader.YMin, &pv->OL_YMin );
        IEEEtoFLOAT( BBOXheader.XMax, &pv->OL_XMax );
        IEEEtoFLOAT( BBOXheader.YMax, &pv->OL_YMax );
        BBOXvalid = 0;
    }
    else {
        ObjExtent( pv,  &pv->OL_XMin, &pv->OL_YMin,
                        &pv->OL_XMax, &pv->OL_YMax, 1 );
    }
}



static int ReadDRHD( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct DRHDstruct
        DRHDheader;
    float
        DX, DY;
    int
        n;

    if( CHUNKsize != sizeof(struct DRHDstruct) ) {
        return -1;
    }
    n = (*Reader)( &DRHDheader, sizeof(struct DRHDstruct), 1, Where );
    if( n != 1 ) {
        return -2;
    }
    IEEEtoFLOAT( DRHDheader.p_xmin, &Proj->P_XMIN );
    IEEEtoFLOAT( DRHDheader.p_ymin, &Proj->P_YMIN );
    IEEEtoFLOAT( DRHDheader.p_xmax, &Proj->P_XMAX );
    IEEEtoFLOAT( DRHDheader.p_ymax, &Proj->P_YMAX );

    /* Assume we're not getting a PPRF chunk... */
    Proj->PageType = PT_CUSTOM;
    DX = Proj->P_XMAX - Proj->P_XMIN;   if( DX < 0 )    DX = -DX;
    DY = Proj->P_YMAX - Proj->P_YMIN;   if( DY < 0 )    DY = -DY;

    if( DX < DY ) {
        Proj->PageType |= PT_PORTRAIT;
    }

    Proj->PlotMinX = Proj->PaperMinX = Proj->P_XMIN;
    Proj->PlotMaxX = Proj->PaperMaxX = Proj->P_XMAX;
    Proj->PlotMinY = Proj->PaperMinY = Proj->P_YMIN;
    Proj->PlotMaxY = Proj->PaperMaxY = Proj->P_YMAX;

    return 1;
}



static int ReadPPRF( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        PageType, n;
    float
        t, W, H;
    char
        c, *s;

    n = (*Reader)( PPRFstrings, CHUNKsize, 1, Where );
    if( n != 1 )        return -3;
    if( CHUNKsize & 1 ) {
        n = (*Reader)( &c, 1, 1, Where );
        if( n != 1 )    return -3;
        *NumBytes -= 1;
    }

    for( s = PPRFstrings; *s && ((s-PPRFstrings) < CHUNKsize); s += strlen(s) + 1 ) {
        ParsePageString( s, Proj );
    }

    PageType = Proj->PageType & PT_MASK;
    if( PageType == PT_CUSTOM ) {
        W = Proj->P_XMAX - Proj->P_XMIN;
        H = Proj->P_YMAX - Proj->P_YMIN;
        if( W < 0 )     W = -W;
        if( H < 0 )     H = -H;
        CheckPageSize( &W, &H );
    }
    else {
        W = PageSizes[2*PageType];      H = PageSizes[2*PageType+1];
        if( (Proj->PageType & PT_PORTRAIT) == 0 ) {
            t = W; W = H; H = t;
        }
    }

    if( Proj->P_XMAX > Proj->P_XMIN ) {
        Proj->P_XMAX = Proj->P_XMIN + W;
    }
    else {
        Proj->P_XMIN = Proj->P_XMAX + W;
    }

    if( Proj->P_YMAX > Proj->P_YMIN ) {
        Proj->P_YMAX = Proj->P_YMIN + H;
    }
    else {
        Proj->P_YMIN = Proj->P_YMAX + H;
    }

    Proj->PaperMinX = Proj->P_XMIN;
    Proj->PaperMaxX = Proj->P_XMAX;
    Proj->PaperMinY = Proj->P_YMIN;
    Proj->PaperMaxY = Proj->P_YMAX;

    return 1;
}


static int ReadTRAP( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct CNAMstruct
        TRAPhdr;
    TRAP_TYPE
        *NewTrap;
    unsigned char
        (*t)[4];
    char
        **List;
    TRAP_TYPE
        *t0, *t1;
    int
        i, n;
    char
        Buf[2];

    n = (*Reader)( (char *)&TRAPhdr, sizeof(struct CNAMstruct), 1, Where );
    if( n != 1 ) {
        return -4;
    }

    n = (TRAPhdr.cmax - TRAPhdr.cmin) + 1;
    n *= 4*sizeof(TRAP_TYPE);
    if( n != (CHUNKsize - sizeof(TRAPhdr)) ) {
        /* Oops - obsolete trap chunk type.  Ignore it. */
        FoundBad = 1;
        for( i = sizeof(TRAPhdr); i < CHUNKsize; i += 2 ) {
            n = (*Reader)( Buf, 2, 1, Where );
            if( n != 1 ) return -401;
        }
        return 1;
    }

    n = TRAPhdr.cmax + 1;
    if( n > Proj->MaxColors ) {
        Proj->MaxColors = n;
        List = nalloc( n * sizeof(char *) );
        t = nalloc( 4 * n );
        NewTrap = nalloc( 4 * n * sizeof(TRAP_TYPE) );
        for( i = 0; i < Proj->NumColors; i++ ) {
            List[i] = Proj->ColorNames[i];
            t[i][0] = Proj->ColorMap[i][0];
            t[i][1] = Proj->ColorMap[i][1];
            t[i][2] = Proj->ColorMap[i][2];
            t[i][3] = Proj->ColorMap[i][3];
            NewTrap[4*i  ] = Proj->Trapping[4*i  ];
            NewTrap[4*i+1] = Proj->Trapping[4*i+1];
            NewTrap[4*i+2] = Proj->Trapping[4*i+2];
            NewTrap[4*i+3] = Proj->Trapping[4*i+3];
        }
        for( ; i < n; i++ ) {
            List[i] = 0;
            t[i][0] = t[i][1] = t[i][2] = t[i][3] = 0;
            NewTrap[4*i  ] = 0;
            NewTrap[4*i+1] = 0;
            NewTrap[4*i+2] = 0;
            NewTrap[4*i+3] = 0;
        }
        nfree( Proj->ColorNames );
        nfree( Proj->ColorMap );
        nfree( Proj->Trapping );
        Proj->ColorNames = List;
        Proj->ColorMap = t;
        Proj->Trapping = NewTrap;
    }

    if( n > Proj->NumColors ) {
        for( i = Proj->NumColors; i < n; i++ ) {
            Proj->ColorNames[i] = 0;
        }
        Proj->NumColors = n;
    }

    n = CHUNKsize - sizeof(struct CNAMstruct);
    t0 = Proj->Trapping + 4*TRAPhdr.cmin;
    n = (*Reader)( t0, CHUNKsize - sizeof(struct CNAMstruct), 1, Where );
    if( n != 1 ) {
        return -400;
    }

    return 1;
}


static int ReadCNAM( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct CNAMstruct
        CNAMhdr;
    TRAP_TYPE
        *NewTrap;
    unsigned char
        (*t)[4];
    char
        *Buff, *Buff1,
        **List;
    int
        i, n;

    n = (*Reader)( (char *)&CNAMhdr, sizeof(struct CNAMstruct), 1, Where );
    if( n != 1 ) {
        return -4;
    }

    n = CNAMhdr.cmax + 1;
    if( n > Proj->MaxColors ) {
        Proj->MaxColors = n;
        List = nalloc( n * sizeof(char *) );
        t = nalloc( 4 * n );
        NewTrap = nalloc( 4 * n * sizeof(TRAP_TYPE) );
        for( i = 0; i < Proj->NumColors; i++ ) {
            List[i] = Proj->ColorNames[i];
            t[i][0] = Proj->ColorMap[i][0];
            t[i][1] = Proj->ColorMap[i][1];
            t[i][2] = Proj->ColorMap[i][2];
            t[i][3] = Proj->ColorMap[i][3];
            NewTrap[4*i  ] = Proj->Trapping[4*i  ];
            NewTrap[4*i+1] = Proj->Trapping[4*i+1];
            NewTrap[4*i+2] = Proj->Trapping[4*i+2];
            NewTrap[4*i+3] = Proj->Trapping[4*i+3];
        }
        for( ; i < n; i++ ) {
            List[i] = 0;
            t[i][0] = t[i][1] = t[i][2] = t[i][3] = 0;
            NewTrap[4*i  ] = 0;
            NewTrap[4*i+1] = 0;
            NewTrap[4*i+2] = 0;
            NewTrap[4*i+3] = 0;
        }
        nfree( Proj->ColorNames );
        nfree( Proj->ColorMap );
        nfree( Proj->Trapping );
        Proj->ColorNames = List;
        Proj->ColorMap = t;
        Proj->Trapping = NewTrap;
    }

    if( n > Proj->NumColors ) {
        for( i = Proj->NumColors; i < n; i++ ) {
            Proj->ColorNames[i] = 0;
        }
        Proj->NumColors = n;
    }

    Buff = nalloc( CHUNKsize - sizeof(struct CNAMstruct) );
    n = (*Reader)( Buff, CHUNKsize - sizeof(struct CNAMstruct), 1, Where );
    if( n != 1 ) {
        nfree( Buff );
        return -4;
    }

    if( CHUNKsize & 1 ) {
        /* Eat pad byte */
        n = (*Reader)( (char *)&i, 1, 1, Where );
        if( n != 1 ) {
            nfree( Buff );
            return -4;
        }
        *NumBytes -= 1;
    }

    /* Copy color names */
    i = CNAMhdr.cmin;
    n = CNAMhdr.cmax + 1;
    Buff1 = Buff;
    while( *Buff && (i < n) ) {
        if( Proj->ColorNames[i] )       nfree( Proj->ColorNames[i] );
        if( strlen( Buff ) ) {
            Proj->ColorNames[i] = nalloc( strlen( Buff ) + 1 );
            strcpy( Proj->ColorNames[i], Buff );
        }
        else {
            Proj->ColorNames[i] = 0;
        }
        i++;
        Buff += strlen(Buff) + 1;
    }

    nfree( Buff1 );
    return 1;
}

static int ReadCMYK( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        i, n, r;

    r = CHUNKsize / 4;

    for( i = 0; i < Proj->NumColors; i++ ) {
        if( Proj->ColorNames[i] )       nfree( Proj->ColorNames[i] );
        Proj->ColorNames[i] = 0;
    }

    if( r > Proj->MaxColors ) {
        nfree( Proj->ColorNames );
        Proj->ColorNames = nalloc( r * sizeof(char *) );

        nfree( Proj->Trapping );
        Proj->Trapping = nalloc( 4*r*sizeof(TRAP_TYPE) );

        for( i = 0; i < r; i++ ) {
            Proj->ColorNames[i] = 0;
            Proj->Trapping[4*i  ] = 0;
            Proj->Trapping[4*i+1] = 0;
            Proj->Trapping[4*i+2] = 0;
            Proj->Trapping[4*i+3] = 0;
        }

        nfree( Proj->ColorMap );
        Proj->ColorMap = nalloc( 4*r );

        Proj->MaxColors = r;
    }
    Proj->NumColors = r;

    for( i = 0; i < r; i++ ) {
        n = (*Reader)( Proj->ColorMap[i], 4, 1, Where );
        if( n != 1 ) {
            return -4;
        }
        if( DoDither ) {
            UpdateColor( i );
        }
    }

    CMYKread = 1;

    FindLineColors( Proj->LineColors, Proj->ColorMap, STATIC_RGB );
    return 1;
}



static int ReadCMAP( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        i, n, r,
        C, M, Y, K;
    static unsigned char
        NewColor[3];

    r = CHUNKsize / 3;

    if( CMYKread ) {
        /* Skip the RGBs - we already have a CMYK */
        for( i = 0; i < r; i++ ) {
            n = (*Reader)( NewColor, 3, 1, Where );
            if( n != 1 ) {
                return -4;
            }
        }
        if( r & 1 ) {
            /* Pad byte */
            n = (*Reader)( NewColor, 1, 1, Where );
            if( n != 1 )        return -4;
            *NumBytes -= 1;
        }
        return 1;
    }

    for( i = 0; i < Proj->NumColors; i++ ) {
        if( Proj->ColorNames[i] )       nfree( Proj->ColorNames[i] );
        Proj->ColorNames[i] = 0;
    }

    if( r > Proj->MaxColors ) {
        nfree( Proj->ColorNames );
        Proj->ColorNames = nalloc( r * sizeof(char *) );

        nfree( Proj->Trapping );
        Proj->Trapping = nalloc( 4*r*sizeof(TRAP_TYPE) );

        for( i = 0; i < r; i++ ) {
            Proj->ColorNames[i] = 0;
            Proj->Trapping[4*i  ] = 0;
            Proj->Trapping[4*i+1] = 0;
            Proj->Trapping[4*i+2] = 0;
            Proj->Trapping[4*i+3] = 0;
        }

        nfree( Proj->ColorMap );
        Proj->ColorMap = nalloc( 4*r );

        Proj->MaxColors = r;
    }
    Proj->NumColors = r;

    for( i = 0; i < r; i++ ) {
        n = (*Reader)( NewColor, 3, 1, Where );
        if( n != 1 ) {
            return -4;
        }
        RGBtoCMYK( NewColor[0], NewColor[1], NewColor[2], &C, &M, &Y, &K );
        Proj->ColorMap[i][0] = C;
        Proj->ColorMap[i][1] = M;
        Proj->ColorMap[i][2] = Y;
        Proj->ColorMap[i][3] = K;
        if( DoDither ) {
            UpdateColor( i );
        }
    }

    if( r & 1 ) {
        r = (*Reader)( NewColor, 1, 1, Where );
        if( r != 1 )    return -7;
        *NumBytes -= 1;
    }

    FindLineColors( Proj->LineColors, Proj->ColorMap, STATIC_RGB );
    return 1;
}



static int ReadFONS( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    ProjFont
        MyFont;
    struct FONSstruct
        FONSheader;
    char
        Pad,
        *FontName;
    int
        n;

    /* Read in the font description */
    n = (*Reader)( &FONSheader, sizeof(struct FONSstruct), 1, Where );
    if( n != 1 ) {
        return -8;
    }

    /* Read in the font name */
    FontName = nalloc( CHUNKsize - sizeof(struct FONSstruct) );
    n = (*Reader)( FontName, CHUNKsize - sizeof(struct FONSstruct),
                                1, Where );
    if( n != 1 ) {
        nfree( FontName );
        return -9;
    }

    /* Read pad byte, if present */
    if( CHUNKsize & 1 ) {
        n = (*Reader)( &Pad, 1, 1, Where );
        if( n != 1 ) {
            nfree( FontName );
            return -10;
        }
        *NumBytes -= 1;
    }

    /* Do the work */
    MyFont = GetFontByName( FontName );
    if( MyFont )        MyFont->FontID = FONSheader.FontID;

    /* Free the string */
    nfree( FontName );
    return 1;
}


static int ReadGRAD( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    GradFill
        *NewGrad;
    struct GRADstruct
        GRADheader;
    int
        i, n;

    /* Read in the grad description */
    n = (*Reader)( &GRADheader, sizeof(struct GRADstruct), 1, Where );
    if( n != 1 ) {
        return -8;
    }

    /* Allocate and initialize the new gradient */
    NewGrad = nalloc(sizeof(GradFill)+(GRADheader.NumColors-1)*sizeof(short));
    NewGrad->GradType = GRADheader.GradType;
    NewGrad->GradInterp = GRADheader.GradInterp;
    NewGrad->NumColors = i = GRADheader.NumColors;
    IEEEtoFLOAT( GRADheader.GradX, &NewGrad->GradParms[0] );
    IEEEtoFLOAT( GRADheader.GradY, &NewGrad->GradParms[1] );
    IEEEtoFLOAT( GRADheader.GradAngle, &NewGrad->GradParms[2] );

    /* Get the colors */
    n = (*Reader)( NewGrad->GradColors, i*sizeof(short), 1, Where );
    if( n != 1 ) {
        nfree( NewGrad );
        return -9;
    }

    /* Store the gradient */
    n = GRADheader.FillID;
    if( n >= Proj->NumGrads ) {
        if( Proj->NumGrads ) {
            Proj->Grads = nrealloc( Proj->Grads, (n+1)*sizeof(GradFill *) );
        }
        else {
            Proj->Grads = nalloc( (n+1)*sizeof(GradFill *) );
        }
        for( i = Proj->NumGrads; i <= n; i++ ) {
            Proj->Grads[i] = 0;
        }
        Proj->NumGrads = n+1;
    }
    if( Proj->Grads[n] )        nfree( Proj->Grads[n] );
    Proj->Grads[n] = NewGrad;
    return 1;
}


static int ReadDASH( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    char
        Buff[2];
    int
        i, n;

    /* TBD: Actually pay attention to the DASH patterns */
    for( i = 0; i < CHUNKsize; i += 2 ) {
        n = (*Reader)( Buff, 2, 1, Where );
        if( n != 1 ) {
            return -11;
        }
    }
    return 1;
}


static int ReadLAYR( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct OldLAYRstruct {
        unsigned short LayerID;
        unsigned char Flags;
        unsigned char Pad0;
    }   OldLAYRheader;
    struct LAYRstruct
        LAYRheader;
    int
        n;

    if( CHUNKsize == sizeof(struct OldLAYRstruct) ) {
        n = (*Reader)( &OldLAYRheader, sizeof(struct OldLAYRstruct), 1, Where );
        LAYRheader.LayerID = OldLAYRheader.LayerID;
        LAYRheader.Flags = OldLAYRheader.Flags;
        if( OldLAYRheader.LayerID )
            sprintf( LAYRheader.LayerName, "#%d", OldLAYRheader.LayerID );
        else
            strcpy( LAYRheader.LayerName, "Default" );
    }
    else if( CHUNKsize != sizeof(struct LAYRstruct) ) {
        return -12;
    }
    else {
        n = (*Reader)( &LAYRheader, sizeof(struct LAYRstruct), 1, Where );
    }

    if( n != 1 ) {
        return -13;
    }

    AddLayer( LAYRheader.LayerName );
    n = FindLayerIndex( LAYRheader.LayerName );
    Proj->LayerFlags[n] = LAYRheader.Flags;
    LayerInfo[ NumInfo ].LayerID = LAYRheader.LayerID;
    LayerInfo[ NumInfo ].LayerName = Proj->LayerNames[n];
    NumInfo++;

    return 1;
}


static int ReadATTR( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        n;
    static struct OldATTRstruct
        Old;

    if( CHUNKsize == sizeof(struct OldATTRstruct) ) {
        n = (*Reader)( &Old, sizeof(struct OldATTRstruct), 1, Where );
        ATTRheader.FillType =    Old.FillType;
        ATTRheader.JoinType =    Old.JoinType;
        ATTRheader.EdgePattern = Old.EdgePattern;
        ATTRheader.ArrowHeads =  Old.ArrowHeads;
        ATTRheader.FillValue =   Old.FillValue;
        ATTRheader.EdgeValue =   Old.EdgeValue;
        ATTRheader.WhichLayer =  Old.WhichLayer;
        ATTRheader.EdgeThick =   Old.EdgeThick;
    }
    else if( CHUNKsize != sizeof(struct ATTRstruct) ) {
        return -14;
    }
    else {
        n = (*Reader)( &ATTRheader, sizeof(struct ATTRstruct), 1, Where );
    }
    if( n != 1 ) {
        return -15;
    }
    return 1;
}


static int ReadBBOX( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        n;

    if( CHUNKsize != sizeof(struct BBOXstruct) ) {
        return -16;
    }

    n = (*Reader)( &BBOXheader, sizeof(struct BBOXstruct), 1, Where );
    if( n != 1 ) {
        return -17;
    }
    BBOXvalid = 1;
    return 1;
}


static int ReadPoly( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    static struct POLYstruct
        POLYheader;
    ObjectList
        Curr;
    int
        i, n, np;
    long
        *LPoints;

    /* Read the header */
    n = (*Reader)( &POLYheader, sizeof( struct POLYstruct ), 1, Where );
    if( n != 1 ) {
        return -18;
    }
    np = POLYheader.NumPoints;
    if( CHUNKsize != (2+np*8) ) {
        return -19;
    }

    Curr = (ObjectList)nalloc( sizeof( struct _ol ) );
    Curr->OL_Prev = Curr->OL_Next = 0;
    Curr->OL_Data.O_Points = (float *)nalloc( np * 2 * sizeof(float) );
    LPoints = nalloc( np * 2 * sizeof(long) );

    /* Read the data */
    n = (*Reader)( LPoints, 2 * sizeof( long ), np, Where );
    if( n != np ) {
        nfree( Curr->OL_Data.O_Points );
        nfree( LPoints );
        nfree( Curr );
        return -20;             /* Illegal EOF */
    }

    /* Convert the data */
    for( i = 0; i < np; i++ ) {
        if( LPoints[2*i] == DR2D_IND ) {
            SET_IND( Curr->OL_Data.O_Points, i );
            SET_FLG( Curr->OL_Data.O_Points, i, LPoints[2*i+1] );
            if( (i == 0) || !LPoints[2*i+1] ) {
                SET_FLG( Curr->OL_Data.O_Points, i, IND_SPLINE );
            }
        }
        else {
            IEEEtoFLOAT( LPoints[2*i  ], &Curr->OL_Data.O_Points[2*i  ] );
            IEEEtoFLOAT( LPoints[2*i+1], &Curr->OL_Data.O_Points[2*i+1] );
        }
    }
    /* Convert the header */
    Curr->OL_Header.OH_Kind = (CHUNK_ID == CPLY) ? O_C_BEZ : O_O_BEZ;
    Curr->OL_Header.OH_Size = np;
    DR2DtoPV( &ATTRheader, Curr );
    *Obj = Curr;
    nfree( LPoints );
    return 1;
}


static int ReadTPTH( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct TPTHstruct
        TPTHheader;
    ObjectList
        Curr;
    int
        i, n;
    char
        Pad;
    long
        *LPoints;

    /* Read the header */
    Curr = (ObjectList)nalloc( sizeof( struct _ol ) );
    n = (*Reader)( &TPTHheader, sizeof(struct TPTHstruct), 1, Where );
    if( n != 1 ) {
        nfree( Curr );
        return -21;
    }

    Curr->OL_Data.O_TextPath = (ObjTextPath *)nalloc( sizeof( ObjTextPath ) );

    /* Copy the data */
    Curr->OL_Data.O_TextPath->T_Font = GetFontByNum( TPTHheader.WhichFont );
    Curr->OL_Data.O_TextPath->T_NumPath = TPTHheader.NumPoints;
    IEEEtoFLOAT( TPTHheader.CharW, &Curr->OL_Data.O_TextPath->T_XSize );
    IEEEtoFLOAT( TPTHheader.CharH, &Curr->OL_Data.O_TextPath->T_YSize );

    /* Read the string */
    Curr->OL_Data.O_TextPath->T_String = nalloc( TPTHheader.NumChars );

    n = (*Reader)( Curr->OL_Data.O_TextPath->T_String, TPTHheader.NumChars,
                                1, Where );

    if( n != 1 ) {
        nfree( Curr->OL_Data.O_TextPath->T_String );
        nfree( Curr->OL_Data.O_TextPath );
        nfree( Curr );
        return -22;             /* Illegal EOF */
    }

    if( TPTHheader.NumChars & 1 ) {
        n = (*Reader)( &Pad, 1, 1, Where );
        if( n != 1 ) {
            nfree( Curr->OL_Data.O_TextPath->T_String );
            nfree( Curr->OL_Data.O_TextPath );
            nfree( Curr );
            return -23;
        }
    }

    /* Read the path */
    Curr->OL_Data.O_TextPath->T_Path = (float *)
                        nalloc( 2*sizeof(float)*TPTHheader.NumPoints );
    LPoints = nalloc( 2*sizeof(long)*TPTHheader.NumPoints );

    n = (*Reader)(      LPoints,
                        2*sizeof(long)*TPTHheader.NumPoints,
                        1, Where );
    if( n != 1 ) {
        nfree( LPoints );
        nfree( Curr->OL_Data.O_TextPath->T_Path );
        nfree( Curr->OL_Data.O_TextPath->T_String );
        nfree( Curr->OL_Data.O_TextPath );
        nfree( Curr );
        return -24;
    }
    for( i = 0; i < TPTHheader.NumPoints; i++ ) {
        if( LPoints[2*i] == DR2D_IND ) {
            SET_IND( Curr->OL_Data.O_TextPath->T_Path, i );
            SET_FLG( Curr->OL_Data.O_TextPath->T_Path, i, LPoints[2*i+1] );
        }
        else {
            IEEEtoFLOAT( LPoints[2*i ],
                                Curr->OL_Data.O_TextPath->T_Path + 2*i );
            IEEEtoFLOAT( LPoints[2*i+1],
                                Curr->OL_Data.O_TextPath->T_Path + 2*i+1 );
        }
    }

    Curr->OL_Header.OH_Kind = O_TEXTPATH;
    Curr->OL_Header.OH_Size = TPTHheader.NumChars;
    /* Convert the header and bounding info */
    DR2DtoPV( &ATTRheader, Curr );
    *Obj = Curr;
    nfree( LPoints );
    return 1;
}



static int ReadSTXT( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct STXTstruct
        STXTheader;
    ObjectList
        Curr;
    int
        n;
    char
        Pad;

    /* Read the header */
    Curr = (ObjectList)nalloc( sizeof( struct _ol ) );
    n = (*Reader)( &STXTheader, sizeof(struct STXTstruct), 1, Where );
    if( n != 1 ) {
        nfree( Curr );
        return -25;
    }

    Curr->OL_Data.O_Text = (ObjText *)nalloc( sizeof( ObjText ) );

    /* Copy the data */
    Curr->OL_Data.O_Text->T_Font = GetFontByNum( STXTheader.WhichFont );
    IEEEtoFLOAT( STXTheader.BaseX, &Curr->OL_Data.O_Text->T_XPos );
    IEEEtoFLOAT( STXTheader.BaseY, &Curr->OL_Data.O_Text->T_YPos );
    IEEEtoFLOAT( STXTheader.CharW, &Curr->OL_Data.O_Text->T_XSize );
    IEEEtoFLOAT( STXTheader.CharH, &Curr->OL_Data.O_Text->T_YSize );
    IEEEtoFLOAT( STXTheader.Rotation, &Curr->OL_Data.O_Text->T_Rot );

    /* Read the string */
    Curr->OL_Data.O_Text->T_String = nalloc( STXTheader.NumChars );

    n = (*Reader)( Curr->OL_Data.O_Text->T_String, STXTheader.NumChars,
                                1, Where );

    if( n != 1 ) {
        nfree( Curr->OL_Data.O_Text );
        nfree( Curr );
        return -26;             /* Illegal EOF */
    }

    /* Convert the header and bounding info */
    Curr->OL_Header.OH_Kind = O_TEXT;
    Curr->OL_Header.OH_Size = STXTheader.NumChars;

    if( Curr->OL_Data.O_Text->T_Font ) {
        fnt_bounds(     Curr->OL_Data.O_Text->T_XPos,
                        Curr->OL_Data.O_Text->T_YPos,
                        Curr->OL_Data.O_Text->T_Rot,
                        Curr->OL_Data.O_Text->T_XSize,
                        Curr->OL_Data.O_Text->T_YSize,
                        Curr->OL_Data.O_Text->T_String,
                        Curr->OL_Data.O_Text->T_Font->FontData,
                        Curr->OL_Data.O_Text->T_Bounds  );
    }

    DR2DtoPV( &ATTRheader, Curr );

    if( CHUNKsize & 1 ) {
        n = (*Reader)( &Pad, 1, 1, Where );
        if( n != 1 ) {
            nfree( Curr->OL_Data.O_Text->T_String );
            nfree( Curr->OL_Data.O_Text );
            nfree( Curr );
            return -27;
        }
        *NumBytes -= 1;
    }

    *Obj = Curr;
    return 1;
}


static int ReadOMSK( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct OMSKstruct
        OMSKheader;
    struct ATTRstruct
        OldATTR;
    int
        OldBBOX;
    ObjectList
        Curr;
    int
        i, n;
    ObjectList
        Temp,
        Head,
        Tail;
    long
        *LPoints;

    n = (*Reader)( &OMSKheader, sizeof(struct OMSKstruct), 1, Where );
    if( n != 1 ) {
        return -32;
    }
    *NumBytes -= sizeof(struct OMSKstruct);

    Curr = nalloc( sizeof( struct _ol ) );
    DR2DtoPV( &ATTRheader, Curr );

    n = OMSKheader.NumPoints;
    Curr->OL_Data.O_Mask = nalloc( sizeof(ObjMask) );
    Curr->OL_Data.O_Mask->Path = nalloc(2*n*sizeof(float));
    LPoints = nalloc( 2*n*sizeof(long) );
    Curr->OL_Header.OH_Size = OMSKheader.NumPoints;

    n = (*Reader)( LPoints, 2*n*sizeof(long), 1, Where );
    if( n != 1 ) {
        nfree( LPoints );
        nfree( Curr->OL_Data.O_Mask->Path );
        nfree( Curr->OL_Data.O_Mask );
        nfree( Curr );
        return -33;
    }

    n = OMSKheader.NumPoints;
    for( i = 0; i < n; i++ ) {
        if( LPoints[2*i] == DR2D_IND ) {
            SET_IND( Curr->OL_Data.O_Mask->Path, i );
            SET_FLG( Curr->OL_Data.O_Mask->Path, i, LPoints[2*i+1] );
        }
        else {
            IEEEtoFLOAT(        LPoints[2*i],
                                Curr->OL_Data.O_Mask->Path + 2*i );
            IEEEtoFLOAT(        LPoints[2*i+1],
                                Curr->OL_Data.O_Mask->Path + 2*i+1 );
        }
    }
    nfree( LPoints );

    Curr->OL_Header.OH_Kind = O_MASK;
    *NumBytes -= 2*n*sizeof(long);

    OldBBOX = BBOXvalid;
    if( BBOXvalid ) {
        IEEEtoFLOAT( BBOXheader.XMin, &Curr->OL_XMin );
        IEEEtoFLOAT( BBOXheader.XMax, &Curr->OL_XMax );
        IEEEtoFLOAT( BBOXheader.YMin, &Curr->OL_YMin );
        IEEEtoFLOAT( BBOXheader.YMax, &Curr->OL_YMax );
    }
    BBOXvalid = 0;

    OldATTR = ATTRheader;
    Head = Tail = 0;
    do {
        Temp = 0;
        n = ReadObject( &Temp,Reader,Where,NumBytes );
        if( Temp ) {
            AddToTail( (void *)Temp, (void *)&Head, (void *)&Tail );
        }
    } while( n == 1 );
    Curr->OL_Data.O_Mask->Contents = Head;
    ATTRheader = OldATTR;

    if( n < 0 ) {
        nfree( Curr->OL_Data.O_Mask->Path );
        nfree( Curr->OL_Data.O_Mask );
        nfree( Curr );
        return -n;
    }
    else {
        if( !OldBBOX ) {
            ObjExtent( Curr,    &Curr->OL_XMin, &Curr->OL_YMin,
                                &Curr->OL_XMax, &Curr->OL_YMax, 1       );
        }
        *Obj = Curr;
        return 1;
    }
}



static int ReadXTRN( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct XTRNstruct
        XTRNheader;
    struct ATTRstruct
        OldATTR;
    int
        OldBBOX;
    ObjectList
        New,
        Curr;
    int
        n;

    n = (*Reader)( &XTRNheader, sizeof(struct XTRNstruct), 1, Where );
    if( n != 1 ) {
        return -32;
    }
    *NumBytes -= sizeof(struct XTRNstruct);

    Curr = nalloc( sizeof( struct _ol ) );
    Curr->OL_Data.O_Extern = nalloc( sizeof(ObjExtern) );
    Curr->OL_Data.O_Extern->CallBack = nalloc( XTRNheader.ApplNameLength );
    n = (*Reader)( Curr->OL_Data.O_Extern->CallBack,
                                XTRNheader.ApplNameLength, 1, Where );
    *NumBytes -= XTRNheader.ApplNameLength;

    if( n != 1 ) {
        nfree( Curr->OL_Data.O_Extern->CallBack );
        nfree( Curr->OL_Data.O_Extern );
        nfree( Curr );
        return -33;
    }
    Curr->OL_Data.O_Extern->Flags = XTRNheader.ApplCallBacks;
    Curr->OL_Header.OH_Kind = O_EXTERNAL;
    Curr->OL_Data.O_Extern->Object = 0;

    OldBBOX = BBOXvalid;

    OldATTR = ATTRheader;

    New = 0;
    do {
        n = ReadObject( &New, Reader, Where, NumBytes );
    } while( (n >= 0) && !New );

    New->OL_Prev = New->OL_Next = 0;
    Curr->OL_Data.O_Extern->Object = New;

    ATTRheader = OldATTR;
    BBOXvalid = OldBBOX;

    if( n < 0 ) {
        nfree( Curr->OL_Data.O_Extern->CallBack );
        nfree( Curr->OL_Data.O_Extern );
        nfree( Curr );
        return n;
    }

    DR2DtoPV( &ATTRheader, Curr );
    *Obj = Curr;
    return 1;
}



static int ReadGRUP( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct BBOXstruct
        SaveBBOX;
    struct GRUPstruct
        GRUPheader;
    struct ATTRstruct
        OldATTR;
    ObjectList
        Curr, Temp, Tail;
    int
        BBOXsave, n;

    *Obj = 0;

    n = (*Reader)( &GRUPheader, sizeof(struct GRUPstruct), 1, Where );
    if( n != 1 ) {
        return -34;
    }
    *NumBytes -= sizeof(struct GRUPstruct);

    Curr = nalloc( sizeof( struct _ol ) );
    Curr->OL_Header.OH_Size = GRUPheader.NumObjs;
    Curr->OL_Header.OH_Kind = O_GROUP;

    BBOXsave = BBOXvalid;
    SaveBBOX = BBOXheader;
    if( BBOXvalid ) {
        IEEEtoFLOAT( BBOXheader.XMin, &Curr->OL_XMin );
        IEEEtoFLOAT( BBOXheader.XMax, &Curr->OL_XMax );
        IEEEtoFLOAT( BBOXheader.YMin, &Curr->OL_YMin );
        IEEEtoFLOAT( BBOXheader.YMax, &Curr->OL_YMax );
    }
    BBOXvalid = 0;

    OldATTR = ATTRheader;
    Curr->OL_Data.O_Objs = Tail = 0;
    do {
        Temp = 0;
        n = ReadObject( &Temp, Reader, Where, NumBytes );
        if( Temp ) {
            AddToTail((void *)Temp,(void *)&Curr->OL_Data.O_Objs,(void *)&Tail);
        }
    } while( n == 1 );
    ATTRheader = OldATTR;

    if( n < 0 ) {
        FreeList( Curr->OL_Data.O_Objs );
        nfree( Curr );
        return n;
    }
    else {
        BBOXvalid = BBOXsave;
        BBOXheader = SaveBBOX;
        DR2DtoPV( &ATTRheader, Curr );
        *Obj = Curr;
        return 1;
    }
}



static int ReadFILL( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct FILLstruct
        FILLheader;
    struct ATTRstruct
        OldATTR;
    struct BBOXstruct
        OldBBOX;
    int
        OldBBOXvalid;
    ObjectList
        Curr;
    int
        i, n;
    char
        Buff[2];

    n = (*Reader)( &FILLheader, sizeof(struct FILLstruct), 1, Where );
    if( n != 1 ) {
        return -35;
    }
    *NumBytes -= sizeof(struct FILLstruct);

    if( (FILLheader.FillID < 0) || (FILLheader.FillID > NUM_PATT) ) {
        for( i = 0; i < *NumBytes; i += 2 ) {
            n = (*Reader)( Buff, 2, 1, Where );
            if( n != 1 ) {
                return -36;
            }
        }
        *NumBytes = 0;
        return 1;
    }

    OldBBOXvalid = BBOXvalid;
    OldBBOX = BBOXheader;
    BBOXvalid = 0;

    OldATTR = ATTRheader;
    Curr = 0;
    do {
        n = ReadObject( &Curr, Reader, Where, NumBytes );
    } while( (n >= 0) && !Curr );
    ATTRheader = OldATTR;

    if( (n < 0) || !Curr ) {
        return n;
    }

    if( OldBBOXvalid ) {
        IEEEtoFLOAT( OldBBOX.XMin, &Curr->OL_XMin );
        IEEEtoFLOAT( OldBBOX.YMin, &Curr->OL_YMin );
        IEEEtoFLOAT( OldBBOX.XMax, &Curr->OL_XMax );
        IEEEtoFLOAT( OldBBOX.YMax, &Curr->OL_YMax );
    }
    else {
        ObjExtent( Curr,        &Curr->OL_XMin, &Curr->OL_YMin,
                                &Curr->OL_XMax, &Curr->OL_YMax, 1       );
    }
    Curr->OL_Prev = Curr->OL_Next = 0;

    n = FILLheader.FillID;
    if( Proj->LinePatts[n] )            FreeList(Proj->LinePatts[n]);
    Proj->PattChanged[n] = 1;
    Proj->LinePatts[n] = Curr;
    UpdatePat( n );
    return 1;
}



static int ReadFORM( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    long
        ID;
    int
        Size;
    int
        i, n;
    char
        Buff[2];
    struct FORMstruct
        NESTheader;

    *Obj = 0;

    n = (*Reader)( &ID, 4, 1, Where );
    if( n != 1 ) {
        return -28;
    }

    if( ID != DR2D ) {
        FoundBad = 1;
        for( i = 4; i < CHUNKsize; i += 2 ) {
            n = (*Reader)( Buff, 2, 1, Where );
            if( n != 1 ) {
                return -29;
            }
        }
        return 1;
    }

    n = (*Reader)( &NESTheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return -30;
    }

    Size = CHUNKsize - sizeof(long) - sizeof(struct FORMstruct);

    switch( NESTheader.ID ) {
    case XTRN :
        return ReadXTRN( Obj, Reader, Where, &Size );

    case GRUP :
        return ReadGRUP( Obj, Reader, Where, &Size );

    case FILL :
        return ReadFILL( Obj, Reader, Where, &Size );

    case OMSK :
        return ReadOMSK( Obj, Reader, Where, &Size );

    default :
        FoundBad = 1;
        for( i = Size; i > 0; i -= 2 ) {
            n = (*Reader)( Buff, 2, 1, Where );
            if( n != 1 ) {
                return -31;
            }
        }
        return 1;
    }
}


static int ReadVBM( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    struct VBMstruct
        VBMheader;
    ObjectList
        Curr;
    int
        n;
    char
        *s;
    char
        Pad;

    /* Read the header */
    n = (*Reader)( &VBMheader, sizeof(struct VBMstruct), 1, Where );
    if( n != 1 ) {
        return -37;
    }

    s = nalloc( VBMheader.PathLen );
    n = (*Reader)( s, VBMheader.PathLen, 1, Where );
    if( n != 1 ) {
        nfree( s );
        return -38;
    }

    if( VBMheader.PathLen & 1 ) {
        n = (*Reader)( &Pad, 1, 1, Where );
        if( n != 1 ) {
            nfree( s );
            return -39;
        }
        /* The following is compatibility for ProVector 2.0 writing of VBM */
        /* chunks */
        if( CHUNKsize & 1 ) {
            *NumBytes -= 1;
        }
    }

    Curr = (ObjectList)nalloc( sizeof( struct _ol ) );
    DR2DtoPV( &ATTRheader, Curr );

    if( ReadBitmap( s, 0, &Curr->OL_Data.O_Bits ) < 0 ) {
        nfree( s );
        nfree( Curr );
        return 0;       /* Illegal EOF */
    }
    nfree( s );

    IEEEtoFLOAT( VBMheader.XPos, &(Curr->OL_Data.O_Bits->XPos) );
    IEEEtoFLOAT( VBMheader.YPos, &(Curr->OL_Data.O_Bits->YPos) );
    IEEEtoFLOAT( VBMheader.XSize, &(Curr->OL_Data.O_Bits->XSize) );
    IEEEtoFLOAT( VBMheader.YSize, &(Curr->OL_Data.O_Bits->YSize) );
    IEEEtoFLOAT( VBMheader.Rotation, &(Curr->OL_Data.O_Bits->Rotation) );

    Curr->OL_Header.OH_Kind = O_BITMAP;
    ObjExtent( Curr,    &Curr->OL_XMin, &Curr->OL_YMin,
                        &Curr->OL_XMax, &Curr->OL_YMax, 1 );
    *Obj = Curr;
    return 0;
}


int ReadHeader( RP Reader, long *NBytes, void *Where )
{
    struct FORMstruct
        FILEheader;
    long
        ID;
    int
        n;
    ProjFont
        F;

    NumInfo = 0;

    /* Clear out all the font IDs... */
    for( F = FontsUsed; F; F = F->NextFont ) {
        F->FontID = -1;
    }

    n = (*Reader)( &FILEheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return 0;
    }

    if( FILEheader.ID != FORM ) {
        return 0;
    }

    n = (*Reader)( &ID, sizeof(long), 1, Where );
    if( n != 1 ) {
        return 0;
    }

    if( ID != DR2D ) {
        return 0;
    }

    FoundBad = FoundBadAttr = 0;
    CMYKread = 0;

    *NBytes = FILEheader.Size - sizeof(long);
    return 1;
}


void WrapupRead( int SetLayer )
{
    int
        i, Layer;

    if( SetLayer ) {
        for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
            if( Proj->LayerFlags[Layer] & LF_ACTIVE ) {
                break;
            }
        }

        if( Layer < Proj->NumLayers ) {
            Proj->CurrLayer = Layer;
        }
        else {
            Proj->CurrLayer = 0;
            Proj->LayerFlags[0] = LF_ACTIVE | LF_DISPLAYED;
        }
    }

    if( FoundBad ) {
        Error( "Unrecognized objects found", "" );
    }
    if( FoundBadAttr ) {
        Error( "Illegal attributes found", "" );
    }
}


int ReadFile( void )
{
    int
        NBytes;
    FILE
        *InputFile;
    ObjectList
        Curr;
    int
        i,
        Layer,
        Res;

    if( *InputName ) {
        /* Open the file */
        InputFile = fopen( InputName, "r" );
        if( !InputFile ) {
            Error( "Can't read %s", InputName );
            return 0;
        }

        if( !ReadHeader( (RP)fread, (long *)&NBytes, (void *)InputFile ) ) {
            Error( "%s: not DR2D", InputName );
            fclose( InputFile );
            return 0;
        }

        /* Read in the file */
        ChangeDefs = 1;
        Proj->PageType &= ~PT_MASK;             /* For old file */
        Proj->PageType |= PT_CUSTOM;            /* comaptibility */

        /* Free up the old color names */
        for( i = 0; i < Proj->NumColors; i++ ) {
            if( Proj->ColorNames[i] )   nfree( Proj->ColorNames[i] );
            Proj->ColorNames[i] = 0;
        }

        do {
            Res = ReadObject( &Curr, (RP)fread, (void *)InputFile, &NBytes );
            if( Res < 0 ) {
                Error( "Read error %d", (char *)Res );
                fclose( InputFile );
                ChangeDefs = 0;
                return 0;
            }
            else if( (Res > 0) && Curr ) {
                Layer = Curr->OL_Header.OH_Layer;
                AddToTail( (void *)Curr,        (void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
            }
        } while( Res > 0 );
        WrapupRead( 1 );
        fclose( InputFile );
        ChangeDefs = 0;
        return 1;
    }
    else {
        return 0;
    }
}


int ImportFile( char *FileName )
{
    int
        NBytes;
    FILE
        *InputFile;
    ObjectList
        Curr;
    int
        Layer,
        Res;
    ObjectList
        Last;

    if( *FileName ) {
        /* Open the file */
        InputFile = fopen( FileName, "r" );
        if( !InputFile ) {
            Error( "Can't read %s", FileName );
            return 0;
        }

        if( !ReadHeader( (RP)fread, (long *)&NBytes, (void *)InputFile ) ) {
            Error( "%s: not DR2D", FileName );
            fclose( InputFile );
            return 0;
        }

        /* Read in the file */
        StartSnooze();
        ChangeDefs = 0;
        Last = Proj->LastList[Proj->CurrLayer];
        PushUndo();

        Layer = Proj->CurrLayer;
        do {
            Res = ReadObject( &Curr, (RP)fread, (void *)InputFile, &NBytes );
            if( Res < 0 ) {
                Error( "Read error %d", (char *)Res );
                fclose( InputFile );
                ChangeDefs = 0;
                return 0;
            }
            else if( (Res > 0) && Curr ) {
                AddToTail( (void *)Curr,(void *)&Proj->LayerList[Layer],
                                        (void *)&Proj->LastList[Layer] );
                AddUndoAction( U_DELETE, (void *)Curr, (void *)0 );
            }
        } while( Res > 0 );

        WrapupRead( 0 );
        EndSnooze();

        fclose( InputFile );

        if( !Last )     Last = Proj->LayerList[Proj->CurrLayer];

        for( Curr = Last; Curr; Curr = Curr->OL_Next ) {
            DisplayNew( Curr, 0 );
        }
        FinishNew();

        ChangeDefs = 0;
        Proj->Saved = 0;
        return 1;
    }
    else {
        return 0;
    }
}


int ReadObject( ObjectList *Obj, RP Reader, void *Where, int *NumBytes )
{
    int
        Size, i, n;
    char
        Buff[2];
    struct FORMstruct
        CHUNKheader;

    *Obj = (ObjectList)0;
    if( *NumBytes == 0 ) {
        return 0;               /* End of file */
    }

    if( *NumBytes < sizeof(struct FORMstruct) ) {
        return -40;     /* Truncated file */
    }

    n = (*Reader)( &CHUNKheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return -41;                     /* Truncated file */
    }

    *NumBytes -= sizeof( struct FORMstruct );

    CHUNKsize = CHUNKheader.Size;       CHUNK_ID = CHUNKheader.ID;
    if( *NumBytes < CHUNKheader.Size ) {
        return -42;             /* Truncated file */
    }

    Size = CHUNKheader.Size;

    switch( CHUNKheader.ID ) {

    case DRHD :
        if( !ChangeDefs )       goto EatData;
        n = ReadDRHD( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case PPRF :
        if( !ChangeDefs )       goto EatData;
        n = ReadPPRF( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case TRAP :
        if( !ChangeDefs )       goto EatData;
        n = ReadTRAP( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case CNAM :
        if( !ChangeDefs )       goto EatData;
        n = ReadCNAM( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case GRAD :
        if( !ChangeDefs )       goto EatData;
        n = ReadGRAD( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case CMYK :
        if( !ChangeDefs )       goto EatData;
        n = ReadCMYK( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case CMAP :
        if( !ChangeDefs )       goto EatData;
        n = ReadCMAP( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case FONS :
        n = ReadFONS( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case DASH :
        if( !ChangeDefs )       goto EatData;
        n = ReadDASH( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case LAYR :
        if( !ChangeDefs )       goto EatData;
        n = ReadLAYR( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case ATTR :
        n = ReadATTR( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case BBOX :
        n = ReadBBOX( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case FORM : /* Could be a OMSK, GRUP, XTRN, or FILL */
        n = ReadFORM( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case VBM :
        n = ReadVBM( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case TPTH :
        n = ReadTPTH( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case STXT :
        n = ReadSTXT( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    case CPLY :
    case OPLY :
        n = ReadPoly( Obj, Reader, Where, NumBytes );
        if( n < 0 )     return n;
        break;

    default :
        FoundBad = 1;
EatData:
        for( i = 0; i < CHUNKheader.Size; i+= 2 ) {
            if( (*Reader)( Buff, 2, 1, Where ) != 1 ) {
                return -43;
            }
        }
        *NumBytes -= (CHUNKheader.Size + 1) & 0xFFFFFFFE;       /* Round up */
        return (*NumBytes != 0);
    }

    *NumBytes -= Size;

    return 1;           /* Success */
}


/*** EOF objread.c ***/
