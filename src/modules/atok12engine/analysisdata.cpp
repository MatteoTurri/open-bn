/*
 * The tables of the analysis (CAnalysis): the words that can be written in another way (RepTbl), the parts of speech of
 * the words of the user (HinSet, VecSet), and those of the recovery of a reading with typing errors.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "catdata.h"
#include "kana.h"
#include "recchg.h"
#include "rectbl.h"
#include "reptbl.h"

/*
 * RepTbl. In a name the first number is 100 + REPTYPE_*, the second one the entry, and the letter a field of REP_TBL:
 * `a` yomi, `b` wordYomi, `c` hyoki, `d` hin, `e` match, `f` type.
 */

/* ga */
unsigned char r101_01a[] = { KANA_KA, KANA_DAKUTEN, 0 };
unsigned char r101_01b[] = { KANA_KA, KANA_DAKUTEN, 0 };
unsigned short r101_01c[] = { 0x304C, 0 };
unsigned char r101_01d = HIN_MEISHI;
short r101_01e = REPMATCH_BUNSETU;
short r101_01f = REPTYPE_JOSI;

/* ni */
unsigned char r101_02a[] = { KANA_NI, 0 };
unsigned char r101_02b[] = { KANA_NI, 0 };
unsigned short r101_02c[] = { 0x306B, 0 };
unsigned char r101_02d = HIN_MEISHI;
short r101_02e = REPMATCH_BUNSETU;
short r101_02f = REPTYPE_JOSI;

/* he */
unsigned char r101_03a[] = { KANA_HE, 0 };
unsigned char r101_03b[] = { KANA_HE, 0 };
unsigned short r101_03c[] = { 0x3078, 0 };
unsigned char r101_03d = HIN_MEISHI;
short r101_03e = REPMATCH_BUNSETU;
short r101_03f = REPTYPE_JOSI;

/* to */
unsigned char r101_04a[] = { KANA_TO, 0 };
unsigned char r101_04b[] = { KANA_TO, 0 };
unsigned short r101_04c[] = { 0x3068, 0 };
unsigned char r101_04d = HIN_MEISHI;
short r101_04e = REPMATCH_BUNSETU;
short r101_04f = REPTYPE_JOSI;

/* de */
unsigned char r101_05a[] = { KANA_TE, KANA_DAKUTEN, 0 };
unsigned char r101_05b[] = { KANA_TE, KANA_DAKUTEN, 0 };
unsigned short r101_05c[] = { 0x3067, 0 };
unsigned char r101_05d = HIN_MEISHI;
short r101_05e = REPMATCH_BUNSETU;
short r101_05f = REPTYPE_JOSI;

/* yori */
unsigned char r101_06a[] = { KANA_YO, KANA_RI, 0 };
unsigned char r101_06b[] = { KANA_YO, KANA_RI, 0 };
unsigned short r101_06c[] = { 0x3088, 0x308A, 0 };
unsigned char r101_06d = HIN_MEISHI;
short r101_06e = REPMATCH_BUNSETU;
short r101_06f = REPTYPE_JOSI;

/* kara */
unsigned char r101_07a[] = { KANA_KA, KANA_RA, 0 };
unsigned char r101_07b[] = { KANA_KA, KANA_RA, 0 };
unsigned short r101_07c[] = { 0x304B, 0x3089, 0 };
unsigned char r101_07d = HIN_MEISHI;
short r101_07e = REPMATCH_BUNSETU;
short r101_07f = REPTYPE_JOSI;

/* no */
unsigned char r101_08a[] = { KANA_NO, 0 };
unsigned char r101_08b[] = { KANA_NO, 0 };
unsigned short r101_08c[] = { 0x306E, 0 };
unsigned char r101_08d = HIN_MEISHI;
short r101_08e = REPMATCH_BUNSETU;
short r101_08f = REPTYPE_JOSI;

/* ha */
unsigned char r101_09a[] = { KANA_HA, 0 };
unsigned char r101_09b[] = { KANA_HA, 0 };
unsigned short r101_09c[] = { 0x306F, 0 };
unsigned char r101_09d = HIN_MEISHI;
short r101_09e = REPMATCH_BUNSETU;
short r101_09f = REPTYPE_JOSI;

/* mo */
unsigned char r101_10a[] = { KANA_MO, 0 };
unsigned char r101_10b[] = { KANA_MO, 0 };
unsigned short r101_10c[] = { 0x3082, 0 };
unsigned char r101_10d = HIN_MEISHI;
short r101_10e = REPMATCH_BUNSETU;
short r101_10f = REPTYPE_JOSI;

/* kinou (yesterday) */
unsigned char r102_01a[] = { KANA_KI, KANA_NO, KANA_U, 0 };
unsigned char r102_01b[] = { KANA_KI, KANA_NO, KANA_U, 0 };
unsigned short r102_01c[] = { 0x6628, 0x65E5, 0 };
unsigned char r102_01d = HIN_MEISHI;
short r102_01e = REPMATCH_BUNSETU;
short r102_01f = REPTYPE_TIME;

/* sitai (want) */
unsigned char r103_01a[] = { KANA_SI, KANA_TA, KANA_I, 0 };
unsigned char r103_01b[] = { KANA_SI, 0 };
unsigned short r103_01c[] = { 0x3057, 0 };
unsigned char r103_01d = HIN_SAHEN;
short r103_01e = REPMATCH_HEAD;
short r103_01f = REPTYPE_SAHEN;

/* sita (did) */
unsigned char r103_02a[] = { KANA_SI, KANA_TA, 0 };
unsigned char r103_02b[] = { KANA_SI, 0 };
unsigned short r103_02c[] = { 0x3057, 0 };
unsigned char r103_02d = HIN_SAHEN;
short r103_02e = REPMATCH_HEAD;
short r103_02f = REPTYPE_SAHEN;

/* zi (o'clock) */
unsigned char r104_01a[] = { KANA_SI, KANA_DAKUTEN, 0 };
unsigned char r104_01b[] = { KANA_SI, KANA_DAKUTEN, 0 };
unsigned short r104_01c[] = { 0x6642, 0 };
unsigned char r104_01d = HIN_JOSUSHI;
short r104_01e = REPMATCH_WORD;
short r104_01f = REPTYPE_JOSUSI_JI;

/* kai (times) */
unsigned char r105_01a[] = { KANA_KA, KANA_I, 0 };
unsigned char r105_01b[] = { KANA_KA, KANA_I, 0 };
unsigned short r105_01c[] = { 0x56DE, 0 };
unsigned char r105_01d = HIN_JOSUSHI;
short r105_01e = REPMATCH_WORD;
short r105_01f = REPTYPE_KANSUSI_DAI;

/* kan (volume) */
unsigned char r105_02a[] = { KANA_KA, KANA_N, 0 };
unsigned char r105_02b[] = { KANA_KA, KANA_N, 0 };
unsigned short r105_02c[] = { 0x5DFB, 0 };
unsigned char r105_02d = HIN_JOSUSHI;
short r105_02e = REPMATCH_WORD;
short r105_02f = REPTYPE_KANSUSI_DAI;

/* ki (term) */
unsigned char r105_03a[] = { KANA_KI, 0 };
unsigned char r105_03b[] = { KANA_KI, 0 };
unsigned short r105_03c[] = { 0x671F, 0 };
unsigned char r105_03d = HIN_JOSUSHI;
short r105_03e = REPMATCH_WORD;
short r105_03f = REPTYPE_KANSUSI_DAI;

/* gou (number) */
unsigned char r105_04a[] = { KANA_KO, KANA_DAKUTEN, KANA_U, 0 };
unsigned char r105_04b[] = { KANA_KO, KANA_DAKUTEN, KANA_U, 0 };
unsigned short r105_04c[] = { 0x53F7, 0 };
unsigned char r105_04d = HIN_JOSUSHI;
short r105_04e = REPMATCH_WORD;
short r105_04f = REPTYPE_KANSUSI_DAI;

/* syou (chapter) */
unsigned char r105_05a[] = { KANA_SI, KANA_SMALL_YO, KANA_U, 0 };
unsigned char r105_05b[] = { KANA_SI, KANA_SMALL_YO, KANA_U, 0 };
unsigned short r105_05c[] = { 0x7AE0, 0 };
unsigned char r105_05d = HIN_JOSUSHI;
short r105_05e = REPMATCH_WORD;
short r105_05f = REPTYPE_KANSUSI_DAI;

/* zi (order) */
unsigned char r105_06a[] = { KANA_SI, KANA_DAKUTEN, 0 };
unsigned char r105_06b[] = { KANA_SI, KANA_DAKUTEN, 0 };
unsigned short r105_06c[] = { 0x6B21, 0 };
unsigned char r105_06d = HIN_JOSUSHI;
short r105_06e = REPMATCH_WORD;
short r105_06f = REPTYPE_KANSUSI_DAI;

/* zyou (article) */
unsigned char r105_07a[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YO, KANA_U, 0 };
unsigned char r105_07b[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YO, KANA_U, 0 };
unsigned short r105_07c[] = { 0x6761, 0 };
unsigned char r105_07d = HIN_JOSUSHI;
short r105_07e = REPMATCH_WORD;
short r105_07f = REPTYPE_KANSUSI_DAI;

/* sen (game) */
unsigned char r105_08a[] = { KANA_SE, KANA_N, 0 };
unsigned char r105_08b[] = { KANA_SE, KANA_N, 0 };
unsigned short r105_08c[] = { 0x6226, 0 };
unsigned char r105_08d = HIN_JOSUSHI;
short r105_08e = REPMATCH_WORD;
short r105_08f = REPTYPE_KANSUSI_DAI;

/* wa (episode) */
unsigned char r105_09a[] = { KANA_WA, 0 };
unsigned char r105_09b[] = { KANA_WA, 0 };
unsigned short r105_09c[] = { 0x8A71, 0 };
unsigned char r105_09d = HIN_JOSUSHI;
short r105_09e = REPMATCH_WORD;
short r105_09f = REPTYPE_KANSUSI_DAI;

/* zitai (itself) */
unsigned char r106_01a[] = { KANA_SI, KANA_DAKUTEN, KANA_TA, KANA_I, 0 };
unsigned char r106_01b[] = { KANA_SI, KANA_DAKUTEN, KANA_TA, KANA_I, 0 };
unsigned short r106_01c[] = { 0x81EA, 0x4F53, 0 };
unsigned char r106_01d = HIN_SETSUBIGO;
short r106_01e = REPMATCH_WORD;
short r106_01f = REPTYPE_JITAI;

/* tabi (in kana) */
unsigned char r107_01a[] = { KANA_TA, KANA_HI, KANA_DAKUTEN, 0 };
unsigned char r107_01b[] = { KANA_TA, KANA_HI, KANA_DAKUTEN, 0 };
unsigned short r107_01c[] = { 0x305F, 0x3073, 0 };
unsigned char r107_01d = HIN_MEISHI;
short r107_01e = REPMATCH_WORD;
short r107_01f = REPTYPE_TABI;

/* tabi (every time) */
unsigned char r107_02a[] = { KANA_TA, KANA_HI, KANA_DAKUTEN, 0 };
unsigned char r107_02b[] = { KANA_TA, KANA_HI, KANA_DAKUTEN, 0 };
unsigned short r107_02c[] = { 0x5EA6, 0 };
unsigned char r107_02d = HIN_MEISHI;
short r107_02e = REPMATCH_WORD;
short r107_02f = REPTYPE_TABI;

/* sai (occasion) */
unsigned char r108_01a[] = { KANA_SA, KANA_I, 0 };
unsigned char r108_01b[] = { KANA_SA, KANA_I, 0 };
unsigned short r108_01c[] = { 0x969B, 0 };
unsigned char r108_01d = HIN_MEISHI;
short r108_01e = REPMATCH_WORD;
short r108_01f = REPTYPE_SAI;

/* hou (direction) */
unsigned char r109_01a[] = { KANA_HO, KANA_U, 0 };
unsigned char r109_01b[] = { KANA_HO, KANA_U, 0 };
unsigned short r109_01c[] = { 0x65B9, 0 };
unsigned char r109_01d = HIN_MEISHI;
short r109_01e = REPMATCH_WORD;
short r109_01f = REPTYPE_HOU;

/* omoi (thought) */
unsigned char r110_01a[] = { KANA_O, KANA_MO, KANA_I, 0 };
unsigned char r110_01b[] = { KANA_O, KANA_MO, KANA_I, 0 };
unsigned short r110_01c[] = { 0x601D, 0x3044, 0 };
unsigned char r110_01d = HIN_SETSUBIGO;
short r110_01e = REPMATCH_HEAD;
short r110_01f = REPTYPE_OMOI;

/* sei(ka) (because of) */
unsigned char r111_01a[] = { KANA_SE, KANA_I, KANA_KA, 0 };
unsigned char r111_01b[] = { KANA_SE, KANA_I, 0 };
unsigned short r111_01c[] = { 0x305B, 0x3044, 0 };
unsigned char r111_01d = HIN_MEISHI;
short r111_01e = REPMATCH_HEAD;
short r111_01f = REPTYPE_SEI;

/* kinou (function) */
unsigned char r112_01a[] = { KANA_KI, KANA_NO, KANA_U, 0 };
unsigned char r112_01b[] = { KANA_KI, KANA_NO, KANA_U, 0 };
unsigned short r112_01c[] = { 0x6A5F, 0x80FD, 0 };
unsigned char r112_01d = HIN_SETSUBIGO;
short r112_01e = REPMATCH_WORD;
short r112_01f = REPTYPE_KINOU;

/* kono (this) */
unsigned char r113_01a[] = { KANA_KO, KANA_NO, 0 };
unsigned char r113_01b[] = { KANA_KO, KANA_NO, 0 };
unsigned short r113_01c[] = { 0x3053, 0x306E, 0 };
unsigned char r113_01d = HIN_RENTAISHI;
short r113_01e = REPMATCH_BUNSETU;
short r113_01f = REPTYPE_KONO_ETC;

/* sono (that) */
unsigned char r113_02a[] = { KANA_SO, KANA_NO, 0 };
unsigned char r113_02b[] = { KANA_SO, KANA_NO, 0 };
unsigned short r113_02c[] = { 0x305D, 0x306E, 0 };
unsigned char r113_02d = HIN_RENTAISHI;
short r113_02e = REPMATCH_BUNSETU;
short r113_02f = REPTYPE_KONO_ETC;

/* dono (which) */
unsigned char r113_03a[] = { KANA_TO, KANA_DAKUTEN, KANA_NO, 0 };
unsigned char r113_03b[] = { KANA_TO, KANA_DAKUTEN, KANA_NO, 0 };
unsigned short r113_03c[] = { 0x3069, 0x306E, 0 };
unsigned char r113_03d = HIN_RENTAISHI;
short r113_03e = REPMATCH_BUNSETU;
short r113_03f = REPTYPE_KONO_ETC;

/* the end */
unsigned char r_end_a[] = { 0 };
unsigned char r_end_b[] = { 0 };
unsigned short r_end_c[] = { 0 };
unsigned char r_end_d = 0;
short r_end_e = 0;
short r_end_f = 0;

REP_TBL RepTbl[REPTBL_KOSU + 1] = {
	{ r101_01a, r101_01b, r101_01c, r101_01d, r101_01e, r101_01f },
	{ r101_02a, r101_02b, r101_02c, r101_02d, r101_02e, r101_02f },
	{ r101_03a, r101_03b, r101_03c, r101_03d, r101_03e, r101_03f },
	{ r101_04a, r101_04b, r101_04c, r101_04d, r101_04e, r101_04f },
	{ r101_05a, r101_05b, r101_05c, r101_05d, r101_05e, r101_05f },
	{ r101_06a, r101_06b, r101_06c, r101_06d, r101_06e, r101_06f },
	{ r101_07a, r101_07b, r101_07c, r101_07d, r101_07e, r101_07f },
	{ r101_08a, r101_08b, r101_08c, r101_08d, r101_08e, r101_08f },
	{ r101_09a, r101_09b, r101_09c, r101_09d, r101_09e, r101_09f },
	{ r101_10a, r101_10b, r101_10c, r101_10d, r101_10e, r101_10f },
	{ r102_01a, r102_01b, r102_01c, r102_01d, r102_01e, r102_01f },
	{ r103_01a, r103_01b, r103_01c, r103_01d, r103_01e, r103_01f },
	{ r103_02a, r103_02b, r103_02c, r103_02d, r103_02e, r103_02f },
	{ r104_01a, r104_01b, r104_01c, r104_01d, r104_01e, r104_01f },
	{ r105_01a, r105_01b, r105_01c, r105_01d, r105_01e, r105_01f },
	{ r105_02a, r105_02b, r105_02c, r105_02d, r105_02e, r105_02f },
	{ r105_03a, r105_03b, r105_03c, r105_03d, r105_03e, r105_03f },
	{ r105_04a, r105_04b, r105_04c, r105_04d, r105_04e, r105_04f },
	{ r105_05a, r105_05b, r105_05c, r105_05d, r105_05e, r105_05f },
	{ r105_06a, r105_06b, r105_06c, r105_06d, r105_06e, r105_06f },
	{ r105_07a, r105_07b, r105_07c, r105_07d, r105_07e, r105_07f },
	{ r105_08a, r105_08b, r105_08c, r105_08d, r105_08e, r105_08f },
	{ r105_09a, r105_09b, r105_09c, r105_09d, r105_09e, r105_09f },
	{ r106_01a, r106_01b, r106_01c, r106_01d, r106_01e, r106_01f },
	{ r107_01a, r107_01b, r107_01c, r107_01d, r107_01e, r107_01f },
	{ r107_02a, r107_02b, r107_02c, r107_02d, r107_02e, r107_02f },
	{ r108_01a, r108_01b, r108_01c, r108_01d, r108_01e, r108_01f },
	{ r109_01a, r109_01b, r109_01c, r109_01d, r109_01e, r109_01f },
	{ r110_01a, r110_01b, r110_01c, r110_01d, r110_01e, r110_01f },
	{ r111_01a, r111_01b, r111_01c, r111_01d, r111_01e, r111_01f },
	{ r112_01a, r112_01b, r112_01c, r112_01d, r112_01e, r112_01f },
	{ r113_01a, r113_01b, r113_01c, r113_01d, r113_01e, r113_01f },
	{ r113_02a, r113_02b, r113_02c, r113_02d, r113_02e, r113_02f },
	{ r113_03a, r113_03b, r113_03c, r113_03d, r113_03e, r113_03f },
	{ r_end_a, r_end_b, r_end_c, r_end_d, r_end_e, r_end_f },
};

unsigned short down_hyoki_au[] = { 0x4F1A, 0 }; /* au */
unsigned short down_hyoki_end[] = { 0 };
unsigned short *CatDownHyoki[2] = { down_hyoki_au, down_hyoki_end };

unsigned char HinSet[41][4] = {
	{ 0, ANLHIN_MEISHI, 0, 0 }, /* HIN_MEISHI */
	{ ANLHIN_KOYU_SEI, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_SEI */
	{ ANLHIN_KOYU_MEI, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_MEI */
	{ ANLHIN_KOYU_HOKA, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_HOKA */
	{ ANLHIN_KOYU_CHIMEI, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_CHIMEI */
	{ ANLHIN_KOYU_SOSHIKI, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_SOSHIKI */
	{ ANLHIN_KOYU_SHOHIN, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_SHOHIN */
	{ ANLHIN_KOYU_IPPAN, ANLHIN_MEISHI, 0, 0 }, /* HIN_KOYU_IPPAN */
	{ 0, ANLHIN_MEISHI_SAHEN, 0, ANLHIN_SAHEN }, /* HIN_MEISHI_SAHEN */
	{ 0, ANLHIN_MEISHI, 0, ANLHIN_ZAHEN }, /* HIN_MEISHI_ZAHEN */
	/* NOTE: bug: must be ANLHIN_KEIDO in the column before, not an adjective; the same below */
	{ 0, ANLHIN_MEISHI, 0, ANLHIN_KEIYOSHI }, /* HIN_MEISHI_KEIDO */
	/* NOTE: bug: must be ANLHIN_MEISHI_SAHEN, not ANLHIN_MEISHI, too */
	{ 0, ANLHIN_MEISHI, 0, ANLHIN_SAHEN | ANLHIN_KEIYOSHI }, /* HIN_MEISHI_SAHEN_KEIDO */
	{ 0, ANLHIN_SUSHI, 0, 0 }, /* HIN_SUSHI */
	{ 0, 0, ANLHIN_FUKUSHI, 0 }, /* HIN_FUKUSHI */
	{ 0, 0, ANLHIN_RENTAISHI, 0 }, /* HIN_RENTAISHI */
	{ 0, 0, ANLHIN_SETSUZOKUSHI, 0 }, /* HIN_SETSUZOKUSHI */
	{ 0, 0, ANLHIN_KANDOSHI, 0 }, /* HIN_KANDOSHI */
	{ 0, 0, ANLHIN_KANDOSHI, 0 }, /* HIN_DOKURITSUGO */
	{ 0, ANLHIN_SETTOGO, 0, 0 }, /* HIN_SETTOGO */
	{ 0, ANLHIN_KANSUSHI, 0, 0 }, /* HIN_KANSUSHI */
	{ 0, ANLHIN_SETSUBIGO, 0, 0 }, /* HIN_SETSUBIGO */
	{ 0, ANLHIN_JOSUSHI, 0, 0 }, /* HIN_JOSUSHI */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_KA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_GA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_SA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_TA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_NA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_BA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_MA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_RA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_WA5 */
	{ 0, 0, 0, ANLHIN_GODAN }, /* HIN_HA4 */
	{ 0, 0, 0, ANLHIN_ICHIDAN }, /* HIN_ICHIDAN */
	{ 0, 0, 0, ANLHIN_KAHEN }, /* HIN_KAHEN */
	{ 0, 0, 0, ANLHIN_SAHEN | ANLHIN_SAHEN2 }, /* HIN_SAHEN */
	{ 0, 0, 0, ANLHIN_ZAHEN }, /* HIN_ZAHEN */
	{ 0, 0, 0, ANLHIN_KEIYOSHI }, /* HIN_KEIYOSHI */
	{ 0, 0, 0, ANLHIN_KEIYOSHI_U }, /* HIN_KEIYOSHI_U */
	{ 0, 0, ANLHIN_KEIDO, 0 }, /* HIN_KEIYODOSHI */
	{ 0, 0, ANLHIN_KEIDO_TARI, 0 }, /* HIN_KEIDO_TARI */
	{ 0, 0, ANLHIN_TANKANJI, 0 }, /* HIN_TANKANJI */
};
unsigned char VecSet[10][2] = {
	{ ANLHIN_GODAN_KA, ANLHIN_GODAN_KA2 }, /* HIN_KA5 */
	{ ANLHIN_GODAN_GA, 0 }, /* HIN_GA5 */
	{ ANLHIN_GODAN_SA, 0 }, /* HIN_SA5 */
	{ ANLHIN_GODAN_TA, 0 }, /* HIN_TA5 */
	{ ANLHIN_GODAN_NA, 0 }, /* HIN_NA5 */
	{ ANLHIN_GODAN_BA, 0 }, /* HIN_BA5 */
	{ ANLHIN_GODAN_MA, 0 }, /* HIN_MA5 */
	{ 0, ANLHIN_GODAN_RA | ANLHIN_GODAN_RA2 }, /* HIN_RA5 */
	{ ANLHIN_GODAN_WA, 0 }, /* HIN_WA5 */
	{ 0, ANLHIN_GODAN_HA }, /* HIN_HA4 */
};

unsigned char chg1000[] = { KANA_N, KANA_N, KANA_NA, 0 };
unsigned char chg1001[] = { KANA_N, KANA_NA, 0 };
unsigned char chg1002[] = "nnna";
unsigned char chg1003[] = { KANA_N, KANA_N, KANA_NI, 0 };
unsigned char chg1004[] = { KANA_N, KANA_NI, 0 };
unsigned char chg1005[] = "nnni";
unsigned char chg1006[] = { KANA_N, KANA_N, KANA_NO, 0 };
unsigned char chg1007[] = { KANA_N, KANA_NO, 0 };
unsigned char chg1008[] = "nnno";
unsigned char chg1009[] = { KANA_N, KANA_N, KANA_A, 0 };
unsigned char chg1010[] = { KANA_N, KANA_NA, 0 };
unsigned char chg1011[] = "nnna";
unsigned char chg1012[] = { KANA_N, KANA_N, KANA_I, 0 };
unsigned char chg1013[] = { KANA_N, KANA_NI, 0 };
unsigned char chg1014[] = "nnni";
unsigned char chg1015[] = { KANA_N, KANA_N, KANA_O, 0 };
unsigned char chg1016[] = { KANA_N, KANA_NO, 0 };
unsigned char chg1017[] = "nnno";
unsigned char chg1018[] = { KANA_N, KANA_A, 0 };
unsigned char chg1019[] = { KANA_N, KANA_NA, 0 };
unsigned char chg1020[] = "nnna";
unsigned char chg1021[] = { KANA_N, KANA_I, 0 };
unsigned char chg1022[] = { KANA_N, KANA_NI, 0 };
unsigned char chg1023[] = "nnni";
unsigned char chg1024[] = { KANA_N, KANA_O, 0 };
unsigned char chg1025[] = { KANA_N, KANA_NO, 0 };
unsigned char chg1026[] = "nnno";
unsigned char chg1027[] = { KANA_N, KANA_NI, KANA_SMALL_YA, 0 };
unsigned char chg1028[] = { KANA_N, KANA_YA, 0 };
unsigned char chg1029[] = "nnya";
unsigned char chg1030[] = { KANA_N, KANA_NI, KANA_SMALL_YO, 0 };
unsigned char chg1031[] = { KANA_N, KANA_YO, 0 };
unsigned char chg1032[] = "nnyo";
unsigned char chg1033[] = { KANA_NI, KANA_SMALL_YA, 0 };
unsigned char chg1034[] = { KANA_N, KANA_YA, 0 };
unsigned char chg1035[] = "nnya";
unsigned char chg1036[] = { KANA_NI, KANA_SMALL_YO, 0 };
unsigned char chg1037[] = { KANA_N, KANA_YO, 0 };
unsigned char chg1038[] = "nnyo";
unsigned char chg1039[] = { 0 };
unsigned char chg1040[] = { 0 };
unsigned char chg1041[] = { 0 };
CHG_TBL ChgTbl[] = {
	{ chg1000, chg1001, chg1002 },
	{ chg1003, chg1004, chg1005 },
	{ chg1006, chg1007, chg1008 },
	{ chg1009, chg1010, chg1011 },
	{ chg1012, chg1013, chg1014 },
	{ chg1015, chg1016, chg1017 },
	{ chg1018, chg1019, chg1020 },
	{ chg1021, chg1022, chg1023 },
	{ chg1024, chg1025, chg1026 },
	{ chg1027, chg1028, chg1029 },
	{ chg1030, chg1031, chg1032 },
	{ chg1033, chg1034, chg1035 },
	{ chg1036, chg1037, chg1038 },
	{ chg1039, chg1040, chg1041 },
};

unsigned char cut1000[] = { KANA_KI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1001[] = { KANA_SI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1002[] = { KANA_TI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1003[] = { KANA_NI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1004[] = { KANA_RI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1005[] = { KANA_KI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1006[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1007[] = { KANA_KU, KANA_U, KANA_U, 0 };
unsigned char cut1008[] = { KANA_SU, KANA_U, KANA_U, 0 };
unsigned char cut1009[] = { KANA_TU, KANA_U, KANA_U, 0 };
unsigned char cut1010[] = { KANA_NU, KANA_U, KANA_U, 0 };
unsigned char cut1011[] = { KANA_FU, KANA_U, KANA_U, 0 };
unsigned char cut1012[] = { KANA_YU, KANA_U, KANA_U, 0 };
unsigned char cut1013[] = { KANA_KO, KANA_O, KANA_O, 0 };
unsigned char cut1014[] = { KANA_TO, KANA_O, KANA_O, 0 };
unsigned char cut1015[] = { KANA_HO, KANA_O, KANA_O, 0 };
unsigned char cut1016[] = { KANA_KI, KANA_I, KANA_I, 0 };
unsigned char cut1017[] = { KANA_SI, KANA_I, KANA_I, 0 };
unsigned char cut1018[] = { KANA_TI, KANA_I, KANA_I, 0 };
unsigned char cut1019[] = { KANA_NI, KANA_I, KANA_I, 0 };
unsigned char cut1020[] = { KANA_HI, KANA_I, KANA_I, 0 };
unsigned char cut1021[] = { KANA_MI, KANA_I, KANA_I, 0 };
unsigned char cut1022[] = { KANA_SI, KANA_DAKUTEN, KANA_I, KANA_I, 0 };
unsigned char cut1023[] = { KANA_I, KANA_I, KANA_I, 0 };
unsigned char cut1024[] = { KANA_U, KANA_U, KANA_U, 0 };
unsigned char cut1025[] = { KANA_O, KANA_O, KANA_O, 0 };
unsigned char cut1026[] = { KANA_SMALL_TU, KANA_SMALL_TU, 0 };
unsigned char cut1027[] = { KANA_N, KANA_N, 0 };
unsigned char cut1028[] = { KANA_KA, KANA_A, KANA_A, 0 };
unsigned char cut1029[] = { KANA_KU, KANA_DAKUTEN, KANA_U, KANA_U, 0 };
unsigned char cut1030[] = { KANA_SI, KANA_SMALL_YU, KANA_KI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1031[] = { KANA_SI, KANA_SMALL_YU, KANA_TI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1032[] = { KANA_SI, KANA_SMALL_YU, KANA_RI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1033[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_KI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1034[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_TI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1035[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_NI, KANA_SMALL_YU, KANA_U, KANA_U, 0 };
unsigned char cut1036[] = { 0 };
unsigned char *CutTbl[] = {
	cut1000,
	cut1001,
	cut1002,
	cut1003,
	cut1004,
	cut1005,
	cut1006,
	cut1007,
	cut1008,
	cut1009,
	cut1010,
	cut1011,
	cut1012,
	cut1013,
	cut1014,
	cut1015,
	cut1016,
	cut1017,
	cut1018,
	cut1019,
	cut1020,
	cut1021,
	cut1022,
	cut1023,
	cut1024,
	cut1025,
	cut1026,
	cut1027,
	cut1028,
	cut1029,
	cut1030,
	cut1031,
	cut1032,
	cut1033,
	cut1034,
	cut1035,
	cut1036,
};

unsigned char add1000[] = { KANA_SI, KANA_SMALL_YU, KANA_KI, KANA_SMALL_YU, 0 };
unsigned char add1001[] = { KANA_SI, KANA_SMALL_YU, KANA_TI, KANA_SMALL_YU, 0 };
unsigned char add1002[] = { KANA_SI, KANA_SMALL_YU, KANA_RI, KANA_SMALL_YU, 0 };
unsigned char add1003[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_KI, KANA_SMALL_YU, 0 };
unsigned char add1004[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_TI, KANA_SMALL_YU, 0 };
unsigned char add1005[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_NI, KANA_SMALL_YU, 0 };
unsigned char add1006[] = { KANA_KI, KANA_SMALL_YU, 0 };
unsigned char add1007[] = { KANA_SI, KANA_SMALL_YU, 0 };
unsigned char add1008[] = { KANA_TI, KANA_SMALL_YU, 0 };
unsigned char add1009[] = { KANA_NI, KANA_SMALL_YU, 0 };
unsigned char add1010[] = { KANA_RI, KANA_SMALL_YU, 0 };
unsigned char add1011[] = { KANA_KI, KANA_DAKUTEN, KANA_SMALL_YU, 0 };
unsigned char add1012[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, 0 };
unsigned char add1013[] = { 0 };
unsigned char *AddTbl[] = {
	add1000,
	add1001,
	add1002,
	add1003,
	add1004,
	add1005,
	add1006,
	add1007,
	add1008,
	add1009,
	add1010,
	add1011,
	add1012,
	add1013,
};

unsigned char add_plus_1000[] = { KANA_SI, KANA_SMALL_YU, KANA_SI, KANA_FU, 0 }; /* syusifu */
unsigned char add_plus_1001[] = { KANA_SI, KANA_SMALL_YU, KANA_TO, KANA_ME, 0 }; /* syutome */
unsigned char add_plus_1002[] = { KANA_SI, KANA_SMALL_YU, KANA_FU, KANA_KU, 0 }; /* syufuku */
unsigned char add_plus_1003[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_SO, KANA_KU, 0 }; /* zyusoku */
unsigned char add_plus_1004[] = { KANA_SI, KANA_SMALL_YU, KANA_I, KANA_TU, 0 }; /* syuitu */
unsigned char add_plus_1005[] = { KANA_SI, KANA_SMALL_YU, KANA_RI, KANA_HI, 0 }; /* syurihi */
unsigned char add_plus_1006[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, KANA_YO, KANA_U, KANA_NA, 0 }; /* zyuyouna */
unsigned char add_plus_1007[] = { KANA_SI, KANA_SMALL_YU, KANA_SO, KANA_KU, KANA_SI, 0 }; /* syusokusi */
unsigned char add_plus_1008[] = { KANA_SI, KANA_SMALL_YU, KANA_SE, KANA_I, KANA_SI, 0 }; /* syuseisi */
unsigned char add_plus_1009[] = { 0 };
unsigned char *AddPlus[] = {
	add_plus_1000,
	add_plus_1001,
	add_plus_1002,
	add_plus_1003,
	add_plus_1004,
	add_plus_1005,
	add_plus_1006,
	add_plus_1007,
	add_plus_1008,
	add_plus_1009,
};

unsigned char chg_ni_1000[] = { KANA_I, KANA_SI, KANA_DAKUTEN, KANA_SMALL_YO, KANA_U, 0 }; /* izyou */
unsigned char chg_ni_1001[] = { KANA_I, KANA_KO, KANA_U, 0 }; /* ikou */
unsigned char chg_ni_1002[] = { KANA_I, KANA_KA, KANA_DAKUTEN, KANA_I, 0 }; /* igai */
unsigned char chg_ni_1003[] = { KANA_I, KANA_NA, KANA_I, 0 }; /* inai */
unsigned char chg_ni_1004[] = { KANA_I, KANA_RA, KANA_I, 0 }; /* irai */
unsigned char chg_ni_1005[] = { KANA_I, KANA_SI, KANA_DAKUTEN, KANA_HO, KANA_U, 0 }; /* izihou */
unsigned char chg_ni_1006[] = { KANA_I, KANA_SI, KANA_DAKUTEN, KANA_KO, KANA_DAKUTEN, 0 }; /* izigo */
unsigned char chg_ni_1007[] = { KANA_I, KANA_TO, KANA_DAKUTEN, KANA_U, KANA_TA, KANA_I, 0 }; /* idoutai */
unsigned char chg_ni_1008[] = { KANA_I, KANA_TO, KANA_DAKUTEN, KANA_U, KANA_HI, KANA_SMALL_YO, KANA_U,
	0 }; /* idouhyou */
unsigned char *OutChgNI[] = {
	chg_ni_1000,
	chg_ni_1001,
	chg_ni_1002,
	chg_ni_1003,
	chg_ni_1004,
	chg_ni_1005,
	chg_ni_1006,
	chg_ni_1007,
	chg_ni_1008,
	0,
};

unsigned char setuzoku1000[] = { KANA_MA, KANA_TA, KANA_HA, 0 }; /* mataha */
unsigned char setuzoku1001[] = { KANA_O, KANA_YO, KANA_HI, KANA_DAKUTEN, 0 }; /* oyobi */
unsigned char setuzoku1002[] = { KANA_MO, KANA_SI, KANA_KU, KANA_HA, 0 }; /* mosikuha */
unsigned char setuzoku1003[] = { 0 };
unsigned char *OutSetuzoku[] = {
	setuzoku1000,
	setuzoku1001,
	setuzoku1002,
	setuzoku1003,
};

unsigned char jump_yomi1000[] = { KANA_KI, KANA_SMALL_YO, 0 };
unsigned char jump_yomi1001[] = { KANA_SI, KANA_SMALL_YA, 0 };
unsigned char jump_yomi1002[] = { KANA_SI, KANA_SMALL_YU, 0 };
unsigned char jump_yomi1003[] = { KANA_SI, KANA_SMALL_YO, 0 };
unsigned char jump_yomi1004[] = { KANA_TI, KANA_SMALL_YA, 0 };
unsigned char jump_yomi1005[] = { KANA_TI, KANA_SMALL_YO, 0 };
unsigned char jump_yomi1006[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YA, 0 };
unsigned char jump_yomi1007[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YU, 0 };
unsigned char jump_yomi1008[] = { KANA_SI, KANA_DAKUTEN, KANA_SMALL_YO, 0 };
unsigned char jump_yomi1009[] = { 0 };
unsigned char *InJumpYomi[] = {
	jump_yomi1000,
	jump_yomi1001,
	jump_yomi1002,
	jump_yomi1003,
	jump_yomi1004,
	jump_yomi1005,
	jump_yomi1006,
	jump_yomi1007,
	jump_yomi1008,
	jump_yomi1009,
};

const unsigned short settogo_o[] = { 0x304A, 0 };
const unsigned short settogo_o_kanji[] = { 0x5FA1, 0 };
const unsigned short settogo_end[] = { 0 };
const unsigned short *InSettogoHyo[] = { settogo_o, settogo_o_kanji, settogo_end };

unsigned char OutKigo[] = { '?', '+', KANA_NAKATEN, '/', KANA_KAGI_OPEN, KANA_KAGI_CLOSE, '[', ']', '{', '}', '(', ')',
	0 };
