/*
 * CAnalysis: the proofreading (kousei): a message on the screen for each phrase with a likely mistake or a bad style.
 * The text is read from its last phrase to the first one. Each check gets a phrase divided into morphemes
 * (tag_KEITAISO), keeps what it must know of the phrases that follow, and puts its message in the comments of one of
 * them. The settings of the user say which checks are made (CConvertEngine::kouseiJyoshi and the ones after it).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cmntstring.h"
#include "constkousei.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "cmntmanager.h"
#include "kana.h"
#include "keitaiso.h"
#include "kouseidata.h"
#include "mstrlen.h"

/* The word of the phrase has more characters than one of the dictionaries, or too many bytes. */
#define PRF_YOMI_MAX 32
#define PRF_HYOKI_SIZE_MAX 128
#define IS_TOO_LONG(bunsetu) \
	((bunsetu).GetKanaLen() - (bunsetu).GetWordInfo()->fuzoLen > PRF_YOMI_MAX \
	    || (bunsetu).GetWordInfo()->hyokiSize > PRF_HYOKI_SIZE_MAX)

/*
 * mode: PRF_*; no: a phrase of the conversion. hinsi: only for PRF_SET_INFO, the parts of speech of the word. Returns 1
 * if something was found, changed or written.
 */
short CAnalysis::SepProofRead(short mode, short no, unsigned char *hinsi)
{
	short i;
	short ret;

	switch (mode) {
	case PRF_CHECK_ALL:
		no = 0;
		for (i = 0; i < engine->bunsetuStart + engine->bunsetuNum; i++)
			cmntManager->clearKouseiCmntStr(i);
		prfChecking = 1;
		ret = ProofReadMain(mode, no);
		break;
	case PRF_CHECK:
		for (i = no; i < engine->bunsetuStart + engine->bunsetuNum; i++)
			cmntManager->clearKouseiCmntStr(i);
		prfChecking = 1;
		ret = ProofReadMain(mode, no);
		break;
	case PRF_CORRECT:
		prfChecking = 0;
		ret = ProofReadCorrect(no);
		break;
	case PRF_UNDO:
		prfChecking = 0;
		ret = ProofReadUndo(no);
		break;
	case PRF_SET_INFO:
		prfChecking = 0;
		ret = ProofReadSetInfo(no, hinsi);
		break;
	case PRF_JUMP_POS:
		prfChecking = 0;
		ret = ProofReadJumpPos();
		break;
	case PRF_ALIGN_ALL_KAKKO:
		ret = PrfAlignAllKakko(engine->bunsetuStart);
		break;
	case PRF_ALIGN_KAKKO:
		ret = PrfAlignKakko(no);
		break;
	default:
		return 0;
		break; /* redundant as written */
	}
	return ret;
}

/* From the phrase `no` on; the ones before it as far as they show what goes on in it. */
int CAnalysis::ProofReadMain(short mode, short no)
{
	short pos;
	short ret = 0;
	/* What the checks remember of the phrases that follow. */
	unsigned short syusyokuCount = 0;
	int nikansuru = 0;
	short syusyokuPos;
	int withNo = 0;
	unsigned short jyoshiCount = 0;
	unsigned short jyoshi;
	short jyoshiPos;
	unsigned short nextBuntai = BUNTAI_NONE;
	short nextBuntaiPos;
	int hitei = 0;
	int youni = 0;
	short hiteiPos;
	int unused = 0; /* set, never read */
	CBunsetu bunsetu(engine, manager);

	if (!engine->systemCmntOn)
		return 0;
	no += bunsetu.GetMikakuteiPos();
	for (pos = bunsetu.GetTotalWordNum() - 1; pos >= 0; pos--) {
		unsigned char last;
		unsigned char next;
		unsigned short num;
		tag_KEITAISO keitaiso[KEITAISO_MAX + 1];

		bunsetu.SetCurrentPos(pos);
		last = *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1);
		/* After `no` such a phrase is examined all the same. */
		if (IS_TOO_LONG(bunsetu)) {
			if (pos >= no && engine->kouseiCode && PrfChkCharCode(bunsetu))
				ret = 1;
			if (pos <= no)
				break;
		}

		m0string(keitaiso, sizeof(keitaiso));
		num = PrfParseFuzokugo(bunsetu, keitaiso);
		if (pos < bunsetu.GetTotalWordNum() - 1)
			next = *bunsetu.GetKanaString(pos + 1);
		else
			next = 0;

		if (engine->kouseiBuntai) {
			/* The style can change from one sentence to another. */
			if (last == KANA_KUTEN || last == '.')
				nextBuntai = BUNTAI_NONE;
			else if (next == KANA_KUTEN || next == '.' || next == '!' || next == '?'
			    || next == KANA_KAGI_CLOSE)
				nextBuntai = BUNTAI_NONE;
			if ((pos >= no || (engine->kouseiBuntai == KOUSEIBUNTAI_CHANGE && nextBuntai == BUNTAI_JOUTAI))
			    && PrfChkBuntai(bunsetu, num, keitaiso, &nextBuntai, &nextBuntaiPos))
				ret = 1;
		}

		/* After a mark or before a close bracket the checks begin again. */
		if (!IS_WORD_CHAR(last)) {
			syusyokuCount = 0;
			withNo = 0;
			nikansuru = 0;
			jyoshiCount = 0;
			youni = 0;
			hitei = 0;
			unused = 0;
		} else {
			unsigned short i;

			for (i = 0; i < sizeof(MigiTbl); i++) {
				if (next == MigiTbl[i]) {
					syusyokuCount = 0;
					withNo = 0;
					nikansuru = 0;
					jyoshiCount = 0;
					youni = 0;
					hitei = 0;
					unused = 0;
					break;
				}
			}
		}

		if (engine->kouseiJyoshi && PrfChkJyoshiRenzoku(bunsetu, &jyoshiCount, &jyoshi, &jyoshiPos))
			ret = 1;
		if (engine->kouseiSyusyoku
		    && PrfChkSyusyoku(bunsetu, num, keitaiso, &syusyokuCount, &nikansuru, &withNo, &syusyokuPos))
			ret = 1;
		if (engine->kouseiHitei && PrfChkHitei(bunsetu, num, keitaiso, &hitei, &youni, &hiteiPos))
			ret = 1;
		if (pos >= no) {
			if (engine->kouseiUkemi && PrfChkUkemi(bunsetu, num, keitaiso))
				ret = 1;
			if (engine->kouseiRanuki && PrfChkRanuki(bunsetu))
				ret = 1;
			if (PrfChkKouseiCmnt(bunsetu, num, keitaiso))
				ret = 1;
			if (engine->kouseiCode && PrfChkCharCode(bunsetu))
				ret = 1;
		}

		if (pos <= no && (!engine->kouseiHitei || (!hitei && !youni))
		    && (!engine->kouseiSyusyoku || !syusyokuCount) && (!engine->kouseiJyoshi || !jyoshiCount)
		    && (engine->kouseiBuntai != KOUSEIBUNTAI_CHANGE || nextBuntai != BUNTAI_JOUTAI))
			break;
	}
	return ret;
}

/* Corrects the phrase in the text. Returns 1 if there was something to correct. */
int CAnalysis::ProofReadCorrect(short no)
{
	unsigned short ret = 0;
	CBunsetu bunsetu(engine, manager);

	if (!engine->systemCmntOn)
		return 0;
	no += bunsetu.GetMikakuteiPos();
	bunsetu.SetCurrentPos(no);
	if (IS_TOO_LONG(bunsetu))
		return 0;
	if (engine->kouseiRanuki == KOUSEIRANUKI_CORRECT && PrfCorrectRanuki(bunsetu))
		ret = 1;
	return ret;
}

/* Takes back what ProofReadCorrect() did. */
int CAnalysis::ProofReadUndo(short no)
{
	unsigned short ret = 0;
	CBunsetu bunsetu(engine, manager);

	if (!engine->systemCmntOn)
		return 0;
	no += bunsetu.GetMikakuteiPos();
	bunsetu.SetCurrentPos(no);
	if (IS_TOO_LONG(bunsetu))
		return 0;
	if (engine->kouseiRanuki == KOUSEIRANUKI_CORRECT && PrfRestoreRanuki(bunsetu))
		ret = 1;
	return ret;
}

/*
 * Writes in the parts of speech of a word to be learnt what the phrase before `no` is for the proofreading, because the
 * word is made of it. Returns 0 if there is nothing to write.
 */
int CAnalysis::ProofReadSetInfo(short no, unsigned char *hinsi)
{
	unsigned short ret = 0; /* redundant as written */
	CBunsetu bunsetu(engine, manager);
	short num;
	tag_KEITAISO keitaiso[KEITAISO_MAX + 1];
	const unsigned char old = hinsi[HINPOS_KOUSEI];
	short jyoshi;
	unsigned short buntai;

	no += bunsetu.GetMikakuteiPos() - 1;
	if (no < 0)
		return 0;
	bunsetu.SetCurrentPos(no);
	if (IS_TOO_LONG(bunsetu))
		return 0;
	m0string(keitaiso, sizeof(keitaiso));
	num = PrfParseFuzokugo(bunsetu, keitaiso);

	if (PrfIsRanuki(bunsetu)) {
		hinsi[HINPOS_KOUSEI] = (hinsi[HINPOS_KOUSEI] & ~ANLHIN_KOUSEI_KIND) | KOUSEI_INFO_RANUKI << 4;
	} else if ((jyoshi = PrfIsJyoshi(bunsetu)) >= 0) {
		hinsi[HINPOS_KOUSEI] =
		    (jyoshi + KOUSEI_INFO_JYOSHI_NO) << 4 | (hinsi[HINPOS_KOUSEI] & ~ANLHIN_KOUSEI_KIND);
	} else if ((buntai = PrfGetBuntai(bunsetu, num, keitaiso)) /* redundant as written */
	    && buntai == BUNTAI_KEITAI) {
		hinsi[HINPOS_KOUSEI] = (hinsi[HINPOS_KOUSEI] & ~ANLHIN_KOUSEI_KIND) | KOUSEI_INFO_KEITAI << 4;
	} else {
		/* The plain style is not written. */
	}
	if (PrfIsSyusyoku(bunsetu, num, keitaiso))
		hinsi[HINPOS_KOUSEI] |= ANLHIN_KOUSEI_RENTAI;

	if (old == hinsi[HINPOS_KOUSEI] && !old) {
		if (!(IsMeishi(bunsetu) || bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)
		    || bunsetu.GetWordInfo()->fuzoLen)
			hinsi[HINPOS_KOUSEI] = (hinsi[HINPOS_KOUSEI] & ~ANLHIN_KOUSEI_MASK) | ANLHIN_KOUSEI_NONE;
		else
			return 0;
	}
	return 1;
}

/*
 * Puts the cursor in the first phrase with a verb without its "ra", or in the first one of the wrong style. Returns 1
 * if there is one.
 */
int CAnalysis::ProofReadJumpPos()
{
	unsigned short nextBuntai = BUNTAI_NONE;
	short nextBuntaiPos;
	short i;
	CBunsetu bunsetu(engine, manager);
	unsigned char last;
	short jumpPos = 0;

	if (!engine->systemCmntOn)
		return 0;

	if (engine->kouseiRanuki) {
		for (i = bunsetu.GetMikakuteiPos() + engine->bunsetuStart; i < bunsetu.GetTotalWordNum(); i++) {
			bunsetu.SetCurrentPos(i);
			if (IS_TOO_LONG(bunsetu))
				continue;
			jumpPos = PrfChkRanukiPos(bunsetu);
			if (jumpPos > 0) {
				engine->jumpPos = jumpPos;
				return 1;
			}
		}
	}

	if (engine->kouseiBuntai) {
		unsigned short start = bunsetu.GetMikakuteiPos() + engine->bunsetuStart;
		unsigned short num;
		tag_KEITAISO keitaiso[KEITAISO_MAX + 1];

		for (i = bunsetu.GetTotalWordNum() - 1; i >= 0; i--) {
			bunsetu.SetCurrentPos(i);
			if (IS_TOO_LONG(bunsetu))
				continue;
			last = *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1);
			m0string(keitaiso, sizeof(keitaiso));
			num = PrfParseFuzokugo(bunsetu, keitaiso);
			if (engine->kouseiBuntai) { /* redundant as written */
				if (last == KANA_KUTEN || last == '.') {
					nextBuntai = BUNTAI_NONE;
				} else if (i < bunsetu.GetTotalWordNum() - 1) {
					unsigned char next = *bunsetu.GetKanaString(i + 1);

					if (next == KANA_KUTEN || next == '.' || next == '!' || next == '?')
						nextBuntai = BUNTAI_NONE;
				}
				if ((i >= start
				        || (engine->kouseiBuntai == KOUSEIBUNTAI_CHANGE && nextBuntai == BUNTAI_JOUTAI))
				    && PrfChkBuntai(bunsetu, num, keitaiso, &nextBuntai, &nextBuntaiPos)) {
					if (engine->kouseiBuntai == KOUSEIBUNTAI_CHANGE) {
						/* NOTE: bug: the index is below 0 if the phrase is a decided one */
						if (prfJoutaiPos)
							jumpPos = prfJoutaiPos
							    + engine
							          ->yomiPos[nextBuntaiPos - bunsetu.GetMikakuteiPos()];
					} else if (prfPos) {
						jumpPos = prfPos
						    + engine->yomiPos[bunsetu.GetCurrentPos()
						        - bunsetu.GetMikakuteiPos()];
					}
				}
			}
			if (i <= start && (engine->kouseiBuntai != KOUSEIBUNTAI_CHANGE || nextBuntai != BUNTAI_JOUTAI))
				break;
		}
	}
	if (jumpPos > 0) {
		engine->jumpPos = jumpPos;
		return 1;
	}
	return 0;
}
