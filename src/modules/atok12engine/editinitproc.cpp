/*
 * CManager: the functions of the keys while a text is typed and converted. The conversions that can use the history of
 * the decisions have three methods: *MainPreProc() for the key, that may ask the client for the history
 * (PACK_ASK_HISTORY), *MainProc() for the answer, and *Proc() that does the work.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "funcno.h"
#include "kana.h"
#include "mstrlen.h"

#define KOHO_LIST_MIN 3 /* with fewer candidates there is no list */

#define INPUT_MAX_AUTO 70 /* with the automatic conversion */
#define INPUT_LETTER_MAX 32 /* the letters that are not yet kana */

void CManager::EditInitProc()
{
	SetInpMax();
	TransInit();
}

/* Before the function of a key, or a character. */
void CManager::EditPreProc()
{
	packKind = PACK_NONE;
	kigouReturn = KIGOURETURN_NONE;
	if (fno != FNO_UNDO) {
		decidePart = DECIDEPART_ALL;
		if (undoDecided == 0 || fno != FNO_CHAR) {
			undoDecided = 0;
			undoState = UNDO_NONE;
		}
	}
	orgKey = key;
	KeyConve();
	prevDicSwitched = dicSwitched;
	dicSwitched = 0;
}

/* After it: status follows inputState, and what the keys before have begun ends, if this one does not go on with it. */
void CManager::EditAfterProc()
{
	if (status == STATUS_INPUT || status == STATUS_CONVERSION) {
		if (inputState == INPUT_NONE)
			status = STATUS_INPUT;
		else
			status = STATUS_CONVERSION;
	}
	if (inputState != INPUT_ATOHEN_KANA && inputState != INPUT_ATOHEN_ALPHA && inputState != INPUT_ATOHEN_HAN) {
		atHenCase = 0;
		atHenKind = 0;
		atHenPart = 0;
	}
	if (inputState != INPUT_ATOHEN_HAN)
		prevAtHenKind = 0;
	if (kigouReturn)
		status = STATUS_KIGOU_CALLED; /* redundant as written */
	if (errMesShown) {
		SysDisp();
		errMesShown = 0;
	}
	key = orgKey;
	/* The key before used another set of dictionaries: that of the user comes back. */
	if (prevDicSwitched == 1 && !dicSwitched) {
		DicFileClose();
		if (engine->activeDicNo != engine->systemDicNo)
			engine->activeDicNo = setActiveDicNo(engine->systemDicNo);
	}
	if (decHisOn && inputState != INPUT_CONVERTED && inputState != INPUT_KOHO && inputState != INPUT_JIKOHO)
		DeInitDecHisReplicaCall();
	/* Any key but these ends the English word that a capital letter has begun. */
	if (shiftEijiOn && fno != FNO_CHAR && fno != FNO_BACKSPACE && fno != FNO_DELETE && fno != FNO_RIGHT
	    && fno != FNO_LEFT && fno != FNO_TAIL && fno != FNO_HEAD && fno != FNO_COMPLEMENT && fno != FNO_ALL_KOHO
	    && fno != FNO_YOMI_ERROR) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}

void CManager::EditMojiProc()
{
	if (inputState == INPUT_NONE)
		Main1MojiProc();
	else if (inputState == INPUT_KUGIRI)
		return;
	else
		Main2MojiProc();
}

/* A character, when nothing is typed. */
void CManager::Main1MojiProc()
{
	if (MojiUnchangeCheck(orgKey)) {
		if (keyAgain)
			DBCrtn(key & 0xFF);
		else
			packKind = PACK_THROW;
	} else if ((short)(key & 0xFF) == ' ') {
		DBCrtn(UCS_SPACE);
	} else {
		inputState = INPUT_READING;
		reverseUndoState = UNDO_NONE;
		MojiProc();
	}
}

/* Whether the key goes to the program as it is. */
int CManager::MojiUnchangeCheck(unsigned short key)
{
	int unchange = 0;

	if ((unsigned short)(key & 0xFF) == ' ') {
		if (key & (KEYCODE_SHIFT | KEYCODE_CONTROL | KEYCODE_ALT)) {
			unchange = 1;
		} else if (koteMode) {
			if (koteMode & YOMI_HAN)
				unchange = 1;
		} else if (!CheckAttrKind(engine->kanMode, spaceResultKinds)) {
			unchange = 1;
		}
	} else if (tenKeyInputOn && key & KEYCODE_TENKEY && (key & 0xFF) != '\\') {
		unchange = 1;
	}
	return unchange;
}

/*
 * A character after the others. In the list of the candidates a digit chooses one, but not if the client shows the list
 * by itself (GUIDE_KOHO).
 */
void CManager::Main2MojiProc()
{
	if (inputState == INPUT_JIKOHO && (guide == GUIDE_NONE || !(guide & GUIDE_KOHO)) && key > '0'
	    && key <= '0' + kohoEnd - kohoTop) {
		kohoCur = kohoTop + key - '1';
		JikohoDsp();
		key = 0;
		if (engine->bunsetuStart) {
			if (engine->bunsetuNum > 1) {
				BlsiftMove(engine->bunsetuStart + 1);
				engine->bunsetuStart++;
			}
			inputState = INPUT_CONVERTED;
			SysDisp();
		} else {
			KakuteiBun(1);
		}
	} else {
		MojiProc();
	}
}

void CManager::CnvMainPreProc()
{
	if (inputState == INPUT_CONVERTED && !IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo) && engine->abbrevKohoOn
	    && kohoNum == 0 && !decHisOn) {
		resultKind = RESULT_CONVERSION;
		packKind = PACK_ASK_HISTORY;
		SaveDicPtrCnt();
	} else {
		CnvProc();
		SaveDicPtrCnt();
	}
}

void CManager::CnvMainProc(void *history, void *arg)
{
	InitDecHisReplica(history, arg);
	if (!decHisOn)
		resultKind = RESULT_NONE;
	CnvProc();
}

void CManager::CnvProc()
{
	if (inputState == INPUT_READING) {
		HenProc(engine->henkanMode);
	} else if (inputState == INPUT_CONVERTED) {
		if (IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo) && !(engine->curBunsetu->hyokiNo & HYOKINO_RIREKI))
			XhenProc();
		else
			NextHenProc();
	} else if (inputState == INPUT_JIKOHO) {
		NextHenProc();
	} else if (inputState == INPUT_KOHO) {
		NextHenProc();
	} else if (inputState == INPUT_KUGIRI) {
		KgHenProc();
	} else {
		XhenProc();
	}
}

void CManager::CnvPrevMainPreProc()
{
	if (inputState == INPUT_CONVERTED && !IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo) && engine->abbrevKohoOn
	    && kohoNum == 0 && !decHisOn) {
		resultKind = RESULT_CONVERSION_PREV;
		packKind = PACK_ASK_HISTORY;
		SaveDicPtrCnt();
	} else {
		CnvPrevProc();
		SaveDicPtrCnt();
	}
}

void CManager::CnvPrevMainProc(void *history, void *arg)
{
	InitDecHisReplica(history, arg);
	if (!decHisOn)
		resultKind = RESULT_NONE;
	CnvPrevProc();
}

void CManager::CnvPrevProc()
{
	if (inputState == INPUT_CONVERTED) {
		if (IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo)
		    && !(engine->curBunsetu->hyokiNo & HYOKINO_RIREKI)) {
			XhenProc();
		} else {
			NextHenProc();
			if (kohoNum > 1) {
				kohoCur = kohoNum - 1;
				JikohoDsp();
			}
		}
	} else if (inputState == INPUT_JIKOHO) {
		PrevHen();
	} else if (inputState == INPUT_KOHO) {
		PrevHen();
	} else {
		CnvProc();
	}
}

void CManager::CnvZCandMainPreProc()
{
	if (guide == GUIDE_KOHO_ALL)
		goto end;
	if (!(extMl3 & EXTML3_KOHO_ALL)) {
		CnvProc();
		goto end;
	}
	if (engine->abbrevKohoOn && kohoNum == 0 && !decHisOn) {
		resultKind = RESULT_ALL_KOHO;
		packKind = PACK_ASK_HISTORY;
		SaveDicPtrCnt();
		return;
	}
	CnvZCandProc();
	if (shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
end:
	SaveDicPtrCnt();
}

void CManager::CnvZCandMainProc(void *history, void *arg)
{
	InitDecHisReplica(history, arg);
	if (!decHisOn)
		resultKind = RESULT_NONE;
	CnvZCandProc();
	if (shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}

/* All the candidates in a list. */
void CManager::CnvZCandProc()
{
	if (guide != GUIDE_NONE && guide & GUIDE_KOHO)
		guide = GUIDE_NONE;
	if (kohoNum == 0) {
		/* The first conversion can give only the phrases, and the second one the candidates. */
		dispOff = 1;
		allKohoReq = 1;
		CnvProc();
		if (kohoNum == 0) {
			CnvProc();
			if (guide != GUIDE_KOHO_ALL)
				PrevHen();
		}
		allKohoReq = 0;
		dispOff = 0;
		SysDisp();
	} else {
		if (!kohoListOn && inputState == INPUT_KOHO && complState == COMPL_FOUND) {
			kohoListOn = 1;
			guide = GUIDE_KOHO_ALL;
		}
		if (!kohoListOn && kohoNum < KOHO_LIST_MIN) {
			CnvProc();
		} else {
			if (inputState == INPUT_KOHO) {
				kohoCur = 0;
				JikohoDsp();
			}
			guide = GUIDE_KOHO_ALL;
			inputState = INPUT_JIKOHO;
			syscl2();
			SysDisp();
		}
	}
}

void CManager::CandDirectMainPreProc()
{
	CandDirect();
	SaveDicPtrCnt();
}

/* Nothing calls it: CandDirectMainPreProc() does not ask for the history. */
void CManager::CandDirectMainProc(void *history, void *arg)
{
	InitDecHisReplica(history, arg);
	if (!decHisOn)
		resultKind = RESULT_NONE;
	CandDirect();
}

/* The list of the candidates at once. */
void CManager::CandDirect()
{
	short cur = 0;
	unsigned short count;

	if (inputState == INPUT_JIKOHO) {
		if (guide == GUIDE_KOHO_ALL) {
			cur = kohoCur;
			if (cur >= kohoNum)
				cur = 0;
			KohoSelEsc();
		} else {
			return;
		}
	}
	if (kohoNum) {
		cur = kohoCur;
		if (cur >= kohoNum)
			cur = 0;
		KohoSelEsc();
	}
	count = kohoListCount;
	kohoListCount = 2; /* the list comes with the second conversion */
	dispOff = 1;
	if (inputState != INPUT_JIKOHO && kohoNum == 0)
		CnvProc();
	if (inputState != INPUT_JIKOHO && kohoNum == 0)
		CnvProc();
	dispOff = 0;
	if (kohoNum) {
		kohoCur = cur;
		JikohoDsp();
	}
	kohoListCount = count;
}

void CManager::NextHenProc()
{
	if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
		NokriHen();
	else
		NextHen(0);
}

void CManager::BusyuProc()
{
	YomiPut();
	kigouReturn = KIGOURETURN_KANJI; /* redundant as written */
	kigouReturn = busyu(); /* 1 is KIGOURETURN_KANJI */
}

void CManager::KakuOneProc()
{
	if (inputState == INPUT_READING || inputState == INPUT_KUGIRI)
		KakuteiOne();
	else
		DecisionOneProc();
}

void CManager::CnvHiraProc()
{
	AtHenProc(ATHEN_HIRAGANA);
}

void CManager::CnvKanaProc()
{
	AtHenProc(ATHEN_KATAKANA);
}

void CManager::CnvHanProc()
{
	AtHenProc(ATHEN_HAN);
}

void CManager::CnvMuhenProc()
{
	AtHenProc(ATHEN_ALPHA);
}

/* The letters that were typed, half-width. */
void CManager::CnvHanMuProc()
{
	if (atHenKind != ATHEN_HAN || prevAtHenKind != ATHEN_ALPHA)
		AtHenProc(ATHEN_HAN_ALPHA);
	AtHenProc(ATHEN_HAN);
}

void CManager::CnvDicMainPreProc()
{
	if (inputState == INPUT_CONVERTED && !IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo) && engine->abbrevKohoOn
	    && kohoNum == 0 && !decHisOn) {
		resultKind = RESULT_CONVERSION_DIC;
		packKind = PACK_ASK_HISTORY;
		SaveDicPtrCnt();
		return;
	}
	CnvDicProc();
}

void CManager::CnvDicMainProc(void *history, void *arg)
{
	InitDecHisReplica(history, arg);
	if (!decHisOn)
		resultKind = RESULT_NONE;
	CnvDicProc();
}

/* The conversion with the dictionaries of another set. */
void CManager::CnvDicProc()
{
	short no;

	if (decHisOn && (inputState == INPUT_CONVERTED || inputState == INPUT_KOHO || inputState == INPUT_JIKOHO)
	    && engine->curBunsetu->hyokiNo & HYOKINO_RIREKI) {
		/* A text of the history that has no reading. */
		if (engine->curYomiPos[1] == 1 && engine->yomi[0] == ' ')
			return;
		dispOff = 1;
		ToJyflg1_2(0);
		dispOff = 0;
		if (engine->abbrevKohoOn)
			resultKind = RESULT_CONVERSION_DIC;
		else
			DeInitDecHisReplicaCall();
	}
	no = fno - FNO_CONVERT_DIC;
	dicSwitched = 1;
	if (no >= getDicNoMax())
		return;
	if (engine->activeDicNo != no) {
		/* The word that was decided before is not of these dictionaries: only its reading counts. */
		if (engine->decEnable == PREKAKU_WORD)
			SetPreKakuFlg(PREKAKU_YOMI);
		if (engine->preKariEnable == PREKAKU_WORD)
			engine->preKariEnable = PREKAKU_YOMI;
	}
	if (inputState == INPUT_READING) {
		DicFileClose();
		engine->activeDicNo = setActiveDicNo(fno - FNO_CONVERT_DIC);
		BstSift(0);
		YomiPut();
		kugiriYomiEnd = cursor = engine->yomiLen;
		inputState = INPUT_KUGIRI;
		KgHenProc();
	} else if (inputState == INPUT_KUGIRI) {
		if (engine->activeDicNo == fno - FNO_CONVERT_DIC) {
			CnvProc();
		} else {
			DicFileClose();
			engine->activeDicNo = setActiveDicNo(engine->systemDicNo);
			KgHenProcSub();
			DicFileClose();
			engine->activeDicNo = setActiveDicNo(fno - FNO_CONVERT_DIC);
			ReHenProc();
		}
	} else if (engine->activeDicNo == fno - FNO_CONVERT_DIC) {
		CnvProc();
	} else {
		if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
			NokriHen();
		DicFileClose();
		engine->activeDicNo = setActiveDicNo(fno - FNO_CONVERT_DIC);
		ReHenProc();
	}
}

void CManager::KakuBubunF()
{
	KakuteiBun(engine->bunsetuStart + 1);
}

void CManager::CnvCanclProc()
{
	ToJyflg1_2(0);
}

void CManager::CnvCanclAllProc()
{
	ToJyflg1_2(1);
}

void CManager::FocusRightProc()
{
	ToKugiri(0);
}

void CManager::FocusLeftProc()
{
	ToKugiri(1);
}

void CManager::FocusBunProc()
{
	MoveBunProc((fno - FNO_MOVE_BUNSETU) | MOVEBUN_NEXT); /* the four MOVEBUN_* are in the order of the functions */
}

void CManager::CnvPgNextProc()
{
	if (inputState == INPUT_KOHO)
		NextHenProc();
	XnextHen();
	SaveDicPtrCnt();
}

void CManager::CnvPgPrevProc()
{
	if (inputState == INPUT_KOHO)
		NextHenProc();
	XprevHen();
	SaveDicPtrCnt();
}

void CManager::RevertFlushProc()
{
	if (inputState == INPUT_READING)
		EscProc();
	else
		CnvCanclProc();
}

void CManager::KohoCodeSortOnOff()
{
	if (kohoSort != KOHOSORT_CODE)
		KohoListSort(KOHOSORT_CODE);
	else
		KohoListSort(KOHOSORT_NONE);
	SaveDicPtrCnt();
}

void CManager::KohoHeadSortOnOff()
{
	if (kohoSort != KOHOSORT_HEAD)
		KohoListSort(KOHOSORT_HEAD);
	else
		KohoListSort(KOHOSORT_NONE);
	SaveDicPtrCnt();
}

void CManager::KohoTailSortOnOff()
{
	if (kohoSort != KOHOSORT_TAIL)
		KohoListSort(KOHOSORT_TAIL);
	else
		KohoListSort(KOHOSORT_NONE);
	SaveDicPtrCnt();
}

/* From the candidates of the dictionaries to the words that the history completes, and back. */
void CManager::CandOtherNextProc()
{
	short len;

	if (kohoNum == 0)
		return;
	if (IS_NOT_SYSTEM_WORD(engine->curBunsetu->hyokiNo) && !(engine->curBunsetu->hyokiNo & HYOKINO_RIREKI))
		return;
	if (!decHisOn)
		return;
	if (complState != COMPL_FOUND && complState != COMPL_SHOWN)
		return;
	dispOff = 1;
	if (guide == GUIDE_KOHO_ALL)
		allKohoReq = 1;
	ToJyflg1_2(0);
	cmntManager->initCmnt(0);
	if (complState == COMPL_FOUND) {
		len = engine->jikoho[0].hyokiSize / 2;
		copynum_w(len, (unsigned short *)&engine->jikohoText[Hpcal(0)], complWord);
		complWord[len] = 0;
		resultKind = RESULT_COMPLEMENT;
		if (GetDecHis1stComposition()) {
			inputState = INPUT_CONVERTED;
			complState = COMPL_SHOWN;
			JikohoInit();
			NextHen(1);
		} else {
			resultKind = RESULT_NONE;
			complState = COMPL_NONE;
			CnvProc();
			NextHen(0);
		}
	} else if (complState == COMPL_SHOWN) {
		resultKind = RESULT_CONVERSION;
		CnvProc();
		NextHen(1);
	}
	allKohoReq = 0;
	dispOff = 0;
	kohoCur = 0;
	JikohoDsp();
	if (guide & GUIDE_KOHO) /* also true for GUIDE_NONE */
		kohoListChanged = 1;
	SaveDicPtrCnt();
}

/* This key does not end the use of the other set of dictionaries. */
void CManager::SaveDicPtrCnt()
{
	dicSwitched = prevDicSwitched;
}

/* What the character is, for MojiProc(). Then key has only the character. */
void CManager::KeyConve()
{
	keyUnicode = 0;
	keyTenKey = 0;
	keyDirect = 0;
	if (grphMode == 1)
		keyDirect = 1;
	if (unicodeKeyOn == 1)
		keyUnicode = 1;
	if (fno == FNO_CHAR) {
		if (key & KEYCODE_TENKEY)
			keyTenKey = 1;
		key &= 0xFF;
	}
}

/* Before the first character of a text. */
void CManager::TransInit()
{
	unk_F6E = 0;
	sepErrMes = SEPERR_NONE;
	analysis->sepainit(SEPAINIT_ALL, KAKARI_NONE, 0);
	inputState = INPUT_NONE;
	engine->romajiLen = 0;
	inputLen = 0;
	inputCursor = 0;
	keyAgainReq = 0;
	engine->bunsetuNum = undoState = dispSize = 0;
	kigouReturn = KIGOURETURN_NONE;
	cmntManager->initCmnt(0);
	if (recClearReq) {
		engine->recMode = RECMODE_CLEAR;
		analysis->SepRecover();
		recClearReq = 0;
	}
}

/* How much can be typed. */
void CManager::SetInpMax()
{
	inputMax = inputMaxOption ? inputMaxOption : INPUT_MAX_DEFAULT; /* never 0: the test is redundant as written */
	if (engine->henkanMode == HENKANMODE_AUTO && inputMax > INPUT_MAX_AUTO && !(engine->kanMode & YOMI_ALPHA))
		inputMax = INPUT_MAX_AUTO;
	inputDispMax = inputMax - 1;
	inputDispMax *= 2;
	inputLenMax = INPUT_LETTER_MAX;
	if (engine->kanMode & YOMI_ALPHA)
		inputLenMax = inputMax;
	dispSizeMax = inputMax * 2;
	if (cursorFlags & CURSORFLAG_COLUMN)
		dispSizeMax++;
}
