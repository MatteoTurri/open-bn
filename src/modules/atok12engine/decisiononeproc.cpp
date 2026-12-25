/*
 * CManager: the first character of a text that is converted is decided or deleted alone; unlike KakuteiBun(), nothing
 * is learnt, nothing goes to dec*, and it cannot be taken back. The letters of a reading are divided into kana in
 * another place (romaji adjust).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "gakpar.h"
#include "mstrlen.h"

/* RmAdjustRight(), RmAdjustLeft(): the bytes of each of their arrays, for one letter */
#define ADJUST_ROOM 6

/* The character has no letter of its own and goes with the one before: a voicing mark, or the small `ya` of `kya`. */
#define IS_NO_ROMAJI(pos) ((unsigned short)engine->romajiPos[pos] == 0xFFFF)

void CManager::DecisionOneProc()
{
	if (inputState <= INPUT_READING || inputState == INPUT_KUGIRI)
		return;
	if (!engine->bunsetuStart) {
		PickOne();
		StuffRest();
		if (engine->yomiLen && bunsetuNum)
			inputState = INPUT_CONVERTED;
		else if (engine->yomiLen)
			inputState = INPUT_READING;
		else
			inputState = INPUT_NONE;
		SysDisp();
		packKind = PACK_DECIDE_PART;
	}
}

void CManager::DestructionOneProc()
{
	if (inputState <= INPUT_READING || inputState == INPUT_KUGIRI)
		return;
	if (!engine->bunsetuStart) {
		StuffRest();
		if (engine->yomiLen && bunsetuNum)
			inputState = INPUT_CONVERTED;
		else if (engine->yomiLen)
			inputState = INPUT_READING;
		else
			inputState = INPUT_NONE;
		SysDisp();
		packKind = PACK_NONE;
	}
}

/* The first character is a decided text, without a reading. */
void CManager::PickOne()
{
	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	if (!bunsetuNum)
		return;
	/*
	 * NOTE: bug: decideNum, decideYomiLen and decideBunAttr[1] of CManager, that the client gets, are not set: they
	 * are still those of the text decided before.
	 */
	engine->decideYomiLen = engine->decideRomajiLen = engine->decideRomajiPos[1] = 0;
	engine->decideYomiAttr[0] = decideYomiState[0] = 0;
	engine->decideYomi[0] = engine->decideRomaji[0] = 0;
	engine->decideYomiPos[0] = engine->decideYomiPos[1] = 0;
	engine->decideNum = 1;
	engine->decideBunsetu[0].hyokiSize = sizeof(unsigned short);
	engine->decideBunsetu[0].fuzoLen = 0;
	SetSotoDECWordInfo(0);
	engine->decideHyoki[0] = *(unsigned short *)engine->hyokiBuf;
	engine->decideHyoki[1] = 0;
	engine->decideHyokiSize = decideSize = sizeof(unsigned short);
	engine->decideHyokiPos[1] = sizeof(unsigned short);
}

/*
 * Takes the first character away: if it is all the first phrase, with its reading. The callers want bunsetuStart to be
 * 0, so what is done here for the other case never runs.
 */
void CManager::StuffRest()
{
	unsigned short yomiNum;
	unsigned short restLen;
	unsigned short romajiNum;
	unsigned short i;

	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	hyokiSize = engine->hyokiSize + engine->hyokiStart;
	if (!bunsetuNum)
		return;
	JikohoInit();
	if (engine->hyokiPos[1] - engine->hyokiPos[0] == sizeof(unsigned short)) {
		if (bunsetuNum == 1) {
			if (engine->henkanMode == HENKANMODE_AUTO && engine->yomiPos[1] != engine->yomiLen) {
				inputState = INPUT_READING;
			} else {
				VlInit();
				yomiLen = engine->yomiLen = romajiLen = engine->romajiLen = bunsetuNum =
				    engine->bunsetuNum = hyokiSize = engine->hyokiSize = 0;
				BufPtrReset();
				return;
			}
		}
		GakuFlashProc();
		yomiNum = engine->yomiPos[1] - engine->yomiPos[0];
		restLen = engine->yomiLen - yomiNum;
		romajiNum = engine->romajiPosBuf[yomiNum] - engine->romajiPosBuf[0];
		romajiNum &= ROMAJIPOS_MASK;
		copynum(restLen, &engine->yomiBuf[yomiNum], engine->yomiBuf);
		copynum(restLen, &engine->yomiAttrBuf[yomiNum], engine->yomiAttrBuf);
		copynum(restLen, &engine->yomiStateBuf[yomiNum], engine->yomiStateBuf);
		copynum(engine->romajiStart + engine->romajiLen - romajiNum, &engine->romajiBuf[romajiNum],
		    engine->romajiBuf);
		copynum_w(bunsetuNum, (unsigned short *)&engine->hyokiPos[1], (unsigned short *)engine->hyokiPos);
		copynum(bunsetuNum * sizeof(HTBL2), &engine->bunsetu[1], engine->bunsetu);
		copynum_w(hyokiSize / 2, (unsigned short *)&engine->hyokiBuf[2], (unsigned short *)engine->hyokiBuf);
		hyokiSize -= 2;
		cursor -= yomiNum;
		SetKnblst(GetKnblst() - yomiNum);
		SetKnyest(GetKnyest() - yomiNum);
		engine->yomiCut += yomiNum;
		if (engine->bunsetuStart) {
			copynum_w(restLen + 1, (unsigned short *)&engine->romajiPosBuf[yomiNum],
			    (unsigned short *)engine->romajiPosBuf);
			copynum_w(bunsetuNum, (unsigned short *)&engine->yomiPos[1], (unsigned short *)engine->yomiPos);
			engine->yomiStart -= yomiNum;
			engine->romajiStart -= romajiNum;
			engine->bunsetuStart--;
			engine->yomi -= yomiNum;
			engine->yomiAttr -= yomiNum;
			engine->yomiState -= yomiNum;
			engine->romajiPos -= yomiNum;
			engine->romaji -= romajiNum;
			engine->curYomiPos--;
			if (engine->bunsetuStart)
				engine->hyokiPos[0] += 2;
			engine->hyoki -= 1;
			engine->hyokiStart -= 2;
		} else {
			for (i = 0; i <= restLen; i++) {
				engine->romajiPosBuf[i] = engine->romajiPosBuf[i + yomiNum];
				if (engine->romajiPosBuf[i] != -1)
					engine->romajiPosBuf[i] -= romajiNum;
			}
			for (i = 1; i < bunsetuNum; i++)
				engine->yomiPos[i] = engine->yomiPos[i + 1] - yomiNum;
			engine->yomiLen -= yomiNum;
			engine->romajiLen -= romajiNum;
			engine->bunsetuNum--;
			for (i = 0; i <= engine->bunsetuNum; i++)
				engine->hyokiPos[i] -= 2;
			engine->hyokiSize -= 2;
		}
		bunsetuNum--;
		yomiLen = engine->yomiLen + engine->yomiStart;
		romajiLen = engine->romajiLen + engine->romajiStart;
		undoState = undoDecided = reverseUndoState = UNDO_NONE;
	} else {
		copynum_w(hyokiSize / 2, (unsigned short *)&engine->hyokiBuf[2], (unsigned short *)engine->hyokiBuf);
		hyokiSize -= 2;
		if (engine->bunsetuStart) {
			engine->hyokiPos[0] += 2;
			engine->hyoki -= 1;
			engine->hyokiStart -= 2;
		} else {
			for (i = 1; i <= engine->bunsetuNum; i++)
				engine->hyokiPos[i] -= 2;
			engine->hyokiSize -= 2;
		}
		engine->bunsetu[0].hyokiSize = engine->hyokiPos[1] - engine->hyokiPos[0];
		engine->bunsetu[0].fuzoLen = 0;
		engine->bunsetu[0].katuGobiLen = 0;
		orgYomiLen = orgTangokanLen = orgWordLenMax = prevOrgTangokanLen = prevOrgWordLenMax = 0;
		fukugoOn = 0;
		fukugoPre = FUKUPRE_NONE;
		gakuKugiri = 0;
		engine->catSet[0] = 0;
		SetSotoWordInfoAll(0);
		cmntManager->clearWordCmntStr(0);
		analysis->SepProofRead(PRF_CHECK_ALL, 0, 0);
		undoState = undoDecided = reverseUndoState = UNDO_NONE;
	}
}

void CManager::RomaAdjustChgRight()
{
	RomaAdjustChgProc(1);
}

void CManager::RomaAdjustChgLeft()
{
	RomaAdjustChgProc(-1);
}

/* Moves the cursor by a letter, and with it where the current phrase ends: the kana before and after it change. */
void CManager::RomaAdjustChgProc(short dir)
{
	KugiPreProc();
	if (dir == 1) {
		if (cursor == kugiriYomiEnd) {
			ToKugiriSub(1);
			if (cursor == kugiriYomiEnd)
				cursor = 0;
		}
		cursor = RmAdjustRight(cursor);
	} else {
		cursor = RmAdjustLeft(cursor);
		if (!cursor)
			cursor = kugiriYomiEnd;
	}
	inputState = INPUT_KUGIRI;
	KugiDispProc();
}

/* Whether a character of the reading is a letter that was not turned into a kana. */
int CManager::IsNoConvert(unsigned short pos)
{
	if (engine->romajiPos[pos + 1] - engine->romajiPos[pos] == 1
	    && engine->yomi[pos] == engine->romaji[engine->romajiPos[pos]])
		return 1;
	return 0;
}

/*
 * The first letter of the character at pos goes with the letters before it, and those that are left become kana by
 * themselves. Returns the new position.
 */
unsigned short CManager::RmAdjustRight(unsigned short pos)
{
	unsigned long i;
	/* What is before the new position: the characters, and the letters from which each comes. */
	unsigned char *yomi1 = 0;
	unsigned char *attr1 = 0;
	unsigned char *state1 = 0;
	unsigned char *pos1 = 0;
	unsigned char *srcAttr = 0;
	unsigned char *srcState = 0;
	/* And what is after it. */
	unsigned char *yomi2 = 0;
	unsigned char *attr2 = 0;
	unsigned char *state2 = 0;
	unsigned char *pos2 = 0;
	unsigned short start = pos; /* redundant as written; the same for len */
	unsigned short end;
	unsigned short num1 = 0;
	unsigned short num2 = 0;
	unsigned short len = 0;
	unsigned short used = 0;
	unsigned short romajiTop2;
	unsigned short romajiTop1;
	short diff;

	if (pos >= engine->yomiLen)
		return pos;
	end = pos + 1;
	while (IS_NO_ROMAJI(end))
		end++;

	/* The letters before it that are not kana yet, without those that already make one among themselves. */
	for (start = pos; start; start--) {
		if (!IsNoConvert(start - 1))
			break;
		if (engine->yomiAttr[start - 1] != engine->yomiAttr[start])
			break;
		if (engine->yomiState[start - 1] != engine->yomiState[start])
			break;
	}
	len = pos - start;
	if (len) {
		yomi1 = new unsigned char[len * (ADJUST_ROOM * 5)];
		if (!yomi1)
			return pos;
		attr1 = yomi1 + len * ADJUST_ROOM;
		state1 = yomi1 + len * (ADJUST_ROOM * 2);
		srcAttr = yomi1 + len * (ADJUST_ROOM * 3);
		srcState = yomi1 + len * (ADJUST_ROOM * 4);
		copynum(len, &engine->yomiAttr[start], srcAttr);
		copynum(len, &engine->yomiState[start], srcState);
		engine->RomaKanaEx(&engine->romaji[engine->romajiPos[start]], srcAttr, srcState, len, yomi1, attr1,
		    state1, (short *)&num1, (short *)&used, engine->newRomajiPos, 0);
		len = len - used + 1;
		delete[] yomi1;
	} else {
		len = 1;
	}

	start = pos - (unsigned short)(len - 1);
	yomi1 = new unsigned char[len * (ADJUST_ROOM * 6)];
	if (!yomi1)
		return pos;
	attr1 = yomi1 + len * ADJUST_ROOM;
	state1 = yomi1 + len * (ADJUST_ROOM * 2);
	pos1 = yomi1 + len * (ADJUST_ROOM * 3);
	srcAttr = yomi1 + len * (ADJUST_ROOM * 4);
	srcState = yomi1 + len * (ADJUST_ROOM * 5);
	copynum(len, &engine->yomiAttr[start], srcAttr);
	copynum(len, &engine->yomiState[start], srcState);
	engine->RomaKanaEx(&engine->romaji[engine->romajiPos[start]], srcAttr, srcState, len, yomi1, attr1, state1,
	    (short *)&num1, (short *)&used, engine->newRomajiPos, 0);
	if (used < len) {
		while (used < len) {
			yomi1[num1] = engine->romaji[engine->romajiPos[start] + used];
			attr1[num1] = srcAttr[used];
			state1[num1] = srcState[used];
			engine->newRomajiPos[num1 + 1] = used + 1;
			used++;
			num1++;
		}
	}
	for (i = 0; i <= num1; i++)
		pos1[i] = engine->newRomajiPos[i];

	if (engine->romajiPos[pos + 1] - engine->romajiPos[pos] != 1) {
		romajiTop2 = engine->romajiPos[pos] + 1;
		len = engine->romajiPos[end] - romajiTop2;
		yomi2 = new unsigned char[len * (ADJUST_ROOM * 6)];
		if (!yomi2) {
			if (yomi1)
				delete[] yomi1;
			return pos;
		}
		attr2 = yomi2 + len * ADJUST_ROOM;
		state2 = yomi2 + len * (ADJUST_ROOM * 2);
		pos2 = yomi2 + len * (ADJUST_ROOM * 3);
		srcAttr = yomi2 + len * (ADJUST_ROOM * 4);
		srcState = yomi2 + len * (ADJUST_ROOM * 5);
		mstring(srcAttr, len, engine->yomiAttr[pos]);
		mstring(srcState, len, engine->yomiState[pos]);
		engine->RomaKanaEx(&engine->romaji[romajiTop2], srcAttr, srcState, len, yomi2, attr2, state2,
		    (short *)&num2, (short *)&used, engine->newRomajiPos, 0);
		engine->newRomajiPos[0] = 0;
		if (used < len) {
			while (used < len) {
				yomi2[num2] = engine->romaji[romajiTop2 + used];
				attr2[num2] = srcAttr[used];
				state2[num2] = srcState[used];
				engine->newRomajiPos[num2 + 1] = used + 1;
				used++;
				num2++;
			}
		}
		for (i = 0; i <= num2; i++)
			pos2[i] = engine->newRomajiPos[i];
	}

	if (num1 + num2 != end - start) {
		diff = num1 + num2 - end + start;
		copynum(engine->yomiLen - end, &engine->yomi[end], &engine->yomi[end + diff]);
		copynum(engine->yomiLen - end, &engine->yomiAttr[end], &engine->yomiAttr[end + diff]);
		copynum(engine->yomiLen - end, &engine->yomiState[end], &engine->yomiState[end + diff]);
		copynum((engine->yomiLen - end + 1) * 2, &engine->romajiPos[end], &engine->romajiPos[end + diff]);
		kugiriYomiEnd += diff;
		engine->yomiLen += diff;
	}
	if (num1) {
		copynum(num1, yomi1, &engine->yomi[start]);
		copynum(num1, attr1, &engine->yomiAttr[start]);
		copynum(num1, state1, &engine->yomiState[start]);
		romajiTop1 = engine->romajiPos[start];
		for (i = 0; i <= num1; i++) {
			if (pos1[i] == ROMAKANAPOS_NONE)
				engine->romajiPos[start + i] = -1;
			else
				engine->romajiPos[start + i] = pos1[i] + romajiTop1;
		}
		start += num1;
	}
	if (num2) {
		copynum(num2, yomi2, &engine->yomi[start]);
		copynum(num2, attr2, &engine->yomiAttr[start]);
		copynum(num2, state2, &engine->yomiState[start]);
		for (i = 0; i <= num2; i++) {
			if (pos2[i] == ROMAKANAPOS_NONE)
				engine->romajiPos[start + i] = -1;
			else
				engine->romajiPos[start + i] = pos2[i] + romajiTop2;
		}
	}
	if (yomi1)
		delete[] yomi1;
	if (yomi2)
		delete[] yomi2;
	return start;
}

/* The last letter of the character before pos goes with the characters after it. */
unsigned short CManager::RmAdjustLeft(unsigned short pos)
{
	unsigned long i;
	unsigned char *yomi1 = 0;
	unsigned char *attr1 = 0;
	unsigned char *state1 = 0;
	unsigned char *pos1 = 0;
	unsigned char *srcAttr = 0;
	unsigned char *srcState = 0;
	unsigned char *yomi2 = 0;
	unsigned char *attr2 = 0;
	unsigned char *state2 = 0;
	unsigned char *pos2 = 0;
	unsigned short num1 = 0;
	unsigned short num2 = 0;
	unsigned short len = 0;
	unsigned short used = 0;
	unsigned short start;
	unsigned short end = pos; /* redundant as written; the same for len */
	unsigned short romajiTop2;
	unsigned short newPos;
	short diff;

	if (!pos)
		return pos;
	start = pos - 1;
	while (IS_NO_ROMAJI(start))
		start--;

	if (engine->romajiPos[pos] - engine->romajiPos[pos - 1] != 1) {
		i = engine->romajiPos[start];
		len = engine->romajiPos[pos] - i - 1;
		yomi1 = new unsigned char[len * (ADJUST_ROOM * 6)];
		if (!yomi1)
			return pos;
		attr1 = yomi1 + len * ADJUST_ROOM;
		state1 = yomi1 + len * (ADJUST_ROOM * 2);
		pos1 = yomi1 + len * (ADJUST_ROOM * 3);
		srcAttr = yomi1 + len * (ADJUST_ROOM * 4);
		srcState = yomi1 + len * (ADJUST_ROOM * 5);
		mstring(srcAttr, len, engine->yomiAttr[start]);
		mstring(srcState, len, engine->yomiState[start]);
		engine->RomaKanaEx(&engine->romaji[i], srcAttr, srcState, len, yomi1, attr1, state1, (short *)&num1,
		    (short *)&used, engine->newRomajiPos, 0);
		if (used < len) {
			while (used < len) {
				yomi1[num1] = engine->romaji[used + i];
				attr1[num1] = srcAttr[used];
				state1[num1] = srcState[used];
				engine->newRomajiPos[num1 + 1] = used + 1;
				used++;
				num1++;
			}
		}
		for (i = 0; i <= num1; i++)
			pos1[i] = engine->newRomajiPos[i];
	}

	/* The letters after it that are not kana yet, and one character more. */
	for (end = pos; end < engine->yomiLen; end++) {
		if (!IsNoConvert(end))
			break;
		if (engine->yomiAttr[end - 1] != engine->yomiAttr[end])
			break;
		if (engine->yomiState[end - 1] != engine->yomiState[end])
			break;
	}
	if (end < engine->yomiLen) {
		end++;
		while (end < engine->yomiLen && IS_NO_ROMAJI(end))
			end++;
	}
	romajiTop2 = engine->romajiPos[pos] - 1;
	len = engine->romajiPos[end] - romajiTop2;
	yomi2 = new unsigned char[len * (ADJUST_ROOM * 6)];
	if (!yomi2) {
		if (yomi1)
			delete[] yomi1;
		return pos;
	}
	attr2 = yomi2 + len * ADJUST_ROOM;
	state2 = yomi2 + len * (ADJUST_ROOM * 2);
	pos2 = yomi2 + len * (ADJUST_ROOM * 3);
	srcAttr = yomi2 + len * (ADJUST_ROOM * 4);
	srcState = yomi2 + len * (ADJUST_ROOM * 5);
	copynum(len, &engine->yomiAttr[pos - 1], srcAttr);
	copynum(len, &engine->yomiState[pos - 1], srcState);
	engine->RomaKanaEx(&engine->romaji[romajiTop2], srcAttr, srcState, len | ROMKAN_END, yomi2, attr2, state2,
	    (short *)&num2, (short *)&used, engine->newRomajiPos, 0);
	if (used < len) {
		while (used < len) {
			yomi2[num2] = engine->romaji[romajiTop2 + used];
			attr2[num2] = srcAttr[used];
			state2[num2] = srcState[used];
			engine->newRomajiPos[num2 + 1] = used + 1;
			used++;
			num2++;
		}
	}
	for (i = 0; i <= num2; i++)
		pos2[i] = engine->newRomajiPos[i];
	/* The letter is a character alone: the others stay as they are. */
	if (pos2[1] == 1) {
		num2 = 1;
		end = pos;
	}

	if (num1 + num2 != end - start) {
		diff = num1 + num2 - end + start;
		copynum(engine->yomiLen - end, &engine->yomi[end], &engine->yomi[end + diff]);
		copynum(engine->yomiLen - end, &engine->yomiAttr[end], &engine->yomiAttr[end + diff]);
		copynum(engine->yomiLen - end, &engine->yomiState[end], &engine->yomiState[end + diff]);
		copynum((engine->yomiLen - end + 1) * 2, &engine->romajiPos[end], &engine->romajiPos[end + diff]);
		kugiriYomiEnd += diff;
		engine->yomiLen += diff;
	}
	newPos = start + num1;
	if (num1) {
		copynum(num1, yomi1, &engine->yomi[start]);
		copynum(num1, attr1, &engine->yomiAttr[start]);
		copynum(num1, state1, &engine->yomiState[start]);
		for (i = 0; i <= num1; i++) {
			if (pos1[i] == ROMAKANAPOS_NONE)
				engine->romajiPos[start + i] = -1;
			else
				engine->romajiPos[start + i] = pos1[i] + engine->romajiPos[start];
		}
		start += num1;
	}
	if (num2) {
		copynum(num2, yomi2, &engine->yomi[start]);
		copynum(num2, attr2, &engine->yomiAttr[start]);
		copynum(num2, state2, &engine->yomiState[start]);
		for (i = 0; i <= num2; i++) {
			if (pos2[i] == ROMAKANAPOS_NONE)
				engine->romajiPos[start + i] = -1;
			else
				engine->romajiPos[start + i] = pos2[i] + romajiTop2;
		}
	}
	if (yomi1)
		delete[] yomi1;
	if (yomi2)
		delete[] yomi2;
	return newPos;
}

int CManager::IsAlphabet(unsigned char c)
{
	if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
		return 1;
	return 0;
}

/* Deletes the last letter: a kana gives back the others, that can become another one. Nothing calls it. */
void CManager::RomaStepBSProc()
{
	if (inputState == INPUT_READING && cursor == engine->yomiLen && inputCursor == inputLen) {
		if (inputLen) {
			inputLen--;
			inputCursor--;
			inputBuf[inputCursor] = 0;
		} else if (engine->yomiLen) {
			unsigned short num = engine->romajiPos[engine->yomiLen];

			num -= engine->romajiPos[OnShort(engine->yomiLen)];
			if (num == 1) {
				engine->romajiLen--;
				engine->yomiLen--;
				cursor--;
			} else {
				engine->romajiLen -= num;
				inputCursor = inputLen = num - 1;
				cursor = engine->yomiLen = OnShort(engine->yomiLen);
				copynum(num - 1, &engine->romaji[engine->romajiLen], inputBuf);
			}
			engine->yomi[engine->yomiLen] = 0;
			engine->romaji[engine->romajiLen] = 0;
		}
		if (!inputLen && engine->yomiLen) {
			/* The letters at the end of the reading are typed again too. */
			while (engine->yomiLen - inputLen > 0) {
				if (!IsAlphabet(engine->yomi[engine->yomiLen - 1 - inputLen]))
					break;
				inputLen++;
			}
			copynum(inputLen, &engine->yomi[engine->yomiLen - inputLen], inputBuf);
			inputCursor = inputLen;
			engine->romajiLen -= inputLen;
			engine->yomiLen -= inputLen;
			cursor = engine->yomiLen;
			inputBuf[inputCursor] = 0;
			engine->yomi[engine->yomiLen] = 0;
			engine->romaji[engine->romajiLen] = 0;
		}
		if (!inputLen && !engine->yomiLen)
			inputState = INPUT_NONE;
		SysDisp();
	} else {
		BsProc();
	}
}
