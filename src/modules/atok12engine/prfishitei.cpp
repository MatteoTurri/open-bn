/*
 * CAnalysis: the proofreading (kousei) of the negations (hitei): two of them in one sentence, as in "nai koto ha nai"
 * (it is not that there is none), which are better said in the affirmative. The user sees "one negation after another"
 * on the second one.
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
#include "kohotbl.h"
#include "kouseidata.h"
#include "mstrlen.h"

int CAnalysis::PrfIsHitei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	return IsHitei(bunsetu, no, keitaiso, 1);
}

/*
 * num: of keitaiso. hitei, pos: there is a negation in the phrases that follow, and in which one. youni: the same for
 * an unclear negation after "youni", which nothing sets. Returns 1 if there is something to show.
 */
int CAnalysis::PrfChkHitei(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, int *hitei, int *youni,
    short *pos)
{
	unsigned short ret;

	ret = ChkHiteiMain(bunsetu, num, keitaiso, hitei, youni, pos);
	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) || !HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi)
	    || !KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi, ANLHIN_KOUSEI_MASK))
		return ret; /* redundant as written */
	/* The dictionaries have nothing about the negations. */
	return ret;
}

/* The morphemes of the phrase, from the last one to the word. */
int CAnalysis::ChkHiteiMain(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso, int *hitei, int *youni,
    short *pos)
{
	short i;

	for (i = num - 1; i >= 0; i--) {
		if (*hitei || *youni) {
			if (IsHiteiAbort(bunsetu, i, keitaiso)) {
				*hitei = *youni = 0;
				continue;
			}
			if (i > 0 && keitaiso[i].kind & KEITAISO_JOSI) {
				/* The sentence of the negation begins after these particles. */
				if (keitaiso[i].kind == KEITAISO_JOSI_SYU) {
					*hitei = *youni = 0;
					continue;
				} else if (IsSetuzokuJosi(bunsetu, i, keitaiso)) {
					/* Not after "te" and "de", if what stands before is no negation. */
					if (!((keitaiso[i - 1].kind & (KATUYOU_RENYOU | KEITAISO_JOSI))
					            == KATUYOU_RENYOU
					        && bunsetu.GetKanaString()[keitaiso[i - 1].end] == KANA_TE
					        && (keitaiso[i].end - keitaiso[i - 1].end == 1
					            || (keitaiso[i].end - keitaiso[i - 1].end == 2
					                && bunsetu.GetKanaString()[keitaiso[i - 1].end + 1]
					                    == KANA_DAKUTEN)))
					    || IsHitei(bunsetu, i - 1, keitaiso, 1)) {
						*hitei = *youni = 0;
						continue;
					}
				} else if (keitaiso[i].kind != KEITAISO_JOSI_JUNTAI) {
					*youni = 0;
					continue;
				}
			}
		}

		if (IsHitei(bunsetu, i, keitaiso, *hitei)) {
			if (*hitei) {
				if (IsPossibleFukubun(bunsetu, i, num, keitaiso, *pos)) {
					*pos = bunsetu.GetCurrentPos();
					continue;
				}
				*hitei = *youni = 0;
				if (IsToui(bunsetu, *pos, i, keitaiso) || IsKanyu(bunsetu, i, keitaiso)) {
					return 0;
				} else {
					PrfSetResult(bunsetu, *pos, 0, wzNijyuHiteiMessage);
					return 1;
				}
			} else if (!*youni) {
				if (!IsKanyu(bunsetu, i, keitaiso) && !IsKatei(bunsetu, i, keitaiso))
					*hitei = 1;
				*pos = bunsetu.GetCurrentPos();
				continue;
			}
		} else {
			if (*youni) {
				/* wzYouniHiteiMessage is not shown. */
			}
		}
	}
	return 0;
}

/*
 * Whether the morpheme `no` divides what stands before it from the negation after it: a conjunction, a noun that is not
 * a formal one, "tame", "hazu", "hoka", "wake", "dake", "kamo".
 */
int CAnalysis::IsHiteiAbort(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	if (no == 0) {
		if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_SETSUZOKUSHI)
			return 1;
		if (IsMeishi(bunsetu) || bunsetu.GetWordInfo()->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
			if (bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen == 2
			    && bunsetu.GetKanaString()[0] == KANA_TA && bunsetu.GetKanaString()[1] == KANA_ME
			    && (ystrcmp_w(cwzTame, bunsetu.GetMentionString()) >= 0
			        || ystrcmp_w(cwzKnjTame, bunsetu.GetMentionString()) >= 0))
				return 1;
			if (bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen == 3
			    && bunsetu.GetKanaString()[0] == KANA_HA && bunsetu.GetKanaString()[1] == KANA_SU
			    && bunsetu.GetKanaString()[2] == KANA_DAKUTEN
			    && (ystrcmp_w(cwzHazu, bunsetu.GetMentionString()) >= 0
			        || ystrcmp_w(cwzKnjHazu, bunsetu.GetMentionString()) >= 0))
				return 1;
			if (bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen == 2
			    && bunsetu.GetKanaString()[0] == KANA_HO && bunsetu.GetKanaString()[1] == KANA_KA
			    && (ystrcmp_w(cwzHoka, bunsetu.GetMentionString()) >= 0
			        || ystrcmp_w(cwzKnjHoka1, bunsetu.GetMentionString()) >= 0
			        || ystrcmp_w(cwzKnjHoka2, bunsetu.GetMentionString()) >= 0))
				return 1;
			if (!IsKeishikiMeishi(bunsetu, 0))
				return 1;
		}
	} else if (no > 0) { /* redundant as written */
		if (!keitaiso[no].kind) {
			const short len = keitaiso[no].end - keitaiso[no - 1].end;
			const unsigned char *const str = bunsetu.GetKanaString() + keitaiso[no - 1].end;

			/* "tame", "wake", "hazu", "dake" */
			if ((len == 2
			        && ((str[0] == KANA_TA && str[1] == KANA_ME)
			            || (str[0] == KANA_WA && str[1] == KANA_KE)))
			    || (len == 3
			        && ((str[0] == KANA_HA && str[1] == KANA_SU && str[2] == KANA_DAKUTEN)
			            || (str[0] == KANA_TA && str[1] == KANA_DAKUTEN && str[2] == KANA_KE)))) {
				if (str[0] != KANA_WA) {
					return 1;
				} else {
					const short nextLen = keitaiso[no + 1].end - keitaiso[no].end;
					const unsigned char *const next = bunsetu.GetKanaString() + keitaiso[no].end;

					if ((nextLen == 3
					        && (ystrcmp(cszDeha, next) >= 0 || ystrcmp(cszJya, next) >= 0))
					    || (nextLen == 4 && ystrcmp(cszJyaa, next) >= 0)) {
						/* "wake deha nai" is one negation. */
					} else {
						return 1;
					}
				}
			}
		} else if (keitaiso[no].kind == KEITAISO_JOSI && keitaiso[no + 1].end - keitaiso[no - 1].end == 2) {
			const unsigned char *const str = bunsetu.GetKanaString() + keitaiso[no - 1].end;

			if (str[0] == KANA_KA && str[1] == KANA_MO)
				return 1;
		}
	}
	return 0;
}

/*
 * Whether the negation no, at the end of its phrase, and the one in the phrase pos can be in two parts of a complex
 * sentence (fukubun). num: of keitaiso.
 */
int CAnalysis::IsPossibleFukubun(const CBunsetu &bunsetu, short no, short num, const tag_KEITAISO *keitaiso, short pos)
{
	if (no == num - 1 && (keitaiso[no].kind & KEITAISO_JOSI) == 0 && keitaiso[no].kind & KATUYOU_SYUSI
	    && bunsetu.GetCurrentPos() + 1 == pos && bunsetu.GetWordInfo(pos)->route & KOHOROUTE_KATUYOU) {
		return 1;
	} else if (no == num - 1 && (keitaiso[no].kind & KEITAISO_JOSI) == 0 && keitaiso[no].kind & KATUYOU_RENYOU) {
		/* Not "naku nai" */
		if (!(bunsetu.GetCurrentPos() + 1 == pos
		        && bunsetu.GetWordInfo(pos)->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI
		        && bunsetu.GetKanaLen(pos) - bunsetu.GetWordInfo(pos)->fuzoLen == 1
		        && bunsetu.GetKanaString(pos)[0] == KANA_NA))
			return 1;
	}
	return 0;
}

/*
 * Whether the morpheme `no` is a negation: the adjective "nai", or an auxiliary verb. second: there is another negation
 * after it.
 */
int CAnalysis::IsHitei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso, int second)
{
	if (no == 0) {
		if (IsHiteiKeiyousi(bunsetu, keitaiso, second)
		    && (bunsetu.GetCurrentPos() == 0
		        || ystrcmp_w(cwzMousiwake, bunsetu.GetMentionString(bunsetu.GetCurrentPos() - 1)) != 0))
			return 1;
		return 0;
	}

	const unsigned short len = keitaiso[no].end - keitaiso[no - 1].end;
	const unsigned char *str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
	int i;

	for (i = 0; i < UTIKESI_TABLE_NUM; i++) {
		if (len == aJyodouUtikesi[i].len && ystrcmp(aJyodouUtikesi[i].yomi, str) >= 0) {
			/* "n" can also be the end of another word. */
			if (len == 1 && *str == KANA_N && !(keitaiso[no].kind & (KATUYOU_SYUSI | KATUYOU_RENTAI)))
				return 0;
			/* NOTE: bug: must be no, not i: "sumanakatta" is not taken for an excuse */
			return IsHiteiException(bunsetu, i, keitaiso) == 0;
		} else if (len < aJyodouUtikesi[i].len) {
			break;
		}
	}
	return 0;
}

/* Whether the word is "nai" or one made with it, as "mondainai". */
int CAnalysis::IsHiteiKeiyousi(const CBunsetu &bunsetu, const tag_KEITAISO *keitaiso, int second)
{
	if (!(bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI))
		return 0;

	const short len = bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen;
	const short hyokiLen = bunsetu.GetWordInfo()->hyokiSize / 2;

	if (bunsetu.GetKanaString()[len - 1] == KANA_NA
	    && (WC_FULLWIDTH_KANA_NA == bunsetu.GetMentionString()[hyokiLen - 1]
	        || WC_FULLWIDTH_KANJI_MU == bunsetu.GetMentionString()[hyokiLen - 1])) {
		const unsigned char *str;
		const unsigned short *hyoki;
		short i;

		if (len == 1) {
			/* "nakunatta", "nakunaru" */
			if (keitaiso[0].end == 2 && bunsetu.GetKanaString()[1] == KANA_KU && keitaiso[1].end == 4
			    && bunsetu.GetKanaString()[2] == KANA_NA
			    && (bunsetu.GetKanaString()[3] == KANA_SMALL_TU
			        || (bunsetu.GetKanaString()[3] >= KANA_RA && bunsetu.GetKanaString()[3] <= KANA_RO)))
				return 0;
			return 1;
		}
		/* A word learnt from a division of the user: only with the kanji of "nai" (mu) */
		if (second && (bunsetu.GetWordInfo()->hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_KUGIRI)
			return WC_FULLWIDTH_KANJI_MU == bunsetu.GetMentionString()[hyokiLen - 1];

		str = bunsetu.GetKanaString();
		hyoki = bunsetu.GetMentionString();
		for (i = 0; i < HITEI_KEIYOUSI_NUM; i++) {
			if (str[0] > HiteiKeiyousiData[i].yomi[0])
				continue;
			else if (str[0] < HiteiKeiyousiData[i].yomi[0])
				break;
			if (!second && HiteiKeiyousiData[i].second)
				continue;
			if (!(HiteiKeiyousiData[i].len == len - 1 && ystrcmp(HiteiKeiyousiData[i].yomi, str) >= 0))
				continue;
			if (ystrcmp_w(HiteiKeiyousiData[i].hyoki, hyoki) >= 0)
				return 1;
		}
	}
	return 0;
}

/* Whether the morpheme `no` is "youni" (as, so that) after a noun with "no". Nothing calls it. */
int CAnalysis::IsMeishiNoYouni(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	if (no == 0) {
		if (bunsetu.GetCurrentPos() > 0 && !HAS_KOUSEI_INFO(bunsetu.GetWordInfo()->hinsi))
			return 0;
		if (bunsetu.GetWordInfo()->hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && bunsetu.GetKanaLen() == 3
		    && ystrcmp(cszYouni, bunsetu.GetKanaString()) >= 0
		    && (ystrcmp_w(cwzYouni, bunsetu.GetMentionString()) >= 0
		        || ystrcmp_w(cwzKnjYouni, bunsetu.GetMentionString()) >= 0)) {
			CBunsetu prev(engine, manager, bunsetu.GetCurrentPos() - 1);

			if (IsMeishi(prev) && prev.GetWordInfo()->fuzoLen == 1
			    && *(prev.GetKanaString() + prev.GetKanaLen() - 1) == KANA_NO)
				return 1;
		}
		return 0;
	} else {
		if (keitaiso[no].end - keitaiso[0].end == 4
		    && ystrcmp(cszNoyouni, bunsetu.GetKanaString() + keitaiso[0].end) >= 0 && IsMeishi(bunsetu))
			return 1;
	}
	return 0;
}

int CAnalysis::IsHiteiException(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	if (IsSorry(bunsetu, no, keitaiso))
		return 1;
	return 0;
}

/*
 * The negations of "sumimasen", "mousiwake arimasen", "chigai arimasen": in use for an excuse or for a statement.
 */
int CAnalysis::IsSorry(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	short i;

	if (no >= 3)
		return 0;
	if (bunsetu.GetKanaString()[0] == KANA_SU
	    && (bunsetu.GetKanaString()[1] == KANA_MA || bunsetu.GetKanaString()[1] == KANA_MI)
	    && WC_FULLWIDTH_KANA_SU == bunsetu.GetMentionString()[0]) {
		for (i = 0; i < SORRY_NUM; i++) {
			if (ystrcmp(aSorry[i].yomi, bunsetu.GetKanaString()) >= 0)
				return 1;
		}
	} else {
		if (ystrcmp_w(cwzMousiwake, bunsetu.GetMentionString()) >= 0)
			return 1;
		if (ystrcmp(cszArimase, bunsetu.GetKanaString()) >= 0 && bunsetu.GetCurrentPos() > 0) {
			if (ystrcmp_w(cwzMousiwake, bunsetu.GetMentionString(bunsetu.GetCurrentPos() - 1)) >= 0)
				return 1;
			else if (bunsetu.GetKanaLen(bunsetu.GetCurrentPos() - 1) == 4
			    && ystrcmp(cszChigai, bunsetu.GetKanaString(bunsetu.GetCurrentPos() - 1)) >= 0)
				return 1;
		}
	}
	return 0;
}

/*
 * Whether the negation no and the one in the phrase pos, this one or the next, say that something must be done (toui):
 * "nakereba naranai", "neba ikenai", "zaru wo enai", or that it may be: "nai kamo sirenai".
 */
int CAnalysis::IsToui(const CBunsetu &bunsetu, short pos, short no, const tag_KEITAISO *keitaiso)
{
	if (bunsetu.GetTotalWordNum() <= bunsetu.GetCurrentPos() + 1)
		return 0;

	const unsigned char *str = bunsetu.GetKanaString() + (no > 0 ? keitaiso[no - 1].end : 0);
	unsigned short len = bunsetu.GetKanaLen() - (no > 0 ? keitaiso[no - 1].end : 0);
	if (bunsetu.GetCurrentPos() == pos) {
		int i;

		for (i = 0; TOUI_NUM > i; i++) {
			if (len < aToui[i].len) {
				break;
			} else if (ystrcmp(aToui[i].yomi, str) >= 0) {
				str += aToui[i].len;
				if (len - aToui[i].len >= 2
				    && ((str[0] == KANA_NA && str[1] == KANA_RA)
				        || (str[0] == KANA_I && str[1] == KANA_KE)))
					return 1;
				else
					break;
			}
		}
		return 0;
	}
	if (bunsetu.GetCurrentPos() + 1 != pos)
		return 0;

	CBunsetu next(engine, manager, bunsetu.GetCurrentPos() + 1);

	if ((*str == KANA_NA || *str == KANA_NE)
	    && ((next.GetKanaLen() - next.GetWordInfo()->fuzoLen == 1
	            && next.GetWordInfo()->hyokiSize == 1 * sizeof(unsigned short)
	            && ystrcmp_w(cwzNara, next.GetMentionString()) >= 0)
	        || (next.GetKanaLen() - next.GetWordInfo()->fuzoLen == 2
	            && next.GetWordInfo()->hyokiSize == 2 * sizeof(unsigned short)
	            && ystrcmp_w(cwzIke, next.GetMentionString()) >= 0))) {
		short i;

		for (i = 0; i < TOUI_NUM; i++) {
			if (len < aToui[i].len)
				break;
			else if (len == aToui[i].len && ystrcmp(aToui[i].yomi, str) >= 0)
				return 1;
		}
	} else if (no > 0 && len == 4 && ystrcmp((const unsigned char *)"\xBB\xDE\xD9\xA6" /* "zaruwo" */, str) >= 0
	    && next.GetKanaLen() - next.GetWordInfo()->fuzoLen == 1 && next.GetKanaString()[0] == KANA_E
	    && next.GetWordInfo()->hyokiSize == 1 * sizeof(unsigned short)
	    && (WC_FULLWIDTH_KANJI_E == next.GetMentionString()[0]
	        || WC_FULLWIDTH_KANA_E == next.GetMentionString()[0])) {
		return 1;
	}

	/* "kamo" after the negation. */
	if (no == 0) {
		str = bunsetu.GetKanaString() + bunsetu.GetKanaLen() - bunsetu.GetWordInfo()->fuzoLen - 1;
		len = bunsetu.GetWordInfo()->fuzoLen + 1;
	}
	if (*str == KANA_NU || *str == KANA_N) {
		len--;
		str++;
	} else if (str[0] == KANA_NA && str[1] == KANA_I) {
		len -= 2;
		str += 2;
	} else if (str[0] == KANA_NA && str[1] == KANA_KA && str[2] == KANA_SMALL_TU && str[3] == KANA_TA) {
		len -= 4;
		str += 4;
	} else {
		len = 0;
	}
	if (*str == KANA_NO) {
		len--;
		str++;
	}
	/* The first test is redundant as written. */
	if (len && len == 2 && str[0] == KANA_KA && str[1] == KANA_MO)
		return 1;
	return 0;
}

/* Whether the negation no is a question that invites to do something (kanyu): "nai ka", "nai desyou ka". */
int CAnalysis::IsKanyu(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	short len;
	const unsigned char *str;

	if ((keitaiso[no].kind & (KATUYOU_MIZEN | KEITAISO_JOSI)) == KATUYOU_MIZEN) {
		if (!keitaiso[no + 2].end)
			return 0;
		if (no == 0) {
			len = keitaiso[0].end;
			str = bunsetu.GetKanaString();
		} else {
			len = keitaiso[no].end - keitaiso[no - 1].end;
			str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
		}
		if (len == 3 && keitaiso[no + 1].end - keitaiso[no].end == 1
		    && keitaiso[no + 2].end - keitaiso[no + 1].end == 1 && ystrcmp(cszNakarouka, str) >= 0)
			return 1;
		return 0;
	}

	/* It ends with a mark, that is in the next phrase. */
	const int question = bunsetu.GetCurrentPos() + 1 < bunsetu.GetTotalWordNum()
	    && (bunsetu.GetKanaString(bunsetu.GetCurrentPos() + 1)[0] == '?'
	        || bunsetu.GetKanaString(bunsetu.GetCurrentPos() + 1)[0] == '!');
	if ((keitaiso[no].kind & (KATUYOU_SYUSI | KEITAISO_JOSI)) == KATUYOU_SYUSI
	    || ((keitaiso[no].kind & (KATUYOU_RENYOU | KEITAISO_JOSI)) == KATUYOU_RENYOU
	        && keitaiso[no + 1].end - (no > 0 ? keitaiso[no - 1].end : 0) == 4
	        && ystrcmp(cszNakatta, bunsetu.GetKanaString() + (no > 0 ? keitaiso[no - 1].end : 0)) >= 0)) {
		no++;
		if (!keitaiso[no].end)
			return question;
		len = keitaiso[no].end - keitaiso[no - 1].end;
		str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
		if (len == 1) {
			if (*str == KANA_KA) {
				return 1;
			} else if (*str == KANA_NO || *str == KANA_N) {
				no++;
				if (!keitaiso[no].end)
					return question;
				str += len;
				len = keitaiso[no].end - keitaiso[no - 1].end;
			} else {
				return 0;
			}
		}
		/* "nda", "dakke" */
		if (len == 2 && str[0] == KANA_TA && str[1] == KANA_DAKUTEN) {
			no++;
			if (!keitaiso[no].end && str[-1] == KANA_N)
				return question;
			if (keitaiso[no].end - keitaiso[no - 1].end == 2 && str[2] == KANA_SMALL_TU
			    && str[3] == KANA_KE)
				return 1;
		}
		if (len == 3 && ystrcmp(cszDesu, str) >= 0) {
			no++;
		} else if (len == 4 && ystrcmp(cszDesyo, str) >= 0) {
			if (str[len] == KANA_U && keitaiso[no + 1].end - keitaiso[no].end == 1)
				no += 2;
		} else if (len == 3 && ystrcmp(cszDaro, str) >= 0) {
			if (str[len] == KANA_U && keitaiso[no + 1].end - keitaiso[no].end == 1)
				no += 2;
		}
		if (!keitaiso[no].end)
			return question;
		len = keitaiso[no].end - keitaiso[no - 1].end;
		str = bunsetu.GetKanaString() + keitaiso[no - 1].end;
		if (len == 1 && *str == KANA_KA)
			return 1;
		else if (len >= 2 && keitaiso[no].kind == KEITAISO_JOSI_SYU && *str == KANA_KA)
			return 1;
	}
	return 0;
}

/*
 * Whether the negation no, of a verb with "ni" before it, is a condition (katei) that no verb follows: "gakkou ni
 * ikaneba", which says that something must be done.
 */
int CAnalysis::IsKatei(const CBunsetu &bunsetu, short no, const tag_KEITAISO *keitaiso)
{
	int i;
	const int cur = bunsetu.GetCurrentPos();

	if (no == 0 && cur >= 2) {
		if (!(bunsetu.GetWordInfo(cur - 1)->fuzoLen == bunsetu.GetWordInfo(cur - 1)->katuGobiLen
		        && bunsetu.GetWordInfo(cur - 1)->hinsi[HINPOS_KATUYOU] & (KATUYOU_MIZEN | KATUYOU_RENYOU)
		        && bunsetu.GetWordInfo(cur - 2)->fuzoLen
		        && *(bunsetu.GetKanaString(cur - 2) + bunsetu.GetKanaLen(cur - 2) - 1) == KANA_NI))
			return 0;
	} else if (no == 1 && cur > 0) {
		if (!(bunsetu.GetWordInfo()->hinsi[HINPOS_KATUYOU] & (KATUYOU_MIZEN | KATUYOU_RENYOU)
		        && bunsetu.GetWordInfo(cur - 1)->fuzoLen
		        && *(bunsetu.GetKanaString(cur - 1) + bunsetu.GetKanaLen(cur - 1) - 1) == KANA_NI))
			return 0;
	} else if (no >= 3) {
		if (!(!(keitaiso[no - 1].kind & KEITAISO_JOSI)
		        && keitaiso[no - 1].kind & (KATUYOU_MIZEN | KATUYOU_RENYOU)
		        && bunsetu.GetKanaString()[keitaiso[no - 3].end] == KANA_NI))
			return 0;
	} else {
		return 0;
	}

	const unsigned char *str = bunsetu.GetKanaString() + (no > 0 ? keitaiso[no - 1].end : 0);
	unsigned short len = bunsetu.GetKanaLen() - (no > 0 ? keitaiso[no - 1].end : 0);
	const int last = str[len - 1];

	if (last == KANA_KUTEN || last == '.' || last == KANA_TOUTEN || last == ',')
		len--;
	for (i = 0; KATEI_NUM > i; i++) {
		if (len < aKatei[i].len) {
			break;
		} else if (len == aKatei[i].len && ystrcmp(aKatei[i].yomi, str) >= 0) {
			if (cur + 1 < bunsetu.GetTotalWordNum()
			    && bunsetu.GetWordInfo(cur + 1)->hinsi[HINPOS_DOSHI] & ANLHIN_DOSHI)
				break;
			return 1;
		}
	}
	return 0;
}
