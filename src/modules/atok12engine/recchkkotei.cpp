/*
 * CAnalysis: whether a correction of the reading (recovery) can be made at recSrcPos. What looks like a typing error
 * can be right: "ookii iwasi ga" (a big sardine) has three "i" in a row, and all are good. Here are the words and the
 * phrases that must stay as they are; each function returns 1 if the correction is good and 0 if it is not.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "rectbl.h"

/* The len characters are not typed as they are (kotei = fixed), nor are they an English word. */
int CAnalysis::RecChkKotei(short len)
{
	short i;

	for (i = 0; i < len; i++) {
		/* NOTE: bug: must be recYomiAttr: after an added "u" the engine has other characters at recSrcPos. */
		if (engine->yomiAttr[recSrcPos + i] & YOMI_FIXED)
			return 0;
		if (recEiji && recEijiAttr[recSrcPos + i])
			return 0;
	}
	return 1;
}

/* There are no kana in what was typed. */
int CAnalysis::RecChkRmbufKana()
{
	short i;

	for (i = 0; i < engine->romajiLen; i++) {
		if (IS_KANA_CODE(engine->romaji[i]))
			return 0;
	}
	return 1;
}

/* There are no letters. */
int CAnalysis::RecChkRmbufEiji()
{
	register short i;

	for (i = 0; i < engine->romajiLen; i++) {
		if (IS_ALPHA(engine->romaji[i]))
			return 0;
	}
	return 1;
}

/* The entry `no` of CutTbl, len characters long, is one that the user wants to correct, and it is not part of a row. */
int CAnalysis::RecChkCutScope(short no, short len)
{
	register short i;

	if ((no == RECCUT_N && !(engine->recRomajiRules & RECROMAJI_N))
	    || (no == RECCUT_SMALL_TU && !(engine->recRomajiRules & RECROMAJI_SMALL_TU))
	    || ((no < RECCUT_SMALL_TU || no > RECCUT_N) && !(engine->recRomajiRules & RECROMAJI_LONG)))
		return 0;
	/* The same kana before or after them: more than one too much. */
	if (no == RECCUT_I || no == RECCUT_U || no == RECCUT_O || no == RECCUT_SMALL_TU || no == RECCUT_N) {
		if ((recSrcPos > 0 && recYomi[recSrcPos] == recYomi[recSrcPos - 1])
		    || (recYomiLen - len > recSrcPos && recYomi[recSrcPos] == recYomi[recSrcPos + len]))
			return 0;
	}
	if (recEiji)
		return 1;
	/* The first "u" is a phrase of its own. */
	if (no == RECCUT_U) {
		for (i = 0; recSrcPos > engine->curYomiPos[i]; i++)
			;
		if (recSrcPos == engine->curYomiPos[i] && recSrcPos + 1 == engine->curYomiPos[i + 1])
			return 0;
	}
	return 1;
}

/* The kana of the entry `no` of CutTbl are not the end of a phrase and the start of the next one. */
int CAnalysis::RecChkCutYomi(short no)
{
	short len;
	register short i;

	for (i = 1; recSrcPos >= engine->curYomiPos[i]; i++)
		;
	/* "i" and "iin" (clinic, committee). */
	if (no == RECCUT_I && recSrcPos == engine->curYomiPos[i] - 1
	    && engine->curYomiPos[i] - engine->curYomiPos[i - 1] >= 3
	    && engine->curYomiPos[i + 1] - engine->curYomiPos[i] == 3 && recYomi[recSrcPos + 3] == KANA_N)
		return 0;
	/* An adjective in "kii" or "sii" and a noun with "i", of three characters or more and with attached words. */
	if ((no == RECCUT_KI || no == RECCUT_SI) && recSrcPos == engine->curYomiPos[i] - 2
	    && engine->curBunsetu[i - 1].hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	    && engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
	    && engine->curYomiPos[i + 1] - engine->curYomiPos[i] - engine->curBunsetu[i].fuzoLen >= 3
	    && engine->curBunsetu[i].fuzoLen)
		return 0;
	/* The particle "ni" and an adjective or a verb that begins with "ii". */
	if (no == RECCUT_NI && recSrcPos == engine->curYomiPos[i] - 1) {
		len = engine->curYomiPos[i + 1] - engine->curYomiPos[i];
		if ((len == 2 && engine->curBunsetu[i].hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U))
		    || (len >= 3
		        && (engine->curBunsetu[i].hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
		            || engine->curBunsetu[i].hinsi[HINPOS_DOSHI] & (ANLHIN_GODAN | ANLHIN_ICHIDAN))))
			return 0;
	}
	/* What is before them has a kana too much, too. */
	if (recSrcPos >= 3 && no >= RECCUT_KO && no < RECCUT_I
	    && ((recYomi[recSrcPos - 2] == KANA_N && recYomi[recSrcPos - 1] == KANA_N)
	        || (recYomi[recSrcPos - 2] == KANA_SMALL_TU && recYomi[recSrcPos - 1] == KANA_SMALL_TU)))
		return 0;
	return 1;
}

/*
 * A "u" can be missing after the entry `no` of AddTbl; len is its length. It must begin a phrase that is not a word of
 * the dictionaries, or that is no longer than it, or that goes on as a word of AddPlus; or be that of RecChkAddElse().
 */
int CAnalysis::RecChkYoon(short no, short len)
{
	short bunLen;
	short addLen;
	register short i;

	if ((len <= recSrcPos && ystrcmp(AddTbl[no], &recYomi[recSrcPos - len]) >= 0)
	    || (recSrcPos + len + len <= recYomiLen && ystrcmp(AddTbl[no], &recYomi[recSrcPos + len]) >= 0))
		return 0;
	for (i = 0; recSrcPos > engine->curYomiPos[i]; i++)
		;
	if (recSrcPos == engine->curYomiPos[i]) {
		bunLen = engine->curYomiPos[i + 1] - engine->curYomiPos[i];
		addLen = mstrlen(AddTbl[no]);
		if (recYomiLen > recSrcPos + addLen + 1) {
			if ((recYomi[recSrcPos + addLen] == KANA_N && recYomi[recSrcPos + addLen + 1] == KANA_N)
			    || (recYomi[recSrcPos + addLen] == KANA_SMALL_TU
			        && recYomi[recSrcPos + addLen + 1] == KANA_SMALL_TU))
				return 0;
			if (IS_SMALL_KANA(recYomi[recSrcPos + addLen]))
				return 0;
		}
		if (recNum > 0 && RecChkYoonPostCut(no) != 1)
			return 0;
		if (recYomiLen > recSrcPos + addLen + 2 && RecChkYoonPreNNNN(no, addLen) != 1)
			return 0;
		if (bunLen <= addLen)
			return 1;
		if (engine->curBunsetu[i].hyokiNo & HYOKINO_NO_TANGO
		    && !(engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			return 1;
		if (RecChkAddPlus(bunLen) == 1)
			return 1;
	} else if (i > 0 && RecChkAddElse(no, i) == 1) {
		return 1;
	}
	return 0;
}

/* The words "nyuushu" and "shuuju", if the first syllable was corrected just now. */
int CAnalysis::RecChkYoonPostCut(short no)
{
	REC_INF *prev;

	prev = &recInf[recNum - 1];
	if (prev->out.kind == RECCHG_CUT && recSrcPos == prev->pos + mstrlen(CutTbl[prev->out.no])) {
		if (prev->out.no == RECCUT_NYU && no == RECADD_SYU)
			return 0;
		if (prev->out.no == RECCUT_SYU && no == RECADD_JYU)
			return 0;
	}
	return 1;
}

/* The words where a syllable and two "n" follow, as "shuninn". */
int CAnalysis::RecChkYoonPreNNNN(short no, short len)
{
	unsigned char c;

	c = recYomi[recSrcPos + len];
	if (recYomi[recSrcPos + len + 1] == KANA_N && recYomi[recSrcPos + len + 2] == KANA_N) {
		if (no == RECADD_SYU
		    && (c == KANA_I || c == KANA_E || c == KANA_O || c == KANA_KA || c == KANA_KU || c == KANA_KE
		        || c == KANA_SI || c == KANA_SE || c == KANA_TI || c == KANA_TE || c == KANA_NI || c == KANA_HA
		        || c == KANA_HI || c == KANA_WA))
			return 0;
		if (no == RECADD_JYU
		    && (c == KANA_I || c == KANA_KA || c == KANA_KE || c == KANA_SA || c == KANA_SI || c == KANA_NA
		        || c == KANA_NI || c == KANA_FU || c == KANA_MO))
			return 0;
	}
	if (recYomi[recSrcPos + len + 2] == KANA_N && recYomi[recSrcPos + len + 3] == KANA_N && no == RECADD_SYU
	    && ((c == KANA_SA && recYomi[recSrcPos + len + 1] == KANA_DAKUTEN)
	        || (c == KANA_TA && recYomi[recSrcPos + len + 1] == KANA_DAKUTEN)))
		return 0;
	return 1;
}

/* A vowel (boin) after "n", for the entry `no` of ChgTbl: it can be the start of the next phrase. */
int CAnalysis::RecChkBoin(short no)
{
	unsigned char c1;
	unsigned char c2;
	unsigned char next1;
	unsigned char next2;
	register short i;

	c1 = ChgTbl[no].yomi[0];
	c2 = ChgTbl[no].yomi[1];
	if (c1 == KANA_N && (c2 == KANA_A || c2 == KANA_I || c2 == KANA_O)) {
		for (i = 0; recSrcPos > engine->curYomiPos[i]; i++)
			;
		if (recSrcPos != engine->curYomiPos[i] - 1) {
			return 0;
		} else {
			next1 = recYomi[engine->curYomiPos[i] + 1];
			next2 = recYomi[engine->curYomiPos[i] + 2];
			if (engine->curBunsetu[i - 1].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
				return 0;
			if (c2 == KANA_A && engine->curYomiPos[i + 1] - engine->curYomiPos[i] != 1 && next1 != KANA_HO
			    && !(next1 == KANA_SE && next2 == KANA_I))
				return 0;
			if (c2 == KANA_I) {
				if (RecChkOutChgNI(&recYomi[engine->curYomiPos[i]]) != 1)
					return 0;
				if (engine->curBunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
				    && engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
					return 0;
				/* NOTE: bug: | for &: always true, so a prefix before "iti" is not needed. */
				if (i + 1 < engine->bunsetuNum && (engine->curBunsetu[i - 1].hyokiNo | HYOKINO_SETTOGO)
				    && engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
				    && engine->curBunsetu[i + 1].hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI
				    && recYomi[engine->curYomiPos[i] + 1] == KANA_TI)
					return 0;
			}
			if (recYomiLen > recSrcPos + 4 && c2 == KANA_O && next1 == KANA_YO && next2 == KANA_HI
			    && recYomi[engine->curYomiPos[i] + 3] == KANA_DAKUTEN)
				return 0;
			if ((engine->curBunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
			        || engine->curBunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			    && engine->curBunsetu[i].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && i + 1 < engine->bunsetuNum
			    && engine->curBunsetu[i + 1].hinsi[HINPOS_DOSHI] & ANLHIN_GODAN
			    && engine->curBunsetu[i + 1].hinsi[HINPOS_GODAN2] & GODAN2_MASU
			    /* "nasai" */
			    && ystrcmp((const unsigned char *)"\xC5\xBB\xB2", &recYomi[engine->curYomiPos[i + 1]]) >= 0)
				return 0;
			if (recYomiLen > recSrcPos + 3
			    && ((next1 == KANA_N && next2 == KANA_N)
			        || (next1 == KANA_SMALL_TU && next2 == KANA_SMALL_TU)))
				return 0;
		}
	}
	return 1;
}

/* The "nyo" that must be "n" and "yo" is in a short word, as it cannot be in a long one. */
int CAnalysis::RecChkChgNYO(short no)
{
	short len;
	register short i;

	if (no == RECCHG_NYO || no == RECCHG_NYO_NNYO) {
		for (i = 1; recSrcPos >= engine->curYomiPos[i]; i++)
			;
		len = engine->curYomiPos[i] - engine->curYomiPos[i - 1] - engine->curBunsetu[i - 1].fuzoLen;
		if ((no == RECCHG_NYO && len >= 4) || (no == RECCHG_NYO_NNYO && len >= 5))
			return 0;
		/* "nyonin" */
		if (no == RECCHG_NYO && recYomi[recSrcPos + 2] == KANA_NI && recYomi[recSrcPos + 3] == KANA_N)
			return 0;
	}
	return 1;
}

/* The reading goes on as a word of AddPlus, that is longer than the phrase (len). */
int CAnalysis::RecChkAddPlus(short len)
{
	register short i;

	for (i = 0; *AddPlus[i]; i++) {
		if (ystrcmp(AddPlus[i], &recYomi[recSrcPos]) >= 0 && mstrlen(AddPlus[i]) > len)
			return 1;
	}
	return 0;
}

/* The phrase bunNo is the "bu" of "henshubu", that is "henshuubu". */
int CAnalysis::RecChkAddElse(short no, short bunNo)
{
	if (no == RECADD_SYU && engine->curYomiPos[bunNo] - engine->curYomiPos[bunNo - 1] == 4
	    && recYomi[engine->curYomiPos[bunNo - 1]] == KANA_HE && recYomi[engine->curYomiPos[bunNo - 1] + 1] == KANA_N
	    && engine->curYomiPos[bunNo + 1] - engine->curYomiPos[bunNo] - engine->curBunsetu[bunNo].fuzoLen == 2
	    && recYomi[engine->curYomiPos[bunNo]] == KANA_FU && recYomi[engine->curYomiPos[bunNo] + 1] == KANA_DAKUTEN)
		return 1;
	return 0;
}

/* The reading does not go on with a word of OutChgNI, that begins with "i". */
int CAnalysis::RecChkOutChgNI(unsigned char *str)
{
	short i;

	for (i = 0; OutChgNI[i]; i++) {
		if (ystrcmp(OutChgNI[i], str) >= 0)
			return 0;
	}
	return 1;
}

/* After the correction of "n" and "a" alone: "na" ends a phrase only after an adjectival noun (keiyoudousi). */
int CAnalysis::RecChkChgNNA()
{
	short no;
	register short i;

	for (no = 0; no < recNum; no++) {
		if (recInf[no].out.kind != RECCHG_EIJI)
			break;
	}
	if (no + 1 == recNum && recInf[no].out.kind == RECCHG_CHG
	    && (recInf[no].out.no == RECCHG_NNA_A || recInf[no].out.no == RECCHG_NA_A)) {
		for (i = 1; recInf[no].newPos >= engine->recChg.yomiPos[i]; i++)
			;
		if (engine->yomi[engine->recChg.yomiPos[i] - 1] != KANA_NA
		    || !(engine->recChg.bunsetu[i - 1].hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO))
			return 0;
	}
	return 1;
}

/* A handakuten for a dakuten, and the other way round. */
int CAnalysis::RecChkHandakuDaku()
{
	unsigned char prev;
	register short i;

	if (recYomi[recSrcPos + 1] == KANA_HANDAKUTEN || recYomi[recSrcPos + 1] == KANA_DAKUTEN)
		return 0;
	for (i = 1; recSrcPos >= engine->curYomiPos[i]; i++)
		;
	if (RecChkKanaMulti(i - 1) != 1)
		return 0;
	prev = recYomi[recSrcPos - 1];
	if (recSrcPos > 0 && engine->curBunsetu[i - 1].hyokiNo & HYOKINO_NO_TANGO
	    && !(engine->curBunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		if (prev >= KANA_HA && prev <= KANA_HO)
			return 1;
		if (recYomi[recSrcPos] == KANA_HANDAKUTEN
		    && ((prev >= KANA_KA && prev <= KANA_KO) || (prev >= KANA_SA && prev <= KANA_SO)
		        || (prev >= KANA_TA && prev <= KANA_TO)))
			return 1;
	}
	if (recSrcPos > 0 && engine->curYomiPos[i] - engine->curYomiPos[i - 1] == 2 && prev >= KANA_HA
	    && prev <= KANA_HO) {
		if (i >= 2 && engine->curBunsetu[i - 2].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
			return 0;
		return 1;
	}
	return 0;
}

/* The particle "wo" typed as "wa". */
int CAnalysis::RecChkWa()
{
	register short i;

	if (recSrcPos == 0 || recYomiLen - 1 == recSrcPos)
		return 0;
	if (recYomi[recSrcPos + 1] < KANA_A || recYomi[recSrcPos + 1] > KANA_N)
		return 0;
	for (i = 1; recSrcPos >= engine->curYomiPos[i]; i++)
		;
	if (RecChkKanaSusi(i - 1) != 1)
		return 0;
	if (RecChkKanaMulti(i - 1) != 1)
		return 0;
	if (recSrcPos == engine->curYomiPos[i - 1]
	    && engine->curYomiPos[i] - engine->curYomiPos[i - 1] - engine->curBunsetu[i - 1].fuzoLen == 1) {
		if (recYomi[recSrcPos - 1] == KANA_NO)
			return 0;
		return 1;
	}
	if (recSrcPos == engine->curYomiPos[i] - 1 && !engine->curBunsetu[i - 1].fuzoLen) {
		if (engine->curYomiPos[i] - engine->curYomiPos[i - 1] == 2 && recYomi[recSrcPos - 1] == KANA_KA)
			return 0;
		if (recSrcPos < recYomiLen - 1 /* redundant as written */ && recYomi[recSrcPos + 1] == KANA_WA
		    && engine->curYomiPos[i + 1] - engine->curYomiPos[i] - engine->curBunsetu[i].fuzoLen == 1)
			return 0;
		return 1;
	}
	return 0;
}

/* The small "tu" typed as "tu". */
int CAnalysis::RecChkTu()
{
	register short i;

	if (recSrcPos == 0 || recYomiLen - 1 == recSrcPos)
		return 0;
	if (recYomi[recSrcPos - 1] < KANA_A || recYomi[recSrcPos - 1] > KANA_N || recYomi[recSrcPos + 1] < KANA_A
	    || recYomi[recSrcPos + 1] > KANA_N)
		return 0;
	for (i = 1; recSrcPos >= engine->curYomiPos[i]; i++)
		;
	if (RecChkKanaSusi(i - 1) != 1)
		return 0;
	if (RecChkKanaMulti(i - 1) != 1)
		return 0;
	if (engine->curBunsetu[i - 1].hyokiNo & HYOKINO_NO_TANGO
	    && !(engine->curBunsetu[i - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
		return 1;
	if (recSrcPos == engine->curYomiPos[i] - 1 && engine->curYomiPos[i] - engine->curYomiPos[i - 1] == 2
	    && recYomi[recSrcPos - 1] != KANA_I)
		return 1;
	if ((recSrcPos == engine->curYomiPos[i] - 1 || recSrcPos == engine->curYomiPos[i] - 2)
	    && (recYomi[recSrcPos + 1] == KANA_TA || recYomi[recSrcPos + 1] == KANA_TE)) {
		if (recSrcPos <= recYomiLen - 3 && recYomi[recSrcPos + 2] == KANA_DAKUTEN)
			return 0;
		if (recYomi[recSrcPos - 1] == KANA_KA && recYomi[recSrcPos + 1] == KANA_TE)
			return 0;
		return 1;
	}
	return 0;
}

/* The phrase `no` and the one before it have not been corrected yet. */
int CAnalysis::RecChkKanaMulti(short no)
{
	short pos;

	if (no > 0)
		pos = engine->curYomiPos[no - 1];
	else
		pos = 0;
	if (recNum > 0 && pos <= recInf[recNum - 1].pos)
		return 0;
	return 1;
}

/* The phrase `no` and those beside it are not numerals (suusi). */
int CAnalysis::RecChkKanaSusi(short no)
{
	if (engine->curBunsetu[no].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		return 0;
	if (no > 0 && engine->curBunsetu[no - 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		return 0;
	if (engine->bunsetuNum - 2 >= no && engine->curBunsetu[no + 1].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		return 0;
	return 1;
}
