/*
 * CAbbrev: the list of the abbreviations, that the user goes through after the one of GetAbbrevFirst(), and how much of
 * one is shown while the reading is typed.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cabbrev.h"
#include "cconvertengine.h"
#include "cdecisionbunsetu.h"
#include "issonant.h"
#include "mstrlen.h"
#include "system.h"

/* a character of the written form of a candidate */
#define KOHO_CHAR(no, i) MAKEWORD(text[koho[no].textPos + (i) * 2], text[koho[no].textPos + (i) * 2 + 1])

static int getStringWidth(const unsigned short *str, int len);
static int getCharWidth(unsigned short c);

void CAbbrev::SetKohoList(int num, HTBL *koho, int max, unsigned char *text, int textMax)
{
	this->koho = koho;
	kohoMax = max;
	this->text = text;
	this->textMax = textMax;
	kohoNum = num;
}

int CAbbrev::GetAbbrevList(const unsigned char *yomi, int yomiLen, const unsigned char *romaji, int romajiLen,
    short *textSize)
{
	int i;
	int no;
	CDecisionBunsetu bunsetu; /* unused, but part of the layout */

	kohoNum = 1;
	this->textSize = *textSize = koho[0].hyokiSize;
	if (!kohoPoint) {
		kohoPoint = new unsigned char[kohoMax];
		if (!kohoPoint)
			return 1;
	}

	unsigned short *const hyoki = new unsigned short[ABBREV_HYOKI_BUF];
	HTBL2 *const word = new HTBL2;
	if (!hyoki || !word)
		return 1;
	if (!(koho[0].hyokiNo & HYOKINO_RIREKI) || yomiLen != this->yomiLen || romajiLen != this->romajiLen) {
		delete[] hyoki;
		delete word;
		return 1;
	}
	if (GetSuffixKanaLen() > 0) {
		yomi += GetSuffixKanaLen();
		yomiLen -= GetSuffixKanaLen();
		if (romajiLen > 0) {
			romaji += GetSuffixKanaLen();
			romajiLen -= GetSuffixKanaLen();
		}
	}

	const int firstKind = ABBREV_HISTORY(koho[0].hyokiNo);
	const int firstNo = ABBREV_NO(koho[0].hyokiNo);

	if (!addKohoList(firstKind, firstNo, hyoki, word))
		goto end;
	if (firstKind && history[0] && bestNo[0] >= 0) {
		if (!addKohoList(0, bestNo[0], hyoki, word))
			goto end;
	}
	for (i = ABBREV_HISTORY_NUM - 1; i >= 0; i--) {
		if (!history[i])
			continue;
		for (no = 0; no >= 0 /* redundant as written */; no++) {
			no = history[i]->SearchByYomiRomaji(yomi, yomiLen, romaji, romajiLen, no,
			    DEC_CMP_HYOKI | DEC_CMP_4);
			if (no < 0)
				break;
			if (i == firstKind && no == firstNo)
				continue;
			if (!addKohoList(i, no, hyoki, word))
				goto end;
		}
	}
end:
	selectKohoList();
	delete word;
	delete[] hyoki;
	*textSize = this->textSize;
	text[this->textSize] = 0;
	*(text + this->textSize + 1) = 0;
	return kohoNum;
}

/* Adds the phrase `no` with those after it, then with one less, and so on. Returns 0 if the list is full. */
int CAbbrev::addKohoList(int kind, int no, unsigned short *hyoki, HTBL2 *word)
{
	int i;
	int num;
	int len;
	CDecisionBunsetu bunsetu;

	len = history[kind]->GetForwardConnectionLen(no, 0);
	if (len <= 0)
		len = 1;

	int pos = -1;

	for (num = len; num > 0; num--) {
		history[kind]->GetDecisionBunsetu(no, &bunsetu); /* redundant as written: nothing reads it */

		int connection = history[kind]->ChkConnectionForward(no, num);
		if (!connection)
			continue;
		if (!getAbbrevKoho(kind, no, num, hyoki, word))
			break;
		if (pos < 0) {
			pos = getKohoPos(kind, no, hyoki, word);
			if (pos <= 0 || kohoNum < pos) /* redundant as written */
				pos = kohoNum;
		}
		if (isSameKohoExist(hyoki, word))
			continue;
		if (!(kohoMax > kohoNum && textMax - 2 > word->hyokiSize + textSize))
			return 0;
		if (pos < kohoNum) {
			copynum((kohoNum - pos) * sizeof(HTBL), &koho[pos], &koho[pos + 1]);
			copynum((kohoNum - pos) * sizeof(kohoPoint[0]), &kohoPoint[pos], &kohoPoint[pos + 1]);
		}
		koho[pos].textPos = textSize;
		koho[pos].hyokiSize = word->hyokiSize;
		for (i = 0; hyoki[i]; i++) {
			text[i * 2 + textSize] = hyoki[i];
			text[i * 2 + textSize + 1] = hyoki[i] >> 8;
		}
		textSize += word->hyokiSize;
		koho[pos].hyokiNo = word->hyokiNo;
		koho[pos].fuzoLen = word->fuzoLen;
		koho[pos].katuGobiLen = word->katuGobiLen;
		koho[pos].cmntLen = 0;
		koho[pos].imiSize = 0;
		koho[pos].bunyaSize = 0;
		koho[pos].kakari = word->kakari;
		koho[pos].route = word->route;
		copynum(sizeof(word->hinsi), word->hinsi, koho[pos].hinsi);
		koho[pos].time = 0;
		kohoPoint[pos] = connection != CONNECTION_JOSI;
		pos++;
		kohoNum++;
	}
	return 1;
}

/* Where to insert a phrase: after the candidates that begin with the same word. */
int CAbbrev::getKohoPos(int kind, int no, const unsigned short *hyoki, const HTBL2 *word)
{
	int i;
	int pos = -1;
	CDecisionBunsetu bunsetu;
	CDecisionBunsetu kohoBunsetu;
	int same = 0;

	if (kohoNum < 2)
		return kohoNum;
	history[kind]->GetDecisionBunsetu(no, &bunsetu);
	for (i = kohoNum - 1; i >= 0;) {
		int found = 0;
		const int kohoKind = ABBREV_HISTORY(koho[i].hyokiNo);
		const int kohoNo = ABBREV_NO(koho[i].hyokiNo);

		history[kohoKind]->GetDecisionBunsetu(kohoNo, &kohoBunsetu);
		if (bunsetu.GetGokanMentionLen() == kohoBunsetu.GetGokanMentionLen()) {
			if (wcharncmp(bunsetu.GetMentionString(), kohoBunsetu.GetMentionString(),
			        bunsetu.GetMentionLen(0))) {
				found = 1;
				same = 1;
				pos = i + 1;
			} else if (wcharncmp(bunsetu.GetGokanMentionString(), kohoBunsetu.GetGokanMentionString(),
			               bunsetu.GetGokanMentionLen())) {
				found = 1;
				if (same)
					break;
				pos = i + 1;
			}
			if (found && pos >= 2 && isHyokiIncludeKoho(hyoki, word, i)) {
				i--;
				continue;
			}
		}
		if (same)
			break;
		if (!found && pos >= 0)
			break;
		/* Goes to the candidates of another phrase. */
		while (--i >= 0) {
			/* NOTE: bug: the bit is never 1: in the second history it stops inside the same phrase. */
			if ((koho[i].hyokiNo & HYOKINO_LRN_KAKARI) != kohoKind || ABBREV_NO(koho[i].hyokiNo) != kohoNo)
				break;
		}
	}
	if (pos >= 0)
		return pos;

	for (i = 0; i < kohoNum; i++) {
		const int kohoKind = ABBREV_HISTORY(koho[i].hyokiNo);
		const int kohoNo = ABBREV_NO(koho[i].hyokiNo);

		if (kind == kohoKind && no == kohoNo + 1) {
			if (i > 0 && history[kohoKind]->ChkConnectionForward(no, 2) > 0)
				return i;
			else
				break;
		}
	}
	return kohoNum;
}

/* Whether the candidate is the beginning of hyoki, that is longer. */
int CAbbrev::isHyokiIncludeKoho(const unsigned short *hyoki, const HTBL2 *word, int no)
{
	if (koho[no].hyokiSize < word->hyokiSize) {
		int i;
		const int len = koho[no].hyokiSize / sizeof(unsigned short);

		for (i = 0; i < len; i++) {
			if (hyoki[i] != KOHO_CHAR(no, i))
				break;
		}
		return i >= len;
	}
	return 0;
}

/* A candidate with the same text takes a point, so that selectKohoList() keeps it. */
int CAbbrev::isSameKohoExist(const unsigned short *hyoki, const HTBL2 *word)
{
	int i, j;
	const int len = mstrlen_w(hyoki);

	for (i = 0; i < kohoNum; i++) {
		if (word->hyokiNo == koho[i].hyokiNo)
			return 1;
		if (koho[i].hyokiSize == len * 2) {
			for (j = 0; hyoki[j]; j++) {
				if (hyoki[j] != KOHO_CHAR(i, j))
					break;
			}
			if (!hyoki[j]) {
				if (kohoPoint)
					kohoPoint[i]++;
				return 1;
			}
		}
	}
	return 0;
}

/* Takes away the candidates whose kohoPoint is 0, but never the first one. */
void CAbbrev::selectKohoList()
{
	int i;

	for (i = 1; i < kohoNum;) {
		if (kohoPoint[i]) {
			i++;
			continue;
		} else {
			int size = koho[i].hyokiSize;
			int j;

			if (koho[i].textPos + size < textSize) {
				copynum(textSize - (koho[i].textPos + size), &text[koho[i].textPos + size],
				    &text[koho[i].textPos]);
				for (j = 0; j < kohoNum; j++) {
					if (i != j && koho[i].textPos < koho[j].textPos)
						koho[j].textPos -= size;
				}
			}
			textSize -= size;
			if (i + 1 < kohoNum) {
				copynum((kohoNum - (i + 1)) * sizeof(HTBL), &koho[i + 1], &koho[i]);
				copynum((kohoNum - (i + 1)) * sizeof(kohoPoint[0]), &kohoPoint[i + 1], &kohoPoint[i]);
			}
			kohoNum--;
		}
	}
}

int CAbbrev::GetNextKohoGroup(int no)
{
	int i;

	if (!koho[0].hyokiNo)
		return no;
	for (i = no + 1; i != no; i++) {
		if (kohoNum <= i) {
			i = 0;
			if (i == no)
				break;
		}
		if (!isSameKohoGroup(no, i))
			break;
	}
	if (i < 0 || i >= kohoNum) /* redundant as written */
		i = no;
	return i;
}

int CAbbrev::GetPrevKohoGroup(int no)
{
	int i;

	if (!koho[0].hyokiNo)
		return no;
	for (i = no - 1; i != no; i--) {
		if (i < 0) {
			i = kohoNum - 1;
			if (i == no)
				break;
		}
		if (!isSameKohoGroup(no, i))
			break;
	}
	if (i != no) {
		/* Goes to the first one of the group. */
		for (; i > 0; i--) {
			if (!isSameKohoGroup(i - 1, i))
				break;
		}
		if (i < 0) /* redundant as written; the same below */
			i = 0;
	}
	if (i < 0 || i >= kohoNum)
		i = no;
	return i;
}

int CAbbrev::isSameKohoGroup(int a, int b)
{
	const int kindA = ABBREV_HISTORY(koho[a].hyokiNo);
	const int noA = ABBREV_NO(koho[a].hyokiNo);
	const int kindB = ABBREV_HISTORY(koho[b].hyokiNo);
	const int noB = ABBREV_NO(koho[b].hyokiNo);
	CDecisionBunsetu bunsetuA;
	CDecisionBunsetu bunsetuB;

	if (kindA == kindB && noA == noB)
		return 1;
	history[kindA]->GetDecisionBunsetu(noA, &bunsetuA);
	history[kindB]->GetDecisionBunsetu(noB, &bunsetuB);
	if (bunsetuA.GetGokanMentionLen() == bunsetuB.GetGokanMentionLen()
	    && wcharncmp(bunsetuA.GetGokanMentionString(), bunsetuB.GetGokanMentionString(),
	        bunsetuA.GetGokanMentionLen()))
		return 1;
	return 0;
}

/*
 * The widths are in half-width columns. What is shown is no wider than the widest candidate, or than widthMin, unless
 * it would become too short.
 */
int CAbbrev::GetAbbrevDecorationShortLen(unsigned short *hyoki, const HTBL2 *word)
{
	const int widthMin = 6;
	int i;
	int len;
	int num;
	int widthMax;
	int width;

	len = mstrlen_w(hyoki);
	num = (word->hyokiNo & DEC_HYOKI_NO_MASK) >> ABBREV_NUM_SHIFT;
	width = getStringWidth(hyoki, bunsetuEnd[num - 1]);
	if (width <= widthMin)
		return len;
	widthMax = getNormalKohoMaxWidth();
	if (widthMax < widthMin)
		widthMax = widthMin;
	if (width <= widthMax)
		return len;

	/* Leaves out the last phrases, but not if what remains is narrower than two full-width characters. */
	while (num > 1) {
		num--;
		width = getStringWidth(hyoki, bunsetuEnd[num - 1]);
		if (width < 2 * sizeof(unsigned short))
			return len;
		len = bunsetuEnd[num - 1];
		if (width <= widthMax)
			break;
	}
	if (widthMax < width) {
		for (i = 0, width = 0; hyoki[i]; i++) {
			width += getCharWidth(hyoki[i]);
			if (widthMax < width)
				break;
		}
		len = i;
	}
	return len;
}

int CAbbrev::getNormalKohoMaxWidth()
{
	int i;
	int max = 0;

	for (i = 0; i < kohoNum; i++) {
		int width = 0;
		int j;

		for (j = 0; j < koho[i].hyokiSize / sizeof(unsigned short); j++) {
			const unsigned short c = KOHO_CHAR(i, j);

			width += getCharWidth(c);
		}
		if (max < width)
			max = width;
	}
	return max;
}

static int getStringWidth(const unsigned short *str, int len)
{
	int width = 0;

	while (len-- > 0)
		width += getCharWidth(*str++);
	return width;
}

/* 2 = full-width */
static int getCharWidth(unsigned short c)
{
	const unsigned long code = UCSToAscii(c, 0);

	if (!HIWORD(code) || (HIWORD(code) & KIND_ZEN))
		return 2;
	else
		return 1;
}
