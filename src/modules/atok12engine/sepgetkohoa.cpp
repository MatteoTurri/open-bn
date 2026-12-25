/*
 * CAnalysis: what a phrase of the answer can be attached to (kakari), and what can follow it.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "fuzo.h"
#include "hinsianl.h"
#include "mstrlen.h"

/* Gives to the phrase A the parts of speech that the category has chosen for it. */
void CAnalysis::SepGetKohoA()
{
	unsigned char kakari;

	copynum(sizeof(catBufA.hinsi), catBufA.hinsi, subKohoA.hinsi);
	kakari = SepGetAnsKakari(&subKohoA);
	subKohoA.kakari = kakari;
}

/* Returns KAKARI_*, by the last attached word or by the ending, or by the word if it has neither. */
int CAnalysis::SepGetAnsKakari(ANSTBL *ans)
{
	unsigned char kakari = KAKARI_NONE;
	const unsigned char kind = ans->fuzoKind[0];
	const unsigned char fuzoLen = ans->len - ans->partLen[KOHOPART_GOBI];

	if (fuzoLen == 0
	    && (ans->hinsi[HINPOS_MEISHI] || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI
	        || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI
	        || ans->hinsi[HINPOS_FUKUSHI]
	            & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI))) {
		if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI) {
			kakari = KAKARI_RENTAI;
		} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI
		    || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI) {
			kakari = KAKARI_DOKURITU;
		} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI) {
			kakari = KAKARI_TANKANJI;
		} else if (ans->hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI)) {
			kakari = KAKARI_SETTOGO;
		} else if (ans->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			if (ans->hinsi[NUM_00] & 0x08)
				kakari = KAKARI_MEISHI_2;
			else
				kakari = KAKARI_MEISHI;
		} else if (ans->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
			kakari = KAKARI_SUUSI;
		} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) {
			kakari = KAKARI_RENYOU;
		} else if (ans->hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			if (ans->hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI
			    && (ans->suusiLen || !(ans->hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO)
			        || ans->hinsi[NUM_04] & HINSI4_NO_DIC))
				kakari = KAKARI_JOSUUSI;
			else
				kakari = KAKARI_SETSUBIGO;
		} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) {
			if (kind == KATUYOU_GOKAN)
				kakari = KAKARI_DOKURITU;
			else if (kind == KATUYOU_RENTAI)
				kakari = KAKARI_RENTAI;
			else if (kind == KATUYOU_RENYOU)
				kakari = KAKARI_RENYOU;
		}
	} else if (kind & FUZOKIND_JOSI) {
		if ((kind & FUZOKIND_KAKU) == FUZOKIND_KAKU)
			kakari = KAKARI_RENYOU_JOSI;
		else if ((kind & FUZOKIND_NO) == FUZOKIND_NO)
			kakari = KAKARI_RENTAI;
		else if ((kind & ~FUZOKIND_JOSI) & FUZOKIND_NI_TE)
			kakari = KAKARI_RENYOU;
		else if ((kind & FUZOKIND_HA) == FUZOKIND_HA && ans->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU
		    && fuzoLen == 1)
			kakari = KAKARI_HA;
		else if ((kind & FUZOKIND_TO) == FUZOKIND_TO
		    && (ans->hinsi[HINPOS_DOSHI] || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO))
			kakari = KAKARI_TO;
		else
			kakari = KAKARI_NONE; /* redundant as written; the same below */
	} else if (kind & KATUYOU_RENTAI) {
		kakari = KAKARI_RENTAI;
	} else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI && kind & KATUYOU_RENYOU && fuzoLen == 1) {
		kakari = KAKARI_RENYOU;
	} else if (fuzoLen == 0 && kind & KATUYOU_RENYOU) {
		kakari = KAKARI_RENYOU;
	} else {
		kakari = KAKARI_NONE;
	}
	return kakari;
}

/* Returns KOHOROUTE_*, by the word. */
int CAnalysis::SepGetAnsRoute(ANSTBL *ans)
{
	register unsigned char route;

	if (ans->hinsi[HINPOS_DOSHI] || ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO)
		route = KOHOROUTE_KATUYOU;
	else if (ans->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL || ans->hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI)
		route = KOHOROUTE_TAIGEN;
	else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI && ans->kakari == KAKARI_RENYOU)
		route = KOHOROUTE_TAIGEN;
	else if (ans->hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
		route = KOHOROUTE_TAIGEN;
	else
		route = KOHOROUTE_DOKURITU;
	return route;
}
