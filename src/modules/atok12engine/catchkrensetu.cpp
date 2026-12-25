/*
 * CAnalysis: the questions that the comparison of the categories asks about two phrases, about what is attached to
 * their words (fuzokugo) and about its reading. Where nothing else is said the answer is 1 for yes and 0 for no.
 * `side` is CATSIDE_*.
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
#include "cattbl.h"
#include "global.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"
#include "siji.h"

/* The two words are one next to the other, with nothing between them. */
int CAnalysis::CatChkRensetu()
{
	if (CatChkRinsetu() == 1 && CatChkFuzokugoLen(CATSIDE_A) == 0)
		return 1;
	else
		return 0;
}

/* The two phrases are one next to the other. */
int CAnalysis::CatChkRinsetu()
{
	if (catMode == CATMODE_AC || (catMode == CATMODE_PC && catStep == CATSTEP_AC_APRE_BNOT_ABNG_BCNG)
	    || catMode == CATMODE_AGN_KKR) {
		/* A pointing word (siji) and the phrase after it. */
		if (siji && siji->IsRunning() && siji->GetCatDistance() == 1)
			return 1;
		return 0;
	} else {
		return 1;
	}
}

/* A noun, or the stem of a "na" adjective, and its predicate (jojutu): a verb or an adjective. */
int CAnalysis::CatChkJojutu(unsigned char *hinsiA, unsigned char *hinsiB)
{
	if (hinsiA[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL && IS_YOGEN(hinsiB))
		return 1;
	if (hinsiA[HINPOS_FUKUSHI] & ANLHIN_KEIDO && IS_YOGEN(hinsiB)) {
		if (CatChkYomiKeiyodosi(CATSIDE_A) != 1)
			return 1;
	}
	return 0;
}

/* One of the meanings of the word is a human being. */
int CAnalysis::CatChkImiHumanAll(short side)
{
	unsigned char *imi;
	short no;
	short i;
	short pos;

	if (side == CATSIDE_A)
		no = kyoNoA;
	else
		no = kyoNoB;
	if (kyoTbl[no].hyokiPos == kyoTbl[no].imiPos)
		return 0;
	imi = &kyoBuf[kyoTbl[no].imiPos];
	for (i = 0, pos = 1; i < imi[0]; i++, pos += 2) {
		if (imiHuman[0] == imi[pos] && (imiHuman[1] == ZOKUSEI_ANY || imiHuman[1] == imi[pos + 1]))
			return 1;
	}
	return 0;
}

/* How many characters are attached to the word. */
short CAnalysis::CatChkFuzokugoLen(short side)
{
	register short len;

	if (side == CATSIDE_A)
		len = kohoA->len - kohoA->partLen[KOHOPART_WORD];
	else
		len = kohoB->len - kohoB->partLen[KOHOPART_WORD];
	return len;
}

/* What is attached to the word, in its reading. Returns 0 if there is nothing. */
int CAnalysis::CatChkFuzokugoLoc(unsigned char **str, short *len, short side)
{
	if (side == CATSIDE_A) {
		if ((*len = CatChkFuzokugoLen(CATSIDE_A)) == 0)
			return 0;
		switch (catMode) {
		case CATMODE_BC:
			*str = &yomi[start + kohoA->partLen[KOHOPART_WORD]];
			break;
		case CATMODE_AC:
		case CATMODE_AB:
			*str = &yomi[engine->startA + kohoA->partLen[KOHOPART_WORD] - kohoA->partLen[KOHOPART_SETTOGO]
			    - kohoA->suusiLen];
			break;
		case CATMODE_PC:
		case CATMODE_PB:
			*str = &preBunsetu->yomi[answerP.partLen[KOHOPART_WORD]];
			break;
		case CATMODE_AGN_KKR:
			*str = &yomiA[kohoA->partLen[KOHOPART_WORD]];
			break;
		}
	} else {
		if ((*len = CatChkFuzokugoLen(CATSIDE_B)) == 0)
			return 0;
		switch (catMode) {
		case CATMODE_PC:
		case CATMODE_BC:
		case CATMODE_AC:
			*str = &yomi[startC + kohoB->partLen[KOHOPART_WORD]];
			break;
		case CATMODE_PB:
		case CATMODE_AB:
			*str = &yomi[start + kohoB->partLen[KOHOPART_WORD]];
			break;
		case CATMODE_AGN_KKR:
			*str = &yomiB[kohoB->partLen[KOHOPART_WORD]];
			break;
		}
	}
	return 1;
}

/*
 * Whether koho, that begins at pos, can take the place of `longer`, the phrase that is there now. A noun cannot if its
 * word is shorter and either is only one kana, against a verb, an adjective or the like, or has more than a particle
 * after it. A verb cannot if its phrase is only one kana.
 */
int CAnalysis::CatChkLenReject(KHSUB *koho, KHSUB *longer, short pos)
{
	short len;
	short fuzoLen;
	short end;
	short kutouten;
	unsigned char c1;
	unsigned char c2;
	unsigned char c3;

	end = pos + koho->len;
	if (koho->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	    && longer->partLen[KOHOPART_WORD] > koho->partLen[KOHOPART_WORD]) {
		if (koho->partLen[KOHOPART_WORD] == 1
		    || (koho->partLen[KOHOPART_WORD] == 2 && yomi[pos + 1] == KANA_DAKUTEN)) {
			/* "ki" is good also where "kigaa" is. */
			if (longer->partLen[KOHOPART_WORD] == 4 && yomi[pos] == KANA_KI && yomi[pos + 1] == KANA_KA
			    && yomi[pos + 2] == KANA_DAKUTEN && yomi[pos + 3] == KANA_A)
				return 1;
			if (longer->hinsi[HINPOS_DOSHI] || longer->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO
			    || longer->hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI
			    || longer->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI)
				return 0;
		}
		fuzoLen = koho->len - koho->partLen[KOHOPART_WORD];
		if (fuzoLen >= 2) {
			if (koho->len == 4 && yomi[pos] == KANA_SE && yomi[pos + 1] == KANA_I
			    && yomi[pos + 2] == KANA_KA && yomi[pos + 3] == KANA_MO)
				return 1;
			c1 = yomi[end - 1];
			c2 = c3 = 0;
			if (IS_KUTOUTEN(c1)) {
				kutouten = 1;
				c1 = yomi[end - 2];
				if (fuzoLen >= 3)
					c2 = yomi[end - 3];
				if (fuzoLen >= 4)
					c3 = yomi[end - 4];
			} else {
				kutouten = 0;
				c2 = yomi[end - 2];
				if (fuzoLen >= 3)
					c3 = yomi[end - 3];
			}
			if (fuzoLen == 2 && kutouten == 1)
				return 1;
			/* "kara", "yori", "koso", "sika", "sae", "ga", "de" */
			if ((fuzoLen == 2 && kutouten == 0 /* redundant as written */)
			    || (fuzoLen == 3 && kutouten == 1)) {
				if ((c2 == KANA_KA && c1 == KANA_RA) || (c2 == KANA_YO && c1 == KANA_RI)
				    || (c2 == KANA_KO && c1 == KANA_SO) || (c2 == KANA_SI && c1 == KANA_KA)
				    || (c2 == KANA_SA && c1 == KANA_E)
				    || (c1 == KANA_DAKUTEN && (c2 == KANA_KA || c2 == KANA_TE)))
					return 1;
			}
			/* "made", "demo", "dake" */
			if ((fuzoLen == 3 && kutouten == 0) || (fuzoLen == 4 && kutouten == 1)) {
				if ((c3 == KANA_MA && c2 == KANA_TE && c1 == KANA_DAKUTEN)
				    || (c3 == KANA_TE && c2 == KANA_DAKUTEN && c1 == KANA_MO)
				    || (c3 == KANA_TA && c2 == KANA_DAKUTEN && c1 == KANA_KE))
					return 1;
			}
			/* It is never the same: unk_824C has no word. */
			len = koho->partLen[KOHOPART_WORD] - koho->partLen[KOHOPART_SETTOGO] - koho->suusiLen;
			if (CatChkMemCmp(&yomi[pos + koho->partLen[KOHOPART_SETTOGO] + koho->suusiLen], unk_824C, len)
			    == 0)
				return 1; /* redundant as written */
			return 0;
		}
	}
	if (koho->hinsi[HINPOS_DOSHI] & ANLHIN_KAHEN || koho->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
	    || koho->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2) {
		c1 = yomi[end - 1];
		c2 = yomi[end - 2];
		if (koho->len == 1 || (koho->len == 2 && c1 == KANA_DAKUTEN))
			return 0;
		if (IS_KUTOUTEN(c1) || c1 == ' ') {
			if (koho->len == 2 || (koho->len == 3 && c2 == KANA_DAKUTEN))
				return 0;
		}
	}
	return 1;
}

/* The word from dicYomiStart to dicYomiEnd has a length that is possible, from 1 to 32. */
int CAnalysis::CatChkLenDicGet()
{
	if (dicYomiStart > dicYomiEnd || dicYomiEnd - dicYomiStart >= DIC_YOMI_SIZE - 1)
		return 0;
	else
		return 1;
}

/* `last` is the last character of the reading of koho, `next` the first one after it: a phrase can end there. */
int CAnalysis::CatChkYomiRejectX(unsigned char last, unsigned char next, KHSUB *koho)
{
	short rinsetu;

	rinsetu = CatChkRinsetu();
	if (!IS_KANA(last)) {
		if (rinsetu == 1 && !koho->hinsi[HINPOS_DOSHI] && koho->len - koho->partLen[KOHOPART_WORD] == 1
		    && IS_TOUTEN(last))
			goto next_yomi;
		return 0;
	}
next_yomi:
	if (rinsetu == 0 && !IS_KANA(next))
		return 0;
	return 1;
}

/* `first` is the first character of the second word, `before` the one before it: the word can begin there. */
int CAnalysis::CatChkYomiRejectY(unsigned char first, unsigned char before)
{
	if (!IS_KANA(first))
		return 0;
	if (CatChkRinsetu() != 1 && !IS_KANA(before))
		return 0;
	return 1;
}

/*
 * What is attached to a verb makes it passive (mode YOGENMODE_PASSIVE: "reru") or causative (YOGENMODE_CAUSATIVE:
 * "seru", "su").
 */
int CAnalysis::CatChkYomiYogenMode(unsigned char *str, short len, short mode)
{
	register unsigned char c;
	register short i;

	if (len < 2)
		return 0;
	for (i = len - 1; i > 0; i--) {
		if ((mode == YOGENMODE_PASSIVE && str[i] == KANA_RE)
		    || (mode == YOGENMODE_CAUSATIVE && (str[i] == KANA_SE || str[i] == KANA_SU || str[i] == KANA_SI))) {
			c = str[i - 1];
			if (c == KANA_KA || c == KANA_SA || c == KANA_TA || c == KANA_NA || c == KANA_MA || c == KANA_RA
			    || c == KANA_WA) {
				if (mode == YOGENMODE_PASSIVE && i <= len - 3 && str[i + 1] == KANA_HA
				    && str[i + 2] == KANA_DAKUTEN)
					continue;
				return 1;
			}
			if (i >= 2 && c == KANA_DAKUTEN && (str[i - 2] == KANA_KA || str[i - 2] == KANA_HA)) {
				if (mode == YOGENMODE_PASSIVE && i <= len - 3 && str[i + 1] == KANA_HA
				    && str[i + 2] == KANA_DAKUTEN)
					continue;
				return 1;
			}
		}
	}
	return 0;
}

/* After the ending of the verb there is a wish: "tai", "taku", "takatta", "takereba". */
int CAnalysis::CatChkYomiYogenKibo(unsigned char *str, short len)
{
	short gobiLen;
	short rest;
	unsigned char *p;

	if (len < 2)
		return 0;
	gobiLen = 0;
	if (str[0] == KANA_I || str[0] == KANA_KI || str[0] == KANA_SI || str[0] == KANA_TI || str[0] == KANA_NI
	    || str[0] == KANA_MI || str[0] == KANA_RI)
		gobiLen = 1;
	if (str[1] == KANA_DAKUTEN && (str[0] == KANA_KI || str[0] == KANA_HI))
		gobiLen = 2;
	rest = len - gobiLen;
	if (rest < 2)
		return 0;
	p = str + gobiLen;
	if (p[0] != KANA_TA)
		return 0;
	p++;
	rest--;
	if (rest > 0 /* redundant as written; the same below */ && p[0] == KANA_I)
		return 1;
	if (rest > 0 && p[0] == KANA_KU)
		return 1;
	if (rest >= 3 && p[0] == KANA_KA && p[1] == KANA_SMALL_TU)
		return 1;
	if (rest >= 4 && p[0] == KANA_KE && p[1] == KANA_RE && p[2] == KANA_HA && p[3] == KANA_DAKUTEN)
		return 1;
	return 0;
}

/* After the ending of the verb there is how easy it is: "yasui", "nikui", "zurai", "gatai". */
int CAnalysis::CatChkYomiYogenTeido(unsigned char *str, short len)
{
	short gobiLen;
	short rest;
	unsigned char *p;

	if (len < 3)
		return 0;
	gobiLen = 0;
	if (str[0] == KANA_SMALL_TU || str[0] == KANA_I || str[0] == KANA_SI || str[0] == KANA_N)
		gobiLen = 1; /* NOTE: bug: these are the endings before "te"; that of "yomiyasui" is not here */
	rest = len - gobiLen;
	if (rest < 3)
		return 0;
	p = str + gobiLen;
	if (rest >= 2) { /* redundant as written */
		if (p[0] == KANA_YA && p[1] == KANA_SU)
			return 1;
		if (p[0] == KANA_NI && p[1] == KANA_KU)
			return 1;
	}
	if (rest >= 3) { /* redundant as written */
		if (p[0] == KANA_TU && p[1] == KANA_DAKUTEN && p[2] == KANA_RA)
			return 1;
		if (p[0] == KANA_KA && p[1] == KANA_DAKUTEN && p[2] == KANA_TA)
			return 1;
	}
	return 0;
}

/* After the ending of the verb there is the result of what was done: "te aru", "de aru". */
int CAnalysis::CatChkYomiYogenKekka(unsigned char *str, short len)
{
	short gobiLen;
	short rest;
	unsigned char *p;

	if (len < 3)
		return 0;
	gobiLen = 0;
	if (str[0] == KANA_SMALL_TU || str[0] == KANA_I || str[0] == KANA_SI || str[0] == KANA_N)
		gobiLen = 1;
	rest = len - gobiLen;
	if (rest < 3)
		return 0;
	p = str + gobiLen;
	if (p[0] != KANA_TE)
		return 0;
	p++;
	rest--;
	if (rest >= 2 /* redundant as written */ && p[0] == KANA_A)
		return 1;
	if (rest >= 3 && p[0] == KANA_DAKUTEN && p[1] == KANA_A)
		return 1;
	return 0;
}

/* After a noun that becomes a verb with "suru" (sahen) there is what can be done: "dekiru". */
int CAnalysis::CatChkYomiYogenSahenKano(unsigned char *str, short len)
{
	if (len < 3)
		return 0;
	if (str[0] == KANA_TE && str[1] == KANA_DAKUTEN && str[2] == KANA_KI)
		return 1;
	return 0;
}

/* Returns 0 if there is only "deki" after the word, or nothing. */
int CAnalysis::CatChkYomiSahenSeigen(short side)
{
	unsigned char *str;
	short len;

	if (CatChkFuzokugoLoc(&str, &len, side) != 1)
		return 0;
	if (len == 3 && str[0] == KANA_TE && str[1] == KANA_DAKUTEN && str[2] == KANA_KI)
		return 0;
	return 1;
}

/* The word has the ending of a "na" adjective, "na" or "da". */
int CAnalysis::CatChkYomiKeiyodosi(short side)
{
	unsigned char *str;
	short len;

	if (CatChkFuzokugoLoc(&str, &len, side) != 1)
		return 0;
	if ((len > 0 /* redundant as written */ && str[0] == KANA_NA)
	    || (len >= 2 && str[0] == KANA_TA && str[1] == KANA_DAKUTEN))
		return 1;
	else
		return 0;
}

/* The particle (CATJOSI_*) in what is attached to a word. Returns 0 if there is none. */
unsigned long CAnalysis::CatChkYomiJosi(unsigned char *str, short len)
{
	register short no;
	register short i;
	short josiLen;
	short end;
	short rest;

	if (len <= 0)
		return 0;
	for (no = 0; *CatJosiTbl[no]; no++) {
		for (i = len - 1, rest = 1; i >= 0; i--, rest++) {
			if (ystrcmp(CatJosiTbl[no], &str[i]) >= 0) {
				josiLen = mstrlen(CatJosiTbl[no]);
				if (josiLen > rest)
					continue;
				if (len > i + josiLen
				    && (*(str + i + josiLen) == KANA_DAKUTEN
				        || *(str + i + josiLen) == KANA_HANDAKUTEN))
					continue;
				end = i + josiLen;
				/* With a form of "suru" or "naru" after it, it is not a particle of the noun. */
				if (len - end >= 3
				    && (str[end] == KANA_SA || str[end] == KANA_SI || str[end] == KANA_SU))
					return 0;
				if (len - end >= 2 && str[end] == KANA_NA
				    && (str[end + 1] == KANA_RU || str[end + 1] == KANA_RI))
					return 0;
				switch (no) {
				case JOSINO_GA:
					if (len - i == 2)
						return CATJOSI_GA;
					if (IS_TOUTEN(str[len - 1]) && len - i == 3)
						return CATJOSI_GA;
					return 0;
				case JOSINO_NO:
					if (len - i == 1)
						return CATJOSI_NO;
					if (IS_TOUTEN(str[len - 1]) && len - i == 2)
						return CATJOSI_NO;
					if (len - end > 0 /* redundant as written */ && len - end < 3
					    && str[end] != KANA_MI)
						return 0;
					continue;
				case JOSINO_WO:
					return CATJOSI_WO;
				case JOSINO_NI:
					return CATJOSI_NI;
				case JOSINO_HE:
					return CATJOSI_HE;
				case JOSINO_TO:
					return CATJOSI_TO;
				case JOSINO_YORI:
					return CATJOSI_YORI;
				case JOSINO_KARA:
					if (i == 2 && str[0] == KANA_TA && str[1] == KANA_DAKUTEN)
						return 0; /* "dakara" */
					return CATJOSI_KARA;
				case JOSINO_MADE:
					return CATJOSI_OTHER;
				case JOSINO_DEMO:
					return CATJOSI_DE | CATJOSI_OTHER;
				case JOSINO_DE:
					return CATJOSI_DE;
				case JOSINO_HA:
					return CATJOSI_HA;
				case JOSINO_MO:
					return CATJOSI_MO;
				case JOSINO_KOSO:
					return CATJOSI_OTHER;
				case JOSINO_SIKA:
					return CATJOSI_OTHER;
				case JOSINO_SAE:
					return CATJOSI_OTHER;
				case JOSINO_SURA:
					return CATJOSI_OTHER;
				case JOSINO_DAKE:
					return CATJOSI_OTHER;
				case JOSINO_BAKARI:
					return CATJOSI_OTHER;
				case JOSINO_KURAI:
					return CATJOSI_OTHER;
				case JOSINO_GURAI:
					return CATJOSI_OTHER;
				case JOSINO_NADO:
					return CATJOSI_OTHER;
				case JOSINO_NANKA:
					return CATJOSI_OTHER;
				case JOSINO_NANTE:
					return CATJOSI_OTHER;
				case JOSINO_HODO:
					return CATJOSI_OTHER;
				case JOSINO_DATTE:
					return CATJOSI_OTHER;
				case JOSINO_YA:
					if (len == 1)
						return CATJOSI_TOTEN;
					else
						return 0;
				case JOSINO_KA:
					if (len == 1)
						return CATJOSI_TOTEN;
					else
						return 0;
				case JOSINO_TOTEN1:
					if (len == 1)
						return CATJOSI_TOTEN;
					else
						return 0;
				case JOSINO_TOTEN2:
					if (len == 1)
						return CATJOSI_TOTEN;
					else
						return 0;
				}
				return 0; /* redundant as written */
			}
		}
	}
	return 0;
}

/* The same for the new examination: there must be only a particle, and at most a comma or a full stop after it. */
unsigned long CAnalysis::CatChkYomiAgnJosi(unsigned char *str, short len)
{
	unsigned char c1;
	unsigned char c2;

	if (len <= 0)
		return 0;
	c1 = str[len - 1];
	if (IS_KUTOUTEN(c1))
		len--;
	if (len == 1) {
		c1 = str[len - 1];
		switch (c1) {
		case KANA_WO:
			return CATJOSI_WO;
		case KANA_NI:
			return CATJOSI_NI;
		case KANA_HE:
			return CATJOSI_HE;
		case KANA_TO:
			return CATJOSI_TO;
		case KANA_HA:
			return CATJOSI_HA;
		case KANA_MO:
			return CATJOSI_MO;
		}
		return 0;
	}
	if (len == 2) {
		c1 = str[len - 1];
		c2 = str[len - 2];
		if (c2 == KANA_KA && c1 == KANA_DAKUTEN)
			return CATJOSI_GA;
		if (c2 == KANA_TE && c1 == KANA_DAKUTEN)
			return CATJOSI_DE;
		if (c2 == KANA_KA && c1 == KANA_RA)
			return CATJOSI_KARA;
		if (c2 == KANA_YO && c1 == KANA_RI)
			return CATJOSI_YORI;
		return 0;
	}
	return 0;
}

/* Returns 0 if they are the same, or the difference of the first characters that are not. */
short CAnalysis::CatChkMemCmp(unsigned char *a, unsigned char *b, short len)
{
	register short i;

	for (i = 0; i < len && *a == *b; i++, a++, b++)
		;
	if (i == len)
		return 0;
	else
		return *a - *b;
}
