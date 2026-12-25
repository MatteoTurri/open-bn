/*
 * CManager: a call of the client (int = interrupt, as in the first versions): what is done before and after it, and the
 * state of the screen that goes back in the packet.
 */

#include "consthin.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "kana.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"
#include "system.h"

#define CMCALL_END 0xFFFF

/* The calls that can change the screen. */
static const unsigned short dispCallTbl[] = { CMCALL_TRANS, CMCALL_REDISP, CMCALL_UNDO, CMCALL_KOHO_NO, CMCALL_KANJI_ON,
	CMCALL_KANJI_OFF, CMCALL_HENKAN_MODE, CMCALL_CODE_MODE, CMCALL_GAKU_MODE, CMCALL_KOTEI_MODE,
	CMCALL_HAN_MODE_FORCE, CMCALL_HAN_MODE, CMCALL_KANA_MODE, CMCALL_KANA_DISP, CMCALL_ROTMODE_FORCE,
	CMCALL_ROTMODE, CMCALL_GRPH_MODE, CMCALL_DIC_GAKU_MODE, CMCALL_FLASH, CMCALL_UNDO_CLEAR,
	CMCALL_CHANGE_COMPOSITION_A, CMCALL_CHANGE_COMPOSITION_W, CMCALL_CHANGE_READ, CMCALL_CHECK_RECONVERT,
	CMCALL_RECONVERT, CMCALL_RESULT_CLASS, CMCALL_ERROR_STRING, CMCALL_CHAR_ATTRIBUTE, CMCALL_KIGOU_NO,
	CMCALL_OPEN_PARM, CMCALL_KUTOUTEN, CMCALL_KUTOUTEN_MODE, CMCALL_OKURI_MODE, CMCALL_KOUGO_MODE,
	CMCALL_FUKUGO_KIND, CMCALL_MENU_IM_VALID, CMCALL_END };

/* `no` is CMCALL_*. */
void CManager::atok_int(unsigned short no, _tagATOKCEPACKET *packet)
{
	MajorPreProc(no);
	if (MajorCtrlProc(no, packet))
		MajorIntProc(no, packet);
	MajorAfterProc(no, packet);
	return;
}

void CManager::MajorIntProc(unsigned short no, _tagATOKCEPACKET *packet)
{
	InputInt(no, packet);
	return;
}

/* The state before the call. A message that was there until the next key goes away. */
void CManager::MajorPreProc(unsigned short no)
{
	prevGuide = guide;
	prevRotMode = rotMode;
	prevStatus = status;
	prevInputState = inputState;
	prevSysMsgOn = sysMsgOn;
	prevSysKinds = sysLine.kinds;
	sysLine.shown = sysLine.gone = 0;
	prevDecEnable = engine->decEnable;
	prevComplState = complState;
	errMesShown = 0;
	if (sysMsgOn & SYSMSG_NEXT_KEY && (no == CMCALL_TRANS || no == CMCALL_REDISP)) {
		sysMsgOn = sysMsgOn & 0xFF;
		reDispProc();
	}
	return;
}

/* What has changed goes to the client. */
void CManager::MajorAfterProc(unsigned short no, _tagATOKCEPACKET *packet)
{
	packet->dispChanged = 0;
	packet->dispFlags = 0;
	DspAddrSet(no, packet);
	modeTextLen = 0;
	dispFlags = 0;
	dispChangeTop = 0;
	beepReq = 0;
	kanaLockReq = 0;
	statusKeyKind = 0;
	signOn = 0;
	decideKind = DECIDEKIND_NEW;
	return;
}

void CManager::DspAddrSet(unsigned short no, _tagATOKCEPACKET *packet)
{
	const unsigned short *p = dispCallTbl;

	while (*p != CMCALL_END) {
		if (no == *p) {
			DspAddrSSub(no, packet);
			break;
		}
		p++;
	}
	return;
}

void CManager::DspAddrSSub(unsigned short no, _tagATOKCEPACKET *packet)
{
	unsigned char oldGuide;
	unsigned char newGuide;
	unsigned short mode;
	unsigned char kan;
	unsigned char kote;

	packet->dispChanged = 1;
	packet->dispFlags = dispFlags;

	/* The text being typed, and its phrases. The sizes are in bytes, and become characters below. */
	if (dispFlags & DISPFLAG_TEXT)
		AplMessage(0, 0, (unsigned short *)dispText, (unsigned short *)dispAttr);
	if (dispChangeTop > packDispSize)
		dispChangeTop = 0;
	packet->dispLen = packDispSize;
	packet->dispText = packDispText;
	packet->dispAttr = packDispAttr;
	packet->dispChangeTop = dispChangeTop;
	packet->yomiLen = engine->yomiStart + engine->yomiLen;
	packet->bunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	packet->dispYomi = engine->yomiBuf;
	packet->dispYomiAttr = dispYomiAttr;
	packet->dispTextPos = dispTextPos;
	packet->dispYomiPos = dispYomiPos;
	packet->bunsetu = engine->bunsetu;
	packet->cmntText = cmntManager->getCmntStrBuf();
	packet->cmntPos = cmntManager->getCmntStopTbl();
	packet->cmntGuideOn = &cmntGuideOn;

	/* The candidates. */
	packet->jikoho = engine->jikoho;
	packet->jikohoText = (unsigned short *)engine->jikohoText;
	packet->kohoNum = kohoNum;
	packet->kohoCur = kohoCur;
	packet->kohoFlags = 0;
	packet->decideBunsetu = engine->decideBunsetu;
	packet->complWord = complWord;
	packet->complShortLen = complShortLen;
	if (reconvKoho && reconvOn) {
		if (reconvKoho == RECONVKOHO_ORG) {
			packet->dispFlags |= DISPFLAG_KOHO_OPEN;
			packet->kohoFlags |= KOHOFLAG_RECONV_NEW;
			reconvOrgShown = 1;
		} else if (reconvKoho == RECONVKOHO_OTHER) {
			reconvOrgShown = 0;
		}
		reconvKoho = RECONVKOHO_NONE;
	}
	if (reconvOrgShown && reconvOn)
		packet->kohoFlags |= KOHOFLAG_RECONV_ORG;
	if (complState) {
		packet->kohoFlags |= KOHOFLAG_COMPL;
		if (prevComplState != complState)
			packet->dispFlags |= DISPFLAG_KOHO_OPEN;
	}
	if (decHisOn) {
		if (resultKind == RESULT_REVERSE_UNDO)
			packet->kohoFlags |= KOHOFLAG_REVERSE_UNDO;
		else if (resultKind == RESULT_COMPLEMENT)
			packet->kohoFlags |= KOHOFLAG_COMPLEMENT;
	}
	if (kohoSort) {
		if (kohoSort == KOHOSORT_CODE)
			packet->kohoFlags |= KOHOFLAG_SORT_CODE;
		else if (kohoSort == KOHOSORT_HEAD)
			packet->kohoFlags |= KOHOFLAG_SORT_HEAD;
		else if (kohoSort == KOHOSORT_TAIL)
			packet->kohoFlags |= KOHOFLAG_SORT_TAIL;
	}
	if (engine->decEnable)
		packet->decEnable = 1;
	else
		packet->decEnable = 0;
	if (prevDecEnable)
		packet->prevDecEnable = 1;
	else
		packet->prevDecEnable = 0;

	packet->cursor = clientCursor;
	if (dispFlags & DISPFLAG_TEXT) {
		if (packDispSize) {
			CompositionInfoSet(packet);
		} else {
			dispYomiPos[0] = 0;
			dispTextPos[0] = 0;
		}
	}
	packet->dispLen = packet->dispLen / sizeof(unsigned short);
	packet->dispChangeTop = packet->dispChangeTop / sizeof(unsigned short);
	packet->cursor = packet->cursor / sizeof(unsigned short);
	packDispText[packet->dispLen] = 0;
	packet->shiftEijiOn = shiftEijiOn;

	/* The names of the modes, the system line and the error message. */
	packet->modeText = modeText;
	packet->modeAttr = modeAttr;
	if (dispFlags & DISPFLAG_MODE) {
		packet->modeTextLen = modeTextLen;
		if (status == STATUS_HANKAKU && hanMode)
			DfCompositionInfoSet(packet);
	} else {
		packet->modeTextLen = 0;
	}
	packet->sysText = sysText;
	packet->sysAttr = sysAttr;
	packet->sysLine = &sysLine;
	if (dispFlags & DISPFLAG_SYSLINE) {
		packet->sysTextLen = sysMsgOn & ~SYSMSG_NEXT_KEY;
		packet->sysTextLen = DispClmToCtr(packet->sysTextLen, sysText);
		if (SysLIndxCheck())
			packet->dispFlags |= DISPFLAG_SYSLINE_GONE;
	} else {
		packet->sysTextLen = 0;
	}
	packet->errText = errText;
	packet->errTextLen = errTextLen;
	packet->errKind = errKind;
	packet->errIcon = errIcon;
	errTextLen = errKind = errIcon = 0;

	/* The state and the modes. */
	mode = rotMode;
	switch (mode) {
	case ROTMODE_CODE:
		mode = ROTMODE_CLIENT_CODE;
		break;
	case ROTMODE_KIGOU:
		mode = ROTMODE_CLIENT_KIGOU;
		break;
	}
	packet->statusAndRotMode = status * 256 + mode;
	packet->modeStateNo = GetAtModeStateNo();
	if (packet->modeStateNo != prevModeStateNo)
		packet->dispFlags |= DISPFLAG_STATE;
	prevModeStateNo = packet->modeStateNo;
	kan = engine->kanMode;
	kote = koteMode;
	/* There is no half-width hiragana. */
	if ((kan & (YOMI_HIRAGANA | YOMI_HAN)) == (YOMI_HIRAGANA | YOMI_HAN)) {
		kan &= ~YOMI_HIRAGANA;
		kan |= YOMI_KATAKANA;
	}
	if ((kote & (YOMI_HIRAGANA | YOMI_HAN)) == (YOMI_HIRAGANA | YOMI_HAN)) {
		kote &= ~YOMI_HIRAGANA;
		kote |= YOMI_KATAKANA;
	}
	if (kote)
		packet->charMode = (unsigned char)(kote | YOMI_FIXED);
	else
		packet->charMode = kan;
	if (grphMode)
		packet->charMode |= CHARMODE_DIRECT;
	if (!engine->kanaInput)
		packet->charMode |= CHARMODE_ROMAJI;
	packet->henkanAndGakuMode = engine->henkanMode * 256 + gakuMode;
	packet->tkStateAndHanMode = tkState * 256 + hanMode;
	mode = codeMode;
	if (mode < CODEMODE_KUTEN)
		mode ^= 1; /* CODEMODE_* to CMCODEMODE_* */
	packet->codeMode = mode;
	packet->okuriMode = okuriMode;
	mode = mapMem->kutouten;
	if (kutoMode == 1)
		mode |= KUTOUTENMODE_ON;
	packet->kutouten = mode;
	packet->koteAndKanMode = kote * 256 + kan;
	packet->fukugoAndKougoMode = engine->fukugoKind * 256 + engine->kougoMode;
	packet->systemDicNo = engine->systemDicNo;
	packet->activeDicNo = engine->activeDicNo;
	packet->signOn = signOn;
	packet->decideKind = decideKind;
	packet->statusKeyKind = statusKeyKind;
	packet->clientReq = beepReq | kanaLockReq;
	packet->engine = engine;
	packet->manager = this;

	/* The message, the old one and the new one: the list of the candidates opens and closes with it. */
	if (inputState == INPUT_KOHO && (prevGuide == GUIDE_KOHO || prevGuide == GUIDE_KOHO_AGAIN))
		guide = GUIDE_KOHO_END;
	else if (prevGuide == GUIDE_KOHO_END && !kohoNum)
		guide = GUIDE_NONE;
	oldGuide = LOBYTE(prevGuide) | HIBYTE(prevGuide);
	newGuide = LOBYTE(guide) | HIBYTE(guide);
	packet->guide = oldGuide * 256 + newGuide;
	/* GUIDE_NONE has the bits of GUIDE_KOHO too: the client is told even if it has no list open. */
	if (kohoListChanged && guide & GUIDE_KOHO) {
		packet->dispFlags |= DISPFLAG_KOHO_CHANGE;
		kohoListChanged = 0;
	}
	if (guide == prevGuide)
		return;
	if (guide == GUIDE_NONE || guide == GUIDE_KOHO_END) {
		if (prevGuide & GUIDE_KOHO)
			packet->dispFlags |= DISPFLAG_KOHO_CLOSE;
		if (guide == GUIDE_NONE)
			reconvOrgShown = 0;
		return;
	}
	if (guide & GUIDE_KOHO) {
		packet->dispFlags |= DISPFLAG_KOHO_OPEN;
		return;
	}
	if (no != CMCALL_TRANS)
		return;
	packet->result = CMRES_GUIDE | newGuide;
	if (guide == GUIDE_DELETE_WORD && prevGuide != GUIDE_NONE && prevGuide & GUIDE_KOHO)
		packet->dispFlags |= DISPFLAG_KOHO_CLOSE;
	if (guide & GUIDE_MENU) {
		/* The menu is only opened: the message of before is still there. */
		guide = prevGuide;
		packet->guide = packet->guide >> 8 | (packet->guide & 0xFF00);
	} else {
		guide = GUIDE_NONE;
		packet->guide = (packet->guide & 0xFF00) | 0x00FF;
	}
	return;
}

/* From columns of the system line to characters: only the half-width ones take one column. */
short CManager::DispClmToCtr(short col, unsigned short *text)
{
	int i;
	unsigned short c;

	for (i = 0; i < col; i++) {
		c = text[i];
		if (c >= ' ' && c < 0x7F)
			continue;
		if (c >= UCS_HAN_KUTEN && c <= UCS_HAN_HANDAKUTEN)
			continue;
		col--;
	}
	return i;
}

/* What is new on the system line, for SYSLINE. Returns 1 if a kind has gone, but not all the line. */
int CManager::SysLIndxCheck()
{
	unsigned long changed;
	int gone = 0;
	short state = 0; /* 1 = there is a message, 2 = there was one before the call */

	if (sysMsgOn)
		state |= 1;
	if (prevSysMsgOn)
		state |= 2;
	if (!state)
		goto end;
	if (state == 2) {
		sysLine.gone = sysLine.kinds;
		sysLine.kinds = 0;
		sysLine.guideKind = 0;
		sysLine.guideFlags = 0;
		sysLine.prevGuideKind = 0;
		sysLine.prevGuideFlags = 0;
		sysLine.itemNum = 0;
		sysLine.itemCur = 0;
		sysLine.noteKind = SYSNOTE_NONE;
		sysLine.unk_2C = 0;
		sysLine.items[0] = 0;
		sysLine.note[0] = 0;
	} else {
		if (sysLine.guideKind == sysLine.prevGuideKind) {
			sysLine.prevGuideKind = 0;
			sysLine.prevGuideFlags = 0;
		}
		sysLine.kinds = sysLine.guideKind | sysLine.prevGuideKind;
		if (prevSysKinds != sysLine.kinds) {
			changed = sysLine.kinds;
			changed &= ~prevSysKinds;
			sysLine.shown = sysLine.kinds & changed;
			changed = ~sysLine.kinds;
			sysLine.gone = prevSysKinds & changed;
			if (sysLine.gone)
				gone = 1;
		}
	}
end:
	return gone;
}

/* Where the phrases of the text being typed begin, in the text and in its reading, and the kind of the reading. */
void CManager::CompositionInfoSet(_tagATOKCEPACKET *packet)
{
	int i;
	int len;
	short fixed;
	short input;
	short num;
	short total;
	short yomiEnd;

	dispYomiPos[0] = 0;
	dispTextPos[0] = 0;
	if (inputState == INPUT_KUGIRI) {
		/* The phrase that is changed: its reading up to the end that the user gives, and the rest of it. */
		CompositionInfoSetSub(0, engine->bunsetuStart, 0, 0, 0);
		yomiEnd = kugiriYomiEnd;
		if (kugiriYomiEnd == cursor)
			num = 1;
		else
			num = 2;
		dispYomiPos[engine->bunsetuStart + 1] = dispYomiPos[engine->bunsetuStart] + cursor;
		mstring(&dispYomiAttr[engine->yomiStart], cursor, DISPCOL_MIHENBUN);
		if (num == 2) {
			dispYomiPos[engine->bunsetuStart + 2] = dispYomiPos[engine->bunsetuStart] + kugiriYomiEnd;
			mstring(&dispYomiAttr[engine->yomiStart + cursor], kugiriYomiEnd - cursor, DISPCOL_INPUT);
		}

		i = dispTextPos[engine->bunsetuStart];
		len = packDispSize / sizeof(unsigned short);
		fixed = input = 0;
		/* NOTE: bug: a fixed character after the cursor (KoteiCol) ends it: the next places are too low */
		for (; i < len; i++) {
			if (packDispAttr[i] == DISPCOL_MIHENBUN || packDispAttr[i] == DISPCOL_KOTEIBUN)
				fixed++;
			else if (packDispAttr[i] == DISPCOL_INPUT)
				input++;
			else
				break;
		}
		total = fixed + input;
		dispTextPos[engine->bunsetuStart + 1] = dispTextPos[engine->bunsetuStart] + fixed;
		if (input)
			dispTextPos[engine->bunsetuStart + 2] = dispTextPos[engine->bunsetuStart + 1] + input;
		packet->bunsetuNum += num;
		/* NOTE: bug: total lacks the comments of the phrases before bunsetuStart: the places are too low */
		CompositionInfoSetSub(engine->bunsetuStart, engine->bunsetuStart + engine->bunsetuNum, num, total,
		    yomiEnd);
	} else {
		if (inputState <= INPUT_READING) {
			CompositionInfoSetSub(0, engine->bunsetuStart, 0, 0, 0);
			i = engine->bunsetuStart;
		} else {
			CompositionInfoSetSub(0, engine->bunsetuStart + engine->bunsetuNum, 0, 0, 0);
			i = engine->bunsetuStart + engine->bunsetuNum;
		}
		if (inputState <= INPUT_READING || engine->henkanMode == HENKANMODE_AUTO) {
			/* What is not converted yet is a phrase. */
			if ((unsigned short)(engine->yomiStart + engine->yomiLen + inputLen)
			    > (unsigned short)dispYomiPos[i]) {
				dispTextPos[i + 1] = packDispSize / sizeof(unsigned short);
				dispYomiPos[i + 1] = engine->yomiStart + engine->yomiLen;
				mstring(&dispYomiAttr[dispYomiPos[i]], dispYomiPos[i + 1] - dispYomiPos[i],
				    DISPCOL_INPUT);
				packet->bunsetuNum = i + 1;
			}
		}
	}
}

/*
 * The phrases from `start` to the one before `end`. There are num more before them on the screen: textLen and yomiLen
 * are the lengths of these.
 */
void CManager::CompositionInfoSetSub(short start, short end, short num, short textLen, short yomiLen)
{
	int i;
	int len;
	int cmntSize;

	for (i = start, cmntSize = 0; i < end; i++) {
		mstring(&dispYomiAttr[(unsigned short)(engine->yomiPos[i] + engine->yomiStart) + yomiLen],
		    engine->yomiPos[i + 1] - engine->yomiPos[i],
		    packDispAttr[(unsigned short)((unsigned short)(engine->hyokiPos[i] + engine->hyokiStart) / 2)
		        + textLen + cmntSize]);
		len = cmntManager->getCmntStrLen(i);
		if (len) {
			if (cmntGuideOn == 1)
				cmntSize += cmntIndexLen;
			else
				cmntSize += cmntOpenLen + len + cmntCloseLen;
		}
		dispTextPos[num + (i + 1)] =
		    (unsigned short)((unsigned short)(engine->hyokiPos[i + 1] + engine->hyokiStart) / 2) + textLen
		    + cmntSize;
		dispYomiPos[num + (i + 1)] = (unsigned short)(engine->yomiPos[i + 1] + engine->yomiStart) + yomiLen;
	}
}

/* The text of the half-width mode is the accent that waits for its letter. */
void CManager::DfCompositionInfoSet(_tagATOKCEPACKET *packet)
{
	unsigned short *text;
	short size;
	short kind;

	if (tkState && tkState != TKSTATE_THROUGH) {
		kind = tkState;
		text = ModeTdrjKindStrAddr[kind];
		size = ModeTdrjKindStrSize[kind];
		copynum_w(size, text, packDispText);
		mstring_w(packDispAttr, size, DISPCOL_INPUT);
		dispYomiPos[1] = 0; /* redundant as written */
		dispTextPos[0] = 0;
		dispTextPos[1] = dispYomiPos[1] = size;
		packDispSize = clientCursor = size;
		packet->bunsetuNum = 1;
	} else {
		packDispSize = clientCursor = 0;
		packet->bunsetuNum = 0;
	}
	packet->dispLen = packDispSize;
	packet->cursor = clientCursor;
	packet->dispChangeTop = 0;
	packet->yomiLen = 0;
	packet->dispFlags |= DISPFLAG_TEXT | DISPFLAG_ATTR | DISPFLAG_CURSOR;
	packDispText[packet->dispLen] = 0;
}
