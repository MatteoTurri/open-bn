/*
 * The characters of a reading (yomi): the half-width kana of JIS X 0201 and, after them, five that it does not have.
 * Then the characters of UCS-2 that the engine looks for: the half-width kana, the full-width ones and some signs.
 */

#ifndef ATOK12ENGINE_KANA_H
#define ATOK12ENGINE_KANA_H

#define KANA_KUTEN 0xA1 /* the full stop */
#define KANA_KAGI_OPEN 0xA2 /* the brackets of a speech */
#define KANA_KAGI_CLOSE 0xA3
#define KANA_TOUTEN 0xA4 /* the comma */
#define KANA_NAKATEN 0xA5 /* the point between two words */
#define KANA_WO 0xA6
#define KANA_SMALL_A 0xA7
#define KANA_SMALL_I 0xA8
#define KANA_SMALL_U 0xA9
#define KANA_SMALL_E 0xAA
#define KANA_SMALL_O 0xAB
#define KANA_SMALL_YA 0xAC
#define KANA_SMALL_YU 0xAD
#define KANA_SMALL_YO 0xAE
#define KANA_SMALL_TU 0xAF
#define KANA_CHOON 0xB0 /* the mark of a long vowel */
#define KANA_A 0xB1
#define KANA_I 0xB2
#define KANA_U 0xB3
#define KANA_E 0xB4
#define KANA_O 0xB5
#define KANA_KA 0xB6
#define KANA_KI 0xB7
#define KANA_KU 0xB8
#define KANA_KE 0xB9
#define KANA_KO 0xBA
#define KANA_SA 0xBB
#define KANA_SI 0xBC
#define KANA_SU 0xBD
#define KANA_SE 0xBE
#define KANA_SO 0xBF
#define KANA_TA 0xC0
#define KANA_TI 0xC1
#define KANA_TU 0xC2
#define KANA_TE 0xC3
#define KANA_TO 0xC4
#define KANA_NA 0xC5
#define KANA_NI 0xC6
#define KANA_NU 0xC7
#define KANA_NE 0xC8
#define KANA_NO 0xC9
#define KANA_HA 0xCA
#define KANA_HI 0xCB
#define KANA_FU 0xCC
#define KANA_HE 0xCD
#define KANA_HO 0xCE
#define KANA_MA 0xCF
#define KANA_MI 0xD0
#define KANA_MU 0xD1
#define KANA_ME 0xD2
#define KANA_MO 0xD3
#define KANA_YA 0xD4
#define KANA_YU 0xD5
#define KANA_YO 0xD6
#define KANA_RA 0xD7
#define KANA_RI 0xD8
#define KANA_RU 0xD9
#define KANA_RE 0xDA
#define KANA_RO 0xDB
#define KANA_WA 0xDC
#define KANA_N 0xDD
#define KANA_DAKUTEN 0xDE /* the mark that voices the kana before it: ka, ga */
#define KANA_HANDAKUTEN 0xDF /* ha, pa */
#define KANA_WI 0xE0
#define KANA_WE 0xE1
#define KANA_SMALL_KA 0xE2
#define KANA_SMALL_KE 0xE3
#define KANA_SMALL_WA 0xE4

/* UCS-2, half-width: the codes of JIS X 0201 in the same order, from UCS_HAN_KUTEN to UCS_HAN_HANDAKUTEN. */
#define UCS_HAN_KUTEN 0xFF61
#define UCS_HAN_KAGI_OPEN 0xFF62
#define UCS_HAN_KAGI_CLOSE 0xFF63
#define UCS_HAN_TOUTEN 0xFF64
#define UCS_HAN_NAKATEN 0xFF65
#define UCS_HAN_WO 0xFF66 /* the first one that is a kana */
#define UCS_HAN_CHOON 0xFF70
#define UCS_HAN_N 0xFF9D
#define UCS_HAN_DAKUTEN 0xFF9E
#define UCS_HAN_HANDAKUTEN 0xFF9F

/* UCS-2, full-width: a character of ASCII, but for the space and for those of the last group below. */
#define UCS_ZEN(c) ((c) + 0xFEE0)

#define UCS_SPACE 0x3000
#define UCS_TOUTEN 0x3001
#define UCS_KUTEN 0x3002
#define UCS_KAGI_OPEN 0x300C
#define UCS_KAGI_CLOSE 0x300D
#define UCS_DAKUTEN 0x309B
#define UCS_HANDAKUTEN 0x309C
#define UCS_NAKATEN 0x30FB
#define UCS_CHOON 0x30FC

/* The hiragana and the katakana have the same order: a voiced kana comes after the plain one. */
#define UCS_HIRA_SMALL_A 0x3041 /* the first one */
#define UCS_HIRA_SMALL_WA 0x308E
#define UCS_HIRA_WI 0x3090
#define UCS_HIRA_WE 0x3091
#define UCS_HIRA_N 0x3093
#define UCS_HIRA_VU 0x3094 /* the last one */
#define UCS_KATA_SMALL_A 0x30A1
#define UCS_KATA_SMALL_WA 0x30EE
#define UCS_KATA_WI 0x30F0
#define UCS_KATA_WE 0x30F1
#define UCS_KATA_VU 0x30F4
/* These have no hiragana here. */
#define UCS_KATA_SMALL_KA 0x30F5
#define UCS_KATA_SMALL_KE 0x30F6
#define UCS_KATA_VO 0x30FA /* "wo" voiced: the last one */

/* The full-width forms of '`' (one of the two), '\'', '"', '*' (one of the two), '~' (one of the two) and '\\'. */
#define UCS_LEFT_QUOTE 0x2018
#define UCS_LEFT_DQUOTE 0x201C /* the open one: the form of '"' is UCS_RIGHT_DQUOTE */
#define UCS_RIGHT_QUOTE 0x2019
#define UCS_RIGHT_DQUOTE 0x201D
#define UCS_KOME 0x203B /* the reference mark (komejirusi) */
#define UCS_OVERLINE 0xFFE3
#define UCS_YEN 0xFFE5

/*
 * bkfk21: where its kana begin, after the symbols, and what ends the symbols. Of the tables after it, only those of
 * utglobalapi.cpp have this end too, after fksdf.
 */
#define BKFK_KANA 82
#define BKFK_END 0xFF

/* A kana or its mark. */
#define IS_KANA(c) (((c) >= KANA_WO && (c) < KANA_WI) || ((c) >= KANA_WI && (c) <= KANA_SMALL_WA))

/* The same, also with the codes after them. */
#define IS_KANA_CODE(c) (((c) >= KANA_WI && (c) <= KANA_SMALL_WA) || (c) >= KANA_WO)

/* The small ones. */
#define IS_SMALL_KANA(c) \
	(((c) >= KANA_SMALL_A && (c) <= KANA_SMALL_TU) || ((c) >= KANA_SMALL_KA && (c) <= KANA_SMALL_WA))

/* What is added to a capital letter to make it small. */
#define SMALL_LETTER ('a' - 'A')

/* A letter. */
#define IS_ALPHA(c) (((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))

/* IS_KANA_CODE(), a digit or a letter. */
#define IS_WORD_CHAR(c) \
	(((c) >= KANA_WI && (c) <= KANA_SMALL_WA) || (c) >= KANA_WO || ((c) >= '0' && (c) <= '9') \
	    || ((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))

/* The comma (touten), also the one that is not Japanese, and the comma or the full stop (kuten). */
#define IS_TOUTEN(c) ((c) == KANA_TOUTEN || (c) == ',')
#define IS_KUTOUTEN(c) ((c) == KANA_KUTEN || (c) == KANA_TOUTEN || (c) == '.' || (c) == ',')

#endif
