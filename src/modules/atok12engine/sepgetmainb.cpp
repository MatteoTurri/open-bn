/*
 * CAnalysis: the phrases of the answer (answers) with their words and the candidates that can take their place, from
 * what the parallel analysis has found; and the phrase before them (P), that is already decided.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "mstrlen.h"

/* The first phrase, and its second and third choice. kinshi: what ParaKinshiSet() gives for it. */
void CAnalysis::SepGetMainB(short kinshi)
{
	SepGetAnsB(0);
	SepGetKohoB(0);
	ParaUraGet(kinshi, 1);
	if (kohoNoUra != -1) {
		SepGetAnsB(1);
		SepGetKohoB(1);
		if (SepSpdUra2Chk() == 1) {
			ParaUraGet(kinshi, 2);
			if (kohoNoUra != -1) {
				SepGetAnsB(2);
				SepGetKohoB(2);
			}
		}
	}
}

/* Writes the choice `no` in answers and tangoB: 0 = from tangoC[0], the others = the word that was found last. */
void CAnalysis::SepGetAnsB(short no)
{
	unsigned char *hinsi;
	unsigned char kakari;
	unsigned char godan;

	switch (no) {
	case 0:
		kohoCur = kohoNo[0];
		memcpy(tangoB, tangoC, sizeof(tangoB[0]));
		hinsi = hinsiC[0];
		godan = godanC[0];
		break;
	case 1:
	case 2:
		kohoCur = kohoNoUra;
		tangoB[no].hyokiNo = findHyokiNo;
		mstrcpy_w(tangoB[no].hyoki, findHyoki);
		tangoB[no].imi = findImi;
		tangoB[no].bunya = findBunya;
		hinsi = pickHinsi;
		godan = pickGodan;
		break;
	default:
		break;
	}
	answers[no] = koho[kohoCur];
	answerKohoNo[no] = kohoCur;
	copynum(sizeof(pickHinsi), hinsi, answers[no].hinsi);
	if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		answers[no].hinsi[HINPOS_GODAN2] = godan;
	kakari = SepGetAnsKakari(&answers[no]);
	answers[no].kakari = kakari;
}

/*
 * Copies to subKoho the candidates of the same length as the phrase, but for the single characters: only one of those
 * that come one after the other with the same parts and the same parts of speech.
 */
void CAnalysis::SepGetKohoB(short no)
{
	unsigned char *list = no == 0 ? kohoListC[0] : kohoOrder;
	register short i;
	register short num;
	unsigned char first;

	/* The one that a category has chosen comes first. */
	if (no == 0 && catBufB.state) {
		for (i = 0; list[i] != KOHOLIST_END; i++) {
			if (i > 0 && catBufB.kohoNo == list[i]) {
				first = list[0];
				list[0] = list[i];
				list[i] = first;
				break;
			}
		}
		catBufB.kohoNo = 0;
	}
	for (i = 0, num = no * SUBKOHO_GROUP; list[i] != KOHOLIST_END && i < SUBKOHO_GROUP - 1; i++) {
		if (answers[no].len == koho[list[i]].len && !(koho[list[i]].hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)) {
			/*
			 * NOTE: bug: i - 1 for num - 1: it is another candidate if no > 0 or if one was left out. If
			 * that was the first one, subKoho[-1] is read for the others: it is subKohoA.
			 */
			if (i > 0 && subKoho[i - 1].suusiLen == koho[list[i]].suusiLen
			    && CatChkMemCmp(subKoho[num - 1].partLen, koho[list[i]].partLen, sizeof(koho[0].partLen))
			        == 0
			    && CatChkMemCmp(&subKoho[num - 1].hinsi[HINPOS_KOYU], &koho[list[i]].hinsi[HINPOS_KOYU],
			           HINSI_ANL_MASK_SIZE)
			        == 0)
				continue;
			subKoho[num] = koho[list[i]];
			subKoho[num].kohoNo = list[i];
			num++;
		}
	}
	subKoho[num].state = 0;
}

/* The phrase for the characters of mitorokuLen, that are not in the dictionaries. */
void CAnalysis::SepGetMitHyoki()
{
	short size;

	m0string_w(tangoB[0].hyoki, HYOKI_LEN_MAX + 1);
	size = Yomi2Hyoki(&yomi[start], mitorokuLen, tangoB[0].hyoki, HYOKI_LEN_MAX, 1, &yomiAttr[start]);
	answers[0].len = answers[0].partLen[KOHOPART_WORD] = mitorokuLen;
	tangoB[0].hyokiNo = HYOKINO_NO_TANGO;
	tangoB[0].imi.size = 0;
	tangoB[0].bunya.size = 0;
}

/* The phrase before, and how the new one can depend on it. */
void CAnalysis::SepGetMainP()
{
	if (engine->preKariEnable)
		preBunsetu = &engine->preKari;
	else if (engine->decEnable)
		preBunsetu = &engine->preKaku;
	if (engine->preKariEnable == PREKAKU_YOMI) {
		return;
	} else if (engine->preKariEnable == PREKAKU_WORD || engine->decEnable == PREKAKU_WORD) {
		catStep = CATSTEP_AC_APRE;
		SepGetYomiP();
		if (engine->preKariEnable != PREKAKU_WORD) {
			answers[0].kakari = engine->preKakari;
			answers[0].route = engine->preRoute;
			if (answers[0].kakari == KAKARI_MEISHI || answers[0].kakari == KAKARI_SETSUBIGO
			    || answers[0].kakari == KAKARI_JOSUUSI)
				answers[0].kakari = KAKARI_NONE;
		}
		answerP.kakari = answers[0].kakari;
		answerP.route = answers[0].route;
	} else if (engine->decEnable == PREKAKU_YOMI) {
		SepGetKakariP();
	}
}

void CAnalysis::SepGetYomiP()
{
	SepInitP();
	answerP.state = KOHOSTATE_DONE;
	answerP.len = preBunsetu->yomiLen;
	answerP.partLen[KOHOPART_WORD] = preBunsetu->yomiLen - preBunsetu->fuzoLen;
	answerP.partLen[KOHOPART_GOBI] = answerP.partLen[KOHOPART_WORD];
	if (preBunsetu->yomiLen < sizeof(preBunsetu->yomi))
		preBunsetu->yomi[preBunsetu->yomiLen] = 0;
	copynum(sizeof(preBunsetu->hinsi), preBunsetu->hinsi, answerP.hinsi);
}

/* If the phrase before ends with a digit, a counter can follow. */
void CAnalysis::SepGetKakariP()
{
	if (preBunsetu->yomi[preBunsetu->yomiLen - 1] >= '0' && preBunsetu->yomi[preBunsetu->yomiLen - 1] <= '9') {
		answers[0].kakari = KAKARI_SUUSI;
		answers[0].route = KOHOROUTE_TAIGEN;
	}
}
