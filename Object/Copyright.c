#define	VERSION	"3.12"
#define	VVERS	"4.03"
#define	VERDATE	"(30.11.96)"	/* (D.M.Y) */
#define	COPYRIGHT "Copyright \251 1989-1996 by Stylus, Inc."

#ifdef DEMO_COPY
#	define	DEMOSTR	" (DEMO)"
#else
#	define	DEMOSTR	""
#endif

#ifdef FIXPT
#  ifdef F020
#	define	PROGNAME	"ProVector_020"
#  else
#	define	PROGNAME	"ProVector"
#  endif
#else
#  ifdef FFP
#	define	PROGNAME	"ProVector_FFP"
#  endif
#  ifdef F881
#	define	PROGNAME	"ProVector_881"
#  endif
#endif

char
    WhatString[] = "$VER: " PROGNAME DEMOSTR " " VVERS " " VERDATE,
    Copyright[] = PROGNAME DEMOSTR " " VERSION " " COPYRIGHT;
