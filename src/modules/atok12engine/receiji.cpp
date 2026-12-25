/*
 * CAnalysis: the English words (eiji) typed among the kana. Their letters were turned into kana where they could, as
 * "text" into the kana "te" and two letters: if the conversion gives something that looks like a mistake, the letters
 * are taken again and looked for in the dictionaries.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "anltbl.h"
#include "kana.h"
#include "mstrlen.h"
#include "romakana.h"

/* The length of a word. */
const int EIJI_YOMI_MAX = 16;
const int EIJI_YOMI_MIN = 2;

/* The longest word that is looked for after an English one. */
#define EIJI_NEXT_MAX 32

/* Puts the English words in the reading. Returns 1 if there is one. */
int CAnalysis::RecEiji()
{
	short ret;

	if (!engine->eijiOn)
		return 0;
	if (engine->kanMode & YOMI_ALPHA)
		return 0;
	if (engine->yomiLen >= READING_MAX - EIJI_YOMI_MIN)
		return 0;
	tag_ROMAKANA *const work = new tag_ROMAKANA;
	if (!work) {
		ret = 0;
	} else {
		SetIatrbufWork(work);
		ret = RecEijiCore(work);
	}
	delete work;
	return ret;
}

/* Gives each letter the attributes of its kana. */
void CAnalysis::SetIatrbufWork(tag_ROMAKANA *work)
{
	unsigned char attr;
	unsigned char state;
	unsigned char *dstAttr;
	unsigned char *dstState;
	short pos;
	short nextPos;
	short i;
	short j;

	mstring(work->romajiAttr, ROMAJI_MAX + 1, 0);
	mstring(work->romajiState, ROMAJI_MAX + 1, 0);
	pos = engine->romajiPos[0];
	attr = engine->yomiAttr[0];
	state = engine->yomiState[0];
	dstAttr = work->romajiAttr;
	dstState = work->romajiState;
	for (i = 1; i <= engine->yomiLen; i++) {
		if ((nextPos = engine->romajiPos[i]) == -1)
			continue;
		for (j = 0; j < nextPos - pos; j++) {
			*dstAttr++ = attr;
			*dstState++ = state;
		}
		pos = nextPos;
		attr = engine->yomiAttr[i];
		state = engine->yomiState[i];
	}
}

/* Looks for a word from each phrase that has the next likely mistake (jumpPos) near it. Returns 1 if one was found. */
int CAnalysis::RecEijiCore(tag_ROMAKANA *work)
{
	short i;
	short found = 0;

	if (IsEijiChecked(work))
		return 0;
	for (i = 0; i < engine->bunsetuNum; i++) {
		if (recChkStart <= engine->curYomiPos[i])
			break;
	}
	if (engine->bunsetuNum <= i || !RecEijiChkAvail(i))
		return 0;
	for (; i < engine->recChg.bunsetuNum; i++) {
		if (engine->jumpPos < engine->curYomiPos[i] && !RecEijiChkAvail(i))
			return found == 1;
		if (RecIsPossibleEiji(engine->curYomiPos[i])) {
			recDstPos = engine->curYomiPos[i];
			if (RecEijiWordChk(GetEijiYomiLenMin(i), work) == 1) {
				found = 1;
				recDstPos += mstrlen(findYomi);
				/* Goes on from the phrase after the next sign. */
				for (; recDstPos < engine->yomiLen; recDstPos++) {
					if (IsYomiNG(engine->yomi[recDstPos])) {
						for (; i + 1 < engine->recChg.bunsetuNum; i++) {
							if (recDstPos < engine->curYomiPos[i + 1])
								break;
						}
						if (i + 1 < engine->recChg.bunsetuNum && !RecEijiChkAvail(i + 1))
							return 1;
						break;
					}
				}
				if (recDstPos >= engine->yomiLen)
					break;
			}
		}
	}
	if (found == 1)
		return 1;
	recUndone = 0;
	recNum = 0;
	RecSetOrgRecover();
	return 0;
}

/* The shortest word to look for from the phrase `no`, as it can be seen from the phrases; 0 = any length. */
short CAnalysis::GetEijiYomiLenMin(short no)
{
	short len;
	short i;

	len = engine->curYomiPos[no + 1] - engine->curYomiPos[no];
	for (i = no; i < engine->recChg.bunsetuNum && engine->curYomiPos[i] - engine->curYomiPos[no] < EIJI_YOMI_MAX;
	    i++) {
		if (engine->recChg.bunsetu[i].hyokiNo & HYOKINO_NO_TANGO
		    && !(engine->recChg.bunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
			len = engine->curYomiPos[i] - engine->curYomiPos[no];
			if (no == i && i > 0
			    && (IS_ALPHA(engine->yomi[engine->curYomiPos[i]])
			        || engine->yomi[engine->curYomiPos[i]] == KANA_N)
			    && IS_KANA_CODE(engine->yomi[engine->curYomiPos[i] + 1])
			    && engine->recChg.bunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
				if (engine->curYomiPos[i] + 1 < engine->yomiLen
				    && IS_SMALL_KANA(engine->yomi[engine->curYomiPos[i] + 1]))
					len = 0;
				else
					len = EIJI_YOMI_MIN + 1;
				break; /* redundant as written */
			}
			break;
		}
		if (engine->recChg.bunsetu[i].hyokiNo & HYOKINO_SUUSI) {
			len = engine->curYomiPos[i + 1] - engine->curYomiPos[no];
			break;
		}
		/*
		 * NOTE: bug: must be `i`: a mistake in a later phrase is not seen, and words that end before it are
		 * taken too.
		 */
		if (engine->curYomiPos[no] < engine->jumpPos && engine->jumpPos <= engine->curYomiPos[no + 1]) {
			len = engine->jumpPos - engine->curYomiPos[no] + 1;
			break;
		}
	}
	return len;
}

/* Whether the reading is not what the letters give: it has already English words. */
int CAnalysis::IsEijiChecked(tag_ROMAKANA *work)
{
	short len;
	short used;
	int checked;
	short i;

	work->yomiRomajiPos[0] = 0;
	engine->RomaKanaEx(engine->romaji, work->romajiAttr, work->romajiState, engine->romajiLen, work->yomi,
	    work->yomiAttr, work->yomiState, &len, &used, work->yomiRomajiPos, 0);
	for (i = 0; i < len; i++) {
		if (engine->yomi[i] != work->yomi[i])
			break;
	}
	checked = i < len;
	return checked;
}

/* Whether the phrases from `no` on look like a mistake. */
int CAnalysis::RecEijiChkAvail(short no)
{
	if (engine->yomiLen > engine->curYomiPos[engine->bunsetuNum])
		return 0;
	if (engine->bunsetuNum >= BUNSETU_MAX || engine->hyokiSize > HYOKI_SIZE_MAX)
		return 0;
	RecSetOrgCpy(engine->bunsetuNum);
	if (RecJmpMitoEijiChk(no) == 1)
		return 1;
	if (RecJmpMitoNormalChk(no) == 1)
		return 1;
	if (RecJmpShortYomiChk(no) == 1)
		return 1;
	if (RecJmpShortGokanChk(no) == 1)
		return 1;
	return 0;
}

/* Whether the mistake at jumpPos can be in a word that begins at pos: it is not too far, and no sign divides them. */
int CAnalysis::RecIsPossibleEiji(short pos)
{
	short i;

	if (pos <= engine->jumpPos && engine->jumpPos <= pos + EIJI_YOMI_MAX) {
		for (i = pos; i < engine->jumpPos; i++) {
			if (IsYomiNG(engine->yomi[i]))
				return 0;
		}
		return 1;
	}
	return 0;
}

/*
 * Looks for the longest English word whose letters begin at recDstPos, and puts it in the reading; it cannot be shorter
 * than lenMin characters of the reading. Returns 1 if there is one: its reading is findYomi.
 */
int CAnalysis::RecEijiWordChk(short lenMin, tag_ROMAKANA *work)
{
	/* The letters of the word are from `top` to `end`. */
	short top;
	short end;
	short endMin;
	short endMax;
	short i;
	short len;
	short used;
	short pos;
	short j;

	if (engine->yomiLen >= READING_MAX - EIJI_YOMI_MIN)
		return 0;
	if ((top = engine->romajiPos[recDstPos]) == -1)
		return 0;
	if (lenMin == 0) {
		endMin = top;
	} else {
		if (lenMin > EIJI_YOMI_MAX)
			return 0;
		i = recDstPos + (lenMin > 0 ? lenMin - 1 : 0); /* the test is redundant as written */
		for (; i < engine->yomiLen && engine->romajiPos[i] == -1; i++)
			;
		if (i >= engine->yomiLen)
			return 0;
		if ((endMin = engine->romajiPos[i]) == -1) /* redundant as written */
			return 0;
	}
	for (i = recDstPos; i < engine->yomiLen && i < recDstPos + EIJI_YOMI_MAX - 1; i++) {
		if (IsYomiNG(engine->yomi[i]))
			break;
	}
	if (recDstPos >= i)
		return 0;
	while (i < engine->yomiLen && engine->romajiPos[i] == -1)
		i++;
	endMax = i < engine->yomiLen ? engine->romajiPos[i] - 1 : engine->romajiLen - 1;
	if (endMin > endMax)
		return 0;
	for (end = endMax; endMin <= end && end - top + 1 >= EIJI_YOMI_MIN; end--) {
		for (i = top; i <= end; i++) { /* redundant as written */
			if (IsYomiNG(engine->romaji[i]))
				continue;
		}
		/* If the letters end where a kana does, the conversion has already looked for a word there. */
		for (i = 0; i < engine->yomiLen; i++) {
			if (end + 1 == engine->romajiPos[i]
			    && !(end == engine->romajiPos[i - 1] && engine->yomi[i - 1] == KANA_SMALL_TU))
				break;
		}
		if (i < engine->yomiLen || end + 1 == engine->romajiLen)
			continue;
		pos = recDstPos;
		work->yomiRomajiPos[0] = 0;
		engine->RomaKanaEx(&engine->romaji[top], &work->romajiAttr[top], &work->romajiState[top], end - top + 1,
		    findYomi, work->yomiAttr, work->yomiState, &len, &used, work->yomiRomajiPos,
		    recDstPos > 0 ? engine->yomi[recDstPos - 1] : 0);
		if (used + 1 == end - top + 1
		    && (engine->romaji[top + used] == 'n' || engine->romaji[top + used] == 'N')) {
			/* The "n" at the end: a kana if three characters or more, not all kana, are before it. */
			findYomi[len] = engine->romaji[top + used];
			if (len >= 3) {
				for (j = 0; j < len; j++) {
					if (IS_ALPHA(findYomi[j]))
						break;
				}
				if (j < len)
					findYomi[len] = KANA_N;
			}
			work->yomiAttr[len] = work->romajiAttr[top + used];
			work->yomiState[len] = work->romajiState[top + used];
			work->yomiRomajiPos[len++] = used++;
		} else if (used < end - top + 1) {
			RomaKanaEndSet(&engine->romaji[top], &work->romajiAttr[top], &work->romajiState[top],
			    end - top + 1, findYomi, work->yomiAttr, work->yomiState, &len, &used, work->yomiRomajiPos);
		}
		findYomi[len] = 0;
		if (len == 1 || len > EIJI_YOMI_MAX)
			continue;
		/* Two characters must be letters, unless the reading begins with "n", "wo" or a small kana. */
		if (len <= EIJI_YOMI_MIN && (IS_KANA(findYomi[0]) || IS_KANA(findYomi[1]))
		    && (recDstPos || !(findYomi[0] == KANA_N || (findYomi[0] >= KANA_WO && findYomi[0] < KANA_CHOON))))
			continue;
		for (i = 0; i < len; i++) {
			if (work->yomiAttr[i] & YOMI_FIXED)
				break;
		}
		if (i < len)
			continue;
		DicGetInit();
		dicGetCall = DICCALL_BUN_FIRST;
		if (DicGet() == 1) {
			if (!RomaRecover(pos, len, top, end, work))
				continue;
			DicGetInit();
			return 1;
		}
	}
	DicGetInit();
	return 0;
}

/*
 * Puts the word of findYomi at pos in the reading, and after it the kana of the letters that follow it (`end` = its
 * last letter). Returns 0, with the reading as it was, if the user has already taken this correction back, or if the
 * word has two characters and what follows it is no word: IsEijiException().
 */
int CAnalysis::RomaRecover(short pos, short len, short top, short end, tag_ROMAKANA *work)
{
	short restLen;
	short used;
	short i;
	unsigned short yomiLen;

	copynum(yomiLen = engine->yomiLen, engine->yomi, work->yomi);
	copynum(len, findYomi, &engine->yomi[pos]);
	work->yomiRomajiPos[len] = 0;
	engine->RomaKanaEx(&engine->romaji[end + 1], &work->romajiAttr[end + 1], &work->romajiState[end + 1],
	    engine->romajiLen - end - 1, &engine->yomi[pos + len], &work->yomiAttr[len], &work->yomiState[len],
	    &restLen, &used, &work->yomiRomajiPos[len], engine->yomi[pos + (len - 1)]);
	if (used < engine->romajiLen - end - 1)
		RomaKanaEndSet(&engine->romaji[end + 1], &work->romajiAttr[end + 1], &work->romajiState[end + 1],
		    engine->romajiLen - end - 1, &engine->yomi[pos + len], &work->yomiAttr[len], &work->yomiState[len],
		    &restLen, &used, &work->yomiRomajiPos[len]);
	engine->yomi[engine->yomiLen = pos + len + restLen] = 0;
	/* NOTE: bug: nothing stops at RECCHG_MAX words: the next ones are written after the end of recInf. */
	RecSetInf(pos + len - 1 + (recYomiLen - yomiLen), pos + len - 1, RECCHG_EIJI,
	    recYomi[pos + len - 1 + (recYomiLen - yomiLen)], len);
	/* NOTE: bug: must be yomiRomajiPos[len]: `work` begins at the word. IsEijiException() adds pos once more. */
	if (RecOutSearch() != 1
	    || (len <= EIJI_YOMI_MIN && IsEijiException(pos + len, restLen, &work->yomiRomajiPos[pos + len]))) {
		copynum(engine->yomiLen = yomiLen, work->yomi, engine->yomi);
		return 0;
	}
	recNum++;
	for (i = 0; i < len; i++)
		engine->romajiPos[pos + i] =
		    work->yomiRomajiPos[i] == ROMAKANAPOS_NONE ? -1 : work->yomiRomajiPos[i] + top;
	for (i = len; i < len + restLen; i++)
		engine->romajiPos[pos + i] =
		    work->yomiRomajiPos[i] == ROMAKANAPOS_NONE ? -1 : end + 1 + work->yomiRomajiPos[i];
	engine->romajiPos[pos + i] = engine->romajiLen;
	copynum(len + restLen, work->yomiAttr, &engine->yomiAttr[pos]);
	copynum(len + restLen, work->yomiState, &engine->yomiState[pos]);
	SetRomaRecAtr(recDstPos, mstrlen(findYomi));
	ModifyStopTbl(recDstPos + mstrlen(findYomi) + 1);
	return 1;
}

void CAnalysis::RomaKanaEndSet(unsigned char *src, unsigned char *attr, unsigned char *state, short len,
    unsigned char *dst, unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used,
    unsigned char *dstPos)
{
	short i;
	short restLen;
	short restUsed;

	engine->RomaKanaEx(&src[*used], &attr[*used], &state[*used], (len - *used) | ROMKAN_END, &dst[*dstLen],
	    &dstAttr[*dstLen], &dstState[*dstLen], &restLen, &restUsed, &dstPos[*dstLen],
	    *dstLen > 0 ? dst[*dstLen - 1] : 0);
	for (i = *dstLen; i < *dstLen + restLen; i++) {
		if (dstPos[i] != ROMAKANAPOS_NONE)
			dstPos[i] = dstPos[i] + *used;
	}
	*dstLen = *dstLen + restLen;
	*used = *used + restUsed;
	while (*used < len) {
		dst[*dstLen] = src[*used];
		dstAttr[*dstLen] = attr[*used];
		dstState[*dstLen] = state[*used];
		dstPos[*dstLen] = *used;
		(*dstLen)++;
		(*used)++;
	}
}

/*
 * Whether no word begins at pos in the reading, where the English one ends: up to the next sign, and up to len
 * characters. Fewer than three are not examined: 0. romajiPos says where the letters of each character begin.
 */
int CAnalysis::IsEijiException(short pos, short len, const unsigned char *romajiPos)
{
	const short lenMin = 3;
	short i;
	unsigned char c;

	for (i = pos; i < pos + len; i++) {
		c = engine->yomi[i];
		/* The first four: redundant as written. */
		if (c == ',' || c == '.' || c == KANA_TOUTEN || c == KANA_KUTEN || IsYomiNG(c))
			break;
	}
	if ((len = i - pos) > EIJI_NEXT_MAX)
		len = EIJI_NEXT_MAX;
	if (len < lenMin)
		return 0;
	/* NOTE: bug: findYomi had the English word, and RomaRecover() then takes the length of this one for it. */
	copynum(lenMin, &engine->yomi[pos], findYomi);
	for (i = lenMin; i <= len; i++) {
		findYomi[i - 1] = engine->yomi[pos + i - 1];
		findYomi[i] = 0;
		if (romajiPos[pos + i] == ROMAKANAPOS_NONE)
			continue;
		DicGetInit();
		dicGetCall = DICCALL_BUN_FIRST;
		if (DicGet() == 1)
			return 0;
	}
	return 1;
}

/* A sign that cannot be in a word (NG = no good). */
int CAnalysis::IsYomiNG(unsigned char c)
{
	short i;

	for (i = 0; i < MITTABL1_KOSU; i++) {
		if (c == MitTabl1[i])
			return 1;
	}
	for (i = 0; i < MITTABL2_KOSU; i++) {
		if (c == MitTabl2_Kuten[i])
			return 1;
	}
	return 0;
}

/* Marks the characters of an English word: nothing else is corrected there. */
void CAnalysis::SetRomaRecAtr(short pos, short len)
{
	while (len-- > 0)
		recEijiAttr[pos++] = 1;
}

/* Moves the beginnings of the phrases after pos with their characters, if the length of the reading has changed. */
void CAnalysis::ModifyStopTbl(short pos)
{
	short i;
	short j;
	short k;

	if (engine->yomiLen == recYomiLen)
		return;
	i = engine->yomiLen - 1;
	j = recYomiLen - 1;
	while (pos < i) {
		if (engine->yomi[i] != recYomi[j])
			break;
		i--;
		j--;
	}
	/* NOTE: bug: must be curYomiPos: if bunsetuStart is not 0 the last phrases are not moved. */
	for (k = 0; k <= engine->bunsetuNum; k++) {
		if (j < engine->yomiPos[k])
			engine->yomiPos[k] = engine->yomiPos[k] + (i - j);
	}
}
