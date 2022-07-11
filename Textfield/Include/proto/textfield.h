#ifndef PROTO_TEXTFIELD_H
#define PROTO_TEXTFIELD_H
#include <exec/types.h>
#include <intuition/classes.h>
extern struct Library *TextFieldBase;
extern Class *TextFieldClass;
Class *TEXTFIELD_GetClass(void);
char *TEXTFIELD_GetCopyright(void);
#if 1//defined(LATTICE)
    #include "pragmas/textfield_pragmas.h"
#else
    // GCC
    #ifndef _SFDC_VARARG_DEFINED
        #define _SFDC_VARARG_DEFINED
        #ifdef __HAVE_IPTR_ATTR__
            typedef APTR _sfdc_vararg __attribute__((iptr));
        #else
            typedef ULONG _sfdc_vararg;
        #endif /* __HAVE_IPTR_ATTR__ */
    #endif /* _SFDC_VARARG_DEFINED */

    #ifndef __INLINE_MACROS_H
        #include <inline/macros.h>
    #endif /* !__INLINE_MACROS_H */

    #define TEXTFIELD_BASE_NAME TextFieldBase

    #define TEXTFIELD_GetClass() \
        LP0(0x1e, Class *, TEXTFIELD_GetClass,\
        , TEXTFIELD_BASE_NAME)
    #define TEXTFIELD_GetCopyright() \
        LP0(0x24, char *, TEXTFIELD_GetCopyright,\
        , TEXTFIELD_BASE_NAME)
#endif

#endif
