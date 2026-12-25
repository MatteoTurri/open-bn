/*
 * CBunsetu: the phrases of the text for the proofreading. The numbers of the engine begin from the first phrase that
 * is not decided.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "cbunsetu.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "mstrlen.h"

CBunsetu::CBunsetu(CConvertEngine *engine, CManager *manager)
{
	this->engine = engine;
	this->manager = manager;
	bunsetuNum = this->engine->bunsetuStart + this->engine->bunsetuNum;
	activeNum = this->engine->bunsetuNum;
	kakuteiNum = this->engine->decEnable ? this->engine->decBunsetuNum : 0;
	totalNum = bunsetuNum + kakuteiNum;
}

/* activeNum is not set: nothing asks for GetActivePos() after this one. */
CBunsetu::CBunsetu(CConvertEngine *engine, CManager *manager, short pos)
{
	this->engine = engine;
	this->manager = manager;
	bunsetuNum = this->engine->bunsetuStart + this->engine->bunsetuNum;
	kakuteiNum = this->engine->decEnable ? this->engine->decBunsetuNum : 0;
	totalNum = bunsetuNum + kakuteiNum;
	SetCurrentPos(pos);
}

CBunsetu::~CBunsetu()
{}

int CBunsetu::IsKakuteiBunsetu(short no) const
{
	return no < kakuteiNum;
}

int CBunsetu::IsReplacable(short no) const
{
	unsigned char *attr;

	if (IsKakuteiBunsetu(no))
		return 0;
	attr = GetKanaAttribute(no);
	for (short i = 0; i < GetKanaLen(no); i++, attr++) {
		if (*attr & YOMI_FIXED)
			return 0;
	}
	return 1;
}

void CBunsetu::SetCurrentPos(short no)
{
	currentPos = no;
	wordInfo = GetWordInfo(no);
	kanaLen = GetKanaLen(no);
	kanaString = GetKanaString(no);
	mentionLen = GetMentionLen(no);
	mentionString = GetMentionString(no);
}

short CBunsetu::GetCurrentPos() const
{
	return currentPos;
}

HTBL2 *CBunsetu::GetWordInfo(short no) const
{
	if (no >= kakuteiNum)
		return &engine->bunsetu[no - kakuteiNum];
	else
		return &engine->decBunsetu[no];
}

unsigned short CBunsetu::GetKanaLen(short no) const
{
	if (no >= kakuteiNum)
		return engine->yomiPos[no - kakuteiNum + 1] - engine->yomiPos[no - kakuteiNum];
	else
		return engine->decYomiPos[no + 1] - engine->decYomiPos[no];
}

unsigned char *CBunsetu::GetKanaString(short no) const
{
	if (no >= kakuteiNum)
		return engine->yomi + engine->yomiPos[no - kakuteiNum];
	else
		return engine->decYomi + engine->decYomiPos[no];
}

unsigned char *CBunsetu::GetKanaAttribute(short no) const
{
	if (no >= kakuteiNum)
		return engine->yomiAttr + engine->yomiPos[no - kakuteiNum];
	else
		return engine->decYomiAttr + engine->decYomiPos[no];
}

unsigned short CBunsetu::GetMentionLen(short no) const
{
	if (no >= kakuteiNum)
		return engine->hyokiPos[no - kakuteiNum + 1] - engine->hyokiPos[no - kakuteiNum];
	else
		return engine->decHyokiPos[no + 1] - engine->decHyokiPos[no];
}

unsigned short *CBunsetu::GetMentionString(short no) const
{
	if (no >= kakuteiNum)
		return (unsigned short *)((unsigned char *)engine->hyoki + engine->hyokiPos[no - kakuteiNum]);
	else
		return (unsigned short *)(engine->decHyoki + engine->decHyokiPos[no]);
}

int CBunsetu::ReplaceMentionString(const unsigned short *hyoki)
{
	return ReplaceMentionString(GetCurrentPos(), hyoki);
}

int CBunsetu::ReplaceMentionString(short no, const unsigned short *hyoki)
{
	short pos;
	short len;
	short oldLen;

	if (no < kakuteiNum)
		return 0;

	len = mstrlen_w(hyoki);
	if (len > HYOKI_LEN_MAX
	    || (len > (oldLen = GetMentionLen(no) / sizeof(unsigned short))
	        && engine->hyokiStart + engine->hyokiSize + (len - oldLen) * sizeof(unsigned short) > HYOKI_SIZE_MAX))
		return 0;

	if (no < totalNum - 1)
		copynum_w((engine->hyokiPos[bunsetuNum] - engine->hyokiPos[no + 1 - kakuteiNum])
		        / sizeof(unsigned short),
		    GetMentionString(no + 1), GetMentionString(no + 1) + (len - oldLen));
	copynum_w(len, hyoki, GetMentionString(no));

	if (engine->bunsetuStart <= (pos = no - kakuteiNum)) {
		for (pos++; pos <= bunsetuNum; pos++)
			engine->hyokiPos[pos] = engine->hyokiPos[pos] + (len - oldLen) * sizeof(unsigned short);
		engine->hyokiSize = engine->hyokiPos[bunsetuNum];
	} else {
		/* A phrase before the first that can change: hyokiPos counts from that one, which has moved. */
		for (; pos >= 0; pos--)
			engine->hyokiPos[pos] = engine->hyokiPos[pos] - (len - oldLen) * sizeof(unsigned short);
		engine->hyoki = engine->hyoki + (len - oldLen);
		engine->hyokiStart = engine->hyokiStart + (len - oldLen) * sizeof(unsigned short);
	}
	manager->hyokiSize = engine->hyokiStart + engine->hyokiSize;
	SetCurrentPos(GetCurrentPos());
	return 1;
}
