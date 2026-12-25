/*
 * CAnalysis: the proofreading (kousei) of the modifiers (syusyoku): three or more one after another, one of them a noun
 * with "no", so that it is not clear (aimai) which word the first one goes with: in "kireina tomodati no ie no niwa"
 * the friend, the house or the garden can be the beautiful one. The user sees "one modifier after another" on the last.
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

/* Whether the phrase modifies a noun. */
int CAnalysis::PrfIsSyusyoku(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso)
{
	if (IsNiyoru(bunsetu, num, keitaiso)) {
		if (!IsKeishikiMeishi(bunsetu, 0))
			return 1;
		else
			return 0;
	} else {
		return IsRentai(bunsetu, num, keitaiso);
	}
}

/*
 * num: of keitaiso. count, pos: how many modifiers follow this phrase, one after another, and which is the last one in
 * the text. nikansuru: the phrase after this one is one of JyosiSoutouData. withNo: one of them is a noun with "no".
 * Returns 1 if there is something to show.
 */
int CAnalysis::PrfChkSyusyoku(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *count,
    int *nikansuru, int *withNo, short *pos)
{
	int ret;
	int syusyoku;
	int isNikansuru; /* this phrase is one of JyosiSoutouData */

	ret = ChkSyusyokuMain(bunsetu, num, keitaiso, count, nikansuru, withNo, pos);
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) || !HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    || !KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK))
		return ret;

	/* The word itself can have a modifier or a "no" in it. */
	isNikansuru = *nikansuru;
	*nikansuru = 0;
	syusyoku = HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi) /* redundant as written */
	    && bunsetu.GetWordInfo()->hinsi[HINPOS_KOUSEI] & ANLHIN_KOUSEI_RENTAI;
	if (*count >= 2 && syusyoku) {
		const int hasNo = *withNo;

		*count = 0;
		*withNo = 0;
		CBunsetu first(engine, manager, *pos);
		if (hasNo && !PrfIsBunmatu(first) && ConfirmRentai(first)) {
			PrfSetResult(bunsetu, *pos, 0, wzAimaiMessage);
			return 1;
		} else {
			return 0;
		}
	}
	if (syusyoku || (!isNikansuru && Chk1JyoshiKouseiInfo(bunsetu, JYOSHI_NO) > 0)) {
		*withNo |= Chk1JyoshiKouseiInfo(bunsetu, JYOSHI_NO) > 0;
		if (++*count == 1) {
			*pos = bunsetu.GetCurrentPos();
			if (PrfIsBunmatu(bunsetu) || !ConfirmRentai(bunsetu))
				*count = 0;
		}
		return ret;
	}
	*count = 0;
	*withNo = 0;
	return ret;
}

/* The same, only by the word and by what is attached to it. */
int CAnalysis::ChkSyusyokuMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, unsigned short *count,
    int *nikansuru, int *withNo, short *pos)
{
	int prevNikansuru;
	int syusyoku;
	int keishiki;
	int no; /* there is a noun with "no" */

	prevNikansuru = *nikansuru;
	*nikansuru = 0;
	/* Two nouns one after another are one word. */
	if (!prevNikansuru && *count && num < 2 && IsMeishi(bunsetu) && !bunsetu.GetWordInfo()->fuzoLen) {
		CBunsetu next(engine, manager, bunsetu.GetCurrentPos() + 1);

		if (IsMeishi(next))
			return 0;
	}
	if (!prevNikansuru && IsNikansuru(bunsetu, num, keitaiso)) {
		*nikansuru = 1;
		if (!*count)
			*pos = bunsetu.GetCurrentPos();
		return 0;
	}

	keishiki = IsMeishi(bunsetu) && IsKeishikiMeishi(bunsetu, 0);
	syusyoku = 0;
	if (!keishiki) {
		if (prevNikansuru) {
			syusyoku = IsMeishiNi(bunsetu, num, keitaiso);
		} else if (IsNiyoru(bunsetu, num, keitaiso)) {
			syusyoku = 1;
		} else {
			syusyoku = IsRentai(bunsetu, num, keitaiso);
			if (syusyoku && *count < 2 && IsRentaiStartOnly(bunsetu, num, keitaiso))
				syusyoku = 0;
		}
	}
	if (*count >= 2 && syusyoku) {
		no = *withNo;
		*count = 0;
		*withNo = 0;
		CBunsetu first(engine, manager, *pos);
		if (no && !PrfIsBunmatu(first) && ConfirmRentai(first)) {
			PrfSetResult(bunsetu, *pos, 0, wzAimaiMessage);
			return 1;
		} else {
			return 0;
		}
	}

	no = 0;
	if (syusyoku || (!prevNikansuru && !keishiki && (no = IsMeishiNo(bunsetu, num, keitaiso)))) {
		*withNo |= no;
		if (++*count == 1) {
			if (!prevNikansuru)
				*pos = bunsetu.GetCurrentPos();
			CBunsetu first(engine, manager, *pos);
			if (PrfIsBunmatu(first) || !ConfirmRentai(first))
				*count = 0;
		}
		return 0;
	}
	*count = 0;
	*withNo = 0;
	return 0;
}

/* Whether the phrase, which can modify a noun, does so: by its own form, or because the next one is a noun. */
int CAnalysis::ConfirmRentai(const CBunsetu &bunsetu)
{
	if (IsMeishi(bunsetu)) {
		if ((bunsetu.GetWordInfo()->fuzoLen == 1
		        && *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1) == KANA_NO)
		    || (HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
		        && bunsetu.GetWordInfo()->hinsi[HINPOS_KOUSEI] & ANLHIN_KOUSEI_RENTAI
		        && bunsetu.GetWordInfo()->fuzoLen < 3))
			return 1;
	} else if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI) {
		return 1;
	}
	if (bunsetu.GetCurrentPos() < bunsetu.GetTotalWordNum() - 1) {
		CBunsetu next(engine, manager, bunsetu.GetCurrentPos() + 1);

		if (IsMeishi(next))
			return 1;
	}
	return 0;
}

/* Whether the phrase ends in the form before a noun (rentai) and is none of those too usual to be a modifier. */
int CAnalysis::IsRentai(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	unsigned short i;

	if (!num)
		return 0;
	if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI) {
		if (bunsetu.GetMentionLen() == 2 * sizeof(unsigned short)) {
			for (i = 0; i < HYOKI_EXCEPTION_NUM; i++) {
				if (ystrcmp_w(apwzHyokiExceptionData[i], bunsetu.GetMentionString()) >= 0)
					return 0;
			}
		}

		const unsigned short len = bunsetu.GetKanaLen();

		for (i = 0; i < YOMI_EXCEPTION_NUM; i++) {
			if (aYomiExceptionData[i].len == len
			    && ystrcmp(aYomiExceptionData[i].yomi, bunsetu.GetKanaString()) >= 0)
				return 0;
			else if (aYomiExceptionData[i].len > len)
				break;
		}
		return 1;
	} else if ((keitaiso[num - 1].kind & (KATUYOU_RENTAI | KEITAISO_JOSI)) == KATUYOU_RENTAI) {
		if (bunsetu.GetMentionLen() == 2 * sizeof(unsigned short)) {
			for (i = 0; i < HYOKI_EXCEPTION_NUM; i++) {
				if (ystrcmp_w(apwzHyokiExceptionData[i], bunsetu.GetMentionString()) >= 0)
					return 0;
			}
		}
		if (num >= 2) {
			const unsigned char *str = bunsetu.GetKanaString() + keitaiso[num - 2].end;
			const unsigned short len = keitaiso[num - 1].end - keitaiso[num - 2].end;

			/* "aru", "nai" and "naku" only after the form for a negation (mizen): "tabe-nai" */
			if (len == 2
			    && ((str[0] == KANA_A && str[1] == KANA_RU) || (str[0] == KANA_NA && str[1] == KANA_I)
			        || (str[0] == KANA_NA && str[1] == KANA_KU))) {
				if ((keitaiso[num - 2].kind & (KATUYOU_MIZEN | KEITAISO_JOSI)) == KATUYOU_MIZEN)
					return 1;
				else
					return 0;
			}
		}
		return 1;
	}
	return 0;
}

/* Whether the phrase, with some other particle in it, can only be the first one of the modifiers. */
int CAnalysis::IsRentaiStartOnly(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	unsigned short i;

	if ((keitaiso[num - 1].kind & (KATUYOU_RENTAI | KEITAISO_JOSI)) == KATUYOU_RENTAI) {
		if (IsJyoshiTukiWord(bunsetu))
			return 1;
		if (num > 2) {
			for (i = 1; i < num - 1; i++) {
				if (keitaiso[i].kind & KEITAISO_JOSI) {
					/* "te" and "de" after an inflected word are not counted. */
					if ((keitaiso[i - 1].kind & (KATUYOU_RENYOU | KEITAISO_JOSI)) == KATUYOU_RENYOU
					    && bunsetu.GetKanaString()[keitaiso[i - 1].end] == KANA_TE
					    && (keitaiso[i].end - keitaiso[i - 1].end == 1
					        || (keitaiso[i].end - keitaiso[i - 1].end == 2
					            && bunsetu.GetKanaString()[keitaiso[i - 1].end + 1]
					                == KANA_DAKUTEN)))
						continue;
					return 1;
				}
			}
		}
	} else if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_RENTAISHI /* redundant as written */
	    && IsJyoshiTukiWord(bunsetu)) {
		return 1;
	}
	return 0;
}

/* Whether the word of the dictionary begins with the particle "to" (jyoshi-tuki): "to iu", "to omou". */
int CAnalysis::IsJyoshiTukiWord(const CBunsetu &bunsetu)
{
	unsigned short i;

	if (bunsetu.GetKanaLen() < 2)
		return 0;

	const unsigned char *str = bunsetu.GetKanaString() + 1;
	const unsigned short len = bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen;

	if (bunsetu.GetKanaString()[0] == KANA_TO && WC_FULLWIDTH_KANA_TO == bunsetu.GetMentionString()[0]) {
		for (i = 0; i < TOTUKI_NUM; i++) {
			if (len - 1 == ToTukiWordData[i].len && ystrcmp(ToTukiWordData[i].yomi, str) >= 0)
				return 1;
			else if (len < ToTukiWordData[i].len)
				break;
		}
	}
	return 0;
}

/* Whether the phrase is a noun with "niyoru" (by). */
int CAnalysis::IsNiyoru(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	if (IsMeishi(bunsetu) && bunsetu.GetWordInfo()->fuzoLen == 3
	    && ystrcmp(cszNiyoru, bunsetu.GetKanaString() + bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen) >= 0)
		return 1;
	return 0;
}

/* Whether the phrase is a verb that, after a noun with "ni", does the work of a particle: "kansuru" (about). */
int CAnalysis::IsNikansuru(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	short i;

	for (i = 0; i < JYOSI_NUM; i++) {
		if (bunsetu.GetKanaLen() == JyosiSoutouData[i].len
		    && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & JyosiSoutouData[i].hinsi
		    && ystrcmp(JyosiSoutouData[i].yomi, bunsetu.GetKanaString()) >= 0
		    && (ystrcmp_w(JyosiSoutouData[i].hyoki[0], bunsetu.GetMentionString()) >= 0
		        || ystrcmp_w(JyosiSoutouData[i].hyoki[1], bunsetu.GetMentionString()) >= 0))
			return 1;
	}
	return 0;
}

/* Whether the phrase is a noun with "no". */
int CAnalysis::IsMeishiNo(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	if (!IsMeishi(bunsetu))
		return 0;
	if ((!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) || (num == 2 && keitaiso[1].kind & KEITAISO_JOSI))
	    && bunsetu.GetWordInfo()->fuzoLen == 1 && *(bunsetu.GetKanaString() + bunsetu.GetKanaLen() - 1) == KANA_NO)
		return 1;
	return 0;
}

/* Whether the phrase is a noun with "ni". */
int CAnalysis::IsMeishiNi(const CBunsetu &bunsetu, unsigned short num, const tag_KEITAISO *keitaiso)
{
	if (!IsMeishi(bunsetu))
		return 0;
	if ((!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) || num == 2) && bunsetu.GetWordInfo()->fuzoLen == 1
	    && bunsetu.GetKanaString()[keitaiso[0].end] == KANA_NI)
		return 1;
	return 0;
}
