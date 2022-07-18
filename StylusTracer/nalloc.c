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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <exec/types.h>
#include <exec/memory.h>

/*#define DEBUGGING*/
#define SAFETY
/*#define FULL_SAFETY*/

#ifdef DEBUGGING
#       define DEBUG(x) do { if( mem_debug ) ErrPrint x; } while( 0 )
#else
#       define DEBUG(x) (void)0
#endif

#define MIN_SIZE        256             /* Minimum physical allocation, longs */

struct physmem {
    struct physmem
        *prev,
        *next;
    long
        maxsize,        /* Maximum free in this block */
        size;           /* Size of data block, in longwords */
    long
        data[1];
};

#define PH_SIZE         4

/* A memory block is layed out as follows:
 *
 *      unsigned int used : 1;
 *      unsigned int size : 31;
 *      long *next;
 *      long *prev;
 *      struct physmem *p;
 *      long data[size];
 */


/* The offsets of the fields, in longwords: */
#define O_SIZE  0
#define O_NEXT  1
#define O_PREV  2
#define O_PHYS  3
#ifdef SAFETY
#       define O_SAFE   4
#       define O_DATA   5
#       define O_NUM    5               /* Number of longwords in header */
#       define SAFE_ID  0x414C4F43      /* Ident for safety 'ALOC' */
#else
#       define O_DATA   4
#       define O_NUM    4               /* Number of longwords in header */
#endif

/* A couple of other handy constants: */
#define O_MIN   2                       /* Minimum # of longwords to alloc */

#define M_USED  0x80000000              /* 'Used' bit mask */
#define M_SIZE  0x7FFFFFFF              /* Rest of size word */

/* Change size to size in longwords */
#define ROUND(x)        (((x) + 3) / 4)

#ifdef DEBUGGING
int
    mem_debug;
#endif

/* The list of physical memory blocks */
static struct physmem
    *memlist;
static int
    low_warn;

/* Function prototypes */
extern void
    *AllocMem( long, long );
extern void
    FreeMem( void *, long );
extern long
    AvailMem( long );
extern void
    Error( char *, char * );

void ErrPrint( char *Fmt, long Val )
{
    static char
        s[80];

    (void)sprintf( s, Fmt, Val );
    Error( s, "OK" );
}


/* Same as malloc, only different */
void *nalloc( long size )
{
    long *p, *n, newsize, navail;
    struct physmem *ph;

    /* Get size in longwords */
    size = ROUND(size);

    /* Find a matching block */
    for( ph = memlist; ph; ph = ph->next ) {
        DEBUG( ("Checking block %ld", (long)ph) );

        if( ph->maxsize < size )        continue;

        for( p = ph->data; p; p = (long *)p[O_NEXT] ) {

            DEBUG( ("Checking size %ld", p[O_SIZE] & M_SIZE) );

#ifdef FULL_SAFETY
            if( p[O_SAFE] != SAFE_ID )  ErrPrint( "Bad block %ld", p + O_NUM );
#endif
            if( !(p[O_SIZE] & M_USED) ) {
                DEBUG( ("This one's free") );

                if( p[O_SIZE] >= size ) {
                    DEBUG( ("This one fits") );

                    newsize = p[O_SIZE] - size - O_NUM;
                    DEBUG( ("ns = %ld", newsize) );

                    if( newsize >= O_MIN ) {
                        DEBUG( ("We have room for another block") );
                        n = p + size + O_NUM;
                        n[O_SIZE] = newsize;
                        n[O_PREV] = (long)p;
                        n[O_NEXT] = p[O_NEXT];
                        if( p[O_NEXT] ) {
                            ((long *)p[O_NEXT])[O_PREV] = (long)n;
                        }
                        n[O_PHYS] = (long)ph;
#ifdef SAFETY
                        n[O_SAFE] = SAFE_ID;
#endif
                        p[O_SIZE] -= newsize + O_NUM;
                        p[O_NEXT] = (long)n;

                        /* Find new maxsize */
                        ph->maxsize = 0;
                        for( n = ph->data; n; n = (long *)n[O_NEXT] ) {
#ifdef FULL_SAFETY
                            if( p[O_SAFE] != SAFE_ID )
                                ErrPrint( "Bad block %ld", p + O_NUM );
#endif
                            if(         !(n[O_SIZE] & M_USED) &&
                                        (n[O_SIZE] > ph->maxsize) )
                            {
                                ph->maxsize = n[O_SIZE];
                            }
                        }
                    }

                    /* Set the used bit and return the data */
                    p[O_SIZE] |= M_USED;

                    DEBUG( ("Returning %ld", (long)(p + O_NUM)) );
                    return p + O_NUM;
                }
            }
        }
    }

    /* If we get here, we need to get more physical memory */
    newsize = MIN_SIZE * ((size + PH_SIZE + O_NUM + MIN_SIZE - 1) / MIN_SIZE);
    navail = AvailMem( MEMF_PUBLIC | MEMF_LARGEST );
    if( (navail - 4*newsize) < 16000 ) {
        return 0;
    }
    ph = AllocMem( 4*newsize, MEMF_PUBLIC | MEMF_CLEAR );
    DEBUG( ("Alloc %ld bytes", 4*newsize) );
    DEBUG( ("Result is %ld", (long)ph) );
    if( !ph ) {
        return 0;
    }

    /* Initialize the memory block */
    ph->size = newsize;
    ph->next = memlist;
    ph->prev = 0;
    if( memlist )       memlist->prev = ph;
    memlist = ph;

    /* Get the datablock */
    p = ph->data;

    if( (newsize - PH_SIZE - 2*O_NUM - size) < O_MIN ) {
        DEBUG( ("We don't have room for another block") );
        p[O_SIZE] = (newsize - PH_SIZE - O_NUM) | M_USED;
        p[O_NEXT] = 0;
        ph->maxsize = 0;
    }
    else {
        DEBUG( ("We DO have room for another block") );
        p[O_SIZE] = size | M_USED;
        n = p + O_NUM + size;
        p[O_NEXT] = (long)n;

        n[O_SIZE] = newsize - PH_SIZE - 2*O_NUM - size;
        ph->maxsize = n[O_SIZE];
        DEBUG( ("Size = %ld", n[O_SIZE]) );
        n[O_PREV] = (long)p;
        n[O_PHYS] = (long)ph;
        n[O_NEXT] = 0;
#ifdef SAFETY
        n[O_SAFE] = SAFE_ID;
#endif
    }
    p[O_PREV] = 0;
    p[O_PHYS] = (long)ph;
#ifdef SAFETY
    p[O_SAFE] = SAFE_ID;
#endif

    /* Return the data */
    DEBUG( ("Returning %ld", (long)(p + O_NUM)) );
    return p + O_NUM;
}


#if 0
void *ncalloc( long esize, long nelems )
{
    long size;
    long *res, *p;

    /* Get the memory */
    size = esize * nelems;
    res = nalloc( size );

    /* Zero it out */
    if( res ) {
        size = ROUND(size);
        p = res;
        while( (p - res) < size ) 
            *p++ = 0L;
    }

    /* Return it */
    return res;
}
#endif


void nfree( void *pp )
{
    long *ptr;
    long *p, *n;
    struct physmem *ph;

    /* Point to beginning of struct */
    ptr = pp;
    ptr -= O_NUM;

#ifdef SAFETY
    if( ptr[O_SAFE] != SAFE_ID ) {
        ErrPrint( "Bad block %ld", (intptr_t)(ptr + O_NUM) );
        return;
    }
    if( !(ptr[O_SIZE] & M_USED) ) {
        ErrPrint( "Free twice %ld", (intptr_t)(ptr + O_NUM) );
        return;
    }
#endif

    /* Free it */
    p = (long *)ptr[O_PREV];
    n = (long *)ptr[O_NEXT];
    ptr[O_SIZE] &= M_SIZE;

#ifdef FULL_SAFETY
    if( p && p[O_SAFE] != SAFE_ID )     ErrPrint( "Bad block %ld", p + O_NUM );
    if( n && n[O_SAFE] != SAFE_ID )     ErrPrint( "Bad block %ld", n + O_NUM );
#endif

    /* Try to merge with prev and next blocks */
    if( p && !(p[O_SIZE] & M_USED) ) {
        p[O_SIZE] += ptr[O_SIZE] + O_NUM;
        p[O_NEXT] = (long)n;
        ptr = p;
        p = (long *)p[O_PREV];
        if( n ) {
            n[O_PREV] = (long)ptr;
        }
    }
    if( n && !(n[O_SIZE] & M_USED) ) {
        ptr[O_SIZE] += n[O_SIZE] + O_NUM;
        ptr[O_NEXT] = n[O_NEXT];
        n = (long *)n[O_NEXT];
        if( n ) {
            n[O_PREV] = (long)ptr;
        }
    }

    ph = (struct physmem *)ptr[O_PHYS];
    if( !p && !n ) {
        /* The entire block is free.  Sysfree it */
        if( ph->prev )  ph->prev->next = ph->next;
        else            memlist = ph->next;
        if( ph->next )  ph->next->prev = ph->prev;
        DEBUG( ("Freeing %ld", (long)ph) );
        DEBUG( ("Size is %ld bytes", 4*ph->size) );
        FreeMem( ph, 4*ph->size );
    }
    else if( ptr[O_SIZE] > ph->maxsize )        ph->maxsize = ptr[O_SIZE];
}

void nexit( long code )
{
    struct physmem *curr, *next;

    for( curr = memlist; curr; curr = next ) {
        next = curr->next;
        FreeMem( curr, 4*curr->size );
    }

    exit( code );
}


void *nrealloc( void *data, long newsize )
{
    void
        *res;

    /* Sigh.  For now, just alloc, copy, and free. */
    res = nalloc( newsize );
    if( !res ) {
        nfree( data );
        return 0;
    }
    memcpy( res, data, newsize );
    nfree( data );
    return res;
}


/*** EOF nalloc.c ***/
