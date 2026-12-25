/*
 * The codes of Shift JIS that a character can have.
 */

#include "consthin.h"
#include "coderange.h"

unsigned short ATOKCodeRangeIndexMin = 1;
unsigned short ATOKCodeRangeIndexMax = 5;
CODERANGE ATOKCodeRangeTable[CODERANGE_KOSU] = {
	{ 0x0000, 0x0000 }, /* the mark before the first one */
	{ 0x8140, 0x9FFC }, /* the characters of JIS, in two parts */
	{ 0xE040, 0xEFFC },
	{ 0xF040, 0xF9FC }, /* those of the user (gaiji) */
	{ 0xFA40, 0xFCFC }, /* the extended ones (IBM) */
	{ 0xFFFE, 0xFFFE }, /* not used, like the next three */
	{ 0xFFFE, 0xFFFE },
	{ 0xFFFE, 0xFFFE },
	{ 0xFFFE, 0xFFFE },
	{ 0xFFFF, 0xFFFF }, /* the mark after the last one */
};
unsigned char ATOKCodeRangeVal[CODERANGE_KOSU] = { 0, 1, 1, 1, 1, 0, 0, 0, 0, 0 };

unsigned short gaimin = 0xF040;
unsigned short gaimax = 0xF9FC;
unsigned short lastcode = 0xFCFC;
unsigned short lrcode = 0xFCF9;
unsigned short rmsuji = 0x8754;
unsigned short mrsuji = 0x8740;
