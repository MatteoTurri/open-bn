/*
 * REP_TBL: words that take the place (rep = replace) of the first choice of the engine, if the phrase and those beside
 * it agree: a particle for the noun with the same reading, a counter after a numeral, "kinou" for "yesterday" or for
 * "function".
 */

#ifndef ATOK12ENGINE_REPTBL_H
#define ATOK12ENGINE_REPTBL_H

/* REP_TBL::match: what has the reading yomi */
#define REPMATCH_BUNSETU 1 /* the phrase */
#define REPMATCH_WORD 2    /* its word */
#define REPMATCH_HEAD 3    /* the beginning of the phrase */

/* REP_TBL::type: the conditions, SepRepChkTypeMain() */
#define REPTYPE_JOSI 1
#define REPTYPE_TIME 2
#define REPTYPE_SAHEN 3
#define REPTYPE_JOSUSI_JI 4
#define REPTYPE_KANSUSI_DAI 5
#define REPTYPE_JITAI 6
#define REPTYPE_TABI 7
#define REPTYPE_SAI 8
#define REPTYPE_HOU 9
#define REPTYPE_OMOI 10
#define REPTYPE_SEI 11
#define REPTYPE_KINOU 12
#define REPTYPE_KONO_ETC 13

struct REP_TBL {
	unsigned char *yomi;
	unsigned char *wordYomi; /* of the word; empty at the end of the table */
	unsigned short *hyoki;   /* the word, in UCS-2 */
	unsigned char hin;       /* HIN_*: its part of speech */
	short match;
	short type;
};

#define REPTBL_KOSU 34

extern REP_TBL RepTbl[REPTBL_KOSU + 1];

#endif
