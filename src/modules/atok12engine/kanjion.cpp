/*
 * CManager: the calls that switch the input method on and off ("kanji on", "kanji off"), change its modes and give the
 * data to a client that draws the system line by itself. The mode before the call is given back in ax; CMAX_ASK as the
 * new one leaves it as it is.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cmanager.h"
#include "mgrdata.h"
#include "mstrlen.h"

#define KANMODE_KATAKANA_HAN (YOMI_KATAKANA | YOMI_HAN)
#define KANMODE_ALPHA_HAN (YOMI_ALPHA | YOMI_HAN)

#define AMET_KOSU 10

/* CManager::GetKanalockReq() */
#define KANALOCKREQ_NONE 0
#define KANALOCKREQ_ON 1
#define KANALOCKREQ_OFF 2

/* ax = 1: it was on already. */
void CManager::KanjiOn(_tagATOKCEPACKET *packet)
{
	short kana;

	if (status == STATUS_OFF) {
		if (!rotMode)
			rotMode = ROTMODE_KANJI;
		SetInpMax();
		statusInit();
		kana = GetExpectInputModeKanaState();
		if (kana == KANASTATE_YES)
			AutoKanaLock(KANALOCK_ON);
		else if (kana == KANASTATE_NO)
			AutoKanaLock(KANALOCK_OFF);
	} else {
		packet->ax = 1;
	}
	return;
}

/* What is being typed is lost. ax = 1: it was on. */
void CManager::KanjiOff(_tagATOKCEPACKET *packet)
{
	if (dispSize) {
		dispFlags |= DISPFLAG_TEXT | DISPFLAG_ATTR | DISPFLAG_CURSOR;
		dispSize = 0;
		dispText[0] = 0;
		dispText[1] = 0;
	}
	dispFlags |= DISPFLAG_MODE | DISPFLAG_SYSLINE;
	if (status != STATUS_OFF) {
		if (sepaThreadOn && status == STATUS_CONVERSION)
			WaitSepaThread();
		if (engine->kanaInput == 1)
			AutoKanaLock(KANALOCK_OFF);
		guide = GUIDE_NONE;
		packet->ax = 1;
		DicFileClose();
		transInit();
		rundoclr();
		SetPreKakuFlg(PREKAKU_NONE);
		SetbDocFeedAddMode(0);
		sysclr();
		sysMsgOn = 0;
	}
	status = STATUS_OFF;
	return;
}

void CManager::getRotModeEX(_tagATOKCEPACKET *packet, unsigned short unused)
{
	unsigned char mode;

	switch (rotMode) {
	case ROTMODE_KIGOU:
		mode = ROTMODE_CLIENT_KIGOU;
		break;
	case ROTMODE_CODE:
		mode = ROTMODE_CLIENT_CODE;
		break;
	default:
		mode = rotMode;
		break;
	}
	if (!mode)
		mode = ROTMODE_KANJI;
	packet->ax = mode;
	return;
}

void CManager::setRotMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	if (mode != CMAX_ASK) {
		if (IsRotModeNeutral() || !rotOn) {
			packet->ax = CMAX_ERROR;
			return;
		}
	}
	setRotModeF(packet, mode);
}

/* F = force, also while a text is being typed. */
void CManager::setRotModeF(_tagATOKCEPACKET *packet, unsigned short mode)
{
	unsigned char old;
	unsigned char savedState;

	switch (rotMode) {
	case ROTMODE_KIGOU:
		old = ROTMODE_CLIENT_KIGOU;
		break;
	case ROTMODE_CODE:
		old = ROTMODE_CLIENT_CODE;
		break;
	default:
		old = rotMode;
		break;
	}
	packet->ax = old;
	if (mode == CMAX_ASK) {
		if (status == STATUS_OFF)
			packet->ax = 0;
		return;
	}
	if (mode == old)
		return;
	if (mode == 0 || mode > ROTMODE_CLIENT_KIGOU) {
		packet->ax = CMAX_ERROR;
		return;
	}
	switch (mode) {
	case ROTMODE_CLIENT_CODE:
		if (extMl1 & EXTML1_KIGOU)
			rotMode = ROTMODE_KIGOU;
		else
			rotMode = ROTMODE_CODE;
		break;
	case ROTMODE_CLIENT_KIGOU:
		rotMode = ROTMODE_KIGOU;
		break;
	default:
		rotMode = mode;
		break;
	}
	if (status == STATUS_OFF)
		return;
	if ((mode == ROTMODE_KANJI || mode == ROTMODE_HANKAKU) && (old == ROTMODE_KANJI || old == ROTMODE_HANKAKU))
		redispOn = 1;
	savedState = tkState;
	if (mode == ROTMODE_HANKAKU)
		tkState = 0;
	KanFlash();
	statusInit();
	tkState = savedState;
	return;
}

void CManager::setCharAttribute(_tagATOKCEPACKET *packet, unsigned short attr)
{
	int wasAlpha = 0;
	int isAlpha = 0;
	short now;

	packet->ax = now = GetNowAttribute();
	if (attr != CMAX_ASK) {
		if (attr > CHARATTR_DIRECT_HAN || attr == 0) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (now == attr)
			return;
		if (engine->kanaInput == 1) {
			if (attr == CHARATTR_DIRECT || attr == CHARATTR_DIRECT_HAN) {
				packet->ax = CMAX_ERROR;
				return;
			}
			if (koteMode) {
				if (koteMode & YOMI_ALPHA)
					wasAlpha = 1;
			} else if (engine->kanMode & YOMI_ALPHA) {
				wasAlpha = 1;
			}
		}
		AmriPut();
		if (attr <= CHARATTR_ALPHA_HAN) {
			switch (attr) {
			case CHARATTR_HIRAGANA:
				engine->kanMode = YOMI_HIRAGANA;
				lastKanMode = YOMI_HIRAGANA;
				break;
			case CHARATTR_KATAKANA:
				engine->kanMode = YOMI_KATAKANA;
				lastKanMode = YOMI_KATAKANA;
				break;
			case CHARATTR_ALPHA:
				engine->kanMode = YOMI_ALPHA;
				isAlpha = 1;
				break;
			case CHARATTR_KATAKANA_HAN:
				engine->kanMode = KANMODE_KATAKANA_HAN;
				break;
			case CHARATTR_ALPHA_HAN:
				engine->kanMode = KANMODE_ALPHA_HAN;
				isAlpha = 1;
				break;
			}
			koteMode = 0;
			grphKanMode = 0;
			grphMode = 0;
		} else if (attr <= CHARATTR_FIXED_ALPHA_HAN) {
			switch (attr) {
			case CHARATTR_FIXED_HIRAGANA:
				koteMode = YOMI_HIRAGANA;
				lastKoteMode = YOMI_HIRAGANA;
				break;
			case CHARATTR_FIXED_KATAKANA:
				koteMode = YOMI_KATAKANA;
				lastKoteMode = YOMI_KATAKANA;
				break;
			case CHARATTR_FIXED_ALPHA:
				koteMode = YOMI_ALPHA;
				isAlpha = 1;
				break;
			case CHARATTR_FIXED_KATAKANA_HAN:
				koteMode = KANMODE_KATAKANA_HAN;
				break;
			case CHARATTR_FIXED_ALPHA_HAN:
				koteMode = KANMODE_ALPHA_HAN;
				isAlpha = 1;
				break;
			}
			GrphinpAutoClear();
		} else {
			isAlpha = 1;
			koteMode = 0;
			GrphinpAutoClear();
			grphMode = 1;
			if (attr == CHARATTR_DIRECT) {
				if (engine->kanMode & YOMI_HAN) {
					grphKanMode = engine->kanMode;
					engine->kanMode = YOMI_HIRAGANA;
				}
			} else {
				if (!(engine->kanMode & YOMI_HAN)) {
					grphKanMode = engine->kanMode;
					engine->kanMode = KANMODE_KATAKANA_HAN;
				}
			}
		}
		if (status == STATUS_INPUT || status == STATUS_CONVERSION) {
			modmsg();
			if (!koteMode && cursor < engine->yomiLen && (engine->kanMode & YOMI_ALPHA)
			    && engine->yomiAttr[cursor] == engine->kanMode && !grphMode)
				IbufBack();
			if (engine->kanaInput == 1) {
				if (wasAlpha == 1 && isAlpha == 0)
					AutoKanaLock(KANALOCK_ON);
				else if (wasAlpha == 0 && isAlpha == 1)
					AutoKanaLock(KANALOCK_OFF);
			}
			shiftEijiOn = 0;
			shiftEijiNum = 0;
			SysDisp();
		}
	}
}

/* The present attribute of the characters: CHARATTR_*. */
short CManager::GetNowAttribute()
{
	short attr = 0; /* redundant as written */

	if (grphMode) {
		if (engine->kanMode & YOMI_HAN)
			attr = CHARATTR_DIRECT_HAN;
		else
			attr = CHARATTR_DIRECT;
	} else if (koteMode) {
		if (koteMode & YOMI_HAN) {
			if (koteMode & YOMI_ALPHA)
				attr = CHARATTR_FIXED_ALPHA_HAN;
			else
				attr = CHARATTR_FIXED_KATAKANA_HAN;
		} else if (koteMode & YOMI_ALPHA) {
			attr = CHARATTR_FIXED_ALPHA;
		} else if (koteMode & YOMI_KATAKANA) {
			attr = CHARATTR_FIXED_KATAKANA;
		} else {
			attr = CHARATTR_FIXED_HIRAGANA;
		}
	} else {
		if (engine->kanMode & YOMI_HAN) {
			if (engine->kanMode & YOMI_ALPHA)
				attr = CHARATTR_ALPHA_HAN;
			else
				attr = CHARATTR_KATAKANA_HAN;
		} else if (engine->kanMode & YOMI_ALPHA) {
			attr = CHARATTR_ALPHA;
		} else if (engine->kanMode & YOMI_KATAKANA) {
			attr = CHARATTR_KATAKANA;
		} else {
			attr = CHARATTR_HIRAGANA;
		}
	}
	return attr;
}

void CManager::GrphinpAutoClear()
{
	if (grphMode) {
		grphMode = 0;
		if (grphKanMode) {
			engine->kanMode = grphKanMode;
			grphKanMode = 0;
		}
	}
}

/* `mode`: CConvertEngine::kanaInput. If there is only the input by romaji, CMAX_ASK gives an error, too. */
void CManager::setKanMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	short kana;

	packet->ax = engine->kanaInput;
	if (mapMem->romajiOnly) {
		if (mode == 0)
			engine->kanaInput = 0;
		else
			packet->ax = CMAX_ERROR;
		return;
	}
	if (mode != CMAX_ASK) {
		if ((unsigned char)mode > 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if ((unsigned char)mode == engine->kanaInput)
			return;
		if (mode == 1)
			GrphinpAutoClear();
		engine->kanaInput = mode;
		if (!engine->kanaInput) {
			AutoKanaLock(KANALOCK_OFF);
		} else {
			kana = GetExpectInputModeKanaState();
			if (kana == KANASTATE_YES)
				AutoKanaLock(KANALOCK_ON);
			else if (kana == KANASTATE_NO)
				AutoKanaLock(KANALOCK_OFF);
		}
		if (status == STATUS_INPUT)
			modmsg();
	}
}

/* `mode`: how the reading is converted (henkan), CConvertEngine::henkanMode */
void CManager::sethenMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	packet->ax = engine->henkanMode;
	if (mode != CMAX_ASK) {
		if (chkstatus() == 1 || mode > HENKANMODE_AUTO) {
			packet->ax = CMAX_ERROR;
			return;
		}
		engine->henkanMode = mode;
		if (status == STATUS_INPUT)
			modmsg();
	}
}

/* Forgets the text that is being typed. */
void CManager::atokFlash()
{
	short oldStatus = status;
	short oldHenMode = engine->henkanMode;
	unsigned char oldRotMode = rotMode;
	unsigned char oldHanMode = hanMode;
	unsigned char oldKanaInput = engine->kanaInput;
	unsigned char oldKanMode = engine->kanMode;
	unsigned char oldKoteMode = koteMode;
	unsigned char oldGrphMode = grphMode;
	unsigned char oldCodeMode = codeMode;

	if (sepaThreadOn && status == STATUS_CONVERSION)
		WaitSepaThread();
	Flash();
	guide = GUIDE_NONE;
	dspSysLine();
	undoclr();
	if (oldStatus != STATUS_KIGOU_CALLED && oldHenMode == engine->henkanMode && oldRotMode == rotMode
	    && oldHanMode == hanMode && oldKanaInput == engine->kanaInput && oldKanMode == engine->kanMode
	    && oldKoteMode == koteMode && oldGrphMode == grphMode && oldCodeMode == codeMode)
		dispFlags &= ~(DISPFLAG_MODE | DISPFLAG_SYSLINE);
	return;
}

void CManager::dspSysLine()
{
	sysclr();
	if (status != STATUS_OFF)
		statusInit();
	return;
}

void CManager::setUndoClear()
{
	undoclr();
	SetPreKakuFlg(PREKAKU_NONE);
	SetbDocFeedAddMode(0);
	return;
}

void CManager::undoclr()
{
	undoState = UNDO_NONE;
	undoDecided = 0;
	return;
}

void CManager::rundoclr()
{
	reverseUndoState = UNDO_NONE;
	undoclr();
	return;
}

void CManager::statSence(_tagATOKCEPACKET *packet)
{
	packet->ax = IsRotModeNeutral();
	return;
}

void CManager::UndoCmdProc()
{
	if (status == STATUS_INPUT) {
		undoState = UNDO_CALLED;
		UndoProc();
	}
	return;
}

void CManager::reDispProc()
{
	if (status != STATUS_OFF) {
		if (status == STATUS_CONVERSION && inputState == INPUT_JIKOHO) {
			JikohoDsp();
			return;
		}
		reDispSysline();
	}
	return;
}

void CManager::GetKanalockReq(_tagATOKCEPACKET *packet)
{
	short kana;

	if (!engine->kanaInput || !kanaLockOn) {
		packet->ax = KANALOCKREQ_NONE;
		return;
	}
	if (status == STATUS_OFF) {
		packet->ax = KANALOCKREQ_OFF;
		return;
	}
	kana = GetExpectInputModeKanaState();
	if (kana == KANASTATE_NO)
		packet->ax = KANALOCKREQ_OFF;
	else if (kana == KANASTATE_YES)
		packet->ax = KANALOCKREQ_ON;
	else
		packet->ax = KANALOCKREQ_NONE;
	return;
}

void CManager::KanFlash()
{
	if (status == STATUS_CONVERSION || status == STATUS_KIGOU_CALLED) {
		if (sepaThreadOn && status == STATUS_CONVERSION)
			WaitSepaThread();
		Flash();
		inputState = INPUT_NONE;
		SysDisp();
		redispOn = 0;
	}
	return;
}

void CManager::Flash()
{
	VlInit();
	guide = GUIDE_NONE;
	return;
}

/* 1 = the modes of the input cannot change now */
int CManager::chkstatus()
{
	switch (status) {
	case STATUS_OFF:
	case STATUS_INPUT:
	case STATUS_HANKAKU:
	case STATUS_CODE:
	case STATUS_CODE_TYPED:
	case STATUS_KIGOU:
		return 0;
	case STATUS_CONVERSION:
	case STATUS_DELETE_WORD:
	case STATUS_KIGOU_CALLED:
		return 1;
	default:
		return 0;
	}
}

/* The other way round from its name: 0 = nothing is being typed, and rotMode can change. */
int CManager::IsRotModeNeutral()
{
	switch (status) {
	case STATUS_OFF:
	case STATUS_INPUT:
	case STATUS_HANKAKU:
	case STATUS_CODE:
	case STATUS_KIGOU:
		return 0;
	case STATUS_CONVERSION:
	case STATUS_CODE_TYPED:
	case STATUS_DELETE_WORD:
	case STATUS_KIGOU_CALLED:
		return 1;
	default:
		return 1;
	}
}

/* `mode`: the second byte of kote_T */
void CManager::setKanDsp(_tagATOKCEPACKET *packet, unsigned short mode)
{
	unsigned char attr;
	unsigned char old;
	unsigned char *tbl;
	short n;

	attr = engine->kanMode;
	if ((attr & (YOMI_HAN | YOMI_HIRAGANA)) == (YOMI_HAN | YOMI_HIRAGANA)) {
		packet->ax = KOTENO_KANA_HAN;
	} else {
		for (tbl = kote_T, n = KOTE_KOSU; n > 0; tbl += 2, n--) {
			if (*tbl == attr)
				break;
		}
		packet->ax = *(tbl + 1);
	}
	if (mode != CMAX_ASK) {
		if (mode == 0 || mode >= KOTE_KOSU) {
			packet->ax = CMAX_ERROR;
			return;
		}
		mode = kote_T[mode << 1];
		if ((unsigned char)mode == engine->kanMode)
			return;
		AmriPut();
		grphKanMode = 0;
		old = engine->kanMode;
		engine->kanMode = mode;
		if (engine->kanMode == YOMI_HIRAGANA || engine->kanMode == YOMI_KATAKANA)
			lastKanMode = engine->kanMode;
		if (status == STATUS_INPUT || status == STATUS_CONVERSION) {
			if (engine->kanaInput == 1 && !koteMode && !grphMode) {
				if ((engine->kanMode & YOMI_ALPHA) && !(old & YOMI_ALPHA))
					AutoKanaLock(KANALOCK_OFF);
				else if (!(engine->kanMode & YOMI_ALPHA) && (old & YOMI_ALPHA))
					AutoKanaLock(KANALOCK_ON);
			}
			modmsg();
			if (!koteMode && cursor < engine->yomiLen && (engine->kanMode & YOMI_ALPHA)
			    && engine->yomiAttr[cursor] == engine->kanMode)
				IbufBack();
			SysDisp();
		}
	}
}

void CManager::setkoteMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	short now = 0; /* redundant as written */
	short n = KOTE_KOSU;
	unsigned char *tbl = kote_T;
	unsigned char newAttr;
	unsigned char oldAttr;

	now = koteMode;
	if ((now & (YOMI_HAN | YOMI_HIRAGANA)) == (YOMI_HAN | YOMI_HIRAGANA)) {
		packet->ax = KOTENO_KANA_HAN;
	} else {
		while (n > 0) {
			if (*tbl == (unsigned char)now)
				break;
			tbl += 2;
			n--;
		}
		now = *(tbl + 1);
		packet->ax = now;
	}
	if (mode != CMAX_ASK) {
		if (mode >= KOTE_KOSU) {
			packet->ax = CMAX_ERROR;
			return;
		}
		mode = kote_T[mode << 1];
		if ((unsigned char)mode == koteMode)
			return;
		AmriPut();
		GrphinpAutoClear();
		if (engine->kanaInput == 1) {
			if (mode && koteMode) {
				newAttr = mode;
				oldAttr = koteMode;
			} else if (mode) {
				newAttr = mode;
				oldAttr = engine->kanMode;
			} else if (koteMode) {
				newAttr = engine->kanMode;
				oldAttr = koteMode;
			} else { /* redundant as written */
				newAttr = 0;
				oldAttr = 0;
			}
		}
		koteMode = mode;
		if (koteMode == YOMI_HIRAGANA || koteMode == YOMI_KATAKANA)
			lastKoteMode = koteMode;
		if (status == STATUS_INPUT || status == STATUS_CONVERSION) {
			if (engine->kanaInput == 1) {
				if ((newAttr & YOMI_ALPHA) && !(oldAttr & YOMI_ALPHA))
					AutoKanaLock(KANALOCK_OFF);
				else if (!(newAttr & YOMI_ALPHA) && (oldAttr & YOMI_ALPHA))
					AutoKanaLock(KANALOCK_ON);
			}
			shiftEijiOn = 0;
			shiftEijiNum = 0;
			modmsg();
			SysDisp();
		}
	}
}

void CManager::setGrphMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	packet->ax = grphMode;
	if (mode != CMAX_ASK) {
		if (mode > 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if ((unsigned char)mode == grphMode)
			return;
		if (engine->kanaInput == 1)
			return;
		AmriPut();
		koteMode = 0;
		GrphinpAutoClear();
		grphMode = mode;
		if (status == STATUS_INPUT || status == STATUS_CONVERSION) {
			shiftEijiOn = 0;
			shiftEijiNum = 0;
			modmsg();
			SysDisp();
		}
	}
}

/* Goes on with the function that the user has called, now that the client gives the two histories of decisions. */
void CManager::SetResultStcClass(_tagATOKCEPACKET *packet, unsigned short unused)
{
	switch (resultKind) {
	case RESULT_COMPLEMENT:
		CnvComplement(packet->ptr1, packet->ptr2);
		break;
	case RESULT_REVERSE_UNDO:
		RUndoProc(packet->ptr1, packet->ptr2);
		break;
	case RESULT_CONVERSION:
		CnvMainProc(packet->ptr1, packet->ptr2);
		break;
	case RESULT_CONVERSION_PREV:
		CnvPrevMainProc(packet->ptr1, packet->ptr2);
		break;
	case RESULT_ALL_KOHO:
		CnvZCandMainProc(packet->ptr1, packet->ptr2);
		break;
	case RESULT_CONVERSION_DIC:
		CnvDicMainProc(packet->ptr1, packet->ptr2);
		break;
	}
}

void CManager::SetErrorMessageString(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (no >= ERRMES_KOSU) {
		packet->ax = CMAX_ERROR;
	} else {
		emeseg(no);
		dispFlags &= DISPFLAG_ERROR | DISPFLAG_SYSLINE | DISPFLAG_SYSLINE_GONE;
	}
}

/*
 * The client draws the system line (ExtMl = external message line) and tells which item the user has chosen: a symbol,
 * a candidate, a dictionary, a table of the keys.
 */
void CManager::SetKigoNoExtMlData(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (no == CMAX_ASK) {
		packet->ax = kigouCur;
		return;
	}
	/* NOTE: bug: this tests the old value: with a `no` too large the code of the symbol is garbage. */
	if (kigouCur < kigouNum) {
		kigouCur = no;
		kigouDsp();
	} else {
		packet->ax = CMAX_ERROR;
	}
}

void CManager::SetKigoCodeNoExtMlData(_tagATOKCEPACKET *packet, unsigned short code)
{
	unsigned short *fixed = 0;

	if (code == CMAX_ASK) {
		packet->ax = kigouTop;
		return;
	}
	/* NOTE: bug: checkSft() always writes in *fixed, and this pointer is null. */
	if (checkSft(code, fixed) == 1) {
		packet->ax = CMAX_ERROR;
		return;
	}
	kigouCur = 0;
	kigouPrev = 0;
	kigouTop = code;
}

void CManager::SetKohoNoExtMlData(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (no == CMAX_ASK) {
		GetExtMlDataKoho(packet, no, kohoCur);
		return;
	}
	if (no > kohoNum) { /* NOTE: bug: one too many, kohoNum itself is not a candidate */
		packet->ax = CMAX_ERROR;
		return;
	}
	kohoCur = no;
	reDispProc();
}

void CManager::SetFileNoExtMlData(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (no == CMAX_ASK) {
		packet->ax = dicFileNo;
		return;
	}
	if (no >= getDicNoMax()) {
		packet->ax = CMAX_ERROR;
		return;
	}
	dicFileNo = no;
}

void CManager::SetAmetNoExtMlData(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (no == CMAX_ASK) {
		packet->ax = ametNo;
		return;
	}
	if (no >= AMET_KOSU) {
		packet->ax = CMAX_ERROR;
		return;
	}
	ametNo = no;
}

/*
 * Gives the list of the candidates: ptr2 the texts, one after the other, ptr3 the length of each one, ptr4 how many
 * characters of the reading its attached words are. ax is the present candidate; `no` is not used.
 */
void CManager::GetExtMlDataKoho(_tagATOKCEPACKET *packet, unsigned short no, short cur)
{
	unsigned char hyokiSize;
	unsigned char fuzoLen;
	int i;
	unsigned int size;
	unsigned char *text;
	unsigned char *lens;
	unsigned char *fuzoLens;

	packet->ax = cur;
	packet->bx = engine->hyokiStart;
	packet->dx = kohoNum;
	text = (unsigned char *)packet->ptr2;
	lens = (unsigned char *)packet->ptr3;
	fuzoLens = (unsigned char *)packet->ptr4;
	size = 0;
	for (i = 0; i < kohoNum; i++) {
		hyokiSize = engine->jikoho[i].hyokiSize;
		fuzoLen = engine->jikoho[i].fuzoLen;
		copynum(hyokiSize, engine->jikohoText + engine->jikoho[i].textPos, text + size);
		lens[i] = hyokiSize / 2;
		fuzoLens[i] = fuzoLen;
		size += hyokiSize;
	}
	packet->cx = size / 2;
}

/* The first phrase: ptr1 its written form, ptr2 its reading; dx and ex are of the candidate that is chosen. */
void CManager::GetWordInfMlData(_tagATOKCEPACKET *packet)
{
	short len = 0; /* redundant as written */
	void *src;
	void *dst;
	unsigned char hyokiSize;
	unsigned char fuzoLen;

	packet->bx = 0;
	packet->cx = 0;
	packet->dx = 0;
	packet->ex = 0;
	if (!engine->bunsetuNum) {
		packet->ax = CMAX_ERROR;
		return;
	}
	src = engine->hyoki;
	len = *(engine->curHyokiPos + 1);
	if (len > HYOKI_SIZE_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	packet->bx = len;
	dst = packet->ptr1;
	copynum(len, src, dst);
	src = engine->yomi;
	len = *(engine->curYomiPos + 1);
	if (len > READING_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	packet->cx = len;
	dst = packet->ptr2;
	copynum(len, src, dst);
	hyokiSize = engine->curBunsetu->hyokiSize;
	fuzoLen = engine->curBunsetu->fuzoLen;
	if (kohoCur) {
		hyokiSize = engine->jikoho[kohoCur].hyokiSize;
		fuzoLen = engine->jikoho[kohoCur].fuzoLen;
	}
	packet->dx = hyokiSize;
	packet->ex = fuzoLen;
	packet->bx = packet->bx / 2;
	packet->dx = packet->dx / 2;
}

/* ptr1: the phrases (HTBL2), ax: their size */
void CManager::GetSepClauseInfo(_tagATOKCEPACKET *packet)
{
	short size;

	size = engine->bunsetuStart + engine->bunsetuNum;
	if (inputState == INPUT_KUGIRI || inputState == INPUT_READING)
		size = 0;
	size *= sizeof(HTBL2);
	packet->ax = size;
	if (packet->ptr1)
		copynum(size, engine->bunsetu, packet->ptr1);
}
