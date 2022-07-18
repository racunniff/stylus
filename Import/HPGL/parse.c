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
#include <string.h>
#include <ctype.h>
#include "hpgl.h"

static int EatArgs( void )
{
    int
        c;

    do {
        c = getc( InFile );
    } while( (c != EOF) && !(CharClass[c]&C_TRM) );
    if( c == EOF )      return EOF;
    return 0;
}

static int ExtendParms( void )
{
    if( NumParms >= MaxParms ) {
        if( MaxParms ) {
            MaxParms *= 2;
            ParmTypes = realloc( ParmTypes, MaxParms );
            ParmVals = realloc( ParmVals, MaxParms*sizeof(union ParmVal) );
        }
        else {
            MaxParms = 16;
            ParmTypes = malloc( MaxParms );
            ParmVals = malloc( MaxParms*sizeof(union ParmVal) );
        }
        if( !ParmTypes || !ParmVals )   return 0;
    }
    return 1;
}

static int AddNullParm( void )
{
    if( !ExtendParms() )        return 0;
    ParmTypes[NumParms] = PT_NULL;
    ParmVals[NumParms].IVal = 0;
    NumParms++;
    return 1;
}

static int AddFloatParm( char *Parm )
{
    if( !ExtendParms() )        return 0;
    if( strchr( Parm, '.' ) ) {
        ParmTypes[NumParms] = PT_FLOAT;
        ParmVals[NumParms].FVal = atof( Parm );
    }
    else {
        ParmTypes[NumParms] = PT_INT;
        ParmVals[NumParms].IVal = atoi( Parm );
    }
    NumParms++;
    return 1;
}

int ParseCommand( void )
{
    int
        Cmd, State,
        i, ch1, ch2;
    char
        *s;
    static char
        Token[512];

    do {
        ch1 = getc( InFile );
        if( ch1 == EOF )        return EOF;
    } while( CharClass[ch1] & (C_TRM|C_SEP|C_SPC) );

    /* Ignore escape sequences */
    if( ch1 == '\033' ) return EatArgs();

    ch2 = getc( InFile );
    if( ch2 == EOF )    return EOF;

    ch1 = toupper( ch1 );
    ch2 = toupper( ch2 );

    Cmd = 0;
    for( i = 0; Commands[i].CmdName[0]; i++ ) {
        if( Commands[i].CmdName[0] == ch1 ) {
            for( Cmd = i; Commands[Cmd].CmdName[0] == ch1; Cmd++ ) {
                if( Commands[Cmd].CmdName[1] == ch2 ) {
                    break;
                }
            }
            if( Commands[Cmd].CmdName[0] != ch1 ) {
                Cmd = 0;
            }
            break;
        }
    }

    if( !Cmd )  return EatArgs();

    /* Now, parse arguments */
    NumParms = 0;
    if( Commands[Cmd].TakesString )     return Cmd;

    State = 1;
    while( State > 0 ) {
        ch1 = getc( InFile );
        if( ch1 == EOF )        return EOF;
        switch( State ) {
        case 1 :        /* Start new argument */
            if( CharClass[ch1] & C_SEP ) {
                if( AddNullParm() )     State = 1;
                else                    State = -1;
            }
            else if( CharClass[ch1] & (C_TRM|C_ALF) ) {
                (void)ungetc( ch1, InFile );
                State = 0;
            }
            else if( CharClass[ch1] & C_NUM ) {
                s = Token;
                *s++ = ch1;
                State = 2;
            }
            else if( !(CharClass[ch1] & C_SPC) ) {
                State = -1;
            }
            break;
        case 2 :        /* Number */
            if( CharClass[ch1] & C_NUM ) {
                if( (ch1 == '+') || (ch1 == '-') ) {
                    /* Allow '+' and '-' as separators */
                    *s = 0;
                    if( !AddFloatParm( Token ) ) {
                        State = -1;
                        break;
                    }
                    s = Token;
                    /* Stay in State 2 */
                }
                *s++ = ch1;
                State = 2;
            }
            else if( CharClass[ch1] & (C_SEP|C_SPC) ) {
                *s = 0;
                if( AddFloatParm( Token ) )     State = 1;
                else                            State = -1;
            }
            else if( CharClass[ch1] & (C_TRM|C_ALF) ) {
                *s = 0;
                if( AddFloatParm( Token ) )     State = 0;
                else                            State = -1;
                (void)ungetc( ch1, InFile );
            }
            break;
        }
    }
    if( State < 0 )     return State;

    return Cmd;
}

/*** EOF parse.c ***/
