/*
 * CAnalysis: the choice among the candidates (koho) of a phrase: the longest ones, those whose part of speech goes with
 * what stands before the phrase (kinshi, kakari), and the word of the dictionaries for the best of them.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "fuzo.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

static int IsIchidanFuzo(int len, const unsigned char *str);

/*
 * Chooses the phrase, not longer than maxLen - 1 characters: its number in koho, -1 if there is none. The word is left
 * in findHyoki, pickHinsi and the others. kinshi is what ParaKinshiSet() returns: KINSHI_*, and KAKARI_* * 0x100.
 *
 * KillKoho() cuts the candidates, and the longest ones go to kohoOrder. Of these wins the one learnt last for the
 * reading, RealTestKakariNo(), or the best one for what stands before, RealTest(); if there is none, the shorter ones
 * are tried.
 */
short CAnalysis::PickHyoki(short maxLen, short kinshi)
{
	register KHTBL *kh;
	register short i;
	register short j;
	register short no;
	short longest;
	short hyokiLen;
	short len;
	short pos;
	unsigned char gokanLen[KOHO_GROUP];

	m0string(gokanLen, KOHO_GROUP);
again:
	longest = 0;
	for (i = kohoEnd - 1; i >= kohoTop; i--) {
		kh = &koho[i];
		if (kh->len == 0)
			continue;
		while (maxLen <= kh->len)
			KohoShort(kh);
		pos = start + answerPos + kh->len;
		if (romajiPos[pos] == -1 && pos < yomiEnd)
			KohoShort(kh);
		KillKoho(kh);
		if (kh->hinsi[HINPOS_MEISHI] == 0 && kh->hinsi[HINPOS_FUKUSHI] == 0 && kh->hinsi[HINPOS_DOSHI] == 0)
			continue;
		len = kh->len;
		if (longest < len) {
			longest = len;
			SortGokan(0, i, gokanLen);
			copynum(HINTBL_SIZE, kh->hinsi, kohoHinsi);
		} else if (longest == len && longest > 0) {
			SortGokan(1, i, gokanLen);
			for (j = 0; j < HINTBL_SIZE; j++)
				kohoHinsi[j] |= kh->hinsi[j];
		}
	}

	/* Attached words without a word before them. */
	kh = &koho[(answerNum - 1) * KOHO_GROUP];
	if (uraSearch == 0 && (answerNum == 1 || answerNum == 3) && kh->partLen[KOHOPART_WORD] == 0 && kh->len != 0
	    && kh->len < maxLen) {
		findHyokiNo = HYOKINO_NO_TANGO;
		findHyoki[0] = 0;
		m0string(pickHinsi, HINTBL_SIZE);
		pickHinsi[HINPOS_MEISHI] = ANLHIN_MEISHI;
		findImi.size = 0;
		findBunya.size = 0;
		pickKohoNo = (answerNum - 1) * KOHO_GROUP;
		pickKkrHin = KKRHIN_MEISHI;
		copynum(HINTBL_SIZE, pickHinsi, pickFindHinsi);
		return pickKohoNo;
	}

	/* How far the best of the other divisions reaches. */
	j = 0;
	i = 0;
	if (answerNum >= 2) {
		i = answers[0].len;
		j = answers[1].len;
		if (kohoNo[0] != -1)
			i += koho[kohoNo[0]].len;
		if (kohoNo[1] != -1)
			j += koho[kohoNo[1]].len;
		i = i > j ? i : j;
	}
	if (longest == 0
	    || (uraSearch == 0 && (short)(answers[answerNum - 1].len + longest) < i && start >= engine->komagireLen)) {
		/*
		 * It reaches less than the others. It is good only if the first phrase of the first division is a word
		 * of three characters (two with attached words), that of this one is a word of two, and this one
		 * reaches beyond the former.
		 */
		hyokiLen = 0;
		j = mstrlen_w(tangoB[0].hyoki);
		if ((j == 3 || (j == 2 && answers[0].fuzoEnd[0] != 0))
		    && answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			if (answerNum != 1)
				hyokiLen = mstrlen_w(tangoB[answerNum - 1].hyoki);
		} else if (engine->henkanMode == HENKANMODE_FUKUGO
		    && (j == 3 || (j == 2 && answers[0].len != answers[0].partLen[KOHOPART_WORD]))) {
			if (answerNum != 1)
				hyokiLen = mstrlen_w(tangoB[answerNum - 1].hyoki);
		}
		if (longest <= 0 || hyokiLen != 2 || answers[answerNum - 1].fuzoEnd[0] != 0
		    || answers[0].len >= (unsigned char)(answers[answerNum - 1].len + longest))
			return -1;
	}

	checkDicDoshi = 0;
	if ((no = RealTestKakariNo((kinshi & 0xFF00) >> 8)) != -1 && MaxTest(no) > 0)
		return no;
	/* With PARAMODE_KUGIRI the shorter candidates are not tried: MaxTest() is called with -1 too. */
	if (((no = RealTest(kinshi & 0xFF)) != -1 || engine->paraMode == PARAMODE_KUGIRI) && MaxTest(no) > 0)
		return no;
	maxLen = longest;
	goto again;
}

/*
 * Returns the candidate, in koho, whose part of speech was learnt last for this reading, -1 if there is none. It could
 * be for the word before it, but kakariKoho is always 0 and kakari is not used.
 */
short CAnalysis::RealTestKakariNo(short kakari)
{
	register short i;
	register short j;
	register short best;
	KHTBL *kh;
	short wordLen;
	short shortLen; /* the short stem of the word (tan-gokan), 0 = it has none */
	short saveAfterMeishiOk;
	unsigned char saveMeishiMask;
	unsigned char saveSetubiMask;
	short result;
	short len;
	short settogoLen;
	short numeralLen;
	short restLen;
	unsigned char *str;
	short top;
	short end;
	short no;
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned short k;

	result = -1;
	str = &yomi[start + answerPos];
	saveMeishiMask = meishiMask;
	saveSetubiMask = setubiMask;
	saveAfterMeishiOk = afterMeishiOk;
	meishiMask = 0xFF;
	setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
	kakariKoho = 0;

	/* The longest word, then from it to the shortest stem that is a word too. */
	wordLen = 0;
	shortLen = 0;
	best = 0;
	for (i = 0; i < kohoNum; i++) {
		kh = &koho[kohoOrder[i]];
		len = kh->partLen[KOHOPART_WORD] - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen;
		if (wordLen < len) {
			wordLen = len;
			if (kh->partLen[KOHOPART_WORD] < kh->tangokanLen)
				kh->tangokanLen = 0;
			shortLen = kh->tangokanLen;
			best = i;
			settogoLen = kh->partLen[KOHOPART_SETTOGO];
			numeralLen = kh->suusiLen;
		} else if (shortLen == kh->partLen[KOHOPART_WORD] && kh->tangokanLen != 0) {
			if (kh->partLen[KOHOPART_WORD] < kh->tangokanLen)
				kh->tangokanLen = 0;
			shortLen = kh->tangokanLen;
		}
	}
	while (shortLen != 0 && wordLen != 0) {
		wordLen = 0;
		for (i = 0; i < kohoNum; i++) {
			kh = &koho[kohoOrder[i]];
			if (shortLen == kh->partLen[KOHOPART_WORD]) {
				wordLen = shortLen - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen;
				if (kh->partLen[KOHOPART_WORD] < kh->tangokanLen)
					kh->tangokanLen = 0;
				shortLen = kh->tangokanLen;
				best = i;
				settogoLen = kh->partLen[KOHOPART_SETTOGO];
				numeralLen = kh->suusiLen;
			}
		}
	}
	if (koho[kohoOrder[best]].hinsi[HINPOS_APPINFO] & ANLHIN_NO_KAKARI)
		wordLen = 0;

	if (wordLen != 0) {
		dicGetCall = DICCALL_KAKARI;
		findHyokiNo = 0;
		suusiCount = 0;
		kh = &koho[kohoOrder[best]];
		top = kh->partLen[KOHOPART_SETTOGO] + kh->suusiLen;
		end = kh->partLen[KOHOPART_WORD];
		if (ReadDic(top, end - 1, 1) == 1
		    && (kohoHinsi[HINPOS_MEISHI] & findHinsi[HINPOS_MEISHI]
		        || kohoHinsi[HINPOS_FUKUSHI] & findHinsi[HINPOS_FUKUSHI]
		        || kohoHinsi[HINPOS_DOSHI] & findHinsi[HINPOS_DOSHI])) {
			for (k = 0; k < HINSI_ANL_SIZE; k++) {
				findHinsiMask[k] = 0;
				hinsi[k] = findHinsi[k];
			}
			findHinsiMask[HINPOS_DIC_DOSHI] = findHinsi[HINPOS_DIC_DOSHI];
			checkDicDoshi = 0;
			if (!(findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST))
				checkDicDoshi = 1;
			afterMeishiOk = saveAfterMeishiOk;
			if (findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_AFTER_MEISHI)
				afterMeishiOk = 1;
			/* The first candidate with the same word and one of these parts of speech. */
			for (j = best; j < kohoNum; j++) {
				no = kohoOrder[j];
				kh = &koho[no];
				if (wordLen != kh->partLen[KOHOPART_WORD] - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen
				    || settogoLen != kh->partLen[KOHOPART_SETTOGO] || numeralLen != kh->suusiLen)
					continue;
				if (kh->affix & AFFIX_SUUSI && kh->suusiLen != 0 && kohoNum >= 2
				    && (kohoHinsi[HINPOS_MEISHI] & ~ANLHIN_JOSUSHI || kohoHinsi[HINPOS_FUKUSHI]
				        || kohoHinsi[HINPOS_DOSHI]))
					continue;
				if (!(kh->hinsi[HINPOS_MEISHI] & hinsi[HINPOS_MEISHI])
				    && !(kh->hinsi[HINPOS_FUKUSHI] & hinsi[HINPOS_FUKUSHI])
				    && !(kh->hinsi[HINPOS_DOSHI] & hinsi[HINPOS_DOSHI]))
					continue;
				findHinsiMask[HINPOS_MEISHI] = kh->hinsi[HINPOS_MEISHI] & hinsi[HINPOS_MEISHI];
				findHinsiMask[HINPOS_FUKUSHI] = kh->hinsi[HINPOS_FUKUSHI] & hinsi[HINPOS_FUKUSHI];
				findHinsiMask[HINPOS_DOSHI] = kh->hinsi[HINPOS_DOSHI] & hinsi[HINPOS_DOSHI];
				for (k = 0; k < HINSI_ANL_SIZE; k++)
					findHinsi[k] = hinsi[k];
				restLen = yomiEnd - (lastParaMode == PARAMODE_KUGIRI ? readStart : 0);
				restLen -= engine->komagireLen;
				if (restLen != kh->partLen[KOHOPART_WORD] - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen
				    && kh->suusiLen == 0)
					findHinsiMask[NUM_06] |= HINSI6_ALONE;
				if (engine->henkanMode != HENKANMODE_FUKUGO && kh->route & KOHOROUTE_TAIGEN
				    && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
				    && kh->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK && restLen != kh->len) {
					findHinsiMask[NUM_06] |= HINSI6_ALONE;
					findHinsiMask[NUM_06] |= HINSI6_ALONE_BUNSETU;
				}
				if (SetDicHin(DICHIN_KEEP, kh, 0, str) == 0)
					break;
				if (HinMatch() == -1)
					continue;
				dicGetCall = DICCALL_TANGO;
				if (start + answerPos < engine->komagireLen)
					dicGetCall = DICCALL_HYOKI;
				findHyokiNo = 0;
				suusiCount = 0;
				if (ReadDic(top, end - 1, 1) == 1) {
					findHyokiNo |= HYOKINO_LRN_KAKARI;
					HinTsumi();
					result = no;
					break;
				}
			}
		}
	}
	meishiMask = saveMeishiMask;
	setubiMask = saveSetubiMask;
	afterMeishiOk = saveAfterMeishiOk;
	return result;
}

/*
 * Returns the best candidate, in koho, for what stands before the phrase, KINSHI_*; -1 if there is none. The groups of
 * parts of speech are tried in the order of XKkr, and in each one the candidates of kohoOrder; then again without the
 * short stems, and again with all the groups and all the candidates (loose).
 */
short CAnalysis::RealTest(short kinshi)
{
	register short kkrHin;
	register short stemLen; /* only the words of this length: a short stem (tan-gokan), 0 = all */
	KHTBL *kh;
	short i;
	short j;
	short loose; /* the last pass: all the groups and the words that PassKakari() excludes are taken too */
	short noStem; /* the short stems have been tried */
	short saveAfterMeishiOk;
	unsigned char saveMeishiMask;
	unsigned char saveSetubiMask;
	short stemNo;
	short k;

	loose = 0;
	noStem = 0;
	stemNo = -1;
	saveMeishiMask = meishiMask;
	saveSetubiMask = setubiMask;
	saveAfterMeishiOk = afterMeishiOk;
again:
	stemLen = 0; /* redundant as written */
	for (i = 0; i < XKKR_SIZE; i++) {
		kkrHin = XKkr[kinshi][i];
		stemLen = 0;
		if (loose == 0 && kkrHin >= KKRHIN_ALL)
			continue;
		if (KakariCheck(kohoHinsi, kkrHin) == 0)
			continue;
		for (j = 0; j < kohoNum; j++) {
			if (stemLen == 0 && noStem == 1 && stemNo != -1) {
				kohoCur = stemNo;
				kh = &koho[kohoCur];
				stemNo = -1;
			} else {
				kohoCur = kohoOrder[j];
				kh = &koho[kohoCur];
			}
			if (kh->tangokanLen != 0 && noStem == 0) {
				k = 0; /* redundant as written */
				if (stemLen == kh->partLen[KOHOPART_WORD])
					stemNo = kohoCur;
				for (k = 0; k < kohoNum; k++) {
					if (koho[kohoOrder[k]].partLen[KOHOPART_WORD]
					        - koho[kohoOrder[k]].partLen[KOHOPART_SETTOGO]
					    == kh->tangokanLen) {
						stemLen = kh->tangokanLen;
						break;
					}
				}
				if (k == kohoNum && stemLen != 0)
					stemLen = 0;
			}
			if ((loose != 0 || (stemLen != 0 && kh->partLen[KOHOPART_WORD] == stemLen)
			        || PassKakari(kkrHin, kinshi) == 1)
			    && KakariCheck(kh->hinsi, kkrHin) != 0) {
				/* "ikiru", "ikirareru", "ikiyou": not the stem "i" */
				if (stemLen == 1
				    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
				        || kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
				    && kh->len >= 3
				    && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos - 1] == KANA_I
				    && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos] == KANA_KI) {
					if (kh->len >= 3 /* redundant as written */
					    && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos + 1] == KANA_RU)
						break;
					else if ((kh->len >= 4
					             && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos + 1]
					                 == KANA_RA
					             && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos + 2]
					                 == KANA_RE)
					    || (yomi[kh->partLen[KOHOPART_WORD] + start + answerPos + 1] == KANA_YO
					        && yomi[kh->partLen[KOHOPART_WORD] + start + answerPos + 2] == KANA_U))
						break;
				}
				if (stemLen == 0
				    || (stemLen == kh->partLen[KOHOPART_WORD]
				        && kh->hinsi[HINPOS_MEISHI] != ANLHIN_SUSHI)) {
					/* NOTE: bug: it stays so if DicCheck() fails: later suffixes are refused */
					if (kh->affix & AFFIX_SUUSI)
						setubiMask = ANLHIN_JOSUSHI;
					if (DicCheck(kkrHin) != 0) {
						meishiMask = saveMeishiMask;
						setubiMask = saveSetubiMask;
						afterMeishiOk = saveAfterMeishiOk;
						return kohoCur;
					}
				}
			}
		}
	}
	if (stemLen == 0 && noStem == 0) {
		stemLen = 0; /* redundant as written */
		noStem = 1;
		goto again;
	}
	if (loose == 0) {
		loose = 1;
		meishiMask = 0xFF;
		if (suusiLen == 0)
			setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
		afterMeishiOk = 1;
		goto again;
	}
	meishiMask = saveMeishiMask;
	setubiMask = saveSetubiMask;
	afterMeishiOk = saveAfterMeishiOk;
	return -1;
}

/* Whether there is a word of the group kkrHin for the candidate kohoCur; it is left in findHyoki and pickHinsi. */
short CAnalysis::DicCheck(short kkrHin)
{
	register short result;
	short top;
	short end;
	unsigned char *str;

	str = &yomi[start + answerPos];
	if (SetDicHin(DICHIN_GROUP, &koho[kohoCur], kkrHin, str) == 0)
		return 0;
	/* It was found already, when the first candidate was chosen. */
	if (uraSearch != 0 && pickKohoNo == kohoCur && pickKkrHin == kkrHin) {
		copynum(HINTBL_SIZE, pickFindHinsi, findHinsi);
		if (HinMatch() == 1) {
			mstrcpy_w(findHyoki, tangoB[0].hyoki);
			copynum(HINTBL_SIZE, hinsiC[0], pickHinsi);
			findHyokiNo = tangoB[0].hyokiNo;
			findImi = tangoB[0].imi;
			findBunya = tangoB[0].bunya;
			pickGodan = godanC[0];
			return 1;
		}
	}
	dicGetCall = DICCALL_TANGO;
	if (start + answerPos < engine->komagireLen)
		dicGetCall = DICCALL_HYOKI;
	result = 0; /* redundant as written */
	findHyokiNo = 0;
	suusiCount = 0;
	top = koho[kohoCur].partLen[KOHOPART_SETTOGO] + koho[kohoCur].suusiLen;
	end = koho[kohoCur].partLen[KOHOPART_WORD];
	if ((result = ReadDic(top, end - 1, 1) == 1) != 0) {
		HinTsumi();
		if (uraSearch == 0) {
			pickKohoNo = kohoCur;
			pickKkrHin = kkrHin;
			copynum(HINTBL_SIZE, findHinsi, pickFindHinsi);
		}
	}
	return result;
}

/*
 * Whether the candidate kohoCur can be taken: 0 for what has a prefix or a numeral, and for the divisions that are
 * nearly always wrong, some only if kohoHinsi says that another candidate of the same length is better. In the
 * comments, the reading with a bar where the word ends.
 */
int CAnalysis::PassKakari(short kkrHin, short kinshi)
{
	register short excluded;
	register short gobiEnd;
	KHTBL *kh;
	short wordEnd;
	short top;
	short wordLen;
	short len;
	short fuzoKosu;

	kh = &koho[kohoCur];
	wordLen = kh->partLen[KOHOPART_WORD];
	len = kh->len;
	gobiEnd = kh->partLen[KOHOPART_GOBI] + start + answerPos;
	wordEnd = kh->partLen[KOHOPART_WORD] + start + answerPos;
	top = start + answerPos;
	excluded = 0;
	for (fuzoKosu = 0; fuzoKosu < 4; fuzoKosu++) {
		if (kh->fuzoEnd[fuzoKosu] == 0)
			break;
	}
	if (kh->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI) && len - wordLen > 0
	    && yomi[gobiEnd] == KANA_KA && yomi[gobiEnd + 1] != KANA_RA && yomi[gobiEnd + 1] != KANA_DAKUTEN) {
		excluded = 1; /* "ka", but not "kara", "ga" */
	} else if (kinshi == KINSHI_RENYOU && kkrHin == KKRHIN_KEIYOSHI && len == wordLen) {
		excluded = 1;
	} else if (kh->affix != 0) {
		excluded = 1;
	} else if (wordLen < 2 && (kkrHin == KKRHIN_MEISHI_ONLY || kkrHin == KKRHIN_MEISHI) && fuzoKosu >= 2) {
		excluded = 1;
	} else if (wordLen < 2 && kkrHin == KKRHIN_SAHEN
	    && answers[answerNum - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
		excluded = 1;
	} else if (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	    && kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO]
	        & (RENSETU_KEIYOSHI_U | RENSETU_KEIYOSHI_YUU | RENSETU_KEIYOSHI_GE)) {
		excluded = 1; /* "-u", "-yuu", "-ge" */
	} else if (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U) && yomi[wordEnd] == KANA_SI) {
		excluded = 1;
	} else if ((kkrHin == KKRHIN_FUKUSHI_KEIYOSHI || kkrHin == KKRHIN_FUKUSHI_SETTOGO)
	    && (kinshi == KINSHI_NONE || kinshi == KINSHI_MEISHI || kinshi == KINSHI_RENTAI)
	    && kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	    && (yomi[wordEnd] != KANA_I
	        || (len - kh->partLen[KOHOPART_GOBI] >= 2 && yomi[gobiEnd] == KANA_YO
	            && yomi[gobiEnd + 1] == KANA_U))) {
		excluded = 1;
	} else if (kinshi == KINSHI_RENYOU && wordLen == 2 && len >= 3 && yomi[wordEnd - 2] == KANA_SI
	    && yomi[wordEnd - 1] == KANA_TA && yomi[wordEnd] == KANA_I && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
		excluded = 1; /* "sita|i" */
	} else if (kinshi == KINSHI_RENTAI && wordLen == 2 && len >= 3 && yomi[wordEnd - 2] == KANA_O
	    && yomi[wordEnd - 1] == KANA_MO && yomi[wordEnd] == KANA_I && kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI
	    && (answers[answerNum - 1].hinsi[HINPOS_DOSHI] != 0
	        || answers[answerNum - 1].hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
	        || answers[answerNum - 1].hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI)) {
		excluded = 1; /* "omo|i" */
	} else if (wordLen == 3 && len < 6 && yomi[wordEnd - 3] == KANA_KI && yomi[wordEnd - 2] == KANA_SMALL_YO
	    && yomi[wordEnd - 1] == KANA_U && yomi[wordEnd] == KANA_SI && kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
		excluded = 1; /* "kyou|si" */
		if (len == 5 && yomi[gobiEnd] >= KANA_NAKATEN && yomi[gobiEnd] != KANA_NI) {
			excluded = 0; /* one more character, but not "ni" */
		}
	} else if (kh->fuzoEnd[0] != 0) {
		if (yomi[gobiEnd] == KANA_SMALL_TU && yomi[gobiEnd + 1] == KANA_TE
		    && (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU || kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
			excluded = 1; /* "-tte" */
		} else if (yomi[gobiEnd] == KANA_NA && yomi[gobiEnd + 1] == KANA_KA && yomi[gobiEnd + 2] == KANA_DAKUTEN
		    && yomi[gobiEnd + 3] == KANA_RA && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_KAHEN) == 0
		    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) == 0 && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) == 0
		    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2) == 0) {
			excluded = 1; /* "-nagara" */
		} else if (yomi[gobiEnd] == KANA_NI
		    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN || kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI)) {
			excluded = 1; /* "-ni", but not "-ni kui" */
			if (len - wordLen >= 3 && wordLen >= 3 && yomi[gobiEnd + 1] == KANA_KU
			    && yomi[gobiEnd + 2] == KANA_I) {
				excluded = 0;
			}
		} else if (kinshi == KINSHI_RENYOU && kkrHin == KKRHIN_DOSHI && kh->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI
		    && ((kh->fuzoKind[0] & FUZOKIND_NO) == FUZOKIND_NO
		        || (kh->fuzoKind[0] & FUZOKIND_NI) == FUZOKIND_NI)) {
			excluded = 1;
		} else if (kh->partLen[KOHOPART_WORD] == 1 && yomi[wordEnd - 1] == KANA_KO && yomi[wordEnd] == KANA_U
		    && yomi[wordEnd + 1] == KANA_KA) {
			excluded = 1; /* "ko|uka" */
		} else if (kh->partLen[KOHOPART_WORD] == 1 && yomi[wordEnd - 1] == KANA_E && yomi[wordEnd] == KANA_N
		    && yomi[gobiEnd + 1] == KANA_DAKUTEN) {
			excluded = 1; /* "e|n..." */
		} else if (kh->partLen[KOHOPART_WORD] == 2 && yomi[wordEnd - 2] == KANA_KA
		    && yomi[wordEnd - 1] == KANA_KU && yomi[wordEnd] == KANA_SA
		    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
			excluded = 1; /* "kaku|sa" */
		} else if (yomi[gobiEnd] == KANA_TO && yomi[gobiEnd + 1] == KANA_SU
		    && kohoHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
			excluded = 1; /* "to su-" */
		} else if (yomi[gobiEnd] == KANA_KA && yomi[gobiEnd + 1] == KANA_NA
		    && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			excluded = 1; /* "-kana" */
		} else if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && len - wordLen == 1
		    && KutouCheck(yomi[gobiEnd]) == 1) {
			excluded = 1;
		} else if (kh->partLen[KOHOPART_WORD] == 2 && yomi[gobiEnd - 2] == KANA_TE
		    && yomi[gobiEnd - 1] == KANA_TU && yomi[gobiEnd] == KANA_TA && yomi[gobiEnd + 1] == KANA_DAKUTEN
		    && yomi[gobiEnd + 2] == KANA_SMALL_TU
		    && (yomi[gobiEnd + 3] == KANA_TE || yomi[gobiEnd + 3] == KANA_TA)
		    && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			excluded = 1; /* "tetu|datte" */
		} else if (kh->partLen[KOHOPART_WORD] == 2 && yomi[gobiEnd - 2] == KANA_MI
		    && yomi[gobiEnd - 1] == KANA_O && yomi[gobiEnd] == KANA_TO && yomi[gobiEnd + 1] == KANA_SI
		    && (yomi[gobiEnd + 2] == KANA_TE || yomi[gobiEnd + 2] == KANA_TA)
		    && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			excluded = 1; /* "mio|tosite" */
		} else if (kh->partLen[KOHOPART_WORD] == 3 && yomi[gobiEnd - 3] == KANA_SI
		    && yomi[gobiEnd - 2] == KANA_KO && yomi[gobiEnd - 1] == KANA_DAKUTEN && yomi[gobiEnd] == KANA_TO
		    && yomi[gobiEnd + 1] == KANA_SI && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		    && kohoHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
			excluded = 1; /* "sigo|tosi" */
		} else if (kh->partLen[KOHOPART_WORD] >= 3 && yomi[gobiEnd - 2] != KANA_DAKUTEN
		    && (yomi[gobiEnd - 1] == KANA_N || yomi[gobiEnd - 1] == KANA_CHOON) && yomi[gobiEnd] == KANA_TO
		    && yomi[gobiEnd + 1] == KANA_SI && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		    && kohoHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
			excluded = 1; /* "-n|tosi" */
		} else if (kh->partLen[KOHOPART_WORD] == 1 && yomi[wordEnd - 1] == KANA_SO && yomi[wordEnd] == KANA_U
		    && yomi[gobiEnd] == KANA_SI && yomi[gobiEnd + 1] == KANA_DAKUTEN
		    && yomi[gobiEnd + 2] == KANA_SMALL_YA && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			excluded = 1; /* "so|u zya" */
		} else if (kh->partLen[KOHOPART_WORD] == 2 && yomi[gobiEnd - 2] == KANA_I
		    && yomi[gobiEnd - 1] == KANA_MA && yomi[gobiEnd] == KANA_SI && yomi[gobiEnd + 1] == KANA_TA
		    && (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI || kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)) {
			excluded = 1; /* "ima|sita" */
		} else if (len - wordLen >= 5 && yomi[gobiEnd] == KANA_TA && yomi[gobiEnd + 1] == KANA_DAKUTEN
		    && yomi[gobiEnd + 2] == KANA_N && yomi[gobiEnd + 3] == KANA_TE
		    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			excluded = 1; /* "-dante" */
		} else if (kh->partLen[KOHOPART_WORD] == 1 && len - wordLen >= 3 && yomi[wordEnd - 1] == KANA_KO
		    && yomi[wordEnd] == KANA_KU && yomi[gobiEnd] == KANA_NA && yomi[gobiEnd + 1] == KANA_I
		    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI && kohoHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
			excluded = 1; /* "ko|kunai" */
		} else if (kh->partLen[KOHOPART_WORD] == 2 && yomi[wordEnd - 2] == KANA_TO
		    && yomi[wordEnd - 1] == KANA_SI && yomi[wordEnd] == KANA_SI && yomi[gobiEnd] == KANA_TA
		    && (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI || kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
		    && kohoHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
			excluded = 1; /* "tosi|sita" */
		} else if (kinshi == KINSHI_RENTAI && len - wordLen >= 4 && wordLen == 1 && yomi[wordEnd - 1] == KANA_I
		    && yomi[wordEnd] == KANA_I && yomi[wordEnd + 1] == KANA_N
		    && (yomi[wordEnd + 2] == KANA_TE || yomi[wordEnd + 2] == KANA_TA)
		    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI && kohoHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
			excluded = 1; /* "i|inte" */
		} else if (wordLen >= 2 && len - wordLen >= 5 && yomi[gobiEnd] == KANA_TA
		    && yomi[gobiEnd + 1] == KANA_DAKUTEN && yomi[gobiEnd + 2] == KANA_SO && yomi[gobiEnd + 3] == KANA_U
		    && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && kohoHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			excluded = 1; /* "-dasou" */
		} else if (kinshi == KINSHI_RENYOU && wordLen >= 2 && len - wordLen >= 4 && yomi[wordEnd] == KANA_KA
		    && yomi[wordEnd + 1] == KANA_SMALL_TU && yomi[gobiEnd] == KANA_TA && yomi[gobiEnd + 1] == KANA_RI
		    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI && kohoHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			excluded = 1; /* "-kattari" */
		} else if (kinshi == KINSHI_RENYOU && len - wordLen > 0 && yomi[gobiEnd] == KANA_MO
		    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN || kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)
		    && kohoHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
			excluded = 1; /* "-mo", but not "-mo si", "-mo su", "-mo se" */
			if (len - wordLen >= 2 && wordEnd == gobiEnd
			    && (yomi[gobiEnd + 1] == KANA_SI || yomi[gobiEnd + 1] == KANA_SU
			        || yomi[gobiEnd + 1] == KANA_SE)) {
				excluded = 0;
			}
		} else if (len - wordLen >= 3 && wordLen >= 3 && yomi[gobiEnd] == KANA_SU
		    && yomi[gobiEnd + 1] == KANA_KI && yomi[gobiEnd + 2] == KANA_DAKUTEN
		    && kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && kohoHinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			excluded = 1; /* "-sugi" */
		} else if (wordLen == 1 && len - wordLen >= 3
		    && (yomi[gobiEnd - 1] == KANA_YO || yomi[gobiEnd - 1] == KANA_NO) && yomi[gobiEnd] == KANA_MI
		    && yomi[gobiEnd + 1] == KANA_TA && yomi[gobiEnd + 2] == KANA_I
		    && kohoHinsi[HINPOS_DOSHI] & ANLHIN_GODAN
		    && (kh->hinsi[HINPOS_MEISHI] != 0
		        || kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) { /* redundant as written */
			excluded = 1; /* "yo|mitai", "no|mitai" */
		} else if (answers[answerNum - 1].kakari & KAKARI_JOSUUSI
		    && answers[answerNum - 1].hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)
		    && answers[answerNum - 1].hinsi[NUM_04] & HINSI4_NO_DIC && answers[answerNum - 1].fuzoEnd[0] == 0
		    && kh->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			/* A suffix or a counter after a close bracket. */
			if (wordLen == 1 && kh->fuzoNum != 0
			    && ((yomi[top] == KANA_KO && yomi[gobiEnd] == KANA_NO) || yomi[top] == KANA_HI)) {
				excluded = 1; /* "ko|no", "hi-" */
			} else if (wordLen == 2 && kh->fuzoNum != 0 && yomi[top] == KANA_SO
			    && yomi[top + 1] == KANA_U) {
				excluded = 1; /* "sou-" */
			} else if (wordLen == 2 && kh->fuzoNum >= 3 && yomi[top] == KANA_SI
			    && yomi[top + 1] == KANA_TA) {
				excluded = 1; /* "sita-" */
			}
			if ((len - wordLen >= 2 && yomi[gobiEnd] == KANA_MO && yomi[gobiEnd + 1] == KANA_TO)
			    || (yomi[gobiEnd] == KANA_TA && yomi[gobiEnd + 1] == KANA_DAKUTEN)) {
				excluded = 1; /* "-moto", "-da" */
			}
		}
		/* The colloquial forms. */
		if (engine->kougoMode == 1 && excluded != 1) {
			if (yomi[gobiEnd] == KANA_SMALL_TU && yomi[gobiEnd + 1] == KANA_TA
			    && yomi[gobiEnd + 2] == KANA_RA
			    && (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
			        || kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
				excluded = 1; /* "-ttara" */
			} else if (yomi[gobiEnd] == KANA_TA && yomi[gobiEnd + 1] == KANA_RA
			    && (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
			        || kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
				excluded = 1; /* "-tara" */
			} else if (kh->len - kh->partLen[KOHOPART_WORD] == 1 && yomi[gobiEnd] == KANA_SA
			    && kh->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)
			    && kh->fuzoKind[0] == FUZOKIND_SYUU) {
				excluded = 1; /* "-sa" */
			} else if (yomi[wordEnd] == KANA_N && yomi[gobiEnd] == KANA_NA && yomi[gobiEnd + 1] == KANA_I
			    && kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && kohoHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
				excluded = 1; /* "-nnai" */
			}
		}
	}
	if (excluded == 1)
		return 0;
	else
		return 1;
}

/* Whether some of the parts of speech are of the group kkrHin. */
int CAnalysis::KakariCheck(unsigned char *hinsi, short kkrHin)
{
	if (KkrHin[kkrHin][HINPOS_MEISHI] & hinsi[HINPOS_MEISHI]
	    || KkrHin[kkrHin][HINPOS_FUKUSHI] & hinsi[HINPOS_FUKUSHI]
	    || KkrHin[kkrHin][HINPOS_DOSHI] & hinsi[HINPOS_DOSHI])
		return 1;
	else
		return 0;
}

/*
 * Puts the candidate `no` in kohoOrder, those with the longest stem (gokan) first; with add = 0 it is the only one.
 * gokanLen keeps the lengths, from kohoTop on.
 */
void CAnalysis::SortGokan(short add, short no, unsigned char *gokanLen)
{
	register short i;
	short len;
	KHTBL *const kh = &koho[no];

	len = kh->partLen[KOHOPART_WORD];
	if (len == 0)
		len = 100; /* attached words alone come before all the words */
	if (len == 1 && kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)
		len++;
	else if (kh->hinsi[HINPOS_DOSHI] & ANLHIN_KAHEN)
		len += 5;
	len -= kh->partLen[KOHOPART_SETTOGO] + kh->suusiLen;
	gokanLen[no - kohoTop] = len >= 0 ? len : 0;
	if (add == 0) {
		mstring(kohoOrder, KOHO_GROUP, KOHOLIST_END);
		kohoOrder[0] = no;
		kohoNum = 1;
	} else {
		for (i = 0; i < kohoNum && i < KOHO_GROUP; i++) {
			if (gokanLen[kohoOrder[i] - kohoTop] < len) {
				copynum(kohoNum - i, &kohoOrder[i], &kohoOrder[i + 1]);
				break;
			}
		}
		kohoOrder[i] = no;
		kohoNum++;
	}
}

/*
 * Prepares findHinsiMask for the word of a candidate, as HinMatch() reads it: the parts of speech by mode (DICHIN_*,
 * with the group kkrHin), but only those that the first attached word can follow; in the other bytes, what the word
 * must have or must not have. str is the reading of the phrase. Returns 0 if no part of speech is left.
 */
int CAnalysis::SetDicHin(short mode, KHTBL *kh, short kkrHin, unsigned char *str)
{
	register short i;
	/* What the first attached word can follow. */
	unsigned char meishi;
	unsigned char fukushi;
	unsigned char doshi;
	short gobiEnd;
	short fuzoLen;
	short restLen;

	gobiEnd = kh->partLen[KOHOPART_GOBI];
	fuzoLen = kh->len - kh->partLen[KOHOPART_WORD];
	if (mode == DICHIN_GROUP) {
		checkDicDoshi = 1;
		for (i = 0; i < HINTBL_SIZE; i++)
			findHinsiMask[i] = kh->hinsi[i] & KkrHin[kkrHin][i];
		findHinsiMask[HINPOS_MEISHI] &= meishiMask;
		if (kkrHin == KKRHIN_ALL)
			findHinsiMask[HINPOS_DIC_DOSHI] |= DIC_DOSHI_LAST;
		if (findHinsiMask[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) {
			if (kh->hinsi[HINPOS_KATUYOU] & ~(KATUYOU_RENYOU | KATUYOU_GOKAN))
				findHinsiMask[HINPOS_DIC_DOSHI] |= DIC_DOSHI_LAST | DIC_DOSHI_LAST_TARI;
			else if (kh->hinsi[HINPOS_KATUYOU] & KATUYOU_RENYOU)
				findHinsiMask[HINPOS_DIC_DOSHI] |= DIC_DOSHI_LAST;
		}
		restLen = yomiEnd - (lastParaMode == PARAMODE_KUGIRI ? readStart : 0);
		restLen -= engine->komagireLen;
		if (restLen != kh->len)
			findHinsiMask[NUM_06] |= HINSI6_ALONE_BUNSETU;
		if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI && kh->suusiLen == 0
		    && restLen != kh->partLen[KOHOPART_WORD] - kh->partLen[KOHOPART_SETTOGO] - kh->suusiLen)
			findHinsiMask[NUM_06] |= HINSI6_ALONE;
	} else if (mode == DICHIN_ALL) {
		checkDicDoshi = 0;
		copynum(HINTBL_SIZE, kh->hinsi, findHinsiMask);
		for (i = 0; i < HINPOS_KOYU; i++)
			findHinsiMask[i] = 0;
	} else if (mode == DICHIN_KEEP) {
		; /* RealTestKakariNo() has filled it */
	}

	if (kh->fuzoEnd[0] != 0 && findHinsiMask[HINPOS_DOSHI] & ANLHIN_ICHIDAN
	    && kh->hinsi[HINPOS_KATUYOU] & KATUYOU_RENYOU && IsIchidanFuzo(fuzoLen, &str[gobiEnd]))
		findHinsiMask[HINPOS_DIC_DOSHI] |= DIC_DOSHI_KURE;
	if (kh->route & KOHOROUTE_DOKURITU && kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_DOKURITU_FUZO)
		findHinsiMask[HINPOS_DIC_DOSHI] |= DIC_DOSHI_FUZO;
	if (engine->systemCmntOn && engine->kanaCmntOn)
		; /* a word with a wrong use of kana can be taken: it will have a comment */
	else
		findHinsiMask[NUM_06] |= ANLHIN_WRONG_KANA;
	if (engine->henkanMode == HENKANMODE_FUKUGO && kh->route & KOHOROUTE_TAIGEN
	    && findHinsiMask[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsiMask[HINPOS_KOYU] & ANLHIN_KOYU_MASK
	    && findHinsiMask[NUM_06] & HINSI6_ALONE_BUNSETU)
		findHinsiMask[NUM_06] ^= HINSI6_ALONE_BUNSETU;

	/*
	 * With KOHOROUTE_TAIGEN the three bytes from HINPOS_GODAN on are what the first attached word needs: RENSETU_*.
	 */
	m0string(&findHinsiMask[HINPOS_GODAN], 2);
	if (kh->route & KOHOROUTE_TAIGEN) {
		if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) {
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_FUKUSHI_TO)
				findHinsiMask[HINPOS_GODAN] |= GOKAN_FUKUSHI_TO;
			else if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_FUKUSHI_NI)
				findHinsiMask[HINPOS_GODAN] |= GOKAN_FUKUSHI_NI;
		}
		if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
		    && kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & RENSETU_KEIDO_NO)
			findHinsiMask[HINPOS_GODAN] |= GOKAN_KEIDO_NO;
		if (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
		    && kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & RENSETU_SAHEN_DEKI)
			findHinsiMask[HINPOS_GODAN] |= GOKAN_SAHEN_NOT_DEKI;
		if (kh->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)) {
			if (kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & RENSETU_KEIYOSHI_U)
				findHinsiMask[HINPOS_GODAN] |= GOKAN_KEIYOSHI_U;
			else if (kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & RENSETU_KEIYOSHI_YUU)
				findHinsiMask[HINPOS_GODAN] |= GOKAN_KEIYOSHI_YUU;
			else if (kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & RENSETU_KEIYOSHI_GE)
				findHinsiMask[HINPOS_GODAN] |= GOKAN_KEIYOSHI_GE;
		}
	} else {
		copynum(2, &kh->hinsi[HINPOS_GODAN], &findHinsiMask[HINPOS_GODAN]);
	}

	/*
	 * Only the parts of speech that the first attached word can follow stay; for a proper noun, only the nouns and
	 * the adverbs.
	 */
	if (kh->route & KOHOROUTE_TAIGEN && kh->len != kh->partLen[KOHOPART_GOBI]) {
		if (findHinsiMask[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsiMask[HINPOS_KOYU] & ANLHIN_KOYU_MASK) {
			meishi = fukushi = doshi = 0;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_SUSHI)
				meishi |= ANLHIN_SUSHI;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_MEISHI)
				meishi |= ANLHIN_MEISHI_ALL;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_FUKUSHI)
				fukushi |= ANLHIN_FUKUSHI;
		} else {
			meishi = fukushi = doshi = 0;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_SUSHI)
				meishi |= ANLHIN_SUSHI;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_MEISHI)
				meishi |= ANLHIN_MEISHI_ALL;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & ANLHIN_KEIDO)
				fukushi |= ANLHIN_KEIDO;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_KEIDO] & ANLHIN_KEIDO_TARI)
				fukushi |= ANLHIN_KEIDO_TARI;
			if (kh->hinsi[HINPOS_GODAN + RENSETU_HINSI] & RENSETU_FUKUSHI)
				fukushi |= ANLHIN_FUKUSHI;
			doshi = kh->hinsi[HINPOS_GODAN + RENSETU_DOSHI]
			    & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U);
		}
		findHinsiMask[HINPOS_MEISHI] &= meishi;
		findHinsiMask[HINPOS_FUKUSHI] &= fukushi;
		findHinsiMask[HINPOS_DOSHI] &= doshi;
	}
	if (!(findHinsiMask[HINPOS_MEISHI] & ANLHIN_MEISHI))
		findHinsiMask[HINPOS_KOYU] = 0;
	if (findHinsiMask[HINPOS_MEISHI] == 0 && findHinsiMask[HINPOS_FUKUSHI] == 0 && findHinsiMask[HINPOS_DOSHI] == 0)
		return 0;
	return 1;
}

/*
 * Whether str is one of the words that follow the stem of a verb of one step (ichidan): "tai" (to want), "rare" (the
 * passive), "taku", "teo(ru)", "taka", "takere", "taga(ru)", "nagara".
 */
static int IsIchidanFuzo(int len, const unsigned char *str)
{
	if (len >= 2 && ((str[0] == KANA_TA && str[1] == KANA_I) || (str[0] == KANA_RA && str[1] == KANA_RE))) {
		return 1;
	} else if (len >= 2 && str[0] == KANA_TA && str[1] == KANA_KU) {
		if (len == 2)
			return 1;
		else if (len >= 3 /* redundant as written */ && str[2] != KANA_DAKUTEN && str[2] != KANA_RA)
			return 1;
	} else if (len >= 3 && str[0] == KANA_TE && str[1] == KANA_O) {
		if (str[2] != KANA_RI)
			return 1;
	} else if (len >= 4) {
		if (str[0] == KANA_TA && str[1] == KANA_KA && str[2] != KANA_DAKUTEN)
			return 1;
		else if (str[0] == KANA_TA && str[1] == KANA_KE && str[2] == KANA_RE)
			return 1;
		else if (str[0] == KANA_TA && str[1] == KANA_KA && str[2] == KANA_DAKUTEN && str[3] >= KANA_A
		    && str[3] != KANA_NE)
			return 1;
		else if (str[0] == KANA_NA && str[1] == KANA_KA && str[2] == KANA_DAKUTEN && str[3] == KANA_RA)
			return 1;
	}
	return 0;
}

/* Writes in pickHinsi the word found with, of its parts of speech, only those that were looked for. */
void CAnalysis::HinTsumi()
{
	copynum(HINTBL_SIZE, findHinsi, pickHinsi);
	pickHinsi[HINPOS_MEISHI] &= findHinsiMask[HINPOS_MEISHI];
	pickHinsi[HINPOS_FUKUSHI] &= findHinsiMask[HINPOS_FUKUSHI];
	pickHinsi[HINPOS_DOSHI] &= findHinsiMask[HINPOS_DOSHI];
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		pickGodan = findHinsi[HINPOS_GODAN];
	else
		pickGodan = 0;
}

/*
 * If the phrase `no` of the answer and the one after it are names of persons (jinmei), makes the first a surname and
 * the second a given name; if the phrase before was made a surname (jinmeiA is 1), this one a given name. Returns 1 =
 * both are done, 2 = nothing is attached to the name, 0 = something is, or it is not a name.
 */
int CAnalysis::ParaChgJinmei(short no)
{
	if (answers[no].len != 0
	    && answers[no].hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
		if (jinmeiA == 0 && answers[no].fuzoEnd[0] == 0 && kohoNo[no] != -1
		    && koho[kohoNo[no]].hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
			ParaChgJinmeiMae(no, start, ANLHIN_KOYU_SEI);
			ParaChgJinmeiAto(no, kohoNo[no], answers[no].len + start, ANLHIN_KOYU_MEI);
			return 1;
		} else {
			if (jinmeiA == 1)
				ParaChgJinmeiMae(no, start, ANLHIN_KOYU_MEI);
			if (answers[no].fuzoEnd[0] == 0)
				return 2;
		}
	}
	return 0;
}

/*
 * Gives to the phrase `no` of the answer, that begins at pos, the word that is a name of the kind koyu, if there is
 * one.
 */
void CAnalysis::ParaChgJinmeiMae(short no, short pos, unsigned char koyu)
{
	short i;
	short len;

	if (answers[no].hinsi[HINPOS_KOYU] & koyu)
		return;
	for (i = 0; i < HINTBL_SIZE; i++)
		findHinsiMask[i] = 0;
	findHinsiMask[HINPOS_KOYU] = koyu;
	findHinsiMask[HINPOS_MEISHI] = ANLHIN_MEISHI;
	len = answers[no].partLen[KOHOPART_WORD] - answers[no].partLen[KOHOPART_SETTOGO];
	copynum(len, &yomi[pos], findYomi);
	findYomi[len] = 0;
	dicGetCall = DICCALL_TANGO;
	if (DicGet() == -1)
		return;
	if (!(findHinsi[HINPOS_KOYU] & koyu))
		return;
	for (i = 0; i < HINTBL_SIZE; i++)
		answers[no].hinsi[i] = findHinsi[i];
	findHyoki[findHyokiLen] = 0;
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		answers[no].hinsi[HINPOS_GODAN2] = findHinsi[HINPOS_GODAN];
	tangoB[no].hyokiNo = findHyokiNo;
	mstrcpy_w(tangoB[no].hyoki, findHyoki);
	tangoB[no].imi = findImi;
	tangoB[no].bunya = findBunya;
}

/* The same for the phrase after it, the candidate candNo; its word is in tangoC[no]. */
void CAnalysis::ParaChgJinmeiAto(short no, short candNo, short pos, unsigned char koyu)
{
	short i;
	short len;
	unsigned char godan;

	if (hinsiC[no][HINPOS_KOYU] & koyu)
		return;
	for (i = 0; i < HINTBL_SIZE; i++)
		findHinsiMask[i] = 0;
	findHinsiMask[HINPOS_KOYU] = koyu;
	findHinsiMask[HINPOS_MEISHI] = ANLHIN_MEISHI;
	len = koho[candNo].partLen[KOHOPART_WORD] - koho[candNo].partLen[KOHOPART_SETTOGO];
	copynum(len, &yomi[pos], findYomi);
	findYomi[len] = 0;
	dicGetCall = DICCALL_TANGO;
	if (DicGet() == -1)
		return;
	if (!(findHinsi[HINPOS_KOYU] & koyu))
		return;
	findHyoki[findHyokiLen] = 0;
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && findHinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		godan = findHinsi[HINPOS_GODAN];
	else
		godan = 0;
	copynum(HINTBL_SIZE, findHinsi, hinsiC[no]);
	tangoC[no].hyokiNo = findHyokiNo;
	mstrcpy_w(tangoC[no].hyoki, findHyoki);
	tangoC[no].imi = findImi;
	tangoC[no].bunya = findBunya;
	godanC[no] = godan;
}
