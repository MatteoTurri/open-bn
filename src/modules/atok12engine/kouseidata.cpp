/*
 * The data of the proofreading (kousei): kouseidata.h. The written forms are in UCS-2, the readings in the half-width
 * kana. The name of a word says its reading. Of a word with a form in kanji and one in kana, the second is in capitals
 * (wzKoto, wzKOTO); with cwz the first has Knj (cwzKnjTame, cwzTame).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constkousei.h"
#include "constatok.h"
#include "cmntbuf.h"
#include "keitaiso.h"
#include "kouseidata.h"

#define YOMI(str) ((const unsigned char *)(str))

const unsigned short WC_HALFWIDTH_COMMA = ',';
const unsigned short WC_HALFWIDTH_SLASH = '/';
const unsigned short WC_HALFWIDTH_0 = '0';
const unsigned short WC_HALFWIDTH_1 = '1';
const unsigned short WC_HALFWIDTH_2 = '2';
const unsigned short WC_HALFWIDTH_3 = '3';
const unsigned short WC_HALFWIDTH_4 = '4';
const unsigned short WC_HALFWIDTH_KANA_START = 0xFF61;
const unsigned short WC_HALFWIDTH_KANA_END = 0xFF9F;
const unsigned short WC_FULLWIDTH_KANA_NA = 0x306A;
const unsigned short WC_FULLWIDTH_KANJI_MU = 0x7121;
const unsigned short WC_FULLWIDTH_COLON = 0xFF1A;
const unsigned short WC_FULLWIDTH_KANA_TO = 0x3068;
const unsigned short WC_FULLWIDTH_KANA_SU = 0x3059;
const unsigned short WC_FULLWIDTH_KANJI_E = 0x5F97;
const unsigned short WC_FULLWIDTH_KANA_E = 0x3048;

const unsigned short wzJyoshiMessage[] = { 0x52A9, 0x8A5E, 0x306E, 0x9023, 0x7D9A, 0 };
const unsigned short wzRanukiMessage[] = { 0x3089, 0x629C, 0x304D, 0x8868, 0x73FE, 0 };
const unsigned short wzRanukiCorrectMessage[] = { 0x3089, 0x629C, 0x304D, 0x8A02, 0x6B63, 0 };
const unsigned short wzUkemiMessage[] = { 0x53D7, 0x8EAB, 0x8868, 0x73FE, 0 };
const unsigned short wzAimaiMessage[] = { 0x4FEE, 0x98FE, 0x8A9E, 0x306E, 0x9023, 0x7D9A, 0 };
const unsigned short wzKeitaiMessage[] = { 0x3067, 0x3059, 0x307E, 0x3059, 0x8ABF, 0 };
const unsigned short wzJyoutaiMessage[] = { 0x3067, 0x3042, 0x308B, 0x8ABF, 0 };
const unsigned short wzBuntaiMessage[] = { 0x6587, 0x4F53, 0x304C, 0x5909, 0x5316, 0 };
const unsigned short wzHiteiMessage[] = { 0x5426, 0x5B9A, 0x8868, 0x73FE, 0 };
const unsigned short wzNijyuHiteiMessage[] = { 0x5426, 0x5B9A, 0x306E, 0x9023, 0x7D9A, 0 };
const unsigned short wzYouniHiteiMessage[] = { 0x66D6, 0x6627, 0x306A, 0x5426, 0x5B9A, 0 };
const unsigned short wzNonStdCodeMessage[] = { 0x6A5F, 0x7A2E, 0x4F9D, 0x5B58, 0x6587, 0x5B57, 0 };
const unsigned short wzKouseiCommentSeparator[] = { 0x30FB, 0 };
const unsigned short cwzCmntWrongKanaStart[] = { 0x300C, 0 };
const unsigned short cwzCmntWrongKanaEnd[] = { 0x300D, 0x306E, 0x8AA4, 0x308A, 0 };
const unsigned short cwzCmntKyoyouKanaStart[] = { 0x300C, 0 };
const unsigned short cwzCmntKyoyouKanaEnd[] = { 0x300D, 0x304C, 0x672C, 0x5247, 0 };
const unsigned short cwzCmntRekisiKana[] = { 0x6B74, 0x53F2, 0x7684, 0x4EEE, 0x540D, 0x9063, 0x3044, 0 };
const unsigned short cwzCmntSyouhyou[] = { 0x5546, 0x6A19, 0x540D, 0 };
const unsigned short cwzCmntGoyouStart[] = { 0x300C, 0 };
const unsigned short cwzCmntGoyouEnd[] = { 0x300D, 0x306E, 0x8AA4, 0x7528, 0 };

static const unsigned short wzJyoshiNo[] = { 0x300C, 0x306E, 0x300D, 0x306E, 0x9023, 0x7D9A, 0 };
static const unsigned short wzJyoshiDe[] = { 0x300C, 0x3067, 0x300D, 0x306E, 0x9023, 0x7D9A, 0 };
static const unsigned short wzJyoshiGa[] = { 0x300C, 0x304C, 0x300D, 0x306E, 0x9023, 0x7D9A, 0 };
static const unsigned short wzJyoshiWo[] = { 0x300C, 0x3092, 0x300D, 0x306E, 0x9023, 0x7D9A, 0 };
const unsigned short *apwzJyoshiMessage[] = { wzJyoshiNo, wzJyoshiDe, wzJyoshiGa, wzJyoshiWo };

/* "koora inryou", a drink, and "inryou" */
static const unsigned short wzKooraInryou[] = { 0x30B3, 0x30FC, 0x30E9, 0x98F2, 0x6599, 0 };
static const unsigned short wzInryou[] = { 0x98F2, 0x6599, 0 };
const unsigned short *apwzSyouhyouException[] = { wzKooraInryou, wzInryou, 0 };

YOMI_TABLE DesuTable[] = {
	{ YOMI("\xC3\xDE\xBC"), 3 }, /* desi */
	{ YOMI("\xC3\xDE\xBD"), 3 }, /* desu */
	{ YOMI("\xC3\xDE\xBC\xAE"), 4 }, /* desyo */
};
const unsigned short DESU_TABLE_NUM = sizeof(DesuTable) / sizeof(DesuTable[0]);
YOMI_TABLE MasuTable[] = {
	{ YOMI("\xCF\xBE"), 2 }, /* mase */
	{ YOMI("\xCF\xBC"), 2 }, /* masi */
	{ YOMI("\xCF\xBD"), 2 }, /* masu */
	{ YOMI("\xCF\xBC\xAE"), 3 }, /* masyo */
	{ YOMI("\xCF\xBD\xDA"), 3 }, /* masure */
};
const unsigned short MASU_TABLE_NUM = sizeof(MasuTable) / sizeof(MasuTable[0]);

MODIFY_DATA ModifyData[] = {
	{ YOMI("\xBC"), 1, 0, KEITAISO_JOSI }, /* si */
	{ YOMI("\xC0"), 1, KATUYOU_SYUSI | KATUYOU_RENTAI | KATUYOU_MEIREI, KATUYOU_SYUSI | KATUYOU_RENTAI }, /* ta */
	{ YOMI("\xC9"), 1, KEITAISO_JOSI_RENTAI, KEITAISO_JOSI_JUNTAI }, /* no */
	{ YOMI("\xBD\xDE"), 2, KATUYOU_SYUSI, KATUYOU_RENYOU }, /* zu */
	{ YOMI("\xCF\xBD"), 2, KEITAISO_JOSI_SYU, KATUYOU_SYUSI }, /* masu */
	{ YOMI("\xC0\xB2"), 2, KATUYOU_SYUSI | KATUYOU_RENTAI | KATUYOU_MEIREI,
	    KATUYOU_SYUSI | KATUYOU_RENTAI }, /* tai */
	{ YOMI("\xC1\xAC"), 2, 0, KEITAISO_JOSI }, /* tya */
	{ YOMI("\xD3\xC9"), 2, KEITAISO_JOSI_SYU, 0 }, /* mono */
	{ YOMI("\xDC\xB9"), 2, KEITAISO_JOSI, 0 }, /* wake */
	{ YOMI("\xC1\xAC\xB1"), 3, 0, KEITAISO_JOSI }, /* tyaa */
	{ YOMI("\xC3\xDE\xBD"), 3, KEITAISO_JOSI_SYU, KATUYOU_SYUSI }, /* desu */
	{ YOMI("\xC3\xDE\xCA"), 3, KEITAISO_JOSI_KAKARI, KEITAISO_JOSI }, /* deha */
	{ YOMI("\xCF\xBC\xAE"), 3, 0, KATUYOU_MIZEN }, /* masyo */
	{ YOMI("\xD6\xB3\xC6"), 3, KATUYOU_SYUSI, KATUYOU_RENYOU }, /* youni */
	{ YOMI("\xB6\xBC\xD7"), 3, KEITAISO_JOSI_SYU, 0 }, /* kasira */
	{ YOMI("\xCD\xDE\xB8"), 3, KEITAISO_JOSI, KATUYOU_RENYOU }, /* beku */
	{ YOMI("\xCD\xDE\xB7"), 3, KEITAISO_JOSI, KATUYOU_RENTAI }, /* beki */
	{ YOMI("\xC3\xDE\xBC\xAE"), 4, 0, KATUYOU_MIZEN }, /* desyo */
	{ YOMI("\xC4\xC5\xD9\xC4"), 4, KEITAISO_JOSI, KATUYOU_SYUSI }, /* tonaruto */
	{ YOMI("\xBF\xB3\xC3\xDE\xBD"), 5, KEITAISO_JOSI_SYU, KATUYOU_SYUSI }, /* soudesu */
};
const unsigned short FUZO_MODIFY_NUM = sizeof(ModifyData) / sizeof(ModifyData[0]);
MODIFY_DATA ModifyDataEnd[] = {
	{ YOMI("\xBD\xDE"), 2, KATUYOU_RENYOU, KATUYOU_SYUSI }, /* zu */
	{ YOMI("\xC4\xB2\xB3"), 3, 0, KATUYOU_SYUSI }, /* toiu */
	{ YOMI("\xC4\xB5\xD8"), 3, 0, KATUYOU_SYUSI }, /* toori */
};
const unsigned short FUZO_MODIFY_END_NUM = sizeof(ModifyDataEnd) / sizeof(ModifyDataEnd[0]);
MODIFY_DATA CatData[] = {
	{ YOMI("\xDD\xC3\xDE"), 3, KATUYOU_MIZEN, KEITAISO_JOSI }, /* nde */
	{ YOMI("\xC0\xDE\xAF\xC3"), 4, KATUYOU_RENYOU | KATUYOU_ONBIN, KATUYOU_RENTAI }, /* datte */
	{ YOMI("\xC4\xB2\xB3\xB6"), 4, 0, KATUYOU_SYUSI }, /* toiuka */
	{ YOMI("\xC4\xB2\xB3\xC4"), 4, 0, KATUYOU_SYUSI }, /* toiuto */
	{ YOMI("\xC4\xB2\xB3\xC9"), 4, 0, KATUYOU_SYUSI }, /* toiuno */
	{ YOMI("\xC4\xB2\xB3\xD6"), 4, 0, KATUYOU_SYUSI }, /* toiuyo */
};
const unsigned short FUZO_CAT_NUM = sizeof(CatData) / sizeof(CatData[0]);

YOMI_TABLE aYomiExceptionData[] = {
	{ YOMI("\xB1\xC9"), 2 }, /* ano */
	{ YOMI("\xB6\xC9"), 2 }, /* kano */
	{ YOMI("\xBA\xC9"), 2 }, /* kono */
	{ YOMI("\xBF\xC9"), 2 }, /* sono */
	{ YOMI("\xBA\xDD\xC5"), 3 }, /* konna */
	{ YOMI("\xBF\xDD\xC5"), 3 }, /* sonna */
	{ YOMI("\xB6\xB8\xC5\xD9"), 4 }, /* kakunaru */
	{ YOMI("\xBA\xC9\xB6\xDD\xC9"), 5 }, /* konokanno */
	{ YOMI("\xBA\xC9\xBC\xAD\xC9"), 5 }, /* konosyuno */
	{ YOMI("\xBF\xC9\xB6\xDD\xC9"), 5 }, /* sonokanno */
	{ YOMI("\xBF\xC9\xBC\xAD\xC9"), 5 }, /* sonosyuno */
};
const unsigned short YOMI_EXCEPTION_NUM = sizeof(aYomiExceptionData) / sizeof(aYomiExceptionData[0]);
/* "aru", "nai", "naku" */
static const unsigned short wzAru[] = { 0x3042, 0x308B, 0 };
static const unsigned short wzNai[] = { 0x306A, 0x3044, 0 };
static const unsigned short wzNaku[] = { 0x306A, 0x304F, 0 };
const unsigned short *apwzHyokiExceptionData[] = { wzAru, wzNai, wzNaku };
const unsigned short HYOKI_EXCEPTION_NUM = sizeof(apwzHyokiExceptionData) / sizeof(apwzHyokiExceptionData[0]);
YOMI_TABLE ToTukiWordData[] = {
	{ YOMI("\xB2"), 1 }, /* i */
	{ YOMI("\xB6"), 1 }, /* ka */
	{ YOMI("\xB2\xB4"), 2 }, /* ie */
	{ YOMI("\xB5\xD3"), 2 }, /* omo */
	{ YOMI("\xB6\xC0"), 2 }, /* kata */
	{ YOMI("\xB5\xD3\xB4"), 3 }, /* omoe */
	{ YOMI("\xB2\xAF\xC3\xB2"), 4 }, /* ittei */
};
const unsigned short TOTUKI_NUM = sizeof(ToTukiWordData) / sizeof(ToTukiWordData[0]);

const unsigned char cszNiyoru[] = "\xC6\xD6\xD9";
unsigned short wzJyosiOKE[] = { 0x304A, 0x3051, 0 };
unsigned short wzJyosiOke[] = { 0x65BC, 0x3051, 0 };
unsigned short wzJyosiKAN[] = { 0x304B, 0x3093, 0 };
unsigned short wzJyosiKan[] = { 0x95A2, 0 };
/* NOTE: bug: "ka" twice in Shift JIS, then "ka", for "kakawa": the verb is not found when it is written in kana */
unsigned short wzJyosiKAKAWA[] = { 0x82A9, 0x82A9, 0x304B, 0 };
unsigned short wzJyosiKakawa[] = { 0x95A2, 0x308F, 0 };
JYOSI_SOUTOU JyosiSoutouData[] = {
	{ YOMI("\xB5\xB9\xD9"), 3, ANLHIN_ICHIDAN, { wzJyosiOKE, wzJyosiOke } }, /* okeru */
	{ YOMI("\xB6\xDD\xBD\xD9"), 4, ANLHIN_SAHEN, { wzJyosiKAN, wzJyosiKan } }, /* kansuru */
	{ YOMI("\xB6\xB6\xDC\xD9"), 4, ANLHIN_GODAN, { wzJyosiKAKAWA, wzJyosiKakawa } }, /* kakawaru */
};
const unsigned short JYOSI_NUM = sizeof(JyosiSoutouData) / sizeof(JyosiSoutouData[0]);

const unsigned char *NoException[] = { YOMI("\xC0\xDE"), YOMI("\xD3"), 0 }; /* "da", "mo" */
const unsigned char *DeException[] = { YOMI("\xC9"), YOMI("\xCF"), YOMI("\xD6\xB3"), YOMI("\xBF\xB3"),
	0 }; /* "no", "ma", "you", "sou" */
JYOSHI_DATA JyoshiData[] = {
	{ YOMI("\xC9"), 1, 2, NoException }, /* no */
	{ YOMI("\xC3\xDE"), 2, 1, DeException }, /* de */
	{ YOMI("\xB6\xDE"), 2, 2, 0 }, /* ga */
	{ YOMI("\xA6"), 1, 1, 0 }, /* wo */
};
const unsigned short CHK_JYOSHI_NUM = sizeof(JyoshiData) / sizeof(JyoshiData[0]);

YOMI_TABLE FukujosiTable[] = {
	{ YOMI("\xD4\xD7"), 2 }, /* yara */
	{ YOMI("\xBC\xB6"), 2 }, /* sika */
	{ YOMI("\xCE\xB6"), 2 }, /* hoka */
	{ YOMI("\xCE\xC4\xDE"), 3 }, /* hodo */
	{ YOMI("\xCA\xDE\xB6\xD8"), 4 }, /* bakari */
};
const unsigned short FUKUJOSI_TABLE_NUM = sizeof(FukujosiTable) / sizeof(FukujosiTable[0]);
YOMI_TABLE SetuzokujosiTable[] = {
	{ YOMI("\xBC"), 1 }, /* si */
	{ YOMI("\xC3"), 1 }, /* te */
	{ YOMI("\xC3\xDE"), 2 }, /* de */
	{ YOMI("\xB6\xDE"), 2 }, /* ga */
	{ YOMI("\xCA\xDE"), 2 }, /* ba */
	{ YOMI("\xB6\xD7"), 2 }, /* kara */
	{ YOMI("\xC0\xD2"), 2 }, /* tame */
	{ YOMI("\xC0\xD8"), 2 }, /* tari */
	{ YOMI("\xC5\xD8"), 2 }, /* nari */
	{ YOMI("\xC3\xD3"), 2 }, /* temo */
	{ YOMI("\xC3\xDE\xD3"), 3 }, /* demo */
	{ YOMI("\xC3\xDE\xCA"), 3 }, /* deha */
	{ YOMI("\xB8\xBE\xC6"), 3 }, /* kuseni */
	{ YOMI("\xB9\xC4\xDE"), 3 }, /* kedo */
	{ YOMI("\xB9\xDA\xC4\xDE"), 4 }, /* keredo */
	{ YOMI("\xD3\xC9\xC5\xD7"), 4 }, /* mononara */
	{ YOMI("\xB9\xDA\xC4\xDE\xD3"), 5 }, /* keredomo */
	{ YOMI("\xC4\xBA\xDB\xC3\xDE"), 5 }, /* tokorode */
};
const unsigned short SETUZOKUJOSI_TABLE_NUM = sizeof(SetuzokujosiTable) / sizeof(SetuzokujosiTable[0]);
const unsigned char cszNioite[] = "\xC6\xB5\xB2\xC3";
const unsigned short cwzNioite[] = { 0x306B, 0x304A, 0x3044, 0x3066, 0 };

unsigned short wzAida[] = { 0x9593, 0 };
unsigned short wzAIDA[] = { 0x3042, 0x3044, 0x3060, 0 };
unsigned short wzAtari[] = { 0x8FBA, 0x308A, 0 };
unsigned short wzATARI[] = { 0x3042, 0x305F, 0x308A, 0 };
unsigned short wzAto[] = { 0x5F8C, 0 };
unsigned short wzAmari[] = { 0x4F59, 0x308A, 0 };
/* NOTE: bug: the second character must be 0x4E0A, as in wzUe: the word is never found */
unsigned short wzIjou[] = { 0x4EE5, 0x4E04, 0 };
unsigned short wzUe[] = { 0x4E0A, 0 };
unsigned short wzUti[] = { 0x5185, 0 };
unsigned short wzOrikara[] = { 0x6298, 0x67C4, 0 };
unsigned short wzOrikara2[] = { 0x6298, 0x304B, 0x3089, 0 };
unsigned short wzKagiri[] = { 0x9650, 0x308A, 0 };
unsigned short wzKata[] = { 0x65B9, 0 };
unsigned short wzKan[] = { 0x9593, 0 };
unsigned short wzKurai[] = { 0x4F4D, 0 };
unsigned short wzGurai[] = { 0x4F4D, 0 };
unsigned short wzKure[] = { 0x66AE, 0x308C, 0 };
unsigned short wzKOTO[] = { 0x3053, 0x3068, 0 };
unsigned short wzKoto[] = { 0x4E8B, 0 };
unsigned short wzKoro[] = { 0x9803, 0 };
unsigned short wzKORO[] = { 0x3053, 0x308D, 0 };
unsigned short wzGoto[] = { 0x6BCE, 0 };
unsigned short wzGotoki[] = { 0x5982, 0x304D, 0 };
unsigned short wzGOTOKI[] = { 0x3054, 0x3068, 0x304D, 0 };
unsigned short wzGotoku[] = { 0x5982, 0x304F, 0 };
unsigned short wzGOTOKU[] = { 0x3054, 0x3068, 0x304F, 0 };
unsigned short wzSai[] = { 0x969B, 0 };
unsigned short wzSANAKA[] = { 0x3055, 0x306A, 0x304B, 0 };
unsigned short wzSanaka[] = { 0x6700, 0x4E2D, 0 };
unsigned short wzSama[] = { 0x69D8, 0 };
unsigned short wzJibun[] = { 0x6642, 0x5206, 0 };
unsigned short wzSue[] = { 0x672B, 0 };
unsigned short wzSunzen[] = { 0x5BF8, 0x524D, 0 };
unsigned short wzTabi[] = { 0x5EA6, 0 };
unsigned short wzTame[] = { 0x70BA, 0 };
unsigned short wzTAME[] = { 0x305F, 0x3081, 0 };
unsigned short wzTUMORI[] = { 0x3064, 0x3082, 0x308A, 0 };
unsigned short wzTemae[] = { 0x624B, 0x524D, 0 };
unsigned short wzToori[] = { 0x901A, 0x308A, 0 };
unsigned short wzTOORI[] = { 0x3068, 0x304A, 0x308A, 0 };
unsigned short wzToki[] = { 0x6642, 0 };
unsigned short wzTOKI[] = { 0x3068, 0x304D, 0 };
unsigned short wzTokoro[] = { 0x6240, 0 };
unsigned short wzTOKORO[] = { 0x3068, 0x3053, 0x308D, 0 };
unsigned short wzTosi[] = { 0x5E74, 0 };
unsigned short wzTotan[] = { 0x9014, 0x7AEF, 0 };
unsigned short wzTOTAN[] = { 0x3068, 0x305F, 0x3093, 0 };
unsigned short wzTotyu[] = { 0x9014, 0x4E2D, 0 };
unsigned short wzNoti[] = { 0x5F8C, 0 };
unsigned short wzNOTI[] = { 0x306E, 0x3061, 0 };
unsigned short wzHazu[] = { 0x7B48, 0 };
unsigned short wzHAZU[] = { 0x306F, 0x305A, 0 };
unsigned short wzHanmen[] = { 0x53CD, 0x9762, 0 };
unsigned short wzBaai[] = { 0x5834, 0x5408, 0 };
unsigned short wzBan[] = { 0x6669, 0 };
unsigned short wzBi[] = { 0x65E5, 0 };
unsigned short wzFuu[] = { 0x98A8, 0 };
unsigned short wzBun[] = { 0x5206, 0 };
unsigned short wzHen[] = { 0x8FBA, 0 };
unsigned short wzHou[] = { 0x65B9, 0 };
unsigned short wzHOU[] = { 0x307B, 0x3046, 0 };
unsigned short wzHoka[] = { 0x5916, 0 };
unsigned short wzHoka2[] = { 0x4ED6, 0 };
unsigned short wzHOKA[] = { 0x307B, 0x304B, 0 };
unsigned short wzHodo[] = { 0x7A0B, 0 };
unsigned short wzHODO[] = { 0x307B, 0x3069, 0 };
unsigned short wzMae[] = { 0x524D, 0 };
unsigned short wzMagiwa[] = { 0x9593, 0x969B, 0 };
unsigned short wzMAGIWA[] = { 0x307E, 0x304E, 0x308F, 0 };
unsigned short wzMama[] = { 0x4FAD, 0 };
unsigned short wzMama2[] = { 0x5118, 0 };
unsigned short wzMAMA[] = { 0x307E, 0x307E, 0 };
unsigned short wzMANMA[] = { 0x307E, 0x3093, 0x307E, 0 };
unsigned short wzMune[] = { 0x65E8, 0 };
unsigned short wzMono[] = { 0x7269, 0 };
unsigned short wzMONO[] = { 0x3082, 0x306E, 0 };
unsigned short wzYue[] = { 0x6545, 0 };
unsigned short wzYUE[] = { 0x3086, 0x3048, 0 };
unsigned short wzYo[] = { 0x591C, 0 };
unsigned short wzYou[] = { 0x69D8, 0 };
unsigned short wzYosi[] = { 0x7531, 0 };
unsigned short wzWake[] = { 0x8A33, 0 };
KEISHIKI_MEISHI KeishikiMeishiData[] = {
	{ YOMI("\xB1\xB2\xC0\xDE"), 4, wzAida },
	{ YOMI("\xB1\xB2\xC0\xDE"), 4, wzAIDA },
	{ YOMI("\xB1\xC0\xD8"), 3, wzAtari },
	{ YOMI("\xB1\xC0\xD8"), 3, wzATARI },
	{ YOMI("\xB1\xC4"), 2, wzAto },
	{ YOMI("\xB1\xCF\xD8"), 3, wzAmari },
	{ YOMI("\xB2\xBC\xDE\xAE\xB3"), 5, wzIjou }, /* ijyou */
	{ YOMI("\xB3\xB4"), 2, wzUe },
	{ YOMI("\xB3\xC1"), 2, wzUti },
	{ YOMI("\xB5\xD8\xB6\xD7"), 4, wzOrikara },
	{ YOMI("\xB5\xD8\xB6\xD7"), 4, wzOrikara2 },
	{ YOMI("\xB6\xB7\xDE\xD8"), 4, wzKagiri },
	{ YOMI("\xB6\xC0"), 2, wzKata },
	{ YOMI("\xB6\xDD"), 2, wzKan },
	{ YOMI("\xB8\xD7\xB2"), 3, wzKurai },
	{ YOMI("\xB8\xDE\xD7\xB2"), 4, wzGurai },
	{ YOMI("\xB8\xDA"), 2, wzKure },
	{ YOMI("\xBA\xC4"), 2, wzKOTO },
	{ YOMI("\xBA\xC4"), 2, wzKoto },
	{ YOMI("\xBA\xDB"), 2, wzKoro },
	{ YOMI("\xBA\xDB"), 2, wzKORO },
	{ YOMI("\xBA\xDE\xC4"), 3, wzGoto },
	{ YOMI("\xBA\xDE\xC4\xB7"), 4, wzGotoki },
	{ YOMI("\xBA\xDE\xC4\xB7"), 4, wzGOTOKI },
	{ YOMI("\xBA\xDE\xC4\xB8"), 4, wzGotoku },
	{ YOMI("\xBA\xDE\xC4\xB8"), 4, wzGOTOKU },
	{ YOMI("\xBB\xB2"), 2, wzSai },
	{ YOMI("\xBB\xC5\xB6"), 3, wzSANAKA },
	{ YOMI("\xBB\xC5\xB6"), 3, wzSanaka },
	{ YOMI("\xBB\xCF"), 2, wzSama },
	{ YOMI("\xBC\xDE\xCC\xDE\xDD"), 5, wzJibun },
	{ YOMI("\xBD\xB4"), 2, wzSue },
	{ YOMI("\xBD\xDD\xBE\xDE\xDD"), 5, wzSunzen },
	{ YOMI("\xC0\xCB\xDE"), 3, wzTabi },
	{ YOMI("\xC0\xD2"), 2, wzTame },
	{ YOMI("\xC0\xD2"), 2, wzTAME },
	{ YOMI("\xC2\xD3\xD8"), 3, wzTUMORI },
	{ YOMI("\xC3\xCF\xB4"), 3, wzTemae },
	{ YOMI("\xC4\xB5\xD8"), 3, wzToori },
	{ YOMI("\xC4\xB5\xD8"), 3, wzTOORI },
	{ YOMI("\xC4\xB7"), 2, wzToki },
	{ YOMI("\xC4\xB7"), 2, wzTOKI },
	{ YOMI("\xC4\xBA\xDB"), 3, wzTokoro },
	{ YOMI("\xC4\xBA\xDB"), 3, wzTOKORO },
	{ YOMI("\xC4\xBC"), 2, wzTosi },
	{ YOMI("\xC4\xC0\xDD"), 3, wzTotan },
	{ YOMI("\xC4\xC0\xDD"), 3, wzTOTAN },
	{ YOMI("\xC4\xC1\xAD\xB3"), 4, wzTotyu }, /* totyuu */
	{ YOMI("\xC9\xC1"), 2, wzNoti },
	{ YOMI("\xC9\xC1"), 2, wzNOTI },
	{ YOMI("\xCA\xBD\xDE"), 3, wzHazu },
	{ YOMI("\xCA\xBD\xDE"), 3, wzHAZU },
	{ YOMI("\xCA\xDD\xD2\xDD"), 4, wzHanmen },
	{ YOMI("\xCA\xDE\xB1\xB2"), 4, wzBaai },
	{ YOMI("\xCA\xDE\xDD"), 3, wzBan },
	{ YOMI("\xCB"), 1, wzBi }, /* hi */
	{ YOMI("\xCC\xB3"), 2, wzFuu },
	{ YOMI("\xCC\xDE\xDD"), 3, wzBun },
	{ YOMI("\xCD\xDD"), 2, wzHen },
	{ YOMI("\xCE\xB3"), 2, wzHou },
	{ YOMI("\xCE\xB3"), 2, wzHOU },
	{ YOMI("\xCE\xB6"), 2, wzHoka },
	{ YOMI("\xCE\xB6"), 2, wzHoka2 },
	{ YOMI("\xCE\xB6"), 2, wzHOKA },
	{ YOMI("\xCE\xC4\xDE"), 3, wzHodo },
	{ YOMI("\xCE\xC4\xDE"), 3, wzHODO },
	{ YOMI("\xCF\xB4"), 2, wzMae },
	{ YOMI("\xCF\xB7\xDE\xDC"), 4, wzMagiwa },
	{ YOMI("\xCF\xB7\xDE\xDC"), 4, wzMAGIWA },
	{ YOMI("\xCF\xCF"), 2, wzMama },
	{ YOMI("\xCF\xCF"), 2, wzMama2 },
	{ YOMI("\xCF\xCF"), 2, wzMAMA },
	{ YOMI("\xCF\xDD\xCF"), 3, wzMANMA },
	{ YOMI("\xD1\xC8"), 2, wzMune },
	{ YOMI("\xD3\xC9"), 2, wzMono },
	{ YOMI("\xD3\xC9"), 2, wzMONO },
	{ YOMI("\xD5\xB4"), 2, wzYue },
	{ YOMI("\xD5\xB4"), 2, wzYUE },
	{ YOMI("\xD6"), 1, wzYo },
	{ YOMI("\xD6\xB3"), 2, wzYou },
	{ YOMI("\xD6\xBC"), 2, wzYosi },
	{ YOMI("\xDC\xB9"), 2, wzWake },
};
const unsigned short KEISHIKI_NUM = sizeof(KeishikiMeishiData) / sizeof(KeishikiMeishiData[0]);

const unsigned short cwzTame[] = { 0x305F, 0x3081, 0 };
const unsigned short cwzKnjTame[] = { 0x70BA, 0 };
const unsigned short cwzHazu[] = { 0x306F, 0x305A, 0 };
const unsigned short cwzKnjHazu[] = { 0x7B48, 0 };
const unsigned short cwzHoka[] = { 0x307B, 0x304B, 0 };
const unsigned short cwzKnjHoka1[] = { 0x5916, 0 };
const unsigned short cwzKnjHoka2[] = { 0x4ED6, 0 };
const unsigned char cszDeha[] = "\xC3\xDE\xCA";
const unsigned char cszJya[] = "\xBC\xDE\xAC";
const unsigned char cszJyaa[] = "\xBC\xDE\xAC\xB1";
const unsigned short cwzMousiwake[] = { 0x7533, 0x3057, 0x8A33, 0 };
const unsigned char cszYouni[] = "\xD6\xB3\xC6";
const unsigned short cwzYouni[] = { 0x3088, 0x3046, 0x306B, 0 };
const unsigned short cwzKnjYouni[] = { 0x69D8, 0x306B, 0 };
const unsigned char cszNoyouni[] = "\xC9\xD6\xB3\xC6";

unsigned short wzHiteiArie[] = { 0x6709, 0x308A, 0x5F97, 0 };
unsigned short wzHiteiArie2[] = { 0x3042, 0x308A, 0x5F97, 0 };
unsigned short wzHiteiIjou[] = { 0x7570, 0x5E38, 0 };
unsigned short wzHiteiEikyou[] = { 0x5F71, 0x97FF, 0 };
unsigned short wzHiteiOkotari[] = { 0x6020, 0x308A, 0 };
unsigned short wzHiteiKawari[] = { 0x5909, 0x308F, 0x308A, 0 };
unsigned short wzHiteiKankei[] = { 0x95A2, 0x4FC2, 0 };
unsigned short wzHiteiKyoumi[] = { 0x8208, 0x5473, 0 };
unsigned short wzHiteiKurou[] = { 0x82E6, 0x52B4, 0 };
unsigned short wzHiteiGenki[] = { 0x5143, 0x6C17, 0 };
unsigned short wzHiteiSinpai[] = { 0x5FC3, 0x914D, 0 };
unsigned short wzHiteiJa[] = { 0x3058, 0x3083, 0 };
unsigned short wzHiteiJisin[] = { 0x81EA, 0x4FE1, 0 };
unsigned short wzHiteiTaisa[] = { 0x5927, 0x5DEE, 0 };
unsigned short wzHiteiTigai[] = { 0x9055, 0x3044, 0 };
unsigned short wzHiteiTIGAI[] = { 0x3061, 0x304C, 0x3044, 0 };
unsigned short wzHiteiHituyou[] = { 0x5FC5, 0x8981, 0 };
unsigned short wzHiteiMattaku[] = { 0x5168, 0x304F, 0 };
unsigned short wzHiteiMatigai[] = { 0x9593, 0x9055, 0x3044, 0 };
unsigned short wzHiteiMATIGAI[] = { 0x307E, 0x3061, 0x304C, 0x3044, 0 };
unsigned short wzHiteiMondai[] = { 0x554F, 0x984C, 0 };
unsigned short wzHiteiWakan[] = { 0x5206, 0x304B, 0x3093, 0 };
unsigned short wzHiteiWAKAN[] = { 0x308F, 0x304B, 0x3093, 0 };
HITEI_KEIYOUSI HiteiKeiyousiData[] = {
	{ YOMI("\xB1\xD8\xB4"), 3, wzHiteiArie, 0 },
	{ YOMI("\xB1\xD8\xB4"), 3, wzHiteiArie2, 0 },
	{ YOMI("\xB2\xBC\xDE\xAE\xB3"), 5, wzHiteiIjou, 1 }, /* ijyou */
	{ YOMI("\xB4\xB2\xB7\xAE\xB3"), 5, wzHiteiEikyou, 1 },
	{ YOMI("\xB5\xBA\xC0\xD8"), 4, wzHiteiOkotari, 0 },
	{ YOMI("\xB6\xDC\xD8"), 3, wzHiteiKawari, 0 },
	{ YOMI("\xB6\xDD\xB9\xB2"), 4, wzHiteiKankei, 1 },
	{ YOMI("\xB7\xAE\xB3\xD0"), 4, wzHiteiKyoumi, 1 },
	{ YOMI("\xB8\xDB\xB3"), 3, wzHiteiKurou, 1 },
	{ YOMI("\xB9\xDE\xDD\xB7"), 4, wzHiteiGenki, 1 },
	{ YOMI("\xBC\xDD\xCA\xDF\xB2"), 5, wzHiteiSinpai, 1 },
	{ YOMI("\xBC\xDE\xAC"), 3, wzHiteiJa, 0 }, /* jya */
	{ YOMI("\xBC\xDE\xBC\xDD"), 4, wzHiteiJisin, 1 },
	{ YOMI("\xC0\xB2\xBB"), 3, wzHiteiTaisa, 1 },
	{ YOMI("\xC1\xB6\xDE\xB2"), 4, wzHiteiTigai, 1 },
	{ YOMI("\xC1\xB6\xDE\xB2"), 4, wzHiteiTIGAI, 1 },
	{ YOMI("\xCB\xC2\xD6\xB3"), 4, wzHiteiHituyou, 1 },
	{ YOMI("\xCF\xAF\xC0\xB8"), 4, wzHiteiMattaku, 0 },
	{ YOMI("\xCF\xC1\xB6\xDE\xB2"), 5, wzHiteiMatigai, 1 },
	{ YOMI("\xCF\xC1\xB6\xDE\xB2"), 5, wzHiteiMATIGAI, 1 },
	{ YOMI("\xD3\xDD\xC0\xDE\xB2"), 5, wzHiteiMondai, 1 },
	{ YOMI("\xDC\xB6\xDD"), 3, wzHiteiWakan, 0 },
	{ YOMI("\xDC\xB6\xDD"), 3, wzHiteiWAKAN, 0 },
};
const unsigned short HITEI_KEIYOUSI_NUM = sizeof(HiteiKeiyousiData) / sizeof(HiteiKeiyousiData[0]);

YOMI_TABLE aJyodouUtikesi[] = {
	{ YOMI("\xC7"), 1 }, /* nu */
	{ YOMI("\xDD"), 1 }, /* n */
	{ YOMI("\xC5\xB2"), 2 }, /* nai */
	{ YOMI("\xC5\xB8"), 2 }, /* naku */
	{ YOMI("\xCF\xB2"), 2 }, /* mai */
	{ YOMI("\xBD\xDE"), 2 }, /* zu */
	{ YOMI("\xC5\xB6\xDB"), 3 }, /* nakaro */
	{ YOMI("\xC5\xB6\xAF"), 3 }, /* nakat */
	{ YOMI("\xC5\xB7\xAC"), 3 }, /* nakya */
	{ YOMI("\xC5\xB9\xDA"), 3 }, /* nakere */
	{ YOMI("\xC8\xCA\xDE"), 3 }, /* neba */
	{ YOMI("\xCF\xBE\xDD"), 3 }, /* masen */
	{ YOMI("\xCF\xBE\xC7"), 3 }, /* masenu */
	{ YOMI("\xB6\xD7\xC7"), 3 }, /* karanu */
	{ YOMI("\xBB\xDE\xD9"), 3 }, /* zaru */
	{ YOMI("\xCF\xBC\xDE\xB7"), 4 }, /* majiki */
	{ YOMI("\xB6\xD7\xBD\xDE"), 4 }, /* karazu */
	{ YOMI("\xB6\xD7\xBB\xDE\xD9"), 5 }, /* karazaru */
	{ YOMI("\xCD\xDE\xB6\xD7\xBD\xDE"), 6 }, /* bekarazu */
};
const int UTIKESI_TABLE_NUM = sizeof(aJyodouUtikesi) / sizeof(aJyodouUtikesi[0]);

YOMI_TABLE aSorry[] = {
	{ YOMI("\xBD\xCF\xC7"), 3 }, /* sumanu */
	{ YOMI("\xBD\xCF\xC5\xB2"), 4 }, /* sumanai */
	{ YOMI("\xBD\xCF\xC5\xB6\xAF"), 5 }, /* sumanakat */
	{ YOMI("\xBD\xD0\xCF\xBE\xDD"), 5 }, /* sumimasen */
};
const unsigned short SORRY_NUM = sizeof(aSorry) / sizeof(aSorry[0]);
const unsigned char cszArimase[] = "\xB1\xD8\xCF\xBE";
const unsigned char cszChigai[] = "\xC1\xB6\xDE\xB2"; /* tigai */

YOMI_TABLE aToui[] = {
	{ YOMI("\xC8\xCA\xDE"), 3 }, /* neba */
	{ YOMI("\xC5\xB2\xC4"), 3 }, /* naito */
	{ YOMI("\xC5\xB7\xAC"), 3 }, /* nakya */
	{ YOMI("\xC5\xB8\xC1\xAC"), 4 }, /* nakutya */
	{ YOMI("\xC5\xB8\xC3\xCA"), 4 }, /* nakuteha */
	{ YOMI("\xC5\xB9\xD8\xAC"), 4 }, /* nakerya */
	{ YOMI("\xC5\xB8\xC1\xAC\xB1"), 5 }, /* nakutyaa */
	{ YOMI("\xC5\xB9\xDA\xCA\xDE"), 5 }, /* nakereba */
};
const unsigned short TOUI_NUM = sizeof(aToui) / sizeof(aToui[0]);
YOMI_TABLE aKatei[] = {
	{ YOMI("\xC7\xC4"), 2 }, /* nuto */
	{ YOMI("\xC8\xCA\xDE"), 3 }, /* neba */
	{ YOMI("\xC5\xB2\xC4"), 3 }, /* naito */
	{ YOMI("\xC5\xB7\xAC"), 3 }, /* nakya */
	{ YOMI("\xC5\xB8\xC1\xAC"), 4 }, /* nakutya */
	{ YOMI("\xC5\xB8\xC3\xCA"), 4 }, /* nakuteha */
	{ YOMI("\xC5\xB9\xD8\xAC"), 4 }, /* nakerya */
	{ YOMI("\xC5\xB8\xC1\xAC\xB1"), 5 }, /* nakutyaa */
	{ YOMI("\xC5\xB9\xDA\xCA\xDE"), 5 }, /* nakereba */
};
const unsigned short KATEI_NUM = sizeof(aKatei) / sizeof(aKatei[0]);
const unsigned short cwzNara[] = { 0x306A, 0x3089, 0 };
const unsigned short cwzIke[] = { 0x3044, 0x3051, 0 };
const unsigned char cszNakarouka[] = "\xC5\xB6\xDB\xB3\xB6";
const unsigned char cszNakatta[] = "\xC5\xB6\xAF\xC0";
const unsigned char cszDesu[] = "\xC3\xDE\xBD";
const unsigned char cszDesyo[] = "\xC3\xDE\xBC\xAE";
const unsigned char cszDaro[] = "\xC0\xDE\xDB";

const unsigned short cwzRa[] = { 0x3089, 0 };
const unsigned short cwzSere[] = { 0x305B, 0x308C, 0 };
const unsigned short cwzSasere[] = { 0x3055, 0x305B, 0x308C, 0 };
const unsigned short cwzRare[] = { 0x3089, 0x308C, 0 };
const unsigned short cwzSerare[] = { 0x305B, 0x3089, 0x308C, 0 };
const unsigned short cwzSaserare[] = { 0x3055, 0x305B, 0x3089, 0x308C, 0 };
YOMI_TABLE ReruTable[] = {
	{ YOMI("\xDA"), 1 }, /* re */
	{ YOMI("\xDA\xD9"), 2 }, /* reru */
	{ YOMI("\xDA\xDA"), 2 }, /* rere */
	{ YOMI("\xDA\xDB"), 2 }, /* rero */
	{ YOMI("\xDA\xD6"), 2 }, /* reyo */
};
const unsigned short RERU_TABLE_NUM = sizeof(ReruTable) / sizeof(ReruTable[0]);
