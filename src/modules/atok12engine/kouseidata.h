/*
 * The data of the proofreading (kousei): the characters, the messages on the screen (UCS-2) and the words that it looks
 * for, in their readings (yomi) and their written forms (hyoki).
 */

#ifndef ATOK12ENGINE_KOUSEIDATA_H
#define ATOK12ENGINE_KOUSEIDATA_H

#include "hinsianl.h"

/* What the dictionary says of a word for the proofreading, if it says something. */
#define HAS_KOUSEI_INFO(hinsi) (((hinsi)[HINPOS_KOUSEI] & ANLHIN_KOUSEI_MASK) != ANLHIN_KOUSEI_NONE)
#define KOUSEI_INFO(hinsi, mask) (((hinsi)[HINPOS_KOUSEI] & (mask)) >> 4)

/* The style (buntai) of a phrase: none, "desu" and "masu" (keitai), "da" and "dearu" (joutai). */
#define BUNTAI_NONE 0
#define BUNTAI_KEITAI 1
#define BUNTAI_JOUTAI 2

extern const unsigned short WC_HALFWIDTH_COMMA;
extern const unsigned short WC_HALFWIDTH_SLASH;
extern const unsigned short WC_HALFWIDTH_0;
/* The digits from 1 to 4 are not used. */
extern const unsigned short WC_HALFWIDTH_1;
extern const unsigned short WC_HALFWIDTH_2;
extern const unsigned short WC_HALFWIDTH_3;
extern const unsigned short WC_HALFWIDTH_4;
extern const unsigned short WC_HALFWIDTH_KANA_START;
extern const unsigned short WC_HALFWIDTH_KANA_END;
extern const unsigned short WC_FULLWIDTH_KANA_NA;
extern const unsigned short WC_FULLWIDTH_KANJI_MU;
extern const unsigned short WC_FULLWIDTH_COLON;
extern const unsigned short WC_FULLWIDTH_KANA_TO;
extern const unsigned short WC_FULLWIDTH_KANA_SU;
extern const unsigned short WC_FULLWIDTH_KANJI_E;
extern const unsigned short WC_FULLWIDTH_KANA_E;

/* "the same particle again": the general message, not used, and one for each of JYOSHI_*. */
extern const unsigned short wzJyoshiMessage[];
extern const unsigned short *apwzJyoshiMessage[];
/* "form without ra", "ra put back" */
extern const unsigned short wzRanukiMessage[];
extern const unsigned short wzRanukiCorrectMessage[];
/* "passive form" */
extern const unsigned short wzUkemiMessage[];
/* "one modifier after another" */
extern const unsigned short wzAimaiMessage[];
/* The messages about the style: "in the polite style", "in the plain style", "the style changes". */
extern const unsigned short wzKeitaiMessage[];
extern const unsigned short wzJyoutaiMessage[];
extern const unsigned short wzBuntaiMessage[];
/* "negative form", "one negation after another", "ambiguous negation"; only the second one is used. */
extern const unsigned short wzHiteiMessage[];
extern const unsigned short wzNijyuHiteiMessage[];
extern const unsigned short wzYouniHiteiMessage[];
/* "machine dependent character" */
extern const unsigned short wzNonStdCodeMessage[];
extern const unsigned short wzKouseiCommentSeparator[]; /* not used */

/* What stands before and after a word: "a mistake for ...", "... is the rule", "wrong use of ...". */
extern const unsigned short cwzCmntWrongKanaStart[];
extern const unsigned short cwzCmntWrongKanaEnd[];
extern const unsigned short cwzCmntKyoyouKanaStart[];
extern const unsigned short cwzCmntKyoyouKanaEnd[];
/* "historical spelling" */
extern const unsigned short cwzCmntRekisiKana[];
/* "trademark" */
extern const unsigned short cwzCmntSyouhyou[];
extern const unsigned short cwzCmntGoyouStart[];
extern const unsigned short cwzCmntGoyouEnd[];

/*
 * Pairs, up to a null one: if a sub string of the comment on a trademark is the first one, and the next phrase begins
 * with the second one, the comment is not shown.
 */
extern const unsigned short *apwzSyouhyouException[];

/* A list of readings, from the shortest one. */
struct YOMI_TABLE {
	const unsigned char *yomi;
	unsigned short len;
};

/* The forms of the auxiliary verbs of the polite style, "desu" and "masu". */
extern const unsigned short DESU_TABLE_NUM;
extern YOMI_TABLE DesuTable[];
extern const unsigned short MASU_TABLE_NUM;
extern YOMI_TABLE MasuTable[];

/* Attached words that become one of another kind, from the shortest one: KEITAISO_JOSI_* or KATUYOU_*. */
struct MODIFY_DATA {
	const unsigned char *yomi;
	unsigned short len;
	unsigned char kind;
	unsigned char newKind;
};

extern const unsigned short FUZO_MODIFY_NUM;
extern MODIFY_DATA ModifyData[];
extern const unsigned short FUZO_MODIFY_END_NUM;
extern MODIFY_DATA ModifyDataEnd[]; /* only before a full stop */
extern const unsigned short FUZO_CAT_NUM;
extern MODIFY_DATA CatData[]; /* yomi and len are of the word and the next one together */

/* What ends in the form before a noun (rentai) and is no modifier: "ano", "kono"; "aru", "nai", "naku". */
extern const unsigned short YOMI_EXCEPTION_NUM;
extern YOMI_TABLE aYomiExceptionData[];
extern const unsigned short HYOKI_EXCEPTION_NUM;
extern const unsigned short *apwzHyokiExceptionData[];
/* The readings of words that begin with "to", without it. */
extern const unsigned short TOTUKI_NUM;
extern YOMI_TABLE ToTukiWordData[];
/* "niyoru" */
extern const unsigned char cszNiyoru[];

/* The verbs that do the work of a particle (jyosi soutou): "(ni) okeru", "kansuru", "kakawaru". */
struct JYOSI_SOUTOU {
	const unsigned char *yomi;
	unsigned short len;
	unsigned char hinsi; /* HINPOS_DOSHI */
	const unsigned short *hyoki[2]; /* in kana, and with a kanji */
};

extern const unsigned short JYOSI_NUM;
extern JYOSI_SOUTOU JyosiSoutouData[];

/* The particles (jyoshi) that should not be repeated. */
#define JYOSHI_NO 0
#define JYOSHI_DE 1
#define JYOSHI_GA 2
#define JYOSHI_WO 3

struct JYOSHI_DATA {
	const unsigned char *yomi;
	unsigned short len;
	unsigned short max; /* so many are right */
	const unsigned char **exceptions; /* what makes another word of it if it stands before, up to a null one */
};

extern const unsigned short CHK_JYOSHI_NUM;
extern JYOSHI_DATA JyoshiData[];

/* The particles that do not divide two sentences, though they are of no known sort; the ones that do. */
extern const unsigned short FUKUJOSI_TABLE_NUM;
extern YOMI_TABLE FukujosiTable[];
extern const unsigned short SETUZOKUJOSI_TABLE_NUM;
extern YOMI_TABLE SetuzokujosiTable[];
/* "nioite" (in), taken for a noun by the dictionary */
extern const unsigned char cszNioite[];
extern const unsigned short cwzNioite[];

/* The formal nouns (keishiki meishi), as "koto" and "toki", in the order of the readings. */
struct KEISHIKI_MEISHI {
	const unsigned char *yomi;
	unsigned short len;
	const unsigned short *hyoki;
};

extern const unsigned short KEISHIKI_NUM;
extern KEISHIKI_MEISHI KeishikiMeishiData[];

/* The auxiliary verbs of the negation (utikesi), from the shortest one. */
extern const int UTIKESI_TABLE_NUM;
extern YOMI_TABLE aJyodouUtikesi[];

/* The nouns with which "nai" is one word, in the order of the readings: "mondai", "hituyou". */
struct HITEI_KEIYOUSI {
	const unsigned char *yomi;
	unsigned short len;
	const unsigned short *hyoki;
	int second; /* it is a negation only if there is another one after it */
};

extern const unsigned short HITEI_KEIYOUSI_NUM;
extern HITEI_KEIYOUSI HiteiKeiyousiData[];
/*
 * The words after which a negation is not taken together with a later one: "tame", "hazu", "hoka", in kana and with a
 * kanji. "deha", "jya" and "jyaa" are the exception, after "wake".
 */
extern const unsigned short cwzTame[];
extern const unsigned short cwzKnjTame[];
extern const unsigned short cwzHazu[];
extern const unsigned short cwzKnjHazu[];
extern const unsigned short cwzHoka[];
extern const unsigned short cwzKnjHoka1[];
extern const unsigned short cwzKnjHoka2[];
extern const unsigned char cszDeha[];
extern const unsigned char cszJya[];
extern const unsigned char cszJyaa[];
/* "youni" (as, so that), after a noun with "no": for IsMeishiNoYouni(), that nothing calls */
extern const unsigned char cszYouni[];
extern const unsigned short cwzYouni[];
extern const unsigned short cwzKnjYouni[];
extern const unsigned char cszNoyouni[];
/* The excuses: the forms of "sumanai", "mousiwake", "arimase(n)", "chigai". */
extern const unsigned short SORRY_NUM;
extern YOMI_TABLE aSorry[];
extern const unsigned short cwzMousiwake[];
extern const unsigned char cszArimase[];
extern const unsigned char cszChigai[];
/* What must be done (toui), "nakereba", before "nara(nai)" or "ike(nai)"; the conditions (katei). */
extern const unsigned short TOUI_NUM;
extern YOMI_TABLE aToui[];
extern const unsigned short cwzNara[];
extern const unsigned short cwzIke[];
extern const unsigned short KATEI_NUM;
extern YOMI_TABLE aKatei[];
/* The questions that invite: "nakarouka", "nakatta", "desu", "desyo", "daro". */
extern const unsigned char cszNakarouka[];
extern const unsigned char cszNakatta[];
extern const unsigned char cszDesu[];
extern const unsigned char cszDesyo[];
extern const unsigned char cszDaro[];

/* "ra"; the forms without it, "sere" and "sasere"; the forms with it, "rare", "serare" and "saserare". */
extern const unsigned short cwzRa[];
extern const unsigned short cwzSere[];
extern const unsigned short cwzSasere[];
extern const unsigned short cwzRare[];
extern const unsigned short cwzSerare[];
extern const unsigned short cwzSaserare[];

/* The forms of the auxiliary verb of the passive, "reru". */
extern const unsigned short RERU_TABLE_NUM;
extern YOMI_TABLE ReruTable[];

#endif
