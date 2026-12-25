/*
 * CManager: a key in the input by code and in the choice of a symbol, and its answer.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"

void CManager::CodmInt(_tagATOKCEPACKET *packet)
{
	packet->result = CMRES_NONE;
	CodmTransProc(packet);
}

void CManager::CodmTransProc(_tagATOKCEPACKET *packet)
{
	if (!CodmReadPack(packet)) /* redundant as written */
		CodmTransMain();
	CodmWritePack(packet);
}

/* Always returns 0. */
int CManager::CodmReadPack(_tagATOKCEPACKET *packet)
{
	key = packet->key;
	if (key == CMKEY_UNICODE) {
		unicodeKey = packet->ch;
		return 0;
	}
	return 0;
}

void CManager::CodmWritePack(_tagATOKCEPACKET *packet)
{
	packet->outKey = packet->key;
	switch (packKind) {
	case PACK_NONE:
		writePack01_cod(packet);
		break;
	case PACK_THROW:
		writePack02_cod(packet);
		break;
	case PACK_DECIDE:
		writePack03_cod(packet);
		break;
	default:
		writePack01_cod(packet);
		break;
	}
}

/* Nothing is decided: a function for the client, if the key is one of those. */
void CManager::writePack01_cod(_tagATOKCEPACKET *packet)
{
	NonFixWritePackR(packet);
	if (clientFno) {
		unsigned short result;

		clientFno -= FNO_CLIENT(0);
		clientFno &= 0xFF;
		result = clientFno + CMRES_CLIENT_FNO;
		packet->result = result;
		if (result == CMRES_CLIENT_FNO + 2 || result == CMRES_CLIENT_FNO + 3 || result == CMRES_CLIENT_FNO + 4)
			rundoclr();
		clientFno = 0;
	} else if (clientResult) { /* redundant as written */
		packet->result = clientResult;
		SetPreKakuFlg(PREKAKU_NONE);
		SetbDocFeedAddMode(0);
		undoclr();
		clientResult = 0;
	}
}

void CManager::writePack02_cod(_tagATOKCEPACKET *packet)
{
	ThrowWritePackR(packet);
}

/* The character that is decided. */
void CManager::writePack03_cod(_tagATOKCEPACKET *packet)
{
	dispFlags &= ~DISPFLAG_TEXT;
	dispFlags |= DISPFLAG_DECIDE;
	packet->result = CMRES_DECIDE;
	packet->decideLen = decideSize / sizeof(unsigned short);
	if (decideSize)
		packet->outKey = engine->decideHyoki[0];
	packet->decideText = engine->decideHyoki;
	packet->decideYomi = engine->decideYomi;
	packet->decideYomiLen = 0;
	packet->decideNum = 1;
	packet->decideTextPos = decideTextPos;
	packet->decideYomiPos = decideYomiPos;
	packet->decideAttr = decideAttr;
	/* A character has no reading */
	engine->decideYomi[0] = '?';
	decideTextPos[0] = 0;
	decideTextPos[1] = 1;
	decideYomiPos[0] = 0;
	decideYomiPos[1] = 0;
	decideAttr[0] = YOMI_FIXED_ALPHA;
}
