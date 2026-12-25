/*
 * CAnalysis: whether two words that the user has already used together, or registered as a pair, go together as they
 * are in the reading; and the parts of speech of the words of these pairs.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "catdata.h"
#include "catjosi.h"
#include "hinsianl.h"
#include "mstrlen.h"

/*
 * The two words are kyoTbl[kyoNoA] and kyoTbl[kyoNoB]; josi are the particles of the pair (CATJOSI_*). Returns
 * CATRES_*, or 0 if the second phrase has a prefix or a numeral.
 */
int CAnalysis::CatChkGakMain(unsigned long josi)
{
	short result;

	if (kohoB->affix)
		return 0; /* NOTE: bug: not CATRES_NONE: CatMatHyoki() takes it for a result and skips the rest */
	if (IS_YOGEN(kyoTbl[kyoNoA].hinsi))
		result = CatChkGakRentai(josi);
	else if (IS_YOGEN(kyoTbl[kyoNoB].hinsi))
		result = CatChkGakYogen(josi);
	else
		result = CatChkGakTaigen(josi);
	return result;
}

/* The first word is a verb or an adjective. */
int CAnalysis::CatChkGakRentai(unsigned long josi)
{
	short yogen;

	yogen = CatChkYogenHinsi(kyoTbl[kyoNoA].hinsi);
	if (josi & CATJOSI_RENTAI && CatChkYogenRentai(CATSIDE_A) == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return CatGetResult(4);
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return CatGetResult(2);
		}
	}
	if (josi & CATJOSI_NOT_RENTAI)
		return CatGetResult(5);
	return CATRES_NONE;
}

/* The second word is a verb or an adjective (yogen), and the first one is not. */
int CAnalysis::CatChkGakYogen(unsigned long josi)
{
	unsigned long josiA;
	short yogen;

	yogen = CatChkYogenHinsi(kyoTbl[kyoNoB].hinsi);
	if (CatChkYogenFuzokugo(josi, &josiA) == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return CatGetResult(CatChkYogenDosi(josiA));
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return CatGetResult(4);
		}
	} else if (josi & CATJOSI_NONE && CatChkRensetu() == 1) {
		switch (yogen) {
		case YOGEN_DOSI:
			return CatGetResult(4);
		case YOGEN_KEIYOSI:
		case YOGEN_KEIYODOSI:
			return CatGetResult(4);
		}
	}
	return CATRES_NONE;
}

/* Neither word is a verb or an adjective: two nouns (taigen). */
int CAnalysis::CatChkGakTaigen(unsigned long josi)
{
	unsigned char *yomi;
	unsigned long fuzoku;
	short len;
	register int rensetu;

	rensetu = CatChkRensetu();
	if (rensetu == 1 && josi & CATJOSI_NONE)
		return CatGetResult(1);
	if (CatChkFuzokugoLoc(&yomi, &len, CATSIDE_A) != 1)
		return CATRES_NONE;
	fuzoku = CatChkYomiJosi(yomi, len);
	if (rensetu != 1 /* redundant as written */ && josi & fuzoku)
		return CatGetResult(4);
	return CATRES_NONE;
}

/* Turns the part of speech of a word of the user (HIN_*) into the form of the analysis. */
void CAnalysis::CatChkUsrHin(unsigned char *hinsi, unsigned char no)
{
	m0string(hinsi, 16);
	hinsi[HINPOS_KOYU] = HinSet[no - 1][0];
	hinsi[HINPOS_MEISHI] = HinSet[no - 1][1];
	hinsi[HINPOS_FUKUSHI] = HinSet[no - 1][2];
	hinsi[HINPOS_DOSHI] = HinSet[no - 1][3];
	if (no >= HIN_KA5 && no <= HIN_HA4) {
		hinsi[HINPOS_GODAN] = VecSet[no - HIN_KA5][0];
		hinsi[HINPOS_GODAN2] = VecSet[no - HIN_KA5][1];
	}
}

/* The same, from the short form of the words that were learnt; returns the size of this form. */
int CAnalysis::CatChkGakHin(unsigned char *hinsi, const unsigned char *src)
{
	m0string(hinsi, 16);
	hinsi[HINPOS_KOYU] = src[0];
	hinsi[HINPOS_MEISHI] = src[1];
	hinsi[HINPOS_FUKUSHI] = src[2];
	hinsi[HINPOS_DOSHI] = src[3];
	if (hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
		hinsi[HINPOS_GODAN] = src[4];
		hinsi[HINPOS_GODAN2] = src[5];
		return 6;
	} else {
		return 4;
	}
}
