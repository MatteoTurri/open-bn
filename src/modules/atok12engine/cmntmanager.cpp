/*
 * CCmntManager: when the comments of a phrase are looked for, and where each goes: the data of the proofreading
 * (kousei) to a list of their own, the others to the text of CCmntString.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmntmanager.h"
#include "cmanager.h"
#include "dicget.h"
#include "isvalidcmnt.h"
#include "mstrlen.h"

CCmntManager::CCmntManager(CConvertEngine *engine, CAnalysis *analysis, CAtokDic *dic)
        : CCmntString(engine, analysis, dic)
{}

CCmntManager::~CCmntManager()
{}

void CCmntManager::initCmnt(short no)
{
	int i;

	for (i = no; i < BUNSETU_MAX; i++)
		kouseiCmntInJikoho[i] = 0;
	kouseiCmnt.init();
	CCmntString::initCmnt(no);
}

int CCmntManager::updateAllCmnt()
{
	int i;
	int found;
	tagDICGET get;

	found = 0;
	if (!engine->userCmntOn && !engine->systemCmntOn)
		return 0;
	analysis->SetDicgetForCmnt(engine->bunsetuStart, &get, 1);
	analysis->GetHinsi(&get);
	for (i = 0; i < BUNSETU_MAX; i++)
		kouseiCmntInJikoho[i] = 0;
	single = 0;
	if (engine->manager->cmntGuideOn == 1)
		withSubst = 1;
	else
		withSubst = 0;
	for (i = engine->bunsetuStart; i < engine->bunsetuStart + engine->bunsetuNum; i++) {
		if (engine->bunsetu[i].hyokiNo & HYOKINO_SUBST)
			found |= 1;
		else
			found |= SearchAllCmntAt(i, 0);
	}
	return found;
}

int CCmntManager::updateCmnt(short no, const unsigned short *str)
{
	int found;
	tagDICGET get;

	found = 0;
	if (!engine->userCmntOn && !engine->systemCmntOn)
		return 0;
	analysis->SetDicgetForCmnt(no, &get, 1);
	analysis->GetHinsi(&get);
	clearWordCmntStr(no);
	if (engine->manager->cmntGuideOn == 1) {
		withSubst = 1;
		if (str && *str && engine->bunsetu[no].hyokiNo) {
			found = 1;
			setWordCmntStr(no, str);
		}
	} else {
		withSubst = 0;
		if (str && *str) {
			found = 1;
			setWordCmntStr(no, str);
		}
		/* The caller has the comments: they are read again only if there is data of the proofreading. */
		if (!getKouseiCmntInJikohoFlagAt(no))
			return str && *str;
	}
	single = 1;
	if (engine->yomiPos[no + 1] - engine->yomiPos[no] - engine->bunsetu[no].fuzoLen > DIC_YOMI_SIZE - 1
	    || engine->bunsetu[no].hyokiSize > (DIC_HYOKI_SIZE - 1) * 2)
		return 0;
	if (engine->bunsetu[no].hyokiNo & HYOKINO_SUBST)
		return found;
	if (!(engine->bunsetu[no].hyokiNo & HYOKINO_CMNT) && !getKouseiCmntInJikohoFlagAt(no))
		return 0;
	return SearchAllCmntAt(no, 1);
}

void CCmntManager::moveCmntLeft(short n)
{
	if (engine->bunsetuStart + engine->bunsetuNum <= n) {
		initCmnt(0);
	} else if (n > 0) {
		const short total = engine->bunsetuStart + engine->bunsetuNum;
		int i;

		copynum(total - n, &kouseiCmntInJikoho[n], kouseiCmntInJikoho);
		for (i = total - n; i < BUNSETU_MAX; i++)
			kouseiCmntInJikoho[i] = 0;
		kouseiCmnt.moveLeft(n);
		CCmntString::moveCmntLeft(n);
	}
}

int CCmntManager::SetCmntInfo(short no, const tagCMNTGET *cmnt, int substWord, int *found)
{
	if (bIsKouseiDataCmnt(*cmnt)) {
		kouseiCmntInJikoho[no] = 1;
		kouseiCmnt.appendAt(no, *cmnt);
		return 1;
	} else {
		return CCmntString::SetCmntInfo(no, cmnt, substWord, found);
	}
	return 1; /* redundant as written */
}

void CCmntManager::clearWordCmntStr(short no)
{
	kouseiCmnt.clearAt(no);
	CCmntString::clearWordCmntStr(no);
}

CKouseiCmntData *CCmntManager::getKouseiCmntFirstAt(short no)
{
	return kouseiCmnt.getFirst(no);
}

CKouseiCmntData *CCmntManager::getKouseiCmntNextAt(short no)
{
	return kouseiCmnt.getNext(no);
}
