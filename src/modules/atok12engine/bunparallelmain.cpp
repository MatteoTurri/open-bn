/*
 * CAnalysis: the choice of the words of two parallel phrases ("A and B"), that have to be of the same field (bunya).
 * SepBunyaMain() tries it on a phrase after the numerals.
 */

#include <stddef.h>

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "bunjosi.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "bunconv.h"
#include "kana.h"
#include "mstrlen.h"

/* BunPrlChkMiddleProperty(): what ties a phrase to the next one. */
#define PRLMIDDLE_NONE 0
#define PRLMIDDLE_JOINT 2  /* the phrase only joins two others: a comma, a sign, "matawa" (or) */
#define PRLMIDDLE_JOSI 4   /* it ends with a comma or with a particle (josi) of the lists: to, ya, ka, toka */
#define PRLMIDDLE_MO 5     /* it ends with "mo" */
#define PRLMIDDLE_NO_JOSI 6

/* The fields that are looked for in BunPrlDicSearch(). */
#define PRLBUNYA_MAX 16

/* Chooses by field the words of two parallel phrases: this one and the one before. Returns BUNRESULT_*. */
int CAnalysis::BunParallelMain()
{
	short result;

	engine->bunConv->use = BUNUSE_PARALLEL;
	if (!BunPrlChkProperty())
		return BUNRESULT_NOTHING;
	result = BunPrlMatch();
	return result;
}

/* Whether the phrase before this one, or the one before a phrase that only joins them, is parallel to it. */
int CAnalysis::BunPrlChkProperty()
{
	short middle;
	short result;
	short stemKind;
	short num;
	short pos; /* from bunyaCur */

	result = 0; /* redundant as written */
	stemKind = BUNSTEM_DEFAULT;
	num = 0;
	pos = 0;
	if (!BunPrlChkKoyuSeiMei())
		return 0;
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur))
		return 0;
	if (!BunPrlChkDefaultHinsi(engine->bunConv->info[num]))
		return 0;
	num++;
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + --pos))
		return 0;
	middle = BunPrlChkMiddleProperty(engine->bunConv->info[num], BUNSTEM_DEFAULT);
	if (middle == PRLMIDDLE_NONE || middle == PRLMIDDLE_NO_JOSI) {
		/* With its other stem it can have the particle. */
		if (engine->bunConv->info[num]->kind == BUNKIND_FREE && engine->bunConv->info[num]->stemDiff) {
			middle = BunPrlChkMiddleProperty(engine->bunConv->info[num], BUNSTEM_CHANGED);
			if (middle == PRLMIDDLE_NONE || middle == PRLMIDDLE_NO_JOSI)
				return 0;
			stemKind = BUNSTEM_CHANGED;
			engine->bunConv->info[num]->stemKind = BUNSTEM_CHANGED;
			if (!BunChkYomi(engine->bunConv->info[num]))
				return 0;
			goto chkPair;
		}
		return 0;
	} else if (middle == PRLMIDDLE_JOINT) {
		pos--;
		engine->bunConv->info[num]->joint = 1;
		engine->bunConv->pairNo = 2;
		num++;
	}
chkPair:
	if (!BunSetPosState(engine->bunConv->info[num], engine->bunyaCur + pos))
		return 0;
	if (!BunPrlChkDefaultHinsi(engine->bunConv->info[num]))
		return 0;
	if (middle == PRLMIDDLE_JOINT) {
		if (BunPrlChkMiddleProperty(engine->bunConv->info[num], stemKind) != PRLMIDDLE_NO_JOSI) {
			if (stemKind != BUNSTEM_CHANGED && engine->bunConv->info[num]->kind == BUNKIND_FREE
			    && engine->bunConv->info[num]->stemDiff) {
				/* NOTE: bug: no else return 0: with a particle in both stems it is parallel. */
				if (BunPrlChkMiddleProperty(engine->bunConv->info[num], BUNSTEM_CHANGED)
				    == PRLMIDDLE_NO_JOSI) {
					engine->bunConv->info[num]->stemKind = BUNSTEM_CHANGED;
					if (!BunChkYomi(engine->bunConv->info[num]))
						return 0;
				}
			} else {
				return 0;
			}
		}
	} else if (middle == PRLMIDDLE_MO) { /* "A mo B mo" */
		if (BunPrlChkMiddleProperty(engine->bunConv->info[0], BUNSTEM_DEFAULT) != PRLMIDDLE_MO)
			return 0;
	}
	if (yystrcmp(engine->bunConv->info[0]->yomi, engine->bunConv->info[engine->bunConv->pairNo]->yomi) == 0)
		return 0;
	return 1;
}

/* Returns 0 if this phrase and the next one are the surname (sei) and the first name (mei) of a person. */
int CAnalysis::BunPrlChkKoyuSeiMei()
{
	if (engine->bunsetuNum == engine->bunyaCur + 1)
		return 1;
	if (engine->bunBunsetu[engine->bunyaCur + 1].hyokiNo & HYOKINO_NOT_KAKARI)
		return 1;
	if (engine->bunBunsetu[engine->bunyaCur].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI
	    && engine->bunBunsetu[engine->bunyaCur + 1].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI)
		return 0;
	return 1;
}

/* Whether the word can be parallel to another one, for its part of speech (hinsi). */
int CAnalysis::BunPrlChkDefaultHinsi(BUN_EACH_INFO *info)
{
	if (info->bunsetu->hinsi[HINPOS_APPINFO] & ANLHIN_NO_BUNYA_1)
		return 0;
	if (info->bunsetu->hinsi[HINPOS_MEISHI] || info->bunsetu->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
		return 1;
	if (info->bunsetu->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)
	    || info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI || info->bunsetu->hinsi[HINPOS_DOSHI]
	    || info->bunsetu->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO /* redundant as written */)
		return 0;
	return 1;
}

/* What ties the phrase to the next one, with one of its stems (BUNSTEM_*): PRLMIDDLE_*. */
int CAnalysis::BunPrlChkMiddleProperty(BUN_EACH_INFO *info, short stemKind)
{
	unsigned char *hyoki;
	unsigned char *yomi;
	short *hyokiPos;
	short *yomiPos;
	short no;
	short fuzoDiff;

	if (info->bunsetuNo < 0)
		return PRLMIDDLE_NONE;
	no = info->bunsetuNo;
	if (stemKind == BUNSTEM_CHANGED && info->kind == BUNKIND_FREE)
		fuzoDiff = -info->stemDiff;
	else
		fuzoDiff = 0;
	if (info->kind != BUNKIND_DEC) {
		hyoki = engine->bunHyoki;
		yomi = engine->yomiBuf;
		hyokiPos = engine->bunHyokiPos;
		yomiPos = engine->yomiPos;
	} else if (info->kind == BUNKIND_DEC) { /* redundant as written */
		hyoki = engine->decHyoki;
		yomi = engine->decYomi;
		hyokiPos = engine->decHyokiPos;
		yomiPos = engine->decYomiPos;
	}
	if (info->bunsetu->fuzoLen + fuzoDiff == 1
	    && (IS_TOUTEN(yomi[yomiPos[no + 1] - 1]) || yomi[yomiPos[no + 1] - 1] == KANA_KA
	        || yomi[yomiPos[no + 1] - 1] == KANA_TO || yomi[yomiPos[no + 1] - 1] == KANA_YA))
		return PRLMIDDLE_JOSI;
	if (info->bunsetu->fuzoLen + fuzoDiff == 2 && yomi[yomiPos[no + 1] - 2] == KANA_TO
	    && yomi[yomiPos[no + 1] - 1] == KANA_KA)
		return PRLMIDDLE_JOSI;
	if (info->bunsetu->fuzoLen + fuzoDiff > 0 && yomi[yomiPos[no + 1] - 1] == KANA_MO)
		return PRLMIDDLE_MO;
	if (&yomi[yomiPos[no + 1]] - &yomi[yomiPos[no]] == 1 && IS_TOUTEN(yomi[yomiPos[no]]))
		return PRLMIDDLE_JOINT;
	if (info->bunsetu->hyokiSize == 2 && info->bunsetu->fuzoLen + fuzoDiff == 0) {
		/* The middle dot, wide and narrow, and "to", "ya", "ka", "mo" in hiragana */
		if (hyoki[hyokiPos[no] + 1] == 0x30
		    && (hyoki[hyokiPos[no]] == (UCS_NAKATEN & 0xFF) || hyoki[hyokiPos[no]] == 0x68
		        || hyoki[hyokiPos[no]] == 0x84 || hyoki[hyokiPos[no]] == 0x4B || hyoki[hyokiPos[no]] == 0x82))
			return PRLMIDDLE_JOINT;
		if (hyoki[hyokiPos[no] + 1] == UCS_HAN_NAKATEN >> 8 && hyoki[hyokiPos[no]] == (UCS_HAN_NAKATEN & 0xFF))
			return PRLMIDDLE_JOINT;
	}
	if (((info->bunsetu->hyokiSize == 6 && info->bunsetu->fuzoLen + fuzoDiff == 0)
	        || (info->bunsetu->hyokiSize == 4 && info->bunsetu->fuzoLen + fuzoDiff == 1))
	    && IS_MATAWA_KANA(hyoki, hyokiPos[no]))
		return PRLMIDDLE_JOINT;
	if (((info->bunsetu->hyokiSize == 4 && info->bunsetu->fuzoLen + fuzoDiff == 0)
	        || (info->bunsetu->hyokiSize == 2 && info->bunsetu->fuzoLen + fuzoDiff == 1))
	    && IS_MATAWA_KANJI(hyoki, hyokiPos[no]))
		return PRLMIDDLE_JOINT;
	if (info->bunsetu->fuzoLen + fuzoDiff == 0)
		return PRLMIDDLE_NO_JOSI;
	return PRLMIDDLE_NONE;
}

/* Finds words with a field in common for the two phrases. Returns BUNRESULT_*. */
int CAnalysis::BunPrlMatch()
{
	HTBL2 *bunsetu; /* the one that can not change */
	BUN_INF inf;

	if (BunPrlMatchDefaultKoho() == 1)
		return BUNRESULT_DEFAULT;
	if (engine->bunConv->info[0]->kind != BUNKIND_FREE
	    && engine->bunConv->info[engine->bunConv->pairNo]->kind != BUNKIND_FREE) {
		return BUNRESULT_NOTHING;
	} else if (engine->bunConv->info[0]->kind == BUNKIND_FREE
	    && engine->bunConv->info[engine->bunConv->pairNo]->kind == BUNKIND_FREE) {
		if (!BunPrlDicGet(engine->bunConv->info[0]))
			return BUNRESULT_NOT_FOUND;
		if (!BunPrlDicGet(engine->bunConv->info[engine->bunConv->pairNo]))
			return BUNRESULT_NOT_FOUND;
		if (BunPrlMatchJikoho(engine->bunConv->info[engine->bunConv->pairNo], engine->bunConv->info[0]) == 1)
			return BUNRESULT_CHANGED;
	} else if (!(engine->bunConv->info[0]->kind == BUNKIND_FREE
	               && engine->bunConv->info[engine->bunConv->pairNo]->kind == BUNKIND_FREE)) {
		/* The test above is always true: here one of the two is free and the other is not. */
		if (engine->bunConv->info[0]->kind != BUNKIND_FREE
		    && engine->bunConv->info[engine->bunConv->pairNo]->kind == BUNKIND_FREE)
			bunsetu = engine->bunConv->info[0]->bunsetu;
		else if (engine->bunConv->info[0]->kind == BUNKIND_FREE
		    && engine->bunConv->info[engine->bunConv->pairNo]->kind != BUNKIND_FREE)
			bunsetu = engine->bunConv->info[engine->bunConv->pairNo]->bunsetu;
		else
			return BUNRESULT_NOTHING; /* redundant as written */
		inf.size = bunsetu->bunyaSize;
		copynum(bunsetu->bunyaSize, bunsetu->bunya, inf.bunya);
		if (engine->bunConv->info[0]->kind != BUNKIND_FREE
		    && BunPrlDicSearch(engine->bunConv->info[engine->bunConv->pairNo], &inf) == 1)
			return BUNRESULT_CHANGED;
		else if (engine->bunConv->info[engine->bunConv->pairNo]->kind != BUNKIND_FREE
		    && BunPrlDicSearch(engine->bunConv->info[0], &inf) == 1)
			return BUNRESULT_CHANGED;
		return BUNRESULT_NOT_FOUND;
	}
	return BUNRESULT_NOT_FOUND;
}

/* Whether the words that the two phrases have share a field: then they are taken as chosen. */
int CAnalysis::BunPrlMatchDefaultKoho()
{
	short n;
	short k;
	short no;
	BUN_EACH_INFO *info;
	BUN_EACH_INFO *pair;

	info = engine->bunConv->info[0];
	pair = engine->bunConv->info[engine->bunConv->pairNo];
	if (pair->stemKind == BUNSTEM_CHANGED)
		return 0;
	for (n = BUNREC_FIRST; n < info->bunsetu->bunyaSize; n += BUNREC_SIZE) {
		if (!IS_PARALLEL_BUNYA(info->bunsetu->bunya[n]))
			continue;
		if (!(info->bunsetu->bunya[n + BUNREC_USE] & BUNUSE_PARALLEL))
			continue;
		if (info->bunsetu->bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL)
			continue;
		no = info->bunsetu->bunya[n];
		for (k = BUNREC_FIRST; k < pair->bunsetu->bunyaSize; k += BUNREC_SIZE) {
			if (!IS_PARALLEL_BUNYA(pair->bunsetu->bunya[k]))
				continue;
			if (!(pair->bunsetu->bunya[k + BUNREC_USE] & BUNUSE_PARALLEL) && pair->kind == BUNKIND_FREE)
				continue;
			if (pair->bunsetu->bunya[k + BUNREC_POINT] & BUNPOINT_NUMERAL)
				continue;
			if (no == pair->bunsetu->bunya[k]) {
				info->bunsetu->bunyaSet = 1;
				pair->bunsetu->bunyaSet = 1;
				info->kind = BUNKIND_FIXED;
				pair->kind = BUNKIND_FIXED;
				return 1;
			}
		}
	}
	return 0;
}

/* Finds the candidates of a phrase, with each stem that it can have. Returns how many. */
int CAnalysis::BunPrlDicGet(BUN_EACH_INFO *info)
{
	short stemKind;

	stemKind = info->stemKind;
	if (info->searched == (BUNSTEM_DEFAULT | BUNSTEM_CHANGED))
		return info->jikohoNum;
	if (info->stemKind != BUNSTEM_CHANGED) {
		if (!BunDicSearchSetInfo(info, BUNSTEM_DEFAULT)) {
			info->stemKind = stemKind;
			return 0;
		}
		info->jikohoNum = BunDicGetJikoho(info, BUNSTEM_DEFAULT);
		info->jikohoNumDefault = info->jikohoNum;
		info->searched |= BUNSTEM_DEFAULT;
	}
	if (info->stemKind != BUNSTEM_DEFAULT) {
		info->stemKind = BUNSTEM_CHANGED;
		if ((info->yomiOk = BunChkYomi(info)) == 0)
			return 0;
		if (!BunDicSearchSetInfo(info, BUNSTEM_CHANGED)) {
			info->stemKind = stemKind;
			return 0;
		}
		info->jikohoNum = BunDicGetJikoho(info, BUNSTEM_CHANGED);
		info->searched |= BUNSTEM_CHANGED;
	}
	info->stemKind = stemKind;
	return info->jikohoNum;
}

/* Finds two candidates with a field in common and gives them to the phrases. */
int CAnalysis::BunPrlMatchJikoho(BUN_EACH_INFO *first, BUN_EACH_INFO *last)
{
	short i;
	short k;
	short num;
	short n;
	short m;

	if (!(first->jikoho && last->jikoho))
		return 0;
	if (first->stemKind == BUNSTEM_CHANGED) {
		i = first->jikohoNumDefault;
		num = first->jikohoNum;
	} else {
		i = 0;
		num = first->jikohoNumDefault;
	}
	for (; i < num; i++) {
		for (n = BUNREC_FIRST; n < first->jikoho[i].bunyaSize; n += BUNREC_SIZE) {
			if (!IS_PARALLEL_BUNYA(first->jikoho[i].bunya[n]))
				continue;
			if (!(first->jikoho[i].bunya[n + BUNREC_USE] & BUNUSE_PARALLEL
			        && !(first->jikoho[i].bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL)))
				continue;
			for (k = 0; k < last->jikohoNum; k++) {
				for (m = BUNREC_FIRST; m < last->jikoho[k].bunyaSize; m += BUNREC_SIZE) {
					if (!IS_PARALLEL_BUNYA(last->jikoho[k].bunya[m]))
						continue;
					if (!(last->jikoho[k].bunya[m + BUNREC_USE] & BUNUSE_PARALLEL
					        && !(last->jikoho[k].bunya[m + BUNREC_POINT] & BUNPOINT_NUMERAL)))
						continue;
					if (first->jikoho[i].bunya[n] == last->jikoho[k].bunya[m]) {
						first->jikohoNo = i;
						last->jikohoNo = k;
						if (!BunDicChgMentionInfo(first))
							return 0;
						if (!BunDicChgMentionInfo(last))
							return 0;
						return 1;
					}
				}
			}
		}
	}
	return 0;
}

/* Gives the phrase a word with one of the fields of the word parallel to it. Returns 0 if there is none. */
int CAnalysis::BunPrlDicSearch(BUN_EACH_INFO *info, BUN_INF *inf)
{
	short n;
	short num;
	unsigned char bunyaNo[PRLBUNYA_MAX];

	for (n = BUNREC_FIRST, num = 0; n < (short)inf->size; n += BUNREC_SIZE) {
		if (!IS_PARALLEL_BUNYA(inf->bunya[n]))
			continue;
		if (inf->bunya[n + BUNREC_POINT] & BUNPOINT_NUMERAL)
			break;
		bunyaNo[num++] = inf->bunya[n];
	}
	bunyaNo[num] = 0;
	if (num == 0)
		return 0;
	if (info->stemKind != BUNSTEM_CHANGED) {
		if (!BunDicSearchSetInfo(info, BUNSTEM_DEFAULT))
			return 0;
		if (BunDicSeekJikoho(info, bunyaNo, BUNSTEM_DEFAULT) == 1) {
			info->jikohoNumDefault = info->jikohoNum;
			return 1;
		}
	}
	if (info->stemKind != BUNSTEM_DEFAULT) {
		info->stemKind = BUNSTEM_CHANGED;
		info->searched = 0;
		if (!BunDicSearchSetInfo(info, BUNSTEM_CHANGED))
			return 0;
		if (BunDicSeekJikoho(info, bunyaNo, BUNSTEM_CHANGED) == 1) {
			info->jikohoNumDefault = 0;
			return 1;
		}
	}
	return 0;
}
