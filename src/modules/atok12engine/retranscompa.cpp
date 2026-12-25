/*
 * CManager: the client changes the text that is being typed: the string, the phrase that is chosen or where the phrases
 * end. Each can be given for the reading or for the written form (composition), but the ends only for the reading.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "kana.h"
#include "mstrlen.h"

/* What changes: AX of CMCALL_CHANGE_COMPOSITION_A. */
#define COMPOSITION_STRING 0
#define COMPOSITION_ATTR 1
#define COMPOSITION_CLAUSE 2

/* The attribute of each byte. */
#define COMPATTR_TARGET 1 /* the phrase that is chosen */
#define COMPATTR_CONVERTED 2

/* ChkAtrbufSet(): what the attributes are of. */
#define COMPKIND_READING 1
#define COMPKIND_HYOKI 2

/* CX and PTR2 are the reading, BX and PTR1 the written form. AX is 0, or CMAX_ERROR if it cannot be done. */
void CManager::ReTransCompA(_tagATOKCEPACKET *packet, unsigned short kind)
{
	packet->ax = CMAX_ERROR;
	if (status >= STATUS_INPUT && status <= STATUS_CONVERSION) {
		switch (kind) {
		case COMPOSITION_STRING:
			if (packet->bx != 0 || packet->cx != 0) {
				if (inputState >= INPUT_CONVERTED) {
					VlInit();
					inputState = INPUT_NONE;
				} else if (inputState == INPUT_READING) {
					AmriPut();
				}
				if (inputState == INPUT_NONE)
					EditInitProc();
				if (packet->cx != 0)
					packet->ax = SetReadString(packet->cx, (unsigned char *)packet->ptr2);
				else
					packet->ax = SetCompString(packet->bx, (unsigned char *)packet->ptr1);
				if (engine->yomiLen != 0 || inputLen != 0) {
					inputState = INPUT_READING;
					status = STATUS_CONVERSION;
				} else {
					inputState = INPUT_NONE;
					status = STATUS_INPUT;
				}
				SysDisp();
				if (packet->ax != CMAX_ERROR) /* redundant as written */
					packet->ax = 0;
				return;
			}
			break;
		case COMPOSITION_ATTR:
			if (inputState != INPUT_NONE && inputState != INPUT_KUGIRI) {
				if (packet->cx != 0)
					packet->ax = ChgReadAtr(packet->cx, (unsigned char *)packet->ptr2);
				if (packet->bx != 0 && packet->ax == CMAX_ERROR)
					packet->ax = ChgCompAtr(packet->bx, (unsigned char *)packet->ptr1);
			}
			break;
		case COMPOSITION_CLAUSE:
			if (inputState != INPUT_NONE) {
				if (packet->cx != 0)
					packet->ax = ChgReadCls(packet->cx, (int *)packet->ptr2);
				else if (packet->bx != 0)
					packet->ax = ChgCompCls(packet->bx, (int *)packet->ptr1);
			}
			break;
		}
	}
}

void CManager::ReTransCompW(_tagATOKCEPACKET *packet, unsigned short kind)
{}

/* str is a reading: letters, or half-width kana. */
short CManager::SetReadString(short len, unsigned char *str)
{
	unsigned char c; /* a character, and then the attribute of all */
	short i;

	for (i = 0; i < len; i++) {
		c = str[i];
		/* NOTE: bug: 0x7F and 0xA0 pass, but SetStrKana() skips them: an old byte stays in their place */
		if (c < ' ' || (c >= 0x80 && c < 0xA0) || c >= 0xE0)
			return -1;
	}
	if (koteMode)
		c = koteMode | YOMI_FIXED;
	else
		c = engine->kanMode;
	if (c & YOMI_DIRECT || (c & YOMI_FIXED_ALPHA) == YOMI_FIXED_ALPHA)
		i = SetStrAlphabet(len, str, c);
	else
		i = SetStrKana(len, str, c);
	return i;
}

/* The letters stay letters. Returns 0, or -1 if there is no room; the same for the next three. */
short CManager::SetStrAlphabet(short len, unsigned char *str, unsigned char attr)
{
	short i;
	unsigned char c;
	unsigned char charAttr;

	engine->newRomajiPos[0] = 0;
	for (i = 0; i < len; i++) {
		c = str[i];
		if (c >= KANA_KUTEN && c < KANA_WI)
			charAttr = (attr & ~(YOMI_DIRECT | YOMI_ALPHA)) | YOMI_KATAKANA;
		else
			charAttr = attr;
		SetOneChar(c, charAttr, i);
	}
	if (InsKana(newYomi, newYomiAttr, i, inputBuf, engine->newRomajiPos, i))
		return 0;
	else
		return -1;
}

short CManager::SetStrKana(short len, unsigned char *str, unsigned char attr)
{
	unsigned short j;
	short used; /* the letters that became kana, */
	short num;  /* and the kana */
	short i;
	unsigned char c;
	unsigned char charAttr;

	if (engine->kanaInput == 1) {
		/* NOTE: bug: newRomajiPos[0] is not set: RomKanEx() can have left ROMAKANAPOS_NONE there */
		for (i = 0; i < len; i++) {
			c = str[i];
			if (c >= '0' && c <= '9') {
				charAttr = attr | YOMI_DIGIT;
				SetOneChar(c, charAttr, i);
			} else if ((c >= ' ' && c < 0x7F) || (c >= KANA_KUTEN && c < KANA_WI)) {
				SetOneChar(c, attr, i);
			}
		}
		if (InsKana(newYomi, newYomiAttr, len, inputBuf, engine->newRomajiPos, len))
			return 0;
		else
			return -1;
	} else {
		for (i = 0; i < len; i++) {
			c = str[i];
			if ((c >= ' ' && c < 0x7F) || (c >= KANA_KUTEN && c < KANA_WI)) {
				inputAttr[i] = attr;
				inputState2[i] = 0;
				/* NOTE: bug: romajiStart is left out: it can write over letters typed before */
				engine->romajiBuf[i + engine->romajiLen] = c;
			}
		}
		/* NOTE: bug: the new states go over those of the first characters of the reading, in yomiState */
		RomKanEx(str, inputAttr, inputState2, len, newYomi, newYomiAttr, engine->yomiState, &num, &used,
		    engine->newRomajiPos);
		/* The letters that are left wait for the next ones. */
		for (j = used; j < len; j++) {
			inputBuf[j - used] = str[j];
			inputAttr[j - used] = inputAttr[j];
			inputState2[j - used] = inputState2[j];
		}
		inputLen = len - used;
		inputCursor = inputLen;
		engine->newRomajiPos[num] = used;
		if (InsKana(newYomi, newYomiAttr, num, str, engine->newRomajiPos, used))
			return 0;
		else
			return -1;
	}
	return -1; /* redundant as written */
}

short CManager::SetCompString(short len, unsigned char *str)
{
	unsigned char attr;
	short result;

	if (koteMode)
		attr = koteMode | YOMI_FIXED;
	else
		attr = engine->kanMode;
	result = SetStrMention(len, str, attr);
	return result;
}

/* str is in Shift JIS. Its characters become a reading; those that cannot be in one are left out. */
short CManager::SetStrMention(short len, unsigned char *str, unsigned char attr)
{
	short i;
	short num;
	unsigned char c;
	unsigned char c2;
	unsigned short code;
	unsigned char charAttr;

	/* NOTE: bug: newRomajiPos[0] is not set: RomKanEx() can have left ROMAKANAPOS_NONE there */
	for (i = 0, num = 0; i < len; i++) {
		c = str[i];
		if ((c >= 0x80 && c < 0xA0) || c >= 0xE0) {
			if (++i == len)
				break;
			c2 = str[i];
			code = mconve(c * 0x100 + c2);
			code = engine->sconve(code);
			if (code == 0xFFFF) /* it has no half-width form */
				continue;
			c2 = code >> 8; /* the voicing mark, or a space */
			c = code;
			if (c >= '0' && c <= '9') {
				charAttr = (attr & (YOMI_DIRECT | YOMI_KATAKANA | YOMI_HIRAGANA)) | YOMI_DIGIT;
			} else if (c >= ' ' && c < 0x80) {
				charAttr = (attr & YOMI_DIRECT) | YOMI_FIXED | YOMI_ALPHA;
			} else {
				charAttr = attr & (YOMI_FIXED | YOMI_KATAKANA | YOMI_HIRAGANA);
				if (!(charAttr & (YOMI_KATAKANA | YOMI_HIRAGANA)))
					charAttr |= YOMI_KATAKANA;
			}
			SetOneChar(c, charAttr, num);
			num++;
			if (c2 != ' ') {
				SetOneChar(c2, charAttr, num);
				num++;
			}
		} else if (c >= ' ' && c < 0x80) {
			SetOneChar(c, (attr & YOMI_DIRECT) | YOMI_FIXED | YOMI_HAN | YOMI_ALPHA, num);
			num++;
		} else if (c >= KANA_KUTEN && c < KANA_WI) {
			SetOneChar(c, (attr & YOMI_FIXED) | YOMI_HAN | YOMI_KATAKANA, num);
			num++;
		}
	}
	if (InsKana(newYomi, newYomiAttr, num, inputBuf, engine->newRomajiPos, num))
		return 0;
	else
		return -1;
}

/*
 * A character that is its own letter. A long text goes on after the end of inputBuf, on inputAttr and dispText: the
 * first is not in use now, and SysDisp() makes the second one again.
 */
void CManager::SetOneChar(unsigned char c, unsigned char attr, unsigned short no)
{
	if (no > ROMAJI_MAX) /* NOTE: bug: should be >=: newRomajiPos[no + 1] is on yomiStateBuf[0] */
		return;
	newYomi[no] = c;
	newYomiAttr[no] = attr;
	inputBuf[no] = c;
	engine->newRomajiPos[no + 1] = engine->newRomajiPos[no] + 1;
	if (no != 0 && dakschk(newYomi[no - 1], c))
		engine->newRomajiPos[no] = ROMAKANAPOS_NONE;
}

/* Puts characters and their letters at the cursor. Returns 0 if there is no room. */
int CManager::InsKana(unsigned char *yomi, unsigned char *attr, unsigned short len, unsigned char *romaji,
    unsigned char *newPos, unsigned short romajiNum)
{
	int i;
	unsigned short pos;
	unsigned short base;

	if (engine->yomiLen + len > READING_MAX || engine->romajiLen + romajiNum > ROMAJI_MAX
	    || dispSize + len > READING_MAX)
		return 0;
	/* NOTE: bug: yomiStart is left out: with phrases before the reading, the text goes in too early */
	pos = engine->romajiPosBuf[cursor];
	if (cursor < engine->yomiLen) {
		copynum(engine->yomiLen - cursor, &engine->yomiBuf[cursor], &engine->yomiBuf[cursor + len]);
		copynum(engine->yomiLen - cursor, &engine->yomiAttrBuf[cursor], &engine->yomiAttrBuf[cursor + len]);
		copynum(engine->yomiLen - cursor, &engine->yomiStateBuf[cursor], &engine->yomiStateBuf[cursor + len]);
		copynum(engine->romajiLen - pos, &engine->romajiBuf[pos], &engine->romajiBuf[pos + romajiNum]);
		/* NOTE: bug: it moves the positions up to that of the last character, and not the end after it */
		for (i = engine->yomiLen; i >= cursor; i--) {
			if (engine->romajiPosBuf[i - 1] == -1)
				engine->romajiPosBuf[i - 1 + len] = -1;
			else
				engine->romajiPosBuf[i - 1 + len] = engine->romajiPosBuf[i - 1] + romajiNum;
		}
	}
	copynum(len, yomi, &engine->yomiBuf[cursor]);
	copynum(len, attr, &engine->yomiAttrBuf[cursor]);
	mstring(&engine->yomiStateBuf[cursor], len, 0);
	copynum(romajiNum, romaji, &engine->romajiBuf[pos]);
	/*
	 * NOTE: bug: it should be cursor, pos counts the letters: after a kana of two letters the positions of the
	 * new characters go to the wrong places; the same below
	 */
	base = engine->romajiPosBuf[pos];
	for (i = 0; i <= len; i++) {
		if (newPos[i] == ROMAKANAPOS_NONE)
			engine->romajiPosBuf[pos + i] = -1;
		else
			engine->romajiPosBuf[pos + i] = newPos[i] + base;
	}
	engine->yomiLen += len;
	cursor += len;
	engine->romajiLen += romajiNum;
	return 1;
}

/* Chooses the phrase that has COMPATTR_TARGET. 0, or -1 if there is no change. */
short CManager::ChgReadAtr(short len, unsigned char *attr)
{
	short result = -1; /* redundant as written */
	short no;

	if (!SearchBuf_sh(engine->bunsetuStart + engine->bunsetuNum + 1, engine->yomiPos, len - engine->yomiStart))
		return -1;
	no = ChkAtrbufSet(len, attr, COMPKIND_READING);
	if (no == 0)
		return -1;
	if (engine->bunsetuStart + 1 == no)
		return -1;
	MoveCurrentWord(no - 1);
	PreKariSet();
	return 0;
}

short CManager::ChgCompAtr(short len, unsigned char *attr)
{
	unsigned char *attrW;
	short sizeW;
	short result = -1;
	short no;

	attrW = new unsigned char[len * 2];
	if (attrW == 0)
		return -1;
	SetUniTypeAttr(len, attr, &sizeW, attrW);
	if (SearchBuf_sh(engine->bunsetuStart + engine->bunsetuNum + 1, engine->hyokiPos, sizeW - engine->hyokiStart)) {
		no = ChkAtrbufSet(sizeW, attrW, COMPKIND_HYOKI);
		if (no != 0 && engine->bunsetuStart + 1 != no) {
			MoveCurrentWord(no - 1);
			PreKariSet();
			result = 0;
		}
	}
	delete[] attrW;
	return result;
}

/* The place of value in buf, from 1, or 0. */
short CManager::SearchBuf_sh(short num, short *buf, short value)
{
	short i;

	for (i = 0; i < num; i++) {
		if (buf[i] == value)
			return i + 1;
	}
	return 0;
}

/*
 * The phrase that has COMPATTR_TARGET, from 1. 0 if there is none, or if the attributes do not change with the
 * phrases.
 */
short CManager::ChkAtrbufSet(short len, unsigned char *attr, int kind)
{
	short start = 0;
	short end = 0;
	short no;
	short result = 0;
	short i;
	unsigned char now = COMPATTR_CONVERTED;

	for (i = 0; i < len; i++) {
		if (now != attr[i]) {
			now = attr[i];
			/*
			 * NOTE: bug: it should be the number of the phrases, not the length of the text: a place inside
			 * a phrase can be found among old positions; the same below
			 */
			if (kind == COMPKIND_READING)
				no = SearchBuf_sh(engine->yomiLen + engine->yomiStart + 1, engine->yomiPos,
				    i - engine->yomiStart);
			else
				no = SearchBuf_sh(engine->hyokiSize + engine->hyokiStart + 1, engine->hyokiPos,
				    i - engine->hyokiStart);
			if (no != 0) {
				if (start == 0 && now == COMPATTR_TARGET) {
					start = i;
					result = no;
				} else if (end == 0 && now == COMPATTR_CONVERTED) {
					end = i;
				} else {
					return 0;
				}
			} else {
				return 0;
			}
		}
	}
	return result;
}

/* From the attributes of a text in Shift JIS to those of the same text in UCS-2, one for each byte. */
void CManager::SetUniTypeAttr(short len, unsigned char *attr, short *sizeW, unsigned char *attrW)
{
	short no = 0;
	short i = 0;
	short iW = 0;
	unsigned short c;

	while (i < len) {
		c = ((unsigned short *)engine->hyokiBuf)[no++];
		if (c < 0x80 || (c > 0xFF5F && c <= UCS_HAN_HANDAKUTEN)) /* one byte in Shift JIS */
			attrW[iW++] = attr[i];
		else
			attrW[iW++] = attr[i++];
		attrW[iW++] = attr[i++];
	}
	*sizeW = iW;
}

/*
 * clause is where each phrase begins, and the end. Only the first difference counts, and only at the beginning or at
 * the end of the phrase that is chosen: it moves there. Returns 0, or -1 if nothing has changed.
 */
short CManager::ChgReadCls(short len, int *clause)
{
	int i;
	int diff;
	int *now;
	short result = -1;

	if (inputState == INPUT_READING) {
		/* NOTE: bug: clause counts from the beginning of the text, cursor from yomiStart */
		if (engine->yomiLen >= clause[1]) {
			cursor = clause[1];
			kugiriYomiEnd = engine->yomiLen;
			/*
			 * NOTE: bug: should be romajiPos[cursor]: an end after the two kana of "kya" moves on by one;
			 * the same below
			 */
			if (engine->romajiPos[cursor - 1] == -1) {
				cursor++;
				if (engine->romajiPos[cursor - 1] == -1)
					cursor++;
			}
			KgHenProc();
			return 0;
		} else {
			return result;
		}
	}
	/* NOTE: bug: RemakeClsInfo() writes all the phrases that there are, also if they are more than len */
	now = new int[len];
	if (now == 0)
		return result;
	RemakeClsInfo(now);
	for (i = 0; now[i] == clause[i] && i < len; i++)
		;
	if (i >= len) {
		delete[] now;
		return result;
	}
	if (i == engine->bunsetuStart) {
		/* The beginning of this phrase is the end of the one before. */
		if (inputState == INPUT_KUGIRI)
			KgHenProc();
		MoveCurrentWord(engine->bunsetuStart - 1);
	}
	if (i - 1 == engine->bunsetuStart) {
		diff = now[i] - clause[i];
		/* A character that has no letters of its own goes with the one before. */
		if (diff < 0) {
			for (i = 0; i > diff; i--) {
				ToKugiri(0);
				if (engine->romajiPos[cursor - 1] == -1) {
					i--;
					if (engine->romajiPos[cursor - 2] == -1)
						i--;
				}
			}
		} else {
			for (i = 0; i < diff; i++) {
				ToKugiri(1);
				if (engine->romajiPos[cursor + 1] == -1) {
					i++;
					if (engine->romajiPos[cursor + 2] == -1)
						i++;
				}
			}
		}
		KgHenProc();
		result = 0;
	}
	delete[] now;
	return result;
}

/* Not done: always -1. */
short CManager::ChgCompCls(short len, int *clause)
{
	return -1;
}

/* Where each phrase begins in the reading, and the end. */
void CManager::RemakeClsInfo(int *clause)
{
	short i;
	short j;

	clause[0] = 0;
	if (inputState == INPUT_READING) { /* redundant as written */
		clause[1] = engine->yomiLen;
	} else {
		for (i = 0; i < engine->bunsetuStart; i++)
			clause[i + 1] = (short)(engine->yomiPos[i + 1] + engine->yomiStart);
		if (inputState == INPUT_KUGIRI) {
			clause[i + 1] = (short)(cursor + engine->yomiStart);
			i++;
			for (j = 0; j <= engine->bunsetuNum; j++)
				clause[++i] = (short)(engine->curYomiPos[j] + kugiriYomiEnd + engine->yomiStart);
		} else {
			for (j = 1; j <= engine->bunsetuNum; j++)
				clause[++i] = (short)(engine->curYomiPos[j] + engine->yomiStart);
		}
	}
}
