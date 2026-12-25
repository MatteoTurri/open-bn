/*
 * CAnalysis: gives the phrases the words that the new examination (SepAgain), or CSiji after it, found together in a
 * category: the written form in the answer, the categories beside it and the data of the word. Of the written forms the
 * positions and what is called a size are in bytes, the lengths in characters.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "constsiji.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "mstrlen.h"
#include "puchar.h"
#include "siji.h"

#define AGNCHG_HYOKI_MAX 64 /* characters of the written form of a phrase */
#define AGNCHG_HYOKI_SIZE 72 /* of the buffers for it */

/*
 * A phrase and its predicate get the words kyoNoA and kyoNoB; CATRES_*. A proper noun is not taken from the second
 * candidate. A learnt pair that the user cancelled is worth CATRANK_HYOKI if nothing was found yet, else nothing.
 */
int CAnalysis::AgnChgKkrMain()
{
	register short lenA;
	register short lenB;
	unsigned short *strA;
	unsigned short *strB;
	short ok;
	short result;
	unsigned short hyokiA[AGNCHG_HYOKI_SIZE];
	unsigned short hyokiB[AGNCHG_HYOKI_SIZE];

	if (agnKakariKoho == AGNKOHO_2 && (kyoTbl[kyoNoA].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
	    && (kyoTbl[kyoNoA].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI))
		return CATRES_NONE;

	result = CATRES_NONE;
	lenA = kyoTbl[kyoNoA].hyokiLen;
	lenB = kyoTbl[kyoNoB].hyokiLen;
	strA = (unsigned short *)&kyoBuf[kyoTbl[kyoNoA].hyokiPos];
	strB = (unsigned short *)&kyoBuf[kyoTbl[kyoNoB].hyokiPos];
	if (catRankCur == CATRANK_LEARN) {
		ok = 1;
		copynum_w(lenA, strA, hyokiA);
		copynum_w(lenB, strB, hyokiB);
		hyokiA[lenA] = 0;
		hyokiB[lenB] = 0;
		if (GetCatCancel(hyokiA, hyokiB, CATSET_KYOKI))
			ok = 0;
		if (GetCatCancel(hyokiA, hyokiB, CATSET_KYOKI_TMP))
			ok = 0;
		if (GetCatCancel(hyokiB, hyokiA, CATSET_KYOKI))
			ok = 0;
		if (GetCatCancel(hyokiB, hyokiA, CATSET_KYOKI_TMP))
			ok = 0;
		if (ok == 1)
			catRank = CATRANK_LEARN;
		else if (catRank == CATRANK_NONE)
			catRank = CATRANK_HYOKI;
		else
			return CATRES_NONE;
	} else if (catRankCur == CATRANK_HYOKI) {
		catRank = CATRANK_HYOKI;
	} else if (catRankCur == CATRANK_ZOKUSEI) {
		catRank = CATRANK_ZOKUSEI;
	}

	CatGetKyoTbl2CatKh(catA, &kyoTbl[kyoNoA], &kyoTbl[kyoNoB]);
	CatGetKyoTbl2CatKh(catB, &kyoTbl[kyoNoB], &kyoTbl[kyoNoA]);
	if (AgnChgKakari(agnKakariPos, agnUkePos, yomiA, yomiAttrA, kohoA, catA, agnKakariKoho) == 1)
		result = CATRES_FOUND;
	if (AgnChgUke(agnKakariPos, agnUkePos, yomiB, yomiAttrB, kohoB, catB, agnUkeKoho) == 1)
		result = CATRES_FOUND;
	return result;
}

/*
 * Two phrases, X and Y, with the same predicate, C; CATRES_*. The pair of C is made of both words, the smaller one
 * first, or only of the one of Y if they are too long. X and Y do not change if they are decided, or if the word is the
 * one that CSiji has put there.
 */
int CAnalysis::AgnChgKakuMain()
{
	register short lenA;
	register short lenB;
	register short lenC;
	unsigned short *strA;
	unsigned short *strB;
	unsigned short *strC;
	unsigned short hyokiA[AGNCHG_HYOKI_SIZE];
	short result;

	result = CATRES_NONE;
	lenA = kyoTbl[kyoNoA].hyokiLen;
	lenB = kyoTbl[kyoNoB].hyokiLen;
	lenC = kyoTbl[kyoNoC].hyokiLen; /* redundant as written */
	strA = (unsigned short *)&kyoBuf[kyoTbl[kyoNoA].hyokiPos];
	strB = (unsigned short *)&kyoBuf[kyoTbl[kyoNoB].hyokiPos];
	strC = (unsigned short *)&kyoBuf[kyoTbl[kyoNoC].hyokiPos]; /* redundant as written */
	CatGetKyoTbl2CatKh(catA, &kyoTbl[kyoNoA], &kyoTbl[kyoNoC]);
	CatGetKyoTbl2CatKh(catB, &kyoTbl[kyoNoB], &kyoTbl[kyoNoC]);
	CatGetKyoTbl2CatKh(catC, &kyoTbl[kyoNoC], &kyoTbl[kyoNoB]);

	if (lenA + lenB + 2 <= AGNCHG_HYOKI_MAX) {
		copynum_w(lenA, strA, hyokiA);
		hyokiA[lenA] = 0;
		if (yystrcmp_w(hyokiA, catC->pairHyoki) > 0) {
			catC->pairHyoki[lenB] = CATPAIR_SEPARATOR;
			copynum_w(lenA, strA, &catC->pairHyoki[lenB + 1]);
		} else {
			copynum_w(lenA, strA, catC->pairHyoki);
			catC->pairHyoki[lenA] = CATPAIR_SEPARATOR;
			copynum_w(lenB, strB, &catC->pairHyoki[lenA + 1]);
		}
		catC->pairHyoki[lenA + lenB + 1] = 0;
	}

	if (agnPosX >= agnActiveStart && !(siji && siji->IsSwapped_SiAndSe() && agnPosX == siji->GetIndexSi())) {
		catFix = CATFIX_NONE;
		if (AgnChgKakari(agnPosX, agnUkePos, yomiA, yomiAttrA, kohoA, catA, agnKohoX) == 1)
			result = CATRES_FOUND;
	}
	if (agnPosY >= agnActiveStart && !(siji && siji->IsSwapped_SiAndSe() && agnPosY == siji->GetIndexSi())) {
		catFix = CATFIX_NONE;
		if (AgnChgKakari(agnPosY, agnUkePos, yomiB, yomiAttrB, kohoB, catB, agnKohoY) == 1)
			result = CATRES_FOUND;
	}
	if (AgnChgUke(agnPosY, agnUkePos, yomiC, yomiAttrC, kohoC, catC, agnUkeKoho) == 1)
		result = CATRES_FOUND;
	return result;
}

/*
 * Gives the phrase its new word. Returns 0 if its word is fixed, if there is no room or if the user cancelled the pair,
 * that then stays beside the phrase as CATSET_CANCEL.
 */
int CAnalysis::AgnChgKakari(short no, short uke, unsigned char *yomi, unsigned char *yomiAttr, KHSUB *koho, CAT_KH *cat,
    short kohoNo)
{
	unsigned short *hyoki;
	unsigned short newHyoki[AGNCHG_HYOKI_SIZE];
	short len;
	short wordLen;
	short fuzoLen;
	short oldSize;
	short hyokiSize;
	short pairSize;
	short catEnd;
	register short i;

	if (catFix == CATFIX_FIRST) {
		if (catMode == CATMODE_AGN_KKR)
			agnBunsetu[no].distance = uke - no;
		return 0;
	}
	oldSize = AgnGetMentionString(no, &hyoki) * 2;
	hyokiSize = mstrlen_w(cat->tango.hyoki) * 2;
	pairSize = mstrlen_w(cat->pairHyoki) * 2;

	mstrcpy_w(newHyoki, cat->tango.hyoki);
	wordLen = hyokiSize / 2;
	len = wordLen;
	fuzoLen = koho->len - koho->partLen[KOHOPART_WORD];
	if (fuzoLen > 0)
		len += Yomi2Hyoki(yomi + koho->partLen[KOHOPART_WORD], fuzoLen, &newHyoki[len], AGNCHG_HYOKI_MAX - len,
		    1, 0);
	newHyoki[len] = 0;
	if (engine->hyokiStart + *engine->agnHyokiSize + (len * 2 - oldSize) >= HYOKI_SIZE_MAX)
		return 0;

	/* The end of the last category. */
	for (i = engine->bunsetuStart + engine->bunsetuNum - 1, catEnd = 0; i >= 0; i--) {
		if (engine->agnCatSet[i]) {
			catEnd = engine->agnCatTop2[i] + engine->agnCatSize2[i];
			break;
		}
	}
	if (catEnd + (hyokiSize + pairSize) >= HYOKI_SIZE_MAX)
		return 0;

	if (GetCatCancel(cat->tango.hyoki, cat->pairHyoki, CATSET_KYOKI)) {
		AgnChgCat(no, cat, CATSET_CANCEL);
		return 0;
	}
	if (catMode == CATMODE_AGN_KKR)
		agnBunsetu[no].distance = uke - no;
	if (kohoNo == AGNKOHO_2)
		AgnChgKohoReverse(no);
	AgnChgMention(no, newHyoki, oldSize, len * 2);
	AgnChgCat(no, cat, CATSET_KYOKI);
	AgnChgWordInfo(no, cat, wordLen * 2);
	return 1;
}

/* The same for the predicate, that is never fixed. While CSiji runs it can refuse the word, and marks the pair. */
int CAnalysis::AgnChgUke(short kakari, short no, unsigned char *yomi, unsigned char *yomiAttr, KHSUB *koho, CAT_KH *cat,
    short kohoNo)
{
	unsigned short *hyoki;
	unsigned short newHyoki[AGNCHG_HYOKI_SIZE];
	short len;
	short wordLen;
	short fuzoLen;
	short oldSize;
	short hyokiSize;
	short pairSize;
	short catEnd;
	register short i;

	if (siji && siji->IsRunning()) {
		if (!siji->CheckRentaiKeitai(cat->hinsi))
			return 0;
		if (!siji->InsertSharpInHyoki(cat->pairHyoki))
			return 0;
	}
	oldSize = AgnGetMentionString(no, &hyoki) * 2;
	hyokiSize = mstrlen_w(cat->tango.hyoki) * 2;
	pairSize = mstrlen_w(cat->pairHyoki) * 2;

	mstrcpy_w(newHyoki, cat->tango.hyoki);
	wordLen = hyokiSize / 2;
	len = wordLen;
	fuzoLen = koho->len - koho->partLen[KOHOPART_WORD];
	if (fuzoLen > 0)
		len += Yomi2Hyoki(yomi + koho->partLen[KOHOPART_WORD], fuzoLen, &newHyoki[len], AGNCHG_HYOKI_MAX - len,
		    1, 0);
	newHyoki[len] = 0;
	if (engine->hyokiStart + *engine->agnHyokiSize + (len * 2 - oldSize) >= HYOKI_SIZE_MAX)
		return 0;

	for (i = engine->bunsetuStart + engine->bunsetuNum - 1, catEnd = 0; i >= 0; i--) {
		if (engine->agnCatSet[i]) {
			catEnd = engine->agnCatTop2[i] + engine->agnCatSize2[i];
			break;
		}
	}
	if (catEnd + (hyokiSize + pairSize) >= HYOKI_SIZE_MAX)
		return 0;

	if (GetCatCancel(cat->tango.hyoki, cat->pairHyoki, CATSET_KYOKI)) {
		AgnChgCat(no, cat, CATSET_CANCEL);
		return 0;
	}
	if (catMode == CATMODE_AGN_KKR)
		agnBunsetu[no].distance = no - kakari;

	int isChanged = 0;
	if (siji && siji->IsRunning()) {
		CPUChar oldWord((unsigned char *)hyoki, AgnGetWordInfo(no)->hyokiSize);
		CPUChar newWord((unsigned char *)newHyoki, wordLen * 2);

		isChanged = oldWord != newWord;
	}
	if (kohoNo == AGNKOHO_2)
		AgnChgKohoReverse(no);
	AgnChgMention(no, newHyoki, oldSize, len * 2);
	AgnChgCat(no, cat, CATSET_KYOKI);
	AgnChgWordInfo(no, cat, wordLen * 2);

	if (no >= agnDecNum) {
		short pos = no - agnDecNum;

		engine->catPos[pos] &= ~(CATPOS_SIJI | CATPOS_SIJI_CHANGED);
		if (siji && siji->IsRunning()) {
			engine->catPos[pos] |= CATPOS_SIJI;
			if (isChanged)
				engine->catPos[pos] |= CATPOS_SIJI_CHANGED;
		}
	} else {
		/* Nothing for the phrases already decided. */
	}
	return 1;
}

/* The second candidate takes the place of the word, and the word its place. */
void CAnalysis::AgnChgKohoReverse(short no)
{
	HTBL2 tmp;
	HTBL2 *info;
	HTBL2 *info2;

	info = AgnGetWordInfo(no);
	if (siji && siji->IsRunning() && siji->IsGettingShortDaian())
		info2 = &engine->bunsetuDaian[no - agnActiveStart];
	else
		info2 = &engine->bunsetu2[no - agnActiveStart];
	copynum(sizeof(HTBL2), info, &tmp);
	copynum(sizeof(HTBL2), info2, info);
	copynum(sizeof(HTBL2), &tmp, info2);
}

/* Changes the written form in the answer and moves the phrases after it. */
void CAnalysis::AgnChgMention(short no, unsigned short *hyoki, short oldSize, short newSize)
{
	short next;
	short end;
	short size;
	short diff;
	short i;

	next = no - agnDecNum + 1;
	diff = newSize - oldSize;
	if (next < engine->bunsetuStart + engine->bunsetuNum) {
		end = engine->hyokiStart + engine->agnHyokiPos[next];
		if (diff) {
			size =
			    engine->agnHyokiPos[engine->bunsetuStart + engine->bunsetuNum] - engine->agnHyokiPos[next];
			copynum(size, &engine->agnHyoki[end], &engine->agnHyoki[end + diff]);
			for (i = engine->bunsetuStart + engine->bunsetuNum; i >= next; i--)
				engine->agnHyokiPos[i] += diff;
		}
	} else {
		end = engine->hyokiStart + engine->agnHyokiPos[engine->bunsetuStart + engine->bunsetuNum];
		engine->agnHyokiPos[engine->bunsetuStart + engine->bunsetuNum] += diff;
	}
	copynum(newSize, hyoki, &engine->agnHyoki[end - oldSize]);
	*engine->agnHyokiSize += diff;
}

/* Writes the category of the phrase, the word and the one that it goes with, and moves those after it. */
void CAnalysis::AgnChgCat(short no, CAT_KH *cat, unsigned char set)
{
	short pos;
	short top;
	short catEnd;
	short oldSize;
	short hyokiSize;
	short pairSize;
	short newSize;
	register short i;

	pos = no - agnDecNum;
	oldSize = engine->agnCatSize[pos] + engine->agnCatSize2[pos];
	hyokiSize = mstrlen_w(cat->tango.hyoki) * 2;
	pairSize = mstrlen_w(cat->pairHyoki) * 2;
	newSize = hyokiSize + pairSize;

	/* Its place: that of the old one, or after the last one of the phrases before. */
	for (i = pos, top = 0; i >= 0; i--) {
		if (engine->agnCatSet[i]) {
			if (i == pos)
				top = engine->agnCatTop[pos];
			else
				top = engine->agnCatTop2[i] + engine->agnCatSize2[i];
			break;
		}
	}
	for (i = engine->bunsetuStart + engine->bunsetuNum - 1, catEnd = 0; i >= 0; i--) {
		if (engine->agnCatSet[i]) {
			catEnd = engine->agnCatTop2[i] + engine->agnCatSize2[i];
			break;
		}
	}
	if (top < catEnd && oldSize != newSize)
		copynum(catEnd - top, &engine->agnCatHyoki[top + oldSize], &engine->agnCatHyoki[top + newSize]);

	engine->agnCatSet[pos] = set;
	engine->agnCatPos[pos] = 0;
	engine->agnCatTop[pos] = top;
	engine->agnCatTop2[pos] = top + hyokiSize;
	engine->agnCatSize[pos] = hyokiSize;
	engine->agnCatSize2[pos] = pairSize;
	copynum(hyokiSize, cat->tango.hyoki, &engine->agnCatHyoki[top]);
	copynum(pairSize, cat->pairHyoki, &engine->agnCatHyoki[top + hyokiSize]);

	if (pos < engine->bunsetuStart + engine->bunsetuNum - 1) {
		for (i = engine->bunsetuStart + engine->bunsetuNum - 1; i > pos; i--) {
			if (engine->agnCatSet[i]) {
				engine->agnCatTop[i] += newSize - oldSize;
				engine->agnCatTop2[i] += newSize - oldSize;
			}
		}
	}
}

void CAnalysis::AgnChgWordInfo(short no, CAT_KH *cat, short hyokiSize)
{
	short pos;

	pos = no - agnDecNum;
	engine->agnBunsetu[pos].hyokiSize = hyokiSize;
	engine->agnBunsetu[pos].hyokiNo = cat->tango.hyokiNo;
	copynum(sizeof(cat->hinsi), cat->hinsi, engine->agnBunsetu[pos].hinsi);
	engine->agnBunsetu[pos].imiSize = cat->tango.imi.size;
	copynum(sizeof(cat->tango.imi.imi), cat->tango.imi.imi, engine->agnBunsetu[pos].imi);
	engine->agnBunsetu[pos].bunyaSize = cat->tango.bunya.size;
	/* NOTE: bug: the size of the meanings: the fields after the third one stay those of the word before. */
	copynum(sizeof(cat->tango.imi.imi), cat->tango.bunya.bunya, engine->agnBunsetu[pos].bunya);
}
