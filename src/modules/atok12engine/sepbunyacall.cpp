/*
 * CAnalysis: the choice of the words by their field (bunya), the last step when all the reading has been converted: it
 * goes through the phrases, each with those before it, and tries the numerals, the parallel words and the field of the
 * text.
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

/* Chooses by field the words of all the phrases, if none of them is decided yet. */
void CAnalysis::SepBunyaCall()
{
	if (engine->henkanMode == HENKANMODE_BUNSETU || engine->henkanMode == HENKANMODE_AUTO) {
		engine->bunHyokiSize = &engine->hyokiSize;
		engine->bunHyoki = engine->hyokiBuf;
		engine->bunHyokiPos = engine->hyokiPos;
		engine->bunBunsetu = engine->bunsetu;
		engine->bunCatSet = engine->catSet;
		if (engine->bunsetuStart == 0) {
			engine->bunConv = new BUN_CONV;
			BunInitBunConv();
			for (engine->bunyaCur = engine->bunsetuStart; engine->bunyaCur < engine->bunsetuNum;
			    engine->bunyaCur++)
				SepBunyaMain();
			BunDelJikoho();
			delete engine->bunConv;
		}
	}
}

/* Returns 1 if the word of the phrase bunyaCur has been chosen by its field. */
int CAnalysis::SepBunyaMain()
{
	short result;

	result = BUNRESULT_NOTHING; /* redundant as written */
	if (!BunShiftEachInfo())
		return 0;
	result = BunNumeralMain();
	if (result == BUNRESULT_DEFAULT || result == BUNRESULT_CHANGED)
		return 1;
	result = BunParallelMain();
	if (result == BUNRESULT_DEFAULT || result == BUNRESULT_CHANGED)
		return 1;
	result = BunNormalMain();
	if (result == BUNRESULT_DEFAULT || result == BUNRESULT_CHANGED)
		return 1;
	return 0;
}

void CAnalysis::BunInitBunConv()
{
	short i;

	for (i = 0; i < BUNEACH_MAX; i++) {
		engine->bunConv->info[i] = &engine->bunConv->each[i];
		BunInitBunEachInfo(engine->bunConv->info[i]);
	}
	engine->bunConv->num = 0;
	engine->bunConv->suusishu = SUUSISHU_NONE;
	engine->bunConv->suusishuFixed = 0;
	engine->bunConv->bunyaNo = 0;
	engine->bunConv->bunyaFixed = 0;
	engine->bunConv->pairNo = 1;
	engine->bunConv->use = 0;
}

void CAnalysis::BunDelJikoho()
{
	short i;

	for (i = 0; i < BUNEACH_MAX; i++) {
		if (engine->bunConv->info[i]->jikoho)
			delete engine->bunConv->info[i]->jikoho;
	}
}

/* Goes to the phrase bunyaCur. What is known of those before it moves by a place: the last one is info[1]. */
int CAnalysis::BunShiftEachInfo()
{
	BUN_EACH_INFO *last;
	short i;

	engine->bunBunsetu[engine->bunyaCur].bunyaSet = 0;
	engine->bunConv->num = 0;
	engine->bunConv->suusishu = SUUSISHU_NONE;
	engine->bunConv->suusishuFixed = 0;
	engine->bunConv->bunyaNo = 0;
	engine->bunConv->bunyaFixed = 0;
	engine->bunConv->pairNo = 1;
	engine->bunConv->use = 0;
	if (engine->bunConv->info[0]->state == BUNSTATE_NONE) {
		if (!BunSetPosState(engine->bunConv->info[0], engine->bunyaCur))
			return 0;
		return 1;
	}
	last = engine->bunConv->info[BUNEACH_MAX - 1];
	for (i = BUNEACH_MAX - 2; i >= 0; i--)
		engine->bunConv->info[i + 1] = engine->bunConv->info[i];
	engine->bunConv->info[0] = last;
	if (engine->bunConv->info[0]->jikoho)
		delete engine->bunConv->info[0]->jikoho;
	if (!BunSetPosState(engine->bunConv->info[0], engine->bunyaCur))
		return 0;
	return 1;
}

/* Takes the phrase `no`; a negative number counts back from the last phrase that is decided. */
int CAnalysis::BunSetPosState(BUN_EACH_INFO *info, short no)
{
	/* NOTE: bug: with 5 decided phrases one of them can have the number of the new phrase and stay in its place. */
	if (no == info->bunsetuNo && info->state >= BUNSTATE_ALL && info->yomiOk == 1)
		return 1;
	BunInitBunEachInfo(info);
	if (no >= 0) {
		if (no >= engine->bunsetuNum)
			return 0;
		info->bunsetuNo = no;
		info->bunsetu = &engine->bunBunsetu[no];
		if (engine->bunBunsetu[no].bunyaSet || engine->bunCatSet[no])
			info->kind = BUNKIND_FIXED;
		else
			info->kind = BUNKIND_FREE;
	} else if (engine->decEnable && engine->decBunsetuNum > 0) {
		info->bunsetuNo = engine->decBunsetuNum + no;
		info->kind = BUNKIND_DEC;
		info->bunsetu = &engine->decBunsetu[engine->decBunsetuNum + no];
	} else {
		return 0;
	}
	info->state = BUNSTATE_POS;
	if (info->bunsetu->bunyaSize % BUNREC_SIZE != 0 || info->bunsetu->bunyaSize > BUNYA_SIZE_MAX)
		info->bunsetu->bunyaSize = 0;
	if (!BunChkYomi(info))
		return 0;
	info->state = BUNSTATE_YOMI;
	if (!BunChkStemLen(info))
		return 0;
	info->state = BUNSTATE_ALL;
	return 1;
}

void CAnalysis::BunInitBunEachInfo(BUN_EACH_INFO *info)
{
	info->bunsetu = NULL;
	info->bunsetuNo = -1;
	info->kind = 0;
	info->joint = -1;
	info->stemKind = 0;
	info->stemDiff = 0;
	info->yomiOk = 0;
	info->yomi[0] = 0;
	info->searched = 0;
	info->state = BUNSTATE_NONE;
	info->jikoho = NULL;
	info->jikohoNum = 0;
	info->jikohoNumDefault = 0;
	info->jikohoNo = JIKOHO_NONE;
	info->propAll = 0;
	info->prop = 0;
	info->hinsi = 0;
	info->bunyaNo = 0;
	info->suusishu = SUUSISHU_NONE;
}

/* Copies the reading (yomi) of the word. Returns 0 if its word is not to be chosen by field. */
int CAnalysis::BunChkYomi(BUN_EACH_INFO *info)
{
	unsigned char ngYomi[62];
	unsigned char *yomi;
	short *yomiPos;
	int i;
	int n;
	int ng;
	int no;
	register int start;
	register int end;

	if (info->kind == BUNKIND_DEC) {
		no = info->bunsetuNo;
		yomi = engine->decYomi;
		yomiPos = engine->decYomiPos;
	} else {
		no = info->bunsetuNo;
		yomi = engine->yomiBuf;
		yomiPos = engine->yomiPos;
	}
	start = yomiPos[no];
	end = yomiPos[no + 1] - info->bunsetu->fuzoLen;
	if (info->stemKind == BUNSTEM_CHANGED) {
		end += info->stemDiff;
		if (end < 0 || end > engine->yomiPos[no + 1])
			return 0;
	}
	for (i = start, n = 0; i < end; i++, n++) {
		/* NOTE: bug: those of a decided phrase are in decYomiAttr. */
		if (*(engine->yomiAttrBuf + i) & YOMI_FIXED) {
			info->yomiOk = 0;
			return 0;
		}
		info->yomi[n] = yomi[i];
	}
	info->yomi[n] = 0;
	/* The readings whose word was chosen by field and the user did not want: SetBunyaNGYomi(). */
	for (ng = 0; ng < bunNgNum; ng++) {
		copynum(bunNgPos[ng + 1] - bunNgPos[ng], &bunNgYomi[bunNgPos[ng]], ngYomi);
		ngYomi[bunNgPos[ng + 1] - bunNgPos[ng]] = 0;
		if (yystrcmp(info->yomi, ngYomi) == 0) {
			info->yomiOk = 0;
			return 0;
		}
	}
	info->yomiOk = 1;
	return 1;
}

/*
 * Some words can be with a particle (josi) or without it, as "asu" and "asu wa": finds if the phrase has the particle
 * in its word or in the words attached to it. It always returns 1.
 */
int CAnalysis::BunChkStemLen(BUN_EACH_INFO *info)
{
	const unsigned char *josi[BUNJOSI_KOSU] = { BUNJOSI_GA, BUNJOSI_TO, BUNJOSI_NI, BUNJOSI_MO, BUNJOSI_KA,
		BUNJOSI_DA, BUNJOSI_NO, BUNJOSI_HA, BUNJOSI_KARA, BUNJOSI_NA, BUNJOSI_NE };
	short bunsetuNo;
	short no;
	short len;
	short i;
	short state;

	if (info->state >= BUNSTATE_ALL) /* redundant as written */
		return 1;
	info->stemKind = BUNSTEM_DEFAULT;
	info->state = BUNSTATE_ALL;
	state = info->state; /* redundant as written */
	bunsetuNo = info->bunsetuNo;
	if (info->kind == BUNKIND_FREE && info->bunsetu->bunyaSize >= BUNREC_FIRST)
		no = info->bunsetu->bunya[1] & BUNSUFFIX_NO_MASK;
	else
		no = 0;
	if (!(no > 0 && no <= BUNJOSI_KOSU))
		return 1;
	len = mstrlen(josi[no - 1]);
	if (!(info->bunsetu->bunya[1] & BUNSUFFIX_ADD)) {
		info->stemKind = BUNSTEM_BOTH;
		info->stemDiff = -len;
		return 1;
	} else {
		if (len > info->bunsetu->fuzoLen)
			return 1;
		for (i = 0; i < len; i++) {
			if (josi[no - 1][i]
			    != engine->yomiBuf[engine->yomiPos[bunsetuNo + 1] - info->bunsetu->fuzoLen + i])
				return 1;
		}
		if (len < info->bunsetu->fuzoLen
		    && (engine->yomiBuf[engine->yomiPos[bunsetuNo + 1] - info->bunsetu->fuzoLen + len] == KANA_DAKUTEN
		        || engine->yomiBuf[engine->yomiPos[bunsetuNo + 1] - info->bunsetu->fuzoLen + len]
		            == KANA_HANDAKUTEN))
			return 1;
		info->stemKind = BUNSTEM_BOTH;
		info->stemDiff = len;
		return 1;
	}
	info->state = state; /* redundant as written; the same below */
	return 0;
}
