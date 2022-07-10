#define	VERSION	"3.2"
#define	VVERS	"5.00"
#define	VERDATE	"(10.07.22)"	/* (D.M.Y) */
#define	COPYRIGHT "Copyright \251 1989-2022 by FKA Stylus, Inc."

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
