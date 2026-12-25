/*
 * CAnalysis: the words of two candidates, taken two by two, and the parts of their categories that can agree.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "hinsianl.h"
#include "mstrlen.h"

/*
 * Compares each word of kohoA with each word of kohoB, that are in kyoTbl, until a pair learnt from the user is found.
 * If kohoA is a verb or an adjective, its words are in the inner loop.
 */
int CAnalysis::CatMatBunsetu()
{
	register short i;
	register short j;
	short top;
	short top2;
	short reverse;
	short res;
	short result;

	result = CATRES_NONE;
	if (IS_YOGEN(kohoA->hinsi)) {
		top = KYOGROUP_B * KYOTBL_GROUP;
		top2 = KYOGROUP_A * KYOTBL_GROUP;
		reverse = 1;
	} else {
		top = KYOGROUP_A * KYOTBL_GROUP;
		top2 = KYOGROUP_B * KYOTBL_GROUP;
		reverse = 0;
	}
	for (i = top; kyoTbl[i].kind != KYOKIND_END; i++) {
		m0string(&catLocA, sizeof(catLocA));
		if (kyoTbl[i].kind == KYOKIND_DIC)
			CatGetLoc(&catLocA, i);
		for (j = top2; kyoTbl[j].kind != KYOKIND_END; j++) {
			m0string(&catLocB, sizeof(catLocB));
			if (kyoTbl[j].kind == KYOKIND_DIC)
				CatGetLoc(&catLocB, j);
			if (!((catLocA.learnList2 || catLocA.learnList || kyoTbl[j].kind == KYOKIND_DIC)
			        && (catLocB.learnList2 || catLocB.learnList || kyoTbl[i].kind == KYOKIND_DIC)))
				continue;
			if (reverse == 1) {
				kyoNoA = j;
				kyoNoB = i;
				res = CatMatHyoki(&catLocB, &catLocA);
				if (res != CATRES_NONE)
					result = res;
				if (catRank == CATRANK_LEARN)
					return result;
			} else {
				kyoNoA = i;
				kyoNoB = j;
				res = CatMatHyoki(&catLocA, &catLocB);
				if (res != CATRES_NONE)
					result = res;
				if (catRank == CATRANK_LEARN)
					return result;
			}
		}
	}
	return result;
}

/*
 * Two words, by all the parts of their categories, from the best rank on: what was learnt, the words themselves, the
 * attributes of their meanings. A rank that is not better than the one found already is not examined.
 */
int CAnalysis::CatMatHyoki(CAT_LOC *a, CAT_LOC *b)
{
	short rinsetu;
	short result;

	rinsetu = CatChkRinsetu();
	if (rinsetu == 1 || CatChkJojutu(kyoTbl[kyoNoA].hinsi, kyoTbl[kyoNoB].hinsi) == 1) {
		catRankCur = CATRANK_LEARN;
		if (a->learnList2) {
			catDirection = CATDIR_A;
			result = CatMatGak(a->learnList2, CATLEARN_LIST2);
			if (result != CATRES_NONE)
				return result;
		}
		if (b->learnList2) {
			catDirection = CATDIR_B;
			result = CatMatGak(b->learnList2, CATLEARN_LIST2);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->learnList) {
			catDirection = CATDIR_A;
			result = CatMatGak(a->learnList, CATLEARN_LIST);
			if (result != CATRES_NONE)
				return result;
		}
		if (b->learnList) {
			catDirection = CATDIR_B;
			result = CatMatGak(b->learnList, CATLEARN_LIST);
			if (result != CATRES_NONE)
				return result;
		}
		if (catRank == CATRANK_HYOKI)
			return CATRES_NONE;

		catRankCur = CATRANK_HYOKI;
		if (a->spNo && b->spList) {
			catDirection = CATDIR_A;
			result = CatMatSp(a->spNo, b->spList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->stNo && b->stList) {
			catDirection = CATDIR_A;
			result = CatMatSt(a->stNo, b->stList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->stList && b->stNo) {
			catDirection = CATDIR_B;
			result = CatMatSt(b->stNo, a->stList);
			if (result != CATRES_NONE)
				return result;
		}
		if (catRank == CATRANK_ZOKUSEI)
			return CATRES_NONE;

		catRankCur = CATRANK_ZOKUSEI;
		if (a->yogenList && b->yogenNo) {
			catDirection = CATDIR_B;
			result = CatMatYogen(b->yogenNo, a->yogenList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->yogenNo && b->yogenList) {
			catDirection = CATDIR_A;
			result = CatMatYogen(a->yogenNo, b->yogenList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->meisiZokList && b->imi) {
			catDirection = CATDIR_A;
			result = CatMatMeisiZok(a->meisiZokList, b->imi);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->imi && b->meisiZokList) {
			catDirection = CATDIR_B;
			result = CatMatMeisiZok(b->meisiZokList, a->imi);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->imi && b->yogenZokList) {
			catDirection = CATDIR_B;
			result = CatMatYogenZok(b->yogenZokList, a->imi);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->yogenZokList && b->imi) {
			catDirection = CATDIR_A;
			result = CatMatYogenZok(a->yogenZokList, b->imi);
			if (result != CATRES_NONE)
				return result;
		}
	}
	if (rinsetu == 1) {
		catRankCur = CATRANK_ZOKUSEI;
		if (a->meisiNo && b->meisiList) {
			catDirection = CATDIR_A;
			result = CatMatMeisi(a->meisiNo, b->meisiList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->meisiList && b->meisiNo) {
			catDirection = CATDIR_B;
			result = CatMatMeisi(b->meisiNo, a->meisiList);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->meisiNo2 && b->meisiList2) {
			catDirection = CATDIR_A;
			result = CatMatMeisi(a->meisiNo2, b->meisiList2);
			if (result != CATRES_NONE)
				return result;
		}
		if (a->meisiList2 && b->meisiNo2) {
			catDirection = CATDIR_B;
			result = CatMatMeisi(b->meisiNo2, a->meisiList2);
			if (result != CATRES_NONE)
				return result;
		}
	}
	return CATRES_NONE;
}
