/*
 * CAnalysis: the attached words (fuzokugo) of a phrase for the proofreading (kousei), found again one by one as
 * morphemes (keitaiso).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "fuzo.h"
#include "kana.h"
#include "keitaiso.h"
#include "kohotbl.h"
#include "kouseidata.h"
#include "mstrlen.h"

/*
 * Looks for the longest attached word after the morpheme `no`, whose number is fuzoNo, and for those that follow it.
 * Returns 1 if they reach the end of the phrase.
 */
int CAnalysis::PrfFuzoLoop(const KHTBL *kh, const CBunsetu &bunsetu, unsigned short no, tag_KEITAISO *keitaiso,
    short fuzoNo)
{
	int more;
	const unsigned short kanaLen = bunsetu.GetKanaLen();
	const unsigned short top = keitaiso[no].end;
	unsigned short last = kanaLen - 1;

	if (no + 2 > KEITAISO_MAX)
		return 0;

	FUZODATA *const fuzo = new FUZODATA[FUZOREC_MAX];

	for (; top <= last; last--) {
		unsigned short i;
		unsigned short num;

		/* A kana stays together with its voicing mark. */
		if (last + 1 < kanaLen
		    && (*(bunsetu.GetKanaString() + last + 1) == KANA_DAKUTEN
		        || *(bunsetu.GetKanaString() + last + 1) == KANA_HANDAKUTEN))
			continue;
		num = SearchFuzokugo(fuzo, &more, bunsetu.GetKanaString() + top, last - top + 1);
		for (i = 0; i < num; i++) {
			fuzoCur.len = top;
			fuzoCur.hasNext = no > 0;
			if (no)
				fuzoCur.no = fuzoNo;
			else
				fuzoCur.no = FUZO_NONE;
			fuzoCur.next = FUZO_NONE;
			if (FuzoRensetuOK(kh, &fuzo[i], bunsetu.GetKanaString())) {
				keitaiso[no + 1].end = last + 1;
				keitaiso[no + 1].kind = fuzo[i].data[FUZODATA_KIND];
				if (kanaLen <= last + 1) {
					if (!FuzoEndOK(fuzo[i].data)) {
						delete fuzo;
						return 0;
					} else {
						keitaiso[no + 2].end = 0;
						keitaiso[no + 2].kind = 0;
						delete fuzo;
						return 1;
					}
				} else {
					if (PrfFuzoLoop(kh, bunsetu, no + 1, keitaiso, fuzo[i].no)) {
						delete fuzo;
						return 1;
					}
				}
			}
		}
	}
	delete fuzo;
	return 0;
}

/* Makes a candidate of the word of the phrase, for the functions that look for the attached words. */
void CAnalysis::PrfSetKohoBuf(const CBunsetu &bunsetu, KHTBL *kh)
{
	unsigned short kanaLen = bunsetu.GetKanaLen();

	kh->Clear();
	kh->state = KOHOSTATE_FUZO;
	kh->route = bunsetu.GetWordInfo()->route;
	kh->len = kanaLen - (bunsetu.GetWordInfo()->fuzoLen - bunsetu.GetWordInfo()->katuGobiLen);
	kh->partLen[KOHOPART_WORD] = kh->len - bunsetu.GetWordInfo()->katuGobiLen;
	kh->partLen[KOHOPART_GOBI] = kh->len;
	copynum(sizeof(kh->hinsi), bunsetu.GetWordInfo()->hinsi, kh->hinsi);
	if (bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI]
	    || bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
		kh->fuzoKind[0] = kh->hinsi[HINPOS_KATUYOU];
	else
		kh->fuzoKind[0] = 0;
	kh->parsedLen = kanaLen;
}

/* Corrects the kinds of the morphemes where the words before and after show another one, and joins some of them. */
void CAnalysis::ModifyFuzoResult(const CBunsetu &bunsetu, tag_KEITAISO *keitaiso)
{
	unsigned short i;
	unsigned short j;
	unsigned short len = 0;
	const unsigned char *str;
	unsigned char c;

	for (i = 1; keitaiso[i].end; i++)
		;
	/* The marks at the end are no attached words. */
	for (i--; i > 0; i--) {
		c = bunsetu.GetKanaString()[keitaiso[i - 1].end];
		if (keitaiso[i].end - keitaiso[i - 1].end == 1 && keitaiso[i].kind == KATUYOU_GOKAN
		    && !IS_WORD_CHAR(c)) {
			keitaiso[i].end = 0;
			keitaiso[i].kind = 0;
		} else {
			break;
		}
	}

	for (i = 1; keitaiso[i].end; i++) {
		int done = 0;

		len = keitaiso[i].end - keitaiso[i - 1].end;
		str = bunsetu.GetKanaString() + keitaiso[i - 1].end;
		for (j = 0; j < FUZO_MODIFY_NUM; j++) {
			if (keitaiso[i].kind == ModifyData[j].kind && len == ModifyData[j].len
			    && ystrcmp(ModifyData[j].yomi, str) >= 0) {
				keitaiso[i].kind = ModifyData[j].newKind;
				done = 1;
				break;
			} else if (len < ModifyData[j].len) {
				break;
			}
		}
		if (done)
			continue;

		/* The ones that are two attached words: this one and the next. */
		for (j = 0; j < FUZO_CAT_NUM; j++) {
			if (keitaiso[i].kind == CatData[j].kind
			    && keitaiso[i + 1].end - keitaiso[i - 1].end == CatData[j].len
			    && ystrcmp(CatData[j].yomi, str) >= 0) {
				keitaiso[i].kind = CatData[j].newKind;
				done = 1;
				break;
			} else if (keitaiso[i + 1].end - keitaiso[i - 1].end < CatData[j].len) {
				break;
			}
		}
		if (done)
			continue;

		/* "noni" and "node" after an inflected word are one particle. */
		if (!(keitaiso[i - 1].kind & KEITAISO_JOSI) && keitaiso[i - 1].kind & KATUYOU_RENTAI
		    && keitaiso[i].kind & KEITAISO_JOSI && len == 1 && keitaiso[i + 1].end
		    && ((keitaiso[i + 1].end - keitaiso[i - 1].end == 2 && str[0] == KANA_NO && str[1] == KANA_NI)
		        || (keitaiso[i + 1].end - keitaiso[i - 1].end == 3 && str[0] == KANA_NO && str[1] == KANA_TE
		            && str[2] == KANA_DAKUTEN))) {
			keitaiso[i].kind = KEITAISO_JOSI;
			keitaiso[i].end = keitaiso[i + 1].end;
			for (unsigned short k = i + 1; keitaiso[k].end; k++) {
				keitaiso[k].end = keitaiso[k + 1].end;
				keitaiso[k].kind = keitaiso[k + 1].kind;
			}
		}
		/* "no" is a final particle only if nothing, or another final one, follows it. */
		if (keitaiso[i].kind == KEITAISO_JOSI_SYU && len == 1 && str[0] == KANA_NO && keitaiso[i + 1].end
		    && (keitaiso[i + 1].kind & KEITAISO_JOSI_SYU) != KEITAISO_JOSI_SYU)
			keitaiso[i].kind = KEITAISO_JOSI_JUNTAI;
	}

	/* The last one. */
	if (keitaiso[i - 1].kind == KEITAISO_JOSI && len == 1 && str[0] == KANA_KA) {
		keitaiso[i - 1].kind = KEITAISO_JOSI_SYU;
	} else if (keitaiso[i - 1].kind == KATUYOU_MIZEN && len == 1 && str[0] == KANA_N) {
		keitaiso[i - 1].kind = KEITAISO_JOSI_SYU;
	} else if (keitaiso[i - 1].end < bunsetu.GetKanaLen()
	    && (bunsetu.GetKanaString()[keitaiso[i - 1].end] == KANA_KUTEN
	        || bunsetu.GetKanaString()[keitaiso[i - 1].end] == '.')) {
		for (j = 0; j < FUZO_MODIFY_END_NUM; j++) {
			if (keitaiso[i - 1].kind == ModifyDataEnd[j].kind && len == ModifyDataEnd[j].len
			    && ystrcmp(ModifyDataEnd[j].yomi, str) >= 0) {
				keitaiso[i - 1].kind = ModifyDataEnd[j].newKind;
				break;
			} else if (len < ModifyDataEnd[j].len) {
				break;
			}
		}
	}
}

/* Fills keitaiso (KEITAISO_MAX of them), and returns their number, 0 if the phrase cannot be divided. */
int CAnalysis::PrfParseFuzokugo(const CBunsetu &bunsetu, tag_KEITAISO *keitaiso)
{
	KHTBL kh;

	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC)) {
		if (bunsetu.GetWordInfo()->hyokiNo == HYOKINO_NO_TANGO) {
			unsigned short i;

			for (i = 0; i < sizeof(MigiTbl); i++) {
				if (bunsetu.GetKanaString()[0] == MigiTbl[i])
					break;
			}
			if (i >= sizeof(MigiTbl))
				return 0;
		} else if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_SUUSI)) {
			return 0;
		}
	}

	PrfSetKohoBuf(bunsetu, &kh);
	if ((bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI]
	        || bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
	    && !kh.fuzoKind[0] && !bunsetu.GetWordInfo()->katuGobiLen && bunsetu.GetWordInfo()->fuzoLen) {
		if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & (ANLHIN_KEIDO | ANLHIN_KEIDO_TARI))
			kh.fuzoKind[0] = KATUYOU_GOKAN;
		else
			return 0;
	}
	keitaiso[0].end = kh.partLen[KOHOPART_GOBI];
	keitaiso[0].kind = kh.fuzoKind[0];

	ParseFuzoFirst(&kh, bunsetu.GetKanaString());
	if (kh.partLen[KOHOPART_GOBI] == kh.parsedLen)
		return 1;
	if (PrfFuzoLoop(&kh, bunsetu, 0, keitaiso, FUZO_NONE)) {
		short num = 0;

		ModifyFuzoResult(bunsetu, keitaiso);
		for (; keitaiso[num].end; num++)
			;
		return num;
	} else {
		return 0;
	}
}
