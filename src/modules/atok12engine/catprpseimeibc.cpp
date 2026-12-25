/*
 * CAnalysis: the name of a person, for two phrases that have no category together: a family name (sei) in B and a given
 * name (mei) in C, or a name in B and a title in C.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "kana.h"
#include "mstrlen.h"

/* The titles, by their reading. */
#define TITLE_NONE 0
#define TITLE_SAN 1
#define TITLE_KUN 2
#define TITLE_SAMA 3
#define TITLE_CHAN 4 /* it goes after a given name */

/* CatGetResult(): worse than any category */
#define CATFIT_NAME 6

/* The byte HINPOS_GODAN2 of a word that is not to be taken for any kind of name (CatDicGetHin()). */
#define KOYU_EXCEPT_ALL 0xFF

#define IS_NAME(hinsi, kind) ((hinsi)[HINPOS_MEISHI] & ANLHIN_MEISHI && (hinsi)[HINPOS_KOYU] & (kind))

/* found: 1 = the words of the last candidate for the phrase B are in kyoTbl. Returns CATRES_FOUND or CATRES_NONE. */
int CAnalysis::CatPrpSeiMeiBC(short no, short found)
{
	register KHSUB *kh;
	register short i;
	unsigned char *list;
	unsigned char *hinsiNext;
	short ok;
	short title;
	unsigned char *str;
	short len;
	unsigned char *hinsi;

	list = kohoListC[no];
	hinsiNext = hinsiC[no];
	title = TITLE_NONE;
	str = yomi + start + answers[no].len;
	len = koho[kohoNo[no]].partLen[KOHOPART_WORD];
	if (len == 2 && str[0] == KANA_SA && str[1] == KANA_N) {
		title = TITLE_SAN;
	} else if (len == 2 && str[0] == KANA_KU && str[1] == KANA_N) {
		title = TITLE_KUN;
	} else if (len == 2 && str[0] == KANA_SA && str[1] == KANA_MA) {
		title = TITLE_SAMA;
	} else if (len == 3 && str[0] == KANA_TI && str[1] == KANA_SMALL_YA && str[2] == KANA_N) {
		title = TITLE_CHAN;
	} else {
		if (kohoNumB != 1 && kohoNumC != 1)
			return CATRES_NONE;
		if (kohoNumB <= 0 || kohoNumC <= 0)
			return CATRES_NONE;
		/* It is a name already. */
		if (answers[no].len - answers[no].partLen[KOHOPART_WORD] == 0
		    && answers[no].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI
		    && answers[no].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && hinsiNext[HINPOS_KOYU] & ANLHIN_KOYU_MEI
		    && hinsiNext[HINPOS_MEISHI] & ANLHIN_MEISHI)
			return CATRES_NONE;
		if (answers[no].hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO
		    || koho[kohoNo[no]].hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			return CATRES_NONE;
		if ((answers[no].kakari == KAKARI_RENTAI && answers[no].route & KOHOROUTE_KATUYOU)
		    || answers[no].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI
		    || answers[no].hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI
		    || answers[no].hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI)
			return CATRES_NONE;
	}

	if ((kohoNumB == 1 && answers[no].len - answers[no].partLen[KOHOPART_WORD] == 0
	        && answers[no].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI && answers[no].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI)
	    || (kohoNumC == 1 && hinsiNext[HINPOS_KOYU] & ANLHIN_KOYU_MEI && hinsiNext[HINPOS_MEISHI] & ANLHIN_MEISHI)
	    || title != TITLE_NONE) {
		for (i = no * SUBKOHO_GROUP, kh = &subKoho[i], ok = 0; kh->state; i++, kh = &subKoho[i]) {
			hinsi = kh->hinsi;
			if (kh->len == kh->partLen[KOHOPART_WORD] && hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
				if (title == TITLE_NONE) {
					if (!(hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI))
						continue;
				} else if (IS_NAME(answerA.hinsi, ANLHIN_KOYU_SEI) || title == TITLE_CHAN) {
					if (!(hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI))
						continue;
				} else {
					if (!(hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI
					        || hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI))
						continue;
				}
				if (answers[no].partLen[KOHOPART_SETTOGO] != kh->partLen[KOHOPART_SETTOGO]
				    || answers[no].suusiLen != kh->suusiLen)
					continue;
				if (kh->affix)
					continue;
				if (catFix == CATFIX_FIRST && subKoho[catBufB.kohoNo].kohoNo != kh->kohoNo)
					continue;
				if (catBufB.state != CATKH_NOT && subKoho[catBufB.kohoNo].kohoNo != kh->kohoNo)
					continue;
				kyoGroup = KYOGROUP_A;
				dicYomiStart = kh->partLen[KOHOPART_SETTOGO] + start + kh->suusiLen;
				dicYomiEnd = kh->partLen[KOHOPART_WORD] + start - 1;
				if (CatChkLenDicGet() != 1)
					continue;
				if (CatChkLenReject(kh, (KHSUB *)&answers[no], start) != 1)
					continue;
				if (CatChkYomiRejectX(*(yomi + (start + kh->len) - 1), *(yomi + (start + kh->len)), kh)
				    != 1)
					continue;
				kohoNoA = i;
				kohoA = kh;
				dicKoho = kh;
				if (catFix == CATFIX_FIRST) {
					dicHyokiNo = catBufB.tango.hyokiNo;
					mstrcpy_w(dicHyoki, catBufB.tango.hyoki);
					ok = CatDicTango();
				} else if (found == 1 && kohoNumB == 1) {
					ok = 1;
				} else {
					ok = CatDicKoho();
				}
				break;
			}
		}
		if (ok != 1)
			return CATRES_NONE;
		if (CatPrpSeiMeiC(no, list, title) == 1)
			return CATRES_FOUND;
	}
	return CATRES_NONE;
}

/* The phrase C, one of the candidates in the list, for the words of the phrase B that are in kyoTbl. */
int CAnalysis::CatPrpSeiMeiC(short no, unsigned char *list, short title)
{
	register KHSUB *kh;
	register short i;
	register short j;
	register short n;
	short found;
	unsigned char before;
	/* The written forms of the titles, in kanji and in hiragana. */
	unsigned short sanKana[] = { 0x3055, 0x3093, 0 };
	unsigned short kunKanji[] = { 0x541B, 0 };
	unsigned short kunKana[] = { 0x304F, 0x3093, 0 };
	unsigned short samaKanji[] = { 0x69D8, 0 };
	unsigned short samaKana[] = { 0x3055, 0x307E, 0 };
	unsigned short chanKana[] = { 0x3061, 0x3083, 0x3093, 0 };
	unsigned short *san[] = { sanKana, 0 };
	unsigned short *kun[] = { kunKanji, kunKana, 0 };
	unsigned short *sama[] = { samaKanji, samaKana, 0 };
	unsigned short *chan[] = { chanKana, 0 };
	unsigned short **titles[] = { 0, san, kun, sama, chan, 0 };
	short k;
	unsigned short *str;
	int match;
	unsigned char *hinsi;
	short len;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	short result;

	for (n = 0, kh = (KHSUB *)&koho[list[n]]; list[n] != KOHOLIST_END; n++, kh = (KHSUB *)&koho[list[n]]) {
		hinsi = kh->hinsi;
		if ((title == TITLE_NONE && IS_NAME(hinsi, ANLHIN_KOYU_MEI))
		    || (title != TITLE_NONE && kh->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)) {
			if (kh->affix)
				continue;
			kyoGroup = KYOGROUP_B;
			startC = start + answers[no].len;
			dicYomiStart = startC;
			dicYomiEnd = kh->partLen[KOHOPART_WORD] + startC - 1;
			if (CatChkLenDicGet() != 1)
				continue;
			if (CatChkLenReject(kh, (KHSUB *)&koho[CatGetAnsKoho(no)], startC) != 1)
				continue;
			if (startC > 0)
				before = *(yomi + startC - 1);
			else
				before = 0;
			if (CatChkYomiRejectY(*(yomi + startC), before) != 1)
				continue;
			kohoNoB = list[n];
			kohoB = kh;
			dicKoho = kh;
			if (dicDoneYomi[0] && kohoNumC == 1
			    && CatChkMemCmp(yomi + startC, dicDoneYomi, mstrlen(dicDoneYomi)) == 0
			    && CatChkMemCmp((unsigned char *)kh, (unsigned char *)&dicDoneKoho, sizeof(dicDoneKoho))
			        == 0)
				found = 1;
			else
				found = CatDicKoho();
			if (found != 1)
				return CATRES_NONE;
		} else {
			continue;
		}

		/* The name in the phrase B. */
		for (i = KYOGROUP_A * KYOTBL_GROUP; kyoTbl[i].kind != KYOKIND_END; i++) {
			hinsi = kyoTbl[i].hinsi;
			if (hinsi[HINPOS_GODAN2] == KOYU_EXCEPT_ALL)
				continue;
			if (title == TITLE_NONE) {
				if (IS_NAME(hinsi, ANLHIN_KOYU_SEI))
					break;
			} else if (IS_NAME(answerA.hinsi, ANLHIN_KOYU_SEI) || title == TITLE_CHAN) {
				if (IS_NAME(hinsi, ANLHIN_KOYU_MEI))
					break;
			} else {
				if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
				    && (hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI || hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI))
					break;
			}
		}
		if (kyoTbl[i].kind != KYOKIND_END)
			kyoNoA = i;
		else
			return CATRES_NONE;

		/* The given name or the title in C. */
		for (j = KYOGROUP_B * KYOTBL_GROUP; kyoTbl[j].kind != KYOKIND_END; j++) {
			len = kyoTbl[j].hyokiLen;
			copynum_w(len, (unsigned short *)&kyoBuf[kyoTbl[j].hyokiPos], hyoki);
			hyoki[len] = 0;
			hinsi = kyoTbl[j].hinsi;
			if (hinsi[HINPOS_GODAN2] == KOYU_EXCEPT_ALL)
				continue;
			if (title == TITLE_NONE) {
				if (IS_NAME(hinsi, ANLHIN_KOYU_MEI))
					break;
			} else if (hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO) {
				match = 0;
				for (k = 0; (str = titles[title][k]) != 0; k++) {
					if (yystrcmp_w(hyoki, str) == 0) {
						match = 1;
						break;
					}
				}
				if (match)
					break;
			}
		}
		if (kyoTbl[j].kind != KYOKIND_END)
			kyoNoB = j;
		else
			return CATRES_NONE;

		catRankCur = CATRANK_ZOKUSEI;
		result = CatGetResult(CATFIT_NAME);
		if (result == CATRES_FOUND) {
			return CATRES_FOUND;
		} else if (result == CATRES_CHANGE) {
			/* B takes the new word only if it is another written form of the one that it has. */
			if (catBufB.tango.hyokiNo == catNewB.tango.hyokiNo) {
				catBufB.tango = catNewB.tango;
				catBufB.kohoNo = catNewB.kohoNo;
				catStep = CATSTEP_AB_BTMP_BCOK; /* redundant as written */
				mstrcpy_w(catBufB.pairHyoki, catNewB.pairHyoki);
				copynum(sizeof(catBufB.hinsi), catNewB.hinsi, catBufB.hinsi);
				return CATRES_FOUND;
			} else {
				catBufB.fitNext = 0;
				catBufC.fitPrev = 0;
				catBufC.state = CATKH_NOT;
				catStep = CATSTEP_AB_AFIX_BNOT;
			}
		}
	}
	return CATRES_NONE;
}
