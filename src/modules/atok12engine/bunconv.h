/*
 * The choice of a word by its field (bunya): between words with the same reading, the one that suits the field of the
 * text, the numeral beside it or the word that it is parallel to ("A and B"). The words of the dictionary that can
 * take the place of the first one are its next candidates (jikoho).
 */

#ifndef ATOK12ENGINE_BUNCONV_H
#define ATOK12ENGINE_BUNCONV_H

struct HTBL2;

/*
 * The fields of a word are records of three bytes: the number of the field, its points (or BUNPOINT_NUMERAL) and the
 * uses in which it counts. A record of another kind is before them.
 */
#define BUNREC_FIRST 3
#define BUNREC_SIZE 3
#define BUNREC_POINT 1
#define BUNREC_USE 2

#define BUNYA_SIZE_MAX 18 /* of the records that are compared */

/* The points of a number that is not a field of the text but the one of a counter (josushi). */
#define BUNPOINT_NUMERAL 0x08

/* Where a field counts. */
#define BUNUSE_NORMAL 0x01
#define BUNUSE_PARALLEL 0x02
#define BUNUSE_NUMERAL 0x04

/* The number is a field of the text. */
#define IS_BUNYA(no) ((no) != 0 && (no) <= BUNYA_MAX)
/* The number is a field of the text, or something that only two parallel words can have in common. */
#define IS_PARALLEL_BUNYA(no) ((no) != 0 && ((no) <= BUNYA_MAX || (no) >= 0x30) && (no) < 0x49)

/* The number is the field of a counter; 0xFF is one too, but the history (rireki) does not take it. */
#define IS_JOSUUSI_BUNYA(no) (((no) != 0 && (no) < 0xE5) || (no) == 0xFF)
#define BUNYA_JOSUUSI_ANY 1 /* as BUN_CONV::bunyaNo: any counter is good */

/* The first byte of the first record: what the word can be. */
#define BUNWORD_JOSUSHI 0x01
#define BUNWORD_SUSHI_JOSUSHI 0x02 /* a numeral and its counter in one word */
#define BUNWORD_SUSHI 0x04
/* The second byte: the particle (bunjosi.h) that the word can have at its end. */
#define BUNSUFFIX_NO_MASK 0x0F /* its number, 0 = there is none */
#define BUNSUFFIX_ADD 0x10 /* this word is the one without it */

/* The numerals (suusi) of a written form. */
#define SUUSISHU_NONE 0
#define SUUSISHU_KANJI 1
#define SUUSISHU_ZEN 2
#define SUUSISHU_ROMA_UPPER 3
#define SUUSISHU_ROMA_LOWER 4
#define SUUSISHU_MARU 5
#define SUUSISHU_HAN 6

/* "matawa" (or) in a written form (UCS-2, the low byte first): in hiragana, and with its character (kanji). */
#define IS_MATAWA_KANA(hyoki, pos) \
	((hyoki)[pos] == 0x7E && (hyoki)[(pos) + 1] == 0x30 && (hyoki)[(pos) + 2] == 0x5F && (hyoki)[(pos) + 3] == 0x30 \
	    && (hyoki)[(pos) + 4] == 0x6F && (hyoki)[(pos) + 5] == 0x30)
#define IS_MATAWA_KANJI(hyoki, pos) \
	((hyoki)[pos] == 0xC8 && (hyoki)[(pos) + 1] == 0x53 && (hyoki)[(pos) + 2] == 0x6F && (hyoki)[(pos) + 3] == 0x30)

/* A candidate that the dictionary gives. */
struct BUN_JIKOHO_TBL {
	short hyokiLen;
	unsigned short hyoki[81];
	unsigned long hyokiNo;
	unsigned char hinsi[16];
	unsigned char imi[12];
	unsigned char imiSize;
	unsigned char bunya[BUNYA_SIZE_MAX];
	unsigned char bunyaSize;
};

#define JIKOHO_MAX 16

/* BUN_EACH_INFO::state: how much of it is done. */
#define BUNSTATE_NONE 0
#define BUNSTATE_POS 1
#define BUNSTATE_YOMI 2
#define BUNSTATE_ALL 3

/* BUN_EACH_INFO::kind */
#define BUNKIND_FREE 1  /* the word can change */
#define BUNKIND_FIXED 2 /* it is already chosen */
#define BUNKIND_DEC 3   /* of the phrases that are decided, before the reading */

/* BUN_EACH_INFO::stemKind, and bits of ::searched: the stem of the phrase, or stemDiff characters longer. */
#define BUNSTEM_DEFAULT 1
#define BUNSTEM_CHANGED 2
#define BUNSTEM_BOTH 3

/* BUN_EACH_INFO::jikohoNo */
#define JIKOHO_NONE -1
#define JIKOHO_DEFAULT 0xFE /* the word that the phrase has */

/* A phrase that is examined. */
struct BUN_EACH_INFO {
	HTBL2 *bunsetu;
	short bunsetuNo;
	short kind;
	short joint; /* 1 = only a sign or a conjunction between the two words, -1 = it is not */
	short stemKind;
	short stemDiff; /* less than 0 if the other stem is shorter */
	short yomiOk;
	unsigned char yomi[62]; /* of the stem */
	short searched;
	short state;
	BUN_JIKOHO_TBL *jikoho;
	short jikohoNum;
	short jikohoNumDefault; /* those with the stem of the phrase, which come first */
	short jikohoNo;
	/* For the numerals: what the phrase can be and what it is taken for (NUMPROP_*). */
	unsigned char propAll;
	unsigned char prop;
	unsigned char hinsi;
	unsigned char bunyaNo;
	short suusishu;
};

/* BUN_EACH_INFO::propAll, prop: a numeral (suusi), a counter (josuusi), a noun that is made of both. */
#define NUMPROP_SUUSI ANLHIN_SUSHI
#define NUMPROP_JOSUUSI ANLHIN_JOSUSHI
#define NUMPROP_BOTH (ANLHIN_MEISHI | ANLHIN_MEISHI_SAHEN)

/* The fields of a word, copied. */
struct BUN_INF {
	unsigned long size;
	unsigned char bunya[20];
};

#define BUNEACH_MAX 5

struct BUN_CONV {
	BUN_EACH_INFO each[BUNEACH_MAX];
	BUN_EACH_INFO *info[BUNEACH_MAX]; /* the first one is the phrase bunyaCur */
	short num;
	short use; /* BUNUSE_* */
	short pairNo; /* in info: the word parallel to the first one */
	/* What the numeral and its counter have to be. */
	unsigned char bunyaNo;
	short bunyaFixed;
	short suusishu;
	short suusishuFixed;
};

/* What the choice did. */
#define BUNRESULT_NOTHING 0
#define BUNRESULT_DEFAULT 1 /* the word of the phrase is the right one */
#define BUNRESULT_NOT_FOUND 2
#define BUNRESULT_CHANGED 3
#define BUNRESULT_NG 4

#endif
