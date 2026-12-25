/*
 * CAnalysis: the new examination of a phrase and the predicate that it depends on (kakari, uke), "coffee wo" and
 * "nomu". It looks for a word of each one that are together in a category and gives them to the two phrases. SepAgain()
 * runs it for each sentence, and CSiji compares its words with the same functions.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constsiji.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "mstrlen.h"
#include "siji.h"

/* 1 = something was found in the sentence: in the parts between the commas, or in all of it. */
int CAnalysis::AgnKkrMain()
{
	short found = 0;
	short i;

	for (i = 0; agnTotenPos[i] != -1; i++) {
		if (i == 0)
			agnLocalStart = agnScopeStart;
		else
			agnLocalStart = agnTotenPos[i - 1] + 1;
		agnLocalEnd = agnTotenPos[i];
		if (agnLocalEnd < agnActiveStart)
			continue;
		if (agnLocalEnd - agnLocalStart >= 2) {
			if (AgnKkrLocal() == 1) {
				found = 1;
				continue; /* redundant as written; the same below */
			}
		} else {
			continue;
		}
	}
	if (agnScopeEnd - agnScopeStart >= 2 /* redundant as written */ && agnTotenPos[1] != -1) {
		if (AgnKkrGlobal() == 1)
			found = 1;
	}
	return found;
}

/*
 * In the part between two commas: each phrase that can be a predicate, with those before it from the nearest one, but
 * not with the one next to it.
 */
int CAnalysis::AgnKkrLocal()
{
	short kakari;
	short uke;
	short last;

	if (AgnSetYogenPos(&agnYogenPos, &agnYogenPos2, agnLocalStart, agnLocalEnd) != 1)
		return 0;
	if (agnYogenPos2 != -1)
		last = agnYogenPos2;
	else
		last = agnYogenPos;

	for (uke = agnActiveStart; uke <= last; uke++) {
		if (agnBunsetu[uke].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2)) {
			if (uke - agnLocalStart < 2)
				continue;
			for (kakari = uke - 2; kakari >= agnLocalStart; kakari--) {
				if ((agnBunsetu[kakari].kugiri & AGNKUGIRI_TOUTEN)
				    || (agnBunsetu[kakari + 1].kugiri & AGNKUGIRI_TOUTEN_ONLY))
					continue;
				if (agnBunsetu[kakari].kakari & (AGNKAKARI_JOSI | AGNKAKARI_JOSI_2)) {
					if (AgnKkrChkLocal(kakari, uke) != 1)
						continue;
					if (AgnKkrMatMain(kakari, uke) == 1)
						return 1;
				}
			}
		}
	}
	return 0;
}

/* Whether the phrase can depend on that predicate, from what is between them. */
int CAnalysis::AgnKkrChkLocal(short kakari, short uke)
{
	if (uke - kakari < 2) /* redundant as written */
		return 0;
	if (AgnChkKkrJosi(kakari + 1, uke - 1, agnBunsetu[kakari].josi & CATJOSI_CASE) != 1)
		return 0;
	if (AgnChkDosiNotRentai(kakari, uke) != 1)
		return 0;
	if (AgnChkNextWord(kakari, uke) != 1)
		return 0;

	if (agnBunsetu[uke].catPos == 0 && !(agnBunsetu[kakari + 1].catPos & CATPOS_PREV)
	    && !(agnBunsetu[kakari + 2].catPos & CATPOS_PREV2)) {
		/* What has the particle "ha" goes with the last predicate. */
		if ((agnBunsetu[kakari].josi & CATJOSI_HA) && uke != agnYogenPos && uke != agnYogenPos2)
			return 0;
		if (uke - kakari >= 3)
			return 1;
		if (uke - kakari == 2 /* redundant as written; the same below */ && uke == agnActiveStart)
			return 1;
		if (uke - kakari == 2 && (agnBunsetu[uke].uke & AGNUKE_SAHEN))
			return 1;
		return 0;
	}

	/* The predicate is in a category already, but with its subject: "watasi ga", a human being. */
	if (uke == agnYogenPos && !(agnBunsetu[kakari + 1].catPos & CATPOS_PREV)
	    && !(agnBunsetu[kakari + 2].catPos & CATPOS_PREV2)
	    && (agnBunsetu[kakari].josi & (CATJOSI_WO | CATJOSI_NI))) {
		if ((agnBunsetu[uke - 1].josi & CATJOSI_GA) && (agnBunsetu[uke].catPos & CATPOS_PREV)
		    && AgnChkImiHumanAll(uke - 1) == 1)
			return 1;
		if (uke - kakari >= 3 && (agnBunsetu[uke - 2].josi & CATJOSI_GA)
		    && (agnBunsetu[uke].catPos & CATPOS_PREV2) && AgnChkImiHumanAll(uke - 2) == 1)
			return 1;
		return 0;
	}
	return 0;
}

/* In all the sentence: the phrase before the last comma, with the last predicate. */
int CAnalysis::AgnKkrGlobal()
{
	short i;
	short kakari;
	short num;

	if (AgnSetYogenPos(&agnYogenPos, &agnYogenPos2, agnScopeStart, agnScopeEnd) != 1)
		return 0;
	for (num = 1; agnTotenPos[num] != -1; num++)
		;
	i = num - 1;
	if (i == 0) /* redundant as written */
		return 0;

	kakari = agnTotenPos[i - 1];
	if (kakari > 0 && (agnBunsetu[kakari].kugiri & AGNKUGIRI_TOUTEN_ONLY) && agnBunsetu[kakari - 1].kugiri == 0)
		kakari--;
	if (agnYogenPos - kakari < 2)
		return 0;
	if (AgnChkKkrJosi(kakari + 1, agnYogenPos - 1, agnBunsetu[kakari].josi & CATJOSI_CASE) != 1)
		return 0;
	if ((agnBunsetu[kakari].kakari & (AGNKAKARI_JOSI | AGNKAKARI_JOSI_2))
	    && (agnBunsetu[agnYogenPos].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2))
	    && agnBunsetu[agnYogenPos].catPos == 0 && AgnKkrMatMain(kakari, agnYogenPos) == 1)
		return 1;
	return 0;
}

/* Compares the two phrases, first with the word that the phrase has and then with its second candidate: CATRES_*. */
int CAnalysis::AgnKkrMatMain(short kakari, short uke)
{
	short res;
	short result;

	AgnKkrMatInit(kakari, uke);
	result = CATRES_NONE;
	/* With only JOSI_2 too: AgnKkrGetKakari() then returns 0, but the word that the phrase has is the default. */
	if (agnBunsetu[agnKakariPos].kakari & (AGNKAKARI_JOSI | AGNKAKARI_JOSI_2)) { /* redundant as written */
		agnKakariKoho = AGNKOHO_1;
		if (AgnKkrGetKakari() == 1) {
			res = AgnKkrMatSub();
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	if (catFix == CATFIX_FIRST)
		return result;
	if (agnBunsetu[agnKakariPos].kakari & AGNKAKARI_JOSI_2) {
		agnKakariKoho = AGNKOHO_2;
		if (AgnKkrGetKakari() == 1) {
			res = AgnKkrMatSub();
			if (res != CATRES_NONE)
				result = res;
		}
	}
	return result;
}

/* The same for the predicate. */
int CAnalysis::AgnKkrMatSub()
{
	short res;
	short result = CATRES_NONE;

	/* Redundant as written: the bits were tested before. */
	if (agnBunsetu[agnUkePos].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2)) {
		agnUkeKoho = AGNKOHO_1;
		if (AgnChkRejectReigaiYomi(agnUkePos, agnUkeKoho) == 1 && AgnKkrGetUke() == 1) {
			res = AgnKkrMatBunsetu();
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	if (agnBunsetu[agnUkePos].uke & (AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2)) {
		agnUkeKoho = AGNKOHO_2;
		if (AgnChkRejectReigaiYomi(agnUkePos, agnUkeKoho) == 1 && AgnKkrGetUke() == 1) {
			res = AgnKkrMatBunsetu();
			if (res != CATRES_NONE)
				result = res;
		}
	}
	return result;
}

void CAnalysis::AgnKkrMatInit(short kakari, short uke)
{
	agnKakariPos = kakari;
	agnUkePos = uke;
	catMode = CATMODE_AGN_KKR;
	catRank = CATRANK_NONE;
	if (agnKakariPos < agnActiveStart || agnBunsetu[agnKakariPos].catPos)
		catFix = CATFIX_FIRST;
	else
		catFix = CATFIX_NONE;
	if (siji && siji->IsRunning())
		catFix = CATFIX_FIRST;
	SepInitCatA();
	SepInitCatB();
	catA = &catBufA;
	catB = &catBufB;
}

/* Takes the words for the phrase, as the group A: only the one that it has when it is fixed. Returns 0 without any. */
int CAnalysis::AgnKkrGetKakari()
{
	HTBL2 *info;
	short len;
	unsigned short *hyoki;
	short hyokiLen;

	if (agnKakariKoho == AGNKOHO_1) {
		subKoho[0].Clear();
		kohoA = &subKoho[0];
		defaultKohoA = &subKoho[0];
		hyokiLen = AgnGetMentionString(agnKakariPos, &hyoki);
		/* NOTE: bug: also the attached words, and no end: CatChkDefaultHyokiZok() never finds it equal. */
		copynum_w(hyokiLen, hyoki, defaultHyokiA);
		info = AgnGetWordInfo(agnKakariPos);
	} else if (agnKakariKoho == AGNKOHO_2) {
		subKoho[1].Clear();
		kohoA = &subKoho[1];
		defaultHyokiA[0] = 0;
		info = &engine->bunsetu2[agnKakariPos - agnActiveStart];
	}
	len = AgnGetKanaString(agnKakariPos, &yomiA);
	AgnGetKanaAttribute(agnKakariPos, &yomiAttrA);

	kohoA->state = KOHOSTATE_DONE;
	kohoA->route = info->route;
	kohoA->len = len;
	kohoA->partLen[KOHOPART_WORD] = len - info->fuzoLen;
	kohoA->partLen[KOHOPART_GOBI] = kohoA->partLen[KOHOPART_WORD] + info->katuGobiLen;
	kohoA->kakari = info->kakari;
	copynum(sizeof(kohoA->hinsi), info->hinsi, kohoA->hinsi);
	if (agnKakariKoho == AGNKOHO_1 && !(agnBunsetu[agnKakariPos].kakari & AGNKAKARI_JOSI))
		return 0;

	kyoGroup = KYOGROUP_A;
	dicYomiStart = 0;
	dicYomiEnd = kohoA->partLen[KOHOPART_WORD] - 1;
	dicKoho = kohoA;
	dicYomi = yomiA;
	dicYomiAttr = yomiAttrA;
	if (CatChkLenDicGet() != 1)
		return 0;
	if (catFix == CATFIX_FIRST) {
		dicHyokiNo = info->hyokiNo;
		if (CatDicTango() == 1)
			return 1;
	} else {
		if (CatDicKoho() == 1)
			return 1;
	}
	return 0;
}

/* The same for the predicate, as the group B. */
int CAnalysis::AgnKkrGetUke()
{
	HTBL2 *info;
	short len;
	unsigned short *hyoki;
	short hyokiLen;

	if (agnUkeKoho == AGNKOHO_1) {
		subKoho[2].Clear();
		kohoB = &subKoho[2];
		defaultKohoB = &subKoho[2];
		hyokiLen = AgnGetMentionString(agnUkePos, &hyoki);
		copynum_w(hyokiLen, hyoki, defaultHyokiB); /* NOTE: bug: no end here either */
		info = AgnGetWordInfo(agnUkePos);
	} else if (agnUkeKoho == AGNKOHO_2) {
		subKoho[3].Clear();
		kohoB = &subKoho[3];
		defaultHyokiB[0] = 0;
		if (siji && siji->IsRunning() && siji->IsGettingShortDaian())
			info = &engine->bunsetuDaian[agnUkePos - agnActiveStart];
		else
			info = &engine->bunsetu2[agnUkePos - agnActiveStart];
	}
	len = AgnGetKanaString(agnUkePos, &yomiB);
	AgnGetKanaAttribute(agnUkePos, &yomiAttrB);

	kohoB->state = KOHOSTATE_DONE;
	kohoB->route = info->route;
	kohoB->len = len;
	kohoB->partLen[KOHOPART_WORD] = len - info->fuzoLen;
	kohoB->partLen[KOHOPART_GOBI] = kohoB->partLen[KOHOPART_WORD] + info->katuGobiLen;
	kohoB->kakari = info->kakari;
	copynum(sizeof(kohoB->hinsi), info->hinsi, kohoB->hinsi);
	if (agnUkeKoho == AGNKOHO_1 && !(agnBunsetu[agnUkePos].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI)))
		return 0;

	kyoGroup = KYOGROUP_B;
	dicYomiStart = 0;
	dicYomiEnd = kohoB->partLen[KOHOPART_WORD] - 1;
	dicKoho = kohoB;
	dicYomi = yomiB;
	dicYomiAttr = yomiAttrB;
	if (CatChkLenDicGet() != 1)
		return 0;
	if (CatDicKoho() == 1)
		return 1;
	return 0;
}

/* Compares each word of the group A with each one of the group B. */
int CAnalysis::AgnKkrMatBunsetu()
{
	short res;
	short result = CATRES_NONE;
	HTBL2 *info;
	short isKureRanuki;
	register short i;
	register short j;

	info = AgnGetWordInfo(agnUkePos);
	if ((info->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE) || (info->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_RANUKI))
		isKureRanuki = 1;
	else
		isKureRanuki = 0;

	for (i = 0; kyoTbl[i].kind != KYOKIND_END; i++) {
		m0string(&catLocA, sizeof(catLocA));
		if (kyoTbl[i].kind == KYOKIND_DIC)
			CatGetLoc(&catLocA, i);
		for (j = KYOTBL_GROUP; kyoTbl[j].kind != KYOKIND_END; j++) {
			m0string(&catLocB, sizeof(catLocB));
			if (kyoTbl[j].kind == KYOKIND_DIC)
				CatGetLoc(&catLocB, j);
			if (!((catLocA.learnList2 || catLocA.learnList || kyoTbl[j].kind == KYOKIND_DIC)
			        && (catLocB.learnList2 || catLocB.learnList || kyoTbl[i].kind == KYOKIND_DIC)))
				continue;
			kyoNoA = i;
			kyoNoB = j;
			/* "kureru" and the verbs without "ra", if the phrase has none: only after the same verb. */
			if (isKureRanuki == 0
			    && ((kyoTbl[kyoNoB].hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE)
			        || (kyoTbl[kyoNoB].hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_RANUKI))
			    && AgnChkDosiYomiRenzoku(agnKakariPos, agnUkePos) != 1)
				continue;
			if (siji && siji->IsRunning() && siji->GetCatDistance() < 3)
				res = CatMatHyoki(&catLocA, &catLocB);
			else
				res = AgnKkrMatHyoki(&catLocA, &catLocB);
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	return result;
}

/*
 * Compares the categories of two words, from the strongest sort to the weakest one. It stops at those that are not
 * better than what was already found.
 */
int CAnalysis::AgnKkrMatHyoki(CAT_LOC *a, CAT_LOC *b)
{
	short res;

	catRankCur = CATRANK_LEARN;
	if (a->learnList2) {
		catDirection = CATDIR_A;
		res = CatMatGak(a->learnList2, CATLEARN_LIST2);
		if (res != CATRES_NONE)
			return res;
	}
	if (b->learnList2) {
		catDirection = CATDIR_B;
		res = CatMatGak(b->learnList2, CATLEARN_LIST2);
		if (res != CATRES_NONE)
			return res;
	}
	if (a->learnList) {
		catDirection = CATDIR_A;
		res = CatMatGak(a->learnList, CATLEARN_LIST);
		if (res != CATRES_NONE)
			return res;
	}
	if (b->learnList) {
		catDirection = CATDIR_B;
		res = CatMatGak(b->learnList, CATLEARN_LIST);
		if (res != CATRES_NONE)
			return res;
	}
	if (catRank == CATRANK_HYOKI)
		return CATRES_NONE;

	catRankCur = CATRANK_HYOKI;
	if (a->spNo && b->spList) {
		catDirection = CATDIR_A;
		res = CatMatSp(a->spNo, b->spList);
		if (res != CATRES_NONE)
			return res;
	}
	if (a->stNo && b->stList) {
		catDirection = CATDIR_A;
		res = CatMatSt(a->stNo, b->stList);
		if (res != CATRES_NONE)
			return res;
	}
	if (a->stList && b->stNo) {
		catDirection = CATDIR_B;
		res = CatMatSt(b->stNo, a->stList);
		if (res != CATRES_NONE)
			return res;
	}
	if (catRank == CATRANK_ZOKUSEI)
		return CATRES_NONE;

	catRankCur = CATRANK_ZOKUSEI;
	if (a->yogenList && b->yogenNo) {
		catDirection = CATDIR_B;
		res = CatMatYogen(b->yogenNo, a->yogenList);
		if (res != CATRES_NONE)
			return res;
	}
	if (a->imi && b->meisiZokList) {
		catDirection = CATDIR_B;
		res = CatMatMeisiZok(b->meisiZokList, a->imi);
		if (res != CATRES_NONE)
			return res;
	}
	if (a->imi && b->yogenZokList) {
		catDirection = CATDIR_B;
		res = CatMatYogenZok(b->yogenZokList, a->imi);
		if (res != CATRES_NONE)
			return res;
	}
	return CATRES_NONE;
}
