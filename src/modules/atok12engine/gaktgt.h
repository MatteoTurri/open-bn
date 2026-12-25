/*
 * What the analysis asks the dictionary to learn (gakusyu).
 */

#ifndef ATOK12ENGINE_GAKTGT_H
#define ATOK12ENGINE_GAKTGT_H

/* A word: the learning takes three of them, the word itself between its neighbours. */
struct tagGAKTGT {
	unsigned long hyokiNo; /* HTBL2::hyokiNo; the dictionaries use its low half */
	unsigned long yomiLen;
	unsigned long fuzoLen; /* of its attached words (fuzokugo), at the end of the reading */
	unsigned char yomi[62];
	unsigned short hyoki[65];
	unsigned char hinsi[15]; /* in the form of the analysis; for the dictionaries, from HINSI_ANL_MASK on */
};

/* What to learn of the relation of the word with one of its neighbours; the masks use the three high bytes. */
struct tagGAKINF {
	unsigned long learn;
	unsigned long frontMask;
	unsigned long backMask;
};

#endif
