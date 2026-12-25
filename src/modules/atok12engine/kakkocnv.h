/*
 * The written forms of the brackets (kakko) and of the signs (kigou), in the order in which they are offered: the last
 * one that the user chose is the first.
 */

#ifndef ATOK12ENGINE_KAKKOCNV_H
#define ATOK12ENGINE_KAKKOCNV_H

#define KAKKO_KOSU 4 /* the kinds of brackets of a reading */
#define KIGOU_KOSU 18
#define KAKKO_HYOKI_MAX 18

/* The two lists have the same order: each open bracket has the close one that goes with it. They end with a 0. */
struct KAKKO_CNV {
	unsigned char open;
	unsigned char close;
	unsigned short openHyoki[KAKKO_HYOKI_MAX];
	unsigned short closeHyoki[KAKKO_HYOKI_MAX];
};

struct KIGOU_CNV {
	int yomi;
	unsigned short *hyoki; /* ends with a 0 */
};

/* All the open brackets, and for each one its close bracket. */
extern const unsigned short swzOpenKakkoHyoki[];
extern const unsigned short swzCloseKakkoHyoki[];

/* The tables that each engine copies. The lists of the signs are not copied: a choice changes them for all. */
extern const KAKKO_CNV *pKakkoHenkanDataCns[KAKKO_KOSU];
extern const KIGOU_CNV *pKigouHenkanDataCns[KIGOU_KOSU];

#endif
