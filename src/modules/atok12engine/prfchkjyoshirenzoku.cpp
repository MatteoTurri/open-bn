/*
 * CAnalysis: the proofreading (kousei) of the particles (jyoshi) "no", "de", "ga" and "wo", too many times in
 * one phrase after another (renzoku): "watasi no tomodati no ie no niwa" has three "no", and two are allowed. The user
 * sees "the same particle again" on the last one.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "fuzo.h"
#include "kouseidata.h"
#include "mstrlen.h"

/*
 * count, jyoshi, pos: how many times the particle jyoshi (JYOSHI_*) was found in the phrases that follow, and which of
 * them is the last one in the text. Returns 1 if there is something to show.
 */
int CAnalysis::PrfChkJyoshiRenzoku(const CBunsetu &bunsetu, unsigned short *count, unsigned short *jyoshi, short *pos)
{
	unsigned short i;
	short ret;

	ret = ChkJyoshiRenzokuMain(bunsetu, count, jyoshi, pos);
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC)
	    || !KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK))
		return ret;

	/* The word itself can have the particle in it; one with anything else in it ends the sequence. */
	if (*count && Chk1JyoshiKouseiInfo(bunsetu, *jyoshi)) {
		(*count)++;
		if ((engine->kouseiJyoshi >> *jyoshi) & 1 && *count > JyoshiData[*jyoshi].max) {
			PrfSetResult(bunsetu, *pos, 0, apwzJyoshiMessage[*jyoshi]);
			*count = 0;
			return 1;
		}
		return 0;
	}
	*count = 0;
	for (i = 0; i < CHK_JYOSHI_NUM; i++) {
		if (Chk1JyoshiKouseiInfo(bunsetu, i))
			break;
	}
	if (i < CHK_JYOSHI_NUM) {
		*count = 1;
		*jyoshi = i;
		*pos = bunsetu.GetCurrentPos();
	}
	return ret;
}

/* The same, only by the attached words. */
int CAnalysis::ChkJyoshiRenzokuMain(const CBunsetu &bunsetu, unsigned short *count, unsigned short *jyoshi, short *pos)
{
	unsigned short i;
	unsigned short found;

	if (*count) {
		if (!bunsetu.GetWordInfo()->fuzoLen) {
			if (!IsMeishi(bunsetu) || IsKeishikiMeishi(bunsetu, 1))
				*count = 0;
			return 0;
		} else if ((found = Chk1Jyoshi(bunsetu, *jyoshi))) {
			*count += found;
			if ((engine->kouseiJyoshi >> *jyoshi) & 1 && *count > JyoshiData[*jyoshi].max) {
				PrfSetResult(bunsetu, *pos, 0, apwzJyoshiMessage[*jyoshi]);
				*count = 0;
				return 1;
			}
			return 0;
		}
	}
	*count = 0;
	if (bunsetu.GetWordInfo()->fuzoLen) {
		for (i = 0; i < CHK_JYOSHI_NUM; i++) {
			if ((found = Chk1Jyoshi(bunsetu, i)))
				break;
		}
		if (i < CHK_JYOSHI_NUM) {
			*count = found;
			*jyoshi = i;
			*pos = bunsetu.GetCurrentPos();
		}
	}
	return 0;
}

/* Returns JYOSHI_*, or -1. */
short CAnalysis::PrfIsJyoshi(const CBunsetu &bunsetu)
{
	unsigned short i;

	for (i = 0; i < CHK_JYOSHI_NUM; i++) {
		if (Chk1Jyoshi(bunsetu, i) > 0)
			return i;
	}
	return -1;
}

/* Returns 1 if the attached words end with the particle, 2 if they begin with it too (only "ga"), or 0. */
short CAnalysis::Chk1Jyoshi(const CBunsetu &bunsetu, short jyoshi)
{
	const unsigned char *str;
	const unsigned char **exception;
	unsigned short fuzoLen;
	unsigned short len;
	short found = 0;

	if (jyoshi != JYOSHI_GA && (!IsMeishi(bunsetu) || IsKeishikiMeishi(bunsetu, 1)))
		return 0;
	fuzoLen = bunsetu.GetWordInfo()->fuzoLen;
	len = JyoshiData[jyoshi].len;
	if (fuzoLen < len)
		return 0;

	str = bunsetu.GetKanaString() + bunsetu.GetKanaLen() - len;
	if (jyoshi == JYOSHI_GA) {
		if ((IsMeishi(bunsetu) && !IsKeishikiMeishi(bunsetu, 1))
		    || bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & KATUYOU_RENTAI) {
			if (ystrcmp(JyoshiData[jyoshi].yomi, bunsetu.GetKanaString() + bunsetu.GetKanaLen() - fuzoLen)
			    >= 0)
				found = 1;
		}
		if (fuzoLen == len)
			return found;
	}
	if (ystrcmp(JyoshiData[jyoshi].yomi, str) >= 0) {
		fuzoLen -= len;
		if ((exception = JyoshiData[jyoshi].exceptions)) {
			for (; *exception; exception++) {
				if (fuzoLen < (len = mstrlen(*exception)))
					continue;
				if (ystrcmp(*exception, str - len) >= 0)
					return 0;
			}
		}
		return found + 1;
	}
	return 0;
}

/* Whether the word itself has the particle in it. */
int CAnalysis::Chk1JyoshiKouseiInfo(const CBunsetu &bunsetu, short jyoshi)
{
	/* HAS_KOUSEI_INFO() is redundant as written. */
	if (bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC && HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    && jyoshi + KOUSEI_INFO_JYOSHI_NO == KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK))
		return 1;
	return 0;
}
