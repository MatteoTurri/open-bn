/*
 * CConvertEngine: writes a reading as the text that the user sees, changes the width of the characters and the case of
 * the letters, and turns the codes of JIS X 0208 into half-width characters.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "global.h"
#include "kana.h"
#include "mstrlen.h"
#include <string.h>

/* All the symbols that have both forms; the last ones are those from KANA_KUTEN to KANA_NAKATEN. */
static const unsigned char allSymbols[] = " !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~\xA1\xA2\xA3\xA4\xA5";

/* What ZenOrHanUnityReadAttr() makes of a character. */
#define UNITY_TO_HAN 1
#define UNITY_TO_ZEN 2

CConvertEngine::CConvertEngine(CManager *manager)
{
	memset(this, 0, sizeof(*this));
	this->manager = manager;
}

CConvertEngine::~CConvertEngine()
{}

/*
 * With a `mode` that is not 0, all is hiragana but what is YOMI_FIXED. romaji and pos: the letters that were typed,
 * from the first one of this reading, and where those of each character begin; they are only for YOMI_ALPHA.
 */
short CConvertEngine::InhyMake_w(short mode, short len, unsigned char *yomi, unsigned char *attr, unsigned char *state,
    unsigned char *romaji, short *pos, unsigned short *dst)
{
	unsigned char a;
	unsigned char *src;
	short out;
	short i;
	short n;
	short m;
	short hira;
	unsigned char unityAttr[READING_MAX];

	out = 0;
	i = 0;
	if (unityOn && unityReading && mode == 0) {
		if (len > READING_MAX)
			len = READING_MAX;
		if (ZenOrHanUnityReadAttr(len, yomi, attr, state, romaji, pos, unityAttr, 1))
			attr = unityAttr;
	}
	while (i < len) {
		/* The characters that have the same attributes. */
		a = attr[i];
		n = 0;
		for (;;) {
			n++;
			if (i + n >= len)
				break;
			if (a != attr[i + n])
				break;
		}

		a &= YOMI_MASK;
		if (mode != 0 && !(a & YOMI_FIXED))
			a = YOMI_HIRAGANA;
		if ((a & YOMI_ALPHA) && !(a & YOMI_FIXED)) {
			src = romaji + (pos[i] - pos[0]);
			m = n;
			n = pos[i + n] - pos[i];
			i += m;
		} else {
			src = yomi + i;
			i += n;
		}
		if (a & YOMI_HAN) {
			HanCvts_w(src, n, &dst[out]);
			out += n;
		} else {
			if (!(a & (YOMI_KATAKANA | YOMI_ALPHA)))
				hira = 1;
			else
				hira = 0;
			out += hkcvt_w(hira, src, n, dst + out);
		}
	}
	return out;
}

void CConvertEngine::inhyget_w(short start, short len, unsigned short *dst, short *outLen)
{
	*outLen = InhyMake_w(inhyMode, len, &yomi[start], yomiAttr + start, yomiState + start,
	    romaji + romajiPos[start], romajiPos + start, dst);
}

short CConvertEngine::HanCvts_w(unsigned char *src, short len, unsigned short *dst)
{
	unsigned char *p = src;
	unsigned short *q = dst;
	unsigned short c;
	short i;

	for (i = 0; i < len; i++) {
		c = HANCVT_w(*p++);
		*q++ = c;
	}
	*q = 0;
	return len;
}

short CConvertEngine::hkcvt_w(short hira, const unsigned char *src, unsigned short len, unsigned short *dst)
{
	return SingleByteToWideCharWithCpatchRule((const char *)src, len, dst, hira, charRule);
}

/*
 * flags: YOMI_HIRAGANA or YOMI_KATAKANA (full-width), or YOMI_ALPHA (half-width); with CAPITAL_FLAG() the case of the
 * letters changes too.
 */
short CConvertEngine::ReadToStringW(unsigned long flags, const unsigned char *yomi, short len, unsigned short *dst)
{
	unsigned long attr = flags & 0xFF;
	unsigned long capital = flags & 0xFF00;
	short n;

	if (attr == YOMI_ALPHA) {
		n = HanCvts_w((unsigned char *)yomi, len, dst);
	} else {
		attr &= YOMI_HIRAGANA;
		n = hkcvt_w(attr, yomi, len, dst);
	}
	if (capital) {
		capital = (capital >> 8) & 3;
		capital--;
		UCSCapitalCvtString(capital, dst, n, dst);
	}
	return n;
}

/*
 * Copies to dst the attributes of a reading, changed as unityFlags and the lists of symbols say. Returns how many
 * were changed. With bit 0 of `mode`, also those of the characters that are YOMI_FIXED.
 */
short CConvertEngine::ZenOrHanUnityReadAttr(short len, unsigned char *yomi, unsigned char *attr, unsigned char *state,
    unsigned char *romaji, short *pos, unsigned char *dst, unsigned short mode)
{
	unsigned char kind, c, a;
	short unity;
	int j;
	short count = 0;
	short r = 0;
	int i;

	if (romaji && pos[0] == -1)
		romaji = 0;
	for (i = 0; i < len; i++) {
		unity = 0;
		c = yomi[i];
		a = attr[i];
		dst[i] = a;
		if ((a & YOMI_FIXED) && !(mode & 1))
			continue;
		if (state && (state[i] & YOMISTATE_LOCKED))
			continue;
		if ((a & YOMI_ALPHA) && !(a & YOMI_FIXED) && !(a & YOMI_DIRECT) && romaji) {
			if (pos[i] != -1)
				r = pos[i] - pos[0];
			c = romaji[r];
		}

		kind = GetYomiCharKindA(c);
		if (kind & KIND_KATAKANA) {
			if (a & YOMI_HIRAGANA)
				continue;
			if (a & YOMI_HAN) {
				if (unityFlags & UNITY_KANA_ZEN)
					unity = UNITY_TO_ZEN;
			} else {
				if (unityFlags & UNITY_KANA_HAN)
					unity = UNITY_TO_HAN;
			}
		} else if (kind & KIND_ALPHA) {
			if (a & YOMI_HAN) {
				if (unityFlags & UNITY_ALPHA_ZEN)
					unity = UNITY_TO_ZEN;
			} else {
				if (unityFlags & UNITY_ALPHA_HAN)
					unity = UNITY_TO_HAN;
			}
		} else if (kind & KIND_DIGIT) {
			if (a & YOMI_HAN) {
				if (unityFlags & UNITY_DIGIT_ZEN)
					unity = UNITY_TO_ZEN;
			} else {
				if (unityFlags & UNITY_DIGIT_HAN)
					unity = UNITY_TO_HAN;
			}
		} else if (kind & KIND_SYMBOL) {
			if (a & YOMI_HAN) {
				for (j = 0; j < UNITY_SYMBOL_MAX; j++) {
					if (zenSymbols[j] == 0)
						break;
					if (zenSymbols[j] == c) {
						unity = UNITY_TO_ZEN;
						break;
					}
				}
			} else {
				for (j = 0; j < UNITY_SYMBOL_MAX; j++) {
					if (hanSymbols[j] == 0)
						break;
					if (hanSymbols[j] == c) {
						unity = UNITY_TO_HAN;
						break;
					}
				}
			}
		}
		if (unity == 0)
			continue;

		count++;
		if (unity == UNITY_TO_ZEN) {
			dst[i] &= ~YOMI_HAN;
		} else if (a & YOMI_HIRAGANA) {
			dst[i] &= ~YOMI_HIRAGANA;
			dst[i] |= YOMI_KATAKANA | YOMI_HAN;
		} else {
			dst[i] |= YOMI_HAN;
		}
	}
	return count;
}

/* Returns KIND_* (KIND_RARE_KATAKANA alone from KANA_WI on), or 0 if `c` is not a character. */
short CConvertEngine::GetYomiCharKindA(unsigned char c)
{
	short kind;

	if (c < ' ')
		kind = 0;
	else if (c < '0')
		kind = KIND_SYMBOL;
	else if (c <= '9')
		kind = KIND_DIGIT;
	else if (c < 'A')
		kind = KIND_SYMBOL;
	else if (c <= 'Z')
		kind = KIND_ALPHA | KIND_UPPER;
	else if (c < 'a')
		kind = KIND_SYMBOL;
	else if (c <= 'z')
		kind = KIND_ALPHA;
	else if (c <= '~')
		kind = KIND_SYMBOL;
	else if (c < KANA_KUTEN)
		kind = 0;
	else if (c < KANA_WO)
		kind = KIND_SYMBOL | KIND_KANA_SYMBOL;
	else if (c < KANA_WI)
		kind = KIND_KATAKANA;
	else if (c <= KANA_SMALL_WA)
		kind = KIND_RARE_KATAKANA;
	else
		kind = 0;
	return kind;
}

int CConvertEngine::UCSZenOrHanUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen,
    short max)
{
	return UCSZorHUnityString(src, len, dst, dstLen, max, charRule, unityFlags, hanSymbols, zenSymbols);
}

/* Makes everything full-width. */
int CConvertEngine::UCSZenUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max)
{
	unsigned char none[2];

	none[0] = none[1] = 0;
	return UCSZorHUnityString(src, len, dst, dstLen, max, charRule,
	    UNITY_KANA_ZEN | UNITY_ALPHA_ZEN | UNITY_DIGIT_ZEN, none, allSymbols);
}

/* Makes everything half-width. */
int CConvertEngine::UCSHanUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max)
{
	unsigned char none[2];

	none[0] = none[1] = 0;
	return UCSZorHUnityString(src, len, dst, dstLen, max, charRule,
	    UNITY_KANA_HAN | UNITY_ALPHA_HAN | UNITY_DIGIT_HAN, allSymbols, none);
}

unsigned long CConvertEngine::GetUCSStringAttribute(int mode, const unsigned short *str, short len,
    unsigned short *attr)
{
	return GetUCSStringAttrForConvert(mode, str, len, attr, charRule);
}

/* `mode`: CAPITAL_*. Whether a letter was changed. */
int CConvertEngine::UCSCapitalCvtString(int mode, unsigned short *src, short len, unsigned short *dst)
{
	unsigned long code;
	unsigned short kind;
	unsigned short ascii;
	unsigned char c;
	int newWord;
	int changed = 0;
	int i;

	for (i = 0; i < len; i++) {
		dst[i] = src[i];
		code = UCSToAscii(src[i], charRule);
		kind = code >> 16;
		if (!kind)
			continue;
		ascii = code;
		c = ascii;
		newWord = 0;
		if ((mode == CAPITAL_SWAP || i > 0)
		    && (kind & (KIND_ALPHA | KIND_UPPER)) == (KIND_ALPHA | KIND_UPPER)) {
			dst[i] = src[i] + SMALL_LETTER;
			changed = 1;
			continue;
		}
		if (mode == CAPITAL_WORDS && ((kind & KIND_SYMBOL) || c == KANA_CHOON)) {
			code = UCSToAscii(src[i + 1], charRule); /* NOTE: bug: also after the last one */
			kind = code >> 16;
			if (kind & KIND_ALPHA) {
				i++;
				dst[i] = src[i];
				newWord = 1;
				ascii = code;
				c = ascii;
			} else {
				continue;
			}
		}
		if (mode != CAPITAL_SWAP && i != 0 && !newWord)
			continue;
		if ((kind & (KIND_ALPHA | KIND_UPPER)) == KIND_ALPHA) {
			dst[i] = src[i] - SMALL_LETTER;
			changed = 1;
		}
	}
	return changed;
}

short CConvertEngine::sconve(short c)
{
	short i;
	short row;
	unsigned char *p;

	if (charRule & RULE_TILDE) {
		if (c == 0x2141) /* the wave dash */
			return ' ' << 8 | '~';
		else if (c == 0x2131) /* the overline */
			return -1;
	}
	if (charRule & RULE_BACKQUOTE) {
		if (c == 0x212E) /* the grave accent */
			return -1;
		else if (c == 0x2146) /* the left quote */
			return ' ' << 8 | '`';
	}
	if (charRule & RULE_ASTERISK) {
		if (c == 0x2176) /* the asterisk */
			return -1;
		else if (c == 0x2228) /* the reference mark */
			return ' ' << 8 | '*';
	}

	for (i = 1; toktbl2[i]; i += 2) {
		if (toktbl2[i] == c)
			return toktbl2[i - 1];
	}

	/* The rows of the katakana, of the hiragana and of the signs. */
	row = c / 0x100;
	if (row == 0x25 || row == 0x24)
		p = bkfk21 + BKFK_KANA;
	else if (row == 0x21)
		p = bkfk21;
	else
		return sc7(c);
	while (1) {
		if (*p == BKFK_END) /* NOTE: bug: the search of a kana has no such end */
			return sc7(c);
		if (*p++ && *p == (unsigned char)c) {
			p--;
			break;
		}
		p++;
	}

	/* The mark is that of the table where `p` is. */
	i = 0;
	do {
		if (p < adrs[i].table)
			break;
		i++;
	} while (i < ADRS_MAX);
	if (i)
		i--;
	return adrs[i].mark * 0x100 | *p;

	return -1; /* redundant as written */
}

/* As sconve(), for the digits and the letters (row 0x23). */
short CConvertEngine::sc7(short c)
{
	unsigned char ascii = c;

	if ((c & 0xFF00) != 0x2300)
		return -1;
	if (ascii < '0')
		return -1;
	if (ascii <= '9')
		return ' ' << 8 | ascii;
	if (ascii < 'A')
		return -1;
	if (ascii <= 'Z')
		return ' ' << 8 | ascii;
	if (ascii < 'a')
		return -1;
	if (ascii <= 'z')
		return ' ' << 8 | ascii;
	return -1;
}
