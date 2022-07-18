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

typedef struct _seg
    *Segment;

struct _seg {
    unsigned short
        SegRefs,                        /* Reference count */
        SegId,                          /* ID of the segment */
        SegSize;                        /* Size of the segment */
    short
        CreateLevel,                    /* Level segment created at */
        SaveLevel;                      /* Current level segment at */
    Segment
        NextSeg;                        /* Next segment in hash table */
    Var
        SegData[1];                     /* Actual data */
};

#define MAXSAVELEVEL    20              /* Maximum # of nested saves */

static short
    CurrSaveLevel = -1;

typedef struct {
    Segment
        SaveList;                       /* List of segments saved */
    long
        GSaveLevel;                     /* gsave level when saved */
} Save;

Save
    SaveStack[MAXSAVELEVEL];

unsigned char
    TypeAttrs[] = {
        /* TY_NULL */   0,
        /* TY_INT */    ATT_NUMERIC,
        /* TY_REAL */   ATT_NUMERIC,
        /* TY_BOOL */   0,
        /* TY_NAME */   ATT_STRING,
        /* TY_OP */     0,
        /* TY_FILE */   0,
        /* TY_MARK */   0,
        /* TY_SAVE */   0,
        /* TY_FONT */   0,
        /* TY_ARRAY */  ATT_COMPOSITE,
        /* TY_STRING */ ATT_STRING | ATT_COMPOSITE,
        /* TY_DICT */   ATT_COMPOSITE,
    };

Var
    OpStack[OPSTACKSIZE],
    NullVar = { TY_NULL, ACC_UNLIMITED|ACC_LITERAL, 0, 0 },
    MarkVar = { TY_OP, ACC_EXONLY, 0, OP_MARK },
    EndMarkVar = { TY_OP, ACC_EXONLY, 0, OP_ENDMARK };
int
    OpStackSize;

#define NUMSEG  512

static Segment
    SegHash[NUMSEG];
static unsigned short
    NumSegs = 1;

Segment FindSeg( int ID, Segment *Prev )
{
    Segment
        Curr;

    for(        *Prev = 0, Curr = SegHash[ID%NUMSEG];
                Curr;
                *Prev = Curr, Curr = Curr->NextSeg      )
    {
        if( Curr->SegId == ID ) {
            return Curr;
        }
    }
    return 0;
}


int CreateArray( int NumElems, SegPtr *Res )
{
    Segment
        Curr;
    int
        i;

    Curr = MALLOC( sizeof(struct _seg) + (NumElems-1)*sizeof(Var) );
    if( !Curr ) {
        return -E_VMERROR;
    }
    Curr->SegRefs = 1;
    Curr->CreateLevel = Curr->SaveLevel = CurrSaveLevel;
    Curr->SegId = NumSegs;
    Curr->SegSize = NumElems * sizeof(Var);
    Curr->NextSeg = SegHash[((int)NumSegs)%NUMSEG];
    SegHash[((int)NumSegs)%NUMSEG] = Curr;

    Res->Seg = NumSegs;
    Res->Offs = 0;

    for( i = 0; i < NumElems; i++ ) {
        Curr->SegData[i] = NullVar;
    }

    do {
        NumSegs++;
        if( NumSegs == 0 ) {
            NumSegs++;
        }
    } while( FindSeg( NumSegs,  &Curr ) );

    return 0;
}


int ArraySection( SegPtr Arr, int Start, SegPtr *Res )
{
    Segment
        Prev,
        Curr;

    Curr = FindSeg( Arr.Seg, &Prev );
    if( !Curr ) {
        if( Debugging ) printf( "ArraySection\n" );
        return -E_INTERNAL;
    }

    if( Curr->CreateLevel == CurrSaveLevel ) {
        /* Currently on the top of the stack */
        Curr->SegRefs++;
    }
    Res->Seg = Arr.Seg;
    Res->Offs = Arr.Offs + Start*sizeof(Var);
    return 0;
}


int GrowSegment( SegPtr Arr )
{
    Segment
        Prev,
        Curr;
    int
        i,
        OldSize,
        NewSize;

    if( Arr.Offs ) {
        if( Debugging ) printf( "GrowSegment 1\n" );
        return -E_INTERNAL;
    }

    Curr = FindSeg( Arr.Seg, &Prev );
    if( !Curr ) {
        if( Debugging ) printf( "GrowSegment 2\n" );
        return E_INTERNAL;
    }

    if( Curr->SegRefs > 1 ) {
        if( Debugging ) printf( "GrowSegment 3\n" );
        return E_INTERNAL;
    }

    OldSize = Curr->SegSize;
    NewSize = (3*OldSize)/2;

    Curr = REALLOC( Curr, sizeof(struct _seg) + (NewSize-1)*sizeof(Var) );
    if( !Curr ) {
        return -E_VMERROR;
    }

    Curr->SegSize = NewSize;

    for( i = OldSize; i < NewSize; i++ ) {
        Curr->SegData[i] = NullVar;
    }

    if( Prev )  Prev->NextSeg = Curr;
    else        SegHash[((int)Arr.Seg)%NUMSEG] = Curr;

    return 0;
}


int DestroySeg( SegPtr Arr )
{
    Segment
        Prev, Curr;

    Curr = FindSeg( Arr.Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }

    /* Unlike AddRef, we don't want to always do this. */
    /* We will leak some memory, but, oh, well. */
    if( Curr->CreateLevel != CurrSaveLevel ) {
        return 0;
    }

    Curr->SegRefs--;

    if( !Curr->SegRefs ) {
        if( Prev )      Prev->NextSeg = Curr->NextSeg;
        else            SegHash[((int)Arr.Seg)%NUMSEG] = Curr->NextSeg;
        FREE( Curr );
    }
    return 0;
}


int AddRef( SegPtr Arr )
{
    Segment
        Curr, Prev;

    Curr = FindSeg( Arr.Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }

#if 0
    /* This causes problems with the following code: */
    /* /vmr {restore} bind def  */
    /* save vmr */
    /* By deleting this, we may keep a few segments around more */
    /* than we need, but we won't end up freeing things that shouldn't */
    /* be freed. */
    if( Curr->CreateLevel != CurrSaveLevel ) {
        return 0;
    }
#endif

    Curr->SegRefs++;
    return 0;
}



int SegSize( SegPtr S )
{
    Segment
        Curr, Prev;

    Curr = FindSeg( S.Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }
    return Curr->SegSize - S.Offs;
}


int CreateString( int NumElems, SegPtr *Res )
{
    Segment
        Curr, Prev;
    char
        *Data;
    int
        i;

    i = CreateArray( (NumElems + sizeof(Var) - 1) / sizeof(Var), Res );
    if( i < 0 ) return i;

    Curr = FindSeg( Res->Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }

    Data = (char *)Curr->SegData;
    for( i = 0; i < NumElems; i++ ) {
        Data[i] = 0;
    }
    return 0;
}


int StringSection( SegPtr Str, int Start, SegPtr *Res )
{
    Segment
        Curr, Prev;

    Curr = FindSeg( Str.Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }

    if( Curr->CreateLevel == CurrSaveLevel ) {
        Curr->SegRefs++;
    }
    Res->Seg = Str.Seg;
    Res->Offs = Str.Offs + Start;
    return 0;
}


char *StrPtr( SegPtr Str )
{
    Segment
        Curr, Prev;

    Curr = FindSeg( Str.Seg, &Prev );
    if( !Curr ) {
        return 0;
    }
    return ((char *)Curr->SegData) + Str.Offs;
}


Var *VarPtr( SegPtr Str )
{
    Segment
        Curr, Prev;

    Curr = FindSeg( Str.Seg, &Prev );
    if( !Curr ) {
        return 0;
    }
    return Curr->SegData + (Str.Offs / sizeof(Var));
}

/* Save/restore procedures */
int Damage( SegPtr Arr )
{
    Segment
        New, Curr, Prev;
    int
        i, n;

    Curr = FindSeg( Arr.Seg, &Prev );
    if( !Curr ) {
        return -E_INTERNAL;
    }

    if( Curr->SaveLevel != CurrSaveLevel ) {
        New = MALLOC( sizeof(struct _seg) + Curr->SegSize - sizeof(Var) );
        if( !New ) {
            return -E_VMERROR;
        }
        *New = *Curr;
        n = Curr->SegSize / sizeof(Var);
        for( i = 1; i < n; i++ ) {
            New->SegData[i] = Curr->SegData[i];
        }
        New->NextSeg = SaveStack[CurrSaveLevel].SaveList;
        SaveStack[CurrSaveLevel].SaveList = New;

        /* Update the save level */
        Curr->SaveLevel = CurrSaveLevel;
    }
    return 0;
}


int DoSave( Var *Res )
{
    int
        g;

    if( CurrSaveLevel >= (MAXSAVELEVEL-1) ) {
        return -E_LIMITCHECK;
    }

    g = DoGSave();
    if( g < 0 ) return g;

    Res->Type = TY_SAVE;
    Res->AccType = ACC_LITERAL | ACC_UNLIMITED;
    Res->NumElems = 0;
    Res->Val.IntVal = ++CurrSaveLevel;
    SaveStack[CurrSaveLevel].SaveList = 0;
    SaveStack[CurrSaveLevel].GSaveLevel = g;

    return 0;
}


/*ARGSUSED*/
int OpGRestoreAll( int Op )
{
    int
        e;

    if( CurrSaveLevel >= 0 ) {
        e = DoGRestoreAll( SaveStack[CurrSaveLevel].GSaveLevel );
    }
    else {
        e = DoGRestoreAll( 0 );
    }
    return e;
}


int DoRestore( Var Saved )
{
    int
        i, j, n, Which;
    Segment
        Temp, Prev, Curr, Next;

    Which = Saved.Val.IntVal;
    if( Which > CurrSaveLevel ) {
        return -E_INVALIDRESTORE;
    }

    for( i = 0; i < OpStackSize; i++ ) {
        if( IS_COMPOSITE(OpStack[i].Type) ) {
            Curr = FindSeg( OpStack[i].Val.ArrVal.Seg, &Prev );
            if( !Curr ) {
                if( Debugging )
                    printf( "R(1): No %d\n", OpStack[i].Val.ArrVal.Seg );
                return -E_INTERNAL;
            }
            if( Curr->CreateLevel >= Which ) {
                return -E_INVALIDRESTORE;
            }
        }
    }

    for( i = 0; i < DictStackSize; i++ ) {
        Curr = FindSeg( DictStack[i].Seg, &Prev );
        if( !Curr ) {
            if( Debugging )
                printf( "R(2): No %d\n", DictStack[i].Seg );
            return -E_INTERNAL;
        }
        if( Curr->CreateLevel >= Which ) {
            return -E_INVALIDRESTORE;
        }
    }

    n = DoGRestoreAll( SaveStack[Which].GSaveLevel );
    if( n < 0 ) return n;
    n = DoGRestore();
    if( n < 0 ) return n;

    /* Restore all the segments */
    for( i = CurrSaveLevel; i >= Which; i-- ) {
        for( Curr = SaveStack[i].SaveList; Curr; Curr = Next ) {
            Next = Curr->NextSeg;
            if( Curr->CreateLevel < Which ) {
                /* Created before current save, obviously modified... */
                Temp = FindSeg( Curr->SegId, &Prev );
                if( !Temp ) {
                    /* I sincerely hope this never happens... */
                    if( Debugging )
                        printf( "R(3): No %d\n", Curr->SegId );
                    return -E_INTERNAL;
                }
                n = Curr->SegSize / sizeof(Var);
                for( j = 0; j < n; j++ ) {
                    Temp->SegData[j] = Curr->SegData[j];
                }
                Temp->SaveLevel = Curr->SaveLevel;
                FREE( Curr );
            }
        }
        SaveStack[i].SaveList = 0;
    }

    /* Destroy all segments created since the save */
    for( i = 0; i < NUMSEG; i++ ) {
        for( Prev = 0, Curr = SegHash[i]; Curr; Curr = Next ) {
            Next = Curr->NextSeg;
            if( Curr->CreateLevel >= Which ) {
                FREE( Curr );
                if( Prev )      Prev->NextSeg = Next;
                else            SegHash[i] = Next;
            }
            else {
                Prev = Curr;
            }
        }
    }

    CurrSaveLevel = Which - 1;
    return 0;
}


int TokenVar( int TokType, void *TokVal, Var *Res )
{
    char
        *s;
    int
        e, Base, Val, Curr;

    s = TokVal;
    Res->AccType = ACC_UNLIMITED | ACC_LITERAL;
    Res->NumElems = 0;

    switch( TokType ) {
    case TY_ARRAY :
        Res->Type = TY_ARRAY;
        Res->Val.ArrVal = *(SegPtr *)TokVal;
        return 0;

    case TY_STRING :
        Res->Type = TY_STRING;
        Res->Val.ArrVal = *(SegPtr *)TokVal;
        return 0;

    case TY_NAME :
        Res->Type = TY_NAME;
        e = AddName( (char *)TokVal, &Res->Val.NameVal );
        if( e < 0 )     return e;
        return 0;

    case TY_HEX :
        Res->Type = TY_INT;
        s = strchr( (char *)TokVal, '#' );
        *s++ = 0;
        Base = atol( (char *)TokVal );
        if( (Base < 2) || (Base > 36 ) ) {
            return -E_SYNTAXERROR;
        }

        /* Skip leading zeros */
        for( ; *s == '0'; s++ ) {
        }

        /* Convert to 'int', ignoring overflow */
        for( Val = 0; *s; s++ ) {
            if( isdigit(*s) )   Curr = *s - '0';
            else                Curr = 9 + tolower(*s) - 'a';
            if( Curr >= Base ) {
                return -E_SYNTAXERROR;
            }
            Val = Base * Val + Curr;
        }

        Res->Val.IntVal = Val;
        return 0;

    case TY_INT :
        Res->Type = TY_INT;
        /* Automatically convert to float if too big */
        if( s[0] == '-' ) {
            /* Skip leading zeros */
            for( s++; *s == '0'; s++ ) {
                /* NOTHING */
            }
            if( (STRLEN(s) < 10) ||
                ((STRLEN(s) == 10) && (strcmp( s, "2147483648" ) <= 0)) )
            {
                Res->Val.IntVal = atol( (char *)TokVal );
                return 0;
            }
        }
        else {
            if( *s == '+' ) {
                s++;
            }
            /* Skip leading zeros */
            for( ; *s == '0'; s++ ) {
                /* NOTHING */
            }
            if( (STRLEN(s) < 10) ||
                ((STRLEN(s) == 10) && (strcmp( s, "2147483647" ) <= 0)) )
            {
                Res->Val.IntVal = atol( (char *)TokVal );
                return 0;
            }
        }
        /* FALLTHROUGH! */

    case TY_REAL :
        Res->Type = TY_REAL;
        Res->Val.FloatVal = atof( (char *)TokVal );
        return 0;
    }

    /* Never hit, but just in case... */
    return 0;
}


int PrintName( Var Val, char **Res )
{
    static char
        Buff[256];
    int
        l;

    switch( Val.Type ) {
    case TY_NAME :
        *Res = Val.Val.NameVal;
        l = strlen( *Res );
        break;
    case TY_OP :
        *Res = OpTable[Val.Val.IntVal].OpName;
        l = strlen( *Res );
        break;
    case TY_FILE :
    case TY_MARK :
    case TY_SAVE :
    case TY_DICT :
    case TY_FONT :
    case TY_ARRAY :
    case TY_NULL :
        *Res = "--nostringval--";
        l = strlen( *Res );
        break;
    case TY_INT :
        SPRINTF( Buff, "%d", Val.Val.IntVal );
        *Res = Buff;
        l = strlen( *Res );
        break;
    case TY_REAL :
        SPRINTF( Buff, "%g", Val.Val.FloatVal );
        *Res = Buff;
        l = strlen( *Res );
        break;
    case TY_BOOL :
        *Res = Val.Val.IntVal ? "true" : "false";
        l = strlen( *Res );
        break;
    case TY_STRING :
        *Res = StrPtr( Val.Val.ArrVal );
        l = Val.NumElems;
        break;
    }

    return l;
}


Var IntVar( int Val )
{
    Var
        Res;

    Res.Type = TY_INT;
    Res.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Res.NumElems = 0;
    Res.Val.IntVal = Val;
    return Res;
}


Var FloatVar( double Val )
{
    Var
        Res;

    Res.Type = TY_REAL;
    Res.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Res.NumElems = 0;
    Res.Val.FloatVal = Val;
    return Res;
}



Var BoolVar( int Val )
{
    Var
        Res;

    Res.Type = TY_BOOL;
    Res.AccType = ACC_UNLIMITED | ACC_LITERAL;
    Res.NumElems = 0;
    Res.Val.IntVal = Val;
    return Res;
}


/*** EOF vars.c ***/
