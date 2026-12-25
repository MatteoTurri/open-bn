/*
 * CAnalysis: the learning (gakushu). When the user decides some phrases, the dictionaries are told which words he has
 * chosen, which new words he has made by dividing the phrases in another way (kugiri) and which words go together (the
 * categories).
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "anltbl.h"
#include "atokerror.h"
#include "autoappend.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cattbl.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "dicget.h"
#include "dicproperty.h"
#include "gakpar.h"
#include "gaktgt.h"
#include "hinsianl.h"
#include "kana.h"
#include "kgrinf.h"
#include "mstrlen.h"

/* The words that are not in the dictionaries as they are. */
#define HYOKINO_NOT_WORD \
	(HYOKINO_NO_TANGO | HYOKINO_SUUSI | HYOKINO_SETTOGO | HYOKINO_MITOUROKU | HYOKINO_SOTO)
/* Those that are written as they were typed, or with the signs that the user has chosen. */
#define HYOKINO_KIGOU (HYOKINO_NO_TANGO | HYOKINO_MITOUROKU | HYOKINO_SOTO)

#define HYOKINO_WORD(no) ((no) & ~(HYOKINO_SUBST | HYOKINO_CMNT))

#define GAKU_YOMI_MAX 32 /* characters of a word that can be learnt */
#define GAKU_HYOKI_MAX 64
#define GAKU_CAT_YOMI_MAX 60 /* of a phrase, for the categories */
#define GAKU_KUGIRI_POS_MAX 60 /* tagKGRINF::kugiriPos must be less */
#define GAKU_ROMAJI_MAX ROMAJI_MAX
/* The buffers of GFukueiChk(): the letters of two phrases, and their kana. */
#define GAKU_ROMAJI_SIZE 241
#define GAKU_KANA_SIZE 121

/*
 * Learns the first num phrases: the exceptions of the dictionaries, the attached words that were typed after a decided
 * phrase, then one phrase at a time. Returns 0 if a dictionary could not be written, but not if it is GakuExc() that
 * fails.
 */
int CAnalysis::GakuMain(short num)
{
	tagDICGET get;
	int ok;
	int activeDic;
	tagGAKTGT *tgt;
	tagGAKINF *inf;

	activeDic = GetActiveDic();
	if (num > GAKU_BUNSETU_MAX)
		num = GAKU_BUNSETU_MAX;
	ok = LrnStart(&get);
	/* NOTE: bug: if GakuExc() returns 0 nothing else is learnt, and the result is 1 all the same. */
	if (ok && GakuExc(num) && num > 0) {
		GakuFuzoOut();
		tgt = new tagGAKTGT[3];
		inf = new tagGAKINF[2];
		if (!tgt && !inf)
			ok = 0;
		else
			ok = GakuMainLoop(num, 0, tgt, inf);
		if (inf)
			delete[] inf;
		if (tgt)
			delete[] tgt;
	}
	if (!ok) {
		NakaGakMsg();
		manager->GakuFlashProc();
	}
	if (!LrnEnd(&get) && ok) {
		NakaGakMsg();
		manager->GakuFlashProc();
		ok = 0;
	}
	SetActiveDic(activeDic, 0);
	return ok;
}

/*
 * What is learnt of each phrase, in this order, by its flags:
 *   GAKU_FUKUGO_EI, GAKU_FUKUGO, GAKU_KUGIRI: a new word made of the phrase and of those before it (GKugiMain);
 *   GAKU_ATO: a new word, the reading in kana or letters of another kind (GAtoMain);
 *   GAKU_AUTO, GAKU_TANGO: the word that was chosen (GTangMain);
 *   GAKU_CAT: the pairs that the word makes with the phrases beside it (GCatMain).
 * What GTangMain() learns goes to the set of dictionaries that the word comes from, the rest to the default set.
 * tgt: the phrase between the one before and the one after; inf: its relation with each of them.
 */
int CAnalysis::GakuMainLoop(short num, short, tagGAKTGT *tgt, tagGAKINF *inf)
{
	short dicNo;
	short defaultDic;
	unsigned short flag;
	short cat;
	short front;
	short back;
	unsigned long aiMode;
	tag_GAK_PAR par[GAKPAR_KOSU];
	short start;
	short end;
	unsigned long autoMode;
	int cmnt;
	register short i;

	defaultDic = GetDefaultDic();
	aiMode = GetAiGakuMode(defaultDic);
	autoMode = GetAutoAppendMode(defaultDic, APPENDWORD_FUKUGO);
	for (i = 0; i < num; i++) {
		if (engine->bunsetu[i].hyokiNo & HYOKINO_RIREKI)
			continue;
		dicNo = engine->gakuDicNo[i] & 0xF;
		flag = engine->gakuFlag[i];
		if (flag & GAKU_ATO)
			SetCatLearn(i);
		if ((i == 0 && engine->decEnable && engine->decBunsetuNum > 0) || (flag & GAKU_KUGIRI)) {
			if (!engine->kanaInput && engine->eijiOn && !engine->preKaku.fuzoLen) {
				if (engine->fuzoFirst && engine->fuzoFirstLen > 0) {
					/* The reading begins with attached words */
				} else {
					flag |= GAKU_FUKUGO_EI;
				}
			}
		}
		if (engine->bunsetu[i].hyokiNo & HYOKINO_AUTO)
			flag |= GAKU_AUTO;
		cat = 0;
		front = 0;
		back = 0;
		m0string(inf, sizeof(tagGAKINF) * 2);
		/* The pairs are learnt only for a word of the default set. */
		if (engine->catOn == 1 && aiMode && dicNo == defaultDic
		    && ((flag & GAKU_CAT)
		        || (engine->decEnable == PREKAKU_WORD && (engine->preGaku & PREGAKU_CAT)
		            && (engine->preGaku & PREGAKU_WORD) && i == 0)
		        || (i == 0 && engine->fuzoFirstGaku))) {
			m0string(tgt, sizeof(tagGAKTGT) * 3);
			flag |= GAKU_CAT;
		} else {
			flag &= ~GAKU_CAT;
		}
		if (i == 0 && engine->fuzoFirst && engine->fuzoFirstLen > 0)
			flag = 0; /* only attached words, that go with the phrase decided before */
		/*
		 * The neighbours of the word. front: 1 = the phrase that was decided before (preKaku), 2 = the one
		 * before it here, if it has nothing to learn itself; back: 1 = the one after it.
		 */
		if ((!(flag & ~(GAKU_FUKUGO_EI | GAKU_CAT | GAKU_TANGO))
		        || ((flag & GAKU_FUKUGO) && (flag & GAKU_KUGIRI)))
		    && !(flag & GAKU_AUTO) && (flag & GAKU_CAT)) {
			cat = 1;
			if (i == 0) {
				if (engine->decEnable == PREKAKU_WORD && (engine->preGaku & PREGAKU_WORD))
					front = 1;
			} else if (i > 0 && engine->gakuFlag[i - 1] == 0
			    && !(engine->gakuFlag[i - 1] & GAKU_CAT) /* redundant as written */
			    && (engine->gakuDicNo[i - 1] & 0xF) == defaultDic) {
				front = 2;
			}
			if (i < num - 1) {
				if (!engine->cmntFukugoOn
				    && (engine->bunsetu[i].cmntSet || engine->bunsetu[i + 1].cmntSet))
					cmnt = 1;
				else
					cmnt = 0;
				if ((!(engine->gakuFlag[i + 1] & ~(GAKU_FUKUGO_EI | GAKU_CAT | GAKU_TANGO))
				        || ((engine->gakuFlag[i + 1] & GAKU_FUKUGO)
				            && (engine->gakuFlag[i + 1] & GAKU_KUGIRI)
				            && (autoMode != AUTOAPPEND_USER || cmnt)))
				    && (engine->gakuFlag[i] & GAKU_CAT)
				    && ((engine->gakuDicNo[i + 1] & 0xF) == defaultDic || engine->gakuFlag[i + 1] == 0))
					back = 1;
			}
		}
		if (flag & (GAKU_CAT | GAKU_TANGO))
			SetCatLearn(i);
		if (flag) {
			par[GAKPAR_THIS].info = &engine->bunsetu[i];
			par[GAKPAR_THIS].gakuYomiLen = engine->gakuYomiLen[i];
			par[GAKPAR_THIS].tangokanLen = engine->gakuTangokanLen[i];
			par[GAKPAR_THIS].yomiLen = engine->yomiPos[i + 1] - engine->yomiPos[i];
			par[GAKPAR_THIS].hyokiSize = engine->hyokiPos[i + 1] - engine->hyokiPos[i];
			par[GAKPAR_THIS].yomi = &engine->yomiBuf[engine->yomiPos[i] + engine->yomiStart];
			par[GAKPAR_THIS].yomiAttr = &engine->yomiAttrBuf[engine->yomiPos[i] + engine->yomiStart];
			par[GAKPAR_THIS].yomiState = &engine->yomiStateBuf[engine->yomiPos[i] + engine->yomiStart];
			par[GAKPAR_THIS].hyoki =
			    (unsigned short *)&engine->hyokiBuf[engine->hyokiPos[i] + engine->hyokiStart];
			end =
			    engine
			        ->romajiPosBuf[engine->yomiPos[i + 1] + engine->yomiStart - engine->bunsetu[i].fuzoLen];
			end = ROMAJIPOS(end);
			start = engine->romajiPosBuf[engine->yomiPos[i] + engine->yomiStart];
			start = ROMAJIPOS(start);
			par[GAKPAR_THIS].romajiLen = end - start;
			par[GAKPAR_THIS].romaji = &engine->romajiBuf[start + engine->romajiStart];
			par[GAKPAR_THIS].romajiPos = &engine->romajiPosBuf[engine->yomiPos[i] + engine->yomiStart];
			par[GAKPAR_PREV].kakariNo = 0;

			if ((flag & GAKU_FUKUGO_EI) || ((flag & GAKU_KUGIRI) && (flag & GAKU_JOINED))) {
				if (i == 0) {
					if (engine->decEnable && engine->decBunsetuNum > 0) {
						par[GAKPAR_PREV].info = &engine->decBunsetu[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV].yomiLen = engine->decYomiPos[engine->decBunsetuNum]
						    - engine->decYomiPos[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV].hyokiSize = engine->decHyokiPos[engine->decBunsetuNum]
						    - engine->decHyokiPos[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV].yomi =
						    &engine->decYomi[engine->decYomiPos[engine->decBunsetuNum - 1]];
						par[GAKPAR_PREV].yomiAttr =
						    &engine->decYomiAttr[engine->decYomiPos[engine->decBunsetuNum - 1]];
						par[GAKPAR_PREV].hyoki =
						    (unsigned short *)&engine
						        ->decHyoki[engine->decHyokiPos[engine->decBunsetuNum - 1]];
						if (engine->decideNum <= 0) {
							par[GAKPAR_PREV].romajiLen = 0;
						} else {
							par[GAKPAR_PREV].yomiState = &manager->decideYomiState[engine
							        ->decideYomiPos[engine->decideNum - 1]];
							end = engine->decideRomajiPos[engine
							        ->decideYomiPos[engine->decideNum]];
							start = engine->decideRomajiPos[engine
							        ->decideYomiPos[engine->decideNum - 1]];
							par[GAKPAR_PREV].romajiLen = end - start;
							par[GAKPAR_PREV].romaji = &engine->decideRomaji[start];
							par[GAKPAR_PREV].romajiPos = &engine->decideRomajiPos[engine
							        ->decideYomiPos[engine->decideNum - 1]];
						}
						/* The letters are known only of the last phrase of decideYomi. */
						if (engine->decBunsetuNum <= 0 /* redundant as written */
						    || engine->decideNum <= 0
						    || engine->decideYomiPos[engine->decideNum]
						            - engine->decideYomiPos[engine->decideNum - 1]
						        != engine->decYomiPos[engine->decBunsetuNum]
						            - engine->decYomiPos[engine->decBunsetuNum - 1]) {
							flag &= ~GAKU_FUKUGO_EI;
						} else {
							short j;

							for (j = 0; j < engine->decideYomiPos[engine->decideNum]
							        - engine->decideYomiPos[engine->decideNum - 1];
							    j++) {
								if (engine->decideYomi
								        [engine->decideYomiPos[engine->decideNum - 1]
								            + j]
								    != engine->decYomi
								        [engine->decYomiPos[engine->decBunsetuNum - 1]
								            + j]) {
									flag &= ~GAKU_FUKUGO_EI;
									break;
								}
							}
						}
					} else {
						par[GAKPAR_PREV].info = 0;
						par[GAKPAR_PREV].romajiLen = 0;
						par[GAKPAR_PREV].hyokiSize = 0;
						par[GAKPAR_PREV].yomiLen = 0;
					}
				} else {
					par[GAKPAR_PREV].info = &engine->bunsetu[i - 1];
					par[GAKPAR_PREV].yomiLen = engine->yomiPos[i] - engine->yomiPos[i - 1];
					par[GAKPAR_PREV].hyokiSize = engine->hyokiPos[i] - engine->hyokiPos[i - 1];
					par[GAKPAR_PREV].yomi =
					    &engine->yomiBuf[engine->yomiPos[i - 1] + engine->yomiStart];
					par[GAKPAR_PREV].yomiAttr =
					    &engine->yomiAttrBuf[engine->yomiPos[i - 1] + engine->yomiStart];
					par[GAKPAR_PREV].yomiState =
					    &engine->yomiStateBuf[engine->yomiPos[i - 1] + engine->yomiStart];
					par[GAKPAR_PREV].hyoki =
					    (unsigned short *)&engine
					        ->hyokiBuf[engine->hyokiPos[i - 1] + engine->hyokiStart];
					end = engine->romajiPosBuf[engine->yomiPos[i] + engine->yomiStart];
					end = ROMAJIPOS(end);
					start = engine->romajiPosBuf[engine->yomiPos[i - 1] + engine->yomiStart];
					start = ROMAJIPOS(start);
					par[GAKPAR_PREV].romajiLen = end - start;
					par[GAKPAR_PREV].romaji = &engine->romajiBuf[start + engine->romajiStart];
					par[GAKPAR_PREV].romajiPos =
					    &engine->romajiPosBuf[engine->yomiPos[i - 1] + engine->yomiStart];
				}
			}
			if ((flag & GAKU_KUGIRI) && (flag & GAKU_JOINED) == 2) {
				if (i == 0) {
					if (engine->decEnable && engine->decBunsetuNum >= 2) {
						par[GAKPAR_PREV2].info = &engine->decBunsetu[engine->decBunsetuNum - 2];
						par[GAKPAR_PREV2].yomiLen =
						    engine->decYomiPos[engine->decBunsetuNum - 1]
						    - engine->decYomiPos[engine->decBunsetuNum - 2];
						par[GAKPAR_PREV2].hyokiSize =
						    engine->decHyokiPos[engine->decBunsetuNum - 1]
						    - engine->decHyokiPos[engine->decBunsetuNum - 2];
						par[GAKPAR_PREV2].yomi =
						    &engine->decYomi[engine->decYomiPos[engine->decBunsetuNum - 2]];
						par[GAKPAR_PREV2].hyoki =
						    (unsigned short *)&engine
						        ->decHyoki[engine->decHyokiPos[engine->decBunsetuNum - 2]];
					} else {
						par[GAKPAR_PREV2].info = 0;
						par[GAKPAR_PREV2].hyokiSize = 0;
						par[GAKPAR_PREV2].yomiLen = 0;
					}
				} else if (i == 1) {
					if (engine->decEnable && engine->decBunsetuNum > 0) {
						par[GAKPAR_PREV2].info = &engine->decBunsetu[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV2].yomiLen = engine->decYomiPos[engine->decBunsetuNum]
						    - engine->decYomiPos[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV2].hyokiSize = engine->decHyokiPos[engine->decBunsetuNum]
						    - engine->decHyokiPos[engine->decBunsetuNum - 1];
						par[GAKPAR_PREV2].yomi =
						    &engine->decYomi[engine->decYomiPos[engine->decBunsetuNum - 1]];
						par[GAKPAR_PREV2].hyoki =
						    (unsigned short *)&engine
						        ->decHyoki[engine->decHyokiPos[engine->decBunsetuNum - 1]];
					} else {
						par[GAKPAR_PREV2].info = 0;
						par[GAKPAR_PREV2].hyokiSize = 0;
						par[GAKPAR_PREV2].yomiLen = 0;
					}
				} else {
					par[GAKPAR_PREV2].info = &engine->bunsetu[i - 2];
					par[GAKPAR_PREV2].yomiLen = engine->yomiPos[i - 1] - engine->yomiPos[i - 2];
					par[GAKPAR_PREV2].hyokiSize = engine->hyokiPos[i - 1] - engine->hyokiPos[i - 2];
					par[GAKPAR_PREV2].yomi =
					    &engine->yomiBuf[engine->yomiPos[i - 2] + engine->yomiStart];
					par[GAKPAR_PREV2].hyoki =
					    (unsigned short *)&engine
					        ->hyokiBuf[engine->hyokiPos[i - 2] + engine->hyokiStart];
				}
			}

			if (cat != 1 || par[GAKPAR_THIS].yomiLen > GAKU_CAT_YOMI_MAX
			    || (par[GAKPAR_THIS].info->hyokiNo & HYOKINO_NOT_WORD)) {
				goto noCat;
			}
			tgt[1].hyokiNo = HYOKINO_WORD(par[GAKPAR_THIS].info->hyokiNo);
			tgt[1].fuzoLen = par[GAKPAR_THIS].info->fuzoLen;
			tgt[1].yomiLen = (unsigned char)par[GAKPAR_THIS].yomiLen;
			copynum(par[GAKPAR_THIS].yomiLen, par[GAKPAR_THIS].yomi, tgt[1].yomi);
			copynum(HINSI_ANL_SIZE, par[GAKPAR_THIS].info->hinsi, tgt[1].hinsi);
			engine->gakuCatSet = engine->catSet[i];
			copynum(par[GAKPAR_THIS].info->hyokiSize, par[GAKPAR_THIS].hyoki, tgt[1].hyoki);
			if (front == 1 && !(engine->preKaku.hyokiNo & HYOKINO_NOT_WORD)) {
				tgt[0].hyokiNo = HYOKINO_WORD(engine->preKaku.hyokiNo);
				tgt[0].fuzoLen = engine->preKaku.fuzoLen;
				tgt[0].yomiLen = engine->preKaku.yomiLen;
				copynum(engine->preKaku.yomiLen, engine->preKaku.yomi, tgt[0].yomi);
				copynum(HINSI_ANL_SIZE, engine->preKaku.hinsi, tgt[0].hinsi);
				copynum(engine->preKaku.hyokiSize, engine->preKaku.hyoki, tgt[0].hyoki);
				GakInfoGet(tgt, inf, 0, aiMode);
			} else if (front == 2) {
				short yomiLen;
				HTBL2 *info;
				unsigned char *yomi;
				unsigned char *hyoki;

				yomiLen = engine->yomiPos[i] - engine->yomiPos[i - 1];
				info = &engine->bunsetu[i - 1];
				yomi = &engine->yomiBuf[engine->yomiPos[i - 1] - engine->yomiPos[0]];
				hyoki = &engine->hyokiBuf[engine->hyokiPos[i - 1] - engine->hyokiPos[0]];
				if (i == 1 && engine->fuzoFirst && engine->fuzoFirstLen > 0) {
					yomiLen = engine->fuzoFirstYomiLen;
					info = &engine->fuzoFirstBunsetu;
					yomi = engine->fuzoFirstYomi;
					hyoki = engine->fuzoFirstHyoki;
				}
				if (yomiLen <= GAKU_CAT_YOMI_MAX && !(info->hyokiNo & HYOKINO_NOT_WORD)) {
					tgt[0].hyokiNo = HYOKINO_WORD(info->hyokiNo);
					tgt[0].fuzoLen = info->fuzoLen;
					tgt[0].yomiLen = yomiLen;
					copynum(tgt[0].yomiLen, yomi, tgt[0].yomi);
					copynum(HINSI_ANL_SIZE, info->hinsi, tgt[0].hinsi);
					copynum(info->hyokiSize, hyoki, tgt[0].hyoki);
					GakInfoGet(tgt, inf, 0, aiMode);
				}
			}
			if (back == 1 && engine->yomiPos[i + 2] - engine->yomiPos[i + 1] <= GAKU_CAT_YOMI_MAX
			    && !(engine->bunsetu[i + 1].hyokiNo & HYOKINO_NOT_WORD)) {
				tgt[2].hyokiNo = HYOKINO_WORD(engine->bunsetu[i + 1].hyokiNo);
				tgt[2].fuzoLen = engine->bunsetu[i + 1].fuzoLen;
				tgt[2].yomiLen = engine->yomiPos[i + 2] - engine->yomiPos[i + 1];
				copynum(tgt[2].yomiLen, &engine->yomiBuf[engine->yomiPos[i + 1] - engine->yomiPos[0]],
				    tgt[2].yomi);
				copynum(HINSI_ANL_SIZE, engine->bunsetu[i + 1].hinsi, tgt[2].hinsi);
				copynum(engine->bunsetu[i + 1].hyokiSize,
				    &engine->hyokiBuf[engine->hyokiPos[i + 1] - engine->hyokiPos[0]], tgt[2].hyoki);
				GakInfoGet(tgt, inf, 1, aiMode);
			}
noCat:
			if (flag & (GAKU_FUKUGO_EI | GAKU_FUKUGO | GAKU_KUGIRI)) {
				if (!GKugiMain(flag, dicNo, par, i, autoMode))
					return 0;
			}
			if (flag & GAKU_ATO) {
				if (!GAtoMain(par))
					return 0;
			}
			if (flag & (GAKU_AUTO | GAKU_TANGO)) {
				if (!GTangMain(flag, dicNo, par))
					return 0;
			}
			if (flag & GAKU_CAT) {
				if (!GCatMain(tgt, inf, par))
					return 0;
			}
			/* A word that is good only when its phrase is all the reading: the user has made it so. */
			if ((flag & GAKU_USER) && (engine->bunsetu[i].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU)
			    && par[GAKPAR_THIS].info->hyokiNo && !(par[GAKPAR_THIS].info->hyokiNo & HYOKINO_NOT_WORD)) {
				flag |= GAKU_TANGO;
				if (!GTangMain(flag, dicNo, par))
					return 0;
			}
		}
	}
	return 1;
}

/* Learns the pairs that the word makes with its neighbours, and cancels the one that the user has refused. */
int CAnalysis::GCatMain(tagGAKTGT *tgt, const tagGAKINF *inf, const tag_GAK_PAR *par)
{
	short i;
	unsigned short hyoki[DIC_HYOKI_SIZE * 2];

	if (!(par->info->hyokiNo & ~(HYOKINO_LRN_KAKARI | HYOKINO_MASK)) && (par->info->repNo & REPNO_VALID)
	    && GetGakuMode(GetDefaultDic()))
		repNg[par->info->repNo & REPNO_MASK] = 1;
	if (!RestoreDefaultDic())
		return 0;
	if (inf[0].learn == 1 || inf[1].learn == 1) {
		for (i = 0; i < 3; i++)
			copynum(HINSI_ANL_MASK_SIZE, &tgt[i].hinsi[HINSI_ANL_MASK], tgt[i].hinsi);
		if (!LrnCat(tgt, (tagGAKINF *)inf))
			return 0;
	}
	if (engine->catGak.set) {
		if (!SetCatCancel(engine->catGak.hyoki, engine->catGak.hyoki2, engine->catGak.set))
			return 0;
		if (engine->catGak.set == CATSET_KYOKI || engine->catGak.set == CATSET_CANCEL) {
			copynum(par->info->hyokiSize, par->hyoki, hyoki);
			hyoki[par->info->hyokiSize / 2] = 0;
			/* The new word with the same neighbour is no longer cancelled. */
			if (!ReviveCatCancel(hyoki, engine->catGak.hyoki2, CATSET_KYOKI))
				return 0;
		}
	}
	return 1;
}

/*
 * Learns that the word was chosen. Of a numeral, a bracket or a sign only the form is kept, to be the first one of the
 * next time; a reading that no dictionary has becomes a new word.
 */
int CAnalysis::GTangMain(unsigned short flag, short dicNo, tag_GAK_PAR *par)
{
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	short wordLen;
	short hyokiLen;
	unsigned long hyokiNo;
	tagDICGET get;
	short len;
	unsigned long oldDic;

	wordLen = par->yomiLen - par->info->fuzoLen;
	hyokiLen = par->info->hyokiSize / 2;
	hyokiNo = HYOKINO_WORD(par->info->hyokiNo);
	if ((hyokiNo & (HYOKINO_SUUSI | HYOKINO_MITOUROKU)) == (HYOKINO_SUUSI | HYOKINO_MITOUROKU)) {
		engine->suusiForm = hyokiNo & HYOKINO_MASK;
		return 1;
	}
	if (hyokiNo & HYOKINO_SUUSI) {
		engine->suusiFormDigit = hyokiNo & HYOKINO_MASK;
		return 1;
	}
	if (hyokiNo & HYOKINO_KIGOU) {
		const unsigned char c = par->yomi[0];
		unsigned short kigou;

		copynum(sizeof(kigou), par->hyoki, &kigou);
		if (IsKakkoYomi(par->yomi, wordLen)) {
			GakuKakkoOrder(c, kigou);
			return 1;
		} else if (IsKigouYomi(par->yomi, wordLen)) {
			GakuKigouOrder(c, kigou);
			return 1;
		}
	}
	if (wordLen <= 0 || wordLen > GAKU_YOMI_MAX || hyokiLen <= 0 || hyokiLen > GAKU_HYOKI_MAX)
		return 1;
	copynum(wordLen, par->yomi, yomi);
	yomi[wordLen] = 0;
	copynum(hyokiLen * 2, par->hyoki, hyoki);
	hyoki[hyokiLen] = 0;
	get.yomi = yomi;
	get.hyoki = hyoki;
	get.okuri = hyokiNo & HYOKINO_MASK;
	get.kakari = par->info->hinsi;
	get.tangokan = 0;
	if (hyokiNo & HYOKINO_NO_TANGO)
		return 1;
	if (hyokiNo & HYOKINO_MITOUROKU) {
		if (!RestoreDefaultDic())
			return 0;
		if (!par->info->hinsi[HINPOS_MEISHI] && !par->info->hinsi[HINPOS_FUKUSHI]
		    && !par->info->hinsi[HINPOS_DOSHI]) {
			m0string(par->info->hinsi, HINSI_ANL_SIZE);
			par->info->hinsi[HINPOS_AUTO] = ANLHIN_AUTO_MITOROKU;
			par->info->hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
			par->info->hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
		}
		if (!AppendWordMitouroku(&get) && GetDicLastError() != ATOKERR_WORD_EXISTS)
			return 0;
		par->info->hyokiNo = 0;
		if (!GKakariMain(par->kakariNo, yomi, par->info->hinsi, 0))
			return 0;
		if (engine->catGak.set) {
			if (!SetCatCancel(engine->catGak.hyoki, engine->catGak.hyoki2, engine->catGak.set))
				return 0;
		}
		return 1;
	}
	if (hyokiNo & HYOKINO_AUTO) {
		if (!GAutoRealMain(par))
			return 0;
	} else {
		if (!SetActiveDic(dicNo, &oldDic))
			return 0;
		if (!LrnTango(&get))
			return 0;
	}
	if (!GKakariMain(par->kakariNo, yomi, par->info->hinsi, par->info->katuGobiLen != 0))
		return 0;
	if (flag & GAKU_TANGO) {
		if (engine->catGak.set) {
			if (!SetCatCancel(engine->catGak.hyoki, engine->catGak.hyoki2, engine->catGak.set))
				return 0;
			if (engine->catGak.set == CATSET_KYOKI || engine->catGak.set == CATSET_CANCEL) {
				if (!ReviveCatCancel(hyoki, engine->catGak.hyoki2, CATSET_KYOKI))
					return 0;
			}
		}
		/* A longer reading was a word too: the dictionaries keep how much shorter the chosen word is. */
		if (par->info->tangokanLen) {
			len = par->info->tangokanLen;
			copynum(len, par->yomi, yomi);
			yomi[len] = 0;
			get.yomi = yomi;
			get.tangokan = len - wordLen;
			if (!LrnShortGokan(&get))
				return 0;
		}
		if (!RestoreDefaultDic())
			return 0;
		if (GetGakuMode(GetDefaultDic()) && par->info->bunyaSet)
			SetBunyaNGYomi(par);
	}
	return 1;
}

/*
 * Registers a reading that the user has written in hiragana, in katakana or in letters with a key after the conversion
 * (ato-henkan), and once more with its letters in the other case, if the dictionaries want so.
 */
int CAnalysis::GAtoMain(tag_GAK_PAR *par)
{
	short ok;
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned char hinsi[HINSI_ANL_SIZE];
	short wordLen;
	short hyokiLen;
	short kind;
	tagDICGET get;
	short i;

	ok = 1;
	wordLen = par->yomiLen - par->info->fuzoLen;
	hyokiLen = par->info->hyokiSize / 2;
	if (wordLen < 2 || wordLen > GAKU_YOMI_MAX
	    || (wordLen == 2 && (par->yomi[1] == KANA_DAKUTEN || par->yomi[1] == KANA_HANDAKUTEN)) || hyokiLen < 2
	    || hyokiLen > GAKU_HYOKI_MAX)
		return 1;
	copynum(wordLen, par->yomi, yomi);
	yomi[wordLen] = 0;
	copynum(hyokiLen * 2, par->hyoki, hyoki);
	hyoki[hyokiLen] = 0;
	for (i = 0; i < HINSI_ANL_SIZE; i++)
		hinsi[i] = 0;
	hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
	hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
	/* A reading of digits and signs only is not a word. */
	for (i = 0; yomi[i]; i++) {
		/* NOTE: bug: `A` is taken for a sign: "A4" is not registered, "B4" is */
		if (!((yomi[i] >= '!' && yomi[i] <= 'A') || yomi[i] == '_' || yomi[i] == KANA_CHOON))
			break;
	}
	if (i == wordLen)
		return 1;
	kind = ATGakuHykChk(hyoki);
	if (kind) {
		if (!RestoreDefaultDic())
			return 0;
		get.yomi = yomi;
		get.hyoki = hyoki;
		get.tangokan = 0;
		get.kakari = hinsi;
		if (kind == ATOHYOKI_HIRA) {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_HIRA;
			ok = AppendWordAtoHira(&get);
		} else if (kind == ATOHYOKI_KATA) {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_KATA;
			ok = AppendWordAtoKata(&get);
		} else if (kind == ATOHYOKI_EIJI) {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_EIJI;
			ok = AppendWordAtoEi(&get);
		} else {
			return 1; /* redundant as written */
		}
		if (!ok && GetDicLastError() == ATOKERR_WORD_EXISTS)
			ok = 1;
		if (ok) {
			par->info->hyokiNo = 0;
			for (i = 0; i < HINSI_ANL_SIZE; i++)
				par->info->hinsi[i] = hinsi[i];
		}
		if (ok && engine->catGak.set)
			ok = SetCatCancel(engine->catGak.hyoki, engine->catGak.hyoki2, engine->catGak.set);
		if (ok && !GKakariMain(par->kakariNo, yomi, hinsi, 0))
			ok = 0;
		/* Once more, with the letters of the reading in the other case. */
		if (ok && EijiYomiChkXor2(yomi, GetAppendCaps(GetDefaultDic()))) {
			if (kind == ATOHYOKI_HIRA) {
				hinsi[HINPOS_AUTO] = ANLHIN_AUTO_HIRA;
				ok = AppendWordAtoHira(&get);
			} else if (kind == ATOHYOKI_KATA) {
				hinsi[HINPOS_AUTO] = ANLHIN_AUTO_KATA;
				ok = AppendWordAtoKata(&get);
			} else if (kind == ATOHYOKI_EIJI) {
				hinsi[HINPOS_AUTO] = ANLHIN_AUTO_EIJI;
				ok = AppendWordAtoEi(&get);
			}
			if (!ok && GetDicLastError() == ATOKERR_WORD_EXISTS)
				ok = 1;
			if (ok && !GKakariMain(par->kakariNo, yomi, hinsi, 0))
				ok = 0;
		}
	}
	return ok;
}

/*
 * Registers the word that is made of a phrase and of the ones before it that go with it (GAKU_JOINED): the user has
 * divided the reading in another way (kugiri), or it is a compound word (fukugo). flag loses what must not be done
 * after this.
 */
int CAnalysis::GKugiMain(unsigned short &flag, short dicNo, tag_GAK_PAR *par, short no, unsigned long autoMode)
{
	short wordLen;
	unsigned char yomi[DIC_YOMI_SIZE];
	short wordSize;
	unsigned char yomi2[DIC_YOMI_SIZE];
	short yomiLen;
	short hyokiSize;
	unsigned char hyoki[DIC_HYOKI_SIZE * 2];
	short i;
	unsigned char hinsi[HINSI_ANL_SIZE];
	tagDICGET get;
	unsigned short joined;
	short defaultDic;
	unsigned long hyokiNo;
	int ok;
	unsigned long cmnt;
	int skip;
	tagKGRINF kugiri;

	kugiri.kugiriPos = 0;
	if (!par[GAKPAR_PREV].info)
		return 1;
	if ((par->info->hyokiNo & HYOKINO_NO_DIC) == HYOKINO_NO_DIC)
		return 1;
	joined = flag & GAKU_JOINED;
	if (dicNo != (defaultDic = GetDefaultDic()))
		return 1;
	if (!RestoreDefaultDic())
		return 0;
	if (flag & GAKU_FUKUGO_EI) {
		if (!GFukueiChk(flag, par, yomi, &yomiLen)) {
			flag = flag ^ GAKU_FUKUGO_EI;
			if (!(flag & (GAKU_FUKUGO | GAKU_KUGIRI)))
				return 1;
		} else {
			if (!yomiLen)
				return 1;
			joined = 1;
		}
	}
	if ((flag & GAKU_KUGIRI) && !(flag & GAKU_FUKUGO_EI) && (par->info->hyokiNo & HYOKINO_NO_DIC)) {
		copynum(par->info->hyokiSize, par->hyoki, hyoki);
		*(unsigned short *)&hyoki[par->info->hyokiSize] = 0;
		/* "desu" after a noun: they are attached words, and not a word to register. */
		if (IsHyokiHira((unsigned short *)hyoki) && ChkFuzoRen(par)) {
			flag = flag ^ GAKU_KUGIRI;
			flag = flag & ~GAKU_ATO;
			return 1;
		}
	}

	/* Whether one of the phrases has a comment; then the joined reading and the size of the written form. */
	cmnt = par->info->cmntSet;
	if (joined == 2 && par[GAKPAR_PREV2].info)
		cmnt |= par[GAKPAR_PREV2].info->cmntSet;
	if (joined && par[GAKPAR_PREV].info) /* info: redundant as written; the same below */
		cmnt |= par[GAKPAR_PREV].info->cmntSet;
	if (!(flag & GAKU_FUKUGO_EI)) {
		yomiLen = 0;
		if (joined == 2)
			yomiLen += par[GAKPAR_PREV2].yomiLen;
		if (joined)
			yomiLen += par[GAKPAR_PREV].yomiLen;
		wordLen = par->yomiLen - par->info->fuzoLen;
		yomiLen += wordLen;
		if (yomiLen > GAKU_YOMI_MAX)
			return 1;
		yomiLen = 0;
		if (joined == 2) {
			copynum(par[GAKPAR_PREV2].yomiLen, par[GAKPAR_PREV2].yomi, yomi);
			yomiLen = par[GAKPAR_PREV2].yomiLen;
		}
		if (joined) {
			copynum(par[GAKPAR_PREV].yomiLen, par[GAKPAR_PREV].yomi, &yomi[yomiLen]);
			yomiLen += par[GAKPAR_PREV].yomiLen;
		}
		copynum(wordLen, par->yomi, &yomi[yomiLen]);
		yomiLen += wordLen;
		yomi[yomiLen] = 0;
	}
	hyokiSize = 0;
	if (joined == 2)
		hyokiSize += par[GAKPAR_PREV2].hyokiSize;
	if (joined)
		hyokiSize += par[GAKPAR_PREV].hyokiSize;
	wordSize = par->info->hyokiSize;
	hyokiSize += wordSize;
	if (hyokiSize > GAKU_HYOKI_MAX * 2)
		return 1;

	/* The parts of speech are those of the last word, and only some of its marks. */
	m0string(hinsi, HINSI_ANL_SIZE);
	hinsi[NUM_00] = par->info->hinsi[NUM_00] & 0x08;
	hinsi[HINPOS_DIC_DOSHI] = par->info->hinsi[HINPOS_DIC_DOSHI] & 0x1F;
	hinsi[NUM_04] = par->info->hinsi[NUM_04] & 0x0E;
	m0string(kugiri.hinsi2, HINSI_ANL_SIZE);
	hyokiNo = HYOKINO_WORD(par->info->hyokiNo);
	if (hyokiNo & HYOKINO_NO_DIC) {
		hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
		hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
		kugiri.hinsi2[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
		kugiri.hinsi2[HINPOS_DOSHI] = ANLHIN_SAHEN;
	} else if (hyokiNo & (HYOKINO_SUUSI | HYOKINO_SETTOGO | HYOKINO_MITOUROKU)) {
		hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI;
		kugiri.hinsi2[HINPOS_MEISHI] = ANLHIN_MEISHI;
	} else {
		if (hyokiNo & HYOKINO_AUTO) {
			for (i = HINPOS_KOUSEI; i < HINSI_ANL_SIZE; i++)
				hinsi[i] = par->info->hinsi[i];
		} else {
			copynum(par->yomiLen - par->info->fuzoLen, par->yomi, yomi2);
			yomi2[par->yomiLen - par->info->fuzoLen] = 0;
			get.yomi = yomi2;
			get.okuri = hyokiNo;
			get.hyoki = (unsigned short *)hyoki;
			get.hinsi = hinsi;
			if (!GetByHyokiNo(&get))
				return 0;
			if (!get.found) {
				for (i = HINPOS_KOUSEI; i < HINSI_ANL_SIZE; i++)
					hinsi[i] = par->info->hinsi[i];
			}
		}
		copynum(HINSI_ANL_SIZE, hinsi, kugiri.hinsi2);
		/* A character makes a noun; so does a suffix or a counter, unless the phrase before is one too. */
		if (hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI) {
			hinsi[HINPOS_FUKUSHI] &= ~ANLHIN_TANKANJI;
			if (hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
				hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI_SAHEN;
			else
				hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI;
		}
		if (hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			if (!(par[GAKPAR_PREV].info->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI))) {
				hinsi[HINPOS_MEISHI] &= ~(ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI);
				if (hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
					hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI_SAHEN;
				else
					hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI;
			} else {
				hinsi[HINPOS_MEISHI] &= ~(ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI);
				hinsi[HINPOS_MEISHI] |=
				    par[GAKPAR_PREV].info->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI);
			}
		}
		if (hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK) {
			hinsi[HINPOS_GODAN2] = 0;
			hinsi[HINPOS_GODAN] = 0;
		}
		/* A family name (sei) and a given one (mei) make a name of another kind. */
		if ((par[GAKPAR_PREV].info->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI)
		    && (hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI)) {
			hinsi[HINPOS_KOYU] &= ~(ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA);
			hinsi[HINPOS_KOYU] |= ANLHIN_KOYU_HOKA;
		}
	}
	if (par[GAKPAR_PREV].info->hinsi[NUM_04] & 0x02)
		hinsi[NUM_04] |= 0x02;
	SepProofRead(PRF_SET_INFO, no, hinsi);

	hyokiSize = 0;
	if (joined == 2) {
		copynum(par[GAKPAR_PREV2].hyokiSize, par[GAKPAR_PREV2].hyoki, hyoki);
		hyokiSize += par[GAKPAR_PREV2].hyokiSize;
	}
	if (joined) {
		copynum(par[GAKPAR_PREV].hyokiSize, par[GAKPAR_PREV].hyoki, &hyoki[hyokiSize]);
		hyokiSize += par[GAKPAR_PREV].hyokiSize;
	}
	copynum(wordSize, par->hyoki, &hyoki[hyokiSize]);
	hyokiSize += wordSize;
	*(unsigned short *)&hyoki[hyokiSize] = 0;

	/* A word made of phrases with a comment is registered only if the user wants so. */
	skip = 1;
	if (flag & GAKU_FUKUGO_EI) {
		if (engine->cmntFukugoEiOn || !cmnt)
			skip = 0;
	} else if (flag & GAKU_FUKUGO) {
		if (engine->cmntFukugoOn || !cmnt)
			skip = 0;
	} else {
		if (engine->cmntKugiriOn || !cmnt)
			skip = 0;
	}
	get.yomi = yomi;
	get.hyoki = (unsigned short *)hyoki;
	get.tangokan = 0;
	get.kakari = hinsi;
	if (joined == 1 && par[GAKPAR_PREV].info) {
		if (!GKugiSetInf(par, &kugiri))
			return 0;
	}
	if (!skip) {
		if (flag & GAKU_FUKUGO_EI) {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_FUKUGO_EI;
			if (kugiri.kugiriPos)
				ok = AppendWordFukugoEi(&get, &kugiri);
			else
				ok = AppendWordFukugoEi(&get, 0);
		} else if (flag & GAKU_FUKUGO) {
			if (autoMode == AUTOAPPEND_USER)
				flag = flag & ~GAKU_CAT;
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_FUKUGO;
			if (kugiri.kugiriPos)
				ok = AppendWordFukugo(&get, &kugiri);
			else
				ok = AppendWordFukugo(&get, 0);
		} else {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_KUGIRI;
			if (kugiri.kugiriPos)
				ok = AppendWordKugiri(&get, &kugiri);
			else
				ok = AppendWordKugiri(&get, 0);
		}
		if (!ok && GetDicLastError() != ATOKERR_WORD_EXISTS)
			return 0;
	}
	if (!skip && joined == 1) {
		if (!GKakariMain(par[GAKPAR_PREV].kakariNo, yomi, hinsi, par->info->katuGobiLen != 0))
			return 0;
	}
	if ((flag & GAKU_CAT_CANCEL) && (flag & GAKU_KUGIRI) && !(flag & (GAKU_FUKUGO_EI | GAKU_FUKUGO))
	    && engine->catGak2.set) {
		engine->catGak2.hyoki[engine->catGak2.size] = 0; /* NOTE: bug: the size is in bytes; the same below */
		engine->catGak2.hyoki2[engine->catGak2.size2] = 0;
		if (engine->catGak2.pos & (CATPOS_PREV | CATPOS_PREV2)) {
			if (!SetCatCancel(engine->catGak2.hyoki, engine->catGak2.hyoki2, CATSET_KYOKI))
				return 0;
		} else {
			if (!SetCatCancelAll(engine->catGak2.hyoki, engine->catGak2.hyoki2))
				return 0;
		}
		engine->catGak2.set = 0;
	}

	copynum(yomiLen + 1, yomi, yomi2);
	/* Once more, with the letters of the reading in the other case. */
	if (!skip && EijiYomiChkXor2(yomi, GetAppendCaps(defaultDic))) {
		get.yomi = yomi;
		if (kugiri.kugiriPos) {
			EijiYomiChkXor2(kugiri.yomi1, 0);
			EijiYomiChkXor2(kugiri.yomi2, 0);
		}
		if (flag & GAKU_FUKUGO_EI) {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_FUKUGO_EI;
			if (kugiri.kugiriPos)
				ok = AppendWordFukugoEi(&get, &kugiri);
			else
				ok = AppendWordFukugoEi(&get, 0);
		} else if (flag & GAKU_FUKUGO) {
			if (autoMode == AUTOAPPEND_USER)
				flag = flag & ~GAKU_CAT; /* redundant as written */
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_FUKUGO;
			if (kugiri.kugiriPos)
				ok = AppendWordFukugo(&get, &kugiri);
			else
				ok = AppendWordFukugo(&get, 0);
		} else {
			hinsi[HINPOS_AUTO] = ANLHIN_AUTO_KUGIRI;
			if (kugiri.kugiriPos)
				ok = AppendWordKugiri(&get, &kugiri);
			else
				ok = AppendWordKugiri(&get, 0);
		}
		if (!ok && GetDicLastError() != ATOKERR_WORD_EXISTS)
			return 0;
		if (joined == 1) {
			if (!GKakariMain(par[GAKPAR_PREV].kakariNo, yomi, hinsi, par->info->katuGobiLen != 0))
				return 0;
		}
	}
	/* As in GTangMain(): the longer reading that was a word goes on into what is after the new one. */
	if (yomiLen < par->tangokanLen) {
		short rest;

		rest = par->tangokanLen - yomiLen;
		copynum(rest, &par->yomi[par->yomiLen - par->info->fuzoLen], &yomi2[yomiLen]);
		yomi2[yomiLen + rest] = 0;
		get.yomi = yomi2;
		get.tangokan = rest;
		if (!LrnShortGokan(&get))
			return 0;
	}
	return 1;
}

/*
 * Learns the relation (kakari) of the reading: the parts of speech of the word that was used last. The number of the
 * word before it is always 0, whatever `no` is. katuyou: the word has an inflected ending.
 */
int CAnalysis::GKakariMain(unsigned short no, const unsigned char *yomi, const unsigned char *hinsi, int katuyou)
{
	unsigned char kakari[HINSI_ANL_SIZE];
	tagDICGET get;

	no = 0;
	if (no == 0xFF)
		return 1; /* redundant as written */
	/* The dictionaries take only these six bytes; DicGet() gives them back in the same order. */
	m0string(kakari, sizeof(kakari));
	kakari[0] = hinsi[HINPOS_DIC_DOSHI];
	kakari[1] = hinsi[HINPOS_MEISHI];
	kakari[2] = hinsi[HINPOS_FUKUSHI];
	kakari[3] = hinsi[HINPOS_DOSHI];
	kakari[4] = hinsi[HINPOS_GODAN];
	kakari[5] = hinsi[HINPOS_GODAN2];
	if ((hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) && (hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST)
	    && !(hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST_TARI) && katuyou)
		kakari[0] &= 0x7F; /* without DIC_DOSHI_LAST: with an ending it is a word as the others */
	get.yomi = (unsigned char *)yomi;
	get.kakari = kakari;
	return LrnKakari(&get, no);
}

/* The user has chosen a word that the engine had registered by itself: it is registered for good. */
int CAnalysis::GAutoRealMain(const tag_GAK_PAR *par)
{
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned char hyoki[DIC_HYOKI_SIZE * 2];
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned char newHinsi[HINSI_ANL_SIZE];
	unsigned long hyokiNo;
	tagDICGET get;
	short wordLen;
	short hyokiSize;

	hyokiNo = HYOKINO_WORD(par->info->hyokiNo);
	wordLen = par->yomiLen - par->info->fuzoLen;
	copynum(wordLen, par->yomi, yomi);
	yomi[wordLen] = 0;
	hyokiSize = par->info->hyokiSize;
	copynum(hyokiSize, par->hyoki, hyoki);
	*(unsigned short *)&hyoki[hyokiSize] = 0;
	copynum(HINSI_ANL_SIZE, par->info->hinsi, hinsi);
	if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN)
		hinsi[HINPOS_DOSHI] |= ANLHIN_SAHEN;
	if (!RestoreDefaultDic())
		return 0;
	get.yomi = yomi;
	get.hyoki = (unsigned short *)hyoki;
	get.okuri = hyokiNo;
	get.tangokan = 0;
	get.kakari = hinsi;
	get.hinsi = newHinsi;
	if (!LrnAutoTangoReal(&get) && GetDicLastError() != ATOKERR_WORD_EXISTS)
		return 0;
	return 1;
}

/*
 * The attached words that were typed after a decided phrase (fuzoFirst): if the user has not kept them as they are, the
 * analysis notes in fuzoOut that they do not go with it.
 */
void CAnalysis::GakuFuzoOut()
{
	if (engine->decEnable && (engine->fuzoFirst || engine->fuzoFirstGaku) && engine->fuzoFirstLen > 0) {
		if (engine->fuzoFirstLen == engine->yomiPos[1] - engine->yomiPos[0]
		    && engine->bunsetu[0].hyokiNo == HYOKINO_NO_TANGO
		    && (engine->bunsetu[0].hinsi[NUM_04] & HINSI4_NOT_MEISHI)
		    && ystrcmp(&engine->fuzoFirstYomi[engine->fuzoFirstYomiLen - engine->fuzoFirstLen],
		           &engine->yomiBuf[engine->yomiPos[0]])
		        >= 0) {
			if (engine->fuzoFirstGaku)
				engine->fuzoFirstGaku = 0;
		} else {
			if (engine->fuzoFirst) {
				engine->fuzoFirst = 0;
				engine->fuzoFirstGaku = 1;
			}
		}
		if (engine->fuzoFirstGaku && GetGakuMode(GetDefaultDic()))
			SetFuzoOut();
	} else {
		if (engine->bunsetu[0].hyokiNo == HYOKINO_NO_TANGO
		    && (engine->bunsetu[0].hinsi[NUM_04] & HINSI4_NOT_MEISHI)) {
			/* Only attached words, without a phrase before them */
		}
	}
}

/*
 * Whether a phrase that ends with a letter or with "n" and one whose typing begins with a letter make one word: the
 * letters of the two are put together and become kana again. The result is 0 if they do not; *len is 0 if they cannot
 * be learnt.
 */
int CAnalysis::GFukueiChk(unsigned short flag, tag_GAK_PAR *par, unsigned char *dst, short *len)
{
	unsigned char last;
	unsigned char first;
	int ok;
	unsigned char *romaji;
	unsigned char *romajiAttr;
	unsigned char *romajiState;
	unsigned char *yomi;
	unsigned char *yomiAttr;
	unsigned char *yomiState;
	unsigned char *yomiPos;
	short yomiLen;
	short addLen;
	short used;
	short addUsed;
	short romajiLen;

	ok = 1;
	romaji = new unsigned char[GAKU_ROMAJI_SIZE];
	romajiAttr = new unsigned char[GAKU_ROMAJI_SIZE];
	romajiState = new unsigned char[GAKU_ROMAJI_SIZE];
	yomi = new unsigned char[GAKU_KANA_SIZE];
	yomiAttr = new unsigned char[GAKU_KANA_SIZE];
	yomiState = new unsigned char[GAKU_KANA_SIZE];
	yomiPos = new unsigned char[GAKU_KANA_SIZE];
	if (!romaji || !romajiAttr || !romajiState || !yomi || !yomiAttr || !yomiState || !yomiPos) {
		ok = 0;
		goto end;
	}
	if (par[GAKPAR_PREV].yomiLen >= 2 && !(par[GAKPAR_PREV].yomiAttr[0] & YOMI_FIXED)
	    && !(par[GAKPAR_THIS].yomiAttr[0] & YOMI_FIXED) && !(par[GAKPAR_PREV].yomiAttr[0] & YOMI_DIRECT)
	    && !(par[GAKPAR_THIS].yomiAttr[0] & YOMI_DIRECT)
	    && (par[GAKPAR_PREV].info->hyokiNo & (HYOKINO_SUUSI | HYOKINO_MITOUROKU)) != HYOKINO_MITOUROKU) {
		last = par[GAKPAR_PREV].yomi[par[GAKPAR_PREV].yomiLen - 1];
		first = par[GAKPAR_THIS].romaji[0];
		if (((last >= 'a' && last <= 'z') || (last >= 'A' && last <= 'Z') || last == KANA_N)
		    && ((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z'))) {
			if (par[GAKPAR_THIS].romajiLen <= 0 || par[GAKPAR_PREV].romajiLen <= 0
			    || par[GAKPAR_THIS].romajiLen >= GAKU_ROMAJI_MAX
			    || par[GAKPAR_PREV].romajiLen >= GAKU_ROMAJI_MAX) {
				*len = 0;
				goto end;
			}
			copynum(par[GAKPAR_PREV].romajiLen, par[GAKPAR_PREV].romaji, romaji);
			copynum(par[GAKPAR_THIS].romajiLen, par[GAKPAR_THIS].romaji,
			    &romaji[par[GAKPAR_PREV].romajiLen]);
			mstring(romajiAttr, par[GAKPAR_PREV].romajiLen + par[GAKPAR_THIS].romajiLen, 0);
			mstring(romajiState, par[GAKPAR_PREV].romajiLen + par[GAKPAR_THIS].romajiLen, 0);

			/* Each letter has the attributes of its kana. */
			const short attrLen = KanaAtrToRomaAtr(romajiAttr, romajiState, par[GAKPAR_PREV].romajiPos,
			    par[GAKPAR_PREV].yomiAttr, par[GAKPAR_PREV].yomiState, par[GAKPAR_PREV].yomiLen);

			KanaAtrToRomaAtr(&romajiAttr[attrLen], &romajiState[attrLen], par[GAKPAR_THIS].romajiPos,
			    par[GAKPAR_THIS].yomiAttr, par[GAKPAR_THIS].yomiState, par[GAKPAR_THIS].yomiLen);
			romajiLen = par[GAKPAR_PREV].romajiLen + par[GAKPAR_THIS].romajiLen;
			engine->RomaKanaEx(romaji, romajiAttr, romajiState, romajiLen, yomi, yomiAttr, yomiState,
			    &yomiLen, &used, yomiPos, 0);
			/* The last letters, that waited for a next one. */
			if (used < romajiLen) {
				/* NOTE: bug: the attributes and the states are those of the first letters */
				engine->RomaKanaEx(&romaji[used], romajiAttr, romajiState,
				    (romajiLen - used) | ROMKAN_END, &yomi[yomiLen], yomiAttr, yomiState, &addLen,
				    &addUsed, yomiPos, 0);
				used += addUsed;
				yomiLen += addLen;
				while (used < romajiLen)
					yomi[yomiLen++] = romaji[used++];
			}
			if (yomiLen
			        == par[GAKPAR_PREV].yomiLen + par[GAKPAR_THIS].yomiLen - par[GAKPAR_THIS].info->fuzoLen
			    && yomi[par[GAKPAR_PREV].yomiLen - 1] == last
			    && yomi[par[GAKPAR_PREV].yomiLen] == par[GAKPAR_THIS].yomi[0]) {
				/* The reading is the same */
			} else {
				yomi[yomiLen] = 0;
				if (yomi[par[GAKPAR_PREV].yomiLen - 1] == KANA_N
				    && yomi[par[GAKPAR_PREV].yomiLen] == KANA_O) {
					*len = 0;
					goto end;
				}
				if (yomiLen > GAKU_YOMI_MAX) {
					*len = 0;
					goto end;
				} else {
					mstrcpy(dst, yomi);
					*len = yomiLen;
					goto end;
				}
			}
		}
	}
	ok = 0;
end:
	delete romaji;
	delete romajiAttr;
	delete romajiState;
	delete yomi;
	delete yomiAttr;
	delete yomiState;
	delete yomiPos;
	return ok;
}

/*
 * Whether a phrase can be the first part of a compound word (fukugo): FUKUPRE_*. koho is its first candidate if the
 * user has chosen another one, or 0.
 */
int CAnalysis::FukuPreChkCore(HTBL2 *info, HTBL *koho)
{
	register unsigned long hyokiNo;
	short kind;

	kind = FUKUPRE_NONE;
	hyokiNo = HYOKINO_WORD(info->hyokiNo);
	if (hyokiNo & HYOKINO_SOTO) {
		kind = FUKUPRE_SETSUBI;
		goto end;
	}
	if (koho && koho->hyokiNo & HYOKINO_SETTOGO) {
		kind = FUKUPRE_OK;
		goto end;
	}
	if (hyokiNo & HYOKINO_SETTOGO) {
		kind = FUKUPRE_SETTOGO;
		goto end;
	}
	if ((hyokiNo & HYOKINO_SOTO) /* redundant as written */ || info->fuzoLen)
		goto end;
	if ((hyokiNo & HYOKINO_SUUSI) || (info->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		kind = FUKUPRE_SUUSI;
		goto end;
	}
	if ((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) && !(info->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)) {
		if (koho)
			kind = FUKUPRE_SETSUBI;
		else
			kind = FUKUPRE_MEISHI;
	}
	if (koho) {
		if (koho->fuzoLen)
			goto end;
		if ((koho->hyokiNo & HYOKINO_SUUSI) || (koho->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			kind = FUKUPRE_OK;
	}
end:
	return kind;
}

/* Whether a phrase can be the second part, after a first one of a kind (FUKUPRE_*); koho as for FukuPreChkCore(). */
int CAnalysis::FukuKakuChkCore(HTBL2 *info, HTBL *koho, short kind)
{
	register unsigned long hyokiNo;
	short ok;

	ok = 0;
	hyokiNo = HYOKINO_WORD(info->hyokiNo);
	if (hyokiNo & HYOKINO_SOTO)
		goto end;
	if (kind == FUKUPRE_MEISHI || kind == FUKUPRE_SETSUBI) {
		if (koho || kind == FUKUPRE_SETSUBI) {
			if (info->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
				ok = 1;
			goto end;
		}
	}
	if (!koho)
		goto end;
	if (kind == FUKUPRE_SUUSI && (koho->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
	    && !(info->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI))
		ok = 1;
	if (kind == FUKUPRE_SETTOGO) {
		if (!(koho->hyokiNo & HYOKINO_SUUSI) && !(koho->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			goto end;
		if (!(info->hyokiNo & HYOKINO_SUUSI) && !(info->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			ok = 1;
	}
end:
	return ok;
}

/* Gives the attribute and the state of each character of a reading to its letters; returns how many these are. */
short CAnalysis::KanaAtrToRomaAtr(unsigned char *dstAttr, unsigned char *dstState, const short *pos,
    const unsigned char *attr, const unsigned char *state, short len)
{
	unsigned char curAttr;
	unsigned char curState;
	short last;
	short next;
	short i;
	short j;
	short num;

	num = 0;
	last = ROMAJIPOS(*pos);
	curAttr = attr[0];
	curState = state[0];
	for (i = 1; i <= len; i++) {
		if ((next = pos[i]) == -1)
			continue;
		next = ROMAJIPOS(next);
		for (j = 0; j < next - last; j++, num++) {
			dstAttr[num] = curAttr;
			dstState[num] = curState;
		}
		last = next;
		curAttr = attr[i];
		curState = state[i];
	}
	return num;
}

/* Notes in catGak the pair that the user has refused for the phrase `no`, if there is one: it is to be cancelled. */
int CAnalysis::SetCatLearn(short no)
{
	if ((engine->catGak.set = engine->catSet[no])) {
		engine->catGak.pos = engine->catPos[no];
		engine->catGak.size = engine->catSize[no];
		engine->catGak.size2 = engine->catSize2[no];
		copynum(engine->catSize[no], &engine->catHyoki[engine->catTop[no]], engine->catGak.hyoki);
		engine->catGak.hyoki[engine->catSize[no] / 2] = 0;
		copynum(engine->catSize2[no], &engine->catHyoki[engine->catTop2[no]], engine->catGak.hyoki2);
		engine->catGak.hyoki2[engine->catSize2[no] / 2] = 0;
	}
}

/* Swaps the small letters and the capital ones and returns how many there were; with caps it does nothing. */
int CAnalysis::EijiYomiChkXor2(unsigned char *yomi, short caps)
{
	register short i;
	register short num;
	unsigned char c;

	num = 0;
	if (!caps) {
		for (i = 0; yomi[i]; i++) {
			c = yomi[i];
			if (c >= 'A' && c <= 'Z') {
				yomi[i] = yomi[i] + SMALL_LETTER;
				num++;
			} else if (c >= 'a' && c <= 'z') {
				yomi[i] = yomi[i] - SMALL_LETTER;
				num++;
			}
		}
	}
	return num;
}

/* The kind of a written form (ATOHYOKI_*), from its first character that is a letter or a kana. */
int CAnalysis::ATGakuHykChk(const unsigned short *hyoki)
{
	unsigned short c;
	short kind;
	register short i;

	kind = ATOHYOKI_OTHER;
	for (i = 0; hyoki[i]; i++) {
		c = hyoki[i];
		if (IS_ALPHA(c)) {
			kind = ATOHYOKI_EIJI;
			break;
		} else if ((c >= UCS_ZEN('A') && c <= UCS_ZEN('Z')) || (c >= UCS_ZEN('a') && c <= UCS_ZEN('z'))) {
			kind = ATOHYOKI_EIJI;
			break;
		} else if (c >= UCS_HAN_WO && c <= UCS_HAN_HANDAKUTEN && c != UCS_HAN_CHOON) {
			kind = ATOHYOKI_KATA;
			break;
		} else if (c >= UCS_KATA_SMALL_A && c <= UCS_KATA_SMALL_KE) {
			kind = ATOHYOKI_KATA;
			break;
		} else if (c >= UCS_HIRA_SMALL_A && c <= UCS_HIRA_N) {
			kind = ATOHYOKI_HIRA;
			break;
		}
	}
	return kind;
}

/* Whether a written form has only hiragana. */
int CAnalysis::IsHyokiHira(const unsigned short *hyoki)
{
	const unsigned short *p;

	for (p = hyoki; *p; p++) {
		if (*p >= UCS_HIRA_SMALL_A && *p <= UCS_HIRA_N)
			continue;
		return 0;
	}
	return 1;
}

/*
 * Whether the phrase is "desu", alone or before something that is not a kana, and the one before it is a noun or a
 * numeral without attached words.
 */
int CAnalysis::ChkFuzoRen(const tag_GAK_PAR *par)
{
	unsigned char *yomi;

	if (!par[GAKPAR_PREV].info->fuzoLen) {
		if (par[GAKPAR_PREV].info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL) {
			/* a noun */
		} else if (par[GAKPAR_PREV].info->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
			/* a numeral */
		} else {
			return 0;
		}
		yomi = par->yomi;
		if (par->yomiLen >= 3 && yomi[0] == KANA_TE && yomi[1] == KANA_DAKUTEN && yomi[2] == KANA_SU) {
			if (par->yomiLen == 3 || yomi[3] < KANA_WO || yomi[3] >= KANA_HANDAKUTEN)
				return 1;
		}
	} else {
		/* With attached words it is a phrase already */
	}
	return 0;
}

/*
 * How the word is related with the one on one side of it: 0 = the one before, 1 = the one after. The masks (CATJOSI_*)
 * go to inf[side], whose `learn` becomes 0 if there is nothing to learn. aiMode is AIGAKU_SURE or AIGAKU_ALL.
 */
int CAnalysis::GakInfoGet(const tagGAKTGT *tgt, tagGAKINF *inf, short side, unsigned long aiMode)
{
	short front;
	short back;
	short frontHin;
	short backHin;
	unsigned long *mask;
	unsigned long *otherMask;
	short next;
	unsigned char c;

	next = 0;
	if (side == 0) {
		front = 0;
		back = 1;
		mask = &inf[side].backMask;
		otherMask = &inf[side].frontMask;
		inf[0].learn = 1;
	} else if (side == 1) {
		front = 1;
		back = 2;
		mask = &inf[side].frontMask;
		otherMask = &inf[side].backMask;
		inf[1].learn = 1;
	} else {
		/* There is no other side */
	}
	frontHin = GakHinChk(&tgt[front]);
	backHin = GakHinChk(&tgt[back]);
	if (frontHin == GAKHIN_NONE || backHin == GAKHIN_NONE) {
		inf[side].learn = 0;
	} else if (frontHin == GAKHIN_YOGEN && backHin == GAKHIN_YOGEN) {
		*mask |= CATJOSI_RENTAI | CATJOSI_NOT_RENTAI;
	} else if (frontHin == GAKHIN_YOGEN) {
		if (backHin == GAKHIN_TAIGEN) {
			if (GakYogenRentaiChk(&tgt[side]) == 1) {
				*mask |= CATJOSI_RENTAI;
				*otherMask |= CATJOSI_HA | CATJOSI_MO | CATJOSI_OTHER;
			} else {
				*mask |= CATJOSI_RENTAI | CATJOSI_NOT_RENTAI;
			}
		} else {
			inf[side].learn = 0;
		}
	} else if (backHin == GAKHIN_YOGEN) {
		if (frontHin == GAKHIN_TAIGEN) {
			if (GakFukaChk(tgt, inf, side) != 1) {
				inf[side].learn = 0;
			} else {
				*otherMask |= CATJOSI_RENTAI;
				*mask |= CATJOSI_HA | CATJOSI_MO | CATJOSI_OTHER;
			}
		} else {
			if (GakFukaChk(tgt, inf, side) != 1)
				inf[side].learn = 0;
		}
	} else {
		if (GakFukaChk(tgt, inf, side) != 1)
			inf[side].learn = 0;
		else if (frontHin == GAKHIN_TAIGEN && backHin == GAKHIN_TAIGEN && (*mask & CATJOSI_NONE))
			next = 1;
	}
	if (inf[side].learn == 1) {
		if (aiMode == AIGAKU_SURE && engine->gakuCatSet != CATSET_KYOKI && next != 1)
			inf[side].learn = 0;
		/* The first of the two phrases must end with a kana. */
		c = tgt[side].yomi[tgt[side].yomiLen - 1];
		if (c >= KANA_WO && c < KANA_WI)
			goto end;
		if (c >= KANA_WI && c <= KANA_SMALL_WA)
			goto end;
		inf[side].learn = 0;
	}
end:;
}

/* What a word is for the categories: GAKHIN_*. */
int CAnalysis::GakHinChk(const tagGAKTGT *tgt)
{
	short wordLen;

	if (tgt->hinsi[HINPOS_DOSHI] || (tgt->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) /* KEIDO: redundant as written */
	    || (tgt->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))) {
		wordLen = tgt->yomiLen - tgt->fuzoLen;
		/* A noun that can be a verb or an adjective too is one only with the right ending. */
		if ((tgt->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN))
		    && (tgt->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		    && GakYogenSahenChk(&tgt->yomi[wordLen], tgt->fuzoLen) != 1)
			return GAKHIN_TAIGEN;
		if ((tgt->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) && (tgt->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		    && GakYogenKeidouChk(&tgt->yomi[wordLen], tgt->fuzoLen) != 1)
			return GAKHIN_TAIGEN;
		return GAKHIN_YOGEN;
	} else if ((tgt->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL) || (tgt->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		return GAKHIN_TAIGEN;
	} else if ((tgt->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) || (tgt->hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI)
	    || (tgt->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI) || (tgt->hinsi[HINPOS_MEISHI] & ANLHIN_SETTOGO)) {
		return GAKHIN_HOKA;
	} else {
		return GAKHIN_NONE;
	}
}

/* Adds the particle after tgt[side] to the mask; the result is 0 if what is after it is not one. */
int CAnalysis::GakFukaChk(const tagGAKTGT *tgt, tagGAKINF *inf, short side)
{
	unsigned long josi;
	short fuzoLen;
	short wordLen;
	unsigned long *mask;

	mask = side == 0 ? &inf[side].backMask : &inf[side].frontMask;
	if ((fuzoLen = tgt[side].fuzoLen) == 0) {
		*mask |= CATJOSI_NONE;
		return 1;
	}
	wordLen = tgt[side].yomiLen - tgt[side].fuzoLen;
	josi = CatChkYomiJosi((unsigned char *)&tgt[side].yomi[wordLen], fuzoLen);
	if (josi) {
		*mask |= josi;
		if (GakHinChk(&tgt[side + 1]) == GAKHIN_YOGEN && (josi & (CATJOSI_GA | CATJOSI_NO)))
			*mask |= CATJOSI_GA | CATJOSI_NO; /* each of the two stands for the other */
		return 1;
	}
	return 0;
}

/* Whether a verb or an adjective ends as before a noun (rentai): in -i, -ta, -na, or in the -u of a verb. */
int CAnalysis::GakYogenRentaiChk(const tagGAKTGT *tgt)
{
	short last;
	unsigned char c;

	if ((short)tgt->fuzoLen <= 0)
		return 0;
	last = tgt->yomiLen - 1;
	c = tgt->yomi[last];
	if ((short)tgt->fuzoLen >= 2 && (c == KANA_DAKUTEN || c == KANA_HANDAKUTEN))
		c = tgt->yomi[last - 1];
	if (c == KANA_I || c == KANA_TA || c == KANA_NA || c == KANA_U || c == KANA_KU || c == KANA_SU || c == KANA_TU
	    || c == KANA_NU || c == KANA_FU || c == KANA_MU || c == KANA_RU)
		return 1;
	else
		return 0;
}

/* Whether what is after a noun makes it a verb: "suru" in the forms with "sa", "si" or "su", or "dekiru". */
int CAnalysis::GakYogenSahenChk(const unsigned char *fuzo, short len)
{
	if (len <= 0)
		return 0;
	if (fuzo[0] == KANA_SA || fuzo[0] == KANA_SI || fuzo[0] == KANA_SU)
		return 1;
	if (len >= 4 && fuzo[0] == KANA_TE && fuzo[1] == KANA_DAKUTEN && fuzo[2] == KANA_KI)
		return 1;
	return 0;
}

/* The same for an adjective: "na", "da". */
int CAnalysis::GakYogenKeidouChk(const unsigned char *fuzo, short len)
{
	if (len <= 0)
		return 0;
	if (fuzo[0] == KANA_NA || (len >= 2 && fuzo[0] == KANA_TA && fuzo[1] == KANA_DAKUTEN))
		return 1;
	else
		return 0;
}

/*
 * Tells the phrases to the exceptions of the dictionaries: a rule that the user does not follow is cancelled. Returns 0
 * if this cannot be written, or if there are no exceptions.
 */
int CAnalysis::GakuExc(short num)
{
	short yomiLen;
	unsigned char *yomi;
	short i;
	int ok;

	ok = 1;
	if (num == 0) {
		excGak.Init();
		return 1;
	}
	if (!engine->decEnable || !engine->decBunsetuNum)
		excGak.Init();
	yomi = &engine->yomiBuf[engine->yomiPos[0] + engine->yomiStart];
	yomiLen = engine->yomiPos[num] - engine->yomiPos[0];
	for (i = 0; i < num; i++) {
		ok = excGak.GakuParagraph(yomi, yomiLen, engine->yomiPos[i + 1] - engine->yomiPos[i],
		    (engine->gakuFlag[i] & GAKU_KUGIRI) != 0, (engine->gakuFlag[i] & GAKU_USER) != 0, i == num - 1,
		    i == 0 && engine->fuzoFirst && engine->fuzoFirstLen > 0);
		if (!ok)
			break;
	}
	if (!ok)
		excGak.Init();
	else
		excGak.Hosei(yomiLen);
	return ok;
}

/*
 * Fills *kugiri with the two words that make a new one. kugiriPos is 0 if they cannot be kept: one is empty, too long,
 * or begins with a mark that only follows a kana, or the first one is of no dictionary. Returns 0 if a dictionary
 * could not be read.
 */
int CAnalysis::GKugiSetInf(const tag_GAK_PAR *par, tagKGRINF *kugiri)
{
	tagDICGET get;
	unsigned long hyokiNo;
	unsigned char *hinsi;
	short prevLen;
	short wordLen;
	short i;
	unsigned short hyoki[DIC_HYOKI_SIZE];

	if ((par[GAKPAR_PREV].info->hyokiNo & HYOKINO_NO_DIC) == HYOKINO_NO_DIC) {
		kugiri->kugiriPos = 0;
		return 1;
	}
	hyokiNo = HYOKINO_WORD(par[GAKPAR_PREV].info->hyokiNo);
	prevLen = par[GAKPAR_PREV].yomiLen - par[GAKPAR_PREV].info->fuzoLen;
	if (prevLen <= GAKU_YOMI_MAX && prevLen > 0) {
		copynum(prevLen, par[GAKPAR_PREV].yomi, kugiri->yomi1);
		kugiri->yomi1[prevLen] = 0;
	}
	hinsi = kugiri->hinsi1;
	m0string(hinsi, HINSI_ANL_SIZE);
	if (hyokiNo & HYOKINO_NO_DIC) {
		hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
		hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
	} else if (hyokiNo & (HYOKINO_SUUSI | HYOKINO_SETTOGO | HYOKINO_MITOUROKU)) {
		hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI;
	} else if (hyokiNo & HYOKINO_AUTO) {
		for (i = HINPOS_KOUSEI; i < HINSI_ANL_SIZE; i++)
			hinsi[i] = par[GAKPAR_PREV].info->hinsi[i];
	} else {
		get.yomi = kugiri->yomi1;
		get.okuri = hyokiNo;
		get.hyoki = hyoki;
		get.hinsi = hinsi;
		if (!GetByHyokiNo(&get))
			return 0;
		if (!get.found) {
			m0string(hinsi, HINSI_ANL_SIZE);
			hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI_SAHEN;
			hinsi[HINPOS_DOSHI] = ANLHIN_SAHEN;
		}
	}
	kugiri->kugiriPos = par[GAKPAR_PREV].yomiLen;
	kugiri->yomiLen1 = prevLen;
	kugiri->hyokiLen1 = par[GAKPAR_PREV].info->hyokiSize / 2;
	wordLen = par->yomiLen - par->info->fuzoLen;
	if (wordLen <= GAKU_YOMI_MAX && wordLen > 0) {
		copynum(wordLen, par->yomi, kugiri->yomi2);
		kugiri->yomi2[wordLen] = 0;
	}
	kugiri->yomiLen2 = wordLen;
	kugiri->hyokiLen2 = par->info->hyokiSize / 2;
	if (kugiri->kugiriPos >= GAKU_KUGIRI_POS_MAX || kugiri->yomiLen1 > GAKU_YOMI_MAX
	    || kugiri->yomiLen2 > GAKU_YOMI_MAX || !kugiri->kugiriPos || !kugiri->yomiLen1 || !kugiri->yomiLen2)
		kugiri->kugiriPos = 0;
	if (kugiri->hyokiLen1 > GAKU_HYOKI_MAX || kugiri->hyokiLen2 > GAKU_HYOKI_MAX || !kugiri->hyokiLen1
	    || !kugiri->hyokiLen2)
		kugiri->kugiriPos = 0;
	for (i = 0; i < KSPTBL_KIGOU_KOSU; i++) {
		if (kugiri->yomi1[0] == KspTbl_Kigou[i] || kugiri->yomi2[0] == KspTbl_Kigou[i]) {
			kugiri->kugiriPos = 0;
			break;
		}
	}
	return 1;
}

/*
 * Remembers in bunNgYomi the reading of a word that was chosen by its field and that the user did not want: its field
 * will not choose it again. When there is no more room the oldest entries go away, from bunNgNo on. Returns 0 if
 * nothing was added.
 */
int CAnalysis::SetBunyaNGYomi(const tag_GAK_PAR *par)
{
	short i;
	short j;
	unsigned char yomi[64];
	unsigned char old[64];
	short len;
	short diff;
	short num;
	short next;
	short pos;

	pos = 0; /* redundant as written */
	par->info->bunyaSet = 0;
	len = par->gakuYomiLen;
	copynum(len, par->yomi, yomi);
	yomi[len] = 0;
	for (i = 0; i < bunNgNum; i++) {
		copynum(bunNgPos[i + 1] - bunNgPos[i], &bunNgYomi[bunNgPos[i]], old);
		old[bunNgPos[i + 1] - bunNgPos[i]] = 0;
		if (!yystrcmp(yomi, old))
			return 0;
	}
	if (bunNgNum < BUNSETU_MAX)
		bunNgNum++;
	else
		return 0;
	if (bunNgPos[bunNgNum - 1] + len < READING_MAX && bunNgNo == 0) {
		bunNgPos[bunNgNum] = bunNgPos[bunNgNum - 1] + len;
		copynum(len, yomi, &bunNgYomi[bunNgPos[bunNgNum - 1]]);
	} else {
		/* There is no more room: it takes the place of the oldest ones. */
		bunNgNum--;
		if (len + bunNgPos[bunNgNum] < READING_MAX) {
			num = -1; /* redundant as written */
			diff = len;
			/* The characters have room after all: only an entry more, before the oldest one. */
			copynum(bunNgPos[bunNgNum] - bunNgPos[bunNgNo], &bunNgYomi[bunNgPos[bunNgNo]],
			    &bunNgYomi[bunNgPos[bunNgNo] + diff]);
			copynum(len, yomi, &bunNgYomi[bunNgPos[bunNgNo]]);
			bunNgNum++;
			bunNgNo++;
			pos = bunNgPos[bunNgNo];
			bunNgPos[bunNgNo] = bunNgPos[bunNgNo - 1] + len;
			for (i = bunNgNo + 1; i <= bunNgNum; i++) {
				next = bunNgPos[i];
				bunNgPos[i] = pos + len;
				pos = next;
			}
		} else {
retry:
			/* It takes the place of the entries from bunNgNo to `j` - 1, as many as are needed. */
			for (j = bunNgNo; j <= bunNgNum; j++) {
				if (len + bunNgPos[bunNgNum] - (bunNgPos[j] - bunNgPos[bunNgNo]) < READING_MAX) {
					num = j - bunNgNo - 1;
					if (num)
						diff = len - (bunNgPos[j] - bunNgPos[bunNgNo]);
					else
						/* `j` is bunNgNo + 1: redundant as written */
						diff = len - (bunNgPos[bunNgNo + 1] - bunNgPos[bunNgNo]);
					copynum(bunNgPos[bunNgNum] - bunNgPos[j], &bunNgYomi[bunNgPos[j]],
					    &bunNgYomi[bunNgPos[j] + diff]);
					copynum(len, yomi, &bunNgYomi[bunNgPos[bunNgNo]]);
					bunNgNum -= num;
					bunNgNo++;
					bunNgPos[bunNgNo] = bunNgPos[bunNgNo - 1] + len;
					for (i = bunNgNo + 1; i <= bunNgNum; i++) {
						if (num == 0)
							bunNgPos[i] = bunNgPos[i] + diff;
						else if (num > 0)
							bunNgPos[i] = bunNgPos[i + j - bunNgNo] + diff;
					}
					break;
				}
			}
			/* Not even all of them are enough: from the first entry. */
			/* NOTE: bug: also true after a replacement near the end: the reading goes in twice. */
			if (j > bunNgNum) {
				bunNgNo = 0;
				goto retry;
			}
		}
	}
	if (bunNgNo == bunNgNum)
		bunNgNo = 0;
	return 1;
}
