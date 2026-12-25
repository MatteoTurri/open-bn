/*
 * CManager: the keys that change the modes: the kind of the characters (kanMode), the fixed mode (koteMode), the
 * conversion, the input by kana, the half-width mode, the spoken language, the okurigana and the punctuation.
 */

#include "consthin.h"
#include "cmanager.h"
#include "mgrdata.h"

/* The next fixed mode, and after the last one none: among all the kinds, only the letters, only the kana. */
void CManager::SwtchKoteAllProc()
{
	unsigned char mode;

	mode = atrcnvb1[koteMode];
	mode++;
	if (mode >= MOJI_KOSU)
		mode = MOJI_HIRAGANA;
	mode = atrcnvb2[mode];
	koteixcProc(mode);
}

void CManager::SwtchKoteAlphProc()
{
	unsigned char mode;

	mode = atrcnvb1[koteMode];
	mode = AtrCnvAlph[mode];
	mode = atrcnvb2[mode];
	koteixcProc(mode);
}

void CManager::SwtchKoteKanaProc()
{
	unsigned char mode;

	mode = atrcnvb1[koteMode];
	mode = AtrCnvKana[mode];
	mode = atrcnvb2[mode];
	koteixcProc(mode);
}

/* The same for kanMode, if there is no fixed mode; it always is one of the kinds. */
void CManager::SwtchAllIndspProc()
{
	unsigned char mode;

	if (!koteMode) {
		mode = atrcnvb1[engine->kanMode];
		mode++;
		if (mode >= MOJI_NONE)
			mode = MOJI_HIRAGANA;
		mode = atrcnvb2[mode];
		kandspxcProc(mode);
	}
}

void CManager::SwtchAlphIndspProc()
{
	unsigned char moji;
	unsigned char mode;

	if (!koteMode) {
		moji = atrcnvb1[engine->kanMode];
		moji = AtrCnvAlph[moji];
		if (moji >= MOJI_NONE)
			moji = MOJI_ALPHA_ZEN;
		mode = atrcnvb2[moji];
		kandspxcProc(mode);
	}
}

void CManager::SwtchKanaIndspProc()
{
	unsigned char moji;
	unsigned char mode;

	if (!koteMode) {
		moji = atrcnvb1[engine->kanMode];
		moji = AtrCnvKana2[moji];
		if (moji >= MOJI_NONE) /* redundant as written */
			moji = MOJI_HIRAGANA;
		mode = atrcnvb2[moji];
		kandspxcProc(mode);
	}
}

/* From full width to half-width and back, in the mode that is on. */
void CManager::SwtchMojiZorH()
{
	unsigned char moji;
	unsigned char mode;

	if (koteMode) {
		mode = koteMode;
	} else {
		mode = engine->kanMode;
		grphMode = 0;
		grphKanMode = 0;
	}
	mode &= 0x0F;
	moji = atrcnvb1[mode];
	moji = AtrCnvZxorH[moji];
	if (moji == MOJI_NONE) {
		if (koteMode)
			mode = lastKoteMode;
		else
			mode = lastKanMode;
	} else {
		mode = atrcnvb2[moji];
	}
	moji = atrcnvb1[mode];
	if (moji == MOJI_NONE)
		mode = YOMI_HIRAGANA;
	if (koteMode)
		koteixcProc(mode);
	else
		kandspxcProc(mode);
}

void CManager::SwitchMojiHiraKata()
{
	if (koteMode) {
		if (koteMode == YOMI_HIRAGANA)
			koteixcProc(YOMI_KATAKANA);
		else
			koteixcProc(YOMI_HIRAGANA);
	} else {
		if (engine->kanMode == YOMI_HIRAGANA)
			kandspxcProc(YOMI_KATAKANA);
		else
			kandspxcProc(YOMI_HIRAGANA);
	}
}

void CManager::SwitchMojiHiraKataEi()
{
	SwitchMojiAorK(KANAALPH_HIRA_KATA);
}

void CManager::SwitchMojiHiKaEi()
{
	SwitchMojiAorK(KANAALPH_LAST);
}

void CManager::SwitchMojiHiraEi()
{
	SwitchMojiAorK(KANAALPH_HIRA);
}

void CManager::SwitchMojiKataEi()
{
	SwitchMojiAorK(KANAALPH_KATA);
}

/* From kana to letters and back, in the mode that is on: way is KANAALPH_*. */
void CManager::SwitchMojiAorK(short way)
{
	unsigned char moji;
	unsigned char mode;

	if (way >= KANAALPH_KOSU) /* redundant as written */
		return;
	if (koteMode) {
		mode = koteMode;
	} else {
		mode = engine->kanMode;
		grphMode = 0;
		grphKanMode = 0;
	}
	mode &= 0x0F;
	moji = atrcnvb1[mode];
	moji = AtrCnvKanaAlph[moji + way * MOJI_KOSU];
	if (moji == MOJI_NONE) {
		if (koteMode)
			mode = lastKoteMode;
		else
			mode = lastKanMode;
	} else {
		mode = atrcnvb2[moji];
	}
	moji = atrcnvb1[mode];
	if (moji == MOJI_NONE)
		mode = YOMI_HIRAGANA;
	if (koteMode)
		koteixcProc(mode);
	else
		kandspxcProc(mode);
}

void CManager::ToIndspHiraProc()
{
	kandspxcProc(YOMI_HIRAGANA);
}

void CManager::ToIndspKanaProc()
{
	kandspxcProc(YOMI_KATAKANA);
}

void CManager::ToIndspHkanaProc()
{
	kandspxcProc(YOMI_KATAKANA | YOMI_HAN);
}

void CManager::ToIndspMuhenProc()
{
	kandspxcProc(YOMI_ALPHA);
}

void CManager::ToIndspHanProc()
{
	kandspxcProc(YOMI_ALPHA | YOMI_HAN);
}

void CManager::OnOffHiraProc()
{
	koteiProc(YOMI_HIRAGANA);
}

void CManager::OnOffKanaProc()
{
	koteiProc(YOMI_KATAKANA);
}

void CManager::OnOffHkanaProc()
{
	koteiProc(YOMI_KATAKANA | YOMI_HAN);
}

void CManager::OnOffMuhenProc()
{
	koteiProc(YOMI_ALPHA);
}

void CManager::OnOffHanProc()
{
	koteiProc(YOMI_ALPHA | YOMI_HAN);
}

/* grphMode: only when the keys give letters. */
void CManager::OnOffAlphProc()
{
	if (engine->kanaInput != 1) {
		AmriPut();
		koteMode = 0;
		if (grphMode && grphKanMode) {
			engine->kanMode = grphKanMode;
			grphKanMode = 0;
		}
		grphMode ^= 1;
		modmsg();
		SysDisp();
	}
}

/* Puts the fixed mode on with the kind of characters of kanMode, or off if it is on. */
void CManager::OnOffFixedProc()
{
	unsigned char mode;

	if (grphMode && grphKanMode)
		engine->kanMode = grphKanMode;
	grphMode = 0;
	grphKanMode = 0;
	mode = engine->kanMode;
	mode &= 0x0F;
	if (koteMode)
		mode = 0;
	koteixcProc(mode);
}

/* Puts the fixed mode on with this kind of characters, or off if it is on. */
void CManager::koteiProc(unsigned char mode)
{
	if (koteMode)
		mode = 0;
	koteixcProc(mode);
}

/* Changes kanMode (YOMI_*). */
void CManager::kandspxcProc(unsigned char mode)
{
	if (mode == engine->kanMode)
		return;
	AmriPut();
	grphKanMode = 0;
	if (engine->kanaInput == 1 && !koteMode && (status == STATUS_INPUT || status == STATUS_CONVERSION)) {
		if (mode & YOMI_ALPHA && !(engine->kanMode & YOMI_ALPHA))
			AutoKanaLock(KANALOCK_OFF);
		else if (!(mode & YOMI_ALPHA) && engine->kanMode & YOMI_ALPHA)
			AutoKanaLock(KANALOCK_ON);
	}
	engine->kanMode = mode;
	if (engine->kanMode == YOMI_HIRAGANA || engine->kanMode == YOMI_KATAKANA)
		lastKanMode = engine->kanMode;
	modmsg();
	if (!koteMode && cursor < engine->yomiLen && engine->kanMode & YOMI_ALPHA
	    && engine->yomiAttr[cursor] == engine->kanMode)
		IbufBack();
	SysDisp();
}

/* Changes the fixed mode (YOMI_*), 0 = off. */
void CManager::koteixcProc(unsigned char mode)
{
	unsigned char newMode;
	unsigned char oldMode;

	if (mode == koteMode)
		return;
	AmriPut();
	GrphinpAutoClear();
	if (engine->kanaInput == 1 && (status == STATUS_INPUT || status == STATUS_CONVERSION)) {
		if (mode && koteMode) {
			newMode = mode;
			oldMode = koteMode;
		} else if (mode) {
			newMode = mode;
			oldMode = engine->kanMode;
		} else if (koteMode) {
			newMode = engine->kanMode;
			oldMode = koteMode;
		} else { /* redundant as written */
			newMode = 0;
			oldMode = 0;
		}
		if (newMode & YOMI_ALPHA && !(oldMode & YOMI_ALPHA))
			AutoKanaLock(KANALOCK_OFF);
		else if (!(newMode & YOMI_ALPHA) && oldMode & YOMI_ALPHA)
			AutoKanaLock(KANALOCK_ON);
	}
	koteMode = mode;
	if (koteMode == YOMI_HIRAGANA || koteMode == YOMI_KATAKANA)
		lastKoteMode = koteMode;
	modmsg();
	if (!koteMode && cursor < engine->yomiLen && engine->kanMode & YOMI_ALPHA
	    && engine->yomiAttr[cursor] == engine->kanMode)
		IbufBack();
	SysDisp();
}

void CManager::SwtchHenProc()
{
	engine->henkanMode++;
	if (engine->henkanMode > HENKANMODE_AUTO)
		engine->henkanMode = HENKANMODE_BUNSETU;
	modmsg();
}

/* From the input by letters (romaji) to that by the keys of the kana, and back. */
void CManager::SwtchKjimProc()
{
	unsigned char kana;

	kana = engine->kanaInput;
	kana++;
	if (kana >= 2)
		kana = 0;
	kanxcProc(kana);
}

void CManager::kanxcProc(unsigned char kana)
{
	short state;

	if (kana == engine->kanaInput)
		return;
	if (mapMem->romajiOnly)
		return;
	GrphinpAutoClear();
	engine->kanaInput = kana;
	if (!engine->kanaInput) {
		AutoKanaLock(KANALOCK_OFF);
	} else {
		state = GetExpectInputModeKanaState();
		if (state == KANASTATE_YES)
			AutoKanaLock(KANALOCK_ON);
		else if (state == KANASTATE_NO)
			AutoKanaLock(KANALOCK_OFF);
	}
	statusInit();
}

void CManager::SwtchHanProc()
{
	unsigned char mode;

	if (ChkTokuMode()) {
		mode = hanMode;
		mode++;
		if (mode >= HANMODE_KOSU)
			mode = HANMODE_NORMAL;
		if (mode == HANMODE_EUROPEAN)
			mode = HANMODE_GERMAN;
		hanxcProc(mode);
	}
}

void CManager::hanxcProc(unsigned char mode)
{
	if (!mode)
		tkState = mode;
	hanMode = mode;
	TKInit(mode);
	statusInit();
}

void CManager::SwtchKougoProc()
{
	engine->kougoMode ^= 1;
}

void CManager::SwtchOkriProc()
{
	okuriMode = getOkriMode();
	okuriMode++;
	if (getOkriValMax() < okuriMode)
		okuriMode = 0;
	okuriMode = setOkriMode(okuriMode);
}

void CManager::SwtchKutoProc()
{
	_tagATOKCEPACKET packet;

	packet.ax = 0;
	setkutoMode(&packet, 0); /* the opposite of what it is now */
}

/* The shift key alone ends the English word (eiji) that a capital letter began, and its fixed mode. */
void CManager::SoloShiftKeyProc()
{
	if (shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}
