/*
 * CManager: the function (FNO_*) of a key in the present state of the input of kanji, and the method that does it.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "atokcepacket.h"
#include "cmanager.h"
#include "funcno.h"
#include "issonant.h"
#include "kana.h"
#include "mstrlen.h"

/* The key whose function KeyToFno() looks for. */
static unsigned short curCode;

/* UCSToAscii(): a voiced kana is its plain kana, with KANA_DAKUTEN or KANA_HANDAKUTEN in the high byte. */
#define VOICING_MARK(c) (((c) & 0xFF00) >> 8)

/*
 * From a key to what it does:
 * - KeyToFno() finds the function of the key. FNO_CHAR: it is a character; FNO_NONE: it has no function here.
 * - KanTransM() goes on by the state of the input, `status`. STATUS_INPUT: there is no text yet, a character begins
 *   one. STATUS_CONVERSION: there is a text, and inputState (INPUT_*) says what it is: a reading, converted phrases, a
 *   list of candidates... STATUS_HANKAKU: the characters are not converted. STATUS_DELETE_WORD: a question waits for
 *   its answer (tandelchkstart.cpp). The other states are those of codmtransmain.cpp.
 * - A character goes to CManager::MojiProc() (mojiproc.cpp), that adds it to the reading and can begin the conversion.
 * - A function goes to its method: JmpKanTable(). Most of those that convert, or change the phrases, begin in
 *   editinitproc.cpp; the cursor and the keys that delete are in curtailproc.cpp, the decision in kakuteiall.cpp
 *   (KakuteiAll()), the modes in swtchkoteallproc.cpp.
 * - The analysis of the reading, that both can call, is described in sepamain.cpp.
 */
void CManager::KanTransMain()
{
	short dicNo;
	unsigned short no;

	if (dicCheckReq) {
		dicNo = engine->systemDicNo;
		engine->systemDicNo = getSystemDicNo();
		engine->activeDicNo = getActiveDicNo();
		if (dicNo != engine->systemDicNo)
			ClearGakuTbl(0);
		if (gakuFlashReq) {
			if (!CheckGakuFlash())
				GakuFlashProc();
			gakuFlashReq = 0;
		}
		dicCheckReq = 0;
	}
	/* The phrases that the automatic conversion has made become those of the user, except for some keys. */
	if (engine->henkanMode == HENKANMODE_AUTO && inputState == INPUT_READING && engine->bunsetuNum
	    && status == STATUS_CONVERSION) {
		no = KeyToFno(key & ~CMKEY_4000);
		if (no != FNO_DECIDE_ONE && no != FNO_DECIDE_PART && no != FNO_MENU)
			inputState = INPUT_CONVERTED;
	}
	packKind = PACK_NONE;
	if (key == CMKEY_MOUSE) {
		KanMouseMain();
		return;
	}
	if (key == CMKEY_UNICODE) {
		KanKanjiInputProc();
		return;
	}
	keyChar = key;
	key &= ~CMKEY_4000;
	fno = KeyToFno(key);
	KanTransM();
}

void CManager::KanTransM()
{
	PreStatusProc();
	switch (status) {
	case STATUS_INPUT:
		status1proc();
		break;
	case STATUS_CONVERSION:
		status2proc();
		break;
	case STATUS_HANKAKU:
		status3proc();
		break;
	case STATUS_DELETE_WORD:
		status7proc();
		break;
	}
}

void CManager::status1proc()
{
	if (fno == FNO_CHAR) {
		EditInitProc();
		CallEditMoji();
	} else if (fno == FNO_NONE) {
		KanmNopProc();
	} else {
		JmpKanTable();
	}
}

void CManager::status2proc()
{
	if (fno == FNO_CHAR)
		CallEditMoji();
	else if (fno == FNO_NONE)
		KanmNullProc();
	else
		CallEditFunc();
}

void CManager::status3proc()
{
	unsigned char state;
	short c;

	if (hanMode && ChkTKOpe()) {
		state = tkState;
		c = GetTKcode();
		if (tkState != state)
			modmsg();
		if (!c) {
			KanmNullProc();
			return;
		} else if (c != 1) { /* redundant as written */
			DBCrtn(c);
			return;
		}
		tkState = 0;
	}
	if (fno == FNO_CHAR || fno == FNO_NONE)
		KanmNopProc();
	else
		JmpKanTable();
}

void CManager::status7proc()
{
	if (fno == FNO_FLASH_ESCAPE || fno == FNO_FLASH_DECIDE) {
		atokFlash();
		return;
	}
	reverseUndoState = UNDO_NONE;
	TanDelProc();
}

/* The key goes to the program. */
void CManager::KanmNopProc()
{
	undoclr();
	packKind = PACK_THROW;
}

/* The key does nothing. */
void CManager::KanmNullProc()
{
	undoclr();
	packKind = PACK_NONE;
}

void CManager::JmpKanTable()
{
	short no = fno;

	if (no < FNO_CANCEL) {
		switch (no) {
		case FNO_CONVERT:
			CnvMainPreProc();
			break;
		case FNO_BACKSPACE:
			BsProc();
			break;
		case FNO_DELETE:
			DelProc();
			break;
		case FNO_RIGHT:
			CurRight();
			break;
		case FNO_LEFT:
			CurLeft();
			break;
		case FNO_TAIL:
			CurTailProc();
			break;
		case FNO_HEAD:
			CurHeadProc();
			break;
		case FNO_BUSYU:
			BusyuProc();
			break;
		case FNO_CONVERT_LIGHT:
			HenProcLight();
			break;
		case FNO_CONVERT_PREV:
			CnvPrevMainPreProc();
			break;
		case FNO_DECIDE_ONE:
			KakuOneProc();
			break;
		case FNO_TO_ALPHA_HAN:
			CnvHanMuProc();
			break;
		case FNO_TO_HIRAGANA:
			CnvHiraProc();
			break;
		case FNO_TO_KATAKANA:
			CnvKanaProc();
			break;
		case FNO_TO_KANA_HAN:
			CnvHanProc();
			break;
		case FNO_TO_ALPHA_ZEN:
			CnvMuhenProc();
			break;
		case FNO_MENU_DIC:
			MenuChgDicProc();
			break;
		case FNO_CONVERT_DIC:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 1:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 2:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 3:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 4:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 5:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 6:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 7:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 8:
			CnvDicMainPreProc();
			break;
		case FNO_CONVERT_DIC + 9:
			CnvDicMainPreProc();
			break;
		case FNO_DECIDE_PART:
			KakuBubunF();
			break;
		case FNO_ALL_KOHO:
			CnvZCandMainPreProc();
			break;
		case FNO_DECIDE:
			KakuteiAll();
			break;
		case FNO_ESCAPE:
			EscProc();
			break;
		case FNO_REVERSE_UNDO:
			RUndoPreProc();
			break;
		case FNO_UNDO:
			UndoProc();
			break;
		case FNO_33:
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
		case FNO_SWITCH_FIXED:
			SwtchKoteAllProc();
			break;
		case FNO_SWITCH_FIXED_ALPHA:
			SwtchKoteAlphProc();
			break;
		case FNO_SWITCH_FIXED_KANA:
			SwtchKoteKanaProc();
			break;
		case FNO_SWITCH_KUTOTEN:
			SwtchKutoProc();
			break;
		case FNO_FIXED_HIRAGANA:
			OnOffHiraProc();
			break;
		case FNO_FIXED_KATAKANA:
			OnOffKanaProc();
			break;
		case FNO_FIXED_KANA_HAN:
			OnOffHkanaProc();
			break;
		case FNO_FIXED_ALPHA_ZEN:
			OnOffMuhenProc();
			break;
		case FNO_FIXED_ALPHA_HAN:
			OnOffHanProc();
			break;
		case FNO_DIRECT:
			OnOffAlphProc();
			break;
		case FNO_YOMI_ERROR:
			CurErrYomiProc();
			break;
		case FNO_DECIDE_FIRST:
			OutHeadProc();
			break;
		case FNO_DECIDE_LAST:
			OutTailProc();
			break;
		case FNO_CANCEL_BUNSETU:
			CnvCanclProc();
			break;
		case FNO_CANCEL_ALL:
			CnvCanclAllProc();
			break;
		case FNO_LONGER:
			FocusRightProc();
			break;
		case FNO_SHORTER:
			FocusLeftProc();
			break;
		case FNO_MOVE_BUNSETU:
			FocusBunProc();
			break;
		case FNO_MOVE_BUNSETU + 1:
			FocusBunProc();
			break;
		case FNO_MOVE_BUNSETU + 2:
			FocusBunProc();
			break;
		case FNO_MOVE_BUNSETU + 3:
			FocusBunProc();
			break;
		case FNO_DELETE_WORD:
			TanDelChkStart();
			break;
		case FNO_KOHO_PAGE_NEXT:
			CnvPgNextProc();
			break;
		case FNO_KOHO_PAGE_PREV:
			CnvPgPrevProc();
			break;
		case FNO_SWITCH_WIDTH:
			SwtchMojiZorH();
			break;
		case FNO_APPEND_WORD:
			tangProc();
			break;
		case FNO_SWITCH_OKURIGANA:
			SwtchOkriProc();
			break;
		case FNO_SWITCH_KANA_INPUT:
			SwtchKjimProc();
			break;
		case FNO_SWITCH_CONVERSION:
			SwtchHenProc();
			break;
		case FNO_SWITCH_KANA:
			SwtchAllIndspProc();
			break;
		case FNO_SWITCH_KANA_ALPHA:
			SwtchAlphIndspProc();
			break;
		case FNO_SWITCH_KANA_KANA:
			SwtchKanaIndspProc();
			break;
		case FNO_KANA_HIRAGANA:
			ToIndspHiraProc();
			break;
		case FNO_KANA_KATAKANA:
			ToIndspKanaProc();
			break;
		case FNO_KANA_KANA_HAN:
			ToIndspHkanaProc();
			break;
		case FNO_KANA_ALPHA_ZEN:
			ToIndspMuhenProc();
			break;
		case FNO_KANA_ALPHA_HAN:
			ToIndspHanProc();
			break;
		case FNO_DIC_FILE:
			DicFileProc();
			break;
		case FNO_SWITCH_KOUGO:
			SwtchKougoProc();
			break;
		case FNO_MENU_KOUGO:
			MenuKougoProc();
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
		case FNO_MENU_COMPOSITION:
			MenuCompAllProc();
			break;
		case FNO_MENU_KOHO:
			MenuCandAllProc();
			break;
		case FNO_MENU_OPERATION:
			MenuOpeProc();
			break;
		case FNO_MENU_REREAD:
			MenuReYomiProc();
			break;
		case FNO_MENU_HAN:
			MenuHanProc();
			break;
		case FNO_MENU_GUIDE:
			MenuGuideAllProc();
			break;
		case FNO_SWITCH_HAN:
			SwtchHanProc();
			break;
		case FNO_KOHO_NEXT_HINSI:
			KohoNextAtr();
			break;
		case FNO_KOHO_PREV_HINSI:
			KohoPrevAtr();
			break;
		case FNO_FORM_NEXT:
			TransInOrder();
			break;
		case FNO_FORM_NEXT_ALPHA:
			TransAlphabetInOrder();
			break;
		case FNO_FORM_NEXT_KANA:
			TransKanaInOrder();
			break;
		case FNO_ROMAJI_RIGHT:
			RomaAdjustChgRight();
			break;
		case FNO_ROMAJI_LEFT:
			RomaAdjustChgLeft();
			break;
		case FNO_READ_SWAP:
			CnvReadAorK();
			break;
		case FNO_READ_KANA_TO_ALPHA:
			CnvReadKtoA();
			break;
		case FNO_READ_ALPHA_TO_KANA:
			CnvReadAtoK();
			break;
		case FNO_SWITCH_HIRA_KATA:
			SwitchMojiHiraKata();
			break;
		case FNO_SWITCH_HIRA_KATA_ALPHA:
			SwitchMojiHiraKataEi();
			break;
		case FNO_SWITCH_HI_KA_ALPHA:
			SwitchMojiHiKaEi();
			break;
		case FNO_SWITCH_HIRA_ALPHA:
			SwitchMojiHiraEi();
			break;
		case FNO_SWITCH_KATA_ALPHA:
			SwitchMojiKataEi();
			break;
		case FNO_FIXED:
			OnOffFixedProc();
			break;
		case FNO_KOHO_SORT_CODE:
			KohoCodeSortOnOff();
			break;
		case FNO_KOHO_SORT_HEAD:
			KohoHeadSortOnOff();
			break;
		case FNO_KOHO_SORT_TAIL:
			KohoTailSortOnOff();
			break;
		case FNO_AMET:
			MenuChgAmetProc();
			break;
		case FNO_COMPLEMENT:
			CnvComplPreProc();
			break;
		case FNO_RECONVERT:
			ReCnvPreProc();
			break;
		case FNO_KANALOCK_ON:
			KanaLockOn();
			break;
		case FNO_KANALOCK_OFF:
			KanaLockOff();
			break;
		case FNO_KANALOCK_SWITCH:
			KanaLockXor();
			break;
		case FNO_KOHO_HEAD:
			KohoHead();
			break;
		case FNO_KOHO_DECIDE:
			KohoSelKaku();
			break;
		case FNO_KOHO_ESCAPE:
			KohoSelEsc();
			break;
		case FNO_KOHO_TAIL:
			KohoTail();
			break;
		case FNO_MENU_HELP:
			MenuHelpProc();
			break;
		case FNO_CLIENT(2):
		case FNO_CLIENT(3):
		case FNO_CLIENT(4):
		case FNO_CLIENT(6):
		case FNO_CLIENT(7):
		case FNO_CLIENT(8):
		case FNO_CLIENT(9):
		case FNO_CLIENT(10):
		case FNO_CLIENT(11):
		case FNO_CLIENT(17):
			clientFno = no;
			break;
		}
	} else if (no < 256) {
		switch (no) {
		case FNO_KOHO_DIRECT:
			CandDirectMainPreProc();
			break;
		case FNO_FLASH_ESCAPE:
			if (reconvOn)
				EscProc();
			else
				atokFlash();
			break;
		case FNO_FLASH_DECIDE:
			atokFlash();
			break;
		case FNO_KOHO_OTHER:
			CandOtherNextProc();
			break;
		case FNO_SOLO_SHIFT:
			SoloShiftKeyProc();
			break;
		}
	} else if (no >= FNO_MOUSE_FIRST) {
		switch (no) {
		case FNO_MOUSE_CURSOR:
			SetCurPos();
			break;
		case FNO_MOUSE_BUNSETU:
			SetBunMove();
			break;
		case FNO_MOUSE_KUGIRI:
			KugiriProc();
			break;
		}
	}
}

void CManager::PreStatusProc()
{
	if (status != STATUS_INPUT && status != STATUS_CONVERSION)
		undoclr();
	if (fno >= FNO_CANCEL && fno <= 256) { /* redundant as written */
		if (fno == FNO_FLASH_DECIDE && status == STATUS_CONVERSION && guide != GUIDE_KOHO_ALL)
			fno = FNO_DECIDE;
	}
}

void CManager::CallEditMoji()
{
	EditPreProc();
	EditMojiProc();
	EditAfterProc();
}

void CManager::CallEditFunc()
{
	EditPreProc();
	JmpKanTable();
	EditAfterProc();
}

/* The function of a key: FNO_*. */
short CManager::KeyToFno(unsigned short code)
{
	unsigned short org;

	curCode = code;
	if (IsMojiKey(curCode) == 1)
		return FNO_CHAR;
	if (status == STATUS_CONVERSION && KaninTokuKeyToFno(&curCode))
		return curCode;
	org = curCode;
	curCode = GetFkeyNo(curCode, GetFngStateBit());
	if (curCode == (unsigned short)FNO_CHAR || curCode == (unsigned short)FNO_NONE) {
		if ((unsigned char)org == ' ')
			curCode = JudgeSpaceKey();
	}
	return curCode;
}

/* A space that has no function: it does nothing after the conversion. */
short CManager::JudgeSpaceKey()
{
	if (status == STATUS_CONVERSION && inputState != INPUT_READING)
		return FNO_NONE;
	else
		return FNO_CHAR;
}

/* The keys that do something else in some modes: code becomes their function. Returns 0 if it is not one. */
short CManager::KaninTokuKeyToFno(unsigned short *code)
{
	short found = 0;

	if (*code == ' ')
		found = TokuSpaceToFno(code);
	else if (engine->henkanMode == HENKANMODE_AUTO)
		found = TokuJidoToFno(code);
	return found;
}

/* A space in the modes where the characters are not converted. */
short CManager::TokuSpaceToFno(unsigned short *code)
{
	short found = 0; /* redundant as written */

	if (koteMode) {
		*code = (unsigned short)FNO_CHAR;
		found = 1;
	} else if (grphMode) {
		found = 0;
	} else if (CheckAttrKind(engine->kanMode, spaceFncKinds)) {
		found = 0;
	} else if (inputState != INPUT_READING) {
		found = 0;
	} else {
		*code = (unsigned short)FNO_CHAR;
		found = 1;
	}
	return found;
}

/* The key that takes back a character, in the automatic conversion. */
short CManager::TokuJidoToFno(unsigned short *code)
{
	short found = 0;
	int i;
	unsigned short *assign;

	if (JidoBsState()) {
		found = 0; /* redundant as written */
	} else if (GetPAAJsFromFkeynoFkeyIndex(FNO_BACKSPACE, 1, &assign)) {
		for (i = 0; i < FKEYASSIGN_KEY_MAX; i++) {
			if (*code == assign[i]) {
				*code = FNO_BACKSPACE;
				found = 1;
			}
		}
	}
	return found;
}

/* Decides this character alone: nothing else is typed. With keyAgain it goes after the text that is just decided. */
void CManager::DBCrtn(unsigned short c)
{
	if (keyAgain == 1) {
		addCharOn = 1;
		addChar = c;
		addYomi = '?';
		if (c >= ' ' && c < 0x7F)
			addYomi = (unsigned char)c;
		packKind = PACK_DECIDE;
		return;
	}
	decideSize = sizeof(unsigned short);
	engine->decideHyoki[0] = c;
	engine->decideHyoki[1] = '\0';
	decideNum = 1;
	engine->decideYomiPos[1] = 0;
	engine->decideHyokiPos[1] = sizeof(unsigned short);
	decideYomiLen = 0;
	engine->decideYomi[0] = '?';
	decideBunAttr[1] = YOMI_FIXED_ALPHA;
	engine->decideBunsetu[0].hyokiSize = sizeof(unsigned short);
	engine->decideBunsetu[0].fuzoLen = 0;
	SetSotoDECWordInfo(0);
	packKind = PACK_DECIDE;
}

/*
 * A character from the client. A kana, a letter, a digit or a sign is typed as if its key was used, in the mode that
 * gives it; any other one is decided at once, after the text that is there.
 */
void CManager::KanKanjiInputProc()
{
	unsigned short kind;
	unsigned short c;
	unsigned char orgPreReadOn = preReadOn;
	unsigned char orgKanMode = engine->kanMode;
	unsigned char orgKoteMode = koteMode;
	unsigned char orgGrphMode = grphMode;
	unsigned short orgRecKutoutenRules = recKutoutenRules;
	short orgUnicodeKeyOn;
	unsigned long code;
	unsigned char mode;
	unsigned char newKanMode;
	unsigned char newKoteMode;
	unsigned char newGrphMode;

	if (status == STATUS_HANKAKU && hanMode) {
		DBCrtn(unicodeKey);
		return;
	}
	orgUnicodeKeyOn = unicodeKeyOn;
	unicodeKeyOn = 1;
	recKutoutenRules = 0;
	if (status != STATUS_INPUT && status != STATUS_CONVERSION) {
		kind = 0;
	} else {
		code = UCSToAscii(unicodeKey, engine->charRule);
		c = code;
		kind = code >> 16;
		kind &= KIND_KATAKANA | KIND_ALPHA | KIND_DIGIT | KIND_SYMBOL | KIND_HIRAGANA | KIND_ZEN;
		if (status == STATUS_INPUT) {
			if (c == ' ') {
				kind = 0;
			} else if (koteMode && (c & 0xFF00)) {
				/* A kana that is decided as soon as it is typed must not be divided from its mark. */
				mode = YOMI_HIRAGANA;
				if (kind & KIND_KATAKANA)
					mode = YOMI_KATAKANA;
				if (CheckAttrKind(mode, koteiResultKinds))
					kind = 0;
			}
		}
		keyChar = key = c & 0xFF;
		fno = FNO_CHAR;
	}
	if (!kind) {
		/* The text that is there is decided first. */
		fno = KeyToFno(KEYCODE_DECIDE);
		key = -1;
		keyChar = -1;
	} else {
		newKanMode = engine->kanMode;
		newKoteMode = koteMode;
		newGrphMode = grphMode;
		if (kind & KIND_HIRAGANA) {
			mode = YOMI_HIRAGANA;
			/* The marks are as the kana before them. */
			if ((c == KANA_DAKUTEN || c == KANA_HANDAKUTEN) && cursor) {
				if (engine->yomiAttr[cursor - 1] & YOMI_KATAKANA)
					mode = YOMI_KATAKANA;
				else if (engine->yomiAttr[cursor - 1] & YOMI_ALPHA)
					mode = YOMI_ALPHA;
			}
		} else {
			mode = YOMI_KATAKANA;
			if (!(kind & KIND_ZEN))
				mode |= YOMI_HAN;
		}
		if (koteMode)
			newKoteMode = mode;
		else
			newKanMode = mode;
		if ((kind & KIND_ALPHA) && !engine->kanaInput) {
			if (koteMode) {
				mode = YOMI_ALPHA;
				if (!(kind & KIND_ZEN))
					mode |= YOMI_HAN;
				newKoteMode = mode;
			} else {
				newGrphMode = 1;
			}
		} else if ((kind & KIND_SYMBOL) && !engine->kanaInput) {
			/* The signs that the table of the letters can turn into kana: they stay as they are. */
			if ((c >= ',' && c <= '/') || (c >= '[' && c <= '^') || c == ';') {
				if (koteMode) {
					mode = YOMI_ALPHA;
					if (!(kind & KIND_ZEN))
						mode |= YOMI_HAN;
					newKoteMode = mode;
				} else {
					newGrphMode = 1;
				}
			}
		} else if ((kind & KIND_SYMBOL) && engine->kanaInput == 1 && c >= KANA_KUTEN && c <= KANA_NAKATEN) {
			if (koteMode) {
				mode = YOMI_ALPHA;
				if (!(kind & KIND_ZEN))
					mode |= YOMI_HAN;
				newKoteMode = mode;
			} else {
				newGrphMode = 1;
			}
		}
		if (newKanMode != engine->kanMode || newKoteMode != koteMode || newGrphMode != grphMode) {
			AmriPut();
			engine->kanMode = newKanMode;
			koteMode = newKoteMode;
			grphMode = newGrphMode;
		}
	}
	/* NOTE: bug: c has no value in STATUS_DELETE_WORD: in PACK_NONE below it can be taken for the answer */
	if (c & 0xFF00)
		preReadOn = 0; /* the kana is not converted without its mark */
	KanTransM();
	preReadOn = orgPreReadOn;
	switch (packKind) {
	case PACK_NONE:
		if (c & 0xFF00) {
			keyChar = key = VOICING_MARK(c);
			fno = FNO_CHAR;
			KanTransM();
		}
		break;
	case PACK_THROW:
		DBCrtn(unicodeKey);
		break;
	case PACK_DECIDE:
	case PACK_DECIDE_PART:
		/* The second use of the key: the character itself, or only its mark. */
		if (!kind)
			keyAgainReq = 1;
		if (keyAgainReq == 1) {
			key = CMKEY_UNICODE;
		} else if (c & 0xFF00) {
			keyAgainReq = 1;
			key = VOICING_MARK(c);
			if (key == KANA_DAKUTEN)
				unicodeKey = UCS_DAKUTEN;
			else if (key == KANA_HANDAKUTEN)
				unicodeKey = UCS_HANDAKUTEN;
			key = CMKEY_UNICODE;
		}
		break;
	}
	recKutoutenRules = orgRecKutoutenRules;
	engine->kanMode = orgKanMode;
	koteMode = orgKoteMode;
	grphMode = orgGrphMode;
	unicodeKeyOn = orgUnicodeKeyOn;
}
