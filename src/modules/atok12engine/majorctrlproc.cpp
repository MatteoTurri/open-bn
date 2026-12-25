/*
 * CManager: whether the input of Japanese is on (kanjiOn): the calls that turn it on and off, and the keys that work
 * when it is off.
 */

#include "consthin.h"
#include "cmanager.h"
#include "funcno.h"

/* The first look at a call. Returns 0 if there is nothing else to do. */
int CManager::MajorCtrlProc(unsigned short no, _tagATOKCEPACKET *packet)
{
	unsigned short code;

	if (no == CMCALL_TRANS || no == CMCALL_TRANS_CHECK) {
		code = packet->key & ~KEYCODE_CAPS;
		if (IsMojiKey(code) == 1)
			return -1;
		if (code == (KEYCODE_SHIFT | VKEY_151))
			packet->key &= ~KEYCODE_SHIFT;
	}
	if (!kanjiOn)
		return OffStateMct(no, packet);
	else
		return TransStateMct(no, packet);
}

int CManager::OffStateMct(unsigned short no, _tagATOKCEPACKET *packet)
{
	if (IsKanjiKey(no, packet)) { /* redundant as written; the same below */
		if (InputInt(CMCALL_KEY_KANJI_ON, packet))
			return -1;
		kanjiOn = 1;
	} else if (IsOffEnableVKey(no, packet)) {
	} else if (no == CMCALL_KANJI_ON) {
		InputInt(no, packet);
		kanjiOn = 1;
	} else if (no == CMCALL_KANJI_OFF) {
		packet->result = CMRES_NONE;
	} else {
		return -1;
	}
	return 0;
}

int CManager::TransStateMct(unsigned short no, _tagATOKCEPACKET *packet)
{
	if (IsKanjiKey(no, packet)) {
		if (InputInt(CMCALL_KEY_KANJI_OFF, packet))
			return -1;
		kanjiOn = 0;
	} else if (no == CMCALL_KANJI_OFF) {
		InputInt(no, packet);
		kanjiOn = 0;
	} else if (no == CMCALL_KANJI_ON) {
		packet->result = CMRES_KEY;
	} else {
		return -1;
	}
	return 0;
}

/* Whether it is the key that turns the input on and off: never, that is left to CMCALL_KANJI_ON and _OFF. */
int CManager::IsKanjiKey(unsigned short no, _tagATOKCEPACKET *packet)
{
	return 0;
}

/* Takes a character in UCS-2, or a key that works in FNGSTATE_OFF. Returns 0 for any other one. */
int CManager::IsOffEnableVKey(unsigned short no, _tagATOKCEPACKET *packet)
{
	unsigned short code;

	if (no == CMCALL_TRANS) {
		code = packet->key;
		if (code == CMKEY_UNICODE) {
			DBCrtn(packet->ch);
			KanWritePack(packet);
			return 1;
		}
		code &= ~KEYCODE_CAPS;
		/* NOTE: bug: every VKEY_* has a bit of KEYCODE_FNO: F2 (0x0122) is taken for FNO_MENU, which is 0x22 */
		if (code & KEYCODE_FNO && IsEnableVfkey(code & 0xFF, FNGSTATE_OFF)) {
			clientFno = 0;
			packet->result = CMRES_NONE;
			fno = code & 0xFF;
			JmpKanTable();
			if (clientFno) {
				clientFno -= FNO_CLIENT(0);
				clientFno &= 0xFF;
				packet->result = clientFno + CMRES_CLIENT_FNO;
			}
			clientFno = 0;
			return 1;
		}
	}
	return 0;
}
