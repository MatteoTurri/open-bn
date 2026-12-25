/*
 * Shift JIS to UCS-2.
 */

#include "codeconv.h"

/* The first byte of a character of two bytes is in one of these ranges. */
#define SJIS_FIRST1 0x81
#define SJIS_LAST1 0x9F
#define SJIS_FIRST2 0xE0
#define SJIS_LAST2 0xFC

/* The second byte; 0x7F is not used. */
#define SJIS_TRAIL_FIRST 0x40
#define SJIS_TRAIL_LAST 0xFC
#define SJIS_TRAIL_COUNT (SJIS_TRAIL_LAST - SJIS_TRAIL_FIRST + 1)

static unsigned short kana_to_ucs[KANA_COUNT] = {
#include "../../../assets/modules/atokcodeconv/sjis_kana_to_ucs.inc"
};

/* The characters of two bytes, by the range of the first one; 0 where there is no character. */
static unsigned short sjis_81_to_ucs[SJIS_LAST1 - SJIS_FIRST1 + 1][SJIS_TRAIL_COUNT] = {
#include "../../../assets/modules/atokcodeconv/sjis_81_to_ucs.inc"
};

static unsigned short sjis_e0_to_ucs[SJIS_LAST2 - SJIS_FIRST2 + 1][SJIS_TRAIL_COUNT] = {
#include "../../../assets/modules/atokcodeconv/sjis_e0_to_ucs.inc"
};

/* Whether c is the first byte of a character of two bytes; never called. */
int isKanji1(unsigned char c)
{
	if (c >= SJIS_FIRST1 && c <= SJIS_LAST1)
		return 1;
	if (c >= SJIS_FIRST2 && c <= SJIS_LAST2)
		return 1;
	return 0;
}

/* Whether c is the second byte of a character of two bytes. */
int isKanji2(unsigned char c)
{
	if (c >= SJIS_TRAIL_FIRST && c <= SJIS_TRAIL_LAST && c != 0x7F)
		return 1;
	return 0;
}

/* The length of the character that starts with c1 and c2, 0 if it is not valid. */
int getRightCodeLen(unsigned char c1, unsigned char c2)
{
	if (c1 <= ASCII_LAST)
		return 1;
	else if (c1 >= KANA_FIRST && c1 <= KANA_LAST)
		return 1;
	else if (c1 >= SJIS_FIRST1 && c1 <= SJIS_LAST1 && isKanji2(c2))
		return 2;
	else if (c1 >= SJIS_FIRST2 && c1 <= SJIS_LAST2 && isKanji2(c2))
		return 2;
	return 0;
}

/* Converts a character, or gives def; c1 is 0 for a character of one byte. */
unsigned short code_sjis2ucs(unsigned char c1, unsigned char c2, unsigned short def)
{
	unsigned short ucs;

	if (c1 == 0 && c2 <= ASCII_LAST) {
		return c2;
	} else if (c1 == 0 && c2 >= KANA_FIRST && c2 <= KANA_LAST) {
		ucs = kana_to_ucs[c2 - KANA_FIRST];
		if (ucs == 0)
			ucs = def;
	} else if (c1 >= SJIS_FIRST1 && c1 <= SJIS_LAST1 && isKanji2(c2)) {
		ucs = sjis_81_to_ucs[c1 - SJIS_FIRST1][c2 - SJIS_TRAIL_FIRST];
		if (ucs == 0)
			ucs = def;
	} else if (c1 >= SJIS_FIRST2 && c1 <= SJIS_LAST2 && isKanji2(c2)) {
		ucs = sjis_e0_to_ucs[c1 - SJIS_FIRST2][c2 - SJIS_TRAIL_FIRST];
		if (ucs == 0)
			ucs = def;
	} else {
		ucs = def;
	}
	return ucs;
}

int sjis2ucs(unsigned char *src, int src_len, unsigned short *dst, int dst_size, unsigned short def)
{
	int i = 0;
	int n = 0;
	int len;

	if (src == NULL)
		return 0;
	if (src_len <= 0) {
		src_len = 0;
		while (src[src_len] != 0)
			src_len++;
		src_len++;
	}
	if (dst == NULL) {
		while (i < src_len) {
			len = getRightCodeLen(src[i], src[i + 1]);
			if (len == 0)
				i++;
			else
				i += len;
			n++;
		}
	} else {
		while (i < src_len) {
			len = getRightCodeLen(src[i], src[i + 1]);
			if (n + 1 > dst_size && dst_size > 0)
				break;
			if (len == 0) {
				dst[n] = def;
				i++;
			} else if (len == 1) {
				dst[n] = code_sjis2ucs(0, src[i], def);
				i++;
			} else {
				dst[n] = code_sjis2ucs(src[i], src[i + 1], def);
				i += 2;
			}
			if (dst[n] == 0)
				break;
			n++;
		}
	}
	return n;
}
