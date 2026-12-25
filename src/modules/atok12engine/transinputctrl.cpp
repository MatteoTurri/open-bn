/*
 * CManager: the keys that change the kind of input.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cmanager.h"
#include "funcno.h"

/* Returns 0 if the key was used: it changes the kind of input, and that can change now. */
int CManager::TransInputCtrl(_tagATOKCEPACKET *packet)
{
	unsigned short key = packet->key;
	short no;

	if (key == CMKEY_MOUSE || key == CMKEY_UNICODE)
		return -1;
	no = IctCtrlKeyToFno(key, packet);
	if (no == FNO_CHAR || no == FNO_NONE)
		return -1;
	else
		return IctCtrlProc(no, packet);
}

short CManager::IctCtrlProc(short no, _tagATOKCEPACKET *packet)
{
	short result = -1;

	switch (no) {
	case FNO_SWITCH_KANJI_HAN:
		result = KtohKeyProc(packet);
		break;
	case FNO_MENU_IM:
		result = MenuImKeyProc(packet);
		break;
	case FNO_KANJI:
		result = KanOffKeyProc(packet);
		break;
	case FNO_SWITCH_ROTMODE:
		result = SwtchRotKeyProc(packet);
		break;
	case FNO_TO_KANJI:
		result = ToKanKeyProc(packet);
		break;
	case FNO_TO_HAN:
		result = ToHanKeyProc(packet);
		break;
	case FNO_TO_CODE:
		result = ToCodeKeyProc(packet);
		break;
	case FNO_TO_KIGOU:
		result = ToKigoKeyProc(packet);
		break;
	}
	return result;
}

/* The function of a key that changes the kind of input, FNO_CHAR for a character, or FNO_NONE. */
short CManager::IctCtrlKeyToFno(short key, _tagATOKCEPACKET *packet)
{
	unsigned long state;
	short no;

	key &= ~CMKEY_4000;
	if (IsMojiKey(key) == 1)
		return FNO_CHAR;
	state = IctCtrlGetState();
	if (state == 0)
		return FNO_NONE;
	no = GetFkeyNo(key, state);
	if (no != FNO_CHAR && no != FNO_NONE && rotOn && mapMem->fkeyState[no] & FNGSTATE_CONTROL)
		return no;
	return FNO_NONE;
}

/* Returns 0 in the states that these keys cannot leave, such as those where something is typed. */
unsigned long CManager::IctCtrlGetState()
{
	unsigned long state = 0;

	switch (status) {
	case STATUS_INPUT:
		state = FNGSTATE_INPUT;
		break;
	case STATUS_HANKAKU:
		state = FNGSTATE_HANKAKU;
		break;
	case STATUS_CODE:
		state = FNGSTATE_CODE;
		break;
	case STATUS_KIGOU:
		state = FNGSTATE_KIGOU;
		break;
	}
	return state;
}

/* Returns 0 if the key was used while the input is off: none is. */
int CManager::IctOffTransMain(short key, _tagATOKCEPACKET *packet)
{
	return -1;
}
