/*
 * CManager: the codes of the characters: JIS, Shift JIS and kuten (the row, ku, * 100 + the cell, ten), and how to
 * correct one that no character has (Yuko = valid, Hosei = correction).
 */

#include "consthin.h"
#include "cmanager.h"
#include "coderange.h"
#include "system.h"

#define KU_MAX 120 /* the row of the last characters of Shift JIS, 0xFC9F and after */
#define TEN_MAX 94
#define KUTEN_MAX 20000

/* The character 1-1 in a code of row and cell with 8 bits each. */
#define KUTEN_FIRST 0x0101

#define JIS_OFFSET 0x20 /* what each byte of a code of JIS has more than the row and the cell */
#define JIS_OFFSETS 0x2020 /* the same, for both bytes */

/* From Shift JIS to JIS. A first byte has two rows of 94 cells: the second row begins at 0x9F. */
unsigned short CManager::mconve(unsigned short c)
{
	unsigned char hi = c >> 8;
	unsigned char lo = c;
	unsigned char base;

	base = hi >= 0xA0 ? 0xB1 : 0x71;
	hi = hi - base;
	hi <<= 1;
	hi++;
	if (lo >= 0x80)
		lo--;
	if (lo >= 0x9E) {
		lo -= 0x7D;
		hi++;
	} else {
		lo -= 0x1F;
	}
	return hi * 0x100 + lo;
}

/* From JIS to Shift JIS. */
unsigned short CManager::jissft(unsigned short c)
{
	unsigned short hi = c >> 8;
	unsigned short lo = c & 0xFF;

	if ((hi & 1) == 0)
		lo += 0x7D;
	else
		lo += 0x1F;
	if (lo >= 0x7F)
		lo++;
	hi = ((hi - 0x21) >> 1) + 0x81;
	if (hi >= 0xA0)
		hi += 0x40;
	return (hi << 8) + lo;
}

unsigned short CManager::sftkuten(unsigned short c)
{
	return j2kuten(mconve(c));
}

unsigned short CManager::kutensft(unsigned short kuten)
{
	return jissft(kuten2j(kuten));
}

unsigned short CManager::j2kuten(unsigned short c)
{
	return ((c >> 8) - JIS_OFFSET) * 100 + (c & 0xFF) - JIS_OFFSET;
}

unsigned short CManager::kuten2j(unsigned short kuten)
{
	return ((kuten / 100 + JIS_OFFSET) << 8) + JIS_OFFSET + kuten % 100;
}

/* Returns 0 if `lo` can be the second byte of a character in Shift JIS. */
short CManager::SftJisLowChk(unsigned char lo)
{
	if (lo == SJIS_LOW_HOLE)
		return -1;
	if (lo < SJIS_LOW_FIRST)
		return -1;
	if (lo >= SJIS_LOW_END)
		return -1;
	return 0;
}

/* The character `no` places after `c`, if this is not beyond the end of the row. Nothing calls it. */
unsigned short CManager::GetCodeSftNo(unsigned short c, short no)
{
	return kutensft(sftkuten(c) + no / TEN_MAX * 100 + no % TEN_MAX);
}

/* The place of a character, from the first one. Nothing calls it. */
unsigned short CManager::GetNoSftJis(unsigned short c)
{
	unsigned short kuten = sftkuten(c) - 101;

	return kuten / 100 * TEN_MAX + kuten % 100;
}

/* Returns 0 if the code is valid; the same for the next three. */
short CManager::checkKuten(unsigned short kuten)
{
	if (kuten > KUTEN_MAX)
		return 1;
	return checkKtn(kuten / 100 * 0x100 + kuten % 100);
}

/* fixed: `c`, or the first code after it that is in a range with characters. */
short CManager::checkSft(unsigned short c, unsigned short *fixed)
{
	if ((*fixed = HoseiCodeNext(c)) != c)
		return 1;
	return SftJisLowChk(c);
}

short CManager::checkJis(unsigned short c)
{
	if (c < 0x2121) /* the character 1-1 */
		return 1;
	return checkKtn(c - JIS_OFFSETS);
}

/* `c`: row and cell, 8 bits each. */
short CManager::checkKtn(unsigned short c)
{
	unsigned char ku = c >> 8;

	if (ku == 0)
		return -1;
	if (ku > KU_MAX)
		return -1;
	if (LOBYTE(c) == 0)
		return -1;
	if (LOBYTE(c) > TEN_MAX)
		return -1;
	return 0;
}

/* The character, in Shift JIS, of a code of the kind `mode` (CODEMODE_*), or the valid one after it. */
unsigned short CManager::YukoCode(short mode, unsigned short c)
{
	switch (mode) {
	case CODEMODE_KUTEN:
		return YukoKuten(c);
	case CODEMODE_SJIS:
		return YukoSft(c);
	case CODEMODE_JIS:
		return YukoJis(c);
	}
	return 0xFFFF;
}

unsigned short CManager::YukoKuten(unsigned short kuten)
{
	if (kuten > KUTEN_MAX)
		kuten = 0;
	return YukoKuten20(kuten / 100 * 0x100 + kuten % 100);
}

/* `c`: row and cell, 8 bits each. */
unsigned short CManager::YukoKuten20(unsigned short c)
{
	unsigned short valid = YukoKutnCode(c);

	return YukoSft(kutensft(HIBYTE(valid) * 100 + (valid & 0xFF)));
}

unsigned short CManager::YukoSft(unsigned short c)
{
	unsigned short valid = HoseiCodeNext(c);

	if (LOBYTE(valid) < SJIS_LOW_FIRST)
		return (valid & 0xFF00) + SJIS_LOW_FIRST;
	if (LOBYTE(valid) == SJIS_LOW_HOLE)
		return (valid & 0xFF00) + SJIS_LOW_HOLE + 1;
	if (LOBYTE(valid) < SJIS_LOW_END)
		return valid;
	return (valid & 0xFF00) + 0x100 + SJIS_LOW_FIRST; /* with the next first byte */
}

unsigned short CManager::YukoJis(unsigned short c)
{
	if (LOBYTE(c) < JIS_OFFSET)
		c = (c & 0xFF00) + JIS_OFFSET;
	if (c < JIS_OFFSET << 8)
		c = LOBYTE(c) + (JIS_OFFSET << 8);
	return YukoKuten20(c - JIS_OFFSETS);
}

unsigned short CManager::YukoKutnCode(unsigned short c)
{
	if (LOBYTE(c) == 0)
		c = (c & 0xFF00) + 1;
	else if (LOBYTE(c) > TEN_MAX)
		c = (c & 0xFF00) + 0x101;
	if (HIBYTE(c) > KU_MAX)
		return KUTEN_FIRST;
	if (HIBYTE(c) == 0)
		return KUTEN_FIRST;
	return c;
}

unsigned short CManager::HoseiCode(short back, unsigned short c)
{
	if (back)
		return HoseiCodePrv(c);
	else
		return HoseiCodeNext(c);
}

/* `c`, or the first code after it that is in a range with characters; after the last range, the first one again. */
unsigned short CManager::HoseiCodeNext(unsigned short c)
{
	CODERANGE *range = &ATOKCodeRangeTable[ATOKCodeRangeIndexMin];
	unsigned char *valid = &ATOKCodeRangeVal[ATOKCodeRangeIndexMin];

	while (1) {
		if (range->last == 0xFFFF) {
			c = 0;
			range = &ATOKCodeRangeTable[ATOKCodeRangeIndexMin];
			valid = &ATOKCodeRangeVal[ATOKCodeRangeIndexMin];
		}
		if (*valid && c <= range->last)
			break;
		range++;
		valid++;
	}
	if (c >= range->first)
		return c;
	return range->first;
}

/* `c`, or the last code before it that is in a range with characters; before the first range, the last one again. */
unsigned short CManager::HoseiCodePrv(unsigned short c)
{
	CODERANGE *range = &ATOKCodeRangeTable[ATOKCodeRangeIndexMax];
	unsigned char *valid = &ATOKCodeRangeVal[ATOKCodeRangeIndexMax];

	while (1) {
		if (range->first == 0) {
			c = 0xFFFF;
			range = &ATOKCodeRangeTable[ATOKCodeRangeIndexMax];
			valid = &ATOKCodeRangeVal[ATOKCodeRangeIndexMax];
		}
		if (*valid && c >= range->first)
			break;
		range--;
		valid--;
	}
	if (c <= range->last)
		return c;
	return range->last;
}
