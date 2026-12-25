/*
 * CAnalysis: the preparation of the new examination of the phrases (SepAgain): where they are, which ones can depend
 * on a predicate (kakari), which ones can be the predicate (uke), and the commas (touten) between them.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constsiji.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "catjosi.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"

/* Counts the phrases: those that are decided, if there is place for them too, then those of the reading. */
void CAnalysis::AgnSetBunsetuPos()
{
	if (engine->decEnable)
		agnDecNum = engine->decBunsetuNum;
	else
		agnDecNum = 0;
	agnActiveStart = agnDecNum + engine->bunsetuStart;
	agnBunsetuNum = agnActiveStart + engine->bunsetuNum;
	if (agnBunsetuNum >= BUNSETU_MAX) {
		agnDecNum = 0;
		agnActiveStart = engine->bunsetuStart;
		agnBunsetuNum = engine->bunsetuStart + engine->bunsetuNum;
	}
}

void CAnalysis::AgnSetBunsetuInfo()
{
	HTBL2 *info;
	unsigned char *yomi;
	short len;
	short i;

	m0string(agnBunsetu, sizeof(agnBunsetu));
	for (i = 0; i < agnBunsetuNum; i++) {
		len = AgnGetKanaString(i, &yomi);
		info = AgnGetWordInfo(i);
		AgnSetKugiri(i, info, yomi, len);
		AgnSetKakari(i, info, yomi, len);
		AgnSetKkrJosi(i, info, yomi, len);
		AgnSetUke(i, info, yomi, len);
		AgnSetCatPos(i);
	}
}

/* The punctuation: a sign or a bracket is the first character, a full stop or a comma the last one. */
void CAnalysis::AgnSetKugiri(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	unsigned char *kugiri = &agnBunsetu[no].kugiri;
	unsigned char first = yomi[0];
	unsigned char last = yomi[len - 1];

	switch (first) {
	case '?':
		*kugiri |= AGNKUGIRI_QUESTION;
		break;
	case '!':
		*kugiri |= AGNKUGIRI_EXCLAMATION;
		break;
	case '(':
	case '{':
	case '[':
	case KANA_KAGI_OPEN:
		*kugiri |= AGNKUGIRI_OPEN;
		break;
	case ')':
	case '}':
	case ']':
	case KANA_KAGI_CLOSE:
		*kugiri |= AGNKUGIRI_CLOSE;
		break;
	default:
		break;
	}

	switch (last) {
	case KANA_KUTEN:
	case '.':
		if (len == 1)
			*kugiri |= AGNKUGIRI_KUTEN_ONLY;
		else
			*kugiri |= AGNKUGIRI_KUTEN;
		break;
	case KANA_TOUTEN:
	case ',':
		if (len == 1)
			*kugiri |= AGNKUGIRI_TOUTEN_ONLY;
		else
			*kugiri |= AGNKUGIRI_TOUTEN;
		break;
	default:
		break;
	}
}

/*
 * Whether the phrase can depend on a predicate: a noun or an adjectival noun (keiyou-dousi), with attached words other
 * than "no", or than the "na" and "da" of the second one.
 */
void CAnalysis::AgnSetKakari(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	if (agnBunsetuNum - no < 2)
		return;
	if (info->hyokiNo & HYOKINO_NOT_KAKARI)
		return;
	if (agnBunsetu[no].kugiri & AGNKUGIRI_KUTEN)
		return;
	if (agnBunsetu[no + 1].kugiri & AGNKUGIRI_SENTENCE)
		return;
	if (AgnSetChkYomiJosiNo(no, info, yomi, len) == 1)
		return;
	/* NOTE: bug: AgnSetKakariEx() subtracts agnActiveStart too: if it is not 0, another phrase is marked. */
	if (no >= agnActiveStart)
		AgnSetKakariEx(no - agnActiveStart, yomi, len);

	if (!((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL) || (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)))
		return;
	if ((info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
	    && AgnSetChkYomiKeiyodosi(yomi + len - info->fuzoLen, info->fuzoLen) == 1)
		return;
	if (info->fuzoLen == 0 || (info->fuzoLen == 1 && (agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN)))
		return;
	agnBunsetu[no].kakari |= AGNKAKARI_OK;
}

/* The same for the second candidate. */
void CAnalysis::AgnSetKakariEx(short no, unsigned char *yomi, short len)
{
	HTBL2 *info = &engine->bunsetu2[no - agnActiveStart];

	if (info->fuzoLen == BUNSETU2_NONE)
		return;
	if (!((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL) || (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)))
		return;
	if ((info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
	    && AgnSetChkYomiKeiyodosi(yomi + len - info->fuzoLen, info->fuzoLen) == 1)
		return;
	agnBunsetu[no].kakari |= AGNKAKARI_OK_2;
}

/*
 * Whether the phrase can be the predicate of those before it. A verb with "zuru" (zahen) and an adjectival noun count
 * as an adjective.
 */
void CAnalysis::AgnSetUke(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	if (no == 0)
		return;
	if (info->hyokiNo & HYOKINO_NOT_KAKARI)
		return;
	if (agnBunsetu[no - 1].kugiri & (AGNKUGIRI_KUTEN | AGNKUGIRI_SENTENCE))
		return;
	if (AgnSetUkeChkYomi(no, info, yomi, len) != 1)
		return;
	if (AgnSetUkeChkLen(no, info, yomi, len) != 1)
		return;
	if (no >= agnActiveStart)
		AgnSetUkeEx(no);

	if ((info->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) || (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	    || (info->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)) {
		agnBunsetu[no].uke |= AGNUKE_DOSI;
		return;
	}
	if ((info->hinsi[HINPOS_DOSHI] & ANLHIN_ZAHEN)
	    || (info->hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U))
	    || (info->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)) {
		agnBunsetu[no].uke |= AGNUKE_KEIYOSI;
		return;
	}
	if (agnBunsetuNum - no == 1 && info->fuzoLen == 0 && (info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN)) {
		agnBunsetu[no].uke |= AGNUKE_DOSI | AGNUKE_SAHEN;
		return;
	}
	if ((agnBunsetu[no].kugiri & (AGNKUGIRI_KUTEN | AGNKUGIRI_TOUTEN)) && agnBunsetuNum - no == 1
	    && info->fuzoLen == 1 && (info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN)) {
		agnBunsetu[no].uke |= AGNUKE_DOSI | AGNUKE_SAHEN;
		return;
	}
}

/* The same for the second candidate, that can only be a verb or an adjective. */
void CAnalysis::AgnSetUkeEx(short no)
{
	HTBL2 *info;

	if (siji && siji->IsRunning() && siji->IsGettingShortDaian())
		info = &engine->bunsetuDaian[no - agnActiveStart];
	else
		info = &engine->bunsetu2[no - agnActiveStart];

	if (info->fuzoLen == BUNSETU2_NONE)
		return;
	if ((info->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) || (info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
	    || (info->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)) {
		agnBunsetu[no].uke |= AGNUKE_DOSI_2;
		return;
	}
	if (info->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI) {
		agnBunsetu[no].uke |= AGNUKE_KEIYOSI_2;
		return;
	}
}

void CAnalysis::AgnSetCatPos(short no)
{
	if (AgnGetCatState(no))
		agnBunsetu[no].catPos = AgnGetCatPos(no);
}

/*
 * The particle at the end of a phrase that can depend on another one. Without any it cannot, but if the second
 * candidate has nothing after the word it stays as it is.
 */
void CAnalysis::AgnSetKkrJosi(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	HTBL2 *info2;
	unsigned long josi;
	short josiLen;

	if (!(agnBunsetu[no].kakari & (AGNKAKARI_OK | AGNKAKARI_OK_2)))
		return;

	if (agnBunsetu[no].kakari & AGNKAKARI_OK) {
		if (info->fuzoLen == 0) /* redundant as written */
			return;
		josi = CatChkYomiJosi(yomi + len - info->fuzoLen, info->fuzoLen) & CATJOSI_KAKARI;
		agnBunsetu[no].josi |= josi;
		if (josi & CATJOSI_LEN_1)
			josiLen = 1;
		else if (josi & CATJOSI_LEN_2)
			josiLen = 2;
		else
			josiLen = 0;
		/* Nothing else after the word, but a comma or the particle "ha". */
		if (josiLen == info->fuzoLen
		    || (info->fuzoLen - josiLen == 1
		        && ((agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN) || yomi[len - 1] == KANA_HA))
		    || (info->fuzoLen - josiLen == 2 && (agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN)
		        && yomi[len - 2] == KANA_HA)) {
			if (josiLen > 0)
				agnBunsetu[no].kakari |= AGNKAKARI_JOSI;
		}
	}

	if (agnBunsetu[no].kakari & AGNKAKARI_OK_2) {
		info2 = &engine->bunsetu2[no - agnActiveStart];
		if (info2->fuzoLen == 0)
			return;
		josi = CatChkYomiJosi(yomi + len - info2->fuzoLen, info2->fuzoLen) & CATJOSI_KAKARI;
		agnBunsetu[no].josi |= josi;
		if (josi & CATJOSI_LEN_1)
			josiLen = 1;
		else if (josi & CATJOSI_LEN_2)
			josiLen = 2;
		else
			josiLen = 0;
		if (josiLen == info2->fuzoLen
		    || (info2->fuzoLen - josiLen == 1
		        && ((agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN) || yomi[len - 1] == KANA_HA))
		    || (info2->fuzoLen - josiLen == 2 && (agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN)
		        && yomi[len - 2] == KANA_HA)) {
			if (josiLen > 0)
				agnBunsetu[no].kakari |= AGNKAKARI_JOSI_2;
		}
	}

	if (agnBunsetu[no].josi == 0)
		agnBunsetu[no].kakari = 0;
}

/*
 * The last predicate (yogen: a verb or an adjective) between two phrases. It goes back from the end and returns 0 at a
 * punctuation mark or at a phrase that cannot change. With a verb that is made of two, pos is the first one; pos2 is
 * the other one after "te" or "to", else -1.
 */
int CAnalysis::AgnSetYogenPos(short *pos, short *pos2, short start, short end)
{
	HTBL2 *info;
	unsigned char *yomi;
	short len;
	short i = end;

	*pos = -1;
	*pos2 = -1;
	while (i >= start + 1) {
		if (i < agnActiveStart)
			return 0;
		if (agnBunsetu[i - 1].kugiri)
			return 0;
		if (i - start >= 2 && (agnBunsetu[i].uke & AGNUKE_DOSI) && (agnBunsetu[i - 1].uke & AGNUKE_DOSI)) {
			if (agnBunsetu[i - 2].kugiri)
				return 0;
			len = AgnGetKanaString(i - 1, &yomi);
			info = AgnGetWordInfo(i - 1);
			if ((yomi[len - 1] == KANA_TE || yomi[len - 1] == KANA_TO) && info->fuzoLen) {
				*pos = i - 1;
				*pos2 = i;
				return 1;
			}
			/* The form before another verb (renyou). */
			if (((info->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) && info->fuzoLen == 0)
			    || ((info->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)
			        && (info->fuzoLen == 1 || (info->fuzoLen == 2 && yomi[len - 1] == KANA_DAKUTEN)))) {
				*pos = i - 1;
				return 1;
			}
		}
		if (agnBunsetu[i].uke & (AGNUKE_DOSI | AGNUKE_KEIYOSI)) {
			*pos = i;
			return 1;
		}
		/* The second candidate counts only in the last phrase. */
		if (i == end && (agnBunsetu[i].uke & (AGNUKE_DOSI_2 | AGNUKE_KEIYOSI_2))) {
			*pos = i;
			return 1;
		}
		i--;
	}
	return 0;
}

/*
 * The phrases with a comma after them, that divide a sentence, and the end of it. A comma between two nouns does not
 * count: it is a list. 0 = there are too many.
 */
int CAnalysis::AgnSetTotenPos(short start, short end)
{
	HTBL2 *info;
	HTBL2 *next;
	short i;
	short num;

	for (i = start, num = 0; i <= end && num < TOTEN_MAX; i++) {
		if (agnBunsetu[i].kugiri & AGNKUGIRI_TOUTEN) {
			info = AgnGetWordInfo(i);
			if (((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
			        || (info->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
			    && info->fuzoLen == 1 && end - i > 0) {
				next = AgnGetWordInfo(i + 1);
				if ((next->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
				    || (next->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
					continue;
			}
			agnTotenPos[num] = i;
			num++;
		} else if (agnBunsetu[i].kugiri & AGNKUGIRI_TOUTEN_ONLY) {
			if (i > 0) {
				info = AgnGetWordInfo(i - 1);
				if (((info->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
				        || (info->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
				    && info->fuzoLen == 0 && end - i > 0) {
					next = AgnGetWordInfo(i + 1);
					if ((next->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
					    || (next->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
						continue;
				}
			}
			agnTotenPos[num] = i;
			num++;
		}
	}

	if (num >= TOTEN_MAX)
		return 0;
	if (num == 0) {
		agnTotenPos[0] = end;
		agnTotenPos[1] = -1;
		return 1;
	} else {
		if (agnTotenPos[num - 1] == end) {
			agnTotenPos[num] = -1;
		} else {
			if (num == TOTEN_MAX - 1)
				return 0;
			agnTotenPos[num] = end;
			agnTotenPos[num + 1] = -1;
		}
		return 1;
	}
}

/* Whether it begins with "na" or "da": after an adjectival noun, it is a predicate itself. */
int CAnalysis::AgnSetChkYomiKeiyodosi(unsigned char *yomi, short len)
{
	if ((len > 0 && yomi[0] == KANA_NA) || (len >= 2 && yomi[0] == KANA_TA && yomi[1] == KANA_DAKUTEN))
		return 1;
	else
		return 0;
}

/* Whether the phrase ends with the particle "no", also before a comma. */
int CAnalysis::AgnSetChkYomiJosiNo(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	if (info->fuzoLen && yomi[len - 1] == KANA_NO)
		return 1;
	if (info->fuzoLen >= 2 && (agnBunsetu[no].kugiri & AGNKUGIRI_TOUTEN) && yomi[len - 2] == KANA_NO)
		return 1;
	return 0;
}

/* Returns 0 for the verbs that go with a sentence or with another verb, and not with a noun and its particle. */
int CAnalysis::AgnSetUkeChkYomi(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	HTBL2 *prev;
	unsigned char *prevYomi;
	short prevLen;
	short stemLen;
	unsigned char c;
	unsigned char c2;

	c = yomi[0];
	c2 = yomi[1];
	stemLen = len - info->fuzoLen;
	if (no > 0) { /* redundant as written; the same below */
		prevLen = AgnGetKanaString(no - 1, &prevYomi);
		prev = AgnGetWordInfo(no - 1);
	} else {
		return 0;
	}

	/* "omou", to think, and what else begins so */
	if (stemLen >= 2 && c == KANA_O && c2 == KANA_MO)
		return 0;
	/* "to iu", "to ieru": to say, to be able to say that ... */
	if (no > 0 && prevYomi[prevLen - 1] == KANA_TO
	    && ((stemLen == 1 && c == KANA_I) || (stemLen == 2 && c == KANA_I && c2 == KANA_E)))
		return 0;
	/* A verb with "au", "aeru": to do to each other. */
	if (no > 0 && ((stemLen == 1 && c == KANA_A) || (stemLen == 2 && c == KANA_A && c2 == KANA_E))
	    && ((prev->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) || (prev->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN)
	        || (prev->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN))
	    && prev->kakari == KAKARI_RENYOU)
		return 0;
	return 1;
}

/*
 * Returns 0 if the phrase, or the one before it, has only a kana, apart from a voicing mark; in this one the
 * punctuation does not count either.
 */
int CAnalysis::AgnSetUkeChkLen(short no, HTBL2 *info, unsigned char *yomi, short len)
{
	HTBL2 *prev;
	unsigned char *prevYomi;
	short prevLen;

	if (no > 0) { /* redundant as written; the same below */
		prevLen = AgnGetKanaString(no - 1, &prevYomi);
		prev = AgnGetWordInfo(no - 1); /* redundant as written */
	}
	if (len == 1
	    || (len == 2
	        && ((agnBunsetu[no].kugiri & (AGNKUGIRI_KUTEN | AGNKUGIRI_TOUTEN)) || yomi[len - 1] == KANA_DAKUTEN))
	    || (len == 3 && (agnBunsetu[no].kugiri & (AGNKUGIRI_KUTEN | AGNKUGIRI_TOUTEN))
	        && yomi[len - 2] == KANA_DAKUTEN))
		return 0;
	if (no > 0
	    && (prevLen == 1
	        || (prevLen == 2
	            && (prevYomi[prevLen - 1] == KANA_DAKUTEN || prevYomi[prevLen - 1] == KANA_HANDAKUTEN))))
		return 0;
	return 1;
}
