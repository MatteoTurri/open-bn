/*
 * CAbbrev: chooses the best abbreviation, among the phrases of the histories whose reading begins with the one that was
 * typed, and joins to it the phrases that were decided after it.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cabbrev.h"
#include "cconvertengine.h"
#include "cdecisionbunsetu.h"
#include "hinsianl.h"
#include "issonant.h"
#include "kana.h"
#include "mstrlen.h"

/* How many points less than the best phrase so far are enough for the one that was decided right before it. */
#define CONTINUED_POINT 2

#define PREKAKU_HYOKI_MAX 80

#define IS_SUFFIX(c) \
	((c) == KANA_KUTEN || (c) == KANA_TOUTEN || (c) == '.' || (c) == ',' || (c) == '?' || (c) == '!')

/* a suffix or a counter, and not also a noun */
#define IS_SETSUBIGO(hinsi) \
	(((hinsi)[HINANL_POS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) \
	    && !((hinsi)[HINANL_POS_MEISHI] & ANLHIN_MEISHI_FUTSU))

/* Whether the first n characters are the same. */
static int charncmp(const unsigned char *a, const unsigned char *b, int n)
{
	while (n > 0 && *a == *b) {
		a++;
		b++;
		n--;
	}
	return n == 0;
}

int wcharncmp(const unsigned short *a, const unsigned short *b, int n)
{
	while (n > 0 && *a == *b) {
		a++;
		b++;
		n--;
	}
	return n == 0;
}

CAbbrev::CAbbrev(CConvertEngine *engine, CDecisionHistory *history, CDecisionHistory *history2)
{
	int i;

	this->engine = engine;
	this->history[0] = history;
	this->history[1] = history2;
	koho = 0;
	kohoMax = 0;
	kohoNum = 0;
	text = 0;
	textMax = 0;
	textSize = 0;
	for (i = 0; i < ABBREV_HISTORY_NUM; i++) {
		bestNo[i] = -1;
		bestValue[i] = 0;
	}
	kohoPoint = 0;
	suffixMentionLen = 0;
	suffixKanaLen = 0;
	suffixMention = 0;
}

CAbbrev::~CAbbrev()
{
	delete[] kohoPoint;
	delete[] suffixMention;
}

void CAbbrev::SetAbbrevMode(int caseFold, int dakutenYure)
{
	CDecisionBunsetu::SetCaseFold(caseFold);
	CDecisionBunsetu::SetDakutenYure(dakutenYure);
}

void CAbbrev::SetPreKaku(const CAT_PRE *preKaku, unsigned char preKakari)
{
	this->preKaku = preKaku;
	this->preKakari = preKakari;
}

int CAbbrev::GetAbbrevFirst(const unsigned char *yomi, int yomiLen, const unsigned char *romaji, int romajiLen,
    unsigned short *dst, HTBL2 *dstWord, int next)
{
	int i;
	int result = 0;
	int kind;
	int no;
	unsigned long value;
	unsigned long max = 0; /* redundant as written; the same below */
	int maxNo = -1;
	CDecisionBunsetu bunsetu; /* unused, but part of the layout */
	int found = 0;

	if (yomiLen == 0 || yomiLen == ABBREV_YOMI_MAX)
		return 0;
	this->yomi = yomi;
	this->yomiLen = yomiLen;
	this->romaji = romaji;
	this->romajiLen = romajiLen;
	if (!setAbbrevSuffix())
		return 0;
	yomi += suffixKanaLen;
	yomiLen -= suffixKanaLen;
	romaji += suffixKanaLen;
	romajiLen -= suffixKanaLen;

	unsigned short *const hyoki = dst ? dst : new unsigned short[ABBREV_HYOKI_BUF];
	if (!hyoki)
		return 0;
	HTBL2 *const word = dstWord ? dstWord : new HTBL2;
	if (!word)
		return 0;

	for (i = 0; i < ABBREV_HISTORY_NUM; i++) {
		bestNo[i] = -1;
		bestValue[i] = 0;
	}
	for (kind = 0; kind < ABBREV_HISTORY_NUM; kind++) {
		max = 0;
		maxNo = -1;
		if (!history[kind])
			continue;
		for (no = 0; no >= 0 /* redundant as written */ && no <= DEC_BUNSETU_NO_MAX; no++) {
			no = history[kind]->SearchByYomiRomaji(yomi, yomiLen, romaji, romajiLen, no,
			    DEC_CMP_HYOKI | DEC_CMP_4);
			if (no >= 0 && no <= DEC_BUNSETU_NO_MAX) {
				if (!found)
					found |= chkValidAbbrevKoho(kind, no, next, hyoki, word);
				value = getEvalValueAt(kind, no);

				const int continued = no == maxNo + 1
				    && (max & ~ABBREV_EVAL_NO_MASK)
				        <= (value & ~ABBREV_EVAL_NO_MASK) + (CONTINUED_POINT << ABBREV_EVAL_POINT_SHIFT)
				    && history[kind]->ChkConnectionForward(no, 2) > 0;

				if (max < value || continued) {
					if (continued)
						found = 1;
					maxNo = no;
					max = value;
					if (found && value >= ABBREV_EVAL_KYOKI)
						break;
				}
			} else {
				break;
			}
		}
		bestNo[kind] = maxNo;
		bestValue[kind] = max;
		if (kind == 0 && max >= ABBREV_EVAL_KYOKI)
			break;
	}

	int best = -1;

	/* NOTE: bug: max stays 0, so a phrase of the second history wins even with a lower value. */
	max = 0;
	for (i = 0; i < ABBREV_HISTORY_NUM; i++) {
		if (bestNo[i] >= 0 && max <= bestValue[i])
			best = i;
	}
	if (found) {
		int num;

		maxNo = bestNo[best];
		num = history[best]->GetForwardConnectionLen(maxNo, 0);
		if (num <= 0)
			num = 1;
		if (getAbbrevKoho(best, maxNo, num, hyoki, word)) {
			if (!dst && !dstWord)
				outAbbrevKoho(hyoki, word);
			result = 1;
		}
	}
	if (!dstWord)
		delete word;
	if (!dst)
		delete[] hyoki;
	if (found) /* redundant as written */
		return result;
	else
		return 0;
}

/*
 * Whole words score more than particles, suffixes, counters and single kanji. Those of the second history are in a
 * higher class, but not with DEC_KUGIRI_1. For the others what is before the reading counts, too: a counter is good
 * after a numeral, and bad after a prefix.
 */
unsigned long CAbbrev::getEvalValueAt(int kind, int no)
{
	unsigned long value;
	CDecisionBunsetu bunsetu;

	if (no > DEC_BUNSETU_NO_MAX) /* redundant as written */
		return 0;
	if (!history[kind]->GetDecisionBunsetu(no, &bunsetu))
		return 0;
	value = ABBREV_EVAL_NO_MASK - (no & ABBREV_EVAL_NO_MASK);

	int point = 7;
	unsigned char hinsi[HINSI_SIZE];

	bunsetu.GetHinsi(hinsi);
	if (kind == 1 && bunsetu.GetKugiriInfo() != DEC_KUGIRI_1) {
		if (IS_SETSUBIGO(hinsi) || bunsetu.IsJosi(hinsi))
			point -= 4;
		else
			value = (1 << ABBREV_EVAL_CLASS_SHIFT) + ABBREV_EVAL_NO_MASK - (no & ABBREV_EVAL_NO_MASK);
	} else {
		if (bunsetu.GetKanaLen(0) < 3)
			point--;
		if (yomiLen == bunsetu.GetKanaLen(0))
			point--;
		if (preKaku) {
			if (preKakari == KAKARI_MEISHI_2) {
				if (IS_SETSUBIGO(hinsi))
					point -= 4;
			} else if (preKakari == KAKARI_SUUSI) {
				if (hinsi[HINANL_POS_MEISHI] & ANLHIN_JOSUSHI)
					point += 4;
			} else if (preKakari == KAKARI_TO || preKakari == KAKARI_RENYOU_JOSI
			    || preKakari == KAKARI_RENYOU) {
				if (IS_YOGEN(hinsi) && !(hinsi[HINANL_POS_MEISHI] & ANLHIN_MEISHI_SAHEN))
					point += 2;
			} else if (preKakari == KAKARI_SETTOGO) {
				if ((hinsi[HINANL_POS_MEISHI]
				        & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI | ANLHIN_SETTOGO | ANLHIN_KANSUSHI))
				    && !(hinsi[HINANL_POS_MEISHI] & ANLHIN_MEISHI_FUTSU))
					point -= 4;
			}
		}
		if (!hinsi[HINANL_POS_MEISHI] && !(hinsi[HINANL_POS_FUKUSHI] & ANLHIN_FUKUSHI)
		    && !(hinsi[HINANL_POS_FUKUSHI] & ANLHIN_KEIDO_TARI))
			point--;
		if (IS_YOGEN(hinsi) && !hinsi[HINANL_POS_MEISHI] && !(hinsi[HINANL_POS_FUKUSHI] & ANLHIN_FUKUSHI)
		    && !(hinsi[HINANL_POS_FUKUSHI] & ANLHIN_KEIDO_TARI)
		    && !(hinsi[HINANL_POS_FUKUSHI]
		        & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI)))
			point--;
		if (bunsetu.IsJosi(hinsi)) {
			if (preKaku
			    && (preKakari == KAKARI_SUUSI || preKakari == KAKARI_MEISHI
			        || preKakari == KAKARI_SETSUBIGO))
				point -= 2;
			else
				point -= 8;
		}
		if (IS_SETSUBIGO(hinsi))
			point -= 2;
		if (hinsi[HINANL_POS_FUKUSHI] & ANLHIN_TANKANJI)
			point -= 2;
	}
	if (point < 0)
		point = 0;
	else if (point > ABBREV_EVAL_POINT_MAX)
		point = ABBREV_EVAL_POINT_MAX;
	value |= (point << ABBREV_EVAL_POINT_SHIFT) & ABBREV_EVAL_POINT_MASK;
	if (chkPreKakuKyoki(kind, no, &bunsetu))
		value |= ABBREV_EVAL_KYOKI;
	return value;
}

/* 1 = the user has already decided this phrase after the same one that is before the reading now */
int CAbbrev::chkPreKakuKyoki(int kind, int no, CDecisionBunsetu *bunsetu)
{
	int result = 0;
	int same = 0;
	int i;
	unsigned char hinsi[HINSI_SIZE];
	const int kugiri = bunsetu->GetKugiriInfo();
	const unsigned char last = preKaku ? preKaku->yomi[preKaku->yomiLen - 1] : 0;

	if (suffixKanaLen > 0)
		return 0;
	if (preKaku && (IS_KANA_CODE(last) || IS_ALPHA(last) || IS_DIGIT(last))
	    && ((kugiri == DEC_KUGIRI_NO_FUZO && bunsetu->GetKanaLen(0) > 0) || kugiri == DEC_KUGIRI_1
	        || kugiri == DEC_KUGIRI_2)
	    && history[kind]->GetDecisionBunsetu(no + 1, bunsetu)) {
		unsigned short *const hyoki = new unsigned short[PREKAKU_HYOKI_MAX];

		for (i = 0; i < preKaku->hyokiSize / sizeof(unsigned short); i++)
			hyoki[i] = ((const unsigned char *)preKaku->hyoki)[i * 2]
			    | (((const unsigned char *)preKaku->hyoki)[i * 2 + 1] << 8);
		bunsetu->GetHinsi(hinsi);
		if (bunsetu->IsJosi(hinsi)) {
			/* The attached words of preKaku are a phrase of the history: the word is before them. */
			if (bunsetu->GetKugiriInfo() != DEC_KUGIRI_START && bunsetu->GetKanaLen(0) == preKaku->fuzoLen
			    && charncmp(bunsetu->GetKanaString(), &preKaku->yomi[preKaku->yomiLen - preKaku->fuzoLen],
			        preKaku->fuzoLen)
			    && history[kind]->GetDecisionBunsetu(no + 2, bunsetu))
				same = 1;
		} else if (bunsetu->GetFuzoLen() == preKaku->fuzoLen
		    && charncmp(bunsetu->GetKanaString() + bunsetu->GetGokanLen(),
		        &preKaku->yomi[preKaku->yomiLen - preKaku->fuzoLen], preKaku->fuzoLen)) {
			same = 1;
		}
		if (same
		    && bunsetu->CmpWithYomiHyoki(preKaku->yomi, preKaku->yomiLen - preKaku->fuzoLen, hyoki,
		        preKaku->hyokiSize / sizeof(unsigned short), DEC_CMP_HYOKI | DEC_CMP_EXACT))
			result = 1;
		delete[] hyoki;
	}
	return result;
}

/* Joins num phrases of the history, from `no` towards the latest one. */
int CAbbrev::getAbbrevKoho(int kind, int no, int num, unsigned short *hyoki, HTBL2 *word)
{
	int i;
	int len;
	int pos;
	CDecisionBunsetu bunsetu;

	m0string(word, sizeof(HTBL2));
	for (i = 0, pos = 0; i < num; i++) {
		if (!history[kind]->GetDecisionBunsetu(no - i, &bunsetu))
			return 0;
		if (i == 0)
			word->hyokiNo = bunsetu.GetHyokiNo();
		len = bunsetu.GetGokanMentionLen();
		if (len <= 0)
			return 0;
		if (i == 0 && GetSuffixKanaLen() > 0) {
			mstrcpy_w(&hyoki[pos], GetSuffixMentionString());
			pos += GetSuffixMentionLen();
		}
		if (pos + len + bunsetu.GetFuzoLen() > ABBREV_HYOKI_MAX) {
			num = i;
			break;
		}
		bunsetu.GetGokanMentionString(&hyoki[pos]);

		const int fuzoLen = i < num - 1 ? bunsetu.GetFuzoLen() : bunsetu.GetLastFuzoLen();
		if (fuzoLen > 0)
			len += engine->hkcvt_w(1, bunsetu.GetKanaString() + bunsetu.GetGokanLen(), fuzoLen,
			    hyoki + (pos + len));

		short unityLen = len;
		if (engine->unityOn && engine->unityReading
		    && engine->UCSZenOrHanUnityString(&hyoki[pos], len, &hyoki[pos], &unityLen, ABBREV_HYOKI_MAX - pos)
		        < 0) {
			num = i;
			break;
		} else {
			len = unityLen;
		}
		pos += len;
		bunsetuEnd[i] = pos;
	}
	if (num <= 0)
		return 0;
	hyoki[pos] = 0;
	word->hyokiSize = pos * sizeof(unsigned short);
	word->fuzoLen = 0;
	word->hyokiNo = (word->hyokiNo & ~DEC_HYOKI_NO_MASK) | ((num & DEC_CONNECTION_MAX) << ABBREV_NUM_SHIFT);
	bunsetu.GetHinsi(word->hinsi);
	word->route = bunsetu.GetRoute();
	word->katuGobiLen = 0;
	word->kakari = bunsetu.GetLastKakariByJidura();
	word->imiSize = word->bunyaSize = 0;
	word->bunyaSet = 0;
	word->repNo = 0;
	word->cmntSet = 0;
	word->reverseUndo = 0;
	return 1;
}

void CAbbrev::outAbbrevKoho(unsigned short *hyoki, HTBL2 *word)
{
	engine->outRepNo = 0;
	engine->outHyokiNo = word->hyokiNo;
	engine->outWordSize = word->hyokiSize;
	mstrcpy_w(engine->outHyoki, hyoki);
	engine->outKakari = word->kakari;
	engine->outImiSize = 0;
	engine->outBunyaSize = 0;
	copynum(sizeof(word->hinsi), word->hinsi, engine->outHinsi);
	engine->outRoute = word->route;
	engine->outKatuGobiLen = word->katuGobiLen;
	engine->outFuzoLen = word->fuzoLen;
	engine->outHyokiSize = mstrlen_w(hyoki) * sizeof(unsigned short);
	engine->outBunsetu2.fuzoLen = BUNSETU2_NONE;
}

/* 0 = the phrase gives nothing new: it is the reading itself, or a candidate that is already there */
int CAbbrev::chkValidAbbrevKoho(int kind, int no, int next, unsigned short *hyoki, HTBL2 *word)
{
	int i;
	int same = 0;
	CDecisionBunsetu bunsetu;

	if (history[kind]->GetForwardConnectionLen(no, 0) >= 2)
		return 1;
	if (next) {
		if (!kohoNum)
			return 0;
	} else {
		for (i = 0; i < yomiLen; i++) {
			if (!IS_KANA_CODE(yomi[i]))
				break;
		}
		if (i < yomiLen)
			return 1;
		history[kind]->GetDecisionBunsetu(no, &bunsetu);
		if (yomiLen != bunsetu.GetKanaLen(1))
			return 1;
	}
	getAbbrevKoho(kind, no, 1, hyoki, word);
	if (next)
		same = isSameKohoExist(hyoki, word);
	if (!same) {
		unsigned short *hira = new unsigned short[ABBREV_HYOKI_BUF];

		if (hira) {
			int len = SingleByteToWideCharWithCpatchRule((const char *)yomi, yomiLen, hira, 1, 0);

			same = len == word->hyokiSize / sizeof(unsigned short) && wcharncmp(hyoki, hira, len);
			delete hira; /* an array, but for this type it is the same */
		}
	}
	return same == 0;
}

int CAbbrev::setAbbrevSuffix()
{
	int i;
	short len;
	unsigned char c;

	suffixKanaLen = 0; /* redundant as written */
	for (i = 0; i < yomiLen; i++) {
		c = yomi[i];

		const unsigned char typed = romajiLen > 0 ? romaji[i] : c;
		if (!(IS_SUFFIX(c) && IS_SUFFIX(typed)))
			break;
	}
	suffixKanaLen = i;
	if (suffixKanaLen == yomiLen || suffixKanaLen > ABBREV_SUFFIX_MAX)
		return 0;
	if (!suffixMention) {
		suffixMention = new unsigned short[ABBREV_HYOKI_MAX + 1];
		if (!suffixMention)
			return 0;
	}
	len = engine->hkcvt_w(1, GetSuffixKanaString(), GetSuffixKanaLen(), suffixMention);
	if (engine->unityOn && engine->unityReading
	    && engine->UCSZenOrHanUnityString(suffixMention, len, suffixMention, &len, ABBREV_HYOKI_MAX - len) < 0)
		return 0;
	suffixMentionLen = len;
	suffixMention[suffixMentionLen] = 0;
	return 1;
}

const unsigned short *CAbbrev::GetSuffixMentionString() const
{
	return suffixMention;
}
