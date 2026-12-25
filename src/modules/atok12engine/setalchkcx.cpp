/*
 * CManager: the settings of the conversion that the client changes. Most of these calls give the present value back in
 * AX, and then set the new one if it is not CMAX_ASK.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "cromakana.h"
#include "funcno.h"
#include "issonant.h"
#include "mstrlen.h"

/*
 * The client gets the present value; CMAX_ASK changes nothing. The low byte of `range` is the greatest value, and
 * SETRANGE_IDLE can be with it.
 */
unsigned short CManager::setALchkCX(unsigned short value, unsigned short range, unsigned char *now,
    _tagATOKCEPACKET *packet)
{
	packet->ax = *now;
	if (value != CMAX_ASK) {
		if ((value & 0xFF) > (range & 0xFF)) {
			packet->ax = CMAX_ERROR;
			return CMAX_ERROR;
		}
		if (range >> 8 && chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return CMAX_ERROR;
		}
		*now = value;
	}
	return value;
}

/* As setALchkCX(), for a value in a word. */
unsigned short CManager::setAXchkCX(unsigned short value, unsigned short range, short *now, _tagATOKCEPACKET *packet)
{
	packet->ax = *now;
	if (value != CMAX_ASK) {
		if (value > (range & 0xFF)) {
			packet->ax = CMAX_ERROR;
			return CMAX_ERROR;
		}
		if (range >> 8 && chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return CMAX_ERROR;
		}
		*now = value;
	}
	return value;
}

/* For the client Shift JIS is 0 and JIS is 1. */
void CManager::setcodeMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	short now = 0; /* redundant as written */

	now = codeMode;
	if (now < CODEMODE_KUTEN)
		now ^= 1;
	packet->ax = now;
	if (mode != CMAX_ASK) {
		if (mode >= CODEMODE_KOSU || status == STATUS_CODE_TYPED) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (mode < CODEMODE_KUTEN)
			mode ^= 1;
		if (codeMode != (unsigned char)mode) {
			codeMode = mode;
			switch (status) {
			case STATUS_CODE:
				syscl2();
				codeInDisp();
				break;
			case STATUS_KIGOU:
			case STATUS_KIGOU_CALLED:
				syscl2();
				kigouinit();
				break;
			}
		}
	}
}

void CManager::setSPCS(_tagATOKCEPACKET *packet, unsigned short on)
{
	short now = 0; /* redundant as written */

	now = hanModeOn;
	packet->ax = now;
	if (on != CMAX_ASK) {
		if (on > 1) {
			packet->ax = CMAX_ERROR;
			return;
		} else if (on == 0) {
			hanMode = on;
		}
		hanModeOn = on;
		if (hanModeOn) {
			FKval(FNO_MENU_HAN);
			FKval(FNO_SWITCH_HAN);
		} else {
			FKinval(FNO_MENU_HAN);
			FKinval(FNO_SWITCH_HAN);
		}
	}
}

void CManager::setHanMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	packet->ax = hanMode;
	if (mode == CMAX_ASK) {
		return;
	} else {
		if ((unsigned char)mode >= HANMODE_KOSU || !hanModeOn) {
			packet->ax = CMAX_ERROR;
			return;
		}
		hanMode = mode;
		TKInit((unsigned char)mode);
		if (status == STATUS_HANKAKU)
			modmsg();
	}
}

/* As setHanMode(), and begins the half-width input: not while something is typed, nor without rotOn. */
void CManager::setHanModeF(_tagATOKCEPACKET *packet, unsigned short mode)
{
	packet->ax = hanMode;
	if (mode == CMAX_ASK) {
		return;
	} else {
		if ((unsigned char)mode >= HANMODE_KOSU || !hanModeOn) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (IsRotModeNeutral() || !rotOn) {
			packet->ax = CMAX_ERROR;
			return;
		}
		hanMode = mode;
		TKInit((unsigned char)mode);
		if (status == STATUS_HANKAKU) {
			modmsg();
		} else {
			rotMode = ROTMODE_HANKAKU;
			statusInit();
		}
	}
}

void CManager::setSpaceFnc(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setALchkCX(kinds, CHARKIND_ALL, &spaceFncKinds, packet);
}

/* eijiOn goes with ROMAJIBACK_EIJI. */
void CManager::setRmRcvMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	setALchkCX(mode, SETRANGE_IDLE | ROMAJIBACK_EIJI, &romajiBackMode, packet);
	engine->eijiOn = 0;
	if (romajiBackMode == ROMAJIBACK_EIJI)
		engine->eijiOn = 1;
}

void CManager::setPreReadSw(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, 1, &preReadOn, packet);
}

void CManager::setKAutoSw(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &autoDecideOn, packet);
}

void CManager::setKohoSw1(_tagATOKCEPACKET *packet, unsigned short count)
{
	setAXchkCX(count, SETRANGE_IDLE | 0xFF, (short *)&kohoListCount, packet);
}

void CManager::setKohoSw2(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &kohoSw2, packet);
}

void CManager::setErrMesSw(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, 1, &errMesOn, packet);
}

void CManager::setErrBeepSw(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, 1, &errBeepOn, packet);
}

void CManager::setAutoRecMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &engine->recOn, packet);
}

void CManager::setAutoRecType1(_tagATOKCEPACKET *packet, unsigned short rules)
{
	setALchkCX(rules, SETRANGE_IDLE | RECROMAJI_ALL, &engine->recRomajiRules, packet);
}

void CManager::setAutoRecType2(_tagATOKCEPACKET *packet, unsigned short rules)
{
	setALchkCX(rules, SETRANGE_IDLE | RECKANA_ALL, &engine->recKanaRules, packet);
}

void CManager::setAutoRecType3(_tagATOKCEPACKET *packet, unsigned short rules)
{
	setAXchkCX(rules, SETRANGE_IDLE | RECKUTO_ALL, (short *)&recKutoutenRules, packet);
}

void CManager::setProofMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->systemCmntOn, packet);
}

void CManager::setProofJoshiKind(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setAXchkCX(kinds, SETRANGE_IDLE | KOUSEIJYOSHI_ALL, (short *)&engine->kouseiJyoshi, packet);
}

void CManager::setProofRanukiKind(_tagATOKCEPACKET *packet, unsigned short mode)
{
	setAXchkCX(mode, SETRANGE_IDLE | KOUSEIRANUKI_CORRECT, (short *)&engine->kouseiRanuki, packet);
}

/* mode is KOUSEIBUNTAI_*. From 4 to 7 the proofreading shows both styles. */
void CManager::setProofBuntaiKind(_tagATOKCEPACKET *packet, unsigned short mode)
{
	setAXchkCX(mode, SETRANGE_IDLE | 0x07, (short *)&engine->kouseiBuntai, packet);
}

void CManager::setProofSyuusyokuKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->kouseiSyusyoku, packet);
}

void CManager::setProofUkemiKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->kouseiUkemi, packet);
}

void CManager::setProofCommentPosMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	setAXchkCX(mode, SETRANGE_IDLE | 1, (short *)&cmntGuideOn, packet);
}

void CManager::setKutoutenTransMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&kutoutenHenkanOn, packet);
}

void CManager::setKutoutenTransKind(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setAXchkCX(kinds, SETRANGE_IDLE | KUTOHENKAN_ALL, (short *)&kutoutenHenkanKinds, packet);
}

void CManager::setWideScopeTransMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &engine->againOn, packet);
}

void CManager::setKougotaiTransMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, &engine->kougoMode, packet);
}

void CManager::setFukugougoTransKind(_tagATOKCEPACKET *packet, unsigned short kind)
{
	setAXchkCX(kind, SETRANGE_IDLE | FUKUGO_CHIMEI, &engine->fukugoKind, packet);
}

void CManager::setTenKeyInputMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&tenKeyInputOn, packet);
}

void CManager::setAutoKanaLock(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &kanaLockOn, packet);
}

void CManager::setSpaceResultMode(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setALchkCX(kinds, SETRANGE_IDLE | CHARKIND_ALL, &spaceResultKinds, packet);
}

void CManager::setKoteiResultMode(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setALchkCX(kinds, SETRANGE_IDLE | CHARKIND_ALL, &koteiResultKinds, packet);
}

void CManager::setProofHiteiKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->kouseiHitei, packet);
}

void CManager::setWordCommentMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->userCmntOn, packet);
}

void CManager::setBunmyakuTransMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, &engine->bunyaOn, packet);
}

void CManager::setKomagireTransMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	setAXchkCX(mode, SETRANGE_IDLE | 1, (short *)&engine->komagireMode, packet);
}

void CManager::setKakkoTransMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->kakkoHenkanOn, packet);
}

void CManager::setAutoKanaLockSub(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &kanaLockSubOn, packet);
}

void CManager::setAutoKanaLockHanMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, SETRANGE_IDLE | 1, &kanaLockHanOn, packet);
}

void CManager::setProofGoyouKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->goyouCmntOn, packet);
}

void CManager::setProofSyouhyouKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->syouhyouCmntOn, packet);
}

void CManager::setProofKouseiKanaKind(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->kanaCmntOn, packet);
}

void CManager::setProofKouseiCharCodeKind(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setAXchkCX(kinds, SETRANGE_IDLE | KOUSEICODE_ALL, (short *)&engine->kouseiCode, packet);
}

void CManager::setRomanShiftAutoEijiMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, &romanShiftEijiOn, packet);
}

void CManager::setRomanEijiReadMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, &romanEijiReadOn, packet);
}

void CManager::setKohoAbbrebAddMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, (short *)&engine->abbrevKohoOn, packet);
}

void CManager::setKohoAthenAddMode(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setAXchkCX(kinds, SETRANGE_IDLE | ATOKOHO_ALL, (short *)&engine->atoHenkanKoho, packet);
}

void CManager::setKohoKeyrvsAddMode(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	setAXchkCX(kinds, SETRANGE_IDLE | KEYTOPKOHO_ALL, (short *)&engine->keyTopKoho, packet);
}

void CManager::setSijiSyououMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, SETRANGE_IDLE | 1, &engine->sijiOn, packet);
}

/* 0 changes the punctuation to the opposite of what it is (KUTOUTEN_*); kutoMode itself is 1 again afterwards. */
void CManager::setkutoMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	unsigned char old = kutoMode;
	unsigned char all = KUTOUTEN_ALL;

	if (setALchkCX(mode, 1, &kutoMode, packet) != CMAX_ASK && kutoMode != old) {
		mapMem->kutouten ^= all;
		kutoMode = 1;
		romaKana->AddOldKutouten(mapMem->kutouten);
	}
}

void CManager::setkutoData(_tagATOKCEPACKET *packet, unsigned short kinds)
{
	short now = 0; /* redundant as written */
	short all = KUTOUTEN_ALL;

	now = mapMem->kutouten;
	if (kutoMode != 1) /* redundant as written */
		now ^= all;
	packet->ax = now;
	if (kinds != CMAX_ASK) {
		if (kinds > all) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (mapMem->kutouten != (unsigned char)kinds) {
			mapMem->kutouten = kinds;
			kutoMode = 1; /* redundant as written */
			romaKana->AddOldKutouten(mapMem->kutouten);
		}
	}
}

void CManager::setVerticalMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	setAXchkCX(on, 1, &verticalOn, packet);
}

/* BX is a table of the keys. */
void CManager::setAMETExecType(_tagATOKCEPACKET *packet, unsigned short on)
{
	unsigned short bit;

	if (packet->bx == 0 || packet->bx > AMET_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	bit = 1 << packet->bx;
	if (ametOn & bit)
		packet->ax = 1;
	else
		packet->ax = 0;
	if (on == CMAX_ASK)
		return;
	else if (on == 0)
		ametOn &= ~bit;
	else if (on == 1)
		ametOn |= bit;
	else
		packet->ax = CMAX_ERROR;
}

/* What goes before a comment (BX is 0) and after it (1). It is set if ask is 0; one that is too long is ignored. */
void CManager::setProofCommentMarkStr(_tagATOKCEPACKET *packet, unsigned short ask)
{
	unsigned short *mark;
	unsigned short *str;
	unsigned short *len;

	if (packet->bx > 1) {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (packet->bx == 0) {
		len = &cmntOpenLen;
		mark = cmntOpen;
	} else {
		len = &cmntCloseLen;
		mark = cmntClose;
	}
	str = (unsigned short *)packet->ptr1;
	if (ask == 0) {
		if (mstrlen_w(str) <= CMNTMARK_MAX)
			*len = mstrcpy_w(mark, str);
	} else if (ask == CMAX_ASK) {
		mark[CMNTMARK_MAX] = '\0';
		mstrcpy_w(str, mark);
	} else {
		packet->ax = CMAX_ERROR;
	}
}

/* As setProofCommentMarkStr(), for what is in the place of a comment that is in the guide. */
void CManager::setProofCommentIndxMarkStr(_tagATOKCEPACKET *packet, unsigned short ask)
{
	unsigned short *mark;
	unsigned short *str;
	unsigned short *len;

	len = &cmntIndexLen;
	mark = cmntIndex;
	str = (unsigned short *)packet->ptr1;
	if (ask == 0) {
		if (mstrlen_w(str) <= CMNTMARK_MAX)
			*len = mstrcpy_w(mark, str);
	} else if (ask == CMAX_ASK) {
		mark[CMNTMARK_MAX] = '\0';
		mstrcpy_w(str, mark);
	} else {
		packet->ax = CMAX_ERROR;
	}
}

void CManager::setRomaTypeM(_tagATOKCEPACKET *packet, unsigned short romajiOnly)
{
	packet->ax = mapMem->romajiOnly;
	if (romajiOnly != CMAX_ASK) {
		mapMem->romajiOnly = romajiOnly;
		if (romajiOnly) {
			FKinval(FNO_MENU_ROMAJI);
			FKinval(FNO_SWITCH_KANA_INPUT);
			engine->kanaInput = 0;
		} else {
			FKval(FNO_MENU_ROMAJI);
			FKval(FNO_SWITCH_KANA_INPUT);
		}
	}
}

/* BX is a kind of characters (ZNHN_KANA ...), forms the widths of its candidates: ZNHN_HAN, ZNHN_ZEN. */
void CManager::setKohoZnhnAddMode(_tagATOKCEPACKET *packet, unsigned short forms)
{
	unsigned short kana;
	unsigned short alpha;
	unsigned short digit;
	unsigned short symbol;
	unsigned long kind = packet->bx;

	kana = alpha = digit = symbol = 0;
	if (engine->zenHanKoho & UNITY_KANA_HAN)
		kana |= ZNHN_HAN;
	if (engine->zenHanKoho & UNITY_KANA_ZEN)
		kana |= ZNHN_ZEN;
	if (engine->zenHanKoho & UNITY_ALPHA_HAN)
		alpha |= ZNHN_HAN;
	if (engine->zenHanKoho & UNITY_ALPHA_ZEN)
		alpha |= ZNHN_ZEN;
	if (engine->zenHanKoho & UNITY_DIGIT_HAN)
		digit |= ZNHN_HAN;
	if (engine->zenHanKoho & UNITY_DIGIT_ZEN)
		digit |= ZNHN_ZEN;
	if (engine->zenHanKoho & UNITY_SYMBOL_HAN)
		symbol |= ZNHN_HAN;
	if (engine->zenHanKoho & UNITY_SYMBOL_ZEN)
		symbol |= ZNHN_ZEN;
	if (kind == ZNHN_KANA) {
		packet->ax = kana;
	} else if (kind == ZNHN_ALPHA) {
		packet->ax = alpha;
	} else if (kind == ZNHN_DIGIT) {
		packet->ax = digit;
	} else if (kind == ZNHN_SYMBOL) {
		packet->ax = symbol;
	} else {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (forms != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (kind == ZNHN_KANA)
			kana = forms;
		else if (kind == ZNHN_ALPHA)
			alpha = forms;
		else if (kind == ZNHN_DIGIT)
			digit = forms;
		else if (kind == ZNHN_SYMBOL) /* redundant as written */
			symbol = forms;
		engine->zenHanKoho = 0;
		if (kana & ZNHN_HAN)
			engine->zenHanKoho |= UNITY_KANA_HAN;
		if (kana & ZNHN_ZEN)
			engine->zenHanKoho |= UNITY_KANA_ZEN;
		if (alpha & ZNHN_HAN)
			engine->zenHanKoho |= UNITY_ALPHA_HAN;
		if (alpha & ZNHN_ZEN)
			engine->zenHanKoho |= UNITY_ALPHA_ZEN;
		if (digit & ZNHN_HAN)
			engine->zenHanKoho |= UNITY_DIGIT_HAN;
		if (digit & ZNHN_ZEN)
			engine->zenHanKoho |= UNITY_DIGIT_ZEN;
		if (symbol & ZNHN_HAN)
			engine->zenHanKoho |= UNITY_SYMBOL_HAN;
		if (symbol & ZNHN_ZEN)
			engine->zenHanKoho |= UNITY_SYMBOL_ZEN;
	}
}

/* The settings of a file, as when the session begins. */
void CManager::setInifileRefrect(_tagATOKCEPACKET *packet, unsigned short unused)
{
	ATOKOPENPARM *parm = (ATOKOPENPARM *)packet->ptr1;

	OpenDicFileSet(parm);
	OpenFlagSet(parm);
	OpenAdjust();
	statusInit();
}
