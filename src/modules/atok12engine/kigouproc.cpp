/*
 * CManager: the choice of a symbol (kigou) from a page of the system line. The symbols are all the characters, in the
 * order of their codes.
 */

#include "consthin.h"
#include "atfindresource.h"
#include "cmanager.h"
#include "coderange.h"
#include "funcno.h"
#include "kana.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"
#include "system.h"

/* The second byte of a row of 94 characters in Shift JIS: an odd row begins at 0x40, an even one at 0x9F. */
#define ROW_ODD SJIS_LOW_FIRST
#define ROW_EVEN 0x9F

void CManager::kigouProc()
{
	unsigned short text[2];

	if (fno == FNO_CHAR) {
		/* No character does anything here: the tests are redundant as written. */
		if (key >= ' ') {
			if (key < 0x7F)
				return;
			else if (key >= KANA_KUTEN && key < KANA_WI)
				return;
		}
	} else if (fno == FNO_SYMBOL_NEXT) {
		kigouCur++;
		if (kigouCur >= kigouNum)
			KgPageJmp(0);
		else
			kgocur();
		return;
	} else if (fno == FNO_SYMBOL_PREV) {
		kigouCur--;
		if (kigouCur >= 0) {
			kgocur();
		} else {
			kgdimset(1);
			kigouCur = kigouNum - 1;
			kigouDsp();
		}
		return;
	} else if (fno == FNO_SYMBOL_PAGE_NEXT) {
		KgPageJmp(0);
		return;
	} else if (fno == FNO_SYMBOL_PAGE_PREV) {
		KgPageJmp(1);
		return;
	} else if (fno == FNO_SYMBOL_ROW_NEXT) {
		KgKutenJmp(0);
	} else if (fno == FNO_SYMBOL_ROW_PREV) {
		KgKutenJmp(1);
	} else if (fno == FNO_SYMBOL_FIRST) {
		kigouTop = SJIS_FIRST;
		kginidsp();
	} else if (fno == FNO_SYMBOL_GAIJI) {
		kigouTop = gaimin;
		kginidsp();
	} else if (fno == FNO_ENTER || fno == FNO_SYMBOL_DECIDE) {
		KgBufSet(text, kigouCur);
		DBCrtn(text[0]);
	} else if (fno != FNO_CANCEL) {
		packKind = PACK_THROW;
	}
	return;
}

/* The next page, or the one before, with the cursor on its first symbol. */
void CManager::KgPageJmp(short back)
{
	kgdimset(back);
	kigouCur = 0;
	kigouDsp();
	return;
}

/* From the beginning of the next row of 94 characters, or of the one before. */
void CManager::KgKutenJmp(short back)
{
	unsigned short c = kigouTop;

	if (!back) {
		if ((c & 0xFF) < ROW_EVEN) {
			c = (c & 0xFF00) | ROW_EVEN;
		} else {
			c += 0x100;
			c = (c & 0xFF00) | ROW_ODD;
		}
		kigouTop = HoseiCodeNext(c);
	} else {
		if ((c & 0xFF) >= ROW_EVEN) {
			c = (c & 0xFF00) | ROW_ODD;
		} else {
			c -= 0x100;
			c = (c & 0xFF00) | ROW_EVEN;
		}
		kigouTop = HoseiCodeKutnPrv(c);
	}
	kginidsp();
	return;
}

void CManager::kginidsp()
{
	kigouCur = 0;
	kigouPrev = 0;
	kginicmn();
	return;
}

void CManager::kigouinit()
{
	CodeFlgSet();
	kginicmn();
	return;
}

/* Shows the page that begins at kigouTop. */
void CManager::kginicmn()
{
	unsigned short c = kigouTop; /* redundant as written */

	c = HoseiCodeNext(kigouTop);
	if (c != kigouTop) {
		kigouTop = c;
		kigouCur = 0;
		kigouPrev = 0;
	}
	c = kigouTop & 0xFF;
	kigouNum = kigouMax; /* redundant as written */
	/* kgdimset() goes on by a page: begin one page before, without the hole. */
	if (c >= SJIS_LOW_HOLE && c < kigouMax + SJIS_LOW_HOLE + 1)
		kigouTop--;
	kigouTop -= kigouMax;
	kgdimset(0);
	kigouDsp();
	return;
}

void CManager::kigouDsp()
{
	short i;
	short col;
	short pos;
	short len;
	short color;
	unsigned short text[2];

	col = codeModeCol + CodeModeDispStrSize[codeMode] + kigouCol;
	i = 0;
	do {
		if (i == kigouCur) {
			sysLine.itemCur = i;
			color = FocusKigoCol;
		} else {
			color = KigoCol;
		}
		KgBufSet(text, i);
		meseg(ap_syskigo, col, (unsigned char *)text, color);
		pos = sysLine.itemPos[i];
		len = mstrcpy_w(&sysLine.items[pos], text);
		sysLine.itemPos[i + 1] = pos + len;
		i++;
		col += 1 + kigouWidth;
	} while (i < kigouMax);
	sysLine.itemNum = kigouNum;
	kigouPrev = kigouCur;
	kgcoddsp();
	sysLine.noteKind = SYSNOTE_KIGOU_CODE;
	sysLine.unk_2C = 2;
	return;
}

/* The code of the symbol with the cursor. */
void CManager::kgcoddsp()
{
	unsigned short *brackets;
	unsigned short text[8];
	short col;
	unsigned short c;

	c = kigou[kigouCur];
	switch (codeMode) {
	case CODEMODE_JIS:
		c = mconve(c);
		break;
	case CODEMODE_SJIS:
		break;
	default:
		c = sftkuten(c);
		break;
	}
	CodeNoDispGet_w(c, text);
	text[5] = 0;
	if (codeMode != CODEMODE_KUTEN)
		text[4] = 0;
	CodeModeDsp();
	col = codeModeCol + CodeModeDispStrSize[codeMode] + kigouCodeCol;
	if (codeMode != CODEMODE_KUTEN)
		brackets = KigoKako1Dsp;
	else
		brackets = KigoKako2Dsp;
	meseg(ap_syskigo, col, (unsigned char *)brackets, HosokuCol);
	meseg(ap_syskigo, col + 2, (unsigned char *)text, HosokuCol);
	c = mstrcpy_w(sysLine.note, text);
	sysLine.note[c] = 0; /* redundant as written */
	return;
}

void CManager::CodeModeDsp()
{
	unsigned short where;
	unsigned short *name;

	switch (codeMode) {
	case CODEMODE_JIS:
		name = CodeJisDsp;
		break;
	case CODEMODE_SJIS:
		name = CodeSftDsp;
		break;
	default:
		name = CodeKutnDsp;
		break;
	}
	where = ap_syskigo;
	if (rotMode == ROTMODE_CODE)
		where = ap_syscode;
	meseg(where, codeModeCol, (unsigned char *)name, CodeModCol);
	return;
}

/* Moves the cursor from kigouPrev to kigouCur. */
void CManager::kgocur()
{
	short col;
	short start;
	unsigned short text[2];

	start = codeModeCol + CodeModeDispStrSize[codeMode] + kigouCol;
	col = start + kigouPrev * (kigouWidth + 1);
	KgBufSet(text, kigouPrev);
	meseg(ap_syskigo, col, (unsigned char *)text, KigoCol);
	col = start + kigouCur * (kigouWidth + 1);
	KgBufSet(text, kigouCur);
	meseg(ap_syskigo, col, (unsigned char *)text, FocusKigoCol);
	kigouPrev = kigouCur;
	kgcoddsp();
	sysLine.itemCur = kigouCur;
	return;
}

/* The symbol `no` of the page in UCS-2. */
void CManager::KgBufSet(unsigned short *dst, short no)
{
	unsigned char sjis[16];
	unsigned short c;

	c = kigou[no];
	sjis[0] = c >> 8;
	sjis[1] = c;
	if (!(dst[0] = SolarisCodeBug(sjis)))
		MultiByteStrToWideCharStr(sjis, 2, dst, 1);
	dst[1] = 0;
	if (!dst[0])
		dst[0] = UCS_NO_CHAR;
	return;
}

/* Fills the next page, or the one before. After the last character its places have the space (SJIS_FIRST). */
void CManager::kgdimset(short back)
{
	short i;
	unsigned short c;
	unsigned short lo;

	if (back) {
		kigouTop -= kigouMax;
		lo = kigouTop & 0xFF;
		if (lo < SJIS_LOW_HOLE + 1 && lo > (unsigned short)(SJIS_LOW_HOLE - 1 - kigouMax))
			kigouTop--;
	} else {
		kigouTop += kigouMax;
		lo = kigouTop & 0xFF;
		if (lo >= SJIS_LOW_HOLE && lo < (unsigned short)(kigouMax + SJIS_LOW_HOLE + 1))
			kigouTop++;
	}
	kigouTop = kgchk(kigouTop, back);
	kigouNum = kigouMax;
	if ((unsigned short)(kigouTop + kigouMax) > lastcode)
		kigouNum = lastcode - kigouTop + 1;
	kigou[0] = kigouTop;
	for (i = 1, c = kigouTop + 1; i < kigouMax; i++, c++) {
		if (i >= kigouNum)
			kigou[i] = SJIS_FIRST;
		else
			c = kigou[i] = kgchk(c, 0);
	}
	return;
}

/*
 * The symbol for the code `c` that a step has given, which can be in a hole: as many places after the hole as `c` was
 * in it, or before it. Before the first character comes the last page, after the last one the first.
 */
unsigned short CManager::kgchk(unsigned short c, short back)
{
	unsigned short fixed;
	unsigned short other;

	if (c < SJIS_FIRST) {
		c = lrcode;
	} else if (c > lastcode) {
		c = SJIS_FIRST;
	} else {
		fixed = HoseiCode(back, c);
		if (fixed != c) {
			/* Between two ranges: jump over the whole hole. */
			back ^= 1;
			other = HoseiCode(back, c);
			if (other != fixed) { /* redundant as written */
				c += fixed - other - 1;
				back ^= 1;
				if (back)
					c += 2;
			}
		}
	}
	/* The same in the second byte: after 0xFC comes 0x40 with the next first byte. */
	if (LOBYTE(c) < 10) { /* a page (kigouMax) on, at the most */
		c = (c & 0xFF00) | (unsigned char)(c + (SJIS_LOW_FIRST + 0x100 - SJIS_LOW_END));
	} else if (LOBYTE(c) < SJIS_LOW_FIRST) {
		c = ((c & 0xFF00) - 0x100) | (LOBYTE(c) + (SJIS_LOW_END - SJIS_LOW_FIRST));
	} else if (LOBYTE(c) == SJIS_LOW_HOLE) {
		if (back)
			c--;
		else
			c++;
	} else if (LOBYTE(c) >= SJIS_LOW_END) {
		c = ((c & 0xFF00) + 0x100) | (LOBYTE(c) - (SJIS_LOW_END - SJIS_LOW_FIRST));
	}
	return c;
}

/* The digits of a code: 4 hexadecimal ones, or 5 decimal ones for a kuten. */
void CManager::CodeNoDispGet_w(unsigned short c, unsigned short *dst)
{
	short i = 3;
	short base = 16;
	unsigned char digit;

	if (codeMode == CODEMODE_KUTEN) {
		i++;
		base = 10;
	}
	do {
		digit = c % base;
		c /= base;
		if (digit < 10)
			digit += '0';
		else
			digit += 'A' - 10;
		dst[i] = digit;
	} while (--i >= 0);
	return;
}

/* The beginning of the row that has `c`, or the last character before it. */
unsigned short CManager::HoseiCodeKutnPrv(unsigned short c)
{
	c = HoseiCodePrv(c);
	if ((c & 0xFF) >= ROW_EVEN)
		c = (c & 0xFF00) | ROW_EVEN;
	else
		c = (c & 0xFF00) | ROW_ODD;
	return c;
}
