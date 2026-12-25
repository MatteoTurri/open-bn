/*
 * CAnalysis: the correction (recovery, Rec) of a reading with typing errors: "konyaku" for "konnyaku", "kyuuu" for
 * "kyuu", "syufuku" for "syuufuku", or a kana for another one. The reading is copied from the members rec* to the
 * engine with the corrections and converted again; the new phrases are kept only if they are better.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "cdecisionbunsetu.h"
#include "kana.h"
#include "mstrlen.h"
#include "recchg.h"

/* What RecMainChkChg(), RecMainChkCut() and RecMainChkAdd() return. */
#define RECCHK_NONE 0
#define RECCHK_CHANGED 1
#define RECCHK_SKIP 2 /* what is at recSrcPos must stay as it is: recSkip */

/* The letters of a syllable with "n" of ChgTbl. */
#define CHG_ROMAJI_LEN 4

/* recChg.bunsetuNum tells the caller what to do: the new phrases, 0 = none, -1 = none, as the user took one back. */
void CAnalysis::SepRecover()
{
	switch (engine->recMode) {
	case RECMODE_CORRECT:
		if (RecMain() != 1) {
			if (recUndone > 0)
				engine->recChg.bunsetuNum = -1;
			else
				engine->recChg.bunsetuNum = 0;
		}
		break;
	case RECMODE_CLEAR:
		recUndone = 0;
		recNum = 0;
		break;
	case RECMODE_JUMP:
		RecJmpMain();
		break;
	}
}

/* Returns 1 if the reading was corrected and the new phrases are better; if not, the reading is as it was typed. */
int CAnalysis::RecMain()
{
	short result = 0;

	RecMainFirst();
	if (!engine->kanaInput) {
		if (RecChkRmbufKana() == 1) {
			/* The English words first: the other corrections begin from the reading that has them. */
			result = RecEiji();
			recEiji = result == 1;
			if (result == 1)
				RecSetBakInfo();
			result = (RecMainRoma() == 1 || recEiji) ? 1 : 0;
		} else if (RecChkRmbufEiji() == 1) {
			recKanaOnly = 1;
			result = RecMainKana();
		} else {
			return 0;
		}
	} else {
		result = RecMainKana();
	}
	if (result == 1) {
		RecSetNewYomiRecStart();
		if (SepRecNewYomi() != 1) {
			recUndone = 0;
			recNum = 0;
			RecSetOrgRecover();
			return 0;
		}
		if (RecMainSelect(recEiji) == 1) {
			engine->anlStart = start;
			engine->anlReadStart = readStart;
			engine->anlYomiEnd = yomiEnd;
			return 1;
		} else {
			recUndone = 0;
			recNum = 0;
			RecSetOrgRecover();
			return 0;
		}
	}
	return 0;
}

/* Sees what the user has done with the last corrections, and prepares the copies of the reading. */
void CAnalysis::RecMainFirst()
{
	if (recUndone > 0)
		RecOutRevivalMain();
	if (recNum > 0)
		RecOutMain();
	RecSetOrgBak();
	RecSetChkStart();
	recUndone = 0;
	recNum = 0;
	recRomajiDiff = 0;
	recSkip = 0;
	recKanaOnly = 0;
	recEiji = 0;
	m0string(recEijiAttr, sizeof(recEijiAttr));
}

/* The corrections of a reading that was typed in letters. */
int CAnalysis::RecMainRoma()
{
	short result = 0;

	if (engine->recOn != 1)
		return 0;
	recSrcPos = 0;
	recDstPos = 0;
	recDstRomajiPos = 0;
	while (recSrcPos < recYomiLen) {
		if (recNum >= RECCHG_MAX) {
			RecSetOrgNokori();
			break;
		}
		if (recSrcPos < recChkStart) {
			RecMainSetOrg();
		} else if (recSkip > 0) {
			RecMainSetOrg();
			recSkip--;
		} else if (RecMainChkChg()) {
			if (!recSkip)
				result = 1;
		} else if (RecMainChkCut()) {
			if (!recSkip)
				result = 1;
		} else if (RecMainChkAdd()) {
			if (!recSkip)
				result = 1;
		} else {
			RecMainSetOrg();
		}
	}
	if (result == 1) {
		engine->yomi[recDstPos] = 0;
		engine->yomiLen = recDstPos;
		engine->romajiLen = recDstRomajiPos;
		return 1;
	} else {
		return 0;
	}
}

/* An "n" that was typed once too much or too few before a vowel or a syllable with "n" or "y". Returns RECCHK_*. */
int CAnalysis::RecMainChkChg()
{
	register short len;
	register short no;

	if (!(engine->recRomajiRules & RECROMAJI_N))
		return RECCHK_NONE;
	if (!recSrcPos)
		return RECCHK_NONE;
	for (no = 0; *ChgTbl[no].yomi; no++) {
		if (ystrcmp(ChgTbl[no].yomi, &recYomi[recSrcPos]) >= 0) {
			short newLen;
			short i;
			unsigned char toUpper;

			len = mstrlen(ChgTbl[no].yomi);
			newLen = 2;
			if (RecChkKotei(len) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (ChgTbl[no].yomi[0] == KANA_N && ChgTbl[no].yomi[1] == KANA_N && recSrcPos > 0
			    && recYomi[recSrcPos - 1] == KANA_N) { /* recSrcPos > 0: redundant as written */
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (RecChkBoin(no) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (RecChkChgNYO(no) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			RecSetInf(recSrcPos, recDstPos, RECCHG_CHG, no, len);
			if (RecOutSearch() != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			mstrcpy(&engine->yomi[recDstPos], ChgTbl[no].newYomi);
			/* NOTE: bug: recSrcPos and recDstPos are exchanged; the same below. */
			copynum(newLen, &recYomiAttr[recDstPos], &engine->yomiAttr[recSrcPos]);
			copynum(newLen, &recYomiState[recDstPos], &engine->yomiState[recSrcPos]);
			engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos] + recRomajiDiff;
			engine->romajiPos[recDstPos + 1] = engine->romajiPos[recDstPos] + 2;
			engine->romajiPos[recDstPos + 2] = engine->romajiPos[recDstPos] + CHG_ROMAJI_LEN;
			if (IS_UPPER(recRomaji[recRomajiPos[recSrcPos]]))
				toUpper = 'a' - 'A';
			else
				toUpper = 0;
			for (i = 0; i < CHG_ROMAJI_LEN; i++)
				engine->romaji[recDstRomajiPos + i] = ChgTbl[no].newRomaji[i] - toUpper;
			recRomajiDiff += CHG_ROMAJI_LEN - (recRomajiPos[recSrcPos + len] - recRomajiPos[recSrcPos]);
			recSrcPos += len;
			recDstPos += newLen;
			recDstRomajiPos += CHG_ROMAJI_LEN;
			recNum++;
			recSkip = 0;
			return RECCHK_CHANGED;
		}
	}
	return RECCHK_NONE;
}

/* A kana that was typed once too much, the last one of an entry of CutTbl. Returns RECCHK_*. */
int CAnalysis::RecMainChkCut()
{
	register short len;
	register short no;

	for (no = 0; *CutTbl[no]; no++) {
		if (ystrcmp(CutTbl[no], &recYomi[recSrcPos]) >= 0) {
			short newLen;
			short i;

			len = mstrlen(CutTbl[no]);
			newLen = len - 1;
			if (RecChkKotei(len) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (RecChkCutScope(no, len) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (RecChkCutYomi(no) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			RecSetInf(recSrcPos, recDstPos, RECCHG_CUT, no, len);
			if (RecOutSearch() != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			copynum(newLen, CutTbl[no], &engine->yomi[recDstPos]);
			copynum(newLen, &recYomiAttr[recSrcPos], &engine->yomiAttr[recDstPos]);
			copynum(newLen, &recYomiState[recSrcPos], &engine->yomiState[recDstPos]);
			for (i = 0; i <= newLen; i++) {
				if (recRomajiPos[recSrcPos + i] == -1)
					engine->romajiPos[recDstPos + i] = -1;
				else
					engine->romajiPos[recDstPos + i] = recRomajiPos[recSrcPos + i] + recRomajiDiff;
			}
			for (i = recRomajiPos[recSrcPos]; i < recRomajiPos[recSrcPos + newLen]; i++, recDstRomajiPos++)
				engine->romaji[recDstRomajiPos] = recRomaji[i];
			recRomajiDiff -= recRomajiPos[recSrcPos + len] - recRomajiPos[recSrcPos + newLen];
			recSrcPos += len;
			recDstPos += newLen;
			recNum++;
			recSkip = 0;
			return RECCHK_CHANGED;
		}
	}
	return RECCHK_NONE;
}

/* A "u" that is missing after an entry of AddTbl. Returns RECCHK_*. */
int CAnalysis::RecMainChkAdd()
{
	register short len;
	register short no;

	if (!(engine->recRomajiRules & RECROMAJI_LONG))
		return RECCHK_NONE;
	for (no = 0; *AddTbl[no]; no++) {
		if (ystrcmp(AddTbl[no], &recYomi[recSrcPos]) >= 0
		    && recYomi[recSrcPos + mstrlen(AddTbl[no])] != KANA_U) {
			short newLen;
			short i;

			len = mstrlen(AddTbl[no]);
			newLen = len + 1;
			if (RecChkKotei(len) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (RecChkYoon(no, len) != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			if (recDstPos + newLen >= READING_MAX - 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			RecSetInf(recSrcPos, recDstPos, RECCHG_ADD, no, len);
			if (RecOutSearch() != 1) {
				recSkip = len;
				return RECCHK_SKIP;
			}
			copynum(newLen, AddTbl[no], &engine->yomi[recDstPos]);
			engine->yomi[recDstPos + len] = KANA_U;
			copynum(newLen, &recYomiAttr[recSrcPos], &engine->yomiAttr[recDstPos]);
			engine->yomiAttr[recDstPos + len] = engine->yomiAttr[recDstPos + len - 1];
			copynum(newLen, &recYomiState[recSrcPos], &engine->yomiState[recDstPos]);
			engine->yomiState[recDstPos + len] = engine->yomiState[recDstPos + len - 1];
			for (i = 0; i < newLen; i++) {
				if (recRomajiPos[recSrcPos + i] == -1)
					engine->romajiPos[recDstPos + i] = -1;
				else
					engine->romajiPos[recDstPos + i] = recRomajiPos[recSrcPos + i] + recRomajiDiff;
			}
			engine->romajiPos[recDstPos + newLen] = engine->romajiPos[recDstPos + newLen - 1] + 1;
			for (i = recRomajiPos[recSrcPos]; i < recRomajiPos[recSrcPos + len]; i++, recDstRomajiPos++)
				engine->romaji[recDstRomajiPos] = recRomaji[i];
			if (IS_UPPER(engine->romaji[recDstRomajiPos - 1]))
				engine->romaji[recDstRomajiPos++] = 'U';
			else
				engine->romaji[recDstRomajiPos++] = 'u';
			recRomajiDiff++;
			recSrcPos += len;
			recDstPos += newLen;
			recNum++;
			recSkip = 0;
			return RECCHK_CHANGED;
		}
	}
	return RECCHK_NONE;
}

/* The corrections of a reading that was typed in kana. */
int CAnalysis::RecMainKana()
{
	short result = 0;

	if (engine->recOn != 1)
		return 0;
	recSrcPos = 0;
	recDstPos = 0;
	recDstRomajiPos = 0;
	while (recSrcPos < recYomiLen) {
		if (recNum >= RECCHG_MAX) {
			RecSetOrgNokori();
			break;
		}
		if (recSrcPos < recChkStart)
			RecMainSetOrg();
		else if (RecMainChkHandaku() == 1)
			result = 1;
		else if (RecMainChkDaku() == 1)
			result = 1;
		else if (RecMainChkTu() == 1)
			result = 1;
		else if (RecMainChkWa() == 1)
			result = 1;
		else
			RecMainSetOrg();
	}
	if (result == 1) {
		engine->yomi[recDstPos] = 0;
		engine->yomiLen = recDstPos;
		engine->romajiLen = recDstRomajiPos;
		return 1;
	} else {
		return 0;
	}
}

/* Changes a handakuten that must be a dakuten. Returns 1 if there was one at recSrcPos. */
int CAnalysis::RecMainChkHandaku()
{
	if (engine->recKanaRules & RECKANA_DAKUTEN && recYomi[recSrcPos] == KANA_HANDAKUTEN) {
		if (engine->yomiAttr[recSrcPos] & YOMI_FIXED)
			return 0;
		if (RecChkHandakuDaku() != 1)
			return 0;
		RecSetInf(recSrcPos, recDstPos, RECCHG_KANA, RECKANANO_HANDAKUTEN, 1);
		if (RecOutSearch() != 1)
			return 0;
		engine->yomi[recDstPos] = KANA_DAKUTEN;
		engine->yomiAttr[recDstPos] = recYomiAttr[recSrcPos];
		engine->yomiState[recDstPos] = recYomiState[recSrcPos];
		engine->romajiPos[recDstPos] = -1;
		engine->romajiPos[recDstPos + 1] = recRomajiPos[recSrcPos + 1];
		engine->romaji[recDstRomajiPos] = KANA_DAKUTEN;
		recSrcPos++;
		recDstPos++;
		recDstRomajiPos++;
		recNum++;
		return 1;
	}
	return 0;
}

/* Changes a dakuten that must be a handakuten. */
int CAnalysis::RecMainChkDaku()
{
	if (engine->recKanaRules & RECKANA_DAKUTEN && recYomi[recSrcPos] == KANA_DAKUTEN) {
		if (engine->yomiAttr[recSrcPos] & YOMI_FIXED)
			return 0;
		if (RecChkHandakuDaku() != 1)
			return 0;
		RecSetInf(recSrcPos, recDstPos, RECCHG_KANA, RECKANANO_DAKUTEN, 1);
		if (RecOutSearch() != 1)
			return 0;
		engine->yomi[recDstPos] = KANA_HANDAKUTEN;
		engine->yomiAttr[recDstPos] = recYomiAttr[recSrcPos];
		engine->yomiState[recDstPos] = recYomiState[recSrcPos];
		engine->romajiPos[recDstPos] = -1;
		engine->romajiPos[recDstPos + 1] = recRomajiPos[recSrcPos + 1];
		engine->romaji[recDstRomajiPos] = KANA_HANDAKUTEN;
		recSrcPos++;
		recDstPos++;
		recDstRomajiPos++;
		recNum++;
		return 1;
	}
	return 0;
}

/* Changes a "tu" that must be small. */
int CAnalysis::RecMainChkTu()
{
	if (engine->recKanaRules & RECKANA_TU && recYomi[recSrcPos] == KANA_TU) {
		if (engine->yomiAttr[recSrcPos] & YOMI_FIXED)
			return 0;
		if (RecChkTu() != 1)
			return 0;
		RecSetInf(recSrcPos, recDstPos, RECCHG_KANA, RECKANANO_TU, 1);
		if (RecOutSearch() != 1)
			return 0;
		engine->yomi[recDstPos] = KANA_SMALL_TU;
		engine->yomiAttr[recDstPos] = recYomiAttr[recSrcPos];
		engine->yomiState[recDstPos] = recYomiState[recSrcPos];
		engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos];
		engine->romajiPos[recDstPos + 1] = recRomajiPos[recSrcPos + 1];
		engine->romaji[recDstRomajiPos] = KANA_SMALL_TU;
		recSrcPos++;
		recDstPos++;
		recDstRomajiPos++;
		recNum++;
		return 1;
	}
	return 0;
}

/* Changes a "wa" that must be "wo". */
int CAnalysis::RecMainChkWa()
{
	if (engine->recKanaRules & RECKANA_WA && recYomi[recSrcPos] == KANA_WA) {
		if (engine->yomiAttr[recSrcPos] & YOMI_FIXED)
			return 0;
		if (RecChkWa() != 1)
			return 0;
		RecSetInf(recSrcPos, recDstPos, RECCHG_KANA, RECKANANO_WA, 1);
		if (RecOutSearch() != 1)
			return 0;
		engine->yomi[recDstPos] = KANA_WO;
		engine->yomiAttr[recDstPos] = recYomiAttr[recSrcPos];
		engine->yomiState[recDstPos] = recYomiState[recSrcPos];
		engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos];
		engine->romajiPos[recDstPos + 1] = recRomajiPos[recSrcPos + 1];
		engine->romaji[recDstRomajiPos] = KANA_WO;
		recSrcPos++;
		recDstPos++;
		recDstRomajiPos++;
		recNum++;
		return 1;
	}
	return 0;
}

/* Copies the kana at recSrcPos as it is, with those that were typed by the same letters. */
void CAnalysis::RecMainSetOrg()
{
	register short num = 1;
	short i;

	while (recSrcPos < recYomiLen) {
		engine->yomi[recDstPos] = recYomi[recSrcPos];
		engine->yomiAttr[recDstPos] = recYomiAttr[recSrcPos];
		engine->yomiState[recDstPos] = recYomiState[recSrcPos];
		if (recRomajiPos[recSrcPos] == -1) {
			engine->romajiPos[recDstPos] = -1;
			if (recSkip > 0)
				recSkip--;
		} else {
			engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos] + recRomajiDiff;
		}
		recSrcPos++;
		recDstPos++;
		if (engine->kanaInput == 1 || recKanaOnly == 1) {
			engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos];
			if (recRomajiPos[recSrcPos - 1] == -1)
				i = recRomajiPos[recSrcPos] - 1;
			else
				i = recRomajiPos[recSrcPos - 1];
			engine->romaji[recDstRomajiPos++] = recRomaji[i];
			return;
		}
		if (recRomajiPos[recSrcPos] != -1) {
			engine->romajiPos[recDstPos] = recRomajiPos[recSrcPos] + recRomajiDiff;
			break;
		}
		num++;
	}
	for (i = recRomajiPos[recSrcPos - num]; i < recRomajiPos[recSrcPos]; i++, recDstRomajiPos++)
		engine->romaji[recDstRomajiPos] = recRomaji[i];
}

/*
 * Whether the new phrases are better. It counts, in the old ones and in the new ones, those for which no word was found
 * (NO_TANGO) and that begin with a kana or, if isEiji, with a letter too: they must not become more.
 */
int CAnalysis::RecMainSelect(short isEiji)
{
	short orgNum;
	short newNum;
	short orgEijiNum;
	short newEijiNum;
	register short i;
	register short j;

	orgNum = 0;
	orgEijiNum = 0;
	for (i = 0; i < engine->bunsetuNum; i++) {
		if (engine->curBunsetu[i].hyokiNo & HYOKINO_NO_TANGO
		    && !(engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
			if (!isEiji && IS_KANA(orgYomi[orgBunsetuPos[i]]))
				orgNum++;
			if (isEiji && (IS_KANA(orgYomi[orgBunsetuPos[i]]) || IS_ALPHA(orgYomi[orgBunsetuPos[i]]))) {
				orgNum++;
				for (j = orgBunsetuPos[i]; j < orgBunsetuPos[i + 1]; j++) {
					if (IS_ALPHA(orgYomi[j]) && !(orgYomiAttr[j] & YOMI_FIXED)) {
						if ((j > 0 && (IS_KANA(orgYomi[j - 1]) || IS_ALPHA(orgYomi[j - 1])))
						    || (j + 1 < orgYomiLen
						        && (IS_KANA(orgYomi[j + 1]) || IS_ALPHA(orgYomi[j + 1])))) {
							orgEijiNum++;
							break;
						}
					}
				}
			}
		}
	}
	newNum = 0;
	newEijiNum = 0;
	for (i = 0; i < engine->recChg.bunsetuNum; i++) {
		if (engine->recChg.bunsetu[i].hyokiNo & HYOKINO_NO_TANGO
		    && !(engine->recChg.bunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
			if (!isEiji && IS_KANA(engine->yomi[engine->recChg.yomiPos[i]]))
				newNum++;
			if (isEiji
			    && (IS_KANA(engine->yomi[engine->recChg.yomiPos[i]])
			        || IS_ALPHA(engine->yomi[engine->recChg.yomiPos[i]]))) {
				newNum++;

				int hasEiji = 0;

				for (j = engine->recChg.yomiPos[i]; j < engine->recChg.yomiPos[i + 1]; j++) {
					if (IS_ALPHA(engine->yomi[j]) && !(engine->yomiAttr[j] & YOMI_FIXED)) {
						hasEiji = 1;
						if ((j > 0
						        && (IS_KANA(engine->yomi[j - 1])
						            || IS_ALPHA(engine->yomi[j - 1])))
						    || (j + 1 < engine->yomiLen
						        && (IS_KANA(engine->yomi[j + 1])
						            || IS_ALPHA(engine->yomi[j + 1])))) {
							newEijiNum++;
							break;
						}
					}
				}
				if (!hasEiji && IsEijiWordNext(i))
					return 0;
			}
		}
	}
	if (engine->bunsetuNum <= engine->recChg.bunsetuNum) {
		if (orgEijiNum > 0 && !newEijiNum && newNum <= orgNum) {
			if (RecMainSelectEiji())
				return 1;
			else
				return 0; /* redundant as written */
		}
		return RecMainSelectInc(orgNum, newNum);
	} else {
		return RecMainSelectDec(orgNum, newNum);
	}
}

/* A character that divides the words (kabe = wall). */
int CAnalysis::IsYomiKabe(unsigned char c)
{
	return c == ',' || c == '.' || c == KANA_TOUTEN || c == KANA_KUTEN;
}

/* Whether the phrase `no` is beside an English word that was recovered, with a comma or a full stop between them. */
int CAnalysis::IsEijiWordNext(short no)
{
	short i;

	for (i = 0; i < recNum; i++) {
		if (recInf[i].out.kind == RECCHG_EIJI) {
			short bunNo;

			for (bunNo = 1; engine->recChg.yomiPos[bunNo] <= recInf[i].newPos; bunNo++)
				;
			bunNo--;
			if ((bunNo + 1 == no && IsYomiKabe(engine->yomi[engine->recChg.yomiPos[no] - 1]))
			    || (bunNo == no + 1 && IsYomiKabe(engine->yomi[engine->recChg.yomiPos[no + 1] - 1])))
				return 1;
		}
	}
	return 0;
}

/* All the letters that were alone are in a word now: always good. */
int CAnalysis::RecMainSelectEiji()
{
	return 1;
}

/*
 * The phrases are as many as before or more. Good if none is without a word any more, and the corrections explain those
 * that are more; or if fewer are without a word, and all the corrections are of the sure kinds.
 */
int CAnalysis::RecMainSelectInc(short orgNum, short newNum)
{
	short sureNum;
	short goodNum;
	register short i;
	register short bunNo;

	if (orgNum > 0 && !newNum) {
		if (engine->bunsetuNum == engine->recChg.bunsetuNum)
			return 1;
		for (i = 0, sureNum = 0, goodNum = 0; i < recNum; i++) {
			if (recInf[i].out.kind == RECCHG_EIJI) {
				goodNum++;
				continue;
			}
			if (recInf[i].out.kind == RECCHG_CUT
			    && (recInf[i].out.no == RECCUT_SMALL_TU || recInf[i].out.no == RECCUT_N)) {
				sureNum++;
				goodNum++;
				continue;
			}
			for (bunNo = 1; recInf[i].pos >= engine->curYomiPos[bunNo]; bunNo++)
				;
			if (engine->curBunsetu[bunNo - 1].hyokiNo & HYOKINO_NO_TANGO
			    && !(engine->curBunsetu[bunNo - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
			    && IS_KANA(recYomi[engine->curYomiPos[bunNo - 1]])) {
				if (recInf[i].out.kind == RECCHG_ADD) {
					goodNum++;
					continue;
				}
				if (recInf[i].out.kind == RECCHG_CHG
				    && (recInf[i].out.no == RECCHG_NNI_I || recInf[i].out.no == RECCHG_NNO_O)) {
					goodNum++;
					continue;
				}
			}
		}
		if (recNum == sureNum)
			return 1;
		if (engine->recChg.bunsetuNum - engine->bunsetuNum <= goodNum)
			return 1;
	} else if (engine->bunsetuNum == engine->recChg.bunsetuNum && orgNum > newNum) {
		for (i = 0, sureNum = 0; i < recNum; i++) {
			/* NOTE: bug: must be recInf[i]: after an English word all the corrections count as sure. */
			if (recInf[0].out.kind == RECCHG_EIJI)
				sureNum++;
			else if (recInf[i].out.kind == RECCHG_CUT
			    && (recInf[i].out.no == RECCUT_SMALL_TU || recInf[i].out.no == RECCUT_N))
				sureNum++;
		}
		if (recNum == sureNum)
			return 1;
	}
	return 0;
}

/*
 * The phrases are fewer than before: good, if those without a word are not more, or none is left when a kana was
 * exchanged (RECCHG_KANA), and RecChkChgNNA() agrees.
 */
int CAnalysis::RecMainSelectDec(short orgNum, short newNum)
{
	if (orgNum < newNum)
		return 0;
	if (newNum > 0) {
		short i;

		for (i = 0; i < recNum; i++) {
			if (recInf[i].out.kind == RECCHG_KANA)
				return 0;
		}
	}
	if (RecChkChgNNA() != 1)
		return 0;
	return 1;
}
