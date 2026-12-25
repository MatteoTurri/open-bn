/*
 * CAnalysis: one round of the analysis, that divides the reading into phrases (bunsetu); the callers repeat it, as
 * CManager::LoopStc(). A round examines two phrases together, B and the one after it, C; when B is decided they move: A
 * goes out, B becomes A, C becomes B.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "exceptmanager.h"

/*
 * How the analysis works. `start` is where B begins in the reading, startA where A does.
 * - A division is a way of cutting the reading after `start`: a phrase B (answers[i]) and the one after it, C. There
 *   are up to three: the first one has the longest B, that ends at readStart.
 * - A candidate (koho) is a word of the dictionaries with an ending and attached words that can follow it. ParaMake()
 *   makes those of C for one division, and picks the best one: kohoNo[i], -1 if no word fits.
 * - SepSpdMain() drops the other divisions when the first one is likely enough; SepSelMain() gives points to those that
 *   are left, and the best one is bunNo. Then CatSelMain() can take another word, one that goes with that of a phrase
 *   nearby (a category).
 * - SepOutMainA() writes A in the members out* of the engine, SepSftMainBC() moves the phrases and finds the divisions
 *   of the new B. A is kept back for a round because a category with C can still change its word.
 * So the first two calls of SepMainKernel() for a reading give no phrase: they only find the first B and the first A.
 */
int CAnalysis::sepamain()
{
	short result;

	yomi = engine->yomi;
	yomiAttr = engine->yomiAttr;
	romajiPos = engine->romajiPos;
	yomiEnd = engine->anlYomiEnd;
	start = engine->anlStart;
	readStart = engine->anlReadStart;
	SepFuzoFirst(engine->paraMode);
	while (1) {
		SepMainFirst();
		if (engine->anlYomiEnd == 0)
			result = SEPRES_END;
		else
			result = SepMainKernel();
		if (result & SEPRES_BUNSETU && (engine->paraMode == PARAMODE_STEP || engine->paraMode == PARAMODE_ALL)
		    && engine->bunsetuStart + engine->bunsetuNum == 0 && engine->komagireLen > 0
		    && (start < engine->komagireLen || !engine->fuzoFirst)) {
			/*
			 * The decided phrase was put before the reading (komagire), but it was divided or it does not
			 * take the attached words: the reading is analysed again without it.
			 */
			SepFuzoFirstRestore();
			start = readStart = 0;
			sepainit(SEPAINIT_ALL, 0, 0);
			SetKomagireStat(0);
			continue;
		}
		break;
	}
	SepFuzoFirstRestore();
	SepMainLast(result);
	if (result & SEPRES_END && engine->paraMode == PARAMODE_ALL) {
		if (engine->recOn == 1 || engine->eijiOn)
			result |= SEPRES_REC;
		if (engine->againOn == 1 && engine->catOn == 1 && engine->henkanMode != HENKANMODE_FUKUGO)
			result |= SEPRES_AGAIN;
		if (engine->bunyaOn == 1 && engine->henkanMode != HENKANMODE_FUKUGO)
			result |= SEPRES_BUNYA;
	}
	engine->anlStart = start;
	engine->anlReadStart = readStart;
	return result;
}

/* One round. Returns SEPRES_*; 0 = no phrase yet, or the reading must go on before one can be decided. */
short CAnalysis::SepMainKernel()
{
	register short sepRes;
	register short outRes;
	short result;
	short loop = 0;
	const short loopMax = 100;
	short ret;
	CExceptManager manager(except, engine, this);
	short jinmei[3] = { 0 };

	if (start >= yomiEnd) {
		/* Only A is left. */
	} else if (readStart >= yomiEnd) {
		bunNo = 0; /* B goes up to the end: there is no C */
	} else if (affixDone == 0) {
		if (answerNum == 0) {
			answerPos = answers[0].len;
			ParaInit(0);
			if (catStep == CATSTEP_AC_APRE)
				ParaInitFuzo();
			answerNum = 1;
		}
		bunNo = 0;
retry:
		if (loop++ > loopMax) {
			sepRes = 0;
			goto end;
		}
		while (1) {
			ret = manager.ApplyRule();
			if (manager.RULE_DONE == ret) {
				ParaInit(0); /* the rule has changed, and with it how far the analysis can go */
				continue;
			} else if (manager.NO_RULE == ret) {
				sepRes = 0;
				goto end;
			}
			break;
		}
		/* C for each division; answerPos moves back to the end of its B. */
		for (;;) {
			if (loop++ > loopMax) {
				sepRes = 0;
				goto end;
			}
			result = manager.exceptParaMake();
			if (result == 0 || engine->paraMode == PARAMODE_NEXT) {
				sepRes = result;
				goto end;
			}
			switch (answerNum) {
			case 1:
				answerNum++;
				if (manager.uraMakeOK()) {
					SepSpdMain();
				} else {
					answers[2].len = 0;
					answers[1].len = 0;
				}
				if (answers[1].len) {
					answerPos -= answers[0].len - answers[1].len;
					ParaInit(1);
					continue;
				}
			case 2:
				answerNum++;
				if (answers[2].len) {
					answerPos -= answers[1].len - answers[2].len;
					ParaInit(1);
					continue;
				} else if (catStep == CATSTEP_AC_APRE && answers[2].route == KOHOROUTE_TAIGEN
				    && start + answerPos >= engine->komagireLen) {
					/* The words attached to the phrase before the reading: ParaInitFuzo(). */
					ParaInit(1);
					dicEnd = 1;
					continue;
				}
			case 3:
				if (engine->henkanMode == HENKANMODE_FUKUGO
				    && (engine->fukugoKind == FUKUGO_ALL || engine->fukugoKind == FUKUGO_JINMEI)) {
					short i;

					for (i = 0; i < 3; i++)
						jinmei[i] = ParaChgJinmei(i);
				}
				SepSelMain();
				ret = manager.checkResult();
				/* The rule was cancelled, or it begins where this B ends: C is looked for again. */
				if (manager.RESULT_CANCELLED == ret || manager.RESULT_WAIT_OVER == ret) {
					ParaInit(0);
					if (manager.RESULT_CANCELLED == ret) {
						answerNum = 1;
						answerPos = answers[0].len;
					} else {
						answerNum = bunNo + 1;
						answerPos = answers[bunNo].len;
					}
					goto retry;
				}
				if (bunNo == 0 && kohoNo[0] == -1)
					catStep = CATSTEP_BC_BNOT;
				else if (engine->catOn == 1)
					CatSelMain();
				break;
			default:
				break;
			}
			break;
		}
	}
	if (engine->henkanMode == HENKANMODE_FUKUGO
	    && (engine->fukugoKind == FUKUGO_JINMEI || engine->fukugoKind == FUKUGO_ALL))
		jinmeiA = jinmei[bunNo];
	if (start == 0) {
		outRes = 0; /* there is no A yet */
		engine->startA = 0;
	} else {
		outRes = SepOutMainA();
	}
	if (outRes & SEPRES_END)
		sepRes = outRes;
	else
		sepRes = SepSftMainBC(outRes);
end:
	return sepRes;
}

/* Goes on from the call before: the phrase before the first one, the exceptions, where the analysis begins. */
void CAnalysis::SepMainFirst()
{
	if (exceptInit == 1) {
		except.init(start, engine, dic);
		CatDicProNounImi();
		exceptInit = 0;
	}
	engine->outHyokiSize = 0;
	jumpState = JUMPSTATE_END;
	jumpFound = -1;
	if (engine->paraMode != PARAMODE_NEXT && catStep == CATSTEP_FIRST
	    && (engine->decEnable || engine->preKariEnable == PREKAKU_WORD)
	    && (engine->henkanMode == HENKANMODE_AUTO || (start == 0 && readStart == 0)))
		SepGetMainP();
	/* The candidates of a phrase that is there already: they begin at the head of yomi. */
	if (engine->paraMode == PARAMODE_NEXT) {
		savedStart = start;
		savedReadStart = readStart;
		start = readStart = 0;
	}
	if (contOn == 1) {
		/* After a phrase that went out the caller has the place of the next one, A: the analysis is at B. */
		if (contTop <= start) {
			start = contStart;
			readStart = contReadStart;
		} else if (engine->henkanMode == HENKANMODE_AUTO && engine->yomiCut > 0) {
			engine->startA -= engine->yomiCut;
			start = contStart - engine->yomiCut;
			readStart = contReadStart - engine->yomiCut;
			except.hosei(engine->yomiCut);
		}
		contOn = 0;
	} else if (engine->henkanMode == HENKANMODE_AUTO && engine->yomiCut > 0) {
		engine->startA -= engine->yomiCut;
		except.hosei(engine->yomiCut);
	}
}

/* Keeps where the analysis is for the next call, and gives the caller the place of the phrase that comes next. */
void CAnalysis::SepMainLast(short result)
{
	if (result & SEPRES_BUNSETU || (engine->bunsetuNum == 0 && engine->fuzoFirst)) {
		if ((engine->paraMode == PARAMODE_STEP || engine->paraMode == PARAMODE_ALL)
		    && engine->bunsetuStart + engine->bunsetuNum == 0 && engine->fuzoFirst && engine->komagireLen > 0) {
			/* The decided phrase is no longer before the reading. */
			start -= engine->komagireLen;
			readStart -= engine->komagireLen;
			engine->startA -= engine->komagireLen;
			except.komagireHosei(engine->komagireLen);
			engine->komagireLen = engine->komagireWordLen = 0;
		}
		contOn = 1;
		contStart = start;
		contReadStart = readStart;
		start = contTop = engine->startA;
	}
	if (engine->paraMode == PARAMODE_NEXT) {
		start = savedStart;
		readStart = savedReadStart;
	}
	engine->yomiCut = 0;
	lastParaMode = engine->paraMode;
}
