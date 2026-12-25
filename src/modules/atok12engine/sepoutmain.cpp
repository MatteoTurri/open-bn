/*
 * CAnalysis: the end of a round of the analysis. The phrase A goes out, into the members out* of CConvertEngine, and
 * the phrases after it move (sft = shift): B becomes A, C becomes B. CAnalysis::sepamain() describes the whole round.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "constsiji.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cattbl.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"

/* Writes A, with its own word or with the one that a category has chosen. Returns SEPRES_*. */
short CAnalysis::SepOutMainA()
{
	register short result;

	/* The user can have refused this pair of words. */
	if (catBufA.state == CATKH_NOT)
		engine->catGak.set = CATSET_NONE;
	else if (GetCatCancel(catBufA.tango.hyoki, catBufA.pairHyoki, catBufA.state))
		engine->catGak.set = catBufA.state == CATKH_FIX ? CATSET_CANCEL : CATSET_CANCEL_TMP;
	else
		engine->catGak.set = catBufA.state;
	/* No category for the decided phrase that is analysed again (komagire). */
	if (engine->startA < engine->komagireLen)
		engine->catGak.set = CATSET_NONE;

	switch (engine->catGak.set) {
	case CATSET_NONE:
		SepOutDefaultA();
		break;
	case CATSET_KYOKI:
	case CATSET_KYOKI_TMP:
		SepOutKyokiA();
		SepOutKyokiLearnA();
		break;
	case CATSET_CANCEL:
	case CATSET_CANCEL_TMP:
		SepOutDefaultA();
		SepOutKyokiLearnA();
		break;
	}

	if (wordLenA > wordLenMaxA)
		wordLenMaxA = wordLenA;
	engine->jikohoWordLen = wordLenA - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	engine->jikohoWordLenMax = wordLenMaxA - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	if (engine->jikohoWordLen < 0)
		engine->jikohoWordLen = 0;
	if (engine->jikohoWordLenMax < 0)
		engine->jikohoWordLenMax = 0;
	SepOutFuzoA();

	prevStartA = engine->startA;
	engine->startA = start;
	prevOn = 0;
	if (start >= yomiEnd) {
		if (engine->outHyokiSize > 0)
			result = SEPRES_END | SEPRES_BUNSETU;
		else
			result = SEPRES_END;
	} else if (engine->outHyokiSize > 0) {
		result = SEPRES_BUNSETU;
		prevOn = 1; /* the replacements of the next phrase look at this one */
		prevKakari = engine->outKakari;
		prevFuzoLen = engine->outFuzoLen;
		copynum(sizeof(engine->outHinsi), engine->outHinsi, prevHinsi);
	} else {
		result = 0;
	}
	return result;
}

/* Writes A with the word that the category has chosen (kyoki = words that go together). */
void CAnalysis::SepOutKyokiA()
{
	engine->outRepNo = 0;
	engine->outHyokiNo = catBufA.tango.hyokiNo & ~HYOKINO_LRN_KAKARI;
	engine->outHyokiSize = mstrlen_w(catBufA.tango.hyoki) * 2;
	engine->outWordSize = engine->outHyokiSize;
	mstrcpy_w(engine->outHyoki, catBufA.tango.hyoki);
	engine->outKakari = subKohoA.kakari;
	engine->outImiSize = catBufA.tango.imi.size;
	copynum(sizeof(engine->outImi), catBufA.tango.imi.imi, engine->outImi);
	engine->outBunyaSize = catBufA.tango.bunya.size;
	copynum(sizeof(engine->outBunya), catBufA.tango.bunya.bunya, engine->outBunya);
	copynum(sizeof(engine->outHinsi), subKohoA.hinsi, engine->outHinsi);
	SepOutKohoAgn();
	if (siji)
		siji->SepOutKohoAgn2();
	engine->outRoute = subKohoA.route;
	engine->outKatuGobiLen = subKohoA.partLen[KOHOPART_GOBI] > subKohoA.partLen[KOHOPART_WORD]
	    ? subKohoA.partLen[KOHOPART_GOBI] - subKohoA.partLen[KOHOPART_WORD]
	    : 0;
	if ((engine->outFuzoLen = subKohoA.len - subKohoA.partLen[KOHOPART_WORD]))
		engine->outHyokiSize +=
		    Yomi2Hyoki(&yomi[engine->startA + subKohoA.partLen[KOHOPART_WORD]
		                   - subKohoA.partLen[KOHOPART_SETTOGO] - subKohoA.suusiLen],
		        engine->outFuzoLen,
		        (unsigned short *)((unsigned char *)engine->outHyoki + engine->outHyokiSize),
		        HYOKI_LEN_MAX - 1 - engine->outHyokiSize / sizeof(unsigned short), 1, 0)
		    * 2;
	*(unsigned short *)((unsigned char *)engine->outHyoki + engine->outHyokiSize) = 0;
}

/* Writes the two words of the category, and in which phrase the other one is. */
void CAnalysis::SepOutKyokiLearnA()
{
	engine->catGak.pos = 0;
	if (catBufA.fitNext)
		engine->catGak.pos |= CATPOS_NEXT;
	if (catBufA.fitNext2)
		engine->catGak.pos |= CATPOS_NEXT2;
	if (catBufA.fitPrev)
		engine->catGak.pos |= CATPOS_PREV;
	if (catBufA.fitPrev2)
		engine->catGak.pos |= CATPOS_PREV2;
	mstrcpy_w(engine->catGak.hyoki, catBufA.tango.hyoki);
	engine->catGak.size = mstrlen_w(engine->catGak.hyoki) * 2;
	mstrcpy_w(engine->catGak.hyoki2, catBufA.pairHyoki);
	engine->catGak.size2 = mstrlen_w(engine->catGak.hyoki2) * 2;
}

/* Writes A with the word that the analysis has chosen, or with the one that the table of the replacements gives. */
void CAnalysis::SepOutDefaultA()
{
	unsigned long repNo;

	if (SepRepMain(&repNo) == 1) {
		subKohoAgn.state = 0;
		subKohoAgn2.state = 0;
		engine->outRepNo = repNo;
	} else {
		engine->outRepNo = 0;
	}
	engine->outHyokiNo = tangoA.hyokiNo & ~HYOKINO_LRN_KAKARI;
	engine->outHyokiSize = mstrlen_w(tangoA.hyoki) * 2;
	engine->outWordSize = engine->outHyokiSize;
	mstrcpy_w(engine->outHyoki, tangoA.hyoki);
	engine->outKakari = answerA.kakari;
	engine->outImiSize = tangoA.imi.size;
	copynum(sizeof(engine->outImi), tangoA.imi.imi, engine->outImi);
	engine->outBunyaSize = tangoA.bunya.size;
	copynum(sizeof(engine->outBunya), tangoA.bunya.bunya, engine->outBunya);
	copynum(sizeof(engine->outHinsi), answerA.hinsi, engine->outHinsi);
	SepOutKohoAgn();
	if (siji)
		siji->SepOutKohoAgn2();
	engine->outRoute = answerA.route;
	engine->outKatuGobiLen = answerA.partLen[KOHOPART_GOBI] > answerA.partLen[KOHOPART_WORD]
	    ? answerA.partLen[KOHOPART_GOBI] - answerA.partLen[KOHOPART_WORD]
	    : 0;
	if ((engine->outFuzoLen = answerA.len - answerA.partLen[KOHOPART_WORD]))
		engine->outHyokiSize +=
		    Yomi2Hyoki(&yomi[engine->startA + answerA.partLen[KOHOPART_WORD] - answerA.partLen[KOHOPART_SETTOGO]
		                   - answerA.suusiLen],
		        engine->outFuzoLen,
		        (unsigned short *)((unsigned char *)engine->outHyoki + engine->outHyokiSize),
		        HYOKI_LEN_MAX - 1 - engine->outHyokiSize / sizeof(unsigned short), 1, 0)
		    * 2;
	*(unsigned short *)((unsigned char *)engine->outHyoki + engine->outHyokiSize) = 0;
	/* There is no word, only what would be attached to it: this counts as the word. */
	if (engine->outWordSize == 0) {
		engine->outWordSize = engine->outHyokiSize;
		engine->outFuzoLen = 0;
		engine->outImiSize = 0;
		engine->outBunyaSize = 0;
		m0string(engine->outBunya, sizeof(engine->outBunya));
	}
}

/* Writes the other candidate for SepAgain(), that has no written form yet. */
void CAnalysis::SepOutKohoAgn()
{
	if (subKohoAgn.state) {
		engine->outBunsetu2.hyokiSize = 0;
		engine->outBunsetu2.fuzoLen = subKohoAgn.len - subKohoAgn.partLen[KOHOPART_WORD];
		engine->outBunsetu2.hyokiNo = 0;
		copynum(sizeof(engine->outBunsetu2.hinsi), subKohoAgn.hinsi, engine->outBunsetu2.hinsi);
		engine->outBunsetu2.route = subKohoAgn.route;
		engine->outBunsetu2.katuGobiLen = subKohoAgn.partLen[KOHOPART_GOBI] > subKohoAgn.partLen[KOHOPART_WORD]
		    ? subKohoAgn.partLen[KOHOPART_GOBI] - subKohoAgn.partLen[KOHOPART_WORD]
		    : 0;
		engine->outBunsetu2.kakari = subKohoAgn.kakari;
		/* NOTE: bug: the lengths are still those of the phrase before: SepOutMainA() sets them later. */
		engine->outBunsetu2.tangokanLen = engine->jikohoWordLen;
		engine->outBunsetu2.wordLenMax = engine->jikohoWordLenMax;
		engine->outBunsetu2.imiSize = 0;
		engine->outBunsetu2.bunyaSize = 0;
		engine->outBunsetu2.repNo = 0;
	} else {
		engine->outBunsetu2.fuzoLen = BUNSETU2_NONE;
	}
}

/*
 * Moves the phrases after A has gone out; `result` is that of SepOutMainA(). Returns SEPRES_*: 0, and A stays, if C is
 * a word that no dictionary has and its end is not known yet.
 */
short CAnalysis::SepSftMainBC(short result)
{
	ANSTBL *ans;
	KHSUB *kh;

	ans = &answers[bunNo];
	/* A category that was found with another prefix or numeral than those of the chosen division is not good. */
	if (catBufB.state) {
		kh = &subKoho[catBufB.kohoNo];
		if (ans->partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO] || ans->suusiLen != kh->suusiLen)
			catBufB.state = CATKH_NOT;
		if (kh->affix && answerKohoNo[bunNo] != kh->kohoNo)
			catBufB.state = CATKH_NOT;
	}
	/* A prefix and a numeral are phrases on their own, before their word: B stays until they have gone out. */
	if ((affixDone == 0 && ans->affix)
	    || (affixDone == 1 && ans->affix & AFFIX_SETTOGO && ans->affix & AFFIX_SUUSI)) {
		SepSftB(0);
		affixDone++;
		result |= SEPRES_AFFIX;
	} else {
		mitorokuLen = 0;
		if (kohoNo[0] == -1 && bunNo == 0 && (mitorokuLen = ParaMitoroku()) == -1) {
			result = 0;
			engine->outHyokiSize = 0;
			engine->startA = prevStartA;
		} else {
			if (readStart > 0) {
				SepSftB(1);
				SepPostSetMain();
			}
			if (readStart < yomiEnd) {
				SepSftC();
				readStart = start + answers[0].len;
				answerNum = 0;
				affixDone = 0;
			}
		}
	}
	return result;
}

/* The phrase B becomes A. If isWord is 0, only the prefix or the numeral before its word does. */
void CAnalysis::SepSftB(short isWord)
{
	SepInitA();
	SepInitCatA();
	if (isWord == 0)
		SepSftSettogoB();
	else
		SepSftNotSettogoB();
}

/* Makes A of the prefix of B or, if it has none or it is out already, of the numeral. */
void CAnalysis::SepSftSettogoB()
{
	register KHTBL *kh = (KHTBL *)&answers[bunNo];

	if (affixDone == 0 && kh->affix & AFFIX_SETTOGO) {
		mstrcpy_w(tangoA.hyoki, HyoToTb[(kh->affix & AFFIX_SETTOGO) - 1]);
		answerA.kakari = KAKARI_SETTOGO;
		answerA.route = KOHOROUTE_DOKURITU;
		tangoA.hyokiNo = HYOKINO_SETTOGO;
		tangoA.imi.size = 0;
		tangoA.bunya.size = 0;
		start += kh->partLen[KOHOPART_SETTOGO];
	} else if (kh->affix & AFFIX_SUUSI) {
		ParaJosusi(kh);
		mstrcpy_w(tangoA.hyoki, findHyoki);
		answerA.kakari = KAKARI_SUUSI;
		answerA.route = KOHOROUTE_TAIGEN;
		answerA.hinsi[HINPOS_MEISHI] = ANLHIN_SUSHI;
		tangoA.hyokiNo = findHyokiNo;
		tangoA.imi.size = 0;
		tangoA.bunya.size = 0;
		start += kh->suusiLen;
	}
}

/* Makes A of the word of B and of what is attached to it, and chooses the other words that A can have. */
void CAnalysis::SepSftNotSettogoB()
{
	short longest; /* the candidate with the longest word */
	short no;
	register KHSUB *kh;
	register short i;

	/* The category was found with a candidate of the first division: look for it in the division chosen. */
	if (catBufB.state) {
		if (bunNo > 0) {
			for (i = bunNo * SUBKOHO_GROUP; subKoho[i].state; i++) {
				if (subKoho[catBufB.kohoNo].kohoNo == subKoho[i].kohoNo) {
					subKohoA = subKoho[i];
					break;
				}
			}
			/* Or a noun of the same length that takes "suru", if it was a verb with "suru". */
			if (!subKoho[i].state) {
				for (i = bunNo * SUBKOHO_GROUP; subKoho[i].state; i++) {
					if (subKoho[catBufB.kohoNo].hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN
					    && subKoho[i].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN
					    && subKoho[catBufB.kohoNo].partLen[KOHOPART_WORD]
					        == subKoho[i].partLen[KOHOPART_WORD]
					    && subKoho[catBufB.kohoNo].affix == subKoho[i].affix) {
						subKohoA = subKoho[i];
						break;
					}
				}
			}
			if (!subKoho[i].state)
				bunNo = 0; /* it is not there: the category wins over the division */
		}
		if (bunNo == 0)
			subKohoA = subKoho[catBufB.kohoNo];
	}
	answerA = answers[bunNo];
	copynum(sizeof(catBufB), &catBufB, &catBufA);

	for (i = bunNo * SUBKOHO_GROUP, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (answerA.partLen[KOHOPART_SETTOGO] == kh->partLen[KOHOPART_SETTOGO]
		    && answerA.suusiLen == kh->suusiLen && kh->partLen[KOHOPART_WORD] > (unsigned char)wordLenA) {
			wordLenA = kh->partLen[KOHOPART_WORD];
			longest = i;
		}
	}
	if (catBufA.state) {
		SepGetKohoA();
		if (SepSftAgnSelectKohoB(&no, &subKohoA) == 1)
			subKohoAgn = subKoho[no];
		if (siji && siji->SepSftAgn2SelectKohoB(&no, &subKohoA) == 1)
			subKohoAgn2 = subKoho[no];
	} else if (!answerA.affix) {
		if (answerA.partLen[KOHOPART_WORD] < (unsigned char)wordLenA)
			subKohoA = subKoho[longest];
		else if (SepSftSelectKohoB(&no) == 1)
			subKohoA = subKoho[no];
		if (SepSftAgnSelectKohoB(&no, (KHSUB *)&answerA) == 1)
			subKohoAgn = subKoho[no];
		if (siji && siji->SepSftAgn2SelectKohoB(&no, (KHSUB *)&answerA) == 1)
			subKohoAgn2 = subKoho[no];
	}
	start += answerA.len - answerA.partLen[KOHOPART_SETTOGO] - answerA.suusiLen;
	SepSftSelectB();
}

void CAnalysis::SepSftSelectB()
{
	tangoA = tangoB[bunNo];
}

/*
 * Looks for a noun with a particle after it, for an A that is a numeral, an adjectival noun or a noun with nothing
 * after it. Returns 1 if there is one, with its number in subKoho.
 */
int CAnalysis::SepSftSelectKohoB(short *no)
{
	unsigned char *fuzo;
	short fuzoLen;
	register KHSUB *kh;
	register short i;

	if (answerA.affix) /* redundant as written */
		return 0;
	if (!(answerA.hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI || answerA.hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
	        || (answerA.hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL && answerA.partLen[KOHOPART_WORD] == answerA.len)))
		return 0;
	for (i = bunNo * SUBKOHO_GROUP, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (kh->affix)
			continue;
		if (kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL && kh->partLen[KOHOPART_WORD] < kh->len) {
			fuzo = yomi + (start + kh->partLen[KOHOPART_WORD]);
			fuzoLen = kh->len - kh->partLen[KOHOPART_WORD];
			if (CatChkYomiAgnJosi(fuzo, fuzoLen)) {
				*no = i;
				return 1;
			}
		}
	}
	return 0;
}

/*
 * Looks for the candidate that SepAgain() can take in the place of `koho`: another noun, not a shorter one, with a
 * particle after it, a verb of another kind or, at the end of the reading, a verb or an adjective of another length.
 * Returns 1 if there is one, with its number in subKoho.
 */
int CAnalysis::SepSftAgnSelectKohoB(short *no, KHSUB *koho)
{
	unsigned char c;
	unsigned char *fuzo;
	short fuzoLen;
	short isMeishi = 0;
	short isDoshi = 0;
	short isEnd = 0; /* it is the last phrase, and has only the word, or a comma or a full stop after it */
	register KHSUB *kh;
	register short i;

	if (koho->affix)
		return 0;
	if (koho->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || koho->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
	    || koho->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
		isMeishi = 1;
	if (koho->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN || koho->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
		isDoshi = 1;
	if (yomiEnd == start + koho->len) {
		if (koho->len == koho->partLen[KOHOPART_WORD])
			isEnd = 1;
		if (koho->len - koho->partLen[KOHOPART_WORD] == 1) {
			c = yomi[yomiEnd - 1];
			if (IS_KUTOUTEN(c))
				isEnd = 1;
		}
	}
	if (!isMeishi && !isDoshi && !isEnd)
		return 0;

	for (i = bunNo * SUBKOHO_GROUP, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (kh->affix)
			continue;
		if (isMeishi == 1 && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
		    && kh->partLen[KOHOPART_WORD] < kh->len
		    && (koho->partLen[KOHOPART_WORD] < kh->partLen[KOHOPART_WORD]
		        || (koho->partLen[KOHOPART_WORD] == kh->partLen[KOHOPART_WORD]
		            && (koho->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
		                || koho->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)))) {
			fuzo = yomi + (start + kh->partLen[KOHOPART_WORD]);
			fuzoLen = kh->len - kh->partLen[KOHOPART_WORD];
			if (CatChkYomiAgnJosi(fuzo, fuzoLen)) {
				*no = i;
				return 1;
			}
		}
		if (isDoshi == 1 && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN || kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
		    && (koho->hinsi[HINPOS_DOSHI] != kh->hinsi[HINPOS_DOSHI]
		        || koho->hinsi[HINPOS_GODAN] != kh->hinsi[HINPOS_GODAN]
		        || koho->hinsi[HINPOS_GODAN2] != kh->hinsi[HINPOS_GODAN2])
		    && !(kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && kh->hinsi[HINPOS_GODAN] == 0
		        && kh->hinsi[HINPOS_GODAN2] == GODAN2_MASU)) {
			*no = i;
			return 1;
		}
		if (isEnd == 1
		    && (kh->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN || kh->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN
		        || kh->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN || kh->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI)
		    && kh->partLen[KOHOPART_WORD] != koho->partLen[KOHOPART_WORD]) {
			*no = i;
			return 1;
		}
	}
	return 0;
}

/* Makes B of C, and looks for its divisions. */
void CAnalysis::SepSftC()
{
	short kinshi;

	kinshi = ParaKinshiSet(bunNo);
	copynum(sizeof(catBufC), &catBufC, &catBufB);
	SepInitCatC();
	SepInitB();
	SepSftSelectC();
	if (kohoNo[0] != -1)
		SepGetMainB(kinshi);
	else if (mitorokuLen > 0)
		SepGetMitHyoki(); /* no word fits: the characters as they are */
}

/* Moves the C of the chosen division, with its candidates, to the first place: the next B is made of it. */
void CAnalysis::SepSftSelectC()
{
	register short i;

	answerNum = bunNo + 1;
	if (bunNo > 0) {
		kohoNo[0] = kohoNo[bunNo];
		tangoC[0] = tangoC[bunNo];
		godanC[0] = godanC[bunNo];
		copynum(sizeof(hinsiC[0]), hinsiC[bunNo], hinsiC[0]);
		i = 0;
		while (1) {
			if ((kohoListC[0][i] = kohoListC[bunNo][i]) == KOHOLIST_END)
				break;
			i++;
		}
	}
}

/*
 * How a reading is written, in kana or, if attr is not 0, as its attributes say; returns the length. dst has place
 * for `size` characters.
 */
short CAnalysis::Yomi2Hyoki(const unsigned char *str, unsigned short len, unsigned short *dst, unsigned short size,
    short hira, const unsigned char *attr)
{
	short hyokiLen;
	short outLen;

	if (!attr)
		hyokiLen = outLen = engine->hkcvt_w(hira, str, len, dst);
	else
		hyokiLen = outLen =
		    engine->InhyMake_w(1, len, (unsigned char *)str, (unsigned char *)attr, 0, 0, 0, dst);
	if (engine->unityOn) {
		const int changed = engine->UCSZenOrHanUnityString(dst, hyokiLen, dst, &outLen, size);

		if (changed >= 0) {
			if (outLen <= size)
				dst[outLen] = 0;
			else
				; /* there is no place for the terminator */
		}
	}
	return outLen;
}
