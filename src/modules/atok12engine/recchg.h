/*
 * The recovery (Rec) of a reading with typing errors: the changes that are tried, and how one that was made is kept.
 */

#ifndef ATOK12ENGINE_RECCHG_H
#define ATOK12ENGINE_RECCHG_H

#include "recout.h"

/* tagRECOUT::kind */
#define RECCHG_CHG 1  /* a syllable with "n" that becomes another one: ChgTbl */
#define RECCHG_CUT 2  /* the last kana is once too much: CutTbl */
#define RECCHG_ADD 3  /* a "u" is missing at the end: AddTbl */
#define RECCHG_KANA 4 /* a kana typed in the place of another one: RECKANANO_* */
#define RECCHG_EIJI 5 /* kana that are an English word (eiji) */

/* tagRECOUT::no */
#define RECKANANO_HANDAKUTEN 1 /* it becomes a dakuten */
#define RECKANANO_DAKUTEN 2    /* it becomes a handakuten */
#define RECKANANO_WA 3         /* it becomes "wo" */
#define RECKANANO_TU 4         /* it becomes small */

/* ChgTbl */
#define RECCHG_NNA_A 3 /* n, n, "a" for n, "na" */
#define RECCHG_NNI_I 4 /* n, n, "i" for n, "ni" */
#define RECCHG_NNO_O 5 /* n, n, "o" for n, "no" */
#define RECCHG_NA_A 6  /* n, "a" for n, "na" */
#define RECCHG_NYO_NNYO 10 /* n, "nyo" for n, "yo" */
#define RECCHG_NYO 12 /* "nyo" for n, "yo" */

/* CutTbl */
#define RECCUT_SYU 1  /* "shuuu" */
#define RECCUT_NYU 3  /* "nyuuu" */
#define RECCUT_KO 13  /* the first one that is not with "u", as "kooo" */
#define RECCUT_KI 16  /* "kiii" */
#define RECCUT_SI 17  /* "shiii" */
#define RECCUT_NI 19  /* "niii" */
#define RECCUT_I 23   /* "i", "u" and "o" three times */
#define RECCUT_U 24
#define RECCUT_O 25
#define RECCUT_SMALL_TU 26 /* two small "tu" */
#define RECCUT_N 27        /* two "n" */

/* AddTbl */
#define RECADD_SYU 7  /* "shu" */
#define RECADD_JYU 12 /* "ju" */

struct REC_INF {
	unsigned short pos; /* where it is in CAnalysis::recYomi, the reading before the corrections */
	unsigned short newPos; /* the same in the corrected reading */
	unsigned char newPrev; /* the character before it in the corrected reading, if it is another one; else 0 */
	tagRECOUT out;
};

#define RECCHG_MAX 5 /* in a reading */

struct CHG_TBL {
	unsigned char *yomi;
	unsigned char *newYomi;
	unsigned char *newRomaji;
};

/* In the order of the search; the last reading is empty. */
extern CHG_TBL ChgTbl[];
extern unsigned char *CutTbl[];
extern unsigned char *AddTbl[];

#endif
