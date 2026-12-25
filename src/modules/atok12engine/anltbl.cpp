/*
 * Tables of the analysis: the groups of parts of speech, the prefixes of the numerals, the attached words (fuzokugo)
 * that are an exception and the characters that say where a phrase can end.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "hinsianl.h"
#include "kana.h"

unsigned char HinTbl[HINTBL_KOSU][HINTBL_SIZE] = {
	{ 0, 0, 0, 0, HINSI4_NO_DIC, 0, 0, 0, 0, 0, ANLHIN_MEISHI_SAHEN, 0, ANLHIN_SAHEN }, /* HINTBL_FIXED */
	{ 0, 0, 0, 0, HINSI4_NO_DIC, 0, 0, 0, 0, 0, ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI, 0, 0 }, /* HINTBL_KAKKO */
	{ 0, 0, 0, 0, HINSI4_NO_DIC, 0, 0, 0, 0, 0, 0, ANLHIN_TANKANJI, 0 }, /* HINTBL_KIGOU */
	{ 0, 0, 0, 0, HINSI4_NO_DIC, 0, 0, 0, 0, 0, ANLHIN_SUSHI, 0, 0 }, /* HINTBL_DIGIT */
};

#define FUKUSHI_ETC \
	(ANLHIN_FUKUSHI | ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_KEIDO_TARI)

unsigned char KkrHin[KKRHIN_KOSU][HINTBL_SIZE] = {
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, FUKUSHI_ETC, 0 }, /* KKRHIN_FUKUSHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, FUKUSHI_ETC, ANLHIN_KEIYOSHI }, /* KKRHIN_FUKUSHI_KEIYOSHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SETTOGO | ANLHIN_KANSUSHI, FUKUSHI_ETC,
	    ANLHIN_KEIYOSHI }, /* KKRHIN_FUKUSHI_SETTOGO */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_KOYU_MASK, ANLHIN_MEISHI_FUTSU | ANLHIN_SUSHI, 0, 0 }, /* KKRHIN_MEISHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI, 0, 0 }, /* KKRHIN_SETSUBIGO */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_KEIDO, ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U }, /* KKRHIN_KEIYOSHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_DOSHI }, /* KKRHIN_DOSHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_FUKUSHI, 0 }, /* KKRHIN_FUKUSHI_ONLY */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2 }, /* KKRHIN_SAHEN */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_GODAN | ANLHIN_ICHIDAN | ANLHIN_KAHEN }, /* KKRHIN_NOT_SAHEN */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_KOYU_MASK, ANLHIN_MEISHI_FUTSU, 0, 0 }, /* KKRHIN_MEISHI_ONLY */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SUSHI, 0, 0 }, /* KKRHIN_SUSHI */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_KOYU_MASK, 0xFF, 0xFF, 0xFF }, /* KKRHIN_ALL */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SETTOGO | ANLHIN_KANSUSHI, 0, 0 }, /* KKRHIN_SETTOGO */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI, 0, 0 }, /* KKRHIN_OTHER */
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ANLHIN_TANKANJI, 0 }, /* KKRHIN_TANKANJI */
};

unsigned char XKkr[XKKR_KOSU][XKKR_SIZE] = {
	{ KKRHIN_FUKUSHI_SETTOGO, KKRHIN_MEISHI, KKRHIN_SETSUBIGO, KKRHIN_KEIYOSHI, KKRHIN_DOSHI, KKRHIN_SETTOGO,
	    KKRHIN_OTHER, KKRHIN_TANKANJI, KKRHIN_ALL, KKRHIN_TANKANJI }, /* KINSHI_NONE */
	{ KKRHIN_FUKUSHI_ONLY, KKRHIN_KEIYOSHI, KKRHIN_DOSHI, KKRHIN_FUKUSHI_SETTOGO, KKRHIN_MEISHI, KKRHIN_SETSUBIGO,
	    KKRHIN_SETTOGO, KKRHIN_OTHER, KKRHIN_TANKANJI, KKRHIN_ALL }, /* KINSHI_RENYOU */
	{ KKRHIN_SETSUBIGO, KKRHIN_FUKUSHI, KKRHIN_MEISHI, KKRHIN_KEIYOSHI, KKRHIN_SAHEN, KKRHIN_NOT_SAHEN,
	    KKRHIN_OTHER, KKRHIN_SETTOGO, KKRHIN_TANKANJI, KKRHIN_ALL }, /* KINSHI_MEISHI */
	{ KKRHIN_SUSHI, KKRHIN_SETSUBIGO, KKRHIN_FUKUSHI, KKRHIN_MEISHI_ONLY, KKRHIN_KEIYOSHI, KKRHIN_DOSHI,
	    KKRHIN_OTHER, KKRHIN_SETTOGO, KKRHIN_TANKANJI, KKRHIN_ALL }, /* KINSHI_SUUSI */
	{ KKRHIN_FUKUSHI_KEIYOSHI, KKRHIN_MEISHI, KKRHIN_KEIYOSHI, KKRHIN_DOSHI, KKRHIN_SETTOGO, KKRHIN_OTHER,
	    KKRHIN_TANKANJI, KKRHIN_ALL, KKRHIN_TANKANJI, KKRHIN_TANKANJI }, /* KINSHI_RENTAI */
	{ KKRHIN_MEISHI, KKRHIN_FUKUSHI_SETTOGO, KKRHIN_SETSUBIGO, KKRHIN_KEIYOSHI, KKRHIN_DOSHI, KKRHIN_SETTOGO,
	    KKRHIN_OTHER, KKRHIN_TANKANJI, KKRHIN_ALL, KKRHIN_TANKANJI }, /* KINSHI_FUKUGO */
};

/* The prefixes, in the order of SETTOGO_*: how they are written, how they are read, the lengths of the readings. */
unsigned short HyoToTb[SETTOGO_KOSU][SETTOGO_HYOKI_SIZE] = {
	{ 0x5348, 0x5F8C }, /* gogo */
	{ 0x5348, 0x524D }, /* gozen */
	{ 0x662D, 0x548C }, /* syouwa */
	{ 0x5927, 0x6B63 }, /* taisyou */
	{ 0x7B2C }, /* dai */
	{ 0x5E73, 0x6210 }, /* heisei */
	{ 0x6E80 }, /* man */
	{ 0x660E, 0x6CBB }, /* meiji */
	{ 0x7D04 }, /* yaku */
};
unsigned char ToTable[SETTOGO_KOSU][SETTOGO_SIZE] = {
	{ KANA_KO, KANA_DAKUTEN, KANA_KO, KANA_DAKUTEN },
	{ KANA_KO, KANA_DAKUTEN, KANA_SE, KANA_DAKUTEN, KANA_N },
	{ KANA_SI, KANA_SMALL_YO, KANA_U, KANA_WA },
	{ KANA_TA, KANA_I, KANA_SI, KANA_SMALL_YO, KANA_U },
	{ KANA_TA, KANA_DAKUTEN, KANA_I },
	{ KANA_HE, KANA_I, KANA_SE, KANA_I },
	{ KANA_MA, KANA_N },
	{ KANA_ME, KANA_I, KANA_SI, KANA_DAKUTEN },
	{ KANA_YA, KANA_KU },
};
unsigned char ToYomiLn[SETTOGO_KOSU] = { 4, 5, 4, 5, 3, 4, 2, 4, 2 };

/* The bar is where the phrase is cut: whole words go away until no more than ShortFuzo characters are left. */
unsigned char LongFuzo[LONGFUZO_KOSU][9] = {
	{ KANA_I, KANA_TA, KANA_KA, KANA_SI }, /* ita|kasi */
	{ KANA_KA, KANA_HA, KANA_SI, KANA_TA, KANA_KA, KANA_SI }, /* kahasitaka|si */
	{ KANA_KA, KANA_RA, KANA_HA, KANA_SI, KANA_NI }, /* karaha|sini */
	{ KANA_KA, KANA_DAKUTEN, KANA_NA, KANA_I, KANA_TO, KANA_KA, KANA_DAKUTEN }, /* ganaito|ga */
	{ KANA_SA, KANA_RE, KANA_YO, KANA_U, KANA_TO, KANA_KA, KANA_DAKUTEN }, /* sareyouto|ga */
	{ KANA_SI, KANA_TA, KANA_I, KANA_TO, KANA_WO }, /* sitaito|wo */
	{ KANA_SI, KANA_YA, KANA_SU, KANA_I, KANA_TO, KANA_SI, KANA_NI }, /* siyasuitosi|ni */
	{ KANA_SI, KANA_YO, KANA_U, KANA_TE, KANA_DAKUTEN, KANA_SU }, /* siyou|desu */
	{ KANA_SU, KANA_RU, KANA_TO, KANA_KA, KANA_DAKUTEN }, /* suruto|ga */
	{ KANA_TA, KANA_DAKUTEN, KANA_SO, KANA_U, KANA_TO, KANA_SU, KANA_RU }, /* dasouto|suru */
	{ KANA_TE, KANA_NO, KANA_NI }, /* teno|ni */
	{ KANA_TE, KANA_DAKUTEN, KANA_SI, KANA_SMALL_YO, KANA_U, KANA_KA, KANA_TE, KANA_DAKUTEN }, /* desyouka|de */
	{ KANA_TE, KANA_DAKUTEN, KANA_NO, KANA_NI }, /* deno|ni */
	{ KANA_TO, KANA_SI, KANA_TE, KANA_TE }, /* tosite|te */
	{ KANA_TO, KANA_SI, KANA_TE, KANA_TO }, /* tosite|to */
	{ KANA_NA, KANA_I, KANA_NI, KANA_HA, KANA_I, KANA_RU }, /* nainiha|iru */
	{ KANA_NA, KANA_TO, KANA_SI, KANA_TA, KANA_KA }, /* nato|sitaka */
	{ KANA_NA, KANA_TO, KANA_DAKUTEN, KANA_NO, KANA_TO }, /* nadono|to */
	{ KANA_NA, KANA_TO, KANA_DAKUTEN, KANA_NO, KANA_NI }, /* nadono|ni */
	{ KANA_NI, KANA_SI, KANA_TA, KANA_KA, KANA_DAKUTEN }, /* ni|sitaga */
	{ KANA_NI, KANA_SI, KANA_TE, KANA_TE, KANA_DAKUTEN }, /* nisite|de */
	{ KANA_NI, KANA_TO, KANA_WO }, /* nito|wo */
	{ KANA_NI, KANA_TO, KANA_KA, KANA_DAKUTEN }, /* nito|ga */
	{ KANA_NI, KANA_HA, KANA_I, KANA_RU }, /* niha|iru */
	{ KANA_NI, KANA_YO, KANA_RI, KANA_NO }, /* niyori|no */
	{ KANA_NI, KANA_YO, KANA_RI, KANA_MO, KANA_KA, KANA_KA, KANA_DAKUTEN }, /* niyorimo|kaga */
	{ KANA_NO, KANA_HA, KANA_SI, KANA_NI }, /* noha|sini */
	{ KANA_NO, KANA_HA, KANA_NA, KANA_SMALL_TU, KANA_TA }, /* noha|natuta */
	{ KANA_HA, KANA_SI, KANA_TA, KANA_KA, KANA_SI }, /* hasitaka|si */
	{ KANA_HA, KANA_SI, KANA_TA, KANA_KA, KANA_TE, KANA_DAKUTEN }, /* hasitaka|de */
	{ KANA_MO, KANA_TO, KANA_KA, KANA_DAKUTEN }, /* moto|ga */
	{ KANA_YA, KANA_SU, KANA_I, KANA_TO, KANA_SI, KANA_NI }, /* yasuitosi|ni */
	{ KANA_YO, KANA_RI, KANA_MO, KANA_KA, KANA_KA, KANA_DAKUTEN }, /* yorimo|kaga */
};
short ShortFuzo[LONGFUZO_KOSU] = { 2, 5, 3, 5, 5, 4, 6, 3, 3, 5, 2, 6, 3, 3, 3, 4, 2, 4, 4, 1, 3, 2, 3, 2, 3, 4, 2, 2,
	4, 4, 2, 5, 3 };

unsigned char MigiTbl[MIGITBL_KOSU] = { '"', ')', '>', ']', '}', KANA_KAGI_CLOSE };
unsigned char MitTabl1[MITTABL1_KOSU] = { ' ', '!', '"', '(', ')', '?', '[', ']', '{', '}', KANA_KAGI_OPEN,
	KANA_KAGI_CLOSE, KANA_NAKATEN };
unsigned char MitTabl2_Kuten[MITTABL2_KOSU] = { ',', '.', KANA_KUTEN, KANA_TOUTEN };
unsigned char MitTabl2_Moji[MITTABL2_KOSU] = { KANA_WO, KANA_NO, KANA_YA, KANA_RU };
unsigned char MitTabl3[MITTABL3_KOSU] = { '#', '$', '%', '&', '\'', '*', '+', '-', '/', ':', ';', '<', '=', '>', '@',
	'\\', '^', '_', '|' };
unsigned char KspTbl_Moji[KSPTBL_MOJI_KOSU + 1] = { KANA_SMALL_A, KANA_SMALL_I, KANA_SMALL_U, KANA_SMALL_E,
	KANA_SMALL_O, KANA_SMALL_YA, KANA_SMALL_YU, KANA_SMALL_YO, 0 };
unsigned char KspTbl_Kigou[KSPTBL_KIGOU_KOSU + 1] = { KANA_CHOON, KANA_DAKUTEN, KANA_HANDAKUTEN, 0 };

NO_TATINAORI NoTatinaoriFuzoData[NOTATINAORI_KOSU] = {
	{ 3, 1, { KANA_I, KANA_SMALL_TU, KANA_TA } },
	{ 3, 1, { KANA_I, KANA_SMALL_TU, KANA_TE } },
	{ 3, 0, { KANA_I, KANA_TA, KANA_SA } },
	{ 3, 0, { KANA_I, KANA_TA, KANA_SI } },
	{ 3, 1, { KANA_I, KANA_TA, KANA_SU } },
	{ 3, 0, { KANA_I, KANA_TA, KANA_SE } },
	{ 4, 0, { KANA_I, KANA_TA, KANA_TA, KANA_DAKUTEN } },
	{ 2, 1, { KANA_KA, KANA_I } },
	{ 4, 1, { KANA_KA, KANA_DAKUTEN, KANA_TA, KANA_I } },
	{ 3, 1, { KANA_KI, KANA_TA, KANA_I } },
	{ 2, 1, { KANA_KO, KANA_TO } },
	{ 2, 1, { KANA_SI, KANA_TA } },
	{ 2, 1, { KANA_SI, KANA_TE } },
	{ 2, 0, { KANA_SI, KANA_NA } },
	{ 3, 1, { KANA_SI, KANA_YO, KANA_U } },
	{ 3, 1, { KANA_SU, KANA_KI, KANA_DAKUTEN } },
	{ 3, 1, { KANA_TE, KANA_DAKUTEN, KANA_KI } },
	{ 3, 1, { KANA_TO, KANA_O, KANA_RI } },
	{ 2, 1, { KANA_TO, KANA_KI } },
	{ 3, 1, { KANA_TO, KANA_KO, KANA_RO } },
	{ 4, 1, { KANA_TO, KANA_DAKUTEN, KANA_KO, KANA_RO } },
	{ 2, 1, { KANA_NA, KANA_I } },
	{ 2, 1, { KANA_NA, KANA_KU } },
	{ 3, 0, { KANA_NA, KANA_KA, KANA_RO } },
	{ 3, 1, { KANA_NA, KANA_KI, KANA_SMALL_YA } },
	{ 3, 0, { KANA_NA, KANA_KE, KANA_RE } },
	{ 2, 1, { KANA_MO, KANA_NO } },
	{ 2, 0, { KANA_YA, KANA_SU } },
	{ 2, 1, { KANA_WA, KANA_KE } },
	{ 0, 0, { 0xFF } },
};
