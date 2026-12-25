/*
 * CAnalysis: the new examination of two phrases that depend on the same predicate, each one with its particle (kaku,
 * the case): X, then Y, then the predicate. The categories of three phrases of the predicate have the particles of the
 * two and the attributes of their meanings. SepAgain() runs it for each sentence, after AgnKkrMain().
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "constsiji.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cconvertengine.h"
#include "imiget.h"
#include "mstrlen.h"
#include "siji.h"

/* The two particles cannot be both "mo" or one of those without a name. */
#define CATJOSI_KAKU (CATJOSI_KAKARI & ~(CATJOSI_MO | CATJOSI_OTHER))

/*
 * Where AgnKakuGetImi() writes in kyoBuf, that the two phrases share with the words of the dictionaries: from 0x1002
 * for X and 0x1802 for Y. The meanings and the written form have to be shorter than this.
 */
#define KAKUIMI_BUF_X 0x1000
#define KAKUIMI_BUF_Y 0x1800
#define KAKUIMI_SIZE_MAX 2048

/*
 * The last predicate of the sentence and the two nearest nouns before it that can depend on it. Y is after the last
 * comma; X too, or it is the phrase with that comma.
 */
int CAnalysis::AgnKakuMain()
{
	HTBL2 *info;
	short toten;
	short x;
	short y;
	short i;

	if (AgnSetYogenPos(&agnYogenPos, &agnYogenPos2, agnScopeStart, agnScopeEnd) != 1)
		return 0;
	if (!(agnBunsetu[agnYogenPos].uke & (AGNUKE_DOSI | AGNUKE_DOSI_2)))
		return 0;
	if (agnYogenPos - agnScopeStart < 2)
		return 0;

	for (i = 1; agnTotenPos[i] != -1; i++)
		;
	if (i == 1)
		toten = -1;
	else
		toten = agnTotenPos[i - 2];

	for (i = agnYogenPos - 1, y = -1, x = -1; i >= agnScopeStart; i--) {
		if (!(agnBunsetu[i].kakari & (AGNKAKARI_OK | AGNKAKARI_OK_2)))
			continue;
		info = AgnGetWordInfo(i);
		if (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
			continue;
		if (y == -1) {
			if (toten < i) {
				y = i;
				continue;
			} else {
				break;
			}
		}
		if (x == -1) { /* redundant as written */
			if (toten <= i)
				x = i;
			if (toten - i == 1 && (agnBunsetu[toten].kugiri & AGNKUGIRI_TOUTEN_ONLY)
			    && agnBunsetu[i].kugiri == 0)
				x = i;
			break;
		}
	}
	if (x != -1 && y != -1 && AgnKakuMatMain(x, y, agnYogenPos) == 1)
		return 1;
	return 0;
}

/* Tries the word that the predicate has, then its second candidate: CATRES_*. */
int CAnalysis::AgnKakuMatMain(short x, short y, short uke)
{
	short kakariOk = 0;
	short ukeOk = 0;

	AgnKakuMatInit(x, y, uke);
	if (agnBunsetu[agnUkePos].uke & AGNUKE_DOSI) {
		agnUkeKoho = AGNKOHO_1;
		if (AgnKakuGetUke() == 1) {
			ukeOk = 1;
			kakariOk = AgnKakuGetKakari();
			if (kakariOk == 1 && AgnKakuMatBunsetu() == 1)
				return CATRES_FOUND;
		}
	}
	if (ukeOk == 1 && kakariOk != 1)
		return CATRES_NONE;
	if (agnBunsetu[agnUkePos].uke & AGNUKE_DOSI_2) {
		agnUkeKoho = AGNKOHO_2;
		if (AgnKakuGetUke() == 1) {
			if (kakariOk != 1)
				kakariOk = AgnKakuGetKakari();
			if (kakariOk == 1 && AgnKakuMatBunsetu() == 1)
				return CATRES_FOUND;
		}
	}
	return CATRES_NONE;
}

void CAnalysis::AgnKakuMatInit(short x, short y, short uke)
{
	agnPosX = x;
	agnPosY = y;
	agnUkePos = uke;
	catMode = CATMODE_AGN_KAKU;
	SepInitCatA();
	SepInitCatB();
	SepInitCatC();
	catA = &catBufA;
	catB = &catBufB;
	catC = &catBufC;
}

/* The words of X and of Y. One of them at least must have a particle of CATJOSI_KAKU. */
int CAnalysis::AgnKakuGetKakari()
{
	if (agnBunsetu[agnPosX].kakari & AGNKAKARI_OK)
		agnKohoX = AGNKOHO_1;
	else if (agnBunsetu[agnPosX].kakari & AGNKAKARI_OK_2)
		agnKohoX = AGNKOHO_2;
	else
		return 0; /* redundant as written; the same below */
	if (agnBunsetu[agnPosY].kakari & AGNKAKARI_OK)
		agnKohoY = AGNKOHO_1;
	else if (agnBunsetu[agnPosY].kakari & AGNKAKARI_OK_2)
		agnKohoY = AGNKOHO_2;
	else
		return 0;

	if (AgnKakuGetKakariX() != 1)
		return 0;
	if (AgnKakuGetKakariY() != 1)
		return 0;
	if (!(agnJosiX & CATJOSI_KAKU) && !(agnJosiY & CATJOSI_KAKU))
		return 0;
	return 1;
}

/* Takes the particle and the words of X. For a phrase that cannot change, only the meanings of the word that it has. */
int CAnalysis::AgnKakuGetKakariX()
{
	HTBL2 *info;
	short len;

	if (agnKohoX == AGNKOHO_1) {
		subKoho[0].Clear();
		kohoA = &subKoho[0];
		info = AgnGetWordInfo(agnPosX);
	} else if (agnKohoX == AGNKOHO_2) {
		subKoho[1].Clear();
		kohoA = &subKoho[1];
		info = &engine->bunsetu2[agnPosX - agnActiveStart];
	}
	len = AgnGetKanaString(agnPosX, &yomiA);
	AgnGetKanaAttribute(agnPosX, &yomiAttrA);
	agnJosiX = CatChkYomiJosi(yomiA + len - info->fuzoLen, info->fuzoLen);
	if (!(agnJosiX & CATJOSI_KAKARI))
		return 0;

	kohoA->state = KOHOSTATE_DONE;
	kohoA->route = info->route;
	kohoA->len = len;
	kohoA->partLen[KOHOPART_WORD] = len - info->fuzoLen;
	kohoA->partLen[KOHOPART_GOBI] = kohoA->partLen[KOHOPART_WORD] + info->katuGobiLen;
	kohoA->kakari = info->kakari;
	copynum(sizeof(kohoA->hinsi), info->hinsi, kohoA->hinsi);

	kyoGroup = KYOGROUP_KAKU_X;
	dicYomiStart = 0;
	dicYomiEnd = kohoA->partLen[KOHOPART_WORD] - 1;
	dicKoho = kohoA;
	dicYomi = yomiA;
	dicYomiAttr = yomiAttrA;
	if (CatChkLenDicGet() != 1)
		return 0;
	if (agnPosX >= agnActiveStart && !(siji && siji->IsSwapped_SiAndSe() && agnPosX == siji->GetIndexSi())) {
		if (CatDicKoho() == 1)
			return 1;
	} else {
		if (AgnKakuGetImi(agnPosX, kyoGroup) == 1)
			return 1;
	}
	return 0;
}

/* The same for Y. */
int CAnalysis::AgnKakuGetKakariY()
{
	HTBL2 *info;
	short len;

	if (agnKohoY == AGNKOHO_1) {
		subKoho[2].Clear();
		kohoB = &subKoho[2];
		info = AgnGetWordInfo(agnPosY);
	} else if (agnKohoY == AGNKOHO_2) {
		subKoho[3].Clear();
		kohoB = &subKoho[3];
		info = &engine->bunsetu2[agnPosY - agnActiveStart];
	}
	len = AgnGetKanaString(agnPosY, &yomiB);
	AgnGetKanaAttribute(agnPosY, &yomiAttrB);
	agnJosiY = CatChkYomiJosi(yomiB + len - info->fuzoLen, info->fuzoLen);
	if (!(agnJosiY & CATJOSI_KAKARI))
		return 0;

	kohoB->state = KOHOSTATE_DONE;
	kohoB->route = info->route;
	kohoB->len = len;
	kohoB->partLen[KOHOPART_WORD] = len - info->fuzoLen;
	kohoB->partLen[KOHOPART_GOBI] = kohoB->partLen[KOHOPART_WORD] + info->katuGobiLen;
	kohoB->kakari = info->kakari;
	copynum(sizeof(kohoB->hinsi), info->hinsi, kohoB->hinsi);

	kyoGroup = KYOGROUP_KAKU_Y;
	dicYomiStart = 0;
	dicYomiEnd = kohoB->partLen[KOHOPART_WORD] - 1;
	dicKoho = kohoB;
	dicYomi = yomiB;
	dicYomiAttr = yomiAttrB;
	if (CatChkLenDicGet() != 1)
		return 0;
	if (agnPosY >= agnActiveStart && !(siji && siji->IsSwapped_SiAndSe() && agnPosY == siji->GetIndexSi())) {
		if (CatDicKoho() == 1)
			return 1;
	} else {
		if (AgnKakuGetImi(agnPosY, kyoGroup) == 1)
			return 1;
	}
	return 0;
}

/* The words of the predicate. 0 = none of them has a category of three phrases. */
int CAnalysis::AgnKakuGetUke()
{
	HTBL2 *info;
	short len;
	short i;

	if (agnUkeKoho == AGNKOHO_1) {
		subKoho[4].Clear();
		kohoC = &subKoho[4];
		info = AgnGetWordInfo(agnUkePos);
	} else if (agnUkeKoho == AGNKOHO_2) {
		subKoho[5].Clear();
		kohoC = &subKoho[5];
		info = &engine->bunsetu2[agnUkePos - agnActiveStart];
	}
	len = AgnGetKanaString(agnUkePos, &yomiC);
	AgnGetKanaAttribute(agnUkePos, &yomiAttrC);

	kohoC->state = KOHOSTATE_DONE;
	kohoC->route = info->route;
	kohoC->len = len;
	kohoC->partLen[KOHOPART_WORD] = len - info->fuzoLen;
	kohoC->partLen[KOHOPART_GOBI] = kohoC->partLen[KOHOPART_WORD] + info->katuGobiLen;
	kohoC->kakari = info->kakari;
	copynum(sizeof(kohoC->hinsi), info->hinsi, kohoC->hinsi);

	kyoGroup = KYOGROUP_KAKU_UKE;
	dicYomiStart = 0;
	dicYomiEnd = kohoC->partLen[KOHOPART_WORD] - 1;
	dicKoho = kohoC;
	dicYomi = yomiC;
	dicYomiAttr = yomiAttrC;
	if (CatChkLenDicGet() != 1)
		return 0;
	if (CatDicKoho() == 1) {
		for (i = 0; kyoTbl[i].kind != KYOKIND_END; i++) {
			m0string(&catLocC, sizeof(catLocC));
			if (kyoTbl[i].kind == KYOKIND_DIC)
				CatGetLoc(&catLocC, i);
			if (catLocC.unitList)
				return 1;
		}
	}
	return 0;
}

/* Makes a KYO_TBL of the word that the phrase has, with its meanings. */
int CAnalysis::AgnKakuGetImi(short no, short group)
{
	HTBL2 *info;
	KYO_TBL *word;
	unsigned short *hyoki;
	tagIMIGET get;
	unsigned char imi[32];
	short size;
	short kyoNo;
	short bufPos;
	short hyokiLen;

	kyoNo = group * KYOTBL_GROUP;
	if (group == KYOGROUP_KAKU_Y)
		bufPos = KAKUIMI_BUF_Y + 2;
	else
		bufPos = kyoGroup * KAKUIMI_BUF_X + 2;

	info = AgnGetWordInfo(no);
	get.imiSize = info->imiSize;
	get.imi = imi;
	if (get.imiSize)
		copynum(get.imiSize, info->imi, get.imi);
	copynum(sizeof(info->hinsi), info->hinsi, findHinsi);
	size = CatDicGetImi(&get);
	if (size <= 0)
		return 0;
	hyokiLen = AgnGetMentionString(no, &hyoki);
	if (size + info->hyokiSize >= KAKUIMI_SIZE_MAX)
		return 0;

	word = &kyoTbl[kyoNo];
	word->kind = KYOKIND_DIC;
	word->hyokiNo = info->hyokiNo;
	word->hyokiLen = info->hyokiSize / 2;
	word->imiSize = get.imiSize;
	word->catPos = bufPos;
	word->learnPos = bufPos;
	word->imiPos = bufPos;
	word->hyokiPos = word->imiPos + size;
	copynum(size, imi, &kyoBuf[word->imiPos]);
	copynum_w(info->hyokiSize / 2, hyoki, (unsigned short *)&kyoBuf[word->hyokiPos]);
	kyoTbl[kyoNo + 1].kind = KYOKIND_END;
	return 1;
}

/* Tries all the categories of three phrases of all the words of the predicate. */
int CAnalysis::AgnKakuMatBunsetu()
{
	short pos;
	register short i;
	register short j;

	agnYogenType = AgnChkYogenType(kohoC, yomiC);
	for (i = 0; kyoTbl[i].kind != KYOKIND_END; i++) {
		m0string(&catLocC, sizeof(catLocC));
		if (kyoTbl[i].kind == KYOKIND_DIC)
			CatGetLoc(&catLocC, i);
		if (catLocC.unitList == 0)
			continue;
		kyoNoC = i;
		pos = catLocC.unitList + 1;
		for (j = 0; j < kyoBuf[catLocC.unitList]; j++) {
			if (AgnKakuMatUnitMain(&pos) == 1)
				return CATRES_FOUND;
		}
	}
	return CATRES_NONE;
}

/*
 * A category of three phrases: the types of the predicate (YOGENTYPE_*), how many phrases it has, and for each one the
 * condition (CATUNIT_*), the number of the attributes, the attributes and the particles. pos goes to the next one. Only
 * those with two phrases are tried, in both orders.
 */
int CAnalysis::AgnKakuMatUnitMain(short *pos)
{
	register short i;
	short num;
	short list1;
	short list2;
	short n;
	unsigned long josi1;
	unsigned long josi2;
	unsigned char cond1;
	unsigned char cond2;
	unsigned char yogenType;

	i = *pos;
	yogenType = kyoBuf[i];
	i++;
	num = kyoBuf[i];
	i++;
	cond1 = kyoBuf[i];
	i++;
	list1 = i;
	i += kyoBuf[i] * 2 + 1;
	josi1 = CATJOSI_AT(kyoBuf, i);
	i += 3;
	for (n = 2; n <= num; n++) {
		cond2 = kyoBuf[i];
		i++;
		list2 = i;
		i += kyoBuf[i] * 2 + 1;
		josi2 = CATJOSI_AT(kyoBuf, i);
		i += 3;
	}
	*pos = i;

	if (num != 2)
		return CATRES_NONE;
	if (!(agnYogenType & yogenType))
		return CATRES_NONE;
	if ((agnJosiX & josi1) && (agnJosiY & josi2) && AgnKakuMatUnitSub(cond1, list1, cond2, list2) == 1)
		return CATRES_FOUND;
	if ((agnJosiX & josi2) && (agnJosiY & josi1) && AgnKakuMatUnitSub(cond2, list2, cond1, list1) == 1)
		return CATRES_FOUND;
	return CATRES_NONE;
}

/* Looks for a word of X and one of Y with those attributes and gives them to the phrases. */
int CAnalysis::AgnKakuMatUnitSub(unsigned char condX, short listX, unsigned char condY, short listY)
{
	HTBL2 *info;
	register short i;
	register short j;

	/* Y is in a category with the predicate already. */
	if (condY == CATUNIT_NOT || condY == CATUNIT_NOTHING) {
		if ((agnUkePos - agnPosY == 1 && (agnBunsetu[agnUkePos].catPos & CATPOS_PREV))
		    || (agnUkePos - agnPosY == 2 && (agnBunsetu[agnUkePos].catPos & CATPOS_PREV2)))
			return CATRES_NONE;
	}

	for (i = KYOGROUP_KAKU_X * KYOTBL_GROUP; kyoTbl[i].kind != KYOKIND_END; i++) {
		m0string(&catLocA, sizeof(catLocA));
		if (kyoTbl[i].kind == KYOKIND_DIC)
			CatGetLoc(&catLocA, i);
		if (condX != CATUNIT_ANY) {
			if (agnKohoX != AGNKOHO_1)
				continue;
			info = AgnGetWordInfo(agnPosX);
			if (info->hyokiNo != kyoTbl[i].hyokiNo)
				continue;
		}
		if (catLocA.imi == 0 && (condX == CATUNIT_ANY || condX == CATUNIT_HAS))
			continue;
		kyoNoA = i;
		if (AgnKakuMatZok(condX, listX, catLocA.imi, KYOGROUP_KAKU_X * KYOTBL_GROUP) == 1) {
			for (j = KYOGROUP_KAKU_Y * KYOTBL_GROUP; kyoTbl[j].kind != KYOKIND_END; j++) {
				m0string(&catLocB, sizeof(catLocB));
				if (kyoTbl[j].kind == KYOKIND_DIC)
					CatGetLoc(&catLocB, j);
				if (condY != CATUNIT_ANY) {
					if (agnKohoY != AGNKOHO_1)
						continue;
					info = AgnGetWordInfo(agnPosY);
					if (info->hyokiNo != kyoTbl[j].hyokiNo)
						continue;
				}
				if (catLocB.imi == 0 && (condY == CATUNIT_ANY || condY == CATUNIT_HAS))
					continue;
				kyoNoB = j;
				if (AgnKakuMatZok(condY, listY, catLocB.imi, KYOGROUP_KAKU_Y * KYOTBL_GROUP) == 1)
					return AgnChgKakuMain();
			}
		}
	}
	return CATRES_NONE;
}

/*
 * Whether the meanings of a word satisfy the condition. A list has its length, then two bytes for each attribute, or
 * ZOKUSEI_ANY. `start` is the first word of the phrase.
 */
int CAnalysis::AgnKakuMatZok(unsigned char cond, short list, short imi, short start)
{
	short listPos;
	short imiPos;
	register short i;
	register short j;

	if (cond == CATUNIT_NOTHING)
		return AgnKakuMatZokNothing(list, start);
	if (imi == 0 && cond == CATUNIT_NOT)
		return CATRES_FOUND;

	for (imiPos = imi + 1, i = 0; i < kyoBuf[imi]; imiPos += 2, i++) {
		for (listPos = list + 1, j = 0; j < kyoBuf[list]; listPos += 2, j++) {
			if (kyoBuf[listPos] == ZOKUSEI_ANY
			    || (kyoBuf[imiPos] == kyoBuf[listPos]
			        && (kyoBuf[listPos + 1] == ZOKUSEI_ANY || kyoBuf[imiPos + 1] == kyoBuf[listPos + 1]))) {
				if (cond == CATUNIT_ANY || cond == CATUNIT_HAS)
					return CATRES_FOUND;
				if (cond == CATUNIT_NOT)
					return CATRES_NONE;
			}
		}
	}
	if (cond == CATUNIT_NOT)
		return CATRES_FOUND;
	return CATRES_NONE;
}

/* Whether none of the words of the phrase has one of the attributes. */
int CAnalysis::AgnKakuMatZokNothing(short list, short start)
{
	CAT_LOC loc;
	short listPos;
	short imiPos;
	register short i;
	register short j;
	register short k;

	for (i = start; kyoTbl[i].kind != KYOKIND_END; i++) {
		m0string(&loc, sizeof(loc));
		if (kyoTbl[i].kind == KYOKIND_DIC)
			CatGetLoc(&loc, i);
		if (loc.imi == 0)
			continue;
		for (imiPos = loc.imi + 1, j = 0; j < kyoBuf[loc.imi]; imiPos += 2, j++) {
			for (listPos = list + 1, k = 0; k < kyoBuf[list]; listPos += 2, k++) {
				if (kyoBuf[listPos] == ZOKUSEI_ANY
				    || (kyoBuf[imiPos] == kyoBuf[listPos]
				        && (kyoBuf[listPos + 1] == ZOKUSEI_ANY
				            || kyoBuf[imiPos + 1] == kyoBuf[listPos + 1])))
					return CATRES_NONE;
			}
		}
	}
	return CATRES_FOUND;
}
