/*
 * CAnalysis: the choice (sel) between the three divisions of the reading: answers[i], a phrase, and koho[kohoNo[i]],
 * the word after it (C). Each one gets points for its length and, if others are as long, for how well the word goes
 * with the phrase; the best one is bunNo.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include <string.h>

/* The words that are compared in FeedBackSChk(). */
#define FB_YOMI_MAX 32

/*
 * The points of a division are its length. If two or three are the longest ones, those with a word C get the points of
 * SepSelKakari() instead, and the others 0. These can be changed by SepSelEvalModification() and then, in a
 * compound word, by SepSelFukugo(); else by what was learnt, SepSelFeedBack(), or, if that does not decide, by
 * SepSelEvalException(). The most points win: SepSelEvaluate(). Before all this SepSelSpdUra() can decide by itself.
 */
void CAnalysis::SepSelMain()
{
	short i;
	short len[3]; /* of the whole division */
	short point[3];
	short num;
	int longest[3];
	short no; /* the division that is taken if none is better, while a decided phrase is analysed again */
	short best;

	no = 0;
	for (i = 0; i < 3; i++) {
		len[i] = answers[i].len;
		if (kohoNo[i] != -1)
			len[i] += koho[kohoNo[i]].len;
		point[i] = len[i];
	}
	if (start < engine->komagireLen && answers[0].len) {
		if (answers[2].len && kohoNo[2] != -1) {
			if (start + answers[2].len - 1 < engine->komagireLen)
				no = 2;
		} else if (answers[1].len && kohoNo[1] != -1) {
			no = 1;
		}
		if (SepSelFuzoTatinaori(point, no))
			; /* the points have changed */
	}

	for (i = 1, best = 0; i < 3; i++) {
		if (point[best] < point[i])
			best = i;
	}
	/* A word that must be alone does not win by length: the others get as much, unless their C is one character. */
	if (point[best]
	    && (answers[best].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU || hinsiC[best][NUM_06] & HINSI6_ALONE_BUNSETU)) {
		if (best != 0 && point[0] && kohoNo[0] != -1 && mstrlen_w(tangoC[0].hyoki) != 1)
			point[0] = point[best];
		if (best != 1 && point[1] && kohoNo[1] != -1 && mstrlen_w(tangoC[1].hyoki) != 1)
			point[1] = point[best];
		/* NOTE: bug: tangoC[1], the word of the second division, for tangoC[2] */
		if (best != 2 && point[2] && kohoNo[2] != -1 && mstrlen_w(tangoC[1].hyoki) != 1)
			point[2] = point[best];
	}
	/* The second division cuts the first phrase after its prefix or its numeral. */
	if (answers[0].affix && len[0] == len[1] && kohoNo[0] != -1 && kohoNo[1] != -1
	    && answers[1].len == answers[0].partLen[KOHOPART_SETTOGO] + answers[0].suusiLen)
		point[0]--;
	if (SepSelSpdUra(point))
		return;

	num = CompareLength(point, longest);
	if (num >= 2) {
		for (i = 0; i < 3; i++) {
			if (kohoNo[i] != -1 && longest[i])
				point[i] = SepSelKakari(i);
			else
				point[i] = 0;
		}
	}
	/* NOTE: bug: koho[-1] is read if a division has no second word */
	if (point[0] == point[1] && longest[0] && longest[1]
	    && (short)(answers[0].partLen[KOHOPART_WORD] + koho[kohoNo[0]].partLen[KOHOPART_WORD])
	        > (short)(answers[1].partLen[KOHOPART_WORD] + koho[kohoNo[1]].partLen[KOHOPART_WORD])
	    && start >= engine->komagireLen && !(answers[0].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU)
	    && !(hinsiC[0][NUM_06] & HINSI6_ALONE_BUNSETU))
		point[0]++;
	else
		; /* the last one of the best divisions is taken */
	if (SepSelEvalModification(point))
		; /* the points have changed */
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		SepSelFukugo(len, point);
	else if (!SepSelFeedBack(point, no, num, longest))
		SepSelEvalException(point, no, num, longest);
	bunNo = SepSelEvaluate(point, no);
}

/* If SepSpdCheck() has said so, takes the first one of the longest divisions. Returns 1 if bunNo is decided. */
int CAnalysis::SepSelSpdUra(short *point)
{
	short i;
	short max;

	if (selLongest) {
		max = point[0];
		for (i = 1; i < 3; i++) {
			if (max < point[i])
				max = point[i];
		}
		for (i = 0; i < 3; i++) {
			if (max > point[i]) {
				point[i] = 0;
				kohoNo[i] = -1;
			}
		}
		for (i = 0; i < 2; i++) {
			if (point[i]) {
				bunNo = i;
				return 1;
			}
		}
		bunNo = i;
		return 1;
	} else if (selLongestFukushi) {
		max = point[0];
		for (i = 1; i < 3; i++) {
			if (max < point[i])
				max = point[i];
		}
		if (max == 0)
			return 0;
		for (i = 0; i < 3; i++) {
			if (max > point[i]) {
				point[i] = 0;
				kohoNo[i] = -1;
			}
		}
		for (i = 0; i < 2; i++) {
			if (point[i]) {
				bunNo = i;
				return 1;
			}
		}
		bunNo = i;
		return 1;
	}
	return 0;
}

/* Which divisions are the longest ones; returns how many. */
int CAnalysis::CompareLength(const short *point, int *longest)
{
	short i;
	short max;
	short num = 0;

	for (i = 1, max = point[0]; i < 3; i++) {
		if (max < point[i])
			max = point[i];
	}
	for (i = 0; i < 3; i++) {
		if (max == point[i]) {
			num++;
			longest[i] = 1;
		} else {
			longest[i] = 0;
		}
	}
	return num;
}

/*
 * Two divisions with the same points, whose phrases both have a prefix or a numeral: the first one is better if its
 * word is longer. Returns 1 if it got a point.
 */
int CAnalysis::SepSelEvalModification(short *point)
{
	if (point[0] == point[1] && answers[0].affix && answers[1].affix
	    && answers[0].partLen[KOHOPART_WORD] > answers[1].partLen[KOHOPART_GOBI]) {
		const short next = answers[1].len + start;

		/* Not if the second one is "ji" and "gensyu" (at ... o'clock sharp). */
		if (!(yomi[next - 2] == KANA_SI && yomi[next - 1] == KANA_DAKUTEN
		        && koho[kohoNo[1]].partLen[KOHOPART_WORD] == 5 && yomi[next] == KANA_KE
		        && yomi[next + 1] == KANA_DAKUTEN && yomi[next + 2] == KANA_N && yomi[next + 3] == KANA_SI
		        && yomi[next + 4] == KANA_SMALL_YU)) {
			point[0]++;
			return 1;
		}
	}
	return 0;
}

/* Whether what was learnt of the words of A and B is good before the particle that follows the phrase of B. */
int CAnalysis::Is_fbjosi(short a, short b)
{
	if (yomi[start + answers[b].len + 1] != KANA_DAKUTEN) {
		switch (yomi[start + answers[b].len]) {
		case KANA_NO:
			if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_NO & hinsiC[b][HINPOS_DIC_MEISHI])
				return 1;
			else
				break;
		case KANA_NI:
			if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_NI & hinsiC[b][HINPOS_DIC_MEISHI])
				return 1;
			else
				break;
		case KANA_TO:
			if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_TO & hinsiC[b][HINPOS_DIC_MEISHI])
				return 1;
			else
				break;
		case KANA_YA:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_YA & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_HA:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_HA & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_MO:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_MO & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_KA:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_KA & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_HE:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_HE & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_TE:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_TE & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		case KANA_TA:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_TA & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		default:
			return 1;
		}
	} else {
		switch (yomi[start + answers[b].len]) {
		case KANA_KA:
			if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_GA & hinsiC[b][HINPOS_DIC_MEISHI])
				return 1;
			else
				break;
		case KANA_TE:
			if (hinsiC[a][HINPOS_DIC_FUKUSHI] & HINSI2_FB_DE & hinsiC[b][HINPOS_DIC_FUKUSHI])
				return 1;
			else
				break;
		default:
			return 1;
		}
	}
	return 0;
}

/* Whether what was learnt of the words of A and B is good for these two divisions. */
int CAnalysis::FeedBackSChk(short a, short b)
{
	unsigned char wordA[FB_YOMI_MAX + 1];
	unsigned char fuzoB[FB_YOMI_MAX + 1]; /* what is attached to the word of B */
	unsigned char str[FB_YOMI_MAX + 1];
	short i;
	short lenA;
	short lenB;

	if (kohoNo[a] == -1 || kohoNo[b] == -1)
		return 1;
	m0string(wordA, FB_YOMI_MAX + 1);
	m0string(fuzoB, FB_YOMI_MAX + 1);
	lenA = koho[kohoNo[a]].len;
	/* lenA is not limited as lenB is; a phrase that is too long for wordA cannot be found in fuzoB. */
	copynum(lenA, &yomi[start + answers[a].len], wordA);
	lenB = koho[kohoNo[b]].len - koho[kohoNo[b]].partLen[KOHOPART_WORD];
	if (lenB >= FB_YOMI_MAX)
		lenB = FB_YOMI_MAX;
	copynum(lenB, &yomi[start + answers[b].len + koho[kohoNo[b]].partLen[KOHOPART_WORD]], fuzoB);
	/* If the whole second phrase of A is a part of what is attached to the second word of B, one bit decides. */
	for (i = 0; lenA + i <= lenB; i++) {
		m0string(str, FB_YOMI_MAX + 1);
		copynum(lenA, &fuzoB[i], str);
		if (ystrcmp(wordA, str) == 1) {
			if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_SAME)
				return 1;
			else
				return 0;
		}
	}
	if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI & hinsiC[b][HINPOS_DIC_MEISHI]
	    || hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI_2 & hinsiC[b][HINPOS_DIC_MEISHI])
		return Is_fbjosi(a, b);
	else if (hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI || hinsiC[b][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI
	    || hinsiC[a][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI_2 || hinsiC[b][HINPOS_DIC_MEISHI] & HINSI1_FB_JOSI_2)
		return 0;
	else
		return 1;
}

int CAnalysis::FeedBackOK(short a, short b)
{
	if (hinsiC[a][NUM_00] & HINSI0_FB_OK_A && hinsiC[b][NUM_00] & HINSI0_FB_OK_B)
		return 1;
	return 0;
}

int CAnalysis::FeedBackNG(short a, short b)
{
	if (hinsiC[a][NUM_00] & HINSI0_FB_NG_A && hinsiC[b][NUM_00] & HINSI0_FB_NG_B)
		return 1;
	return 0;
}

/*
 * Takes away the points of the longest divisions that are not good by what was learnt, or that have a word C when
 * another one gets to the same end with its phrase alone. In most cases `no` keeps its points. Returns 0 if neither
 * decides.
 */
int CAnalysis::SepSelFeedBack(short *point, short no, short num, const int *longest)
{
	if (num == 3) {
		int good[3] = { 0, 0, 0 };
		int i;

		if (kohoNo[0] == -1) {
			point[1] = point[2] = -1;
		} else {
			if (FeedBackOK(0, 1) && FeedBackSChk(0, 1)) {
				point[0] = -1;
				good[1] = 1;
			} else if (FeedBackNG(0, 1) && FeedBackSChk(0, 1)) {
				point[1] = -1;
				good[0] = 1;
				if (answers[0].suusiLen
				    && answers[0].partLen[KOHOPART_WORD] - answers[0].partLen[KOHOPART_SETTOGO]
				            - answers[0].suusiLen
				        > 0)
					point[2] = -1;
			}
			if (FeedBackOK(0, 2) && FeedBackSChk(0, 2)) {
				point[0] = -1;
				good[2] = 1;
			} else if (FeedBackNG(0, 2) && FeedBackSChk(0, 2)) {
				if (no != 2)
					point[2] = -1;
				good[0] = 1;
			}
			if (FeedBackOK(1, 2) && FeedBackSChk(1, 2)) {
				good[2] = 1;
				point[1] = -1;
			} else if (FeedBackNG(1, 2) && FeedBackSChk(1, 2)) {
				good[1] = 1;
				if (no != 2)
					point[2] = -1;
			}
			if (!good[0] && !good[1] && !good[2])
				return 0;
			for (i = 0; i < 3; i++) {
				if (!good[i] && !(i == 2 && i == no))
					point[i] = -1;
			}
		}
	} else if (num == 2) {
		if (!longest[2]) {
			point[2] = -1;
			/* Redundant as written: after kohoNo[0] == -1, the tests that it is not -1; the same below. */
			if (kohoNo[0] != -1 && kohoNo[1] != -1 && FeedBackOK(0, 1)) {
				if (!FeedBackSChk(0, 1))
					return 0;
				point[0] = -1;
			} else if (kohoNo[0] == -1 || (kohoNo[0] != -1 && kohoNo[1] != -1 && FeedBackNG(0, 1))) {
				if (!FeedBackSChk(0, 1))
					return 0;
				if (no != 1)
					point[1] = -1;
			} else if (kohoNo[0] != -1 && kohoNo[1] == -1) {
				point[0] = -1;
			} else {
				return 0;
			}
		} else if (!longest[1]) {
			point[1] = -1;
			if (kohoNo[0] != -1 && kohoNo[2] != -1 && FeedBackOK(0, 2)) {
				if (!FeedBackSChk(0, 2))
					return 0;
				point[0] = -1;
			} else if (kohoNo[0] == -1 || (kohoNo[0] != -1 && kohoNo[2] != -1 && FeedBackNG(0, 2))) {
				if (!FeedBackSChk(0, 2))
					return 0;
				if (no != 2)
					point[2] = -1;
			} else if (kohoNo[0] != -1 && kohoNo[2] == -1) {
				point[0] = -1;
			} else {
				return 0;
			}
		} else if (!longest[0]) { /* redundant as written */
			point[0] = -1;
			if (kohoNo[1] != -1 && kohoNo[2] != -1 && FeedBackOK(1, 2)) {
				if (!FeedBackSChk(1, 2))
					return 0;
				point[1] = -1;
			} else if (kohoNo[1] == -1 || (kohoNo[1] != -1 && kohoNo[2] != -1 && FeedBackNG(1, 2))) {
				if (!FeedBackSChk(1, 2))
					return 0;
				if (no != 2)
					point[2] = -1;
			} else if (kohoNo[1] != -1 && kohoNo[2] == -1) {
				point[1] = -1;
			} else {
				return 0;
			}
		}
	} else if (num == 1) { /* redundant as written */
		return 0;
	}
	return 1;
}

/* Single cases that the points of SepSelKakari() get wrong. */
void CAnalysis::SepSelEvalException(short *point, short no, short num, const int *longest)
{
	if (num == 3) {
		if (kohoNo[0] == -1) { /* redundant as written */
			return;
		} else if (mstrlen_w(tangoB[0].hyoki) >= 3 && mstrlen_w(tangoB[2].hyoki) == 2
		    && mstrlen_w(tangoC[2].hyoki) == 2 && !answers[2].fuzoEnd[0]) {
			const short next = answers[1].len + start;

			/* Four characters in two words of two win, unless just one of the others is much better. */
			if ((point[2] < 2 && point[1] < 2 && point[0] >= 10)
			    || (point[2] < 2 && point[1] >= 10 && point[0] < 2)) {
				;
			} else if (mstrlen_w(tangoB[1].hyoki) == 3 && !answers[1].fuzoEnd[0] && point[1] == 21
			    && !(answers[2].hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI)
			    && koho[kohoNo[1]].partLen[KOHOPART_WORD] == 2 && yomi[next] == KANA_TO
			    && yomi[next + 1] == KANA_U) {
				; /* a noun of three characters and "tou" */
			} else {
				point[0] = point[1] = -1;
			}
		}
	} else if (num == 2) {
		if (!longest[2]) {
			const short next = answers[1].len + start;

			/* A noun with "ha", against a phrase that modifies a noun. */
			if (point[0] == 21 && point[1] == 13 && answers[0].kakari == KAKARI_HA)
				point[0] = -1;
			/* The verbs "uke(ru)" and "suru" after the particle "mo", and not "mouke(ru)" and "mosuru". */
			if (yomi[next] == KANA_MO
			    && answers[0].partLen[KOHOPART_WORD] == answers[1].partLen[KOHOPART_WORD]
			    && answers[0].hinsi[HINPOS_MEISHI] && answers[1].hinsi[HINPOS_MEISHI]
			    && koho[kohoNo[0]].hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI
			    && koho[kohoNo[1]].hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI && answers[0].fuzoNum == 1
			    && ((yomi[next + 1] == KANA_U && yomi[next + 2] == KANA_KE)
			        || (yomi[next + 1] == KANA_SU && yomi[next + 2] == KANA_RU)))
				point[1] = -1;
			/* "hatuka" (the twentieth day) in three characters */
			/* NOTE: bug: yomi[0] for yomi[start] */
			if (answers[0].len == 3 && answers[0].fuzoNum == 0 && mstrlen_w(tangoB[0].hyoki) == 3
			    && yomi[0] == KANA_HA && yomi[1] == KANA_TU && yomi[2] == KANA_KA)
				point[0] = -1;
		} else if (!longest[1]) {
			;
		} else if (!longest[0]) {
			;
		}
	} else if (num == 1) {
		;
	}
}

/*
 * More points for the nouns of a compound word (fukugo): their length and 4 for B or 2 for C, 16 for a proper noun of
 * the kind of fukugoKind, 10 for a first name after a family name; twice as many without attached words. Only the
 * longest divisions keep them; after a family name, those longer than the first phrase of the first division, with 100
 * more.
 */
void CAnalysis::SepSelFukugo(const short *len, short *point)
{
	short i;
	short add[3];
	const KHTBL *kh[3];
	short sei; /* the phrase is a family name (sei), and the word after it, if it is a name, a first name (mei) */

	for (i = 0; i < 3; i++)
		kh[i] = kohoNo[i] != -1 ? &koho[kohoNo[i]] : 0;

	for (i = 0; i < 3; i++) {
		add[i] = 0;
		sei = 0;
		if (answers[i].len && answers[i].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			add[i] += answers[i].len;
			add[i] += 4;
			if (engine->fukugoKind == FUKUGO_JINMEI
			    && answers[i].hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
				add[i] += 16;
				if (answers[i].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI)
					sei = 1;
			} else if (engine->fukugoKind == FUKUGO_CHIMEI
			    && answers[i].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
				add[i] += 16;
			} else if (engine->fukugoKind == FUKUGO_ALL) {
				if (answers[i].hinsi[HINPOS_KOYU]
				    & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
					add[i] += 16;
					if (answers[i].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_SEI)
						sei = 1;
				} else if (answers[i].hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
					add[i] += 16;
				}
			}
		}
		if (kh[i] && kh[i]->len && kh[i]->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			if (answers[i].len - answers[i].partLen[KOHOPART_WORD] == 0)
				add[i] *= 2;
			add[i] += kh[i]->len;
			add[i] += 2;
			if (engine->fukugoKind == FUKUGO_JINMEI
			    && kh[i]->hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
				if (sei && kh[i]->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI)
					add[i] += 10;
				else
					sei = 0;
				add[i] += 16;
			} else if (engine->fukugoKind == FUKUGO_CHIMEI
			    && kh[i]->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
				add[i] += 16;
			} else if (engine->fukugoKind == FUKUGO_ALL) {
				if (kh[i]->hinsi[HINPOS_KOYU]
				    & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)) {
					if (sei && kh[i]->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MEI)
						add[i] += 10;
					else
						sei = 0;
					add[i] += 16;
				} else if (kh[i]->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_CHIMEI) {
					add[i] += 16;
				}
			}
			if (engine->fukugoKind != FUKUGO_CHIMEI && kh[i]->len - kh[i]->partLen[KOHOPART_WORD] == 0)
				add[i] *= 2;
		}
	}

	/* NOTE: bug: sei is that of the third division only, and decides for all three */
	for (i = 0; i < 3; i++) {
		if (sei) {
			if (add[i] && len[i] > answers[0].len)
				add[i] += 100;
			else
				add[i] = 0;
		} else {
			if (len[1] > len[0] || len[2] > len[0])
				add[0] = 0;
			if (len[0] > len[1] || len[2] > len[1])
				add[1] = 0;
			if (len[0] > len[2] || len[1] > len[2])
				add[2] = 0;
		}
	}
	for (i = 0; i < 3; i++)
		point[i] += add[i];
}

/*
 * The division with the most points; of two that are equal, the last one, whose first phrase is shorter. It is `no` if
 * none has points, or if SepSelTatinaoriConfirm() prefers it.
 */
int CAnalysis::SepSelEvaluate(const short *point, short no)
{
	short i;
	short max;
	short best = 0; /* redundant as written */

	for (i = 1, max = point[0]; i < 3; i++) {
		if (max < point[i])
			max = point[i];
	}
	/* 25: a numeral after a numeral */
	if ((!point[0] && !point[1] && !point[2]) || (point[0] == 25 && point[1] == 25)) {
		best = no;
	} else {
		for (i = 2; i >= 0; i--) {
			if (max == point[i]) {
				best = i;
				if (i < no && !SepSelTatinaoriConfirm(i, no))
					best = no;
				break;
			}
		}
	}
	return best;
}

/*
 * While the last decided phrase is analysed again with what was typed after it (tatinaori = recovery): the division
 * that IsTatinaoriRestrict() gives gets as many points as the best one, and those that attach to the phrase what the
 * user took away from it before get none. Returns 1 if a division got more.
 */
int CAnalysis::SepSelFuzoTatinaori(short *point, short no)
{
	short i;
	short restrictNo;
	int changed = 0;

	restrictNo = IsTatinaoriRestrict(point, no);
	if (restrictNo > 0) {
		for (i = 0; i < 3; i++) {
			if (i != restrictNo && point[restrictNo] < point[i]) {
				point[restrictNo] = point[i];
				changed = 1;
			}
		}
	}
	for (i = 0; i < 2; i++) {
		/* There must be another division. */
		if (i == 0) {
			if (!(point[0] && ((point[1] && kohoNo[1] != -1) || (point[2] && kohoNo[2] != -1))))
				continue;
		} else if (i == 1) { /* redundant as written */
			if (!(point[1] && point[2] && kohoNo[2] != -1))
				continue;
		}
		if (answers[i].len && kohoNo[i] != -1 && start + answers[i].len - 1 >= engine->komagireLen
		    && SearchFuzoOut(&yomi[start], answers[i].len + start - engine->komagireLen, &answers[i],
		        &koho[kohoNo[i]]))
			point[i] = 0;
	}
	return changed;
}

/*
 * The division, from 1, that leaves the decided phrase as it is, if what the first division attaches to it is more
 * likely the beginning of a word; 0 if there is none.
 */
int CAnalysis::IsTatinaoriRestrict(const short *point, short no)
{
	short i;
	short max;

	if (point[0] == 0) /* redundant as written */
		return 0;
	/* The test of `start` is redundant as written. */
	if (answers[0].len < 2 || start >= engine->komagireLen || (kohoNo[1] == -1 && kohoNo[2] == -1))
		return 0;
	max = point[0];
	for (i = 1; i < 3; i++) {
		if (max < point[i])
			max = point[i];
	}
	if (yomiEnd <= start + max)
		return 0;

	/* Not if the longest division ends at a sign or before a fixed character: these divide the reading anyway. */
	const unsigned char last = yomi[start + max - 1];
	const unsigned char next = yomi[start + max];

	if (yomiAttr[start + max] & YOMI_FIXED)
		return 0;
	for (i = 0; i < MITTABL2_KOSU; i++) {
		if (last == MitTabl2_Kuten[i] || next == MitTabl2_Kuten[i])
			return 0;
	}
	for (i = 0; i < MITTABL1_KOSU; i++) {
		if (next == MitTabl1[i])
			return 0;
	}
	for (i = 0; i < MITTABL3_KOSU; i++) {
		if (next == MitTabl3[i])
			return 0;
	}
	if (!answers[0].len) /* redundant as written */
		return 0;

	/* What the first division attaches to the decided phrase. */
	const short fuzoLen = answers[0].len + start - engine->komagireLen;
	const unsigned char *const fuzo = yomi + engine->komagireLen;

	/* A numeral and its counter; the test of the length is redundant as written. */
	if (no > 0 && answers[no].len && answers[no].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI
	    && koho[kohoNo[no]].hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
		return no;
	if (fuzoLen == 1) {
		if (engine->komagireLen != start + answers[1].len)
			return 0;
		if (*fuzo == KANA_TO || *fuzo == KANA_SI || *fuzo == KANA_KA || *fuzo == KANA_NI || *fuzo == KANA_YA
		    || *fuzo == KANA_HE) {
			return 1;
		} else if (*fuzo == KANA_MO) {
			if (engine->komagirePreKakari == KAKARI_RENYOU)
				return 1;
		} else if (*fuzo == KANA_HA) {
			if (answers[0].len - answers[0].partLen[KOHOPART_GOBI] == 1
			    && (answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
			        || answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
				return 0;
			return 1;
		}
	} else if (fuzoLen == 2) {
		/* "tono", "da", "ga", "tai" */
		if ((fuzo[0] == KANA_TO && fuzo[1] == KANA_NO) || (fuzo[0] == KANA_TA && fuzo[1] == KANA_DAKUTEN)
		    || (fuzo[0] == KANA_KA && fuzo[1] == KANA_DAKUTEN) || (fuzo[0] == KANA_TA && fuzo[1] == KANA_I)) {
			if (engine->komagireLen == start + answers[1].len)
				return 1;
			else if (engine->komagireLen == start + answers[2].len)
				return 2;
		}
	}
	return 0;
}

/*
 * Whether the division `no` wins against `other`. It does not if the first phrase of `other` does not go beyond the
 * decided one, and what `no` attaches to this is more likely the beginning of a word.
 */
int CAnalysis::SepSelTatinaoriConfirm(short no, short other)
{
	/* NOTE: bug: kh is koho[-1] if there is no second word: its lengths are bytes of answers[1].hinsi */
	const KHTBL *const kh = &koho[kohoNo[no]];
	const KHTBL *const khOther = &koho[kohoNo[other]];

	if (start + answers[other].len - 1 >= engine->komagireLen)
		return 1;
	if (answers[no].len + kh->len == answers[other].len + khOther->len) {
		const short addLen = answers[no].len + start - engine->komagireLen;
		const unsigned char *const add = yomi + engine->komagireLen;
		const short fuzoLen = answers[no].len - answers[no].partLen[KOHOPART_GOBI];
		const int sameFuzo =
		    kh->len - kh->partLen[KOHOPART_GOBI] == khOther->len - khOther->partLen[KOHOPART_GOBI];

		if (addLen == 1) {
			if (addLen == answers[no].partLen[KOHOPART_GOBI] - answers[no].partLen[KOHOPART_WORD]
			    && answers[no].hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI)
				return 0;
			if (*add == KANA_TO) {
				if (engine->komagirePreKakari == KAKARI_RENYOU)
					return 0;
				else if (fuzoLen - addLen > 0 && add[-1] == KANA_MO)
					return 0;
			} else if (*add == KANA_TE) {
				if (kh->partLen[KOHOPART_WORD] == 1 && kh->len >= 2 && add[1] == KANA_SU
				    && add[2] == KANA_TO)
					return 0;
				else if (sameFuzo)
					return 0;
			} else if (*add == KANA_NI && sameFuzo) {
				return 0;
			} else if (*add == KANA_HA && engine->komagirePreKakari == KAKARI_RENYOU) {
				return 1; /* redundant as written */
			}
		} else if (addLen == 2 && add[1] == KANA_DAKUTEN) {
			if (*add == KANA_TA && sameFuzo)
				return 0;
			else if (*add == KANA_TE && sameFuzo)
				return 0;
			else if (*add == KANA_KA && sameFuzo)
				return 0;
		}
	}
	return 1;
}

/*
 * The points of a division: how well the phrase B goes with the word C after it (hinsi). What B is gives the base:
 *   25      a numeral before a numeral
 *   20, 21  a noun before its suffix; a suffix or a counter before a short noun; a noun with "ha"
 *   10-15   what modifies a noun (13) or a predicate (10) before one; an adverb (14); a conjunction (12); two nouns
 *           (11)
 *   8       a prefix before a noun
 *   2-5     what seldom goes together
 * Some words, known by their reading, have other points. Then these are lowered for a word of one character, a prefix
 * or a numeral, a counter without its numeral, "ka" at the end of B, and by 10 for a C that is not taken for a noun;
 * raised by 9 or 10 for some nouns, and for a word that is not taken for a noun, before a predicate with nothing
 * attached. The result is never less than 0.
 */
int CAnalysis::SepSelKakari(short no)
{
	register short point = 0; /* redundant as written */
	short affixUsed = 0; /* always 0: the tests of it are redundant as written */
	const short lenB = mstrlen_w(tangoB[no].hyoki);
	const short lenC = mstrlen_w(tangoC[no].hyoki);
	unsigned char *const hinsi = hinsiC[no];

	kohoCur = kohoNo[no];

	const KHTBL *const kh = &koho[kohoCur];
	const ANSTBL *const ans = &answers[no];
	const short kakari = ans->kakari;
	const short next = ans->len + start;

	if (kakari == KAKARI_SUUSI && hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
		point = 25;
	} else if (kakari == KAKARI_RENTAI
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		if (ans->fuzoEnd[1]) {
			point = 3;
		} else if ((ans->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN || ans->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)
		    && ans->fuzoNum == 1 && ans->len - ans->partLen[KOHOPART_GOBI] >= 3) {
			point = 5;
		} else if ((ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
		               || ans->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI)
		    && !ans->fuzoEnd[1] /* redundant as written */
		    && ans->fuzoEnd[0] - ans->partLen[KOHOPART_GOBI] == 2) {
			point = 5;
		} else if ((short)(ans->len - ans->partLen[KOHOPART_GOBI]) >= 3) {
			point = 11;
		} else if (ans->len - ans->partLen[KOHOPART_GOBI] >= 2 && kh->partLen[KOHOPART_WORD] == 3
		    && yomi[next] == KANA_TO && yomi[next + 1] == KANA_NA && yomi[next + 2] == KANA_I) { /* "tonai" */
			point = 5;
		} else {
			point = 13;
		}
	} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI
	    && ((!ans->fuzoEnd[0] && !(ans->hinsi[NUM_00] & HINSI0_TAIL_LEN))
	        || (ans->len - ans->partLen[KOHOPART_WORD] == 1
	            && (yomi[next - 1] == KANA_TO || yomi[next - 1] == KANA_NI)))) {
		if (no == 0 && ans->len == ans->partLen[KOHOPART_WORD] && yomi[next - 2] == KANA_WO
		    && yomi[next - 1] == KANA_KA)
			point = 9;
		else if (no == 1 && yomi[next] == KANA_NI && yomi[next + 1] != KANA_N && yomi[next + 1] != KANA_CHOON)
			point = 9;
		else
			point = 14;
	} else if ((kakari == KAKARI_RENYOU || kakari == KAKARI_RENYOU_JOSI || kakari == KAKARI_TO)
	    && (hinsi[HINPOS_DOSHI] || hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)) {
		if (hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && lenC == 1)
			point = 2;
		else if (no == 2 && lenB >= 2
		    && (ans->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
		        || (ans->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && yomi[next - 1] == KANA_SI))
		    && kh->len >= 3 && yomi[next] == KANA_YO && yomi[next + 1] == KANA_U)
			point = 9;
		else if (lenC == 1 && hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && kh->len == 2 && yomi[next - 1] == KANA_NI
		    && yomi[next] == KANA_O && yomi[next + 1] == KANA_KU) /* "ni oku" */
			point = 12;
		else
			point = 10;
	} else if ((kakari == KAKARI_SETSUBIGO || kakari == KAKARI_JOSUUSI)
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) && lenC < 3) {
		if (lenC == 1 && yomi[next] == KANA_KA && yomi[next + 1] == KANA_DAKUTEN
		    && kh->partLen[KOHOPART_WORD] == 2)
			point = 2;
		else
			point = 20;
	} else if (kakari == KAKARI_MEISHI && !kh->affix && hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO) {
		point = 21;
	} else if (kakari == KAKARI_SETTOGO
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		if (start < engine->komagireLen && hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
			point = 11;
		else
			point = 8;
	} else if ((kakari == KAKARI_MEISHI || kakari == KAKARI_MEISHI_2 || kakari == KAKARI_SUUSI)
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		if (no > 0 && mstrlen_w(tangoB[0].hyoki) == 3 && lenB == 2 && answers[0].kakari == KAKARI_MEISHI
		    && answers[0].hinsi[NUM_00] & HINSI0_TAIL_LEN)
			point = 21;
		else if (lenC == 1 && yomi[next] == KANA_KA && yomi[next + 1] == KANA_DAKUTEN
		    && kh->partLen[KOHOPART_WORD] == 2)
			point = 2;
		else if (lenB == 2 && lenC == 1)
			point = 5;
		else if (lenC == 3 && no == 1 && yomi[next] == KANA_TE && yomi[next + 1] == KANA_DAKUTEN
		    && kh->partLen[KOHOPART_WORD] == 5)
			point = 2;
		else
			point = 11;
	} else if (kakari == KAKARI_HA && !(hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)
	    && !(hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI))
	    && !(lenC < 2 && kh->len == kh->partLen[KOHOPART_WORD])) {
		point = 21;
	} else if (ans->len - ans->partLen[KOHOPART_GOBI] >= 3 && ans->fuzoNum < 3 && yomi[next - 3] == KANA_TA
	    && yomi[next - 2] == KANA_DAKUTEN && yomi[next - 1] == KANA_KE) { /* "dake" */
		point = 5;
	} else if (kakari == KAKARI_DOKURITU) {
		if (ans->len == 4 && ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI && yomi[next - 4] == KANA_O
		    && yomi[next - 3] == KANA_YO && yomi[next - 2] == KANA_HI
		    && yomi[next - 1] == KANA_DAKUTEN) /* "oyobi" */
			point = 15;
		else
			point = 12;
	} else if (kakari != KAKARI_RENTAI && kakari != KAKARI_RENYOU_JOSI
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)) {
		if (ans->len - ans->partLen[KOHOPART_WORD] == 1 && yomi[next - 1] == KANA_TO && yomi[next] == KANA_KA
		    && yomi[next + 1] != KANA_DAKUTEN)
			point = 3;
		else
			point = 2;
	} else if ((kakari == KAKARI_MEISHI || kakari == KAKARI_MEISHI_2) && hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
		if (yomi[next] == KANA_MO)
			point = 2;
		else
			point = 5;
	} else if (no == 1 && kakari != KAKARI_MEISHI && kakari != KAKARI_MEISHI_2 && yomi[next - 2] == KANA_TA
	    && yomi[next - 1] == KANA_DAKUTEN && yomi[next] != KANA_TO) {
		point = 2;
	} else {
		point = 3;
	}

	if (lenB < 2 && ans->len == ans->partLen[KOHOPART_WORD] && point != 21)
		point--;
	/* C is a single character with nothing attached, or it is "su" and a sign, after "de": "desu." */
	/* NOTE: bug: engine->yomi for yomi, which begins before it while a decided phrase is analysed again */
	/* NOTE: bug: koho[kohoNo[1]] is koho[-1] if the second division has no second word */
	if (no == 0 && lenC == 1 && affixUsed == 0 && point < 13
	    && (kh->len - kh->partLen[KOHOPART_WORD] == 0
	        || (kh->len - kh->partLen[KOHOPART_WORD] == 1 && engine->yomi[next] == KANA_SU
	            && engine->yomi[next + 1] < KANA_WO && ans->len >= 2 && engine->yomi[next - 1] == KANA_DAKUTEN
	            && engine->yomi[next - 2] == KANA_TE))
	    && !(hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) && !koho[kohoNo[1]].affix)
		point -= 10;
	if (ans->affix || kh->affix) {
		if (ans->affix && kh->affix)
			point = 0;
		else if (ans->affix & AFFIX_SUUSI || kh->affix & AFFIX_SUUSI)
			point = 1;
		else
			point -= 5;
		if (kh->affix)
			hinsi[NUM_00] &= ~HINSI0_FB_MASK; /* what was learnt does not count for it: SepSelFeedBack() */
		affixUsed = 0; /* redundant as written */
	}
	if (start < engine->komagireLen && ans->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI)
		point = 1;
	/* A counter needs a numeral. */
	if (!affixUsed && !kh->affix && hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI
	    && !(hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)) {
		if (start >= engine->komagireLen)
			point = 0;
		else if (!(ans->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
			point = 0;
	}
	/* C is a noun with "tte". */
	if (!affixUsed && point > 0 && kh->len - kh->partLen[KOHOPART_WORD] >= 2
	    && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
	    && yomi[next + kh->partLen[KOHOPART_WORD]] == KANA_SMALL_TU
	    && yomi[next + kh->partLen[KOHOPART_WORD] + 1] == KANA_TE)
		point = 1;
	if (no == 1 && yomi[next] == KANA_NI && yomi[next + 1] == KANA_TI && yomi[next + 2] == KANA_SMALL_YO
	    && yomi[next + 3] == KANA_U) /* "nityou" */
		point = 1;
	if (hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI || kakari == KAKARI_TANKANJI)
		point--;
	if (ans->len - ans->partLen[KOHOPART_GOBI] == 1 && yomi[next - 1] == KANA_KA)
		point -= 2;
	if (hinsi[NUM_04] & HINSI4_NOT_MEISHI) {
		if (kh->len >= 2 && yomi[next] == KANA_YO
		    && yomi[next + 1] == KANA_RI) { /* "yori", not after "iu" and "womo" */
			if (ans->len >= 2
			    && ((yomi[next - 1] == KANA_U && yomi[next - 2] == KANA_I)
			        || (yomi[next - 1] == KANA_MO && yomi[next - 2] == KANA_WO)))
				point--;
			else
				point++;
		} else {
			point -= 10;
		}
	} else if (ans->hinsi[NUM_04] & HINSI4_NOT_MEISHI && !ans->fuzoEnd[0]
	    && (hinsi[HINPOS_DOSHI] || hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)) {
		point += 10;
	}
	if (ans->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_BEFORE_YOGEN && ans->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
	    && !ans->fuzoEnd[0] && (hinsi[HINPOS_DOSHI] || hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO))
		point += 9;
	if (point < 0)
		point = 0;
	return point;
}
