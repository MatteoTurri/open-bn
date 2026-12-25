/*
 * CAnalysis: whether the two words of a category go together as they are in the reading. The first one is
 * kyoTbl[kyoNoA] with its phrase kohoA, the second one kyoTbl[kyoNoB] and kohoB; josi are the particles of the
 * category (CATJOSI_*).
 *
 * Where nothing else is said the functions return how well the words go together, from 1, the best, to 5; or 0.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "catjosi.h"
#include "cattbl.h"
#include "global.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

/* A reading with the same character so many times is not analysed, if it begins before SAME_START_MAX. */
#define SAME_CHAR_MAX 6
#define SAME_START_MAX 100

/* Two nouns, one next to the other or with a particle after the first one. */
int CAnalysis::CatChkMeisi(unsigned char *josi)
{
	register int rensetu;

	if (kohoB->affix)
		return 0;
	rensetu = CatChkRensetu();
	if (rensetu == 1
	    && ((josi[0] & CATMEISI_NEXT_2 && catDirection == CATDIR_B)
	        || (josi[0] & CATMEISI_NEXT_1 && catDirection == CATDIR_A)))
		return 1;
	if (rensetu != 1
	    && ((josi[0] & CATMEISI_JOSI_2 && catDirection == CATDIR_B)
	        || (josi[0] & CATMEISI_JOSI_1 && catDirection == CATDIR_A))
	    && CatChkMeisiReject(josi) == 1)
		return 4;
	return 0;
}

/* The data has the particles twice, for the two directions of the search. */
int CAnalysis::CatChkSt(unsigned char *data)
{
	unsigned long josi;

	if (catDirection == CATDIR_A)
		josi = CATJOSI(data);
	else
		josi = CATJOSI(data + CATREC_JOSI_SIZE);
	return CatChkMeisiZok(josi);
}

/* The data has the particles between the two words and those after the second one. */
int CAnalysis::CatChkSp(unsigned char *data)
{
	unsigned long josi;

	josi = CATJOSI(data + CATREC_JOSI_SIZE);
	if (CatChkMeisiLocY(josi) != 1)
		return 0;
	josi = CATJOSI(data);
	return CatChkMeisiLocX(josi);
}

int CAnalysis::CatChkMeisiZok(unsigned long josi)
{
	return CatChkMeisiLocX(josi);
}

/* Compares josi with what is after the first word. */
int CAnalysis::CatChkMeisiLocX(unsigned long josi)
{
	register int rensetu;
	short yogenA;
	short yogenB;
	short rentai;
	unsigned long josiA;

	if (josi & CATJOSI_SETTOGO && !kohoA->suusiLen && !kohoB->suusiLen)
		return 0;
	if (kohoB->affix && !(josi & CATJOSI_SETTOGO))
		return 0;
	rensetu = CatChkRensetu();
	yogenA = CatChkYogenHinsi(kyoTbl[kyoNoA].hinsi);
	yogenB = CatChkYogenHinsi(kyoTbl[kyoNoB].hinsi);
	/* A noun and its predicate. */
	if (CatChkJojutu(kyoTbl[kyoNoA].hinsi, kyoTbl[kyoNoB].hinsi) == 1) {
		if (rensetu == 1 && josi & CATJOSI_NONE) {
			switch (yogenB) {
			case YOGEN_DOSI:
				return 4;
			case YOGEN_KEIYOSI:
			case YOGEN_KEIYODOSI:
				return 4;
			}
		}
		if (rensetu != 1 && CatChkYogenFuzokugo(josi, &josiA) == 1) {
			switch (yogenB) {
			case YOGEN_DOSI:
				return CatChkYogenDosi(josiA);
			case YOGEN_KEIYOSI:
			case YOGEN_KEIYODOSI:
				return CatChkYogenKeiyo();
			}
		}
		if (yogenA != YOGEN_KEIYODOSI)
			return 0;
	}
	/* A verb or an adjective before another word. */
	if (yogenA) {
		rentai = CatChkYogenRentai(CATSIDE_A);
		if (josi & CATJOSI_RENTAI && rentai == 1) {
			if (!yogenB) {
				switch (yogenA) {
				case YOGEN_DOSI:
					return 4;
				case YOGEN_KEIYOSI:
				case YOGEN_KEIYODOSI:
					return 2;
				}
			} else {
				return 5;
			}
		}
		if (josi & CATJOSI_NOT_RENTAI && rentai != 1) {
			if (kyoTbl[kyoNoA].hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && CatChkYomiSahenSeigen(CATSIDE_A) != 1)
				return 0;
			return 5;
		}
		if (yogenA != YOGEN_KEIYODOSI)
			return 0;
	}
	/* Two nouns. */
	if (rensetu == 1 && josi & CATJOSI_NONE)
		return 1;
	if (rensetu != 1 && CatChkMeisiFuzokugo(josi, CATSIDE_A) == 1)
		return 4;
	return 0;
}

/* Compares josi with what is after the second word. Returns 1 if it is right, or 0. */
int CAnalysis::CatChkMeisiLocY(unsigned long josi)
{
	short yogenB;
	short rentai;
	short len;

	if (josi & CATJOSI_SETTOGO && !kohoA->suusiLen && !kohoB->suusiLen)
		return 0;
	if (kohoB->affix && !(josi & CATJOSI_SETTOGO))
		return 0;
	len = CatChkFuzokugoLen(CATSIDE_B);
	yogenB = CatChkYogenHinsi(kyoTbl[kyoNoB].hinsi);
	if (len == 0 && josi & CATJOSI_NONE)
		return 1;
	if (yogenB) {
		rentai = CatChkYogenRentai(CATSIDE_B);
		if (josi & CATJOSI_RENTAI && rentai == 1)
			return 1;
		if (josi & CATJOSI_NOT_RENTAI && rentai != 1) {
			if (kyoTbl[kyoNoB].hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN && CatChkYomiSahenSeigen(CATSIDE_B) != 1)
				return 0;
			return 1;
		}
		if (yogenB != YOGEN_KEIYODOSI)
			return 0;
	}
	if (len > 0 && CatChkMeisiFuzokugo(josi, CATSIDE_B) == 1)
		return 1;
	return 0;
}

/* Whether the word has one of the particles after it. */
int CAnalysis::CatChkMeisiFuzokugo(unsigned long josi, short side)
{
	unsigned char *str;
	short len;

	if (CatChkFuzokugoLoc(&str, &len, side) != 1)
		return 0;
	if (CatChkYomiJosi(str, len) & josi)
		return 1;
	return 0;
}

/* Whether what is attached to the first word is right for a category of two nouns. */
int CAnalysis::CatChkMeisiReject(unsigned char *josi)
{
	unsigned char *str;
	short len;
	unsigned long josiA;

	if (CatChkFuzokugoLoc(&str, &len, CATSIDE_A) != 1)
		return 0;
	josiA = CatChkYomiJosi(str, len);
	if (((catDirection == CATDIR_A && josi[0] & CATMEISI_NO_1)
	        || (catDirection == CATDIR_B && josi[0] & CATMEISI_NO_2))
	    && !(josiA & CATJOSI_NO))
		return 0;
	if (!IS_KANA(str[len - 1]))
		return 0;
	return 1;
}

/* A noun and a verb or an adjective (yogen), which is the first word with CATDIR_A, the second one with CATDIR_B. */
int CAnalysis::CatChkYogen(unsigned long josi)
{
	register int yogen;
	short rentai;
	unsigned long josiA;

	if (josi & CATJOSI_SETTOGO && !kohoA->suusiLen && !kohoB->suusiLen)
		return 0;
	if (kohoB->affix && !(josi & CATJOSI_SETTOGO))
		return 0;
	if (catDirection == CATDIR_A) {
		if (!kyoTbl[kyoNoA].hinsi[HINPOS_DOSHI]
		    || (!(kyoTbl[kyoNoB].hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN))
		        && kyoTbl[kyoNoB].hinsi[HINPOS_DOSHI]))
			return 0;
		yogen = CatChkYogenHinsi(kyoTbl[kyoNoA].hinsi);
	} else {
		if (!(!kyoTbl[kyoNoA].hinsi[HINPOS_DOSHI] && kyoTbl[kyoNoB].hinsi[HINPOS_DOSHI]))
			return 0;
		yogen = CatChkYogenHinsi(kyoTbl[kyoNoB].hinsi);
	}
	if (catDirection == CATDIR_B && josi & CATJOSI_NONE && CatChkRensetu() == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return 4;
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return 4;
		}
	}
	if (catDirection == CATDIR_B && CatChkYogenFuzokugo(josi, &josiA) == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return CatChkYogenDosi(josiA);
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return CatChkYogenKeiyo();
		}
	}
	rentai = CatChkYogenRentai(CATSIDE_A);
	if (catDirection == CATDIR_A && josi & CATJOSI_RENTAI && rentai == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return 4;
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return 2;
		}
	}
	if (catDirection == CATDIR_A && josi & CATJOSI_NOT_RENTAI && rentai != 1)
		return 5;
	return 0;
}

/* Whether the word is in the form that goes before a noun (rentai). */
int CAnalysis::CatChkYogenRentai(short side)
{
	register KHSUB *sub = side == CATSIDE_A ? kohoA : kohoB;
	KHSUB *koho = sub;

	if (catMode == CATMODE_AGN_KKR || (side == CATSIDE_A && catMode != CATMODE_BC)) {
		if (koho->kakari == KAKARI_RENTAI)
			return 1;
	} else if (koho->fuzoKind[0] & KATUYOU_RENTAI && (koho->fuzoKind[0] & FUZOKIND_JOSI) != FUZOKIND_JOSI) {
		return 1;
	}
	return 0;
}

/* The kind of verb or adjective: YOGEN_*. */
int CAnalysis::CatChkYogenHinsi(unsigned char *hinsi)
{
	if (hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI)
		return YOGEN_DOSI;
	else if (hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U))
		return YOGEN_KEIYOSI;
	else if (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
		return YOGEN_KEIYODOSI;
	else
		return YOGEN_NONE;
}

/*
 * Whether the particle after the first word is one of josi, or one that takes its place because of the form of the
 * verb, as "ga" for "wo" with a passive. josiA receives the particle that there is.
 */
int CAnalysis::CatChkYogenFuzokugo(unsigned long josi, unsigned long *josiA)
{
	unsigned char *strA;
	unsigned char *strB;
	short lenA;
	short lenB;

	if (CatChkFuzokugoLoc(&strA, &lenA, CATSIDE_A) != 1)
		return 0;
	*josiA = CatChkYomiJosi(strA, lenA);
	if (catMode != CATMODE_AGN_KKR && CatChkYogenReject(*josiA) != 1)
		return 0;
	if (josi & *josiA)
		return 1;
	if (CatChkFuzokugoLoc(&strB, &lenB, CATSIDE_B) != 1)
		return 0;
	/* "ga" becomes "wo" with a causative, "ni" with a passive. */
	if (josi & CATJOSI_GA && *josiA & CATJOSI_WO && CatChkYomiYogenMode(strB, lenB, YOGENMODE_CAUSATIVE) == 1)
		return 1;
	if (josi & CATJOSI_GA && *josiA & CATJOSI_NI && CatChkYomiYogenMode(strB, lenB, YOGENMODE_PASSIVE) == 1
	    && catMode != CATMODE_AGN_KKR && lenA == 1 && !(kyoTbl[kyoNoB].hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE)
	    && !(kyoTbl[kyoNoB].hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && lenB >= 3 && strB[1] == KANA_SA
	        && strB[2] == KANA_RE && CatChkImiHumanAll(CATSIDE_A) != 1))
		return 1;
	/* "wo" becomes "ga" or "no" with a passive and with what is asked below. */
	if (josi & CATJOSI_WO && (*josiA & CATJOSI_GA || (*josiA & CATJOSI_NO && lenA == 1))
	    && CatChkYomiYogenMode(strB, lenB, YOGENMODE_PASSIVE) == 1)
		return 1;
	if (josi & CATJOSI_WO && (*josiA & CATJOSI_GA || (*josiA & CATJOSI_NO && lenA == 1))
	    && CatChkYomiYogenKibo(strB, lenB) == 1)
		return 1;
	if (josi & CATJOSI_WO && (*josiA & CATJOSI_GA || (*josiA & CATJOSI_NO && lenA == 1))
	    && CatChkYomiYogenTeido(strB, lenB) == 1)
		return 1;
	if (josi & CATJOSI_WO && (*josiA & CATJOSI_GA || (*josiA & CATJOSI_NO && lenA == 1))
	    && CatChkYomiYogenKekka(strB, lenB) == 1)
		return 1;
	if (josi & CATJOSI_WO && (*josiA & CATJOSI_GA || (*josiA & CATJOSI_NO && lenA == 1))
	    && CatChkYomiYogenSahenKano(strB, lenB) == 1 && kohoB->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN)
		return 1;
	return 0;
}

/* A verb after a noun: "wo" and "ni", or "ga" and "no" after what is not a person, are better than the others. */
short CAnalysis::CatChkYogenDosi(unsigned long josi)
{
	short rinsetu;

	rinsetu = CatChkRinsetu();
	if (josi & (CATJOSI_WO | CATJOSI_NI)
	    || (josi & (CATJOSI_GA | CATJOSI_NO) && CatChkImiHumanAll(CATSIDE_A) != 1)) {
		if (rinsetu == 1)
			return 2;
		else
			return 3;
	} else {
		if (rinsetu == 1)
			return 4;
		else
			return 5;
	}
}

/* An adjective after a noun. */
int CAnalysis::CatChkYogenKeiyo()
{
	if (CatChkRinsetu() == 1)
		return 4;
	else
		return 5;
}

/*
 * Returns 0 if a word and its predicate do not go together: for what the word is, if they are one next to the other, or
 * for the phrase that is between them.
 */
int CAnalysis::CatChkYogenReject(unsigned long josi)
{
	if (CatChkRinsetu() == 1) {
		if (kohoA->hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN) && catMode != CATMODE_PC
		    && catMode != CATMODE_PB)
			return 0;
		else
			return 1;
	}
	if (josi & CATJOSI_NO && !(answers[catBunNo].hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI))
		return 0;
	if (answers[catBunNo].hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI)
		return 0;
	if (catBunNo != bunNo && answers[catBunNo].len - answers[catBunNo].partLen[KOHOPART_WORD] == 0
	    && (answers[catBunNo].hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	        || answers[catBunNo].hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO))
		return 0;
	return 1;
}

/* Whether the word on the side without the list (catDirection) is the one that its phrase has already. */
int CAnalysis::CatChkDefaultHyokiZok()
{
	short lenA;
	short lenB;
	unsigned short hyokiA[66];
	unsigned short hyokiB[66];

	if (catDirection == CATDIR_A) {
		lenB = kyoTbl[kyoNoB].hyokiLen;
		copynum_w(lenB, (unsigned short *)&kyoBuf[kyoTbl[kyoNoB].hyokiPos], hyokiB);
		hyokiB[lenB] = 0;
		if (yystrcmp_w(hyokiB, defaultHyokiB) == 0)
			return 1;
		else
			return 0;
	} else {
		lenA = kyoTbl[kyoNoA].hyokiLen;
		copynum_w(lenA, (unsigned short *)&kyoBuf[kyoTbl[kyoNoA].hyokiPos], hyokiA);
		hyokiA[lenA] = 0;
		if (yystrcmp_w(hyokiA, defaultHyokiA) == 0)
			return 1;
		else
			return 0;
	}
}

/* Whether there is nothing after the first word, or only one of the particles of CatJosiTbl. */
int CAnalysis::CatChkJosiLimitZok()
{
	unsigned char *str;
	short len;
	short i;

	CatChkFuzokugoLoc(&str, &len, CATSIDE_A);
	if (len > 0) {
		for (i = 0; *CatJosiTbl[i]; i++) {
			if (ystrcmp(CatJosiTbl[i], str) >= 0 && len == mstrlen(CatJosiTbl[i]))
				return 1;
		}
		return 0;
	}
	return 1;
}

/* Returns 0 if the reading begins with the same character many times. */
int CAnalysis::CatChkRenzokuMoji()
{
	register short i;
	unsigned char c;

	if (start < SAME_START_MAX) {
		i = start;
		c = yomi[start];
		for (; i < yomiEnd; i++) {
			if (c != yomi[i])
				break;
		}
		if (i - start >= SAME_CHAR_MAX)
			return 0;
	}
	return 1;
}
