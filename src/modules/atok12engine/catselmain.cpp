/*
 * CAnalysis: the choice (sel) of the phrases that are compared to find two words that go together (kyoki). Two phrases
 * side by side come first, then the first and the third one of a row.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "catdata.h"
#include "mstrlen.h"

/*
 * Each step looks for a category between two phrases (CATMODE_*) and gives the next step by what it found. The steps
 * return CATRES_FOUND when there is nothing else to compare for now: then the next step is for the next call, when the
 * phrases have moved: B has become A and C has become B.
 */
void CAnalysis::CatSelMain()
{
	register int result;

	result = CATRES_NONE;
	for (;;) {
		if (result == CATRES_FOUND)
			break;
		switch (catStep) {
		case CATSTEP_FIRST:
			catStep = CATSTEP_BC_BNOT;
			result = CATRES_FOUND;
			break;
		case CATSTEP_AC_APRE:
			result = CatAC_APRE();
			break;
		case CATSTEP_BC_BNOT:
			result = CatBC_BNOT();
			break;
		case CATSTEP_BC_APRE_BNOT_ABNG:
			result = CatBC_APRE_BNOT_ABNG();
			break;
		case CATSTEP_BC_AFIX_BNOT_ABNG:
			result = CatBC_AFIX_BNOT_ABNG();
			break;
		case CATSTEP_BC_ANOT_BNOT_ABNG:
			result = CatBC_ANOT_BNOT_ABNG();
			break;
		case CATSTEP_BC_APRE_BTMP_ABOK:
		case CATSTEP_BC_AFIX_BTMP_ABOK:
		case CATSTEP_BC_BTMP_ACOK:
			result = CatBC_AFIX_BTMP_ABOK();
			break;
		case CATSTEP_AB_APRE_ACOK:
		case CATSTEP_AB_BCOK:
		case CATSTEP_AB_BTMP_BCOK:
			result = CatAB_AFIX_BTMP_ABOK();
			break;
		case CATSTEP_AB_APRE_BNOT:
			result = CatAB_APRE_BNOT_ABNG();
			break;
		case CATSTEP_AB_AFIX_BNOT:
			result = CatAB_AFIX_BNOT_ABNG();
			break;
		case CATSTEP_AB_ANOT_BNOT:
			result = CatAB_ANOT_BNOT_ABNG();
			break;
		case CATSTEP_AC_APRE_BNOT_ABNG_BCNG:
			result = CatAC_APRE_BNOT_ABNG_BCNG();
			break;
		case CATSTEP_AC_AFIX_BNOT_ABNG_BCNG:
			result = CatAC_AFIX_BNOT_ABNG_BCNG();
			break;
		case CATSTEP_AC_ANOT_BNOT_ABNG_BCNG:
			result = CatAC_ANOT_BNOT_ABNG_BCNG();
			break;
		}
	}
}

int CAnalysis::CatAC_APRE()
{
	catMode = CATMODE_PC;
	catFix = CATFIX_FIRST;
	if (CatMatMainNormal() == CATRES_FOUND)
		catStep = CATSTEP_AB_APRE_ACOK;
	else
		catStep = CATSTEP_AB_APRE_BNOT;
	return CATRES_FOUND;
}

int CAnalysis::CatBC_BNOT()
{
	catMode = CATMODE_BC;
	catFix = CATFIX_NONE;
	if (CatMatMainNormal() == CATRES_FOUND)
		catStep = CATSTEP_AB_BCOK;
	else
		catStep = CATSTEP_AB_ANOT_BNOT;
	return CATRES_FOUND;
}

int CAnalysis::CatBC_APRE_BNOT_ABNG()
{
	catMode = CATMODE_BC;
	catFix = CATFIX_NONE;
	if (CatMatMainNormal() == CATRES_FOUND) {
		catStep = CATSTEP_AB_BCOK;
		return CATRES_FOUND;
	} else {
		catStep = CATSTEP_AC_APRE_BNOT_ABNG_BCNG;
		return CATRES_NONE;
	}
}

int CAnalysis::CatBC_AFIX_BNOT_ABNG()
{
	catMode = CATMODE_BC;
	catFix = CATFIX_NONE;
	if (CatMatMainNormal() == CATRES_FOUND) {
		catStep = CATSTEP_AB_BCOK;
		return CATRES_FOUND;
	} else if (catBufA.fitPrev) {
		catStep = CATSTEP_AC_AFIX_BNOT_ABNG_BCNG;
		return CATRES_NONE;
	} else {
		catStep = CATSTEP_AB_ANOT_BNOT;
		return CATRES_FOUND;
	}
}

int CAnalysis::CatBC_ANOT_BNOT_ABNG()
{
	catMode = CATMODE_BC;
	catFix = CATFIX_NONE;
	if (CatMatMainNormal() == CATRES_FOUND) {
		catStep = CATSTEP_AB_BCOK;
		return CATRES_FOUND;
	} else {
		catStep = CATSTEP_AC_ANOT_BNOT_ABNG_BCNG;
		return CATRES_NONE;
	}
}

/*
 * The phrase B goes with one before it. If it goes with C only as another word, it takes that word when the pair is at
 * least as good as the first one, or when its present word always gives way; otherwise C stays alone.
 */
int CAnalysis::CatBC_AFIX_BTMP_ABOK()
{
	short result;

	catMode = CATMODE_BC;
	catFix = CATFIX_TMP;
	result = CatMatMainNormal();
	if (result == CATRES_FOUND) {
		catStep = CATSTEP_AB_BTMP_BCOK;
	} else if (result == CATRES_CHANGE) {
		if (catStep == CATSTEP_BC_AFIX_BTMP_ABOK || catStep == CATSTEP_BC_APRE_BTMP_ABOK) {
			if (catBufB.fitNext <= catBufB.fitPrev
			    || yystrcmp_w(catBufB.tango.hyoki, CatDownHyoki[0]) == 0) {
				catBufB.fitPrev = 0;
				CatBC_BTMP_Forward();
			} else {
				CatBC_BTMP_Backward();
			}
		} else if (catStep == CATSTEP_BC_BTMP_ACOK) {
			if (catBufB.fitNext <= catBufB.fitPrev2
			    || yystrcmp_w(catBufB.tango.hyoki, CatDownHyoki[0]) == 0) {
				catBufB.fitPrev2 = 0;
				CatBC_BTMP_Forward();
			} else {
				CatBC_BTMP_Backward();
			}
		}
	} else {
		catStep = CATSTEP_AB_AFIX_BNOT;
	}
	return CATRES_FOUND;
}

/* B takes the word that goes with C. */
void CAnalysis::CatBC_BTMP_Forward()
{
	catBufB.tango = catNewB.tango;
	catBufB.kohoNo = catNewB.kohoNo;
	catStep = CATSTEP_AB_BTMP_BCOK;
	mstrcpy_w(catBufB.pairHyoki, catNewB.pairHyoki);
	copynum(sizeof(catBufB.hinsi), catNewB.hinsi, catBufB.hinsi);
}

/* B keeps the word that goes with the phrase before it. */
void CAnalysis::CatBC_BTMP_Backward()
{
	catBufB.fitNext = 0;
	catBufC.fitPrev = 0;
	catBufC.state = CATKH_NOT;
	catStep = CATSTEP_AB_AFIX_BNOT;
	bunNo = prevBunNo;
}

/*
 * The phrase B goes with the one before it. If the category has made a verb or an adjective of a noun without attached
 * words, the two are compared again.
 */
int CAnalysis::CatAB_AFIX_BTMP_ABOK()
{
	if (bunNo > 0 && answers[bunNo].len - answers[bunNo].partLen[KOHOPART_WORD] == 0
	    && answers[bunNo].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	    && (catBufB.hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
	        || catBufB.hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)) {
		switch (catStep) {
		case CATSTEP_AB_BCOK:
		case CATSTEP_AB_BTMP_BCOK:
			catMode = CATMODE_AB;
			break;
		case CATSTEP_AB_APRE_ACOK:
			catMode = CATMODE_PB;
			break;
		}
		catFix = CATFIX_FIRST;
		CatMatMainSpecial();
	}
	switch (catStep) {
	case CATSTEP_AB_BCOK:
	case CATSTEP_AB_BTMP_BCOK:
		catStep = CATSTEP_BC_AFIX_BTMP_ABOK;
		break;
	case CATSTEP_AB_APRE_ACOK:
		catStep = CATSTEP_BC_APRE_BTMP_ABOK;
		break;
	}
	return CATRES_NONE;
}

int CAnalysis::CatAB_APRE_BNOT_ABNG()
{
	if (bunNo > 0) {
		catMode = CATMODE_PB;
		catFix = CATFIX_FIRST;
		if (CatMatMainSpecial() == CATRES_FOUND) {
			catStep = CATSTEP_BC_APRE_BTMP_ABOK;
			return CATRES_NONE;
		}
	}
	catStep = CATSTEP_BC_APRE_BNOT_ABNG;
	return CATRES_NONE;
}

int CAnalysis::CatAB_AFIX_BNOT_ABNG()
{
	if (bunNo > 0) {
		catMode = CATMODE_AB;
		catFix = CATFIX_FIRST;
		if (CatMatMainSpecial() == CATRES_FOUND) {
			catStep = CATSTEP_BC_AFIX_BTMP_ABOK;
			return CATRES_NONE;
		}
	}
	catStep = CATSTEP_BC_AFIX_BNOT_ABNG;
	return CATRES_NONE;
}

int CAnalysis::CatAB_ANOT_BNOT_ABNG()
{
	if (bunNo > 0) {
		catMode = CATMODE_AB;
		catFix = CATFIX_NONE;
		if (CatMatMainSpecial() == CATRES_FOUND) {
			catStep = CATSTEP_BC_AFIX_BTMP_ABOK;
			return CATRES_NONE;
		}
	}
	catStep = CATSTEP_BC_ANOT_BNOT_ABNG;
	return CATRES_NONE;
}

int CAnalysis::CatAC_APRE_BNOT_ABNG_BCNG()
{
	catMode = CATMODE_PC;
	catFix = CATFIX_FIRST;
	if (CatMatMainNormal() == CATRES_FOUND)
		catStep = CATSTEP_BC_BTMP_ACOK;
	else
		catStep = CATSTEP_AB_ANOT_BNOT;
	return CATRES_FOUND;
}

int CAnalysis::CatAC_AFIX_BNOT_ABNG_BCNG()
{
	catMode = CATMODE_AC;
	catFix = CATFIX_FIRST;
	if (CatMatMainNormal() == CATRES_FOUND)
		catStep = CATSTEP_BC_BTMP_ACOK;
	else
		catStep = CATSTEP_AB_ANOT_BNOT;
	return CATRES_FOUND;
}

/* When nothing goes together, the other division of the reading is tried: CatPostMatMain(). */
int CAnalysis::CatAC_ANOT_BNOT_ABNG_BCNG()
{
	catMode = CATMODE_AC;
	catFix = CATFIX_NONE;
	if (CatMatMainNormal() == CATRES_FOUND) {
		catStep = CATSTEP_BC_BTMP_ACOK;
	} else {
		if (bunNo == 0) {
			catMode = CATMODE_BC;
			catFix = CATFIX_NONE; /* redundant as written */
			catStep = CATSTEP_BC_ANOT_BNOT_ABNG; /* redundant as written */
			if (CatPostMatMain() == CATRES_FOUND) {
				catStep = CATSTEP_AB_BCOK;
				return CATRES_FOUND;
			}
		}
		catStep = CATSTEP_AB_ANOT_BNOT;
	}
	return CATRES_FOUND;
}
