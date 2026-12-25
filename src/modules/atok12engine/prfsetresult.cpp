/*
 * CAnalysis: what the parts of the proofreading have in common: the message on the screen, the end of a sentence, the
 * particles between two sentences and the nouns.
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

/* no: the phrase that shows the message; nothing can be shown on one already decided. pos: not used. */
void CAnalysis::PrfSetResult(const CBunsetu &bunsetu, short no, short pos, const unsigned short *message)
{
	if (bunsetu.IsKakuteiBunsetu(no))
		return;
	cmntManager->addKouseiCmntStr(no - bunsetu.GetMikakuteiPos(), message);
}

/*
 * Whether the phrase ends a sentence (bunmatu): there is a mark, also a comma, at its end or at the start of the next
 * one, where an open bracket does not count.
 */
int CAnalysis::PrfIsBunmatu(const CBunsetu &bunsetu)
{
	unsigned char c;

	if (bunsetu.GetCurrentPos() < bunsetu.GetTotalWordNum() - 1) {
		c = bunsetu.GetKanaString(bunsetu.GetCurrentPos() + 1)[0];
		if (!(IS_WORD_CHAR(c) || c == '(' || c == '[' || c == '{' || c == KANA_KAGI_OPEN))
			return 1;
	}
	c = *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1);
	if (!IS_WORD_CHAR(c))
		return 1;
	return 0;
}

/* Whether the morpheme `no` is a particle of no known sort that can divide two sentences: not in FukujosiTable. */
int CAnalysis::IsSetuzokuJosiCustom(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	const unsigned short len = keitaiso[no].end - keitaiso[no - 1].end;
	const unsigned char *const str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
	unsigned short i;

	if (keitaiso[no].kind == KEITAISO_JOSI) {
		for (i = 0; i < FUKUJOSI_TABLE_NUM; i++) {
			if (len == FukujosiTable[i].len && ystrcmp(FukujosiTable[i].yomi, str) >= 0)
				return 0;
			else if (len < FukujosiTable[i].len)
				break;
		}
		return 1;
	}
	return 0;
}

/* Whether the morpheme `no` stands between two sentences (setuzoku josi). */
int CAnalysis::IsSetuzokuJosi(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	if (no <= 0)
		return 0;

	const unsigned short len = keitaiso[no].end - keitaiso[no - 1].end;
	const unsigned char *const str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
	unsigned short i;

	/* "noni", "node", "nde" at the end of the phrase */
	if (keitaiso[no - 1].kind & (KATUYOU_SYUSI | KATUYOU_RENTAI) && !(keitaiso[no - 1].kind & KEITAISO_JOSI)
	    && (str[0] == KANA_NO || str[0] == KANA_N) /* redundant as written */
	    && ((bunsetu.GetKanaLen() - keitaiso[no - 1].end == 2 && str[0] == KANA_NO && str[1] == KANA_NI)
	        || (bunsetu.GetKanaLen() - keitaiso[no - 1].end == 3 && (str[0] == KANA_NO || str[0] == KANA_N)
	            && str[1] == KANA_TE && str[2] == KANA_DAKUTEN)))
		return 1;
	if (keitaiso[no].kind == KEITAISO_JOSI_HEIRETU)
		return 1;
	if (keitaiso[no].kind == KEITAISO_JOSI_SETUZOKU) {
		if (!(keitaiso[no - 1].kind & KEITAISO_JOSI) && keitaiso[no - 1].kind & KATUYOU_SYUSI
		    && !keitaiso[no + 1].end)
			return 1;
		else
			return 0;
	}
	/* "zuni" */
	if (str[0] == KANA_NI && keitaiso[no].kind == KEITAISO_JOSI_KAKU) {
		if (no >= 2 && keitaiso[no - 1].kind == KATUYOU_RENYOU
		    && keitaiso[no - 1].end - keitaiso[no - 2].end == 2 && str[-2] == KANA_SU
		    && str[-1] == KANA_DAKUTEN)
			return 1;
		else
			return 0;
	}
	if (keitaiso[no].kind == KEITAISO_JOSI) {
		if (len == 4 && ystrcmp((const unsigned char *)"\xC5\xB6\xDE\xD7", str) >= 0) /* "nagara" */
			return 1;
		/* "nara", after a predicate */
		if (len == 2 && str[0] == KANA_NA && str[1] == KANA_RA && !(keitaiso[no - 1].kind & KEITAISO_JOSI)
		    && keitaiso[no - 1].kind & KATUYOU_SYUSI)
			return 1;
		/* "tte", "tya", "tyaa" */
		if (!(keitaiso[no - 1].kind & KEITAISO_JOSI) && keitaiso[no - 1].kind & KATUYOU_RENYOU) {
			if (len == 2 && str[0] == KANA_SMALL_TU && str[1] == KANA_TE)
				return 1;
			else if (len == 2 && str[0] == KANA_TI && str[1] == KANA_SMALL_YA)
				return 1;
			else if (len == 3 && str[0] == KANA_TI && str[1] == KANA_SMALL_YA && str[2] == KANA_A)
				return 1;
		}
		if (keitaiso[no - 1].kind && (keitaiso[no - 1].kind & KEITAISO_JOSI) == 0) {
			for (i = 0; i < SETUZOKUJOSI_TABLE_NUM; i++) {
				if (len == SetuzokujosiTable[i].len && ystrcmp(SetuzokujosiTable[i].yomi, str) >= 0)
					return 1;
				else if (len < SetuzokujosiTable[i].len)
					break;
			}
		}
	}
	return 0;
}

/* Whether the word is a noun: also a numeral, a suffix, a counter, and most words that no dictionary has. */
int CAnalysis::IsMeishi(const CBunsetu &bunsetu)
{
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC)) {
		if (bunsetu.GetWordInfo()->hyokiNo
		    & (HYOKINO_SUUSI | HYOKINO_SETTOGO | HYOKINO_MITOUROKU | HYOKINO_SOTO)) {
			if (bunsetu.GetWordInfo()->hyokiNo != HYOKINO_NO_DIC)
				return 1;
		} else if (bunsetu.GetWordInfo()->hyokiNo == HYOKINO_NO_TANGO && bunsetu.GetWordInfo()->fuzoLen) {
			/* Letters, or a close bracket. */
			const unsigned char c = bunsetu.GetKanaString()[0];
			unsigned int i;

			if (IS_ALPHA(c))
				return 1;
			for (i = 0; i < sizeof(MigiTbl); i++) {
				if (c == MigiTbl[i])
					return 1;
			}
		}
		return 0;
	} else {
		if (bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		    || bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
		    || bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			if (bunsetu.GetWordInfo()->hinsi[NUM_04] & HINSI4_NOT_MEISHI)
				return 0;
			else if (bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
			    && bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen == 4
			    && ystrcmp(cszNioite, bunsetu.GetKanaString()) >= 0 && bunsetu.GetWordInfo()->hyokiSize == 8
			    && ystrcmp_w(cwzNioite, bunsetu.GetMentionString()) >= 0)
				return 0;
			return 1;
		} else if (bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN
		    && !bunsetu.GetWordInfo()->katuGobiLen
		    && (bunsetu.GetWordInfo()->hinsi[NUM_04] & HINSI4_NOT_MEISHI) == 0) {
			return 1;
		}
	}
	return 0;
}

/*
 * Whether the word, with something attached, is a formal noun (keishiki meishi), as "koto": one that only makes a noun
 * of the phrase before it. That phrase can be anything but a bare noun; withNo: only one that modifies the word, as
 * "kono" or a noun with "no".
 */
int CAnalysis::IsKeishikiMeishi(const CBunsetu &bunsetu, int withNo)
{
	const unsigned char *yomi;
	const unsigned short *hyoki;

	if (bunsetu.GetCurrentPos() <= 0 || !bunsetu.GetWordInfo()->fuzoLen
	    || bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen >= 6)
		return 0;
	if (bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) {
		if (!(bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU))
			return 0;
	} else {
		return 0;
	}

	yomi = bunsetu.GetKanaString();
	hyoki = bunsetu.GetMentionString();

	const unsigned short len = bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen;
	short i;

	for (i = 0; i < KEISHIKI_NUM; i++) {
		if (yomi[0] > KeishikiMeishiData[i].yomi[0])
			continue;
		else if (yomi[0] < KeishikiMeishiData[i].yomi[0])
			break;
		if (!(KeishikiMeishiData[i].len == len && ystrcmp(KeishikiMeishiData[i].yomi, yomi) >= 0))
			continue;
		if (ystrcmp_w(KeishikiMeishiData[i].hyoki, hyoki) >= 0) {
			CBunsetu prev(engine, manager, bunsetu.GetCurrentPos() - 1);

			if (prev.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI)
				return 1;
			if (withNo) {
				if (IsMeishi(prev) && prev.GetWordInfo()->fuzoLen
				    && *(prev.GetKanaString() + prev.GetKanaLen() - 1) == KANA_NO)
					return 1;
				else if (!(prev.GetWordInfo()->hyokiNo & ~HYOKINO_MASK)
				    && prev.GetWordInfo()->kakari == KAKARI_RENTAI)
					return 1;
			} else if (!IsMeishi(prev) || prev.GetWordInfo()->fuzoLen) {
				return 1;
			}
			return 0;
		}
	}
	return 0;
}
