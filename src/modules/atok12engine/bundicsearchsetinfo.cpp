/*
 * CAnalysis: the words of the dictionaries that can take the place of the one of a phrase, for the choice by field
 * (bunya): the search, the list of the candidates (jikoho) and the change of the phrase.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "bunjosi.h"
#include "bunconv.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "kana.h"
#include "mstrlen.h"

/* The results of BunDicSearch(). */
#define BUNDIC_FOUND 1
#define BUNDIC_END 2
#define BUNDIC_SKIP 3 /* not this one, go on */

/*
 * Prepares the search: the reading of the stem, or with some characters more or less, and the parts of speech to
 * accept, from what the phrase and those beside it are.
 */
int CAnalysis::BunDicSearchSetInfo(BUN_EACH_INFO *info, short stemKind)
{
	short i;
	short len;
	short no;

	if (stemKind & info->searched)
		return 1;
	no = info->bunsetuNo;
	dicGetCall = DICCALL_BUN_FIRST;
	dicYomiStart = engine->yomiPos[no];
	dicYomiEnd = engine->yomiPos[no + 1] - info->bunsetu->fuzoLen; /* here it is one after the last character */
	if (stemKind == BUNSTEM_CHANGED) {
		dicYomiEnd += info->stemDiff;
		if (dicYomiEnd < 0 || engine->yomiPos[no + 1] < dicYomiEnd)
			return 0;
	}
	for (i = dicYomiStart, len = 0; i < dicYomiEnd; i++, len++) {
		if (*(engine->yomiAttrBuf + i) & YOMI_FIXED)
			return 0;
		findYomi[len] = *(engine->yomiBuf + i);
	}
	findYomi[len] = 0;
	if (CatChkLenDicGet() != 1)
		return 0;

	m0string(findHinsiMask, HINPOS_GODAN);
	if (info->bunsetu->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
		findHinsiMask[HINPOS_DOSHI] = ANLHIN_SAHEN;
	} else if (info->bunsetu->hinsi[HINPOS_DOSHI] & ANLHIN_ZAHEN) {
		findHinsiMask[HINPOS_DOSHI] = ANLHIN_ZAHEN;
	} else if ((info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
	    && (info->bunsetu->bunyaSize < BUNREC_FIRST || !(info->bunsetu->bunya[0] & BUNWORD_SUSHI_JOSUSHI))) {
		findHinsiMask[HINPOS_FUKUSHI] = ANLHIN_FUKUSHI;
	} else if (no > 0 && (engine->bunBunsetu[no - 1].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
	    && engine->bunBunsetu[no - 1].fuzoLen == 0 && (info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)) {
		/* The suffix "tou" (and others) is right after any noun. */
		if (info->yomi[0] == KANA_TO && info->yomi[1] == KANA_U && info->yomi[2] == 0)
			return 0;
		findHinsiMask[HINPOS_MEISHI] = ANLHIN_SETSUBIGO;
	} else if (no > 0 && (engine->bunBunsetu[no - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
	    && (info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)) {
		findHinsiMask[HINPOS_MEISHI] = ANLHIN_JOSUSHI;
	} else if (no < engine->bunsetuNum - 1 && (info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
	    && (engine->bunBunsetu[no + 1].hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)) {
		findHinsiMask[HINPOS_MEISHI] = ANLHIN_SUSHI;
	} else if ((info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI)
	    && (info->bunsetu->bunyaSize < BUNREC_FIRST || !(info->bunsetu->bunya[0] & BUNWORD_SUSHI))) {
		findHinsiMask[HINPOS_FUKUSHI] = ANLHIN_KANDOSHI;
	} else if (no < engine->bunsetuNum - 1 && (info->bunsetu->hyokiNo & HYOKINO_SETTOGO)
	    && (engine->bunBunsetu[no + 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		findHinsiMask[HINPOS_MEISHI] = ANLHIN_KANSUSHI;
	} else if (no < engine->bunsetuNum - 1 && (info->bunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_SETTOGO)
	    && info->bunsetu->fuzoLen == 0 && (engine->bunBunsetu[no + 1].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)) {
		findHinsiMask[HINPOS_MEISHI] = ANLHIN_SETTOGO;
	} else {
		findHinsiMask[HINPOS_KOYU] = ANLHIN_KOYU_MASK;
		findHinsiMask[HINPOS_MEISHI] =
		    ANLHIN_MEISHI_FUTSU | ANLHIN_SUSHI | ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI | ANLHIN_KANSUSHI;
		findHinsiMask[HINPOS_FUKUSHI] = ANLHIN_FUKUSHI | ANLHIN_RENTAISHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI;
		findHinsiMask[HINPOS_DOSHI] = 0;
	}
	checkDicDoshi = 0;
	afterMeishiOk = 0;
	setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
	return 1;
}

/* The next word: BUNDIC_*. It must have a field, or be a numeral. */
int CAnalysis::BunDicSearch(short no)
{
	if (DicGet() == -1)
		return BUNDIC_END;
	if (HinMatch() == -1 || !BunDicChkTangoHinsi())
		return BUNDIC_SKIP;
	if (findBunya.size <= BUNREC_FIRST && !(findHinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
		return BUNDIC_SKIP;
	return BUNDIC_FOUND;
}

/* Looks for a word with one of the fields bunyaNo and gives it to the phrase. The words before it become candidates. */
int CAnalysis::BunDicSeekJikoho(BUN_EACH_INFO *info, unsigned char *bunyaNo, short stemKind)
{
	short i;
	short rec;
	short num;
	short res;

	if (stemKind & info->searched) {
		if (BunDicSeekAmongExistingJikoho(info, bunyaNo) == 1)
			return 1;
		return 0;
	}
	if (!info->jikoho)
		info->jikoho = new BUN_JIKOHO_TBL[JIKOHO_MAX];
	if (stemKind == BUNSTEM_CHANGED)
		num = info->jikohoNumDefault;
	else
		num = 0;

	for (;;) {
		res = BunDicSearch(info->bunsetuNo);
		if (res == BUNDIC_END || num == JIKOHO_MAX) {
			info->jikohoNum = num;
			info->searched |= stemKind;
			return 0;
		} else if (res == BUNDIC_SKIP) {
			dicGetCall = DICCALL_BUN_NEXT;
		} else if (res == BUNDIC_FOUND) {
			dicGetCall = DICCALL_BUN_NEXT;
			for (rec = BUNREC_FIRST; rec < (short)findBunya.size; rec += BUNREC_SIZE) {
				if (!(findBunya.bunya[rec + BUNREC_USE] & engine->bunConv->use)
				    || (findBunya.bunya[rec + BUNREC_POINT] & BUNPOINT_NUMERAL))
					continue;
				for (i = 0; bunyaNo[i] != 0; i++) {
					if (bunyaNo[i] == findBunya.bunya[rec]) {
						BunDicSetJikohoInfo(&info->jikoho[num++]);
						info->jikohoNum = num;
						if (stemKind == BUNSTEM_DEFAULT)
							info->jikohoNumDefault = num;
						info->jikohoNo = num - 1;
						info->searched |= stemKind;
						/* NOTE: bug: without room the word stays, but it counts as changed. */
						BunDicChgMentionInfo(info);
						return 1;
					}
				}
			}
			BunDicSetJikohoInfo(&info->jikoho[num++]);
		}
	}
	info->jikohoNum = 0; /* redundant as written; the same below */
	info->searched = 0;
	return 0;
}

/* Adds all the words to the candidates and returns how many these are; it does not write jikohoNum. */
int CAnalysis::BunDicGetJikoho(BUN_EACH_INFO *info, short stemKind)
{
	short num;
	short res;

	if (stemKind & info->searched)
		return info->jikohoNum;
	if (!info->jikoho)
		info->jikoho = new BUN_JIKOHO_TBL[JIKOHO_MAX];
	num = info->jikohoNum;

	for (;;) {
		res = BunDicSearch(info->bunsetuNo);
		if (res == BUNDIC_END || num == JIKOHO_MAX) {
			return num;
		} else if (res == BUNDIC_SKIP) {
			dicGetCall = DICCALL_BUN_NEXT;
		} else if (res == BUNDIC_FOUND) {
			dicGetCall = DICCALL_BUN_NEXT;
			BunDicSetJikohoInfo(&info->jikoho[num++]);
		}
	}
	info->searched = 0; /* redundant as written; the same below */
	return 0;
}

/* The same as BunDicSeekJikoho(), when the candidates are there already. */
int CAnalysis::BunDicSeekAmongExistingJikoho(BUN_EACH_INFO *info, unsigned char *bunyaNo)
{
	short i;
	short rec;
	short n;

	if (!info->jikoho)
		return 0;
	for (i = 0; i < info->jikohoNum; i++) {
		for (rec = BUNREC_FIRST; rec < info->jikoho[i].bunyaSize; rec += BUNREC_SIZE) {
			if (!(info->jikoho[i].bunya[rec + BUNREC_USE] & engine->bunConv->use)
			    || (info->jikoho[i].bunya[rec + BUNREC_POINT] & BUNPOINT_NUMERAL))
				continue;
			for (n = 0; bunyaNo[n] != 0; n++) {
				if (bunyaNo[n] == info->jikoho[i].bunya[rec]) {
					info->jikohoNo = i;
					if (!BunDicChgMentionInfo(info))
						return 0;
					return 1;
				}
			}
		}
	}
	return 0;
}

/* Nothing is checked: always 1. */
int CAnalysis::BunDicChkTangoHinsi()
{
	return 1;
}

void CAnalysis::BunDicSetJikohoInfo(BUN_JIKOHO_TBL *jikoho)
{
	jikoho->hyokiLen = mstrlen_w(findHyoki);
	jikoho->hyokiNo = findHyokiNo & HYOKINO_MASK;
	copynum_w(jikoho->hyokiLen, findHyoki, jikoho->hyoki);
	copynum(sizeof(findHinsi), findHinsi, jikoho->hinsi);
	jikoho->imiSize = findImi.size;
	copynum((unsigned char)findImi.size, findImi.imi, jikoho->imi);
	jikoho->bunyaSize = findBunya.size;
	copynum((unsigned char)findBunya.size, findBunya.bunya, jikoho->bunya);
	return;
}

/* Gives the phrase the candidate jikohoNo. The words attached to it change too when the stem is not the same. */
int CAnalysis::BunDicChgMentionInfo(BUN_EACH_INFO *info)
{
	short no;
	short fuzoDiff;

	no = info->jikohoNo;
	if (no < info->jikohoNumDefault)
		fuzoDiff = 0;
	else
		fuzoDiff = -info->stemDiff;
	if (!info->jikoho)
		return 0;
	if (!BunDicChgMention(info->jikoho[no].hyokiLen * 2, info->jikoho[no].hyoki, info->bunsetuNo, fuzoDiff))
		return 0;
	BunDicChgWordInfo(info, fuzoDiff);
	info->kind = BUNKIND_FIXED;
	return 1;
}

/*
 * Changes the written form in the answer and moves the phrases after it. The sizes are in bytes. Returns 0 if there is
 * no room.
 */
int CAnalysis::BunDicChgMention(short size, unsigned short *hyoki, short no, short fuzoDiff)
{
	short fuzoLen;
	short fuzoSize;
	short diff;
	unsigned short fuzoHyoki[88];
	short i;
	short moveSize;

	fuzoLen = engine->bunBunsetu[no].fuzoLen + fuzoDiff;
	fuzoSize =
	    Yomi2Hyoki(&engine->yomiBuf[engine->yomiPos[no + 1] - fuzoLen], fuzoLen, fuzoHyoki, HYOKI_LEN_MAX, 1, 0);
	fuzoSize *= 2;
	diff = size + fuzoSize - (engine->bunHyokiPos[no + 1] - engine->bunHyokiPos[no]);
	if (diff + engine->bunHyokiPos[engine->bunsetuNum] >= HYOKI_SIZE_MAX)
		return 0;

	moveSize = engine->bunHyokiPos[engine->bunsetuNum] - engine->bunHyokiPos[no + 1];
	copynum(moveSize, &engine->bunHyoki[engine->bunHyokiPos[no + 1]],
	    &engine->bunHyoki[engine->bunHyokiPos[no + 1] + diff]);
	for (i = no + 1; i <= engine->bunsetuNum; i++)
		engine->bunHyokiPos[i] += diff;
	copynum_w(size / 2, hyoki, (unsigned short *)&engine->bunHyoki[engine->bunHyokiPos[no]]);
	copynum_w(fuzoSize / 2, fuzoHyoki, (unsigned short *)&engine->bunHyoki[engine->bunHyokiPos[no] + size]);
	return 1;
}

void CAnalysis::BunDicChgWordInfo(BUN_EACH_INFO *info, short fuzoDiff)
{
	unsigned char fuzoLen;
	BUN_JIKOHO_TBL *jikoho;

	jikoho = &info->jikoho[info->jikohoNo];
	/* NOTE: bug: with another stem the size of the attached words changes too, and it is not counted. */
	*engine->bunHyokiSize += jikoho->hyokiLen * 2 - info->bunsetu->hyokiSize;
	info->bunsetu->hyokiSize = jikoho->hyokiLen * 2;
	info->bunsetu->hyokiNo = jikoho->hyokiNo;
	fuzoLen = info->bunsetu->fuzoLen + fuzoDiff;
	info->bunsetu->fuzoLen = fuzoLen;
	copynum(sizeof(jikoho->hinsi), jikoho->hinsi, info->bunsetu->hinsi);
	info->bunsetu->imiSize = jikoho->imiSize;
	copynum(jikoho->imiSize, jikoho->imi, info->bunsetu->imi);
	info->bunsetu->bunyaSize = jikoho->bunyaSize;
	copynum(jikoho->bunyaSize, jikoho->bunya, info->bunsetu->bunya);
	info->bunsetu->bunyaSet = 1;
}
