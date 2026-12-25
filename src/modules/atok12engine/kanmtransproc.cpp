/*
 * CManager: a key in the input of kanji, from the packet of the client to the answer that goes back in it: the text
 * that the key has decided, or that the key is not used.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"

/* CMRES_* of the key that is being read. */
static unsigned short keyResult;

/* CManager::decideAttr: the attributes that the client knows. */
#define DECIDEATTR_MASK (YOMI_MASK | YOMI_DIRECT)

/*
 * How a key is used:
 * - TransProc() (transproc.cpp) sends here the keys of the input of kanji and of the half-width one. Those of the input
 *   by code and of the symbols go to CodmInt() (codmint.cpp).
 * - KanReadPack() takes the key from the packet.
 * - KanTransMain() (kantransmain.cpp) finds its function, FNO_*, and does it. What the client has to know is left in
 *   packKind, PACK_*; a text that is decided, in CConvertEngine::decide*.
 * - KanWritePack() writes them in the packet.
 * - KanmPreProc(): a key can decide the text that is there and be the first one of the next text (keyAgainReq): then it
 *   goes through KanTransMain() and KanWritePack() a second time, with keyAgain, before the client has its answer.
 */
void CManager::KanmTransProc(_tagATOKCEPACKET *packet)
{
	unsigned short result;
	unsigned short value;

	if (!KanReadPack(packet))
		KanTransMain();
	KanWritePack(packet);
	result = packet->result;
	if (ametKeyOn == 1) {
		packet->key = ametKey;
		dispFlags |= DISPFLAG_TEXT;
		packet->result = ametKey;
		DicFileClose();
		ametKeyOn = 0;
	} else if (!result) {
		if (clientFno) {
			clientFno -= FNO_CLIENT(0);
			clientFno &= 0xFF;
			value = clientFno + CMRES_CLIENT_FNO;
			packet->result = value;
			if (value == CMRES_CLIENT_FNO + 2 || value == CMRES_CLIENT_FNO + 3
			    || value == CMRES_CLIENT_FNO + 4) {
				DicFileClose();
				rundoclr();
			}
			clientFno = 0;
		} else if (clientResult) { /* redundant as written */
			packet->result = clientResult;
			SetPreKakuFlg(PREKAKU_NONE);
			SetbDocFeedAddMode(0);
			undoclr();
			clientResult = 0;
		}
	} else {
		keyAgain = 1;
		value = sysMsgOn;
		sysMsgOn &= 0xFF;
		KanmPreProc(packet);
		if (result != PACK_UNDO)
			sysMsgOn = value;
		keyAgain = 0;
		packet->result = result;
		if (result == PACK_UNDO)
			packet->result = CMRES_UNDO;
		else if (result == PACK_DECIDE_PART)
			packet->result = CMRES_DECIDE;
	}
}

/* After the answer is in the packet: the second use of the key, the screen, the text that comes back (UndoProc()). */
void CManager::KanmPreProc(_tagATOKCEPACKET *packet)
{
	short kind = packKind;

	packKind = PACK_NONE;
	switch (kind) {
	case PACK_DECIDE:
	case PACK_DECIDE_PART:
		if (kind == PACK_DECIDE) {
			if (kigouDecided == 1)
				kigouDecided = 0;
			else
				return;
		}
		if (keyAgainReq == 1) {
			packet->key = key;
			KanTransMain();
			KanWritePack(packet);
			dispFlags |= DISPFLAG_TEXT;
			keyAgainReq = 0;
			return;
		}
		dispSize = 1;
		SysDisp();
		dispFlags |= DISPFLAG_TEXT;
		packDispText[0] = '\0';
		break;
	case PACK_UNDO:
		UndoProc();
		dispFlags |= DISPFLAG_TEXT;
		packDispText[0] = '\0';
		break;
	}
	if (keyAgain != 1) { /* redundant as written */
		packet->decideLen = 0;
		packet->decideYomiLen = 0;
		packet->decideNum = 0;
		writePack99(packet);
	}
}

/* Returns 1 if there is nothing else to do for the key: it is for the client, and not for the input. */
int CManager::KanReadPack(_tagATOKCEPACKET *packet)
{
	short code = packet->key;

	key = code;
	if (code == CMKEY_MOUSE) {
		SetMcPtoG(packet);
		return 0;
	}
	if (code == CMKEY_UNICODE) {
		unicodeKey = packet->ch;
		return 0;
	}
	code &= ~CMKEY_4000;
	if (IsMojiKey(code) != 1) {
		if (status == STATUS_CONVERSION && TaroTkKeyCheck(code, &keyResult)) {
			packKind = keyResult; /* writePack01() makes it PACK_NONE: the client has only statusKeyKind */
			return 1;
		}
		if (AMETKeyCheck(code, &keyResult)) {
			ametKey = keyResult;
			ametKeyOn = 1;
			packKind = PACK_NONE;
			return 1;
		}
	}
	return 0;
}

/* The keys that Ichitaro (the word processor, "Taro") keeps for itself while a text is typed. */
int CManager::TaroTkKeyCheck(short code, unsigned short *result)
{
	int i;

	for (i = 0; i < CLIENTKEY_MAX; i++) {
		if (code == tKeyCode[i]) {
			*result = CMRES_STATUS_KEY;
			statusKeyKind = STATUSKEY_T;
			AmriPut();
			SysDisp();
			return 1;
		}
		if (code == sKeyCode[i]) {
			*result = CMRES_STATUS_KEY + 0x100;
			statusKeyKind = STATUSKEY_S;
			AmriPut();
			SysDisp();
			return 1;
		}
	}
	return 0;
}

/* The keys that change the table of the keys (AMET). */
int CManager::AMETKeyCheck(short code, unsigned short *result)
{
	short no;
	unsigned short bit;

	if (status != STATUS_CONVERSION && status != STATUS_INPUT)
		return 0;
	no = GetFkeyNo(code, GetFngStateBit());
	if (no != FNO_CHAR && no != FNO_NONE && (mapMem->fkeyState[no] & FNGSTATE_AMET)) {
		*result = no - FNO_AMET;
		*result = *result & 0xFF;
		bit = 1 << *result;
		if (status == STATUS_CONVERSION || (ametOn & bit)) {
			*result = *result | CMRES_AMET;
			if (kohoNum)
				KohoSelKaku();
			return 1;
		}
	}
	return 0;
}

void CManager::KanWritePack(_tagATOKCEPACKET *packet)
{
	if (keyAgain == 1) {
		if (packKind == PACK_DECIDE)
			writePackAdd(packet);
		return;
	}
	packet->outKey = packet->key;
	switch (packKind) {
	case PACK_NONE:
		writePack01(packet);
		break;
	case PACK_THROW:
		writePack02(packet);
		break;
	case PACK_DECIDE:
		writePack03(packet);
		break;
	case PACK_UNDO:
		writePack04(packet);
		break;
	case PACK_DECIDE_PART:
		writePack03(packet);
		break;
	default:
		writePack01(packet);
		break;
	}
}

/* Nothing is decided. */
void CManager::writePack01(_tagATOKCEPACKET *packet)
{
	if (packKind != PACK_RECONVERT && packKind != PACK_ASK_HISTORY)
		packKind = PACK_NONE;
	packet->decideLen = 0;
	packet->decideYomiLen = 0;
	packet->decideNum = 0;
	packet->decideText = engine->decideHyoki;
	packet->decideYomi = engine->decideYomi;
	phraseSet01(packet, 0);
	writePack99(packet);
	return;
}

/* The key is not used. */
void CManager::writePack02(_tagATOKCEPACKET *packet)
{
	ThrowWritePack(packet);
	phraseSet01(packet, 0);
	writePack99(packet);
}

/* A text is decided. */
void CManager::writePack03(_tagATOKCEPACKET *packet)
{
	unsigned short *text;
	short len;
	unsigned short c;

	dispFlags &= ~DISPFLAG_TEXT;
	dispFlags |= DISPFLAG_DECIDE;
	len = decideSize / sizeof(unsigned short);
	packet->decideLen = len;
	text = engine->decideHyoki;
	if (len) {
		if (decidePart) {
			if (decidePart == DECIDEPART_HEAD)
				len = 1;
			/* The first character, or the last one. */
			while (len > 0) {
				c = (unsigned short)*text++;
				len--;
			}
			engine->decideHyoki[0] = c;
			text = engine->decideHyoki;
			packet->decideLen = 1;
		}
		packet->outKey = *text;
	}
	packet->decideText = text;
	packet->decideYomiLen = decideYomiLen;
	packet->decideYomi = engine->decideYomi;
	phraseSet01(packet, decideNum);
	writePack99(packet);
}

/* A decided text comes back: the client takes away as many characters. */
void CManager::writePack04(_tagATOKCEPACKET *packet)
{
	unsigned short len;

	packet->outKey = undoKey;
	if (decidePart)
		len = 1;
	else
		len = decideSize / sizeof(unsigned short);
	packet->decideLen = len;
	packet->decideYomiLen = 0;
	packet->decideNum = 0;
	packet->decideText = engine->decideHyoki;
	packet->decideYomi = engine->decideYomi;
	phraseSet01(packet, 0);
	writePack99(packet);
}

/* The phrases of the text that is decided. */
void CManager::phraseSet01(_tagATOKCEPACKET *packet, short num)
{
	int i;

	packet->decideNum = num;
	packet->decideTextPos = decideTextPos;
	packet->decideYomiPos = decideYomiPos;
	packet->decideAttr = decideAttr;
	decideTextPos[0] = 0;
	decideYomiPos[0] = 0;
	if (decidePart == DECIDEPART_ALL) {
		for (i = 1; i <= num; i++) {
			decideTextPos[i] = engine->decideHyokiPos[i] / sizeof(unsigned short);
			decideYomiPos[i] = engine->decideYomiPos[i];
			decideAttr[i - 1] = decideBunAttr[i] & DECIDEATTR_MASK;
		}
	} else {
		decideTextPos[1] = 1;
		decideYomiPos[1] = 0;
		decideAttr[0] = YOMI_FIXED_ALPHA;
	}
}

void CManager::writePack99(_tagATOKCEPACKET *packet)
{
	packet->result = packKind;
	if (packKind != PACK_NONE && packKind != PACK_DECIDE_PART && packKind != PACK_RECONVERT
	    && packKind != PACK_ASK_HISTORY) {
		SetPreKakuFlg(PREKAKU_NONE);
		SetbDocFeedAddMode(0);
	}
}

/* Adds addChar to the decided text: the character that the second use of the key has decided. */
void CManager::writePackAdd(_tagATOKCEPACKET *packet)
{
	addCharOn = 0;
	if (packet->decideLen >= BUNSETU_MAX)
		return;
	if (packet->decideYomiLen >= BUNSETU_MAX)
		return;
	if (packet->decideNum >= BUNSETU_MAX)
		return;
	packet->decideText[packet->decideLen] = addChar;
	packet->decideYomi[packet->decideYomiLen] = addYomi;
	packet->decideLen = packet->decideLen + 1;
	packet->decideYomiLen = packet->decideYomiLen + 1;
	packet->decideAttr[packet->decideNum] = YOMI_FIXED_ALPHA;
	packet->decideNum = packet->decideNum + 1;
	packet->decideTextPos[packet->decideNum] = packet->decideTextPos[packet->decideNum - 1] + 1;
	packet->decideYomiPos[packet->decideNum] = packet->decideYomiPos[packet->decideNum - 1] + 1;
}
