/*
 * The numerals (suusi) of the analysis: the forms in which a number can be written, and the tables of its digits.
 */

#ifndef ATOK12ENGINE_SUUSI_H
#define ATOK12ENGINE_SUUSI_H

/* The forms, which take the place of HTBL2::hyokiNo: the number 1234, or a smaller one. */
#define SUUSIFORM_ZEN 0 /* the digits, full-width */
#define SUUSIFORM_HAN 1 /* the digits, half-width; only if the user wants them */
#define SUUSIFORM_KANJI 2 /* one character for each digit */
#define SUUSIFORM_KANJI_KETA 3 /* with the characters of the tens, of the hundreds ... */
#define SUUSIFORM_KANJI_DAIJI 4 /* the same, 1, 2, 3 and 10 with the characters of the contracts (daiji) */
#define SUUSIFORM_COMMA_ZEN 5 /* 1,234 */
#define SUUSIFORM_COMMA_HAN 6
#define SUUSIFORM_MARU 7 /* in a circle, up to 20 */
#define SUUSIFORM_ROMA_UPPER 8 /* Roman numerals, up to 10 */
#define SUUSIFORM_ROMA_LOWER 9
#define SUUSIFORM_KOSU 10

#define SUUJI_KETA_MAX 13 /* digits (keta) of a number */

/*
 * The ways to read a digit or a power of ten: the index of SuujiYomi and of KetaNo. The forms with TU are those before
 * another word, with a small "tu" at the end: "ip-", "rop-", "hap-", "jip-", "hyap-".
 */
enum {
	SUUJI_REI,
	SUUJI_ZERO,
	SUUJI_ITU,
	SUUJI_ITI,
	SUUJI_NI,
	SUUJI_SAN,
	SUUJI_JYUU,
	SUUJI_YON,
	SUUJI_YO,
	SUUJI_GO,
	SUUJI_ROTU,
	SUUJI_ROKU,
	SUUJI_SITI,
	SUUJI_NANA,
	SUUJI_HATU,
	SUUJI_HATI,
	SUUJI_KYUU,
	SUUJI_KU,
	SUUJI_JYUTU,
	SUUJI_SI,
	SUUJI_HYATU,
	SUUJI_HYAKU,
	SUUJI_BYAKU,
	SUUJI_PYAKU,
	SUUJI_SEN,
	SUUJI_ZEN,
	SUUJI_MAN,
	SUUJI_OKU,
	SUUJI_TYOU,
	SUUJI_YOMI_KOSU
};

/* An entry of SuujiYomi: the length of the reading, then its characters. */
#define SUUJI_YOMI_LEN 0
#define SUUJI_YOMI_TOP 1
#define SUUJI_YOMI_SIZE 5

/* The characters of the numerals, in UCS-2. */
extern unsigned short SusiTaniAt[]; /* 10, 100, 1000 */
extern unsigned short SusiTaniA1t[]; /* the same in the contracts (daiji) */
extern unsigned short SusiTaniBt[]; /* 10^4, 10^8, 10^12 */
extern unsigned short SusiKansuji1[]; /* 0 to 9 */
extern unsigned short SusiKansuji2[]; /* 1 to 3 in the contracts */
extern unsigned short SusiIzon1[]; /* 1 to 20 in a circle */
extern unsigned short SusiIzon2[]; /* the Roman numerals from I to X */
extern unsigned short SusiIzon3[]; /* the same in small letters */

extern short KetaNo[SUUJI_YOMI_KOSU]; /* the digit, or the zeros of the power of ten */
extern unsigned char SuujiYomi[SUUJI_YOMI_KOSU][SUUJI_YOMI_SIZE];

#endif
