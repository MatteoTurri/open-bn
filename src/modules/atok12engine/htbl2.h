/*
 * HTBL2: what is known of a phrase of the conversion, beside its strings.
 */

#ifndef ATOK12ENGINE_HTBL2_H
#define ATOK12ENGINE_HTBL2_H

/* HTBL2::hyokiNo: the number that the dictionary gives to the written form (hyoki), and flags */
#define HYOKINO_MASK 0x0001FFFF
#define HYOKINO_AUTO 0x00010000 /* the word is one that was registered by itself (jidou touroku) */
#define HYOKINO_RIREKI 0x00400000 /* the word comes from the history of the decisions (rireki) */
#define HYOKINO_CMNT 0x00800000  /* the word has a comment */
#define HYOKINO_SUBST 0x01000000 /* the word has taken the place of the one with the comment */
#define HYOKINO_OTHER_DIC 0x02000000 /* the word is of another set of dictionaries than the one in use */
/* The form comes from outside of the conversion (soto): from a key after it, the history, an application... */
#define HYOKINO_SOTO 0x04000000
#define HYOKINO_MITOUROKU 0x08000000 /* a word that is not in the dictionaries (mitouroku) */
#define HYOKINO_SETTOGO 0x10000000 /* a prefix (settogo) of a numeral */
#define HYOKINO_SUUSI 0x20000000 /* a numeral in the form that the user chose */
/* The word was learnt together with the one before it (kakari). With HYOKINO_RIREKI: it is in the second history. */
#define HYOKINO_LRN_KAKARI 0x40000000
/*
 * No word (tango) of the dictionaries: attached words alone, a sign, digits, characters as they were typed, a phrase of
 * the history. A word of the dictionaries has it too, if it is written with a wrong use of kana.
 */
#define HYOKINO_NO_TANGO 0x80000000

/* The phrase is not a word of the dictionaries. */
#define HYOKINO_NO_DIC (HYOKINO_NO_TANGO | HYOKINO_SOTO)
/* The word is of another set of dictionaries, or of none. */
#define IS_NOT_SYSTEM_WORD(no) ((no) & (HYOKINO_OTHER_DIC | HYOKINO_SOTO))
/* With one of these no other phrase is examined together with this one. */
#define HYOKINO_NOT_KAKARI (HYOKINO_NO_TANGO | HYOKINO_SOTO | HYOKINO_OTHER_DIC)
/* With one of these the attached words that come later are not given to the phrase. */
#define HYOKINO_NOT_KOMAGIRE \
	(HYOKINO_SUUSI | HYOKINO_SETTOGO | HYOKINO_MITOUROKU | HYOKINO_SOTO | HYOKINO_OTHER_DIC | HYOKINO_SUBST)
/* With one of these the comments of the dictionaries are not looked for. */
#define HYOKINO_NO_DIC_CMNT \
	(HYOKINO_NO_TANGO | HYOKINO_MITOUROKU | HYOKINO_SOTO | HYOKINO_OTHER_DIC | HYOKINO_SUBST | HYOKINO_RIREKI)

/*
 * HTBL2::kakari: the place of the phrase in the sentence. If something is attached to its word, what the phrase
 * modifies; if not, what the word is.
 */
#define KAKARI_NONE 0x00
#define KAKARI_DOKURITU 0x01 /* a conjunction or an interjection, that stand alone */
#define KAKARI_RENYOU 0x02 /* modifies a verb or an adjective (renyou) */
#define KAKARI_RENYOU_JOSI 0x03 /* a complement of the verb or the adjective, by its case particle (josi) */
#define KAKARI_MEISHI 0x04 /* a noun with nothing after it */
#define KAKARI_SETTOGO 0x05 /* a prefix */
#define KAKARI_SETSUBIGO 0x06 /* a suffix */
#define KAKARI_HA 0x07 /* a noun with the particle "ha" */
#define KAKARI_RENTAI 0x08 /* modifies a noun (rentai) */
#define KAKARI_TO 0x09 /* a verb or an adjective with the particle "to" */
#define KAKARI_SUUSI 0x10  /* a numeral */
#define KAKARI_MEISHI_2 0x14 /* a noun with the bit 0x08 in the first byte of its parts of speech */
#define KAKARI_JOSUUSI 0x16 /* a counter */
#define KAKARI_TANKANJI 0x20 /* a single character */

/* HTBL2::repNo */
#define REPNO_VALID 0x80000000
#define REPNO_MASK 0x7FFFFFFF

/* A candidate of the list that the user sees. Nothing reads the unk_ fields. */
struct HTBL {
	unsigned char hyokiSize; /* as in HTBL2 */
	unsigned char fuzoLen;
	unsigned char unk_2[2];
	unsigned long hyokiNo;
	unsigned char hinsi[16];
	unsigned char route;
	unsigned char katuGobiLen;
	unsigned char longerLen; /* the word can also be this much longer, with fewer attached words */
	unsigned char kakari;
	unsigned char imiSize;
	unsigned char cmntLen; /* of the comments, in characters */
	unsigned char bunyaSize;
	unsigned char unk_1F[3];
	unsigned char bunya[18];
	/* In CConvertEngine::jikohoText: the written form of the word, its meanings, its comments. */
	unsigned short textPos;
	unsigned char unk_36[2];
	unsigned long time; /* when the word was used last: tagDICGET::timeInfo */
};

/* A phrase of the conversion. Nothing reads the unk_ fields. */
struct HTBL2 {
	unsigned char hyokiSize; /* of the word, in bytes */
	unsigned char fuzoLen;   /* of the attached words */
	unsigned char unk_2[2];
	unsigned long hyokiNo;
	unsigned char hinsi[16];
	unsigned char route;
	unsigned char katuGobiLen; /* of the inflected ending */
	unsigned char kakari;      /* KAKARI_* */
	unsigned char unk_1B[3];
	/*
	 * CConvertEngine::jikohoWordLen, or 0: if the word that is chosen is shorter than this, it is learnt as the
	 * short stem (tan-gokan) of the longer one.
	 */
	unsigned char tangokanLen;
	unsigned char wordLenMax; /* CConvertEngine::jikohoWordLenMax */
	/* The meanings (imi) and the fields (bunya) of the word: bunconv.h. */
	unsigned char imiSize;
	unsigned char unk_21[3];
	unsigned char imi[12];
	unsigned char bunyaSize;
	unsigned char unk_31[3];
	unsigned char bunya[20];
	unsigned long bunyaSet; /* the word was chosen by its field */
	unsigned long repNo;   /* the entry of RepTbl that has replaced the word, and REPNO_VALID */
	unsigned long cmntSet; /* a comment has been given to the phrase */
	unsigned char reverseUndo; /* 1 = a decided text that came back: CManager::RUndoProc() */
	unsigned char unk_55[3];
};

#endif
