/*
 * CManager: the settings of the dictionaries, and the registration of words, for the client.
 */

#include "consthin.h"
#include "constatok.h"
#include "atokcepacket.h"
#include "atokdic.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "dicproperty.h"
#include "issonant.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "tango.h"

#define OKURI_VAL_MAX 3

#define TANGO_YOMI_MAX 256

/* What DicFileOpen() and DicFileClose() give. */
#define DICFILE_OK 1
#define DICFILE_ERROR -1

void CManager::DICopen(_tagATOKCEPACKET *packet)
{
	short result = DicFileOpen();

	if (result >= 2) /* redundant as written */
		packet->ax = CMAX_ERROR;
}

/* PTR1 is the file, PTR2 its title. kind is not 0 for a dictionary of the user. */
void CManager::DICmake(_tagATOKCEPACKET *packet, unsigned short kind)
{
	tagCMNPAC pac;

	if (chkstatus() == 1) {
		packet->ax = CMAX_ERROR;
		return;
	}
	pac.flag = kind;
	pac.name = (unsigned char *)packet->ptr1;
	pac.data = packet->ptr2;
	if (!dic->CallDicCmn(DICCMN_MAKE_DIC_FILE, &pac))
		packet->ax = CMAX_ERROR;
}

int CManager::DicInit(unsigned short *userName, unsigned short *hostName)
{
	tagCMNPAC pac;

	pac.data = userName;
	pac.data2 = hostName;
	return dic->CallDicCmn(DICCMN_INIT, &pac);
}

void CManager::DisableSharedMem(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;

	dic->CallDicCmn(DICCMN_DISABLE_SHARED_MEMORY, &pac);
	packet->ax = 0;
}

/* If no thread can be made, the conversion goes without its own. */
void CManager::Process16Report(_tagATOKCEPACKET *packet)
{
	CheckCreateThread();
	if (sepaThreadOn && !fEnableThread)
		sepaThreadOn = 0;
}

void CManager::DICclose(_tagATOKCEPACKET *packet)
{
	short result;

	if (status == STATUS_CONVERSION) {
		sepaResetReq = 1;
		gakuFlashReq = 1;
	}
	dicCheckReq = 1;
	result = DicFileClose();
	if (result >= 2) /* redundant as written */
		packet->ax = CMAX_ERROR;
}

void CManager::setDICSharedMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	tagCMNPAC pac;
	int value;

	if (on != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		value = pac.flag = on;
		if (dic->CallDicCmn(DICCMN_SET_SHARE_DIC, &pac)) {
			packet->ax = pac.oldFlag;
			if (value != pac.oldFlag)
				SetPreKakuFlg(PREKAKU_NONE);
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_SHARE_DIC, &pac);
		packet->ax = pac.flag;
	}
}

void CManager::setSysDFileNo(_tagATOKCEPACKET *packet, unsigned short no)
{
	tagCMNPAC pac;
	unsigned long value;

	if (no != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		value = pac.value = no;
		if (dic->CallDicCmn(DICCMN_SET_DEFAULT_DIC, &pac)) {
			packet->ax = pac.oldValue;
			if (value != pac.oldValue) {
				SetPreKakuFlg(PREKAKU_NONE);
				engine->systemDicNo = no;
				engine->activeDicNo = no;
				ClearGakuTbl(0);
			}
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		packet->ax = getSystemDicNo();
	}
}

void CManager::getActDFileNo(_tagATOKCEPACKET *packet)
{
	engine->activeDicNo = packet->ax = getActiveDicNo();
}

/* BX is a set, PTR1 to PTR6 the names of its files. */
void CManager::setFilename(_tagATOKCEPACKET *packet, unsigned short ask)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	set.user = (unsigned char *)packet->ptr1;
	set.system = (unsigned char *)packet->ptr2;
	set.assist[0] = (unsigned char *)packet->ptr3;
	set.assist[1] = (unsigned char *)packet->ptr4;
	set.assist[2] = (unsigned char *)packet->ptr5;
	set.assist[3] = (unsigned char *)packet->ptr6;
	pac.set = &set;
	if (ask != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (dic->CallDicCmn(DICCMN_SET_DIC_NAME, &pac))
			SetPreKakuFlg(PREKAKU_NONE);
		else
			packet->ax = CMAX_ERROR;
	} else {
		if (!dic->CallDicCmn(DICCMN_GET_DIC_NAME, &pac))
			packet->ax = CMAX_ERROR;
	}
}

/* The titles of the files of a set. */
void CManager::getFileTitle(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	set.user = (unsigned char *)packet->ptr1;
	set.system = (unsigned char *)packet->ptr2;
	set.assist[0] = (unsigned char *)packet->ptr3;
	set.assist[1] = (unsigned char *)packet->ptr4;
	set.assist[2] = (unsigned char *)packet->ptr5;
	set.assist[3] = (unsigned char *)packet->ptr6;
	pac.data = &set;
	if (!dic->CallDicCmn(DICCMN_GET_DIC_TITLES, &pac))
		packet->ax = CMAX_ERROR;
}

void CManager::getFileToTitle(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;

	pac.name = (unsigned char *)packet->ptr1;
	pac.data = packet->ptr2;
	if (!dic->CallDicCmn(DICCMN_GET_DIC_TITLE, &pac))
		packet->ax = CMAX_ERROR;
}

/* The title that the user gives to a set. */
void CManager::setFileUserTitle(_tagATOKCEPACKET *packet, unsigned short ask)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	pac.data = packet->ptr1;
	if (ask != CMAX_ASK) {
		if (!dic->CallDicCmn(DICCMN_SET_DIC_SET_TITLE, &pac))
			packet->ax = CMAX_ERROR;
	} else {
		if (!dic->CallDicCmn(DICCMN_GET_DIC_SET_TITLE, &pac))
			packet->ax = CMAX_ERROR;
	}
}

void CManager::setgakuMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	packet->bx = getSystemDicNo();
	setGakuFile(packet, mode);
}

/* Whether the set BX learns. */
void CManager::setGakuFile(_tagATOKCEPACKET *packet, unsigned short mode)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	pac.value = mode;
	if (mode != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (dic->CallDicCmn(DICCMN_SET_GAKU_MODE, &pac)) {
			packet->ax = pac.oldValue;
			modmsg();
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_GAKU_MODE, &pac);
		packet->ax = pac.value;
	}
}

/* What the engine registers by itself in the set BX: CX is APPENDWORD_*, mode AUTOAPPEND_*. */
void CManager::setJappMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	pac.value = mode;
	pac.kind = packet->cx;
	if (mode != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (dic->CallDicCmn(DICCMN_SET_AUTO_APPEND_MODE, &pac)) {
			packet->ax = pac.oldValue;
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_AUTO_APPEND_MODE, &pac);
		packet->ax = pac.value;
	}
}

/* Whether the set BX learns the words that go together: mode is AIGAKU_*. */
void CManager::setCatLearnSw(_tagATOKCEPACKET *packet, unsigned short mode)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	pac.value = mode;
	if (mode != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (dic->CallDicCmn(DICCMN_SET_AI_GAKU_MODE, &pac)) {
			packet->ax = pac.oldValue;
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_AI_GAKU_MODE, &pac);
		packet->ax = pac.value;
	}
}

/*
 * Whether a word with English letters (eiji) in its reading is registered a second time, with their capital and small
 * letters exchanged: it is if mode is 0.
 */
void CManager::setEijiRegType(_tagATOKCEPACKET *packet, unsigned short mode)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	pac.value = mode;
	if (mode != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (dic->CallDicCmn(DICCMN_SET_APPEND_CAPS, &pac)) {
			packet->ax = pac.oldValue;
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_APPEND_CAPS, &pac);
		packet->ax = pac.value;
	}
}

void CManager::setOkuriMode(_tagATOKCEPACKET *packet, unsigned short mode)
{
	tagCMNPAC pac;
	unsigned long value;

	if (mode != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		value = pac.value = mode;
		if (dic->CallDicCmn(DICCMN_SET_OKURI_MODE, &pac)) {
			packet->ax = pac.oldValue;
			okuriMode = value;
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_OKURI_MODE, &pac);
		packet->ax = pac.value;
	}
}

void CManager::setZenkakuCodeRule(_tagATOKCEPACKET *packet, unsigned short rule)
{
	tagCMNPAC pac;
	unsigned long value;

	if (rule != CMAX_ASK) {
		rule &= RULE_ALL;
		value = pac.value = rule;
		if (dic->CallDicCmn(DICCMN_SET_ZENKAKU_CODE_RULE, &pac)) {
			pac.oldValue &= RULE_ALL;
			packet->ax = pac.oldValue;
			engine->charRule = value;
		} else {
			packet->ax = CMAX_ERROR;
		}
	} else {
		dic->CallDicCmn(DICCMN_GET_ZENKAKU_CODE_RULE, &pac);
		pac.value &= RULE_ALL;
		engine->charRule = packet->ax = pac.value;
	}
}

/* Whether the characters of each kind are always written with the same width. */
void CManager::setZnhnHykMode(_tagATOKCEPACKET *packet, unsigned short on)
{
	tagCMNPAC pac;

	if (on != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		packet->ax = engine->unityOn;
		if (on == 0)
			engine->unityOn = 0;
		else if (on == 1)
			engine->unityOn = 1;
		else
			packet->ax = CMAX_ERROR;
	} else {
		packet->ax = engine->unityOn;
	}
	if (on != CMAX_ASK) {
		pac.flag = engine->unityOn;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_MODE, &pac);
	}
}

/* BX and width are HYKTYPE_*. */
void CManager::setZnhnHykType(_tagATOKCEPACKET *packet, unsigned short width)
{
	tagCMNPAC pac;
	unsigned long value;
	unsigned long call;
	unsigned short kana;
	unsigned short alpha;
	unsigned short digit;
	unsigned long type = packet->bx;

	kana = alpha = digit = 0;
	if ((engine->unityFlags & UNITY_KANA) == UNITY_KANA_HAN)
		kana = HYKTYPE_HAN;
	if ((engine->unityFlags & UNITY_KANA) == UNITY_KANA_ZEN)
		kana = HYKTYPE_ZEN;
	if ((engine->unityFlags & UNITY_ALPHA) == UNITY_ALPHA_HAN)
		alpha = HYKTYPE_HAN;
	if ((engine->unityFlags & UNITY_ALPHA) == UNITY_ALPHA_ZEN)
		alpha = HYKTYPE_ZEN;
	if ((engine->unityFlags & UNITY_DIGIT) == UNITY_DIGIT_HAN)
		digit = HYKTYPE_HAN;
	if ((engine->unityFlags & UNITY_DIGIT) == UNITY_DIGIT_ZEN)
		digit = HYKTYPE_ZEN;
	if (type == HYKTYPE_KANA) {
		packet->ax = kana;
	} else if (type == HYKTYPE_ALPHA) {
		packet->ax = alpha;
	} else if (type == HYKTYPE_DIGIT) {
		packet->ax = digit;
	} else {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (width != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (type == HYKTYPE_KANA)
			kana = width;
		else if (type == HYKTYPE_ALPHA)
			alpha = width;
		else if (type == HYKTYPE_DIGIT) /* redundant as written */
			digit = width;
		engine->unityFlags = 0;
		if (kana == HYKTYPE_HAN)
			engine->unityFlags |= UNITY_KANA_HAN;
		if (kana == HYKTYPE_ZEN)
			engine->unityFlags |= UNITY_KANA_ZEN;
		if (alpha == HYKTYPE_HAN)
			engine->unityFlags |= UNITY_ALPHA_HAN;
		if (alpha == HYKTYPE_ZEN)
			engine->unityFlags |= UNITY_ALPHA_ZEN;
		if (digit == HYKTYPE_HAN)
			engine->unityFlags |= UNITY_DIGIT_HAN;
		if (digit == HYKTYPE_ZEN)
			engine->unityFlags |= UNITY_DIGIT_ZEN;
		value = engine->unityFlags;
		if (type == HYKTYPE_KANA) {
			value &= UNITY_KANA;
			call = DICCMN_SET_HNZN_HYOKI_KIND1;
		} else if (type == HYKTYPE_ALPHA) {
			value &= UNITY_ALPHA;
			call = DICCMN_SET_HNZN_HYOKI_KIND2;
		} else if (type == HYKTYPE_DIGIT) { /* redundant as written */
			value &= UNITY_DIGIT;
			call = DICCMN_SET_HNZN_HYOKI_KIND3;
		}
		pac.value = value;
		dic->CallDicCmn(call, &pac);
	}
}

/* The symbols that are always half-width, or full-width if BX is not 0. PTR1 is their list. */
void CManager::setZnhnHykKgoStr(_tagATOKCEPACKET *packet, unsigned short ask)
{
	int i;
	tagCMNPAC pac;
	unsigned char *dst;
	unsigned char *src;
	unsigned long call;

	dst = (unsigned char *)packet->ptr1;
	src = engine->hanSymbols;
	call = DICCMN_SET_HAN_HYOKI_KIGO;
	if (packet->bx) {
		src = engine->zenSymbols;
		call = DICCMN_SET_ZEN_HYOKI_KIGO;
	}
	if (ask != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		src = (unsigned char *)packet->ptr1;
		dst = engine->hanSymbols;
		if (packet->bx)
			dst = engine->zenSymbols;
	}
	for (i = 0; i < UNITY_SYMBOL_MAX; i++) {
		dst[i] = src[i];
		if (src[i] == '\0')
			break;
	}
	if (ask != CMAX_ASK) {
		pac.data = dst;
		dic->CallDicCmn(call, &pac);
	}
}

/* BX is HYKEXTRA_*. */
void CManager::setZnhnHykExtraflg(_tagATOKCEPACKET *packet, unsigned short on)
{
	tagCMNPAC pac;
	unsigned long kind = packet->bx;

	if (kind == HYKEXTRA_READING) {
		packet->ax = engine->unityReading;
	} else if (kind == HYKEXTRA_HYOKI) {
		packet->ax = engine->unityHyoki;
	} else if (kind == HYKEXTRA_ATO_HENKAN) {
		packet->ax = engine->unityAtoHenkan;
	} else {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (on != CMAX_ASK) {
		if (chkstatus() == 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (kind == HYKEXTRA_READING)
			engine->unityReading = on;
		else if (kind == HYKEXTRA_HYOKI)
			engine->unityHyoki = on;
		else if (kind == HYKEXTRA_ATO_HENKAN) /* redundant as written */
			engine->unityAtoHenkan = on;
	}
	if (on != CMAX_ASK && kind == HYKEXTRA_HYOKI) {
		if (engine->unityHyoki)
			pac.flag = 1;
		else
			pac.flag = 0;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_TANGO_KIND, &pac);
	}
}

/* How many parts of speech a word can have. */
void CManager::getTanHinNum(_tagATOKCEPACKET *packet)
{
	packet->ax = HINSI_KOSU;
}

/* The names of the parts of speech that a word can have, in PTR1. */
void CManager::getTanHinSet(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;

	pac.data = packet->ptr1;
	if (!dic->CallDicCmn(DICCMN_GET_REGISTER_WORD_STYLE, &pac))
		packet->ax = CMAX_ERROR;
}

/* Registers a word: PTR1 is its reading, PTR2 how it is written, DX its part of speech. */
void CManager::TanToroku(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;
	tagTANGO tango;
	tagDICFILESET set;
	unsigned char yomi[TANGO_YOMI_MAX + 1];
	int len;

	len = MbyteKstrToHstr((unsigned char *)packet->ptr1, mstrlen((unsigned char *)packet->ptr1), yomi,
	    TANGO_YOMI_MAX);
	yomi[len] = '\0';
	tango.yomi = yomi;
	tango.hyoki = (unsigned short *)packet->ptr2;
	tango.hinsi = packet->dx;
	tango.kind = DICTANGO_USER;
	DicFileClose();
	pac.data = &tango;
	if (!dic->CallDicCmn(DICCMN_APPEND_WORD, &pac)) {
		packet->ax = pac.error;
		DicFileClose();
		return;
	}
	DicFileClose();
	engine->systemDicNo = getSystemDicNo();
	set.no = engine->systemDicNo;
	pac.set = &set;
	dic->CallDicCmn(DICCMN_GET_APPEND_CAPS, &pac);
	if (pac.value == 0 && CheckEijiYomiXor(yomi)) {
		if (!dic->CallDicCmn(DICCMN_APPEND_WORD, &pac))
			packet->ax = pac.error;
		DicFileClose();
	}
}

void CManager::TanDelete(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;
	tagTANGO tango;
	unsigned char yomi[TANGO_YOMI_MAX + 1];
	int len;

	len = MbyteKstrToHstr((unsigned char *)packet->ptr1, mstrlen((unsigned char *)packet->ptr1), yomi,
	    TANGO_YOMI_MAX);
	yomi[len] = '\0';
	tango.yomi = yomi;
	tango.hyoki = (unsigned short *)packet->ptr2;
	tango.hinsi = TANGO_HINSI_ALL;
	if (packet->dx != PACKET_HINSI_ALL)
		tango.hinsi = packet->dx;
	tango.kind = DICTANGO_SYSTEM | DICTANGO_USER | DICTANGO_AUTO;
	pac.data = &tango;
	DicFileClose();
	if (!dic->CallDicCmn(DICCMN_DELETE_WORD, &pac))
		packet->ax = CMAX_ERROR;
	DicFileClose();
}

/* As TanToroku(), with the reading in UCS-2. */
void CManager::TanTorokuEx(_tagATOKCEPACKET *packet, unsigned short unused)
{
	tagCMNPAC pac;
	tagTANGO tango;
	tagDICFILESET set;
	unsigned char yomi[TANGO_YOMI_MAX + 1];
	unsigned char sjis[TANGO_YOMI_MAX + 1];
	int sjisLen;
	int len;

	sjisLen = WideCharStrToMultiByteStr((unsigned short *)packet->ptr1, mstrlen_w((unsigned short *)packet->ptr1),
	    sjis, TANGO_YOMI_MAX);
	sjis[sjisLen] = '\0';
	len = MbyteKstrToHstr(sjis, mstrlen(sjis), yomi, TANGO_YOMI_MAX);
	yomi[len] = '\0';
	tango.yomi = yomi;
	tango.hyoki = (unsigned short *)packet->ptr2;
	tango.hinsi = packet->dx;
	tango.kind = DICTANGO_USER;
	DicFileClose();
	pac.data = &tango;
	if (!dic->CallDicCmn(DICCMN_APPEND_WORD, &pac)) {
		packet->ax = pac.error;
		DicFileClose();
		return;
	}
	DicFileClose();
	engine->systemDicNo = getSystemDicNo();
	set.no = engine->systemDicNo;
	pac.set = &set;
	dic->CallDicCmn(DICCMN_GET_APPEND_CAPS, &pac);
	if (pac.value == 0 && CheckEijiYomiXor(yomi)) {
		if (!dic->CallDicCmn(DICCMN_APPEND_WORD, &pac))
			packet->ax = pac.error;
		DicFileClose();
	}
}

/* As TanDelete(), with the reading in UCS-2. */
void CManager::TanDeleteEx(_tagATOKCEPACKET *packet, unsigned short unused)
{
	tagCMNPAC pac;
	tagTANGO tango;
	unsigned char yomi[TANGO_YOMI_MAX + 1];
	unsigned char sjis[TANGO_YOMI_MAX + 1];
	int sjisLen;
	int len;

	sjisLen = WideCharStrToMultiByteStr((unsigned short *)packet->ptr1, mstrlen_w((unsigned short *)packet->ptr1),
	    sjis, TANGO_YOMI_MAX);
	sjis[sjisLen] = '\0';
	len = MbyteKstrToHstr(sjis, mstrlen(sjis), yomi, TANGO_YOMI_MAX);
	yomi[len] = '\0';
	tango.yomi = yomi;
	tango.hyoki = (unsigned short *)packet->ptr2;
	tango.hinsi = TANGO_HINSI_ALL;
	if (packet->dx != PACKET_HINSI_ALL)
		tango.hinsi = packet->dx;
	tango.kind = DICTANGO_SYSTEM | DICTANGO_USER | DICTANGO_AUTO;
	DicFileClose();
	pac.data = &tango;
	if (!dic->CallDicCmn(DICCMN_DELETE_WORD, &pac))
		packet->ax = CMAX_ERROR;
	DicFileClose();
}

void CManager::CheckDicFileName(_tagATOKCEPACKET *packet)
{
	tagCMNPAC pac;

	pac.name = (unsigned char *)packet->ptr1;
	pac.data = packet->ptr2;
	if (!dic->CallDicCmn(DICCMN_CHECK_ATOK_DIC, &pac))
		packet->ax = CMAX_ERROR;
}

void CManager::CheckDicSetValid(_tagATOKCEPACKET *packet, unsigned short unused)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = packet->bx;
	pac.set = &set;
	if (dic->CallDicCmn(DICCMN_IS_DIC_SET_AVAILABLE, &pac)) {
		if (pac.flag)
			packet->ax = 1;
		else
			packet->ax = 0;
	} else {
		packet->ax = CMAX_ERROR;
	}
}

/* The dictionaries open by themselves. */
int CManager::DicFileOpen()
{
	return DICFILE_ERROR;
}

int CManager::DicFileClose()
{
	tagCMNPAC pac;

	if (dic->CallDicCmn(DICCMN_CLOSE, &pac))
		return DICFILE_OK;
	return DICFILE_ERROR;
}

int CManager::DicFileCloseLite()
{
	tagCMNPAC pac;

	if (dic->CallDicCmn(DICCMN_CLOSE_LITE, &pac))
		return DICFILE_OK;
	return DICFILE_ERROR;
}

short CManager::getDicNoMax()
{
	return DICSET_KOSU;
}

short CManager::getSystemDicNo()
{
	tagCMNPAC pac;
	short no = 0;

	if (dic->CallDicCmn(DICCMN_GET_DEFAULT_DIC, &pac))
		no = pac.value;
	return no;
}

short CManager::getActiveDicNo()
{
	tagCMNPAC pac;
	short no = 0;

	if (dic->CallDicCmn(DICCMN_GET_ACTIVE_DIC, &pac))
		no = pac.value;
	return no;
}

short CManager::setActiveDicNo(short no)
{
	tagCMNPAC pac;

	pac.value = no;
	dic->CallDicCmn(DICCMN_SET_ACTIVE_DIC, &pac);
	return getActiveDicNo();
}

short CManager::getDicGakuMode(short no)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = no;
	pac.set = &set;
	dic->CallDicCmn(DICCMN_GET_GAKU_MODE, &pac);
	if (pac.value != 1)
		pac.value = 0;
	return pac.value;
}

short CManager::setDicGakuMode(short no, short mode)
{
	tagCMNPAC pac;
	tagDICFILESET set;

	set.no = no;
	pac.set = &set;
	pac.value = mode;
	dic->CallDicCmn(DICCMN_SET_GAKU_MODE, &pac);
	return getDicGakuMode(no);
}

int CManager::getOkriValMax()
{
	return OKURI_VAL_MAX;
}

short CManager::getOkriMode()
{
	tagCMNPAC pac;

	dic->CallDicCmn(DICCMN_GET_OKURI_MODE, &pac);
	return pac.value;
}

short CManager::setOkriMode(short mode)
{
	tagCMNPAC pac;

	pac.value = mode;
	dic->CallDicCmn(DICCMN_SET_OKURI_MODE, &pac);
	return getOkriMode();
}

/* Whether the files of the set in use are still the same: 0 if one has changed or cannot be read. */
int CManager::CheckActiveDicContent()
{
	tagCMNPAC pac;

	dic->CallDicCmn(DICCMN_IS_ANY_DIC_CHANGED, &pac);
	return pac.flag;
}
