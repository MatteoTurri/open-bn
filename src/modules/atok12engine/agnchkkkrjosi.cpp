/*
 * CAnalysis: the checks of the new examination of the phrases (SepAgain): whether a phrase can depend on a predicate
 * that is not the next phrase, from what is between them and from what the two are.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constsiji.h"
#include "canalysis.h"
#include "catjosi.h"
#include "cconvertengine.h"
#include "kana.h"
#include "siji.h"

/*
 * Whether no phrase from `start` to `end` has one of the particles josi: a predicate has only one phrase for each. It
 * can have it when that phrase is in a category with another predicate, the only one between them.
 */
int CAnalysis::AgnChkKkrJosi(short start, short end, unsigned long josi)
{
	unsigned long josiAll = 0;
	unsigned long josiCat = 0;
	short num;
	short i;

	for (i = start; i <= end; i++) {
		josiAll |= agnBunsetu[i].josi & CATJOSI_CASE;
		if ((agnBunsetu[i].josi & (CATJOSI_GA | CATJOSI_WO | CATJOSI_NI))
		    && (agnBunsetu[i].kakari & AGNKAKARI_JOSI)) {
			if (end - i >= 2 && (agnBunsetu[i + 1].catPos & CATPOS_PREV)
			    && (agnBunsetu[i + 1].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI)))
				josiCat |= agnBunsetu[i].josi & CATJOSI_CASE;
			if (end - i >= 3 && (agnBunsetu[i + 2].catPos & CATPOS_PREV2)
			    && (agnBunsetu[i + 2].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI)))
				josiCat |= agnBunsetu[i].josi & CATJOSI_CASE;
		}
	}
	if (josiCat & josi) {
		num = 0;
		for (i = start; i <= end; i++) {
			if (agnBunsetu[i].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI | AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2))
				num++;
		}
		if (num == 1)
			return 1;
	}
	if (josiAll & josi)
		return 0;
	return 1;
}

/* Whether the word is a human being: a name of a person, or by its meaning. */
int CAnalysis::AgnChkImiHumanAll(short no)
{
	HTBL2 *info;
	unsigned char *imi;
	short i;
	short pos;

	info = AgnGetWordInfo(no);
	if (info->hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA))
		return 1;
	imi = info->imi;
	for (i = 0, pos = 0; i < info->imiSize / 2; i++, pos += 2) {
		if (imiHuman[0] == imi[pos] && (imiHuman[1] == ZOKUSEI_ANY || imiHuman[1] == imi[pos + 1]))
			return 1;
	}
	return 0;
}

/*
 * Whether the phrase after kakari, or the second one after an adverb, lets it depend on uke. A verb does only if it
 * modifies the next phrase (rentai) and is in a category with it. An adjective does if it modifies a noun, or is an
 * adjectival noun with "ni", and there is no verb between it and uke.
 */
int CAnalysis::AgnChkNextWord(short kakari, short uke)
{
	HTBL2 *info;
	HTBL2 *next;
	unsigned char *yomi;
	short len;
	short i;

	if (uke - kakari >= 3)
		i = kakari + 1;
	else
		return 1;

	info = AgnGetWordInfo(i);
	if (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) {
		if (uke - kakari >= 4) {
			i = kakari + 2;
			info = AgnGetWordInfo(i);
		} else {
			return 1;
		}
	}

	if (info->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI) {
		if (info->kakari == KAKARI_RENTAI && (agnBunsetu[i + 1].catPos & CATPOS_PREV))
			return 1;
		return 0;
	}
	if (info->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)) {
		next = AgnGetWordInfo(i + 1);
		if (info->kakari == KAKARI_RENTAI && (next->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		    && AgnChkNonExistDosi(i + 1, uke - 1) == 1)
			return 1;
		return 0;
	}
	if (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO) {
		len = AgnGetKanaString(i, &yomi);
		next = AgnGetWordInfo(i + 1);
		if (((info->kakari == KAKARI_RENTAI && (next->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU))
		        || (info->fuzoLen == 1 && yomi[len - 1] == KANA_NI))
		    && AgnChkNonExistDosi(i + 1, uke - 1) == 1)
			return 1;
		return 0;
	}
	return 1;
}

/* Whether every verb between the two modifies a noun (rentai): only from kakari + 3 to uke - 2. */
int CAnalysis::AgnChkDosiNotRentai(short kakari, short uke)
{
	HTBL2 *info;
	short found;
	register short i;

	if (uke - kakari < 5)
		return 1;
	for (i = uke - 2, found = 0; i >= kakari + 3; i--) {
		info = AgnGetWordInfo(i);
		if ((info->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI) && info->kakari != KAKARI_RENTAI) {
			found = i;
			break;
		}
	}
	if (found == 0)
		return 1;
	return 0;
}

int CAnalysis::AgnChkNonExistDosi(short start, short end)
{
	HTBL2 *info;
	register short i;

	for (i = start; i <= end; i++) {
		info = AgnGetWordInfo(i);
		if (info->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI)
			return 0;
	}
	return 1;
}

/* What the words attached to the predicate (kohoC and yomiC, whatever the parameters are) do to it: YOGENTYPE_*. */
int CAnalysis::AgnChkYogenType(KHSUB *koho, unsigned char *yomi)
{
	unsigned char *fuzo = &yomiC[kohoC->partLen[KOHOPART_WORD]];
	short len = kohoC->len - kohoC->partLen[KOHOPART_WORD];

	if (CatChkYomiYogenMode(fuzo, len, YOGENMODE_PASSIVE) == 1)
		return YOGENTYPE_PASSIVE;
	if (CatChkYomiYogenMode(fuzo, len, YOGENMODE_CAUSATIVE) == 1)
		return YOGENTYPE_CAUSATIVE;
	if (CatChkYomiYogenKibo(fuzo, len) == 1)
		return YOGENTYPE_KIBO;
	if (CatChkYomiYogenKekka(fuzo, len) == 1)
		return YOGENTYPE_KEKKA;
	return YOGENTYPE_NORMAL;
}

/* Whether the word before the predicate, or the one before that, is the same verb: "to eat or not to eat". */
int CAnalysis::AgnChkDosiYomiRenzoku(short kakari, short uke)
{
	unsigned char *yomi;
	unsigned char *prevYomi;
	HTBL2 *info;
	HTBL2 *prev;
	short len;
	short prevLen;
	short wordLen;
	register short i;

	info = AgnGetWordInfo(uke);
	len = AgnGetKanaString(uke, &yomi);
	wordLen = len - info->fuzoLen;

	if (uke - kakari >= 3) {
		prev = AgnGetWordInfo(uke - 1);
		if ((prev->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) || (prev->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)) {
			prevLen = AgnGetKanaString(uke - 1, &prevYomi);
			if (wordLen == prevLen - prev->fuzoLen) {
				for (i = 0; i < wordLen; i++) {
					if (yomi[i] != prevYomi[i])
						break;
				}
				if (i == wordLen)
					return 1;
			}
		}
	}
	if (uke - kakari >= 4) {
		prev = AgnGetWordInfo(uke - 2);
		if ((prev->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) || (prev->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)) {
			prevLen = AgnGetKanaString(uke - 2, &prevYomi);
			if (wordLen == prevLen - prev->fuzoLen) {
				for (i = 0; i < wordLen; i++) {
					if (yomi[i] != prevYomi[i])
						break;
				}
				if (i == wordLen)
					return 1;
			}
		}
	}
	return 0;
}

/*
 * Returns 0 if the predicate is a verb that only helps the phrase before it ("wo tabete iru", "ni tuite", "ka mo
 * sirenai"): by the end of that phrase and the beginning of this one. koho = AGNKOHO_*.
 */
int CAnalysis::AgnChkRejectReigaiYomi(short no, short koho)
{
	unsigned char *yomi;
	unsigned char *prevYomi;
	HTBL2 *info;
	HTBL2 *prev;
	short len;
	short prevLen;
	unsigned char c1, c2, c3, c4, c5;
	unsigned char last, last2;

	if (no <= 0)
		return 0;

	if (koho == AGNKOHO_1) {
		info = AgnGetWordInfo(no);
	} else if (koho == AGNKOHO_2) {
		if (siji && siji->IsRunning() && siji->IsGettingShortDaian())
			info = &engine->bunsetuDaian[no - agnActiveStart];
		else
			info = &engine->bunsetu2[no - agnActiveStart];
	}
	len = AgnGetKanaString(no, &yomi);
	prev = AgnGetWordInfo(no - 1);
	prevLen = AgnGetKanaString(no - 1, &prevYomi);

	c1 = c2 = c3 = c4 = c5 = last = last2 = 0;
	if (len >= 2) {
		c1 = yomi[0];
		c2 = yomi[1];
		if (len >= 3)
			c3 = yomi[2];
		if (len >= 4)
			c4 = yomi[3];
		if (len >= 5)
			c5 = yomi[4];
	}
	if (prev->fuzoLen) {
		last = prevYomi[prevLen - 1];
		if (prev->fuzoLen >= 2)
			last2 = prevYomi[prevLen - 2];
	}

	/* "ni tuku" */
	if (last == KANA_NI && c1 == KANA_TU && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	    && (info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_KA) && len - info->fuzoLen == 1
	    && ((prev->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI) || (prev->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN)))
		return 0;
	/* "te ageru" */
	if ((last == KANA_TE || (last2 == KANA_TE && last == KANA_DAKUTEN)) && c1 == KANA_A && c2 == KANA_KE
	    && c3 == KANA_DAKUTEN && (info->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) && len - info->fuzoLen == 3
	    && (prev->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI))
		return 0;
	/* "te iku", "te iru", "te yuku" */
	if ((last == KANA_TE || (last2 == KANA_TE && last == KANA_DAKUTEN))
	    && ((c1 == KANA_I && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	            && ((info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_KA)
	                || (info->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_RA)))
	        || (c1 == KANA_YU && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	            && (info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_KA)))
	    && len - info->fuzoLen == 1 && (prev->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI))
		return 0;
	/* "ga okoru", "ha okoru" */
	if (((last2 == KANA_KA && last == KANA_DAKUTEN) || last == KANA_HA) && c1 == KANA_O && c2 == KANA_KO
	    && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) && (info->hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_RA)
	    && len - info->fuzoLen == 2)
		return 0;
	/* "ni sumu" */
	if (last == KANA_NI && c1 == KANA_SU && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	    && (info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_MA) && len - info->fuzoLen == 1
	    && (prev->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI))
		return 0;
	/* "ni tureru" */
	if (last == KANA_NI && c1 == KANA_TU && c2 == KANA_RE && (prev->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI))
		return 0;
	/* "ka mo sirenai" */
	if (last2 == KANA_KA && last == KANA_MO && c1 == KANA_SI && c2 == KANA_RE && c3 == KANA_NA)
		return 0;
	/* "te mireba" */
	if (last == KANA_TE && c1 == KANA_MI && c2 == KANA_RE)
		return 0;
	/* "to awaseru", "ni awaseru" */
	if ((last == KANA_TO || last == KANA_NI) && c1 == KANA_A && c2 == KANA_WA && c3 == KANA_SE)
		return 0;
	/* "ni tukimasite" */
	if (last == KANA_NI && c1 == KANA_TU && c2 == KANA_KI && c3 == KANA_MA && c4 == KANA_SI && c5 == KANA_TE)
		return 0;
	/* "ni yoru" */
	if (last == KANA_NI && c1 == KANA_YO && c2 == KANA_RU)
		return 0;
	/* "ni oite" */
	if (last == KANA_NI && c1 == KANA_O && c2 == KANA_I && c3 == KANA_TE)
		return 0;
	/* "ni hukeru" */
	if (last == KANA_NI && c1 == KANA_FU && c2 == KANA_KE)
		return 0;
	/* "ni atte", "ha atte" */
	if ((last == KANA_NI || last == KANA_HA) && c1 == KANA_A && c2 == KANA_SMALL_TU)
		return 0;
	/* "ni totte" */
	if (last == KANA_NI && c1 == KANA_TO && c2 == KANA_SMALL_TU && c3 == KANA_TE)
		return 0;
	/* "no wo yameru" */
	if (last2 == KANA_NO && last == KANA_WO && c1 == KANA_YA && c2 == KANA_ME)
		return 0;
	/* "ha naranai" */
	if (last == KANA_HA && c1 == KANA_NA && c2 == KANA_RA && c3 == KANA_NA)
		return 0;
	/* "ha inai" */
	if (last == KANA_HA && c1 == KANA_I && c2 == KANA_NA)
		return 0;
	/* "tuku" and "atta" straight after a noun */
	if (((c1 == KANA_TU && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	         && (info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_KA))
	        || (c1 == KANA_A && c2 == KANA_SMALL_TU && (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	            && (info->hinsi[HINPOS_GODAN] & ANLHIN_GODAN_WA)))
	    && len - info->fuzoLen == 1 && prev->fuzoLen == 0
	    && ((prev->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) || (prev->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
	    && !(prev->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_BEFORE_YOGEN))
		return 0;
	/* Nor can the phrase before it be without a word. */
	if (prev->hyokiNo == HYOKINO_NO_TANGO && prev->hinsi[HINPOS_MEISHI] == 0)
		return 0;
	return 1;
}
