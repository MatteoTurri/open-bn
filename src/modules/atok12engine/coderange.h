/*
 * The codes of Shift JIS that a character can have.
 */

#ifndef ATOK12ENGINE_CODERANGE_H
#define ATOK12ENGINE_CODERANGE_H

#define CODERANGE_KOSU 10

struct CODERANGE {
	unsigned short first;
	unsigned short last;
};

extern unsigned short ATOKCodeRangeIndexMin; /* the first range that has characters */
extern unsigned short ATOKCodeRangeIndexMax; /* the one after the last range that has them */
extern CODERANGE ATOKCodeRangeTable[CODERANGE_KOSU];
extern unsigned char ATOKCodeRangeVal[CODERANGE_KOSU]; /* 1 = there are characters */

extern unsigned short gaimin; /* the characters of the user (gaiji) */
extern unsigned short gaimax; /* not used */
extern unsigned short lastcode; /* the last character */
extern unsigned short lrcode;   /* the last one but 3: the page of symbols before the first one begins there */
extern unsigned short rmsuji;   /* the Roman numeral I */
extern unsigned short mrsuji;   /* the digit 1 in a circle */

/* The first character: the space. */
#define SJIS_FIRST 0x8140

/* The second byte of a character: from 0x40 to 0xFC, but not 0x7F. */
#define SJIS_LOW_FIRST 0x40
#define SJIS_LOW_HOLE 0x7F
#define SJIS_LOW_END 0xFD

#endif
