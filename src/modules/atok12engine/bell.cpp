/*
 * CManager: what the client is to do with the keyboard: a beep, and the kana lock.
 */

#include "consthin.h"
#include "atfindresource.h"
#include "cmanager.h"
#include "mgrdata.h"

void CManager::Bell()
{
	if (!errBeepOn)
		return;
	beepReq = CMREQ_BEEP;
	return;
}

int CManager::ch_nsen()
{
	return 0;
}

void CManager::KanaLockOn()
{
	kanaLockReq = KANALOCK_ON;
	if (kanaLockOn && kanaLockSubOn) {
		if (CheckChangeKanjiInputMode(1))
			SwitchMojiAorK(KANAALPH_LAST);
	}
}

void CManager::KanaLockOff()
{
	kanaLockReq = KANALOCK_OFF;
	if (kanaLockOn && kanaLockSubOn) {
		if (CheckChangeKanjiInputMode(0))
			SwitchMojiAorK(KANAALPH_LAST);
	}
}

void CManager::KanaLockXor()
{
	kanaLockReq = KANALOCK_SWITCH;
	if (kanaLockOn && kanaLockSubOn) {
		/* NOTE: bug: it is always 0: the switch puts the kana lock on, and never off */
		if (GetCurrentKanaLock()) /* redundant as written */
			KanaLockOff();
		else
			KanaLockOn();
	}
}

/* The mode has changed: the kana lock goes with it. */
void CManager::AutoKanaLock(short req)
{
	if (kanaLockOn && status != STATUS_OFF)
		kanaLockReq = req;
}

/* Whether the mode has to change between kana and letters, for the kana lock to be `kana`. */
int CManager::CheckChangeKanjiInputMode(int kana)
{
	if (engine->kanaInput == 1
	    && (status == STATUS_INPUT || status == STATUS_CONVERSION || status == STATUS_KIGOU_CALLED)) {
		if (kana != GetExpectKanjiInputKanaState())
			return 1;
	}
	return 0;
}

/* Whether the mode of the characters takes kana from the keyboard. */
int CManager::GetExpectKanjiInputKanaState()
{
	unsigned char mode;

	mode = engine->kanMode;
	if (koteMode)
		mode = koteMode;
	if (grphMode || mode & YOMI_ALPHA)
		return 0;
	return 1;
}

short CManager::GetExpectInputModeKanaState()
{
	int state;

	state = KANASTATE_ANY;
	if (engine->kanaInput == 1) {
		switch (status) {
		case STATUS_INPUT:
		case STATUS_CONVERSION:
		case STATUS_KIGOU_CALLED:
			if (GetExpectKanjiInputKanaState())
				state = KANASTATE_YES;
			else
				state = KANASTATE_NO;
			break;
		case STATUS_HANKAKU:
			if (kanaLockHanOn)
				state = KANASTATE_NO;
			break;
		case STATUS_CODE:
		case STATUS_CODE_TYPED:
		case STATUS_KIGOU:
			state = KANASTATE_NO;
			break;
		default:
			break;
		}
	}
	return state;
}
