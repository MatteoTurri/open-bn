/*
 * Tables of the analysis: the prefixes and the characters that say where a phrase can end. The characters are those of
 * a reading (kana.h).
 */

#ifndef ATOK12ENGINE_ANLTBL_H
#define ATOK12ENGINE_ANLTBL_H

/* The prefixes (settogo) of a numeral: the four eras, "p.m.", "a.m.", "number", "full" and "about". */
enum {
	SETTOGO_GOGO = 1,
	SETTOGO_GOZEN,
	SETTOGO_SYOUWA,
	SETTOGO_TAISYOU,
	SETTOGO_DAI,
	SETTOGO_HEISEI,
	SETTOGO_MAN,
	SETTOGO_MEIJI,
	SETTOGO_YAKU
};

#define SETTOGO_KOSU 9
#define SETTOGO_SIZE 6
#define SETTOGO_HYOKI_SIZE 3

extern unsigned short HyoToTb[SETTOGO_KOSU][SETTOGO_HYOKI_SIZE]; /* how they are written, in UCS-2 */
extern unsigned char ToTable[SETTOGO_KOSU][SETTOGO_SIZE]; /* their readings, and the lengths */
extern unsigned char ToYomiLn[SETTOGO_KOSU];

/* The parts of speech, up to HINPOS_DOSHI, of what is not in the dictionaries. */
#define HINTBL_SIZE 13
#define HINTBL_FIXED 0 /* letters that are not to be converted */
#define HINTBL_KAKKO 1 /* a close bracket */
#define HINTBL_KIGOU 2 /* another sign (kigou) */
#define HINTBL_DIGIT 3 /* digits that are not to be converted */
#define HINTBL_KOSU 4

extern unsigned char HinTbl[HINTBL_KOSU][HINTBL_SIZE];

/*
 * The groups of parts of speech that are tried one after the other for a phrase, by what stands before it. The bytes
 * of a group are those of the parts of speech, up to HINPOS_DOSHI.
 */
#define KKRHIN_FUKUSHI 0         /* the adverbs and the other words that do not inflect */
#define KKRHIN_FUKUSHI_KEIYOSHI 1 /* the same and the adjectives */
#define KKRHIN_FUKUSHI_SETTOGO 2 /* the same, the adjectives and the prefixes */
#define KKRHIN_MEISHI 3          /* the nouns and the numerals */
#define KKRHIN_SETSUBIGO 4       /* the suffixes and the counters */
#define KKRHIN_KEIYOSHI 5        /* the adjectives, also those in "na" */
#define KKRHIN_DOSHI 6           /* the verbs */
#define KKRHIN_FUKUSHI_ONLY 7    /* the adverbs alone */
#define KKRHIN_SAHEN 8           /* the verbs with "suru" */
#define KKRHIN_NOT_SAHEN 9       /* the verbs without "suru" */
#define KKRHIN_MEISHI_ONLY 10    /* the nouns without the numerals */
#define KKRHIN_SUSHI 11          /* the numerals */
#define KKRHIN_ALL 12
#define KKRHIN_SETTOGO 13        /* the prefixes */
#define KKRHIN_OTHER 14          /* the same as KKRHIN_SETSUBIGO */
#define KKRHIN_TANKANJI 15       /* the single characters */
#define KKRHIN_KOSU 16

#define XKKR_KOSU 6 /* KINSHI_* */
#define XKKR_SIZE 10

extern unsigned char KkrHin[KKRHIN_KOSU][HINTBL_SIZE];
extern unsigned char XKkr[XKKR_KOSU][XKKR_SIZE]; /* the order of the groups: KKRHIN_* */

#define LONGFUZO_KOSU 33

/* Attached words (fuzokugo) that are too many for one phrase, and how many of their characters it keeps. */
extern unsigned char LongFuzo[LONGFUZO_KOSU][9];
extern short ShortFuzo[LONGFUZO_KOSU];

#define MIGITBL_KOSU 6
#define MITTABL1_KOSU 13
#define MITTABL2_KOSU 4
#define MITTABL3_KOSU 19

extern unsigned char MigiTbl[MIGITBL_KOSU];         /* the close brackets */
extern unsigned char MitTabl1[MITTABL1_KOSU];       /* the space, the brackets, "!", "?", '"' and the middle point */
extern unsigned char MitTabl2_Kuten[MITTABL2_KOSU]; /* the commas and the full stops */
extern unsigned char MitTabl2_Moji[MITTABL2_KOSU];  /* wo, no, ya, ru: the kana that end a phrase */
extern unsigned char MitTabl3[MITTABL3_KOSU];       /* the other signs */

/*
 * What cannot be the first character of a syllable: the small kana but "tu", and the marks after a kana. The last one
 * is 0.
 */
#define KSPTBL_MOJI_KOSU 8
#define KSPTBL_KIGOU_KOSU 3

extern unsigned char KspTbl_Moji[KSPTBL_MOJI_KOSU + 1];
extern unsigned char KspTbl_Kigou[KSPTBL_KIGOU_KOSU + 1];

/*
 * What is typed after a decided phrase is analysed again together with it, if it can be attached to it (tatinaori =
 * recovery); but not if it begins with one of these, that are more often a word of a new phrase.
 */
struct NO_TATINAORI {
	short len;
	int whole; /* also when there is nothing after it */
	unsigned char yomi[8];
};

#define NOTATINAORI_KOSU 30

extern NO_TATINAORI NoTatinaoriFuzoData[NOTATINAORI_KOSU]; /* in the order of the readings, a len of 0 is the end */

#endif
