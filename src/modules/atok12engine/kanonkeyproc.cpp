/*
 * CManager: the keys that turn the input on and off and that change its mode (rotMode). Their functions return 0, or -1
 * if the mode cannot change now, because something is typed.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"
#include "mgrdata.h"

int CManager::KanOnKeyProc(_tagATOKCEPACKET *packet)
{
	short state;

	InputAllM_On();
	InputM_Start(ROTMODE_KANJI);
	NonFixWritePackR(packet);
	state = GetExpectInputModeKanaState();
	if (state == KANASTATE_YES)
		AutoKanaLock(KANALOCK_ON);
	else if (state == KANASTATE_NO)
		AutoKanaLock(KANALOCK_OFF);
	return 0;
}

int CManager::KanOffKeyProc(_tagATOKCEPACKET *packet)
{
	if (InputM_StatSence()) {
		return -1;
	} else {
		InputM_End();
		InputAllM_Off();
		NonFixWritePackR(packet);
		if (engine->kanaInput == 1)
			AutoKanaLock(KANALOCK_OFF);
		status = STATUS_OFF;
		rotMode = 0;
		return 0;
	}
}

int CManager::ToKanKeyProc(_tagATOKCEPACKET *packet)
{
	return InputM_Change(ROTMODE_KANJI, packet);
}

int CManager::ToHanKeyProc(_tagATOKCEPACKET *packet)
{
	return InputM_Change(ROTMODE_HANKAKU, packet);
}

int CManager::ToCodeKeyProc(_tagATOKCEPACKET *packet)
{
	return InputM_Change(ROTMODE_CODE, packet);
}

int CManager::ToKigoKeyProc(_tagATOKCEPACKET *packet)
{
	return InputM_Change(ROTMODE_KIGOU, packet);
}

/* To the next mode whose function is on; not to the input by code if the client draws the symbols (EXTML1_KIGOU). */
int CManager::SwtchRotKeyProc(_tagATOKCEPACKET *packet)
{
	unsigned char mode = rotMode;

again:
	/* NOTE: bug: no end if the functions of all the modes are off, or all but FNO_TO_CODE with EXTML1_KIGOU */
	while (1) {
		if (!ChkRotVal(mode = rotxctbl[mode]))
			break;
	}
	if (mode == ROTMODE_CODE && (extMl1 & EXTML1_KIGOU))
		goto again;
	return InputM_Change(mode, packet);
}

/* From kanji to half-width (hankaku), and from any other mode to kanji. -1 also if the function of that mode is off. */
int CManager::KtohKeyProc(_tagATOKCEPACKET *packet)
{
	if (rotMode != ROTMODE_KANJI) {
		if (ChkRotVal(ROTMODE_KANJI))
			return -1;
		return InputM_Change(ROTMODE_KANJI, packet);
	} else {
		if (ChkRotVal(ROTMODE_HANKAKU))
			return -1;
		return InputM_Change(ROTMODE_HANKAKU, packet);
	}
}

int CManager::MenuImKeyProc(_tagATOKCEPACKET *packet)
{
	if (InputM_StatSence())
		return -1;
	guide = GUIDE_MENU_MODE;
	return 0;
}

/* Returns 0 if the function that goes to this mode is on. */
int CManager::ChkRotVal(short mode)
{
	return FKVget(InvRotFkeyTbl[mode - 1]);
}

void CManager::InputAllM_On()
{
	KanmOn();
}

void CManager::InputAllM_Off()
{
	KanmOff();
}

int CManager::InputM_Change(short mode, _tagATOKCEPACKET *packet)
{
	if (InputM_StatSence()) {
		return -1;
	} else {
		InputM_End();
		InputM_Start(mode);
		NonFixWritePackR(packet);
		return 0;
	}
}

void CManager::InputM_Start(short mode)
{
	rotMode = (unsigned char)mode;
	switch (rotMode) {
	case ROTMODE_KANJI:
	case ROTMODE_HANKAKU:
		KanmStart(rotMode);
		break;
	case ROTMODE_KIGOU:
	case ROTMODE_CODE:
		CodmStart(rotMode);
		break;
	}
}

void CManager::InputM_End()
{
	switch (rotMode) {
	case ROTMODE_KANJI:
	case ROTMODE_HANKAKU:
		KanmEnd(rotMode);
		break;
	case ROTMODE_KIGOU:
	case ROTMODE_CODE:
		CodmEnd(rotMode);
		break;
	}
}

/* Returns 0 if the mode can be left: nothing is typed. */
int CManager::InputM_StatSence()
{
	switch (rotMode) {
	case ROTMODE_KANJI:
	case ROTMODE_HANKAKU:
		return KanmStatSence(rotMode);
	case ROTMODE_KIGOU:
	case ROTMODE_CODE:
		return CodmStatSence(rotMode);
	}
	return 1;
}
