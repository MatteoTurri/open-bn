/*
 * CAnalysis: the proofreading (kousei) of the style (buntai): the polite one (keitai), "tabemasu", and the plain one
 * (joutai), "taberu". The user sees every phrase in the style that the settings ask for, or "the style changes" on a
 * plain phrase after a polite one in the same sentence.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "kana.h"
#include "keitaiso.h"
#include "kouseidata.h"
#include "mstrlen.h"

/*
 * num: of keitaiso. nextBuntai, nextPos: only for KOUSEIBUNTAI_CHANGE, BUNTAI_JOUTAI if a phrase after this one is in
 * the plain style, and the nearest of them. Returns 1 if there is something to show.
 */
int CAnalysis::PrfChkBuntai(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso,
    unsigned short *nextBuntai, short *nextPos)
{
	unsigned short buntai;

	prfPos = 0;
	if (ChkBuntaiMain(bunsetu, num, keitaiso, nextBuntai, nextPos))
		return 1;
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC)
	    || !KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_KIND))
		return 0;

	buntai = BUNTAI_NONE;
	/* HAS_KOUSEI_INFO() is redundant as written; the same below */
	if (HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    && KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK) == KOUSEI_INFO_KEITAI)
		buntai = BUNTAI_KEITAI;
	else if (HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    && KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK) == KOUSEI_INFO_JOUTAI)
		buntai = BUNTAI_KEITAI; /* not BUNTAI_JOUTAI; the engine and its dictionaries never have this value */
	return ChkBuntaiSub(bunsetu, buntai, nextBuntai, nextPos);
}

/* The same, only by the attached words. */
int CAnalysis::ChkBuntaiMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso,
    unsigned short *nextBuntai, short *nextPos)
{
	unsigned short buntai;

	buntai = BUNTAI_NONE;
	if (num == 0)
		return 0;
	if (PrfIsKeitai(bunsetu, num, keitaiso))
		buntai = BUNTAI_KEITAI;
	else if (engine->kouseiBuntai != KOUSEIBUNTAI_KEITAI && PrfChkJoutai(bunsetu, num, keitaiso))
		buntai = BUNTAI_JOUTAI;
	return ChkBuntaiSub(bunsetu, buntai, nextBuntai, nextPos);
}

/* Shows the message for a phrase in this style, if there is one. */
int CAnalysis::ChkBuntaiSub(const CBunsetu &bunsetu, unsigned short buntai, unsigned short *nextBuntai, short *nextPos)
{
	if (buntai == BUNTAI_NONE)
		return 0;
	if (engine->kouseiBuntai == KOUSEIBUNTAI_CHANGE) {
		if (buntai == BUNTAI_JOUTAI) {
			*nextBuntai = buntai;
			*nextPos = bunsetu.GetCurrentPos();
			prfJoutaiPos = prfPos;
		} else if (buntai == BUNTAI_KEITAI /* redundant as written */ && *nextBuntai == BUNTAI_JOUTAI) {
			PrfSetResult(bunsetu, *nextPos, prfJoutaiPos, wzBuntaiMessage);
			*nextBuntai = BUNTAI_NONE;
			return 1;
		}
	} else {
		if (buntai == BUNTAI_KEITAI && engine->kouseiBuntai != KOUSEIBUNTAI_JOUTAI) {
			PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), prfPos, wzKeitaiMessage);
			return 1;
		} else if (buntai == BUNTAI_JOUTAI
		    && engine->kouseiBuntai != KOUSEIBUNTAI_KEITAI /* redundant as written */) {
			PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), prfPos, wzJyoutaiMessage);
			return 1;
		}
	}
	return 0;
}

int CAnalysis::PrfIsKeitai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	short i;
	unsigned short len;
	const unsigned char *str;
	unsigned short j;

	for (i = num - 1; i >= 0; i--) {
		if ((keitaiso[i].kind & KEITAISO_JOSI) == 0)
			break;
	}
	/* A verb that is polite by itself, with nothing but particles after it: "kudasai" */
	if (i == 0 && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_GODAN
	    && bunsetu.GetWordInfo()->hinsi[HINPOS_GODAN2] & GODAN2_MASU
	    && !(bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & ~(KATUYOU_RENYOU | KATUYOU_SYUSI | KATUYOU_MEIREI))) {
		prfPos = keitaiso[0].end;
		return 1;
	}
	if (num < 2)
		return 0;

	for (i = num - 1; i > 0; i--) {
		if (keitaiso[i].kind & KEITAISO_JOSI)
			continue;
		len = keitaiso[i].end - keitaiso[i - 1].end;
		str = bunsetu.GetKanaString() + keitaiso[i - 1].end;
		for (j = 0; j < DESU_TABLE_NUM; j++) {
			if (len == DesuTable[j].len && ystrcmp(DesuTable[j].yomi, str) >= 0) {
				prfPos = keitaiso[i].end;
				return 1;
			} else if (len < DesuTable[j].len) {
				break;
			}
		}
		for (j = 0; j < MASU_TABLE_NUM; j++) {
			if (len == MasuTable[j].len && ystrcmp(MasuTable[j].yomi, str) >= 0) {
				/* "masen", "masenu" */
				if (j == 0 && keitaiso[i + 1].end - keitaiso[i].end == 1
				    && (str[2] == KANA_N || str[2] == KANA_NU))
					prfPos = keitaiso[i + 1].end;
				else
					prfPos = keitaiso[i].end;
				return 1;
			} else if (len < MasuTable[j].len) {
				break;
			}
		}
		/* "nasai", "soudesu" */
		if (len == 3 && ystrcmp((const unsigned char *)"\xC5\xBB\xB2", str) >= 0) {
			prfPos = keitaiso[i].end;
			return 1;
		}
		if (len == 5 && ystrcmp((const unsigned char *)"\xBF\xB3\xC3\xDE\xBD", str) >= 0) {
			prfPos = keitaiso[i].end;
			return 1;
		}
	}

	/* An adjectival noun with the ending "de", then "sita", "site" or "sitara" */
	if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && keitaiso[0].kind & KATUYOU_RENYOU
	    && bunsetu.GetWordInfo()->katuGobiLen == 2 && keitaiso[1].end - keitaiso[0].end == 1
	    && ystrcmp((const unsigned char *)"\xC3\xDE\xBC",
	           bunsetu.GetKanaString() + keitaiso[0].end - bunsetu.GetWordInfo()->katuGobiLen)
	        >= 0
	    && ((keitaiso[2].end - keitaiso[1].end == 1
	            && (bunsetu.GetKanaString()[keitaiso[1].end] == KANA_TA
	                || bunsetu.GetKanaString()[keitaiso[1].end] == KANA_TE))
	        || (keitaiso[2].end - keitaiso[1].end == 2 && bunsetu.GetKanaString()[keitaiso[1].end] == KANA_TA
	            && bunsetu.GetKanaString()[keitaiso[1].end + 1] == KANA_RA))) {
		prfPos = keitaiso[1].end;
		return 1;
	}
	return 0;
}

/* Whether a sentence ends with this phrase, in the plain style. */
int CAnalysis::PrfChkJoutai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	short i;

	if (!PrfIsBunmatu(bunsetu))
		return 0;
	for (i = num - 1; i > 0; i--) {
		if (!(keitaiso[i].kind & KEITAISO_JOSI))
			break;
	}

	if (IsMeirei(bunsetu, i, keitaiso)) {
		if (i == 0 && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
		    && bunsetu.GetWordInfo()->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE
		    && keitaiso[0].kind & KATUYOU_MEIREI)
			prfPos = keitaiso[i].end - bunsetu.GetWordInfo()->katuGobiLen;
		else
			prfPos = keitaiso[i].end;
		return 1;
	}

	/*
	 * A noun: only with "ka", with "no" and a final particle, or with "na no", alone or before a final particle,
	 * "ni" or "de".
	 */
	if (i == 0
	    && ((!bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI]
	            && !(bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI)))
	        || (bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN
	            && bunsetu.GetWordInfo()->katuGobiLen == 0))) {
		if (!IsMeishi(bunsetu) && bunsetu.GetWordInfo()->hyokiNo != HYOKINO_NO_TANGO)
			return 0;
		if (keitaiso[1].kind & KEITAISO_JOSI_SYU && keitaiso[1].end - keitaiso[0].end == 1
		    && bunsetu.GetKanaString()[keitaiso[0].end] == KANA_KA) {
			prfPos = keitaiso[0].end;
			return 1;
		} else if (keitaiso[1].end - keitaiso[0].end == 1 && bunsetu.GetKanaString()[keitaiso[0].end] == KANA_NO
		    && keitaiso[2].kind == KEITAISO_JOSI_SYU) {
			prfPos = keitaiso[1].end;
			return 1;
		} else if (keitaiso[1].end - keitaiso[0].end == 2 && bunsetu.GetKanaString()[keitaiso[0].end] == KANA_NA
		    && (bunsetu.GetKanaString() + keitaiso[0].end)[1] == KANA_NO
		    && (keitaiso[2].end == 0 || keitaiso[2].kind == KEITAISO_JOSI_SYU
		        || (keitaiso[2].kind == KEITAISO_JOSI_KAKU && keitaiso[2].end - keitaiso[1].end == 1
		            && bunsetu.GetKanaString()[keitaiso[1].end] == KANA_NI)
		        || (keitaiso[2].end - keitaiso[1].end == 2
		            && bunsetu.GetKanaString()[keitaiso[1].end] == KANA_TE
		            && (bunsetu.GetKanaString() + keitaiso[1].end)[1] == KANA_DAKUTEN))) {
			prfPos = keitaiso[1].end - 1;
			return 1;
		}
		return 0;
	}

	/* "su", the old form of "suru" */
	if (i == 0 && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_SAHEN2 && keitaiso[0].end == 1
	    && bunsetu.GetKanaString()[0] == KANA_SU)
		return 0;

	if (i + 1 < num && keitaiso[i].kind & (KATUYOU_SYUSI | KATUYOU_RENTAI) && keitaiso[i + 1].kind) {
		if (keitaiso[i].kind & KATUYOU_RENTAI && keitaiso[i + 2].end && keitaiso[i + 1].kind & KEITAISO_JOSI
		    && bunsetu.GetKanaString()[keitaiso[i].end] == KANA_NO
		    && keitaiso[i + 1].end - keitaiso[i].end == 1) {
			if (keitaiso[i + 2].kind == KEITAISO_JOSI_SYU) {
				prfPos = keitaiso[i + 1].end;
				return 1;
			} else {
				return 0;
			}
		} else {
			if ((keitaiso[i + 1].kind & KEITAISO_JOSI_SYU) == KEITAISO_JOSI_SYU
			    || (keitaiso[i].kind & KATUYOU_RENTAI && keitaiso[i + 1].end - keitaiso[i].end == 2
			        && bunsetu.GetKanaString()[keitaiso[i].end] == KANA_TE
			        && (bunsetu.GetKanaString() + keitaiso[i].end)[1] == KANA_MO)) {
				prfPos = keitaiso[i].end;
				return 1;
			}
			if (IsSetuzokuJosiCustom(bunsetu, i + 1, keitaiso)
			    || keitaiso[i + 1].kind == KEITAISO_JOSI_SETUZOKU) {
				prfPos = keitaiso[i].end;
				return 1;
			}
		}
	}
	if (i + 1 == num && keitaiso[i].kind & KATUYOU_SYUSI) {
		prfPos = keitaiso[i].end;
		return 1;
	}
	return 0;
}

/* Whether the morpheme `no` is an imperative (meirei). */
int CAnalysis::IsMeirei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	if (keitaiso[no].kind & KATUYOU_MEIREI) {
		if (keitaiso[no].kind & KATUYOU_KATEI && keitaiso[no + 1].end
		    && keitaiso[no + 1].end - keitaiso[no].end == 2
		    && bunsetu.GetKanaString()[keitaiso[no].end] == KANA_HA
		    && (bunsetu.GetKanaString() + keitaiso[no].end)[1] == KANA_DAKUTEN)
			return 0;
		if (no == 0 && bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_SAHEN
		    && bunsetu.GetWordInfo()->katuGobiLen == 0)
			return 0;
		return 1;
	} else if (no == 0 && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
	    && bunsetu.GetWordInfo()->hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE
	    && bunsetu.GetWordInfo()->katuGobiLen == 0) {
		/* Only at the end of a sentence. */
		unsigned char c;

		c = *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1);
		if (c == KANA_KUTEN || c == '.') {
			return 1;
		} else if (bunsetu.GetCurrentPos() < bunsetu.GetTotalWordNum() - 1) {
			unsigned char next = bunsetu.GetKanaString(bunsetu.GetCurrentPos() + 1)[0];

			if (next == KANA_KUTEN || next == '.' || next == '!' || next == '?')
				return 1;
		}
	}
	return 0;
}

/* Returns BUNTAI_*. */
short CAnalysis::PrfGetBuntai(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso)
{
	short buntai;

	buntai = BUNTAI_NONE;
	if (num > 0) {
		if (PrfIsKeitai(bunsetu, num, keitaiso))
			buntai = BUNTAI_KEITAI;
		else if (PrfChkJoutai(bunsetu, num, keitaiso))
			buntai = BUNTAI_JOUTAI;
	}
	return buntai;
}
