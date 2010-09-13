#include "globals.h"


static int
    CheckOneMagnet( ObjectList, float *, float * );

int CheckMagnets( float *X, float *Y )
{
    SelectList
	Curr;

    for( Curr = Proj->Magnets; Curr; Curr = Curr->SL_Next ) {
	if( CheckOneMagnet( Curr->SL_Object, X, Y ) )	return 1;
    }
    return 0;
}


static int CheckOnePoly( float *Points, int Size, float *X, float *Y )
{
    int16
	DX, DY, OX, OY;
    int
	i, j;

    vp_vtog( Proj->Paper, *X, *Y, &DX, &DY );
    for( i = j = 0; i < Size; i += 2, j++ ) {
	if( GET_IND( Points, j ) )	continue;
	vp_vtog( Proj->Paper, Points[i], Points[i+1], &OX, &OY );
	if( (abs( OX - DX ) < 2*Gravity) && (abs( OY - DY ) < YMag*Gravity) ) {
	    *X = Points[i]; *Y = Points[i+1];
	    return 1;
	}
    }
    return 0;
}


static int CheckOneMagnet( ObjectList Obj, float *X, float *Y )
{
    float
	*Points;
    int
	Size;

    switch( Obj->OL_Header.OH_Kind ) {
    case O_O_BEZ :
    case O_C_BEZ :
	Points = Obj->OL_Data.O_Points;
	Size = 2*Obj->OL_Header.OH_Size;
	return CheckOnePoly( Points, Size, X, Y );
	break;

    case O_TEXTPATH :
	Points = Obj->OL_Data.O_TextPath->T_Path;
	Size = 2*Obj->OL_Data.O_TextPath->T_NumPath;
	return CheckOnePoly( Points, Size, X, Y );
	break;

    case O_EXTERNAL :
	return CheckOneMagnet( Obj->OL_Data.O_Extern->Object, X, Y );
	break;

    case O_MASK :
	Points = Obj->OL_Data.O_Mask->Path;
	Size = 2*Obj->OL_Header.OH_Size;
	if( !CheckOnePoly( Points, Size, X, Y ) ) {
	    for( Obj = Obj->OL_Data.O_Mask->Contents; Obj; Obj = Obj->OL_Next ) {
		if( CheckOneMagnet( Obj, X, Y ) ) {
		    return 1;
		}
	    }
	}
	break;
	
    case O_GROUP :
	for( Obj = Obj->OL_Data.O_Objs; Obj; Obj = Obj->OL_Next ) {
	    if( CheckOneMagnet( Obj, X, Y ) ) {
		return 1;
	    }
	}
	break;
    }
    return 0;
}


void DeMagnetize( ObjectList Obj )
{
    SelectList
	Curr;

    for( Curr = Proj->Magnets; Curr; Curr = Curr->SL_Next ) {
	if( Curr->SL_Object == Obj ) {
	    if( Curr->SL_Prev )		Curr->SL_Prev->SL_Next = Curr->SL_Next;
	    else			Proj->Magnets = Curr->SL_Next;
	    if( Curr->SL_Next )		Curr->SL_Next->SL_Prev = Curr->SL_Prev;
	    else			Proj->LastMagnet = Curr->SL_Prev;
	    nfree( Curr );
	    return;
	}
    }
}


void MakeMagnet( void )
{
    SelectList
	Curr,
 	New;

    for( Curr = Proj->Magnets; Curr; Curr = New ) {
	New = Curr->SL_Next;
	nfree( Curr );
    }
    Proj->Magnets = Proj->Selected;
    Proj->LastMagnet = Proj->LastSelect;

    for( Curr = Proj->Selected; Curr; Curr = Curr->SL_Next ) {
	HighlightObject( Curr->SL_Object );
    }
    Proj->Selected = Proj->LastSelect = 0;
}

/*** EOF magnet.c ***/
