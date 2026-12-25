/*
 * CAnalysis: the second candidate of the first phrase (ura = the other side), a shorter one. For most of the phrases it
 * is the best one that is shorter than the word chosen; for some readings that are often divided wrongly, one of the
 * length that is given here.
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

/*
 * Looks for the second candidate of the first phrase, or for the third one: its number is left in kohoNoUra. num: how
 * many there are already, 1 or 2; kinshi: what ParaKinshiSet() gives for the phrase.
 */
void CAnalysis::ParaUraGet(short kinshi, short num)
{
	kohoNoUra = -1;
	if (!(engine->paraMode == PARAMODE_KUGIRI
	        || (engine->paraMode == PARAMODE_ALL && start + answers[0].len == yomiEnd))) {
		answerPos = 0;
		kohoTop = (answerNum - 1) * KOHO_GROUP;
		kohoEnd = kohoTop + KOHO_GROUP;
		UraPick(kinshi, num);
	}
}

/*
 * The new candidate is shorter than `len`: the length of the last one that was found, or less if the reading is one of
 * those that are often divided wrongly.
 */
void CAnalysis::UraPick(short kinshi, short num)
{
	short pos;
	short pos2;
	short tailLen; /* the characters at the end of the first word that can be left out */
	short wordLen;
	unsigned char c;
	unsigned char c1;
	unsigned char c2;
	unsigned char c3;
	short defaultLen;
	register short len;
	register short diff;

	if (kohoNo[0] != -1) {
		uraSearch = 1;
		len = answers[num - 1].partLen[KOHOPART_WORD] ? answers[num - 1].len : PICKLEN_ANY;
		if (len == PICKLEN_ANY && koho[kohoNo[0]].len >= 2)
			len = koho[kohoNo[0]].len;
		defaultLen = len;

		/*
		 * The character after the candidate and the last three of it: "ka no | u", "no mi to | o", "no mo to",
		 * "ka ga | ku".
		 */
		c = c1 = c2 = c3 = 0;
		pos = start + koho[kohoNo[0]].len;
		if (pos >= 0) /* redundant as written */
			c = yomi[pos];
		if (pos >= 1)
			c1 = yomi[pos - 1];
		if (pos >= 2)
			c2 = yomi[pos - 2];
		if (pos >= 3)
			c3 = yomi[pos - 3];
		diff = koho[kohoNo[0]].len - koho[kohoNo[0]].partLen[KOHOPART_WORD];
		if ((diff >= 2 && c2 == KANA_KA && c1 == KANA_NO && c == KANA_U)
		    || (diff >= 3 && c3 == KANA_NO && c2 == KANA_MI && c1 == KANA_TO && c == KANA_O)
		    || (c3 == KANA_NO && c2 == KANA_MO && c1 == KANA_TO))
			len--;
		else if (diff >= 3 && c3 == KANA_KA && c2 == KANA_KA && c1 == KANA_DAKUTEN && c == KANA_KU)
			len -= 2;

		if (num == 2 && len >= 2) {
			if (len == PICKLEN_ANY) /* redundant as written: num is 2 above too */
				len = answers[1].partLen[KOHOPART_WORD] ? answers[1].len : PICKLEN_ANY;
			defaultLen = len;
			diff = answers[0].partLen[KOHOPART_WORD] - answers[1].len;
			wordLen = answers[0].partLen[KOHOPART_WORD];
			tailLen = hinsiC[0][NUM_00] & HINSI0_TAIL_LEN;
			if (diff >= 0 && diff < tailLen)
				len = wordLen - (tailLen - 1);

			if (engine->henkanMode == HENKANMODE_FUKUGO && engine->fukugoKind == FUKUGO_JINMEI) {
				/*
				 * The phrase ends with what a given name can begin with, and is cut before it:
				 * "taka(tosi)", "moto", "tomo", "tada", "yosi", "kuni", "masa", "taka".
				 */
				pos = start + answers[0].len;
				pos2 = start + answers[1].len;
				if (answers[0].len >= 5 && yomi[pos - 3] == KANA_TA && yomi[pos - 2] == KANA_KA
				    && yomi[pos - 1] == KANA_TO && yomi[pos] == KANA_SI) {
					len--;
				} else if ((answers[1].len >= 4 && yomi[pos2 - 3] != KANA_NO
				               && yomi[pos2 - 2] == KANA_MO && yomi[pos2 - 1] == KANA_TO
				               && yomi[pos2] != KANA_MO)
				    || (yomi[pos2 - 2] == KANA_TO && yomi[pos2 - 1] == KANA_MO
				        && yomi[pos2] != KANA_TO)) {
					len--;
				} else if (answers[1].len >= 4 && yomi[pos2 - 3] == KANA_TA && yomi[pos2 - 2] == KANA_TA
				    && yomi[pos2 - 1] == KANA_DAKUTEN) {
					len -= 2;
				} else if ((answers[1].len >= 4 && yomi[pos2 - 2] == KANA_YO
				               && yomi[pos2 - 1] == KANA_SI)
				    || (yomi[pos2 - 2] == KANA_KU && yomi[pos2 - 1] == KANA_NI)
				    || (yomi[pos2 - 2] == KANA_MA && yomi[pos2 - 1] == KANA_SA)
				    || (yomi[pos2 - 2] == KANA_TA && yomi[pos2 - 1] == KANA_KA)) {
					len--;
				}
			} else if (engine->henkanMode == HENKANMODE_FUKUGO && engine->fukugoKind == FUKUGO_ALL) {
				/* The same names. */
				pos = start + answers[0].len;
				pos2 = start + answers[1].len;
				if (answers[0].len >= 5 && yomi[pos - 3] == KANA_TA && yomi[pos - 2] == KANA_KA
				    && yomi[pos - 1] == KANA_TO && yomi[pos] == KANA_SI) {
					len--;
				} else if ((answers[1].len >= 4 && yomi[pos2 - 3] != KANA_NO
				               && yomi[pos2 - 2] == KANA_MO && yomi[pos2 - 1] == KANA_TO
				               && yomi[pos2] != KANA_MO)
				    || (yomi[pos2 - 2] == KANA_TO && yomi[pos2 - 1] == KANA_MO
				        && yomi[pos2] != KANA_TO)) {
					len--;
				} else if (answers[1].len >= 4 && yomi[pos2 - 3] == KANA_TA && yomi[pos2 - 2] == KANA_TA
				    && yomi[pos2 - 1] == KANA_DAKUTEN) {
					len -= 2;
				} else if ((answers[1].len >= 4 && yomi[pos2 - 2] == KANA_YO
				               && yomi[pos2 - 1] == KANA_SI)
				    || (yomi[pos2 - 2] == KANA_KU && yomi[pos2 - 1] == KANA_NI)
				    || (yomi[pos2 - 2] == KANA_MA && yomi[pos2 - 1] == KANA_SA)
				    || (yomi[pos2 - 2] == KANA_TA && yomi[pos2 - 1] == KANA_KA)) {
					len--;
				} else if (tailLen && mstrlen_w(tangoB[1].hyoki) < 3
				    && answers[1].len == answers[1].partLen[KOHOPART_WORD]) {
					goto end;
				}
				/* The first word begins with "dou", "kou" or "sou": these are tried alone. */
				c = yomi[start];
				c1 = yomi[start + 1];
				c2 = yomi[start + 2];
				if (tailLen) {
					/* The length above. */
				} else if (wordLen >= 4 && c == KANA_TO && c1 == KANA_DAKUTEN && c2 == KANA_U
				    && mstrlen_w(tangoB[0].hyoki) < 3) {
					len = 4;
				} else if (wordLen >= 3 && (c == KANA_KO || c == KANA_SO) && c1 == KANA_U
				    && mstrlen_w(tangoB[0].hyoki) < 3) {
					len = 3;
				}
			} else {
				if (tailLen && mstrlen_w(tangoB[1].hyoki) < 3
				    && answers[1].len == answers[1].partLen[KOHOPART_WORD])
					goto end;
				/* The first word begins with "dou", "kou" or "sou": these are tried alone. */
				c = yomi[start];
				c1 = yomi[start + 1];
				c2 = yomi[start + 2];
				if (tailLen) {
					/* The length above. */
				} else if (wordLen >= 4 && c == KANA_TO && c1 == KANA_DAKUTEN && c2 == KANA_U
				    && mstrlen_w(tangoB[0].hyoki) < 3) {
					len = 4;
				} else if (wordLen >= 3 && (c == KANA_KO || c == KANA_SO) && c1 == KANA_U
				    && mstrlen_w(tangoB[0].hyoki) < 3) {
					len = 3;
				} else if (answers[1].len >= 3 && c == KANA_YO && c1 == KANA_KU && c2 != KANA_NA) {
					len = 3; /* "yoku", but not "yokuna-" */
				}
			}
		}

		if (len >= 2) {
			/* The phrase that was decided is not divided. */
			if (start + len - 1 < engine->komagireLen) {
				len = engine->komagireLen + 1;
				if (defaultLen < len)
					goto end;
			}
			kohoNoUra = PickHyoki(len, kinshi);
		}
	}
end:;
}
