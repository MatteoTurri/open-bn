/*
 * CAnalysis: what the new examination of the phrases (SepAgain) reads of a phrase. The first ones are those that are
 * already decided, then come those of the reading. While CSiji puts another word in place of a pointing word, that
 * phrase has the reading and the written form of the other word.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constsiji.h"
#include "cconvertengine.h"
#include "canalysis.h"
#include "siji.h"

/* The reading of the phrase, and its length. str can be 0. */
short CAnalysis::AgnGetKanaString(short no, unsigned char **str)
{
	if (siji && siji->IsSwapped_SiAndSe() && no == siji->GetIndexSi())
		return siji->GetYomiK(str);

	if (no >= agnDecNum) {
		if (str)
			*str = engine->yomi + engine->yomiPos[no - agnDecNum];
		return engine->yomiPos[no - agnDecNum + 1] - engine->yomiPos[no - agnDecNum];
	} else {
		if (str)
			*str = &engine->decYomi[engine->decYomiPos[no]];
		return engine->decYomiPos[no + 1] - engine->decYomiPos[no];
	}
}

/* The attributes of its reading: YOMI_*. */
short CAnalysis::AgnGetKanaAttribute(short no, unsigned char **attr)
{
	if (siji && siji->IsSwapped_SiAndSe() && no == siji->GetIndexSi())
		return siji->GetAtrK(attr);

	if (no >= agnDecNum) {
		if (attr)
			*attr = engine->yomiAttr + engine->yomiPos[no - agnDecNum];
		return engine->yomiPos[no - agnDecNum + 1] - engine->yomiPos[no - agnDecNum];
	} else {
		if (attr)
			*attr = &engine->decYomiAttr[engine->decYomiPos[no]];
		return engine->decYomiPos[no + 1] - engine->decYomiPos[no];
	}
}

/* Its written form, and the length in characters. */
short CAnalysis::AgnGetMentionString(short no, unsigned short **str)
{
	if (siji && siji->IsSwapped_SiAndSe() && no == siji->GetIndexSi())
		return siji->GetHyokiK(str);

	if (no >= agnDecNum) {
		if (str)
			*str = (unsigned short *)((unsigned char *)engine->hyoki + engine->agnHyokiPos[no - agnDecNum]);
		return (engine->agnHyokiPos[no - agnDecNum + 1] - engine->agnHyokiPos[no - agnDecNum]) / 2;
	} else {
		if (str)
			*str = (unsigned short *)&engine->decHyoki[engine->decHyokiPos[no]];
		return (engine->decHyokiPos[no + 1] - engine->decHyokiPos[no]) / 2;
	}
}

HTBL2 *CAnalysis::AgnGetWordInfo(short no)
{
	if (siji && siji->IsSwapped_SiAndSe() && no == siji->GetIndexSi())
		return siji->GetInfoK();

	if (no >= agnDecNum)
		return &engine->agnBunsetu[no - agnDecNum];
	else
		return &engine->decBunsetu[no];
}

/* Whether a category chose its word, or the user refused the pair: CATSET_*. */
unsigned char CAnalysis::AgnGetCatState(short no)
{
	if (no >= agnDecNum)
		return engine->agnCatSet[no - agnDecNum];
	else
		return engine->decCatSet[no];
}

/* Where the other word of the category is: CATPOS_*. */
unsigned char CAnalysis::AgnGetCatPos(short no)
{
	if (no >= agnDecNum)
		return engine->agnCatPos[no - agnDecNum];
	else
		return engine->decCatPos[no];
}
