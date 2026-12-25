/*
 * CAnalysis: the field (bunya) of the text, from the words that the user has decided. CManager::TbrSet() runs it each
 * time that a part of the text is decided; the next SepBunyaCall() uses the field to choose between words.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "bunjosi.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "bunconv.h"
#include "kana.h"
#include "mstrlen.h"

/* A block of the wide scope ends with a sentence, or after so many phrases. */
#define WIDE_BLOCK_MAX 12
/* The points that make a field the one of the text. */
#define WIDE_FOUND 10
#define WIDE_STRONG 20
#define NARROW_WEAK 3
#define NARROW_STRONG 7

/* The points of the phrases that are decided, and then the field of the text. */
void CAnalysis::SetBunyaDataMain()
{
	BunSetStockBunyaData();
	BunSetSumTotalBunyaData();
	BunSetSetNmlBunyaNo();
}

/* Adds the points of each phrase to the block of the wide scope and to its place in the narrow one. */
void CAnalysis::BunSetStockBunyaData()
{
	register int i;

	/*
	 * NOTE: bug: must be decideBunsetu: when only a part is decided, bunsetu, yomiPos and yomiBuf already begin
	 * with the phrases after it.
	 */
	for (i = 0; i < engine->decideNum; i++) {
		unsigned char bunya[BUNYA_SIZE_MAX];
		short size;
		short n;

		/* The last phrase of a sentence counts in the block after it. */
		if (engine->yomiBuf[engine->yomiPos[i + 1] - 1] == KANA_KUTEN
		    || engine->yomiBuf[engine->yomiPos[i + 1] - 1] == '.'
		    || engine->yomiBuf[engine->yomiPos[i + 1] - 1] == '!'
		    || engine->yomiBuf[engine->yomiPos[i + 1] - 1] == '?')
			BunSetInitWideScope();
		m0string(engine->narrowScope[engine->narrowNo], BUNYA_MAX);
		size = engine->bunsetu[i].bunyaSize;
		m0string(bunya, sizeof(bunya));
		if (size > BUNREC_FIRST) {
			copynum(size, engine->bunsetu[i].bunya, bunya);
			for (n = BUNREC_FIRST; n < size; n += BUNREC_SIZE) {
				if (bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL) {
					BunSetNumBunyaRireki(bunya[n]);
					continue;
				}
				if (bunya[n] > BUNYA_MAX)
					continue;
				if (engine->wideNow[bunya[n] - 1] + bunya[n + BUNREC_POINT] < POINT_MAX)
					engine->wideNow[bunya[n] - 1] =
					    engine->wideNow[bunya[n] - 1] + bunya[n + BUNREC_POINT];
				if (engine->narrowScope[engine->narrowNo][bunya[n] - 1] + bunya[n + BUNREC_POINT]
				    < POINT_MAX)
					engine->narrowScope[engine->narrowNo][bunya[n] - 1] =
					    engine->narrowScope[engine->narrowNo][bunya[n] - 1]
					    + bunya[n + BUNREC_POINT];
			}
		}
		engine->narrowNo++;
		if (engine->narrowNo >= BUNSCOPE_MAX)
			engine->narrowNo = 0;
		engine->wideCount++;
		if (engine->wideCount >= WIDE_BLOCK_MAX)
			BunSetInitWideScope();
	}
	return;
}

void CAnalysis::BunSetSumTotalBunyaData()
{
	short no;
	short n;

	m0string(engine->wideTotal, BUNYA_MAX);
	for (n = 0; n < BUNSCOPE_MAX; n++) {
		if (n == engine->wideNo) {
			for (no = 0; no < BUNYA_MAX; no++) {
				if (engine->wideTotal[no] + engine->wideNow[no] < POINT_MAX)
					engine->wideTotal[no] = engine->wideTotal[no] + engine->wideNow[no];
			}
		} else {
			for (no = 0; no < BUNYA_MAX; no++) {
				if (engine->wideTotal[no] + engine->wideScope[n][no] < POINT_MAX)
					engine->wideTotal[no] = engine->wideTotal[no] + engine->wideScope[n][no];
			}
		}
	}
	m0string(engine->narrowTotal, BUNYA_MAX);
	for (n = 0; n < BUNSCOPE_MAX; n++) {
		for (no = 0; no < BUNYA_MAX; no++)
			engine->narrowTotal[no] = engine->narrowTotal[no] + engine->narrowScope[n][no];
	}
}

/*
 * The field of the text: the best one of the narrow scope, if possible another than before. The best one of the wide
 * scope is taken if the narrow one has none, or if it has many points and is not much worse in the narrow one.
 */
void CAnalysis::BunSetSetNmlBunyaNo()
{
	short i;
	short num;
	short wideMax;
	short narrowMax;
	unsigned char narrowNo;
	unsigned char lastNo;

	narrowNo = 0;
	engine->bunyaFound = 0;
	lastNo = engine->bunyaNo;
	engine->bunyaNo = 0;
	m0string(engine->bunyaList, BUNYA_MAX);
	wideMax = 0;
	num = 0;
	for (i = 0; i < BUNYA_MAX; i++) {
		if (engine->wideTotal[i] >= WIDE_FOUND) {
			engine->bunyaList[num++] = i + 1;
			engine->bunyaFound = 1;
			if (engine->wideTotal[i] >= wideMax) {
				engine->bunyaNo = i + 1;
				wideMax = engine->wideTotal[i];
			}
		}
	}
	narrowMax = 0;
	for (i = 0; i < BUNYA_MAX; i++) {
		if (engine->narrowTotal[i] >= NARROW_FOUND) {
			if (narrowNo == 0) {
				narrowNo = i + 1;
				narrowMax = engine->narrowTotal[i];
			} else if (lastNo == i + 1) {
				continue;
			} else if (lastNo == narrowNo) {
				narrowNo = i + 1;
				narrowMax = engine->narrowTotal[i];
			} else if (engine->narrowTotal[i] > narrowMax) {
				narrowNo = i + 1;
				narrowMax = engine->narrowTotal[i];
			}
		}
	}
	if (narrowNo != 0) {
		if (engine->bunyaNo == 0) {
			engine->bunyaNo = narrowNo;
		} else if (engine->wideTotal[engine->bunyaNo - 1] < WIDE_STRONG || engine->bunyaNo == narrowNo) {
			engine->bunyaNo = narrowNo;
			m0string(engine->bunyaList, BUNYA_MAX);
		} else if (engine->wideTotal[engine->bunyaNo - 1] >= WIDE_STRONG /* redundant as written */
		    && engine->narrowTotal[engine->bunyaNo - 1] < NARROW_WEAK
		    && engine->narrowTotal[narrowNo - 1] >= NARROW_STRONG) {
			engine->bunyaNo = narrowNo;
			m0string(engine->bunyaList, BUNYA_MAX);
		}
	}
}

/* Begins a new block of the wide scope. */
void CAnalysis::BunSetInitWideScope()
{
	engine->wideCount = 0;
	copynum(BUNYA_MAX, engine->wideNow, engine->wideScope[engine->wideNo]);
	m0string(engine->wideNow, BUNYA_MAX);
	engine->wideNo++;
	if (engine->wideNo == BUNSCOPE_MAX)
		engine->wideNo = 0;
	return;
}

/* Puts a field of the numerals before the others of the history (rireki). */
void CAnalysis::BunSetNumBunyaRireki(unsigned char no)
{
	short i;

	if (no == 0xFF) /* a counter too, but not for the history */
		return;
	if (engine->numBunyaNum != 0 && no == engine->numBunya[0]) {
		return;
	} else if (engine->numBunyaNum == 0) {
		engine->numBunya[engine->numBunyaNum++] = no;
		return;
	}
	for (i = 0; i < engine->numBunyaNum; i++) {
		if (engine->numBunya[i] == no) {
			copynum(i, &engine->numBunya[0], &engine->numBunya[1]);
			engine->numBunya[0] = no;
			return;
		}
	}
	engine->numBunyaNum++;
	if (engine->numBunyaNum > NUMBUNYA_MAX)
		engine->numBunyaNum = NUMBUNYA_MAX;
	copynum(engine->numBunyaNum - 1, &engine->numBunya[0], &engine->numBunya[1]);
	engine->numBunya[0] = no;
	return;
}
