/*
 * CManager: the texts that go to the client: the system line, the names of the modes and the text being typed.
 */

#include "consthin.h"
#include "cmanager.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"

/* kind of meseg(): it goes to the system line. ap_mod and 0, the text being typed, do not have it. */
#define MESEG_SYSLINE 0x0002

/* Clears all the system line. */
void CManager::sysclr()
{
	sysclrs(sysLineLen);
	return;
}

/* Clears it, but for the part of the modes. */
void CManager::syscl2()
{
	sysclrs(sysLineLen2);
	return;
}

void CManager::sysclrs(short len)
{
	unsigned short text[SYSTEXT_LEN + 1];

	mstring_w(text, len, ' ');
	*(text + len) = 0;
	meseg(ap_clr, 0, (unsigned char *)text, SysLineBackCol);
	return;
}

/* text is UCS-2, in one color. */
void CManager::meseg(unsigned short kind, short col, unsigned char *text, short color)
{
	AplMessage(kind, col, (unsigned short *)text, (unsigned short *)&color);
}

/* kind is one of ap_mod ... ap_sysprof, or 0: a new text being typed, where each character has its color. */
void CManager::AplMessage(unsigned short kind, short col, unsigned short *text, unsigned short *attr)
{
	short len;
	unsigned short color;

	if (kind == ap_mod) {
		dispFlags |= DISPFLAG_MODE;
		color = *attr;
		len = mstrlen_w(text);
		modeTextLen = col + len;
		setmodl_w(col, text, color, len);
		return;
	}
	if (sysMsgOn & SYSMSG_NEXT_KEY) {
		/* The message on the line stays: of what others write only the notes are remembered. */
		if (kind == ap_clr) {
			sysLine.prevGuideKind = 0;
			sysLine.prevGuideFlags = 0;
		} else if (kind == ap_sysprof) {
			sysLine.prevGuideKind = SYSGUIDE_NOTE;
			sysLine.prevGuideFlags = SYSGUIDEFLAG_NOTE;
			dispFlags |= DISPFLAG_NOTE;
		}
		if (kind)
			return;
	}
	if (kind & MESEG_SYSLINE) {
		dispFlags |= DISPFLAG_SYSLINE;
		color = *attr;
		setsysl_w(col, text, color, mstrlen_w(text));
		sysMsgOn = (kind & SYSMSG_NEXT_KEY) + sysLineLen2;
		if (kind == ap_clr) {
			sysMsgOn = 0;
		} else if (kind == ap_err) {
			dispFlags |= DISPFLAG_ERROR;
			SetGuideInfoExtra(SYSGUIDE_ERROR, SYSGUIDEFLAG_ERROR);
		} else if (kind == ap_syscode) {
			SetGuideInfoExtra(SYSGUIDE_CODE, SYSGUIDEFLAG_INPUT);
		} else if (kind == ap_syskigo) {
			SetGuideInfoExtra(SYSGUIDE_KIGOU, SYSGUIDEFLAG_INPUT);
		} else if (kind == ap_syscand) {
			SetGuideInfoExtra(SYSGUIDE_KOHO, SYSGUIDEFLAG_INPUT);
		} else if (kind == ap_sysprof) {
			SetGuideInfoExtra(SYSGUIDE_NOTE, SYSGUIDEFLAG_NOTE);
			dispFlags |= DISPFLAG_NOTE;
		}
		return;
	}
	packDispSize = mstrlen_w(text);
	if (!dispChangeTop) {
		dispChangeTop = WcharStrAttrCmp(text, attr, packDispText, packDispAttr, packDispSize);
		dispChangeTop = dispChangeTop * sizeof(unsigned short);
	}
	if (packDispSize) {
		setdspl_w(col / sizeof(unsigned short), text, attr, packDispSize);
		packDispSize = packDispSize * sizeof(unsigned short);
	}
}

/* Another kind of message is on the system line. If notes were there, they are remembered. */
void CManager::SetGuideInfoExtra(unsigned long kind, unsigned long flags)
{
	if (sysLine.guideKind == kind)
		return;
	if (sysLine.guideKind && (sysLine.guideFlags & SYSGUIDEFLAG_NOTE)) {
		sysLine.prevGuideKind = sysLine.guideKind;
		sysLine.prevGuideFlags = sysLine.guideFlags;
	}
	sysLine.guideKind = kind;
	sysLine.guideFlags = flags;
}

void CManager::setdspl_w(short col, unsigned short *text, unsigned short *attr, short len)
{
	short i;
	unsigned short *dst;
	unsigned short *dstAttr;

	dst = &packDispText[col];
	dstAttr = &packDispAttr[col];
	for (i = 0; i < len; i++) {
		*dst++ = *text++;
		*dstAttr++ = *attr++ & 0xFF;
	}
}

void CManager::setmodl_w(short col, unsigned short *text, unsigned short color, short len)
{
	short i;
	unsigned short *dst;
	unsigned short *dstAttr;

	dst = &modeText[col];
	dstAttr = &modeAttr[col];
	for (i = 0; i < len; i++) {
		*dst++ = *text++;
		*dstAttr++ = color & 0xFF;
	}
}

void CManager::setsysl_w(short col, unsigned short *text, unsigned short color, short len)
{
	short i;
	unsigned short *dst;
	unsigned short *dstAttr;

	dst = &sysText[col];
	dstAttr = &sysAttr[col];
	for (i = 0; i < len; i++) {
		*dst++ = *text++;
		*dstAttr++ = color & 0xFF;
	}
}
