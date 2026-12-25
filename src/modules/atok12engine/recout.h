/*
 * tagRECOUT: a correction of a reading that the user took back (RecOutMain()), so that it is not made again.
 */

#ifndef ATOK12ENGINE_RECOUT_H
#define ATOK12ENGINE_RECOUT_H

/* tagRECOUT::part: two characters, 0 = there is none, and a byte that is not used */
#define RECPART_PREV 0 /* before the correction */
#define RECPART_NEXT 1 /* after it */
#define RECPART_NEW_PREV 2 /* the same in the corrected reading, only for RECCHG_EIJI */
#define RECPART_NEW_NEXT 3

struct tagRECOUT {
	int kind;         /* RECCHG_* */
	unsigned long no; /* RECKANANO_*, or the entry of the table */
	unsigned char part[4][3];
};

#endif
