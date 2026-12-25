/*
 * CManager: a key from the client goes to the part of the input that is on.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"
#include "mgrdata.h"

/* A key, for the kind of input that is on. */
void CManager::TransProc(_tagATOKCEPACKET *packet)
{
	if (transOn == 0) {
		IctOffTrans(packet);
	} else if (TransInputCtrl(packet)) {
		switch (rotMode) {
		case ROTMODE_KANJI:
		case ROTMODE_HANKAKU:
			if (sepaThreadOn && status == STATUS_CONVERSION) {
				unsigned short key = packet->key & ~CMKEY_4000;
				unsigned short kinds = kutoutenHenkanKinds;

				if (engine->henkanMode == HENKANMODE_AUTO)
					kutoutenHenkanKinds = KUTOHENKAN_ALL;
				/* Only a character that cannot begin a conversion does not wait for the analysis. */
				if (IsMojiKey(key) != 1 || IsHenChar(key & 0xFF, spkgtbl))
					WaitSepaThread();
				kutoutenHenkanKinds = kinds;
			}
			KanmTransProc(packet);
			break;
		case ROTMODE_KIGOU:
		case ROTMODE_CODE:
			CodmInt(packet);
			if (toKanji == TOKANJI) {
				toKanji = 0;
				InputM_Start(ROTMODE_KANJI);
			}
			break;
		}
	}
}

/* While the input of Japanese is off every key goes to the program. */
void CManager::IctOffTrans(_tagATOKCEPACKET *packet)
{
	short key = packet->key; /* redundant as written */

	key = packet->key;
	if (key == CMKEY_MOUSE || key == CMKEY_UNICODE) {
		ThrowWritePackR(packet);
		return;
	}
	key &= ~CMKEY_4000;
	if (IctOffTransMain(key, packet)) /* redundant as written */
		ThrowWritePackR(packet);
}

/* Tells the client if the key would be used: CMRES_NONE, or CMRES_KEY if it goes to the program. */
void CManager::TransProcCheck(_tagATOKCEPACKET *packet)
{
	short key;
	short no;

	packet->result = CMRES_NONE;
	key = packet->key;
	if ((key == CMKEY_MOUSE || key == CMKEY_UNICODE) && status != STATUS_OFF)
		return;
	key &= ~CMKEY_4000;
	switch (status) {
	case STATUS_OFF:
		packet->result = CMRES_KEY;
		break;
	case STATUS_INPUT:
		no = IsFncKey(key, packet);
		if (no == FNO_CHAR) {
			if (MojiUnchangeCheck(key))
				packet->result = CMRES_KEY;
		} else if (no == FNO_NONE) {
			unsigned short fkey;

			packet->result = CMRES_KEY;
			fkey = GetFkeyNo(key, FNGSTATE_INPUT);
			if (fkey != (unsigned short)FNO_CHAR && fkey != (unsigned short)FNO_NONE) {
				if (mapMem->fkeyState[fkey] & FNGSTATE_AMET) {
					unsigned short bit = 1 << (fkey - FNO_AMET);

					if (ametOn & bit)
						packet->result = CMRES_NONE;
				}
			}
		}
		break;
	case STATUS_CONVERSION:
		break;
	case STATUS_HANKAKU:
		no = IsFncKey(key, packet);
		if (no == FNO_CHAR) {
			packet->result = CMRES_KEY;
			if (hanMode) {
				this->key = key;
				if (ChkTKOpe())
					packet->result = CMRES_NONE;
			}
		} else if (no == FNO_NONE) {
			packet->result = CMRES_KEY;
			if (hanMode) {
				this->key = key;
				if (ChkTKOpe())
					packet->result = CMRES_NONE;
			}
		}
		break;
	case STATUS_CODE:
	case STATUS_KIGOU:
		no = IsFncKey(key, packet);
		if (no == FNO_NONE)
			packet->result = CMRES_KEY;
		break;
	case STATUS_CODE_TYPED:
	case STATUS_DELETE_WORD:
	case STATUS_KIGOU_CALLED:
		break;
	default:
		break;
	}
	if (packet->result == CMRES_KEY) {
		SetPreKakuFlg(PREKAKU_NONE);
		SetbDocFeedAddMode(0);
		undoclr();
	}
}

/* Returns the function (FNO_*) of the key in the present status, or FNO_CHAR or FNO_NONE. */
short CManager::IsFncKey(short key, _tagATOKCEPACKET *packet)
{
	short no = IctCtrlKeyToFno(key, packet);

	if (no == FNO_CHAR || no == FNO_NONE) {
		switch (rotMode) {
		case ROTMODE_KANJI:
		case ROTMODE_HANKAKU:
			no = KeyToFno(key);
			break;
		case ROTMODE_KIGOU:
		case ROTMODE_CODE:
			no = CodmKeyToFno(key);
			break;
		}
	}
	return no;
}
