/*
 * CAnalysis: two corrections of the proofreading: an open bracket and its close one (kakko) are written in the same
 * form; and the characters that not every machine has are pointed out.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "issonant.h"
#include "kouseidata.h"
#include "mstrlen.h"

#define CODE_MESSAGE_MAX 80
#define HYOKI_MAX (READING_MAX / 2)

/*
 * Gives the form of each bracket in the first num phrases of the conversion, or in those already decided, to the other
 * one of its pair, if this can still change. Returns whether something changed.
 */
int CAnalysis::PrfAlignAllKakko(short num)
{
	short i;
	int changed = 0;
	CBunsetu bunsetu(engine, manager);

	for (i = 0; i < num + bunsetu.GetMikakuteiPos(); i++) {
		bunsetu.SetCurrentPos(i);
		if (AlignKakko(bunsetu, bunsetu.GetActivePos()))
			changed = 1;
	}
	return changed;
}

/* no: the phrase of the conversion that the user has just chosen. */
int CAnalysis::PrfAlignKakko(short no)
{
	CBunsetu bunsetu(engine, manager);

	bunsetu.SetCurrentPos(bunsetu.GetMikakuteiPos() + no);
	return AlignKakko(bunsetu, bunsetu.GetMikakuteiPos());
}

/* Gives to the other bracket of the pair, from the phrase `start` on, the form of this one. */
int CAnalysis::AlignKakko(const CBunsetu &bunsetu, short start)
{
	short i;
	short depth = 1;
	unsigned char kakko;
	unsigned short hyoki;

	kakko = bunsetu.GetKanaString()[0];
	if (!IsKakkoYomi(bunsetu.GetKanaString(), bunsetu.GetKanaLen()))
		return 0;

	if (IsOpenKakko(kakko)) {
		for (i = bunsetu.GetCurrentPos() + 1; i < bunsetu.GetTotalWordNum(); i++) {
			if (bunsetu.GetKanaAttribute(i)[0] & YOMI_FIXED)
				continue;
			if (IsKakkoYomi(bunsetu.GetKanaString(i), bunsetu.GetKanaLen(i))) {
				if (kakko == bunsetu.GetKanaString(i)[0])
					depth++;
				else if (IsMatchKakko(kakko, bunsetu.GetKanaString(i)[0]))
					depth--;
				if (depth == 0)
					break;
			}
		}
	} else {
		for (i = bunsetu.GetCurrentPos() - 1; i >= 0; i--) {
			if (i < start)
				return 0;
			if (bunsetu.GetKanaAttribute(i)[0] & YOMI_FIXED)
				continue;
			if (IsKakkoYomi(bunsetu.GetKanaString(i), bunsetu.GetKanaLen(i))) {
				if (kakko == bunsetu.GetKanaString(i)[0])
					depth++;
				else if (IsMatchKakko(bunsetu.GetKanaString(i)[0], kakko))
					depth--;
				if (depth == 0)
					break;
			}
		}
	}

	if (depth == 0 && start <= i && bunsetu.IsReplacable(i)) {
		hyoki = GetMatchKakkoHyoki(bunsetu.GetMentionString()[0]);
		if (hyoki) {
			bunsetu.GetMentionString(i)[0] = hyoki;
			return 1;
		}
	}
	return 0;
}

/* The message lists the characters that are not standard, if the word has more than one character. */
int CAnalysis::PrfChkCharCode(const CBunsetu &bunsetu)
{
	int i;
	int found = 0;
	const int len = bunsetu.GetWordInfo()->hyokiSize / 2;
	const unsigned short *const hyoki = bunsetu.GetMentionString();
	unsigned short *message = 0;

	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_SOTO) && !(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_RIREKI)
	    && !(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_AUTO)
	    && !(bunsetu.GetWordInfo()->hinsi[NUM_04] & HINSI4_CODE))
		return 0;

	unsigned short allKind;
	unsigned short *kind = new unsigned short[HYOKI_MAX + 1];

	allKind = engine->GetUCSStringAttribute(UCSATTR_CODE, bunsetu.GetMentionString(), len, kind);
	if (allKind & KIND_NOT_SJIS)
		allKind |= KIND_NOT_JIS;
	if (allKind & KIND_USER_DEFINED)
		allKind |= KIND_NOT_JIS;
	if (allKind & KIND_NOT_JIS)
		message = new unsigned short[CODE_MESSAGE_MAX + 1];

	for (i = 0; i < len; i++) {
		if (!message)
			break;
		if (isNonStandardCode(hyoki[i], kind[i])) {
			if (!found)
				mstrcpy_w(message, wzNonStdCodeMessage);

			int messageLen = mstrlen_w(message);

			if (messageLen + 1 >= CODE_MESSAGE_MAX)
				break;
			if (len >= 2) {
				if (!found) {
					message[messageLen++] = WC_FULLWIDTH_COLON;
				} else {
					int j;

					for (j = i - 1; j >= 0; j--) {
						if (hyoki[j] == hyoki[i])
							break;
					}
					if (j >= 0)
						continue;
				}
				message[messageLen] = hyoki[i];
				message[messageLen + 1] = 0;
			}
			found = 1;
		}
	}

	if (found)
		PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0, message);
	delete[] message;
	delete[] kind;
	return found;
}

/* kind: KIND_* of the character. */
int CAnalysis::isNonStandardCode(unsigned short c, unsigned short kind)
{
	if (kind & (KIND_NOT_JIS | KIND_NOT_SJIS) && engine->kouseiCode & KOUSEICODE_NOT_JIS)
		return 1;
	if (kind & KIND_NOT_SJIS && engine->kouseiCode & KOUSEICODE_NOT_SJIS)
		return 1;
	if (kind & KIND_USER_DEFINED && engine->kouseiCode & KOUSEICODE_USER_DEFINED)
		return 1;
	return 0;
}
