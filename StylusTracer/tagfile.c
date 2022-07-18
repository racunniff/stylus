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

#ifndef MAKE_ID
    #define     MAKE_ID(a,b,c,d)        ((((long)a)<<24)|(((long)b)<<16)|((c)<<8)|(d))
#endif
#define ID_FORM                 MAKE_ID('F','O','R','M')

static char
    FileErr[] = "File I/O error",
    FileOK[] = "OK";

struct TagContext {
    long
        Tag,            /* The tag we're examining */
        Size,           /* How big it is */
        FilePos,        /* Position in the file */
        BytesLeft;      /* Bytes left in the record */
    struct TagContext
        *Next;          /* Next item on the context list */
};

struct TagFile {
    FILE
        *File;          /* Where we're doing I/O to */
    int
        Writing;        /* Are we reading or writing? */
    struct TagContext
        *ContextStack;  /* The stack of open contexts */
};

/* If your processor is little endian, i.e. the number 0x01020304 is
 * stored in memory in the following order:
 *
 * Offset:      0  1  2  3
 * Contents:    04 03 02 01
 *
 * then #define STYLUS_LITTLE_ENDIAN and the tags and sizes will be appropriately
 * swapped before writing/after reading.  You must do the same to your
 * data.
 */

#ifdef  STYLUS_LITTLE_ENDIAN
        static void SwabLong( long *a )
        {
            unsigned char
                *b, t;
            b = (unsigned char *)a;
            t = b[0]; b[0] = b[3]; b[3] = t;
            t = b[1]; b[1] = b[2]; b[2] = t;
        }
#else
#       define  SwabLong( a )
#endif


void *OpenTagFile( char *FileName, char *Mode )
{
    struct TagFile
        *Res;
    FILE
        *File;
    long
        Tag, Size;
    int
        errLine = -1;

    File = fopen( FileName, Mode );
    if( !File ) {
        return 0;
    }

    Res = nalloc( sizeof(struct TagContext) );
    if( !Res ) {
        errLine = __LINE__;
        goto ErrorExit;
    }

    Res->ContextStack = nalloc( sizeof(struct TagContext) );
    if( !Res->ContextStack ) {
        errLine = __LINE__;
        goto ErrorExit;
    }

    Res->File = File;
    if( *Mode == 'r' ) {
        Res->Writing = 0;
        if( fread( (void *)&Tag, sizeof(long), 1, File ) != 1 ) {
            errLine = __LINE__;
            goto ErrorExit;
        }
        SwabLong( &Tag );
        if( Tag != ID_FORM ) {
            errLine = __LINE__;
            goto ErrorExit;
        }
        if( fread( (void *)&Size, sizeof(long), 1, File ) != 1 ) {
            errLine = __LINE__;
            goto ErrorExit;
        }
        SwabLong( &Size );
    }
    else {
        Res->Writing = 1;
        Tag = ID_FORM;
        Size = 0;
        SwabLong( &Tag );
        if( fwrite( (void *)&Tag, sizeof(long), 1, File ) != 1 ) {
            errLine = __LINE__;
            goto ErrorExit;
        }
        SwabLong( &Tag );
        SwabLong( &Size );
        if( fwrite( (void *)&Size, sizeof(long), 1, File ) != 1 ) {
            errLine = __LINE__;
            goto ErrorExit;
        }
        SwabLong( &Size );
    }
    Res->ContextStack->Tag = Tag;
    Res->ContextStack->Size = Size;
    Res->ContextStack->FilePos = 0;
    Res->ContextStack->BytesLeft = Size;
    Res->ContextStack->Next = 0;

    return Res;

ErrorExit:
    /* Clean up and return failure */
    {
        char msg[sizeof(FileErr)+16];
        snprintf(msg, sizeof(msg)-1, "%s %d", FileErr, errLine);
        Error( msg, FileOK );
    }
    if( Res ) {
        if( Res->ContextStack ) nfree( (void *)Res->ContextStack );
        nfree( (void *)Res );
    }
    if( File )  (void)fclose( File );
    return 0;
}


long EnterTag( void *Handle, long Tag )
{
    struct TagFile
        *TagFile;
    struct TagContext
        *NewTag;
    long
        FilePos,
        Size,
        RealTag;

    TagFile = Handle;

    if( !TagFile )                      return -1;
    if( !TagFile->ContextStack )        return -1;

    /* Save the current file position */
    FilePos = ftell( TagFile->File );
    if( FilePos < 0 ) {
        goto Error;
    }

    if( TagFile->Writing ) {
        /* Write the {tag,size} pair - size is null for now */
        SwabLong( &Tag );
        if( fwrite( (void *)&Tag, sizeof(long), 1, TagFile->File ) != 1 ) {
            goto Error;
        }
        SwabLong( &Tag );
        TagFile->ContextStack->Size += sizeof(long);

        Size = 0;
        if( fwrite( (void *)&Size, sizeof(long), 1, TagFile->File ) != 1 ) {
            goto Error;
        }
        TagFile->ContextStack->Size += sizeof(long);
    }
    else {
        if( TagFile->ContextStack->BytesLeft < 2*sizeof(long) ) {
            /* No way we're going to read a {tag,size} pair */
            goto Error;
        }

        /* Read the tag */
        if( fread( (void *)&RealTag, sizeof(long), 1, TagFile->File ) != 1 ) {
            /* File truncated */
            goto Error;
        }
        SwabLong( &RealTag );
        TagFile->ContextStack->BytesLeft -= sizeof(long);

        /* Check the tag if the reader wants to */
        if( Tag && (RealTag != Tag) ) {
            goto Error;
        }
        Tag = RealTag;

        /* Read the size */
        if( fread( (void *)&Size, sizeof(long), 1, TagFile->File ) != 1 ) {
            /* File truncated */
            goto Error;
        }
        SwabLong( &Size );
        TagFile->ContextStack->BytesLeft -= sizeof(long);

        if( Size > TagFile->ContextStack->BytesLeft ) {
            /* Corrupt file? */
            goto Error;
        }
    }

    /* Make the new nested context */
    NewTag = nalloc( sizeof(struct TagContext) );
    if( !NewTag ) {
        goto Error;
    }

    /* Squirrel away the important information */
    NewTag->Tag = Tag;
    NewTag->Size = NewTag->BytesLeft = Size;
    NewTag->FilePos = FilePos;

    /* Push the new context */
    NewTag->Next = TagFile->ContextStack;
    TagFile->ContextStack = NewTag;

    /* Return what we got */
    return Tag;
Error :
    Error( FileErr, FileOK );
    return -1;
}


long TagBytesLeft( void *Handle )
{
    struct TagFile
        *TagFile;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( TagFile->Writing )                              return -1;
    return TagFile->ContextStack->BytesLeft;
}


long CurrTagOf( void *Handle )
{
    struct TagFile
        *TagFile;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    return TagFile->ContextStack->Tag;
}


int PutTagByte( void *Handle, int Byte )
{
    struct TagFile
        *TagFile;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( !TagFile->Writing )                             return -1;
    TagFile->ContextStack->Size++;
    if( putc( Byte, TagFile->File ) < 0 ) {
        Error( FileErr, FileOK );
        return -1;
    }
    return 0;
}


int WriteTagData( void *Handle, char *Data, int NumBytes )
{
    struct TagFile
        *TagFile;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( !TagFile->Writing )                             return -1;

    if( fwrite( (void *)Data, NumBytes, 1, TagFile->File ) != 1 ) {
        Error( FileErr, FileOK );
        return -1;
    }

    TagFile->ContextStack->Size += NumBytes;
    return 0;
}


int GetTagByte( void *Handle )
{
    struct TagFile
        *TagFile;
    int
        res;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( TagFile->Writing )                              return -1;
    if( !TagFile->ContextStack->BytesLeft )             return -1;
    TagFile->ContextStack->BytesLeft--;
    res = getc( TagFile->File );
    if( res < 0 ) {
        Error( FileErr, FileOK );
        return -1;
    }
    return res;
}


int ReadTagData( void *Handle, char *Data, int NumBytes )
{
    struct TagFile
        *TagFile;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( TagFile->Writing )                              return -1;
    if( NumBytes > TagFile->ContextStack->BytesLeft )   return -1;

    if( fread( (void *)Data, NumBytes, 1, TagFile->File ) != 1 ) {
        Error( FileErr, FileOK );
        return -1;
    }

    TagFile->ContextStack->BytesLeft -= NumBytes;
    return 0;
}


int PopTag( void *Handle )
{
    struct TagFile
        *TagFile;
    struct TagContext
        *Next;
    long
        Pos;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( !TagFile->Writing )                             return -1;

    Pos = TagFile->ContextStack->FilePos;
    if( fseek( TagFile->File, Pos, 0 ) < 0 ) {
        Error( FileErr, FileOK );
        return -1;
    }

    /* Pop the context stack */
    Next = TagFile->ContextStack->Next;
    nfree( (void *)TagFile->ContextStack );
    TagFile->ContextStack = Next;

    /* Decrement the parent count */
    TagFile->ContextStack->Size -= 2*sizeof(long);
    return 0;
}


int RewriteTagData( void *Handle, char *Data, int NumBytes )
{
    /* TBD: Handle more writing after rewriting */
    struct TagFile
        *TagFile;
    long
        Pos;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;
    if( !TagFile->Writing )                             return -1;

    if( NumBytes > TagFile->ContextStack->Size ) {
        /* Rewriting won't fit... */
        Error( FileErr, FileOK );
        return -1;
    }

    Pos = TagFile->ContextStack->FilePos + 2*sizeof(long);
    if( fseek( TagFile->File, Pos, 0 ) < 0 ) {
        Error( FileErr, FileOK );
        return -1;
    }

    if( fwrite( (void *)Data, NumBytes, 1, TagFile->File ) != 1 ) {
        Error( FileErr, FileOK );
        return -1;
    }

    return 0;
}


int ExitTag( void *Handle )
{
    struct TagFile
        *TagFile;
    struct TagContext
        *Next;
    long
        Pos, Size;

    TagFile = Handle;

    if( !TagFile )                                      return -1;
    if( !TagFile->ContextStack )                        return -1;

    Next = TagFile->ContextStack->Next;

    if( TagFile->Writing ) {
        Size = TagFile->ContextStack->Size;
        if( Size & 1 ) {
            /* Write a pad byte */
            putc( 0, TagFile->File );
        }

        /* Re-write the size field */
        fflush( TagFile->File );
        Pos = TagFile->ContextStack->FilePos + sizeof(long);
        if( fseek( TagFile->File, Pos, 0 ) < 0 ) {
            Error( FileErr, FileOK );
            return -1;
        }
        SwabLong( &Size );
        if( fwrite( (void *)&Size, sizeof(long), 1, TagFile->File ) != 1 ) {
            Error( FileErr, FileOK );
            return -1;
        }

        /* Go back to the end-of-file */
        fflush( TagFile->File );
        if( fseek( TagFile->File, 0L, 2 ) < 0 ) {
            Error( FileErr, FileOK );
            return -1;
        }

        /* Add this tag's size to the parent tag's size */
        if( Next ) {
            Next->Size += TagFile->ContextStack->Size;
            if( Size & 1 ) {
                /* Account for the pad byte */
                Next->Size++;
            }
        }
    }
    else {
        Size = TagFile->ContextStack->Size;
        Pos =   TagFile->ContextStack->FilePos +
                2*sizeof(long) +
                Size;

        /* Skip any remaining data in the record */
        if( fseek( TagFile->File, Pos, 0 ) < 0 ) {
            return -1;
        }

        /* Skip the pad byte if present */
        if( Size & 1 ) {
            (void)getc( TagFile->File );
        }

        /* Subtract the size of this record from the nesting record. */
        if( Next ) {
            Next->BytesLeft -= TagFile->ContextStack->Size;
            if( Size & 1 ) {
                /* Account for the pad byte */
                Next->BytesLeft--;
            }
        }
    }

    /* Pop the context stack */
    nfree( (void *)TagFile->ContextStack );
    TagFile->ContextStack = Next;

    return 0;
}


int CloseTagFile( void *Handle )
{
    struct TagFile
        *TagFile;
    struct TagContext
        *Curr, *Next;

    TagFile = Handle;

    if( !TagFile )                              return -1;

    /* Make sure all contexts have been popped */
    for( Curr = TagFile->ContextStack; Curr; Curr = Next ) {
        Next = Curr->Next;
        nfree( (void *)Curr );
    }

    if( TagFile->File ) {
        /* Close the file */
        (void)fclose( TagFile->File );
    }

    nfree( (void *)TagFile );

    return 0;
}

/*** EOF tagfile.c ***/
