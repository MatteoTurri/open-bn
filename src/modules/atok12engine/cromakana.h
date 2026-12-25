/*
 * CRomaKana: the table from letters (romaji) to kana, in UCS-2. The functions of CRomaKanaA take and give 8-bit
 * characters (JIS X 0201).
 */

#ifndef ATOK12ENGINE_CROMAKANA_H
#define ATOK12ENGINE_CROMAKANA_H

#define ROMA_LEN_MAX 4 /* the letters of a pair */
#define KANA_LEN_MAX 6 /* the kana of a pair */

#define ROMAKANA_PAIR_MAX 550
#define ROMAKANA_TEXT_MAX 3300
#define ROMAKANA_INDEX_KOSU 96

/*
 * Some letters and their kana: they are in tag_RomaKanaInfo::text, one after the other. The pairs are in the order of
 * their letters, and no one begins with all the letters of another one.
 */
struct tag_RomaKanaPair {
	unsigned short pos; /* of the letters; the kana come after them */
	unsigned char romaLen;
	unsigned char kanaLen;
};

/* tag_RomaKanaInfo::flags */
#define ROMAKANA_DEFAULT 0x00000001 /* an empty table becomes the default one: CRomaKana::Init() */
#define ROMAKANA_IGNORE_CASE 0x00000002
#define ROMAKANA_FORMER 0x01000000 /* some kana are former ones: CRomaKanaA::ConvertFormerKana() */

/*
 * The marks that a pair can have among its letters. ROMAMARK_OTHER: the letter before it does not make a kana with the
 * next one; if the pair has a letter after the mark, the next one must be that.
 */
#define ROMAMARK_SHIFT 0x1D  /* the next letter was typed with the shift key */
#define ROMAMARK_OTHER 0x1E
#define ROMAMARK_DOUBLE 0x1F /* the letter before it was typed twice; the second one stays for the next kana */

struct tag_RomaKanaInfo {
	/* 0x0000 */ unsigned long num;
	/* 0x0004 */ unsigned long flags;
	/* By the first letter, from the space on: its first pair << 16 | the number of its pairs. */
	/* 0x0008 */ unsigned long index[ROMAKANA_INDEX_KOSU];
	/* 0x0188 */ tag_RomaKanaPair pair[ROMAKANA_PAIR_MAX];
	/* 0x0A20 */ unsigned short text[ROMAKANA_TEXT_MAX];
}; /* size = 0x23E8 */

/* RomaToKana(): the options. */
#define ROMATOKANA_END 0x01  /* no other letter comes: the last ones are given too */
#define ROMATOKANA_STOP 0x02 /* stop at a letter that cannot give a kana, instead of copying it */

extern unsigned char stRKDefault[sizeof(tag_RomaKanaInfo)]; /* the table of ROMAKANA_DEFAULT */

/* CRomaKana::error */
#define ROMAKANAERR_NONE 0
#define ROMAKANAERR_NO_TABLE 1
#define ROMAKANAERR_BAD_LEN 2
#define ROMAKANAERR_PAIR_FULL 3
#define ROMAKANAERR_EXISTS 4
#define ROMAKANAERR_PREFIX 5 /* a pair begins with these letters, or these letters begin with a pair */
#define ROMAKANAERR_TEXT_FULL 6

/* SetRomaConstruction(): the option. */
#define ROMAKANA_OVERWRITE 0x01 /* the pairs that would be in the way are erased */

#define RMKN_ROW_KOSU 5 /* the kana with a, i, u, e, o */

/*
 * The table of an older version, for CRomaKanaA::AddOldStruct(): each entry has one to three consonants, and the
 * kana that they make with each vowel. The first entry is not used, one with roma 0 or 0xFFFF is the end.
 */
#pragma pack(1)
struct RMKN_TBL {
	unsigned short roma; /* RMKNROMA_* */
	unsigned char kana[RMKN_ROW_KOSU]; /* RMKNKANA_*, or 0 */
	unsigned short small; /* 3 bits for each kana: a small one from KANA_SMALL_A on; and RMKNSMALL_TU */
};
#pragma pack()

#define RMKNROMA_FIRST 0x7C00 /* the letters, 1 = 'a' */
#define RMKNROMA_SECOND 0x03E0
#define RMKNROMA_THIRD 0x001F
#define RMKNROMA_DOUBLE 0x8000 /* the first one typed twice is a small "tu" */
#define RMKNKANA_CODE 0x3F /* from KANA_WO on, or from KANA_A on if it is voiced; the last ones are special */
#define RMKNKANA_SMALL 0x40 /* RMKN_TBL::small has a small kana after it */
#define RMKNKANA_DAKUTEN 0x80 /* it is voiced, or semi-voiced */
#define RMKNSMALL_TU 0x8000 /* all the kana have a small "tu" before them */

/* CRomaKanaA::AddOldRule(): what else gives the kana "n". */
#define ROMARULE_N_MN 0x01 /* mn */
#define ROMARULE_N_M_B 0x02 /* an "m" before a "b" */
#define ROMARULE_N_M_M 0x04 /* an "m" before another "m" */
#define ROMARULE_N_M_P 0x08 /* an "m" before a "p" */
#define ROMARULE_N_N_HYPHEN 0x10
#define ROMARULE_N_SEMICOLON 0x20
/* CRomaKanaA::AddOldRule(): what gives the mark of a long vowel (choon). */
#define ROMARULE_CHOON_X 0x01
#define ROMARULE_CHOON_YEN 0x02
#define ROMARULE_CHOON_CARET 0x04
/* CRomaKanaA::AddOldRule(): the small kana, from letters typed with the shift key (the capitals). */
#define ROMARULE_SMALL_VOWEL 0x01 /* A */
#define ROMARULE_SMALL_YA 0x02    /* yA */
#define ROMARULE_SMALL_TU 0x04    /* tU */
#define ROMARULE_SMALL_TU_Z 0x08  /* Z */

/* CRomaKanaA::AddOldKutouten(): the signs of punctuation (kutouten) that are given, instead of those of the keys. */
#define KUTOUTEN_NAKAGURO 0x01 /* the dot in the middle, for '/' */
#define KUTOUTEN_KAGI 0x02     /* the brackets (kagikakko), for '[' and ']' */
#define KUTOUTEN_KUTEN 0x04    /* the full stop, for '.' */
#define KUTOUTEN_TOUTEN 0x08   /* the comma, for ',' */
#define KUTOUTEN_ALL 0x0F

class CRomaKana {
public:
	CRomaKana();
	~CRomaKana();
	int Init(tag_RomaKanaInfo *info);
	int SetRomaConstruction(unsigned short *roma, unsigned long romaLen, unsigned short *kana,
	    unsigned long kanaLen, unsigned long option);
	int GetRomaConstruction(unsigned short *roma, unsigned long romaLen, unsigned short *kana,
	    unsigned long *kanaLen);
	int EraseRomaConstruction(unsigned short *roma, unsigned long romaLen);
	int RomaToKana(unsigned short *src, unsigned short *dst, unsigned long len, unsigned long *dstLen,
	    unsigned long *pos, unsigned long *shift, unsigned long options);
	int EraseAll();
	int GetNumber();
	int AddStructFormat(unsigned long num, unsigned long flags, unsigned long *index, tag_RomaKanaPair *pair,
	    unsigned short *text);
	int SearchKana(unsigned short *roma, unsigned long len, unsigned long from);
	unsigned short ToSmall(unsigned short c);
	int CopyBuffer(unsigned char *dst, unsigned char *src, unsigned long size);
	void SetError(unsigned long no) { error = no; }

	tag_RomaKanaInfo *info;
	/* SearchKana(): the pairs that begin with the letters. If there is none, where such a pair would go. */
	unsigned long foundNo;
	unsigned long foundNum;
	unsigned long error; /* ROMAKANAERR_* */
};

class CRomaKanaA : public CRomaKana {
public:
	CRomaKanaA();
	~CRomaKanaA();
	int SetRomaConstruction(char *roma, unsigned long romaLen, char *kana, unsigned long kanaLen,
	    unsigned long option);
	int GetRomaConstruction(char *roma, unsigned long romaLen, char *kana, unsigned long *kanaLen);
	int EraseRomaConstruction(char *roma, unsigned long romaLen);
	int RomaToKana(char *src, char *dst, unsigned long len, unsigned long *dstLen, unsigned long *pos,
	    unsigned long *shift, unsigned long options);
	int ASCIItoUCS2(unsigned short *dst, unsigned long max, char *src, unsigned long len);
	int UCS2toASCII(char *dst, unsigned long max, unsigned short *src, unsigned long len);
	int CheckFormerKana(char *str, unsigned long len);
	int CheckFormerKana2(unsigned short *str, unsigned long len);
	int ConvertFormerKana(char *str, unsigned long len);
	int RestoreFormerKana(char *str, unsigned long len);
	int AddOldStruct(RMKN_TBL *tbl);
	int AddOldKutouten(unsigned char kinds); /* KUTOUTEN_* */
	int AddOldRule(unsigned short nRules, unsigned short choonRules, unsigned short smallRules); /* ROMARULE_* */
};

#endif
