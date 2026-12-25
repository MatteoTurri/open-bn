/*
 * CManager: the characters of a reading: what they become when the keys were used in the wrong mode (letters for kana),
 * the place that they take on the screen, and their colors.
 */

#include "consthin.h"
#include "cmanager.h"
#include "issonant.h"
#include "kana.h"
#include "mstrlen.h"
#include "syscolor.h"

/* CheckReadFRomaAttrEx(): what a character of the reading is, for ChangeRomaReadSource() */
#define READROMA_KANA 0
#define READROMA_LETTERS 1
#define READROMA_OTHER 2

int CManager::CheckEijiYomiXor(unsigned char *yomi)
{
	register short i;
	register short num = 0;
	unsigned char c;

	for (i = 0; yomi[i]; i++) {
		c = yomi[i];
		if (c >= 'A' && c <= 'Z') {
			yomi[i] = yomi[i] + SMALL_LETTER;
			num++;
		} else if (c >= 'a' && c <= 'z') {
			yomi[i] = yomi[i] - SMALL_LETTER;
			num++;
		}
	}
	return num;
}

/* Whether a mode of kana (YOMI_*) is one of these: CHARKIND_*. */
int CManager::CheckAttrKind(unsigned char attr, unsigned char kinds)
{
	short found = 0;

	if (!(attr & YOMI_HAN)) {
		if (kinds & attr)
			found = 1;
	} else if (!(attr & YOMI_ALPHA)) {
		if (kinds & CHARKIND_KATAKANA_HAN)
			found = 1;
	} else {
		if (kinds & CHARKIND_ALPHA_HAN)
			found = 1;
	}
	return found;
}

/* With the keyboard that gives kana: each key has a letter and a kana. */
short CManager::ChangeKanaReadSource(short mode, short len, short start, short max, unsigned char *yomi,
    unsigned char *attr, unsigned char *state, short *dstLen, short *dstStart, unsigned char *dstYomi,
    unsigned char *dstAttr, unsigned char *dstState)
{
	short kind;
	short num = 0;
	int i;
	short kana;

	for (i = 0; i < len; i++) {
		dstYomi[i] = yomi[i];
		dstAttr[i] = attr[i];
		dstState[i] = state[i];
		if (state[i] & YOMISTATE_NO_KEY)
			continue;
		kana = CheckReadAorK(yomi[i]);
		if (mode == READKEY_SWAP) {
			if (kana) {
				if (!ChangeReadKtoA(yomi[i], state[i], &dstYomi[i]))
					continue;
				if (yomi[i] == KANA_RO && dstYomi[i] == '\\')
					dstState[i] |= YOMISTATE_YEN2;
			} else {
				if (!ChangeReadAtoK(yomi[i], state[i], &dstYomi[i]))
					continue;
				if ((dstAttr[i] & (YOMI_DIRECT | YOMI_HAN | YOMI_ALPHA)) == YOMI_ALPHA) {
					dstAttr[i] &= ~YOMI_ALPHA;
					dstAttr[i] |= YOMI_HIRAGANA;
				}
			}
		} else if (mode == READKEY_TO_KANA) {
			if (kana) {
				continue;
			} else {
				if (!ChangeReadAtoK(yomi[i], state[i], &dstYomi[i]))
					continue;
				if ((dstAttr[i] & (YOMI_DIRECT | YOMI_HAN | YOMI_ALPHA)) == YOMI_ALPHA) {
					dstAttr[i] &= ~YOMI_ALPHA;
					dstAttr[i] |= YOMI_HIRAGANA;
				}
			}
		} else if (mode == READKEY_TO_ALPHA) {
			if (kana) {
				if (!ChangeReadKtoA(yomi[i], state[i], &dstYomi[i]))
					continue;
				if (yomi[i] == KANA_RO && dstYomi[i] == '\\')
					dstState[i] |= YOMISTATE_YEN2;
			} else {
				continue;
			}
		} else {
			continue;
		}
		kind = engine->GetYomiCharKindA(dstYomi[i]);
		if (kind & KIND_DIGIT)
			dstAttr[i] |= YOMI_DIGIT;
		else
			dstAttr[i] &= ~YOMI_DIGIT;
		num++;
	}
	*dstLen = len;
	*dstStart = start;
	return num;
}

int CManager::CheckReadAorK(unsigned char c)
{
	short kana = 0;
	short kind;

	kind = engine->GetYomiCharKindA(c);
	if (kind & KIND_KATAKANA)
		kana = 1;
	else if (kind & KIND_KANA_SYMBOL)
		kana = 1;
	return kana;
}

/* The kana on the key of a letter: 0 if there is none. */
int CManager::ChangeReadAtoK(unsigned char c, unsigned char state, unsigned char *dst)
{
	int found = 0;
	int skip = 0; /* the first of the two keys with the yen sign */
	int i;

	if (state & YOMISTATE_YEN2 && c == '\\')
		skip = 1;
	*dst = c;
	if (state & YOMISTATE_NO_KEY)
		return found;
	for (i = 0; i < KEYTOP_KOSU; i++) {
		if (mapMem->keyTop[i].alpha == KEYTOP_NONE)
			break;
		if (mapMem->keyTop[i].alpha == c || mapMem->keyTop[i].shiftAlpha == c) {
			if (skip) {
				skip = 0;
				continue;
			}
			if (state & YOMISTATE_SHIFT)
				*dst = mapMem->keyTop[i].shiftKana;
			else
				*dst = mapMem->keyTop[i].kana;
			if (!*dst)
				*dst = c;
			else
				found = 1;
			break;
		}
	}
	return found;
}

/* The letter on the key of a kana. */
int CManager::ChangeReadKtoA(unsigned char c, unsigned char state, unsigned char *dst)
{
	short kind;
	int found = 0;
	int i;

	*dst = c;
	if (state & YOMISTATE_NO_KEY)
		return found;
	for (i = 0; i < KEYTOP_KOSU; i++) {
		if (mapMem->keyTop[i].kana == KEYTOP_NONE)
			break;
		if (mapMem->keyTop[i].kana == c || mapMem->keyTop[i].shiftKana == c) {
			kind = engine->GetYomiCharKindA(mapMem->keyTop[i].alpha);
			if (kind & KIND_ALPHA) {
				state &= YOMISTATE_CAPS | YOMISTATE_SHIFT;
				if (state == 0 || state == (YOMISTATE_CAPS | YOMISTATE_SHIFT))
					*dst = mapMem->keyTop[i].alpha;
				else
					*dst = mapMem->keyTop[i].shiftAlpha;
			} else if (state & YOMISTATE_SHIFT) {
				*dst = mapMem->keyTop[i].shiftAlpha;
			} else {
				*dst = mapMem->keyTop[i].alpha;
			}
			if (!*dst)
				*dst = c;
			else
				found = 1;
			break;
		}
	}
	return found;
}

/* With the keyboard that gives letters: a kana goes back to its letters, and these become a kana again. */
short CManager::ChangeRomaReadSource(short mode, short len, short start, short max, unsigned char *yomi,
    unsigned char *attr, unsigned char *state, unsigned char *romaji, short *romajiPos, short *dstLen, short *dstStart,
    unsigned char *dstYomi, unsigned char *dstAttr, unsigned char *dstState)
{
	int changed;
	short used;
	short made;
	short num = 0;
	int i;
	int j;
	short kind;

	for (i = 0, j = 0; i < len; i++, j++) {
		dstYomi[j] = yomi[i];
		dstAttr[j] = attr[i];
		dstState[j] = state[i];
		kind = CheckReadFRomaAttrEx(yomi[i], state[i]);
		if (kind == READROMA_OTHER)
			continue;
		if (mode == READKEY_SWAP) {
			if (kind)
				changed = ChangeReadFRomaOff(len - i, max - j, &yomi[i], &attr[i], &state[i],
				    &romaji[romajiPos[i]], &romajiPos[i], &used, &made, &dstYomi[j], &dstAttr[j],
				    &dstState[j]);
			else
				changed = ChangeReadFRomaOn(len - i, max - j, &yomi[i], &attr[i], &state[i],
				    &romaji[romajiPos[i]], &romajiPos[i], &used, &made, &dstYomi[j], &dstAttr[j],
				    &dstState[j]);
		} else if (mode == READKEY_TO_KANA) {
			if (kind)
				changed = ChangeReadFRomaOff(len - i, max - j, &yomi[i], &attr[i], &state[i],
				    &romaji[romajiPos[i]], &romajiPos[i], &used, &made, &dstYomi[j], &dstAttr[j],
				    &dstState[j]);
			else
				continue;
		} else if (mode == READKEY_TO_ALPHA) {
			if (kind)
				continue;
			else
				changed = ChangeReadFRomaOn(len - i, max - j, &yomi[i], &attr[i], &state[i],
				    &romaji[romajiPos[i]], &romajiPos[i], &used, &made, &dstYomi[j], &dstAttr[j],
				    &dstState[j]);
		} else {
			continue;
		}
		/* NOTE: bug: if there is no room for the letters of a kana, what follows it in the reading is lost */
		if (changed) {
			i += used - 1;
			j += made - 1;
			num += used;
		} else {
			i = len;
		}
	}
	*dstLen = j;
	*dstStart = GetChangeRomaKpos(romajiPos[start], dstYomi, dstAttr);
	return num;
}

int CManager::CheckReadFRomaAttrEx(unsigned char c, unsigned char state)
{
	short kind = READROMA_OTHER;
	short charKind;

	if (state & YOMISTATE_NO_ROMAJI) {
		return kind;
	} else if (state & YOMISTATE_LETTERS) {
		kind = READROMA_LETTERS;
	} else {
		charKind = engine->GetYomiCharKindA(c);
		if (charKind & KIND_KATAKANA) {
			kind = READROMA_KANA;
		} else if (charKind & KIND_SYMBOL) {
			/* The keys of these signs give a kana sign or the long vowel: , - . / [ ] */
			if (c >= ',' && c <= '/')
				kind = READROMA_KANA;
			else if (c == '[')
				kind = READROMA_KANA;
			else if (c == ']')
				kind = READROMA_KANA;
		}
	}
	return kind;
}

/* The letters of a kana in its place: 0 if there is no room. */
int CManager::ChangeReadFRomaOn(short len, short max, unsigned char *yomi, unsigned char *attr, unsigned char *state,
    unsigned char *romaji, short *romajiPos, short *used, short *made, unsigned char *dstYomi, unsigned char *dstAttr,
    unsigned char *dstState)
{
	int i;
	short yomiNum;
	short romajiNum;
	unsigned char newAttr;
	unsigned char newState;

	for (i = 1; i < len; i++) {
		if (romajiPos[i] != -1)
			break;
	}
	if (len < i) /* redundant as written; the same below */
		i = len;
	yomiNum = i;
	romajiNum = romajiPos[i] - romajiPos[0];
	if (romajiNum > max) {
		return 0;
	} else {
		copynum(romajiNum, romaji, dstYomi);
		newAttr = attr[0] | YOMI_DIRECT;
		newState = state[0] | YOMISTATE_LETTERS;
		for (i = 0; i < romajiNum; i++) {
			dstAttr[i] = newAttr;
			dstState[i] = newState;
		}
		*used = yomiNum;
		*made = romajiNum;
	}
	return 1;
}

/* The letters that ChangeReadFRomaOn() made can become kana again: ChangeReadProc() converts them. Returns 1. */
int CManager::ChangeReadFRomaOff(short len, short max, unsigned char *yomi, unsigned char *attr, unsigned char *state,
    unsigned char *romaji, short *romajiPos, short *used, short *made, unsigned char *dstYomi, unsigned char *dstAttr,
    unsigned char *dstState)
{
	int i;

	dstAttr[0] &= ~YOMI_DIRECT;
	dstState[0] &= ~YOMISTATE_LETTERS;
	for (i = 1; i < len; i++) {
		if (CheckReadFRomaAttrEx(yomi[i], state[i]) != READROMA_LETTERS)
			break;
		dstAttr[i] = attr[i];
		dstState[i] = state[i];
		dstAttr[i] &= ~YOMI_DIRECT;
		dstState[i] &= ~YOMISTATE_LETTERS;
	}
	if (len < i)
		i = len;
	copynum(i, yomi, dstYomi);
	*used = i;
	*made = i;
	return 1;
}

/* The place in the reading of what comes from the letter pos. */
short CManager::GetChangeRomaKpos(short pos, unsigned char *yomi, unsigned char *attr)
{
	short used;
	short kpos;

	kpos = GetRomKanMakeCtr(yomi, attr, pos, &used);
	if (used > pos)
		used = pos;
	kpos += pos - used;
	return kpos;
}

short CManager::InHychk_w(short start, short len, unsigned short max)
{
	short hiragana;
	unsigned char orgAttr;
	short yomiNum;
	short romajiNum;
	unsigned short size = 0;
	short pos = 0;
	short num;
	unsigned char attr;
	unsigned char *p;
	short rest;
	unsigned char c;
	unsigned char next;

	while (pos < len) {
		attr = engine->yomiAttr[start + pos];
		num = 0;
		while (pos + ++num < len) {
			if (attr != engine->yomiAttr[start + pos + num])
				break;
		}
		orgAttr = attr;
		if (!(attr & YOMI_FIXED))
			attr = (engine->kanMode & ~YOMI_HIRAGANA) | YOMI_FIXED;
		if ((attr & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA) {
			p = &engine->romaji[engine->romajiPos[start + pos]];
			yomiNum = num;
			if (start + pos + num == engine->yomiLen)
				romajiNum = engine->romajiLen - engine->romajiPos[start + pos];
			else
				romajiNum = engine->romajiPos[start + pos + num] - engine->romajiPos[start + pos];
		} else {
			p = &engine->yomi[start + pos];
		}
		if (!(orgAttr & YOMI_FIXED) && engine->kanMode & YOMI_ALPHA) {
			pos += yomiNum;
			num = romajiNum;
		} else {
			pos += num;
		}
		if (attr & YOMI_HAN) {
			size += num * sizeof(unsigned short);
			if (size > max) {
				if (engine->kanMode & YOMI_ALPHA && !(orgAttr & YOMI_FIXED)) {
					pos = inhc_09_w(yomiNum, pos, max);
					if (pos)
						pos = ProperPos(pos);
					return pos;
				}
				/* NOTE: bug: bytes, not characters: too many are cut, and 0 means that all fit */
				pos -= size - max;
				if (pos)
					pos = ProperPos(pos);
				return pos;
			}
		} else {
			hiragana = 0;
			if (!(attr & (YOMI_KATAKANA | YOMI_ALPHA)))
				hiragana++;
			rest = num;
			do {
				c = *p++;
				next = *p++;
				rest -= 2;
				if (!chkdaku(hiragana, c, next)) {
					p--;
					rest++;
				}
				size += 2;
				if (size > max) {
					if (engine->kanMode & YOMI_ALPHA && !(orgAttr & YOMI_FIXED)) {
						pos = inhc_09_w(yomiNum, pos, max);
						if (pos)
							pos = ProperPos(pos);
						return pos;
					} else {
						pos -= rest + 1;
						if (pos)
							pos = ProperPos(pos);
						return pos;
					}
				}
			} while (rest > 0);
		}
	}
	return 0;
}

/*
 * InHychk_w(): where to cut the last yomiNum characters before pos, that are shown as letters.
 * NOTE: bug: it never ends if it comes to a character without a letter of its own, as a voicing mark: pos stays there.
 * NOTE: bug: the letters are counted from the beginning of the reading: fixed kana before them count as their letters.
 */
short CManager::inhc_09_w(short yomiNum, short pos, short max)
{
	short size;
	short next;

	pos -= yomiNum;
	next = pos;
	while (1) {
		size = engine->romajiPos[pos];
		if (size != -1) {
			size *= 2;
			if (size > max) /* NOTE: bug: the text up to pos is already too long */
				break;
			pos = next;
		}
		next++;
	}
	return pos;
}

/* Returns the last place up to pos that has a letter of its own: a kana is not divided from its mark. */
short CManager::ProperPos(short pos)
{
	while (engine->romajiPos[pos] == -1 && pos > 0)
		pos--;
	return pos;
}

/* These four: a character of UCS-2 in half-width. */
int CManager::IsHanAlphabetW(unsigned short c)
{
	if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
		return 1;
	return 0;
}

int CManager::IsHanNumericalW(unsigned short c)
{
	if (c >= '0' && c <= '9')
		return 1;
	return 0;
}

int CManager::IsHanSignW(unsigned short c)
{
	if ((c >= ' ' && c < '0') || (c > '9' && c < 'A') || (c > 'Z' && c < 'a') || (c > 'z' && c < 0x80)
	    || (c >= UCS_HAN_KUTEN && c <= UCS_HAN_NAKATEN))
		return 1;
	return 0;
}

int CManager::IsHanKatakanaW(unsigned short c)
{
	if (c > UCS_HAN_NAKATEN && c <= UCS_HAN_HANDAKUTEN)
		return 1;
	return 0;
}

/* Gives the characters that are not to be converted their color, in dst: a byte for each byte of the text shown. */
void CManager::katrset(short start, short len, unsigned char *dst)
{
	unsigned short pos = 0;
	unsigned short end;
	short num;
	unsigned char a;
	unsigned char c;
	unsigned char next;
	unsigned char *attr = engine->yomiAttr;
	unsigned char *romaji = 0;
	unsigned char unityAttr[READING_MAX + 1];

	end = start + len;
	if (engine->unityOn && engine->unityReading && len) {
		if (engine->romajiPos[start] != -1)
			romaji = &engine->romaji[engine->romajiPos[start]];
		if (engine->ZenOrHanUnityReadAttr(len, engine->yomi + start, engine->yomiAttr + start,
		        &engine->yomiState[start], romaji, &engine->romajiPos[start], &unityAttr[start], 1))
			attr = unityAttr;
	}
	while (start < end) {
		a = *(attr + start);
		if (!(a & YOMI_FIXED) && a & YOMI_ALPHA) {
			num = engine->romajiPos[start];
			while (engine->romajiPos[++start] == -1)
				;
			num = engine->romajiPos[start] - num;
			pos += (unsigned short)num * 2;
			continue;
		}
		if (!(a & YOMI_HAN)) {
			c = engine->yomi[start++];
			if (start < end)
				next = engine->yomi[start];
			else
				next = 0;
			if (!(a & (YOMI_KATAKANA | YOMI_ALPHA)))
				num = 1;
			else
				num = 0;
			if (chkdaku(num, c, next))
				start++;
		} else {
			start++;
		}
		if (a & YOMI_FIXED) {
			katrsetsub(&dst[pos]);
			katrsetsub(&dst[pos + 1]);
		}
		pos += 2;
	}
}

void CManager::katrsetsub(unsigned char *col)
{
	if (inputState == INPUT_KUGIRI) {
		if (*col == (unsigned char)InputHenCol)
			*col = KoteiCol;
		else
			*col = KoteiBunCol;
	} else if (*col != (unsigned char)KoteiCurCol) {
		if (*col == (unsigned char)InputHenCurCol)
			*col = KoteiCurCol;
		else
			*col = KoteiCol;
	}
}
