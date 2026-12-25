/*
 * tagSRCHPAC: a search of the words of a dictionary, one after the other.
 */

#ifndef ATOK12ENGINE_SRCHPAC_H
#define ATOK12ENGINE_SRCHPAC_H

/* tagSRCHPAC::mode */
#define SRCH_START 0 /* the first word, from tagSEARCH::current */
#define SRCH_NEXT 1 /* as SRCH_RESUME, after SRCHRES_RESUME */
#define SRCH_SAME_YOMI 2 /* the next word with the reading of the last one */
#define SRCH_RESUME 3 /* the first word of the next reading */

/* The result of a search. */
#define SRCHRES_FOUND 0
#define SRCHRES_CONTINUE 1 /* no word yet: the search is to be called again */
#define SRCHRES_NO_WORD 2 /* the last reading has no more words */
#define SRCHRES_RESUME 3 /* no word in this block: the search goes on in the next one with SRCH_NEXT */
#define SRCHRES_END (-1)

/* The readings (yomi) to search. */
struct tagSEARCH {
	unsigned char *first;
	unsigned char *last;
	/* The one that the search is at. */
	unsigned char *current;
};

struct tagSRCHPAC {
	tagSEARCH *range;
	/* One byte for each part of speech (hinsi), not 0 if its words are searched. */
	unsigned char *hinsi;
	unsigned long mode;
	unsigned long flags; /* SRCHFLAG_*, TANGOKIND_* */
};

#endif
