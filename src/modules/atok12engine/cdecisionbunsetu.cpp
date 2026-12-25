/*
 * CDecisionBunsetu: the strings, the grammar and the comparisons of a phrase of the history of decisions.
 * The kana in the code are the 8-bit ones of JIS X 0201.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constanl.h"
#include "constdec.h"
#include "canalysis.h"
#include "cdecision.h"
#include "cdecisionbunsetu.h"
#include "fuzo.h"
#include "hinsianl.h"
#include "htbl2.h"
#include "issonant.h"
#include "mstrlen.h"
#include "system.h"

#define WORD_BE(p) (((p)[0] << 8) + (p)[1])

/* The particles of one kana; then the first kana of "ga" and "de", without the voicing mark. */
#define IS_JOSI_KANA(c) \
	((c) == KANA_NO || (c) == KANA_NI || (c) == KANA_HE || (c) == KANA_TO || (c) == KANA_MO || (c) == KANA_HA || \
	 (c) == KANA_YA || (c) == KANA_WO)
#define IS_JOSI_DAKUTEN_KANA(c) ((c) == KANA_KA || (c) == KANA_TE)

int CDecisionBunsetu::m_bCaseFold = 1;
int CDecisionBunsetu::m_bRomajiYure = 0;
int CDecisionBunsetu::m_bDakutenYure = 0;
int CDecisionBunsetu::m_bSupportDirect = 0;

static unsigned char getFuzoType(const unsigned char *hinsi, const unsigned char *fuzo, int gobiLen, int fuzoLen);

CDecisionBunsetu::CDecisionBunsetu()
{
	mention = 0;
	setBunsetuData(0, 0, 0);
}

CDecisionBunsetu::CDecisionBunsetu(int no, int kind, const unsigned char *rec)
{
	mention = 0;
	setBunsetuData(no, kind, rec);
}

CDecisionBunsetu::~CDecisionBunsetu()
{
	delete[] mention;
}

int CDecisionBunsetu::GetKanaLen(int last) const
{
	int len = rec[0];

	if (last)
		len -= GetFuzoLen() - GetLastFuzoLen();
	return len;
}

const unsigned char *CDecisionBunsetu::GetKanaString() const
{
	const unsigned char *const yomi = getYomiPtr();

	return yomi;
}

void CDecisionBunsetu::GetKanaString(unsigned char *dst) const
{
	copynum(GetKanaLen(0), GetKanaString(), dst);
}

int CDecisionBunsetu::GetFuzoLen() const
{
	const int len = GetKanaLen(0) - GetGokanLen();

	return len;
}

/* Without the punctuation at the end; 0 if that is all there is, or if the word is not only a verb or an adjective. */
int CDecisionBunsetu::GetLastFuzoLen() const
{
	const unsigned char *const fuzo = GetKanaString() + GetGokanLen();
	int len;

	len = GetFuzoLen();
	while (len > 0) {
		unsigned char c = fuzo[len - 1];

		if (IS_KUTOTEN(c))
			len--;
		else
			break;
	}
	if (len > 0) {
		unsigned char hinsi[HINSI_SIZE];

		GetHinsi(hinsi);
		if (IS_YOGEN(hinsi) && !hinsi[HINPOS_MEISHI] && !(hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
		    && !(hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)
		    && !(hinsi[HINPOS_FUKUSHI]
		        & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI))) {
			/* A verb or an adjective. */
		} else {
			len = 0;
		}
	}
	return len;
}

int CDecisionBunsetu::GetKatuGobiLen(int last) const
{
	int len = rec[2];

	if (last && len > 0 && !GetLastFuzoLen())
		len = 0;
	return len;
}

int CDecisionBunsetu::GetGokanLen() const
{
	const int len = rec[3];

	return len;
}

int CDecisionBunsetu::GetMentionLen(int last)
{
	if (last) {
		const int lastFuzoLen = GetLastFuzoLen();
		const int fuzoLen = GetFuzoLen();

		mentionLen = rec[1];
		if (lastFuzoLen == 0) {
			mentionLen = GetGokanMentionLen();
		} else if (fuzoLen == lastFuzoLen + 1) {
			mentionLen--;
		} else if (fuzoLen != lastFuzoLen) {
			/* More than one punctuation mark: they are not taken away */
		}
	} else {
		mentionLen = rec[1];
	}
	return mentionLen;
}

const unsigned short *CDecisionBunsetu::GetMentionString()
{
	if (!mention) {
		mention = new unsigned short[DECBUNSETU_HYOKI_MAX + 1];
		mention[0] = 0;
	}
	if (!mention[0]) {
		const unsigned char *hyoki;

		hyoki = getHyokiPtr();
		const int len = GetMentionLen(0);
		int i;
		for (i = 0; i < len; i++, hyoki += 2)
			mention[i] = WORD_BE(hyoki);
	}
	return mention;
}

void CDecisionBunsetu::GetMentionString(unsigned short *dst)
{
	copynum_w(GetMentionLen(0), GetMentionString(), dst);
}

int CDecisionBunsetu::GetGokanMentionLen() const
{
	const int len = rec[4];

	return len;
}

const unsigned short *CDecisionBunsetu::GetGokanMentionString()
{
	return GetMentionString();
}

void CDecisionBunsetu::GetGokanMentionString(unsigned short *dst)
{
	GetMentionString(dst);
}

/* Returns DEC_KUGIRI_*. */
unsigned char CDecisionBunsetu::GetKugiriInfo() const
{
	const int kugiri = rec[5];

	return kugiri;
}

/*
 * The form of the analysis (HINPOS_*). Of the attributes only HINSI4_NOT_MEISHI is set, if the phrase is a particle.
 * The inflected form is judged from the last kana of the ending, without its voicing mark.
 */
void CDecisionBunsetu::GetHinsi(unsigned char *hinsi) const
{
	m0string(hinsi, HINSI_SIZE);
	copynum(DECREC_HINSI_SIZE, getHinsiPtr(), hinsi + HINPOS_KOYU);

	if (GetKugiriInfo() == DEC_KUGIRI_JOSI) {
		hinsi[NUM_04] |= HINSI4_NOT_MEISHI;
	} else if (GetKugiriInfo() == DEC_KUGIRI_NO_FUZO || (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
	    || !(unsigned char)(hinsi[HINPOS_MEISHI] | hinsi[HINPOS_FUKUSHI] | hinsi[HINPOS_DOSHI])) {
		int len;
		const unsigned char *yomi;
		unsigned char c;

		len = GetKanaLen(0);
		yomi = GetKanaString();
		while (len > 0) {
			c = yomi[len - 1];
			if (IS_KUTOTEN(c))
				len--;
			else
				break;
		}
		if (len < 3 && len <= GetGokanLen()) {
			c = yomi[0];
			if (GetKanaLen(0) == 1) {
				if (IS_JOSI_KANA(c)) {
					const unsigned long code =
					    UCSToAscii((getHyokiPtr()[0] << 8) + getHyokiPtr()[1], 0);

					if (LOBYTE(code) == c && HIBYTE(code) == 0)
						hinsi[NUM_04] |= HINSI4_NOT_MEISHI;
				}
			} else if (GetKanaLen(0) == 2 && yomi[1] == KANA_DAKUTEN && IS_JOSI_DAKUTEN_KANA(c)) {
				const unsigned long code = UCSToAscii((getHyokiPtr()[0] << 8) + getHyokiPtr()[1], 0);

				if (LOBYTE(code) == c && HIBYTE(code) == KANA_DAKUTEN)
					hinsi[NUM_04] |= HINSI4_NOT_MEISHI;
			}
		}
	}

	if (IS_YOGEN(hinsi) || (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)) {
		const int gobiLen = GetKatuGobiLen(0);
		const unsigned char *const gobi = GetKanaString() + GetGokanLen();
		unsigned char c = 0;

		if (gobiLen > 0) {
			c = gobi[gobiLen - 1];
			if (c == KANA_DAKUTEN || c == KANA_HANDAKUTEN)
				c = gobi[gobiLen - 2];
		}
		const unsigned char last = c;

		if (hinsi[HINPOS_DOSHI] & ANLHIN_GODAN) {
			if (last == KANA_A || last == KANA_KA || last == KANA_SA || last == KANA_TA || last == KANA_NA
			    || last == KANA_HA || last == KANA_MA || last == KANA_RA || last == KANA_WA
			    || last == KANA_O || last == KANA_KO || last == KANA_SO || last == KANA_TO
			    || last == KANA_NO || last == KANA_HO || last == KANA_MO || last == KANA_RO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
			} else if (last == KANA_I || last == KANA_KI || last == KANA_SI || last == KANA_TI
			    || last == KANA_NI || last == KANA_HI || last == KANA_MI || last == KANA_RI) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else if (last == KANA_N || last == KANA_SMALL_TU
			    || (last == KANA_I /* redundant as written */
			        && ((hinsi[HINPOS_GODAN] & ANLHIN_GODAN_WA)
			            || (hinsi[HINPOS_GODAN2] & ANLHIN_GODAN_WA2)))) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU | KATUYOU_ONBIN;
			} else if (last == KANA_U || last == KANA_KU || last == KANA_SU || last == KANA_TU
			    || last == KANA_NU || last == KANA_FU || last == KANA_MU || last == KANA_RU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_E || last == KANA_KE || last == KANA_SE || last == KANA_TE
			    || last == KANA_NE || last == KANA_HE || last == KANA_ME || last == KANA_RE) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI | KATUYOU_MEIREI;
			} else {
				/* no form */
			}
		} else if (hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN) {
			if (gobiLen == 0) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN | KATUYOU_RENYOU;
			} else if (last == KANA_RU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_RE) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI;
			} else if (last == KANA_RO || last == KANA_YO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MEIREI;
			} else {
				/* no form */
			}
		} else if (hinsi[HINPOS_DOSHI] & ANLHIN_KAHEN) {
			if (gobiLen == 0 && GetKanaString()[0] == KANA_KO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
			} else if (gobiLen == 0 && GetKanaString()[0] == KANA_KI) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else if (last == KANA_RU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_RE) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI;
			} else if (last == KANA_I) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MEIREI;
			} else {
				/* no form */
			}
		} else if (hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN | ANLHIN_SAHEN2)) {
			if (gobiLen == 0) {
				if (!(hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2)) {
					/* Without its ending it is only a noun. */
					hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI_SAHEN;
					hinsi[HINPOS_DOSHI] &= ~(ANLHIN_SAHEN | ANLHIN_ZAHEN);
					hinsi[HINPOS_KATUYOU] = 0;
				} else if (GetGokanLen() == 1
				    && (GetKanaString()[0] == KANA_SE || GetKanaString()[0] == KANA_SA)) {
					hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
				} else if (GetGokanLen() == 1 && GetKanaString()[0] == KANA_SI) {
					hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
				} else {
					/* no form */
				}
			} else if (last == KANA_RU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_RE) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI;
			} else if (last == KANA_RO || last == KANA_YO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MEIREI;
			} else if (last == KANA_SE || last == KANA_SA) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
			} else if (last == KANA_SI) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else {
				/* no form */
			}
			if (gobiLen > 0 && (hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN) && !hinsi[HINPOS_MEISHI])
				hinsi[HINPOS_MEISHI] |= ANLHIN_MEISHI_SAHEN;
		} else if (hinsi[HINPOS_DOSHI] & (ANLHIN_KEIYOSHI | ANLHIN_KEIYOSHI_U)) {
			if (last == KANA_RO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
			} else if (last == KANA_KU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else if (last == KANA_SMALL_TU || last == KANA_U) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU | KATUYOU_ONBIN;
			} else if (last == KANA_I) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_RE) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI;
			} else {
				/* no form */
			}
		} else if (hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)) {
			if (gobiLen == 0) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_GOKAN;
			} else if (last == KANA_RO) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_MIZEN;
			} else if (last == KANA_SMALL_TU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU | KATUYOU_ONBIN;
			} else if (last == KANA_TE || last == KANA_NI) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else if (last == KANA_TA) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI;
			} else if (last == KANA_NA) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENTAI;
			} else if (last == KANA_RA) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_KATEI;
			} else if (last == KANA_RU) {
				hinsi[HINPOS_KATUYOU] = KATUYOU_SYUSI | KATUYOU_RENTAI;
			} else if (last == KANA_RA) { /* redundant as written */
				hinsi[HINPOS_KATUYOU] = KATUYOU_RENYOU;
			} else {
				/* no form */
			}
		} else {
			/* redundant as written */
		}
	}
}

unsigned long CDecisionBunsetu::GetHyokiNo() const
{
	unsigned long hyokiNo =
	    (no & DEC_BUNSETU_NO_MAX) | (HYOKINO_NO_TANGO | HYOKINO_RIREKI) | (kind ? HYOKINO_LRN_KAKARI : 0);

	hyokiNo = (hyokiNo & ~DEC_HYOKI_NO_MASK) | (1 << ABBREV_NUM_SHIFT); /* one phrase */
	return hyokiNo;
}

/* Returns what the phrase can be attached to (KAKARI_*), judged from the part of speech and from the last kana. */
unsigned char CDecisionBunsetu::GetKakariByJidura(int last) const
{
	unsigned char hinsi[HINSI_SIZE];
	unsigned char kakari = KAKARI_NONE;
	unsigned char type = 0;
	int fuzoLen = last ? GetLastFuzoLen() : GetFuzoLen();
	int gobiLen;

	gobiLen = GetKatuGobiLen(last);
	fuzoLen -= gobiLen;
	const unsigned char c = GetKanaString()[GetKanaLen(last) - 1];
	if (fuzoLen > 0 && IS_KUTOUTEN(c))
		fuzoLen--;
	GetHinsi(hinsi);

	if (fuzoLen == 0
	    && (hinsi[HINPOS_MEISHI] || (hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
	        || (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)
	        || (hinsi[HINPOS_FUKUSHI]
	            & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI)))) {
		if (hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI) {
			kakari = KAKARI_RENTAI;
		} else if ((hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI) || (hinsi[HINPOS_FUKUSHI] & ANLHIN_KANDOSHI)) {
			kakari = KAKARI_DOKURITU;
		} else if (hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI) {
			kakari = KAKARI_TANKANJI;
		} else if (hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI)) {
			kakari = KAKARI_SETTOGO;
		} else if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
			if (hinsi[NUM_00] & 0x08) /* redundant as written */
				kakari = KAKARI_MEISHI_2;
			else
				kakari = KAKARI_MEISHI;
		} else if (hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI) {
			kakari = KAKARI_SUUSI;
		} else if (hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) {
			kakari = KAKARI_RENYOU;
		} else if (hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			if ((hinsi[HINPOS_MEISHI] & ANLHIN_JOSUSHI) && !(hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO))
				kakari = KAKARI_JOSUUSI;
			else
				kakari = KAKARI_SETSUBIGO;
		} else if (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) {
			type = getFuzoType(hinsi, GetKanaString() + GetGokanLen(), gobiLen, fuzoLen);
			if (type == KATUYOU_GOKAN)
				kakari = KAKARI_DOKURITU;
			else if (type == KATUYOU_RENTAI)
				kakari = KAKARI_RENTAI;
			else if (type == KATUYOU_RENYOU)
				kakari = KAKARI_RENYOU;
		}
	} else {
		type = getFuzoType(hinsi, GetKanaString() + GetGokanLen(), gobiLen, fuzoLen);
		if (type & FUZOKIND_JOSI) {
			if ((type & FUZOKIND_KAKU) == FUZOKIND_KAKU)
				kakari = KAKARI_RENYOU_JOSI;
			else if ((type & FUZOKIND_NO) == FUZOKIND_NO)
				kakari = KAKARI_RENTAI;
			else if ((type & ~FUZOKIND_JOSI) & FUZOKIND_NI_TE)
				kakari = KAKARI_RENYOU;
			else if ((type & FUZOKIND_HA) == FUZOKIND_HA && (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
			    && fuzoLen == 1)
				kakari = KAKARI_HA;
			else if ((type & FUZOKIND_TO) == FUZOKIND_TO && IS_YOGEN(hinsi))
				kakari = KAKARI_TO;
			else
				kakari = KAKARI_NONE;
		} else if (type & KATUYOU_RENTAI) {
			kakari = KAKARI_RENTAI;
		} else if ((hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) && (type & KATUYOU_RENYOU) && fuzoLen == 1) {
			kakari = KAKARI_RENYOU;
		} else if (fuzoLen == 0 && (type & KATUYOU_RENYOU)) {
			kakari = KAKARI_RENYOU;
		} else {
			kakari = KAKARI_NONE;
		}
	}
	return kakari;
}

/*
 * What the last of the attached words is, judged from its last kana: a particle (FUZOKIND_*) or an inflected form
 * (KATUYOU_*). fuzo begins with the ending of the word, of gobiLen kana, that fuzoLen does not count.
 */
static unsigned char getFuzoType(const unsigned char *hinsi, const unsigned char *fuzo, int gobiLen, int fuzoLen)
{
	unsigned char type = 0;
	const unsigned char *const str = fuzo + gobiLen;

	if (IS_YOGEN(hinsi) && fuzoLen == 0) {
		return hinsi[HINPOS_KATUYOU];
	} else if (fuzoLen > 0) {
		const int c = str[fuzoLen - 1];

		if (hinsi[HINPOS_MEISHI]) {
			if (fuzoLen == 1 && str[0] == KANA_HE) {
				return FUZOKIND_KAKU;
			} else if (fuzoLen == 2
			    && ((str[0] == KANA_KA && str[1] == KANA_DAKUTEN)
			        || (str[0] == KANA_KA && str[1] == KANA_RA)
			        || (str[0] == KANA_TE && str[1] == KANA_DAKUTEN)
			        || (str[0] == KANA_YO && str[1] == KANA_RI))) {
				return FUZOKIND_KAKU;
			} else if (fuzoLen == 3 && str[0] == KANA_MA && str[1] == KANA_TE && str[2] == KANA_DAKUTEN) {
				return FUZOKIND_KAKU;
			}
		}
		switch (c) {
		case KANA_TE:
			return FUZOKIND_TE;
		case KANA_HA:
			return FUZOKIND_HA;
		case KANA_WO:
		case KANA_NI:
			return FUZOKIND_NI;
		case KANA_TO:
			if (fuzoLen >= 2 && str[fuzoLen - 2] != KANA_KO)
				return FUZOKIND_TO;
		}
		if (c == KANA_NO) {
			if ((fuzoLen >= 2 && str[fuzoLen - 2] == KANA_MO)
			    || (fuzoLen >= 3 && str[fuzoLen - 3] == KANA_TA && str[fuzoLen - 2] == KANA_DAKUTEN))
				return FUZOKIND_JOSI;
			else
				return FUZOKIND_NO;
		}
		if (c == KANA_DAKUTEN) {
			switch (str[fuzoLen - 2]) {
			case KANA_SU:
			case KANA_TE:
				return KATUYOU_RENYOU;
			case KANA_TA:
				return KATUYOU_RENTAI;
			case KANA_HA:
				return FUZOKIND_JOSI;
			}
		} else {
			switch (c) {
			case KANA_KU:
			case KANA_SE:
			case KANA_RI:
			case KANA_RE:
				return KATUYOU_RENYOU;
			case KANA_I:
			case KANA_SU:
			case KANA_TA:
			case KANA_NU:
			case KANA_RU:
			case KANA_N:
				return KATUYOU_SYUSI | KATUYOU_RENTAI;
			case KANA_U:
				return KATUYOU_SYUSI;
			case KANA_NA:
				return KATUYOU_RENTAI;
			case KANA_RA:
				if (fuzoLen >= 2)
					return KATUYOU_KATEI;
			case KANA_YO:
			case KANA_RO:
				return KATUYOU_MEIREI;
			}
		}
	}
	return type;
}

unsigned char CDecisionBunsetu::GetRoute() const
{
	unsigned char route;
	unsigned char hinsi[HINSI_SIZE];

	GetHinsi(hinsi);
	if (IS_YOGEN(hinsi))
		route = KOHOROUTE_KATUYOU;
	else if ((hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL) || (hinsi[HINPOS_MEISHI] & ANLHIN_SUSHI))
		route = KOHOROUTE_TAIGEN;
	else if ((hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) && GetKakariByJidura(0) == KAKARI_RENYOU)
		route = KOHOROUTE_TAIGEN;
	else if (hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI)
		route = KOHOROUTE_TAIGEN;
	else
		route = KOHOROUTE_DOKURITU;
	return route;
}

/* Whether the phrase is only a particle (josi). */
int CDecisionBunsetu::IsJosi(const unsigned char *hinsi) const
{
	if (!(hinsi[NUM_04] & HINSI4_NOT_MEISHI))
		return 0;
	if (GetKugiriInfo() == DEC_KUGIRI_NO_FUZO) {
		return 1;
	} else if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU) {
		if (GetGokanLen() < 3) {
			const unsigned char c = GetKanaString()[0];

			if (GetGokanLen() == 1) {
				if (IS_JOSI_KANA(c)) {
					const unsigned long code =
					    UCSToAscii((getHyokiPtr()[0] << 8) + getHyokiPtr()[1], 0);

					if (LOBYTE(code) == c && HIBYTE(code) == 0)
						return 1;
				}
			} else if (GetGokanLen() == 2 && GetKanaString()[1] == KANA_DAKUTEN
			    && IS_JOSI_DAKUTEN_KANA(c)) {
				const unsigned long code = UCSToAscii((getHyokiPtr()[0] << 8) + getHyokiPtr()[1], 0);

				if (LOBYTE(code) == c && HIBYTE(code) == KANA_DAKUTEN)
					return 1;
			}
		}
		return 0;
	}
	int i;
	for (i = HINPOS_KOYU; i < HINPOS_DOSHI + 1; i++)
		if (hinsi[i])
			break;
	if (i < HINPOS_DOSHI + 1)
		return 0;
	else
		return 1;
}

int CDecisionBunsetu::IsValidData()
{
	const unsigned char *size;

	size = getHinsiPtr() + DECREC_HINSI_SIZE;
	if (size + 2 - rec != WORD_BE(size))
		return 0;

	const unsigned char kugiri = GetKugiriInfo();
	if (kugiri == 0 || kugiri > DEC_KUGIRI_START)
		return 0;

	const int len = GetKanaLen(0);
	if (len == 0) {
		if (!((kugiri == DEC_KUGIRI_NO_FUZO || kugiri == DEC_KUGIRI_START) && GetFuzoLen() == 0
		        && GetKatuGobiLen(0) == 0))
			return 0;
	} else {
		if (len <= 0 /* redundant as written */ || len > 60)
			return 0;
		if (GetFuzoLen() >= len || GetKatuGobiLen(0) > GetFuzoLen())
			return 0;
	}

	if (kugiri == DEC_KUGIRI_NO_FUZO) {
		if (GetMentionLen(0) <= 0 || GetMentionLen(0) > DECBUNSETU_HYOKI_MAX
		    || GetMentionLen(0) != GetGokanMentionLen())
			return 0;
	} else {
		if (GetMentionLen(0) <= 0 || GetGokanMentionLen() > GetMentionLen(0) || GetMentionLen(0) > HYOKI_LEN_MAX
		    || GetGokanMentionLen() > 64)
			return 0;
		/* The attached words may only be written with as many characters as their reading, or less */
		if (!(GetGokanLen() == len && GetGokanMentionLen() == GetMentionLen(0))
		    && !(GetGokanLen() < len && GetGokanMentionLen() < GetMentionLen(0)
		        && GetMentionLen(0) - GetGokanMentionLen() <= len - GetGokanLen()))
			return 0;
	}
	return 1;
}

void CDecisionBunsetu::GetWordInfo(HTBL2 *info, const int last) const
{
	m0string(info, sizeof(HTBL2));
	info->hyokiSize = GetGokanMentionLen() * 2;
	info->fuzoLen = last ? GetLastFuzoLen() : GetFuzoLen();
	info->hyokiNo = GetHyokiNo();
	GetHinsi(info->hinsi);
	info->katuGobiLen = GetKatuGobiLen(last);
	info->kakari = GetKakariByJidura(last);
	info->route = GetRoute();
}

/* Whether the reading is equal to yomi or, without DEC_CMP_EXACT, begins with it. */
int CDecisionBunsetu::CmpWithYomi(const unsigned char *yomi, int len, int flags)
{
	int i;
	const unsigned char *kana;

	kana = GetKanaString();
	const int kanaLen = (flags & DEC_CMP_WHOLE) ? GetKanaLen(0) : GetGokanLen();

	cmpStatus = DECBUNSETU_DIFFERENT;
	if (kanaLen < len) {
		return 0;
	} else if (kanaLen == len) {
		for (i = 0; i < len; i++) {
			if (yomi[i] == kana[i])
				continue;
			if (GetCaseFold() && TO_UPPER(yomi[i]) == TO_UPPER(kana[i]))
				continue;
			return 0;
		}
		cmpStatus = DECBUNSETU_EQUAL;
		return 1;
	} else {
		if (flags & DEC_CMP_EXACT)
			return 0;
		for (i = 0; i < len; i++) {
			if (yomi[i] == kana[i])
				continue;
			if (GetCaseFold() && TO_UPPER(yomi[i]) == TO_UPPER(kana[i]))
				continue;
			return 0;
		}
		if (!GetDakutenYure() && (kana[i] == KANA_DAKUTEN || kana[i] == KANA_HANDAKUTEN))
			return 0;
		cmpStatus = DECBUNSETU_BEGINS;
		return 1;
	}
	return 0; /* redundant as written */
}

/* As CmpWithYomi(), but romaji is compared with the written form. */
int CDecisionBunsetu::CmpWithRomaji(const unsigned char *romaji, int len, int flags)
{
	int i;
	const unsigned char *hyoki;

	hyoki = getHyokiPtr();
	const int hyokiLen = (flags & DEC_CMP_WHOLE) ? GetMentionLen(0) : GetGokanMentionLen();

	cmpStatus = DECBUNSETU_DIFFERENT;
	if (hyokiLen < len) {
		return 0;
	} else if (hyokiLen == len) {
		for (i = 0; i < len; i++, hyoki += 2) {
			if (!cmpRomajiWithHyoki(romaji[i], WORD_BE(hyoki)))
				return 0;
		}
		cmpStatus = DECBUNSETU_EQUAL;
		return 1;
	} else {
		if (flags & DEC_CMP_EXACT)
			return 0;
		for (i = 0; i < len; i++, hyoki += 2) {
			if (!cmpRomajiWithHyoki(romaji[i], WORD_BE(hyoki)))
				return 0;
		}
		cmpStatus = DECBUNSETU_BEGINS;
		return 1;
	}
	return 0; /* redundant as written */
}

int CDecisionBunsetu::cmpRomajiWithHyoki(unsigned char c, unsigned short hyoki)
{
	if (IS_KANA(c))
		return 0;
	if (GetCaseFold())
		c = TO_UPPER(c);
	/* A full-width letter or space is the same as a half-width one. */
	if ((hyoki & 0xFF00) == 0xFF00)
		hyoki += 0x10000 - UCS_ZEN(0);
	else if (hyoki == UCS_SPACE)
		hyoki = ' ';
	if (hyoki < 0x80) {
		if (GetCaseFold())
			hyoki = TO_UPPER(hyoki);
		if (c == hyoki)
			return 1;
	}
	return 0;
}

int CDecisionBunsetu::CmpWithHyoki(const unsigned short *hyoki, int len, int flags)
{
	int i;
	const unsigned char *str;

	str = getHyokiPtr();
	const int strLen = (flags & DEC_CMP_WHOLE) ? GetMentionLen(0) : GetGokanMentionLen();

	cmpStatus = DECBUNSETU_DIFFERENT;
	if (strLen < len) {
		return 0;
	} else if (strLen == len) {
		for (i = 0; i < len; i++, str += 2) {
			if (hyoki[i] != WORD_BE(str))
				return 0;
		}
		cmpStatus = DECBUNSETU_EQUAL;
		return 1;
	} else {
		if (flags & DEC_CMP_EXACT)
			return 0;
		for (i = 0; i < len; i++, str += 2) {
			if (hyoki[i] != WORD_BE(str))
				return 0;
		}
		cmpStatus = DECBUNSETU_BEGINS;
		return 1;
	}
	return 0; /* redundant as written */
}

/* The status that remains is that of the reading, if the written form agrees. */
int CDecisionBunsetu::CmpWithYomiHyoki(const unsigned char *yomi, int yomiLen, const unsigned short *hyoki,
    int hyokiLen, int flags)
{
	if (!CmpWithHyoki(hyoki, hyokiLen, (flags | DEC_CMP_HYOKI) & ~DEC_CMP_WHOLE))
		return 0;
	if (!CmpWithYomi(yomi, yomiLen, flags))
		return 0;
	return 1;
}

int CDecisionBunsetu::GetLastCmpStatus()
{
	return cmpStatus;
}

void CDecisionBunsetu::setBunsetuData(int no, int kind, const unsigned char *rec)
{
	this->no = no;
	this->kind = kind;
	this->rec = rec;
	if (mention)
		mention[0] = 0;
	mentionLen = 0;
}
