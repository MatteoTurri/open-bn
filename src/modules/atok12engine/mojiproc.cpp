/*
 * CManager: a character that is typed, and the conversion of the reading.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "kana.h"
#include "mgrdata.h"
#include "mstrlen.h"

/* InpMaxChk(): the characters of a reading in half width, or its letters if these are shown */
#define INPUT_HAN_MAX 100

/* With the automatic conversion, the phrases that wait before the first one is decided. */
#define AUTO_BUNSETU_MAX 8

/* The kana that a mark can voice: ka to to, ha to ho. */
#define TAKES_DAKUTEN(c) (((c) >= KANA_KA && (c) < KANA_NA) || ((c) >= KANA_HA && (c) < KANA_MA))

/* The key gives a character: it goes into inputBuf, and from there into the reading. */
void CManager::MojiProc()
{
	short pos;
	unsigned char attr, state;
	short typed = 0;
	short henkanOn;
	unsigned short henkanKinds;

	if (engine->yomiLen || inputLen)
		typed = 1;
	if (inputState != INPUT_NONE && inputState != INPUT_READING
	    && (engine->henkanMode != HENKANMODE_AUTO || resultKind == RESULT_COMPLEMENT
	        || resultKind == RESULT_REVERSE_UNDO)) {
		ZenkakuteiProc();
		SysDisp();
		keyAgainReq = 1;
		inputState = INPUT_NONE;
		return;
	}
	if (inputState == INPUT_KUGIRI || InpMaxChk()) {
		Bell();
		return;
	}
	pos = cursor;
	dispAppend = 1;
	if (romanShiftEijiOn && SetRomanShiftEijiMode())
		dispAppend = 0;
	if (!koteMode)
		attr = engine->kanMode;
	else
		attr = koteMode | YOMI_FIXED;
	state = 0;
	if (keyChar & KEYCODE_CAPS)
		state |= YOMISTATE_CAPS;
	if (keyChar & KEYCODE_SHIFT)
		state |= YOMISTATE_SHIFT;
	if (keyUnicode) {
		state |= YOMISTATE_LOCKED | YOMISTATE_NO_KEY | YOMISTATE_NO_ROMAJI;
		dispAppend = 0;
	}
	if (!inputLen && cursor != engine->yomiLen && cursor && engine->yomiAttr[cursor - 1] == attr && IbufBack())
		dispAppend = 0;
	if (inputCursor < inputLen)
		IbufMov(inputCursor + 1, inputCursor, inputLen - inputCursor);
	if (keyDirect) {
		attr |= YOMI_DIRECT;
		state |= YOMISTATE_NO_KEY | YOMISTATE_NO_ROMAJI;
	}
	if ((unsigned char)key == '\\' && keyTenKey) {
		state |= YOMISTATE_YEN2;
		keyTenKey = 0;
	}
	if (keyTenKey) {
		if (tenKeyInputOn) {
			if (inputLen) {
				AmriPut();
				dispAppend = 0;
			}
			attr |= YOMI_TENKEY | YOMI_FIXED | YOMI_HAN;
		} else {
			attr |= YOMI_TENKEY;
		}
		state |= YOMISTATE_NO_KEY | YOMISTATE_TENKEY;
	}
	inputBuf[inputCursor] = key;
	inputAttr[inputCursor] = attr;
	inputState2[inputCursor] = state;
	inputCursor++;
	inputLen++;
	if (attr & YOMI_ALPHA && inputCursor != inputLen)
		dispAppend = 0;
	else
		RkbufIns(inputLen);
	/* No kana is spelt with so many letters. */
	if (inputLen >= 4 && inputLen < 8 && !(inputAttr[0] & YOMI_ALPHA))
		Bell();
	SysDisp();
	if (engine->yomiLen && !engine->bunsetuStart && koteMode && engine->yomiAttr[0] & YOMI_FIXED
	    && CheckAttrKind(engine->yomiAttr[0], koteiResultKinds)) {
		TrInput();
	} else {
		if (bstSiftReq)
			BstSift(pos);
		if (!inputLen && cursor == engine->yomiLen && typed) {
			henkanOn = kutoutenHenkanOn;
			henkanKinds = kutoutenHenkanKinds;
			if (engine->henkanMode == HENKANMODE_AUTO) {
				kutoutenHenkanOn = 1;
				kutoutenHenkanKinds = KUTOHENKAN_ALL;
			}
			if (kutoutenHenkanOn && !koteMode && IsHenChar(key, spkgtbl))
				AutoChar();
			else
				PreSub();
			kutoutenHenkanKinds = henkanKinds;
			kutoutenHenkanOn = henkanOn;
		}
	}
}

/* Whether there is no place for another character. */
int CManager::InpMaxChk()
{
	register short full = 1;

	if (engine->yomiStart + engine->yomiLen + inputLen >= READING_MAX
	    || engine->romajiStart + engine->romajiLen + inputLen >= ROMAJI_MAX)
		goto end;
	if (dispSize > inputDispMax)
		goto end;
	if (engine->kanMode & YOMI_HAN) {
		if (engine->kanMode & YOMI_ALPHA) {
			if (engine->romajiStart + engine->romajiLen + inputLen >= INPUT_HAN_MAX)
				goto end;
		} else if (engine->yomiStart + engine->yomiLen + inputLen >= INPUT_HAN_MAX) {
			goto end;
		}
	}
	if (inputLen >= inputLenMax)
		goto end;
	full = 0;
end:
	return full;
}

/* A sign of punctuation begins the conversion. */
void CManager::AutoChar()
{
	short num;

	dispAppend = 0;
	dispFlags &= ~DISPFLAG_CURSOR_TAIL;
	num = engine->bunsetuNum;
	LoopStc();
	if (engine->henkanMode == HENKANMODE_AUTO && autoDecideOn && num
	    && engine->bunsetuNum + engine->bunsetuStart > AUTO_BUNSETU_MAX) {
		BlsiftKaku(engine->bunsetuStart + 1);
		SetJy();
		if (inputState == INPUT_KOHO)
			inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
	} else if (inputState != INPUT_ATOHEN_KANA && inputState != INPUT_ATOHEN_ALPHA
	    && inputState != INPUT_ATOHEN_HAN) {
		SetJy();
	}
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	SysDisp();
}

/* Converts what is there while the user types. */
void CManager::PreSub()
{
	if (!preReadOn)
		return;
	if (!ch_nsen()) { /* redundant as written: it is always 0 */
		if (sepaNextReq) {
			SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
			SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
			sepaNextReq = 0;
			KakariReport(engine->bunsetuNum + engine->bunsetuStart);
		}
		if (sepaResetReq) {
			analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
			sepaResetReq = 0;
		}
		S_Sepam();
		if (engine->henkanMode == HENKANMODE_AUTO) {
			if (autoDecideOn && engine->bunsetuNum > 0
			    && engine->bunsetuNum + engine->bunsetuStart >= AUTO_BUNSETU_MAX) {
				if (sepaThreadOn)
					WaitSepaThread();
				BlsiftKaku(engine->bunsetuStart + 1);
				dispReady = 0;
				inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
			} else if (inputState == INPUT_JIKOHO || inputState == INPUT_READING) {
				inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
			}
			SysDisp();
		}
	}
}

/*
 * A capital letter begins an English word: the characters stay letters until, just after capitals or digits, there is
 * a kana, or, at the end of the reading, a small letter if they are at least two. Returns 1 if the
 * mode has changed, or if a capital finds the letters already fixed.
 */
int CManager::SetRomanShiftEijiMode()
{
	int changed = 0;
	unsigned char mode;
	short kind;

	if (!shiftEijiOn && keyChar & KEYCODE_SHIFT) {
		kind = engine->GetYomiCharKindA(key);
		if (kind & KIND_ALPHA) {
			mode = YOMI_HAN | YOMI_ALPHA;
			if (romanShiftEijiZen == 1)
				mode = YOMI_ALPHA;
			if (koteMode != mode) {
				koteixcProc(mode);
				shiftEijiOn = 1;
				if (kind == (KIND_UPPER | KIND_ALPHA))
					shiftEijiNum = 1;
			}
			changed = 1;
		}
	} else if (shiftEijiOn) {
		kind = engine->GetYomiCharKindA(key);
		if (shiftEijiNum) {
			if ((keyChar & KEYCODE_SHIFT && kind == (KIND_UPPER | KIND_ALPHA)) || kind == KIND_DIGIT) {
				shiftEijiNum++;
			} else {
				if ((kind == KIND_ALPHA && shiftEijiNum > 1 && cursor == engine->yomiLen)
				    || kind == KIND_KATAKANA || kind == KIND_KANA_SYMBOL) {
					if (koteMode)
						koteixcProc(0);
					shiftEijiOn = 0;
					changed = 1;
				}
				shiftEijiNum = 0;
			}
		} else if (keyChar & KEYCODE_SHIFT && kind == (KIND_UPPER | KIND_ALPHA)) {
			shiftEijiNum = 1;
		}
	}
	return changed;
}

void CManager::HenProc(short mode)
{
	YomiPut();
	if (mode == HENKANMODE_AUTO && cursor < engine->yomiLen) {
		Sorenari();
		SysDisp();
		return;
	}
	if (bstSiftReq)
		BstSift(cursor);
	if (docFeedOn)
		DocFeedLoopStc();
	else
		LoopStc();
	if (mode != HENKANMODE_AUTO) {
		engine->yomiLen = cursor = engine->curYomiPos[engine->bunsetuNum];
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
	} else {
		BstOverChk();
		if (engine->yomiLen > engine->curYomiPos[engine->bunsetuNum])
			bstSiftReq = 1;
	}
	inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
	sepaNextReq = 1;
	kohoNum = kohoCur = 0;
	SysDisp();
}

/* Converts the reading together with the word that follows it in the document, which is then taken away. */
void CManager::DocFeedLoopStc()
{
	short num;
	short yomiLen = engine->yomiLen;
	short romajiLen = engine->romajiLen;
	unsigned char againOn = engine->againOn;

	BstSift(0);
	if (!SetFakeRead(docFeedYomiLen, docFeedYomi, engine->yomiLen)) {
		LoopStc();
	} else {
		engine->againOn = 0;
		LoopStc();
		engine->againOn = againOn;
		if (CheckDocFeedResult(yomiLen, &num)) {
			engine->bunsetuNum = num;
			cursor = engine->yomiLen = yomiLen;
			engine->romajiLen = romajiLen;
			engine->hyokiSize = engine->curHyokiPos[engine->bunsetuNum];
			SetKnblst(engine->yomiLen);
			SetKnyest(engine->yomiLen);
			analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
		} else {
			cursor = engine->yomiLen = yomiLen;
			engine->romajiLen = romajiLen;
			BstSift(0);
			LoopStc();
		}
	}
}

/*
 * Whether the word of the document is the last phrase, after a reading of yomiLen characters. If a category has
 * chosen its word, it must be the word that is in the document. num = the phrases without it.
 */
int CManager::CheckDocFeedResult(short yomiLen, short *num)
{
	int no, size;
	unsigned short hyoki[HYOKI_LEN_MAX + 1];

	*num = engine->bunsetuNum;
	no = engine->bunsetuNum - 1;
	if (engine->curYomiPos[no] != yomiLen)
		return 0;
	*num = no;
	/* NOTE: bug: bunsetuStart is missing: `no` counts from the current phrase */
	if (!engine->catSet[no])
		return 1;
	size = engine->curHyokiPos[no + 1] - engine->curHyokiPos[no];
	if (size != docFeedHyokiSize)
		return 0;
	copynum_w(size / sizeof(unsigned short),
	    (unsigned short *)((unsigned char *)engine->hyoki + engine->curHyokiPos[no]), hyoki);
	hyoki[size / sizeof(unsigned short)] = 0;
	if (ystrcmp_w(docFeedHyoki, hyoki) != 1)
		return 0;
	return 1;
}

void CManager::KgHenProc()
{
	KgHenProcSub();
	SysDisp();
}

/* Converts the reading up to the cursor as one phrase, where the user wants its end. */
void CManager::KgHenProcSub()
{
	register short size;
	register short num;
	unsigned char recOn, eijiOn, againOn;

	N_ope();
	size = engine->hyokiSize;
	num = engine->bunsetuNum;
	BstSift(0);
	engine->hyokiSize = size;
	engine->bunsetuNum = num;
	kugiriNum = kugiriHyokiSize = 0;
	engine->anlYomiEnd = cursor;
	if (engine->yomiLen > kugiriYomiEnd) {
		engine->yomiLen = kugiriYomiEnd;
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
	}
	if (engine->henkanMode == HENKANMODE_AUTO) {
		SetPreKakuFlg(PREKAKU_NONE);
		engine->preKariEnable = PREKAKU_NONE;
	}
	SepamainCall(PARAMODE_KUGIRI, 0);
	recOn = engine->recOn;
	eijiOn = engine->eijiOn;
	againOn = engine->againOn;
	engine->recOn = 0;
	engine->eijiOn = 0;
	engine->againOn = 0;
	LoopStc();
	engine->againOn = againOn;
	engine->eijiOn = eijiOn;
	engine->recOn = recOn;
	kugiriYomiEnd = kugiriNum = kugiriHyokiSize = 0;
	SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
	SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
	engine->yomiLen = cursor = engine->curYomiPos[engine->bunsetuNum];
	engine->romajiLen = engine->romajiPos[engine->yomiLen];
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	inputState = INPUT_CONVERTED;
}

void CManager::ReHenProc()
{
	if (inputState != INPUT_KUGIRI)
		YomiPut();
	XhenProc();
}

void CManager::HenProcLight()
{
	if (engine->henkanMode == HENKANMODE_AUTO) {
		if (cursor != engine->yomiLen)
			YomiPut();
		Sorenari();
		SysDisp();
	}
}

/* The text goes away; what comes from the client goes back to it as it was. */
void CManager::EscProc()
{
	if (reconvOn) {
		short num;
		short yomiPos[2];
		short hyokiPos[2];

		cmntManager->initCmnt(0);
		num = 1;
		yomiPos[0] = 0;
		yomiPos[1] = reconvYomiLen;
		hyokiPos[0] = 0;
		hyokiPos[1] = reconvHyokiSize;
		CnvFake(reconvYomiLen, reconvYomi, reconvHyokiSize, reconvHyoki, num, yomiPos, hyokiPos);
		CompRound1Bunsetu(0, 0);
		ZenkakuteiProc();
		SysDisp();
		decideKind = DECIDEKIND_SAME;
	} else {
		VlInit();
		inputState = INPUT_NONE;
		SysDisp();
	}
}

/*
 * In the automatic conversion (jido), whether the backspace key does what it does after a conversion; if not, it only
 * deletes a character: TokuJidoToFno().
 */
int CManager::JidoBsState()
{
	short state = 0;

	if (inputState == INPUT_KUGIRI) {
		state = 1;
	} else if (inputLen && inputCursor) {
		/* The key deletes a letter that is not yet kana. */
	} else if (cursor && cursor == GetKnblst()) {
		state = 1;
	}
	return state;
}

/* Converts again the reading of the current phrase; in the automatic mode, with a rest to convert, all from it on. */
void CManager::XhenProc()
{
	kohoCur = kohoTop = kohoEnd = kohoNum = kugiriYomiEnd = 0;
	cursor = engine->curYomiPos[1];
	if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
		ToKugiriSub(engine->bunsetuNum + 1);
	else
		ToKugiriSub(1);
	inputState = INPUT_KUGIRI;
	gakuKeep = 1; /* for good: BstSift() */
	/* NOTE: bug: no test of GAKU_BUNSETU_MAX: beyond it these are written over gakuDicNo and gakuYomiLen */
	engine->gakuFlag[engine->bunsetuStart] = 0;
	engine->gakuDicNo[engine->bunsetuStart] = engine->systemDicNo;
	engine->gakuYomiLen[engine->bunsetuStart] = 0;
	engine->gakuTangokanLen[engine->bunsetuStart] = 0;
	engine->gakuWordLenMax[engine->bunsetuStart] = 0;
	KgHenProc();
}

/* Converts the rest (nokori) of the reading. */
void CManager::NokriHen()
{
	short num = engine->bunsetuNum;

	LoopStc();
	BstOverChk();
	if (num && engine->bunsetuNum >= BUNSETU_MAX)
		BlsiftKaku(engine->bunsetuStart + 1);
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	cursor = engine->yomiLen;
	SetJy();
	SysDisp();
}

void CManager::SetJy()
{
	if (inputState == INPUT_KOHO)
		inputState = engine->bunsetuNum ? INPUT_KOHO : INPUT_READING;
	else
		inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
}

/* What is typed in the fixed mode is decided at once. */
void CManager::TrInput()
{
	short size;
	unsigned short hyoki[8];
	short len;
	short eijiOn;

	len = TrInputReadCtr(cursor, engine->yomi, engine->yomiAttr, engine->romaji);
	eijiOn = shiftEijiOn;
	shiftEijiOn = 0;
	if (len) {
		if (keyAgain == 1) {
			engine->inhyget_w(0, 1, hyoki, &size);
			addCharOn = 1;
			addChar = hyoki[0];
			addYomi = engine->yomi[0];
			engine->yomiLen = inputLen = 0;
			TbrSet();
			SysDisp();
			packKind = PACK_DECIDE;
			dispFlags &= ~DISPFLAG_CURSOR_TAIL;
			goto end;
		}
		engine->bunsetuNum = engine->hyokiSize = 0;
		Bubun(len);
		TbrSet();
		IbufBack();
		undoState = UNDO_NONE;
		if (engine->yomiLen == 0 && inputLen == 0)
			dispFlags &= ~DISPFLAG_CURSOR_TAIL;
		if (cursor > engine->yomiLen)
			cursor = engine->yomiLen;
		decideKind = DECIDEKIND_SAME;
	}
end:
	shiftEijiOn = eijiOn;
	return;
}

/* The characters that can be decided: a kana that comes from its own key waits for the mark that can voice it. */
short CManager::TrInputReadCtr(short len, unsigned char *yomi, unsigned char *attr, unsigned char *romaji)
{
	short num = len;
	unsigned char c, a, letter;
	int i;

	for (i = 0; i < 2; i++) {
		c = yomi[i];
		a = attr[i];
		letter = romaji[i];
		if (!(a & YOMI_HAN) && c == letter && TAKES_DAKUTEN(c)) {
			if (i == 0 && len == 1) {
				num = 0;
				break;
			} else if (i == 1 && len == 2) {
				num = 1;
				break;
			}
		}
	}
	return num;
}

/*
 * If the reading after the phrases is too long to be shown, it is taken away.
 * NOTE: bug: there is such a rest when the phrases have filled the text, but if not even its first character fits,
 * InHychk_w() returns 0 for most readings, as if all did: then the rest stays.
 */
void CManager::BstOverChk()
{
	if (engine->yomiLen > engine->curYomiPos[engine->bunsetuNum]
	    && InHychk_w(engine->curYomiPos[engine->bunsetuNum], engine->yomiLen,
	        HYOKI_SIZE_MAX - (engine->hyokiStart + engine->hyokiSize))) {
		SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
		SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
		engine->yomiLen = cursor = engine->curYomiPos[engine->bunsetuNum];
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
		if (engine->henkanMode == HENKANMODE_AUTO)
			PreKariSet();
		analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	}
}

/* Whether the character begins the conversion: a sign of table (spkgtbl), not after a letter or a digit. */
int CManager::IsHenChar(unsigned short c, unsigned char *table)
{
	unsigned char prev;

	if (!IsHenChar2(c, table))
		return 0;
	if (!IsHenTiming())
		return 0;
	if (inputLen) {
		/*
		 * prev has no value if there is nothing before the first letter: only for TransProc(), that decides
		 * with it whether to wait for the analysis. MojiProc() asks when inputLen is 0.
		 */
		if (inputCursor > 1)
			prev = inputBuf[inputCursor - 2];
		else if (cursor)
			prev = engine->yomi[cursor - 1];
	} else if (cursor > 1) {
		prev = engine->yomi[cursor - 2];
	} else {
		return 0;
	}
	if (IsAlpNumSig(prev, ALPNUMSIG_ALL))
		return 0;
	return 1;
}

int CManager::IsHenChar2(unsigned short c, unsigned char *table)
{
	if (kutoutenHenkanKinds & KUTOHENKAN_KUTEN && (c == table[0] || c == table[1]))
		return 1;
	if (kutoutenHenkanKinds & KUTOHENKAN_TOUTEN && (c == table[2] || c == table[3]))
		return 1;
	if (kutoutenHenkanKinds & KUTOHENKAN_QUESTION && c == table[4])
		return 1;
	if (kutoutenHenkanKinds & KUTOHENKAN_EXCLAMATION && c == table[6])
		return 1;
	return 0;
}

/* Whether there is enough to convert: two characters before the sign. */
int CManager::IsHenTiming()
{
	if (engine->yomiLen + inputLen < 3)
		return 0;
	if (engine->yomiLen == 3 && (engine->yomi[1] == KANA_DAKUTEN || engine->yomi[1] == KANA_HANDAKUTEN))
		return 0;
	return 1;
}

/* A letter n before the cursor is the kana n: there is no other letter after it. */
void CManager::N_ope()
{
	unsigned char c, attr;

	if (engine->kanaInput == 1)
		return;
	if (cursor) {
		c = engine->yomi[cursor - 1];
		if (c == 'n' || c == 'N') {
			attr = engine->yomiAttr[cursor - 1];
			if ((attr & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA)
				return;
			if (attr & YOMI_DIRECT)
				return;
			engine->yomi[cursor - 1] = KANA_N;
		}
	}
}
