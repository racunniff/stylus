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
#include "raster.h"

#ifndef DEMO_COPY

typedef int (*WP)( void *, int, int, void * );

/* Forward decls */
static int WriteBBOX( ObjectList Obj, WP Writer, void *Where );
static int WriteATTR( ObjectList Obj, WP Writer, void *Where );

/* Various DR2D header structs */
static struct DRHDstruct
    DRHDheader;
static struct LAYRstruct
    LAYRheader;
static struct DASHstruct
    DASHheader;
static struct STXTstruct
    STXTheader;
static struct POLYstruct
    POLYheader;
static struct FILLstruct
    FILLheader;
static struct FONSstruct
    FONSheader;
static struct VBMstruct
    VBMheader;

long ObjectSize( ObjectList Obj )
{
    int
        res;
    ObjectList
        Curr;
    RasterEntry
        *Rast;

    res = 0;
    if( WriteBBox ) {
        /* BBOX NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct BBOXstruct);
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_BITMAP :
        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* VBM NNNN {} */
        Rast = RasterCache + Obj->OL_Data.O_Bits->ID;
        res +=  sizeof(struct FORMstruct) +
                sizeof(struct VBMstruct) +
                strlen( Rast->PathName ) + 1;
        break;
    case O_MASK :
        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* FORM NNNN DR2D */
        res += sizeof(struct FORMstruct) + sizeof(long);
        /* MASK NNNN PPPP {} */
        res += sizeof(struct FORMstruct) + sizeof(struct OMSKstruct) +
                Obj->OL_Header.OH_Size * 2 * sizeof(float);
        /* Objects */
        for( Curr = Obj->OL_Data.O_Mask->Contents; Curr; Curr = Curr->OL_Next ) {
            res += ObjectSize( Curr );
        }
        break;
    case O_GROUP :
        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* FORM NNNN DR2D */
        res += sizeof(struct FORMstruct) + sizeof(long);
        /* GRUP NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct GRUPstruct);
        /* Objects */
        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            res += ObjectSize( Curr );
        }
        break;
    case O_TEXTPATH :
        /* Record the font use... */
        Obj->OL_Data.O_TextPath->T_Font->NumUses = 1;

        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* TPTH NNNN {} */
        res +=  sizeof(struct FORMstruct) + sizeof(struct TPTHstruct) +
                Obj->OL_Header.OH_Size +
                2 * sizeof(float) * Obj->OL_Data.O_TextPath->T_NumPath;
        break;
    case O_TEXT :
        Obj->OL_Data.O_Text->T_Font->NumUses = 1;

        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* STXT NNNN {} */
        res +=  sizeof(struct FORMstruct) +
                sizeof(struct STXTstruct) +
                Obj->OL_Header.OH_Size;
        break;
    case O_EXTERNAL :
        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* FORM NNNN DR2D */
        res += sizeof(struct FORMstruct) + sizeof(long);
        /* XTRN NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct XTRNstruct) +
                                strlen( Obj->OL_Data.O_Extern->CallBack ) + 1;
        /* Objects */
        res += ObjectSize( Obj->OL_Data.O_Extern->Object );
        break;
    case O_O_BEZ :
    case O_C_BEZ :
        /* ATTR NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct ATTRstruct);
        /* CPLY NNNN {} */
        res += sizeof(struct FORMstruct) + sizeof(struct POLYstruct) +
                        8*Obj->OL_Header.OH_Size;
        break;
    }
    return res + (res % 2);
}


int WriteObject( ObjectList Obj, WP Writer, void *Where )
{
    int
        i, n;
    char
        Pad;
    long
        Data[2];
    ObjectList
        Curr;
    struct FORMstruct
        OBJheader;
    struct XTRNstruct
        XTRNheader;
    struct GRUPstruct
        GRUPheader;
    struct TPTHstruct
        TPTHheader;
    struct OMSKstruct
        OMSKheader;
    RasterEntry
        *Rast;

    OBJheader.Size = ObjectSize( Obj ) - sizeof(struct FORMstruct);
    if( WriteBBox ) {
        OBJheader.Size -= sizeof(struct FORMstruct)+sizeof(struct BBOXstruct);
        if( WriteBBOX( Obj, Writer, Where ) < 0 ) {
            return 0;
        }
    }
    OBJheader.Size -= sizeof(struct FORMstruct) +  sizeof(struct ATTRstruct);

    if( WriteATTR( Obj, Writer, Where ) < 0 ) {
        return 0;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_TEXT :
        OBJheader.ID = STXT;
        /* De-pad it; we'll pad later */
        if( Obj->OL_Header.OH_Size & 1 ) {
            OBJheader.Size--;
        }
        break;
    case O_BITMAP :
        OBJheader.ID = VBM;
        Rast = RasterCache + Obj->OL_Data.O_Bits->ID;
        /* De-pad it; we'll pad later */
        if( (strlen( Rast->PathName ) + 1) & 1 ) {
            OBJheader.Size--;
        }
        break;
    case O_MASK :       OBJheader.ID = FORM;    break;
    case O_EXTERNAL :   OBJheader.ID = FORM;    break;
    case O_GROUP :      OBJheader.ID = FORM;    break;
    case O_TEXTPATH :   OBJheader.ID = TPTH;    break;
    case O_C_BEZ :      OBJheader.ID = CPLY;    break;
    case O_O_BEZ :      OBJheader.ID = OPLY;    break;
    }

    n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return 0;
    }

    switch( Obj->OL_Header.OH_Kind ) {
    case O_EXTERNAL :
        Data[0] = DR2D;
        n = (*Writer)( Data, sizeof(long), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        OBJheader.ID = XTRN;
        OBJheader.Size = sizeof(struct XTRNstruct) +
                        (strlen(Obj->OL_Data.O_Extern->CallBack) + 2) &
                                        0xFFFFFFFE;
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        XTRNheader.ApplCallBacks = Obj->OL_Data.O_Extern->Flags;
        XTRNheader.ApplNameLength = strlen(Obj->OL_Data.O_Extern->CallBack) + 1;
        n = (*Writer)( &XTRNheader, sizeof(struct XTRNstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }
        n = (*Writer)( Obj->OL_Data.O_Extern->CallBack,
                                (XTRNheader.ApplNameLength + 1) & 0xFFFFFFFE,
                                1, Where );
        if( n != 1 ) {
            return 0;
        }

        if( !WriteObject( Obj->OL_Data.O_Extern->Object, Writer, Where ) ) {
            return 0;
        }
        break;

    case O_MASK :
        Data[0] = DR2D;
        n = (*Writer)( Data, sizeof(long), 1, Where );
        if( n != 1 ) {
            return 0;
        }
        OBJheader.ID = OMSK;
        OBJheader.Size = sizeof(struct OMSKstruct);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }
        OMSKheader.NumPoints = Obj->OL_Header.OH_Size;
        for(    i = 0, Curr = Obj->OL_Data.O_Mask->Contents;
                Curr;
                i++, Curr = Curr->OL_Next )
        {
            /* NOTHING */
        }
        OMSKheader.NumObjs = i;
        n = (*Writer)( &OMSKheader, sizeof(struct OMSKstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( GET_IND( Obj->OL_Data.O_Mask->Path, i ) ) {
                Data[0] = DR2D_IND;
                Data[1] = GET_FLG( Obj->OL_Data.O_Mask->Path, i );
            }
            else {
                FLOATtoIEEE( Obj->OL_Data.O_Mask->Path[2*i], &Data[0] );
                FLOATtoIEEE( Obj->OL_Data.O_Mask->Path[2*i+1], &Data[1] );
            }
            n = (*Writer)( Data, sizeof(long), 2, Where );
            if( n != 2 ) {
                return 0;
            }
        }
        for( Curr=Obj->OL_Data.O_Mask->Contents; Curr; Curr=Curr->OL_Next ) {
            if( !WriteObject( Curr, Writer, Where ) ) {
                return 0;
            }
        }
        break;

    case O_GROUP :
        Data[0] = DR2D;
        n = (*Writer)( Data, sizeof(long), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        OBJheader.ID = GRUP;
        OBJheader.Size = sizeof(struct GRUPstruct);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        GRUPheader.NumObjs = Obj->OL_Header.OH_Size;
        n = (*Writer)( &GRUPheader, sizeof(struct GRUPstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        for( Curr = Obj->OL_Data.O_Objs; Curr; Curr = Curr->OL_Next ) {
            if( !WriteObject( Curr, Writer, Where ) ) {
                return 0;
            }
        }
        break;

    case O_BITMAP :
        FLOATtoIEEE( Obj->OL_Data.O_Bits->XPos, &VBMheader.XPos );
        FLOATtoIEEE( Obj->OL_Data.O_Bits->YPos, &VBMheader.YPos );
        FLOATtoIEEE( Obj->OL_Data.O_Bits->XSize, &VBMheader.XSize );
        FLOATtoIEEE( Obj->OL_Data.O_Bits->YSize, &VBMheader.YSize );
        FLOATtoIEEE( Obj->OL_Data.O_Bits->Rotation, &VBMheader.Rotation );
        Rast = RasterCache + Obj->OL_Data.O_Bits->ID;
        VBMheader.PathLen = i = strlen( Rast->PathName ) + 1;;
        n = (*Writer)( &VBMheader, sizeof(struct VBMstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        n = (*Writer)( Rast->PathName, i, 1, Where );
        if( n != 1 ) {
            return 0;
        }
        if( i & 1 ) {
            Pad = 0;
            n = (*Writer)( &Pad, 1, 1, Where );
            if( n != 1 )        return 0;
        }
        break;

    case O_TEXTPATH :
        TPTHheader.WhichFont = Obj->OL_Data.O_TextPath->T_Font->FontID;
        FLOATtoIEEE( Obj->OL_Data.O_TextPath->T_XSize,  &TPTHheader.CharW );
        FLOATtoIEEE( Obj->OL_Data.O_TextPath->T_YSize,  &TPTHheader.CharH );
        TPTHheader.NumChars = Obj->OL_Header.OH_Size;
        TPTHheader.NumPoints = Obj->OL_Data.O_TextPath->T_NumPath;
        n = (*Writer)( &TPTHheader, sizeof(struct TPTHstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }
        n = (*Writer)( Obj->OL_Data.O_TextPath->T_String,
                                Obj->OL_Header.OH_Size, 1, Where );
        if( n != 1 ) {
            return 0;
        }
        if( Obj->OL_Header.OH_Size & 1 ) {
            Pad = 0;
            n = (*Writer)( &Pad, 1, 1, Where );
            if( n != 1 )        return 0;
        }
        for( i = 0; i < Obj->OL_Data.O_TextPath->T_NumPath; i++ ) {
            if( GET_IND( Obj->OL_Data.O_TextPath->T_Path, i ) ) {
                Data[0] = DR2D_IND;
                Data[1] = GET_FLG( Obj->OL_Data.O_TextPath->T_Path, i );
            }
            else {
                FLOATtoIEEE( Obj->OL_Data.O_TextPath->T_Path[2*i], &Data[0] );
                FLOATtoIEEE( Obj->OL_Data.O_TextPath->T_Path[2*i+1], &Data[1] );
            }
            n = (*Writer)( Data, sizeof(long), 2, Where );
            if( n != 2 ) {
                return 0;
            }
        }
        break;

    case O_TEXT :
        STXTheader.WhichFont = Obj->OL_Data.O_Text->T_Font->FontID;

        FLOATtoIEEE( Obj->OL_Data.O_Text->T_XPos,       &STXTheader.BaseX );
        FLOATtoIEEE( Obj->OL_Data.O_Text->T_YPos,       &STXTheader.BaseY );
        FLOATtoIEEE( Obj->OL_Data.O_Text->T_XSize,      &STXTheader.CharW );
        FLOATtoIEEE( Obj->OL_Data.O_Text->T_YSize,      &STXTheader.CharH );
        FLOATtoIEEE( Obj->OL_Data.O_Text->T_Rot,        &STXTheader.Rotation );
        STXTheader.NumChars = Obj->OL_Header.OH_Size;

        n = (*Writer)( &STXTheader, sizeof(struct STXTstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }
        n = (*Writer)( Obj->OL_Data.O_Text->T_String,
                        Obj->OL_Header.OH_Size, 1, Where );
        if( n != 1 ) {
            return 0;
        }
        if( Obj->OL_Header.OH_Size & 1 ) {
            Pad = 0;
            n = (*Writer)( &Pad, 1, 1, Where );
            if( n != 1 )        return 0;
        }
        break;

    case O_O_BEZ :
    case O_C_BEZ :
        POLYheader.NumPoints = Obj->OL_Header.OH_Size;
        n = (*Writer)( &POLYheader, sizeof(struct POLYstruct), 1, Where );
        if( n != 1 ) {
            return 0;
        }

        for( i = 0; i < Obj->OL_Header.OH_Size; i++ ) {
            if( GET_IND( Obj->OL_Data.O_Points, i ) ) {
                Data[0] = DR2D_IND;
                Data[1] = GET_FLG( Obj->OL_Data.O_Points, i );
            }
            else {
                FLOATtoIEEE( Obj->OL_Data.O_Points[2*i], &Data[0] );
                FLOATtoIEEE( Obj->OL_Data.O_Points[2*i+1], &Data[1] );
            }
            n = (*Writer)( Data, sizeof(long), 2, Where );
            if( n != 2 ) {
                return 0;
            }
        }
        break;
    }
    return 1;
}


static int WriteBBOX( ObjectList Obj, WP Writer, void *Where )
{
    struct FORMstruct
        BBOXheader;
    struct BBOXstruct
        BBOXbody;
    int
        n;

    BBOXheader.ID = BBOX;       BBOXheader.Size = sizeof(struct BBOXstruct);
    n = (*Writer)( &BBOXheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return -1;
    }

    FLOATtoIEEE( Obj->OL_XMin, &BBOXbody.XMin );
    FLOATtoIEEE( Obj->OL_YMin, &BBOXbody.YMin );
    FLOATtoIEEE( Obj->OL_XMax, &BBOXbody.XMax );
    FLOATtoIEEE( Obj->OL_YMax, &BBOXbody.YMax );

    n = (*Writer)( &BBOXbody, sizeof(struct BBOXstruct), 1, Where );
    if( n != 1 ) {
        return -1;
    }
    return 0;
}


static int WriteATTR( ObjectList Obj, WP Writer, void *Where )
{
    struct FORMstruct
        ATTRheader;
    struct ATTRstruct
        ATTRbody;
    int
        n;

    ATTRheader.ID = ATTR;       ATTRheader.Size = sizeof(struct ATTRstruct);
    n = (*Writer)( &ATTRheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 ) {
        return -1;
    }

    ATTRbody.FillType = Obj->OL_Header.OH_FStyle;
    ATTRbody.JoinType = Obj->OL_Header.OH_EJoin;
    ATTRbody.EdgePattern = Obj->OL_Header.OH_EStyle;
    ATTRbody.ArrowHeads = 0;
    ATTRbody.FillValue = Obj->OL_Header.OH_FColor;
    ATTRbody.EdgeValue = Obj->OL_Header.OH_EColor;
    if( WriteDefs ) {
        ATTRbody.WhichLayer = Obj->OL_Header.OH_Layer;
    }
    else {
        ATTRbody.WhichLayer = 0;
    }
    FLOATtoIEEE( Obj->OL_Header.OH_Weight, &ATTRbody.EdgeThick );

    n = (*Writer)( &ATTRbody, sizeof(struct ATTRstruct), 1, Where );
    if( n != 1 ) {
        return -1;
    }
    return 0;
}

#endif /* not DEMO_COPY */


void FindMaxes( int *MaxC, int *MaxF, int *MaxE )
{
    int
        MaxColor,
        MaxFill,
        MaxEdge;

    MaxColor = Proj->NumColors - 1;

    for( MaxFill = NUM_PATT - 1; MaxFill >= 0; MaxFill-- ) {
        if( Proj->PattChanged[MaxFill] ) {
            break;
        }
    }

    MaxEdge = 4;
    *MaxC = MaxColor + 1;
    *MaxF = MaxFill + 1;
    *MaxE = MaxEdge + 1;
}


#ifndef DEMO_COPY

static void MakePPRF( void )
{
    char
        *s;

    s = PPRFstrings;
    switch( Proj->Units ) {
    case U_INCH :       strcpy( s, "Units=Inch" );      break;
    case U_CM :         strcpy( s, "Units=CM" );        break;
    case U_PICA :       strcpy( s, "Units=Pica" );      break;
    }
    s += strlen( s ) + 1;

    if( Proj->PageType & PT_PORTRAIT )  strcpy( s, "Portrait=True" );
    else                                strcpy( s, "Portrait=False" );
    s += strlen( s ) + 1;

    switch( Proj->PageType & PT_MASK ) {
    case PT_STANDARD :  strcpy( s, "PageType=Standard" );       break;
    case PT_LEGAL :     strcpy( s, "PageType=Legal" );          break;
    case PT_B4 :        strcpy( s, "PageType=B4" );             break;
    case PT_B5 :        strcpy( s, "PageType=B5" );             break;
    case PT_A3 :        strcpy( s, "PageType=A3" );             break;
    case PT_A4 :        strcpy( s, "PageType=A4" );             break;
    case PT_A5 :        strcpy( s, "PageType=A5" );             break;
    case PT_CUSTOM :    strcpy( s, "PageType=Custom" );         break;
    }
    s += strlen( s ) + 1;

    sprintf( s, "GridSize=%g", (Proj->GridSize) );
    s += strlen( s ) + 1;

    sprintf( s, "PlotBounds=%g,%g,%g,%g",
                        (Proj->PlotMinX),
                        (Proj->PlotMinY),
                        (Proj->PlotMaxX),
                        (Proj->PlotMaxY)        );
    s += strlen( s ) + 1;

    PPRFsize = s - PPRFstrings;
}


int WriteHeader( WP Writer, void *Where, long OSize )
{
    unsigned char
        NewColor[3];
    int
        MaxColor, MaxFill, MaxEdge,
        r, g, b,
        i, j, n;
    char
        Pad;
    long
        FORMid;
    ProjFont
        Curr;
    struct FORMstruct
        OBJheader;
    struct CNAMstruct
        CNAMhdr;
    struct GRADstruct
        GRADhdr;
    long
        Cvt[4];

    /* [FORM nnnn] { DR2D */
    OBJheader.Size = OSize + sizeof(long);

    /* DRHD nnnn { } */
    OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct DRHDstruct);

    if( !WriteDefs )    goto WriteData;

    /* Create the project prefs struct */
    MakePPRF();
    OBJheader.Size += sizeof(struct FORMstruct) + PPRFsize;
    if( PPRFsize & 1 )  OBJheader.Size++;

    FindMaxes( &MaxColor, &MaxFill, &MaxEdge );

    if( MaxColor ) {
        /* CMYK nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct) + MaxColor*4;

        /* CMAP nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct) + MaxColor*3;
        if( OBJheader.Size & 1 )        OBJheader.Size += 1;

        /* CNAM nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct)
                                + sizeof(struct CNAMstruct) + 1;
        for( i = 0; i < MaxColor; i++ ) {
            if( Proj->ColorNames[i] ) {
                OBJheader.Size += strlen( Proj->ColorNames[i] ) + 1;
            }
            else {
                OBJheader.Size += 1;
            }
        }
        if( OBJheader.Size & 1 )        OBJheader.Size += 1;

        /* TRAP nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct)
                                + sizeof(struct CNAMstruct);
        OBJheader.Size += MaxColor*4*sizeof(TRAP_TYPE);
    }

    for( i = 0; i < Proj->NumLayers; i++ ) {
        /* LAYR nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct LAYRstruct);
    }

    for( i = 1; i < MaxEdge; i++ ) {
        /* DASH nnnn {} */
        OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct DASHstruct);
        OBJheader.Size += vp_NumDashes[i]*sizeof(long);
    }

    for( i = 0; i < MaxFill; i++ ) {
        if( Proj->LinePatts[i] ) {
            /* FORM nnnn { DR2D */
            OBJheader.Size += sizeof(struct FORMstruct) + sizeof(long);
            /* FILL nnnn { } */
            OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct FILLstruct);
            /* obj */
            OBJheader.Size += ObjectSize( Proj->LinePatts[i] );
        }
    }

    for( i = 0; i < Proj->NumGrads; i++ ) {
        if( !Proj->Grads[i] )   continue;
        /* GRAD nnnn */
        OBJheader.Size += sizeof(struct FORMstruct);
        /* Grad fill */
        OBJheader.Size += sizeof(struct GRADstruct);
        OBJheader.Size += Proj->Grads[i]->NumColors*sizeof(short);
    }

WriteData :
    for( Curr = FontsUsed; Curr; Curr = Curr->NextFont ) {
        /* FONS nnnn { } */
        if( !Curr->NumUses )    continue;
        OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct FONSstruct);
        OBJheader.Size += (strlen(Curr->FontName) + 2) & 0xFFFFFFFE;
    }


    /* Write FORM nnnn { */
    OBJheader.ID = FORM;
    n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 )        return 0;

    /* ...DR2D */
    FORMid = DR2D;
    n = (*Writer)( &FORMid, sizeof(long), 1, Where );
    if( n != 1 )        return 0;

    /* DRHD nnnn { } */
    OBJheader.Size = sizeof(struct DRHDstruct);
    OBJheader.ID = DRHD;
    n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 )        return 0;
    FLOATtoIEEE( Proj->P_XMIN, &DRHDheader.p_xmin );
    FLOATtoIEEE( Proj->P_YMIN, &DRHDheader.p_ymin );
    FLOATtoIEEE( Proj->P_XMAX, &DRHDheader.p_xmax );
    FLOATtoIEEE( Proj->P_YMAX, &DRHDheader.p_ymax );
    n = (*Writer)( &DRHDheader, sizeof(struct DRHDstruct), 1, Where );
    if( n != 1 )        return 0;

    /* Write FONS nnnn */
    for( i = 0, Curr = FontsUsed; Curr; i++, Curr = Curr->NextFont ) {
        if( !Curr->NumUses )    continue;

        OBJheader.ID = FONS;
        OBJheader.Size = sizeof(struct FONSstruct) +
                                (strlen(Curr->FontName) + 1);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;
        FONSheader.FontID = Curr->FontID = i;
        FONSheader.Pad1 = 0;
        FONSheader.Proportional = 1;
        FONSheader.Serif = 1;
        n = (*Writer)( &FONSheader, sizeof(struct FONSstruct), 1, Where );
        if( n != 1 )    return 0;
        n = (*Writer)( Curr->FontName,
                        (strlen(Curr->FontName) + 2) & 0xFFFFFFFE, 1, Where );
        if( n != 1 )    return 0;
    }

    if( !WriteDefs )    return 1;

    /* PPRF nnnn { } */
    OBJheader.Size = PPRFsize;
    OBJheader.ID = PPRF;
    n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
    if( n != 1 )        return 0;
    n = (*Writer)( PPRFstrings, (PPRFsize + 1) & 0xFFFFFFFE, 1, Where );
    if( n != 1 )        return 0;

    if( MaxColor ) {
        /* CMYK nnnn { } */
        OBJheader.Size = MaxColor*4;
        OBJheader.ID = CMYK;
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;
        n = (*Writer)( Proj->ColorMap, MaxColor*4, 1, Where );
        if( n != 1 )    return 0;

        /* CMAP nnnn { } */
        OBJheader.Size = MaxColor*3;
        OBJheader.ID = CMAP;
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;
        for( i = 0; i < MaxColor; i++ ) {
            CMYKtoRGB(  Proj->ColorMap[i][0],
                        Proj->ColorMap[i][1],
                        Proj->ColorMap[i][2],
                        Proj->ColorMap[i][3],
                        &r, &g, &b );
            NewColor[0] = r;
            NewColor[1] = g;
            NewColor[2] = b;
            n = (*Writer)( NewColor, 3, 1, Where );
            if( n != 1 )        return 0;
        }
        Pad = 0;
        if( OBJheader.Size & 1 ) {
            n = (*Writer)( &Pad, 1, 1, Where );
            if( !n )    return 0;
        }

        /* CNAM nnnn { } */
        OBJheader.Size = sizeof(struct CNAMstruct) + 1;
        OBJheader.ID = CNAM;
        for( i = 0; i < MaxColor; i++ ) {
            if( Proj->ColorNames[i] ) {
                OBJheader.Size += strlen( Proj->ColorNames[i] ) + 1;
            }
            else {
                OBJheader.Size += 1;
            }
        }
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        CNAMhdr.cmin = 0;
        CNAMhdr.cmax = MaxColor - 1;
        n = (*Writer)( &CNAMhdr, sizeof(struct CNAMstruct), 1, Where );
        if( n != 1 )    return 0;

        for( i = 0; i < MaxColor; i++ ) {
            if( Proj->ColorNames[i] ) {
                n = (*Writer)(  Proj->ColorNames[i],
                                strlen(Proj->ColorNames[i])+1,
                                1, Where );
            }
            else {
                n = (*Writer)(  "", 1, 1, Where );
            }
            if( n != 1 )        return 0;
        }
        Pad = 0;
        n = (*Writer)( &Pad, 1, 1, Where );
        if( n != 1 )    return 1;

        if( OBJheader.Size & 1 ) {
            n = (*Writer)( &Pad, 1, 1, Where );
            if( !n )    return 0;
        }

        /* TRAP nnnn { } */
        OBJheader.Size = sizeof(struct CNAMstruct) +
                                4*MaxColor*sizeof(TRAP_TYPE);
        OBJheader.ID = TRAP;
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        CNAMhdr.cmin = 0;
        CNAMhdr.cmax = MaxColor - 1;
        n = (*Writer)( &CNAMhdr, sizeof(struct CNAMstruct), 1, Where );
        if( n != 1 )    return 0;
        n = (*Writer)( Proj->Trapping, 4*MaxColor*sizeof(TRAP_TYPE), 1,
                        Where );
        if( n != 1 )    return 0;
    }

    for( i = 0; i < Proj->NumLayers; i++ ) {
        /* LAYR nnnn { } */
        OBJheader.ID = LAYR;
        OBJheader.Size = sizeof(struct LAYRstruct);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        LAYRheader.LayerID = i;
        for( j = 0; j < 16; j++ )       LAYRheader.LayerName[j] = 0;
        strncpy( LAYRheader.LayerName, Proj->LayerNames[i], 15 );
        LAYRheader.Flags = Proj->LayerFlags[i];
        n = (*Writer)( &LAYRheader, sizeof(struct LAYRstruct), 1, Where );
        if( n != 1 )    return 0;
    }

    /* Write DASHnnnn */
    for( i = 1; i < MaxEdge; i++ ) {
        OBJheader.ID = DASH;
        OBJheader.Size = sizeof(struct DASHstruct);
        OBJheader.Size += vp_NumDashes[i]*sizeof(long);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        DASHheader.DashID = i;
        DASHheader.NumDashes = vp_NumDashes[i];
        n = (*Writer)( &DASHheader, sizeof(struct DASHstruct), 1, Where );
        if( n != 1 )    return 0;

        for( j = 0; j < vp_NumDashes[i]; j++ ) {
            FLOATtoIEEE( vp_Dashes[i][j], &FORMid );
            n = (*Writer)( &FORMid, sizeof(long), 1, Where );
            if( n != 1 )        return 0;
        }
    }

    /* Write FILLnnnn */
    for( i = 0; i < MaxFill; i++ ) {
        if( !Proj->LinePatts[i] )       continue;

        /* FORM nnnn { DR2D */
        OBJheader.ID = FORM;
        OBJheader.Size = sizeof(long);
        /* FILL nnnn { } */
        OBJheader.Size += sizeof(struct FORMstruct) + sizeof(struct FILLstruct);
        /* obj */
        OBJheader.Size += ObjectSize( Proj->LinePatts[i] );
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        FORMid = DR2D;
        n = (*Writer)( &FORMid, sizeof(long), 1, Where );
        if( n != 1 )    return 0;

        OBJheader.ID = FILL;
        OBJheader.Size = sizeof(struct FILLstruct);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;

        FILLheader.FillID = i;
        n = (*Writer)( &FILLheader, sizeof(struct FILLstruct), 1, Where );
        if( n != 1 )    return 0;

        if( !WriteObject( Proj->LinePatts[i], Writer, Where ) ) {
            return 0;
        }
    }

    /* Write GRADnnnn */
    for( i = 0; i < Proj->NumGrads; i++ ) {
        if( !Proj->Grads[i] )   continue;
        OBJheader.ID = GRAD;
        OBJheader.Size = sizeof(struct GRADstruct);
        OBJheader.Size += Proj->Grads[i]->NumColors * sizeof(short);
        n = (*Writer)( &OBJheader, sizeof(struct FORMstruct), 1, Where );
        if( n != 1 )    return 0;
        GRADhdr.FillID = i;
        GRADhdr.GradType = Proj->Grads[i]->GradType;
        GRADhdr.GradInterp = Proj->Grads[i]->GradInterp;
        GRADhdr.NumColors = Proj->Grads[i]->NumColors;
        GRADhdr.Pad0 = 0;
        FLOATtoIEEE( Proj->Grads[i]->GradParms[0], &GRADhdr.GradX );
        FLOATtoIEEE( Proj->Grads[i]->GradParms[1], &GRADhdr.GradY );
        FLOATtoIEEE( Proj->Grads[i]->GradParms[2], &GRADhdr.GradAngle );
        n = (*Writer)( &GRADhdr, sizeof(struct GRADstruct), 1, Where );
        if( n != 1 )    return 0;
        n = (*Writer)( Proj->Grads[i]->GradColors,
                        Proj->Grads[i]->NumColors*sizeof(short), 1, Where );
        if( n != 1 )    return 0;
    }
    
    return 1;
}


void WrapupWrite( void )
{
}


int WriteFile( void )
{
    int
        Layer;
    long
        ObjSize;
    ObjectList
        Curr;
    FILE
        *OutputFile;
    ProjFont
        Which;

    WriteDefs = 1;
    if( *OutputName ) {
        OutputFile = fopen( OutputName, "w" );
        if( !OutputFile ) {
            Error( "Can't create %s", OutputName );
            return 0;
        }

        for( Which = FontsUsed; Which; Which = Which->NextFont ) {
            Which->NumUses = 0;
        }

        ObjSize = 0;
        for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
            for( Curr = Proj->LayerList[Layer]; Curr; Curr = Curr->OL_Next ) {
                ObjSize += ObjectSize( Curr );
            }
        }

        if( !WriteHeader( (WP)fwrite, (void *)OutputFile, ObjSize ) ) {
            Error( "Can't write %s", OutputName );
            fclose( OutputFile );
            return 0;
        }

        for( Layer = 0; Layer < Proj->NumLayers; Layer++ ) {
            for( Curr = Proj->LayerList[Layer]; Curr; Curr = Curr->OL_Next ) {
                if( !WriteObject( Curr, (WP)fwrite, (void *)OutputFile ) ) {
                    Error( "Can't write %s", OutputName );
                    WrapupWrite();
                    fclose( OutputFile );
                    return 0;
                }
            }
        }
        WrapupWrite();
        fclose( OutputFile );
        return 1;
    }
    else {
        return 0;
    }
}

#endif


/*** EOF objfile.c ***/
