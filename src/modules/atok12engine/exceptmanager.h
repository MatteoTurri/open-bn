/*
 * CExceptManager: applies the exceptions of the dictionaries (EXCEPT) to the analysis, one phrase at a time.
 */

#ifndef ATOK12ENGINE_EXCEPTMANAGER_H
#define ATOK12ENGINE_EXCEPTMANAGER_H

class CAnalysis;
class CConvertEngine;
class EXCEPT;

class CExceptManager {
public:
	CExceptManager(EXCEPT &except, CConvertEngine *engine, CAnalysis *analysis);
	~CExceptManager();
	/* Before the analysis of a phrase: how far it can go. One of the first three results. */
	short ApplyRule();
	/* The analysis with what ApplyRule() has decided. */
	short exceptParaMake();
	/* Whether the second choice for the phrase can be made too. */
	int uraMakeOK();
	/* After the analysis: whether the phrase follows the rule. One of the last three results. */
	short checkResult();

private:
	EXCEPT &except;
	short width;
	unsigned short waitPos;     /* the phrase must end here, for the rule to begin after it */
	unsigned short searchCut;   /* the cut before EXCEPT::search() */
	unsigned short searchMoved; /* its result */
	int searched;
	unsigned short paraMode; /* CConvertEngine::paraMode and CAnalysis::yomiEnd for exceptParaMake() */
	unsigned short yomiEnd;
	CConvertEngine *engine;
	CAnalysis *analysis;

public:
	/* The results. */
	const short APPLIED;
	const short NO_RULE;
	const short RULE_DONE; /* the rule has changed: ApplyRule() again */
	const short RESULT_OK;
	const short RESULT_CANCELLED;
	const short RESULT_WAIT_OVER;
};

#endif
