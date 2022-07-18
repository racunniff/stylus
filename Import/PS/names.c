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

typedef struct _symb {
    char
        *SymName;                       /* Name of the symbol */
    struct _symb
        *NextSym;                       /* Next symbol in hash bucket */
} *Symbol;

#define MAXHASH 512             /* Size of hash table */

static Symbol
    Table[ MAXHASH ];


        /***************************************************************\
        *                                                               *
        * Hash( s ) - compute the hash value of the string s            *
        *               Adapted from Principles of Compiler Design      *
        *               by Aho, etc.                                    *
        *                                                               *
        \***************************************************************/

static unsigned long Hash( register char *s )
{
    register unsigned long
        Res, t;

    Res = 0;
    for( /* NO INIT */; *s; s++ ) {
        Res = (Res << 4) + *s;
        t = Res & 0xF0000000;
        if( t ) {
            Res ^= (t >> 24);
            Res ^= t;
        }
    }
    return Res % MAXHASH;
}


int AddName( char *Name, char **Res )
{
    unsigned long
        HashVal;
    Symbol
        Curr;

    /* Check to see if it's here */
    HashVal = Hash( Name );
    for( Curr = Table[HashVal]; Curr; Curr = Curr->NextSym ) {
        if( strcmp( Curr->SymName, Name ) == 0 ) {
            *Res = Curr->SymName;
            return 0;
        }
    }
            
    /* Not in symbol table, add it */
    Curr = MALLOC( sizeof( struct _symb ) );
    if( !Curr ) {
        return -E_VMERROR;
    }
    Curr->SymName = MALLOC( STRLEN( Name ) + 1 );
    if( !Curr->SymName ) {
        return -E_VMERROR;
    }
    STRCPY( Curr->SymName, Name );
    Curr->NextSym = Table[HashVal];
    Table[HashVal] = Curr;
    *Res = Curr->SymName;
    return 0;
}


int StaticName( char *Name, char **Res )
{
    unsigned long
        HashVal;
    Symbol
        Curr;

    /* Check to see if it's here */
    HashVal = Hash( Name );
    for( Curr = Table[HashVal]; Curr; Curr = Curr->NextSym ) {
        if( strcmp( Curr->SymName, Name ) == 0 ) {
            *Res = Curr->SymName;
            return 0;
        }
    }
            
    /* Not in symbol table, add it */
    Curr = MALLOC( sizeof( struct _symb ) );
    if( !Curr ) {
        return -E_VMERROR;
    }
    Curr->SymName = Name;
    Curr->NextSym = Table[HashVal];
    Table[HashVal] = Curr;
    *Res = Curr->SymName;
    return 0;
}


/*** EOF names.c ***/
