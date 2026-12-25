/*
 * CManager: the decision (kakutei) of the text that is typed, all or only its first phrases (bunsetu), and how it is
 * taken back (undo). A text that is decided goes in CConvertEngine::decide*, and from there after the phrases that were
 * decided before, in CConvertEngine::dec*. What the user has chosen is learnt (gakushu) then.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cdecisionbunsetu.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "constsiji.h"
#include "gakpar.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"

/* Bubun(): a text with more letters cannot be taken back. */
#define UNDO_ROMAJI_MAX 100

/* KomagireFuzokugo(), KoteiFuzokugo(): the calls of the analysis that are made at the most */
#define FUZOKUGO_TRY_MAX 100
#define CMNT_LEN_MAX 81

/* CManager::gakuKugiri, for GakuAllProc(): the next phrase is another one too */
#define KUGIRI_NEXT 0x0002

#define IS_NEGATIVE(n) ((n) & 0x8000)

void CManager::KakuteiAll()
{
	ZenkakuteiProc();
	SysDisp();
}

/* Decides the first character of the reading. */
void CManager::KakuteiOne()
{
	register short len;

	if (!engine->yomiLen)
		return;
	if (engine->bunsetuStart)
		return;
	if (engine->kanMode & YOMI_ALPHA)
		YomiPut();
	else
		YomiAmri();
	if (engine->bunsetuNum) {
		engine->bunsetuNum = engine->hyokiSize = 0;
		kugiriYomiEnd = engine->yomiLen;
	}
	len = OnLong(0);
	Bubun(len);
	if (engine->yomiLen || inputLen) {
		KanaRemake();
		if (inputState == INPUT_READING) {
			analysis->sepainit(SEPAINIT_ALL, 0, 0);
			SetKnblst(0);
			SetKnyest(0);
			engine->bunsetuNum = engine->hyokiSize = 0;
		} else {
			kugiriYomiEnd = engine->yomiLen;
			if (!cursor)
				cursor = OnLong(cursor);
		}
	}
	TbrSet();
	SysDisp();
	undoState = UNDO_NONE;
}

/*
 * Decides the first num phrases. A reading that is not converted is decided whole, and so is a text of the history.
 * While the user changes where the first phrase ends, only what is before the cursor is decided, as it is; if it is
 * another phrase, or the cursor is at the end, all the text.
 */
void CManager::KakuteiBun(short num)
{
	if (inputState <= INPUT_READING) {
		ZenkakuteiProc();
	} else if (inputState == INPUT_KUGIRI) {
		if (engine->bunsetuStart || cursor == engine->yomiLen) {
			ZenkakuteiProc();
		} else {
			Bubun(cursor);
			engine->bunsetuNum = engine->hyokiSize = 0;
			kugiriYomiEnd = kugiriNum = kugiriHyokiSize = 0;
			KanaRemake();
			Sorenari();
			orgYomiLen = engine->curYomiPos[1];
			orgTangokanLen = engine->bunsetu[engine->bunsetuStart].tangokanLen;
			orgWordLenMax = engine->bunsetu[engine->bunsetuStart].wordLenMax;
			TbrSet();
		}
	} else if (num == 1 && decHisOn && (resultKind == RESULT_COMPLEMENT || resultKind == RESULT_REVERSE_UNDO)) {
		ZenkakuteiProc();
	} else {
		BlsiftKaku(num);
		if (KanaRemake()) {
			KakariReport(engine->bunsetuStart + 1);
			Sorenari();
		}
		if (engine->yomiLen || inputLen)
			inputState = engine->bunsetuNum ? INPUT_CONVERTED : INPUT_READING;
	}
	SysDisp();
}

/* Makes another phrase the current one: `to` is its number or MOVEBUN_*. */
void CManager::MoveBunProc(short to)
{
	short no = -1;
	short size;

	if (inputState <= INPUT_NONE || inputState == INPUT_KUGIRI)
		return;
	switch ((unsigned short)to) {
	case MOVEBUN_NEXT:
		if (engine->bunsetuNum > 1)
			no = engine->bunsetuStart + 1;
		break;
	case MOVEBUN_PREV:
		if (engine->bunsetuStart)
			no = engine->bunsetuStart - 1;
		break;
	case MOVEBUN_LAST:
		if (engine->bunsetuStart < engine->bunsetuNum + engine->bunsetuStart - 1)
			no = engine->bunsetuNum + engine->bunsetuStart - 1;
		break;
	case MOVEBUN_FIRST:
		if (engine->bunsetuStart)
			no = 0;
		break;
	default:
		if (to < engine->bunsetuStart + engine->bunsetuNum)
			no = to;
		break;
	}
	if (no > -1) {
		if (no > engine->bunsetuStart) {
			size = engine->curHyokiPos[no - engine->bunsetuStart + 1];
			if (size + engine->hyokiStart > dispSizeMax) {
				Bell();
				return;
			}
		}
		if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
			NokriHen();
		MoveCurrentWord(no);
		PreKariSet();
	}
}

void CManager::MoveCurrentWord(short no)
{
	if (no > engine->bunsetuStart)
		BlsiftMove(no);
	else
		BrsiftMove(no);
	engine->bunsetuStart = no;
	SysDisp();
}

/* The decided texts of the history come back: ask the client for the history, or go to the next text. */
void CManager::RUndoPreProc()
{
	if (inputState == INPUT_NONE) {
		resultKind = RESULT_REVERSE_UNDO;
		packKind = PACK_ASK_HISTORY;
	} else if (inputState == INPUT_CONVERTED || inputState == INPUT_JIKOHO) {
		if (resultKind == RESULT_REVERSE_UNDO && decHisOn)
			NextHen(0);
	}
}

/* The history is here: its texts are the candidates. Without it, the last decided text comes back, if kept. */
void CManager::RUndoProc(void *history, void *userHistory)
{
	InitDecHisReplica(history, userHistory);
	if (!decHisOn) {
		resultKind = RESULT_NONE;
		if (reverseUndoState == UNDO_SAVED) {
			undoState = UNDO_CALLED;
			UndoProc();
		}
		return;
	}
	if (!decHisTop)
		decHisTop = new short[JIKOHOTBL_MAX];
	if (!decHisTop)
		return;
	if (!GetDecHis1stComposition()) {
		if (reverseUndoState == UNDO_SAVED) {
			undoState = UNDO_CALLED;
			UndoProc();
		} else {
			VlInit();
			inputState = INPUT_NONE;
		}
		DeInitDecHisReplicaCall();
		return;
	}
	dispOff = 1;
	undoState = undoDecided = reverseUndoState = UNDO_NONE;
	inputState = INPUT_CONVERTED;
	JikohoInit();
	NextHen(0);
	dispOff = 0;
	kohoCur = 0;
	JikohoDsp();
}

/* Takes back the last text that was decided: first the client has to delete it, then it comes back here. */
void CManager::UndoProc()
{
	short i;
	short num;

	if (undoState == UNDO_SAVED) {
		if (rotMode == ROTMODE_KANJI && dispSize + decideSize <= (short)(inputMax * 2)
		    && engine->bunsetuNum < BUNSETU_MAX) {
			undoState = UNDO_CALLED;
			packKind = PACK_UNDO;
			unk_10E0 = 2;
			SysDisp();
		} else {
			undoState = undoDecided = UNDO_NONE;
		}
	} else if (undoState == UNDO_CALLED) {
		if (inputState != INPUT_NONE) {
			/* There is a text after it. */
			copynum(sizeof(undoChar[0]), undoChar, engine->decideHyoki);
			BrsiftUndo(0);
			inputState = undoInputState;
			if (inputState == INPUT_READING && engine->bunsetuNum)
				inputState = INPUT_CONVERTED;
		} else {
			/* The buffers still have it: only the state comes back. */
			engine->bunsetuNum = undoBunsetuNum;
			SetKnblst(undoAnlStart);
			SetKnyest(undoAnlReadStart);
			engine->hyokiSize = undoHyokiSize;
			engine->romajiLen = undoRomajiLen;
			inputState = undoInputState;
			bstSiftReq = undoBstSiftReq;
			engine->hyokiStart = undoHyokiStart;
			engine->yomiStart = undoYomiStart;
			engine->romajiStart = undoRomajiStart;
			engine->bunsetuStart = undoBunsetuStart;
			decideSize = 0;
			cursor = engine->yomiLen = undoYomiEnd - engine->yomiStart;
			copynum(sizeof(undoChar[0]), undoChar, engine->decideHyoki);
			engine->yomi += engine->yomiStart;
			engine->yomiAttr += engine->yomiStart;
			engine->yomiState += engine->yomiStart;
			engine->romaji += engine->romajiStart;
			engine->romajiPos += engine->yomiStart;
			engine->curYomiPos += engine->bunsetuStart;
			engine->curHyokiPos += engine->bunsetuStart;
			engine->hyoki = (unsigned short *)((unsigned char *)engine->hyoki + engine->hyokiStart);
			engine->curBunsetu += engine->bunsetuStart;
			for (i = 0; i <= engine->decideYomiLen; i++) {
				if (engine->romajiPosBuf[i] != -1) {
					engine->romajiPosBuf[i] -= engine->romajiStart;
					engine->romajiPosBuf[i] &= ROMAJIPOS_MASK;
				}
			}
			for (i = 0; i <= engine->decideNum; i++) {
				engine->yomiPos[i] -= engine->yomiStart;
				engine->hyokiPos[i] -= engine->hyokiStart;
			}
			engine->catSet[0] = engine->decideCatSet[0];
			if (engine->henkanMode == HENKANMODE_AUTO)
				BstSift(GetKnblst());
		}
		JikohoInit();
		if (inputState == INPUT_READING) {
			IbufBack();
			BstSift(0);
			engine->bunsetuNum = engine->hyokiSize = 0;
		} else if (inputState == INPUT_KUGIRI) {
			cursor = kugiriYomiEnd = engine->yomiLen;
			engine->bunsetuNum = engine->hyokiSize = 0;
		} else {
			inputState = INPUT_CONVERTED;
		}
		orgYomiLen = orgTangokanLen = orgWordLenMax = prevOrgTangokanLen = prevOrgWordLenMax = 0;
		undoState = undoDecided = reverseUndoState = UNDO_NONE;
		packKind = PACK_NONE;
		status = STATUS_CONVERSION;
		if (engine->bunsetu[0].hyokiNo & HYOKINO_RIREKI) {
			cmntManager->initCmnt(0);
			CompRound1Bunsetu(0, 0);
		}
		cmntManager->updateAllCmnt();
		num = engine->bunsetuStart + engine->bunsetuNum;
		for (i = 0; i < num; i++)
			analysis->SepProofRead(PRF_UNDO, i, 0);
		analysis->SepProofRead(PRF_CHECK_ALL, engine->bunsetuStart, 0);
		SysDisp();
	}
}

/* Whether what is still to be learnt can be: neither the set in use nor the others that it needs have changed. */
int CManager::CheckGakuFlash()
{
	int i;
	int num;
	tagCMNPAC pac;

	num = engine->bunsetuStart + engine->bunsetuNum;
	if (num > GAKU_BUNSETU_MAX)
		num = GAKU_BUNSETU_MAX;
	for (i = 0; i < num; i++) {
		if (engine->gakuDicNo[i] != (unsigned char)engine->systemDicNo) {
			pac.value = engine->gakuDicNo[i];
			dic->CallDicCmn(DICCMN_IS_DIC_CHANGED, &pac);
			if (!pac.flag)
				return 0;
		}
	}
	if (!CheckActiveDicContent())
		return 0;
	return 1;
}

/*
 * Forgets what was to be learnt, and that the words come from the dictionaries: these have changed or cannot be
 * written, or the first phrase is no longer there.
 */
void CManager::GakuFlashProc()
{
	register short i;

	for (i = 0; i < GAKU_BUNSETU_MAX; i++) {
		engine->gakuFlag[i] = 0;
		engine->gakuDicNo[i] = engine->systemDicNo;
		engine->gakuYomiLen[i] = 0;
		engine->gakuTangokanLen[i] = 0;
		engine->gakuWordLenMax[i] = 0;
	}
	if (engine->decEnable == PREKAKU_WORD)
		SetPreKakuFlg(PREKAKU_YOMI);
	if (engine->preKariEnable == PREKAKU_WORD)
		engine->preKariEnable = PREKAKU_YOMI;
	orgYomiLen = orgTangokanLen = orgWordLenMax = prevOrgTangokanLen = prevOrgWordLenMax = 0;
	fukugoOn = 0;
	fukugoPre = FUKUPRE_NONE;
	gakuKugiri = 0;
	engine->catGak.set = 0;
	engine->unk_197A2 = 0;
	if (engine->bunsetuNum || engine->bunsetuStart) {
		for (i = 0; i < engine->bunsetuStart + engine->bunsetuNum; i++) {
			engine->catSet[i] = 0;
			if (!(engine->bunsetu[i].hyokiNo & HYOKINO_RIREKI))
				SetSotoWordInfo(i);
			cmntManager->clearWordCmntStr(i);
		}
		for (i = 0; i < kohoNum; i++) {
			if (engine->jikoho[i].hyokiNo & HYOKINO_RIREKI)
				continue;
			engine->jikoho[i].hyokiNo &= HYOKINO_SUBST;
			engine->jikoho[i].hyokiNo |= HYOKINO_NO_DIC;
		}
		analysis->SepProofRead(PRF_CHECK_ALL, 0, 0);
	}
}

/* Decides the first len characters of the reading, as they are: nothing is learnt, and dec* is forgotten. */
void CManager::Bubun(short len)
{
	unsigned short n;

	engine->decideYomiLen = len;
	n = len <= PREBUNSETU_YOMI_MAX ? len : PREBUNSETU_YOMI_MAX;
	copynum(n, engine->yomiBuf, engine->decideYomi);
	copynum(n, engine->yomiAttrBuf, engine->decideYomiAttr);
	copynum(n, engine->yomiStateBuf, decideYomiState);
	decideYomiLen = len;
	engine->decideYomiPos[0] = 0;
	engine->decideYomiPos[1] = n;
	decideBunAttr[1] = engine->yomiAttr[0];
	engine->inhyget_w(0, len, engine->decideHyoki, &decideSize);
	decideSize *= 2;
	engine->decideHyokiPos[0] = 0;
	engine->decideHyokiSize = decideSize;
	engine->decideHyokiPos[1] = decideSize;
	engine->decideNum = decideNum = 1;
	engine->decideBunsetu[0].hyokiSize = decideSize;
	engine->decideBunsetu[0].fuzoLen = 0;
	SetSotoDECWordInfo(0);
	engine->yomiLen -= len;
	cursor -= len;
	engine->decideRomajiLen = engine->romajiPos[len];
	copynum(engine->decideRomajiLen, engine->romajiBuf, engine->decideRomaji);
	/* The copy is redundant as written: the loop below makes it again. */
	copynum_w(n, (unsigned short *)engine->romajiPosBuf, (unsigned short *)engine->decideRomajiPos);
	if (kugiriYomiEnd > len)
		kugiriYomiEnd -= len;
	else
		kugiriYomiEnd = 0;
	if (IS_NEGATIVE(cursor))
		cursor = 0;
	KanaMov(0, len, engine->yomiLen);
	copynum(engine->romajiLen, engine->romajiBuf + engine->decideRomajiLen, engine->romajiBuf);
	for (n = 0; n <= len; n++)
		engine->decideRomajiPos[n] = engine->romajiPosBuf[n];
	for (n = 0; n <= engine->yomiLen; n++) {
		engine->romajiPosBuf[n] = engine->romajiPosBuf[n + len];
		if (engine->romajiPosBuf[n] != -1)
			engine->romajiPosBuf[n] -= engine->decideRomajiLen;
	}
	shiftRomajiLen = decideRomajiLen = engine->decideRomajiLen;
	UndoSav();
	undoBunsetuNum = 0;
	engine->romajiLen -= engine->decideRomajiLen;
	if (decideRomajiLen > UNDO_ROMAJI_MAX || decideYomiLen > PREBUNSETU_YOMI_MAX)
		undoState = UNDO_NONE;
	if (decideYomiLen > PREBUNSETU_YOMI_MAX)
		decideYomiLen = PREBUNSETU_YOMI_MAX;
	engine->decBunsetuNum = engine->decYomiLen = engine->decHyokiSize = 0;
	PreKakuSet();
}

/* Decides the first num phrases: those after them come (shift) to the left, at the beginning of the tables. */
void CManager::BlsiftKaku(short num)
{
	register short i;
	register short last;
	short len;
	short size;
	short n;
	short j;

	BlsiftGaku(num, 0);
	cmntManager->moveCmntLeft(num);
	for (i = 0; i < num; i++)
		analysis->SepProofRead(PRF_CORRECT, i, 0);
	n = num - engine->bunsetuStart;
	len = engine->curYomiPos[n];
	size = engine->curHyokiPos[n];
	shiftRomajiLen = engine->romajiPos[len];
	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	yomiLen = engine->yomiStart + engine->yomiLen;
	romajiLen = engine->romajiStart + engine->romajiLen;
	hyokiSize = engine->hyokiStart + engine->hyokiSize;
	Set_DecisionBuf(num);
	decideNum = num;
	undoYomiEnd = decideYomiLen = engine->yomiStart + len;
	decideSize = engine->hyokiStart + size;
	decideRomajiLen = engine->romajiStart + shiftRomajiLen;
	UndoSav();
	cursor -= len;
	if (kugiriYomiEnd > len)
		kugiriYomiEnd -= len;
	else
		kugiriYomiEnd = 0;
	if (IS_NEGATIVE(cursor))
		cursor = 0;
	engine->hyokiStart = engine->yomiStart = engine->romajiStart = engine->bunsetuStart = 0;
	Set_KAIDecisionBuf(engine->decEnable);
	PreKakuSet();
	if (engine->henkanMode != HENKANMODE_AUTO || !engine->bunsetuNum)
		engine->preKariEnable = PREKAKU_NONE;
	prevCatSize = 0;
	prevCatPos = prevCatTop = prevCatTop2 = prevCatSet = 0;
	if (num == 1) {
		prevCatSet = engine->catSet[0];
		if (prevCatSet) {
			prevCatPos = engine->catPos[0];
			prevCatTop = engine->catTop[0];
			prevCatTop2 = engine->catTop2[0];
			prevCatSize = engine->catSize[0] + engine->catSize2[0];
			copynum_w(prevCatSize / sizeof(unsigned short), (unsigned short *)engine->catHyoki,
			    (unsigned short *)prevCatHyoki);
		}
	} else {
		for (j = 0; j < num; j++) {
			if (engine->catSet[j])
				prevCatSize += engine->catSize[j] + engine->catSize2[j];
		}
	}
	j = engine->bunsetuStart + engine->bunsetuNum;
	if (j) {
		copynum(j, engine->catSet + decideNum, engine->catSet);
		copynum(j, engine->catPos + decideNum, engine->catPos);
		copynum(j, engine->catSize + decideNum, engine->catSize);
		copynum(j, engine->catSize2 + decideNum, engine->catSize2);
		last = -1;
		for (i = 0; i < engine->bunsetuStart + engine->bunsetuNum; i++) {
			if (engine->catSet[i]) {
				engine->catTop[i] = engine->catTop[i + decideNum] - prevCatSize;
				engine->catTop2[i] = engine->catTop2[i + decideNum] - prevCatSize;
				last = i;
			} else {
				engine->catTop[i] = engine->catTop2[i] = 0;
			}
		}
		if (last != -1)
			copynum(engine->catTop2[last] + engine->catSize2[last], engine->catHyoki + prevCatSize,
			    engine->catHyoki);
	}
	SetKnblst(GetKnblst() - len);
	SetKnyest(GetKnyest() - len);
	engine->yomiCut += len;
	inputState = INPUT_CONVERTED;
	TbrSet();
	if (engine->bunsetuStart) /* redundant as written */
		undoState = UNDO_NONE;
	else if (engine->henkanMode == HENKANMODE_AUTO)
		undoDecided = 1;
	JikohoInit();
}

/* The current phrase becomes `no`, one after it. The text stays in the buffers, but all the positions count from it. */
void CManager::BlsiftMove(short no)
{
	register short i;
	short len;
	short size;
	short n;

	BlsiftGaku(no, 1);
	n = no - engine->bunsetuStart;
	len = engine->curYomiPos[n];
	size = engine->curHyokiPos[n];
	shiftRomajiLen = engine->romajiPos[len];
	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	yomiLen = engine->yomiStart + engine->yomiLen;
	romajiLen = engine->romajiStart + engine->romajiLen;
	hyokiSize = engine->hyokiStart + engine->hyokiSize;
	engine->hyokiStart += size;
	engine->yomiStart += len;
	engine->romajiStart += shiftRomajiLen;
	engine->yomiLen -= len;
	engine->yomi += len;
	engine->yomiAttr += len;
	engine->yomiState += len;
	engine->romajiLen -= shiftRomajiLen;
	engine->romajiPos += len;
	engine->romaji += shiftRomajiLen;
	engine->hyokiSize -= size;
	engine->hyoki = (unsigned short *)((unsigned char *)engine->hyoki + size);
	engine->bunsetuNum -= n;
	engine->curYomiPos += n;
	engine->curHyokiPos += n;
	engine->curBunsetu += n;
	for (i = 0; i <= yomiLen; i++) {
		if (engine->romajiPosBuf[i] != -1) {
			engine->romajiPosBuf[i] -= shiftRomajiLen;
			engine->romajiPosBuf[i] &= ROMAJIPOS_MASK;
		}
	}
	for (i = 0; i <= bunsetuNum; i++) {
		engine->yomiPos[i] -= len;
		engine->hyokiPos[i] -= size;
	}
	cursor -= len;
	if (IS_NEGATIVE(cursor))
		cursor = 0;
	SetKnblst(GetKnblst() - len);
	SetKnyest(GetKnyest() - len);
	engine->yomiCut += len;
	inputState = INPUT_CONVERTED;
	undoState = UNDO_NONE;
	JikohoInit();
}

/* Notes what there is to learn, before BlsiftMove(); before BlsiftKaku() (move = 0) it is learnt too. */
void CManager::BlsiftGaku(short no, short move)
{
	register short i;
	register short j;
	short num;

	if (FukuKakChk(0)) {
		gakuKugiri = 1;
		SetCatLearnK(1);
	}
	SetGakuInfo(0);
	if (!move) {
		GakuMainKawa(engine->bunsetuStart + 1);
		engine->preGaku = 0;
		/* NOTE: bug: from GAKU_BUNSETU_MAX on this is not a flag: the test of ZenkakuteiProc() is missing */
		if (engine->gakuFlag[engine->bunsetuStart] & GAKU_CAT)
			engine->preGaku |= PREGAKU_CAT;
		if (!(engine->gakuFlag[engine->bunsetuStart] & (unsigned short)~(GAKU_CAT | GAKU_TANGO)))
			engine->preGaku |= PREGAKU_WORD;
		num = engine->bunsetuNum - 1;
		for (i = 0, j = engine->bunsetuStart + 1; i < GAKU_BUNSETU_MAX; i++, j++) {
			if (i < num && j < GAKU_BUNSETU_MAX) {
				engine->gakuFlag[i] = engine->gakuFlag[j];
				engine->gakuDicNo[i] = engine->gakuDicNo[j];
				engine->gakuYomiLen[i] = engine->gakuYomiLen[j];
				engine->gakuTangokanLen[i] = engine->gakuTangokanLen[j];
				engine->gakuWordLenMax[i] = engine->gakuWordLenMax[j];
			} else {
				engine->gakuFlag[i] = 0;
				engine->gakuDicNo[i] = engine->systemDicNo;
				engine->gakuYomiLen[i] = 0;
				engine->gakuTangokanLen[i] = 0;
				engine->gakuWordLenMax[i] = 0;
			}
		}
	} else {
		/* Only of the first phrase: that it was joined to the one decided before (GAKU_JOINED) is forgotten. */
		engine->gakuFlag[0] &= ~(GAKU_FUKUGO | GAKU_KUGIRI | GAKU_CAT_CANCEL | GAKU_JOINED);
		engine->gakuTangokanLen[0] = 0;
		engine->gakuWordLenMax[0] = 0;
	}
	gakuKugiri = orgYomiLen && engine->curYomiPos[1] != orgYomiLen ? 1 : 0;
	if (FukuPreChk()) {
		gakuKugiri = 1;
		SetCatLearnK(0);
	}
	if (no - engine->bunsetuStart > 1) {
		if (FukuKakChk(1)) {
			gakuKugiri = 1;
			SetCatLearnK(0);
		}
		SetGakuInfo(1);
		fukugoOn = 0;
		fukugoPre = FUKUPRE_NONE;
		gakuKugiri = 0;
	}
	orgYomiLen = engine->yomiPos[no + 1] - engine->yomiPos[no];
	prevOrgTangokanLen = orgTangokanLen;
	prevOrgWordLenMax = orgWordLenMax;
	orgTangokanLen = engine->bunsetu[no].tangokanLen;
	orgWordLenMax = engine->bunsetu[no].wordLenMax;
}

/*
 * The decided phrases come back before those that are typed now, that go to the right. The last one that comes back is
 * the current one.
 */
void CManager::BrsiftUndo(short no)
{
	register short i;
	register short j;
	short len;
	short size;
	short num;
	unsigned short catSize = 0; /* of the written forms of the categories: those of the decided phrases, */
	unsigned short catSize2 = 0; /* and the others */

	BrsiftGaku(no, 0);
	num = engine->decideNum;
	len = engine->decideYomiLen;
	size = engine->decideHyokiSize;
	shiftRomajiLen = engine->decideRomajiLen;
	KanaMov(len, 0, engine->yomiLen);
	copynum(engine->romajiLen, engine->romajiBuf, engine->romajiBuf + shiftRomajiLen);
	for (i = engine->yomiLen; i >= 0; i--) {
		engine->romajiPosBuf[i + len] = engine->romajiPosBuf[i];
		if (engine->romajiPosBuf[i] != -1)
			engine->romajiPosBuf[i + len] += shiftRomajiLen;
	}
	copynum_w(engine->hyokiSize / sizeof(unsigned short), (unsigned short *)engine->hyokiBuf,
	    (unsigned short *)(engine->hyokiBuf + size));
	for (i = engine->bunsetuNum, j = i + num; i > 0; i--, j--) {
		engine->yomiPos[j] = engine->yomiPos[i] + (unsigned char)len;
		engine->hyokiPos[j] = engine->hyokiPos[i] + (unsigned char)size;
	}
	engine->yomiPos[0] = engine->hyokiPos[0] = 0;
	j = sizeof(HTBL2);
	/*
	 * NOTE: bug: must begin at bunsetuNum + num - 1: if several phrases come back, the last num - 1 of the others
	 * are not moved.
	 */
	for (i = engine->bunsetuNum; i > 0; i--)
		copynum(j, engine->bunsetu + (i - num), engine->bunsetu + i);
	copynum(len, engine->decideYomi, engine->yomiBuf);
	copynum(len, engine->decideYomiAttr, engine->yomiAttrBuf);
	copynum(len, decideYomiState, engine->yomiStateBuf);
	copynum(shiftRomajiLen, engine->decideRomaji, engine->romajiBuf);
	copynum_w(len + 1, (unsigned short *)engine->decideRomajiPos, (unsigned short *)engine->romajiPosBuf);
	copynum(size, engine->decideHyoki, engine->hyokiBuf);
	copynum_w(num + 1, (unsigned short *)engine->decideYomiPos, (unsigned short *)engine->yomiPos);
	copynum_w(num + 1, (unsigned short *)engine->decideHyokiPos, (unsigned short *)engine->hyokiPos);
	j = sizeof(HTBL2);
	for (i = 0; i < num; i++)
		copynum(j, engine->decideBunsetu + i, engine->bunsetu + i);
	decideNum = 0;
	engine->bunsetuStart = engine->hyokiStart = engine->yomiStart = 0;
	engine->bunsetuNum += num;
	engine->yomiLen += len;
	cursor += len;
	engine->hyokiSize += size;
	engine->romajiLen += shiftRomajiLen;
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	i = engine->bunsetuNum + engine->bunsetuStart - num;
	copynum(i, engine->catSet, engine->catSet + num);
	copynum(i, engine->catPos, engine->catPos + num);
	copynum(i, engine->catSize, engine->catSize + num);
	copynum(i, engine->catSize2, engine->catSize2 + num);
	for (j = num - 1; j >= 0; j--) {
		if (engine->decideCatSet[j])
			break;
	}
	if (j < 0) {
		copynum(i, engine->catTop, engine->catTop + num);
		copynum(i, engine->catTop2, engine->catTop2 + num);
		mstring(engine->catSet, num, 0);
	} else {
		catSize = engine->decideCatTop2[j] + engine->decideCatSize2[j];
		/*
		 * NOTE: bug: must begin at i - 1, bunsetuNum already counts those that come back: what is left beyond
		 * the last phrase can give a wrong catSize2.
		 */
		for (j = engine->bunsetuNum - 1; j >= 0; j--) {
			if (!catSize2 && engine->catSet[j + num])
				catSize2 = engine->catTop2[j] + engine->catSize2[j + num];
			engine->catTop[num + j] = engine->catTop[j] + catSize;
			engine->catTop2[num + j] = engine->catTop2[j] + catSize;
		}
		copynum(num, engine->decideCatSet, engine->catSet);
		copynum(num, engine->decideCatPos, engine->catPos);
		copynum(num, engine->decideCatTop, engine->catTop);
		copynum(num, engine->decideCatSize, engine->catSize);
		copynum(num, engine->decideCatTop2, engine->catTop2);
		copynum(num, engine->decideCatSize2, engine->catSize2);
		copynum_w(catSize2 / sizeof(unsigned short), (unsigned short *)engine->catHyoki,
		    (unsigned short *)(engine->catHyoki + catSize));
		copynum_w(catSize / sizeof(unsigned short), (unsigned short *)engine->decideCatHyoki,
		    (unsigned short *)engine->catHyoki);
	}
	SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
	SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	inputState = INPUT_CONVERTED;
	JikohoInit();
	if (num > 1)
		MoveCurrentWord(num - 1);
}

/* The current phrase becomes `no`, one before it. */
void CManager::BrsiftMove(short no)
{
	register short i;
	short len;
	short size;
	short n;

	BrsiftGaku(no, 1);
	n = engine->bunsetuStart - no;
	len = -engine->yomiPos[no];
	size = -engine->hyokiPos[no];
	shiftRomajiLen = -engine->romajiPosBuf[engine->yomiStart - len] & ROMAJIPOS_MASK;
	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	yomiLen = engine->yomiStart + engine->yomiLen;
	romajiLen = engine->romajiStart + engine->romajiLen;
	hyokiSize = engine->hyokiStart + engine->hyokiSize;
	engine->hyokiStart -= size;
	engine->yomiStart -= len;
	engine->romajiStart -= shiftRomajiLen;
	engine->yomiLen += len;
	engine->yomi -= len;
	engine->yomiAttr -= len;
	engine->yomiState -= len;
	engine->romajiLen += shiftRomajiLen;
	engine->romajiPos -= len;
	engine->romaji -= shiftRomajiLen;
	engine->hyokiSize += size;
	engine->hyoki = (unsigned short *)((unsigned char *)engine->hyoki - size);
	engine->bunsetuNum += n;
	engine->curYomiPos -= n;
	engine->curHyokiPos -= n;
	engine->curBunsetu -= n;
	for (i = 0; i <= yomiLen; i++) {
		if (engine->romajiPosBuf[i] != -1) {
			engine->romajiPosBuf[i] += shiftRomajiLen;
			engine->romajiPosBuf[i] &= ROMAJIPOS_MASK;
		}
	}
	for (i = 0; i <= bunsetuNum; i++) {
		engine->yomiPos[i] += len;
		engine->hyokiPos[i] += size;
	}
	cursor += len;
	if (cursor > engine->yomiLen)
		cursor = engine->yomiLen;
	SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
	SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	inputState = INPUT_CONVERTED;
	undoState = UNDO_NONE;
	JikohoInit();
}

/* Notes what there is to learn, before BrsiftMove(); before BrsiftUndo() (move = 0) it makes room for them. */
void CManager::BrsiftGaku(short no, short move)
{
	register short i;

	if (!move) {
		/*
		 * NOTE: bug: no test of GAKU_BUNSETU_MAX: with more phrases gakuFlag is written over gakuDicNo, and
		 * gakuDicNo over gakuYomiLen.
		 */
		for (i = engine->bunsetuNum - 1; i >= 0; i--) {
			engine->gakuFlag[i + engine->decideNum] = engine->gakuFlag[i];
			engine->gakuDicNo[i + engine->decideNum] = engine->gakuDicNo[i];
			engine->gakuYomiLen[i + engine->decideNum] = engine->gakuYomiLen[i];
			engine->gakuTangokanLen[i + engine->decideNum] = engine->gakuTangokanLen[i];
			engine->gakuWordLenMax[i + engine->decideNum] = engine->gakuWordLenMax[i];
		}
		for (i = 0; i < engine->decideNum; i++) {
			engine->gakuFlag[i] = 0;
			engine->gakuDicNo[i] = engine->systemDicNo;
			engine->gakuYomiLen[i] = 0;
			engine->gakuTangokanLen[i] = 0;
			engine->gakuWordLenMax[i] = 0;
		}
		orgYomiLen = engine->decideYomiPos[1];
		orgTangokanLen = engine->decideBunsetu[0].tangokanLen;
		orgWordLenMax = engine->decideBunsetu[0].wordLenMax;
	} else {
		if (FukuKakChk(0)) {
			gakuKugiri = 1;
			SetCatLearnK(1);
		}
		SetGakuInfo(0);
		gakuKugiri = orgYomiLen && engine->curYomiPos[1] != orgYomiLen ? 1 : 0;
		if (engine->bunsetuNum == 1 && gakuKugiri) {
			gakuKugiri = 0;
			gakuUser = 1;
			SetGakuInfo(0);
		}
		if (FukuPreChk()) {
			gakuKugiri = 1;
			SetCatLearnK(0);
		} else if (FukuKakChk(1)) {
			gakuKugiri = 1;
			SetCatLearnK(0);
		}
		SetGakuInfo(1);
		orgYomiLen = engine->yomiPos[no + 1] - engine->yomiPos[no];
		orgTangokanLen = engine->bunsetu[no].tangokanLen;
		orgWordLenMax = engine->bunsetu[no].wordLenMax;
	}
	fukugoOn = 0;
	fukugoPre = FUKUPRE_NONE;
	gakuKugiri = 0;
}

/*
 * Decides all the text. For the first phrases only, BlsiftKaku() does the same without the first and the third step.
 *  - A phrase of the history becomes again the phrases that it was made of; a reading that is only attached words of
 *    the phrase decided before, or fixed characters and then attached words, is converted: KomagireFuzokugo(),
 *    KoteiFuzokugo().
 *  - GakuAllProc(): SetGakuInfo() notes what there is to learn, CAnalysis::GakuMain() (gakumain.cpp) learns it.
 *  - Set_UnDecisionBuf(): the part of the reading that is not converted becomes phrases too.
 *  - Set_DecisionBuf(): the phrases are copied from the buffers of the text (yomiBuf, hyokiBuf, bunsetu...) to
 *    decide*, and what comes after them goes to the beginning of the buffers.
 *  - Set_KAIDecisionBuf(): decide* is added to dec*, the phrases that the analysis sees before the next reading;
 *    PreKakuSet() makes the last one preKaku.
 *  - UndoSav() keeps the state for UndoProc(); TbrSet() clears the text if nothing is left.
 * Then the client gets decide* (kanmtransproc.cpp). It keeps the history too: cdecisionhistory.cpp reads the copy that
 * it gives.
 */
void CManager::ZenkakuteiProc()
{
	short last;
	short i;
	short num;
	int isRireki = 0;
	int expanded = 0; /* the phrase of the history has become the phrases that it was made of */
	int isReverseUndo = 0;
	int isSpace = 0; /* it has no reading */

	if ((inputState == INPUT_CONVERTED || inputState == INPUT_JIKOHO)
	    && engine->curBunsetu->hyokiNo & HYOKINO_RIREKI && engine->bunsetuNum == 1 && !engine->bunsetuStart) {
		isRireki = 1;
		if (engine->curBunsetu->reverseUndo & 1) {
			isReverseUndo = 1;
			if (!kohoCur)
				decideKind = DECIDEKIND_SAME;
			if (engine->curYomiPos[1] == 1 && engine->yomi[0] == ' ')
				isSpace = 1;
		} else {
			decideKind = DECIDEKIND_HISTORY;
		}
		expanded = DecHisWordExpand();
	}
	if (inputState == INPUT_READING && KomagireFuzokugo())
		inputState = INPUT_CONVERTED;
	if (inputState == INPUT_READING && KoteiFuzokugo())
		inputState = INPUT_CONVERTED;
	if (inputState <= INPUT_READING)
		engine->bunsetuNum = 0;
	GakuAllProc();
	engine->preGaku = 0;
	last = engine->bunsetuStart + engine->bunsetuNum - 1;
	if (engine->bunsetuNum > 0 && last < GAKU_BUNSETU_MAX) {
		if (engine->gakuFlag[last] & GAKU_CAT)
			engine->preGaku |= PREGAKU_CAT;
		/*
		 * NOTE: bug: must be ~(GAKU_CAT | GAKU_TANGO), as in BlsiftGaku(): after a word that the user has
		 * chosen, the pair with the next one is not learnt.
		 */
		if (!(engine->gakuFlag[last] & GAKU_TANGO))
			engine->preGaku |= PREGAKU_WORD;
	}
	num = engine->bunsetuStart + engine->bunsetuNum;
	for (i = 0; i < num; i++)
		analysis->SepProofRead(PRF_CORRECT, i, 0);
	Set_UnDecisionBuf();
	Set_DecisionBuf(bunsetuNum);
	Set_KAIDecisionBuf(engine->decEnable);
	PreKakuSet();
	if (isRireki /* redundant as written */ && expanded && isReverseUndo) {
		ResultRound1Bunsetu(0, 0);
		engine->curBunsetu->hyokiSize = engine->decideHyokiSize;
		engine->curBunsetu->fuzoLen = 0;
		engine->curBunsetu->katuGobiLen = 0;
		engine->curHyokiPos[1] = engine->decideHyokiSize;
		SetSotoWordInfoAll(0);
	}
	decideSize = engine->decideHyokiSize;
	decideYomiLen = engine->decideYomiLen;
	engine->yomiLen = 0;
	UndoSav();
	TbrSet();
	if (isSpace && isReverseUndo && isRireki) /* redundant as written: isSpace is enough */
		undoState = UNDO_NONE;
}

/* Makes phrases also of the part of the reading that is not converted. */
void CManager::Set_UnDecisionBuf()
{
	short start;

	bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	yomiLen = engine->yomiStart + engine->yomiLen;
	romajiLen = engine->romajiStart + engine->romajiLen;
	hyokiSize = engine->hyokiStart + engine->hyokiSize;
	decideYomiLen = engine->yomiStart;
	decideSize = engine->hyokiStart;
	decideNum = engine->bunsetuStart;
	if (inputState == INPUT_KUGIRI)
		KbstcSet18(0, kugiriYomiEnd);
	if (inputState != INPUT_NONE && inputState != INPUT_READING) {
		decideNum += engine->bunsetuNum;
		decideYomiLen += engine->yomiPos[decideNum];
		decideSize += engine->hyokiPos[decideNum];
	}
	if (inputLen && engine->henkanMode == HENKANMODE_AUTO) {
		if (engine->kanMode & YOMI_ALPHA)
			YomiPut();
		else
			YomiAmri();
	}
	if (inputState == INPUT_READING
	    || (engine->henkanMode == HENKANMODE_AUTO && engine->yomiPos[bunsetuNum] != engine->yomiLen
	        && inputState != INPUT_KUGIRI)) {
		if (engine->kanMode & YOMI_ALPHA)
			YomiPut();
		else
			YomiAmri();
		start = 0;
		if (engine->henkanMode == HENKANMODE_AUTO)
			start = decideYomiLen - engine->yomiStart;
		KbstcSet18(start, engine->yomiLen);
	}
	decideRomajiLen = engine->romajiStart + engine->romajiLen;
	bunsetuNum = decideNum;
}

/*
 * Makes phrases of the characters from `start` to `end`, as they are: another one begins where the fixed ones (kotei)
 * begin or end, and at the cursor if the user is changing where the phrase ends.
 */
void CManager::KbstcSet18(short start, short end)
{
	short size;
	short top;
	short fixedNum;
	short num;
	short len;
	short total = 0; /* set, never read */
	short totalSize = 0; /* set, never read */
	short i;

	while (start < end && decideNum < BUNSETU_MAX) {
		fixedNum = num = 0;
		for (top = start; start < end; start++) {
			if (inputState == INPUT_KUGIRI && cursor == start && top != start)
				break;
			if (engine->yomiAttr[start] & YOMI_FIXED) {
				if (num)
					break;
				else
					fixedNum++;
			} else {
				if (fixedNum)
					break;
				else
					num++;
			}
		}
		if (num || fixedNum) { /* redundant as written */
			len = num ? num : fixedNum;
			decideNum++;
			decideYomiLen += len;
			total += len;
			decideBunAttr[decideNum] = engine->yomiAttr[top];
			engine->inhyget_w(top, len, engine->decideHyoki, &size);
			size *= 2;
			if (engine->bunsetuNum && inputState == INPUT_KUGIRI) {
				for (i = engine->bunsetuNum; i >= 0; i--) {
					engine->yomiPos[i + decideNum + 1] = engine->yomiPos[i + decideNum] + len;
					engine->hyokiPos[i + decideNum + 1] = engine->hyokiPos[i + decideNum] + size;
				}
				copynum_w(engine->hyokiSize / sizeof(unsigned short),
				    (unsigned short *)(engine->hyokiBuf + decideSize),
				    (unsigned short *)(engine->hyokiBuf + (decideSize + size)));
				/*
				 * NOTE: bug: must be engine->bunsetu, decideNum counts from the beginning of the text:
				 * if the current phrase is not the first one, the data of those after it do not move.
				 */
				copynum(engine->bunsetuNum * sizeof(HTBL2), &engine->curBunsetu[i + decideNum],
				    &engine->curBunsetu[i + decideNum + 1]);
			}
			copynum(size, engine->decideHyoki, engine->hyokiBuf + decideSize);
			engine->yomiPos[decideNum] =
			    decideYomiLen - (engine->yomiPos[engine->bunsetuStart] - engine->yomiPos[0]);
			decideSize += size;
			totalSize += size;
			engine->hyokiPos[decideNum] =
			    decideSize - (engine->hyokiPos[engine->bunsetuStart] - engine->hyokiPos[0]);
			engine->bunsetu[decideNum - 1].hyokiSize = size;
			engine->bunsetu[decideNum - 1].fuzoLen = 0;
			engine->bunsetu[decideNum - 1].katuGobiLen = 0;
			SetSotoWordInfoAll(decideNum - 1);
		}
	}
}

/*
 * The reading that is decided can be only the attached words (fuzokugo) of the phrase that was decided before it: then
 * convert it, together with that phrase.
 */
int CManager::KomagireFuzokugo()
{
	int i;
	int found = 0;
	int hasSign = 0; /* set, never read */
	const int orgMode = engine->komagireMode;
	short n;
	const short max = FUZOKUGO_TRY_MAX;

	if (engine->yomiLen <= 0 || !engine->decEnable || engine->bunsetuStart)
		return 0;
	for (i = 0; i < engine->yomiLen; i++) {
		if (engine->yomiAttr[i] & YOMI_FIXED)
			return 0;
		if (engine->yomi[i] < KANA_WO || engine->yomi[i] > KANA_HANDAKUTEN) {
			const unsigned char c = engine->yomi[i];

			if (i != engine->yomiLen - 1 || (c != KANA_TOUTEN && c != KANA_KUTEN && c != ',' && c != '.'))
				return 0;
			hasSign = 0;
		}
	}
	engine->komagireMode = KOMAGIRE_FORCE;
	engine->bunsetuNum = 0;
	engine->hyokiSize = 0;
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	SetKnblst(0);
	SetKnyest(0);
	engine->anlYomiEnd = engine->yomiLen;
	for (n = 0; n < max; n++) {
		const short res = SepamainCall(PARAMODE_ALL, 0);

		if (res & SEPRES_BUNSETU) {
			short len;

			if (res & SEPRES_END && engine->fuzoFirst && engine->fuzoFirstLen > 0) {
				engine->inhyget_w(0, engine->yomiLen, engine->outHyoki, &len);
				if (len * 2 == engine->outHyokiSize) {
					found = 1;
					Xxstc();
				} else {
				}
			}
			break;
		}
		if (res & SEPRES_END)
			break;
	}
	if (n >= max) {
	}
	engine->komagireMode = orgMode;
	return found;
}

/*
 * The reading that is decided can be characters that are not to be converted (kotei), and then their attached words:
 * they become one phrase, if its text is as long as the reading.
 */
int CManager::KoteiFuzokugo()
{
	int i;
	int found = 0;
	int hasSign = 0; /* set, never read */
	short n;
	const short max = FUZOKUGO_TRY_MAX;

	if (engine->yomiLen <= 0 || !(engine->yomiAttr[0] & YOMI_FIXED) || engine->bunsetuStart)
		return 0;
	for (i = 0; i < engine->yomiLen; i++) {
		if (!(engine->yomiAttr[i] & YOMI_FIXED))
			break;
	}
	if (!i || i >= engine->yomiLen)
		return 0;
	for (; i < engine->yomiLen; i++) {
		if (engine->yomiAttr[i] & YOMI_FIXED)
			return 0;
		if (engine->yomi[i] < KANA_WO || engine->yomi[i] > KANA_HANDAKUTEN) {
			const unsigned char c = engine->yomi[i];

			if (i != engine->yomiLen - 1 || (c != KANA_TOUTEN && c != KANA_KUTEN && c != ',' && c != '.'))
				return 0;
			hasSign = 0;
		}
	}
	engine->bunsetuNum = 0;
	engine->hyokiSize = 0;
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	SetKnblst(0);
	SetKnyest(0);
	engine->anlYomiEnd = engine->yomiLen;
	for (n = 0; n < max; n++) {
		const short res = SepamainCall(PARAMODE_ALL, 0);

		if (res & SEPRES_BUNSETU) {
			short len;

			if (res & SEPRES_END) {
				engine->inhyget_w(0, engine->yomiLen, engine->outHyoki, &len);
				if (len * 2 == engine->outHyokiSize) {
					found = 1;
					Xxstc();
				} else {
				}
			}
			break;
		}
		if (res & SEPRES_END)
			break;
	}
	if (n >= max) {
	}
	return found;
}

/* Learns all that there is to learn. */
void CManager::GakuAllProc()
{
	int isUser = 0;
	short kugiri;

	if (!engine->bunsetuNum && !engine->bunsetuStart)
		return;
	if (inputState == INPUT_READING)
		ClearGakuTbl(0);
	gakuKugiri |= orgYomiLen && engine->curYomiPos[1] != orgYomiLen ? KUGIRI_NEXT : 0;
	if (engine->bunsetuNum == 1) {
		if (gakuKugiri & KUGIRI_NEXT)
			isUser = 1;
		gakuKugiri &= 1;
	}
	if ((engine->bunsetuNum == 1 || fukugoPre) && FukuKakChk(0)) {
		gakuKugiri = 1;
		SetCatLearnK(1);
	} else if (FukuPreChk()) {
		gakuKugiri = KUGIRI_NEXT;
		SetCatLearnK(0);
	} else if (FukuKakChk(1)) {
		gakuKugiri = KUGIRI_NEXT;
		SetCatLearnK(0);
	}
	if (gakuKugiri & KUGIRI_NEXT) {
		kugiri = gakuKugiri;
		gakuKugiri &= 1;
		SetGakuInfo(0);
		gakuKugiri = kugiri - 1;
		SetGakuInfo(1);
	} else {
		if (isUser)
			gakuUser = 1;
		SetGakuInfo(0);
	}
	GakuMainKawa(engine->bunsetuStart + engine->bunsetuNum);
}

/* Keeps what UndoProc() needs. */
void CManager::UndoSav()
{
	if (!engine->yomiLen) {
		undoRomajiLen = engine->decideRomajiLen - engine->romajiStart;
		undoBunsetuNum = engine->decideNum - engine->bunsetuStart;
		undoAnlStart = GetKnblst();
		undoAnlReadStart = GetKnyest();
		undoHyokiSize = engine->decideHyokiSize - engine->hyokiStart;
		undoBstSiftReq = bstSiftReq;
		undoHyokiStart = engine->hyokiStart;
		undoYomiStart = engine->yomiStart;
		undoRomajiStart = engine->romajiStart;
		undoBunsetuStart = engine->bunsetuStart;
		undoYomiEnd = engine->decideYomiLen;
		reverseUndoState = UNDO_SAVED;
	}
	copynum(sizeof(undoChar[0]), engine->decideHyoki, undoChar);
	undoInputState = inputState;
	undoState = UNDO_SAVED;
}

void CManager::JikohoInit()
{
	kohoCur = 0;
	kohoTop = kohoEnd = 0;
	sepaNextReq = 0;
	kohoNum = 0;
}

/* Notes what is to be learnt of the current phrase (n = 0) or of the one after it. */
void CManager::SetGakuInfo(short n)
{
	register short i;
	register short flag = 0;
	short num;
	short no;

	if (engine->bunsetuStart + n >= GAKU_BUNSETU_MAX) {
		gakuKugiri = 0;
		goto end;
	}
	no = engine->bunsetuStart + n;
	if (gakuKugiri) {
		if (inputState <= INPUT_READING || inputState == INPUT_KOHO || inputState == INPUT_KUGIRI) {
			gakuKugiri = 0;
			goto end;
		}
		num = engine->bunsetuStart + engine->bunsetuNum;
		if (num > GAKU_BUNSETU_MAX)
			num = GAKU_BUNSETU_MAX;
		for (i = 0; i < num; i++)
			engine->gakuFlag[i] &= ~GAKU_CAT_CANCEL;
		flag |= gakuKugiri | GAKU_KUGIRI;
		if (fukugoOn) {
			flag |= GAKU_FUKUGO;
		} else if (gakuKugiri < GAKU_JOINED) { /* redundant as written */
			if (gakuKugiri == 1 && n == 0) {
				engine->gakuTangokanLen[no] = prevOrgTangokanLen;
				engine->gakuWordLenMax[no] = prevOrgWordLenMax;
			} else {
				engine->gakuTangokanLen[no] = orgTangokanLen;
				engine->gakuWordLenMax[no] = orgWordLenMax;
			}
		}
		if (engine->catGak2.set)
			flag |= GAKU_CAT_CANCEL;
	}
	if (n == 0) {
		if (inputState == INPUT_ATOHEN_KANA || inputState == INPUT_ATOHEN_ALPHA
		    || inputState == INPUT_ATOHEN_HAN)
			flag |= GAKU_ATO;
		if (kohoCur) {
			BunGakuSameChk();
			if (engine->jikoho[kohoCur].hyokiNo == HYOKINO_MITOUROKU
			    && ((engine->jikoho[kohoCur].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI
			        || (engine->jikoho[kohoCur].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
			            == ANLHIN_AUTO_KATA
			        || (engine->jikoho[kohoCur].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
			            == ANLHIN_AUTO_HIRA))
				flag |= GAKU_ATO;
			else
				flag |= GAKU_TANGO;
			flag |= GAKU_CAT;
			engine->gakuYomiLen[engine->bunsetuStart] = engine->curYomiPos[1] - engine->jikoho[0].fuzoLen;
		}
		if (gakuUser) {
			flag |= GAKU_USER;
			gakuUser = 0;
		}
		if (inputState == INPUT_KOHO) {
			SetSotoWordInfo(engine->bunsetuStart);
		} else if (engine->activeDicNo != engine->systemDicNo) {
			SetOtherDicWordInfo(engine->bunsetuStart);
			if (engine->bunsetuStart < GAKU_BUNSETU_MAX) /* redundant as written */
				engine->gakuDicNo[engine->bunsetuStart] = engine->activeDicNo;
		}
	}
	if (flag)
		engine->gakuFlag[no] = flag;
end:;
}

/* The user has chosen a word for the same reading in another phrase too: only the last choice is learnt. */
void CManager::BunGakuSameChk()
{
	register short i;
	register short num;
	unsigned char word[PREBUNSETU_YOMI_MAX + 1];
	unsigned char otherWord[PREBUNSETU_YOMI_MAX + 1];
	unsigned char len;
	unsigned char otherLen;
	short dicNo;

	len = engine->curYomiPos[1] - engine->curBunsetu->fuzoLen;
	if (len <= PREBUNSETU_YOMI_MAX) {
		copynum(len, engine->yomi, word);
		word[len] = 0;
	}
	num = engine->bunsetuStart + engine->bunsetuNum;
	if (num > GAKU_BUNSETU_MAX)
		num = GAKU_BUNSETU_MAX;
	for (i = 0; i < num; i++) {
		dicNo = engine->gakuDicNo[i];
		if (engine->gakuFlag[i] & GAKU_TANGO && dicNo == engine->activeDicNo && i != engine->bunsetuStart) {
			otherLen = engine->yomiPos[i + 1] - engine->yomiPos[i] - engine->bunsetu[i].fuzoLen;
			if (otherLen == len && otherLen <= PREBUNSETU_YOMI_MAX) {
				copynum(otherLen, engine->yomiBuf + (engine->yomiPos[i] - engine->yomiPos[0]),
				    otherWord);
				otherWord[otherLen] = 0;
			} else {
				otherLen = 0xFF;
			}
			if (otherLen != 0xFF && !yystrcmp(word, otherWord))
				engine->gakuFlag[i] &= ~GAKU_TANGO;
		}
	}
}

/* The candidate `no` becomes the word of the current phrase. */
void CManager::SetKoho2WordInfo(short no)
{
	engine->bunsetu[engine->bunsetuStart].hyokiSize = engine->jikoho[no].hyokiSize;
	engine->bunsetu[engine->bunsetuStart].fuzoLen = engine->jikoho[no].fuzoLen;
	engine->bunsetu[engine->bunsetuStart].hyokiNo = engine->jikoho[no].hyokiNo;
	engine->bunsetu[engine->bunsetuStart].route = engine->jikoho[no].route;
	engine->bunsetu[engine->bunsetuStart].katuGobiLen = engine->jikoho[no].katuGobiLen;
	engine->bunsetu[engine->bunsetuStart].kakari = engine->jikoho[no].kakari;
	copynum(sizeof(engine->jikoho[no].hinsi), engine->jikoho[no].hinsi,
	    engine->bunsetu[engine->bunsetuStart].hinsi);
	engine->bunsetu[engine->bunsetuStart].imiSize = engine->jikoho[no].imiSize;
	copynum(engine->jikoho[no].imiSize,
	    engine->jikohoText + (engine->jikoho[no].textPos + engine->jikoho[no].hyokiSize),
	    engine->bunsetu[engine->bunsetuStart].imi);
	engine->bunsetu[engine->bunsetuStart].bunyaSize = engine->jikoho[no].bunyaSize;
	copynum(engine->jikoho[no].bunyaSize, engine->jikoho[no].bunya, engine->bunsetu[engine->bunsetuStart].bunya);

	unsigned short *const cmnt = new unsigned short[CMNT_LEN_MAX + 1];

	cmnt[0] = 0;
	if (engine->jikoho[no].cmntLen) {
		copynum_w(engine->jikoho[no].cmntLen,
		    (unsigned short *)(engine->jikohoText
		        + (engine->jikoho[no].textPos + engine->jikoho[no].hyokiSize + engine->jikoho[no].imiSize)),
		    cmnt);
		cmnt[engine->jikoho[no].cmntLen] = 0;
	}
	cmntManager->updateCmnt(engine->bunsetuStart, cmnt);
	delete cmnt; /* an array, without delete[] */
}

/* The word is of another set of dictionaries. */
void CManager::SetOtherDicWordInfo(short no)
{
	engine->bunsetu[no].hyokiNo |= HYOKINO_OTHER_DIC;
}

/* The phrase is a form that a key gave after the conversion (ato henkan). */
void CManager::SetAthenWordInfo(short no)
{
	engine->bunsetu[no].hyokiNo = HYOKINO_SOTO;
	engine->bunsetu[no].tangokanLen = engine->bunsetu[no].wordLenMax = 0;
	engine->bunsetu[no].bunyaSize = 0;
	engine->bunsetu[no].bunyaSet = 0;
	engine->bunsetu[no].imiSize = 0;
	engine->bunsetu[no].fuzoLen = engine->bunsetu[no].katuGobiLen = 0;
	setSotoWordInfoHinsi(no);
}

/* The phrase does not come from the dictionaries (soto = outside). */
void CManager::SetSotoWordInfoLight(short no)
{
	engine->bunsetu[no].hyokiNo = HYOKINO_NO_DIC;
	engine->bunsetu[no].bunyaSize = 0;
	engine->bunsetu[no].bunyaSet = 0;
	engine->bunsetu[no].imiSize = 0;
	engine->bunsetu[no].fuzoLen = engine->bunsetu[no].katuGobiLen = 0;
}

void CManager::SetSotoWordInfo(short no)
{
	engine->bunsetu[no].hyokiNo = HYOKINO_NO_DIC;
	engine->bunsetu[no].tangokanLen = engine->bunsetu[no].wordLenMax = 0;
	engine->bunsetu[no].bunyaSize = 0;
}

void CManager::SetSotoWordInfoAll(short no)
{
	SetSotoWordInfo(no);
	engine->bunsetu[no].bunyaSize = 0; /* redundant as written */
	engine->bunsetu[no].bunyaSet = 0;
	engine->bunsetu[no].imiSize = 0;
	engine->bunsetu[no].fuzoLen = engine->bunsetu[no].katuGobiLen = 0;
	setSotoWordInfoHinsi(no);
}

/* Its part of speech: a numeral if there are only digits, or a noun that can be a verb with "suru". */
void CManager::setSotoWordInfoHinsi(short no)
{
	int i;

	m0string(engine->bunsetu[no].hinsi, sizeof(engine->bunsetu[no].hinsi));
	/*
	 * NOTE: bug: must be engine->yomi, the positions count from the current phrase: if that is not the first one,
	 * the characters are others.
	 */
	for (i = engine->yomiPos[no]; i < engine->yomiPos[no + 1]; i++) {
		if (!IS_DIGIT(engine->yomiBuf[i]))
			break;
	}
	if (i < engine->yomiPos[no + 1]) {
		engine->bunsetu[no].hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
		engine->bunsetu[no].hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
	} else {
		engine->bunsetu[no].hinsi[HINPOS_MEISHI] = ANLHIN_SUSHI;
	}
}

/* The same for a phrase that is decided. */
void CManager::SetSotoDECWordInfo(short no)
{
	engine->decideBunsetu[no].hyokiNo = HYOKINO_NO_DIC;
	/* wordLenMax is that of the other table, but it only goes where nothing reads it. */
	engine->decideBunsetu[no].tangokanLen = engine->bunsetu[no].wordLenMax = 0;
	engine->decideBunsetu[no].bunyaSize = 0;
	engine->decideBunsetu[no].fuzoLen = engine->decideBunsetu[no].katuGobiLen = 0;
}

/* The analysis goes on after the phrase before `no`. */
void CManager::KakariReport(short no)
{
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	if (no <= 0)
		analysis->sepainit(SEPAINIT_KAKARI, 0, 0);
	else
		analysis->sepainit(SEPAINIT_KAKARI, engine->bunsetu[no - 1].kakari, engine->bunsetu[no - 1].route);
}

/* The same after a form given by a key, that is a noun. */
void CManager::AthenKakariReport()
{
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	analysis->sepainit(SEPAINIT_MEISHI, 0, 0);
}

/* Takes the first num phrases away from the text, with all that is known of them: CConvertEngine::decide*. */
void CManager::Set_DecisionBuf(short num)
{
	short i;
	short bunsetuSize;
	short top;
	short hyokiTop;
	unsigned char catSize;

	if (!bunsetuNum || bunsetuNum < num)
		return;
	if (engine->bunsetuStart) {
		/* The positions count from the current phrase: now from the beginning. */
		for (i = 0; i <= bunsetuNum; i++) {
			engine->yomiPos[i] += engine->yomiStart;
			engine->hyokiPos[i] += engine->hyokiStart;
		}
		for (i = 0; i <= yomiLen; i++) {
			if (engine->romajiPosBuf[i] != -1) {
				engine->romajiPosBuf[i] += engine->romajiStart;
				engine->romajiPosBuf[i] &= ROMAJIPOS_MASK;
			}
		}
	}

	bunsetuSize = sizeof(HTBL2);
	engine->decideNum = num;
	engine->decideHyokiSize = engine->hyokiPos[num];
	copynum_w(engine->decideHyokiSize / sizeof(unsigned short), (unsigned short *)engine->hyokiBuf,
	    engine->decideHyoki);
	for (i = 0; i <= num; i++) {
		engine->decideYomiPos[i] = engine->yomiPos[i] - engine->yomiPos[0];
		engine->decideHyokiPos[i] = engine->hyokiPos[i] - engine->hyokiPos[0];
		if (i != num) {
			copynum(bunsetuSize, engine->bunsetu + i, engine->decideBunsetu + i);
			decideBunAttr[i + 1] = engine->yomiAttrBuf[engine->decideYomiPos[i]];
		}
	}
	engine->decideYomiLen = engine->yomiPos[num];
	engine->decideRomajiLen = engine->romajiPosBuf[engine->decideYomiLen];
	copynum(engine->decideYomiLen, engine->yomiBuf, engine->decideYomi);
	copynum(engine->decideYomiLen, engine->yomiAttrBuf, engine->decideYomiAttr);
	copynum(engine->decideYomiLen, engine->yomiStateBuf, decideYomiState);
	copynum(engine->decideRomajiLen, engine->romajiBuf, engine->decideRomaji);
	for (i = 0; i <= engine->decideYomiLen; i++)
		engine->decideRomajiPos[i] = engine->romajiPosBuf[i] - engine->romajiPosBuf[0];

	/* What comes after them goes to the beginning of the buffers. */
	engine->yomiLen = yomiLen -= engine->decideYomiLen;
	copynum(yomiLen, engine->yomiBuf + engine->decideYomiLen, engine->yomiBuf);
	copynum(yomiLen, engine->yomiAttrBuf + engine->decideYomiLen, engine->yomiAttrBuf);
	copynum(yomiLen, engine->yomiStateBuf + engine->decideYomiLen, engine->yomiStateBuf);
	engine->romajiLen = romajiLen -= engine->decideRomajiLen;
	copynum(romajiLen, engine->romajiBuf + engine->decideRomajiLen, engine->romajiBuf);
	top = engine->romajiPosBuf[engine->decideYomiLen];
	for (i = 0; i <= yomiLen; i++) {
		engine->romajiPosBuf[i] = engine->romajiPosBuf[i + engine->decideYomiLen];
		if (engine->romajiPosBuf[i] != -1)
			engine->romajiPosBuf[i] -= top;
	}
	if (bunsetuNum == engine->decideNum) {
		bunsetuNum = engine->bunsetuNum = hyokiSize = engine->hyokiSize = 0;
	} else {
		engine->bunsetuNum = bunsetuNum -= engine->decideNum;
		engine->hyokiSize = hyokiSize -= engine->decideHyokiSize;
		copynum_w(hyokiSize / sizeof(unsigned short),
		    (unsigned short *)(engine->hyokiBuf + engine->decideHyokiSize), (unsigned short *)engine->hyokiBuf);
		top = engine->yomiPos[engine->decideNum];
		hyokiTop = engine->hyokiPos[engine->decideNum];
		/*
		 * NOTE: bug: bunsetu2 and bunsetuDaian must move too: the next SepAgain() takes for each phrase the
		 * second candidate of an earlier one. BlsiftMove() and BrsiftMove() leave them where they are, too.
		 */
		for (i = 0; i <= bunsetuNum; i++) {
			engine->yomiPos[i] = engine->yomiPos[i + engine->decideNum] - top;
			engine->hyokiPos[i] = engine->hyokiPos[i + engine->decideNum] - hyokiTop;
			if (i != bunsetuNum)
				copynum(bunsetuSize, engine->bunsetu + (i + engine->decideNum), engine->bunsetu + i);
		}
	}
	BufPtrReset();

	/* One phrase too many, but nothing uses its category. */
	for (i = 0, catSize = 0; i <= num; i++) {
		engine->decideCatSet[i] = engine->catSet[i];
		engine->decideCatPos[i] = engine->catPos[i];
		engine->decideCatTop[i] = engine->catTop[i];
		engine->decideCatTop2[i] = engine->catTop2[i];
		engine->decideCatSize[i] = engine->catSize[i];
		engine->decideCatSize2[i] = engine->catSize2[i];
		if (engine->decideCatSet[i])
			catSize += engine->decideCatSize[i] + engine->decideCatSize2[i];
	}
	copynum_w(catSize / sizeof(unsigned short), (unsigned short *)engine->catHyoki,
	    (unsigned short *)engine->decideCatHyoki);
}

void CManager::Get_DecisionBuf()
{}

/* The last phrase decided before gets the attached words (fuzokugo) that were typed after it. */
void CManager::Set_KAI_LastSave()
{
	const short len = engine->decYomiPos[engine->decBunsetuNum] - engine->decYomiPos[engine->decBunsetuNum - 1];
	const short size = engine->decHyokiPos[engine->decBunsetuNum] - engine->decHyokiPos[engine->decBunsetuNum - 1];

	engine->decYomiLen += engine->fuzoFirstYomiLen - len;
	engine->decHyokiSize += engine->fuzoFirstHyokiSize - size;
	copynum(engine->fuzoFirstYomiLen, engine->fuzoFirstYomi,
	    engine->decYomi + engine->decYomiPos[engine->decBunsetuNum - 1]);
	m0string(engine->decYomiAttr + engine->decYomiPos[engine->decBunsetuNum], engine->fuzoFirstYomiLen - len);
	copynum(engine->fuzoFirstHyokiSize, engine->fuzoFirstHyoki,
	    engine->decHyoki + engine->decHyokiPos[engine->decBunsetuNum - 1]);
	engine->decYomiPos[engine->decBunsetuNum] += engine->fuzoFirstYomiLen - len;
	engine->decHyokiPos[engine->decBunsetuNum] += engine->fuzoFirstHyokiSize - size;
	engine->decBunsetu[engine->decBunsetuNum - 1] = engine->fuzoFirstBunsetu;
}

/*
 * Adds the phrases that are decided now to those that were decided before (CConvertEngine::dec*), that are forgotten if
 * keep is 0. A text that is no longer needed goes away: what comes before the end of the last sentence, and all the
 * old phrases if there is no room.
 */
void CManager::Set_KAIDecisionBuf(short keep)
{
	short no; /* the first phrase to add, */
	short yomiTop; /* where it begins, */
	short hyokiTop;
	short num; /* and what there is from there on */
	short len;
	short size;
	short i;
	short n;
	short decideCatEnd;
	unsigned char c;
	unsigned short w;
	unsigned short decCatEnd;
	unsigned short catSize;
	int addKAI;

	addKAI = 1;
	no = 0;
	if (!keep)
		engine->decBunsetuNum = 0;
	if (IS_NOT_SYSTEM_WORD(engine->decideBunsetu[engine->decideNum - 1].hyokiNo)) {
		/* The mark that ends a sentence can be inside a phrase. A point after a digit is not one. */
		n = 0; /* the points after a digit that come after the mark: the written form has them too */
		for (i = engine->decideYomiLen; i > 0; i--) {
			c = engine->decideYomi[i - 1];
			if (c == '!' || c == '?') {
				break;
			} else if (c == '.' || c == KANA_KUTEN) {
				if (i == 1) {
					break;
				} else {
					c = engine->decideYomi[i - 2];
					if (!IS_DIGIT(c))
						break;
					else
						n++;
				}
			}
		}
		if (i) {
			engine->decBunsetuNum = 0;
			yomiTop = i;
			n++;
			for (i = engine->decideHyokiSize / sizeof(unsigned short); i > 0; i--) {
				w = *(engine->decideHyoki + i - 1);
				if (w == UCS_KUTEN || w == UCS_ZEN('.') || w == UCS_ZEN('!') || w == UCS_ZEN('?'))
					n--;
				if (!n)
					break;
			}
			hyokiTop = i * 2;
			len = engine->decideYomiLen - yomiTop;
			size = engine->decideHyokiSize - hyokiTop;
			if (len) {
				/*
				 * NOTE: bug: also the phrases before the mark: their positions in dec* fall below 0,
				 * and PreKakuSetKAI() can read before decYomi.
				 */
				num = engine->decideNum;
				addKAI = 0;
			} else {
				num = 0;
			}
		} else {
			yomiTop = 0;
			hyokiTop = 0;
			num = engine->decideNum;
			len = engine->decideYomiLen;
			size = engine->decideHyokiSize;
		}
	} else {
		for (i = 1; i <= engine->decideNum; i++) {
			c = engine->decideYomi[engine->decideYomiPos[i] - 1];
			if (c == '!' || c == '?') {
				if (analysis->siji)
					analysis->siji->GetSenkouBuf()->AddDEC(no, i);
				no = i;
			} else if (c == '.' || c == KANA_KUTEN) {
				if (engine->decideYomiPos[i] != 1) {
					c = engine->decideYomi[engine->decideYomiPos[i] - 2];
					if (!IS_DIGIT(c)) {
						if (analysis->siji)
							analysis->siji->GetSenkouBuf()->AddDEC(no, i);
						no = i;
					}
				} else {
					if (analysis->siji)
						analysis->siji->GetSenkouBuf()->AddDEC(no, i);
					no = i;
				}
			}
		}
		if (no) {
			engine->decBunsetuNum = 0;
			yomiTop = engine->decideYomiPos[no];
			hyokiTop = engine->decideHyokiPos[no];
			num = engine->decideNum - no;
			len = engine->decideYomiLen - yomiTop;
			size = engine->decideHyokiSize - hyokiTop;
		} else {
			yomiTop = 0;
			hyokiTop = 0;
			num = engine->decideNum;
			len = engine->decideYomiLen;
			size = engine->decideHyokiSize;
		}
	}

	/* What was decided before stays only if there is room for the written forms of the categories. */
	for (i = no, catSize = 0; i < engine->decideNum; i++) {
		if (engine->decideCatSet[i])
			catSize += engine->decideCatSize[i] + engine->decideCatSize2[i];
	}
	for (i = engine->decBunsetuNum - 1; i >= 0; i--) {
		if (engine->decCatSet[i])
			break;
	}
	if (i < 0)
		decCatEnd = 0;
	else
		decCatEnd = engine->decCatTop2[i] + engine->decCatSize2[i];
	if (decCatEnd + catSize > HYOKI_SIZE_MAX)
		engine->decBunsetuNum = 0;
	/*
	 * The first phrase is attached words (fuzokugo) of the last one decided before: they become one phrase.
	 * NOTE: bug: must be decideYomiPos and decideBunsetu: when only a part is decided, yomiPos and bunsetu already
	 * begin with the phrases after it, and the two stay divided.
	 */
	if (!no && num > 0 && engine->decBunsetuNum > 0 && engine->fuzoFirst
	    && engine->fuzoFirstLen == engine->yomiPos[1] - engine->yomiPos[0]
	    && engine->bunsetu[0].hyokiNo == HYOKINO_NO_TANGO && engine->bunsetu[0].hinsi[NUM_04] & HINSI4_NOT_MEISHI) {
		if (engine->fuzoFirstLen > 0) {
			yomiTop = engine->decideYomiPos[1] - engine->decideYomiPos[0];
			hyokiTop = engine->decideHyokiPos[1] - engine->decideHyokiPos[0];
			no = 1;
		}
		/*
		 * NOTE: bug: must be hyokiTop for decHyokiSize: Set_KAI_LastSave() can write past decHyoki, on
		 * decYomiPos[0], that nothing sets to 0 again.
		 */
		if (engine->decYomiLen + yomiTop > READING_MAX || engine->decHyokiSize + yomiTop > HYOKI_SIZE_MAX) {
			yomiTop = hyokiTop = no = 0;
			engine->decBunsetuNum = 0;
		} else {
			len -= yomiTop;
			size -= hyokiTop;
			num -= no;
			Set_KAI_LastSave();
		}
	}
	engine->fuzoFirst = 0;
	if (!engine->decBunsetuNum)
		engine->decYomiLen = engine->decHyokiSize = 0;
	if (engine->decBunsetuNum
	    && (engine->decBunsetuNum + num > BUNSETU_MAX || engine->decYomiLen + len > READING_MAX
	        || engine->decHyokiSize + size > HYOKI_SIZE_MAX))
		engine->decYomiLen = engine->decHyokiSize = engine->decBunsetuNum = 0;

	copynum(len, engine->decideYomi + yomiTop, engine->decYomi + engine->decYomiLen);
	copynum(len, engine->decideYomiAttr + yomiTop, engine->decYomiAttr + engine->decYomiLen);
	copynum_w(size / sizeof(unsigned short), engine->decideHyoki + hyokiTop / sizeof(unsigned short),
	    (unsigned short *)(engine->decHyoki + engine->decHyokiSize));
	copynum(num * sizeof(HTBL2), engine->decideBunsetu + no, engine->decBunsetu + engine->decBunsetuNum);
	for (i = 1, n = no; i <= num; i++, n++) {
		engine->decYomiPos[engine->decBunsetuNum + i] =
		    engine->decYomiPos[engine->decBunsetuNum] + engine->decideYomiPos[n + 1] - yomiTop;
		engine->decHyokiPos[engine->decBunsetuNum + i] =
		    engine->decHyokiPos[engine->decBunsetuNum] + engine->decideHyokiPos[n + 1] - hyokiTop;
	}
	for (i = engine->decBunsetuNum - 1; i >= 0; i--) {
		if (engine->decCatSet[i])
			break;
	}
	if (i < 0)
		n = 0;
	else
		n = engine->decCatTop2[i] + engine->decCatSize2[i];
	for (i = 0; i < num; i++) {
		engine->decCatSet[engine->decBunsetuNum + i] = engine->decideCatSet[no + i];
		engine->decCatPos[engine->decBunsetuNum + i] = engine->decideCatPos[no + i];
		engine->decCatTop[engine->decBunsetuNum + i] = n + engine->decideCatTop[no + i];
		engine->decCatTop2[engine->decBunsetuNum + i] = n + engine->decideCatTop2[no + i];
		engine->decCatSize[engine->decBunsetuNum + i] = engine->decideCatSize[no + i];
		engine->decCatSize2[engine->decBunsetuNum + i] = engine->decideCatSize2[no + i];
	}
	for (i = num - 1; i >= 0; i--) {
		if (engine->decideCatSet[i])
			break;
	}
	if (i < 0)
		decideCatEnd = 0;
	else
		decideCatEnd = engine->decideCatTop2[i] + engine->decideCatSize2[i];
	/* decideCatEnd is where the categories end, not where those of `no` begin, but nothing reads decCatHyoki. */
	copynum_w(catSize / sizeof(unsigned short), (unsigned short *)(engine->decideCatHyoki + decideCatEnd),
	    (unsigned short *)(engine->decCatHyoki + n));
	engine->decBunsetuNum += num;
	engine->decYomiLen += len;
	engine->decHyokiSize += size;
	if (analysis->siji && addKAI)
		analysis->siji->GetSenkouBuf()->AddKAI(engine->decBunsetuNum - num, engine->decBunsetuNum);
}

/* Gives the last phrase that was decided to the analysis, as the one before the reading. */
void CManager::PreKakuSet()
{
	PreKakuSetKAI(engine->decBunsetuNum - 1);
	if (engine->decEnable != PREKAKU_WORD)
		engine->preGaku = 0;
	if (!engine->decEnable) {
		fukugoOn = fukugoPre = 0;
		gakuKugiri = 0;
	}
}

void CManager::PreKakuSetKAI(short no)
{
	register short pos;
	register short len;

	SetPreKakuFlg(PREKAKU_NONE);
	if (no < 0 || engine->decBunsetuNum - 1 < no)
		return;
	pos = engine->decYomiPos[no];
	len = engine->decYomiPos[no + 1] - pos;
	if (len <= PREBUNSETU_YOMI_MAX) {
		engine->preKaku.yomiLen = len;
		copynum(len, engine->decYomi + pos, engine->preKaku.yomi);
		copynum(len, engine->decYomiAttr + pos, engine->preKaku.yomiAttr);
		pos = no;
		engine->preKaku.hyokiNo = engine->decBunsetu[pos].hyokiNo;
		engine->preKaku.hyokiSize = engine->decBunsetu[pos].hyokiSize;
		engine->preKaku.fuzoLen = engine->decBunsetu[pos].fuzoLen;
		copynum(engine->preKaku.hyokiSize, engine->decHyoki + engine->decHyokiPos[pos], engine->preKaku.hyoki);
		copynum(sizeof(engine->preKaku.hinsi), engine->decBunsetu[pos].hinsi, engine->preKaku.hinsi);
		engine->preKakari = engine->decBunsetu[pos].kakari;
		engine->preRoute = engine->decBunsetu[pos].route;
		if (engine->decYomiLen) {
			if (IS_NOT_SYSTEM_WORD(engine->preKaku.hyokiNo))
				SetPreKakuFlg(PREKAKU_YOMI);
			else
				SetPreKakuFlg(PREKAKU_WORD);
		}
	}
	if (engine->decEnable != PREKAKU_WORD) {
		mstring(engine->preKaku.hinsi, sizeof(engine->preKaku.hinsi), 0);
		engine->preKakari = engine->preRoute = 0;
	}
}

/* Learns the first num phrases. */
void CManager::GakuMainKawa(short num)
{
	if (!analysis->GakuMain(num))
		modmsg();
}

/* Whether the current phrase begins a compound word (fukugo): 1, or fukugoPre says what can come after it. */
int CManager::FukuPreChk()
{
	HTBL2 *word;
	HTBL *koho;
	short kind;

	fukugoOn = fukugoPre = 0;
	if (gakuKugiri)
		goto end;
	if (inputState <= INPUT_READING || inputState == INPUT_KOHO || inputState == INPUT_KUGIRI)
		goto end;
	word = &engine->bunsetu[engine->bunsetuStart];
	koho = 0;
	if (kohoCur)
		koho = engine->jikoho;
	kind = analysis->FukuPreChkCore(word, koho);
	switch (kind) {
	case FUKUPRE_NONE:
		break;
	case FUKUPRE_OK:
		fukugoOn = 1;
		break;
	default:
		fukugoPre = kind;
	}
end:
	return fukugoOn;
}

/* Whether the current phrase, or the next one, makes a compound word with the one before it: fukugoPre. */
int CManager::FukuKakChk(short next)
{
	HTBL2 *word;
	HTBL *koho;

	fukugoOn = 0;
	if (!fukugoPre)
		goto end;
	if (inputState <= INPUT_READING || inputState == INPUT_KOHO || inputState == INPUT_KUGIRI)
		goto end;
	if (!next) {
		word = &engine->bunsetu[engine->bunsetuStart];
		koho = 0;
		if (kohoCur)
			koho = engine->jikoho;
	} else {
		word = &engine->bunsetu[engine->bunsetuStart + 1];
		koho = 0;
	}
	fukugoOn = analysis->FukuKakuChkCore(word, koho, fukugoPre);
end:
	fukugoPre = FUKUPRE_NONE;
	return fukugoOn;
}
