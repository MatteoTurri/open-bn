/*
 * CAnalysis: the candidates of two phrases are taken two by two, and CatMatBunsetu() says if their words go together
 * (kyoki). The functions return CATRES_*.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "mstrlen.h"

/* The word has a meaning (imi) to compare: a proper noun has the one of its kind. */
#define HAS_IMI(hinsi) \
	(!((hinsi)[HINPOS_APPINFO] & ANLHIN_NO_IMI) \
	    || ((hinsi)[HINPOS_KOYU] & ANLHIN_KOYU_MASK && (hinsi)[HINPOS_MEISHI] & ANLHIN_MEISHI))

/*
 * Compares the phrase C with the one of catMode, in the chosen division of the reading and then, but for the compound
 * words (fukugo), in the others. bunNo becomes the division where something was found.
 */
int CAnalysis::CatMatMainNormal()
{
	register short no;
	register short i;
	short len;
	short result;

	if (CatChkRenzokuMoji() != 1)
		return CATRES_NONE;
	catB = &catBufC;
	dicDoneYomi[0] = 0;
	catRank = CATRANK_NONE;
	for (i = 0, len = CatGetTngLen(bunNo), no = bunNo; i < 3; i++, no = (bunNo + i) % 3) {
		if (engine->henkanMode == HENKANMODE_FUKUGO && no != bunNo)
			continue;
		if (CatGetAnsKoho(no) != -1 && (CatGetTngLen(no) >= len || bunNo < no)) {
			defaultKohoB = (KHSUB *)&koho[CatGetAnsKoho(no)];
			CatGetDefaultHyokiC(no);
			switch (catMode) {
			case CATMODE_BC:
				catA = &catBufB;
				defaultKohoA = (KHSUB *)&answers[no];
				CatGetDefaultHyokiB(no, CATSIDE_A);
				result = CatMatBC(no);
				break;
			case CATMODE_AC:
				catA = &catBufA;
				defaultKohoA = (KHSUB *)&answerA;
				mstrcpy_w(defaultHyokiA, tangoA.hyoki);
				result = CatMatAC(no);
				break;
			case CATMODE_PC:
				defaultKohoA = &answerP;
				copynum(preBunsetu->hyokiSize, preBunsetu->hyoki, defaultHyokiA);
				defaultHyokiA[preBunsetu->hyokiSize / 2] = 0;
				result = CatMatPC(no);
				break;
			}
			if (result != CATRES_NONE) {
				prevBunNo = bunNo;
				bunNo = no;
				return result;
			}
		}
	}
	return CATRES_NONE;
}

/* The same for the phrase B, only as it is divided now. */
int CAnalysis::CatMatMainSpecial()
{
	catB = &catBufB;
	dicDoneYomi[0] = 0;
	catRank = CATRANK_NONE;
	defaultKohoB = (KHSUB *)&answers[bunNo];
	CatGetDefaultHyokiB(bunNo, CATSIDE_B);
	switch (catMode) {
	case CATMODE_AB:
		catA = &catBufA;
		defaultKohoA = (KHSUB *)&answerA;
		mstrcpy_w(defaultHyokiA, tangoA.hyoki);
		return CatMatAC(bunNo);
	case CATMODE_PB:
		defaultKohoA = &answerP;
		copynum(preBunsetu->hyokiSize, preBunsetu->hyoki, defaultHyokiA);
		defaultHyokiA[preBunsetu->hyokiSize / 2] = 0;
		return CatMatPC(bunNo);
	}
	return CATRES_NONE;
}

/* The candidates for the phrase B with those for C. If there is nothing, the two can still be the name of a person. */
int CAnalysis::CatMatBC(short no)
{
	register KHSUB *kh;
	register short i;
	short top;
	short found;
	short res;
	short result;
	short ok;
	unsigned char enable;

	found = 0;
	result = CATRES_NONE;
	kohoNumB = 0; /* redundant as written */
	kohoNumC = 0;
	top = no * SUBKOHO_GROUP;
	for (i = top;; i++) {
		if (!subKoho[i].state)
			break;
	}
	kohoNumB = i - top;
	enable = CatGetCatEnableC(no);

	for (i = top, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (answers[no].partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO]
		    || answers[no].suusiLen != kh->suusiLen)
			continue;
		if (kh->affix && (no != bunNo || answerKohoNo[no] != kh->kohoNo))
			continue;
		if (catFix == CATFIX_FIRST && subKoho[catBufB.kohoNo].kohoNo != kh->kohoNo)
			continue;
		kyoGroup = KYOGROUP_A;
		dicYomiStart = kh->partLen[KOHOPART_SETTOGO] + start + kh->suusiLen;
		dicYomiEnd = kh->partLen[KOHOPART_WORD] + start - 1;
		if (CatChkLenDicGet() != 1)
			continue;
		if (CatChkLenReject(kh, (KHSUB *)&answers[no], start) != 1)
			continue;
		if (CatChkYomiRejectX(*(yomi + (start + kh->len) - 1), *(yomi + (start + kh->len)), kh) != 1)
			continue;
		ok = !(kh->hinsi[HINPOS_APPINFO] & ANLHIN_NO_KYOKI) || enable & CATENABLE_KYOKI
		    || (HAS_IMI(kh->hinsi) && enable & CATENABLE_IMI);
		if (!ok)
			continue;
		dicKoho = kh;
		if (catFix == CATFIX_FIRST) {
			dicHyokiNo = catBufB.tango.hyokiNo;
			mstrcpy_w(dicHyoki, catBufB.tango.hyoki);
			found = CatDicTango();
		} else {
			found = CatDicKoho();
			if (catStep == CATSTEP_BC_APRE_BTMP_ABOK || catStep == CATSTEP_BC_AFIX_BTMP_ABOK
			    || catStep == CATSTEP_BC_BTMP_ACOK)
				CatGetTmpTngNum();
		}
		if (found == 1) {
			kohoNoA = i;
			kohoA = kh;
			res = CatMatC(no);
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	if (result == CATRES_NONE && no == bunNo && engine->henkanMode != HENKANMODE_FUKUGO
	    && CatPrpSeiMeiBC(no, found) == 1)
		result = CATRES_FOUND;
	return result;
}

/* A with C or B: the word that it has, then the other candidate for the same phrase. */
int CAnalysis::CatMatAC(short no)
{
	short result;

	if (catBufA.state == CATKH_NOT) {
		result = CatMatA((KHSUB *)&answerA, no);
		if (result != CATRES_NONE) {
			subKohoA = answerA;
			return result;
		}
	}
	if (subKohoA.state) {
		result = CatMatA(&subKohoA, no);
		if (result != CATRES_NONE) {
			SepGetKohoA();
			return result;
		}
	}
	return CATRES_NONE;
}

/* The candidate kh for the phrase A with C or B. */
int CAnalysis::CatMatA(KHSUB *kh, short no)
{
	short found;
	short result;

	if (answerA.partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO] || answerA.suusiLen != kh->suusiLen)
		return CATRES_NONE;
	if (kh->affix && no != bunNo)
		return CATRES_NONE;
	if (catMode == CATMODE_AC && kh->hinsi[HINPOS_DOSHI]
	    && !(kh->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2)))
		return CATRES_NONE;
	kyoGroup = KYOGROUP_A;
	dicYomiStart = engine->startA;
	dicYomiEnd = engine->startA + kh->partLen[KOHOPART_WORD] - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen - 1;
	if (CatChkLenDicGet() != 1)
		return CATRES_NONE;
	if (CatChkYomiRejectX(*(yomi + (engine->startA + kh->len - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen) - 1),
	        *(yomi + (engine->startA + kh->len - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen)), kh)
	    != 1)
		return CATRES_NONE;
	dicKoho = kh;
	if (catFix == CATFIX_FIRST) {
		dicHyokiNo = catBufA.tango.hyokiNo;
		mstrcpy_w(dicHyoki, catBufA.tango.hyoki);
		found = CatDicTango();
	} else {
		found = CatDicKoho();
	}
	if (found == 1) {
		kohoA = kh;
		if (catMode == CATMODE_AB) {
			result = CatMatB(no);
			if (result != CATRES_NONE)
				return result;
		} else {
			result = CatMatC(no);
			if (result != CATRES_NONE)
				return result;
		}
	}
	return CATRES_NONE;
}

/* The phrase P, before the reading, with C or B. */
int CAnalysis::CatMatPC(short no)
{
	short found;
	short result;

	kyoGroup = KYOGROUP_A;
	dicYomiStart = 0;
	dicYomiEnd = answerP.partLen[KOHOPART_WORD] - 1;
	dicYomi = preBunsetu->yomi;
	dicYomiAttr = preBunsetu->yomiAttr;
	if (CatChkLenDicGet() == 1 && CatChkYomiRejectX(*(dicYomi + answerP.len - 1), *yomi, &answerP) == 1) {
		dicKoho = &answerP;
		copynum(preBunsetu->hyokiSize, preBunsetu->hyoki, dicHyoki);
		dicHyoki[preBunsetu->hyokiSize / 2] = 0;
		dicHyokiNo = preBunsetu->hyokiNo;
		found = CatDicTango();
	} else {
		found = 0;
	}
	if (found == 1) {
		if (catStep == CATSTEP_AC_APRE_BNOT_ABNG_BCNG && answerP.hinsi[HINPOS_DOSHI]
		    && !(answerP.hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2)))
			return CATRES_NONE;
		kohoA = &answerP;
		if (catMode == CATMODE_PB) {
			result = CatMatB(no);
			if (result != CATRES_NONE)
				return result;
		} else {
			result = CatMatC(no);
			if (result != CATRES_NONE)
				return result;
		}
	}
	return CATRES_NONE;
}

/* kohoA with all the candidates for the phrase C. */
int CAnalysis::CatMatC(short no)
{
	register KHSUB *kh;
	register short i;
	register short num;
	unsigned char *list;
	short defaultNo;
	short found;
	short res;
	short result;
	short ok;
	unsigned char before;

	result = CATRES_NONE;
	catBunNo = no;
	list = kohoListC[no];
	defaultNo = kohoNo[no];
	if (catMode == CATMODE_BC) {
		for (i = 0, num = 0; list[i] != KOHOLIST_END; i++) {
			if (!(koho[list[i]].hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI))
				num++;
		}
		kohoNumC = num;
	} else {
		kohoNumC = 0;
	}

	for (i = 0, kh = (KHSUB *)&koho[list[i]]; list[i] != KOHOLIST_END; i++, kh = (KHSUB *)&koho[list[i]]) {
		if (koho[defaultNo].partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO]
		    || koho[defaultNo].suusiLen != kh->suusiLen)
			continue;
		if (kh->affix) {
			if (no != bunNo || defaultNo != list[i])
				continue;
			if (CatChkRinsetu() != 1)
				continue;
		}
		if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)
			continue;
		kyoGroup = KYOGROUP_B;
		startC = start + answers[no].len;
		dicYomiStart = kh->partLen[KOHOPART_SETTOGO] + startC + kh->suusiLen;
		dicYomiEnd = kh->partLen[KOHOPART_WORD] + startC - 1;
		if (CatChkLenDicGet() != 1)
			continue;
		if (CatChkLenReject(kh, (KHSUB *)&koho[CatGetAnsKoho(no)], dicYomiStart) != 1)
			continue;
		if (dicYomiStart > 0)
			before = *(yomi + dicYomiStart - 1);
		else
			before = 0;
		if (CatChkYomiRejectY(*(yomi + dicYomiStart), before) != 1)
			continue;
		kohoNoB = list[i];
		kohoB = kh;
		if (CatChkRinsetu() != 1 && CatChkJojutu(kohoA->hinsi, kohoB->hinsi) != 1)
			continue;
		ok = !(kohoA->hinsi[HINPOS_APPINFO] & ANLHIN_NO_KYOKI)
		    || !(kohoB->hinsi[HINPOS_APPINFO] & ANLHIN_NO_KYOKI)
		    || (HAS_IMI(kohoA->hinsi) && HAS_IMI(kohoB->hinsi));
		if (catMode == CATMODE_BC && !ok)
			continue;
		if (dicDoneYomi[0] && kohoNumC == 1
		    && CatChkMemCmp(yomi + dicYomiStart, dicDoneYomi, mstrlen(dicDoneYomi)) == 0
		    && CatChkMemCmp((unsigned char *)kh, (unsigned char *)&dicDoneKoho, sizeof(dicDoneKoho)) == 0) {
			found = 1; /* the words of the last search are still in kyoTbl */
		} else {
			dicKoho = kh;
			found = CatDicKoho();
			if (found == 1 && kohoNumB >= 2 && kohoNumC == 1) {
				mstrcpy(dicDoneYomi, findYomi);
				dicDoneKoho = *kh;
			} else {
				dicDoneYomi[0] = 0;
			}
		}
		if (found == 1) {
			res = CatMatBunsetu();
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	return result;
}

/* kohoA with all the candidates for the phrase B. */
int CAnalysis::CatMatB(short no)
{
	register KHSUB *kh;
	register short i;
	short res;
	short result;
	unsigned char before;

	result = CATRES_NONE;
	catBunNo = no;
	for (i = no * SUBKOHO_GROUP, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (answers[no].partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO]
		    || answers[no].suusiLen != kh->suusiLen)
			continue;
		if (kh->affix)
			continue;
		kyoGroup = KYOGROUP_B;
		dicYomiStart = kh->partLen[KOHOPART_SETTOGO] + start + kh->suusiLen;
		dicYomiEnd = kh->partLen[KOHOPART_WORD] + start - 1;
		if (CatChkLenDicGet() != 1)
			continue;
		if (CatChkLenReject(kh, (KHSUB *)&answers[no], start) != 1)
			continue;
		if (dicYomiStart > 0)
			before = *(yomi + dicYomiStart - 1);
		else
			before = 0;
		if (CatChkYomiRejectY(*(yomi + dicYomiStart), before) != 1)
			continue;
		kohoNoB = i;
		kohoB = kh;
		dicKoho = kh;
		if (CatDicKoho() == 1) {
			res = CatMatBunsetu();
			if (res != CATRES_NONE)
				result = res;
			if (catRank == CATRANK_LEARN)
				return result;
		}
	}
	return result;
}
