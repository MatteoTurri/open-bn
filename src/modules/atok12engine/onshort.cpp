/*
 * CManager: the reading that is being typed, with its letters (romaji), its attributes and the position of the letters
 * of each character. The letters that are not kana yet are in inputBuf, at the cursor.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cattbl.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "gakpar.h"
#include "mstrlen.h"
#include "syscolor.h"

#define KOHO_LEN_MAX 100

/* RevertOverCheck(): what was taken away. No caller looks at it. */
#define REVERTOVER_NONE 0
#define REVERTOVER_KUGIRI 1 /* the written form of the phrases after the one that is changed, */
#define REVERTOVER_YOMI 2   /* and the end of the reading */

/* The first character before pos that has letters of its own. */
short CManager::OnShort(short pos)
{
	register short i = pos;

	if (i > 0) {
		for (i--; i > 0; i--) {
			if (engine->romajiPos[i] != -1)
				break;
		}
	}
	return i;
}

/* The first one after pos, or the end of the reading. */
short CManager::OnLong(short pos)
{
	register short i = pos;

	if (i < engine->yomiLen) {
		for (i++; i < engine->yomiLen; i++) {
			if (engine->romajiPos[i] != -1)
				break;
		}
	} else {
		i = engine->yomiLen;
	}
	return i;
}

short CManager::Hpcal(short no)
{
	return engine->jikoho[no].textPos;
}

/* After the decision of a part of the text. */
void CManager::TbrSet()
{
	if (engine->yomiLen == 0 && inputLen == 0) {
		VlInit();
		inputState = INPUT_NONE;
	}
	packKind = PACK_DECIDE_PART;
	kohoSort = KOHOSORT_NONE;
	reconvOn = 0;
	reconvOrgSize = 0;
	DeInitDecHisReplicaCall();
	if (engine->bunyaOn == 1)
		analysis->SetBunyaDataMain();
}

/* The letters that are not yet kana (amari = the rest) go into the reading, as they are if they cannot become kana. */
void CManager::AmriPut()
{
	unsigned short pos, rest, cur;

	if (inputAttr[0] & YOMI_ALPHA) {
		rest = inputLen - inputCursor;
		if (inputCursor) {
			pos = inputCursor;
			inputLen = inputCursor;
			YomiPut2();
			YomiAmri();
			/*
			 * NOTE: bug: should be IbufMov(): these letters get the attributes and states of the first
			 * ones
			 */
			if (rest)
				copynum(rest, &inputBuf[pos], inputBuf);
		}
		cur = cursor;
		if (rest) {
			inputLen = rest;
			YomiPut();
		}
		cursor = cur;
	} else if (inputLen) {
		cur = cursor;
		rest = inputCursor;
		YomiPut();
		cursor = cur + rest;
	}
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
}

void CManager::YomiPut()
{
	if (inputLen) {
		YomiPut2();
		YomiAmri();
	}
}

void CManager::YomiPut2()
{
	if (inputLen)
		RkbufIns(inputLen);
	if (inputLen) {
		register short len = inputLen;

		len |= ROMKAN_END;
		RkbufIns(len);
	}
}

/* What is left in inputBuf goes into the reading as letters. */
void CManager::YomiAmri()
{
	register short top;
	register short i;

	if (inputLen) {
		if (engine->yomiStart + engine->yomiLen + inputLen > READING_MAX
		    || engine->romajiStart + engine->romajiLen + inputLen > ROMAJI_MAX) {
			inputCursor = 0; /* redundant as written */
			inputLen = 0;
			goto end;
		}
		top = engine->romajiPos[cursor];
		copynum(engine->romajiLen - top, &engine->romaji[top], &engine->romaji[top + inputLen]);
		copynum(inputLen, inputBuf, &engine->romaji[top]);
		engine->romajiLen += inputLen;
		KanaMov(cursor + inputLen, cursor, engine->yomiLen - cursor);
		for (i = engine->yomiLen; i >= cursor; i--) {
			engine->romajiPos[i + inputLen] = engine->romajiPos[i];
			if (engine->romajiPos[i + inputLen] != -1)
				engine->romajiPos[i + inputLen] += inputLen;
		}
		copynum(inputLen, inputBuf, &engine->yomi[cursor]);
		for (i = 0; i < inputLen; i++) {
			engine->yomiAttr[cursor + i] = inputAttr[i];
			engine->yomiState[cursor + i] = inputState2[i];
			engine->romajiPos[cursor + i] = i + engine->romajiPos[cursor];
		}
		engine->yomiLen += inputLen;
	}
end:
	cursor += inputLen;
	inputCursor = 0;
	inputLen = 0;
}

/* Inserts len bytes in dispText at dispInputTop, before `rest` bytes that are there. */
void CManager::SetDspBuf(short fixed, short len, short rest, unsigned char *text)
{
	dispInputEnd += len;
	dispEnd += len;
	copynum(rest, &dispText[dispInputTop], &dispText[dispInputEnd]);
	copynum(rest, &dispAttr[dispInputTop], &dispAttr[dispInputEnd]);
	copynum(len, text, &dispText[dispInputTop]);
	mstring(&dispAttr[dispInputTop], len, !fixed ? InputHenCol : KoteiCol);
}

/* Moves len characters of the reading from src to dst. */
void CManager::KanaMov(short dst, short src, short len)
{
	copynum(len, &engine->yomi[src], &engine->yomi[dst]);
	copynum(len, &engine->yomiAttr[src], &engine->yomiAttr[dst]);
	copynum(len, &engine->yomiState[src], &engine->yomiState[dst]);
}

/* The same for inputBuf. */
void CManager::IbufMov(short dst, short src, short len)
{
	copynum(len, &inputBuf[src], &inputBuf[dst]);
	copynum(len, &inputAttr[src], &inputAttr[dst]);
	copynum(len, &inputState2[src], &inputState2[dst]);
}

void CManager::ClearWordInfoCmntLen(short start, short end)
{
	register short i;

	for (i = start; i < end; i++) {
		cmntManager->clearWordCmntStr(i);
		cmntManager->clearKouseiCmntStr(i);
	}
}

/* The characters that the comments of these phrases take in the text. */
short CManager::GetWordInfoCmntLen(short start, short end)
{
	register short i;
	register short size = 0;
	register short len;

	for (i = start; i < end; i++) {
		len = cmntManager->getCmntStrLen(i);
		if (len) {
			if (cmntGuideOn == 1)
				size += cmntIndexLen;
			else
				size += len + cmntOpenLen + cmntCloseLen;
		}
	}
	return size;
}

/* Deletes the characters from `start` to the one before `end`, with all those that share their letters. */
int CManager::KanaStrDelete(short start, short end)
{
	short romajiStart, romajiEnd, romajiNum, num;
	int i;

	if (end > engine->yomiLen)
		end = engine->yomiLen;
	if (start > end)
		return 0;
	if (engine->romajiPos[start] == -1)
		start = OnShort(start);
	if (engine->romajiPos[end] == -1)
		end = OnLong(end);
	if (start == end)
		return 0;
	if (end == engine->yomiLen) {
		engine->yomiLen = start;
		engine->romajiLen = engine->romajiPos[start];
	} else {
		romajiStart = engine->romajiPos[start];
		romajiEnd = engine->romajiPos[end];
		romajiNum = romajiEnd - romajiStart;
		num = end - start;
		KanaMov(start, end, engine->yomiLen - end);
		copynum(engine->romajiLen - romajiEnd, &engine->romaji[romajiEnd], &engine->romaji[romajiStart]);
		for (i = end; i <= engine->yomiLen; i++) {
			if (engine->romajiPos[i] == -1)
				engine->romajiPos[i - num] = -1;
			else
				engine->romajiPos[i - num] = engine->romajiPos[i] - romajiNum;
		}
		engine->yomiLen -= num;
		if (cursor > start)
			cursor -= num;
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
	}
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	return 1;
}

/*
 * Inserts a reading at the cursor. pos has the place of the letters of each character, or ROMAKANAPOS_NONE. Returns 0
 * if there is no room.
 */
int CManager::KanaStrInsert(short len, short romajiNum, unsigned char *yomi, unsigned char *attr, unsigned char *state,
    unsigned char *romaji, unsigned char *pos)
{
	short top;
	int i;

	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	if (engine->yomiStart + engine->yomiLen + len > READING_MAX
	    || engine->romajiStart + engine->romajiLen + romajiNum > ROMAJI_MAX)
		return 0;
	top = engine->romajiPos[cursor];
	if (cursor < engine->yomiLen) {
		KanaMov(cursor + len, cursor, engine->yomiLen - cursor);
		copynum(engine->romajiLen - top, &engine->romaji[top], &engine->romaji[top + romajiNum]);
	}
	copynum(len, yomi, &engine->yomi[cursor]);
	copynum(len, attr, &engine->yomiAttr[cursor]);
	copynum(len, state, &engine->yomiState[cursor]);
	copynum(romajiNum, romaji, &engine->romaji[top]);
	engine->romajiLen += romajiNum;
	if (engine->yomiLen > cursor) {
		for (i = engine->yomiLen; i >= cursor; i--) {
			if (engine->romajiPos[i] == -1)
				engine->romajiPos[len + i] = -1;
			else
				engine->romajiPos[len + i] = engine->romajiPos[i] + romajiNum;
		}
	}
	for (i = 0; i < len; i++) {
		if (pos[i] == ROMAKANAPOS_NONE)
			engine->romajiPos[cursor + i] = -1;
		else
			engine->romajiPos[cursor + i] = pos[i] + engine->romajiPos[cursor];
	}
	if (cursor + len >= engine->yomiLen + len)
		engine->romajiPos[cursor + i] = engine->romajiLen;
	engine->yomiLen += len;
	cursor += len;
	return 1;
}

/*
 * Cuts the text to what can be shown when it goes back to its reading: all of it (INPUT_READING), or a phrase
 * (INPUT_KUGIRI), where the phrases after it lose their written form first.
 */
int CManager::RevertOverCheck(short state)
{
	short result = REVERTOVER_NONE;
	short len = -1;
	short cmntSize = GetWordInfoCmntLen(0, engine->bunsetuStart) * 2;
	short size = engine->hyokiStart + cmntSize;

	if (state == INPUT_READING) {
		len = InHychk_w(0, engine->yomiLen, dispSizeMax - size);
		if (len) {
			cursor = engine->yomiLen = len;
			engine->romajiLen = engine->romajiPos[engine->yomiLen];
			result = REVERTOVER_YOMI;
		}
	} else if (state == INPUT_KUGIRI) {
		size += engine->hyokiSize;
		if (dispSizeMax > size)
			len = InHychk_w(0, kugiriYomiEnd, dispSizeMax - size);
		if (len) {
			size -= engine->hyokiSize;
			engine->hyokiSize = engine->bunsetuNum = 0;
			kugiriYomiEnd = engine->yomiLen;
			engine->romajiLen = engine->romajiPos[engine->yomiLen];
			result = REVERTOVER_KUGIRI;
			len = InHychk_w(0, kugiriYomiEnd, dispSizeMax - size);
			if (len) {
				cursor = engine->yomiLen = kugiriYomiEnd = len;
				engine->romajiLen = engine->romajiPos[engine->yomiLen];
				result = REVERTOVER_YOMI;
			}
		}
	}
	return result;
}

void CManager::VlInit()
{
	ClearEditVals();
	kohoSort = KOHOSORT_NONE;
	reconvOn = 0;
	reconvOrgSize = 0;
	DeInitDecHisReplicaCall();
}

void CManager::ClearEditVals()
{
	SetKnblst(0);
	SetKnyest(0);
	engine->bunsetuNum = engine->hyokiSize = 0;
	sepaNextReq = 0;
	kohoNum = kohoCur = kohoTop = kohoEnd = 0;
	engine->romajiLen = engine->yomiLen = inputLen = cursor = inputCursor = gakuKugiri = orgYomiLen =
	    orgTangokanLen = orgWordLenMax = prevOrgTangokanLen = prevOrgWordLenMax = 0;
	BufPtrReset();
	fukugoOn = 0;
	fukugoPre = FUKUPRE_NONE;
	kugiriYomiEnd = 0;
	undoDecided = 0;
	engine->bunsetuStart = engine->hyokiStart = engine->yomiStart = 0;
	engine->romajiStart = 0;
	ClearGakuTbl(0);
	unk_F6E = 0;
	engine->catSet[0] = 0;
	engine->preKariEnable = 0;
	if (shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}

/* Forgets what is to be learnt of the phrases from `no` on, counted from the current one. */
void CManager::ClearGakuTbl(short no)
{
	register short i;

	for (i = engine->bunsetuStart + no; i < GAKU_BUNSETU_MAX; i++) {
		engine->gakuFlag[i] = 0;
		engine->gakuDicNo[i] = engine->systemDicNo;
		engine->gakuYomiLen[i] = 0;
		engine->gakuTangokanLen[i] = 0;
		engine->gakuWordLenMax[i] = 0;
	}
}

void CManager::BufPtrReset()
{
	engine->yomi = engine->yomiBuf;
	engine->yomiAttr = engine->yomiAttrBuf;
	engine->yomiState = engine->yomiStateBuf;
	engine->romaji = engine->romajiBuf;
	engine->romajiPos = engine->romajiPosBuf;
	engine->hyoki = (unsigned short *)engine->hyokiBuf;
	engine->curYomiPos = engine->yomiPos;
	engine->curHyokiPos = engine->hyokiPos;
	engine->curBunsetu = engine->bunsetu;
	engine->romajiPosBuf[0] = 0;
	engine->yomiPos[0] = 0;
	engine->hyokiPos[0] = 0;
	dispText[0] = 0;
	dispText[1] = 0;
}

/* A reading that does not come from the keys: its letters and its symbols stay as they are (sore nari). */
void CManager::SetSorenariKanaInfo(short len, unsigned char *src, unsigned char *yomi, unsigned char *attr,
    unsigned char *state)
{
	int i;
	short kind;

	for (i = 0; i < len; i++) {
		yomi[i] = src[i];
		attr[i] = engine->kanMode;
		kind = engine->GetYomiCharKindA(yomi[i]);
		if (kind & (KIND_ALPHA | KIND_SYMBOL))
			attr[i] |= YOMI_DIRECT;
		state[i] = YOMISTATE_LOCKED | YOMISTATE_NO_KEY | YOMISTATE_NO_ROMAJI;
	}
}

/* Candidate `no`; with fuzo, also the attached words (fuzokugo) after it. Returns its length. */
short CManager::GetKohoStringW(int fuzo, int no, unsigned short *dst)
{
	short len = 0;

	if (no < kohoNum) {
		len = engine->jikoho[no].hyokiSize / 2;
		if (len > KOHO_LEN_MAX)
			len = KOHO_LEN_MAX;
		copynum_w(len, (unsigned short *)&engine->jikohoText[engine->jikoho[no].textPos], dst);
		if (fuzo && engine->jikoho[no].fuzoLen) {
			len += engine->hkcvt_w(1, &engine->yomi[engine->curYomiPos[1] - engine->jikoho[no].fuzoLen],
			    engine->jikoho[no].fuzoLen, &dst[len]);
		}
	}
	dst[len] = 0;
	return len;
}

/*
 * Whether a category has chosen the word of the phrase, or that of a phrase beside it because of this one or of the one
 * beyond it. `no` counts from the beginning of the text.
 */
int CManager::IsCatEffectBunsetu(short no)
{
	int i;

	if (no >= engine->bunsetuNum + engine->bunsetuStart)
		return 0;
	if (engine->catSet[no])
		return 1;
	if (no > 0) {
		i = no - 1;
		if (engine->catSet[i] && (engine->catPos[i] & CATPOS_NEXT || engine->catPos[i] & CATPOS_NEXT2))
			return 1;
	}
	i = no + 1;
	if (i < engine->bunsetuNum + engine->bunsetuStart) {
		if (engine->catSet[i] && (engine->catPos[i] & CATPOS_PREV || engine->catPos[i] & CATPOS_PREV2))
			return 1;
	}
	return 0;
}

short CManager::GetKnblst()
{
	return engine->anlStart;
}

short CManager::GetKnyest()
{
	return engine->anlReadStart;
}

void CManager::SetKnblst(short pos)
{
	engine->anlStart = pos;
}

void CManager::SetKnyest(short pos)
{
	engine->anlReadStart = pos;
}

void CManager::SetPreKakuFlg(short flag)
{
	engine->decEnable = flag;
}

void CManager::SetbDocFeedAddMode(int on)
{
	docFeedOn = on;
}
