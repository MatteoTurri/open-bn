/*
 * CAnalysis: its creation, with the comments and the pointing words that it uses.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "cmntget.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmntmanager.h"
#include "constsiji.h"
#include "siji.h"
#include <string.h>

/* cmntManager: it receives the one that is made here. */
CAnalysis::CAnalysis(CConvertEngine *engine, CManager *manager, CAtokDic *dic, CCmntManager **cmntManager)
{
	memset(this, 0, sizeof(CAnalysis));
	this->engine = engine;
	this->manager = manager;
	this->dic = dic;
	this->cmntManager = *cmntManager = new CCmntManager(engine, this, this->dic);
	siji = new CSiji(engine, this);
	excGak.InitExcGak(this->engine, this->dic, &except);
}

CAnalysis::~CAnalysis()
{
	if (cmntManager)
		delete cmntManager;
	if (siji)
		delete siji;
}

/* The state at the beginning, with the default settings of the conversion and of the proofreading (kousei). */
void CAnalysis::NakaInit()
{
	short i;

	exceptInit = 0;
	zokusei[0] = 0;
	zokusei[1] = 0;
	recNum = 0;
	recUndone = 0;
	jumpState = JUMPSTATE_END;
	jumpFound = -1;
	for (i = 0; i < 40; i++)
		repNg[i] = 0;
	engine->againOn = 1;
	engine->bunyaOn = 1;
	engine->sijiOn = 1;
	engine->komagireMode = KOMAGIRE_AUTO;
	InitFuzoOut();
	engine->kakkoHenkanOn = 1;
	InitKakkoHenkanData();
	engine->systemCmntOn = 1;
	engine->kouseiJyoshi = KOUSEIJYOSHI_ALL;
	engine->kouseiRanuki = KOUSEIRANUKI_SHOW;
	engine->kouseiBuntai = KOUSEIBUNTAI_NONE;
	engine->kouseiSyusyoku = 1;
	engine->kouseiUkemi = 0;
	engine->kouseiHitei = 1;
	engine->kanaCmntOn = 1;
	engine->syouhyouCmntOn = 0;
	engine->goyouCmntOn = 1;
	engine->kouseiCode = 0;
	engine->userCmntOn = 1;
	engine->cmntKugiriOn = 1;
	engine->cmntFukugoOn = 0;
	engine->cmntFukugoEiOn = 0;
}
