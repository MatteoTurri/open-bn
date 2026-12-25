/*
 * What a character is (kana, letter, digit, sign) and its other forms: the 8-bit one of the readings, the half-width
 * and the full-width ones of UCS-2, and how the strings are given one width.
 */

#include "issonant.h"
#include "atfindresource.h"
#include "kanatohan.h"

/* What the kana from KANA_WI to KANA_SMALL_WA become in half width. */
unsigned char HhcvtTbl[5] = { KANA_I, KANA_E, KANA_KA, KANA_KE, KANA_WA };

/* From UCS_HAN_KUTEN to UCS_HAN_HANDAKUTEN: the full-width signs and the hiragana. */
static unsigned short hanToZen[63] = {
	0x3002,
	0x300C,
	0x300D,
	0x3001,
	0x30FB,
	0x3092,
	0x3041,
	0x3043,
	0x3045,
	0x3047,
	0x3049,
	0x3083,
	0x3085,
	0x3087,
	0x3063,
	0x30FC,
	0x3042,
	0x3044,
	0x3046,
	0x3048,
	0x304A,
	0x304B,
	0x304D,
	0x304F,
	0x3051,
	0x3053,
	0x3055,
	0x3057,
	0x3059,
	0x305B,
	0x305D,
	0x305F,
	0x3061,
	0x3064,
	0x3066,
	0x3068,
	0x306A,
	0x306B,
	0x306C,
	0x306D,
	0x306E,
	0x306F,
	0x3072,
	0x3075,
	0x3078,
	0x307B,
	0x307E,
	0x307F,
	0x3080,
	0x3081,
	0x3082,
	0x3084,
	0x3086,
	0x3088,
	0x3089,
	0x308A,
	0x308B,
	0x308C,
	0x308D,
	0x308F,
	0x3093,
	0x309B,
	0x309C,
};

/* Whether kana `c` followed by mark is one voiced (or p-) kana; "vu" is one only in katakana. */
int isSonant(unsigned char c, unsigned char mark, int hira)
{
	if (!hira && mark == KANA_DAKUTEN && c == KANA_U) {
		return 1;
	} else {
		if (mark == KANA_DAKUTEN && c >= KANA_KA && c <= KANA_TO)
			return 1;
		if (mark != KANA_DAKUTEN && mark != KANA_HANDAKUTEN)
			return 0;
		if (c >= KANA_HA && c <= KANA_HO)
			return 1;
	}
	return 0;
}

/* Full-width form of 8-bit `c`, whose high byte is its voicing mark. `mode`: HANZEN_HIRAGANA or 0. */
unsigned short KCONVE_w(unsigned short c, unsigned short mode, unsigned short rule)
{
	unsigned short ucs;

	ucs = AsciiToUCS(c);
	if ((c & 0xFF00) == KANA_DAKUTEN << 8)
		mode |= HANZEN_DAKUTEN;
	if ((c & 0xFF00) == KANA_HANDAKUTEN << 8)
		mode |= HANZEN_HANDAKUTEN;
	return UCSHanToUCSZen(ucs, mode, rule);
}

/* Half-width form of 8-bit `c`. */
unsigned short HANCVT_w(unsigned char c)
{
	if (c >= KANA_WI && c <= KANA_SMALL_WA)
		c = HhcvtTbl[c - KANA_WI];
	return AsciiToUCS(c);
}

/* Half-width form of 8-bit `c`; a space if it is not a character of JIS X 0201. */
unsigned short AsciiToUCS(unsigned char c)
{
	if (c < '!')
		return ' ';
	else if (c < 0x7F)
		return c;
	else if (c < KANA_KUTEN)
		return ' ';
	else if (c < KANA_WI)
		return c + UCS_HAN_KUTEN - KANA_KUTEN;
	else
		return ' ';
}

/* `mode`: HANZEN_*; rule: RULE_*. A character that is not half-width stays as it is. */
unsigned short UCSHanToUCSZen(unsigned short c, unsigned short mode, unsigned short rule)
{
	unsigned short zen;

	if (c == UCS_HAN_CHOON) {
		zen = hanToZen[c - UCS_HAN_KUTEN];
	} else if (c >= UCS_HAN_WO && c <= UCS_HAN_N) {
		zen = hanToZen[c - UCS_HAN_KUTEN];
		if (!(mode & HANZEN_HIRAGANA))
			zen += UCS_KATA_SMALL_A - UCS_HIRA_SMALL_A;
		if (mode & HANZEN_DAKUTEN) {
			/* The voiced kana is the next one, except for "u". */
			if (zen == 0x3046)
				zen = UCS_HIRA_VU;
			else if (zen == 0x30A6)
				zen = UCS_KATA_VU;
			else
				zen += 1;
		}
		if (mode & HANZEN_HANDAKUTEN)
			zen += 2;
	} else if ((c >= UCS_HAN_DAKUTEN && c <= UCS_HAN_HANDAKUTEN) || (c >= UCS_HAN_KUTEN && c <= UCS_HAN_NAKATEN)) {
		zen = hanToZen[c - UCS_HAN_KUTEN];
	} else if (c == ' ') {
		zen = UCS_SPACE;
	} else if (c == '"') {
		zen = UCS_RIGHT_DQUOTE;
	} else if (c == '\'') {
		zen = UCS_RIGHT_QUOTE;
	} else if (c == '\\') {
		zen = UCS_YEN;
	} else if (c == '~') {
		zen = UCS_OVERLINE;
		if (rule & RULE_TILDE)
			zen = UCS_ZEN('~');
	} else if (c == '`') {
		zen = UCS_ZEN('`');
		if (rule & RULE_BACKQUOTE)
			zen = UCS_LEFT_QUOTE;
	} else if (c == '*') {
		zen = UCS_ZEN('*');
		if (rule & RULE_ASTERISK)
			zen = UCS_KOME;
	} else if (c >= '!' && c <= 0x7F) {
		zen = UCS_ZEN(c);
	} else {
		zen = c;
	}
	return zen;
}

/*
 * The half-width form with UCSHAN_*. A character that has none stays as it is, but the katakana small wa, wi and we
 * become hiragana. A hiragana without hira stays too.
 */
unsigned long UCSZenToUCSHan(unsigned short c, unsigned short hira, unsigned short rule)
{
	unsigned long han;

	if (c < 0x80 || (c >= 0xFF60 && c <= UCS_HAN_HANDAKUTEN)) {
		han = c;
		han |= UCSHAN_SAME;
	} else if (c <= UCS_HIRA_VU && c >= UCS_HIRA_SMALL_A && hira) {
		han = kanaToHan[c - UCS_HIRA_SMALL_A];
	} else if (c <= UCS_KATA_VU && c >= UCS_KATA_SMALL_A) {
		han = kanaToHan[c - UCS_KATA_SMALL_A] & ~UCSHAN_KANA;
	} else if (c == UCS_ZEN('"') || c == UCS_ZEN('\'') || c == UCS_ZEN('\\')) {
		han = c;
	} else if (c >= UCS_ZEN('!') && c <= UCS_ZEN('~')) {
		han = c - UCS_ZEN(0);
		if (c == UCS_ZEN('`') && (rule & RULE_BACKQUOTE))
			han = c;
		else if (c == UCS_ZEN('*') && (rule & RULE_ASTERISK))
			han = c;
		else if (c == UCS_ZEN('~') && !(rule & RULE_TILDE))
			han = c;
	} else if (c <= UCS_KUTEN && c >= UCS_SPACE) {
		han = kanaSymbolToHan[c - UCS_SPACE];
	} else if (c <= UCS_KAGI_CLOSE && c >= UCS_KAGI_OPEN) {
		han = c - UCS_KAGI_OPEN + UCS_HAN_KAGI_OPEN;
	} else if (c <= UCS_HANDAKUTEN && c >= UCS_DAKUTEN) {
		han = c - UCS_DAKUTEN + UCS_HAN_DAKUTEN;
	} else if (c <= UCS_CHOON && c >= UCS_NAKATEN) {
		han = kanaSymbolToHan[c - UCS_NAKATEN + 4];
	} else if (c == UCS_RIGHT_QUOTE) {
		han = '\'';
	} else if (c == UCS_RIGHT_DQUOTE) {
		han = '"';
	} else if (c == UCS_OVERLINE) {
		han = '~';
		if (rule & RULE_TILDE)
			han = c;
	} else if (c == UCS_YEN) {
		han = '\\';
	} else if (c == UCS_LEFT_QUOTE && (rule & RULE_BACKQUOTE)) {
		han = '`';
	} else if (c == UCS_KOME && (rule & RULE_ASTERISK)) {
		han = '*';
	} else {
		han = c;
	}
	return han;
}

#define KIND(kind) ((unsigned long)(kind) << 16)
#define ZEN_TO_ASCII(c) ((unsigned short)(((c)&0xFF) + 0x20))
#define HAN_TO_ASCII(c) ((unsigned short)(((c)&0xFF) + 0x40))

/* Bits 0-7: 8-bit character (' ' if there is none), 8-15: voicing mark, 16-31: KIND_* (0 if there is none). */
unsigned long UCSToAscii(unsigned short c, unsigned short rule)
{
	/* The blocks that have none of the characters below. */
	if (c >= 0x3100 && c <= 0xFEFF)
		return ' ';
	if (c >= 0x2100 && c < UCS_SPACE)
		return ' ';
	if (c >= 0x7F && c < 0x2000)
		return ' ';
	if (c < 0x7F) {
		if (c < '0')
			return c | KIND(KIND_SYMBOL);
		else if (c <= '9')
			return c | KIND(KIND_DIGIT);
		else if (c < 'A')
			return c | KIND(KIND_SYMBOL);
		else if (c <= 'Z')
			return c | KIND(KIND_ALPHA | KIND_UPPER);
		else if (c < 'a')
			return c | KIND(KIND_SYMBOL);
		else if (c <= 'z')
			return c | KIND(KIND_ALPHA);
		else
			return c | KIND(KIND_SYMBOL);
	} else if (c >= UCS_HIRA_SMALL_A && c <= UCS_HIRA_VU) {
		if (c == UCS_HIRA_WI || c == UCS_HIRA_WE || c == UCS_HIRA_SMALL_WA)
			return kanaToAscii[c - UCS_HIRA_SMALL_A] | KIND(KIND_RARE_HIRAGANA);
		else
			return kanaToAscii[c - UCS_HIRA_SMALL_A] | KIND(KIND_HIRAGANA | KIND_ZEN);
	} else if (c >= UCS_KATA_SMALL_A && c <= UCS_KATA_VO) {
		if (c == UCS_KATA_WI || c == UCS_KATA_WE || c == UCS_KATA_SMALL_KA || c == UCS_KATA_SMALL_KE
		    || c == UCS_KATA_SMALL_WA)
			return kanaToAscii[c - UCS_KATA_SMALL_A] | KIND(KIND_RARE_KATAKANA);
		else
			return kanaToAscii[c - UCS_KATA_SMALL_A] | KIND(KIND_KATAKANA | KIND_ZEN);
	} else if (c == UCS_SPACE) {
		return ' ' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c == UCS_TOUTEN) {
		return KANA_TOUTEN | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL | KIND_ZEN);
	} else if (c == UCS_KUTEN) {
		return KANA_KUTEN | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL | KIND_ZEN);
	} else if (c == UCS_KAGI_OPEN) {
		return KANA_KAGI_OPEN | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL | KIND_ZEN);
	} else if (c == UCS_KAGI_CLOSE) {
		return KANA_KAGI_CLOSE | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL | KIND_ZEN);
	} else if (c == UCS_DAKUTEN) {
		return KANA_DAKUTEN | KIND(KIND_KATAKANA | KIND_HIRAGANA | KIND_ZEN);
	} else if (c == UCS_HANDAKUTEN) {
		return KANA_HANDAKUTEN | KIND(KIND_KATAKANA | KIND_HIRAGANA | KIND_ZEN);
	} else if (c == UCS_NAKATEN) {
		return KANA_NAKATEN | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL | KIND_ZEN);
	} else if (c == UCS_CHOON) {
		return KANA_CHOON | KIND(KIND_KATAKANA | KIND_HIRAGANA | KIND_ZEN);
	} else if (c == UCS_RIGHT_QUOTE) {
		return '\'' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c == UCS_RIGHT_DQUOTE) {
		return '"' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c >= UCS_ZEN('!') && c <= UCS_ZEN('~')) {
		if (c == UCS_ZEN('*') && (rule & RULE_ASTERISK))
			return ' ';
		if (c == UCS_ZEN('`') && (rule & RULE_BACKQUOTE))
			return ' ';
		if (c == UCS_ZEN('~') && !(rule & RULE_TILDE))
			return ' ';
		if (c == UCS_ZEN('"') || c == UCS_ZEN('\'') || c == UCS_ZEN('\\'))
			return ' ';
		if (c <= UCS_ZEN('/'))
			return ZEN_TO_ASCII(c) | KIND(KIND_SYMBOL | KIND_ZEN);
		else if (c <= UCS_ZEN('9'))
			return ZEN_TO_ASCII(c) | KIND(KIND_DIGIT | KIND_ZEN);
		else if (c <= UCS_ZEN('@'))
			return ZEN_TO_ASCII(c) | KIND(KIND_SYMBOL | KIND_ZEN);
		else if (c <= UCS_ZEN('Z'))
			return ZEN_TO_ASCII(c) | KIND(KIND_ALPHA | KIND_UPPER | KIND_ZEN);
		else if (c <= UCS_ZEN('`'))
			return ZEN_TO_ASCII(c) | KIND(KIND_SYMBOL | KIND_ZEN);
		else if (c <= UCS_ZEN('z'))
			return ZEN_TO_ASCII(c) | KIND(KIND_ALPHA | KIND_ZEN);
		else
			return ZEN_TO_ASCII(c) | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c >= UCS_HAN_KUTEN && c <= UCS_HAN_HANDAKUTEN) {
		if (c <= UCS_HAN_NAKATEN)
			return HAN_TO_ASCII(c) | KIND(KIND_SYMBOL | KIND_KANA_SYMBOL);
		else
			return HAN_TO_ASCII(c) | KIND(KIND_KATAKANA);
	} else if (c == UCS_OVERLINE) {
		if (rule & RULE_TILDE)
			return ' ';
		return '~' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c == UCS_YEN) {
		return '\\' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c == UCS_LEFT_QUOTE && (rule & RULE_BACKQUOTE)) {
		return '`' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else if (c == UCS_KOME && (rule & RULE_ASTERISK)) {
		return '*' | KIND(KIND_SYMBOL | KIND_ZEN);
	} else {
		return ' ';
	}
}

/* Full-width form of an 8-bit string of at most len characters, as hiragana or katakana; returns its length. */
int SingleByteToWideCharWithCpatchRule(const char *src, int len, unsigned short *dst, int hira, unsigned short rule)
{
	short i = 0;
	short n = 0;
	unsigned short c;
	unsigned char ch;
	unsigned char mark;

	while (i < len) {
		ch = src[i];
		if (!ch)
			break;
		c = ch;
		if (i + 1 >= len)
			mark = 0;
		else
			mark = src[i + 1];
		if (isSonant(ch, mark, hira)) {
			i++;
			c += mark * 0x100;
		}
		i++;
		if (ch >= KANA_WI && ch <= KANA_SMALL_WA) {
			switch (ch) {
			case KANA_WI:
				if (hira)
					c = UCS_HIRA_WI;
				else
					c = UCS_KATA_WI;
				break;
			case KANA_WE:
				if (hira)
					c = UCS_HIRA_WE;
				else
					c = UCS_KATA_WE;
				break;
			case KANA_SMALL_KA:
				c = UCS_KATA_SMALL_KA;
				break;
			case KANA_SMALL_KE:
				c = UCS_KATA_SMALL_KE;
				break;
			default:
				if (hira)
					c = UCS_HIRA_SMALL_WA;
				else
					c = UCS_KATA_SMALL_WA;
				break;
			}
			dst[n++] = c;
		} else {
			dst[n++] = KCONVE_w(c, hira, rule);
		}
	}
	dst[n] = 0;
	return n;
}

/*
 * Converts `c` to half or full width if flags (or, for a symbol, its list) asks for it.
 * Returns the character, with UNITY_DONE_*, UNITY_ADD_* and UNITY_JOINED in the high half; `next` is the character
 * that follows.
 */
unsigned long UCSZorHUnity(unsigned short c, unsigned short next, unsigned short rule, unsigned long flags,
    const unsigned char *hanSymbols, const unsigned char *zenSymbols)
{
	unsigned long code;
	unsigned short kind;
	unsigned short ascii;
	unsigned char ch;
	unsigned char mark;
	unsigned char voicing;
	unsigned short out = c;
	unsigned short done = 0;
	int i;

	code = UCSToAscii(c, rule);
	kind = code >> 16;
	kind &= KIND_KATAKANA | KIND_ALPHA | KIND_DIGIT | KIND_SYMBOL | KIND_HIRAGANA | KIND_ZEN;
	if (!kind)
		return c;
	ascii = code;
	voicing = ascii >> 8;
	ch = ascii;

	if (kind & KIND_KATAKANA) {
		if ((flags & UNITY_KANA_HAN) && (kind & KIND_ZEN)) {
			done = UNITY_DONE_HAN;
			out = HANCVT_w(ch);
			if (voicing == KANA_DAKUTEN)
				done |= UNITY_ADD_DAKUTEN;
			if (voicing == KANA_HANDAKUTEN)
				done |= UNITY_ADD_HANDAKUTEN;
			return out | (done << 16);
		}
		if ((flags & UNITY_KANA_ZEN) && !(kind & KIND_ZEN)) {
			done = UNITY_DONE_ZEN;
			mark = 0;
			if (next == UCS_HAN_DAKUTEN)
				mark = KANA_DAKUTEN;
			else if (next == UCS_HAN_HANDAKUTEN)
				mark = KANA_HANDAKUTEN;
			if (isSonant(ch, mark, 0))
				done |= UNITY_JOINED;
			out = ch | (mark << 8); /* NOTE: bug: without UNITY_JOINED too: "a" becomes a small "i" */
			out = KCONVE_w(out, 0, rule);
			return out | (done << 16);
		}
		return c;
	}
	if (kind & KIND_ALPHA) {
		if ((flags & UNITY_ALPHA_HAN) && (kind & KIND_ZEN)) {
			done = UNITY_DONE_HAN;
			out = HANCVT_w(ch);
			return out | (done << 16);
		}
		if ((flags & UNITY_ALPHA_ZEN) && !(kind & KIND_ZEN)) {
			done = UNITY_DONE_ZEN;
			out = KCONVE_w(ch, 0, rule);
			return out | (done << 16);
		}
		return c;
	}
	if (kind & KIND_DIGIT) {
		if ((flags & UNITY_DIGIT_HAN) && (kind & KIND_ZEN)) {
			done = UNITY_DONE_HAN;
			out = HANCVT_w(ch);
			return out | (done << 16);
		}
		if ((flags & UNITY_DIGIT_ZEN) && !(kind & KIND_ZEN)) {
			done = UNITY_DONE_ZEN;
			out = KCONVE_w(ch, 0, rule);
			return out | (done << 16);
		}
		return c;
	}
	if (kind & KIND_SYMBOL) {
		if (kind & KIND_ZEN) {
			for (i = 0; i < UNITY_SYMBOL_MAX; i++) {
				if (!hanSymbols[i])
					break;
				if (hanSymbols[i] == ch) {
					done = UNITY_DONE_HAN;
					out = HANCVT_w(ch);
					return out | (done << 16);
				}
			}
		} else {
			for (i = 0; i < UNITY_SYMBOL_MAX; i++) {
				if (!zenSymbols[i])
					break;
				if (zenSymbols[i] == ch) {
					done = UNITY_DONE_ZEN;
					out = KCONVE_w(ch, 0, rule);
					return out | (done << 16);
				}
			}
		}
	}
	return c;
}

#define UNITY_STR_MAX 100

/*
 * Gives a string one width. Returns 1 if there was something to change, 0 if not, -1 if the result is longer than max
 * or than UNITY_STR_MAX characters.
 */
int UCSZorHUnityString(unsigned short *src, short len, unsigned short *dst, short *dstLen, short max,
    unsigned short rule, unsigned long flags, const unsigned char *hanSymbols, const unsigned char *zenSymbols)
{
	unsigned long code;
	unsigned short done;
	unsigned short out;
	unsigned short prev;
	unsigned short c;
	unsigned short next;
	unsigned short buf[UNITY_STR_MAX];
	int i;
	int n;
	int result = 0;
	int limit = max;

	if (limit > UNITY_STR_MAX)
		limit = UNITY_STR_MAX;
	prev = 0;
	n = 0;
	for (i = 0; i < len;) {
		c = src[i];
		i++;
		if (i < len)
			next = src[i];
		else
			next = 0;
		code = UCSZorHUnity(c, next, rule, flags, hanSymbols, zenSymbols);
		done = code >> 16;
		out = code;
		if (n >= limit)
			break; /* NOTE: bug: if `c` was the last character it is lost, and the result is not -1 */
		buf[n] = out;
		n++;
		if (done) {
			result = 1;
			if ((done & UNITY_DONE_ZEN) && (done & UNITY_JOINED))
				i++;
			if (done & UNITY_DONE_HAN) {
				if (out == UCS_HAN_CHOON) {
					/* A long vowel mark stays as it was, unless it follows a half-width kana. */
					if ((prev < UCS_HAN_WO || prev > UCS_HAN_HANDAKUTEN)
					    && n > 0 /* redundant as written */) {
						buf[n - 1] = c;
						out = c;
					}
				} else if (done & UNITY_ADD_DAKUTEN) {
					buf[n] = UCS_HAN_DAKUTEN;
					n++;
				} else if (done & UNITY_ADD_HANDAKUTEN) {
					buf[n] = UCS_HAN_HANDAKUTEN;
					n++;
				}
			}
		}
		prev = out;
	}
	if (i < len)
		result = -1;
	if (n > max) {
		n = max;
		result = -1;
	}
	*dstLen = n;
	for (i = 0; i < n; i++)
		dst[i] = buf[i];
	return result;
}

/* As GetUCSStringAttrForConvert(); the symbols that depend on the rule always count as symbols. */
unsigned long GetUCSStringAttrForRegister(int mode, const unsigned short *str, short len, unsigned short *attr)
{
	unsigned long all;
	int i;

	all = GetUCSStringAttrForConvert(mode, str, len, attr, RULE_TILDE);
	if (mode != UCSATTR_CODE) {
		for (i = 0; i < len; i++) {
			if (str[i] == UCS_OVERLINE || str[i] == UCS_LEFT_QUOTE || str[i] == UCS_KOME) {
				attr[i] |= KIND_SYMBOL | KIND_ZEN;
				all |= KIND_SYMBOL | KIND_ZEN;
			}
		}
	}
	return all;
}

#define ATTR_STR_MAX 100

/*
 * Writes the KIND_* of every character in attr and returns their union.
 * `mode`: UCSATTR_*.
 */
unsigned long GetUCSStringAttrForConvert(int mode, const unsigned short *str, short len, unsigned short *attr,
    unsigned short rule)
{
	unsigned char sjis[ATTR_STR_MAX * 2];
	unsigned short back[ATTR_STR_MAX];
	int i;
	int j;
	unsigned long code;
	unsigned short kanji;
	short sjisLen;
	short n = len;
	unsigned long all = 0;

	if (n > ATTR_STR_MAX)
		n = ATTR_STR_MAX;
	if (mode == UCSATTR_KIND) {
		for (i = 0; i < n; i++) {
			code = UCSToAscii(str[i], rule);
			attr[i] = code >> 16;
			all |= (unsigned short)(code >> 16);
		}
	} else {
		sjisLen = UCS2toSJIS(str, n, sjis, sizeof(sjis));
		j = 0;
		for (i = 0; i < sjisLen; i++, j++) {
			attr[j] = 0;
			if (MbyteKorH(sjis[i])) {
				kanji = sjis[i + 1] | (sjis[i] << 8);
				/* Rows 9 to 15 and from 85 on. */
				if ((kanji >= 0x8540 && kanji <= 0x889E) || kanji >= 0xEB40) {
					attr[j] |= KIND_NOT_JIS;
					all |= KIND_NOT_JIS;
				}
				i++;
			}
		}
		n = SJIStoUCS2(sjis, sjisLen, back, ATTR_STR_MAX);
		for (i = 0; i < n; i++) {
			if (back[i] != str[i]) {
				attr[i] |= KIND_NOT_SJIS;
				all |= KIND_NOT_SJIS;
			}
			if (str[i] >= 0xE000 && str[i] <= 0xE757) { /* the user area of Shift JIS */
				attr[i] |= KIND_USER_DEFINED;
				all |= KIND_USER_DEFINED;
			}
		}
		if (mode != UCSATTR_CODE) {
			for (i = 0; i < n; i++) {
				code = UCSToAscii(str[i], rule);
				attr[i] |= code >> 16;
				all |= (unsigned short)(code >> 16);
			}
		}
	}
	return all;
}

/* Returns whether `c` is the first byte of a two-byte Shift JIS character (K = kanji, H = half width). */
int MbyteKorH(unsigned char c)
{
	if ((signed char)c >= 0)
		return 0;
	if (c < 0xA0)
		return 1;
	if (c < 0xE0)
		return 0;
	return 1;
}

/* Returns 0 for a half-width character, that is one byte in Shift JIS, 1 for the others. */
int WcharKorH(unsigned short c)
{
	if (c < ' ')
		return 1;
	if (c < 0x7F)
		return 0;
	if (c < 0xFF60)
		return 1;
	if (c < 0xFFA0)
		return 0;
	return 1;
}

/* Kind of the byte at position pos (from 1): 0 = one-byte character, 1 = first byte, 2 = second byte. */
int StrnKorH(unsigned char *str, int pos)
{
	int wide;
	int i = 1;

	while (str[i - 1]) {
		wide = MbyteKorH(str[i - 1]);
		if (i == pos)
			return wide;
		else if (wide && i + 1 == pos)
			return 2;
		i += wide + 1;
	}
	return 0;
}
