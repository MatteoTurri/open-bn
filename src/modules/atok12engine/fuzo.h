/*
 * The attached words (fuzokugo: particles, auxiliary verbs) and the inflected endings (katuyou gobi) after a word: the
 * tables, one set for the standard language and one for the colloquial one, and what the analysis keeps of those found.
 */

#ifndef ATOK12ENGINE_FUZO_H
#define ATOK12ENGINE_FUZO_H

/*
 * A table of readings, in their order. After each one there is a byte, FUZOREC_MARK with the number of its records.
 * One of an ending is KATUGOBI_SIZE bytes, as in CAnalysis::katuGobi; one of an attached word is FUZODATA, but with
 * `no` first and its low byte before the high one.
 */
#define FUZOREC_MARK 0x80
#define FUZOREC_MARK_MASK 0xF0
#define FUZOREC_KOSU_MASK 0x0F

#define KATUGOBI_SIZE 5
/* The bytes of the record of an ending: the parts of speech that have it, from HINPOS_FUKUSHI to HINPOS_KATUYOU. */
#define KATUGOBI_FUKUSHI 0
#define KATUGOBI_DOSHI 1
#define KATUGOBI_GODAN 2
#define KATUGOBI_GODAN2 3
#define KATUGOBI_KATUYOU 4

#define FUZOREC_MAX 6 /* records of a reading */
#define FUZOBUF_SIZE 90
#define FUZO_NONE -1

struct FUZO_TABLE {
	unsigned short katuGobiKosu;
	unsigned short fuzoKosu;
	const unsigned char *const *katuGobi;
	const unsigned char *const *fuzo;
	const short *fuzoIndex; /* where each first character begins in fuzo, from the space on */
	/*
	 * Which attached word can follow another one: a bit for each number from head to tail, that begin at the bit
	 * `base` of `value`.
	 */
	short *head;
	short *tail;
	short *base;
	const unsigned char *value;
};

extern const FUZO_TABLE HyoujunFuzoTable; /* the standard language (hyoujun) */
extern const FUZO_TABLE KougoFuzoTable;   /* the colloquial one (kougo) */

/* What an attached word needs before it, or what a word gives: the first four bytes of FUZODATA::data. */
#define RENSETU_HINSI 0
#define RENSETU_KEIDO 1
#define RENSETU_DOSHI 2 /* the verbs and the adjectives: ANLHIN_* of HINPOS_DOSHI */
#define RENSETU_KATUYOU 3 /* KATUYOU_* */

/* RENSETU_HINSI */
#define RENSETU_FUKUSHI 0x80
#define RENSETU_DOKURITU 0x40 /* the words that stand alone, and the prefixes */
#define RENSETU_MEISHI 0x20
#define RENSETU_SUSHI 0x10
/* These, here and in RENSETU_KEIDO, are attached words that only some of the words take: DIC_DOSHI_FUZO and GOKAN_*. */
#define RENSETU_DOKURITU_FUZO 0x04 /* a particle after a word that stands alone */
#define RENSETU_FUKUSHI_TO 0x02 /* "to", "ni" after an adverb */
#define RENSETU_FUKUSHI_NI 0x01
/* RENSETU_KEIDO, with ANLHIN_KEIDO and ANLHIN_KEIDO_TARI */
#define RENSETU_KEIYOSHI_U 0x80 /* "u", "yuu", "ge" after the stem of an adjective */
#define RENSETU_KEIYOSHI_YUU 0x40
#define RENSETU_KEIYOSHI_GE 0x20
#define RENSETU_SAHEN_DEKI 0x10 /* "deki(ru)" after a noun in "suru" */
#define RENSETU_KEIDO_NO 0x04 /* "no" after an adjective in "na" */
#define RENSETU_GODAN_HA 0x08 /* the old verbs in "ha" (HIN_HA4): only what has this bit follows them */

/* What the attached word is. */
#define FUZODATA_KIND 4 /* the inflected form that it has itself: KATUYOU_*, KATUYOU_GOKAN = it has none */
#define FUZODATA_FLAGS 5
#define FUZOFLAG_NOT_END 0x01 /* another one must follow */
#define FUZOFLAG_BEFORE_SIGN 0x02 /* a phrase ends with it only before a sign, as with FUZOKIND_SYUU */
#define FUZODATA_SIZE 6

/* The inflected form of a word (katuyou): the byte HINPOS_KATUYOU of the parts of speech. */
#define KATUYOU_MIZEN 0x80 /* before a negation */
#define KATUYOU_RENYOU 0x40 /* before a predicate */
#define KATUYOU_SYUSI 0x20 /* at the end */
#define KATUYOU_RENTAI 0x10 /* before a noun */
#define KATUYOU_KATEI 0x08 /* in a condition, before "ba" */
#define KATUYOU_MEIREI 0x04 /* an order */
#define KATUYOU_ONBIN 0x02 /* the changed one before "te" and "ta" */
#define KATUYOU_GOKAN 0x01 /* the stem alone */

/* FUZODATA_KIND of a particle (josi): with KATUYOU_GOKAN the other bits say which one it is. */
#define FUZOKIND_JOSI 0x01
#define FUZOKIND_KAKU 0x81 /* ga, kara, de, he, made, yori */
#define FUZOKIND_NO 0x41
#define FUZOKIND_NI 0x21 /* ni, wo */
#define FUZOKIND_TE 0x11
#define FUZOKIND_NI_TE 0x30 /* one of these bits: those of the two above */
#define FUZOKIND_HA 0x09
#define FUZOKIND_TO 0x05
#define FUZOKIND_SYUU 0x03 /* at the end of a sentence (syuu josi): "ne", "yo", "kasira" */

/* An attached word. */
struct FUZODATA {
	unsigned char data[FUZODATA_SIZE];
	unsigned short no;
};

/* The attached words that were found after a word, up to one of them. */
struct FUZO_KOHO {
	unsigned char len; /* of the reading, with the word */
	unsigned char hasNext; /* `next` is to be added, if the reading goes on after it */
	short no; /* the last attached word, FUZO_NONE if there is none */
	short next;
	/* The same as in CKohoCommon and KHTBL. */
	unsigned char fuzoEnd[4];
	unsigned char fuzoKind[4];
	unsigned char fuzoFlags[4];
	unsigned char fuzoNum;
};

#endif
