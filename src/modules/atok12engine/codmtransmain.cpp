/*
 * CManager: what a key does in the input by code and in the choice of a symbol.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cmanager.h"
#include "funcno.h"
#include "issonant.h"
#include "mgrdata.h"

void CManager::CodmTransMain()
{
	packKind = PACK_NONE;
	if (key == CMKEY_UNICODE) {
		CodKanjiInputProc();
		return;
	}
	key &= ~CMKEY_4000;
	fno = CodmKeyToFno(key);
	CodTransM();
	return;
}

void CManager::CodTransM()
{
	CodmPreStatusProc();
	switch (status) {
	case STATUS_CODE:
		status4proc(fno);
		break;
	case STATUS_CODE_TYPED:
		status5proc(fno);
		break;
	case STATUS_KIGOU:
		status6proc(fno);
		break;
	case STATUS_KIGOU_CALLED:
		status9proc(fno);
		break;
	}
}

/* One function for each status, with its number (STATUS_*). */
void CManager::status4proc(short no)
{
	if (CodmStateCmnProc(no))
		return;
	if (CodmCodeModeProc(no))
		return;
	if (no == FNO_CHAR)
		_codeInProc();
	else
		CodmNopProc();
}

void CManager::status5proc(short no)
{
	if (CodmStateCmnProc(no))
		return;
	rundoclr();
	codeInProc();
}

void CManager::status6proc(short no)
{
	if (CodmStateCmnProc(no))
		return;
	if (CodmCodeModeProc(no))
		return;
	if (no == FNO_NONE)
		CodmNopProc();
	else
		kigouProc();
}

/*
 * After a symbol is decided the input goes on with kanji. FNO_CANCEL goes back to the input by code, if this called the
 * symbols, or to that of kanji.
 */
void CManager::status9proc(short no)
{
	if (CodmStateCmnProc(no))
		return;
	if (CodmCodeModeProc(no))
		return;
	kigouProc();
	if (fno == FNO_CANCEL) {
		if (kigouReturn == KIGOURETURN_CODE) {
			rotMode = ROTMODE_CODE;
			statusInit();
			kigouReturn = KIGOURETURN_NONE;
		} else {
			ChngRot1FromKigou();
		}
	} else if (fno == FNO_ENTER) {
		ChngRot1FromKigou();
	} else {
		CodmNullproc(); /* no other key goes to the program, known or not */
	}
}

void CManager::ChngRot1FromKigou()
{
	toKanji = TOKANJI;
	if (packKind == PACK_DECIDE)
		kigouDecided = 1;
	kigouReturn = KIGOURETURN_NONE;
	return;
}

void CManager::CodmNopProc()
{
	packKind = PACK_THROW;
}

void CManager::CodmNullproc()
{
	packKind = PACK_NONE;
}

void CManager::CodmPreStatusProc()
{
	undoclr();
	switch (fno) {
	case FNO_DECIDE_ANY:
		if (status == STATUS_CODE)
			fno = FNO_NONE;
		else if (status == STATUS_CODE_TYPED)
			fno = FNO_DECIDE;
		else if (status == STATUS_KIGOU)
			fno = FNO_SYMBOL_DECIDE;
		else if (status == STATUS_KIGOU_CALLED)
			fno = FNO_ENTER;
		break;
	}
	return;
}

/* Returns 1 if the key was one of those that do the same in every status. */
short CManager::CodmStateCmnProc(short no)
{
	short done = 1;

	switch (no) {
	case FNO_KANALOCK_ON:
		KanaLockOn();
		break;
	case FNO_KANALOCK_OFF:
		KanaLockOff();
		break;
	case FNO_KANALOCK_SWITCH:
		KanaLockXor();
		break;
	case FNO_CLIENT(4):
	case FNO_CLIENT(6):
	case FNO_CLIENT(8):
	case FNO_CLIENT(9):
	case FNO_CLIENT(10):
	case FNO_CLIENT(11):
		clientFno = fno;
		break;
	case FNO_MENU:
		MenuAllProc();
		break;
	case FNO_MENU_MOJI:
		MenuMojiProc();
		break;
	case FNO_MENU_KUTOTEN:
		MenuKutoProc();
		break;
	case FNO_MENU_ROMAJI:
		MenuRomaProc();
		break;
	case FNO_MENU_CONVERSION:
		MenuHenProc();
		break;
	case FNO_MENU_OKURIGANA:
		MenuOkriProc();
		break;
	case FNO_MENU_HAN:
		MenuHanProc();
		break;
	case FNO_MENU_HELP:
		MenuHelpProc();
		break;
	case FNO_FLASH_ESCAPE:
	case FNO_FLASH_DECIDE:
		atokFlash();
		break;
	default:
		done = 0;
	}
	return done;
}

/* Returns 1 if the key was one of those for the kind of code. */
short CManager::CodmCodeModeProc(short no)
{
	short done = 1;

	switch (no) {
	case FNO_MENU_CODE:
		MenuKCodeProc();
		break;
	case FNO_SWITCH_CODE:
		SwtchCodeProc();
		break;
	default:
		done = 0;
	}
	return done;
}

short CManager::CodmKeyToFno(short key)
{
	short no;

	if (IsMojiKey(key) == 1)
		return FNO_CHAR;
	no = GetFkeyNo(key, CodmGetFngStateBit());
	if (no == FNO_CHAR || no == FNO_NONE) {
		/* A space that has no function is a character. */
		if ((key & 0xFF) == ' ')
			no = FNO_CHAR;
	}
	return no;
}

unsigned long CManager::CodmGetFngStateBit()
{
	return MainFngStateBit[status];
}

/* A character that comes without its key (CMKEY_UNICODE): in the input by code it is as the key that gives it. */
void CManager::CodKanjiInputProc()
{
	unsigned short kind;
	unsigned short c;
	unsigned long ascii;

	if (status != STATUS_CODE_TYPED && status != STATUS_CODE) {
		kind = 0;
	} else {
		ascii = UCSToAscii(unicodeKey, engine->charRule);
		c = ascii;
		kind = ascii >> 16;
		kind &= KIND_KATAKANA | KIND_ALPHA | KIND_DIGIT | KIND_SYMBOL | KIND_HIRAGANA | KIND_ZEN;
		keyChar = key = c & 0xFF;
		fno = FNO_CHAR;
	}
	if (!kind) {
		/* No key gives it, or a symbol is being chosen. */
	} else {
		CodTransM();
	}
}
