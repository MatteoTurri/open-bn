/*
 * CAnalysis: the conversion of the reading as the recovery has corrected it. Its phrases go to CConvertEngine::recChg,
 * and take the place of those of the reading that was typed if all of them fit in.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "mstrlen.h"

#define REC_CAT_MAX 20 /* the categories that are kept */

/* Converts the new reading from recStart on. Returns 1 if all the phrases were kept. */
int CAnalysis::SepRecNewYomi()
{
	short result;
	short complete = 1;
	short decEnable;
	short preKariEnable;
	CAT_PRE preKari;
	short henkanMode;
	const short komagireLen = engine->komagireLen;
	const short komagireWordLen = engine->komagireWordLen;

	engine->komagireLen = engine->komagireWordLen = 0;
	henkanMode = engine->henkanMode;
	decEnable = engine->decEnable;
	preKariEnable = engine->preKariEnable;
	copynum(sizeof(preKari), &engine->preKari, &preKari);
	SepRecNewYomiFirst();
	except.init(start, engine, dic);
	for (;;) {
		engine->outHyokiSize = 0;
		if (catStep == CATSTEP_FIRST && (engine->decEnable || engine->preKariEnable == PREKAKU_WORD))
			SepGetMainP();
		if (contOn == 1) {
			if (contTop <= start) {
				start = contStart;
				readStart = contReadStart;
			}
			contOn = 0;
		}
		result = SepMainKernel();
		if (result & SEPRES_BUNSETU) {
			contOn = 1;
			contStart = start;
			contReadStart = readStart;
			start = contTop = engine->startA;
		}
		if (result & SEPRES_BUNSETU && engine->outHyokiSize > 0) {
			if (SepRecStock(&engine->recChg) != 1)
				complete = 0;
		}
		if (result & SEPRES_END)
			break;
	}
	engine->henkanMode = henkanMode;
	engine->decEnable = decEnable;
	engine->preKariEnable = preKariEnable;
	copynum(sizeof(preKari), &preKari, &engine->preKari);
	engine->komagireLen = komagireLen;
	engine->komagireWordLen = komagireWordLen;
	if (complete == 1)
		return 1;
	else
		return 0;
}

/* The conversion begins with the phrase recStartBunsetu: those before it stay as they are. */
void CAnalysis::SepRecNewYomiFirst()
{
	yomiEnd = engine->yomiLen;
	start = recStart;
	readStart = recStart;
	engine->recChg.bunsetuNum = recStartBunsetu;
	engine->recChg.hyokiSize = engine->curHyokiPos[recStartBunsetu];
	if (recStartBunsetu > 0) {
		SepRecSetPreKari(recStartBunsetu);
		engine->decEnable = 0;
	}
	if (engine->henkanMode == HENKANMODE_AUTO)
		engine->henkanMode = HENKANMODE_BUNSETU;
	engine->paraMode = PARAMODE_ALL;
	sepainit(SEPAINIT_ALL, 0, 0);
	if (recStartBunsetu > 0) {
		answers[0].kakari = engine->curBunsetu[recStartBunsetu - 1].kakari;
		answers[0].route = engine->curBunsetu[recStartBunsetu - 1].route;
	} else {
		answers[0].kakari = 0;
		answers[0].route = 0;
	}
}

/* Sets preKari, the phrase before the reading, to the one before `no`. */
void CAnalysis::SepRecSetPreKari(short no)
{
	HTBL2 *bunsetu = &engine->curBunsetu[no - 1];
	short top = engine->curYomiPos[no - 1];
	short len = engine->curYomiPos[no] - top;

	if (len <= PREBUNSETU_YOMI_MAX) {
		engine->preKariEnable = PREKAKU_WORD;
		engine->preKari.hyokiNo = bunsetu->hyokiNo;
		engine->preKari.hyokiSize = bunsetu->hyokiSize;
		engine->preKari.fuzoLen = bunsetu->fuzoLen;
		engine->preKari.yomiLen = len;
		copynum(len, engine->yomi + top, engine->preKari.yomi);
		copynum(len, engine->yomiAttr + top, engine->preKari.yomiAttr);
		copynum(bunsetu->hyokiSize, (unsigned char *)engine->hyoki + engine->curHyokiPos[no - 1],
		    engine->preKari.hyoki);
		copynum(sizeof(engine->preKari.hinsi), bunsetu->hinsi, engine->preKari.hinsi);
		if (IS_NOT_SYSTEM_WORD(engine->preKari.hyokiNo))
			engine->preKariEnable = PREKAKU_YOMI;
	} else {
		engine->preKariEnable = PREKAKU_NONE;
	}
}

/* Puts the phrase that was found after those of chg. Returns 0 if there is no place. */
int CAnalysis::SepRecStock(REC_CHG *chg)
{
	if (chg->bunsetuNum >= BUNSETU_MAX || chg->hyokiSize + engine->outHyokiSize > HYOKI_SIZE_MAX)
		return 0;
	SepRecStockCatInfo(chg);
	SepRecStockBunsetuInfo(chg);
	return 1;
}

/* Its category; the sizes of the two written forms (catSize, catSize2) are not kept. */
void CAnalysis::SepRecStockCatInfo(REC_CHG *chg)
{
	register short no = chg->bunsetuNum;
	short catNum;
	unsigned char set;
	unsigned char top;
	unsigned char size;
	unsigned char size2;
	unsigned char sizeAll;
	short i, num;

	for (i = 0, num = 0; i < no; i++) {
		if (chg->catSet[i])
			num++;
	}
	catNum = num;
	set = engine->catGak.set;
	if (set) {
		size = engine->catGak.size;
		size2 = engine->catGak.size2;
		sizeAll = size + size2;
		top = chg->catTop[no];
		if (catNum < REC_CAT_MAX && (short)(top + sizeAll) < HYOKI_SIZE_MAX) {
			copynum(size, engine->catGak.hyoki, &chg->catHyoki[top]);
			copynum(size2, engine->catGak.hyoki2, &chg->catHyoki[top + size]);
			chg->catPos[no] = engine->catGak.pos;
			chg->catTop2[no] = top + size;
			/* NOTE: bug: not set after a phrase without a category: the next one goes to an old position */
			chg->catTop[no + 1] = top + sizeAll;
		} else {
			set = 0;
		}
	}
	chg->catSet[no] = set;
}

void CAnalysis::SepRecStockBunsetuInfo(REC_CHG *chg)
{
	register short no = chg->bunsetuNum;
	short size = chg->hyokiSize;

	manager->SetHentbl2(&chg->bunsetu[no]);
	no++;
	chg->yomiPos[no] = start;
	copynum(engine->outHyokiSize, engine->outHyoki, &chg->hyoki[size]);
	size += engine->outHyokiSize;
	chg->hyokiPos[no] = size;
	chg->bunsetuNum = no;
	chg->hyokiSize = size;
}
