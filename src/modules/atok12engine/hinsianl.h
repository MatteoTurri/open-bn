/*
 * The parts of speech (hinsi) of a word in the form of the analysis: where they are. The bits have names in
 * constflag.h (ANLHIN_) and in consttango.h (HINANL_).
 */

#ifndef ATOK12ENGINE_HINSIANL_H
#define ATOK12ENGINE_HINSIANL_H

/* The form of the analysis: the attributes of the word and, from HINSI_ANL_MASK on, one bit for each part of speech. */
#define HINSI_ANL_SIZE 15
#define HINSI_ANL_MASK 9
#define HINSI_ANL_MASK_SIZE (HINSI_ANL_SIZE - HINSI_ANL_MASK)

/* The bytes of the form of the analysis: the same as HINPOS_* of constnum.h, for the files that do not have it. */
#define HINANL_POS_AUTO 7
/* APPINFO_* in the dictionaries, inverted in the analysis: ANLHIN_NO_* */
#define HINANL_POS_APPINFO 8
#define HINANL_POS_KOYU 9
/* The nouns and what goes with them, the words without a form that changes, the verbs and the adjectives in i. */
#define HINANL_POS_MEISHI 10
#define HINANL_POS_FUKUSHI 11
#define HINANL_POS_DOSHI 12
/* The rows of the verbs of five steps, in two bytes. */
#define HINANL_POS_GODAN 13

/* Whether the word is a verb or an adjective (yougen). */
#define IS_YOGEN(hinsi) ((hinsi)[HINANL_POS_DOSHI] || ((hinsi)[HINANL_POS_FUKUSHI] & ANLHIN_KEIDO))

/*
 * The bytes NUM_00 to HINPOS_DIC_FUKUSHI of the word after the first phrase: what was learnt (feedback) of two
 * divisions. A is the one whose first phrase is longer: _A is in the word of A, _B in that of B, and both must be set.
 */
#define HINSI0_FB_NG_B 0x80 /* A is good and B is not: CAnalysis::FeedBackNG() */
#define HINSI0_FB_NG_A 0x40
#define HINSI0_FB_OK_B 0x20 /* B is good and A is not: CAnalysis::FeedBackOK() */
#define HINSI0_FB_OK_A 0x10
#define HINSI0_FB_MASK 0xF0 /* all four */
#define HINSI0_TAIL_LEN 0x07 /* in the same byte: how many characters at the end of the word can be left out */
#define HINSI1_FB_JOSI 0x80 /* only if the particle (josi) after the first phrase of B has its bit, below */
/* Also if the second phrase of A is a part of what is attached to the second word of B. */
#define HINSI1_FB_SAME 0x40
#define HINSI1_FB_JOSI_2 0x20 /* the same as HINSI1_FB_JOSI */
#define HINSI1_FB_GA 0x08
#define HINSI1_FB_NO 0x04
#define HINSI1_FB_NI 0x02
#define HINSI1_FB_TO 0x01
#define HINSI2_FB_YA 0x80
#define HINSI2_FB_HA 0x40
#define HINSI2_FB_MO 0x20
#define HINSI2_FB_KA 0x10
#define HINSI2_FB_HE 0x08
#define HINSI2_FB_DE 0x04
#define HINSI2_FB_TE 0x02
#define HINSI2_FB_TA 0x01

/* The byte NUM_04: the characters of the written form, and other marks for the proofreading. */
#define HINSI4_CODE 0x03 /* some are not standard */
#define HINSI4_NOT_JIS 0x01 /* of HINSI4_CODE: they are not in JIS */
#define HINSI4_NOT_SENKOUSI 0x20 /* a pointing word cannot stand for it: CSiji::CatDaikouSiji() */
#define HINSI4_NO_DIC 0x40 /* the analysis made the word: a numeral, a sign, fixed letters */
#define HINSI4_NOT_MEISHI 0x80 /* it is not taken for a noun */
/* The byte NUM_06: */
#define HINSI6_ALONE 0x80 /* the word is good only if it is all the reading, without other words beside it */
#define HINSI6_ALONE_BUNSETU 0x40 /* the same, but it can have attached words: its phrase is all the reading */
/* The byte HINPOS_DIC_DOSHI: */
#define DIC_DOSHI_RANUKI 0x01 /* a verb without its "ra" (ranuki): "tabereru" */
#define DIC_DOSHI_KURE 0x02 /* the verb "kureru", whose imperative is its stem */
#define DIC_DOSHI_FUZO 0x08 /* attached words can follow it, although it is a word that stands alone */
#define DIC_DOSHI_BEFORE_YOGEN 0x10 /* a noun that can stand before a predicate with nothing attached */
#define DIC_DOSHI_AFTER_MEISHI 0x20 /* the word stands only after a noun */
/* With CAnalysis::checkDicDoshi the word is taken only in the last group, KKRHIN_ALL, or, in -tari, with an ending. */
#define DIC_DOSHI_LAST 0x80
#define DIC_DOSHI_LAST_TARI 0x40 /* a word in -tari that also the ending before a predicate (renyou) leaves out */
/*
 * The byte HINPOS_GODAN of a word that is not a verb of five steps: the attached words that not all the words take. In
 * CAnalysis::findHinsiMask, the one that follows: RENSETU_*.
 */
#define GOKAN_FUKUSHI_TO 0x80 /* an adverb: "to", "ni" */
#define GOKAN_FUKUSHI_NI 0x40
#define GOKAN_KEIDO_NO 0x40 /* an adjective in "na": "no" */
#define GOKAN_SAHEN_NOT_DEKI 0x80 /* a noun in "suru": the opposite, it cannot have "deki(ru)" */
#define GOKAN_KEIYOSHI_U 0x80 /* an adjective: "u", "yuu", "ge" */
#define GOKAN_KEIYOSHI_YUU 0x40
#define GOKAN_KEIYOSHI_GE 0x20
/* The byte HINPOS_GODAN2: */
#define GODAN2_MASU 0x08 /* ANLHIN_GODAN_RA2: a verb as "gozaru", that makes "gozaimasu" */

#endif
