/*
 * CAnalysis: the shortcuts (spd = speed) of the separation into phrases. Of the three divisions of the reading, the
 * first one begins with the longest phrase; if it is likely to be the good one, the other two are not examined.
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

/* Empties the second division and the third one if they are not to be examined. */
void CAnalysis::SepSpdMain()
{
	unsigned char c;

	if (start + answers[0].len - 1 < engine->komagireLen) {
		answers[1].len = 0;
		answers[2].len = 0;
		return;
	}
	if (engine->henkanMode != HENKANMODE_FUKUGO && (SepSpdCheck() == 1 || answers[0].len == answers[1].len)) {
		answers[1].len = 0;
		answers[2].len = 0;
		return;
	}
	c = *(yomi + (start + answers[0].len) - 1);
	if (IS_KUTOUTEN(c) || c == ' ') {
		answers[1].len = 0;
		answers[2].len = 0;
		return;
	}
}

/*
 * Whether the first division, the phrase answers[0] and the word koho[kohoNo[0]] after it, is good. If it is not, it
 * can set selLongest or selLongestFukushi: the longest one of the three is good.
 */
int CAnalysis::SepSpdCheck()
{
	unsigned char kakari;
	register short next; /* where the next phrase begins */
	int fukushi = 0;     /* the second division begins with an adverb, or a word that modifies a noun, alone */

	selLongest = 0;
	selLongestFukushi = 0;
	const int komagire = start < engine->komagireLen;
	if ((hinsiC[0][HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI
	    || (hinsiC[0][HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_KATA
	    || (hinsiC[0][HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_HIRA || kohoNo[0] == -1)
		return 0;
	if (hinsiC[0][NUM_00] & HINSI0_FB_OK_A)
		return 0;
	if (answers[0].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU || hinsiC[0][NUM_06] & HINSI6_ALONE_BUNSETU
	    || answers[1].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU)
		return 0;
	/* The next word is a single character, with nothing attached or with a prefix or a numeral. */
	if (mstrlen_w(tangoC[0].hyoki) == 1
	    && (koho[kohoNo[0]].len - koho[kohoNo[0]].partLen[KOHOPART_WORD] == 0 || koho[kohoNo[0]].affix))
		return 0;
	kakari = answers[0].kakari;
	next = answers[0].len + start;
	if (answers[1].len == answers[1].partLen[KOHOPART_WORD] && answers[1].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
		fukushi = 1;
	if (answers[1].len == answers[1].partLen[KOHOPART_WORD] && answers[1].hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI)
		fukushi = 1;

	/* The first phrase goes with a noun, and the next word is one. */
	if (kakari == KAKARI_RENTAI
	    && (hinsiC[0][HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU || hinsiC[0][HINPOS_MEISHI] & ANLHIN_SUSHI)
	    && mstrlen_w(tangoC[0].hyoki) >= 2) {
		if (answers[0].fuzoEnd[0]) {
			/* "no" before "u", or "bi" or "riko" after the attached words */
			if (yomi[next - 1] == KANA_NO && yomi[next] == KANA_U)
				return 0;
			else if (yomi[next] == KANA_HI && yomi[next + 1] == KANA_DAKUTEN)
				return 0;
			else if (yomi[next] == KANA_RI && yomi[next + 1] == KANA_KO)
				return 0;
			else if (answers[0].fuzoEnd[1])
				return 0;
			else if (yomi[next - 1] == KANA_RU || yomi[next - 1] == KANA_I)
				return 0;
		} else if ((answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		               || answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
		    && yomi[next - 1] == KANA_NA && yomi[next] == KANA_SA && yomi[next + 1] == KANA_SO
		    && yomi[next + 2] == KANA_U) { /* "nasasou" */
			return 0;
		} else if (answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI && answers[0].partLen[KOHOPART_WORD] >= 4
		    && yomi[next - 1] == KANA_NO) {
			return 0;
		} else if (yomi[next - 3] == KANA_KO && yomi[next - 2] == KANA_NO && yomi[next - 1] == KANA_MU) {
			selLongest = 1; /* "konomu" */
			return 0;
		} else if (yomi[next - 1] == KANA_NA && answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) {
			selLongest = 1;
			return 0;
		}
		if (komagire)
			return 0;
		if (fukushi) {
			selLongestFukushi = 1;
			return 0;
		}
		return 1;
	}

	/* It goes with a predicate, and the next word is one. */
	if ((kakari == KAKARI_RENYOU || (kakari == KAKARI_RENYOU_JOSI && !answers[0].fuzoEnd[1]))
	    && koho[kohoNo[0]].len >= 3
	    && (hinsiC[0][HINPOS_DOSHI] & ANLHIN_GODAN || hinsiC[0][HINPOS_DOSHI] & ANLHIN_ICHIDAN
	        || hinsiC[0][HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)
	        || hinsiC[0][HINPOS_FUKUSHI] & ANLHIN_KEIDO)) {
		if (koho[kohoNo[0]].partLen[KOHOPART_WORD] == 1 && yomi[next] == KANA_KI) {
			return 0;
		} else if (kakari == KAKARI_RENYOU_JOSI && yomi[next - 1] == KANA_HE) {
			return 0;
		} else if (answers[0].hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && yomi[next - 1] == KANA_SI) {
			return 0;
		} else if (answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI && answers[0].len == 4
		    && yomi[next - 4] == KANA_TO && yomi[next - 3] == KANA_DAKUTEN && yomi[next - 2] == KANA_U
		    && yomi[next - 1] == KANA_KA) { /* "douka" */
			return 0;
		} else if (answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		    && answers[0].len - answers[0].partLen[KOHOPART_WORD] == 2 && yomiEnd >= next + 3
		    && yomi[next - 2] == KANA_KA && yomi[next - 1] == KANA_DAKUTEN && yomi[next] == KANA_I
		    && yomi[next + 1] == KANA_YO && yomi[next + 2] == KANA_U /* "ga iyou" */
		    && !(answers[0].hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA))) {
			return 0;
		} else if (answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI
		    && answers[0].hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_BEFORE_YOGEN
		    && answers[0].len - answers[0].partLen[KOHOPART_WORD] < 3 && yomi[next - 1] != KANA_NI) {
			return 0;
		} else if (answers[1].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI && yomi[next - 1] == KANA_NI) {
			return 0;
		} else if (answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI && answers[0].partLen[KOHOPART_WORD] == 4
		    && yomi[next - 1] == KANA_KA) {
			return 0;
		} else if (kakari == KAKARI_RENYOU && yomi[next - 2] == KANA_NO && yomi[next - 1] == KANA_NI
		    && answers[0].fuzoNum >= 2) {
			return 0;
		} else if (kakari == KAKARI_RENYOU && yomi[next - 1] == KANA_NI && yomi[next] == KANA_KA
		    && yomi[next + 1] == KANA_I) {
			return 0;
		} else if (kakari == KAKARI_RENYOU && answers[0].len - answers[0].partLen[KOHOPART_WORD] >= 3
		    && *(yomi + (start + answers[0].partLen[KOHOPART_WORD])) == KANA_KA
		    && *(yomi + (start + answers[0].partLen[KOHOPART_WORD]) + 1) == KANA_DAKUTEN) {
			return 0;
		} else if (answers[0].hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI && yomi[next - 1] == KANA_TE) {
			selLongest = 1;
			return 0;
		} else {
			if (komagire)
				return 0;
			if (fukushi) {
				selLongestFukushi = 1;
				return 0;
			}
			return 1;
		}
	} else if (kakari == KAKARI_DOKURITU && !(answers[0].hinsi[NUM_00] & HINSI0_TAIL_LEN)) {
		if (answers[0].hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI && yomi[next - 1] == KANA_HA) {
			selLongest = 1;
			return 0;
		}
		if (fukushi) {
			selLongestFukushi = 1;
			return 0;
		}
		return 1;
	} else {
		return 0;
	}
}

/*
 * Whether a third division is to be looked for, too: the phrase of the second one is one of those that are often wrong,
 * by its parts of speech or by what it begins or ends with.
 */
int CAnalysis::SepSpdUra2Chk()
{
	unsigned char c0, c1, c2, c3, c4, c5; /* the first characters */
	unsigned char *next;

	if (start + answers[1].len - 1 < engine->komagireLen)
		return 0;
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		return 1;
	/* The tests of hinsiC[0], that is in answers[0], and of answers[2], still empty, are redundant as written. */
	/* NOTE: bug: hinsiC[1] is not that of answers[1], but what is left from the round before */
	if (answers[0].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU || hinsiC[0][NUM_06] & HINSI6_ALONE_BUNSETU
	    || answers[1].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU || hinsiC[1][NUM_06] & HINSI6_ALONE_BUNSETU
	    || answers[2].hinsi[NUM_06] & HINSI6_ALONE_BUNSETU)
		return 0;
	c0 = *(yomi + start);
	c1 = *(yomi + start + 1);
	c2 = *(yomi + start + 2);
	c3 = *(yomi + start + 3);
	c4 = *(yomi + start + 4);
	c5 = *(yomi + start + 5);
	next = &yomi[start + answers[1].len];
	if (mstrlen_w(tangoB[0].hyoki) == 3
	    && (mstrlen_w(tangoB[1].hyoki) != 2 || answers[1].len != answers[1].partLen[KOHOPART_WORD])) {
		return 1;
	} else if (answers[0].hinsi[NUM_00] & HINSI0_TAIL_LEN || answers[1].hinsi[NUM_00] & HINSI0_TAIL_LEN) {
		return 1;
	} else if (answers[0].affix) {
		return 1;
	} else if (answers[0].fuzoEnd[2] && answers[1].fuzoEnd[1]) {
		return 1;
	} else if (answers[0].len - answers[0].partLen[KOHOPART_WORD] == 2
	    && *(yomi + (start + answers[0].partLen[KOHOPART_WORD])) == KANA_NI
	    && *(yomi + (start + answers[0].partLen[KOHOPART_WORD]) + 1) == KANA_TE) { /* "nite" */
		return 1;
	} else if (answers[1].len - answers[1].partLen[KOHOPART_WORD] == 1
	    && answers[1].hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) {
		return 1;
	} else if (answers[1].len >= 4 && c0 == KANA_TO && c1 == KANA_DAKUTEN && c2 == KANA_U) { /* "dou" */
		return 1;
	} else if (answers[1].len >= 3 && (c0 == KANA_KO || c0 == KANA_SO)
	    && (c1 == KANA_U || c1 == KANA_NO)) { /* "kou", "sou", "kono", "sono" */
		return 1;
	} else if (answers[1].len >= 3 && c0 == KANA_MO && c1 == KANA_U) { /* "mou" */
		return 1;
	} else if (answers[1].len == 3 && yomiEnd >= start + 5 && c0 == KANA_A && c1 == KANA_RU && c2 == KANA_KI
	    && c3 == KANA_NO && c4 == KANA_U) { /* "arukinou" */
		return 1;
	} else if (answers[1].len == 3 && yomiEnd >= start + 6 && c0 == KANA_YO && c1 == KANA_KU && c2 == KANA_SI
	    && c3 == KANA_YO && c4 == KANA_U && (c5 == KANA_SA || c5 == KANA_SI || c5 == KANA_SU)) { /* "yokusiyou" */
		return 1;
	} else if (answers[1].len == 3 && yomiEnd >= start + 6 && c0 == KANA_TO && c1 == KANA_U && c2 == KANA_TE
	    && c3 == KANA_KI && c4 == KANA_SE) { /* "toutekise" */
		return 1;
	} else if (answers[1].len == 3 && yomiEnd >= start + 4 && c0 == KANA_MI && c1 == KANA_TE && c2 == KANA_I
	    && c3 == KANA_KI) { /* "miteiki" */
		return 1;
	} else if (answers[1].len >= 3 && yomiEnd >= start + answers[1].len + 2 && next[-2] == KANA_TA
	    && next[-1] == KANA_DAKUTEN && next[0] == KANA_TO && next[1] == KANA_U) { /* "datou" */
		return 1;
	} else if (answers[1].len >= 2 && yomiEnd >= start + answers[1].len + 2 && next[-1] == KANA_NO
	    && next[0] == KANA_MI && next[1] == KANA_MA) { /* "nomima" */
		return 1;
	} else if (answers[1].len >= 2 && yomiEnd >= start + answers[1].len + 2 && next[-1] == KANA_TO
	    && next[0] == KANA_MO) { /* "tomo" */
		return 1;
	} else if (answers[1].len >= 2 && yomiEnd >= start + answers[1].len + 2 && next[-1] == KANA_MO
	    && next[0] == KANA_TO) { /* "moto" */
		return 1;
	} else if (answers[1].len >= 3 && c0 == KANA_MO && c1 == KANA_SI) { /* "mosi" */
		return 1;
	} else if (answers[1].len >= 2 && answers[1].len - answers[1].partLen[KOHOPART_WORD] == 1
	    && answers[1].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
		if (next[-1] == KANA_KA && next[0] != KANA_RA && next[0] != KANA_SI)
			return 1;
	} else if (answers[1].len >= 2 && yomiEnd >= start + answers[1].len + 2 && next[-1] == KANA_KA
	    && next[0] == KANA_NO) { /* "kano" */
		return 1;
	} else if (answers[1].len >= 3 && c0 == KANA_KA && c1 == KANA_KU) { /* "kaku" */
		return 1;
	} else if (answers[1].len >= 2 && answers[1].len - answers[1].partLen[KOHOPART_GOBI] == 1
	    && answers[1].hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI) {
		if (next[-1] == KANA_SI || next[-1] == KANA_U)
			return 0;
		else
			return 1;
	} else if (answers[1].len >= 2 && yomiEnd >= start + answers[1].len + 2 && next[-1] == KANA_TA
	    && next[0] == KANA_I && next[1] != KANA_HI) { /* "tai" */
		return 1;
	} else if (answers[1].len >= 3 && c0 == KANA_YO && c1 == KANA_KU && c2 != KANA_NA) { /* "yoku" */
		return 1;
	} else if (answers[1].len >= 4 && next[-3] == KANA_TE && next[-2] == KANA_DAKUTEN && next[-1] == KANA_KI
	    && answers[1].fuzoNum) { /* "deki" */
		return 1;
	} else if (answers[1].len == 3 && c0 == KANA_SI && c1 == KANA_N && mstrlen_w(tangoB[0].hyoki) == 2
	    && answers[0].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) { /* "sin" */
		return 1;
	}
	if (answers[1].len == 4 && c0 == KANA_SE && c1 == KANA_DAKUTEN && c2 == KANA_N /* "zen" */
	    && mstrlen_w(tangoB[0].hyoki) < 3 && answers[0].len - answers[0].partLen[KOHOPART_WORD] < 3
	    && answers[0].kakari == KAKARI_NONE)
		return 1;
	if (start < engine->komagireLen)
		return 1;
	return 0;
}
