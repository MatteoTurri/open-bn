/*
 * CMCALL_CUSTOM_DATA: the tables that a client can give to the engine, or read: the keys of the functions, and the
 * romaji. For C too.
 */

#ifndef ATOK12ENGINE_CUSTOMDATA_H
#define ATOK12ENGINE_CUSTOMDATA_H

/* setATOKCstmdata(), packet->bx: the table. */
#define CUSTOM_KEYS 0
#define CUSTOM_ROMAJI 2
/* setATOKCstmdata(), `ask`: the table is given to the client, not taken from it. */
#define CUSTOM_GET 0x8000

/* The part of the table of the keys that is for a state (FngStateBitToFkeyIndexTbl). */
struct FKEYINDEX {
	unsigned short start;
	unsigned short end;
};

#define FKEYASSIGN_KEY_MAX 4

/* The keys of a function. */
struct FKEYASSIGN {
	unsigned short key[FKEYASSIGN_KEY_MAX]; /* KEYCODE_* */
	unsigned short fno; /* FNO_* */
};

#define FKEYINDEX_MAX 16
#define FKEYASSIGN_MAX 800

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
	/* 0x0188 */ struct tag_RomaKanaPair pair[ROMAKANA_PAIR_MAX];
	/* 0x0A20 */ unsigned short text[ROMAKANA_TEXT_MAX];
}; /* size = 0x23E8 */

#endif
