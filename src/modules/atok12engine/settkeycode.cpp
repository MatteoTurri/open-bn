/*
 * CManager: the keys of the client and of the functions, and the conversions of strings that the client asks for.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "atfindresource.h"
#include "atokcepacket.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "suusi.h"

#define FKEY_MAX 256

#define SUUJI_FORM_KOSU 4 /* the first forms of SUUSIFORM_*: those that the client can ask for */

#define STR_SJIS_MAX 200 /* StrToReadConvert(): the bytes of the string in Shift JIS */
#define SUUJI_STR_MAX 60 /* SusiConvr(): the characters of the numeral */

/* What GetKanjiKeyAllTbl() gives. */
struct KANJIKEYTBL {
	unsigned short key[FKEYINDEX_KOSU][AAJ_MAX];
};

void CManager::setTkeycode(_tagATOKCEPACKET *packet, unsigned short ask)
{
	setSkeycode01(packet, ask, (short *)tKeyCode);
}

void CManager::setSkeycode(_tagATOKCEPACKET *packet, unsigned short ask)
{
	setSkeycode01(packet, ask, (short *)sKeyCode);
}

/* CX is the place of the key, DX its code: it is set if ask is 0. */
void CManager::setSkeycode01(_tagATOKCEPACKET *packet, unsigned short ask, short *keys)
{
	short no = packet->cx;

	if (no >= CLIENTKEY_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	keys += no;
	packet->ax = *keys;
	if (packet->ax == CLIENTKEY_NONE)
		packet->ax = CMAX_NO_KEY;
	if (ask == 0) {
		unsigned short code = packet->dx;

		if (code == CMAX_NO_KEY)
			code = CLIENTKEY_NONE;
		*keys = code;
	}
}

void CManager::CodeFlgSet()
{}

void CManager::imValid(_tagATOKCEPACKET *packet, unsigned short on)
{
	setALchkCX(on, 1, &rotOn, packet);
	if (on != CMAX_ASK) {
		if (rotOn)
			FKval(FNO_MENU_IM);
		else
			FKinval(FNO_MENU_IM);
	}
}

/* BX is a function. The client gets 1 if it works. */
void CManager::fkeyValid(_tagATOKCEPACKET *packet, unsigned short on)
{
	if (packet->bx > FKEY_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (FKVget(packet->bx) != 1)
		packet->ax = 1;
	if (on != CMAX_ASK) {
		if (on > 1) {
			packet->ax = CMAX_ERROR;
			return;
		}
		if (on == 1)
			FKval(packet->bx);
		else
			FKinval(packet->bx);
	}
	return;
}

/* The keys of a function in the present state go to PTR1. AX is 0, or 1 if there are none. */
void CManager::GetAAJFromFkey(_tagATOKCEPACKET *packet, unsigned short no)
{
	unsigned short *keys;

	if (GetPAAJsFromFkeyno(no, &keys)) {
		packet->ax = 0;
		packet->ptr1 = keys;
	} else {
		packet->ax = 1;
	}
}

/* As GetAAJFromFkey(). For a function that does not work in this state, its keys in one of the other states. */
void CManager::GetMaybeAAJFromFkey(_tagATOKCEPACKET *packet, unsigned short no)
{
	unsigned short *keys;
	int i;

	packet->ax = 1;
	if (GetPAAJsFromFkeyno(no, &keys)) {
		packet->ax = 0;
		packet->ptr1 = keys;
	} else if (!IsEnableStateFkeyno(no)) {
		for (i = 0; FkeyindexMaybeAAJMenuTbl[i] != FKEYINDEX_NONE; i++) {
			if (GetPAAJsFromFkeynoFkeyIndex(no, FkeyindexMaybeAAJMenuTbl[i], &keys)) {
				packet->ax = 0;
				packet->ptr1 = keys;
				break;
			}
		}
	}
}

/* For PTR1: the keys that begin and end the input of Japanese, in each state. */
void CManager::GetKanjiKeyAllTbl(_tagATOKCEPACKET *packet)
{
	KANJIKEYTBL *table = (KANJIKEYTBL *)packet->ptr1;
	unsigned long state;
	unsigned short *keys;
	int i;
	int j;

	for (i = 0; i < FKEYINDEX_KOSU; i++) {
		state = FngStateBitToFkeyIndexTbl[i].state;
		if (GetPAAJsFromFkeynoI(FNO_KANJI, state, &keys)) {
			for (j = 0; j < AAJ_MAX; j++)
				table->key[i][j] = keys[j];
		} else {
			for (j = 0; j < AAJ_MAX; j++)
				table->key[i][j] = AAJ_NONE;
		}
	}
	packet->ax = 0;
}

void CManager::IsEnableStateFkey(_tagATOKCEPACKET *packet, unsigned short no)
{
	if (IsEnableStateFkeyno(no))
		packet->ax = 1;
	else
		packet->ax = 0;
}

void CManager::ReadToZenStrConvert(_tagATOKCEPACKET *packet, unsigned short hira)
{
	if (hira > 1) {
		packet->ax = CMAX_ERROR;
		return;
	}
	packet->ax = packet->cx =
	    engine->hkcvt_w(hira, (unsigned char *)packet->ptr1, packet->bx, (unsigned short *)packet->ptr2);
}

void CManager::ReadToHanStrConvert(_tagATOKCEPACKET *packet, unsigned short unused)
{
	packet->ax = packet->cx = packet->bx;
	engine->HanCvts_w((unsigned char *)packet->ptr1, packet->bx, (unsigned short *)packet->ptr2);
}

void CManager::StrToZenStrConvert(_tagATOKCEPACKET *packet, unsigned short unused)
{
	packet->ax = engine->UCSZenUnityString((unsigned short *)packet->ptr1, packet->bx,
	    (unsigned short *)packet->ptr2, (short *)&packet->cx, packet->dx);
}

void CManager::StrToHanStrConvert(_tagATOKCEPACKET *packet, unsigned short unused)
{
	packet->ax = engine->UCSHanUnityString((unsigned short *)packet->ptr1, packet->bx,
	    (unsigned short *)packet->ptr2, (short *)&packet->cx, packet->dx);
}

void CManager::StrToZenHanStrConvert(_tagATOKCEPACKET *packet, unsigned short unused)
{
	packet->ax = engine->UCSZenOrHanUnityString((unsigned short *)packet->ptr1, packet->bx,
	    (unsigned short *)packet->ptr2, (short *)&packet->cx, packet->dx);
}

void CManager::StrToReadConvert(_tagATOKCEPACKET *packet, unsigned short unused)
{
	unsigned char sjis[STR_SJIS_MAX + 1];
	short len = UCS2toSJIS((unsigned short *)packet->ptr1, packet->bx, sjis, STR_SJIS_MAX);

	packet->ax = packet->cx = MbyteKstrToHstr(sjis, len, (unsigned char *)packet->ptr2, packet->dx);
}

void CManager::StrToCapsConvert(_tagATOKCEPACKET *packet, unsigned short mode)
{
	engine->UCSCapitalCvtString(mode, (unsigned short *)packet->ptr1, packet->bx, (unsigned short *)packet->ptr2);
	packet->ax = packet->cx = packet->bx;
}

void CManager::CheckCodeStr(_tagATOKCEPACKET *packet, unsigned short mode)
{
	engine->GetUCSStringAttribute(mode, (unsigned short *)packet->ptr1, packet->bx, (unsigned short *)packet->ptr2);
	packet->ax = packet->cx = packet->bx;
}

/* Writes the numeral of PTR1 to PTR2, in one of the forms of SuusiHyokiMake(). AX is its length in characters. */
void CManager::SusiConvr(_tagATOKCEPACKET *packet, unsigned short form)
{
	unsigned char suuji[SUUJI_STR_MAX + 1];
	unsigned long size;
	int len;

	if (form >= SUUJI_FORM_KOSU) {
		packet->ax = CMAX_ERROR;
		return;
	}
	len = MbyteKstrToHstr((unsigned char *)packet->ptr1, mstrlen((unsigned char *)packet->ptr1), suuji,
	    SUUJI_STR_MAX);
	suuji[len] = '\0';
	if (len == 0 || len > SUUJI_KETA_MAX) {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (form != SUUSIFORM_ZEN) {
		/* Nothing but zeros, that SUUSIFORM_KANJI_KETA would leave out. */
		unsigned char *p = suuji;
		int rest = len;

		while (*p == '0' && rest > 0) {
			p++;
			rest--;
		}
		if (rest == 0)
			form = SUUSIFORM_HAN;
	}
	if ((size = analysis->SuusiHyokiMake(form, len, suuji)) == 0) {
		packet->ax = CMAX_ERROR;
		return;
	}
	size /= 2;
	packet->ax = size;
	{
		unsigned short *src = (unsigned short *)engine->suusiHyoki;
		unsigned short *dst = (unsigned short *)packet->ptr2;

		copynum_w(size, src, dst);
		dst[size] = '\0';
	}
}

void CManager::SetApExtMlXchgType1(_tagATOKCEPACKET *packet, unsigned short value)
{
	unsigned short *type = (unsigned short *)&extMl1;
	unsigned short mask = EXTML1_KIGOU;

	SetExtMlXchgType00(packet, value, type, mask);
}

void CManager::SetApExtMlXchgType2(_tagATOKCEPACKET *packet, unsigned short value)
{
	unsigned short *type = (unsigned short *)&extMl2;
	unsigned short mask = EXTML2_KOHO_RETURN;

	SetExtMlXchgType00(packet, value, type, mask);
}

void CManager::SetApExtMlXchgType3(_tagATOKCEPACKET *packet, unsigned short value)
{
	unsigned short *type = (unsigned short *)&extMl3;
	unsigned short mask = EXTML3_KOHO_GUIDE | EXTML3_KOHO_ALL;

	SetExtMlXchgType00(packet, value, type, mask);
}

void CManager::SetExtMlXchgType00(_tagATOKCEPACKET *packet, unsigned short value, unsigned short *type,
    unsigned short mask)
{
	packet->ax = *type;
	if (value != CMAX_ASK)
		*type = value & mask;
}

/* Whether the cursor after the text has a column of its own. */
void CManager::SetCsrData(_tagATOKCEPACKET *packet, unsigned short on)
{
	unsigned short now = 0;

	if (cursorFlags & CURSORFLAG_COLUMN)
		now = 1;
	packet->ax = now;
	if (on != CMAX_ASK) {
		if (on > 1) {
			packet->ax = CMAX_ERROR;
		} else {
			cursorFlags &= ~CURSORFLAG_COLUMN;
			if (on)
				cursorFlags |= on << 1; /* CURSORFLAG_COLUMN */
		}
	}
}
