/*
 * CConvertEngine: the state of the conversion, shared by the session (CManager) and by the analysis (CAnalysis),
 * and the functions that write a reading in the form that the user chose: hiragana, katakana, letters, half-width.
 */

#ifndef ATOK12ENGINE_CCONVERTENGINE_H
#define ATOK12ENGINE_CCONVERTENGINE_H

#include "htbl2.h"
#include "issonant.h"
#include "kakkocnv.h"

class CManager;
struct BUN_CONV;

#define PREBUNSETU_YOMI_MAX 60

/* The phrase before those that are converted. */
struct CAT_PRE {
	unsigned long hyokiNo;
	unsigned char hyokiSize; /* in bytes */
	unsigned char fuzoLen;   /* the attached words (fuzokugo) at the end of the reading */
	unsigned char yomiLen;
	unsigned char unk_7[3];
	unsigned char yomi[PREBUNSETU_YOMI_MAX];
	unsigned char yomiAttr[PREBUNSETU_YOMI_MAX];
	unsigned short hyoki[65];
	unsigned char hinsi[16];
};

/* A pair of words that the user does not want together: a category (CATSET_*) to cancel when the phrase is learnt. */
struct CAT_GAK {
	unsigned char set;
	unsigned char pos; /* CATPOS_* */
	unsigned char size; /* of the two written forms, in bytes */
	unsigned char size2;
	unsigned short hyoki[65];
	unsigned short hyoki2[65];
};

/* CConvertEngine::gakuFlag: what is to be learnt (gakushu) of a phrase */
#define GAKU_JOINED 0x0003 /* how many of the phrases before it are learnt together with it: 0 to 2 */
#define GAKU_CAT_CANCEL 0x0080 /* catGak2 is to be cancelled */
#define GAKU_TANGO 0x0100     /* the word (tango) */
#define GAKU_ATO 0x0200       /* the form given by a key after the conversion (ato-henkan) */
#define GAKU_KUGIRI 0x0400    /* the user has divided the phrases (kugiri) */
#define GAKU_FUKUGO 0x0800    /* they make a compound word (fukugo) */
#define GAKU_CAT 0x1000       /* the category that the word makes with its neighbours */
#define GAKU_USER 0x2000      /* the user has changed where the phrase ends, and there is no other after it */
#define GAKU_AUTO 0x4000      /* the word was registered by itself */
/* A compound word: the phrase before ends with a letter (eiji) or with "n", and this one begins with a letter. */
#define GAKU_FUKUGO_EI 0x8000

#define GAKU_BUNSETU_MAX 30

/* CConvertEngine::paraMode: what sepamain() is called for */
#define PARAMODE_STEP 0   /* one phrase, while the user types */
#define PARAMODE_ALL 1    /* one phrase after the other, up to the end of the reading */
#define PARAMODE_NEXT 2   /* the phrase that is there already, for its next candidates */
#define PARAMODE_KUGIRI 3 /* the user has changed where the phrase ends (kugiri) */

/* CConvertEngine::komagireMode */
#define KOMAGIRE_AUTO 0  /* only if the phrase is likely to go on; with 1, always */
#define KOMAGIRE_FORCE 2 /* for CManager::KomagireFuzokugo(): also if the phrase has taken some already */

/* CConvertEngine::recMode */
#define RECMODE_CORRECT 1 /* correct the typing errors */
#define RECMODE_CLEAR 2
#define RECMODE_JUMP 3 /* look for the place where there can be a typing error */

/* CConvertEngine::recRomajiRules: the errors in the letters that are corrected */
#define RECROMAJI_LONG 0x01 /* a long vowel with a kana too much, or without its "u" */
#define RECROMAJI_SMALL_TU 0x02 /* two small "tu" */
#define RECROMAJI_N 0x04 /* an "n" too much or too few */
#define RECROMAJI_ALL 0x07

/* CConvertEngine::recKanaRules: the errors that are corrected when the keys give kana */
#define RECKANA_DAKUTEN 0x01 /* the two marks, dakuten and handakuten */
#define RECKANA_TU 0x02 /* "tu" and its small form */
#define RECKANA_WA 0x04 /* "wa" and "wo" */
#define RECKANA_ALL 0x0F

/* CConvertEngine::preGaku: the phrase before the reading */
#define PREGAKU_CAT 1  /* its word was changed: the category is to be learnt */
#define PREGAKU_WORD 2 /* it is a word that can be in a category */

/* CConvertEngine::decEnable and preKariEnable: what is known of the phrase before the reading */
#define PREKAKU_NONE 0
#define PREKAKU_WORD 1
#define PREKAKU_YOMI 2 /* only its reading: its word is not of the dictionaries in use, or these have changed */

/* The attributes of a character of the reading (yomi). */
#define YOMI_HIRAGANA 0x01
#define YOMI_KATAKANA 0x02
#define YOMI_ALPHA 0x04 /* write the letters that were typed */
#define YOMI_HAN 0x08   /* half-width */
#define YOMI_FIXED 0x10 /* typed as it is: not to be converted */
#define YOMI_DIRECT 0x20 /* the character itself was given, not the key of a letter or of a kana */
#define YOMI_TENKEY 0x40
#define YOMI_DIGIT 0x80
#define YOMI_MASK 0x1F
#define YOMI_FIXED_ALPHA (YOMI_FIXED | YOMI_ALPHA) /* a letter that stays as it is */

/* How a character of the reading was typed. */
#define YOMISTATE_CAPS 0x01
#define YOMISTATE_SHIFT 0x02
#define YOMISTATE_TENKEY 0x04
#define YOMISTATE_YEN2 0x08 /* a yen sign, from the second of the two keys that have it */
/* A letter of a kana that ChangeReadFRomaOn() has divided: it can become a kana again. */
#define YOMISTATE_LETTERS 0x10
#define YOMISTATE_NO_ROMAJI 0x20 /* it cannot change into its letters */
#define YOMISTATE_NO_KEY 0x40 /* it cannot change into the other character of its key */
#define YOMISTATE_LOCKED 0x80 /* its width cannot change */

/*
 * CConvertEngine::romajiPosBuf: a position counts from the current phrase, so it can be less than 0. Only its low 12
 * bits are kept then, so that it is never -1, the mark of a character without letters of its own. ROMAJIPOS() gives
 * it back its sign, down to -256.
 */
#define ROMAJIPOS_MASK 0x0FFF
#define ROMAJIPOS(pos) (((pos) & 0xF00) == 0xF00 ? (pos) | 0xF000 : (pos))

/* CConvertEngine::newRomajiPos and the like: the character has no letter of its own, it goes with the one before */
#define ROMAKANAPOS_NONE 0xFF

/* CConvertEngine::henkanMode: what the conversion (henkan) makes of the reading */
#define HENKANMODE_BUNSETU 0 /* phrases, one after another */
#define HENKANMODE_FUKUGO 1  /* a compound word (fukugo) */
#define HENKANMODE_AUTO 2    /* phrases, while the user types */

/* CConvertEngine::fukugoKind */
#define FUKUGO_ALL 0
#define FUKUGO_JINMEI 1 /* the names of people (jinmei) */
#define FUKUGO_CHIMEI 2 /* the names of places (chimei) */

/* CConvertEngine::kouseiJyoshi */
#define KOUSEIJYOSHI_ALL 0x0F

/* CConvertEngine::kouseiBuntai (buntai = style) */
#define KOUSEIBUNTAI_NONE 0
#define KOUSEIBUNTAI_CHANGE 1 /* show where the style changes */
#define KOUSEIBUNTAI_KEITAI 2 /* show what is in the polite style (keitai) */
#define KOUSEIBUNTAI_JOUTAI 3 /* show what is in the plain style (joutai) */

/* CConvertEngine::kouseiRanuki */
#define KOUSEIRANUKI_NONE 0
#define KOUSEIRANUKI_SHOW 1
#define KOUSEIRANUKI_CORRECT 2

/* CConvertEngine::kouseiCode */
#define KOUSEICODE_USER_DEFINED 0x01 /* KIND_* of issonant.h */
#define KOUSEICODE_NOT_JIS 0x02
#define KOUSEICODE_NOT_SJIS 0x04
#define KOUSEICODE_ALL 0x07

/* CConvertEngine::atoHenkanKoho: the forms of the reading that are candidates too */
#define ATOKOHO_HIRAGANA 0x01
#define ATOKOHO_KATAKANA 0x02
#define ATOKOHO_ALPHA_ZEN 0x04
#define ATOKOHO_KATAKANA_HAN 0x08
#define ATOKOHO_ALPHA_HAN 0x10
#define ATOKOHO_ALL 0x1F

/* CConvertEngine::keyTopKoho: the same for the characters on the other face of the keys */
#define KEYTOPKOHO_HAN 0x01
#define KEYTOPKOHO_ZEN 0x02
#define KEYTOPKOHO_ALL 0x03

#define JIKOHOTBL_MAX 300
#define JIKOHOTEXT_SIZE 2900

#define READING_MAX 200 /* characters of a reading */
#define ROMAJI_MAX 300  /* letters */
#define BUNSETU_MAX 100
#define BUNSETU2_NONE 0xFF
#define HYOKI_SIZE_MAX 200 /* bytes of the written form of all the phrases */
#define CATHYOKI_SIZE 220  /* bytes of the written forms of the categories of the decided phrases */

#define BUNYA_MAX 19
#define BUNSCOPE_MAX 15
#define NUMBUNYA_MAX 20
/* The points that a field must have in the narrow scope to be the one of the text, and the most that are counted. */
#define NARROW_FOUND 5
#define POINT_MAX 255

/* CConvertEngine::decideHyoki, the character of a code that has none: the middle dot. */
#define UCS_NO_CHAR 0x30FB

/* The mode of UCSCapitalCvtString(). */
#define CAPITAL_SWAP 0  /* the small letters become capitals, and the capitals small */
#define CAPITAL_FIRST 1 /* a capital for the first letter, the others small */
#define CAPITAL_WORDS 2 /* a capital for the first letter of every word */

/* CAPITAL_* in the flags of ReadToStringW(). */
#define CAPITAL_FLAG(mode) (((mode) + 1) << 8)

/* The mode of ChangeReadKeyTop(). */
#define READKEY_TO_KANA 0
#define READKEY_TO_ALPHA 1
#define READKEY_SWAP 2

/*
 * The phrases of another conversion beside that of the engine: of the corrected reading or, for RECMODE_JUMP, of the
 * present one.
 */
struct REC_CHG {
	short bunsetuNum;
	short hyokiSize;
	unsigned char hyoki[HYOKI_SIZE_MAX + 2]; /* UCS-2 */
	short yomiPos[BUNSETU_MAX + 1];
	short hyokiPos[BUNSETU_MAX + 1];
	HTBL2 bunsetu[BUNSETU_MAX + 1];
	/* These are as the fields of CConvertEngine; nothing sets or reads catSize and catSize2. */
	unsigned char catSet[BUNSETU_MAX + 1];
	unsigned char catPos[BUNSETU_MAX + 1];
	unsigned char catTop[BUNSETU_MAX + 1];
	unsigned char catTop2[BUNSETU_MAX + 1];
	unsigned char catSize[BUNSETU_MAX + 1];
	unsigned char catSize2[BUNSETU_MAX + 1];
	unsigned char catHyoki[HYOKI_SIZE_MAX];
};

#define BUSYU_YOMI_MAX 32 /* the longest reading of a radical (busyu) */

/* Nothing reads the unk_ fields, but they are part of the layout. */
class CConvertEngine {
public:
	CConvertEngine(CManager *manager);
	~CConvertEngine();
	/*
	 * Writes a reading in UCS-2. InhyMake_w() and inhyget_w() write it as its attributes say, the second one a part
	 * of the present reading; HanCvts_w() and hkcvt_w() do not look at them. All return the length, inhyget_w() in
	 * outLen.
	 */
	short InhyMake_w(short mode, short len, unsigned char *yomi, unsigned char *attr, unsigned char *state,
	    unsigned char *romaji, short *pos, unsigned short *dst);
	void inhyget_w(short start, short len, unsigned short *dst, short *outLen);
	short HanCvts_w(unsigned char *src, short len, unsigned short *dst);
	short hkcvt_w(short hira, const unsigned char *src, unsigned short len, unsigned short *dst);
	short ReadToStringW(unsigned long flags, const unsigned char *yomi, short len, unsigned short *dst);
	short ZenOrHanUnityReadAttr(short len, unsigned char *yomi, unsigned char *attr, unsigned char *state,
	    unsigned char *romaji, short *pos, unsigned char *dst, unsigned short mode);
	short GetYomiCharKindA(unsigned char c);
	int UCSZenOrHanUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max);
	int UCSZenUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max);
	int UCSHanUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max);
	unsigned long GetUCSStringAttribute(int mode, const unsigned short *str, short len, unsigned short *attr);
	int UCSCapitalCvtString(int mode, unsigned short *src, short len, unsigned short *dst);
	/* From a code of JIS X 0208 to half-width characters (voicing mark << 8 | kana), or -1. */
	short sconve(short c);
	short sc7(short c);

	/* Puts a reading in the characters of the other face of the keys (READKEY_*); returns how many changed. */
	short ChangeReadKeyTop(short mode, short len, short max, unsigned char *yomi, unsigned char *attr,
	    unsigned char *state, short *dstLen, unsigned char *dstYomi, unsigned char *dstAttr,
	    unsigned char *dstState);
	/*
	 * Turns the letters that were typed into kana. dstPos = for each character, where its letters begin;
	 * prev = the character before, or 0.
	 */
	void RomaKanaEx(unsigned char *src, unsigned char *attr, unsigned char *state, short len, unsigned char *dst,
	    unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used, unsigned char *dstPos,
	    unsigned char prev);

	/* The phrases (bunsetu) being converted are bunsetuNum, from bunsetuStart on. */
	short bunsetuNum;
	short yomiLen; /* the characters of the reading */
	short romajiLen; /* the letters that were typed */
	short hyokiSize; /* the written form (hyoki), in bytes */
	short bunsetuStart;
	/* Where bunsetuStart begins in yomiBuf, in romajiBuf, and in hyokiBuf (in bytes). */
	short yomiStart;
	short romajiStart;
	short hyokiStart;
	unsigned char unk_10[0x3C];
	unsigned char yomiBuf[READING_MAX + 1];
	unsigned char unk_115[0x3C];
	unsigned char yomiAttrBuf[READING_MAX + 1]; /* YOMI_* */
	unsigned char romajiBuf[0x1A6]; /* the letters that were typed */
	short romajiPosBuf[READING_MAX + 1]; /* ROMAJIPOS() */
	unsigned char hyokiBuf[HYOKI_SIZE_MAX + 2];
	/* Where each phrase begins: in the reading, and in bytes in the written form. The last one has its end too. */
	short yomiPos[BUNSETU_MAX + 1];
	short hyokiPos[BUNSETU_MAX + 1];
	HTBL2 bunsetu[BUNSETU_MAX + 1];
	HTBL2 bunsetu2[BUNSETU_MAX + 1]; /* of the second candidate; its fuzoLen is BUNSETU2_NONE if there is none */
	HTBL2 bunsetuDaian[BUNSETU_MAX + 1]; /* daian = alternative: of a word of another length, for CSiji */
	/*
	 * The fields (bunya) of the text, from 1 to BUNYA_MAX. Each word gives points to its fields: the narrow scope
	 * has the points of each of the last BUNSCOPE_MAX phrases, the wide one the points of blocks of phrases. The
	 * tables of the scopes are rings.
	 */
	short bunyaFound; /* a field has enough points in the wide scope; set, never read */
	unsigned char bunyaNo; /* the field of the text, 0 if there is none */
	unsigned char bunyaList[BUNYA_MAX]; /* all the fields that have enough points */
	short wideNo;
	short wideCount; /* the phrases that are in wideNow */
	unsigned char wideTotal[BUNYA_MAX];
	unsigned char wideScope[BUNSCOPE_MAX][BUNYA_MAX];
	unsigned char wideNow[BUNYA_MAX]; /* the block that is not complete yet */
	short narrowNo;
	unsigned char narrowScope[BUNSCOPE_MAX][BUNYA_MAX];
	unsigned char narrowTotal[BUNYA_MAX];
	/* The last fields of numerals, the newest first. */
	short numBunyaNum;
	unsigned char numBunya[NUMBUNYA_MAX];
	short bunyaCur; /* the phrase whose word is chosen by its field */
	/* CATSET_*: a category (a word that goes with another) has chosen the word, or the user has refused it. */
	unsigned char catSet[BUNSETU_MAX + 1];
	unsigned char catPos[BUNSETU_MAX + 1]; /* CATPOS_* */
	/* The two written forms of the category of each phrase: their places in catHyoki and their sizes, in bytes. */
	unsigned char catTop[BUNSETU_MAX + 1];
	unsigned char catTop2[BUNSETU_MAX + 1];
	unsigned char catSize[BUNSETU_MAX + 1];
	unsigned char catSize2[BUNSETU_MAX + 1];
	unsigned char catHyoki[HYOKI_SIZE_MAX];
	/* The phrases that are decided now, with all that was known of them: CManager::Set_DecisionBuf(). */
	short decideYomiLen;
	short decideRomajiLen;
	unsigned char decideYomi[READING_MAX + 1];
	unsigned char decideYomiAttr[READING_MAX + 1];
	unsigned char decideRomaji[0x12E];
	short decideRomajiPos[READING_MAX + 1];
	short decideNum; /* the phrases that are decided now, the first ones */
	short decideHyokiSize; /* in bytes */
	unsigned short decideHyoki[HYOKI_SIZE_MAX / 2 + 1]; /* UCS-2 */
	short decideYomiPos[BUNSETU_MAX + 1];
	short decideHyokiPos[BUNSETU_MAX + 1];
	HTBL2 decideBunsetu[BUNSETU_MAX + 1];
	unsigned char decideCatSet[BUNSETU_MAX + 1];
	unsigned char decideCatPos[BUNSETU_MAX + 1];
	unsigned char decideCatTop[BUNSETU_MAX + 1];
	unsigned char decideCatTop2[BUNSETU_MAX + 1];
	unsigned char decideCatSize[BUNSETU_MAX + 1];
	unsigned char decideCatSize2[BUNSETU_MAX + 1];
	unsigned char decideCatHyoki[CATHYOKI_SIZE];
	/* The phrases before the reading, already decided. */
	short decYomiLen;
	unsigned char decYomi[READING_MAX + 1];
	unsigned char decYomiAttr[READING_MAX + 1];
	short decBunsetuNum;
	short decHyokiSize; /* in bytes */
	unsigned char decHyoki[HYOKI_SIZE_MAX + 2];
	short decYomiPos[BUNSETU_MAX + 1];
	short decHyokiPos[BUNSETU_MAX + 1];
	HTBL2 decBunsetu[BUNSETU_MAX + 1];
	unsigned char decCatSet[BUNSETU_MAX + 1];
	unsigned char decCatPos[BUNSETU_MAX + 1];
	unsigned char decCatTop[BUNSETU_MAX + 1]; /* set, never read */
	unsigned char decCatTop2[BUNSETU_MAX + 1];
	unsigned char decCatSize[BUNSETU_MAX + 1]; /* set, never read */
	unsigned char decCatSize2[BUNSETU_MAX + 1];
	unsigned char decCatHyoki[CATHYOKI_SIZE]; /* set, never read */
	/*
	 * The attached words (fuzokugo) that are typed after their phrase was decided: this is the phrase with them. If
	 * they are not taken with it, fuzoFirstGaku says to learn that they were cut.
	 */
	int fuzoFirst;
	short fuzoFirstLen; /* the attached words */
	short fuzoFirstYomiLen;
	short fuzoFirstHyokiSize; /* in bytes */
	unsigned char fuzoFirstYomi[93];
	unsigned char unk_CCA3[3];
	unsigned char fuzoFirstHyoki[0x86];
	HTBL2 fuzoFirstBunsetu;
	int fuzoFirstGaku;
	short fuzoFirstNextLen; /* the word of the phrase after it: fuzoFirstYomi has that too */
	unsigned char unk_CD8A[0x2];
	/* What is to be learnt of the phrases when they are decided. */
	short gakuFlag[GAKU_BUNSETU_MAX]; /* GAKU_* */
	unsigned char gakuDicNo[GAKU_BUNSETU_MAX]; /* the set of dictionaries, in the low four bits */
	unsigned char gakuYomiLen[BUNSETU_MAX + 1]; /* the reading of the word that the user has refused */
	unsigned char gakuTangokanLen[BUNSETU_MAX + 1]; /* HTBL2::tangokanLen */
	unsigned char gakuWordLenMax[BUNSETU_MAX + 1]; /* HTBL2::wordLenMax; set, never read */
	/* The candidates (jikoho = next ones) of a phrase: CAnalysis::Jikoho(). The first is the present word. */
	short jikohoNum;
	HTBL jikoho[JIKOHOTBL_MAX];
	short unk_11568;
	short jikohoTextSize;
	unsigned char jikohoText[JIKOHOTEXT_SIZE + 2]; /* HTBL::textPos */
	short paraMode; /* PARAMODE_* */
	/* CAnalysis::start, readStart and yomiEnd, between two calls of sepamain(). */
	short anlStart;
	short anlReadStart;
	short anlYomiEnd;
	unsigned char unk_120CA[0x2];
	/* The phrase that sepamain() gives (out): as in HTBL2, and its written form in outHyoki. */
	short outHyokiSize; /* all the phrase, in bytes; 0 if there is none */
	unsigned char unk_120CE[0x4];
	unsigned char outKakari;
	unsigned char outWordSize; /* HTBL2::hyokiSize */
	unsigned char outFuzoLen;
	unsigned char unk_120D5[0x3];
	unsigned long outHyokiNo;
	unsigned char outHinsi[16];
	unsigned char outImi[12];
	unsigned char outImiSize;
	unsigned char outBunya[18];
	unsigned char outBunyaSize;
	unsigned long outRepNo;
	HTBL2 outBunsetu2; /* for bunsetu2 */
	HTBL2 outDaian; /* for bunsetuDaian */
	short yomiCut; /* the characters that left the head of the reading, because they were decided */
	short startA; /* where the phrase A begins in the reading */
	unsigned char outRoute;
	unsigned char outKatuGobiLen;
	unsigned short outHyoki[80];
	unsigned char suusiHyoki[162]; /* UCS-2: a numeral, in the form that SuusiHyokiMake() writes */
	CAT_GAK catGak;
	CAT_GAK catGak2;
	short preGaku; /* PREGAKU_* */
	unsigned char unk_1251A[0x2];
	/* The phrase before what is analysed: the last decided one (kakutei), or one that is not decided yet (kari). */
	CAT_PRE preKaku;
	CAT_PRE preKari;
	short decEnable; /* PREKAKU_*, for preKaku; not 0: the phrases already decided are used */
	short preKariEnable; /* PREKAKU_*, for preKari */
	/* HTBL2::kakari and route of the phrase of preKaku. */
	unsigned char preKakari;
	unsigned char preRoute;
	unsigned char unk_1274A[0x2];
	/*
	 * preKaku, decEnable, preKakari and preRoute, while the last decided phrase is analysed again (komagireLen) and
	 * the phrase before is the one before it: SepPreKakuSet(). It has the written form for DICCALL_HYOKI.
	 */
	CAT_PRE komagirePreKaku;
	short komagireDecEnable;
	unsigned char komagirePreKakari;
	unsigned char komagirePreRoute;
	short recMode; /* RECMODE_*: what SepRecover() does */
	short jumpPos; /* where the cursor goes in the reading: to a likely mistake, or to an end */
	unsigned char recOn; /* the mistakes of typing are corrected (recovery) */
	unsigned char recRomajiRules; /* RECROMAJI_* */
	unsigned char recKanaRules; /* RECKANA_* */
	unsigned char unk_1286B[0x1];
	REC_CHG recChg;
	/* bunsetu2 and bunsetuDaian of the phrases of recChg: they are copied from here, but nothing fills them. */
	HTBL2 recBunsetu2[BUNSETU_MAX + 1];
	HTBL2 recBunsetuDaian[BUNSETU_MAX + 1];
	/* For the new division (again), that looks for the categories: the phrases to work on. */
	short *agnHyokiSize;
	unsigned char *agnHyoki;
	short *agnHyokiPos;
	HTBL2 *agnBunsetu;
	unsigned char *agnCatSet;
	unsigned char *agnCatPos;
	unsigned char *agnCatTop;
	unsigned char *agnCatTop2;
	unsigned char *agnCatSize;
	unsigned char *agnCatSize2;
	unsigned char *agnCatHyoki;
	/* For the choice of the words by field: the phrases to work on. */
	short *bunHyokiSize;
	unsigned char *bunHyoki;
	short *bunHyokiPos;
	HTBL2 *bunBunsetu;
	unsigned char *bunCatSet;
	BUN_CONV *bunConv;
	int eijiOn; /* English words (eiji) can be typed among the kana */
	unsigned char againOn; /* the phrases are examined again when they are all ready: SepAgain() */
	unsigned char unk_19669[0x1];
	short bunyaOn; /* the words are chosen by their field: SepBunyaCall() */
	short sijiOn; /* the pointing words (sijisi) are related to what they stand for: CSiji */
	unsigned char kanaInput; /* the keys give kana, and not letters */
	unsigned char kanMode; /* what the characters that are typed become: YOMI_* */
	unsigned char unk_19670[0x2];
	unsigned char catOn; /* the categories are used */
	unsigned char unk_19673[0x1];
	/* SUUSIFORM_*: the form that was chosen last for the numerals (suusi). */
	unsigned long suusiForm; /* for those that are read in kana */
	unsigned long suusiFormDigit; /* for those that are typed as digits */
	short inhyMode; /* mode of InhyMake_w(): 1 = in hiragana, but what is YOMI_FIXED */
	short activeDicNo; /* the set of dictionaries in use */
	short systemDicNo; /* the set of dictionaries of the user's choice */
	short jikohoWordLen; /* the longest word among the candidates */
	short jikohoWordLenMax; /* the greatest value of jikohoWordLen for the phrase */
	unsigned char busyuYomi[BUSYU_YOMI_MAX + 2]; /* the reading that CManager::j_busyu() looks for */
	unsigned short *hyoki; /* the written form of the phrases, UCS-2 */
	/* The entries of bunsetu, yomiPos and hyokiPos from bunsetuStart on. */
	HTBL2 *curBunsetu;
	short *curYomiPos;
	short *curHyokiPos;
	unsigned char *yomi; /* the reading (yomi), in 8-bit characters */
	unsigned char *yomiAttr; /* for each character: YOMI_* */
	unsigned char *romaji; /* the letters that were typed */
	short *romajiPos; /* for each character of the reading, where its letters begin */
	unsigned char unk_196C8[0xA];
	unsigned char gakuCatSet; /* catSet of the phrase that is being learnt */
	unsigned char unk_196D3[0xCF];
	short unk_197A2; /* set to 0, never read */
	unsigned char unk_197A4[0x2A];
	short henkanMode; /* HENKANMODE_* */
	short fukugoKind; /* HENKANMODE_FUKUGO: the proper nouns of the compound words, FUKUGO_* */
	short kougoMode; /* 1 = the text is in the colloquial language (kougo) */
	/*
	 * Attached words that are typed after their phrase was decided (komagire = cut to pieces): the phrase goes back
	 * before the reading, and is analysed with them.
	 */
	int komagireMode; /* KOMAGIRE_* */
	int komagireOn;
	short komagireLen; /* the characters of the phrase, 0 if there is none */
	short komagireWordLen; /* the characters without its attached words */
	int kakkoHenkanOn; /* give the brackets and the signs in the forms of the two tables below */
	int userCmntOn; /* show the comments of the user */
	/* What is learnt also if the phrase has a comment. */
	int cmntKugiriOn; /* the division of the phrases (kugiri) */
	int cmntFukugoOn; /* the compound words (fukugo) */
	int cmntFukugoEiOn; /* the compound words of GAKU_FUKUGO_EI */
	int systemCmntOn; /* proofreading (kousei): the comments of the dictionaries, and the checks below */
	unsigned short kouseiJyoshi; /* one bit for each of JYOSHI_*: the particles (jyoshi) not to repeat */
	unsigned char unk_197FA[0x2];
	int kouseiRanuki; /* KOUSEIRANUKI_*: what to do of the verbs without their "ra" (ranuki) */
	unsigned short kouseiBuntai; /* KOUSEIBUNTAI_*: what the proofreading says of the style */
	unsigned char unk_19802[0x2];
	int kouseiSyusyoku; /* show the modifiers (syusyoku) that are one after another */
	int kouseiUkemi; /* show the passive (ukemi) */
	int kouseiHitei; /* show the negations (hitei) that are one after another or not clear */
	int kanaCmntOn; /* show the comments on a wrong use of kana */
	int syouhyouCmntOn; /* show the comments on trademarks (syouhyou) */
	int goyouCmntOn; /* show the comments on wrong words (goyou) */
	unsigned short kouseiCode; /* KOUSEICODE_*: the characters that the proofreading points out */
	unsigned char unk_1981E[0xA];
	/* CManager::newYomi, what the user adds: where the letters of each character begin, or ROMAKANAPOS_NONE. */
	unsigned char newRomajiPos[ROMAJI_MAX + 1];
	unsigned char yomiStateBuf[READING_MAX + 1];
	unsigned char unk_19A1E[0x2];
	unsigned char *yomiState; /* for each character: YOMISTATE_* */
	KAKKO_CNV kakkoHenkan[KAKKO_KOSU];
	KIGOU_CNV kigouHenkan[KIGOU_KOSU];
	unsigned short charRule; /* RULE_* */
	unsigned char unk_19BDE[0x2];
	int unityOn; /* convert everything to the same width */
	unsigned long unityFlags; /* UNITY_* */
	unsigned char hanSymbols[UNITY_SYMBOL_MAX + 2]; /* the symbols to make half-width */
	unsigned char zenSymbols[UNITY_SYMBOL_MAX + 2]; /* the symbols to make full-width */
	unsigned short unityReading; /* unityOn also applies to the readings */
	unsigned short unityHyoki; /* unityOn also applies to the written forms */
	unsigned short unityAtoHenkan; /* unityOn also applies to the forms given by a key (ato-henkan) */
	unsigned short abbrevKohoOn; /* the abbreviations are candidates too: CAbbrev */
	unsigned long zenHanKoho; /* UNITY_*: the words are candidates in these forms too */
	unsigned short atoHenkanKoho; /* ATOKOHO_* */
	unsigned short keyTopKoho; /* KEYTOPKOHO_* */
	unsigned short *reconvOrg; /* the text that is converted again (reconversion) */
	CManager *manager;
};

#endif
