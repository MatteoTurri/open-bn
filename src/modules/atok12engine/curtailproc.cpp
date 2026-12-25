/*
 * CManager: the cursor in the reading, and the keys that delete a character. The letters that are not kana yet
 * (inputBuf) are where the cursor is, and it can be among them: inputCursor. OutHeadProc() and OutTailProc() decide a
 * phrase with KakuteiBun(), without the learning, and the client gets only its first or its last character.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "gakpar.h"

void CManager::CurTailProc()
{
	BstSift(0);
	YomiPut();
	cursor = engine->yomiLen;
	IbufBack();
	SysDisp();
}

void CManager::CurHeadProc()
{
	BstSift(0);
	YomiPut();
	if (engine->kanMode & YOMI_ALPHA) {
		cursor = 1;
		IbufBack();
	}
	inputCursor = cursor = 0;
	SysDisp();
}

/* Back to the reading, with the cursor where there may be a mistake. */
void CManager::CurErrYomiProc()
{
	dispOff = 1;
	if (inputState == INPUT_KUGIRI)
		ToJyflg1_2(0);
	YomiPut();
	engine->anlYomiEnd = cursor = engine->yomiLen;
	engine->recMode = RECMODE_JUMP;
	analysis->SepRecover();
	ToJyflg1_2(0);
	BstSift(0);
	if (inputLen && engine->jumpPos < cursor)
		YomiPut();
	cursor = engine->jumpPos;
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	dispOff = 0;
	SysDisp();
}

/* Decides the first phrase, or the reading, but the client gets only its first character. */
void CManager::OutHeadProc()
{
	short gakuMode;

	if (!engine->bunsetuStart && inputState != INPUT_KUGIRI) {
		decidePart = DECIDEPART_HEAD;
		gakuMode = getDicGakuMode(engine->activeDicNo);
		setDicGakuMode(engine->activeDicNo, 0);
		KakuteiBun(1);
		fukugoOn = 0;
		fukugoPre = FUKUPRE_NONE;
		gakuKugiri = 0;
		setDicGakuMode(engine->activeDicNo, gakuMode);
	}
}

/* The same for the last character. */
void CManager::OutTailProc()
{
	short gakuMode;

	if (!engine->bunsetuStart && inputState != INPUT_KUGIRI) {
		decidePart = DECIDEPART_TAIL;
		gakuMode = getDicGakuMode(engine->activeDicNo);
		setDicGakuMode(engine->activeDicNo, 0);
		KakuteiBun(1);
		fukugoOn = 0;
		fukugoPre = FUKUPRE_NONE;
		gakuKugiri = 0;
		setDicGakuMode(engine->activeDicNo, gakuMode);
	}
}

/* Takes the conversion away and goes back to the reading: of all the text (1), or from the current phrase on (0). */
void CManager::ToJyflg1_2(short all)
{
	/* A text of the history that has no reading. */
	if (decHisOn && resultKind == RESULT_REVERSE_UNDO && engine->curYomiPos[1] == 1 && engine->yomi[0] == ' ') {
		VlInit();
		inputState = INPUT_NONE;
		SysDisp();
	} else {
		if (all == 1 && engine->bunsetuStart) {
			BrsiftMove(0);
			engine->bunsetuStart = 0;
		}
		RevertOverCheck(INPUT_READING);
		IbufBack();
		bstSiftReq = 1;
		if (inputState == INPUT_CONVERTED && engine->henkanMode != HENKANMODE_AUTO && kohoCur == 0)
			cursor = engine->yomiLen;
		else if (inputState != INPUT_READING || engine->henkanMode == HENKANMODE_AUTO)
			BstSift(0);
		kohoCur = 0;
		kohoNum = 0;
		inputState = INPUT_READING;
		SysDisp();
	}
}

void CManager::CurRight()
{
	int split = 0; /* the cursor goes after the first letter of a kana */
	unsigned char attr;
	short next;
	short prev;

	bstSiftReq = 1;
	if (inputCursor < inputLen) {
		inputCursor++;
		if (inputCursor == inputLen && !engine->kanaInput && engine->yomiAttr[cursor] == engine->kanMode
		    && engine->yomiAttr[cursor] & YOMI_ALPHA && !koteMode && cursor != engine->yomiLen) {
			YomiPut2();
			AmriPut();
			cursor = OnLong(next = cursor);
			IbufBack();
			cursor = next;
			inputCursor = 0;
		}
	} else if (engine->yomiLen > cursor) {
		YomiPut2();
		AmriPut();
		cursor = OnLong(prev = cursor);
		attr = engine->yomiAttr[cursor];
		if ((!engine->kanaInput && attr == engine->kanMode && engine->yomiAttr[cursor] & YOMI_ALPHA
		        && !koteMode)
		    || cursor == engine->yomiLen) {
			cursor = OnLong(next = cursor);
			if (next != cursor) {
				if (attr == engine->yomiAttr[prev])
					split = 1;
				IbufBack();
				if (split) {
					cursor = prev;
					inputCursor = 1;
				} else {
					cursor = next;
					inputCursor = 0;
				}
			}
		}
	}
	if (engine->yomiLen == cursor)
		IbufBack();
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	SysDisp();
}

void CManager::CurLeft()
{
	unsigned char attr;
	register short start;

	if (engine->henkanMode == HENKANMODE_AUTO)
		BstSift(0);
	bstSiftReq = 1;
	if (!inputCursor && !cursor) {
		if (engine->bunsetuStart) {
			AmriPut();
			BstDumyMake();
			start = engine->yomiStart;
			BrsiftMove(0);
			engine->bunsetuStart = 0;
			cursor = start;
			inputState = INPUT_READING;
			ToJyflg1_2(1);
			return;
		} else {
			return;
		}
	}
	if (inputLen && inputCursor) {
		attr = inputAttr[0];
	} else {
		attr = *(engine->yomiAttr + OnShort(cursor));
	}
	if ((inputLen && koteMode) || attr != engine->kanMode)
		AmriPut();
	if (inputCursor > 0 && inputLen) {
		inputCursor--;
		goto disp;
	}
	if (cursor > 0) {
		AmriPut();
		if (!engine->kanaInput && attr == engine->kanMode && !koteMode && attr & YOMI_ALPHA && IbufBack()) {
			inputCursor--;
			goto disp;
		}
		cursor = OnShort(cursor);
	}
disp:
	SysDisp();
}

/* Makes one phrase of all the reading, for BrsiftMove(). */
void CManager::BstDumyMake()
{
	engine->bunsetuNum = 1;
	engine->curYomiPos[1] = engine->yomiLen;
	engine->curHyokiPos[1] = engine->yomiLen;
}

/* Deletes the character before the cursor. */
void CManager::BsProc()
{
	register short start = cursor;
	register short prevInputCursor;

	if (bstSiftReq)
		BstSift(cursor);
	if (cursor)
		bstSiftReq = 1;
	if (engine->yomiAttr[OnShort(cursor)] & YOMI_ALPHA || cursor != engine->yomiLen)
		IbufBack();
	if (inputLen && inputCursor) {
		inputCursor--;
		RkbufDel();
		if (inputLen && !(inputAttr[inputCursor] & YOMI_ALPHA) && inputLen != inputCursor) {
			AmriPut();
			if (engine->romajiPos[cursor] == -1)
				cursor = OnShort(cursor);
		}
	} else if (cursor) {
		prevInputCursor = inputCursor;
		inputCursor = inputLen;
		cursor = OnShort(cursor);
		RkbufDel();
		inputCursor = prevInputCursor;
	}
	if (cursor) {
		bstSiftReq = 1;
		if (engine->henkanMode == HENKANMODE_AUTO) {
			if (cursor >= GetKnblst())
				BstSift(cursor);
			else
				BstSift(0);
		}
	}
	if (!inputLen && cursor == engine->yomiLen) {
		if (shiftEijiOn && !(engine->yomiAttr[OnShort(cursor)] & YOMI_FIXED)) {
			if (koteMode)
				koteixcProc(0);
			shiftEijiOn = 0;
			shiftEijiNum = 0;
		}
		IbufBack();
	}
	if (start != cursor || engine->henkanMode == HENKANMODE_AUTO)
		BstSift(cursor);
	if (engine->henkanMode == HENKANMODE_AUTO && !engine->bunsetuNum) {
		inputState = INPUT_READING;
		kohoCur = 0;
		kohoNum = 0;
	}
	if (!engine->yomiLen && !inputLen) {
		if (engine->bunsetuStart) {
			ToJyflg1_2(1);
		} else {
			inputState = INPUT_NONE;
			VlInit();
		}
	}
	SysDisp();
}

/* The key that deletes: a character of the reading, or the first one of a converted text if its phrase is current. */
void CManager::DelProc()
{
	if (inputState == INPUT_READING) {
		CharDelProc();
	} else if (inputState == INPUT_KUGIRI) {
		/* nothing */
	} else {
		DestructionOneProc();
	}
	if (inputState == INPUT_NONE && shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}

/* Deletes the character after the cursor. */
void CManager::CharDelProc()
{
	if (cursor == engine->yomiLen && inputCursor == inputLen)
		return;
	if (bstSiftReq)
		BstSift(cursor);
	IbufBack();
	RkbufDel();
	if (inputLen && !(engine->yomiAttr[cursor] & YOMI_ALPHA) && inputLen != inputCursor) {
		AmriPut();
		if (engine->romajiPos[cursor] == -1)
			cursor = OnShort(cursor);
	}
	if (!inputLen && cursor == engine->yomiLen) {
		if (shiftEijiOn && !(engine->yomiAttr[OnShort(cursor)] & YOMI_FIXED)) {
			if (koteMode)
				koteixcProc(0);
			shiftEijiOn = 0;
			shiftEijiNum = 0;
		}
		IbufBack();
	}
	if (!engine->yomiLen && !inputLen) {
		if (engine->bunsetuStart)
			ToJyflg1_2(1);
		else
			inputState = INPUT_NONE;
	}
	SysDisp();
}
