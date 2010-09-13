#include <exec/types.h>
#include <dos/var.h>

#include <string.h>

char *MyGetenv( char *Name )
{
    static char
	Result[512];
    int
	Len;

    Len = GetVar( Name, Result, 511, LV_VAR | GVF_GLOBAL_ONLY );
    if( Len < 0 )	return 0;

    Result[511] = 0;
    return Result;
}

void MyPutenv( char *Name )
{
    char
	*EQPos;

    EQPos = strchr( Name, '=' );
    if( !EQPos )	return;

    *EQPos = 0;
    (void)SetVar( Name, EQPos+1, strlen(EQPos+1), LV_VAR | GVF_GLOBAL_ONLY );
}

