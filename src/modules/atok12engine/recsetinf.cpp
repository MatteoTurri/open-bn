/*
 * CAnalysis: the notes and the copies that the correction of a reading needs. For "kyuuu" that becomes "kyuu": what was
 * changed and beside which characters, from which phrase the new conversion begins, and the phrases and the reading as
 * they were before, to go back to them.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

#define IS_NOT_ALONE(c) ((c) == KANA_CHOON || (c) == KANA_DAKUTEN || (c) == KANA_HANDAKUTEN)

/*
 * Notes the correction of the len characters at pos of recYomi, that are at newPos in the new reading: what it is, and
 * the characters beside it. A second character is only kept if the first one cannot be read without it.
 */
void CAnalysis::RecSetInf(short pos, short newPos, unsigned char kind, short no, short len)
{
	REC_INF *inf = &recInf[recNum];
	short restLen;
	unsigned char c;

	inf->pos = pos;
	inf->newPos = newPos;
	inf->out.kind = kind;
	inf->out.no = (unsigned char)no;
	/* For an English word pos and newPos are its last character: inf->newPos goes back to the first one. */
	if (kind == RECCHG_EIJI) {
		inf->out.no = 0;
		inf->newPos -= len - 1;
		len = 0;
	}
	inf->out.part[RECPART_NEW_PREV][0] = 0;
	inf->out.part[RECPART_NEW_PREV][1] = 0;
	inf->out.part[RECPART_NEW_NEXT][0] = 0;
	inf->out.part[RECPART_NEW_NEXT][1] = 0;
	inf->out.part[RECPART_PREV][0] = 0;
	inf->out.part[RECPART_PREV][1] = 0;
	inf->out.part[RECPART_NEXT][0] = 0;
	inf->out.part[RECPART_NEXT][1] = 0;
	inf->newPrev = 0;
	if (pos > 0) {
		c = recYomi[pos - 1];
		inf->out.part[RECPART_PREV][1] = c;
		if (pos >= 2 && (kind == RECCHG_EIJI || IS_NOT_ALONE(c)))
			inf->out.part[RECPART_PREV][0] = recYomi[pos - 2];
		if (c != engine->yomi[newPos - 1])
			inf->newPrev = engine->yomi[newPos - 1];
	}
	restLen = recYomiLen - (pos + len);
	if (restLen > 0) {
		inf->out.part[RECPART_NEXT][0] = recYomi[pos + len];
		if (restLen >= 2) {
			c = recYomi[pos + len + 1];
			if (kind == RECCHG_EIJI || IS_NOT_ALONE(c))
				inf->out.part[RECPART_NEXT][1] = c;
		}
	}
	if (kind == RECCHG_EIJI) {
		if (newPos > 0) {
			inf->out.part[RECPART_NEW_PREV][1] = engine->yomi[newPos - 1];
			if (newPos >= 2)
				inf->out.part[RECPART_NEW_PREV][0] = engine->yomi[newPos - 2];
		}
		inf->out.part[RECPART_NEW_NEXT][0] = engine->yomi[newPos];
		if (newPos + 1 < engine->yomiLen)
			inf->out.part[RECPART_NEW_NEXT][1] = engine->yomi[newPos + 1];
	}
}

/*
 * Sets where the corrections can begin: in the automatic conversion after the last comma or full stop, that of the last
 * character left out; always after the words that were attached to the decided phrase.
 */
void CAnalysis::RecSetChkStart()
{
	register short i;

	if (engine->henkanMode == HENKANMODE_AUTO) {
		for (i = engine->yomiLen - 2; i >= 0; i--) {
			if (engine->yomi[i] == KANA_KUTEN || engine->yomi[i] == '.' || engine->yomi[i] == KANA_TOUTEN
			    || engine->yomi[i] == ',')
				break;
		}
		if (i >= 0)
			recChkStart = i + 1;
		else
			recChkStart = 0;
	} else {
		recChkStart = 0;
	}
	if (engine->fuzoFirst && engine->fuzoFirstLen > 0 && engine->curBunsetu->hinsi[NUM_04] & HINSI4_NOT_MEISHI
	    && engine->fuzoFirstLen == engine->curYomiPos[1] && recChkStart < engine->curYomiPos[1])
		recChkStart = engine->curYomiPos[1];
}

/*
 * Makes the new conversion begin two phrases before the one with the first correction, but not before recChkStart; at
 * the head of the reading if the correction is in one of the first three phrases.
 */
void CAnalysis::RecSetNewYomiRecStart()
{
	short pos;
	register short i;
	register short no;

	pos = recInf[0].newPos;
	for (i = 1; i < recNum; i++) {
		if (pos > recInf[i].newPos)
			pos = recInf[i].newPos;
	}
	for (i = 1;; i++) {
		if (pos < engine->curYomiPos[i])
			break;
	}
	if (i >= 4) {
		for (no = i - 1; no > i - 3; no--) {
			if (recChkStart == engine->curYomiPos[no])
				break;
		}
		recStart = engine->curYomiPos[no];
		recStartBunsetu = no;
		RecSetOrgCpy(no);
	} else {
		recStart = 0;
		recStartBunsetu = 0;
		/* The words attached to the decided phrase are not converted again. */
		if (engine->fuzoFirst && engine->fuzoFirstLen > 0
		    && engine->curBunsetu->hinsi[NUM_04] & HINSI4_NOT_MEISHI
		    && engine->fuzoFirstLen == engine->curYomiPos[1]) {
			recStart = engine->curYomiPos[1];
			recStartBunsetu = 1;
			RecSetOrgCpy(1);
		}
	}
}

/* Makes the new conversion begin with the last phrase: only what was typed after it is new. */
void CAnalysis::RecSetNewYomiJmpStart()
{
	if (engine->bunsetuNum >= 2) {
		recStart = engine->curYomiPos[engine->bunsetuNum - 1];
		recStartBunsetu = engine->bunsetuNum - 1;
		RecSetOrgCpy(engine->bunsetuNum - 1);
	} else {
		recStart = 0;
		recStartBunsetu = 0;
		if (engine->fuzoFirst && engine->fuzoFirstLen > 0
		    && engine->curBunsetu->hinsi[NUM_04] & HINSI4_NOT_MEISHI
		    && engine->fuzoFirstLen == engine->curYomiPos[1]) {
			recStart = engine->curYomiPos[1];
			recStartBunsetu = 1;
			RecSetOrgCpy(1);
		}
	}
}

/* Copies the first num phrases from the engine into recChg. */
void CAnalysis::RecSetOrgCpy(short num)
{
	short hyokiPos;
	register short i;

	engine->recChg.bunsetuNum = num;
	engine->recChg.hyokiSize = engine->curHyokiPos[num];
	copynum(engine->curHyokiPos[num], engine->hyoki, engine->recChg.hyoki);
	copynum(num * sizeof(short), &engine->curYomiPos[1], &engine->recChg.yomiPos[1]);
	copynum(num * sizeof(short), &engine->curHyokiPos[1], &engine->recChg.hyokiPos[1]);
	copynum(num * sizeof(HTBL2), engine->curBunsetu, engine->recChg.bunsetu);
	engine->recChg.hyoki[engine->curHyokiPos[num]] = 0;
	engine->recChg.hyoki[engine->curHyokiPos[num] + 1] = 0;
	copynum(num, &engine->catSet[engine->bunsetuStart], engine->recChg.catSet);
	hyokiPos = 0; /* it is only for the positions below, that are wrong */
	for (i = engine->bunsetuStart; i > 0; i--) {
		if (engine->catSet[i]) {
			hyokiPos = engine->catTop2[i] + engine->catSize2[i];
			break;
		}
	}
	for (i = 0; i < num; i++) {
		engine->recChg.catPos[i] = engine->catPos[engine->bunsetuStart + i];
		/* NOTE: bug: the positions must come from the engine, with catHyoki: the pairs of words are wrong. */
		engine->recChg.catTop2[i] = engine->recChg.catTop2[i] + hyokiPos;
		engine->recChg.catTop[i] = engine->recChg.catTop[i] + hyokiPos;
	}
}

/* Copies the first num phrases of recChg into the engine, without their categories. */
void CAnalysis::RecSetRecCpy(short num)
{
	engine->bunsetuNum = num;
	engine->hyokiSize = engine->recChg.hyokiPos[num];
	copynum(engine->recChg.hyokiPos[num], engine->recChg.hyoki, engine->hyoki);
	copynum(num * sizeof(short), &engine->recChg.yomiPos[1], &engine->curYomiPos[1]);
	copynum(num * sizeof(short), &engine->recChg.hyokiPos[1], &engine->curHyokiPos[1]);
	copynum(num * sizeof(HTBL2), engine->recChg.bunsetu, engine->curBunsetu);
	*((unsigned char *)engine->hyoki + engine->recChg.hyokiPos[num]) = 0; /* only one byte of the end mark */
}

/* Keeps the reading as it was typed, in the members org*, with the places of its phrases. */
void CAnalysis::RecSetOrgBak()
{
	orgYomiLen = engine->yomiLen;
	copynum(engine->yomiLen, engine->yomi, orgYomi);
	copynum(engine->yomiLen, engine->yomiAttr, orgYomiAttr);
	copynum(engine->yomiLen, engine->yomiState, orgYomiState);
	copynum((engine->yomiLen + 1) * sizeof(short), engine->romajiPos, orgRomajiPos);
	orgYomi[engine->yomiLen] = 0;
	copynum((engine->bunsetuNum + 1) * sizeof(short), engine->curYomiPos, orgBunsetuPos);
	RecSetBakInfo();
}

/* Keeps the reading as it is examined, in the members rec*: also after the English words were put in it. */
void CAnalysis::RecSetBakInfo()
{
	recYomiLen = engine->yomiLen;
	recRomajiLen = engine->romajiLen;
	copynum(engine->yomiLen, engine->yomi, recYomi);
	copynum(engine->yomiLen, engine->yomiAttr, recYomiAttr);
	copynum(engine->yomiLen, engine->yomiState, recYomiState);
	copynum(engine->romajiLen, engine->romaji, recRomaji);
	copynum((engine->yomiLen + 1) * sizeof(short), engine->romajiPos, recRomajiPos);
	engine->yomi[engine->yomiLen] = 0;
	recYomi[engine->yomiLen] = 0;
	engine->romaji[engine->romajiLen] = 0;
	recRomaji[engine->romajiLen] = 0;
}

/* Gives the engine the reading as it was typed. The letters are those of rec*, that no correction has changed. */
void CAnalysis::RecSetOrgRecover()
{
	engine->yomiLen = orgYomiLen;
	engine->romajiLen = recRomajiLen;
	copynum(orgYomiLen, orgYomi, engine->yomi);
	copynum(orgYomiLen, orgYomiAttr, engine->yomiAttr);
	copynum(orgYomiLen, orgYomiState, engine->yomiState);
	copynum(recRomajiLen, recRomaji, engine->romaji);
	copynum((unsigned short)(orgYomiLen + 1) * sizeof(short), orgRomajiPos, engine->romajiPos);
	engine->yomi[orgYomiLen] = 0;
	engine->romaji[recRomajiLen] = 0;
	yomiEnd = start = readStart = engine->yomiLen;
	copynum((engine->bunsetuNum + 1) * sizeof(short), orgBunsetuPos, engine->curYomiPos);
}

/* Copies the rest (nokori) of the reading after the new one: there have been RECCHG_MAX corrections already. */
void CAnalysis::RecSetOrgNokori()
{
	short len;
	register short i;

	len = recYomiLen - recSrcPos;
	mstrcpy(&engine->yomi[recDstPos], &recYomi[recSrcPos]);
	copynum(len, &recYomiAttr[recSrcPos], &engine->yomiAttr[recDstPos]);
	copynum(len, &recYomiState[recSrcPos], &engine->yomiState[recDstPos]);
	for (i = 0; !(len < i); i++) {
		if (recRomajiPos[recSrcPos + i] == -1)
			engine->romajiPos[recDstPos + i] = -1;
		else
			engine->romajiPos[recDstPos + i] = recRomajiPos[recSrcPos + i] + recRomajiDiff;
	}
	copynum(recRomajiLen - recRomajiPos[recSrcPos], &recRomaji[recRomajiPos[recSrcPos]],
	    &engine->romaji[engine->romajiPos[recDstPos]]);
	/* NOTE: bug: recDstRomajiPos stays behind, and then romajiLen leaves the letters of the rest out. */
	recDstPos += len;
}
