/*
 * The tables of the numerals (suusi): their characters, in UCS-2, and their readings.
 */

#include "consthin.h"
#include "kana.h"
#include "suusi.h"

/* Ten, a hundred, a thousand; the same in the contracts (daiji); ten thousand, 10^8 and 10^12. */
unsigned short SusiTaniAt[] = { 0x5341, 0x767E, 0x5343 };
unsigned short SusiTaniA1t[] = { 0x62FE, 0x767E, 0x5343 };
unsigned short SusiTaniBt[] = { 0x4E07, 0x5104, 0x5146 };

/* The digits from 0, and those from 1 to 3 in the contracts. */
unsigned short SusiKansuji1[] = {
	0x3007,
	0x4E00,
	0x4E8C,
	0x4E09,
	0x56DB,
	0x4E94,
	0x516D,
	0x4E03,
	0x516B,
	0x4E5D,
};
unsigned short SusiKansuji2[] = { 0x58F1, 0x5F10, 0x53C2 };

/* In a circle, from 1 to 20; the Roman numerals from 1 to 10, in capital and in small letters. */
unsigned short SusiIzon1[] = {
	0x2460,
	0x2461,
	0x2462,
	0x2463,
	0x2464,
	0x2465,
	0x2466,
	0x2467,
	0x2468,
	0x2469,
	0x246A,
	0x246B,
	0x246C,
	0x246D,
	0x246E,
	0x246F,
	0x2470,
	0x2471,
	0x2472,
	0x2473,
};
unsigned short SusiIzon2[] = {
	0x2160,
	0x2161,
	0x2162,
	0x2163,
	0x2164,
	0x2165,
	0x2166,
	0x2167,
	0x2168,
	0x2169,
};
unsigned short SusiIzon3[] = {
	0x2170,
	0x2171,
	0x2172,
	0x2173,
	0x2174,
	0x2175,
	0x2176,
	0x2177,
	0x2178,
	0x2179,
};

/* By SUUJI_*: the digit, or the zeros of the power of ten; the length of the reading, then its characters. */
short KetaNo[SUUJI_YOMI_KOSU] = {
	0,
	0,
	1,
	1,
	2,
	3,
	1,
	4,
	4,
	5,
	6,
	6,
	7,
	7,
	8,
	8,
	9,
	9,
	1,
	4,
	2,
	2,
	2,
	2,
	3,
	3,
	4,
	8,
	12,
};
unsigned char SuujiYomi[SUUJI_YOMI_KOSU][SUUJI_YOMI_SIZE] = {
	{ 2, KANA_RE, KANA_I },
	{ 3, KANA_SE, KANA_DAKUTEN, KANA_RO },
	{ 2, KANA_I, KANA_SMALL_TU },
	{ 2, KANA_I, KANA_TI },
	{ 1, KANA_NI },
	{ 2, KANA_SA, KANA_N },
	{ 4, KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_U },
	{ 2, KANA_YO, KANA_N },
	{ 1, KANA_YO },
	{ 2, KANA_KO, KANA_DAKUTEN },
	{ 2, KANA_RO, KANA_SMALL_TU },
	{ 2, KANA_RO, KANA_KU },
	{ 2, KANA_SI, KANA_TI },
	{ 2, KANA_NA, KANA_NA },
	{ 2, KANA_HA, KANA_SMALL_TU },
	{ 2, KANA_HA, KANA_TI },
	{ 3, KANA_KI, KANA_SMALL_YU, KANA_U },
	{ 1, KANA_KU },
	{ 4, KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_SMALL_TU },
	{ 1, KANA_SI },
	{ 3, KANA_HI, KANA_SMALL_YA, KANA_SMALL_TU },
	{ 3, KANA_HI, KANA_SMALL_YA, KANA_KU },
	{ 4, KANA_HI, KANA_DAKUTEN, KANA_SMALL_YA, KANA_KU },
	{ 4, KANA_HI, KANA_HANDAKUTEN, KANA_SMALL_YA, KANA_KU },
	{ 2, KANA_SE, KANA_N },
	{ 3, KANA_SE, KANA_DAKUTEN, KANA_N },
	{ 2, KANA_MA, KANA_N },
	{ 2, KANA_O, KANA_KU },
	{ 3, KANA_TI, KANA_SMALL_YO, KANA_U },
};
