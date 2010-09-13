	/***************************************************************\
	*								*
	*	viewport.h - types and constants for the viewport	*
	*	package.						*
	*								*
	*	History:						*
	*								*
	*	12/22/87	Version 1.0	Ross Cunniff		*
	*								*
	\***************************************************************/

#ifndef INT_TYPES_DEFINED
	/* Basic integer types */
	typedef char	int8;
	typedef short	int16;
	typedef long	int32;

#	define INT_TYPES_DEFINED	1

#endif

/* Indicator for vp_bez */
#define		F_IND	0xFFFFFFFFL
#define IND_SPLINE	0x0001
#define IND_MOVETO	0x0002

/* Convenience macros for playing with indicator points... */
#define GET_IND(p,i)	(((long *)(p))[2*(i)] == F_IND)
#define GET_FLG(p,i)	 ((long *)(p))[2*(i)+1]
#define SET_IND(p,i)	(((long *)(p))[2*(i)] = F_IND)
#define SET_FLG(p,i,f)	(((long *)(p))[2*(i)+1] = (f))
#define	ADD_FLG(p,i,f)	(((long *)(p))[2*(i)+1] |= (f))
#define	CLR_FLG(p,i,f)	(((long *)(p))[2*(i)+1] &= ~(f))

/*** EOF viewport.h ***/
