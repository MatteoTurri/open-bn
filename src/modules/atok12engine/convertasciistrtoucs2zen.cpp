/*
 * What the dictionaries accept as a reading and as a written form. Beside it, the conversion of a reading to full-width
 * kana, and tests of the kind of a character that nothing calls.
 */

#include "constatok.h"
#include "constdic.h"
#include "convertasciistrtoucs2zen.h"
#include "atokerror.h"
#include "issonant.h"
#include "memutil.h"

/* Writes a reading in full-width hiragana or katakana. The kana from KANA_WI on become spaces. */
void ConvertAsciiStrToUcs2Zen(unsigned short *dst, const unsigned char *src, int hira)
{
	int j;
	int i;
	unsigned char c;
	unsigned char mark;
	unsigned short w;

	i = 0;
	j = 0;
	while (src[i]) {
		c = src[i];
		mark = *(src + i + 1);
		if (isSonant(c, mark, hira)) {
			i++;
			w = mark;
			w = (w << 8 & 0xFF00) + c;
		} else {
			w = c;
		}
		dst[j] = KCONVE_w(w, hira, 0);
		j++;
		i++;
	}
	dst[j] = 0;
}

#include "kanatohan.h"

/*
 * As UCSZenToUCSHan(), but not for the hiragana and without the choices of the user. kanaToHan ends before the last two
 * of the katakana here, but nothing calls this function.
 */
unsigned long UcsZenToUcsHan(unsigned short c)
{
	unsigned long w = c;

	if (c < 0x80 || (c >= 0xFF60 && c <= UCS_HAN_HANDAKUTEN)) {
		w |= UCSHAN_SAME;
		return w;
	} else if (c == UCS_SPACE) {
		return ' ';
	} else if (c >= UCS_ZEN('!') && c <= UCS_ZEN('}')) {
		return w - UCS_ZEN(0);
	} else if (c == UCS_RIGHT_DQUOTE) {
		return '"';
	} else if (c == UCS_RIGHT_QUOTE) {
		return '\'';
	} else if (c == UCS_YEN) {
		return '\\';
	} else if (c == UCS_OVERLINE) {
		return '~';
	} else if (c == UCS_TOUTEN) {
		return UCS_HAN_TOUTEN;
	} else if (c == UCS_KUTEN) {
		return UCS_HAN_KUTEN;
	} else if (c == UCS_KAGI_OPEN) {
		return UCS_HAN_KAGI_OPEN;
	} else if (c == UCS_KAGI_CLOSE) {
		return UCS_HAN_KAGI_CLOSE;
	} else if (c >= UCS_KATA_SMALL_A && c <= UCS_KATA_SMALL_KE) {
		return kanaToHan[c - UCS_KATA_SMALL_A];
	} else if (c == UCS_DAKUTEN) {
		return UCS_HAN_DAKUTEN;
	} else if (c == UCS_HANDAKUTEN) {
		return UCS_HAN_HANDAKUTEN;
	} else if (c == UCS_NAKATEN) {
		return UCS_HAN_NAKATEN;
	} else if (c == UCS_CHOON) {
		return UCS_HAN_CHOON;
	} else if (c == 0x30F8) { /* "wi" voiced */
		return UCSHAN_DAKUTEN | 0xFF9C; /* "wa" */
	} else if (c == UCS_KATA_VO) {
		return UCSHAN_DAKUTEN | UCS_HAN_WO;
	} else {
		return w;
	}
}

/* Returns READING_*, 0 if the reading is good. */
unsigned long CheckReading(const unsigned char *str)
{
	unsigned long i;
	unsigned long flags = 0;

	if (!CheckStartReading(str[0]))
		flags |= READING_BAD_START;
	for (i = 0; str[i]; i++) {
		if (!CheckAvailableReading(str[i]))
			flags |= READING_BAD_CHAR;
	}
	if (i > DIC_YOMI_MAX)
		flags |= READING_TOO_LONG;
	return flags;
}

/* A reading does not start with a long vowel mark or with a voicing mark. */
int CheckStartReading(unsigned char c)
{
	unsigned char bad[] = "\xb0\xde\xdf";
	int i;

	for (i = 0; bad[i]; i++) {
		if (c == bad[i])
			return 0;
	}
	return 1;
}

/* Whether a reading can contain `c`: a kana, a letter, a digit, or a sign that is not one of `bad`. */
int CheckAvailableReading(unsigned char c)
{
	unsigned char bad[] = "!\"(),.?[]{|}\xa1\xa2\xa3\xa4"; /* from KANA_KUTEN to KANA_TOUTEN */
	unsigned char good[] = "\xe0\xe1\xe2\xe3\xe4"; /* from KANA_WI to KANA_SMALL_WA */
	int i;

	for (i = 0; good[i]; i++) {
		if (c == good[i])
			return 1;
	}
	if (c <= ' ' || (c >= 0x7F && c <= 0xA0) || c >= KANA_WI) {
		return 0;
	} else {
		for (i = 0; bad[i]; i++) {
			if (c == bad[i])
				return 0;
		}
	}
	return 1;
}

int IsKatakana(unsigned short c)
{
	if (c == 0x309A /* the handakuten that joins the kana before it */ || c == UCS_DAKUTEN
	    || (c >= UCS_KATA_SMALL_A && c <= UCS_KATA_VO) || c == UCS_CHOON) {
		return 1;
	} else {
		return 0;
	}
}

/* This and the next two are for the full-width characters. */
int IsNumeric(unsigned short c)
{
	if (c >= UCS_ZEN('0') && c <= UCS_ZEN('9')) {
		return 1;
	} else {
		return 0;
	}
}

int IsAlphabet(unsigned short c)
{
	if ((c >= UCS_ZEN('A') && c <= UCS_ZEN('Z')) || (c >= UCS_ZEN('a') && c <= UCS_ZEN('z'))) {
		return 1;
	} else {
		return 0;
	}
}

int IsSymbol(unsigned short c)
{
	if (c == UCS_LEFT_QUOTE || c == UCS_RIGHT_DQUOTE || c == UCS_KOME || c == UCS_SPACE || c == UCS_TOUTEN
	    || c == UCS_KUTEN || c == UCS_KAGI_OPEN || c == UCS_KAGI_CLOSE || c == UCS_NAKATEN
	    || (c >= UCS_ZEN('!') && c <= UCS_ZEN('/')) || (c >= UCS_ZEN(':') && c <= UCS_ZEN('@'))
	    || (c >= UCS_ZEN('[') && c <= UCS_ZEN('`')) || (c >= UCS_ZEN('{') && c <= UCS_ZEN('~')) || c == UCS_OVERLINE
	    || c == UCS_YEN) {
		return 1;
	} else {
		return 0;
	}
}

/* Whether `c` is the full-width form that `rule` gives to '~', '`' or '*'. */
int IsZenRuleCode(unsigned short c, unsigned long rule)
{
	if (c == UCS_ZEN('~') && (rule & RULE_TILDE))
		return 1;
	if (c == UCS_LEFT_QUOTE && (rule & RULE_BACKQUOTE))
		return 1;
	if (c == UCS_KOME && (rule & RULE_ASTERISK))
		return 1;
	return 0;
}

/* Returns the half-width character for one of the forms of IsZenRuleCode(), 0 for the others. */
unsigned short GetZenRuleCode(unsigned short c)
{
	if (c == UCS_ZEN('~'))
		return '~';
	if (c == UCS_LEFT_QUOTE)
		return '`';
	if (c == UCS_KOME)
		return '*';
	return 0;
}

int CheckProlong(unsigned short c, unsigned short next)
{
	if (!IsHanKatakana(c)) {
		return 0;
	} else {
		if (c == UCS_HAN_DAKUTEN || next == UCS_HAN_HANDAKUTEN) {
			if (!IsHanKatakana(next))
				return 0;
		}
		return 1;
	}
}

int IsHanKatakana(unsigned short c)
{
	if (c >= UCS_HAN_WO && c <= UCS_HAN_HANDAKUTEN)
		return 1;
	return 0;
}

int CheckKey(const unsigned char *key, unsigned long &err)
{
	unsigned long flags;

	flags = CheckReading(key);
	if (flags) {
		if (flags & READING_TOO_LONG)
			err = ATOKERR_KEY_TOO_LONG;
		else if (flags & READING_BAD_CHAR)
			err = ATOKERR_KEY_BAD_CHAR;
		else if (flags & READING_BAD_START)
			err = ATOKERR_KEY_BAD_START;
		return 0;
	}
	return 1;
}

int CheckWord(const unsigned short *word, unsigned long &err)
{
	unsigned long len;
	unsigned long i;

	if ((len = dWStrLength(word)) > DIC_WORD_MAX) {
		err = ATOKERR_WORD_TOO_LONG;
		return 0;
	}
	for (i = 0; i < len; i++) {
		if (word[i] < ' ') {
			err = ATOKERR_WORD_BAD_CHAR;
			return 0;
		}
	}
	return 1;
}
