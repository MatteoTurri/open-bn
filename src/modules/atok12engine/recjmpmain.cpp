/*
 * CAnalysis: the key that moves the cursor to a typing error (RecJmp: jump), without a change of the reading. It looks
 * in the phrases of recChg for one that is likely to come from an error, as a "kyo" left alone between two words; the
 * checks return 1 if they have found it, with its place in jumpPos. When the key is typed again with the same reading,
 * the cursor goes to the start, to the end and to the error again.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "rectbl.h"

/* A noun, and with them the suffixes and the counters. */
#define IS_MEISHI(hinsi) ((hinsi)[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
#define IS_MEISHI_ALL(hinsi) ((hinsi)[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL)
/* A proper noun. */
#define IS_KOYU(hinsi) (IS_MEISHI(hinsi) && (hinsi)[HINPOS_KOYU] & ANLHIN_KOYU_MASK)

/* RecJmpGrammarChk2(): the last phrase that can be the second one of two verbs. */
#define GRAMMAR_BUNSETU_MAX 20

/* Looks for the next place of the cursor. The checks are in this order: the first one that finds something wins. */
void CAnalysis::RecJmpMain()
{
	short first = 0;
	short converted = 0;

	if (RecJmpPreChk() == 1)
		return;
	jumpState = JUMPSTATE_MISTAKE;
	jumpFound = -1;
	recYomiLen = engine->yomiLen;
	copynum(engine->yomiLen, engine->yomi, recYomi);
	engine->yomi[engine->yomiLen] = 0;
	recYomi[engine->yomiLen] = 0;
	/* What was typed after the last conversion is converted first. */
	if (engine->yomiLen > engine->curYomiPos[engine->bunsetuNum]) {
		RecSetNewYomiJmpStart();
		if (SepRecNewYomi() != 1) {
			engine->jumpPos = 0;
			jumpState = JUMPSTATE_TOP;
			return;
		}
		converted = 1;
	} else {
		if (engine->bunsetuNum >= BUNSETU_MAX || engine->hyokiSize > HYOKI_SIZE_MAX) {
			engine->jumpPos = 0;
			jumpState = JUMPSTATE_TOP;
			return;
		}
		RecSetOrgCpy(engine->bunsetuNum);
	}
	/* The attached words of the phrase decided before are not examined. */
	if (engine->fuzoFirst && engine->fuzoFirstLen > 0
	    && engine->recChg.bunsetu[0].hinsi[NUM_04] & HINSI4_NOT_MEISHI)
		first = 1;
	if (RecJmpMitoEijiChk(first) == 1)
		return;
	/* If the recovery is on, it has already looked for these. */
	if (converted == 1 || engine->recOn != 1) {
		if (RecJmpInputOrgChk() == 1)
			return;
	}
	if (RecJmpMitoNormalChk(first) == 1)
		return;
	if (RecJmpShortYomiChk(first) == 1)
		return;
	if (RecJmpShortHyokiChk(first) == 1)
		return;
	if (RecJmpGrammarChk1(first) == 1)
		return;
	if (RecJmpShortGokanChk(first) == 1)
		return;
	if (RecJmpRareYomiChk(first) == 1)
		return;
	if (RecJmpGrammarChk2(first) == 1)
		return;
	if (RecJmpKigoChk(first) == 1)
		return;
	if (engine->bunsetuNum < engine->recChg.bunsetuNum)
		RecSetRecCpy(engine->recChg.bunsetuNum);
	if (SepProofRead(PRF_JUMP_POS, 0, 0))
		return;
	engine->jumpPos = 0;
	jumpState = JUMPSTATE_TOP;
}

/*
 * Moves on to the next place, and returns 1, if the key was typed before with the same reading and there was no
 * conversion since. The first time jumpPos is kept in jumpFound.
 */
int CAnalysis::RecJmpPreChk()
{
	if (engine->yomiLen == recYomiLen) {
		engine->yomi[engine->yomiLen] = 0;
		if (yystrcmp(engine->yomi, recYomi) == 0) {
			if (jumpState == JUMPSTATE_MISTAKE) {
				if (jumpFound == -1 && engine->jumpPos >= 0 && engine->yomiLen >= engine->jumpPos)
					jumpFound = engine->jumpPos;
				engine->jumpPos = 0;
				jumpState = JUMPSTATE_TOP;
				return 1;
			} else if (jumpState == JUMPSTATE_TOP) {
				if (jumpFound == -1 && engine->jumpPos >= 0 && engine->yomiLen >= engine->jumpPos)
					jumpFound = engine->jumpPos;
				engine->jumpPos = engine->yomiLen;
				jumpState = JUMPSTATE_END;
				return 1;
			} else if (jumpState == JUMPSTATE_END) {
				if (jumpFound == 0) {
					engine->jumpPos = 0;
					jumpState = JUMPSTATE_TOP;
					return 1;
				} else if (jumpFound > 0 && engine->yomiLen > jumpFound) {
					engine->jumpPos = jumpFound;
					jumpState = JUMPSTATE_MISTAKE;
					return 1;
				} else if (engine->yomiLen == jumpFound) {
					engine->jumpPos = 0;
					jumpState = JUMPSTATE_TOP;
					return 1;
				}
			}
		}
	}
	return 0;
}

/* A kana that was typed once too much: the place is before it. */
int CAnalysis::RecJmpInputOrgChk()
{
	register short i;
	register short j;

	for (i = 0; i < engine->yomiLen - 1; i++) {
		for (j = 0; *CutTbl[j]; j++) {
			if (ystrcmp(CutTbl[j], &engine->yomi[i]) >= 0) {
				engine->jumpPos = i + mstrlen(CutTbl[j]) - 1;
				return 1;
			}
		}
	}
	return 0;
}

/* Letters in a phrase that is not in the dictionaries (mitouroku): the place is after them. */
int CAnalysis::RecJmpMitoEijiChk(short first)
{
	short next;
	register short i;
	register short pos;

	for (i = first; i < engine->recChg.bunsetuNum; i++) {
		if (engine->recChg.bunsetu[i].hyokiNo & HYOKINO_NO_DIC) {
			for (pos = engine->recChg.yomiPos[i]; pos < engine->recChg.yomiPos[i + 1]; pos++) {
				if (IS_ALPHA(engine->yomi[pos])) {
					if (engine->yomiAttr[pos] & YOMI_FIXED)
						continue;
					break;
				}
			}
			if (pos < engine->recChg.yomiPos[i + 1]) {
				for (next = pos + 1; next <= engine->yomiLen; next++) {
					if (engine->romajiPos[next] != -1 && !IS_ALPHA(engine->yomi[next])) {
						engine->jumpPos = next;
						return 1;
					}
				}
			}
		}
	}
	return 0;
}

/* A phrase of kana that is not in the dictionaries: the place is after its first syllable. */
int CAnalysis::RecJmpMitoNormalChk(short first)
{
	short next;
	register short i;
	register short pos;

	for (i = first; i < engine->recChg.bunsetuNum; i++) {
		if (engine->recChg.bunsetu[i].hyokiNo & HYOKINO_NO_TANGO
		    && !(engine->recChg.bunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
			for (pos = engine->recChg.yomiPos[i]; pos < engine->recChg.yomiPos[i + 1]; pos++) {
				if (!IS_KANA(engine->yomi[pos]))
					break;
			}
			if (pos == engine->recChg.yomiPos[i + 1]) {
				for (next = engine->recChg.yomiPos[i] + 1; next <= engine->yomiLen; next++) {
					if (engine->romajiPos[next] != -1) {
						engine->jumpPos = next;
						return 1;
					}
				}
			}
		}
	}
	return 0;
}

/*
 * A phrase of one syllable, up to three characters: the place is after it or, if a comma or a full stop (kutouten) is
 * attached to it, before it.
 */
int CAnalysis::RecJmpShortYomiChk(short first)
{
	short len;
	short kutouten;
	unsigned char top;
	unsigned char last;
	register short i;

	for (i = first; i < engine->recChg.bunsetuNum; i++) {
		top = engine->yomi[engine->recChg.yomiPos[i]];
		last = engine->yomi[engine->recChg.yomiPos[i + 1] - 1];
		len = engine->recChg.yomiPos[i + 1] - engine->recChg.yomiPos[i];
		if (IS_KUTOUTEN(last))
			kutouten = 1;
		else
			kutouten = 0;
		if (len == 1 || (len == 2 && (engine->romajiPos[engine->recChg.yomiPos[i] + 1] == -1 || kutouten == 1))
		    || (len == 3 && engine->romajiPos[engine->recChg.yomiPos[i] + 1] == -1
		        && (engine->romajiPos[engine->recChg.yomiPos[i] + 2] == -1 || kutouten == 1))
		    || (len == 4 && engine->romajiPos[engine->recChg.yomiPos[i] + 1] == -1
		        && engine->romajiPos[engine->recChg.yomiPos[i] + 2] == -1 && kutouten == 1)) {
			if (IS_KANA(top)) {
				if (kutouten == 1)
					engine->jumpPos = engine->recChg.yomiPos[i];
				else
					engine->jumpPos = engine->recChg.yomiPos[i + 1];
				return 1;
			}
		}
	}
	return 0;
}

/* A phrase that is written with one character, but for the last one of the text. */
int CAnalysis::RecJmpShortHyokiChk(short first)
{
	short kutouten;
	unsigned char top;
	unsigned char last;
	register short i;

	for (i = first; i < engine->recChg.bunsetuNum - 1; i++) {
		top = engine->yomi[engine->recChg.yomiPos[i]];
		last = engine->yomi[engine->recChg.yomiPos[i + 1] - 1];
		if (IS_KUTOUTEN(last))
			kutouten = 1;
		else
			kutouten = 0;
		if (engine->recChg.bunsetu[i].hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI
		    || (engine->recChg.bunsetu[i].hyokiSize < 3
		        && (engine->recChg.bunsetu[i].fuzoLen == 0
		            || (engine->recChg.bunsetu[i].fuzoLen == 1 && kutouten == 1)))) {
			if (IS_KANA(top)) {
				if (kutouten == 1)
					engine->jumpPos = engine->recChg.yomiPos[i];
				else
					engine->jumpPos = engine->recChg.yomiPos[i + 1];
				return 1;
			}
		}
	}
	return 0;
}

/* A noun with no particle after it, and then a phrase that cannot follow it. */
int CAnalysis::RecJmpGrammarChk1(short first)
{
	short nextGokanLen;
	unsigned char top;
	unsigned char nextTop;
	unsigned char *hinsi;
	unsigned char *nextHinsi;
	register short i;
	register short j;

	for (i = first; i < engine->recChg.bunsetuNum - 1; i++) {
		nextGokanLen = engine->recChg.yomiPos[i + 2] - engine->recChg.yomiPos[i + 1]
		    - engine->recChg.bunsetu[i + 1].fuzoLen;
		top = engine->yomi[engine->recChg.yomiPos[i]];
		nextTop = engine->yomi[engine->recChg.yomiPos[i + 1]];
		hinsi = engine->recChg.bunsetu[i].hinsi;
		nextHinsi = engine->recChg.bunsetu[i + 1].hinsi;
		if (IS_MEISHI_ALL(hinsi) && !engine->recChg.bunsetu[i].fuzoLen && IS_KANA(top)) {
			if ((nextHinsi[HINPOS_DOSHI] && !(nextHinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)))
			    || ((nextHinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
			            || nextHinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
			        && engine->recChg.bunsetu[i + 1].hyokiSize < 3)) {
				/* "o" and "kudasa(i)" */
				if (nextHinsi[HINPOS_DOSHI] & ANLHIN_GODAN && nextGokanLen == 4 && top == KANA_O
				    && nextTop == KANA_KU && engine->yomi[engine->recChg.yomiPos[i + 1] + 1] == KANA_TA
				    && engine->yomi[engine->recChg.yomiPos[i + 1] + 2] == KANA_DAKUTEN
				    && engine->yomi[engine->recChg.yomiPos[i + 1] + 3] == KANA_SA)
					continue;
				engine->jumpPos = engine->recChg.yomiPos[i + 1];
				return 1;
			}
			if ((nextHinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI || nextHinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI
			        || nextHinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI
			        || (IS_KOYU(nextHinsi) && !IS_KOYU(hinsi)))
			    && IS_KANA(nextTop)) {
				for (j = 0; *OutSetuzoku[j]; j++) {
					if (ystrcmp(OutSetuzoku[j], &engine->yomi[engine->recChg.yomiPos[i + 1]]) >= 0)
						break;
				}
				if (!*OutSetuzoku[j]) {
					engine->jumpPos = engine->recChg.yomiPos[i + 1];
					return 1;
				}
			}
		}
		if (IS_KOYU(hinsi) && !engine->recChg.bunsetu[i].fuzoLen && IS_KANA(top)) {
			if (IS_KOYU(nextHinsi) || (engine->recChg.catSet[i] && engine->recChg.catSet[i + 1])
			    || !IS_KANA(nextTop))
				continue;
			for (j = 0; *OutSetuzoku[j]; j++) {
				if (ystrcmp(OutSetuzoku[j], &engine->yomi[engine->recChg.yomiPos[i + 1]]) >= 0)
					break;
			}
			if (!*OutSetuzoku[j]) {
				engine->jumpPos = engine->recChg.yomiPos[i + 1];
				return 1;
			}
		}
	}
	return 0;
}

/* A word (gokan = stem) of one syllable: the place is after it. */
int CAnalysis::RecJmpShortGokanChk(short first)
{
	short len;
	short next;
	unsigned char top;
	register short i;

	for (i = first; i < engine->recChg.bunsetuNum; i++) {
		top = engine->yomi[engine->recChg.yomiPos[i]];
		len = engine->recChg.yomiPos[i + 1] - engine->recChg.yomiPos[i] - engine->recChg.bunsetu[i].fuzoLen;
		if (IS_KANA(top) && RecJmpShortGokanYomiChk(&engine->yomi[engine->recChg.yomiPos[i]], len) == 1) {
			if (engine->recChg.catSet[i])
				continue;
			for (next = engine->recChg.yomiPos[i] + len; next <= engine->yomiLen; next++) {
				if (engine->romajiPos[next] != -1) {
					engine->jumpPos = next;
					return 1;
				}
			}
		}
	}
	return 0;
}

/* Whether the len characters are one of the syllables of InJumpYomi, as "kyo". */
int CAnalysis::RecJmpShortGokanYomiChk(unsigned char *str, short len)
{
	short i;

	for (i = 0; *InJumpYomi[i]; i++) {
		if (ystrcmp(InJumpYomi[i], str) >= 0) {
			if (len == mstrlen(InJumpYomi[i]))
				return 1;
			else
				return 0;
		}
	}
	return 0;
}

/* The end or the start of a phrase that is seldom right. */
int CAnalysis::RecJmpRareYomiChk(short first)
{
	unsigned char last;
	unsigned char prevLast;
	unsigned char *hinsi;
	register short pos;
	register short i;

	for (i = first; i < engine->recChg.bunsetuNum - 1; i++) {
		pos = engine->recChg.yomiPos[i + 1];
		last = engine->yomi[pos - 1];
		if (pos - engine->recChg.yomiPos[i] >= 3)
			prevLast = engine->yomi[pos - 2];
		else
			prevLast = 0;
		hinsi = engine->recChg.bunsetu[i].hinsi;
		/* "da" */
		if (!(hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) && engine->recChg.bunsetu[i].fuzoLen >= 2
		    && last == KANA_DAKUTEN && prevLast == KANA_TA && IS_KANA(engine->yomi[pos])) {
			engine->jumpPos = pos;
			return 1;
		}
		/* "tte" after a noun */
		if (IS_MEISHI_ALL(hinsi) && engine->recChg.bunsetu[i].fuzoLen == 2 && last == KANA_TE
		    && prevLast == KANA_SMALL_TU && IS_KANA(engine->yomi[pos])) {
			engine->jumpPos = pos;
			return 1;
		}
		/* The prefix "o" between two nouns. */
		if (IS_MEISHI_ALL(hinsi) && !engine->recChg.bunsetu[i].fuzoLen
		    && IS_MEISHI_ALL(engine->recChg.bunsetu[i + 1].hinsi) && engine->yomi[pos] == KANA_O
		    && (ystrcmp_w(InSettogoHyo[0],
		            (unsigned short *)&engine->recChg.hyoki[engine->recChg.hyokiPos[i + 1]])
		            >= 0
		        || ystrcmp_w(InSettogoHyo[1],
		               (unsigned short *)&engine->recChg.hyoki[engine->recChg.hyokiPos[i + 1]])
		            >= 0)) {
			engine->jumpPos = pos;
			return 1;
		}
	}
	return 0;
}

/*
 * A word written with one character after a noun with no particle, or a verb that modifies a noun after another verb or
 * an adjective. Two phrases that both have a category are not examined.
 */
int CAnalysis::RecJmpGrammarChk2(short first)
{
	unsigned char top;
	unsigned char prevLast;
	unsigned char *hinsi;
	unsigned char *prevHinsi;
	register short len;
	register short i;

	for (i = first < 1 ? 1 : first; i < engine->recChg.bunsetuNum; i++) {
		top = engine->yomi[engine->recChg.yomiPos[i]];
		len = engine->recChg.yomiPos[i + 1] - engine->recChg.yomiPos[i] - engine->recChg.bunsetu[i].fuzoLen;
		prevLast = engine->yomi[engine->recChg.yomiPos[i] - 1];
		hinsi = engine->recChg.bunsetu[i].hinsi;
		prevHinsi = engine->recChg.bunsetu[i - 1].hinsi;
		if (engine->recChg.catSet[i - 1] && engine->recChg.catSet[i])
			continue;
		if (IS_MEISHI_ALL(prevHinsi) && !engine->recChg.bunsetu[i - 1].fuzoLen
		    && engine->recChg.bunsetu[i].hyokiSize < 3 && IS_KANA(top)
		    && (len == 1 || len == 2
		        || (len == 3
		            && (engine->romajiPos[engine->recChg.yomiPos[i] + 1] == -1
		                || engine->romajiPos[engine->recChg.yomiPos[i] + 2] == -1)))
		    && (IS_SMALL_KANA(prevLast)
		        || (IS_MEISHI(hinsi) && !(hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)))
		        || (IS_MEISHI_ALL(hinsi) && len == 1 && top == KANA_I))) {
			engine->jumpPos = engine->recChg.yomiPos[i];
			return 1;
		}
		if (i <= GRAMMAR_BUNSETU_MAX
		    && (prevHinsi[HINPOS_DOSHI] & ANLHIN_GODAN || prevHinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
		        || prevHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN
		        || prevHinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U))
		    && (hinsi[HINPOS_DOSHI] & ANLHIN_GODAN || hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) && IS_KANA(top)) {
			/* NOTE: bug: must be recChg.bunsetu: the phrases converted just now are only there. */
			if (engine->curBunsetu[i].kakari == KAKARI_RENTAI) {
				engine->jumpPos = engine->recChg.yomiPos[i];
				return 1;
			}
		}
	}
	return 0;
}

/*
 * A character (kigou = sign) that is a phrase alone or with a comma or a full stop, but for the digits, the signs of
 * OutKigo and the last phrase: the place is after it.
 */
int CAnalysis::RecJmpKigoChk(short first)
{
	short len;
	unsigned char top;
	unsigned char second;
	register short i;
	register short j;

	for (i = first; i < engine->recChg.bunsetuNum - 1; i++) {
		top = engine->yomi[engine->recChg.yomiPos[i]];
		second = engine->yomi[engine->recChg.yomiPos[i] + 1];
		len = engine->recChg.yomiPos[i + 1] - engine->recChg.yomiPos[i];
		if (len == 1 || (len == 2 && IS_KUTOUTEN(second))) {
			if (top >= '0' && top <= '9')
				continue;
			for (j = 0; OutKigo[j]; j++) {
				if (top == OutKigo[j])
					break;
			}
			/* An amount of money: the yen sign has the code of the backslash. */
			if (len == 1 && engine->recChg.bunsetu[i + 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
			    && (top == '\\' || top == '$'))
				continue;
			if (!OutKigo[j]) {
				engine->jumpPos = engine->recChg.yomiPos[i + 1];
				return 1;
			}
		}
	}
	return 0;
}
