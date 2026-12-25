/*
 * CAnalysis: the words of RepTbl (rep = replace). If the default word of the phrase A is a likely mistake (a noun in
 * the place of a particle, "function" for "yesterday"), the word of the table takes its place.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "fuzo.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "reptbl.h"

/* Returns 1 if the word has been replaced, with the number of the entry of the table. */
int CAnalysis::SepRepMain(unsigned long *repNo)
{
	if (SepRepChkCommon() != 1)
		return 0;
	if (SepRepMatMain(repNo) == 1) {
		*repNo |= REPNO_VALID;
		return 1;
	}
	return 0;
}

/* Whether a word can be replaced now: it comes from the dictionaries, and nothing that the user did fixes it. */
int CAnalysis::SepRepChkCommon()
{
	if (tangoA.hyokiNo & ~(HYOKINO_LRN_KAKARI | HYOKINO_MASK))
		return 0;
	if (engine->komagireLen > 0)
		return 0;
	if (engine->yomiCut > 0)
		return 0;
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		return 0;
	if (!answerA.len)
		return 0;
	if (yomiEnd <= 0)
		return 0;
	if (mstrlen_w(tangoA.hyoki) <= 0)
		return 0;
	return 1;
}

int CAnalysis::SepRepMatMain(unsigned long *repNo)
{
	REP_TBL *rep;
	int no;
	unsigned char *top;
	/* Without the prefix and the numeral: the phrase, its word. */
	short len;
	short wordLen;

	top = yomi + engine->startA;
	len = answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	wordLen = answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	for (no = 0; RepTbl[no].wordYomi[0]; no++) {
		rep = &RepTbl[no];
		if (answerA.affix && rep->type != REPTYPE_JOSUSI_JI && rep->type != REPTYPE_KANSUSI_DAI)
			continue;
		if (rep->match == REPMATCH_WORD && !(answerA.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL))
			continue;
		if (repNg[no] == 1)
			continue;
		if (SepRepChkSeiyakuYomi(top, len, wordLen, rep) != 1)
			continue;
		/* Not if the written form is the same, or if one of the two begins with the other. */
		if (mstrlen_w(tangoA.hyoki) <= mstrlen_w(rep->hyoki)) {
			if (ystrcmp_w(tangoA.hyoki, rep->hyoki) >= 0)
				continue;
		} else {
			if (ystrcmp_w(rep->hyoki, tangoA.hyoki) >= 0)
				continue;
		}
		if (SepRepChkTypeMain(rep) != 1)
			continue;
		if (SepRepChkDic(rep) == 1) {
			SepRepChgA(rep);
			*repNo = no;
			return 1;
		}
	}
	return 0;
}

/* Whether the phrase has the reading of the entry (seiyaku = condition). */
int CAnalysis::SepRepChkSeiyakuYomi(unsigned char *top, short len, short wordLen, REP_TBL *rep)
{
	short repLen;
	short i;

	repLen = mstrlen(rep->yomi);
	switch (rep->match) {
	case REPMATCH_BUNSETU:
		if (repLen != len)
			return 0;
		break;
	case REPMATCH_WORD:
		if (repLen != wordLen)
			return 0;
		break;
	case REPMATCH_HEAD:
		if (repLen > len)
			return 0;
		break;
	default:
		return 0;
	}
	for (i = 0; i < repLen; i++) {
		if (top[i] != rep->yomi[i])
			break;
	}
	if (i == repLen)
		return 1;
	else
		return 0;
}

/* The condition of the entry, on the phrase and on the one before it. */
int CAnalysis::SepRepChkTypeMain(REP_TBL *rep)
{
	switch (rep->type) {
	case REPTYPE_JOSI:
		if (SepRepChkTypeJosi() == 1)
			return 1;
		break;
	case REPTYPE_TIME:
		if (SepRepChkTypeTime() == 1)
			return 1;
		break;
	case REPTYPE_SAHEN:
		if (SepRepChkTypeSahen(rep) == 1)
			return 1;
		break;
	case REPTYPE_JOSUSI_JI:
		if (SepRepChkTypeJosusiJi() == 1)
			return 1;
		break;
	case REPTYPE_KANSUSI_DAI:
		if (SepRepChkTypeKansusiDai() == 1)
			return 1;
		break;
	case REPTYPE_JITAI:
		if (SepRepChkTypeJitai() == 1)
			return 1;
		break;
	case REPTYPE_TABI:
		if (SepRepChkTypeTabi() == 1)
			return 1;
		break;
	case REPTYPE_SAI:
		if (SepRepChkTypeSai() == 1)
			return 1;
		break;
	case REPTYPE_HOU:
		if (SepRepChkTypeHou() == 1)
			return 1;
		break;
	case REPTYPE_OMOI:
		if (SepRepChkTypeOmoi(rep) == 1)
			return 1;
		break;
	case REPTYPE_SEI:
		if (SepRepChkTypeSei(rep) == 1)
			return 1;
		break;
	case REPTYPE_KINOU:
		if (SepRepChkTypeKinou() == 1)
			return 1;
		break;
	case REPTYPE_KONO_ETC:
		if (SepRepChkTypeKonoEtc() == 1)
			return 1;
		break;
	default:
		break;
	}
	return 0;
}

/*
 * A particle at the head of the reading: something else follows it and no phrase is known before it, or the one before
 * is a noun with nothing attached.
 */
int CAnalysis::SepRepChkTypeJosi()
{
	short naka;

	if (engine->startA > 0)
		return 0;
	naka = SepRepChkIsKakuteiNaka();
	if (naka != 1 && start < yomiEnd)
		return 1;
	if (naka == 1 && answerP.len == answerP.partLen[KOHOPART_WORD]
	    && (answerP.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || answerP.hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
		return 1;
	return 0;
}

/* "yesterday": the next phrase begins with a kana, and is not a noun that makes a verb, a suffix or "suru". */
int CAnalysis::SepRepChkTypeTime()
{
	if (start < yomiEnd) {
		unsigned char *const hinsi = answers[bunNo].hinsi;

		if (IS_KANA(yomi[start]) && !(hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN)
		    && !(hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI))
		    && !(hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN))
			return 1;
	}
	return 0;
}

/* "sita" and "sitai" (suru) after their noun, alone or with "to", "ga", "toha", "tomo", "noha", "nomo". */
int CAnalysis::SepRepChkTypeSahen(REP_TBL *rep)
{
	unsigned char c0, c1;
	unsigned char last;
	short restLen;
	unsigned char *rest;

	if (engine->startA > 0)
		return 0;
	if (SepRepChkIsKakuteiNaka() == 1 && answerP.len == answerP.partLen[KOHOPART_WORD]
	    && answerP.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN) {
		c0 = c1 = last = 0; /* redundant as written */
		restLen = answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen - mstrlen(rep->yomi);
		if (restLen == 0)
			return 1;
		if (restLen >= 4)
			return 0;
		rest = yomi + (engine->startA + mstrlen(rep->yomi));
		if (restLen > 0) /* redundant as written */
			c0 = rest[0];
		if (restLen >= 2)
			c1 = rest[1];
		last = rest[restLen - 1];
		if (IS_KUTOUTEN(last))
			restLen--;
		if (restLen == 0 || (restLen == 1 && c0 == KANA_TO)
		    || (restLen == 2
		        && ((c0 == KANA_KA && c1 == KANA_DAKUTEN) || (c0 == KANA_TO && c1 == KANA_HA)
		            || (c0 == KANA_TO && c1 == KANA_MO) || (c0 == KANA_NO && c1 == KANA_HA)
		            || (c0 == KANA_NO && c1 == KANA_MO))))
			return 1;
	}
	return 0;
}

/* The counter of the hours: after "a.m." and "p.m.", or before "ni". */
int CAnalysis::SepRepChkTypeJosusiJi()
{
	unsigned char *fuzo;

	/* The first test is redundant as written; the same below. */
	if (answerA.affix & AFFIX_SETTOGO && answerA.affix & AFFIX_SUUSI
	    && ((answerA.affix & AFFIX_SETTOGO) == SETTOGO_GOZEN || (answerA.affix & AFFIX_SETTOGO) == SETTOGO_GOGO))
		return 1;
	if (answerA.affix & AFFIX_SUUSI && answerA.len - answerA.partLen[KOHOPART_WORD] > 0) {
		fuzo = yomi
		    + (engine->startA + answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO]
		        - answerA.suusiLen);
		if (*fuzo == KANA_NI)
			return 1;
	}
	return 0;
}

/* The counters that go with "dai" (number) before the numeral. */
int CAnalysis::SepRepChkTypeKansusiDai()
{
	if (answerA.affix & AFFIX_SETTOGO && answerA.affix & AFFIX_SUUSI
	    && (answerA.affix & AFFIX_SETTOGO) == SETTOGO_DAI)
		return 1;
	return 0;
}

/* "jitai" (itself), after a phrase that ends with "koto". */
int CAnalysis::SepRepChkTypeJitai()
{
	if (engine->startA >= 4 && prevFuzoLen >= 3 && yomi[engine->startA - 2] == KANA_KO
	    && yomi[engine->startA - 1] == KANA_TO)
		return 1;
	if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1 && answerP.len >= 4
	    && answerP.len - answerP.partLen[KOHOPART_WORD] >= 3 && preBunsetu->yomi[answerP.len - 2] == KANA_KO
	    && preBunsetu->yomi[answerP.len - 1] == KANA_TO)
		return 1;
	return 0;
}

/* "tabi" (every time), after a verb: alone, or with "ni" or a comma. */
int CAnalysis::SepRepChkTypeTabi()
{
	unsigned char *fuzo;

	if (SepRepChkIsDosiRentai() == 1) {
		if (answerA.len == answerA.partLen[KOHOPART_WORD])
			return 1;
		if (answerA.len - answerA.partLen[KOHOPART_WORD] > 0) { /* redundant as written */
			fuzo = yomi
			    + (engine->startA + answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO]
			        - answerA.suusiLen);
			if (*fuzo == KANA_NI || IS_TOUTEN(*fuzo))
				return 1;
		}
	}
	return 0;
}

/* "sai" (on the occasion), after a verb: alone, or with "ni", "ha", "mo" or a comma. */
int CAnalysis::SepRepChkTypeSai()
{
	unsigned char *fuzo;

	if (SepRepChkIsDosiRentai() == 1) {
		if (answerA.len == answerA.partLen[KOHOPART_WORD])
			return 1;
		if (answerA.len - answerA.partLen[KOHOPART_WORD] > 0) { /* redundant as written */
			fuzo = yomi
			    + (engine->startA + answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO]
			        - answerA.suusiLen);
			if (*fuzo == KANA_NI || *fuzo == KANA_HA || *fuzo == KANA_MO || IS_TOUTEN(*fuzo))
				return 1;
		}
	}
	return 0;
}

/* "hou" (rather), after a predicate. */
int CAnalysis::SepRepChkTypeHou()
{
	if (SepRepChkIsYogenRentai() == 1)
		return 1;
	return 0;
}

/* "omou" (to think), after a phrase that ends with "to". */
int CAnalysis::SepRepChkTypeOmoi(REP_TBL *rep)
{
	short len;
	short repLen;
	unsigned char *last;

	len = answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	repLen = mstrlen(rep->yomi);
	last = yomi + (engine->startA + len - 1);
	if (len == repLen || (len - repLen == 1 && IS_TOUTEN(*last))) {
		if (engine->startA >= 2 && prevFuzoLen > 0 && yomi[engine->startA - 1] == KANA_TO)
			return 1;
		if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1 && answerP.len >= 2
		    && answerP.len - answerP.partLen[KOHOPART_WORD] > 0 && preBunsetu->yomi[answerP.len - 1] == KANA_TO)
			return 1;
	}
	return 0;
}

/* "sei" (because of), after a predicate. */
int CAnalysis::SepRepChkTypeSei(REP_TBL *rep)
{
	short len;
	short repLen;
	unsigned char *last;

	len = answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	repLen = mstrlen(rep->yomi);
	last = yomi + (engine->startA + len - 1);
	if (SepRepChkIsYogenRentai() == 1 && (len == repLen || (len - repLen == 1 && IS_TOUTEN(*last))))
		return 1;
	return 0;
}

/* "function": after a noun or a phrase that goes with one, or with "ni" or "wo". */
int CAnalysis::SepRepChkTypeKinou()
{
	unsigned char *fuzo;

	if (SepRepChkIsMeisiJosiNasi() == 1 || SepRepChkIsRentai() == 1)
		return 1;
	if (answerA.len - answerA.partLen[KOHOPART_WORD] == 1) {
		fuzo = yomi
		    + (engine->startA + answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO]
		        - answerA.suusiLen);
		if (*fuzo == KANA_NI || *fuzo == KANA_WO)
			return 1;
	}
	return 0;
}

/* "kono" (this) and the like: not after a noun, and before another phrase. */
int CAnalysis::SepRepChkTypeKonoEtc()
{
	if (SepRepChkIsMeisiJosiNasi() != 1 && start < yomiEnd)
		return 1;
	return 0;
}

int CAnalysis::SepRepChkDic(REP_TBL *rep)
{
	unsigned long hyokiNo;

	return SepRepDicGet(rep->wordYomi, rep->hyoki, rep->hin, &hyokiNo);
}

/* Looks for the word with this reading, this written form and this part of speech (HIN_*). */
int CAnalysis::SepRepDicGet(unsigned char *wordYomi, unsigned short *wordHyoki, unsigned char hin,
    unsigned long *hyokiNo)
{
	unsigned char hinsi[16];
	short saveAfterMeishiOk;
	unsigned char saveMask;
	short result;

	mstrcpy(findYomi, wordYomi);
	mstrcpy_w(dicHyoki, wordHyoki);
	m0string(findHinsiMask, HINSI_ANL_SIZE);
	CatChkUsrHin(hinsi, hin);
	findHinsiMask[HINPOS_KOYU] = hinsi[HINPOS_KOYU];
	findHinsiMask[HINPOS_MEISHI] = hinsi[HINPOS_MEISHI];
	findHinsiMask[HINPOS_FUKUSHI] = hinsi[HINPOS_FUKUSHI];
	findHinsiMask[HINPOS_DOSHI] = hinsi[HINPOS_DOSHI];
	findHinsiMask[HINPOS_GODAN] = hinsi[HINPOS_GODAN];
	findHinsiMask[HINPOS_GODAN2] = hinsi[HINPOS_GODAN2];
	if (findHinsiMask[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		findHinsiMask[HINPOS_MEISHI] |= ANLHIN_MEISHI_FUTSU;
	saveMask = setubiMask;
	setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
	saveAfterMeishiOk = afterMeishiOk;
	afterMeishiOk = 0;
	dicGetCall = DICCALL_REPLACE;
	result = DicGet();
	afterMeishiOk = saveAfterMeishiOk;
	setubiMask = saveMask;
	if (result == 1) {
		*hyokiNo = findHyokiNo;
		return 1;
	}
	return 0;
}

/* Gives the word that SepRepDicGet() has found to the phrase A. */
void CAnalysis::SepRepChgA(REP_TBL *rep)
{
	short wordLen;
	short newLen;
	short isMeishi = 0; /* both words are nouns with the same length: the attached words stay good */
	unsigned char kakari;
	unsigned char route;

	wordLen = answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	newLen = mstrlen(rep->wordYomi);
	if (newLen != wordLen)
		answerA.partLen[KOHOPART_WORD] = answerA.partLen[KOHOPART_GOBI] =
		    newLen + answerA.partLen[KOHOPART_SETTOGO] + answerA.suusiLen;
	findHinsi[HINPOS_MEISHI] &= findHinsiMask[HINPOS_MEISHI];
	findHinsi[HINPOS_FUKUSHI] &= findHinsiMask[HINPOS_FUKUSHI];
	findHinsi[HINPOS_DOSHI] &= findHinsiMask[HINPOS_DOSHI];
	if (newLen == wordLen && findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	    && answerA.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL)
		isMeishi = 1;
	else
		m0string(answerA.fuzoKind, sizeof(answerA.fuzoKind));
	m0string(answerA.hinsi, sizeof(answerA.hinsi));
	copynum(HINTBL_SIZE, findHinsi, answerA.hinsi);
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		answerA.hinsi[HINPOS_GODAN] = findHinsi[HINPOS_GODAN]; /* redundant as written */
	if (findHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
		answerA.hinsi[HINPOS_GODAN] = findHinsi[HINPOS_GODAN] & findHinsiMask[HINPOS_GODAN];
		answerA.hinsi[HINPOS_GODAN2] = findHinsi[HINPOS_GODAN2] & findHinsiMask[HINPOS_GODAN2];
	}
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL)
		answerA.hinsi[HINPOS_GODAN] = RENSETU_MEISHI;
	tangoA.hyokiNo = findHyokiNo;
	findHyoki[findHyokiLen] = 0;
	mstrcpy_w(tangoA.hyoki, findHyoki);
	tangoA.imi = findImi;
	tangoA.bunya = findBunya;
	if (isMeishi == 1 || newLen == answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen) {
		kakari = SepGetAnsKakari(&answerA);
		answerA.kakari = kakari;
	} else {
		answerA.kakari = KAKARI_NONE;
	}
	route = SepGetAnsRoute(&answerA);
	answerA.route = route;
}

/* Whether answerP, the phrase before the reading, is known with its word: decided (kakutei) or not yet. */
int CAnalysis::SepRepChkIsKakuteiNaka()
{
	if (engine->preKariEnable == PREKAKU_WORD
	    || (engine->decEnable == PREKAKU_WORD && engine->preKariEnable == PREKAKU_NONE))
		return 1;
	return 0;
}

/* The phrase before goes with a noun. */
int CAnalysis::SepRepChkIsRentai()
{
	if (engine->startA > 0 && prevOn == 1 && prevKakari == KAKARI_RENTAI)
		return 1;
	if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1 && answerP.kakari == KAKARI_RENTAI)
		return 1;
	return 0;
}

/* The same, and it is a verb. */
int CAnalysis::SepRepChkIsDosiRentai()
{
	if (engine->startA > 0 && prevOn == 1 && prevHinsi[HINPOS_DOSHI] & ANLHIN_DOSHI && prevKakari == KAKARI_RENTAI)
		return 1;
	if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1 && answerP.hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI
	    && answerP.kakari == KAKARI_RENTAI)
		return 1;
	return 0;
}

/* The same, and it is a verb or an adjective. */
int CAnalysis::SepRepChkIsYogenRentai()
{
	if (engine->startA > 0 && prevOn == 1 && (prevHinsi[HINPOS_DOSHI] || prevHinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
	    && prevKakari == KAKARI_RENTAI)
		return 1;
	if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1
	    && (answerP.hinsi[HINPOS_DOSHI] || answerP.hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
	    && answerP.kakari == KAKARI_RENTAI)
		return 1;
	return 0;
}

/* The phrase before is a noun with nothing after it (josi nasi = without a particle). */
int CAnalysis::SepRepChkIsMeisiJosiNasi()
{
	if (engine->startA > 0 && prevOn == 1 && prevHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL && prevFuzoLen == 0)
		return 1;
	if (engine->startA == 0 && SepRepChkIsKakuteiNaka() == 1 && answerP.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	    && answerP.len == answerP.partLen[KOHOPART_WORD])
		return 1;
	return 0;
}
