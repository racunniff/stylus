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
#include <stdlib.h>
#include <stdio.h>
#include "globals.h"

#ifndef AMIGA
    #define     AMIGA
#endif
#define MEMBUF

#ifdef AMIGA
#       include <exec/types.h>
#       include <exec/memory.h>
#       include <libraries/dos.h>
#       include <proto/dos.h>
#       define  OPEN(fn)        Open( fn, MODE_OLDFILE )
#       define  CREATE(fn)      Open( fn, MODE_NEWFILE )
#       define  FILEBAD(f)      (!(f))
#       define  BADFILE         0
#       define  READ(f,b,s)     Read( f, b, s )
#       define  WRITE(f,b,s)    Write( f, b, s )
#       define  SEEK(f,o)       Seek( f, o, OFFSET_BEGINNING )
#       define  FCLOSE(f)       Close( f )
#       define  MALLOC(size)    AllocMem( size, MEMF_PUBLIC )
#       define  MFREE(b,size)   FreeMem( b, size )
        static char *Dir = "t:Chan";
#else
#       include <fcntl.h>
#       define  OPEN(fn)        open( fn, O_RDWR )
#       define  CREATE(fn)      open( fn, O_RDWR | O_CREAT, 0600 )
#       define  FILEBAD(f)      ((f)<0)
#       define  BADFILE         -1
#       define  READ(f,b,s)     read( f, b, s )
#       define  WRITE(f,b,s)    write( f, b, s )
#       define  SEEK(f,o)       lseek( f, o, 0 )
#       define  FCLOSE(f)       close( f )
#       define  MALLOC(size)    malloc( size )
#       define  MFREE(b,size)   free( b )
        static char *Dir = "/tmp/Chan";
#endif

#ifdef MEMBUF

#define BSIZE   16384           /* Nominal buffer size */

struct Chan {
    long
        Width, Height,          /* Size of the channel */
        NumBlock,               /* Number of blocks */
        BlockSize,              /* Size of each block */
        LinesPerBlock;          /* Lines per block */
    unsigned char
        *Lines[1];              /* Extended by malloc */
};

void *CreateChannel( int Width, int Height )
{
    struct Chan
        *Res;
    int
        i,
        NumBlock,
        BlockSize,
        LinesPerBlock;

    /* Pad out to multiple of four, for longword alignment */
    Width = 4*((Width + 3)/4);

    if( Width > BSIZE ) {
        LinesPerBlock = 1;
        BlockSize = Width;
        NumBlock = Height;
    }
    else {
        LinesPerBlock = BSIZE / Width;
        BlockSize = LinesPerBlock * Width;
        NumBlock = (Height + LinesPerBlock - 1) / LinesPerBlock;
    }
    Res = MALLOC( sizeof(struct Chan) + (NumBlock-1)*sizeof(char *) );
    if( Res ) {
        Res->Width = Width;
        Res->Height = Height;
        Res->NumBlock = NumBlock;
        Res->BlockSize = BlockSize;
        Res->LinesPerBlock = LinesPerBlock;
        for( i = 0; i < NumBlock; i++ ) {
            Res->Lines[i] = MALLOC(BlockSize);
            if( !Res->Lines[i] ) {
                Error( "Not enough memory", "OK" );
                for( i--; i >= 0; i-- ) {
                    MFREE(Res->Lines[i],BlockSize);
                }
                MFREE(Res,sizeof(struct Chan)+(NumBlock-1)*sizeof(char *) );
                Res = 0;
                break;
            }
        }
    }
    else {
        Error( "Not enough memory", "OK" );
    }
    return Res;
}


void DestroyChannel( void *Chan )
{
    int
        i;
    struct Chan
        *C;

    C = Chan;
    for( i = 0; i < C->NumBlock; i++ ) {
        MFREE(C->Lines[i],C->BlockSize);
    }
    MFREE(C,sizeof(struct Chan)+(C->NumBlock-1)*sizeof(char *) );
}


int RequestRows( void *Chan, int NumRows )
{
    return 1;
}


void ReleaseRows( void *Chan )
{
}


unsigned char *GetRow( void *Chan, int Row )
{
    struct Chan
        *C;
    unsigned char
        *Res;

    C = Chan;
    if( !C || (Row < 0) || (Row >= C->Height) ) {
        Error( "GetRow: Internal Error", "OK" );
        return 0;
    }
    Res = C->Lines[Row / C->LinesPerBlock];
    return Res + C->Width*(Row % C->LinesPerBlock);
}


void PutRow( void *Chan, int Row )
{
}

#else   /* MEMBUF */

/* Default values for Channel fields */
#define MAXHASH 256

/* This is enough for a 320x200 picture entirely in RAM */
long
    BuffSize = 4096,
    NumBuff = 24;

struct BuffBlock {
    struct BuffBlock
        *LRUprev, *LRUnext,     /* LRU list pointers */
        *HashPrev, *HashNext;   /* Hash list pointers */
    int
        BuffID, Dirty;          /* Buffer index, dirty bit */
    unsigned char
        Buff[1];                /* Actual buffer (extended by malloc) */
};

struct Channel {
    short
        Width, Height;          /* Size of the channel */
    long
        BuffSize,               /* Size of an individual buffer (bytes) */
        NumBuff,                /* Number of buffers allocated */
        FileDes;                /* Where the channel I/O goes to */
    char
        *FileName;              /* Name of the channel */
    struct BuffBlock
        *HashTab[MAXHASH],      /* List of active blocks */
        *LRUhead,               /* Time ordered list of blocks */
        *LRUtail;
};

void *CreateChannel( int Width, int Height )
{
    struct Channel
        *Res;
    struct BuffBlock
        *Curr,
        *Next;
    static int
        NumChannel = 0;
    int
        i, n;
    void
        DestroyChannel( void * );

    Res = nalloc( sizeof(struct Channel) );
    if( !Res )  return 0;

    Res->Width = Width; Res->Height = Height;
    Res->FileDes = BADFILE;

    if( Width > BuffSize ) {
        Res->BuffSize = Width;
    }
    else {
        Res->BuffSize = BuffSize - BuffSize % Width;
    }
    Res->NumBuff = NumBuff;

    Res->FileName = nalloc( strlen(Dir) + 20 );
    if( !Res->FileName ) {
        nfree( Res );
        return 0;
    }
    sprintf( Res->FileName, "%s_%ld", Dir, (long)(NumChannel++) );

    for( i = 0; i < MAXHASH; i++ ) {
        Res->HashTab[i] = 0;
    }
    Res->LRUhead = Res->LRUtail = 0;

    /* Allocate buffer blocks */
    for( i = 0; i < NumBuff; i++ ) {
        Curr = MALLOC( sizeof(struct BuffBlock) + Res->BuffSize - 1 );
        if( !Curr ) {
            DestroyChannel( (void *)Res );
            return 0;
        }

        /* Initialize buffer fields */
        Curr->LRUprev = Curr->LRUnext = Curr->HashPrev = Curr->HashNext = 0;
        Curr->BuffID = -1;      Curr->Dirty = 0;

        /* Link buffers into LRU list */
        if( Res->LRUtail ) {
            Res->LRUtail->LRUnext = Curr;
            Curr->LRUprev = Res->LRUtail;
        }
        else {
            Res->LRUhead = Curr;
        }
        Res->LRUtail = Curr;
    }

    /* Initialize the file */
    Res->FileDes = CREATE( Res->FileName );
    if( FILEBAD(Res->FileDes) ) {
        DestroyChannel( (void *)Res );
        return 0;
    }

    for( i = 0; i < Width*Height; i += Res->BuffSize ) {
        n = WRITE( Res->FileDes, Curr->Buff, Res->BuffSize );
        if( n != Res->BuffSize ) {
            DestroyChannel( (void *)Res );
            return 0;
        }
    }

#if 0
    /* Close it (we don't want to keep it open all the time...) */
    FCLOSE(Res->FileDes);
    Res->FileDes = BADFILE;
#endif

    return (void *)Res;
}


void DestroyChannel( void *Chan )
{
    struct Channel
        *Channel;
    struct BuffBlock
        *Curr, *Next;

    Channel = (struct Channel *)Chan;
    if( !Channel )      return;

    if( !FILEBAD(Channel->FileDes) ) {
        FCLOSE( Channel->FileDes );
        unlink( Channel->FileName );
    }

    for( Curr = Channel->LRUhead; Curr; Curr = Next ) {
        Next = Curr->LRUnext;
        MFREE( Curr, sizeof(struct BuffBlock) + Channel->BuffSize - 1 );
    }
    if( Channel->FileName )     nfree( Channel->FileName );
    nfree( Channel );
}


int RequestRows( void *Chan, int NumRows )
{
    struct Channel
        *Channel;

    Channel = (struct Channel *)Chan;
    if( !Channel )      return 0;

#if 0
    if(Channel->Height>(Channel->NumBuff*(Channel->BuffSize/Channel->Width))) {
        /* Open the file */
        Res->FileDes = OPEN( Res->FileName );
        if( FILEBAD(Res->FileDes) ) {
            return 0;
        }
    }
#endif
    return (Channel->Width*NumRows) <= (Channel->NumBuff*Channel->BuffSize);
}


void ReleaseRows( void *Chan )
{
    struct Channel
        *Channel;

    Channel = (struct Channel *)Chan;
    if( !Channel )      return;

#if 0
    if( !FILEBAD(Channel->FileDes) ) {
        FCLOSE( Channel->FileDes );
    }
    Channel->FileDes = BADFILE;
#endif
}


static struct BuffBlock *GetBuff( struct Channel *Chan, int Row )
{
    int
        BuffID,
        Hash;
    struct BuffBlock
        *Res;

    /* Find the row in the hash table */
    BuffID = (Row * Chan->Width) / Chan->BuffSize;
    Hash = BuffID % MAXHASH;
    for( Res = Chan->HashTab[Hash]; Res; Res = Res->HashNext ) {
        if( Res->BuffID == BuffID ) {
            break;
        }
    }
    if( !Res ) {
        return 0;
    }

    /* Move the row to the tail of the LRU list */
    if( !Res->LRUnext ) {
        /* Already there... */
        return Res;
    }

    if( Res->LRUprev ) {
        Res->LRUprev->LRUnext = Res->LRUnext;
    }
    else {
        Chan->LRUhead = Res->LRUnext;
    }
    Res->LRUnext->LRUprev = Res->LRUprev;

    Chan->LRUtail->LRUnext = Res;
    Res->LRUprev = Chan->LRUtail;
    Chan->LRUtail = Res;
    Res->LRUnext = 0;
    return Res;
}


unsigned char *GetRow( void *Chan, int Row )
{
    struct Channel
        *Channel;
    struct BuffBlock
        *Curr;
    long
        n, Offset;

    /* Error checking */
    Channel = (struct Channel *)Chan;
    if( !Channel )      return 0;
    if( (Row < 0) || (Row >= Channel->Height) ) {
        return 0;
    }

    /* Check to see if the buffer is in memory */
    Curr = GetBuff( Channel, Row );
    if( Curr ) {
        return Curr->Buff + (Row * Channel->Width) % Channel->BuffSize;
    }

    /* It wasn't.  Get the least recently used buffer */
    Curr = Channel->LRUhead;

    /* Remove it from the head of the LRU list */
    Curr->LRUnext->LRUprev = 0;
    Channel->LRUhead = Curr->LRUnext;

    /* Remove it from the hash list */
    if( Curr->BuffID >= 0 ) {
        n = Curr->BuffID % MAXHASH;
        if( Curr->HashPrev ) {
            Curr->HashPrev->HashNext = Curr->HashNext;
        }
        else {
            Channel->HashTab[n] = Curr->HashNext;
        }
        if( Curr->HashNext ) {
            Curr->HashNext->HashPrev = Curr->HashPrev;
        }
    }

    /* Put it at the tail of the LRU list */
    Curr->LRUprev = Channel->LRUtail;
    Curr->LRUnext = 0;
    Channel->LRUtail->LRUnext = Curr;
    Channel->LRUtail = Curr;

    /* Flush it if it's dirty */
    if( Curr->Dirty ) {
        Curr->Dirty = 0;
        Offset = Curr->BuffID * Channel->BuffSize;
        SEEK( Channel->FileDes, Offset );
        n = WRITE( Channel->FileDes, Curr->Buff, Channel->BuffSize );
        if( n != Channel->BuffSize )    return 0;
    }

    /* Read the new one */
    Offset = Row * Channel->Width;
    Offset -= Offset % Channel->BuffSize;
    SEEK( Channel->FileDes, Offset );
    n = READ( Channel->FileDes, Curr->Buff, Channel->BuffSize );
    if( n != Channel->BuffSize )        return 0;

    /* Put it in the hash list */
    Curr->BuffID = (Row * Channel->Width) / Channel->BuffSize;
    n = Curr->BuffID % MAXHASH;
    Curr->HashNext = Channel->HashTab[n];
    if( Channel->HashTab[n] ) {
        Channel->HashTab[n]->HashPrev = Curr;
    }
    Channel->HashTab[n] = Curr;

    /* Return the result */
    return Curr->Buff + (Row * Channel->Width) % Channel->BuffSize;
}


void PutRow( void *Chan, int Row )
{
    struct Channel
        *Channel;
    struct BuffBlock
        *Curr;

    /* Error checking */
    Channel = (struct Channel *)Chan;
    if( !Channel )      return; 
    if( (Row < 0) || (Row >= Channel->Height) ) return;

    /* Get the buffer */
    Curr = GetBuff( Channel, Row );
    if( !Curr ) return;

    /* Mark it dirty */
    Curr->Dirty = 1;
}

#endif  /* not MEMBUF */

/*** EOF channels.c ***/
