/*
 * CRomaKana and CRomaKanaA: from letters (romaji) to kana, by a table of pairs: the default one, or one of the client.
 * In both the signs of punctuation come and go with the settings.
 */

#include "consthin.h"
#include "cromakana.h"
#include "kana.h"
#include "mstrlen.h"

/* The former kana (wi, we) and the small ka, ke, wa, that Unicode does not have in half-width. */
#define UCS2_FORMER_WI 0x10
#define UCS2_FORMER_WE 0x11
#define UCS2_FORMER_SMALL_KA 0x12
#define UCS2_FORMER_SMALL_KE 0x13
#define UCS2_FORMER_SMALL_WA 0x14

#define UCS2_KANA_DIFF 0x140 /* from KANA_KUTEN down to UCS_HAN_KUTEN, in 16 bits */

#define INDEX_FIRST ' '
#define INDEX_END (INDEX_FIRST + ROMAKANA_INDEX_KOSU)
/* tag_RomaKanaInfo::index */
#define INDEX_NO(index) ((unsigned short)((index) >> 16))
#define INDEX_NUM(index) ((index) & 0xFFFF)
#define INDEX_NO_1 0x10000

/* The strings of the pairs. */
#define SHIFT "\035" /* ROMAMARK_SHIFT */
#define OTHER "\036" /* ROMAMARK_OTHER */
#define STR_KUTEN "\xA1"
#define STR_KAGI_OPEN "\xA2"
#define STR_KAGI_CLOSE "\xA3"
#define STR_TOUTEN "\xA4"
#define STR_NAKATEN "\xA5"
#define STR_SMALL_A "\xA7"
#define STR_SMALL_I "\xA8"
#define STR_SMALL_U "\xA9"
#define STR_SMALL_E "\xAA"
#define STR_SMALL_O "\xAB"
#define STR_SMALL_YA "\xAC"
#define STR_SMALL_YU "\xAD"
#define STR_SMALL_YO "\xAE"
#define STR_SMALL_TU "\xAF"
#define STR_CHOON "\xB0"
#define STR_A "\xB1"
#define STR_I "\xB2"
#define STR_U "\xB3"
#define STR_E "\xB4"
#define STR_O "\xB5"
#define STR_N "\xDD"

CRomaKana::CRomaKana()
{
	info = 0;
}

CRomaKana::~CRomaKana()
{}

int CRomaKana::Init(tag_RomaKanaInfo *info)
{
	if (!info)
		return 0;
	if (info->num > ROMAKANA_PAIR_MAX)
		return 0;
	this->info = info;
	if (info->num == 0) {
		if (info->flags & ROMAKANA_DEFAULT)
			CopyBuffer((unsigned char *)this->info, stRKDefault, sizeof(tag_RomaKanaInfo));
		else
			EraseAll();
	}
	return 1;
}

/* Adds a pair; 0 = no, see error. option: ROMAKANA_OVERWRITE, which no caller gives. */
int CRomaKana::SetRomaConstruction(unsigned short *roma, unsigned long romaLen, unsigned short *kana,
    unsigned long kanaLen, unsigned long option)
{
	int found;
	int i;
	unsigned short c;
	unsigned long n;
	unsigned long no;
	unsigned long pos;

	if (!info) {
		SetError(ROMAKANAERR_NO_TABLE);
		return 0;
	}
	if (romaLen > ROMA_LEN_MAX || kanaLen > KANA_LEN_MAX) {
		SetError(ROMAKANAERR_BAD_LEN);
		return 0;
	}
	if (info->num >= ROMAKANA_PAIR_MAX) {
		SetError(ROMAKANAERR_PAIR_FULL);
		return 0;
	}
	if (info->num) {
		no = info->num - 1;
		n = info->pair[no].pos + info->pair[no].romaLen + info->pair[no].kanaLen;
		if (n + romaLen + kanaLen >= ROMAKANA_TEXT_MAX) {
			SetError(ROMAKANAERR_TEXT_FULL);
			return 0;
		}
	}

	if (option & ROMAKANA_OVERWRITE) {
		unsigned short text[ROMA_LEN_MAX + 1];

		for (n = 1; n <= romaLen; n++) {
			found = SearchKana(roma, n, 0);
			if (found)
				EraseRomaConstruction(roma, n);
		}
		no = foundNo;
		for (n = foundNum; n; n--) {
			pos = info->pair[no + n - 1].pos;
			copynum_w(info->pair[no + n - 1].romaLen, info->text + pos, text);
			EraseRomaConstruction(text, info->pair[no + n - 1].romaLen);
		}
	}

	for (n = 1; n <= romaLen; n++) {
		found = SearchKana(roma, n, 0);
		if (found) {
			if (n == romaLen)
				SetError(ROMAKANAERR_EXISTS);
			else
				SetError(ROMAKANAERR_PREFIX);
			return 0;
		}
	}
	if (foundNum) {
		SetError(ROMAKANAERR_PREFIX);
		return 0;
	}

	/* Makes room for it in the pairs and in the text. */
	if (info->num != foundNo) {
		tag_RomaKanaPair *last;
		unsigned long end;

		pos = info->pair[foundNo].pos;
		last = info->pair + (info->num - 1);
		end = last->pos + last->romaLen + last->kanaLen;
		CopyBuffer((unsigned char *)(info->text + (pos + romaLen + kanaLen)),
		    (unsigned char *)(info->text + pos), (end - pos) * sizeof(info->text[0]));
		for (n = foundNo; n < info->num; n++)
			info->pair[n].pos += romaLen + kanaLen;
		CopyBuffer((unsigned char *)(info->pair + (foundNo + 1)), (unsigned char *)(info->pair + foundNo),
		    (info->num - foundNo) * sizeof(tag_RomaKanaPair));
	} else if (info->num) {
		tag_RomaKanaPair *last = info->pair + (info->num - 1);

		pos = last->pos + last->romaLen + last->kanaLen;
	} else {
		pos = 0;
	}
	CopyBuffer((unsigned char *)(info->text + pos), (unsigned char *)roma, romaLen * sizeof(roma[0]));
	CopyBuffer((unsigned char *)(info->text + (pos + romaLen)), (unsigned char *)kana, kanaLen * sizeof(kana[0]));
	info->pair[foundNo].pos = pos;
	info->pair[foundNo].romaLen = romaLen;
	info->pair[foundNo].kanaLen = kanaLen;
	info->num++;

	if (info->flags & ROMAKANA_IGNORE_CASE) {
		for (n = 0; n < romaLen; n++) {
			c = info->text[pos + n];
			if (c >= 'A' && c <= 'Z')
				info->text[pos + n] = c + SMALL_LETTER;
		}
	}

	c = info->text[pos];
	if (c < INDEX_FIRST) {
		for (i = 0; i < ROMAKANA_INDEX_KOSU; i++)
			info->index[i] += INDEX_NO_1;
	} else if (c >= INDEX_FIRST /* redundant as written */ && c < INDEX_END) {
		info->index[c - INDEX_FIRST]++;
		for (i = c - INDEX_FIRST + 1; i < ROMAKANA_INDEX_KOSU; i++)
			info->index[i] += INDEX_NO_1;
	}
	SetError(ROMAKANAERR_NONE);
	return 1;
}

int CRomaKana::GetRomaConstruction(unsigned short *roma, unsigned long romaLen, unsigned short *kana,
    unsigned long *kanaLen)
{
	tag_RomaKanaPair *pair;

	if (!info)
		return 0;
	if (SearchKana(roma, romaLen, 0)) {
		pair = &info->pair[foundNo];
		if (CopyBuffer((unsigned char *)kana, (unsigned char *)(info->text + (pair->pos + pair->romaLen)),
		        pair->kanaLen * sizeof(kana[0]))) {
			*kanaLen = pair->kanaLen;
			return 1;
		}
	}
	*kanaLen = 0;
	*kana = 0;
	return 0;
}

int CRomaKana::EraseRomaConstruction(unsigned short *roma, unsigned long romaLen)
{
	unsigned long i;
	int found;
	unsigned short c;
	unsigned long pos;

	if (!info)
		return 0;
	if (romaLen > ROMA_LEN_MAX || info->num == 0)
		return 0;
	found = SearchKana(roma, romaLen, 0);
	if (!found)
		return 0;
	info->num--;
	pos = info->pair[foundNo].pos;
	/* NOTE: bug: with just one pair after it nothing moves: the first letter of that one gives the erased kana */
	if (info->num - foundNo != 1) {
		tag_RomaKanaPair *last;
		unsigned long end;
		unsigned long len;

		last = info->pair + info->num;
		end = last->pos + last->romaLen + last->kanaLen;
		len = info->pair[foundNo].romaLen + info->pair[foundNo].kanaLen;
		CopyBuffer((unsigned char *)(info->text + pos), (unsigned char *)(info->text + (pos + len)),
		    (end - pos - len) * sizeof(info->text[0]));
		for (i = foundNo; i < info->num; i++)
			info->pair[i + 1].pos -= len;
		CopyBuffer((unsigned char *)(info->pair + foundNo), (unsigned char *)(info->pair + (foundNo + 1)),
		    (info->num - foundNo) * sizeof(tag_RomaKanaPair));
	}
	info->pair[info->num].pos = 0;

	c = *roma;
	if (c < INDEX_FIRST) {
		for (i = 0; i < ROMAKANA_INDEX_KOSU; i++)
			info->index[i] -= INDEX_NO_1;
	} else if (c >= INDEX_FIRST /* redundant as written */ && c < INDEX_END) {
		info->index[c - INDEX_FIRST]--;
		for (i = c - INDEX_FIRST + 1; i < ROMAKANA_INDEX_KOSU; i++)
			info->index[i] -= INDEX_NO_1;
	}
	return 1;
}

/*
 * Turns the letters into kana and returns how many it has used: the others wait for those that come later. *dstLen =
 * the characters of dst. pos[i] = where the letters of the character `i` begin, or -1 if it goes with the one before;
 * the last one is the end. shift[i] = the letter was typed with the shift key; shift can be 0. options: ROMATOKANA_*
 */
int CRomaKana::RomaToKana(unsigned short *src, unsigned short *dst, unsigned long len, unsigned long *dstLen,
    unsigned long *pos, unsigned long *shift, unsigned long options)
{
	unsigned long from = 0; /* the letters that SearchKana() has seen already, */
	unsigned long n = 1;    /* and those to look for */
	unsigned long start = 0;
	int found;
	unsigned long i;
	unsigned long kanaLen;
	unsigned short c;
	unsigned long done = 0;
	unsigned short text[ROMA_LEN_MAX + 1];
	int copy;
	tag_RomaKanaPair *pair;

	if (!info)
		return 0;
	*dstLen = 0;
	pos[0] = 0;
	while (start + n <= len) {
		found = 0;
		if (shift && shift[start + from] & 1) {
			CopyBuffer((unsigned char *)text, (unsigned char *)(src + start), n * sizeof(src[0]));
			text[n] = text[n - 1];
			text[n - 1] = ROMAMARK_SHIFT;
			found = SearchKana(text, n + 1, 0);
			/* NOTE: bug: then n = 3 looks at the shift of the second letter (only with ROMAMARK_SHIFT) */
			from = 0;
		}
		/* Without the mark the letter gives what it gives without the shift key. */
		if (!found)
			found = SearchKana(src + start, n, from);
		if (found) {
			start += n;
			n = 1;
			from = 0;
			pair = &info->pair[foundNo];
			kanaLen = pair->kanaLen;
			CopyBuffer((unsigned char *)(dst + *dstLen),
			    (unsigned char *)(info->text + (pair->pos + pair->romaLen)), kanaLen * sizeof(dst[0]));
			for (i = 1; i < kanaLen; i++)
				pos[*dstLen + i] = -1;
			*dstLen += kanaLen;
			pos[*dstLen] = start;
			done = start;
		} else if (foundNum && n < ROMA_LEN_MAX) {
			/* Some pairs begin with these letters: one more. */
			n++;
			from++;
		} else {
			/* None: the first letter goes by itself, if a pair with ROMAMARK_OTHER or _DOUBLE says how. */
			copy = 1;
			if (start + 1 < len) {
				c = src[start];
				text[0] = c;
				text[1] = ROMAMARK_OTHER;
				text[2] = src[start + 1];
				if (SearchKana(text, 3, 0)) {
					pos[*dstLen + 1] = start + 1;
					pair = &info->pair[foundNo];
					kanaLen = pair->kanaLen;
					CopyBuffer((unsigned char *)(dst + *dstLen),
					    (unsigned char *)(info->text + (pair->pos + pair->romaLen)),
					    kanaLen * sizeof(dst[0]));
					*dstLen += kanaLen;
					copy = 0;
				} else {
					text[0] = c; /* redundant as written; the same below */
					text[1] = ROMAMARK_OTHER;
					/* "nk" gives the kana "n", and the "k" begins the next one. */
					if (SearchKana(text, 2, 0)) {
						pos[*dstLen + 1] = start + 1;
						pair = &info->pair[foundNo];
						kanaLen = pair->kanaLen;
						CopyBuffer((unsigned char *)(dst + *dstLen),
						    (unsigned char *)(info->text + (pair->pos + pair->romaLen)),
						    kanaLen * sizeof(dst[0]));
						*dstLen += kanaLen;
						copy = 0;
					} else if (c == src[start + 1]
					    || (info->flags & ROMAKANA_IGNORE_CASE
					        && ToSmall(c) == ToSmall(src[start + 1]))) {
						if (options & ROMATOKANA_STOP && len /* redundant as written */) {
							unsigned short c2;
							int j;
							int last;
							int other;

							/*
							 * NOTE: bug: only "kka", "kkkya"... are to pass, but src is
							 * read from its beginning and not from `start`: "kyakka"
							 * stops after "kya".
							 */
							if (len < 3)
								break;
							last = len - 1;
							c2 = ToSmall(src[last]);
							if (c2 != 'a' && c2 != 'e' && c2 != 'i' && c2 != 'o'
							    && c2 != 'u')
								break;
							c2 = ToSmall(c);
							if (len >= 4) {
								last = len - 2;
								other = 0;
								for (j = 2; j < last; j++) {
									if (c2 != ToSmall(src[j])) {
										other = 1;
										break;
									}
								}
								if (other)
									break;
								last = len - 2; /* redundant as written */
								if (c2 != ToSmall(src[last])) {
									text[0] = ToSmall(src[last - 1]);
									text[1] = ToSmall(src[last]);
									text[2] = ToSmall(src[last + 1]);
									if (!SearchKana(text, 3, 0))
										break;
								}
							}
						}
						/* "kk" gives the small "tu", the second "k" begins the next kana. */
						text[0] = c;
						text[1] = ROMAMARK_DOUBLE;
						if (SearchKana(text, 2, 0)) {
							pos[*dstLen + 1] = -1;
							pair = &info->pair[foundNo];
							kanaLen = pair->kanaLen;
							CopyBuffer((unsigned char *)(dst + *dstLen),
							    (unsigned char *)(info->text + (pair->pos + pair->romaLen)),
							    kanaLen * sizeof(dst[0]));
							*dstLen += kanaLen;
							copy = 0;
						}
					}
				}
			}
			if (copy) {
				if (options & ROMATOKANA_STOP) {
					break;
				} else {
					dst[*dstLen] = src[start];
					(*dstLen)++;
					pos[*dstLen] = start + 1;
				}
			}
			start++;
			n = 1;
			from = 0;
			done = start;
		}
	}

	if (options & ROMATOKANA_END && done < len) {
		i = len - done;
		for (kanaLen = 0; kanaLen < i; kanaLen++) {
			dst[*dstLen] = src[done];
			(*dstLen)++;
			done++;
			pos[*dstLen] = done;
		}
		/* An "n" at the end is a kana. */
		c = src[len - 1];
		text[0] = c;
		text[1] = ROMAMARK_OTHER;
		if (SearchKana(text, 2, 0)) {
			(*dstLen)--;
			pair = &info->pair[foundNo];
			kanaLen = pair->kanaLen;
			CopyBuffer((unsigned char *)(dst + *dstLen),
			    (unsigned char *)(info->text + (pair->pos + pair->romaLen)), kanaLen * sizeof(dst[0]));
			*dstLen += kanaLen;
		}
		done = start = len;
	}
	pos[*dstLen] = start;
	dst[*dstLen] = 0;
	return done;
}

int CRomaKana::EraseAll()
{
	unsigned long i;

	if (!info)
		return 0;
	info->num = 0;
	for (i = 0; i < ROMAKANA_INDEX_KOSU; i++)
		info->index[i] = 0;
	info->pair[0].pos = 0;
	return 1;
}

int CRomaKana::GetNumber()
{
	if (!info)
		return 0;
	return info->num;
}

/* Takes the table from its parts. */
int CRomaKana::AddStructFormat(unsigned long num, unsigned long flags, unsigned long *index, tag_RomaKanaPair *pair,
    unsigned short *text)
{
	unsigned long textLen;

	if (!info)
		return 0;
	if (num == 0 || num > ROMAKANA_PAIR_MAX)
		return 0;
	textLen = pair[num - 1].pos + pair[num - 1].romaLen + pair[num - 1].kanaLen;
	if (textLen > ROMAKANA_TEXT_MAX)
		return 0;
	info->num = num;
	info->flags = flags;
	CopyBuffer((unsigned char *)info->index, (unsigned char *)index, sizeof(info->index));
	CopyBuffer((unsigned char *)info->pair, (unsigned char *)pair, num * sizeof(tag_RomaKanaPair));
	CopyBuffer((unsigned char *)info->text, (unsigned char *)text, textLen * sizeof(info->text[0]));
	return 1;
}

/*
 * Narrows foundNo and foundNum to the pairs that begin with these letters. Returns 1 if there is a pair with just
 * these letters: it is foundNo. from: how many of them were already looked for, in the call before.
 */
int CRomaKana::SearchKana(unsigned short *roma, unsigned long len, unsigned long from)
{
	unsigned short c;
	unsigned long j;
	unsigned long i;
	int found;
	unsigned long pos;

	if (len > ROMA_LEN_MAX)
		return 0;
	if (from == 0) {
		foundNo = 0;
		foundNum = info->num;
	}
	for (; from < len; from++) {
		c = roma[from];
		if (info->flags & ROMAKANA_IGNORE_CASE)
			c = ToSmall(c);
		found = 0;
		if (from == 0 && c >= INDEX_FIRST && c < INDEX_END) {
			foundNo = INDEX_NO(info->index[c - INDEX_FIRST]);
			foundNum = INDEX_NUM(info->index[c - INDEX_FIRST]);
			if (!foundNum)
				return 0;
		} else {
			for (i = 0; i < foundNum; i++) {
				pos = info->pair[foundNo + i].pos + from;
				if (c == info->text[pos]) {
					found = 1;
					break;
				}
				if (c < info->text[pos])
					break;
			}
			if (!found) {
				foundNum = 0;
				foundNo += i;
				return 0;
			}
			for (j = i; j < foundNum; j++) {
				pos = info->pair[foundNo + j].pos + from;
				if (c != info->text[pos])
					break;
			}
			foundNo += i;
			foundNum = j - i;
		}
	}
	if (foundNum == 1 && from == info->pair[foundNo].romaLen)
		return 1;
	return 0;
}

unsigned short CRomaKana::ToSmall(unsigned short c)
{
	if (c >= 'A' && c <= 'Z')
		c += SMALL_LETTER;
	return c;
}

int CRomaKana::CopyBuffer(unsigned char *dst, unsigned char *src, unsigned long size)
{
	copynum(size, src, dst);
	return 1;
}

CRomaKanaA::CRomaKanaA()
{}

CRomaKanaA::~CRomaKanaA()
{}

int CRomaKanaA::SetRomaConstruction(char *roma, unsigned long romaLen, char *kana, unsigned long kanaLen,
    unsigned long option)
{
	unsigned short romaW[ROMA_LEN_MAX];
	unsigned short kanaW[KANA_LEN_MAX];
	int result = 0;
	int former = 0;

	if (romaLen > ROMA_LEN_MAX || kanaLen > KANA_LEN_MAX)
		return result;
	if (CheckFormerKana(kana, kanaLen)) {
		former = 1;
		ConvertFormerKana(kana, kanaLen);
	}
	ASCIItoUCS2(romaW, ROMA_LEN_MAX, roma, romaLen);
	ASCIItoUCS2(kanaW, KANA_LEN_MAX, kana, kanaLen);
	result = CRomaKana::SetRomaConstruction(romaW, romaLen, kanaW, kanaLen, option);
	if (result && former)
		info->flags |= ROMAKANA_FORMER;
	return result;
}

int CRomaKanaA::GetRomaConstruction(char *roma, unsigned long romaLen, char *kana, unsigned long *kanaLen)
{
	unsigned short romaW[ROMA_LEN_MAX];
	unsigned short kanaW[KANA_LEN_MAX];
	int result = 0;
	int former = 0; /* unused, but part of the layout */
	unsigned long len;

	if (romaLen > ROMA_LEN_MAX)
		return result;
	ASCIItoUCS2(romaW, ROMA_LEN_MAX, roma, romaLen);
	result = CRomaKana::GetRomaConstruction(romaW, romaLen, kanaW, &len);
	if (result) {
		*kanaLen = UCS2toASCII(kana, KANA_LEN_MAX, kanaW, len);
		if (info->flags & ROMAKANA_FORMER)
			RestoreFormerKana(kana, *kanaLen);
	}
	return result;
}

int CRomaKanaA::EraseRomaConstruction(char *roma, unsigned long romaLen)
{
	unsigned short romaW[ROMA_LEN_MAX];
	int result = 0;
	int former = 0; /* unused, but part of the layout */

	if (romaLen > ROMA_LEN_MAX)
		return result;
	ASCIItoUCS2(romaW, ROMA_LEN_MAX, roma, romaLen);
	result = CRomaKana::EraseRomaConstruction(romaW, romaLen);
	return result;
}

/* As that of CRomaKana; *dstLen is the size of dst before the call. */
int CRomaKanaA::RomaToKana(char *src, char *dst, unsigned long len, unsigned long *dstLen, unsigned long *pos,
    unsigned long *shift, unsigned long options)
{
	unsigned long max;
	unsigned short *srcW = 0; /* redundant as written; the same below */
	unsigned short *dstW = 0;
	int result = 0;
	unsigned long n;

	if (!info)
		return 0;
	max = *dstLen;
	srcW = new unsigned short[len + 1];
	dstW = new unsigned short[max + 1];
	if (srcW && dstW) {
		n = ASCIItoUCS2(srcW, len, src, len);
		srcW[n] = 0;
		result = CRomaKana::RomaToKana(srcW, dstW, len, dstLen, pos, shift, options);
		*dstLen = UCS2toASCII(dst, max, dstW, *dstLen);
		dst[*dstLen] = '\0';
	}
	if (srcW)
		delete[] srcW;
	if (dstW)
		delete[] dstW;
	if (info->flags & ROMAKANA_FORMER)
		RestoreFormerKana(dst, *dstLen);
	return result;
}

int CRomaKanaA::ASCIItoUCS2(unsigned short *dst, unsigned long max, char *src, unsigned long len)
{
	unsigned long i = 0; /* redundant as written */
	unsigned short w;
	unsigned char c;

	for (i = 0; i < len && i < max; i++) {
		c = src[i];
		if (c >= KANA_KUTEN && c <= KANA_HANDAKUTEN)
			w = c - UCS2_KANA_DIFF;
		else
			w = c;
		dst[i] = w;
	}
	return i;
}

int CRomaKanaA::UCS2toASCII(char *dst, unsigned long max, unsigned short *src, unsigned long len)
{
	unsigned long i = 0; /* redundant as written */
	unsigned short w;
	unsigned char c;

	for (i = 0; i < max && i < len; i++) {
		w = src[i];
		if (w >= UCS_HAN_KUTEN && w <= UCS_HAN_HANDAKUTEN)
			c = w + UCS2_KANA_DIFF;
		else
			c = w;
		dst[i] = c;
	}
	return i;
}

/* Whether there is a former kana. */
int CRomaKanaA::CheckFormerKana(char *str, unsigned long len)
{
	unsigned long i = 0;
	int found = 0;

	for (; i < len; i++) {
		if ((unsigned char)str[i] >= KANA_WI && (unsigned char)str[i] <= KANA_SMALL_WA) {
			found = 1;
			break;
		}
	}
	return found;
}

int CRomaKanaA::CheckFormerKana2(unsigned short *str, unsigned long len)
{
	unsigned long i = 0;
	int found = 0;

	for (; i < len; i++) {
		if (str[i] >= UCS2_FORMER_WI && str[i] <= UCS2_FORMER_SMALL_WA) {
			found = 1;
			break;
		}
	}
	return found;
}

/* The former kana get the codes that they have in the table. */
int CRomaKanaA::ConvertFormerKana(char *str, unsigned long len)
{
	unsigned long i;

	for (i = 0; i < len; i++) {
		if ((unsigned char)str[i] >= KANA_WI && (unsigned char)str[i] <= KANA_SMALL_WA) {
			switch ((unsigned char)str[i]) {
			case KANA_WI:
				str[i] = UCS2_FORMER_WI;
				break;
			case KANA_WE:
				str[i] = UCS2_FORMER_WE;
				break;
			case KANA_SMALL_KA:
				str[i] = UCS2_FORMER_SMALL_KA;
				break;
			case KANA_SMALL_KE:
				str[i] = UCS2_FORMER_SMALL_KE;
				break;
			case KANA_SMALL_WA:
				str[i] = UCS2_FORMER_SMALL_WA;
				break;
			}
		}
	}
	return 1;
}

int CRomaKanaA::RestoreFormerKana(char *str, unsigned long len)
{
	unsigned long i;

	for (i = 0; i < len; i++) {
		if ((unsigned char)str[i] >= UCS2_FORMER_WI && (unsigned char)str[i] <= UCS2_FORMER_SMALL_WA) {
			switch ((unsigned char)str[i]) {
			case UCS2_FORMER_WI:
				str[i] = KANA_WI;
				break;
			case UCS2_FORMER_WE:
				str[i] = KANA_WE;
				break;
			case UCS2_FORMER_SMALL_KA:
				str[i] = KANA_SMALL_KA;
				break;
			case UCS2_FORMER_SMALL_KE:
				str[i] = KANA_SMALL_KE;
				break;
			case UCS2_FORMER_SMALL_WA:
				str[i] = KANA_SMALL_WA;
				break;
			}
		}
	}
	return 1;
}

/* Adds the pairs of a table of the older format; nothing calls it. */
int CRomaKanaA::AddOldStruct(RMKN_TBL *tbl)
{
	unsigned long n;
	unsigned long row;
	unsigned long romaLen;
	unsigned long kanaLen;
	unsigned short w;
	char roma[8];
	char kana[8];
	char smallTu;
	char c;
	char c2;
	char c3;

	SetRomaConstruction("a", 1, STR_A, 1, 0);
	SetRomaConstruction("i", 1, STR_I, 1, 0);
	SetRomaConstruction("u", 1, STR_U, 1, 0);
	SetRomaConstruction("e", 1, STR_E, 1, 0);
	SetRomaConstruction("o", 1, STR_O, 1, 0);
	SetRomaConstruction("n" OTHER, 2, STR_N, 1, 0);
	SetRomaConstruction("n'", 2, STR_N, 1, 0);
	SetRomaConstruction("nn", 2, STR_N, 1, 0);
	SetRomaConstruction("-", 1, STR_CHOON, 1, 0);

	for (n = 1; tbl[n].roma != 0xFFFF && tbl[n].roma != 0; n++) {
		w = tbl[n].roma;
		c = (w & RMKNROMA_FIRST) >> 10;
		c2 = (w & RMKNROMA_SECOND) >> 5;
		c3 = w & RMKNROMA_THIRD;
		roma[0] = c + ('a' - 1);
		roma[1] = ROMAMARK_DOUBLE;
		roma[2] = '\0';
		if (w & RMKNROMA_DOUBLE)
			SetRomaConstruction(roma, 2, STR_SMALL_TU, 1, 0);
		romaLen = 2;
		if (c2) {
			roma[1] = c2 + ('a' - 1);
			romaLen++;
			if (c3) {
				roma[2] = c3 + ('a' - 1);
				romaLen++;
			}
		}

		w = tbl[n].small;
		if (w & RMKNSMALL_TU)
			smallTu = KANA_SMALL_TU;
		else
			smallTu = 0;
		for (row = 0; row < RMKN_ROW_KOSU; row++) {
			c3 = tbl[n].kana[row];
			c = c3 & RMKNKANA_CODE;
			if (c) {
				/* From here on `c` is the kana, c2 its mark, c3 the small kana after it. */
				if (c3 & RMKNKANA_DAKUTEN) {
					c2 = KANA_DAKUTEN;
					/* The last codes are not in the order of the kana; the same below. */
					switch (c) {
					case 0x30:
						c = KANA_WI;
						break;
					case 0x31:
						c = KANA_WE;
						break;
					case 0x32:
						c = KANA_SMALL_KA;
						break;
					case 0x33:
						c = KANA_SMALL_KE;
						break;
					case 0x34:
						c = KANA_SMALL_WA;
						break;
					case 0x35:
						c = KANA_WO;
						break;
					case 0x36:
						c = KANA_HA;
						c2 = KANA_HANDAKUTEN;
						break;
					case 0x37:
						c = KANA_HI;
						c2 = KANA_HANDAKUTEN;
						break;
					case 0x38:
						c = KANA_FU;
						c2 = KANA_HANDAKUTEN;
						break;
					case 0x39:
						c = KANA_HE;
						c2 = KANA_HANDAKUTEN;
						break;
					case 0x3A:
						c = KANA_HO;
						c2 = KANA_HANDAKUTEN;
						break;
					default:
						c += KANA_A - 1;
						break;
					}
				} else {
					c2 = 0;
					switch (c) {
					case 0x3B:
						c = KANA_WI;
						break;
					case 0x3C:
						c = KANA_WE;
						break;
					case 0x3D:
						c = KANA_SMALL_KA;
						break;
					case 0x3E:
						c = KANA_SMALL_KE;
						break;
					case 0x3F:
						c = KANA_SMALL_WA;
						break;
					default:
						c += KANA_WO - 1;
						break;
					}
				}
				if (c3 & RMKNKANA_SMALL) {
					c3 = (w >> (row * 3)) & 7;
					c3 += KANA_SMALL_A;
				} else {
					c3 = 0;
				}

				kanaLen = 0;
				if (smallTu)
					kana[kanaLen++] = smallTu;
				if (c)
					kana[kanaLen++] = c;
				if (c2)
					kana[kanaLen++] = c2;
				if (c3)
					kana[kanaLen++] = c3;
				kana[kanaLen] = '\0';
				switch (row) {
				case 0:
					roma[romaLen - 1] = 'a';
					break;
				case 1:
					roma[romaLen - 1] = 'i';
					break;
				case 2:
					roma[romaLen - 1] = 'u';
					break;
				case 3:
					roma[romaLen - 1] = 'e';
					break;
				case 4:
					roma[romaLen - 1] = 'o';
					break;
				}
				roma[romaLen] = '\0';
				SetRomaConstruction(roma, romaLen, kana, kanaLen, 0);
			}
		}
	}
	return 1;
}

/* Leaves in the table only these signs of punctuation: the other keys give their own character. */
int CRomaKanaA::AddOldKutouten(unsigned char kinds)
{
	EraseRomaConstruction(".", 1);
	EraseRomaConstruction(",", 1);
	EraseRomaConstruction("[", 1);
	EraseRomaConstruction("]", 1);
	EraseRomaConstruction("/", 1);
	if (kinds & KUTOUTEN_TOUTEN)
		SetRomaConstruction(",", 1, STR_TOUTEN, 1, 0);
	if (kinds & KUTOUTEN_KUTEN)
		SetRomaConstruction(".", 1, STR_KUTEN, 1, 0);
	if (kinds & KUTOUTEN_KAGI) {
		SetRomaConstruction("[", 1, STR_KAGI_OPEN, 1, 0);
		SetRomaConstruction("]", 1, STR_KAGI_CLOSE, 1, 0);
	}
	if (kinds & KUTOUTEN_NAKAGURO)
		SetRomaConstruction("/", 1, STR_NAKATEN, 1, 0);
	return 1;
}

/* The rules that are not there are taken away; nothing calls it. */
int CRomaKanaA::AddOldRule(unsigned short nRules, unsigned short choonRules, unsigned short smallRules)
{
	if (nRules & ROMARULE_N_MN)
		SetRomaConstruction("mn", 2, STR_N, 1, 0);
	else
		EraseRomaConstruction("mn", 2);
	if (nRules & ROMARULE_N_M_B)
		SetRomaConstruction("m" OTHER "b", 3, STR_N, 1, 0);
	else
		EraseRomaConstruction("m" OTHER "b", 3);
	if (nRules & ROMARULE_N_M_M)
		SetRomaConstruction("m" OTHER "m", 3, STR_N, 1, 0);
	else
		EraseRomaConstruction("m" OTHER "m", 3);
	if (nRules & ROMARULE_N_M_P)
		SetRomaConstruction("m" OTHER "p", 3, STR_N, 1, 0);
	else
		EraseRomaConstruction("m" OTHER "p", 3);
	if (nRules & ROMARULE_N_N_HYPHEN)
		SetRomaConstruction("n-", 2, STR_N, 1, 0);
	else
		EraseRomaConstruction("n-", 2);
	if (nRules & ROMARULE_N_SEMICOLON)
		SetRomaConstruction(";", 1, STR_N, 1, 0);
	else
		EraseRomaConstruction(";", 1);

	if (choonRules & ROMARULE_CHOON_X)
		SetRomaConstruction("x", 1, STR_CHOON, 1, 0);
	else
		EraseRomaConstruction("x", 1);
	if (choonRules & ROMARULE_CHOON_YEN)
		SetRomaConstruction("\\", 1, STR_CHOON, 1, 0);
	else
		EraseRomaConstruction("\\", 1);
	if (choonRules & ROMARULE_CHOON_CARET)
		SetRomaConstruction("^", 1, STR_CHOON, 1, 0);
	else
		EraseRomaConstruction("^", 1);

	if (smallRules & ROMARULE_SMALL_VOWEL) {
		SetRomaConstruction(SHIFT "a", 2, STR_SMALL_A, 1, 0);
		SetRomaConstruction(SHIFT "i", 2, STR_SMALL_I, 1, 0);
		SetRomaConstruction(SHIFT "u", 2, STR_SMALL_U, 1, 0);
		SetRomaConstruction(SHIFT "e", 2, STR_SMALL_E, 1, 0);
		SetRomaConstruction(SHIFT "o", 2, STR_SMALL_O, 1, 0);
	} else {
		EraseRomaConstruction(SHIFT "a", 2);
		EraseRomaConstruction(SHIFT "i", 2);
		EraseRomaConstruction(SHIFT "u", 2);
		EraseRomaConstruction(SHIFT "e", 2);
		EraseRomaConstruction(SHIFT "o", 2);
	}
	if (smallRules & ROMARULE_SMALL_YA) {
		SetRomaConstruction("y" SHIFT "a", 3, STR_SMALL_YA, 1, 0);
		SetRomaConstruction("y" SHIFT "i", 3, STR_SMALL_I, 1, 0);
		SetRomaConstruction("y" SHIFT "u", 3, STR_SMALL_YU, 1, 0);
		SetRomaConstruction("y" SHIFT "e", 3, STR_SMALL_E, 1, 0);
		SetRomaConstruction("y" SHIFT "o", 3, STR_SMALL_YO, 1, 0);
	} else {
		EraseRomaConstruction("y" SHIFT "a", 3);
		EraseRomaConstruction("y" SHIFT "i", 3);
		EraseRomaConstruction("y" SHIFT "u", 3);
		EraseRomaConstruction("y" SHIFT "e", 3);
		EraseRomaConstruction("y" SHIFT "o", 3);
	}
	if (smallRules & ROMARULE_SMALL_TU)
		SetRomaConstruction("t" SHIFT "u", 3, STR_SMALL_TU, 1, 0);
	else
		EraseRomaConstruction("t" SHIFT "u", 3);
	if (smallRules & ROMARULE_SMALL_TU_Z)
		SetRomaConstruction(SHIFT "z", 2, STR_SMALL_TU, 1, 0);
	else
		EraseRomaConstruction(SHIFT "z", 2);
	return 1;
}
