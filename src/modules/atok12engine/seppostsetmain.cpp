/*
 * CAnalysis: another division of the reading of the first two phrases, kept for the case that the chosen one gives no
 * category: CatPostMatMain(). The two divisions have the same end, as "B1 C1" and "B2 C2".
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

/* An adverb, a word that modifies a noun (rentaishi) or a conjunction. */
#define IS_FUKUSHI(hinsi) \
	((hinsi)[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI || (hinsi)[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI \
	    || (hinsi)[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI)

/* A verb, but for those made of a noun with "suru". */
#define IS_DOSHI(hinsi) \
	((hinsi)[HINPOS_DOSHI] & ANLHIN_GODAN || (hinsi)[HINPOS_DOSHI] & ANLHIN_ICHIDAN \
	    || (hinsi)[HINPOS_DOSHI] & ANLHIN_ZAHEN || (hinsi)[HINPOS_DOSHI] & ANLHIN_SAHEN2 \
	    || (hinsi)[HINPOS_DOSHI] & ANLHIN_KAHEN)

/* The other one of the first two divisions is kept, if it is good enough; else postHyokiA and postHyokiB are empty. */
void CAnalysis::SepPostSetMain()
{
	short other;

	postHyokiA[0] = 0;
	postHyokiB[0] = 0;
	if (bunNo == 0)
		other = 1;
	else if (bunNo == 1)
		other = 0;
	else
		return;
	if (SepPostChkSettogo() != 1)
		return;
	if (SepPostChkBase() != 1)
		return;
	if (SepPostChkDetail(bunNo, other) != 1)
		return;
	SepPostSetKoho(other);
}

/* No phrase of the two divisions has a prefix or a numeral. */
int CAnalysis::SepPostChkSettogo()
{
	if (kohoNo[0] != -1 && (answers[0].affix || koho[kohoNo[0]].affix))
		return 0;
	if (kohoNo[1] != -1 && (answers[1].affix || koho[kohoNo[1]].affix))
		return 0;
	return 1;
}

/* The two divisions have two phrases and the same end, beyond that of the third one. */
int CAnalysis::SepPostChkBase()
{
	short len0 = answers[0].len;
	short len1 = answers[1].len;
	short len2 = answers[2].len;

	if (len0 == 0 || len1 == 0)
		return 0;
	if (kohoNo[0] != -1)
		len0 += koho[kohoNo[0]].len;
	if (kohoNo[1] != -1)
		len1 += koho[kohoNo[1]].len;
	if (kohoNo[2] != -1)
		len2 += koho[kohoNo[2]].len;
	/* The test of bunNo is redundant as written. */
	if (kohoNo[0] != -1 && kohoNo[1] != -1 && bunNo != 2 && len0 == len1 && len0 > len2)
		return 1;
	return 0;
}

/*
 * Whether `other` is worth keeping: not if the words of the chosen division `no` go well together, or if those of
 * `other` are of a kind that is often wrong.
 */
int CAnalysis::SepPostChkDetail(short no, short other)
{
	/* The chosen division: the first phrase, and the parts of speech of the next one. */
	short len;
	short wordLen;
	short fuzoLen;
	unsigned char kakari;
	unsigned char *hinsi;
	unsigned char *nextHinsi;
	unsigned char first = 0;
	unsigned char second = 0;
	unsigned char last = 0;
	/* The other one. */
	short otherFuzoLen;
	unsigned char otherKakari;
	unsigned char *otherHinsi;
	unsigned char *otherNextHinsi;
	unsigned char otherLast = 0;
	unsigned char otherLast2 = 0; /* the character before the last one */
	short top;

	top = start - answers[no].len;
	kakari = answers[no].kakari;
	otherKakari = answers[other].kakari;
	hinsi = answers[no].hinsi;
	otherHinsi = answers[other].hinsi;
	fuzoLen = answers[no].len - answers[no].partLen[KOHOPART_WORD];
	otherFuzoLen = answers[other].len - answers[other].partLen[KOHOPART_WORD];
	len = answers[no].len;
	wordLen = answers[no].partLen[KOHOPART_WORD];
	if (wordLen > 0)
		first = *(yomi + top);
	if (wordLen > 1)
		second = *(yomi + top + 1);
	if (fuzoLen > 0)
		last = *(yomi + (top + answers[no].len) - 1);
	if (otherFuzoLen > 0)
		otherLast = *(yomi + (top + answers[other].len) - 1);
	if (otherFuzoLen > 1)
		otherLast2 = *(yomi + (top + answers[other].len) - 2);
	nextHinsi = koho[kohoNo[no]].hinsi;
	otherNextHinsi = koho[kohoNo[other]].hinsi;

	/* The chosen division is good: a phrase that modifies a noun and the noun, a noun and its suffix. */
	if (kakari == KAKARI_RENTAI
	    && (nextHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU || nextHinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
		return 0;
	if (fuzoLen == 0 && hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU && nextHinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
		return 0;
	if ((IS_FUKUSHI(hinsi) && !(IS_FUKUSHI(otherHinsi)))
	    || (IS_FUKUSHI(nextHinsi) && !(IS_FUKUSHI(otherNextHinsi))))
		return 0;
	/* An adjective in "na" with "ni", before a verb. */
	if (kakari == KAKARI_RENYOU && fuzoLen == 1 && last == KANA_NI && hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
	    && (nextHinsi[HINPOS_DOSHI] & ANLHIN_GODAN || nextHinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
	        || nextHinsi[HINPOS_DOSHI] & ANLHIN_SAHEN))
		return 0;
	if (fuzoLen == 0 && hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		return 0;
	/* A particle that stands alone: "ni", "he", "to", "no", "ha", "mo"; "ga", "de", "yori", "kara". */
	if (hinsi[NUM_04] & HINSI4_NOT_MEISHI && wordLen == len) {
		if (wordLen == 1
		    && (first == KANA_NI || first == KANA_HE || first == KANA_TO || first == KANA_NO || first == KANA_HA
		        || first == KANA_MO))
			return 0;
		if (wordLen == 2
		    && ((first == KANA_KA && second == KANA_DAKUTEN) || (first == KANA_TE && second == KANA_DAKUTEN)
		        || (first == KANA_YO && second == KANA_RI) || (first == KANA_KA && second == KANA_RA)))
			return 0;
	}
	/* The other one is not: a verb in it, a phrase that ends with "ka" or "da", an unlikely word. */
	if (IS_DOSHI(otherHinsi) || IS_DOSHI(otherNextHinsi))
		return 0;
	if (otherLast == KANA_KA || (otherLast2 == KANA_TA && otherLast == KANA_DAKUTEN))
		return 0;
	if (otherHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST || otherHinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)
		return 0;
	return 1;
}

/* Keeps the two phrases of the division `no`. */
void CAnalysis::SepPostSetKoho(short no)
{
	short nextNo;
	unsigned char *hinsi;
	unsigned char godan;
	unsigned char kakari;

	postAnswerA = answers[no];
	nextNo = kohoNo[no];
	postHyokiNoA = tangoB[no].hyokiNo;
	postHyokiNoB = tangoC[no].hyokiNo;
	postImiA = tangoB[no].imi;
	postImiB = tangoC[no].imi;
	postBunyaA = tangoB[no].bunya;
	postBunyaB = tangoC[no].bunya;
	mstrcpy_w(postHyokiA, tangoB[no].hyoki);
	mstrcpy_w(postHyokiB, tangoC[no].hyoki);
	hinsi = hinsiC[no];
	godan = godanC[no];
	SepPostSetYomiLen(no);
	postAnswerB = koho[nextNo];
	postKohoB = postAnswerB;
	postKohoB.kohoNo = nextNo;
	copynum(sizeof(hinsiC[0]), hinsi, postAnswerB.hinsi);
	if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		postAnswerB.hinsi[HINPOS_GODAN2] = godan;
	kakari = SepGetAnsKakari(&postAnswerB);
	postAnswerB.kakari = kakari;
}

/* The longest word that the first phrase can have. */
void CAnalysis::SepPostSetYomiLen(short no)
{
	KHSUB *kh;
	short i;

	postWordLen = 0;
	for (i = no * SUBKOHO_GROUP, kh = &subKoho[i]; kh->state; i++, kh = &subKoho[i]) {
		if (postAnswerA.partLen[KOHOPART_SETTOGO] == kh->partLen[KOHOPART_SETTOGO]
		    && postAnswerA.suusiLen == kh->suusiLen && kh->partLen[KOHOPART_WORD] > (unsigned char)postWordLen)
			postWordLen = kh->partLen[KOHOPART_WORD];
	}
}
