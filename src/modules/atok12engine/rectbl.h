/*
 * Tables of the recovery, beside those of recchg.h: what is right although it looks like a typing error, and what a
 * phrase with an error looks like. The strings are in the characters of a reading (kana.h).
 */

#ifndef ATOK12ENGINE_RECTBL_H
#define ATOK12ENGINE_RECTBL_H

/* AddTbl: the first entries are two syllables with a small "yu". No code uses this number of them. */
#define RECADD_TWO_YOON_KOSU 6

/* Words as they are typed without the "u" of their first syllable, as "shu(u)fuku"; the last one is empty. */
extern unsigned char *AddPlus[];
/* Words that begin with "i" and can follow an "n", as "igai": then no "ni" was meant. A null pointer is the end. */
extern unsigned char *OutChgNI[];

/* The conjunctions (setuzokusi) between two nouns; the last one is empty. */
extern unsigned char *OutSetuzoku[];
/* The syllables that are not a word alone; the last one is empty. */
extern unsigned char *InJumpYomi[];
/* How the polite prefix (settogo) "o" is written, in UCS-2; the last one is empty. */
extern const unsigned short *InSettogoHyo[];
/* The signs that stand alone; 0 is the end. */
extern unsigned char OutKigo[];

#endif
