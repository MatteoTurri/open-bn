/*
 * CExceptManager: the rules of the exceptions in the loop of the analysis. Before each phrase the reading is limited to
 * the next cut; then a rule that the phrase does not follow is cancelled, and the analysis is made again.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "exceptmanager.h"
#include "canalysis.h"
#include "cconvertengine.h"

CExceptManager::CExceptManager(EXCEPT &except, CConvertEngine *engine, CAnalysis *analysis)
        : except(except), engine(engine), analysis(analysis), APPLIED(0), NO_RULE(1), RULE_DONE(2), RESULT_OK(3),
          RESULT_CANCELLED(4), RESULT_WAIT_OVER(5)
{
	searchCut = 0;
	searchMoved = 0;
	searched = 0;
}

CExceptManager::~CExceptManager()
{}

short CExceptManager::ApplyRule()
{
	paraMode = engine->paraMode;
	yomiEnd = analysis->yomiEnd;
	if (engine->paraMode != PARAMODE_STEP && engine->paraMode != PARAMODE_ALL) {
		if (engine->paraMode == PARAMODE_KUGIRI)
			except.skip(analysis->yomi, analysis->yomiEnd);
		return APPLIED;
	}
	if (!searched) {
		searchCut = except.cut;
		searchMoved = except.search(analysis->yomi, analysis->yomiEnd, engine->paraMode == PARAMODE_ALL);
		searched = 1;
	}
	/* Up to a cut the reading is analysed as if it ended there. */
	switch (except.state) {
	case EXCSTATE_WAIT_HEAD:
		if (except.cut < engine->komagireLen) {
			except.cancel();
			return RULE_DONE;
		}
		waitPos = except.cut;
		if (waitPos < analysis->readStart) {
			except.cancel();
			return RULE_DONE;
		}
		paraMode = PARAMODE_STEP; /* a phrase may end where the rule begins, but it does not have to */
		break;
	case EXCSTATE_FIRST_CUT:
		if (except.cut < engine->komagireLen) {
			except.cancel();
			return RULE_DONE;
		}
		if (except.cut < analysis->readStart) {
			except.cancel();
			return RULE_DONE;
		} else if (except.cut == analysis->readStart) {
			except.success();
			return RULE_DONE;
		}
		paraMode = PARAMODE_ALL;
		yomiEnd = except.cut;
		width = except.width;
		break;
	case EXCSTATE_NEXT_CUT:
		if (except.cut < engine->komagireLen) {
			except.cancel();
			return RULE_DONE;
		}
		paraMode = PARAMODE_ALL;
		yomiEnd = except.cut;
		width = except.width;
		break;
	case EXCSTATE_3:
		break;
	default:
		yomiEnd = except.cut;
		if (yomiEnd == analysis->readStart
		    || (searchCut == yomiEnd && searchMoved != 0 && engine->paraMode != PARAMODE_ALL))
			return NO_RULE; /* there is nothing more to analyse than the last time */
		width = 0;
		break;
	}
	return APPLIED;
}

short CExceptManager::exceptParaMake()
{
	short result;
	const short oldMode = engine->paraMode;
	const short oldEnd = analysis->yomiEnd;

	engine->paraMode = paraMode;
	analysis->yomiEnd = yomiEnd;
	result = analysis->ParaMake();
	if (result == 0 && except.state == EXCSTATE_WAIT_HEAD && oldMode == PARAMODE_ALL) {
		engine->paraMode = PARAMODE_ALL;
		result = analysis->ParaMake(); /* nothing more will be typed */
	}
	engine->paraMode = oldMode;
	analysis->yomiEnd = oldEnd;
	return result;
}

int CExceptManager::uraMakeOK()
{
	if (except.lastCut == analysis->readStart)
		return 0;
	else if (except.state == EXCSTATE_NEXT_CUT)
		return 0;
	return 1;
}

short CExceptManager::checkResult()
{
	const short no = analysis->kohoNo[analysis->bunNo];

	switch (except.state) {
	case EXCSTATE_WAIT_HEAD:
		if (waitPos == analysis->start + analysis->answers[analysis->bunNo].len) {
			except.success();
			return RESULT_WAIT_OVER;
		} else if (waitPos < analysis->start + analysis->answers[analysis->bunNo].len) {
			except.cancel();
		}
		break;
	case EXCSTATE_FIRST_CUT:
		if (no != -1
		    && yomiEnd == analysis->start + analysis->answers[analysis->bunNo].len + analysis->koho[no].len) {
			if (width >= analysis->koho[no].len) { /* the phrase begins where the rule does, or inside it */
				except.cancel();
				return RESULT_CANCELLED;
			} else {
				except.success();
			}
		}
		break;
	case EXCSTATE_NEXT_CUT:
		if (no == -1 || analysis->koho[no].len != width) {
			except.cancel();
			return RESULT_CANCELLED;
		} else {
			except.success();
		}
		break;
	case EXCSTATE_3:
		break;
	default:
		break;
	}
	return RESULT_OK;
}
