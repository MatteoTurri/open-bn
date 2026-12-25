/*
 * CAnalysis: the proofreading of the verbs without their "ra" (ranuki): "tabereru" for "taberareru". It is either the
 * word itself, a verb of one step that the dictionary has in this form, or an auxiliary verb (jyodou) after a verb:
 * "sereru" for "serareru", "sasereru" for "saserareru". The user sees "form without ra", or "ra put back" if it is
 * corrected.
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
#include "kana.h"
#include "kouseidata.h"
#include "mstrlen.h"

/* The verbs that take "seru", and those that take "saseru". */
#define TAKES_SERU(hinsi) \
	((hinsi)[HINPOS_DOSHI] & ANLHIN_GODAN \
	    || (hinsi)[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2))
#define TAKES_SASERU(hinsi) ((hinsi)[HINPOS_DOSHI] & ANLHIN_ICHIDAN || (hinsi)[HINPOS_DOSHI] & ANLHIN_KAHEN)

/* Returns 1 if there is something to show. */
int CAnalysis::PrfChkRanuki(const CBunsetu &bunsetu)
{
	if (engine->kouseiRanuki != KOUSEIRANUKI_SHOW && engine->kouseiRanuki != KOUSEIRANUKI_CORRECT)
		return 0;
	if (PrfIsRanuki(bunsetu)) {
		PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0,
		    engine->kouseiRanuki == KOUSEIRANUKI_SHOW
		            || cmntManager->isSubstWord(bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos())
		        ? wzRanukiMessage
		        : wzRanukiCorrectMessage);
		return 1;
	}
	/* HAS_KOUSEI_INFO() is redundant as written. */
	if (HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    && KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK) == KOUSEI_INFO_RANUKI) {
		PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0, wzRanukiMessage);
		return 1;
	}
	return 0;
}

int CAnalysis::PrfIsRanuki(const CBunsetu &bunsetu)
{
	if (PrfIsRanuki1Dan(bunsetu) || PrfIsRanukiJyodou(bunsetu))
		return 1;
	return 0;
}

int CAnalysis::PrfIsRanuki1Dan(const CBunsetu &bunsetu)
{
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC))
		return 0;
	if (bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
	    && bunsetu.GetWordInfo()->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_RANUKI)
		return 1;
	return 0;
}

int CAnalysis::PrfIsRanukiJyodou(const CBunsetu &bunsetu)
{
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC))
		return 0;
	if (!(bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & KATUYOU_MIZEN))
		return 0;

	const unsigned char *const fuzo =
	    bunsetu.GetKanaString() + bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen;

	/* The test of KATUYOU_MIZEN is redundant as written; the same below */
	if (TAKES_SERU(bunsetu.GetWordInfo()->hinsi) && bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & KATUYOU_MIZEN) {
		if (bunsetu.GetWordInfo()->fuzoLen >= 2 && fuzo[0] == KANA_SE && fuzo[1] == KANA_RE)
			return 1;
	} else if (TAKES_SASERU(bunsetu.GetWordInfo()->hinsi)
	    && bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & KATUYOU_MIZEN) {
		if (bunsetu.GetWordInfo()->fuzoLen >= 3 && fuzo[0] == KANA_SA && fuzo[1] == KANA_SE
		    && fuzo[2] == KANA_RE)
			return 1;
	}
	return 0;
}

/* Writes the "ra" that is missing. Returns 1 if there was one to write, even if there is no room for it. */
int CAnalysis::PrfCorrectRanuki(CBunsetu &bunsetu)
{
	int changed;

	changed = PrfCorrectRanukiJyodou(bunsetu);
	changed |= PrfCorrectRanuki1Dan(bunsetu);
	return changed;
}

int CAnalysis::PrfCorrectRanuki1Dan(CBunsetu &bunsetu)
{
	unsigned short hyoki[HYOKI_LEN_MAX + 1];

	if (cmntManager->isSubstWord(bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos()))
		return 0;
	if (!PrfIsRanuki1Dan(bunsetu))
		return 0;

	const HTBL2 *const info = bunsetu.GetWordInfo();
	unsigned short fuzoHyokiLen;

	m0string_w(hyoki, HYOKI_LEN_MAX + 1);
	copynum_w(bunsetu.GetMentionLen() / 2, bunsetu.GetMentionString(), hyoki);
	if (bunsetu.GetKanaString()[bunsetu.GetKanaLen() - info->fuzoLen - 1] != KANA_RE)
		return 0;
	if (info->hyokiSize < 3)
		return 0;

	/* All from the "re" on goes one character to the right. */
	fuzoHyokiLen = (bunsetu.GetMentionLen() - info->hyokiSize) / sizeof(unsigned short);
	copynum_w(fuzoHyokiLen + 1, hyoki + bunsetu.GetMentionLen() / 2 - (fuzoHyokiLen + 1),
	    hyoki + bunsetu.GetMentionLen() / 2 - (fuzoHyokiLen + 1) + 1);
	copynum_w(1, cwzRa, &hyoki[bunsetu.GetMentionLen() / 2 - (fuzoHyokiLen + 1)]);
	if (bunsetu.ReplaceMentionString(hyoki)) {
	}
	return 1;
}

int CAnalysis::PrfCorrectRanukiJyodou(CBunsetu &bunsetu)
{
	unsigned short hyoki[HYOKI_LEN_MAX + 2];

	if (!PrfIsRanukiJyodou(bunsetu))
		return 0;

	const HTBL2 *const info = bunsetu.GetWordInfo(); /* redundant as written */
	unsigned short pos;

	if (TAKES_SERU(bunsetu.GetWordInfo()->hinsi)) {
		pos = bunsetu.GetWordInfo()->hyokiSize / 2 + 1;
		if (ystrcmp_w(cwzSere, bunsetu.GetMentionString() + bunsetu.GetWordInfo()->hyokiSize / 2) < 0)
			return 0;
	} else {
		pos = bunsetu.GetWordInfo()->hyokiSize / 2 + 2;
		if (ystrcmp_w(cwzSasere, bunsetu.GetMentionString() + bunsetu.GetWordInfo()->hyokiSize / 2) < 0)
			return 0;
	}
	m0string_w(hyoki, HYOKI_LEN_MAX + 2);
	copynum_w(bunsetu.GetMentionLen() / 2, bunsetu.GetMentionString(), hyoki);
	copynum_w(bunsetu.GetMentionLen() / 2 - pos, &hyoki[pos], &hyoki[pos + 1]);
	copynum_w(1, cwzRa, &hyoki[pos]);
	bunsetu.ReplaceMentionString(hyoki);
	return 1;
}

/* Takes away the "ra" that PrfCorrectRanuki() wrote. */
int CAnalysis::PrfRestoreRanuki(CBunsetu &bunsetu)
{
	int changed;

	changed = PrfRestoreRanuki1Dan(bunsetu);
	changed |= PrfRestoreRanukiJyodou(bunsetu);
	return changed;
}

int CAnalysis::PrfRestoreRanuki1Dan(CBunsetu &bunsetu)
{
	unsigned short hyoki[HYOKI_LEN_MAX + 1];

	if (cmntManager->isSubstWord(bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos()))
		return 0;
	if (!PrfIsRanuki1Dan(bunsetu))
		return 0;

	const HTBL2 *const info = bunsetu.GetWordInfo();

	m0string_w(hyoki, HYOKI_LEN_MAX + 1);
	copynum_w(bunsetu.GetMentionLen() / 2, bunsetu.GetMentionString(), hyoki);
	if (bunsetu.GetKanaString()[bunsetu.GetKanaLen() - info->fuzoLen - 1] != KANA_RE)
		return 0;
	if (info->hyokiSize < 3)
		return 0;
	if (ystrcmp_w(cwzRare, &hyoki[info->hyokiSize / 2 - 1]) < 0)
		return 0;

	copynum_w((bunsetu.GetMentionLen() - info->hyokiSize) / sizeof(unsigned short) + 1, &hyoki[info->hyokiSize / 2],
	    &hyoki[info->hyokiSize / 2 - 1]);
	hyoki[bunsetu.GetMentionLen() / 2 - 1] = 0;
	if (bunsetu.ReplaceMentionString(hyoki))
		return 1;
	return 0;
}

int CAnalysis::PrfRestoreRanukiJyodou(CBunsetu &bunsetu)
{
	unsigned short hyoki[HYOKI_LEN_MAX + 2];

	if (!PrfIsRanukiJyodou(bunsetu))
		return 0;

	const HTBL2 *const info = bunsetu.GetWordInfo(); /* redundant as written */
	unsigned short pos;

	if (TAKES_SERU(bunsetu.GetWordInfo()->hinsi)) {
		pos = bunsetu.GetWordInfo()->hyokiSize / 2 + 1;
		if (ystrcmp_w(cwzSerare, bunsetu.GetMentionString() + bunsetu.GetWordInfo()->hyokiSize / 2) < 0)
			return 0;
	} else {
		pos = bunsetu.GetWordInfo()->hyokiSize / 2 + 2;
		if (ystrcmp_w(cwzSaserare, bunsetu.GetMentionString() + bunsetu.GetWordInfo()->hyokiSize / 2) < 0)
			return 0;
	}
	m0string_w(hyoki, HYOKI_LEN_MAX + 2);
	copynum_w(bunsetu.GetMentionLen() / 2, bunsetu.GetMentionString(), hyoki);
	copynum_w(bunsetu.GetMentionLen() / 2 - pos - 1, &hyoki[pos + 1], &hyoki[pos]);
	hyoki[bunsetu.GetMentionLen() / 2 - 1] = 0;
	bunsetu.ReplaceMentionString(hyoki);
	return 1;
}

/* Where the "ra" is missing, in the reading of the conversion, or 0. */
short CAnalysis::PrfChkRanukiPos(const CBunsetu &bunsetu)
{
	if (PrfIsRanuki1Dan(bunsetu)) {
		const HTBL2 *info = bunsetu.GetWordInfo();
		short pos = bunsetu.GetKanaLen() - info->fuzoLen - 1;

		if (bunsetu.GetKanaString()[pos] == KANA_RE)
			return engine->yomiPos[bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos()] + pos;
	} else if (PrfIsRanukiJyodou(bunsetu)) {
		short pos;

		if (TAKES_SERU(bunsetu.GetWordInfo()->hinsi))
			pos = bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen + 1;
		else
			pos = bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen + 2;
		if (bunsetu.GetKanaString()[pos] == KANA_RE) /* redundant as written */
			return engine->yomiPos[bunsetu.GetCurrentPos() - bunsetu.GetMikakuteiPos()] + pos;
	}
	return 0;
}
