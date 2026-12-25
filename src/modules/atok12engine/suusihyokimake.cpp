/*
 * CAnalysis: the written forms (hyoki) of a numeral (suusi): with digits, with Chinese characters, with commas, and
 * with the single characters that are a whole number.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "suusi.h"
#include "system.h"

/* width of Comma() */
#define COMMA_HAN 1
#define COMMA_ZEN 2

/* kind of SIzon2() */
#define ROMA_UPPER 1
#define ROMA_LOWER 2

#define UCS_ASCII 0x0000 /* where the characters of ASCII begin in UCS-2 */

/* Writes the character `no` of a string of UCS-2 that is made of bytes, the low one first. */
#define PUT_WCHAR(hyoki, no, c) \
	*((hyoki) + (no) * 2) = LOBYTE(c); \
	*((hyoki) + (no) * 2 + 1) = HIBYTE(c)

/*
 * Writes the number suuji in the form SUUSIFORM_* and returns the size of the written form, in bytes. The half-width
 * forms are full-width too if the user does not want half-width digits.
 */
short CAnalysis::SuusiHyokiMake(short form, short len, unsigned char *suuji)
{
	short hyokiLen = 0;

	m0string(findHinsi, sizeof(findHinsi));
	switch (form) {
	case SUUSIFORM_ZEN:
		hyokiLen = Yomi2Hyoki(suuji, len, (unsigned short *)engine->suusiHyoki, HYOKI_LEN_MAX, 1, 0);
		engine->suusiHyoki[hyokiLen * 2] = 0;
		break;
	case SUUSIFORM_HAN:
		if (engine->zenHanKoho & UNITY_DIGIT_HAN) {
			for (hyokiLen = 0; hyokiLen < len; hyokiLen++) {
				PUT_WCHAR(engine->suusiHyoki, hyokiLen, suuji[hyokiLen] + UCS_ASCII);
			}
			PUT_WCHAR(engine->suusiHyoki, hyokiLen, 0);
			zenHanUnityHyoki((unsigned short *)engine->suusiHyoki, &hyokiLen);
		} else {
			hyokiLen = Yomi2Hyoki(suuji, len, (unsigned short *)engine->suusiHyoki, HYOKI_LEN_MAX, 1, 0);
		}
		break;
	case SUUSIFORM_KANJI:
		hyokiLen = Cfig0(suuji, len, (unsigned short *)engine->suusiHyoki);
		break;
	case SUUSIFORM_KANJI_KETA:
		hyokiLen = Cfig(suuji, len, (unsigned short *)engine->suusiHyoki);
		break;
	case SUUSIFORM_KANJI_DAIJI:
		hyokiLen = Cfig1(suuji, len, (unsigned short *)engine->suusiHyoki);
		break;
	case SUUSIFORM_COMMA_ZEN:
		hyokiLen = Comma(suuji, len, (unsigned short *)engine->suusiHyoki, COMMA_ZEN);
		break;
	case SUUSIFORM_COMMA_HAN:
		if (engine->zenHanKoho & UNITY_DIGIT_HAN)
			hyokiLen = Comma(suuji, len, (unsigned short *)engine->suusiHyoki, COMMA_HAN);
		else
			hyokiLen = Comma(suuji, len, (unsigned short *)engine->suusiHyoki, COMMA_ZEN);
		break;
	case SUUSIFORM_MARU:
		hyokiLen = SIzon1(suuji, len, (unsigned short *)engine->suusiHyoki);
		break;
	case SUUSIFORM_ROMA_UPPER:
		hyokiLen = SIzon2(suuji, len, (unsigned short *)engine->suusiHyoki, ROMA_UPPER);
		break;
	case SUUSIFORM_ROMA_LOWER:
		hyokiLen = SIzon2(suuji, len, (unsigned short *)engine->suusiHyoki, ROMA_LOWER);
		break;
	}
	return hyokiLen * 2;
}

/*
 * With the characters of the powers of ten: 1234 is "sen ni hyaku san juu yon", six characters. The digit 1 is written
 * only as the last one of its group of four and, when the reading begins with "i" ("issen"), before the thousands.
 */
short CAnalysis::Cfig(unsigned char *suuji, short len, unsigned short *hyoki)
{
	unsigned char c;
	short keta;
	short keta4;
	short i;
	short num;

	for (i = 0, num = 0; i < len; i++) {
		c = suuji[i];
		keta = len - i - 1;
		keta4 = keta & 3;
		if (c != '0' && c != '1') {
			hyoki[num] = China(c);
			num++;
		} else if (c == '1') {
			if (keta4 == 0 || (keta4 == 3 && findYomi[0] == KANA_I)) {
				hyoki[num] = China('1');
				num++;
			}
		}
		if (keta4 == 0) {
			if (num) {
				if (hyoki[num] = Tanib(keta, hyoki[num - 1]))
					num++;
			}
		} else if (c != '0') {
			hyoki[num] = Tania(keta4);
			num++;
		}
	}
	hyoki[num] = 0;
	return num;
}

/* The same, with the characters that are not easy to change (daiji): the digit 1 is always written. */
short CAnalysis::Cfig1(unsigned char *suuji, short len, unsigned short *hyoki)
{
	unsigned char c;
	short keta;
	short keta4;
	short i;
	short num;

	for (i = 0, num = 0; i < len; i++) {
		c = suuji[i];
		keta = len - i - 1;
		keta4 = keta & 3;
		if (c != '0') {
			hyoki[num] = China1(c);
			num++;
		}
		if (keta4 == 0) {
			if (num) {
				if (hyoki[num] = Tanib(keta, hyoki[num - 1]))
					num++;
			}
		} else if (c != '0') {
			hyoki[num] = Tania1(keta4);
			num++;
		}
	}
	hyoki[num] = 0;
	return num;
}

/* One character for each digit: 1234 is "ichi ni san yon". */
short CAnalysis::Cfig0(unsigned char *suuji, short len, unsigned short *hyoki)
{
	short i;

	for (i = 0; i < len; i++)
		hyoki[i] = China(suuji[i]);
	hyoki[i] = 0;
	return i;
}

/* With a comma every three digits: 1,234. */
short CAnalysis::Comma(unsigned char *suuji, short len, unsigned short *hyoki, short width)
{
	register short pos;
	register short src;
	short num;
	short i;
	unsigned char buf[64];
	short hyokiLen;
	unsigned char hanHyoki[HYOKI_LEN_MAX * 2];

	if (len > 3) {
		num = len % 3;
		for (pos = 0; pos < num; pos++)
			buf[pos] = suuji[pos];
		num = len / 3;
		src = pos;
		while (num > 0) {
			if (pos)
				buf[pos++] = ',';
			for (i = 0; i < 3; i++)
				buf[pos++] = suuji[src++];
			num--;
		}
		buf[pos] = 0;
		if (width == COMMA_ZEN) {
			hyokiLen = Yomi2Hyoki(buf, pos, hyoki, HYOKI_LEN_MAX, 1, 0);
		} else {
			for (hyokiLen = 0; hyokiLen < pos; hyokiLen++) {
				PUT_WCHAR(hanHyoki, hyokiLen, buf[hyokiLen] + UCS_ASCII);
			}
			PUT_WCHAR(hanHyoki, hyokiLen, 0);
			mstrcpy_w(hyoki, (unsigned short *)hanHyoki);
			zenHanUnityHyoki(hyoki, &hyokiLen);
		}
	} else if (width == COMMA_ZEN) {
		hyokiLen = Yomi2Hyoki(suuji, len, hyoki, HYOKI_LEN_MAX, 1, 0);
	} else {
		for (hyokiLen = 0; hyokiLen < len; hyokiLen++) {
			PUT_WCHAR(hanHyoki, hyokiLen, suuji[hyokiLen] + UCS_ASCII);
		}
		PUT_WCHAR(hanHyoki, hyokiLen, 0);
		mstrcpy_w(hyoki, (unsigned short *)hanHyoki);
		zenHanUnityHyoki(hyoki, &hyokiLen);
	}
	return hyokiLen;
}

/* The kanji of a digit. */
unsigned short CAnalysis::China(unsigned char c)
{
	return SusiKansuji1[c - '0'];
}

/* The character of a digit in the contracts (daiji): only 1, 2 and 3 have another one. */
unsigned short CAnalysis::China1(unsigned char c)
{
	if (c >= '1' && c <= '3')
		return SusiKansuji2[c - '1'];
	else
		return China(c);
}

/* The character of ten, a hundred or a thousand: keta is 1, 2 or 3. */
unsigned short CAnalysis::Tania(short keta)
{
	return SusiTaniAt[keta - 1];
}

unsigned short CAnalysis::Tania1(short keta)
{
	return SusiTaniA1t[keta - 1];
}

/*
 * The character of a group of four digits (10^4, 10^8, 10^12); prev is the last one that was written. Returns 0 for the
 * last group, that has none, and for one with only zeros, if prev is that of the group before.
 */
unsigned short CAnalysis::Tanib(short keta, unsigned short prev)
{
	if (keta != 0 && prev != SusiTaniBt[1] && prev != SusiTaniBt[2])
		return SusiTaniBt[(short)(keta / 4) - 1];
	else
		return 0;
}

/* In a circle, if there is such a character: from 1 to 20. They are not the same on all the machines (kisyu-izon). */
short CAnalysis::SIzon1(unsigned char *suuji, short len, unsigned short *hyoki)
{
	short hyokiLen;

	if (suuji[0] == '0' || len >= 3 || (len == 2 && suuji[0] >= '3')
	    || (len == 2 && suuji[0] == '2' && suuji[1] != '0') || findHinsiMask[NUM_06] & HINSI6_ALONE) {
		hyokiLen = Yomi2Hyoki(suuji, len, (unsigned short *)engine->suusiHyoki, HYOKI_LEN_MAX, 1, 0);
	} else if (len == 1 && suuji[0] != '0') { /* the second test is redundant as written; the same below */
		copynum_w(1, &SusiIzon1[suuji[0] - '1'], hyoki);
		hyokiLen = 1;
		hyoki[hyokiLen] = 0;
		findHinsi[NUM_04] |= HINSI4_NOT_JIS;
		findHinsi[NUM_06] |= HINSI6_ALONE;
	} else if (len == 2) {
		/* The test of the first digit is redundant as written. */
		if (suuji[1] == '0' && (suuji[0] == '1' || suuji[0] == '2')) {
			copynum_w(1, &SusiIzon1[(suuji[0] - '0') * 10 - 1], hyoki);
			findHinsi[NUM_04] |= HINSI4_NOT_JIS;
			findHinsi[NUM_06] |= HINSI6_ALONE;
		} else {
			copynum_w(1, &SusiIzon1[suuji[1] - '0' + 10 - 1], hyoki);
			findHinsi[NUM_04] |= HINSI4_NOT_JIS;
			findHinsi[NUM_06] |= HINSI6_ALONE;
		}
		hyokiLen = 1;
		hyoki[hyokiLen] = 0;
	} else {
		; /* there are no other lengths */
	}
	return hyokiLen;
}

/* A Roman numeral, from 1 to 10. */
short CAnalysis::SIzon2(unsigned char *suuji, short len, unsigned short *hyoki, short kind)
{
	short hyokiLen;

	if (suuji[0] == '0' || len >= 3 || (len == 2 && suuji[0] >= '2')
	    || (len == 2 && suuji[0] == '1' && suuji[1] != '0') || findHinsiMask[NUM_06] & HINSI6_ALONE) {
		hyokiLen = Yomi2Hyoki(suuji, len, (unsigned short *)engine->suusiHyoki, HYOKI_LEN_MAX, 1, 0);
	} else if (len == 1 && suuji[0] != '0') {
		if (kind == ROMA_UPPER)
			copynum_w(1, &SusiIzon2[suuji[0] - '1'], hyoki);
		else
			copynum_w(1, &SusiIzon3[suuji[0] - '1'], hyoki);
		hyokiLen = 1;
		hyoki[hyokiLen] = 0;
		findHinsi[NUM_04] |= HINSI4_NOT_JIS;
		findHinsi[NUM_06] |= HINSI6_ALONE;
	} else if (len == 2) {
		if (suuji[1] == '0' && suuji[0] == '1') { /* redundant as written */
			if (kind == ROMA_UPPER)
				copynum_w(1, &SusiIzon2[(suuji[0] - '0') * 10 - 1], hyoki);
			else
				copynum_w(1, &SusiIzon3[(suuji[0] - '0') * 10 - 1], hyoki);
		}
		hyokiLen = 1;
		hyoki[hyokiLen] = 0;
		findHinsi[NUM_04] |= HINSI4_NOT_JIS;
		findHinsi[NUM_06] |= HINSI6_ALONE;
	} else {
		; /* there are no other lengths */
	}
	return hyokiLen;
}
