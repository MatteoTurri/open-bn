/*
 * CAnalysis: the other division (post) of the reading of the phrases A and B, that SepPostSetMain() has kept, for when
 * no two words go together (kyoki) in the present one.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "mstrlen.h"

/*
 * Compares the phrase B of the other division with C. If they go together, the other A and B take the place of those of
 * the answer. Returns CATRES_FOUND or CATRES_NONE.
 */
int CAnalysis::CatPostMatMain()
{
	short saveStart;
	ANSTBL saveAnswer;

	if (!postHyokiA[0])
		return CATRES_NONE;
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		return CATRES_NONE;
	if (kohoNo[0] == -1)
		return CATRES_NONE;
	if (CatChkRenzokuMoji() != 1)
		return CATRES_NONE;
	saveStart = start;
	start += answers[0].len - postAnswerB.len;
	saveAnswer = answers[0];
	answers[0] = postAnswerB;
	dicDoneYomi[0] = 0;
	catRank = CATRANK_NONE;
	catA = &catBufB;
	defaultKohoA = (KHSUB *)&postAnswerB;
	mstrcpy_w(defaultHyokiA, postHyokiB);
	catB = &catBufC;
	defaultKohoB = (KHSUB *)&koho[kohoNo[0]];
	CatGetDefaultHyokiC(0);
	if (CatPostMatBC() == CATRES_FOUND) {
		CatPostChgMain();
		return CATRES_FOUND;
	} else {
		start = saveStart;
		answers[0] = saveAnswer;
		return CATRES_NONE;
	}
}

int CAnalysis::CatPostMatBC()
{
	register KHSUB *kh;
	short result;

	result = CATRES_NONE; /* redundant as written */
	kohoNumB = 1;
	kohoNumC = 0;
	kh = &postKohoB;
	if (kh->affix)
		return CATRES_NONE;
	kyoGroup = KYOGROUP_A;
	dicYomiStart = kh->partLen[KOHOPART_SETTOGO] + start + kh->suusiLen;
	dicYomiEnd = kh->partLen[KOHOPART_WORD] + start - 1;
	if (CatChkLenDicGet() != 1)
		return CATRES_NONE;
	if (CatChkLenReject(kh, defaultKohoA, start) != 1)
		return CATRES_NONE;
	if (CatChkYomiRejectX(*(yomi + (start + kh->len) - 1), *(yomi + (start + kh->len)), kh) != 1)
		return CATRES_NONE;
	dicKoho = kh;
	if (CatDicKoho() == 1) {
		kohoNoA = 0;
		kohoA = kh;
		result = CatMatC(0);
		if (result != CATRES_NONE) {
			if (CatPostAfterChk() != 1) {
				SepInitCatB();
				SepInitCatC();
				return CATRES_NONE;
			}
			return CATRES_FOUND;
		}
	}
	return CATRES_NONE;
}

#define IS_TAIGEN(koho) \
	((koho).hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU || (koho).hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)

/*
 * Whether the new division is good: not if the word found for B is the name of a person or of a place, or if two nouns
 * written with two characters become one of three and one of one, that is not a suffix.
 */
int CAnalysis::CatPostAfterChk()
{
	if (catA->hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)
	    || catA->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI)
		return 0;
	if (answerA.len == answerA.partLen[KOHOPART_WORD] && postAnswerA.len == postAnswerA.partLen[KOHOPART_WORD]
	    && IS_TAIGEN(answerA) && IS_TAIGEN(answers[0]) && IS_TAIGEN(postAnswerA)
	    && !(catA->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO) && mstrlen_w(tangoA.hyoki) == 2
	    && mstrlen_w(tangoB[0].hyoki) == 2 && mstrlen_w(postHyokiA) == 3 && mstrlen_w(catA->tango.hyoki) == 1)
		return 0;
	return 1;
}

/* The other division takes the place of the present one. */
void CAnalysis::CatPostChgMain()
{
	prevBunNo = bunNo;
	SepInitA();
	SepInitB();
	answerA = postAnswerA;
	tangoA.hyokiNo = postHyokiNoA;
	tangoA.imi = postImiA;
	tangoA.bunya = postBunyaA;
	mstrcpy_w(tangoA.hyoki, postHyokiA);
	wordLenA = postWordLen;
	answers[0] = postAnswerB;
	tangoB[0].hyokiNo = postHyokiNoB;
	tangoB[0].imi = postImiB;
	tangoB[0].bunya = postBunyaB;
	mstrcpy_w(tangoB[0].hyoki, postHyokiB);
	subKoho[0] = postKohoB;
}
