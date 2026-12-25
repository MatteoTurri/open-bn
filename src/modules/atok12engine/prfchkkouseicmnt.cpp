/*
 * CAnalysis: the proofreading (kousei) of the words that carry a comment in the dictionaries: a word that is wrong
 * after some other one (goyou), and one with a wrong, second or historical spelling (kanadukai). The user sees "wrong
 * use of ...", "a mistake for ...", "... is the rule" or "historical spelling".
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cmntstring.h"
#include "constkousei.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "cmntmanager.h"
#include "fuzo.h"
#include "issonant.h"
#include "kana.h"
#include "keitaiso.h"
#include "kouseidata.h"
#include "mstrlen.h"

static int IsSameEnd(const unsigned short *a, int aLen, const unsigned short *b, int bLen, int num);

/* num: of keitaiso. Returns 1 if there is something to show. */
int CAnalysis::PrfChkKouseiCmnt(CBunsetu &bunsetu, int num, const tag_KEITAISO *keitaiso)
{
	CKouseiCmntData *cmnt;
	int found = 0;
	int pos = bunsetu.GetCurrentPos();

	for (cmnt = cmntManager->getKouseiCmntFirstAt(bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos()); cmnt;
	    cmnt = cmntManager->getKouseiCmntNextAt(bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos())) {
		switch (cmnt->getCmntID()) {
		case CMNT_GOYOU:
			if (ChkGoyou(bunsetu, (CGoyouCmntData *)cmnt, &pos)) {
				SetGoyouComment(bunsetu, (CGoyouCmntData *)cmnt, pos);
				found = 1;
			}
			break;
		case CMNT_WRONG_KANA:
		case CMNT_KYOYOU_KANA:
		case CMNT_REKISI_KANA:
			if (ChkKanadukai(bunsetu, (CKanaCmntData *)cmnt)) {
				if (cmnt->getCmntID() == CMNT_WRONG_KANA
				    && bunsetu.GetWordInfo()->hinsi[NUM_06] & ANLHIN_WRONG_KANA)
					bunsetu.GetWordInfo()->hyokiNo |= HYOKINO_NO_TANGO;
				SetKanadukaiComment(bunsetu, (CKanaCmntData *)cmnt, num, keitaiso);
				found = 1;
			}
			break;
		}
	}
	return found;
}

/* Whether what stands before the word, or is attached to it, makes it wrong. pos: the phrase to show it on. */
int CAnalysis::ChkGoyou(const CBunsetu &bunsetu, const CGoyouCmntData *cmnt, int *const pos)
{
	int i;

	*pos = bunsetu.GetCurrentPos();
	if (!engine->goyouCmntOn)
		return 0;
	if (!cmnt->getComment())
		return 0;

	for (i = 0; i < cmnt->getMatchDataNum(); i++) {
		if (!cmnt->getMatchFuzo(i) && !cmnt->getMatchYomi(i) && !cmnt->getMatchHyoki(i))
			continue;
		if (bChkGoyouFuzo(bunsetu, cmnt->getMatchFuzo(i), pos)) {
			if (!cmnt->getMatchYomi(i) && !cmnt->getMatchHyoki(i)) {
				return 1;
			} else if (bunsetu.GetCurrentPos() > 0) {
				CBunsetu prev = bunsetu;

				prev.SetCurrentPos(bunsetu.GetCurrentPos() - 1);
				if (bChkGoyouMatch(prev, cmnt->getMatchType(i), cmnt->getMatchYomi(i),
				        cmnt->getMatchHyoki(i))) {
					return 1;
				} else if (cmnt->IsRenyoSyusyokuOK(i) && IsRenyouSyusyoku(prev)
				    && bunsetu.GetCurrentPos() >= 2) {
					prev.SetCurrentPos(bunsetu.GetCurrentPos() - 2);
					if (bChkGoyouMatch(prev, cmnt->getMatchType(i), cmnt->getMatchYomi(i),
					        cmnt->getMatchHyoki(i)))
						return 1;
				}
			}
		}
	}
	return 0;
}

/*
 * Whether the attached words of the phrase begin with fuzo: a reading, where "[...]" is one of these characters and "!"
 * at the end a negation, also the adjective "nai" in the next phrase (pos).
 */
int CAnalysis::bChkGoyouFuzo(const CBunsetu &bunsetu, const unsigned char *fuzo, int *pos)
{
	int i;
	int n;

	if (!fuzo)
		return 1;

	const int len = bunsetu.GetWordInfo()->fuzoLen;
	const unsigned char *str = bunsetu.GetKanaString() + (bunsetu.GetKanaLen() - len);

	for (n = 0; *fuzo; n++, fuzo++) {
		if (*fuzo == '!') {
			if (fuzo[1]) {
				return 0;
			} else if (n < len) {
				for (i = 0; i < UTIKESI_TABLE_NUM; i++) {
					if (len - n < aJyodouUtikesi[i].len)
						return 0;
					if (ystrcmp(aJyodouUtikesi[i].yomi, str + n) >= 0)
						return 1;
				}
			} else if (n == len && bunsetu.GetCurrentPos() + 1 < bunsetu.GetTotalWordNum()) {
				const int next = bunsetu.GetCurrentPos() + 1;

				if (bunsetu.GetKanaLen(next) - bunsetu.GetWordInfo(next)->fuzoLen == 1
				    && bunsetu.GetWordInfo(next)->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI
				    && bunsetu.GetKanaString(next)[0] == KANA_NA
				    && (WC_FULLWIDTH_KANA_NA == bunsetu.GetMentionString(next)[0]
				        || WC_FULLWIDTH_KANJI_MU == bunsetu.GetMentionString(next)[0])) {
					*pos = next;
					return 1;
				}
			}
			return 0;
		}
		if (n >= len)
			return 0;
		if (*fuzo == '[') {
			int num = 0; /* redundant as written */

			fuzo++;
			for (num = 0; fuzo[num] != ']'; num++) {
				if (!fuzo[num])
					return 0;
			}
			for (i = 0; i < num; i++) {
				if (fuzo[i] == str[n])
					break;
			}
			if (i >= num)
				return 0;
			fuzo += num;
		} else {
			if (*fuzo != str[n])
				return 0;
		}
	}
	return 1;
}

/*
 * Whether the phrase, together with the ones before it if it is shorter, is the reading and the written form, either of
 * which can be 0. Only a word learnt from a division of the user can be longer: then its end is compared. type:
 * GOYOU_MATCH_*; in a list the parts divided by '/' are the last words of the phrases.
 */
int CAnalysis::bChkGoyouMatch(CBunsetu &bunsetu, int type, const unsigned char *yomi, const unsigned short *hyoki)
{
	int i;
	/* What is still to compare: of the phrase, and of the two strings. */
	int kanaLen = 0;
	int mentionLen = 0;
	const unsigned char *kana = 0;
	const unsigned short *mention = 0;
	int yomiLen = 0;
	int hyokiLen = 0;
	int yomiPart;
	int hyokiPart;

	if (yomi)
		yomiLen = mstrlen(yomi);
	if (hyoki)
		hyokiLen = mstrlen_w(hyoki);

	while (1) {
		const unsigned long hyokiNo = bunsetu.GetWordInfo()->hyokiNo;

		yomiPart = yomiLen;
		hyokiPart = hyokiLen;
		/* The first test is redundant as written. */
		if (!(hyokiNo & HYOKINO_IN_DIC) && hyokiNo == HYOKINO_NO_DIC)
			return 0;
		if (!hyoki && hyokiNo & HYOKINO_MITOUROKU) {
			const unsigned char *hinsi = bunsetu.GetWordInfo()->hinsi;

			if (hyokiNo == HYOKINO_MITOUROKU
			    && ((hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI
			        || (hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_KATA))
				return 0;
			else if (hyokiNo == (HYOKINO_NO_TANGO | HYOKINO_MITOUROKU)
			    && !(hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
				return 0;
		}

		if (type == GOYOU_MATCH_LIST) {
			for (yomiPart = 1; yomiPart < yomiLen && yomi[yomiLen - yomiPart - 1] != '/'; yomiPart++)
				;
			for (hyokiPart = 1;
			    hyokiPart < hyokiLen && WC_HALFWIDTH_SLASH != hyoki[hyokiLen - hyokiPart - 1]; hyokiPart++)
				;
			if (!((yomiPart == yomiLen && hyokiPart == hyokiLen)
			        || (yomiPart < yomiLen && hyokiPart < hyokiLen)))
				return 0;
		}

		if (yomi) {
			if (kanaLen <= 0) {
				kanaLen = bunsetu.GetKanaLen();
				kana = bunsetu.GetKanaString();
			}
			if (yomiPart < kanaLen
			    && (bunsetu.GetWordInfo()->hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) != ANLHIN_AUTO_KUGIRI)
				return 0;
			for (i = 1; i <= yomiPart && kanaLen > 0; i++) {
				if (kana[--kanaLen] != yomi[--yomiLen])
					return 0;
			}
		}

		if (hyoki) {
			if (mentionLen <= 0) {
				mentionLen = bunsetu.GetMentionLen() / 2;
				mention = bunsetu.GetMentionString();
			}
			if (type != GOYOU_MATCH_LIST && hyokiPart < mentionLen
			    && (bunsetu.GetWordInfo()->hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) != ANLHIN_AUTO_KUGIRI)
				return 0;
			if (IsSameEnd(mention, mentionLen, hyoki, hyokiLen, hyokiPart)) {
				if (hyokiPart < mentionLen) {
					hyokiLen -= hyokiPart;
					mentionLen -= hyokiPart;
				} else {
					hyokiLen -= mentionLen;
					mentionLen = 0;
				}
			} else {
				/* The text can have its katakana in the half-width form, or the reading in hiragana. */
				const int katakana = hyoki[hyokiLen - hyokiPart] >= UCS_KATA_SMALL_A
				    && hyoki[hyokiLen - hyokiPart] < UCS_KATA_VU;

				if (type != GOYOU_MATCH_LIST && !katakana)
					return 0;

				unsigned short *const buf = new unsigned short[yomiPart + 2];
				short len;

				if (katakana) {
					const int converted =
					    UCSZorHUnityString((unsigned short *)&hyoki[hyokiLen - hyokiPart],
					        hyokiPart, buf, &len, yomiPart, 0, UNITY_KANA_HAN,
					        (const unsigned char *)"", (const unsigned char *)"");

					if (converted <= 0) {
						delete buf;
						return 0;
					}
				} else {
					len = Yomi2Hyoki(kana + kanaLen, yomiPart, buf, yomiPart, 1, 0);
				}

				const int same = IsSameEnd(mention, mentionLen, buf, len, len);

				delete buf;
				if (!same)
					return 0;
				if (mentionLen >= len) {
					hyokiLen -= hyokiPart;
					mentionLen -= len;
				} else {
					return 0;
				}
			}
		}

		if (type == GOYOU_MATCH_LIST) {
			if (yomi[yomiLen - 1] == '/') {
				if (WC_HALFWIDTH_SLASH != hyoki[hyokiLen - 1])
					return 0;
				yomiLen--;
				hyokiLen--;
			} else if (WC_HALFWIDTH_SLASH == hyoki[hyokiLen - 1]) {
				return 0;
			}
		}

		if (!hyoki) {
			if (yomiLen <= 0)
				return 1;
		} else if (!yomi) {
			if (hyokiLen <= 0)
				return 1;
		} else if (yomiLen <= 0 && hyokiLen <= 0) {
			return 1;
		} else if (!(yomiLen > 0 && hyokiLen > 0)) {
			return 0;
		}

		if (bunsetu.GetCurrentPos() <= 0)
			return 0;
		if (kanaLen == 0 && mentionLen == 0) {
			bunsetu.SetCurrentPos(bunsetu.GetCurrentPos() - 1);
		} else {
			/* There is something left of this phrase. */
		}
	}
	return 0; /* redundant as written */
}

/* Whether the last num characters are the same, or all those of `a`, if it is shorter. */
static int IsSameEnd(const unsigned short *a, int aLen, const unsigned short *b, int bLen, int num)
{
	int i;

	for (i = 1; i <= num && aLen > 0; i++) {
		if (a[--aLen] != b[--bLen])
			return 0;
	}
	return 1;
}

/* Whether the phrase can be a modifier (syusyoku) of a predicate. */
int CAnalysis::IsRenyouSyusyoku(const CBunsetu &bunsetu)
{
	const HTBL2 *const info = bunsetu.GetWordInfo();
	const int fuzoLen = info->fuzoLen;
	const unsigned char *fuzo = bunsetu.GetKanaString() + (bunsetu.GetKanaLen() - fuzoLen);

	if (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) {
		if (fuzoLen == 0)
			return 1;
		else if (fuzoLen == 1 && (*fuzo == KANA_TO || *fuzo == KANA_NI))
			return 1;
	} else if (info->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI || info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) {
		if (fuzoLen == info->katuGobiLen && info->hinsi[HINPOS_KATUYOU] == KATUYOU_RENYOU)
			return 1;
	}
	return 0;
}

/* pos: the phrase to show it on. */
void CAnalysis::SetGoyouComment(const CBunsetu &bunsetu, const CGoyouCmntData *cmnt, int pos)
{
	const int startLen = mstrlen_w(cwzCmntGoyouStart);
	const int commentLen = mstrlen_w(cmnt->getComment());
	const int endLen = mstrlen_w(cwzCmntGoyouEnd);
	unsigned short *const message = new unsigned short[startLen + commentLen + endLen + 1];

	if (!message)
		return;
	mstrcpy_w(message, cwzCmntGoyouStart);
	mstrcpy_w(message + startLen, cmnt->getComment());
	mstrcpy_w(message + (startLen + commentLen), cwzCmntGoyouEnd);
	PrfSetResult(bunsetu, pos, 0, message);
	delete message;
}

/* Whether to show a comment on the spelling: not on the proper nouns. */
int CAnalysis::ChkKanadukai(const CBunsetu &bunsetu, const CKanaCmntData *cmnt)
{
	if (!engine->kanaCmntOn)
		return 0;
	if (bunsetu.GetWordInfo()->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		return 0;
	return 1;
}

/* The message has the right spelling of the word with its ending; for the historical one it only says that it is so. */
void CAnalysis::SetKanadukaiComment(const CBunsetu &bunsetu, const CKanaCmntData *cmnt, int num,
    const tag_KEITAISO *keitaiso)
{
	const unsigned short id = cmnt->getCmntID();

	if (!cmnt->getTrueYomi())
		return;
	if (id == CMNT_REKISI_KANA) {
		const unsigned short *message = cwzCmntRekisiKana;

		PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0, message);
		return;
	}

	int len;
	const unsigned short *const start = id == CMNT_WRONG_KANA ? cwzCmntWrongKanaStart : cwzCmntKyoyouKanaStart;
	const unsigned short *const end = id == CMNT_WRONG_KANA ? cwzCmntWrongKanaEnd : cwzCmntKyoyouKanaEnd;
	const int size =
	    mstrlen_w(start) + mstrlen_w(cmnt->getTrueYomi()) + bunsetu.GetWordInfo()->fuzoLen + mstrlen_w(end) + 1;
	unsigned short *const message = new unsigned short[size];

	len = mstrcpy_w(message, start);
	len += mstrcpy_w(message + len, cmnt->getTrueYomi());

	const unsigned char *const fuzo =
	    bunsetu.GetKanaString() + (bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen);

	len += Yomi2Hyoki(fuzo, GetKatuGobiLen(bunsetu, num, keitaiso), message + len, size - len - 1, 1, 0);
	len += mstrcpy_w(message + len, end);
	PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0, message);
	delete message;
}

/*
 * The length of the inflected ending (katuyou gobi) of a verb or of an adjective, with the auxiliary verbs that go on
 * from it; 0 for the other words.
 */
int CAnalysis::GetKatuGobiLen(const CBunsetu &bunsetu, int num, const tag_KEITAISO *keitaiso)
{
	int len = 0;
	int i;

	if (!bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI]
	    && !(bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
	    && !(bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)
	    && !(bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
	    && (bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI]
	        || bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)) { /* redundant as written */
		len = bunsetu.GetWordInfo()->katuGobiLen;
		for (i = 0; i < num - 1; i++) {
			unsigned char kind = keitaiso[i].kind;

			/* The first test is redundant as written. */
			if (!kind || kind & KEITAISO_JOSI || !(kind & (KATUYOU_MIZEN | KATUYOU_KATEI | KATUYOU_ONBIN)))
				break;
			len += keitaiso[i + 1].end - keitaiso[i].end;
		}
	}
	return len;
}
