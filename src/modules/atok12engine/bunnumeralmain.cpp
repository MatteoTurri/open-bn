/*
 * CAnalysis: the choice of the words of two numerals (suusi) with their counters (josuusi), that have to be written in
 * the same way and to be of the same field. It is the first choice that SepBunyaMain() tries on a phrase.
 */

#include <stddef.h>

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "bunjosi.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "bunconv.h"
#include "kana.h"
#include "mstrlen.h"

/* BunNumChkMiddleProperty(): what is between two numerals. */
#define NUMMIDDLE_NONE 0
#define NUMMIDDLE_TOUTEN 1 /* the first one ends with a comma */
#define NUMMIDDLE_JOINT 2  /* a phrase that only joins them: a sign, "matawa" (or) */
#define NUMMIDDLE_BUNNO 3  /* the first one ends with "bun no": a fraction */

/* The fields of counters that are compared. */
#define NUMBUNYA_ALL_MAX 30

/* A character of a written form (UCS-2, the low byte first). */
#define UCS_AT(p, c) ((p)[1] == ((c) >> 8) && (p)[0] == ((c) & 0xFF))

/* Chooses the words of a numeral (suusi) and its counter (josuusi) that go with those before them. BUNRESULT_*. */
int CAnalysis::BunNumeralMain()
{
	short result;

	engine->bunConv->use = BUNUSE_NUMERAL;
	if (!BunNumChkProperty())
		return BUNRESULT_NOTHING;
	engine->bunConv->suusishu = BunNumDecideSuusishu();
	if (engine->bunConv->suusishu == SUUSISHU_NONE)
		return BUNRESULT_NOTHING;
	engine->bunConv->bunyaNo = BunNumDecideBunyaNo();
	result = BunNumMatch();
	return result;
}

/*
 * Whether this phrase is the second one of two numerals, one after the other. Each can be a phrase (a noun made of a
 * numeral and a counter) or two, the numeral and the counter; from the last one back, they go to bunConv->info.
 */
int CAnalysis::BunNumChkProperty()
{
	unsigned char firstProp; /* of the numeral before */
	unsigned char lastProp;
	unsigned char otherProp;
	short num;
	short pos; /* from bunyaCur */
	BUN_EACH_INFO next;
	short middle;
	short first;
	unsigned char prop;

	num = 0;
	pos = 0;
	BunInitBunEachInfo(&next);
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur))
		return 0;
	lastProp = BunNumChkHinsi(engine->bunConv->info[num++]);
	if (lastProp == 0)
		return 0;
	if (lastProp == NUMPROP_SUUSI) {
		if (BunSetPosState(&next, engine->bunyaCur + 1) == 1) {
			otherProp = BunNumChkHinsi(&next);
			if (otherProp == NUMPROP_JOSUUSI && engine->bunConv->info[0]->bunsetu->fuzoLen == 0)
				return 0;
		}
	} else if (lastProp == NUMPROP_JOSUUSI) {
		if (BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + --pos) == 1) {
			otherProp = BunNumChkHinsi(engine->bunConv->info[num]);
			if (otherProp == NUMPROP_SUUSI && engine->bunConv->info[num]->bunsetu->fuzoLen == 0) {
				lastProp |= otherProp;
				num++;
				goto chkMiddle;
			} else {
				pos++;
			}
		}
	}
chkMiddle:
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + --pos))
		return 0;
	middle = BunNumChkMiddleProperty(engine->bunConv->info[num]);
	if (middle == NUMMIDDLE_NONE)
		return 0;
	if (middle == NUMMIDDLE_JOINT) {
		pos--;
		engine->bunConv->info[num]->joint = 1;
		/* NOTE: bug: the attached words of a decided phrase (index below 0) are not seen; the same below. */
		if (engine->bunBunsetu[engine->bunyaCur + pos].fuzoLen != 0)
			return 0;
		num++;
	}
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + pos))
		return 0;
	firstProp = BunNumChkHinsi(engine->bunConv->info[num]);
	if (firstProp == 0)
		return 0;
	first = num++;
	if (firstProp == NUMPROP_JOSUUSI) {
		if (BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + pos - 1) == 1) {
			otherProp = BunNumChkHinsi(engine->bunConv->info[num]);
			if (otherProp == NUMPROP_SUUSI && engine->bunBunsetu[engine->bunyaCur + pos - 1].fuzoLen == 0) {
				num++;
				firstProp |= otherProp;
			}
		}
	}
	/* A counter without its numeral has to be something else. */
	if (firstProp == NUMPROP_JOSUUSI) {
		prop = engine->bunConv->info[first]->propAll & ~NUMPROP_JOSUUSI;
		if (!BunNumChkEachProp(engine->bunConv->info[first], prop))
			return 0;
		firstProp = prop;
	}
	if (lastProp == NUMPROP_JOSUUSI) {
		prop = engine->bunConv->info[0]->propAll & ~NUMPROP_JOSUUSI;
		if (!BunNumChkEachProp(engine->bunConv->info[0], prop))
			return 0;
		lastProp = prop;
	}
	if (middle == NUMMIDDLE_BUNNO) {
		if (firstProp == NUMPROP_SUUSI) {
			prop = engine->bunConv->info[first]->propAll & ~NUMPROP_SUUSI;
			if (!BunNumChkEachProp(engine->bunConv->info[first], prop))
				return 0;
			firstProp = prop;
		}
		if (lastProp != NUMPROP_SUUSI) {
			prop = engine->bunConv->info[0]->propAll & ~NUMPROP_SUUSI;
			if (!BunNumChkEachProp(engine->bunConv->info[0], prop))
				return 0;
			lastProp = prop;
		}
	} else {
		/* Of the same kind, but a numeral alone can come before one with its counter. */
		if (firstProp == NUMPROP_BOTH && lastProp == NUMPROP_SUUSI) {
			prop = engine->bunConv->info[first]->propAll & NUMPROP_SUUSI;
			if (BunNumChkEachProp(engine->bunConv->info[first], prop) == 1) {
				firstProp = prop;
				goto chkNum;
			} else {
				prop = engine->bunConv->info[0]->propAll & NUMPROP_BOTH;
				if (BunNumChkEachProp(engine->bunConv->info[0], prop) == 1) {
					lastProp = prop;
					goto chkNum;
				} else {
					return 0;
				}
			}
		}
		if (firstProp == NUMPROP_SUUSI && lastProp == NUMPROP_BOTH) {
			prop = engine->bunConv->info[0]->propAll & NUMPROP_SUUSI;
			if (!BunNumChkEachProp(engine->bunConv->info[0], prop))
				goto chkNum;
			lastProp = prop;
		} else if (firstProp != NUMPROP_SUUSI && lastProp == NUMPROP_SUUSI) {
			return 0;
		}
	}
chkNum:
	if (num > BUNEACH_MAX) /* redundant as written */
		return 0;
	if (num == 2 && lastProp == NUMPROP_BOTH && firstProp == NUMPROP_BOTH
	    && yystrcmp(engine->bunConv->info[0]->yomi, engine->bunConv->info[1]->yomi) == 0)
		return 0;
	engine->bunConv->num = num;
	return 1;
}

/* The kind of numerals (SUUSISHU_*) to write, from those that can not change. */
int CAnalysis::BunNumDecideSuusishu()
{
	short i;
	short suusishu;
	char c;

	suusishu = SUUSISHU_NONE;
	for (i = 0; i < engine->bunConv->num; i++) {
		c = engine->bunConv->info[i]->yomi[0];
		if (c >= '0' && c <= '9')
			return SUUSISHU_NONE;
		/* NOTE: bug: joint is -1 when it is not 1: always true, so without a digit it is SUUSISHU_KANJI. */
		if (engine->bunConv->info[i]->joint)
			continue;
		if (engine->bunConv->info[i]->kind != BUNKIND_FREE && engine->bunConv->info[i]->hinsi & NUMPROP_SUUSI
		    && engine->bunConv->info[i]->suusishu != SUUSISHU_KANJI) {
			engine->bunConv->suusishuFixed = 1;
			return engine->bunConv->info[i]->suusishu;
		}
		if (engine->bunConv->info[i]->bunsetu->hyokiNo & HYOKINO_SUUSI) {
			engine->bunConv->suusishuFixed = 1;
			engine->bunConv->info[i]->kind = BUNKIND_FIXED;
			return engine->bunConv->info[i]->suusishu;
		}
		if (engine->bunConv->info[i]->suusishu == SUUSISHU_ZEN
		    || engine->bunConv->info[i]->suusishu == SUUSISHU_HAN)
			suusishu = engine->bunConv->info[i]->suusishu;
	}
	engine->bunConv->suusishuFixed = 0;
	if (suusishu != SUUSISHU_NONE)
		return suusishu;
	return SUUSISHU_KANJI;
}

/* The field of the counters: the one that can not change, or else the last one that was used. */
unsigned char CAnalysis::BunNumDecideBunyaNo()
{
	short i;
	short bunsetuNo;
	HTBL2 *bunsetu;
	unsigned char bunyaNo[BUNEACH_MAX];
	unsigned char no;
	short num;
	short n;
	short k;

	num = 0;
	if (engine->bunConv->bunyaFixed) /* redundant as written */
		return engine->bunConv->bunyaNo;
	m0string(bunyaNo, sizeof(bunyaNo));
	engine->bunConv->bunyaFixed = 0; /* redundant as written */
	for (i = 0; i < engine->bunConv->num; i++) {
		if (engine->bunConv->info[i]->joint) /* NOTE: bug: always true, as above: it returns 0 */
			continue;
		bunsetuNo = engine->bunConv->info[i]->bunsetuNo; /* redundant as written */
		bunsetu = engine->bunConv->info[i]->bunsetu;
		no = BunNumChkBunyaNo(bunsetu->bunya, bunsetu->bunyaSize);
		if (no != 0) {
			if (engine->bunConv->info[i]->kind != BUNKIND_FREE) {
				engine->bunConv->bunyaFixed = 1;
				return no;
			} else {
				bunyaNo[num++] = no;
			}
		}
	}
	for (n = 0; n < engine->numBunyaNum; n++) {
		for (k = 0; k < num; k++) {
			if (bunyaNo[k] == engine->numBunya[n])
				return bunyaNo[k];
		}
	}
	return bunyaNo[0];
}

/* Chooses the words. What follows BunNumMatchDefault() is never reached, since that always returns 1. */
int CAnalysis::BunNumMatch()
{
	if (BunNumMatchDefault() == 1)
		return BUNRESULT_DEFAULT;
	if (!BunNumChkJikoho() && !BunNumMatchJikoho())
		return BUNRESULT_NOT_FOUND;
	if (!BunNumExchangeKoho())
		return BUNRESULT_NG;
	return BUNRESULT_CHANGED;
}

/* Whether the words that the phrases have go together: then they are taken as chosen. */
int CAnalysis::BunNumMatchDefault()
{
	short i;
	short ok;

	ok = 1;
	for (i = 0; i < engine->bunConv->num; i++) {
		/* NOTE: bug: joint is -1 when it is not 1: always true, any words go together; the same below. */
		if (engine->bunConv->info[i]->joint) {
			engine->bunConv->info[i]->jikohoNo = JIKOHO_DEFAULT;
			engine->bunConv->info[i]->kind = BUNKIND_FIXED;
		} else if (!BunNumChkEachBunsetu(engine->bunConv->info[i])) {
			ok = 0;
		} else {
			engine->bunConv->info[i]->jikohoNo = JIKOHO_DEFAULT;
		}
	}
	if (ok == 1) {
		for (i = 0; i < engine->bunConv->num; i++) {
			engine->bunConv->info[i]->bunsetu->bunyaSet = 1;
			engine->bunConv->info[i]->kind = BUNKIND_FIXED;
			if (engine->bunConv->info[i]->joint)
				engine->bunConv->info[i]->bunsetu->bunyaSet = 0;
		}
	}
	return ok;
}

/* Looks for a candidate that is right for each phrase. Returns 0 if one has none. */
int CAnalysis::BunNumChkJikoho()
{
	short i;
	short ok;

	ok = 1;
	for (i = 0; i < engine->bunConv->num; i++) {
		if (engine->bunConv->info[i]->jikohoNo == JIKOHO_DEFAULT)
			continue;
		if (engine->bunConv->info[i]->searched == 0 && engine->bunConv->info[i]->kind == BUNKIND_FREE) {
			if ((engine->bunConv->info[i]->kind == BUNKIND_FREE /* redundant as written; the same below */
			        && engine->bunCatSet[engine->bunConv->info[i]->bunsetuNo])
			    || (engine->bunConv->info[i]->kind == BUNKIND_FREE
			        && engine->bunConv->info[i]->bunsetu->bunyaSet)) {
				engine->bunConv->info[i]->kind = BUNKIND_FIXED;
				if (engine->bunConv->bunyaNo != engine->bunConv->info[i]->bunyaNo)
					ok = 0;
				if (engine->bunConv->suusishu != engine->bunConv->info[i]->suusishu)
					ok = 0;
				continue;
			}
			engine->bunConv->info[i]->stemKind = 0;
			if (!BunDicSearchSetInfo(engine->bunConv->info[i], BUNSTEM_DEFAULT))
				ok = 0;
			else if ((engine->bunConv->info[i]->jikohoNum =
			                 BunDicGetJikoho(engine->bunConv->info[i], BUNSTEM_DEFAULT))
			    == 0)
				ok = 0;
			else
				engine->bunConv->info[i]->searched |= BUNSTEM_DEFAULT;
		}
		if (!BunNumExamJikoho(engine->bunConv->info[i]))
			ok = 0;
	}
	return ok;
}

/* The same with other numerals and with the fields of the other candidates. */
int CAnalysis::BunNumMatchJikoho()
{
	unsigned char bunyaNo[NUMBUNYA_ALL_MAX];
	short i;
	short num;
	short n;

	for (n = 0; n < engine->bunConv->num; n++) {
		if (engine->bunConv->info[n]->kind == BUNKIND_FREE) /* redundant as written */
			engine->bunConv->info[n]->jikohoNo = JIKOHO_NONE;
		else
			engine->bunConv->info[n]->jikohoNo = JIKOHO_NONE;
	}
	m0string(bunyaNo, sizeof(bunyaNo));
	if (engine->bunConv->suusishuFixed == 0 && engine->bunConv->suusishu == SUUSISHU_ZEN) {
		engine->bunConv->suusishu = SUUSISHU_KANJI;
		if (BunNumChkJikoho() == 1)
			return 1;
	}
	if (engine->bunConv->bunyaFixed || (num = BunNumCollectBunno(bunyaNo)) == 0)
		return 0;
	for (i = 0; i < num; i++) {
		if (bunyaNo[i] == 0) /* redundant as written */
			continue;
		engine->bunConv->bunyaNo = bunyaNo[i];
		if (BunNumChkJikoho() == 1)
			return 1;
	}
	return 0;
}

/* Gives to the phrases the candidates that were found. */
int CAnalysis::BunNumExchangeKoho()
{
	short i;
	BUN_EACH_INFO *info;

	for (i = 0; i < engine->bunConv->num; i++) {
		info = engine->bunConv->info[i];
		if (info->joint) /* always true: see BunNumMatchDefault() */
			continue;
		if (info->kind == BUNKIND_DEC)
			break;
		if (info->jikohoNo == JIKOHO_DEFAULT) {
			info->bunsetu->bunyaSet = 1;
			info->kind = BUNKIND_FIXED;
			continue;
		}
		if (info->kind == BUNKIND_FIXED)
			continue;
		if (!BunDicChgMentionInfo(info))
			return 0;
		else
			info->bunsetu->bunyaSet = 1;
	}
	return 1;
}

/* Takes the word for a numeral, a counter or both. Returns NUMPROP_*, 0 if it is none of them. */
unsigned char CAnalysis::BunNumChkHinsi(BUN_EACH_INFO *info)
{
	unsigned char prop;

	prop = 0;
	if (info->kind == BUNKIND_FREE && info->bunsetu->bunyaSize >= BUNREC_FIRST) {
		if (info->bunsetu->bunya[0] & BUNWORD_SUSHI)
			prop |= NUMPROP_SUUSI;
		if (info->bunsetu->bunya[0] & BUNWORD_SUSHI_JOSUSHI)
			prop |= NUMPROP_BOTH;
		if (info->bunsetu->bunya[0] & BUNWORD_JOSUSHI)
			prop |= NUMPROP_JOSUUSI;
	}
	if (info->bunsetu->kakari == KAKARI_SUUSI || info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		info->prop = NUMPROP_SUUSI;
	else if (info->bunsetu->bunyaSize >= BUNREC_FIRST
	    && (info->bunsetu->kakari == KAKARI_JOSUUSI || info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI))
		info->prop = NUMPROP_JOSUUSI;
	else if (info->bunsetu->bunyaSize >= BUNREC_FIRST && info->bunsetu->bunya[0] & BUNWORD_SUSHI_JOSUSHI
	    && BunNumChkBunyaNo(info->bunsetu->bunya, info->bunsetu->bunyaSize))
		info->prop = NUMPROP_BOTH;
	else if (prop & NUMPROP_SUUSI)
		info->prop = NUMPROP_SUUSI;
	else if (prop & NUMPROP_JOSUUSI)
		info->prop = NUMPROP_JOSUUSI;
	else if (prop & NUMPROP_BOTH)
		info->prop = NUMPROP_BOTH;
	info->propAll = prop;
	if (!BunNumChkEachProp(info, info->prop))
		return 0;
	return info->prop;
}

/* What the phrase is between two numerals: NUMMIDDLE_*. */
int CAnalysis::BunNumChkMiddleProperty(BUN_EACH_INFO *info)
{
	unsigned char *hyoki;
	unsigned char *yomi;
	short *hyokiPos;
	short *yomiPos;
	short no;

	if (info->kind != BUNKIND_DEC) {
		hyoki = engine->bunHyoki;
		yomi = engine->yomiBuf;
		hyokiPos = engine->bunHyokiPos;
		yomiPos = engine->yomiPos;
	} else {
		hyoki = engine->decHyoki;
		yomi = engine->decYomi;
		hyokiPos = engine->decHyokiPos;
		yomiPos = engine->decYomiPos;
	}
	no = info->bunsetuNo;
	if (info->bunsetu->fuzoLen == 1
	    && ((info->kind != BUNKIND_DEC && no + 1 < engine->bunsetuNum)
	        || (info->kind == BUNKIND_DEC && no < engine->decBunsetuNum /* redundant as written */))
	    && IS_TOUTEN(yomi[yomiPos[no + 1] - 1]))
		return NUMMIDDLE_TOUTEN;
	if (info->bunsetu->hyokiSize == 2 && info->bunsetu->fuzoLen == 0
	    && (UCS_AT(&hyoki[hyokiPos[no]], UCS_NAKATEN) || UCS_AT(&hyoki[hyokiPos[no]], UCS_HAN_NAKATEN)))
		return NUMMIDDLE_JOINT;
	if (&yomi[yomiPos[no + 1]] - &yomi[yomiPos[no]] == 1 && IS_TOUTEN(yomi[yomiPos[no]]))
		return NUMMIDDLE_JOINT;
	/* "bun no" at the end */
	if (yomi[yomiPos[no + 1] - 4] == KANA_FU && yomi[yomiPos[no + 1] - 3] == KANA_DAKUTEN
	    && yomi[yomiPos[no + 1] - 2] == KANA_N && yomi[yomiPos[no + 1] - 1] == KANA_NO)
		return NUMMIDDLE_BUNNO;
	if (((info->bunsetu->hyokiSize == 6 && info->bunsetu->fuzoLen == 0)
	        || (info->bunsetu->hyokiSize == 4 && info->bunsetu->fuzoLen == 1))
	    && IS_MATAWA_KANA(hyoki, hyokiPos[no]))
		return NUMMIDDLE_JOINT;
	if (((info->bunsetu->hyokiSize == 4 && info->bunsetu->fuzoLen == 0)
	        || (info->bunsetu->hyokiSize == 2 && info->bunsetu->fuzoLen == 1))
	    && IS_MATAWA_KANJI(hyoki, hyokiPos[no]))
		return NUMMIDDLE_JOINT;
	else
		return NUMMIDDLE_NONE;
}

/* Takes the phrase for prop (NUMPROP_*) and finds its numerals and the field of its counter. */
int CAnalysis::BunNumChkEachProp(BUN_EACH_INFO *info, unsigned char prop)
{
	HTBL2 *bunsetu;
	unsigned char *hyoki;
	short *hyokiPos;
	short no;

	if (prop == 0)
		return 0;
	if (info->kind != BUNKIND_DEC) {
		hyoki = engine->bunHyoki;
		hyokiPos = engine->bunHyokiPos;
	} else {
		hyoki = engine->decHyoki;
		hyokiPos = engine->decHyokiPos;
	}
	no = info->bunsetuNo;
	bunsetu = info->bunsetu;
	info->prop = prop;
	info->hinsi = bunsetu->hinsi[HINPOS_MEISHI] & (ANLHIN_MEISHI_FUTSU | ANLHIN_SUSHI | ANLHIN_JOSUSHI);
	if (prop == NUMPROP_SUUSI) {
		if (info->hinsi & NUMPROP_SUUSI)
			info->suusishu = BunNumChkSuusishu(&hyoki[hyokiPos[no]]);
		else
			info->suusishu = SUUSISHU_NONE;
		info->bunyaNo = 0;
	} else if (prop == NUMPROP_JOSUUSI) {
		info->suusishu = SUUSISHU_NONE;
		info->bunyaNo = BunNumChkBunyaNo(bunsetu->bunya, bunsetu->bunyaSize);
	} else if (prop == NUMPROP_BOTH) {
		if (info->hinsi & NUMPROP_BOTH)
			info->suusishu = BunNumChkSuusishu(&hyoki[hyokiPos[no]]);
		else
			info->suusishu = SUUSISHU_NONE;
		info->bunyaNo = BunNumChkBunyaNo(bunsetu->bunya, bunsetu->bunyaSize);
	}
	return 1;
}

/* The kind of the numeral that begins a written form, after the character (kanji) "dai" of the ordinals: SUUSISHU_*. */
short CAnalysis::BunNumChkSuusishu(unsigned char *hyoki)
{
	unsigned short c;

	c = hyoki[1] << 8;
	c = c + hyoki[0];
	if (c == 0x7B2C && (hyoki[2] != 0 || hyoki[3] != 0)) {
		c = hyoki[3] << 8;
		c = c + hyoki[2];
	}
	if (c >= UCS_ZEN('0') && c <= UCS_ZEN('9')) {
		return SUUSISHU_ZEN;
	} else if (c >= 0x2460 && c <= 0x2473) { /* 1 to 20 in a circle */
		return SUUSISHU_MARU;
	} else if (c >= 0x2160 && c <= 0x2169) { /* I to X */
		return SUUSISHU_ROMA_UPPER;
	} else if (c >= 0x2170 && c <= 0x2179) { /* i to x */
		return SUUSISHU_ROMA_LOWER;
	} else if (c >= '0' && c <= '9') {
		return SUUSISHU_HAN;
	} else {
		switch (c) {
		case 0x30BC: /* the first syllable of "zero" */
		case 0x4E00: /* 1 */
		case 0x4E8C:
		case 0x4E09:
		case 0x56DB:
		case 0x4E94:
		case 0x516D:
		case 0x4E03:
		case 0x516B:
		case 0x4E5D: /* 9 */
		case 0x5341: /* 10 */
		case 0x767E: /* 100 */
		case 0x5343: /* 1,000 */
		case 0x4E07: /* 10,000 */
		case 0x5104: /* 100 millions */
		case 0x5146: /* 10^12 */
		case 0x96F6: /* zero */
		case 0x4F55: /* nan: how many */
		case 0x5E7E: /* iku: the same */
		case 0x6570: /* suu: some */
			return SUUSISHU_KANJI;
		}
	}
	return SUUSISHU_NONE;
}

/* Finds the first candidate with the numeral and the field of bunConv. */
int CAnalysis::BunNumExamJikoho(BUN_EACH_INFO *info)
{
	short i;
	BUN_JIKOHO_TBL *jikoho;

	if (info->joint) /* always true: see BunNumMatchDefault() */
		return 1;
	if (info->kind != BUNKIND_FREE) {
		if (!BunNumChkEachBunsetu(info))
			return 0;
		info->jikohoNo = JIKOHO_DEFAULT;
		return 1;
	}
	for (i = 0; i < info->jikohoNum; i++) {
		if (!info->jikoho)
			return 0;
		jikoho = &info->jikoho[i];
		if (info->prop == NUMPROP_SUUSI) {
			if (jikoho->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
			    && engine->bunConv->suusishu == BunNumChkSuusishu((unsigned char *)jikoho->hyoki)) {
				info->jikohoNo = i;
				return 1;
			}
		} else if (info->prop == NUMPROP_JOSUUSI) {
			if (engine->bunConv->bunyaNo == 0)
				return 0;
			if (jikoho->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI
			    && engine->bunConv->bunyaNo == BunNumChkBunyaNo(jikoho->bunya, jikoho->bunyaSize)) {
				info->jikohoNo = i;
				return 1;
			}
			if (engine->bunConv->bunyaNo == BUNYA_JOSUUSI_ANY
			    && jikoho->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI
			    && BunNumChkBunyaNo(jikoho->bunya, jikoho->bunyaSize)) {
				info->jikohoNo = i;
				return 1;
			}
		} else if (info->prop == NUMPROP_BOTH) {
			if (engine->bunConv->bunyaNo == 0)
				return 0;
			if (engine->bunConv->suusishu == BunNumChkSuusishu((unsigned char *)jikoho->hyoki)
			    && engine->bunConv->bunyaNo == BunNumChkBunyaNo(jikoho->bunya, jikoho->bunyaSize)) {
				info->jikohoNo = i;
				return 1;
			}
			if (engine->bunConv->bunyaNo == BUNYA_JOSUUSI_ANY
			    && BunNumChkBunyaNo(jikoho->bunya, jikoho->bunyaSize)) {
				info->jikohoNo = i;
				return 1;
			}
		}
	}
	return 0;
}

/* Whether the word that the phrase has is the one that bunConv wants. */
int CAnalysis::BunNumChkEachBunsetu(BUN_EACH_INFO *info)
{
	if (!(info->prop & info->hinsi))
		return 0;
	if ((info->prop == NUMPROP_SUUSI || info->prop == NUMPROP_BOTH) && engine->bunConv->suusishu != info->suusishu)
		return 0;
	if (info->prop == NUMPROP_JOSUUSI || info->prop == NUMPROP_BOTH) {
		if (engine->bunConv->bunyaNo == 0)
			return 0;
		if (!BunNumChkBunyaNo(info->bunsetu->bunya, info->bunsetu->bunyaSize))
			return 0;
		if (engine->bunConv->bunyaNo != info->bunyaNo)
			return 0;
	}
	return 1;
}

/* The field of the counter, the last one of the fields of a word; 0 if there is none. */
unsigned char CAnalysis::BunNumChkBunyaNo(unsigned char *bunya, unsigned char size)
{
	if (size > BUNREC_FIRST && bunya[size - BUNREC_SIZE + BUNREC_POINT] & BUNPOINT_NUMERAL) {
		if (!IS_JOSUUSI_BUNYA(bunya[size - BUNREC_SIZE]))
			return 0;
		if (bunya[size - BUNREC_SIZE + BUNREC_USE] & BUNUSE_NUMERAL)
			return bunya[size - BUNREC_SIZE];
	}
	return 0;
}

/* The fields of the counters of all the phrases and of all their candidates, each one once. Returns how many. */
short CAnalysis::BunNumCollectBunno(unsigned char *bunyaNo)
{
	short i;
	short k;
	short num;
	unsigned char all[NUMBUNYA_ALL_MAX + 2];
	unsigned char no;
	BUN_JIKOHO_TBL *jikoho;
	short bunyaNum;
	short m;
	short n;
	short isNew;

	m0string(all, sizeof(all));
	num = 0;
	for (i = 0; i < engine->bunConv->num; i++) {
		if (engine->bunConv->info[i]->bunyaNo != 0)
			all[num++] = engine->bunConv->info[i]->bunyaNo;
	}
	for (i = 0; i < engine->bunConv->num; i++) {
		for (k = 0; k < engine->bunConv->info[i]->jikohoNum; k++) {
			if (!engine->bunConv->info[i]->jikoho)
				break;
			jikoho = &engine->bunConv->info[i]->jikoho[k];
			no = BunNumChkBunyaNo(jikoho->bunya, jikoho->bunyaSize);
			if (no != 0) {
				if (num - 1 >= NUMBUNYA_ALL_MAX)
					goto collected;
				all[num++] = no;
			}
		}
	}
collected:
	if (num == 0)
		return 0;
	n = 0;
	m = 0; /* redundant as written */
	bunyaNum = 0;
	for (; n < num; n++) {
		isNew = 1;
		for (m = 0; m < bunyaNum; m++) {
			if (all[n] == bunyaNo[m]) {
				isNew = 0;
				break;
			}
		}
		if (isNew)
			bunyaNo[bunyaNum++] = all[n];
	}
	num = bunyaNum;
	return num;
}
