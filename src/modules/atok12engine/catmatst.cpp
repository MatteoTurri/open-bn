/*
 * CAnalysis: one part of the categories of a word with the same part of the other one. The number `no`, or each of the
 * meanings imi, of a word is looked for in the list of the other. The functions return CATRES_*.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cconvertengine.h"
#include "mstrlen.h"

int CAnalysis::CatMatSt(short no, short list)
{
	register short pos;
	register short i;
	short fit;

	for (pos = list + 1, i = 0; i < kyoBuf[list]; pos += CATREC_SIZE, i++) {
		if (kyoBuf[no] == kyoBuf[pos] && kyoBuf[no + 1] == kyoBuf[pos + 1]) {
			fit = CatChkSt(&kyoBuf[pos + CATREC_DATA]);
			if (fit)
				return CatGetResult(fit);
			else
				return CATRES_NONE;
		}
	}
	return CATRES_NONE;
}

int CAnalysis::CatMatSp(short no, short list)
{
	register short pos;
	register short i;
	short fit;

	for (pos = list + 1, i = 0; i < kyoBuf[list]; pos += CATREC_SIZE, i++) {
		if (kyoBuf[no] == kyoBuf[pos] && kyoBuf[no + 1] == kyoBuf[pos + 1]) {
			fit = CatChkSp(&kyoBuf[pos + CATREC_DATA]);
			if (fit)
				return CatGetResult(fit);
			else
				return CATRES_NONE;
		}
	}
	return CATRES_NONE;
}

int CAnalysis::CatMatYogen(short no, short list)
{
	register short pos;
	register short i;
	short fit;
	unsigned long josi;

	for (pos = list + 1, i = 0; i < kyoBuf[list]; pos += CATREC_YOGEN_SIZE, i++) {
		if (kyoBuf[no] == kyoBuf[pos] && kyoBuf[no + 1] == kyoBuf[pos + 1]) {
			josi = CATJOSI_AT(kyoBuf, pos + CATREC_DATA);
			fit = CatChkYogen(josi);
			if (fit)
				return CatGetResult(fit);
			else
				return CATRES_NONE;
		}
	}
	return CATRES_NONE;
}

int CAnalysis::CatMatYogenZok(short list, short imi)
{
	register short i;
	register short j;
	short pos;
	short imiPos;
	short fit;
	unsigned long josi;

	for (imiPos = imi + 1, i = 0; i < kyoBuf[imi]; imiPos += 2, i++) {
		for (pos = list + 1, j = 0; j < kyoBuf[list]; pos += CATREC_YOGEN_SIZE, j++) {
			if (kyoBuf[pos] == ZOKUSEI_ANY
			    || (kyoBuf[imiPos] == kyoBuf[pos]
			        && (kyoBuf[pos + 1] == ZOKUSEI_ANY || kyoBuf[imiPos + 1] == kyoBuf[pos + 1]))) {
				josi = CATJOSI_AT(kyoBuf, pos + CATREC_DATA);
				if (josi & CATJOSI_DEFAULT && CatChkDefaultHyokiZok() != 1)
					continue;
				if (kyoBuf[pos] == ZOKUSEI_ANY && catDirection == CATDIR_B && CatChkJosiLimitZok() != 1)
					continue;
				zokusei[0] = kyoBuf[imiPos];
				zokusei[1] = kyoBuf[imiPos + 1];
				fit = CatChkYogen(josi);
				if (fit) {
					zokusei[0] = 0;
					zokusei[1] = 0;
					return CatGetResult(fit);
				}
			}
		}
	}
	zokusei[0] = 0;
	zokusei[1] = 0;
	return CATRES_NONE;
}

int CAnalysis::CatMatMeisi(short no, short list)
{
	register short pos;
	register short i;
	short fit;

	for (pos = list + 1, i = 0; i < kyoBuf[list]; pos += CATREC_MEISI_SIZE, i++) {
		if (kyoBuf[no] == kyoBuf[pos] && kyoBuf[no + 1] == kyoBuf[pos + 1]) {
			fit = CatChkMeisi(&kyoBuf[pos + CATREC_DATA]);
			if (fit)
				return CatGetResult(fit);
			else
				return CATRES_NONE;
		}
	}
	return CATRES_NONE;
}

int CAnalysis::CatMatMeisiZok(short list, short imi)
{
	register short i;
	register short j;
	short pos;
	short imiPos;
	short fit;
	unsigned long josi;

	for (imiPos = imi + 1, i = 0; i < kyoBuf[imi]; imiPos += 2, i++) {
		for (pos = list + 1, j = 0; j < kyoBuf[list]; pos += CATREC_SIZE, j++) {
			if (kyoBuf[pos] == ZOKUSEI_ANY
			    || (kyoBuf[imiPos] == kyoBuf[pos]
			        && (kyoBuf[pos + 1] == ZOKUSEI_ANY || kyoBuf[imiPos + 1] == kyoBuf[pos + 1]))) {
				if (catDirection == CATDIR_A)
					josi = CATJOSI_AT(kyoBuf, pos + CATREC_DATA);
				else
					josi = CATJOSI_AT(kyoBuf, pos + CATREC_DATA_2);
				if (josi & CATJOSI_DEFAULT && CatChkDefaultHyokiZok() != 1)
					continue;
				if (kyoBuf[pos] == ZOKUSEI_ANY && catDirection == CATDIR_B && CatChkJosiLimitZok() != 1)
					continue;
				zokusei[0] = kyoBuf[imiPos];
				zokusei[1] = kyoBuf[imiPos + 1];
				fit = CatChkMeisiZok(josi);
				if (fit) {
					zokusei[0] = 0;
					zokusei[1] = 0;
					return CatGetResult(fit);
				}
			}
		}
	}
	zokusei[0] = 0;
	zokusei[1] = 0;
	return CATRES_NONE;
}

/*
 * The pairs of the user, with the format of CCatInfo: kyoBuf[pos] is their number, list is CATLEARN_*. The word on the
 * other side must have the reading, the written form and a part of speech of one of them.
 */
int CAnalysis::CatMatGak(short pos, unsigned char list)
{
	register short p;
	register short i;
	unsigned char yomiStr[34];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned char hinsi[16];
	unsigned char *src;
	unsigned long josi;
	short len;
	short hyokiLen;
	short size;

	/* The word on the other side. */
	if (catDirection == CATDIR_A) {
		/* A prefix or a numeral is not taken off: CatChkGakMain() refuses the phrase. */
		len = kohoB->partLen[KOHOPART_WORD] - kohoB->partLen[KOHOPART_SETTOGO];
		switch (catMode) {
		case CATMODE_PC:
		case CATMODE_BC:
		case CATMODE_AC:
			src = yomi + startC;
			break;
		case CATMODE_PB:
		case CATMODE_AB:
			src = yomi + start;
			break;
		case CATMODE_AGN_KKR:
			src = yomiB;
			break;
		}
		hyokiLen = kyoTbl[kyoNoB].hyokiLen;
		copynum_w(hyokiLen, (unsigned short *)&kyoBuf[kyoTbl[kyoNoB].hyokiPos], hyoki);
		hyoki[hyokiLen] = 0;
		copynum(sizeof(hinsi), kyoTbl[kyoNoB].hinsi, hinsi);
	} else {
		/* NOTE: bug: suusiLen is left in: after a numeral no pair in the list of the second word is found. */
		len = kohoA->partLen[KOHOPART_WORD] - kohoA->partLen[KOHOPART_SETTOGO];
		switch (catMode) {
		case CATMODE_BC:
			src = yomi + (start + kohoA->partLen[KOHOPART_SETTOGO] + kohoA->suusiLen);
			break;
		case CATMODE_AC:
		case CATMODE_AB:
			src = yomi + engine->startA;
			break;
		case CATMODE_PC:
		case CATMODE_PB:
			src = preBunsetu->yomi;
			break;
		case CATMODE_AGN_KKR:
			src = yomiA;
			break;
		}
		hyokiLen = kyoTbl[kyoNoA].hyokiLen;
		copynum_w(hyokiLen, (unsigned short *)&kyoBuf[kyoTbl[kyoNoA].hyokiPos], hyoki);
		hyoki[hyokiLen] = 0;
		copynum(sizeof(hinsi), kyoTbl[kyoNoA].hinsi, hinsi);
	}
	copynum(len, src, yomiStr);
	yomiStr[len] = 0;

	for (p = pos + 1, i = 0; i < kyoBuf[pos]; i++) {
		/* The part of speech of the word that has the list, or CAT_LEARN_MARK. */
		if (list == CATLEARN_LIST)
			p++;
		if (list == CATLEARN_LIST2)
			p++;
		size = kyoBuf[p];
		copynum(size, &kyoBuf[p + 1], lrnYomi);
		lrnYomi[size] = 0;
		p += 1 + size;
		size = kyoBuf[p];
		dCopyBtoWMemory(lrnHyoki, &kyoBuf[p + 1], size);
		lrnHyoki[(short)(size / 2)] = 0;
		p += 1 + size;
		if (list == CATLEARN_LIST) {
			CatChkUsrHin(lrnHinsi, kyoBuf[p]);
			p++;
		} else {
			size = CatChkGakHin(lrnHinsi, &kyoBuf[p]);
			p += size;
		}
		if (yystrcmp(yomiStr, lrnYomi) || yystrcmp_w(hyoki, lrnHyoki)) {
			p += 2 * CATREC_JOSI_SIZE;
			continue;
		}
		if (catDirection == CATDIR_A)
			josi = CATJOSI_AT(kyoBuf, p);
		else
			josi = CATJOSI_AT(kyoBuf, p + CATREC_JOSI_SIZE);
		p += 2 * CATREC_JOSI_SIZE;
		if (hinsi[HINPOS_MEISHI] & lrnHinsi[HINPOS_MEISHI] || hinsi[HINPOS_FUKUSHI] & lrnHinsi[HINPOS_FUKUSHI]
		    || hinsi[HINPOS_DOSHI] & lrnHinsi[HINPOS_DOSHI]) {
			if (hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && lrnHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
				if (hinsi[HINPOS_GODAN] & lrnHinsi[HINPOS_GODAN]
				    || hinsi[HINPOS_GODAN2] & lrnHinsi[HINPOS_GODAN2])
					return CatChkGakMain(josi);
				else
					continue;
			}
			return CatChkGakMain(josi);
		} else if (catDirection == CATDIR_A) {
			/* A noun can be there as a verb with "suru" or an adjective with "na", or the opposite. */
			if ((hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN && lrnHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
			    || (hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && lrnHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN))
				return CatChkGakMain(josi);
			if ((hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU && lrnHinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
			    || (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && lrnHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU))
				return CatChkGakMain(josi);
		}
	}
	return CATRES_NONE;
}
