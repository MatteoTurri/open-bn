/*
 * CManager: the reading and the letters that it was typed with, when the user deletes or moves among them. A kana can
 * go back to its letters, that are in inputBuf then: with others they can give another kana.
 */

#include "consthin.h"
#include "cmanager.h"
#include "kana.h"
#include "mstrlen.h"

/* If the cursor is not after them, all the phrases are analysed again; but not with the automatic conversion. */
#define SIFT_YOMI_MIN 36

#define YOMI_WIDTH_KIND (YOMI_HIRAGANA | YOMI_KATAKANA | YOMI_ALPHA | YOMI_HAN)

/* KanaPosBack(): a kana comes from at most so many letters. It is a limit only for the search backwards. */
#define KANA_ROMAJI_MAX 4

/* The reading changes from pos on: take away the phrases after it, and those before that depend on them. */
void CManager::BstSift(short pos)
{
	register short together;

	if (engine->henkanMode != HENKANMODE_AUTO && cursor <= SIFT_YOMI_MIN)
		pos = 0;
	if (pos) {
		while (engine->bunsetuNum > 0) {
			if (pos >= engine->curYomiPos[engine->bunsetuNum])
				break;
			engine->bunsetuNum--;
		}
		if (engine->henkanMode == HENKANMODE_AUTO) {
			goto done;
		} else {
			if (engine->bunsetuNum > 0)
				engine->bunsetuNum--;
			if (engine->bunsetuNum > 0)
				engine->bunsetuNum--;
		}
		/* Back to a place where no category has chosen the last two words, or to the beginning. */
		together = 1;
		if (engine->bunsetuNum == 1) {
			/* Here the second one is the first of those that go away. */
			if (!engine->catSet[engine->bunsetuStart] && !engine->catSet[engine->bunsetuStart + 1])
				together = 0;
		} else {
			while (engine->bunsetuNum >= 2) {
				if (!engine->catSet[engine->bunsetuStart + engine->bunsetuNum - 1]
				    && !engine->catSet[engine->bunsetuStart + engine->bunsetuNum - 2]) {
					together = 0;
					break;
				}
				engine->bunsetuNum--;
			}
		}
		if (together)
			engine->bunsetuNum = 0;
	} else {
		engine->bunsetuNum = 0;
	}
done:
	if (engine->henkanMode == HENKANMODE_AUTO)
		PreKariSet();
	/*
	 * NOTE: bug: gakuKeep is for one XhenProc(), but nothing sets it back to 0: from then on what the user chose
	 * before the text went back to its reading is learnt with the phrases that take its place.
	 */
	if (!gakuKeep)
		ClearGakuTbl(engine->bunsetuNum);
	SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
	SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
	engine->hyokiSize = engine->curHyokiPos[engine->bunsetuNum];
	KakariReport(engine->bunsetuNum + engine->bunsetuStart);
	bstSiftReq = 0;
}

/* Deletes what is after the cursor: a letter of inputBuf, or a character of the reading with its letters. */
void CManager::RkbufDel()
{
	register short i;
	register short len;
	short romajiNum;
	short c;

	if (inputLen && inputCursor < inputLen) {
		IbufMov(inputCursor, inputCursor + 1, inputLen - inputCursor);
		inputLen--;
	} else if (cursor < engine->yomiLen) {
		len = OnLong(cursor) - cursor;
		if (cursor + len < engine->yomiLen) {
			romajiNum = engine->romajiPos[cursor + len] - engine->romajiPos[cursor];
			KanaMov(cursor, len + cursor, engine->yomiLen - cursor - len);
			copynum(engine->romajiLen - engine->romajiPos[cursor] - romajiNum,
			    engine->romaji + engine->romajiPos[cursor + len],
			    engine->romaji + engine->romajiPos[cursor]);
		} else {
			romajiNum = engine->romajiLen - engine->romajiPos[cursor];
		}
		for (i = cursor; i <= engine->yomiLen - len; i++) {
			if (i == cursor) {
				/* A voicing mark goes with the kana that is now before it. */
				c = engine->yomi[cursor];
				if (cursor && dakchk(c) && dakschk(engine->yomi[cursor - 1], c)) {
					engine->romajiPos[i] = -1;
					cursor--;
					continue;
				}
			}
			if (engine->romajiPos[i + len] == -1)
				engine->romajiPos[i] = -1;
			else
				engine->romajiPos[i] = engine->romajiPos[i + len] - romajiNum;
		}
		engine->yomiLen -= len;
		engine->romajiLen -= romajiNum;
	}
}

/*
 * Takes back in inputBuf the letters of the reading around the cursor, if another letter can change them. Returns 1 if
 * there are some.
 */
int CManager::IbufBack()
{
	short done;
	short inputPos;
	short letters;
	short i;
	short start; /* what goes back is the reading from here */
	short end;
	short num;
	short rest;
	short romajiTop;
	short romajiEnd;
	short romajiNum;
	short romajiRest;
	short prevCursor;
	short prevInputCursor;
	unsigned char attr;
	unsigned char c;
	unsigned char state;
	unsigned char kind;
	unsigned char mask = YOMI_WIDTH_KIND;
	register short top;
	register short pos;

	done = 0;
	if (engine->kanaInput == 1)
		goto end;
	if (!engine->yomiLen)
		goto end;
	if (inputCursor)
		goto end;
	start = KanaPosBack(0, cursor);
	if ((engine->yomiAttr[start] & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA) {
		if (start == engine->romajiPos[start] && cursor == engine->romajiPos[cursor]) {
			for (; start <= cursor; start++) {
				if (engine->yomi[start] != engine->romaji[start])
					goto back;
			}
			goto end;
		}
	} else if (start < engine->yomiLen) {
		if (engine->yomiAttr[start] & YOMI_ALPHA)
			goto back;
		for (; start <= cursor; start++) {
			c = engine->yomi[start];
			if (IS_ALPHA(c))
				goto back;
		}
		goto end;
	}
back:
	kind = attr = engine->yomiAttr[start];
	kind &= mask;
	if (attr & YOMI_DIRECT) {
		if (!grphMode)
			goto end;
	} else if (attr & YOMI_FIXED) {
		if (kind != koteMode)
			goto end;
	}
	prevCursor = cursor;
	prevInputCursor = inputCursor;
	inputCursor = engine->romajiPos[cursor] - engine->romajiPos[start];
	cursor = start;
	if (romajiBackMode && !(engine->yomiAttr[start] & YOMI_ALPHA))
		end = prevCursor;
	else
		end = KanaPosBack(1, cursor);
	num = end - start;
	rest = engine->yomiLen - end;
	romajiTop = engine->romajiPos[start];
	romajiEnd = engine->romajiPos[end];
	romajiNum = romajiEnd - romajiTop;
	romajiRest = engine->romajiLen - romajiEnd;
	if (end == start || inputLen + romajiNum > inputLenMax) {
		cursor = prevCursor;
		inputCursor = prevInputCursor;
		goto end;
	}
	done = 1;
	IbufMov(romajiNum, 0, inputLen);
	copynum(romajiNum, engine->romaji + romajiTop, inputBuf);
	pos = start;
	inputPos = 0;
	do {
		attr = engine->yomiAttr[pos];
		state = engine->yomiState[pos];
		top = engine->romajiPos[pos];
		pos = OnLong(pos);
		letters = engine->romajiPos[pos] - top;
		mstring(inputAttr + inputPos, letters, attr);
		mstring(inputState2 + inputPos, letters, state);
		inputPos += letters;
	} while (pos < end);
	KanaMov(start, end, rest);
	copynum(romajiRest, engine->romaji + romajiEnd, engine->romaji + romajiTop);
	for (i = 0; i <= rest; i++) {
		if (engine->romajiPos[start + i + num] == -1)
			engine->romajiPos[start + i] = -1;
		else
			engine->romajiPos[start + i] = engine->romajiPos[start + i + num] - romajiNum;
	}
	engine->romajiLen -= romajiNum;
	engine->yomiLen -= num;
	inputLen += romajiNum;
end:
	return done;
}

/* A letter that is left at the head of the reading makes a kana with what follows it. Returns 1 if there is one. */
int CManager::KanaRemake()
{
	short done = 0;
	unsigned char c;
	short prevCursor;

	if (engine->yomiLen && !inputLen
	    && !(engine->yomiAttr[0] & (YOMI_DIGIT | YOMI_TENKEY | YOMI_FIXED | YOMI_ALPHA))
	    && engine->kanaInput != 1) {
		c = engine->yomi[0];
		if (IS_ALPHA(c)) {
			prevCursor = cursor;
			cursor = 1;
			IbufBack();
			YomiPut();
			if (c != engine->yomi[0]) {
				engine->hyokiSize = engine->bunsetuNum = 0;
				done = 1;
			} else {
				cursor = prevCursor;
			}
		}
	}
	return done;
}

/*
 * Returns where the characters of the reading that can go back to their letters begin, before pos, or end after it
 * (`forward`). It is pos itself if there is no letter among them.
 */
short CManager::KanaPosBack(short forward, short pos)
{
	short org;
	unsigned char c;
	unsigned char attr;
	unsigned char kind;
	unsigned char mask = YOMI_WIDTH_KIND | YOMI_FIXED | YOMI_DIRECT;
	register short last = org = pos; /* last: redundant as written */
	register short found = 0;

	if (!forward)
		pos = OnShort(pos);
	else if (pos >= engine->yomiLen)
		goto end;
	if (koteMode)
		kind = koteMode | YOMI_FIXED;
	else
		kind = engine->kanMode;
	kind &= mask;
	for (;;) {
		c = engine->yomi[pos];
		attr = engine->yomiAttr[pos] & mask;
		if ((attr & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA)
			break;
		if (attr & YOMI_DIRECT)
			break;
		if (kind != attr)
			break;
		if (attr & YOMI_ALPHA) {
			found = 1;
			goto next;
		}
		if (romajiBackMode) {
			if (org - pos < KANA_ROMAJI_MAX && IS_ALPHA(c)) {
				found = 1;
				goto next;
			}
		} else {
			if (c >= ' ' && c < 0x7F) {
				if (!found && IS_ALPHA(c))
					found = 1;
				goto next;
			}
			if (c == '-') /* redundant as written */
				goto next;
		}
		break;
next:
		last = pos;
		kind = attr; /* redundant as written */
		if (forward) {
			pos = OnLong(pos);
			if (pos >= engine->yomiLen)
				break;
		} else {
			if (pos <= 0)
				break;
			pos = OnShort(pos);
		}
		continue;
	}
end:
	if (found) {
		if (forward)
			return pos;
		return last;
	}
	return org;
}
