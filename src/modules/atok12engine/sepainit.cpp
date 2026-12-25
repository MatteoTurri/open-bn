/*
 * CAnalysis: the start of the analysis. Everything is emptied before a new conversion, and the phrases that it examines
 * (P before the reading, A, B, C) one by one when they move. What came before the reading can be set too.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "mstrlen.h"

void CAnalysis::sepainit(short mode, unsigned char kakari, unsigned char route)
{
	switch (mode) {
	/* The analysis begins at the head of the reading, with no phrase ready. */
	case SEPAINIT_ALL:
		SepInitA();
		SepInitB();
		SepInitCatABC();
		answerNum = 0;
		answerPos = 0;
		affixDone = 0;
		SepFuzoInit();
		contOn = 0;
		contStart = 0;
		contReadStart = 0;
		contTop = 0;
		engine->yomiCut = 0;
		engine->startA = 0;
		prevStartA = 0;
		exceptInit = 1;
		lastParaMode = -1;
		break;
	/* What was decided before the reading: answers[0] is still the phrase before the first one. */
	case SEPAINIT_KAKARI:
		answers[0].kakari = kakari;
		answers[0].route = route;
		break;
	/* Two candidates as if a noun had just been found: the reading can begin with what is attached to it. */
	case SEPAINIT_MEISHI:
		answers[0].kakari = KAKARI_NONE;
		answers[0].route = KOHOROUTE_TAIGEN;
		ParaInit(0);
		koho[0].hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI;
		koho[0].route = KOHOROUTE_TAIGEN;
		koho[0].state = KOHOSTATE_FUZO;
		koho[1].hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
		koho[1].route = KOHOROUTE_TAIGEN;
		koho[1].state = KOHOSTATE_FUZO;
		answerNum = 1;
		break;
	case SEPAINIT_NONE: /* nothing asks for it */
		break;
	default:
		break;
	}
}

void CAnalysis::SepInitP()
{
	answerP.Clear();
}

void CAnalysis::SepInitA()
{
	answerA.Clear();
	subKohoA.Clear();
	subKohoAgn.Clear();
	subKohoAgn2.Clear();
	tangoA.hyoki[0] = 0;
	tangoA.imi.size = 0;
	tangoA.bunya.size = 0;
	wordLenA = 0;
	wordLenMaxA = 0;
}

void CAnalysis::SepInitB()
{
	short i;

	for (i = 0; i < 3; i++) {
		answers[i].Clear();
		tangoB[i].hyoki[0] = 0;
		tangoB[i].imi.size = 0;
		tangoB[i].bunya.size = 0;
	}
	for (i = 0; i < 3 * SUBKOHO_GROUP; i++)
		subKoho[i].Clear();
	selLongest = 0;
	selLongestFukushi = 0;
}

void CAnalysis::SepInitCatABC()
{
	SepInitCatA();
	SepInitCatB();
	SepInitCatC();
	catStep = CATSTEP_FIRST;
}

void CAnalysis::SepInitCatA()
{
	m0string(&catBufA, sizeof(catBufA));
}

void CAnalysis::SepInitCatB()
{
	m0string(&catBufB, sizeof(catBufB));
}

void CAnalysis::SepInitCatC()
{
	m0string(&catBufC, sizeof(catBufC));
	m0string(&catNewB, sizeof(catNewB));
}
