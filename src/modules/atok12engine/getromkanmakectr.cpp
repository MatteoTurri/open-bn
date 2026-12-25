/*
 * CManager: from the letters that were typed (romaji) to the kana of the reading.
 */

#include "consthin.h"
#include "cmanager.h"
#include "cromakana.h"
#include "kana.h"
#include "mstrlen.h"

/* The length in the argument of RomKanEx(), without ROMKAN_END. */
#define ROMKAN_LEN 0x3FFF

/* How many characters of a reading come from len letters; *used = the letters that they take. */
short CManager::GetRomKanMakeCtr(unsigned char *yomi, unsigned char *attr, short len, short *used)
{
	unsigned char *state;
	unsigned char *dst;
	unsigned char *dstAttr;
	unsigned char *dstState;
	unsigned char *dstPos;
	short num = 0;

	*used = 0;
	state = new unsigned char[READING_MAX + 1];
	if (!state)
		goto end;
	dst = new unsigned char[READING_MAX * 2 + 1];
	if (!dst)
		goto delete_state;
	dstAttr = new unsigned char[READING_MAX * 2 + 1];
	if (!dstAttr)
		goto delete_dst;
	dstState = new unsigned char[READING_MAX * 2 + 1];
	if (!dstState)
		goto delete_attr;
	dstPos = new unsigned char[READING_MAX * 2 + 1];
	if (!dstPos)
		goto delete_dst_state;

	if (len > READING_MAX)
		len = READING_MAX;
	mstring(state, len, 0);
	RomKanEx(yomi, attr, state, len, dst, dstAttr, dstState, &num, used, dstPos);
	if (num > READING_MAX)
		num = READING_MAX;

	delete dstPos; /* an array, without delete[]; the same below */
delete_dst_state:
	delete dstState;
delete_attr:
	delete dstAttr;
delete_dst:
	delete dst;
delete_state:
	delete state;
end:
	return num;
}

/*
 * The kana of len letters, *dstLen of them. *used = the letters that they take: the last ones can wait for the
 * next key, if len is without ROMKAN_END. dstPos[i] = the letter from which the character `i` comes, or
 * ROMAKANAPOS_NONE if it goes with the one before: a voicing mark, or another kana of the same letters.
 */
void CManager::RomKanEx(unsigned char *src, unsigned char *attr, unsigned char *state, short len, unsigned char *dst,
    unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used, unsigned char *dstPos)
{
	unsigned long *pos;
	unsigned long *shift;
	unsigned long flags;
	unsigned long made;
	unsigned long read;
	unsigned long num;
	unsigned char a;
	unsigned char s = 0xFF;
	unsigned char c;
	unsigned long i = 0;
	unsigned long n;

	*dstLen = 0;
	*used = 0;
	*dstPos = 0;
	pos = new unsigned long[READING_MAX + 1];
	if (!pos)
		return;
	if (len & ROMKAN_END)
		flags = ROMATOKANA_END;
	else
		flags = 0;
	if (!romajiBackMode)
		flags |= ROMATOKANA_STOP;
	num = len & ROMKAN_LEN;
	if (num > ROMAJI_MAX)
		num = ROMAJI_MAX;
	shift = new unsigned long[num + 1];

	while (i < num) {
		/* The letters with the same attribute. */
		a = attr[i];
		for (n = 0; n + i < num; n++) {
			if (a != attr[i + n])
				break;
		}
		if ((a & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA || a & YOMI_DIRECT || a & YOMI_TENKEY
		    || engine->kanaInput == 1) {
			for (made = 0; made < n; made++) {
				c = src[i + made];
				if (c < ' ')
					break;
				if (engine->kanaInput == 1 && c >= KANA_KUTEN && c <= KANA_NAKATEN)
					c = CnvKanaKanKutouten(c);
				dst[*dstLen] = c;
				dstAttr[*dstLen] = attr[i + made];
				dstState[*dstLen] = state[i + made];
				dstPos[*dstLen + 1] = i + made + 1;
				if (made && dakschk(dst[*dstLen - 1], dst[*dstLen]))
					dstPos[*dstLen] = ROMAKANAPOS_NONE;
				else if (!made && !i && cursor && dakschk(engine->yomi[cursor - 1], dst[*dstLen])
				    && engine->yomiAttr[cursor - 1] == dstAttr[*dstLen])
					dstPos[*dstLen] = ROMAKANAPOS_NONE;
				if (dst[*dstLen] >= '0' && dst[*dstLen] <= '9')
					dstAttr[*dstLen] |= YOMI_DIGIT;
				(*dstLen)++;
				(*used)++;
			}
			i += n;
		} else {
			/*
			 * NOTE: bug: the shift key is that of the first letters, also when `i` is not 0. It
			 * shows only with a table that uses the shift key.
			 */
			if (shift) {
				for (made = 0; made < n; made++) {
					if (state[made] & YOMISTATE_SHIFT)
						shift[made] = 1;
					else
						shift[made] = 0;
				}
			}
			made = READING_MAX - *dstLen;
			if (n + i < num)
				read = romaKana->RomaToKana((char *)&src[i], (char *)&dst[*dstLen], n, &made, pos,
				    shift, flags | ROMATOKANA_END);
			else
				read = romaKana->RomaToKana((char *)&src[i], (char *)&dst[*dstLen], n, &made, pos,
				    shift, flags);
			if (!romajiBackMode && read != n) {
				/*
				 * What is left, up to the last character that is not a letter, stays as it is.
				 * NOTE: bug: src[*used] is not what is left, but the first letter that was given to
				 * RomaToKana(): "-ka?" gives the kana of "-ka" and another '-'.
				 */
				unsigned char rest;
				unsigned long j;
				unsigned long restLen;

				for (j = 0, restLen = 0; j < n - read; j++) {
					rest = src[*used + j];
					if (rest >= 'A' && rest <= 'Z')
						continue;
					if (rest >= 'a' && rest <= 'z')
						continue;
					restLen = j + 1;
				}
				for (j = 0; j < restLen; j++) {
					dst[*dstLen + made + j] = src[*used + j];
					dstAttr[*dstLen + made + j] = attr[*used + j];
					dstState[*dstLen + made + j] = state[*used + j];
					dstPos[*dstLen + made + j + 1] = dstPos[*dstLen + made + j] + 1;
					pos[j + 1] = j + 1;
				}
				made += restLen;
				read += restLen;
			}
			for (unsigned long k = 0; k < made; k++) {
				if (k && dakschk(dst[*dstLen + k - 1], dst[*dstLen + k])) {
					dstPos[*dstLen + k] = ROMAKANAPOS_NONE;
					dstAttr[*dstLen + k] = a;
					dstState[*dstLen + k] = s;
				} else if (!k && !i && cursor && dakschk(engine->yomi[cursor - 1], dst[0])
				    && engine->yomiAttr[cursor - 1] == a) {
					dstPos[0] = ROMAKANAPOS_NONE;
					dstAttr[0] = a;
					s = engine->yomiState[cursor - 1];
					dstState[0] = s;
				} else if (pos[k] == -1) {
					dstPos[*dstLen + k] = ROMAKANAPOS_NONE;
					dstAttr[*dstLen + k] = a;
					dstState[*dstLen + k] = s;
				} else {
					dstPos[*dstLen + k] = pos[k] + *used;
					a = attr[i + pos[k]];
					s = state[i + pos[k]];
					if (dst[*dstLen + k] >= '0' && dst[*dstLen + k] <= '9')
						a |= YOMI_DIGIT;
					dstAttr[*dstLen + k] = a;
					dstState[*dstLen + k] = s;
				}
			}
			if (made && dakschk(dst[*dstLen + made - 1], dst[*dstLen + made])) /* redundant as written */
				dstPos[*dstLen + made] = ROMAKANAPOS_NONE;
			else if (pos[made] == -1)
				dstPos[*dstLen + made] = ROMAKANAPOS_NONE;
			else
				dstPos[*dstLen + made] = pos[made] + *used;
			*dstLen += made;
			*used += read;
			i += n;
		}
	}
	if (shift)
		delete shift;
	delete pos;
}

/* The sign of a key instead of the Japanese one, if this is not to be given: ATOKMAPMEM::kutouten. */
unsigned char CManager::CnvKanaKanKutouten(unsigned char c)
{
	unsigned char ret = c;

	if (c == KANA_KUTEN && !(mapMem->kutouten & KUTOUTEN_KUTEN))
		ret = '.';
	else if (c == KANA_KAGI_OPEN && !(mapMem->kutouten & KUTOUTEN_KAGI))
		ret = '[';
	else if (c == KANA_KAGI_CLOSE && !(mapMem->kutouten & KUTOUTEN_KAGI))
		ret = ']';
	else if (c == KANA_TOUTEN && !(mapMem->kutouten & KUTOUTEN_TOUTEN))
		ret = ',';
	else if (c == KANA_NAKATEN && !(mapMem->kutouten & KUTOUTEN_NAKAGURO))
		ret = '/';
	return ret;
}
