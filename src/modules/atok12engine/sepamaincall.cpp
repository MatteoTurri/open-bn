/*
 * CManager: the calls of the analysis. CAnalysis::sepamain() gives the phrases one at a time: Xxstc() puts them among
 * those that are there, XxstcChg() puts all those that SepRecover() has made from the reading that it has corrected.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "constsiji.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"

#define SORENARI_STEP_MAX 3

/* RkbufIns(): the longest text of inputBuf on the screen */
#define INPUT_DISP_MAX 100

/* Returns SEPRES_*. If the analysis has a thread, with `background` it goes on there, and the result is 0. */
short CManager::SepamainCall(short mode, short background)
{
	short result;

	if (!sepaThreadOn) {
		engine->paraMode = mode;
		result = analysis->sepamain();
	} else if (background == 1) {
		WakeupSepaThread();
		result = 0;
	} else {
		WaitSepaThread();
		engine->paraMode = mode;
		result = analysis->sepamain();
	}
	if (sepErrMes) {
		emeseg(sepErrMes);
		sepErrMes = SEPERR_NONE;
	}
	return result;
}

/* What the thread does. */
void CManager::SepamainBackGroundCall()
{
	short result;

	engine->anlYomiEnd = engine->yomiLen;
	engine->paraMode = PARAMODE_STEP;
	result = analysis->sepamain();
	if (result & SEPRES_BUNSETU)
		Xxstc();
}

int CManager::S_Sepam()
{
	short result;

	if (!sepaThreadOn)
		engine->anlYomiEnd = engine->yomiLen;
	result = SepamainCall(PARAMODE_STEP, 1);
	if (!sepaThreadOn && result & SEPRES_BUNSETU)
		Xxstc();
	return 0;
}

/*
 * The first len letters of inputBuf become kana and go into the reading at the cursor. If nothing else has changed
 * dispText is written here too.
 */
void CManager::RkbufIns(short len)
{
	short oldLen = inputLen;
	register short i;
	register short top = engine->romajiLen;
	short oldCursor = cursor;
	short size;
	short tailSize;
	short rest;
	unsigned char c;

	RomKanEx(inputBuf, inputAttr, inputState2, len, newYomi, newYomiAttr, newYomiState, &newYomiLen, &newRomajiLen,
	    engine->newRomajiPos);
	if (newYomiLen == 0)
		goto disp;
	if (cursor)
		newYomi[0] = CharReplace(engine->yomi[cursor - 1], newYomi[0]);
	for (i = 1; i < newYomiLen; i++)
		newYomi[i] = CharReplace(newYomi[i - 1], newYomi[i]);
	if (engine->yomiStart + engine->yomiLen + newYomiLen > READING_MAX
	    || engine->romajiStart + engine->romajiLen + newRomajiLen > ROMAJI_MAX) {
		Bell();
		inputLen = inputCursor = 0;
		goto redisp;
	}
	if (newYomiLen > newRomajiLen) {
		rest = inputDispMax - dispSize;
		i = (newYomiLen - newRomajiLen) * 2;
		if (rest < i) {
			Bell();
			inputLen = inputCursor = 0;
			goto redisp;
		}
	}
	if (cursor < engine->yomiLen) {
		top = engine->romajiPos[cursor];
		KanaMov(cursor + newYomiLen, cursor, engine->yomiLen - cursor);
		copynum(engine->romajiLen - top, &engine->romaji[top], &engine->romaji[top + newRomajiLen]);
	}
	copynum(newYomiLen, newYomi, &engine->yomi[cursor]);
	copynum(newYomiLen, newYomiAttr, &engine->yomiAttr[cursor]);
	copynum(newYomiLen, newYomiState, &engine->yomiState[cursor]);
	copynum(newRomajiLen, inputBuf, &engine->romaji[top]);
	inputLen -= newRomajiLen;
	if (inputCursor < newRomajiLen)
		inputCursor = 0;
	else
		inputCursor -= newRomajiLen;
	engine->romajiLen += newRomajiLen;
	if (newRomajiLen) {
		if (engine->yomiLen > cursor) {
			for (i = engine->yomiLen; i >= cursor; i--) {
				if (engine->romajiPos[i] == -1)
					engine->romajiPos[i + newYomiLen] = -1;
				else
					engine->romajiPos[i + newYomiLen] = engine->romajiPos[i] + newRomajiLen;
			}
		}
		for (i = 0; i < newYomiLen; i++) {
			if (engine->newRomajiPos[i] == ROMAKANAPOS_NONE)
				engine->romajiPos[cursor + i] = -1;
			else
				engine->romajiPos[cursor + i] = engine->newRomajiPos[i] + engine->romajiPos[cursor];
		}
		if (cursor + newYomiLen >= engine->yomiLen + newYomiLen)
			engine->romajiPos[cursor + i] = engine->romajiLen;
	}
	engine->yomiLen += newYomiLen;
	cursor += newYomiLen;
	IbufMov(0, oldLen - inputLen, inputLen);
disp:
	if (dispReady && dispAppend) {
		c = engine->yomi[oldCursor];
		/* These are one character with the kana before them. */
		if (c == KANA_DAKUTEN || c == KANA_HANDAKUTEN) {
redisp:
			dispReady = 0;
			return;
		}
		rest = dispInputEnd - dispCursor;
		if (rest != 0)
			goto redisp;
		i = dispInputEnd - dispInputTop;
		tailSize = dispEnd - dispInputEnd;
		dispChangeTop = dispInputTop;
		if (i) {
			copynum_w(tailSize / sizeof(unsigned short), (unsigned short *)&dispText[dispInputEnd],
			    (unsigned short *)&dispText[dispInputTop]);
			copynum(tailSize, &dispAttr[dispInputEnd], &dispAttr[dispInputTop]);
			dispInputEnd = dispInputTop;
			dispEnd -= i;
		}
		engine->inhyget_w(oldCursor, newYomiLen, (unsigned short *)newYomi, &size);
		size *= 2;
		if (size) {
			SetDspBuf(0, size, tailSize, newYomi);
			katrset(oldCursor, newYomiLen, &dispAttr[dispInputTop]);
			dispInputTop = dispInputEnd;
		}
		if (inputLen) {
			if (inputAttr[0] & YOMI_HAN) {
				engine->HanCvts_w(inputBuf, inputLen, (unsigned short *)newYomi);
				size = inputLen * 2;
			} else {
				size = engine->hkcvt_w(0, inputBuf, inputLen, (unsigned short *)newYomi);
				size *= 2;
			}
			if (engine->unityReading && engine->unityOn) {
				engine->UCSZenOrHanUnityString((unsigned short *)newYomi, size / sizeof(unsigned short),
				    (unsigned short *)newYomi, &size, INPUT_DISP_MAX);
				size *= 2;
			}
			SetDspBuf((inputAttr[0] & YOMI_FIXED) != 0, size, tailSize, newYomi);
		}
		dispText[dispEnd] = 0;
		dispCursor = dispInputEnd - rest;
	}
}

/* Converts all the reading. How the analysis makes the phrases is said above CAnalysis::sepamain(). */
void CManager::LoopStc()
{
	short result, i;
	const short loopMax = BUNSETU_MAX;

	engine->anlYomiEnd = engine->yomiLen;
	for (i = 0; i < loopMax; i++) {
		result = SepamainCall(PARAMODE_ALL, 0);
		if (result & SEPRES_BUNSETU)
			Xxstc();
		if (result & SEPRES_REC) {
			engine->recMode = RECMODE_CORRECT;
			analysis->SepRecover();
			XxstcChg();
		}
		if (result & SEPRES_AGAIN) {
			SepAgainCall();
			if (analysis->siji && engine->sijiOn == 1)
				analysis->siji->Entry();
		}
		if (result & SEPRES_BUNYA)
			analysis->SepBunyaCall();
		if (result & SEPRES_END)
			break;
	}
	if (i >= loopMax) {
		/* The end of the reading was not found: the phrases stay as they are. */
	}
	if (engine->henkanMode == HENKANMODE_AUTO)
		PreKariSet();
	cmntManager->updateAllCmnt();
	analysis->SepProofRead(PRF_CHECK_ALL, 0, 0);
	analysis->SepProofRead(PRF_ALIGN_ALL_KAKKO, 0, 0);
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
}

int CManager::SepAgainCall()
{
	engine->agnHyokiSize = &engine->hyokiSize;
	engine->agnHyoki = engine->hyokiBuf;
	engine->agnHyokiPos = engine->hyokiPos;
	engine->agnBunsetu = engine->bunsetu;
	engine->agnCatSet = engine->catSet;
	engine->agnCatPos = engine->catPos;
	engine->agnCatTop = engine->catTop;
	engine->agnCatTop2 = engine->catTop2;
	engine->agnCatSize = engine->catSize;
	engine->agnCatSize2 = engine->catSize2;
	engine->agnCatHyoki = engine->catHyoki;
	return analysis->SepAgain();
}

/* Converts the reading as it is (sore nari), from its beginning; in the automatic mode only the first phrase. */
void CManager::Sorenari()
{
	register short i;
	short result;

	cursor = engine->yomiLen;
	SetKnblst(0);
	SetKnyest(0);
	kohoNum = kohoCur = kohoEnd = kohoTop = 0;
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	if (engine->henkanMode == HENKANMODE_AUTO) {
		engine->anlYomiEnd = engine->yomiLen;
		for (i = 0; i < SORENARI_STEP_MAX; i++) {
			result = SepamainCall(PARAMODE_STEP, 0);
			if (result & SEPRES_BUNSETU)
				Xxstc();
			if (result & (SEPRES_END | SEPRES_BUNSETU))
				goto end;
		}
	} else {
		LoopStc();
	}
end:
	inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
}

/*
 * Puts the phrase of the analysis after the first kugiriNum ones. The phrases after it stay, if the user has changed
 * where one ends; those that go beyond the longest text are taken away, or this one is cut.
 */
void CManager::Xxstc()
{
	register short i;
	register short size;
	unsigned char catSet, catSize, catSize2, catAdd, catTop;
	short move;

	if (engine->outHyokiSize == 0)
		goto end;
	i = engine->bunsetuStart + engine->bunsetuNum;
	size = engine->hyokiStart + engine->hyokiSize;
	if (inputState == INPUT_KUGIRI) {
		if (i >= BUNSETU_MAX || size + engine->outHyokiSize > HYOKI_SIZE_MAX) {
			size += engine->outHyokiSize;
			while (engine->bunsetuNum > kugiriNum) {
				if (engine->bunsetuNum == 0) /* redundant as written */
					break;
				engine->bunsetuNum--;
				/*
				 * NOTE: bug: this is the size of the phrase before the one taken away: it must be read
				 * before bunsetuNum--, as in EndBstDelCheck(). Too many phrases can go, or too few.
				 */
				size -= engine->curHyokiPos[engine->bunsetuNum]
				    - engine->curHyokiPos[engine->bunsetuNum - 1];
				if (size < HYOKI_SIZE_MAX)
					break;
			}
			engine->hyokiSize = engine->curHyokiPos[engine->bunsetuNum];
			i = engine->bunsetuStart + engine->bunsetuNum;
			size = engine->hyokiStart + engine->hyokiSize;
		}
	} else {
		kugiriNum = engine->bunsetuNum;
		kugiriHyokiSize = engine->hyokiSize;
	}
	if (i < BUNSETU_MAX && size + engine->outHyokiSize <= HYOKI_SIZE_MAX) {
		goto put;
	} else if (i < BUNSETU_MAX && size < HYOKI_SIZE_MAX) {
		engine->outHyokiSize = HYOKI_SIZE_MAX - size;
		engine->outWordSize = engine->outHyokiSize;
		engine->outFuzoLen = 0;
		engine->outHyokiNo = HYOKINO_NO_DIC;
		engine->catGak.set = 0;
	} else {
		goto end;
	}
put:
	if (engine->activeDicNo != engine->systemDicNo) {
		engine->jikohoWordLen = engine->jikohoWordLenMax = 0;
		engine->catGak.set = 0;
	}
	if (engine->bunsetuNum != kugiriNum) {
		copynum((engine->bunsetuNum - kugiriNum) * sizeof(HTBL2), &engine->curBunsetu[kugiriNum],
		    &engine->curBunsetu[kugiriNum + 1]);
		copynum(engine->hyokiSize - kugiriHyokiSize, (unsigned char *)engine->hyoki + kugiriHyokiSize,
		    (unsigned char *)engine->hyoki + (kugiriHyokiSize + engine->outHyokiSize));
	}
	SetHentbl2(&engine->curBunsetu[kugiriNum]);
	catSize = catSize2 = catAdd = catTop = 0;
	catSet = engine->catGak.set;
	if (catSet) {
		catSize = engine->catGak.size;
		catSize2 = engine->catGak.size2;
		catAdd = catSize + catSize2;
		if (engine->bunsetuStart + kugiriNum != 0) {
			for (i = engine->bunsetuStart + kugiriNum - 1; i >= 0; i--) {
				if (engine->catSet[i]) {
					catTop = engine->catTop2[i] + engine->catSize2[i];
					break;
				}
			}
			if (catTop + catAdd > HYOKI_SIZE_MAX)
				catSet = catSize = catSize2 = catAdd = catTop = 0;
		}
	}
	if (engine->bunsetuNum != kugiriNum) {
		for (i = engine->bunsetuNum; i >= kugiriNum; i--) {
			engine->catSet[engine->bunsetuStart + i + 1] = engine->catSet[engine->bunsetuStart + i];
			engine->catPos[engine->bunsetuStart + i + 1] = engine->catPos[engine->bunsetuStart + i];
			engine->catSize[engine->bunsetuStart + i + 1] = engine->catSize[engine->bunsetuStart + i];
			engine->catSize2[engine->bunsetuStart + i + 1] = engine->catSize2[engine->bunsetuStart + i];
			engine->catTop[engine->bunsetuStart + i + 1] =
			    engine->catTop[engine->bunsetuStart + i] + catAdd;
			engine->catTop2[engine->bunsetuStart + i + 1] =
			    engine->catTop2[engine->bunsetuStart + i] + catAdd;
		}
		if (catSet) {
			/*
			 * NOTE: bug: must begin at bunsetuStart + bunsetuNum, the phrases have already moved: if they
			 * are several, the category of the last is not seen, and its written forms can be lost. If no
			 * phrase has a category, size is still that of the text.
			 */
			for (i = engine->bunsetuStart + engine->bunsetuNum - 1; i >= 0; i--) {
				if (engine->catSet[i]) {
					size = engine->catTop2[i] + engine->catSize2[i];
					break;
				}
			}
			copynum(size - catTop, &engine->catHyoki[catTop], &engine->catHyoki[catTop + catAdd]);
		}
	}
	copynum(catSize, engine->catGak.hyoki, &engine->catHyoki[catTop]);
	copynum(catSize2, engine->catGak.hyoki2, &engine->catHyoki[catTop + catSize]);
	engine->catSet[engine->bunsetuStart + kugiriNum] = catSet;
	engine->catPos[engine->bunsetuStart + kugiriNum] = engine->catGak.pos;
	engine->catTop[engine->bunsetuStart + kugiriNum] = catTop;
	engine->catTop2[engine->bunsetuStart + kugiriNum] = catTop + catSize;
	engine->catSize[engine->bunsetuStart + kugiriNum] = catSize;
	engine->catSize2[engine->bunsetuStart + kugiriNum] = catSize2;
	if (engine->bunsetuNum != kugiriNum) {
		move = GetKnblst() - engine->curYomiPos[kugiriNum];
		for (i = engine->bunsetuNum; i >= kugiriNum; i--) {
			engine->curYomiPos[i + 1] = engine->curYomiPos[i] + move;
			engine->curHyokiPos[i + 1] = engine->curHyokiPos[i] + engine->outHyokiSize;
		}
	}
	engine->bunsetuNum++;
	kugiriNum++;
	engine->curYomiPos[kugiriNum] = GetKnblst();
	copynum(engine->outHyokiSize, engine->outHyoki, (unsigned char *)engine->hyoki + kugiriHyokiSize);
	engine->hyokiSize += engine->outHyokiSize;
	kugiriHyokiSize += engine->outHyokiSize;
	engine->curHyokiPos[kugiriNum] = kugiriHyokiSize;
	size = kugiriNum + engine->bunsetuStart; /* set, never read */
	if (inputState != INPUT_KUGIRI && engine->bunsetuNum == 1) {
		orgYomiLen = engine->curYomiPos[1];
		orgTangokanLen = engine->jikohoWordLen;
		orgWordLenMax = engine->jikohoWordLenMax;
	}
	/* The test is redundant as written: the phrase was cut to HYOKI_SIZE_MAX above. */
	if (engine->bunsetuStart > 0 && engine->bunsetuNum == 1
	    && engine->hyokiStart + engine->hyokiSize > HYOKI_SIZE_MAX)
		Bst1stOverProc();
end:;
}

void CManager::SetHentbl2(HTBL2 *bunsetu)
{
	bunsetu->hyokiSize = engine->outWordSize;
	bunsetu->fuzoLen = engine->outFuzoLen;
	bunsetu->hyokiNo = engine->outHyokiNo;
	bunsetu->route = engine->outRoute;
	bunsetu->katuGobiLen = engine->outKatuGobiLen;
	copynum(sizeof(bunsetu->hinsi), engine->outHinsi, bunsetu->hinsi);
	bunsetu->kakari = engine->outKakari;
	bunsetu->tangokanLen = engine->jikohoWordLen;
	bunsetu->wordLenMax = engine->jikohoWordLenMax;
	bunsetu->imiSize = engine->outImiSize;
	copynum(engine->outImiSize, engine->outImi, bunsetu->imi);
	bunsetu->bunyaSize = engine->outBunyaSize;
	copynum(engine->outBunyaSize, engine->outBunya, bunsetu->bunya);
	bunsetu->bunyaSet = 0;
	copynum(sizeof(HTBL2), &engine->outBunsetu2, &engine->bunsetu2[kugiriNum]);
	copynum(sizeof(HTBL2), &engine->outDaian, &engine->bunsetuDaian[kugiriNum]);
	bunsetu->repNo = engine->outRepNo;
	bunsetu->reverseUndo = 0;
}

/* The phrases of the corrected reading (recChg) take the place of those that are there, from the current one on. */
void CManager::XxstcChg()
{
	register short num;
	register short size;
	short catTop;

	if (inputState == INPUT_KUGIRI)
		return;
	if (engine->recChg.bunsetuNum == 0 || engine->recChg.bunsetuNum == -1) {
		if (engine->recChg.bunsetuNum == -1)
			recClearReq = 1;
		return;
	}
	num = engine->recChg.bunsetuNum;
	size = engine->recChg.hyokiSize;
	if (num + engine->bunsetuStart >= BUNSETU_MAX) {
		num = BUNSETU_MAX - engine->bunsetuStart;
		size = engine->recChg.hyokiPos[num];
	}
	if (size + engine->hyokiStart > HYOKI_SIZE_MAX) {
		for (; num >= 0 && size + engine->hyokiStart > HYOKI_SIZE_MAX;) {
			num--;
			size = engine->recChg.hyokiPos[num];
		}
	}
	if (num == 0)
		return;
	cursor = engine->yomiLen;
	engine->bunsetuNum = num;
	engine->hyokiSize = size;
	copynum(num * 2, &engine->recChg.yomiPos[1], &engine->curYomiPos[1]);
	copynum(num * 2, &engine->recChg.hyokiPos[1], &engine->curHyokiPos[1]);
	copynum(num * sizeof(HTBL2), engine->recChg.bunsetu, engine->curBunsetu);
	copynum(size, engine->recChg.hyoki, engine->hyoki);
	/* NOTE: bug: nothing fills recBunsetu2 and recBunsetuDaian: the phrases have no second candidate any more */
	copynum(num * sizeof(HTBL2), engine->recBunsetu2, engine->bunsetu2);
	copynum(num * sizeof(HTBL2), engine->recBunsetuDaian, engine->bunsetuDaian);
	copynum(num, engine->recChg.catSet, &engine->catSet[engine->bunsetuStart]);
	catTop = 0;
	/*
	 * NOTE: bug: must go from bunsetuStart - 1 to 0: catSet of the current phrase is already the new one, but not
	 * catTop2 and catSize2, and the first phrase is never seen. The written forms go to a wrong place.
	 */
	for (num = engine->bunsetuStart; num > 0; num--) {
		if (engine->catSet[num]) {
			catTop = engine->catTop2[num] + engine->catSize2[num];
			break;
		}
	}
	for (num = 0; num < engine->bunsetuNum; num++) {
		engine->catPos[engine->bunsetuStart + num] = engine->recChg.catPos[num];
		engine->catTop2[engine->bunsetuStart + num] = engine->recChg.catTop2[num] + catTop;
		engine->catTop[engine->bunsetuStart + num] = engine->recChg.catTop[num] + catTop;
		engine->catSize[engine->bunsetuStart + num] = engine->recChg.catTop2[num] - engine->recChg.catTop[num];
		engine->catSize2[engine->bunsetuStart + num] =
		    engine->recChg.catTop[num + 1] - engine->recChg.catTop2[num];
	}
	/* This size is not set if the last phrase has no category: SepRecStockCatInfo(). */
	copynum(engine->recChg.catTop[engine->bunsetuNum], engine->recChg.catHyoki, &engine->catHyoki[catTop]);
	orgYomiLen = engine->curYomiPos[1];
	/* NOTE: bug: must be curBunsetu[0]; kugiriNum is how many phrases there were before the correction */
	orgTangokanLen = engine->curBunsetu[kugiriNum].tangokanLen;
	orgWordLenMax = engine->curBunsetu[kugiriNum].wordLenMax;
	recClearReq = 1;
}

/*
 * After a digit a sign of punctuation typed with the kana was meant as the one of the letters, and so was the mark of a
 * long vowel after a letter, a digit or a sign: recKutoutenRules.
 */
unsigned char CManager::CharReplace(unsigned char prev, unsigned char c)
{
	int rule;

	if (!engine->recOn)
		return c;
	rule = IsReplaceChar(c);
	if (rule) {
		/* The character before it decides. */
	}
	if (rule & RECKUTO_CHOUON) {
		if (IsAlpNumSig(prev, ALPNUMSIG_ALL))
			return '-';
	} else if (IsAlpNumSig(prev, ALPNUMSIG_DIGIT)) {
		if (rule & RECKUTO_KUTEN)
			return '.';
		else if (rule & RECKUTO_TOUTEN)
			return ',';
		else if (rule & RECKUTO_NAKAGURO)
			return '/';
	}
	return c;
}

/* If the character is of one of kinds (ALPNUMSIG_*). `A` and `a` are signs too, but no caller asks only for signs. */
int CManager::IsAlpNumSig(unsigned char c, unsigned short kinds)
{
	if (kinds & ALPNUMSIG_ALPHA && IS_ALPHA(c))
		return 1;
	if (kinds & ALPNUMSIG_DIGIT && c >= '0' && c <= '9')
		return 1;
	if (kinds & ALPNUMSIG_SIGN
	    && ((c >= ' ' && c < '0') || (c > '9' && c <= 'A') || (c > 'Z' && c <= 'a') || (c > 'z' && c <= 0x7F)
	        || (c >= KANA_KUTEN && c <= KANA_NAKATEN)))
		return 1;
	return 0;
}

/* The rule (RECKUTO_*) for the character, if it is in use, or 0. */
int CManager::IsReplaceChar(unsigned char c)
{
	if (c == KANA_KUTEN && recKutoutenRules & RECKUTO_KUTEN)
		return RECKUTO_KUTEN;
	if (c == KANA_TOUTEN && recKutoutenRules & RECKUTO_TOUTEN)
		return RECKUTO_TOUTEN;
	if (c == KANA_NAKATEN && recKutoutenRules & RECKUTO_NAKAGURO)
		return RECKUTO_NAKAGURO;
	if (c == KANA_CHOON && recKutoutenRules & RECKUTO_CHOUON)
		return RECKUTO_CHOUON;
	return 0;
}
